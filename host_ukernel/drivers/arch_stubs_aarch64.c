#include "ukernel.h"

/* AArch64 Driver & Subsystem Registry Glue (Phase 1 Bring-Up).
 * Real Apple Silicon ANS2/RTKit NVMe, DWC3 USB-C, and SPI HID drivers plug
 * in here during Phase 2 without altering ukernel_main.c or cpu_m68060/.
 */

static uk_blk_dev_t *g_blks[16];
static int g_blk_cnt = 0;
static uint32_t g_blk_gen = 1U;

int uk_blk_register(uk_blk_dev_t *dev) {
    if (!dev || g_blk_cnt >= 16) return -1;
    dev->present = true;
    g_blks[g_blk_cnt++] = dev;
    g_blk_gen++;
    return 0;
}
int uk_blk_count(void) { return g_blk_cnt; }
uint32_t uk_blk_generation(void) { return g_blk_gen; }
void uk_blk_notify_change(void) { g_blk_gen++; }
void xhci_poll_hotplug(void) {}
uk_blk_dev_t *uk_blk_get(int idx) { return (idx >= 0 && idx < g_blk_cnt) ? g_blks[idx] : NULL; }
uk_blk_dev_t *uk_blk_find(const char *name) {
    for (int i = 0; i < g_blk_cnt; i++) if (kstrcmp(g_blks[i]->name, name) == 0) return g_blks[i];
    return NULL;
}

static uk_hid_event_t g_hid_q[128];
static uint32_t g_hid_head = 0, g_hid_tail = 0;
void hid_init(void) { g_hid_head = g_hid_tail = 0; }
void hid_push_event(const uk_hid_event_t *ev) {
    if (!ev) return;
    uint32_t nxt = (g_hid_head + 1U) & 127U;
    if (nxt == g_hid_tail) return;
    g_hid_q[g_hid_head] = *ev;
    g_hid_head = nxt;
}
int hid_pop_event(uk_hid_event_t *out) {
    if (!out || g_hid_head == g_hid_tail) return 0;
    *out = g_hid_q[g_hid_tail];
    g_hid_tail = (g_hid_tail + 1U) & 127U;
    return 1;
}

static const uk_audio_ops_t   *g_aud_ops = NULL;
static const uk_printer_ops_t *g_prn_ops = NULL;
static const uk_midi_ops_t    *g_mid_ops = NULL;
static const uk_scanner_ops_t *g_scn_ops = NULL;
static const uk_net_ops_t     *g_net_ops = NULL;
static const uk_x64_ops_t     *g_x64_ops = NULL;

void uk_audio_register(const uk_audio_ops_t *o)     { g_aud_ops = o; }
const uk_audio_ops_t *uk_audio_get(void)            { return g_aud_ops; }
void uk_printer_register(const uk_printer_ops_t *o) { g_prn_ops = o; }
const uk_printer_ops_t *uk_printer_get(void)        { return g_prn_ops; }
void uk_midi_register(const uk_midi_ops_t *o)       { g_mid_ops = o; }
const uk_midi_ops_t *uk_midi_get(void)              { return g_mid_ops; }
void uk_midi_poll(void) { if (g_mid_ops && g_mid_ops->poll) g_mid_ops->poll(); }
void uk_scanner_register(const uk_scanner_ops_t *o) { g_scn_ops = o; }
const uk_scanner_ops_t *uk_scanner_get(void)        { return g_scn_ops; }
void uk_net_register(const uk_net_ops_t *o)         { g_net_ops = o; }
const uk_net_ops_t *uk_net_get(void)                { return g_net_ops; }
void uk_x64_register(const uk_x64_ops_t *o)         { g_x64_ops = o; }
const uk_x64_ops_t *uk_x64_get(void)                { return g_x64_ops; }
static const uk_usb_serial_ops_t *g_usbser_ops = NULL;
void uk_usb_serial_register(const uk_usb_serial_ops_t *o) { g_usbser_ops = o; }
const uk_usb_serial_ops_t *uk_usb_serial_get(void)        { return g_usbser_ops; }

void pci_init(void) {}
int pci_dev_count(void) { return 0; }
const pci_dev_t *pci_get_dev(int idx) { (void)idx; return NULL; }
uint32_t pci_cfg_read32(uint8_t b, uint8_t d, uint8_t f, uint16_t o) { (void)b;(void)d;(void)f;(void)o; return 0xFFFFFFFFU; }
void pci_cfg_write32(uint8_t b, uint8_t d, uint8_t f, uint16_t o, uint32_t v) { (void)b;(void)d;(void)f;(void)o;(void)v; }
void pci_enable_busmaster(const pci_dev_t *d) { (void)d; }

void sched_init(void) {}
void kmod_init_subsystem(void) {}
int kmod_load_memory(const char *n, const void *d, size_t s) { (void)n;(void)d;(void)s; return -1; }
int kmod_unload(const char *n) { (void)n; return -1; }
int kmod_count(void) { return 0; }
const uk_kmod_info_t *kmod_get(int i) { (void)i; return NULL; }

int nvme_driver_init(void)       { return 0; }
int ahci_driver_init(void)       { return 0; }
int xhci_driver_init(void)       { return 0; }
int ps2_hid_init(void)           { return 0; }
int hda_driver_init(void)        { return 0; }
int printer_driver_init(void)    { return 0; }
int midi_driver_init(void)       { return 0; }
int scanner_driver_init(void)    { return 0; }
int usb_serial_driver_init(void) { return 0; }
int net_driver_init(void)        { return 0; }

void launch_mc68060_os(const BootInfo *bi) {
    kprintf("[M68K] Ai-X Mac Phase 1 HAL ready on %s (Apple M4-safe idle=%d).\n",
            arch_soc_name(), arch_apple_no_wfi() ? 1 : 0);
    kprintf("[M68K] Kickstart ROM=%lu B ExtROM=%lu B | Phase 2 attaches pure-C11 MC68060 loop.\n",
            bi ? (unsigned long)bi->kickstart_rom.size : 0UL,
            bi ? (unsigned long)bi->kickstart_ext.size : 0UL);
    fb_console_puts("\n");
    fb_console_puts("  [Ai-X Mac] Phase 1 AArch64 HAL booted cleanly!\n");
    char buf[128];
    ksnprintf(buf, sizeof(buf), "  SoC: %s | Idle: %s\n",
              arch_soc_name(), arch_apple_no_wfi() ? "YIELD/NOP (M4-safe)" : "WFI");
    fb_console_puts(buf);
    ksnprintf(buf, sizeof(buf), "  Kickstart ROM: %lu B | ExtROM: %lu B\n",
              bi ? (unsigned long)bi->kickstart_rom.size : 0UL,
              bi ? (unsigned long)bi->kickstart_ext.size : 0UL);
    fb_console_puts(buf);
    fb_console_puts("  Ready for Apple Silicon (m1n1 -> U-Boot UEFI) & QEMU virt.\n");
    fb_console_puts("  Phase 2: pure-C11 MC68060 loop + ANS2 NVMe + SPI HID + jit_arm64.\n");
    for (;;) {
        arch_idle_pause();
    }
}

void m68060_boot_and_run(const BootInfo *bi) {
    launch_mc68060_os(bi);
}

bool m68060_was_explicit_poweroff(void) {
    return false;
}

