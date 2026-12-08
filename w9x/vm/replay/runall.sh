#!/bin/bash
# All blocking scenarios on the second VM (CPU 1), one after another.
cd "$(dirname "$0")"
export VM=/home/claude/mevm2 STAGE=/home/claude/stage/r VMPIN=1 ROUNDS=2 PAGE_LIMIT=480 LIMIT=10800
./replay.sh none all.flows "" "" "" 150
./replay.sh ubo all.flows "" "" ubo.xpi 600
./replay.sh hosts-sb all.flows "" stevenblack.hosts "" 150
./replay.sh ld-sb all.flows ld-sb.js "" "" 150
for s in none ubo hosts-sb ld-sb; do python3 rsum.py results/$s.log; done
