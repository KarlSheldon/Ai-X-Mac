#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_DIR="${OUT_DIR:-$ROOT_DIR/build/aarch64-mac}"
OBJ_DIR="$OUT_DIR/obj"
ESP_DIR="$OUT_DIR/esp"
KICKSTART_DIR="${KICKSTART_DIR:-/home/antigravity/AmigaDev/build/linux-full}"

rm -rf "$OUT_DIR"
mkdir -p "$OBJ_DIR" "$ESP_DIR/EFI/BOOT" "$ESP_DIR/boot"

echo "[1/4] Building BOOTAA64.EFI (PE32+ ARM64 UEFI application)..."
clang \
    --target=aarch64-unknown-windows \
    -ffreestanding \
    -fshort-wchar \
    -fno-stack-protector \
    -fno-stack-check \
    -mno-outline-atomics \
    -O2 -Wall -Wextra \
    -I"$ROOT_DIR/boot/efi" \
    -I"$ROOT_DIR/host_ukernel/include" \
    -c "$ROOT_DIR/boot/efi/bootaa64.c" \
    -o "$OBJ_DIR/bootaa64.obj"

lld-link \
    /subsystem:efi_application \
    /entry:efi_main \
    /machine:arm64 \
    /nodefaultlib \
    /out:"$OUT_DIR/BOOTAA64.EFI" \
    "$OBJ_DIR/bootaa64.obj"

echo "[2/4] Building ukernel_arm64.elf (PIE ELF64 AArch64 microkernel)..."
CC_A64="aarch64-linux-gnu-gcc"
CFLAGS_A64=(
    -ffreestanding
    -fPIE
    -fno-stack-protector
    -fno-asynchronous-unwind-tables
    -fno-exceptions
    -mno-outline-atomics
    -mgeneral-regs-only
    -O2 -Wall
    -I"$ROOT_DIR/host_ukernel/include"
)

"$CC_A64" -c "$ROOT_DIR/host_ukernel/arch/aarch64/entry.S"   -o "$OBJ_DIR/entry.o"
"$CC_A64" -c "$ROOT_DIR/host_ukernel/arch/aarch64/vectors.S" -o "$OBJ_DIR/vectors.o"

SRCS=(
    host_ukernel/arch/aarch64/platform_apple.c
    host_ukernel/arch/aarch64/mm_aarch64.c
    host_ukernel/arch/x86_64/libk.c
    host_ukernel/drivers/arch_stubs_aarch64.c
    host_ukernel/drivers/gop_fb.c
    host_ukernel/drivers/gpu_hw_common.c
    host_ukernel/drivers/bluetooth.c
    host_ukernel/drivers/wpa2.c
    host_ukernel/drivers/wifi_drivers.c
    host_ukernel/drivers/mesa_x64_bridge.c
    host_ukernel/x64_app_host.c
    host_ukernel/ukernel_main.c
)

OBJS=("$OBJ_DIR/entry.o" "$OBJ_DIR/vectors.o")
for src in "${SRCS[@]}"; do
    obj="$OBJ_DIR/$(echo "$src" | tr '/.' '__').o"
    "$CC_A64" "${CFLAGS_A64[@]}" -c "$ROOT_DIR/$src" -o "$obj"
    OBJS+=("$obj")
done

ld.lld \
    -T "$ROOT_DIR/host_ukernel/linker_aarch64.ld" \
    -pie \
    --no-dynamic-linker \
    -Bsymbolic \
    -z norelro \
    --gc-sections \
    -o "$OUT_DIR/ukernel_arm64.elf" \
    "${OBJS[@]}"

echo "[3/4] Staging GPT + FAT32 UEFI disk image (Ai-X-Mac-UEFI-ARM64.img)..."
cp "$OUT_DIR/BOOTAA64.EFI" "$ESP_DIR/EFI/BOOT/BOOTAA64.EFI"
cp "$OUT_DIR/ukernel_arm64.elf" "$ESP_DIR/boot/ukernel_arm64.elf"

if [[ -f "$KICKSTART_DIR/kickstart31.rom" ]]; then
    cp "$KICKSTART_DIR/kickstart31.rom" "$ESP_DIR/boot/kickstart31.rom"
fi
if [[ -f "$KICKSTART_DIR/kickstart31_ext.rom" ]]; then
    cp "$KICKSTART_DIR/kickstart31_ext.rom" "$ESP_DIR/boot/kickstart31_ext.rom"
fi

IMG="$OUT_DIR/Ai-X-Mac-UEFI-ARM64.img"
PART_IMG="$OUT_DIR/esp_fat32.img"
IMG_MB=64
PART_START_LBA=2048
PART_END_LBA=$((IMG_MB * 2048 - 2048))
PART_SECTORS=$((PART_END_LBA - PART_START_LBA + 1))

truncate -s "$((PART_SECTORS * 512))" "$PART_IMG"
mkfs.fat -F 32 -n "AIXMAC" "$PART_IMG" >/dev/null
mmd -i "$PART_IMG" ::/EFI ::/EFI/BOOT ::/boot
mcopy -i "$PART_IMG" "$ESP_DIR/EFI/BOOT/BOOTAA64.EFI" ::/EFI/BOOT/BOOTAA64.EFI
mcopy -i "$PART_IMG" "$ESP_DIR/boot/ukernel_arm64.elf" ::/boot/ukernel_arm64.elf
if [[ -f "$ESP_DIR/boot/kickstart31.rom" ]]; then
    mcopy -i "$PART_IMG" "$ESP_DIR/boot/kickstart31.rom" ::/boot/kickstart31.rom
fi
if [[ -f "$ESP_DIR/boot/kickstart31_ext.rom" ]]; then
    mcopy -i "$PART_IMG" "$ESP_DIR/boot/kickstart31_ext.rom" ::/boot/kickstart31_ext.rom
fi

truncate -s "${IMG_MB}M" "$IMG"
sgdisk -Z "$IMG" >/dev/null
sgdisk -n 1:${PART_START_LBA}:${PART_END_LBA} -t 1:EF00 -c 1:"Ai-X Mac ESP" "$IMG" >/dev/null
dd if="$PART_IMG" of="$IMG" bs=512 seek="$PART_START_LBA" conv=notrunc status=none
rm -f "$PART_IMG"

echo "[4/4] Generating SHA-256 checksums..."
(cd "$OUT_DIR" && sha256sum BOOTAA64.EFI > BOOTAA64.EFI.sha256 && \
    sha256sum ukernel_arm64.elf > ukernel_arm64.elf.sha256 && \
    sha256sum Ai-X-Mac-UEFI-ARM64.img > Ai-X-Mac-UEFI-ARM64.img.sha256)

echo "=== BUILD COMPLETE ==="
ls -lh "$OUT_DIR/BOOTAA64.EFI" "$OUT_DIR/ukernel_arm64.elf" "$OUT_DIR/Ai-X-Mac-UEFI-ARM64.img"
cat "$OUT_DIR/BOOTAA64.EFI.sha256" "$OUT_DIR/ukernel_arm64.elf.sha256" "$OUT_DIR/Ai-X-Mac-UEFI-ARM64.img.sha256"
