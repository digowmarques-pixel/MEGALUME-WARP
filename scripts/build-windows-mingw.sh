#!/bin/bash
# Cross-compiles lumen.exe for Windows x64 from Linux with MinGW-w64.
# Usage: scripts/build-windows-mingw.sh <ffmpeg-win64-shared-dir> <glfw-win64-bin-dir>
#   ffmpeg: https://github.com/BtbN/FFmpeg-Builds/releases (win64-lgpl-shared)
#   glfw:   https://github.com/glfw/glfw/releases (glfw-3.x.bin.WIN64.zip)
# The official Windows build is the MSVC + vcpkg one (README); this script is
# for testing on Linux / Wine and for quick packages.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
FF="$1"; GLFW="$2"
[ -d "$FF/include" ] && [ -d "$GLFW/include" ] || { echo "usage: $0 <ffmpeg-dir> <glfw-dir>"; exit 2; }
OUT="${OUT:-$ROOT/build-mingw}"
CXX=${CXX:-x86_64-w64-mingw32-g++-posix}
# ASIO output: ASIO_SDK=/path/to/ASIOSDK (licensed separately by Steinberg, never
# committed). Switching it on or off needs FORCE=1 (asio_out.cpp changes).
if [ -n "$ASIO_SDK" ]; then
  [ -f "$ASIO_SDK/common/asio.h" ] || { echo "ASIO_SDK: $ASIO_SDK/common/asio.h not found"; exit 2; }
  # The SDK's root too: from 2.3.5 its own files include "host/pc/asiolist.h".
  EXTRA_CXXFLAGS="$EXTRA_CXXFLAGS -DLUMEN_ASIO -I$ASIO_SDK -I$ASIO_SDK/common -I$ASIO_SDK/host -I$ASIO_SDK/host/pc"
fi
mkdir -p "$OUT/obj" "$OUT/Lumen"
CXXFLAGS="-std=c++20 -O2 -Wall -Wno-unused-parameter -DNOMINMAX -DWIN32_LEAN_AND_MEAN -DGLFW_INCLUDE_NONE -DLUMEN_VERSION=\"$(grep -oP 'project\(Lumen VERSION \K[0-9.]+' "$ROOT/CMakeLists.txt")\" \
  -I$ROOT/src -I$ROOT/third_party -I$ROOT/third_party/khr -I$ROOT/third_party/imgui -I$ROOT/third_party/imgui/backends \
  -I$FF/include -I$GLFW/include -I$ROOT/third_party/spout -I$ROOT/third_party/spout/shim \
  -D__WINDOWS_MM__ -DSPOUT_BUILD_STATIC -DIMGUI_USER_CONFIG=\"lumen_imconfig.h\" $EXTRA_CXXFLAGS"
SOURCES="$(cd "$ROOT" && ls src/*.cpp src/*/*.cpp) third_party/imgui/imgui.cpp third_party/imgui/imgui_draw.cpp \
  third_party/imgui/imgui_tables.cpp third_party/imgui/imgui_widgets.cpp third_party/imgui/imgui_demo.cpp \
  third_party/imgui/backends/imgui_impl_glfw.cpp third_party/imgui/backends/imgui_impl_opengl3.cpp \
  third_party/rtmidi/RtMidi.cpp $(cd "$ROOT" && ls third_party/spout/*.cpp) $EXTRA_SOURCES"
