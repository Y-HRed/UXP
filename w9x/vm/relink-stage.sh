#!/bin/bash
# Relink all binaries against the current w9xcompat libs, then stage a
# stripped copy onto the VM transfer disk (D: in the VM).
set -e
export PATH=/home/claude/src/tc:/opt/py27/bin:$PATH
cd /home/claude/src/obj-mingw
[ -n "$NORELINK" ] || find . -path ./dist -prune -o -path ./_virtualenv -prune -o -path ./application/palemoon/installer -prune -o \( -name "*.dll" -o -name "*.exe" \) -print | grep -v conftest | xargs rm -f
cd /home/claude/src/uxp
./mach build > /home/claude/src/relink.log 2>&1 || true
[ -f /home/claude/src/obj-mingw/dist/bin/xul.dll ] || { echo "LINK FAILED"; grep -B5 collect2 /home/claude/src/relink.log | tail -20; exit 1; }
python3 /home/claude/src/tools/me_imports.py --summary /home/claude/src/obj-mingw/dist/bin
S=/home/claude/stage/x/NM
rm -rf /home/claude/stage/x; mkdir -p $S
cp -rL /home/claude/src/obj-mingw/dist/bin/. $S/
cd $S
for f in *.dll *.exe; do i686-w64-mingw32-strip -s "$f"; done
cp /home/claude/mevm/cd/t1/UNICOWS.DLL $S/unicows.dll
printf '@echo off\r\nset W9XCOMPAT_LOG=1\r\nif not exist C:\\NMPROF\\NUL md C:\\NMPROF\r\nD:\r\ncd \\NM\r\nif exist w9xcompat.log del w9xcompat.log\r\nstart /w palemoon.exe -no-remote -profile C:\\NMPROF\r\ntype w9xcompat.log\r\n' > /home/claude/stage/x/RUN.BAT
/home/claude/src/tc/mgw-gcc -O2 -o $S/loadtest.exe /home/claude/src/w9x/tools/loadtest.c
printf '@echo off\r\nD:\r\ncd \\NM\r\nloadtest.exe > C:\\LT.TXT\r\ntype C:\\LT.TXT\r\n' > /home/claude/stage/x/LT.BAT
/home/claude/mevm/mkxfer.sh /home/claude/stage/x | tail -1
echo STAGED
