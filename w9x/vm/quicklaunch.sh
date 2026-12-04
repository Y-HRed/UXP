#!/bin/bash
# Boot a clean VM, start Darkside from D:\RUN.BAT, screenshot after $1 s (default 120).
cd "$(dirname "$0")"
pkill -f qemu-system-i386; sleep 1
./reset.sh >/dev/null
./run.sh > qemu.out 2>&1 &
sleep 3
./boot.sh 200 >/dev/null
./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
./vm.py type 'd:\run.bat{ENTER}'
sleep ${1:-120}
./vm.py shot ql >/dev/null
