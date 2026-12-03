#!/bin/bash
# Run 1: HTTPS, exit via File > Exit. Run 2: answer the default-browser
# prompt with Yes, HTTPS, exit. Run 3: see whether the prompt comes back.
cd "$(dirname "$0")"
quit() {
  ./vm.py keys alt-f; sleep 3; ./vm.py keys x; sleep 10
  ./vm.py shot $1q >/dev/null
  ./vm.py keys ret; sleep 90
  ./vm.py shot $1x >/dev/null
}
start() {
  ./vm.py keys ctrl-esc; sleep 1; ./vm.py keys r; sleep 3
  ./vm.py type 'd:\run.bat{ENTER}'; sleep 300
}
sleep 60
./vm.py keys ctrl-l; sleep 3
./vm.py type 'https://en.wikipedia.org/wiki/Windows_Me{ENTER}'; sleep 150
./vm.py shot r1 >/dev/null
quit r1
start
./vm.py shot r2a >/dev/null
./vm.py keys ret; sleep 30
./vm.py keys ctrl-l; sleep 2
./vm.py type 'https://example.com/{ENTER}'; sleep 120
./vm.py shot r2 >/dev/null
quit r2
start
./vm.py shot r3a >/dev/null
