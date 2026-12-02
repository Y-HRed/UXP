#!/bin/bash
# Boot, run New Moon, optionally run an extra command, collect logs.
# usage: full.sh [wait-after-launch] [extra command typed into Run...]
cd "$(dirname "$0")"
./run.sh > qemu.out 2>&1 &
./boot.sh 200
./launch.sh ${1:-240} last
if [ -n "$2" ]; then
  ./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
  ./vm.py type "$2{ENTER}"; sleep 30
  ./vm.py shot extra >/dev/null 2>&1
fi
./collect.sh > /tmp/collect.out 2>&1
wait
echo DONE
