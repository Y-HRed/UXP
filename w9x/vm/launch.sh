#!/bin/bash
# After boot.sh: open a DOS prompt, clear old logs, run D:\RUN.BAT, wait, screenshot.
cd "$(dirname "$0")"
./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
./vm.py type 'command'; ./vm.py keys ret; sleep 6
./vm.py type 'del c:\w9xcrash.txt{ENTER}'; sleep 2
./vm.py type 'del c:\nmout.txt{ENTER}'; sleep 2
./vm.py type 'd:\run.bat{ENTER}'
sleep ${1:-240}
./vm.py shot ${2:-launch} >/dev/null
