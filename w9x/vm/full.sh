#!/bin/bash
# Boot, run New Moon, optionally run a test script, collect logs.
# usage: full.sh [wait-after-launch] [script to run after launch]
cd "$(dirname "$0")"
./run.sh > qemu.out 2>&1 &
./boot.sh 200
./launch.sh ${1:-240} last
[ -n "$2" ] && "$2"
./collect.sh > /tmp/collect.out 2>&1
wait
echo DONE
