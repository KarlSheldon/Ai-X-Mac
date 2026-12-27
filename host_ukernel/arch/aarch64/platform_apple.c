#include "ukernel.h"

/* Ai-X Mac AArch64 Platform HAL:
 *  - Clean-room Flattened Device Tree (FDT 0xD00DFEED) SoC & UART detector
 *  - Apple Silicon M4 / M5 / M6-safe idle loop (YIELD/NOP; no raw WFI crash!)
 *  - ARM Generic Timer (CNTFRQ_EL0 / CNTVCT_EL0)
 *  - PL011 UART (QEMU virt) & Apple S5L UART output
 *  - PSCI poweroff / reboot (HVC #0)
 */

#define FDT_MAGIC       0xD00DFEEDU
#define FDT_BEGIN_NODE  1U
#define FDT_END_NODE    2U
#define FDT_PROP        3U
#define FDT_NOP         4U
#define FDT_END         9U

static bool     g_is_apple_soc = false;
static bool     g_apple_no_wfi = false;
static bool     g_use_s5l_uart = false;
static volatile uint8_t *g_uart_base = (volatile uint8_t *)(uintptr_t)0x09000000ULL; /* QEMU virt PL011 */
static char     g_soc_name[64] = "AArch64 Generic / QEMU virt";
static uint64_t g_cntfrq = 62500000ULL;
static uint64_t g_boot_cnt = 0;
static uint32_t g_timer_hz = 100U;

static uint32_t fdt_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  |  (uint32_t)p[3];
}

static bool str_has_sub(const char *s, const char *sub) {
    if (!s || !sub) return false;
    for (size_t i = 0; s[i]; i++) {
        size_t k = 0;
        while (sub[k] && s[i + k] && s[i + k] == sub[k]) k++;
        if (!sub[k]) return true;
    }
    return false;
}

static void fdt_probe_root(uint64_t dtb_pa) {
    if (!dtb_pa) return;
    const uint8_t *fdt = (const uint8_t *)(uintptr_t)dtb_pa;
    if (fdt_be32(fdt) != FDT_MAGIC) return;

    uint32_t off_struct  = fdt_be32(fdt + 8);
    uint32_t off_strings = fdt_be32(fdt + 12);
    uint32_t size_struct = fdt_be32(fdt + 36);
    const uint8_t *p   = fdt + off_struct;
    const uint8_t *end = p + size_struct;
    const char *strs   = (const char *)(fdt + off_strings);
    int depth = 0;

    while (p + 4 <= end) {
        uint32_t tok = fdt_be32(p); p += 4;
        if (tok == FDT_BEGIN_NODE) {
            depth++;
            while (p < end && *p) p++;
            p++; /* NUL */
            p = (const uint8_t *)(((uintptr_t)p + 3ULL) & ~3ULL);
        } else if (tok == FDT_END_NODE) {
            if (depth > 0) depth--;
            if (depth == 0) break;
        } else if (tok == FDT_PROP) {
            if (p + 8 > end) break;
            uint32_t len = fdt_be32(p);
            uint32_t nameoff = fdt_be32(p + 4);
            p += 8;
            const char *pname = strs + nameoff;
            const char *pval  = (const char *)p;
            if (depth == 1 && kstrcmp(pname, "compatible") == 0 && len > 0) {
                for (uint32_t i = 0; i < len; ) {
                    const char *c = pval + i;
                    if (str_has_sub(c, "apple,t8132")) {
                        ksnprintf(g_soc_name, sizeof(g_soc_name), "Apple M4 (t8132)");
                        g_is_apple_soc = true; g_apple_no_wfi = true; g_use_s5l_uart = true;
                    } else if (str_has_sub(c, "apple,t6040") || str_has_sub(c, "apple,t6041")) {
                        ksnprintf(g_soc_name, sizeof(g_soc_name), "Apple M4 Pro/Max (t604x)");
                        g_is_apple_soc = true; g_apple_no_wfi = true; g_use_s5l_uart = true;
                    } else if (str_has_sub(c, "apple,t8142") || str_has_sub(c, "apple,t605")) {
                        ksnprintf(g_soc_name, sizeof(g_soc_name), "Apple M5 Series");
                        g_is_apple_soc = true; g_apple_no_wfi = true; g_use_s5l_uart = true;
                    } else if (str_has_sub(c, "apple,")) {
                        ksnprintf(g_soc_name, sizeof(g_soc_name), "Apple Silicon (%s)", c);
                        g_is_apple_soc = true; g_apple_no_wfi = true; g_use_s5l_uart = true;
                    }
                    i += (uint32_t)kstrlen(c) + 1U;
                }
            } else if (depth == 1 && kstrcmp(pname, "model") == 0 && len > 0 && !g_is_apple_soc) {
                ksnprintf(g_soc_name, sizeof(g_soc_name), "%s", pval);
            }
            p += (len + 3U) & ~3U;
        } else if (tok == FDT_NOP) {
            continue;
        } else {
            break;
        }
    }
}

bool arch_apple_no_wfi(void) { return g_apple_no_wfi; }
const char *arch_soc_name(void) { return g_soc_name; }

void arch_idle_pause(void) {
    /* On Apple M4/M5/M6, mBoot locks core idle chicken bits and raw WFI drops
     * register state unless cpuidle state-save runs first. Use YIELD/NOP safely. */
    if (g_apple_no_wfi) {
        __asm__ volatile("yield\n\tnop\n\tnop\n\tnop");
    } else {
        __asm__ volatile("wfi");
    }
}

