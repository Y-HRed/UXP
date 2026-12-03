#!/bin/bash
# Stage the current build, then benchmark the default prefs, UXPEP and our set.
set -e
NORELINK=1 /home/claude/src/relink-stage.sh > /home/claude/src/stage-bench.log 2>&1
# no compat logging while measuring
sed -i '/W9XCOMPAT_LOG/d' /home/claude/stage/x/RUN.BAT
/home/claude/mevm/mkxfer.sh /home/claude/stage/x > /dev/null
cd "$(dirname "$0")"
./bench.sh base
./bench.sh uxpep sets/uxpep.js
./bench.sh tuned sets/tuned.js
