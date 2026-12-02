#!/bin/bash
# Wait for Windows to boot and dismiss the network logon; screenshot.
cd "$(dirname "$0")"
sleep ${1:-200}
./vm.py keys ret; sleep 60
./vm.py shot boot >/dev/null
