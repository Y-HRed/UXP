#!/bin/bash
# Startup A/B inside one boot of the Me VM: both builds on D: (NMA, NMB), each
# with its own profile; cold start of each, then ROUNDS alternating warm starts.
# Same boot and same disk state for both, so run-to-run drift cancels out.
#   abboot.sh <name> <NM dir A> <NM dir B>
set -u
cd "$(dirname "$0")"
NAME=$1; A=$2; B=$3; ROUNDS=${ROUNDS:-4}
VM=${VM:-/home/claude/mevm}
mkdir -p results; LOG=results/$NAME.log; : > $LOG
X=$(mktemp -d); cp -a $A $X/NMA; cp -a $B $X/NMB
for v in A B; do
  printf '@echo off\r\nif not exist C:\\P%s\\NUL md C:\\P%s\r\ncopy D:\\USER.JS C:\\P%s\\USER.JS > NUL\r\nD:\r\ncd \\NM%s\r\nstart darkside.exe -no-remote -profile C:\\P%s\r\n' $v $v $v $v $v > $X/RUN$v.BAT
done
{ tr -d '\r' < /home/claude/stage/x/USER.JS
  cat <<'P'
user_pref("browser.startup.homepage", "http://10.0.2.2:PORTX/bench/quick.html");
user_pref("browser.startup.page", 1);
user_pref("browser.shell.checkDefaultBrowser", false);
user_pref("browser.sessionstore.resume_from_crash", false);
user_pref("browser.showQuitWarning", false);
user_pref("browser.warnOnQuit", false);
P
} | sed "s/PORTX/${PORT:-8000}/" | sed 's/$/\r/' > $X/USER.JS
$VM/mkxfer.sh $X >/dev/null; rm -rf $X
python3 server.py $LOG & SRV=$!
trap 'kill $SRV 2>/dev/null' EXIT
mark() { echo "$(date +%s.%N | cut -c1-14) $*" >> $LOG; }
n=0
launch() {  # launch <A|B> <label>
  $VM/vm.py keys shift; sleep 5
  $VM/vm.py keys ctrl-esc; sleep 2; $VM/vm.py keys r; sleep 6; $VM/vm.py keys ctrl-a
  mark "launch $1 $2"; $VM/vm.py type "d:\\run$1.bat{ENTER}"
  n=$((n+1)); s=0
  while [ $(grep -c " done$" $LOG) -lt $n ] && [ $s -lt 900 ]; do sleep 5; s=$((s+5)); done
  $VM/vm.py keys alt-f; sleep 3; $VM/vm.py keys x; sleep 60
}
$VM/reset.sh >/dev/null
$VM/run.sh > $VM/qemu.out 2>&1 &
$VM/boot.sh 200
launch A cold; launch B cold
for r in $(seq 1 $ROUNDS); do
  if [ $((r % 2)) = 1 ]; then launch A warm; launch B warm; else launch B warm; launch A warm; fi
done
$VM/vm.py cmd quit >/dev/null 2>&1
python3 - $LOG <<'PY'
import sys, statistics
ev=[l.split() for l in open(sys.argv[1]) if l.strip()]
res={'A':{'cold':[],'warm':[]},'B':{'cold':[],'warm':[]}}
cur=None
for e in ev:
    if e[1]=='launch': cur=(e[2],e[3],float(e[0]))
    elif e[1]=='onload' and cur: res[cur[0]][cur[1]].append(float(e[0])-cur[2]); cur=None
for v in 'AB':
    w=res[v]['warm']
    print(sys.argv[1], v, 'cold', ' '.join('%.0f'%x for x in res[v]['cold']), '| warm', ' '.join('%.0f'%x for x in w), '| median %.0f' % statistics.median(w) if w else '')
PY
