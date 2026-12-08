#!/bin/bash
# Startup times only: one cold start, then WARM (default 4) warm starts, each
# showing a trivial page. Stage the files first (see abstart.sh).
#   startonly.sh <name>
set -u
cd "$(dirname "$0")"
NAME=$1; WARM=${WARM:-4}
mkdir -p results; LOG=results/$NAME.log; : > $LOG
VM=/home/claude/mevm
python3 server.py $LOG & SRV=$!
trap 'kill $SRV 2>/dev/null' EXIT
{ tr -d '\r' < /home/claude/stage/x/USER.JS
  cat <<'P'
user_pref("browser.startup.homepage", "http://10.0.2.2:8000/bench/quick.html");
user_pref("browser.startup.page", 1);
user_pref("browser.shell.checkDefaultBrowser", false);
user_pref("browser.sessionstore.resume_from_crash", false);
user_pref("browser.showQuitWarning", false);
user_pref("browser.warnOnQuit", false);
P
} | sed 's/$/\r/' > /tmp/USER.JS
MTOOLS_SKIP_CHECK=1 mcopy -o -i $VM/xfer.img@@32256 /tmp/USER.JS ::USER.JS
mark() { echo "$(date +%s.%N | cut -c1-14) $*" >> $LOG; }
$VM/reset.sh >/dev/null
$VM/run.sh > $VM/qemu.out 2>&1 &
$VM/boot.sh 200
for k in $(seq 0 $WARM); do
  $VM/vm.py keys shift; sleep 5
  $VM/vm.py keys ctrl-esc; sleep 1; $VM/vm.py keys r; sleep 3
  mark "launch $k"; $VM/vm.py type 'd:\run.bat{ENTER}'
  s=0; while [ $(grep -c " done$" $LOG) -le $k ] && [ $s -lt 900 ]; do sleep 5; s=$((s+5)); done
  $VM/vm.py keys alt-f; sleep 3; $VM/vm.py keys x; sleep 60
done
$VM/vm.py cmd quit >/dev/null 2>&1
python3 - $LOG <<'PY'
import sys
ev=[(float(l.split()[0]), l.split(None,1)[1].strip()) for l in open(sys.argv[1]) if l.strip()]
L=[t for t,m in ev if m.startswith('launch')]; O=[t for t,m in ev if m=='onload']
r=[o-l for l,o in zip(L,O)]
print(sys.argv[1], 'cold %.0f s, warm %s s' % (r[0], ' '.join('%.0f'%x for x in r[1:])) if r else 'no data')
PY
