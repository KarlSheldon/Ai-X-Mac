# Ai-X Mac — Ai XBench 64 v0.7 (Apple Silicon AArch64 Fork)

> **Source-Only GitHub Repository:** This repository contains **source code, headers, build scripts, and documentation only**. Prebuilt images (`Ai-X-Mac-UEFI-ARM64.img`, `BOOTAA64.EFI`, `ukernel_arm64.elf`, `Ai-X-Mac-src.tar.gz`) are published in the **Ai-X Mac** Google Drive folder.

**Ai-X Mac** is the AArch64 / Apple Silicon (**M4 / M5 / M6**) fork of **[KarlSheldon/AI-X](https://github.com/KarlSheldon/AI-X)**, synced with the latest **Ai XBench 64 v0.7** / **Ai X Rom v.07** / **Ai X Shell** codebase (Kickstart `40.68` / Workbench `40.42` compatibility).

---

## Included Applications & Subsystems (Synced with Main X64)

- **Core OS & Shared Drivers:** `Ai X Rom v.07` (AArch64 UEFI `BOOTAA64.EFI` + `ukernel_arm64.elf` Phase 1 HAL, M4-safe `YIELD/NOP` idle, ARM Generic Timer, PL011/S5L UART, PSCI poweroff/reboot, `gop_fb.c`, `gpu_hw_common.c`, IEEE 802.11i **WPA/WPA2**, **Bluetooth L2CAP+HIDP**, `x64_app_host.c`).
- **Desktop & Shell (Shared OS Tree):** 13-Theme Live Engine, 9 Icon Sets, `AmiDock`, `MagicMenu`, `TaskManager`, 16 Commodities, 29+ Prefs editors (`DownloadsPrefs`, `DeviceSetup`, `Network`, `Bluetooth`, `Joypad`, `Shares`, `GDrivePrefs`), `toolbar.library` v47.1, 107 AmigaDOS commands, ARexx 1.15.
- **Web, Internet & Productivity:** **`AmigaWeb 2.0`** (CSS2.1/3 engine, IFC/Flex/Grid/Float/2-pass Table, lazy 8-face FreeType, `aw_fast_ascii.h`, GIF/BMP/ICO/`data:image/`, HTTP/1.1 keep-alive, QuickJS/Wasm3/Lua 5.4), `AminetSearch 1.0`, `AmiWork`, `AmigaFTP60`, `AmiTelnet`, `AmigaWebIRC`, `AmiJS`, `AmigaMarkdown`, `AmigaJSON`, `GDRIVE:`, **`AmigaPDF 2.0`**, **`AiXHelp 1.0`**.
- **Development, Speech & Demos:** GCC 13.3.0 (C/C++/Fortran/Obj-C/Obj-C++, **128/128** POSIX/glibc compliance), `AiXDev 1.0` + `amigaconv` (7 legacy toolchains), **`AiXAsm 1.0`**, Borland/Free Pascal (`bpc`/`BP7IDE`), NDK 3.2R4, **25** Aminet `.library` ports (incl. `wbstart`, `mpega`, StormMesa `agl`/`aglu`/`aglut`, `Listtree.mcc`), **Klatt-80 5-formant** `narrator.device` / `SPEAK:` / `Say`, `MultiView` + 120 DataTypes (upgraded Web DataTypes), `BoingBall`, `BOBsDemo`, `PascalSprites`.

---

## Building from Source (Ubuntu 24.04 / Linux)

### 1. Install Cross-Build Dependencies
```bash
sudo apt-get update && sudo apt-get install -y \
  clang lld gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu \
  mtools dosfstools gdisk qemu-system-aarch64 qemu-efi-aarch64
```

### 2. Build `BOOTAA64.EFI`, `ukernel_arm64.elf` & `Ai-X-Mac-UEFI-ARM64.img`
```bash
git clone https://github.com/KarlSheldon/Ai-X-Mac.git
cd Ai-X-Mac
bash scripts/build_aix_mac.sh
```
*(Optional: set `KICKSTART_DIR=/path/to/roms` if `kickstart31.rom` and `kickstart31_ext.rom` are not in `/home/antigravity/AmigaDev/build/linux-full`.)*

### 3. Test in QEMU AArch64 (`virt` + AAVMF)
```bash
qemu-system-aarch64 -M virt -cpu cortex-a76 -m 2048M -smp 2 \
  -bios /usr/share/qemu-efi-aarch64/QEMU_EFI.fd -device ramfb \
  -drive if=none,id=d0,format=raw,snapshot=on,file=build/aarch64-mac/Ai-X-Mac-UEFI-ARM64.img \
  -device virtio-blk-pci,drive=d0 -serial stdio
```

### 4. Booting on Apple Silicon (M4 / M5 / M6)
See [`docs/APPLE_SILICON_M4_M5_M6_BOOT.md`](docs/APPLE_SILICON_M4_M5_M6_BOOT.md) for the `m1n1` → U-Boot UEFI → `BOOTAA64.EFI` chainload guide and Phase 2 hardware roadmap.

## Honest Status
Phase 1 is **live-verified in `qemu-system-aarch64 -M virt` (AAVMF)**. It has not yet been tested on physical M4/M5/M6 silicon. See [`README_AI_X_MAC.md`](README_AI_X_MAC.md) and [`docs/pdf/`](docs/pdf/) for full manuals.
