#!/bin/bash
# Smooth scrolling on (A, the default) vs off (B) in one boot of the Me VM.
# Each launch: click into the page, then 15 Page Downs 0.4 s apart, Home,
# 40 Down arrows 0.15 s apart, Home, 20 wheel notches 0.2 s apart.
# scroll.html logs, per burst: time from first to last scroll event, frames,
# frames over 100 ms and the longest frame.
set -u
cd "$(dirname "$0")"
NAME=${1:-scroll}; ROUNDS=${ROUNDS:-2}
VM=${VM:-/home/claude/mevm}; PORT=${PORT:-8000}
mkdir -p results; LOG=results/$NAME.log; : > $LOG
X=$(mktemp -d); cp -a /home/claude/stage/x/NM $X/NM
for v in A B; do
  printf '@echo off\r\nif not exist C:\\P%s\\NUL md C:\\P%s\r\ncopy D:\\USER%s.JS C:\\P%s\\USER.JS > NUL\r\nD:\r\ncd \\NM\r\nstart darkside.exe -no-remote -profile C:\\P%s\r\n' $v $v $v $v $v > $X/RUN$v.BAT
  { tr -d '\r' < /home/claude/stage/x/USER.JS
    echo "user_pref(\"browser.startup.homepage\", \"http://10.0.2.2:$PORT/bench/scroll.html\");"
    cat <<'P'
user_pref("browser.startup.page", 1);
user_pref("browser.shell.checkDefaultBrowser", false);
user_pref("browser.sessionstore.resume_from_crash", false);
user_pref("browser.showQuitWarning", false);
user_pref("browser.warnOnQuit", false);
P
    [ $v = B ] && echo 'user_pref("general.smoothScroll", false);'
  } | sed 's/$/\r/' > $X/USER$v.JS
done
$VM/mkxfer.sh $X >/dev/null; rm -rf $X
python3 server.py $LOG & SRV=$!
trap 'kill $SRV 2>/dev/null' EXIT
mark() { echo "$(date +%s.%N | cut -c1-14) $*" >> $LOG; }
n=0
launch() {
  $VM/vm.py keys shift; sleep 5
  $VM/vm.py keys ctrl-esc; sleep 2; $VM/vm.py keys r; sleep 6; $VM/vm.py keys ctrl-a
  mark "launch $1"; $VM/vm.py type "d:\\run$1.bat{ENTER}"
  n=$((n+1)); s=0
  while [ $(grep -c " onload$" $LOG) -lt $n ] && [ $s -lt 900 ]; do sleep 5; s=$((s+5)); done
  sleep 20
  $VM/mto.sh 400 380 1; sleep 3
  mark "burst $1 pgdn"; for i in $(seq 15); do $VM/vm.py keys pgdn; sleep 0.25; done; sleep 15
  $VM/vm.py keys home; sleep 15
  mark "burst $1 down"; for i in $(seq 40); do $VM/vm.py keys down; done; sleep 15
  $VM/vm.py keys home; sleep 15
  mark "burst $1 wheel"; $VM/vm.py wheel 20 0.2; sleep 15
  $VM/vm.py keys alt-f; sleep 3; $VM/vm.py keys x; sleep 45
}
$VM/reset.sh >/dev/null
$VM/run.sh > $VM/qemu.out 2>&1 &
$VM/boot.sh 200
for r in $(seq 1 $ROUNDS); do launch A; launch B; done
$VM/vm.py cmd quit >/dev/null 2>&1
grep -E "launch|burst|phase" $LOG | cut -d' ' -f2-
