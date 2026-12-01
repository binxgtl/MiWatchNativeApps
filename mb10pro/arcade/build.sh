#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
SRC=mb10pro/arcade
OUT=$(realpath -m "$1")
mkdir -p "$OUT"
STAGE=$(mktemp -d)
trap 'rm -rf "$STAGE"' EXIT
mkdir -p "$STAGE/app/lua"
cp "$SRC/module.fprj" "$STAGE/"
cp "$SRC/app/lua/main.lua" "$STAGE/app/lua/"
python3 "$SRC/render_assets.py" "$STAGE"
CC=arm-none-eabi-gcc
FLAGS="-mcpu=cortex-m33 -mthumb -mfloat-abi=soft -ffreestanding -fno-common -fno-builtin -nostdlib -fno-jump-tables -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fno-tree-loop-distribute-patterns -fdata-sections -fno-function-sections -Os -I. -I$SRC -DMB10P_FW_VERSION=3201026 -Wall -Wextra -Werror"
objects=""
for unit in module chess games chess_ui blocks_ui dino_ui; do
    $CC $FLAGS -c "$SRC/$unit.c" -o "$STAGE/$unit.o"
    objects="$objects $STAGE/$unit.o"
done
ELF="$STAGE/app/lua/mb10p_arcade.elf"
$CC -mcpu=cortex-m33 -mthumb -mfloat-abi=soft -nostdlib -r -T mb10pro/mb10pro.ld -o "$ELF" $objects
arm-none-eabi-readelf -h "$ELF" | grep -q 'REL (Relocatable'
arm-none-eabi-readelf -h "$ELF" | grep -q 'Machine:.*ARM'
if test -n "$(arm-none-eabi-nm -u "$ELF")"; then
    arm-none-eabi-nm -u "$ELF"
    exit 1
fi
arm-none-eabi-readelf -r "$ELF" | awk '
    $3 ~ /^R_ARM_/ && $3 !~ /^R_ARM_(ABS32|TARGET1|THM_CALL|THM_JUMP24|REL32)$/ { print; bad=1 }
    END { exit bad }
'
luac5.4 -p "$SRC/app/lua/main.lua"
cp "$ELF" "$OUT/"
cp "$STAGE/images/preview.png" "$OUT/"
FACE="$OUT/wrist_arcade_193824677.face"
python3 tools/mb10p/face_pack.py "$STAGE" "$FACE" --id 193824677
python3 tools/mb10p/face_id.py check "$FACE" --id 193824677 --title 'Wrist Arcade'
(cd "$OUT" && sha256sum wrist_arcade_193824677.face mb10p_arcade.elf preview.png > SHA256SUMS)
