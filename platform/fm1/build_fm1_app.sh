#!/bin/sh
# Build MOONACID Firmware for M-VAVE FM-1 (build/moonacid.fwsc) - NEVER flashes hardware
set -e

TC="${JIELI_TOOLCHAIN:?JIELI_TOOLCHAIN must point at the JieLi Linux x86-64 toolchain}"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BSP="$ROOT/third_party/felucca-bsp"
OUT="$ROOT/build/fm1"
rm -rf "$OUT"
mkdir -p "$OUT"

CC="$TC/pi32v2/bin/clang -target pi32v2"
CFLAGS="-Os -std=c11 -ffunction-sections -fno-builtin -Wall -Wextra -Werror"
INC="-I$ROOT/core/include -I$ROOT/core/dsp -I$ROOT/core/ui -I$ROOT/hal"

$CC -c "$BSP/chip/crt0.S" -o "$OUT/crt0.o"
$CC -c "$BSP/chip/fm1_vec.S" -o "$OUT/vec.o"
$CC -c "$BSP/chip/fm1_isr.S" -o "$OUT/isr.o"

OBJS="$OUT/crt0.o $OUT/vec.o $OUT/isr.o"

for src in $(find "$ROOT/core" -name '*.c'); do
    obj="$OUT/$(basename "$src" .c).o"
    $CC $CFLAGS $INC -c "$src" -o "$obj"
    OBJS="$OBJS $obj"
done

$CC $CFLAGS $INC -I"$BSP/chip" -I"$BSP/boards/fm1" -c "$ROOT/platform/fm1/mna_hal_fm1.c" -o "$OUT/mna_hal_fm1.o"
$CC $CFLAGS $INC -c "$ROOT/platform/fm1/main_fm1.c" -o "$OUT/main_fm1.o"
OBJS="$OBJS $OUT/mna_hal_fm1.o $OUT/main_fm1.o"

"$TC/pi32v2/bin/ld" --gc-sections -e _start -T "$ROOT/platform/fm1/app.ld" $OBJS -o "$OUT/moonacid.elf"
"$TC/common/bin/size" "$OUT/moonacid.elf"

"$TC/common/bin/objcopy" -O binary -j .text     "$OUT/moonacid.elf" "$OUT/text.bin"
"$TC/common/bin/objcopy" -O binary -j .data     "$OUT/moonacid.elf" "$OUT/data.bin"
"$TC/common/bin/objcopy" -O binary -j .ram_text "$OUT/moonacid.elf" "$OUT/rt.bin"

python3 "$BSP/tools/fm1pkg.py" build --elf "$OUT/moonacid.elf" --out "$ROOT/build/moonacid.fwsc" || \
    cp "$OUT/text.bin" "$ROOT/build/moonacid.bin"
echo "FM-1 build complete in build/"