OBJS=""
pids=()
# Newest header: any change to a header rebuilds everything (simple and safe).
NEWEST_HEADER="$(find "$ROOT/src" "$ROOT/third_party" -name '*.h' -newer "$OUT/.stamp" 2>/dev/null | head -1)"
[ -f "$OUT/.stamp" ] || NEWEST_HEADER=yes
for s in $SOURCES; do
  o="$OUT/obj/$(echo "$s" | tr '/' '_').o"
  OBJS="$OBJS $o"
  if [ ! -f "$o" ] || [ "$ROOT/$s" -nt "$o" ] || [ -n "$FORCE" ] || [ -n "$NEWEST_HEADER" ]; then
    extra=""; case "$s" in third_party/spout/*) extra="-msse4.1 -w";; third_party/*) extra="-w";; esac
    $CXX $CXXFLAGS $extra -c "$ROOT/$s" -o "$o" &
    pids+=($!)
    if [ ${#pids[@]} -ge $(nproc) ]; then wait "${pids[0]}"; pids=("${pids[@]:1}"); fi
  fi
done
for p in "${pids[@]}"; do wait "$p"; done
touch "$OUT/.stamp"
if [ -n "$ASIO_SDK" ]; then
  for f in common/asio.cpp host/asiodrivers.cpp host/pc/asiolist.cpp; do
    o="$OUT/obj/asiosdk_$(basename "$f").o"
    $CXX -O2 -w -I"$ASIO_SDK" -I"$ASIO_SDK/common" -I"$ASIO_SDK/host" -I"$ASIO_SDK/host/pc" -c "$ASIO_SDK/$f" -o "$o"
    OBJS="$OBJS $o"
  done
fi
# Icon resource (Explorer, taskbar and the GLFW windows).
x86_64-w64-mingw32-windres --include-dir "$ROOT/assets" "$ROOT/src/lumen.rc" -O coff -o "$OUT/obj/lumen_rc.o"
OBJS="$OBJS $OUT/obj/lumen_rc.o"
LINK_LIBS=""
$CXX -o "$OUT/Lumen/lumen.exe" $OBJS -mwindows -static-libgcc -static-libstdc++ -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic \
  -L"$GLFW/lib-mingw-w64" -lglfw3 -L"$FF/lib" -lavformat -lavdevice -lavcodec -lswscale -lswresample -lavutil $EXTRA_LIBS \
  -lopengl32 -lgdi32 -lws2_32 -lcomdlg32 -lshell32 -lole32 -loleaut32 -lwinmm -luuid -lwinhttp \
  -ld3d11 -ldxgi -ld3d9 -lversion -lcomctl32 -lshlwapi -lpsapi
# Same program as a console application: shows the log live (diagnostics).
$CXX -o "$OUT/Lumen/lumen-console.exe" $OBJS -mconsole -static-libgcc -static-libstdc++ -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic \
  -L"$GLFW/lib-mingw-w64" -lglfw3 -L"$FF/lib" -lavformat -lavdevice -lavcodec -lswscale -lswresample -lavutil $EXTRA_LIBS \
  -lopengl32 -lgdi32 -lws2_32 -lcomdlg32 -lshell32 -lole32 -loleaut32 -lwinmm -luuid -lwinhttp \
  -ld3d11 -ldxgi -ld3d9 -lversion -lcomctl32 -lshlwapi -lpsapi
cp "$FF"/bin/*.dll "$OUT/Lumen/"
# The HAP converter runs ffmpeg in its own process (same LGPL build, same DLLs).
cp "$FF/bin/ffmpeg.exe" "$OUT/Lumen/"
# MinGW's pthread runtime (std::thread) when it is linked dynamically.
for d in /usr/x86_64-w64-mingw32/lib /usr/lib/gcc/x86_64-w64-mingw32/*-posix; do
  [ -f "$d/libwinpthread-1.dll" ] && cp "$d/libwinpthread-1.dll" "$OUT/Lumen/" && break
done
rm -rf "$OUT/Lumen/examples" "$OUT/Lumen/docs" "$OUT/Lumen/effects" && cp -r "$ROOT/examples" "$ROOT/docs" "$ROOT/effects" "$OUT/Lumen/"
cp "$ROOT/README.md" "$OUT/Lumen/"
# The "ASIO compatible" logo from the SDK is shown wherever ASIO is set up (Steinberg's terms).
rm -f "$OUT/Lumen/asio-logo.png"
[ -n "$ASIO_SDK" ] && cp "$ASIO_SDK/Steinberg ASIO Logo Artwork/ASIO-compatible-logo-Steinberg-TM-BW.png" "$OUT/Lumen/asio-logo.png"
# The internal ASIO build carries what it is (test only, not to be handed out, no self-update).
[ -n "$ASIO_SDK" ] && cp "$ROOT/assets/LEIA-ASIO.txt" "$OUT/Lumen/LEIA-ASIO.txt"
echo "built $OUT/Lumen/lumen.exe"
