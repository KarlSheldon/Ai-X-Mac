.section .text.entry, "ax"
.global ukernel_entry
.extern ukernel_main
.extern _bss_start
.extern _bss_end
.extern aarch64_vectors

/* void ukernel_entry(BootInfo *bi)  (x0 = BootInfo *) */
ukernel_entry:
    /* Mask DAIF interrupts */
    msr     daifset, #0xF

    /* Preserve BootInfo* in callee-saved x19 */
    mov     x19, x0

    /* If entered at EL2 (U-Boot / QEMU virt), drop cleanly to EL1h */
    mrs     x1, CurrentEL
    lsr     x1, x1, #2
    cmp     x1, #2
    b.ne    1f

    /* Enable EL1 AArch64 execution, disable EL2 traps for FP/SIMD */
    mov     x2, #(1 << 31)          /* HCR_EL2.RW = 1 (AArch64) */
    msr     hcr_el2, x2
    mrs     x2, cnthctl_el2
    orr     x2, x2, #3              /* Allow EL1 physical timer/counter */
    msr     cnthctl_el2, x2
    msr     cntvoff_el2, xzr
    mov     x2, #0x33FF
    msr     cptr_el2, x2
    mov     x2, #0x3C5              /* SPSR_EL2: EL1h, DAIF masked */
    msr     spsr_el2, x2
    adr     x2, 1f
    msr     elr_el2, x2
    eret

1:
    /* Enable FP/NEON in EL1 (CPACR_EL1.FPEN = 0b11) */
    mov     x2, #(3 << 20)
    msr     cpacr_el1, x2
    isb

    /* Install AArch64 exception vector table */
    adr     x2, aarch64_vectors
    msr     vbar_el1, x2
    isb

    /* Set 64 KiB aligned boot stack */
    adrp    x2, boot_stack_top
    add     x2, x2, :lo12:boot_stack_top
    mov     sp, x2

    /* Zero .bss */
    adrp    x3, _bss_start
    add     x3, x3, :lo12:_bss_start
    adrp    x4, _bss_end
    add     x4, x4, :lo12:_bss_end
2:
    cmp     x3, x4
    b.hs    3f
    str     xzr, [x3], #8
    b       2b

3:
    mov     x0, x19
    bl      ukernel_main

4:
    yield
    b       4b

.section .bss
.align 12
boot_stack:
    .space 65536
boot_stack_top:
