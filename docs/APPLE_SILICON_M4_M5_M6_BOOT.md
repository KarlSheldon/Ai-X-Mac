# Ai-X Mac — Apple Silicon (M4 / M5 / M6) Boot & Bring-Up Guide

> **Branding:** Ai-X Mac runs the **Ai XBench 64 v0.7** / **Ai X Rom v.07** / **Ai X Shell** platform (Kickstart 40.68 / Workbench 40.42 compatibility IDs preserved).
>
> **Current Status (Phase 1 — Honest Hardware Scope):**
> - Verified end-to-end in **`qemu-system-aarch64 -M virt` with AAVMF (EDK2 UEFI)** (`BOOTAA64.EFI` → PIE `ukernel_arm64.elf` → GOP framebuffer + PL011 serial + FDT probe + WPA2/BT/x64 bridge self-tests).
> - **Not yet tested on a physical M4 / M5 / M6 Mac.** Apple Silicon Macs require chaining through `m1n1` and U-Boot UEFI before `BOOTAA64.EFI` runs; see the Phase 1 vs Phase 2 table below for which hardware drivers are still pending.

---

## 1. Boot Chain Overview (Apple Silicon M4 / M5 / M6)

Apple Silicon Macs do **not** natively ship a PC UEFI firmware. Booting `Ai-X-Mac-UEFI-ARM64.img` on real hardware uses the open-source Apple Silicon chainload stack:

```
Apple iBoot (1TR paired stub OS)
  └─► m1n1 (stage 1 / stage 2 Mach-O boot object, sets up DTB & FB)
        └─► U-Boot (provides UEFI AArch64 + GOP framebuffer + FDT table)
              └─► \EFI\BOOT\BOOTAA64.EFI  (Ai-X Mac freestanding PE32+ loader)
                    └─► \boot\ukernel_arm64.elf (PIE ELF64 AArch64 microkernel)
                          └─► \boot\kickstart31.rom + kickstart31_ext.rom
```

### Critical M4 / M5 / M6 Silicon Note (Safe Idle)
Starting with Apple **M4 (`t8132`, `t6040`/`t6041`)**, mBoot locks the CPU core idle chicken bits. Executing a raw `WFI` instruction before full cpuidle state-save zeroes CPU register state and crashes the core.
- `host_ukernel/arch/aarch64/platform_apple.c` probes the Flattened Device Tree (`0xD00DFEED`) root `compatible` string.
- Whenever it matches `apple,t8132`, `apple,t6040`, `apple,t6041`, `apple,t8142`, `apple,t605`, or any generic `apple,` (covering M4 / M4 Pro / M4 Max / M5 / M6), **`arch_idle_pause()` uses `YIELD` + `NOP` instead of raw `WFI`**.

---

## 2. Supported Targets & Dual-Boot Preparation

