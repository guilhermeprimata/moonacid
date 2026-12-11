#!/bin/sh
# Build MOONACID Firmware for M-VAVE FM-1 (build/moonacid.fwsc) - NEVER flashes hardware
set -e

TC="${JIELI_TOOLCHAIN:?JIELI_TOOLCHAIN must point at the JieLi Linux x86-64 toolchain}"
SDK="${AC79_SDK:?AC79_SDK must point at the JieLi AC79 SDK checkout}"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BSP="$ROOT/third_party/felucca-bsp"
OUT="$ROOT/build/fm1"
rm -rf "$OUT"
mkdir -p "$OUT"

CC="$TC/pi32v2/bin/clang -target pi32v2"
CFLAGS_CORE="-Os -mfprev1 -DMNA_TARGET_FM1=1 -std=c11 -ffunction-sections -fno-builtin -Wall -Wextra -Werror"
CFLAGS_HAL="-Os -mfprev1 -DMNA_TARGET_FM1=1 -std=c11 -ffunction-sections -fno-builtin -Wall -Wextra -Wno-unused-function"
INC="-I$ROOT/platform/fm1/include -I$ROOT/core/include -I$ROOT/core/dsp -I$ROOT/core/ui -I$ROOT/hal"

echo "[1/5] Assembling BSP startup & IRQ vectors..."
$CC -c "$BSP/chip/crt0.S" -o "$OUT/crt0.o"
$CC -c "$BSP/chip/fm1_vec.S" -o "$OUT/vec.o"
$CC -c "$BSP/chip/fm1_isr.S" -o "$OUT/isr.o"

OBJS="$OUT/crt0.o $OUT/vec.o $OUT/isr.o"

echo "[2/5] Compiling portable mna_core & freestanding math..."
for src in $(find "$ROOT/core" -name '*.c' | sort); do
    obj="$OUT/$(basename "$src" .c).o"
    $CC $CFLAGS_CORE $INC -c "$src" -o "$obj"
    OBJS="$OBJS $obj"
done

$CC $CFLAGS_CORE $INC -c "$ROOT/platform/fm1/fm1_libc_math.c" -o "$OUT/fm1_libc_math.o"
$CC $CFLAGS_HAL  $INC -I"$BSP/chip" -I"$BSP/boards/fm1" -c "$ROOT/platform/fm1/mna_hal_fm1.c" -o "$OUT/mna_hal_fm1.o"
$CC $CFLAGS_CORE $INC -c "$ROOT/platform/fm1/main_fm1.c" -o "$OUT/main_fm1.o"
OBJS="$OBJS $OUT/fm1_libc_math.o $OUT/mna_hal_fm1.o $OUT/main_fm1.o"

echo "[3/5] Linking moonacid.elf..."
"$TC/pi32v2/bin/ld" --gc-sections -e _start -T "$ROOT/platform/fm1/app.ld" $OBJS -o "$OUT/moonacid.elf"
"$TC/common/bin/objdump" -h "$OUT/moonacid.elf"

"$TC/common/bin/objcopy" -O binary -j .text     "$OUT/moonacid.elf" "$OUT/text.bin"
"$TC/common/bin/objcopy" -O binary -j .data     "$OUT/moonacid.elf" "$OUT/data.bin"
"$TC/common/bin/objcopy" -O binary -j .ram_text "$OUT/moonacid.elf" "$OUT/rt.bin"

python3 - "$TC" "$OUT" "$OUT/moonacid.bin" <<'PY'
import re, subprocess, sys
tc, out, dest = sys.argv[1:]
syms = subprocess.run([f"{tc}/common/bin/objdump", "-t", f"{out}/moonacid.elf"], capture_output=True, text=True, check=True).stdout
load = int(re.search(r"^([0-9a-f]+) .*\s_data_load$", syms, re.M).group(1), 16)
rt_load = int(re.search(r"^([0-9a-f]+) .*\s_rt_load$", syms, re.M).group(1), 16)
start = int(re.search(r"^([0-9a-f]+) .*\s_start$", syms, re.M).group(1), 16)
assert start == 0x02000120, f"unexpected _start: {hex(start)}"
img = bytearray(open(f"{out}/text.bin", "rb").read())
data = open(f"{out}/data.bin", "rb").read()
rt = open(f"{out}/rt.bin", "rb").read()
for at, part in sorted([(rt_load, rt), (load, data)]):
    if part:
        assert at - 0x02000120 >= len(img), f"sections overlap at {hex(at)} vs {len(img)}"
        img += b"\xff" * (at - 0x02000120 - len(img)) + part
img += b"\xff" * (-len(img) % 4)
open(dest, "wb").write(img)
print(f"moonacid.bin: {len(img)} bytes (slot max 581564 bytes)")
PY

echo "[4/5] Building felucca-bsp update loader (ota.bin)..."
$CC -c "$BSP/loader/crt0_ldr.S" -o "$OUT/crt0_ldr.o"
$CC -Os -ffunction-sections -fno-builtin -Wall -Wno-unused-function \
    -I"$BSP/chip" -I"$BSP/boards/fm1" -I"$BSP/loader" \
    -c "$BSP/loader/loader.c" -o "$OUT/loader.o"
"$TC/pi32v2/bin/ld" --gc-sections -e _start -T "$BSP/loader/loader.ld" \
    "$OUT/crt0_ldr.o" "$OUT/loader.o" -o "$OUT/loader.elf"
"$TC/common/bin/objcopy" -O binary -j .text "$OUT/loader.elf" "$OUT/ota.bin"

echo "[5/5] Packaging build/moonacid.fwsc..."
AC79_SDK="$SDK" python3 "$BSP/tools/fm1pkg.py" \
    "$OUT/moonacid.bin" "$OUT/ota.bin" "$ROOT/build/moonacid.fwsc" \
    --product FM-1_701
cp "$OUT/moonacid.bin" "$ROOT/build/moonacid.bin"
(cd "$ROOT/build" && sha256sum moonacid.fwsc > moonacid.fwsc.sha256)
ls -lh "$ROOT/build/moonacid.fwsc" "$ROOT/build/moonacid.bin"
cat "$ROOT/build/moonacid.fwsc.sha256"
echo "FM-1 build complete: build/moonacid.fwsc"
