#!/usr/bin/env bash
# The Windows installer from Linux (Ubuntu 24.04): MinGW-w64 cross build (VST3) and NSIS.
#   sudo apt install g++-mingw-w64-x86-64-posix mingw-w64-tools nsis git
#   installer/windows/build_on_linux.sh /path/to/JUCE-8.0.4
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; JUCE_SRC="${1:?path to JUCE 8.0.4}"; WORK="${WORK:-/tmp/mirror-win}"; mkdir -p "$WORK"
VERSION="$(sed -n 's/^project(Mirror VERSION \([0-9.]*\)).*/\1/p' "$ROOT/CMakeLists.txt")"
if [ ! -d "$WORK/juce" ]; then cp -r "$JUCE_SRC" "$WORK/juce"; patch -p1 -s -d "$WORK/juce" < "$ROOT/cmake/juce8-mingw.patch"; fi
if [ ! -d "$WORK/mgw" ]; then git clone --depth 1 --filter=blob:none --sparse https://github.com/mingw-w64/mingw-w64.git "$WORK/mgw"; (cd "$WORK/mgw" && git sparse-checkout set mingw-w64-headers/include); fi
OV="$WORK/overlay"; mkdir -p "$OV"
for f in d2d1*.h dwrite*.h dcommon.h d2dbasetypes.h d2derr.h dxgi*.h dcomp*.h uiautomation*.h; do cp "$WORK"/mgw/mingw-w64-headers/include/$f "$OV/" 2>/dev/null || true; done
ln -sf /usr/x86_64-w64-mingw32/include/dbghelp.h "$OV/Dbghelp.h"
mkdir -p "$WORK/bin"; printf '#!/bin/sh\nexit 0\n' > "$WORK/bin/attrib"; chmod +x "$WORK/bin/attrib"; export PATH="$WORK/bin:$PATH"   # JUCE calls the Windows tool; the installer sets the attribute
cmake -S "$ROOT" -B "$WORK/build" -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/mingw-w64.cmake" -DJUCE_DIR="$WORK/juce" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-isystem $OV -include cstring -include cwchar -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -DNTDDI_VERSION=0x0A00000C -DJUCE_USE_WINDOWS_MEDIA_FORMAT=0 -Wno-cpp" \
  -DCMAKE_CXX_STANDARD_LIBRARIES="-ld2d1 -ldxgi -ldwrite -ld3d11 -ldcomp -ldwmapi -limm32 -lcomctl32 -lversion -lwinmm -lws2_32 -lshlwapi -lwininet -luuid -lole32 -loleaut32 -lrpcrt4 -lsetupapi -lshell32 -luser32 -lgdi32 -lcomdlg32 -ldxguid -luxtheme -lusp10 -ldbghelp -lcrypt32 -lwinhttp -lpropsys -lruntimeobject -lksuser -lopengl32 -lkernel32 -ladvapi32"
cmake --build "$WORK/build" -j"$(nproc)" --target Mirror_VST3 mirror_host_test mirror_film mirror_sound_test
D="$WORK/dist"; rm -rf "$D"; mkdir -p "$D/VST3"; A="$WORK/build/Mirror_artefacts/Release"
cp -r "$A/VST3/Mirror.vst3" "$D/VST3/"
x86_64-w64-mingw32-strip --strip-unneeded "$D/VST3/Mirror.vst3/Contents/x86_64-win/Mirror.vst3"
(cd "$ROOT/installer/windows" && makensis -V2 -DVERSION="$VERSION" -DDIST="$D" -DOUTFILE="$WORK/Mirror-$VERSION-Windows-Setup.exe" mirror.nsi)
echo "-> $WORK/Mirror-$VERSION-Windows-Setup.exe"
