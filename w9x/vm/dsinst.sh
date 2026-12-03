#!/bin/bash
# Fresh VM: install Darkside from D:\SETUP.EXE, watch the splash and first start.
cd "$(dirname "$0")"
./reset.sh
./run.sh > qemu.out 2>&1 &
./boot.sh 200
./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
./vm.py type 'd:\setup.exe{ENTER}'; sleep 40
./vm.py shot d1 >/dev/null          # welcome (side bitmap)
./vm.py keys ret; sleep 5
./vm.py shot d2 >/dev/null          # license (header bitmap)
./vm.py keys ret; sleep 5
./vm.py keys ret; sleep 150
./vm.py shot d3 >/dev/null          # finish
./vm.py keys ret
for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do sleep 15; ./vm.py shot s$i >/dev/null; done
echo FIRSTSTART
