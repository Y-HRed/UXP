#!/bin/bash
# Throw away all changes and go back to the clean Windows Me install.
cd "$(dirname "$0")"
rm -f work.qcow2
qemu-img create -f qcow2 -b me-clean.img -F raw work.qcow2 >/dev/null && echo "reset to clean install"
