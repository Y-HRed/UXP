#!/bin/bash
cd "$(dirname "$0")"
./vm.py keys ctrl-l; sleep 2
./vm.py type 'https://www.palemoon.org/{ENTER}'; sleep 90
./vm.py shot t1 >/dev/null
./vm.py keys ctrl-l; sleep 2
./vm.py type 'chrome://pippki/content/certManager.xul{ENTER}'; sleep 60
./vm.py shot t2 >/dev/null
./vm.py keys shift-tab; sleep 1; ./vm.py keys left; sleep 20
./vm.py shot t3 >/dev/null
