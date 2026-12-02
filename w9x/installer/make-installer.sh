#!/bin/bash
# Package a built tree into the Windows 9x installer and a zip.
#   make-installer.sh <objdir> <unicows.dll> <outdir>
# Run "./mach package" first.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
OBJ=$1; UNICOWS=$2; OUT=$3
[ -n "$OUT" ] || { echo "usage: $0 <objdir> <unicows.dll> <outdir>"; exit 1; }
SRC=$(cd "$HERE/../.." && pwd)
VER=$(sed -n 's/^Version=//p' "$OBJ/dist/bin/application.ini" | tr -d '\r')
PKG=$(ls "$OBJ"/dist/palemoon-*.win32.7z | head -1)
W=$(mktemp -d)
7z x -y -o"$W" "$PKG" > /dev/null
mv "$W/palemoon" "$W/newmoon"
cp "$UNICOWS" "$W/newmoon/unicows.dll"
sed 's/$/\r/' "$HERE/README-W9X.TXT" > "$W/newmoon/README-W9X.TXT"
{ cat "$HERE/license-header.txt"; echo; cat "$SRC/nsprpub/LICENSE"; } | sed 's/$/\r/' > "$W/newmoon/LICENSE.TXT"
cp "$HERE/setup.ico" "$W/newmoon/setup.ico"
mkdir -p "$OUT"
makensis -V2 -DSRCDIR="$W/newmoon" -DVERSION="$VER" \
  -DOUTFILE="$OUT/newmoon-$VER-w9x-setup.exe" "$HERE/newmoon-w9x.nsi"
rm "$W/newmoon/setup.ico"
(cd "$W" && rm -f "$OUT/newmoon-$VER-w9x.zip" && zip -qr -9 "$OUT/newmoon-$VER-w9x.zip" newmoon)
rm -rf "$W"
ls -la "$OUT"
