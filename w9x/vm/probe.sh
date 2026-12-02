#!/bin/bash
# Boot, run one probe program from D:, pull a result file from C:.
# usage: probe.sh 'd:\ggo.exe' GGO.TXT
cd "$(dirname "$0")"
./run.sh > qemu.out 2>&1 &
./boot.sh 200
./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
./vm.py type "$1{ENTER}"; sleep ${3:-30}
./vm.py shot probe >/dev/null
./vm.py cmd quit >/dev/null 2>&1; sleep 3
wait
qemu-img convert -O raw work.qcow2 /tmp/work.raw
MTOOLS_SKIP_CHECK=1 mcopy -o -i /tmp/work.raw@@32256 "::/$2" /tmp/$2
rm -f /tmp/work.raw
echo DONE
