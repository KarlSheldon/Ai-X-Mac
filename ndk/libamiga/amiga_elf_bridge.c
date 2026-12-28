/* Clean-room POSIX <-> AmigaOS68k hybrid bridge library (libamiga_elf.a).
 * Routes __amiga_lvo_call(), library open/close, container mount/unmount, and
 * DataType probing through Linux/m68k syscall #499 (SYS_AMIGA_LVO). */
#include <stdint.h>
#include "amigaos68k/amiga_lvo.h"

#define SYS_AMIGA_LVO 499L

void *SysBase = 0;
void *DOSBase = 0;

static long amiga_sys5(long op, long a1, long a2, long a3, long a4) {
    register long d0 __asm__("d0") = SYS_AMIGA_LVO;
    register long d1 __asm__("d1") = op;
    register long d2 __asm__("d2") = a1;
    register long d3 __asm__("d3") = a2;
    register long d4 __asm__("d4") = a3;
    register long d5 __asm__("d5") = a4;
    __asm__ volatile(
        "trap #0"
        : "+d"(d0)
        : "d"(d1), "d"(d2), "d"(d3), "d"(d4), "d"(d5)
        : "memory"
    );
    return d0;
}

void *amiga_sysbase(void) {
    void *b = (void *)(uintptr_t)amiga_sys5(6, 0, 0, 0, 0);
    if (b) SysBase = b;
    return b;
}

void *amiga_open_library(const char *name, unsigned long version) {
    if (!SysBase) (void)amiga_sysbase();
    return (void *)(uintptr_t)amiga_sys5(0, (long)(uintptr_t)name, (long)version, 0, 0);
}

void amiga_close_library(void *lib_base) {
    if (lib_base) (void)amiga_sys5(1, (long)(uintptr_t)lib_base, 0, 0, 0);
}

unsigned long __amiga_lvo_call(void *base, long neg_lvo, const unsigned long *regs14) {
    unsigned long tmp[14];
    for (int i = 0; i < 14; i++) tmp[i] = regs14[i];
    return (unsigned long)amiga_sys5(2, (long)(uintptr_t)base, neg_lvo,
                                     (long)(uintptr_t)tmp, (long)0xFFFFFFFFUL);
}

int amiga_mount_container(const char *image_path, const char *dev_hint, char out_dev[32]) {
    return (int)amiga_sys5(3, (long)(uintptr_t)image_path,
                           (long)(uintptr_t)dev_hint,
                           (long)(uintptr_t)out_dev, 0);
}

int amiga_unmount_container(const char *dev_or_path) {
    return (int)amiga_sys5(4, (long)(uintptr_t)dev_or_path, 0, 0, 0);
}

int amiga_dt_probe(const char *path, amiga_dt_info_t *out_info) {
    return (int)amiga_sys5(5, (long)(uintptr_t)path,
                           (long)(uintptr_t)out_info, 0, 0);
}

int amiga_wb_win_open(const char *title, unsigned long w, unsigned long h, unsigned long flags) {
    unsigned long wh = ((w & 0xFFFFUL) << 16) | (h & 0xFFFFUL);
    return (int)amiga_sys5(7, (long)(uintptr_t)title, (long)wh, (long)flags, 0);
}

int amiga_wb_win_open_at(const char *title, long x, long y, unsigned long w, unsigned long h, unsigned long flags) {
    unsigned long wh = ((w & 0xFFFFUL) << 16) | (h & 0xFFFFUL);
    unsigned long xy = (((unsigned long)x & 0xFFFFUL) << 16) | ((unsigned long)y & 0xFFFFUL);
    return (int)amiga_sys5(7, (long)(uintptr_t)title, (long)wh, (long)(flags | AMIGA_WB_WIN_POS), (long)xy);
}

int amiga_wb_win_blit(int handle, const uint32_t *argb, unsigned long w, unsigned long h) {
    return (int)amiga_sys5(8, (long)handle, (long)(uintptr_t)argb, (long)w, (long)h);
}

int amiga_wb_win_poll_event(int handle, amiga_wb_event_t *out_ev, unsigned long wait_ms) {
    return (int)amiga_sys5(9, (long)handle, (long)(uintptr_t)out_ev, (long)wait_ms, 0);
}

int amiga_wb_win_set_title(int handle, const char *title) {
    return (int)amiga_sys5(10, (long)handle, (long)(uintptr_t)title, 0, 0);
}

int amiga_wb_win_close(int handle) {
    return (int)amiga_sys5(11, (long)handle, 0, 0, 0);
}

int amiga_wb_open_file(const char *path) {
    return (int)amiga_sys5(12, (long)(uintptr_t)path, 0, 0, 0);
}

int amiga_wb_open_drawer(const char *path) {
    return (int)amiga_sys5(12, (long)(uintptr_t)path, 1, 0, 0);
}

int amiga_downloads_get_dir(char *out_buf, unsigned long cap, int posix_mode) {
    return (int)amiga_sys5(13, (long)(uintptr_t)out_buf, (long)cap, (long)posix_mode, 0);
}

int amiga_downloads_set_dir(const char *new_path, int move_existing) {
    return (int)amiga_sys5(14, (long)(uintptr_t)new_path, (long)move_existing, 0, 0);
}

int amiga_dt_decode_argb(const char *path, amiga_dt_info_t *out_info, uint32_t *out_argb, unsigned long max_bytes) {
    return (int)amiga_sys5(15, (long)(uintptr_t)path, (long)(uintptr_t)out_info,
                           (long)(uintptr_t)out_argb, (long)max_bytes);
}

