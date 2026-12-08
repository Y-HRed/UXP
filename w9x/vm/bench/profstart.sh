#!/bin/bash
# Profile two starts of the staged build in the Me VM (first start on a fresh
# profile, then a second start), each running the bench pages. Profiles come
# back as results/<name>-1.bin and -2.bin; analyze with w9x/tools/profile.py.
#   profstart.sh <name>
set -u
cd "$(dirname "$0")"
NAME=$1
mkdir -p results; LOG=results/$NAME.log; : > $LOG
VM=/home/claude/mevm
STAGE=/home/claude/stage/x
python3 server.py $LOG & SRV=$!
trap 'kill $SRV 2>/dev/null' EXIT
$VM/mkxfer.sh $STAGE >/dev/null
{ tr -d '\r' < $STAGE/USER.JS
  cat <<'P'
user_pref("browser.startup.homepage", "http://10.0.2.2:8000/bench/start.html");
user_pref("browser.startup.page", 1);
user_pref("browser.shell.checkDefaultBrowser", false);
user_pref("browser.sessionstore.resume_from_crash", false);
user_pref("browser.showQuitWarning", false);
user_pref("browser.warnOnQuit", false);
user_pref("browser.tabs.warnOnClose", false);
P
} | sed 's/$/\r/' > /tmp/USER.JS
sed -e 's/^start /set DARKSIDE_PROFILE=D:\\%1\r\nstart /' $STAGE/RUN.BAT > /tmp/PROF.BAT
export MTOOLS_SKIP_CHECK=1
mcopy -o -i $VM/xfer.img@@32256 /tmp/USER.JS ::USER.JS
mcopy -o -i $VM/xfer.img@@32256 /tmp/PROF.BAT ::PROF.BAT
waitfor() { local n=$1 t=$2 s=0
  while [ $(grep -c " done$" $LOG) -lt $n ] && [ $s -lt $t ]; do sleep 10; s=$((s+10)); done; }
mark() { echo "$(date +%s.%N | cut -c1-14) $*" >> $LOG; }
launch() { $VM/vm.py keys shift; sleep 5
  $VM/vm.py keys ctrl-esc; sleep 1; $VM/vm.py keys r; sleep 3
  mark "launch $1"; $VM/vm.py type "d:\\prof.bat P$1.BIN{ENTER}"; }
$VM/reset.sh >/dev/null
$VM/run.sh > $VM/qemu.out 2>&1 &
$VM/boot.sh 200
$VM/vm.py keys ctrl-esc; sleep 1; $VM/vm.py keys r; sleep 3
$VM/vm.py type 'command{ENTER}'; sleep 6
launch 1; waitfor 1 1800
$VM/vm.py keys alt-f; sleep 3; $VM/vm.py keys x; sleep 90
launch 2; waitfor 2 1800
$VM/vm.py keys alt-f; sleep 3; $VM/vm.py keys x; sleep 60
$VM/shutdown.sh
for i in 1 2; do mcopy -o -i $VM/xfer.img@@32256 ::P$i.BIN results/$NAME-$i.bin; done
ls -la results/$NAME-*.bin
python3 summarize.py $LOG
