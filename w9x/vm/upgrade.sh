#!/bin/bash
# Upgrade test: install D:\OLD.EXE, run Darkside, quit it, install D:\SETUP.EXE
# over it. Screenshots u-* show any "error opening file for writing" dialog.
cd "$(dirname "$0")"
pkill -f qemu-system-i386; sleep 1
./reset.sh >/dev/null
./run.sh > qemu.out 2>&1 &
sleep 3
./boot.sh 180 >/dev/null
install() {  # $1 = setup file, $2 = shot prefix
  ./vm.py keys shift; sleep 3
  ./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
  ./vm.py type "d:\\$1{ENTER}"; sleep 40
  ./vm.py keys ret; sleep 5; ./vm.py keys ret; sleep 5; ./vm.py keys ret
  for i in 1 2 3 4 5 6 7 8 9 10; do sleep 15; ./vm.py shot $2-$i >/dev/null; done
}
install OLD.EXE u1                  # finish page launches Darkside
./vm.py keys ret; sleep 150          # let Darkside start (registers its font)
./vm.py keys ret; sleep 10           # default-browser prompt: Yes
./vm.py shot u1-run >/dev/null
./vm.py keys alt-f; sleep 3; ./vm.py keys x; sleep 30   # quit Darkside
./vm.py shot u1-quit >/dev/null
install SETUP.EXE u2
echo DONE
