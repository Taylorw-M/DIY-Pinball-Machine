#!/usr/bin/env bash
set -eu
L="$(cd "${1:?Pass the LovyanGFX 1.2.7 checkout directory}/src" && pwd)"
tests="$(cd "$(dirname "$0")" && pwd)"
build="$(mktemp -d)"
trap 'rm -rf "$build"' EXIT
cd "$build"
gcc -O2 -DLGFX_LINUX_FB -I"$L" -c "$L"/lgfx/utility/*.c
g++ -std=gnu++17 -O2 -DLGFX_LINUX_FB -I"$L" -ffunction-sections -fdata-sections -fpermissive -c "$L"/lgfx/v1/{LGFX_Sprite,LGFXBase,lgfx_fonts,platforms/framebuffer/common,panel/Panel_Device,panel/Panel_FrameBufferBase,misc/*}.cpp
ar rcs lgfx.a *.o
g++ -std=gnu++17 -O2 -DLGFX_LINUX_FB -I"$L" -Wl,--gc-sections "$tests/render.cpp" lgfx.a -o check
./check
