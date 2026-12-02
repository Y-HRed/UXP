#!/bin/bash
cd "$(dirname "$0")"
./vm.py keys ctrl-l; sleep 2
./vm.py type 'https://en.wikipedia.org/wiki/Windows_Me{ENTER}'; sleep 150
./vm.py shot sse1 >/dev/null
