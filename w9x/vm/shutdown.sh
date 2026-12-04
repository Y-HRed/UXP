#!/bin/bash
# Shut Windows down cleanly so its write-behind cache reaches the disk image.
cd "$(dirname "$0")"
./vm.py keys shift; sleep 3
./vm.py keys ctrl-esc; sleep 2; ./vm.py keys u; sleep 5; ./vm.py keys ret
for i in $(seq 1 36); do sleep 5; pgrep -f "file=work.qcow2" >/dev/null || exit 0; done
./vm.py cmd quit >/dev/null 2>&1
