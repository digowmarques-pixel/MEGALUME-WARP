#!/bin/bash
# Prepares a Linux machine (Ubuntu / Debian, or a Claude Code cloud session) to
# build and test Lumen from scratch: the Linux build and tests, the Windows .exe
# (MinGW), the installer (NSIS) and a quick check of the .exe under Wine.
#
#   bash scripts/setup-build-env.sh [folder]      (default: ~/winsdk)
#
# It downloads the Windows FFmpeg and GLFW into that folder and prints the
# build commands. SKIP_APT=1 skips installing the system packages.
# The Steinberg ASIO SDK (only for the internal ASIO build) is not downloaded:
# its licence has to be accepted on steinberg.net (see the end).
set -e
DIR="${1:-$HOME/winsdk}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"

if [ "${SKIP_APT:-0}" != 1 ]; then
  SUDO=""
  [ "$(id -u)" = 0 ] || SUDO=sudo
  $SUDO apt-get update -q
  $SUDO apt-get install -y -q --no-install-recommends build-essential cmake pkg-config curl unzip zip python3 \
    libglfw3-dev libavcodec-dev libavformat-dev libswscale-dev libswresample-dev libavdevice-dev libavutil-dev \
    libasound2-dev libgl1-mesa-dev libgl1-mesa-dri mingw-w64 nsis
  # For testing only (the Windows .exe under Wine, the interface under a virtual screen).
  $SUDO apt-get install -y -q --no-install-recommends wine64 xvfb xdotool ffmpeg || echo "(wine/xvfb not installed: only needed for tests)"
fi

mkdir -p "$DIR"
cd "$DIR"

# GLFW 3.4 for Windows (64-bit, MinGW libraries inside).
if [ ! -d glfw-3.4.bin.WIN64 ]; then
  curl -fsSL -o glfw.zip https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.bin.WIN64.zip
  unzip -q -o glfw.zip
fi

# FFmpeg for Windows (LGPL, shared DLLs) from BtbN. Lumen is built and tested
# with the 8.1 series; if it is no longer offered, the newest series is taken
# (then build and test carefully: a new major version can change the API).
if ! ls -d ffmpeg-*-win64-lgpl-shared-* >/dev/null 2>&1; then
  URL=https://github.com/BtbN/FFmpeg-Builds/releases/download/latest/ffmpeg-n8.1-latest-win64-lgpl-shared-8.1.zip
  if ! curl -fsSL -o ffmpeg.zip "$URL"; then
    # 8.1 no longer offered: the newest series in BtbN's "latest" release.
    URL=$(curl -fsSL https://api.github.com/repos/BtbN/FFmpeg-Builds/releases/latest | python3 -c '
import json, re, sys
try:
    assets = [a["browser_download_url"] for a in json.load(sys.stdin).get("assets", [])]
except ValueError:
    assets = []
pat = re.compile(r"ffmpeg-n([0-9.]+)-latest-win64-lgpl-shared-[0-9.]+\.zip$")
found = [(tuple(int(x) for x in pat.search(u).group(1).split(".")), u) for u in assets if pat.search(u)]
print(max(found)[1] if found else "")' || true)
    if [ -z "$URL" ]; then
      echo "Could not download the Windows FFmpeg. Get the newest *win64-lgpl-shared*.zip from"
      echo "https://github.com/BtbN/FFmpeg-Builds/releases and unzip it into $DIR, then run this again."
      exit 1
    fi
    echo "NOTE: FFmpeg 8.1 is no longer offered; using $(basename "$URL") (build and test carefully)."
    curl -fsSL -o ffmpeg.zip "$URL"
  fi
  unzip -q -o ffmpeg.zip
fi

FF="$(ls -d "$DIR"/ffmpeg-*-win64-lgpl-shared-* | head -1)"
GL="$DIR/glfw-3.4.bin.WIN64"
cat <<EOF

Ready.
  FFmpeg (Windows): $FF
  GLFW   (Windows): $GL

Linux build and tests:
  cd $ROOT && cmake -S . -B build && cmake --build build -j && ./build/lumen_tests && bash scripts/test-integration.sh

Windows .exe (public, without ASIO):
  cd $ROOT && FORCE=1 bash scripts/build-windows-mingw.sh "$FF" "$GL"

Internal ASIO build (needs the Steinberg ASIO SDK, see below):
  cd $ROOT && FORCE=1 OUT=$ROOT/build-mingw-asio ASIO_SDK=$DIR/ASIOSDK bash scripts/build-windows-mingw.sh "$FF" "$GL"

Installer:
  cd $ROOT/installer && makensis -DVERSION=<version> -DSRCDIR=../build-mingw/Lumen -DOUTFILE=../Lumen-<version>-setup.exe lumen.nsi

ASIO SDK (only for the internal build): download it from https://www.steinberg.net/asiosdk
(accept Steinberg's licence) and unzip it so that $DIR/ASIOSDK/common/asio.h exists.
It must never be committed to the repository.
EOF