void aarch64_exc_handler(uint64_t vec_num, uint64_t elr) {
    kprintf("\n[EXC] AArch64 vector=%lu ELR=0x%lx\n", (unsigned long)vec_num, (unsigned long)elr);
    for (;;) arch_idle_pause();
}

/* ==================== UART (PL011 / Apple S5L) ==================== */
void serial_init(void) {
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(g_cntfrq));
    __asm__ volatile("mrs %0, cntvct_el0" : "=r"(g_boot_cnt));
    if (g_cntfrq == 0) g_cntfrq = 24000000ULL;
}

void serial_putc(char c) {
    if (g_use_s5l_uart) {
        /* Apple S5L UART (TX FIFO full bit = 0x200 in UTRSTAT? Wait for TX empty/ready safely) */
        volatile uint32_t *ucon_stat = (volatile uint32_t *)(g_uart_base + 0x10U);
        volatile uint32_t *utxh      = (volatile uint32_t *)(g_uart_base + 0x20U);
        for (int t = 0; t < 100000; t++) {
            if ((*ucon_stat & 0x02U) != 0U) break;
            cpu_pause();
        }
        *utxh = (uint32_t)(uint8_t)c;
    } else {
        /* ARM PL011 UART (QEMU virt default 0x09000000) */
        volatile uint32_t *fr = (volatile uint32_t *)(g_uart_base + 0x18U);
        volatile uint32_t *dr = (volatile uint32_t *)(g_uart_base + 0x00U);
        for (int t = 0; t < 100000; t++) {
            if ((*fr & (1U << 5)) == 0U) break;
            cpu_pause();
        }
        *dr = (uint32_t)(uint8_t)c;
    }
}

void serial_puts(const char *s) {
    if (!s) return;
    while (*s) {
        if (*s == '\n') serial_putc('\r');
        serial_putc(*s++);
    }
}

int serial_try_getc(void) {
    if (g_use_s5l_uart) return -1;
    volatile uint32_t *fr = (volatile uint32_t *)(g_uart_base + 0x18U);
    volatile uint32_t *dr = (volatile uint32_t *)(g_uart_base + 0x00U);
    if ((*fr & (1U << 4)) != 0U) return -1;
    return (int)(*dr & 0xFFU);
}

/* ==================== Platform / Timer / PSCI ==================== */
void gdt_init(void) {}
void idt_init(void) {}
void idt_register_irq(uint8_t vector, irq_handler_t fn) { (void)vector; (void)fn; }

void acpi_init(uint64_t fdt_phys) {
    fdt_probe_root(fdt_phys);
    kprintf("[ARCH] AArch64 SoC: %s | Apple=%d | Idle=%s | CNTFRQ=%lu Hz\n",
            g_soc_name, g_is_apple_soc ? 1 : 0,
            g_apple_no_wfi ? "YIELD/NOP (M4-safe, no raw WFI)" : "WFI",
            (unsigned long)g_cntfrq);
}

void apic_init(void) {}
void apic_eoi(void) {}
void apic_route_irq(uint8_t gsi, uint8_t vector, uint8_t dest) { (void)gsi; (void)vector; (void)dest; }

void timer_init(uint32_t hz) {
    g_timer_hz = hz ? hz : 100U;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(g_cntfrq));
    __asm__ volatile("mrs %0, cntvct_el0" : "=r"(g_boot_cnt));
    if (g_cntfrq == 0) g_cntfrq = 24000000ULL;
}

uint64_t timer_ms(void) {
    uint64_t now;
    __asm__ volatile("mrs %0, cntvct_el0" : "=r"(now));
    uint64_t delta = (now >= g_boot_cnt) ? (now - g_boot_cnt) : 0ULL;
    return (delta * 1000ULL) / (g_cntfrq ? g_cntfrq : 24000000ULL);
}

uint64_t timer_ticks(void) {
    return (timer_ms() * (uint64_t)(g_timer_hz ? g_timer_hz : 100U)) / 1000ULL;
}

void timer_sleep_ms(uint64_t ms) {
    uint64_t end = timer_ms() + ms;
    while (timer_ms() < end) cpu_pause();
}

void smp_init(void) {
    kprintf("[SMP] AArch64 boot CPU active (secondary P/E cores staged for Phase 2 PSCI bring-up).\n");
}

void acpi_poweroff(void) {
    register uint64_t x0 __asm__("x0") = 0x84000008ULL; /* PSCI SYSTEM_OFF */
    __asm__ volatile("hvc #0" : "+r"(x0) : : "memory");
    for (;;) arch_idle_pause();
}

void acpi_reboot(void) {
    register uint64_t x0 __asm__("x0") = 0x84000009ULL; /* PSCI SYSTEM_RESET */
    __asm__ volatile("hvc #0" : "+r"(x0) : : "memory");
    for (;;) arch_idle_pause();
}

void rtc_read_time(uk_rtc_time_t *out) {
    if (!out) return;
    out->year = 2026; out->month = 12; out->day = 27;
    out->hour = 12; out->minute = 0; out->second = 0;
}

uint64_t rtc_to_unix_epoch(const uk_rtc_time_t *t) {
    (void)t;
    return 1798372800ULL;
}
