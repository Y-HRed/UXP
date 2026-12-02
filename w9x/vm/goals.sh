#!/bin/bash
# With New Moon open: exercise the address bar, bookmarks, search and history.
cd "$(dirname "$0")"
./vm.py keys ctrl-l; sleep 2
./vm.py type 'http://example.com/{ENTER}'; sleep 90
./vm.py shot g1 >/dev/null
./vm.py keys ctrl-d; sleep 20
./vm.py shot g2 >/dev/null
./vm.py keys ret; sleep 15
./vm.py keys ctrl-k; sleep 2
./vm.py type 'windows me{ENTER}'; sleep 120
./vm.py shot g3 >/dev/null
./vm.py keys ctrl-h; sleep 40
./vm.py shot g4 >/dev/null
./vm.py keys ctrl-b; sleep 40
./vm.py shot g5 >/dev/null
