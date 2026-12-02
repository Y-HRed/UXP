#!/bin/bash
cd "$(dirname "$0")"
./vm.py keys ctrl-l; sleep 2
./vm.py type 'https://example.com/{ENTER}'; sleep 90
./vm.py shot t1 >/dev/null
./vm.py keys ctrl-l; sleep 2
./vm.py type 'https://html.duckduckgo.com/html/?q=windows+me{ENTER}'; sleep 120
./vm.py shot t2 >/dev/null
