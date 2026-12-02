#!/bin/bash
# Boot, run New Moon (cycle.sh), optionally run extra commands, collect logs.
# usage: full.sh [wait] [extra command typed into Run...]
cd "$(dirname "$0")"
./run.sh > qemu.out 2>&1 &
sleep 5
./cycle.sh ${1:-300} > /tmp/cycle.out 2>&1
cp shots/cycle.png shots/last.png
if [ -n "$2" ]; then
  ./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
  ./vm.py type "$2{ENTER}"; sleep 30
  ./vm.py shot extra >/dev/null 2>&1
fi
./collect.sh > /tmp/collect.out 2>&1
wait
echo DONE
