# Ai-X Mac (`Ai XBench 64 v0.7` — Apple Silicon AArch64 Fork)

**Ai-X Mac** is the AArch64 / Apple Silicon (M4 / M5 / M6) fork of **KarlSheldon/AI-X** (`d44c0a8`). It shares the entire clean-room **Ai XBench 64 v0.7** / **Ai X Rom v.07** / **Ai X Shell** OS stack (Kickstart 40.68 / Workbench 40.42 compatibility) while replacing the x86_64 bootloader and low-level HAL with a freestanding AArch64 UEFI bootloader (`BOOTAA64.EFI`) and Apple Silicon-aware microkernel (`ukernel_arm64.elf`).

## Repository Relationship
- **Upstream (x86_64 PC / VirtualBox / QEMU):** `https://github.com/KarlSheldon/AI-X` (commit `d44c0a8`)
- **This Fork (AArch64 Apple Silicon / QEMU virt):** `https://github.com/KarlSheldon/Ai-X-Mac`

## Quick Start
1. **Build:**
   ```bash
   bash scripts/build_aix_mac.sh
   ```
2. **Test in QEMU AArch64 (`virt` + AAVMF):**
   ```bash
   qemu-system-aarch64 -M virt -cpu cortex-a76 -m 2048M -smp 2 \
     -bios /usr/share/qemu-efi-aarch64/QEMU_EFI.fd -device ramfb \
     -drive if=none,id=d0,format=raw,snapshot=on,file=build/aarch64-mac/Ai-X-Mac-UEFI-ARM64.img \
     -device virtio-blk-pci,drive=d0 -serial stdio
   ```
3. **Boot on M4 / M5 / M6 Mac:** See [docs/APPLE_SILICON_M4_M5_M6_BOOT.md](docs/APPLE_SILICON_M4_M5_M6_BOOT.md) for the `m1n1` → U-Boot UEFI → `BOOTAA64.EFI` chainload guide.

## Key Phase 1 Components
- `boot/efi/bootaa64.c` — PE32+ AArch64 UEFI bootloader (`BOOTAA64.EFI`) with ConsoleOutHandle GOP, FDT/DTB table lookup, PIE `R_AARCH64_RELATIVE` relocation, and D/I-cache flush.
- `host_ukernel/arch/aarch64/entry.S` — EL2→EL1h drop, FP/NEON enable, `VBAR_EL1`, 64 KiB boot stack, BSS zero.
- `host_ukernel/arch/aarch64/vectors.S` — 16-entry AArch64 exception vector table.
- `host_ukernel/arch/aarch64/platform_apple.c` — Clean-room FDT (`0xD00DFEED`) SoC detection (`t8132`, `t6040`/`t6041`, `t8142`/`t605`, generic `apple,*`, QEMU `virt`), **M4-safe `YIELD/NOP` idle** (no raw `WFI` crash), ARM Generic Timer, PL011 / Apple S5L UART, PSCI poweroff/reboot.
- `host_ukernel/arch/aarch64/mm_aarch64.c` — PMM bump allocator, 8 MiB early heap, DMA helper, UEFI-preserving identity-map stubs.
- `host_ukernel/drivers/arch_stubs_aarch64.c` — Driver registry glue + Phase 1 HAL banner.
- Shared unchanged modules verified on AArch64: `gop_fb.c`, `gpu_hw_common.c`, `wpa2.c` (IEEE 802.11i WPA/WPA2), `bluetooth.c` (L2CAP+HIDP), `x64_app_host.c`.

## Honest Status Note
Phase 1 is **verified in `qemu-system-aarch64 -M virt` (AAVMF)**. It has **not** yet been run on physical M4/M5/M6 silicon. Physical Mac internal storage (RTKit/ANS2 NVMe), SPI keyboard/trackpad, DWC3 USB-C, AGX GPU acceleration, vendor Wi-Fi/BT firmware, PSCI secondary cores, and attaching the pure-C11 MC68060 execution loop + `jit_arm64.c` belong to **Phase 2**.
