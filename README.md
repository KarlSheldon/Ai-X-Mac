<p align="center">
  <img src="assets/branding/ami_x64_logo_tagline_cutout.png" alt="AmI x64 — Ami Compatible OS on X64 PC" width="420" />
</p>

# Ai-X Mac — AmI x64 v0.7 (Apple Silicon AArch64 Fork)

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

> **Source-Only GitHub Repository:** This repository contains **source code, headers, build scripts, and documentation only**. Prebuilt images (`Ai-X-Mac-UEFI-ARM64.img`, `BOOTAA64.EFI`, `ukernel_arm64.elf`, `Ai-X-Mac-src.tar.gz`) are published in the **Ai-X Mac** Google Drive folder.

**Ai-X Mac** is the AArch64 / Apple Silicon (**M4 / M5 / M6**) fork of **[KarlSheldon/AI-X](https://github.com/KarlSheldon/AI-X)**, synced with **AmI x64 v0.7** / **AmI x64 Rom v.07** / **AmI x64 Shell** (Kickstart `40.68` / Workbench `40.42` compatibility).

---

## Included Applications & Subsystems (Synced with Main `AmI x64`)

- **Core OS & Apple Silicon HAL:** `AmI x64 Rom v.07` (`BOOTAA64.EFI` + `ukernel_arm64.elf` Phase 1 HAL, M4-safe `YIELD/NOP` idle, ARM Generic Timer, PL011/S5L UART, PSCI poweroff/reboot, `gop_fb.c`, `gpu_hw_common.c`, IEEE 802.11i **WPA/WPA2**, **Bluetooth L2CAP+HIDP**, `x64_app_host.c`).
- **Desktop, Splash & Shell:** Centered **AmI x64** launch splash with stereo whoosh dissolve, 13-Theme Engine, 9 Icon Sets, `AmiDock`, `MagicMenu`, `TaskManager`, 16 Commodities, 30+ Prefs editors, **`toolbar.library` v47.1**, **`ribbon.library` v47.1**, **Enhanced Clipboard v47.2** (`CLIP:0..15`, `ClipManager`, `Clipboard Prefs`), **MS Core + Google Web Fonts** (`scripts/install_web_fonts.sh`), 107 AmigaDOS commands, GNU Coreutils 9.5, ARexx 1.15.
- **Suite & Productivity Apps:** **KarlSheldon Suite** (`AiWriter`, `AiPage`, `AiSheet`, `AmiGimp`, `AmigaBasic`, `ABasiC` w/ manuals & examples), **`Aerion Mail`** (from `hkdb/aerion`, OAuth2 Gmail/Contacts, `MAILTO:`), **`AmigaWeb 2.0`** (CSS3, MS Core Fonts preference, 13 upstream C libs, WebP/WebM/Wasm), **`AmI x64 Opus`**, **`AmI x64 Packer`**, `AminetSearch 1.0`, `AmiWork`, `AmigaFTP60`, `AmiTelnet`, `AmigaWebIRC`, `AmiJS`, `AmigaMarkdown`, `AmigaJSON`, `GDRIVE:`, `AmigaPDF 2.0`, `AmI x64 Help 1.0`.
- **Development, Graphics & Media:** GCC 13.3.0, `glibc 2.39`, `ncurses 6.5`, `git 2.47.1`, `AmI x64 GitHub`, `MEmacs`, `AmI x64 Dev 1.0`, `amigaconv`, `AmI x64 Asm 1.0`, Borland/Free Pascal, **Mesa 3D / OpenGL / Vulkan / WebGL / Warp3D**, **X11R7 / Wayland**, `cybergraphics.library` v52.0, **Roadshow/AmiTCP/Miami + AmiSSL v5**, **EA IFF 85**, **103** Aminet `.library` files, **68** `.device` drivers, **171** DataTypes (`v47.5`), Klatt-80 `narrator.device`, `BoingBall`, `BOBsDemo`, `PascalSprites`.

---

## Build Instructions

```bash
bash scripts/build_aix_mac.sh
```

See [`docs/APPLE_SILICON_M4_M5_M6_BOOT.md`](docs/APPLE_SILICON_M4_M5_M6_BOOT.md) for boot details on Apple Silicon M4/M5/M6 and QEMU AArch64.

---

## License & Acknowledgements

Licensed under the **GNU General Public License v3.0 (GPL-3.0)** — see [`LICENSE`](LICENSE).

All incorporated upstream software, libraries, fonts, and technical standards — including **KarlSheldon** suite apps (MIT), **AmigaWork** (MIT), **MuJS 1.3.12** (ISC), **Aerion** (`hkdb/aerion`), all 13 **AmigaWeb 2.0** C libraries, **GNU Toolchain/Userland**, **Google Web Fonts** (OFL/Apache-2.0), host-installed **Microsoft TrueType Core Fonts** (EULA, not in Git), **AmigaOS NDK 3.2R4**, and **EA IFF 85** — are fully acknowledged in [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

## AiProText

Included in `SYS:Apps`: a ProText-style editor (split screen, tab ruler, ribbon + toolbar, inline spell check, syntax highlighting, ARexx, .txt/.asc/.rtf/.doc, print layout). See `apps/suite/AiProText/docs/AiProText.md`. Inspired by Arnor ProText; no code copied.

## Host-Staged Aminet Applications (`SYS:AminetApps/`)

12 full m68k apps staged into individual hard-drive folders (22.09 MiB extracted, **0 B in ROM**, *not* committed to Git — fetch via `scripts/fetch_aminet_apps.py` or set `AMINET_APPS_DIR`): `AddBase`, `AmigaBase 2.6`, `AnalytiCalc 25.03B`, `FileX 2.7a`, `JanoEditor 1.01d`, `MCAmiga 1.1`, `Scout 3.6`, `AmigaMARK 1.1`, `MysticView 1.07`, `AmiDraw 0.04 beta`, `HippoPlayer 2.45`, and `AmiFire 0.9.704`.
