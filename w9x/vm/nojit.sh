#!/bin/bash
cd "$(dirname "$0")"
./vm.py keys ctrl-l; sleep 2
./vm.py type 'https://duckduckgo.com/?q=kernelex{ENTER}'; sleep 150
./vm.py shot j1 >/dev/null
./vm.py keys ctrl-l; sleep 2
./vm.py type 'about:support{ENTER}'; sleep 60
./vm.py shot j2 >/dev/null