int amiga_mem_query(amiga_mem_info_t *out) {
    return (int)amiga_sys5(24, (long)(uintptr_t)out, 0, 0, 0);
}

int amiga_cpu_query(amiga_cpu_info_t *out) {
    return (int)amiga_sys5(31, (long)(uintptr_t)out, 0, 0, 0);
}

int amiga_audio_ctl(int subop, void *buf, unsigned long len, unsigned long rate) {
    return (int)amiga_sys5(32, (long)subop, (long)(uintptr_t)buf, (long)len, (long)rate);
}

int amiga_net_ctl(int subop, void *arg1, void *arg2) {
    return (int)amiga_sys5(33, (long)subop, (long)(uintptr_t)arg1, (long)(uintptr_t)arg2, 0);
}

int amiga_printer_ctl(int subop, void *out_buf) {
    return (int)amiga_sys5(34, (long)subop, (long)(uintptr_t)out_buf, 0, 0);
}

int amiga_scanner_ctl(int subop, void *out_buf) {
    return (int)amiga_sys5(35, (long)subop, (long)(uintptr_t)out_buf, 0, 0);
}

int amiga_usb_enum(void *out_buf, unsigned long max_devs) {
    return (int)amiga_sys5(36, (long)(uintptr_t)out_buf, (long)max_devs, 0, 0);
}

int amiga_dt_decode_text(const char *path, amiga_dt_info_t *out_info, char *out_text, unsigned long max_bytes) {
    return (int)amiga_sys5(25, (long)(uintptr_t)path, (long)(uintptr_t)out_info,
                           (long)(uintptr_t)out_text, (long)max_bytes);
}

int amiga_wb_print_window(int handle, const char *job_title, unsigned long y_off, unsigned long crop_h) {
    return (int)amiga_sys5(26, (long)handle, (long)(uintptr_t)job_title, (long)y_off, (long)crop_h);
}

int amiga_wb_print_file(const char *path) {
    return (int)amiga_sys5(26, -1L, (long)(uintptr_t)path, 0, 0);
}

int amiga_rexx_send(const char *port_name, const char *cmd, char *res_out, unsigned long res_cap) {
    return (int)amiga_sys5(27, (long)(uintptr_t)port_name, (long)(uintptr_t)cmd,
                           (long)(uintptr_t)res_out, (long)res_cap);
}

int amiga_rexx_exec(const char *script_or_path, int is_file, const char *argstr, char *res_out, unsigned long res_cap) {
    unsigned long flags = (is_file ? 0x80000000UL : 0UL) | (res_cap & 0xFFFFUL);
    return (int)amiga_sys5(28, (long)(uintptr_t)script_or_path, (long)(uintptr_t)argstr,
                           (long)(uintptr_t)res_out, (long)flags);
}

int amiga_rexx_port_open(const char *base_name, char *out_port_name, unsigned long cap) {
    return (int)amiga_sys5(29, (long)(uintptr_t)base_name, (long)(uintptr_t)out_port_name,
                           (long)cap, 0);
}

int amiga_rexx_port_close(int handle) {
    return (int)amiga_sys5(29, 0, (long)handle, 0, 0);
}

int amiga_rexx_port_poll(int handle, char *cmd_out, unsigned long cmd_cap) {
    return (int)amiga_sys5(30, (long)handle, (long)(uintptr_t)cmd_out, (long)cmd_cap, 0);
}

int amiga_rexx_port_reply(int handle, int msg_id, int rc, const char *result_str) {
    unsigned long tag = (((unsigned long)(msg_id & 0xFFFF)) << 16) | ((unsigned long)(rc & 0xFFFF));
    if (tag == 0) return -1;
    return (int)amiga_sys5(30, (long)handle, (long)(uintptr_t)result_str, 0, (long)tag);
}

int amiga_wb_win_chrome(int handle, int subop, void *arg1, unsigned long arg2) {
    return (int)amiga_sys5(37, (long)handle, (long)subop, (long)(uintptr_t)arg1, (long)arg2);
}

int amiga_gpu_ctl(int subop, void *arg1, unsigned long arg2) {
    return (int)amiga_sys5(38, (long)subop, (long)(uintptr_t)arg1, (long)arg2, 0);
}

int amiga_mem_list_tasks(amiga_task_mem_info_t *out, unsigned long max_tasks) {
    return (int)amiga_sys5(39, 0, (long)(uintptr_t)out, (long)max_tasks, 0);
}

int amiga_mem_read(long pid, unsigned long addr, void *dst, unsigned long len) {
    amiga_mem_rw_req_t req;
    req.pid  = (int32_t)pid;
    req.addr = (uint32_t)addr;
    req.buf  = (uint32_t)(uintptr_t)dst;
    req.len  = (uint32_t)len;
    return (int)amiga_sys5(39, 1, (long)(uintptr_t)&req, 0, 0);
}

int amiga_mem_write(long pid, unsigned long addr, const void *src, unsigned long len) {
    amiga_mem_rw_req_t req;
    req.pid  = (int32_t)pid;
    req.addr = (uint32_t)addr;
    req.buf  = (uint32_t)(uintptr_t)src;
    req.len  = (uint32_t)len;
    return (int)amiga_sys5(39, 2, (long)(uintptr_t)&req, 0, 0);
}

