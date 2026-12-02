#!/bin/bash
cd "$(dirname "$0")"
./vm.py keys ctrl-l; sleep 2
./vm.py type 'https://duckduckgo.com/?q=kernelex{ENTER}'; sleep 240
./vm.py shot j1 >/dev/null
