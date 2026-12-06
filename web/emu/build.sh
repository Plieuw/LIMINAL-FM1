#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The browser version: web/emu/emu.c (the firmware's sources) to build/emu/emu.wasm.
#   sh web/emu/build.sh        (clang with the wasm32 target, wasm-ld: Debian's clang + lld; a local zig works too)
set -e
cd "$(dirname "$0")/../.."
if [ ! -f build/gen/ui_fonts.h ]; then           # the generated font / palette headers (as ./build.sh makes them)
    mkdir -p build/gen
    python3 tools/gen_aa_font.py build/gen/ui_fonts.h --preset inter-tight >/dev/null
    python3 tools/gen_ui_palettes.py build/gen/ui_palettes.h >/dev/null
fi
mkdir -p build/emu
VER=${FELUCCA_VERSION:-web}
SRC=web/emu/emu.c
FLAGS="-O2 -nostdlib -ffreestanding -fno-builtin -Ibuild/gen -DFELUCCA_VERSION=\"$VER\" -Wall -Wno-unused-function -Wno-unused-variable"

if command -v zig >/dev/null 2>&1 && ! command -v wasm-ld >/dev/null 2>&1; then
    # zig's own compiler and linker (a development machine without clang/lld): one step
    zig cc -target wasm32-freestanding $FLAGS -Wl,--no-entry -Wl,-z,stack-size=262144 \
        "$SRC" -o build/emu/emu.wasm
else
    CC=${CC:-clang}
    LD=$(command -v wasm-ld || ls /usr/bin/wasm-ld-* /usr/lib/llvm-*/bin/wasm-ld 2>/dev/null | head -n 1)
    [ -n "$LD" ] || { echo "web/emu/build.sh: no wasm-ld (apt install lld)"; exit 1; }
    # shellcheck disable=SC2086
    $CC --target=wasm32 $FLAGS -c "$SRC" -o build/emu/emu.o
    "$LD" --no-entry --allow-undefined -z stack-size=262144 --strip-all build/emu/emu.o -o build/emu/emu.wasm
fi
echo "emu: build/emu/emu.wasm ($(wc -c < build/emu/emu.wasm) B)"
