#!/bin/bash
# Builds the public Windows packages of the current version (MinGW, no ASIO):
#   Lumen-V-instalador.zip               the installer (Lumen-V-setup.exe inside)
#   Lumen-V-windows-x64.zip              the same program, without installing
#   Lumen-gerador-de-licencas-V.zip      lumen-keygen.exe (the author's tool) + LEIA-LICENCAS.txt
#   Lumen-V-setup.exe + lumen-update.json  for Lumen's automatic update (Ajuda → Atualizações):
#                                        the installer, and its version, address, size and SHA-512
#
#   bash scripts/package-windows-release.sh [winsdk-folder] [output-folder]
#
# winsdk-folder: where scripts/setup-build-env.sh put the Windows FFmpeg and GLFW
# (default ~/winsdk). Output: dist/ in the repository unless given.
# The release workflow (.github/workflows/release.yml) runs this on GitHub.
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SDK="${1:-$HOME/winsdk}"
DIST="${2:-$ROOT/dist}"
mkdir -p "$DIST"
DIST="$(cd "$DIST" && pwd)"
V="$(grep -oP 'project\(Lumen VERSION \K[0-9.]+' "$ROOT/CMakeLists.txt")"
FF="$(ls -d "$SDK"/ffmpeg-*-win64-lgpl-shared-* 2>/dev/null | head -1)"
GL="$SDK/glfw-3.4.bin.WIN64"
[ -n "$FF" ] && [ -d "$GL" ] || { echo "FFmpeg/GLFW for Windows not found in $SDK: run scripts/setup-build-env.sh first"; exit 2; }
CXX=${CXX:-x86_64-w64-mingw32-g++-posix}
echo "== Lumen $V"

# 1. Lumen (public: never with ASIO).
unset ASIO_SDK
FORCE=1 OUT="$ROOT/build-mingw" bash "$ROOT/scripts/build-windows-mingw.sh" "$FF" "$GL"
PKG="$ROOT/build-mingw/Lumen"
mkdir -p "$PKG/docs"
cp "$ROOT"/docs/*.md "$PKG/docs/"
cp "$ROOT/README.md" "$PKG/"
rm -f "$PKG/lumen-keygen.exe" "$PKG/LEIA-ASIO.txt"
if find "$PKG" -iname '*chave-privada*' -o -iname '*.lumenlic' -o -iname 'licencas-emitidas.csv' | grep -q .; then
  echo "A private licence file is inside the package: stopping."; exit 1
fi
strings "$PKG/lumen.exe" | grep -q "$V" || { echo "lumen.exe does not carry version $V"; exit 1; }
rm -f "$DIST/Lumen-$V-windows-x64.zip"
(cd "$ROOT/build-mingw" && zip -qr "$DIST/Lumen-$V-windows-x64.zip" Lumen)

# 2. Installer, zipped (a bare .exe cannot always be downloaded by hand); the
#    bare one stays for the automatic update, with its manifest. The address is
#    the release the workflow publishes (REPO: owner/name on GitHub).
(cd "$ROOT/installer" && makensis -V2 -DVERSION="$V" -DSRCDIR=../build-mingw/Lumen -DOUTFILE="$DIST/Lumen-$V-setup.exe" lumen.nsi)
rm -f "$DIST/Lumen-$V-instalador.zip"
(cd "$DIST" && zip -q "Lumen-$V-instalador.zip" "Lumen-$V-setup.exe")
REPO="${REPO:-digowmarques-pixel/MEGALUME-WARP}"
# What changed: this version's entry in the ROADMAP, as plain text.
awk -v h="## ✅ v$V" 'index($0, h) == 1 { on = 1; next } on && /^## / { exit } on' "$ROOT/docs/ROADMAP.md" \
  | sed -e 's/\*\*//g' -e 's/`//g' > "$DIST/notes.txt"
python3 -I - "$DIST/Lumen-$V-setup.exe" "$V" "https://github.com/$REPO/releases/download/v$V/Lumen-$V-setup.exe" \
  "$DIST/notes.txt" "$DIST/lumen-update.json" <<'PY'
import hashlib, json, os, sys
setup, version, url, notes, out = sys.argv[1:6]
data = open(setup, "rb").read()
# One line per item: the ROADMAP's wrapped lines are joined (the window wraps them).
items = []
for line in open(notes, encoding="utf-8").read().splitlines():
    if line.startswith("  ") and items:
        items[-1] += " " + line.strip()
    elif line.strip():
        items.append(line.strip())
manifest = {"version": version, "url": url, "sha512": hashlib.sha512(data).hexdigest(), "size": len(data),
            "notes": "\n".join(items)}
with open(out, "w", encoding="utf-8") as f:
    json.dump(manifest, f, ensure_ascii=False, indent=2)
    f.write("\n")
PY
rm -f "$DIST/notes.txt"

# 3. Licence generator: one .exe, no DLLs (static), console program. It carries
#    no key: it reads lumen-chave-privada.txt placed next to it.
KG="$ROOT/build-mingw/keygen/Lumen-gerador-de-licencas"
rm -rf "$ROOT/build-mingw/keygen"
mkdir -p "$KG"
$CXX -std=c++20 -O2 -Wall -Wno-unused-parameter -DNOMINMAX -DWIN32_LEAN_AND_MEAN \
  -I"$ROOT/src" -I"$ROOT/third_party" \
  "$ROOT/tools/lumen-keygen.cpp" "$ROOT/src/core/license.cpp" "$ROOT/src/core/crypto.cpp" \
  "$ROOT/src/core/crypto_ed25519.cpp" "$ROOT/src/core/md5.cpp" "$ROOT/src/core/machine_settings.cpp" \
  "$ROOT/src/platform/platform.cpp" \
  -o "$KG/lumen-keygen.exe" -static -lbcrypt -lshell32 -lcomdlg32 -lole32 -luuid
cp "$ROOT/tools/LEIA-LICENCAS.txt" "$KG/"
rm -f "$DIST/Lumen-gerador-de-licencas-$V.zip"
(cd "$ROOT/build-mingw/keygen" && zip -qr "$DIST/Lumen-gerador-de-licencas-$V.zip" Lumen-gerador-de-licencas)

ls -la "$DIST"
