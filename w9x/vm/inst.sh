#!/bin/bash
# Boot, run D:\SETUP.EXE through its pages, let it start New Moon.
cd "$(dirname "$0")"
./run.sh > qemu.out 2>&1 &
./boot.sh 200
./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
./vm.py type 'd:\setup.exe{ENTER}'; sleep 40
./vm.py shot i1 >/dev/null          # welcome
./vm.py keys ret; sleep 5
./vm.py shot i2 >/dev/null          # license
./vm.py keys ret; sleep 5
./vm.py shot i3 >/dev/null          # directory
./vm.py keys ret; sleep 150
./vm.py shot i4 >/dev/null          # finish
./vm.py keys ret; sleep 300
./vm.py shot i5 >/dev/null          # New Moon started from the finish page
./vm.py keys ctrl-l; sleep 2
./vm.py type 'http://example.com/{ENTER}'; sleep 60
./vm.py shot i6 >/dev/null
./vm.py cmd quit >/dev/null 2>&1
wait
echo DONE
