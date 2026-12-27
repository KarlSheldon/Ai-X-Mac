#include "ukernel.h"

/* Ai-X Mac AArch64 Physical Memory Manager, Heap, DMA & High-Mem Pool.
 * Keeps UEFI / U-Boot identity mapping intact during Phase 1 bring-up
 * so both QEMU virt (0x40000000) and Apple Silicon DRAM (0x800000000+) work safely.
 */

static uint64_t g_pmm_base = 0;
static uint64_t g_pmm_cur  = 0;
static uint64_t g_pmm_end  = 0;
static uint64_t g_total_ram = 0;

static uint8_t  g_heap_buf[8 * 1024 * 1024]; /* 8 MiB early freestanding heap */
static size_t   g_heap_off = 0;

void pmm_init(const BootInfo *bi) {
    g_total_ram = bi ? bi->total_usable_bytes : 0;
    uint64_t best_start = 0, best_len = 0;
    if (bi) {
        for (uint32_t i = 0; i < bi->mmap_count; i++) {
            const BootMemEntry *e = &bi->mmap[i];
            if (e->type != BI_MEM_CONVENTIONAL || e->num_pages == 0) continue;
            uint64_t s = e->phys_start;
            uint64_t len = e->num_pages * 4096ULL;
            if (len > best_len) { best_start = s; best_len = len; }
        }
    }
    if (best_len > 16ULL * 1024ULL * 1024ULL) {
        g_pmm_base = (best_start + 4095ULL) & ~4095ULL;
        g_pmm_cur  = g_pmm_base;
        g_pmm_end  = best_start + (best_len & ~4095ULL);
    }
}

uint64_t pmm_alloc_pages(size_t count) {
    if (count == 0) count = 1;
    uint64_t need = (uint64_t)count * 4096ULL;
    if (g_pmm_cur + need > g_pmm_end) return 0;
    uint64_t res = g_pmm_cur;
    g_pmm_cur += need;
    kmemset((void *)(uintptr_t)res, 0, need);
    return res;
}

void pmm_free_pages(uint64_t phys, size_t count) { (void)phys; (void)count; }
uint64_t pmm_total_bytes(void) { return (g_pmm_end > g_pmm_base) ? (g_pmm_end - g_pmm_base) : g_total_ram; }
uint64_t pmm_free_bytes(void)  { return (g_pmm_end > g_pmm_cur)  ? (g_pmm_end - g_pmm_cur)  : 0; }
uint64_t mm_total_ram_bytes(void) { return g_total_ram; }

void hmem_init(const BootInfo *bi) { (void)bi; }
uint64_t hmem_alloc_chunk(void) { return 0; }
void hmem_free_chunk(uint64_t phys) { (void)phys; }
uint64_t hmem_total_bytes(void) { return 0; }
uint64_t hmem_free_bytes(void)  { return 0; }

void vmm_init(const BootInfo *bi) { (void)bi; }
void vmm_map_page(uint64_t virt, uint64_t phys, uint64_t flags) { (void)virt; (void)phys; (void)flags; }
void vmm_map_mmio(uint64_t phys, uint64_t size) { (void)phys; (void)size; }
bool vmm_has_pat_wc(void) { return false; }
bool vmm_map_wc(uint64_t phys, uint64_t size) { (void)phys; (void)size; return false; }

void heap_init(void) { g_heap_off = 0; }

void *kmalloc(size_t size) {
    size = (size + 15ULL) & ~15ULL;
    if (g_heap_off + size <= sizeof(g_heap_buf)) {
        void *p = &g_heap_buf[g_heap_off];
        g_heap_off += size;
        return p;
    }
    uint64_t pa = pmm_alloc_pages((size + 4095ULL) / 4096ULL);
    return pa ? (void *)(uintptr_t)pa : NULL;
}

void *kzalloc(size_t size) {
    void *p = kmalloc(size);
    if (p) kmemset(p, 0, size);
    return p;
}

void kfree(void *ptr) { (void)ptr; }

void *dma_alloc_coherent(size_t size, uint64_t *out_phys) {
    uint64_t pa = pmm_alloc_pages((size + 4095ULL) / 4096ULL);
    if (out_phys) *out_phys = pa;
    return pa ? (void *)(uintptr_t)pa : NULL;
}
