#!/bin/bash
# Build xfer.img: a 256 MB FAT32 disk (primary slave, D: in Windows) holding
# the files in the given directory. Read results back with: mcopy -i xfer.img@@32256 ::FILE .
set -e
cd "$(dirname "$0")"
SRC="$1"
rm -f xfer.img
truncate -s 512M xfer.img
python3 - <<'PY'
import struct
f = open('xfer.img', 'r+b')
total = 512 * 1024 * 1024 // 512
start, count = 63, total - 63
mbr = bytearray(512)
# CHS fields set to max; Win9x uses LBA for type 0x0C
ent = bytes([0x00, 1, 1, 0, 0x0C, 0xFE, 0xFF, 0xFF]) + struct.pack('<II', start, count)
mbr[446:462] = ent
mbr[510:512] = b'\x55\xaa'
f.write(mbr)
PY
P=$(( (512*1024*1024/512 - 63) ))
mkfs.fat -F 32 -n XFER --offset 63 -h 63 -s 1 xfer.img $((P/2)) >/dev/null
export MTOOLS_SKIP_CHECK=1
if [ -n "$SRC" ]; then mcopy -s -i xfer.img@@32256 "$SRC"/* ::/; fi
mdir -i xfer.img@@32256 ::/ | tail -n +4
