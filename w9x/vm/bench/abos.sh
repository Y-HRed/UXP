#!/bin/bash
# Like abstart.sh, for prepared stage directories: abos.sh <name>=<NM dir> ...
cd "$(dirname "$0")"
for spec in "$@"; do
  v=${spec%%=*}; d=${spec#*=}
  rm -rf /home/claude/stage/x/NM && cp -a $d /home/claude/stage/x/NM
  /home/claude/mevm/mkxfer.sh /home/claude/stage/x >/dev/null
  ${BENCH:-./startonly.sh} st-$v > /tmp/st-$v.out 2>&1
  tail -1 /tmp/st-$v.out
done
