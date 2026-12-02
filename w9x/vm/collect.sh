#!/bin/bash
# After cycle.sh: stop the VM, pull C:\W9XCRASH.TXT out of the disk overlay and
# D:\NM\W9XCOMPAT.LOG from the transfer disk, and symbolize the crash log.
cd "$(dirname "$0")"
# ask New Moon to close so its open files get their final size on disk
./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
./vm.py type 'd:\wininfo.exe close{ENTER}'; sleep 45
./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
./vm.py type 'd:\wininfo.exe kill{ENTER}'; sleep 20
./vm.py cmd quit >/dev/null 2>&1; sleep 3
export MTOOLS_SKIP_CHECK=1
rm -f /tmp/w9xcrash.txt /tmp/w9xcompat.log /tmp/work.raw
qemu-img convert -O raw work.qcow2 /tmp/work.raw
mcopy -o -i /tmp/work.raw@@32256 ::/W9XCRASH.TXT /tmp/w9xcrash.txt 2>/dev/null
rm -f /tmp/w9xsample.txt; mcopy -o -i /tmp/work.raw@@32256 ::/w9xsample.txt /tmp/w9xsample.txt 2>/dev/null
rm -f /tmp/nmout.txt; mcopy -o -i /tmp/work.raw@@32256 ::/NMOUT.TXT /tmp/nmout.txt 2>/dev/null
rm -f /tmp/nmout2.txt; mcopy -o -i /tmp/work.raw@@32256 ::/NMOUT2.TXT /tmp/nmout2.txt 2>/dev/null
rm -f /tmp/nssdbg.txt; mcopy -o -i /tmp/work.raw@@32256 ::/NSSDBG.TXT /tmp/nssdbg.txt 2>/dev/null
rm -f /tmp/glyph.txt; mcopy -o -i /tmp/work.raw@@32256 ::/GLYPH.TXT /tmp/glyph.txt 2>/dev/null
rm -f /tmp/work.raw
mcopy -o -i xfer.img@@32256 ::/NM/W9XCOMPAT.LOG /tmp/w9xcompat.log 2>/dev/null
if [ -f /tmp/w9xcrash.txt ]; then
  python3 /home/claude/src/w9x/tools/symcrash.py /tmp/w9xcrash.txt 30 | grep -v "MSVCRT.DLL+\|KERNEL32.DLL+" | cut -c1-300
else
  echo "no crash log"
fi
[ -f /tmp/w9xsample.txt ] && echo "sample log: /tmp/w9xsample.txt ($(grep -c ==== /tmp/w9xsample.txt) samples)"
[ -f /tmp/nmout.txt ] && echo "stdout/stderr: /tmp/nmout.txt ($(wc -l < /tmp/nmout.txt) lines)"