| Target Mac Family | SoC `compatible` | Bootloader Path |
|---|---|---|
| Mac mini / MacBook Air / MBP **M4** | `apple,t8132` | Asahi Linux / Aurora Silicon (`m1n1` → U-Boot UEFI) |
| MacBook Pro / Mac mini / Studio **M4 Pro / Max** | `apple,t6040` / `apple,t6041` | Asahi Linux / Aurora Silicon (`m1n1` → U-Boot UEFI) |
| **M5** Series | `apple,t8142` / `apple,t605` | Aurora Silicon (`m1n1` → U-Boot UEFI) |
| **M6** Series (Mac mini / 14" MBP) | generic `apple,*` | Aurora Silicon (macOS 27.2+ required for 1TR stub) |
| **QEMU AArch64 `virt`** (CI / dev test) | `linux,dummy-virt` | `AAVMF` / `QEMU_EFI.fd` directly |

> **Important:** Leave macOS installed! Both Asahi Linux and Aurora Silicon shrink your APFS container safely and install a dedicated stub OS entry in Apple Silicon's 1TR boot picker (hold Power button at startup).

### Option A — Boot from USB-C Flash Drive (Recommended for Testing)
1. Flash `Ai-X-Mac-UEFI-ARM64.img` to a spare USB-C drive (double-check device name!):
   - **macOS:** `sudo dd if=Ai-X-Mac-UEFI-ARM64.img of=/dev/rdiskN bs=4m status=progress && sync`
   - **Linux:** `sudo dd if=Ai-X-Mac-UEFI-ARM64.img of=/dev/sdX bs=4M status=progress oflag=sync`
2. Verify checksum first: `sha256sum -c Ai-X-Mac-UEFI-ARM64.img.sha256`.
3. Shut down the Mac, hold the Power button until **"Loading startup options"** appears, select your **m1n1 / U-Boot UEFI** volume.
4. At the U-Boot prompt (or automatically if USB boot is enabled), U-Boot scans the GPT EFI System Partition (`EF00`, label `AIXMAC`) and launches `\EFI\BOOT\BOOTAA64.EFI`.
   - Manual U-Boot command if needed:
     ```text
     usb start
     load usb 0:1 ${loadaddr} /EFI/BOOT/BOOTAA64.EFI
     bootefi ${loadaddr}
     ```

### Option B — Copy Files onto Existing Asahi / Aurora ESP
Mount the existing U-Boot EFI System Partition and copy:
```text
EFI/BOOT/BOOTAA64.EFI       ->  EFI/AIXMAC/BOOTAA64.EFI   (or EFI/BOOT/BOOTAA64.EFI if dedicated)
boot/ukernel_arm64.elf      ->  boot/ukernel_arm64.elf
boot/kickstart31.rom        ->  boot/kickstart31.rom
boot/kickstart31_ext.rom    ->  boot/kickstart31_ext.rom
```
Then run `load nvme 0:N ${loadaddr} /EFI/AIXMAC/BOOTAA64.EFI && bootefi ${loadaddr}` in U-Boot.

---

## 3. Running in QEMU AArch64 (`virt` + AAVMF)

```bash
qemu-system-aarch64 \
  -M virt \
  -cpu cortex-a76 \
  -m 2048M \
  -smp 2 \
  -bios /usr/share/qemu-efi-aarch64/QEMU_EFI.fd \
  -device ramfb \
  -drive if=none,id=d0,format=raw,snapshot=on,file=build/aarch64-mac/Ai-X-Mac-UEFI-ARM64.img \
  -device virtio-blk-pci,drive=d0 \
  -serial stdio
```

Expected serial markers:
- `[EFI] ... Ai-X Mac (Ai XBench 64 v0.7) AArch64 UEFI Boot`
- `[EFI] FDT/DTB table: ...`
- `[EFI] GOP FB: ...`
- `[EFI] Kernel loaded at: ...`
- `[ARCH] AArch64 SoC: ...`
- `[WPA2] IEEE 802.11i self-test OK`
- `[BT] L2CAP+HIDP self-test OK`
- `[X64] Supervised host bridge ready: 4 native helpers`
- `[M68K] Ai-X Mac Phase 1 HAL ready on ...`

---

## 4. Building from Source (Linux Host)

Dependencies (Ubuntu 24.04): `clang`, `lld` (`lld-link`, `ld.lld`), `gcc-aarch64-linux-gnu`, `dosfstools` (`mkfs.fat`), `mtools`, `gdisk` (`sgdisk`).

```bash
# Uses prebuilt kickstart31*.rom from /home/antigravity/AmigaDev/build/linux-full by default
# Override via KICKSTART_DIR=/path/to/roms
bash scripts/build_aix_mac.sh
```

Outputs in `build/aarch64-mac/`:
- `BOOTAA64.EFI` (+ `.sha256`) — PE32+ ARM64 UEFI bootloader
- `ukernel_arm64.elf` (+ `.sha256`) — position-independent ELF64 AArch64 microkernel
- `Ai-X-Mac-UEFI-ARM64.img` (+ `.sha256`) — 64 MiB bootable GPT + FAT32 ESP image

---

## 5. Phase 1 vs Phase 2 Roadmap

| Subsystem | Phase 1 (Current — Complete) | Phase 2 (Planned) |
|---|---|---|
| UEFI Bootloader (`BOOTAA64.EFI`) | PE32+ ARM64, ConsoleOutHandle GOP, FDT/DTB GUID, PIE `R_AARCH64_RELATIVE`, D/I-cache flush | Optional boot menu + kernel args |
| AArch64 Entry & Vectors | EL2→EL1h drop, FP/NEON enable, `VBAR_EL1`, 64 KiB stack, BSS zero | Full GICv3 / Apple AIC IRQ routing |
| SoC & Idle Safety | FDT probe (`t8132`, `t604x`, `t8142`, `t605`, generic `apple,*`), M4-safe `YIELD/NOP` idle | cpuidle deep states |
| Display / Console | UEFI GOP framebuffer + PL011 / Apple S5L UART | Apple DCP / AGX hardware acceleration |
| Crypto / Wireless / BT | Clean-room IEEE 802.11i WPA/WPA2 + L2CAP/HIDP Bluetooth + x64 bridge self-tests | Vendor Wi-Fi/BT firmware loading (BRCM/Apple) |
| MC68060 Execution | Kickstart ROMs loaded into RAM; Phase 1 HAL banner verified | Hook pure-C11 MC68060 interpreter loop + `jit_arm64.c` |
| Internal Storage & HID | Registry glue ready (`uk_blk`, `hid_*`) | Apple RTKit/ANS2 NVMe, DWC3 USB-C, SPI keyboard/trackpad |
| SMP | Boot core active | Secondary P/E core bring-up via PSCI |
