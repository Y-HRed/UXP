#!/bin/bash
# Benchmark one preference set in the Me VM: two starts of the browser, each
# loading http://10.0.2.2:8000/bench/start.html as its home page.
#   bench.sh <name> [prefs file to append to USER.JS]
set -u
cd "$(dirname "$0")"
NAME=$1; EXTRA=${2:-}
mkdir -p results; LOG=results/$NAME.log; : > $LOG
VM=/home/claude/mevm
python3 server.py $LOG & SRV=$!
trap 'kill $SRV 2>/dev/null' EXIT

# USER.JS: the staged dev prefs + benchmark home page + the set under test
{ tr -d '\r' < /home/claude/stage/x/USER.JS
  cat <<'P'
user_pref("browser.startup.homepage", "http://10.0.2.2:8000/bench/start.html");
user_pref("browser.startup.page", 1);
user_pref("browser.shell.checkDefaultBrowser", false);
user_pref("browser.sessionstore.resume_from_crash", false);
P
  [ -n "$EXTRA" ] && tr -d '\r' < "$EXTRA" | grep '^user_pref'
  # the harness quits with File > Exit; no quit prompts whatever the set says
  cat <<'P'
user_pref("browser.showQuitWarning", false);
user_pref("browser.warnOnQuit", false);
user_pref("browser.tabs.warnOnClose", false);
P
} | sed 's/$/\r/' > /tmp/USER.JS
MTOOLS_SKIP_CHECK=1 mcopy -o -i $VM/xfer.img@@32256 /tmp/USER.JS ::USER.JS

waitfor() {   # waitfor <count of "done"> <timeout s>
  local n=$1 t=$2 s=0
  while [ $(grep -c " done$" $LOG) -lt $n ] && [ $s -lt $t ]; do sleep 10; s=$((s+10)); done
}
mark() { echo "$(date +%s.%N | cut -c1-14) $*" >> $LOG; }
launch() {
  # wake the display first: Windows powers the monitor off after a while and
  # swallows the first key
  $VM/vm.py keys shift; sleep 5
  $VM/vm.py keys ctrl-esc; sleep 1; $VM/vm.py keys r; sleep 3
  mark "launch $1"
  $VM/vm.py type 'd:\run.bat{ENTER}'
}

$VM/reset.sh >/dev/null
$VM/run.sh > $VM/qemu.out 2>&1 &
$VM/boot.sh 200
$VM/vm.py keys ctrl-esc; sleep 1; $VM/vm.py keys r; sleep 3
$VM/vm.py type 'command{ENTER}'; sleep 6
launch 1
waitfor 1 1800
$VM/vm.py shot bench-$NAME-1 >/dev/null
$VM/vm.py keys alt-f; sleep 3; $VM/vm.py keys x; sleep 90
launch 2
waitfor 2 1800
$VM/vm.py shot bench-$NAME-2 >/dev/null
$VM/vm.py cmd quit >/dev/null 2>&1
wait %2 2>/dev/null
python3 summarize.py $LOG
