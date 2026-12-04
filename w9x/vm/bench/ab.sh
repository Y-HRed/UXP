#!/bin/bash
# Startup/page-load comparison: new build (staged now) vs test build 2 (/tmp/pk/darkside).
cd "$(dirname "$0")"
pkill -f qemu-system-i386
./bench.sh new-iocp-rebase > new.out 2>&1
rm -rf /home/claude/stage/x/NM && cp -r /tmp/pk/darkside /home/claude/stage/x/NM
/home/claude/mevm/mkxfer.sh /home/claude/stage/x > /dev/null
./bench.sh old-test2 > old.out 2>&1
python3 summarize.py results/new-iocp-rebase.log; python3 summarize.py results/old-test2.log
