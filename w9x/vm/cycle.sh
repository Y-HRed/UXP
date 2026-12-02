#!/bin/bash
# One test cycle: boot the VM, run D:\RUN.BAT, wait, screenshot, collect
# the crash and compat logs, shut the VM off, symbolize.
# Usage: start ./run.sh separately first, then cycle.sh [wait-seconds]
cd "$(dirname "$0")"
WAIT=${1:-340}
rm -f /tmp/w9xcrash.txt /tmp/w9xcompat.log
sleep 200
./vm.py keys ret; sleep 60   # network logon prompt
./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
./vm.py type 'command'; ./vm.py keys ret; sleep 6
./vm.py type 'del c:\w9xcrash.txt{ENTER}'; sleep 2
./vm.py type 'del c:\nmout.txt{ENTER}'; sleep 2
./vm.py type 'd:\run.bat{ENTER}'
sleep "$WAIT"
./vm.py shot cycle
echo "screenshot: shots/cycle.png"
