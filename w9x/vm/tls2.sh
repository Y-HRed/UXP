#!/bin/bash
# Restart New Moon with TLS 1.2 max (RUN2.BAT) and retry https.
cd "$(dirname "$0")"
./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
./vm.py type 'd:\wininfo.exe kill{ENTER}'; sleep 30
./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
./vm.py type 'd:\run2.bat{ENTER}'; sleep 240
./vm.py keys ctrl-l; sleep 2
./vm.py type 'https://example.com/{ENTER}'; sleep 90
./vm.py shot c2 >/dev/null
