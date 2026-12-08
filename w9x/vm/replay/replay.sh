#!/bin/bash
# Replay recorded sites to Darkside in the Me VM and measure each page.
#   replay.sh <scenario> <flows> [prefs.js] [hosts] [xpi] [warmup s]
# DNS: every name resolves to the host after 30 ms (dns.py); HTTPS/HTTP on
# 443/80 is answered from the recording (replay.py) with 60 ms think time.
set -u
cd "$(dirname "$0")"
SC=$1; FLOWS=$2; PREFS=${3:-}; HOSTS=${4:-}; XPI=${5:-}; WARM=${6:-150}
VM=${VM:-/home/claude/mevm}; STAGE=${STAGE:-/home/claude/stage/x}
mkdir -p results; LOG=$PWD/results/$SC.log; : > $LOG
rm -rf $STAGE/TESTDB $STAGE/UBO.XPI; mkdir -p $STAGE/TESTDB
T=$(mktemp -d)
for f in certdb/*.db; do cp $f $STAGE/TESTDB/$(basename $f | tr a-z A-Z); done
mkprefs() {  # mkprefs <homepage>
  { tr -d '\r' < $STAGE/USER.JS
    echo "user_pref(\"browser.startup.homepage\", \"$1\");"
    cat <<'P'
user_pref("browser.startup.page", 1);
user_pref("browser.shell.checkDefaultBrowser", false);
user_pref("browser.sessionstore.resume_from_crash", false);
user_pref("browser.showQuitWarning", false);
user_pref("browser.warnOnQuit", false);
user_pref("browser.tabs.warnOnClose", false);
user_pref("extensions.autoDisableScopes", 0);
user_pref("extensions.shownSelectionUI", true);
P
    [ -n "$PREFS" ] && tr -d '\r' < "$PREFS" | grep '^user_pref'
  } | sed 's/$/\r/'
}
mkprefs about:blank > $T/USER.JS
mkprefs "$(head -1 seq.txt | cut -d' ' -f2)" > $T/USER2.JS
{ echo "127.0.0.1 localhost"; [ -n "$HOSTS" ] && grep -E '^(0\.0\.0\.0|127\.0\.0\.1)[[:space:]]' "$HOSTS" | grep -v ' localhost$' | sed 's/^0\.0\.0\.0/127.0.0.1/'; } | sed 's/$/\r/' > $T/HOSTS
[ -n "$XPI" ] && cp "$XPI" $T/UBO.XPI
printf '@echo off\r\ncopy D:\\HOSTS C:\\WINDOWS\\HOSTS > NUL\r\nif not exist C:\\NMPROF\\NUL md C:\\NMPROF\r\nif not exist C:\\NMPROF\\CERT8.DB copy D:\\TESTDB\\*.* C:\\NMPROF > NUL\r\nif exist D:\\UBO.XPI md C:\\NMPROF\\extensions\r\nif exist D:\\UBO.XPI copy D:\\UBO.XPI "C:\\NMPROF\\extensions\\uBlock0@raymondhill.net.xpi" > NUL\r\n' > $T/SETUP.BAT
$VM/mkxfer.sh $STAGE >/dev/null
for f in $T/*; do MTOOLS_SKIP_CHECK=1 mcopy -o -i $VM/xfer.img@@32256 $f ::$(basename $f); done; rm -rf $T
python3 dns.py $LOG 30 & DNS=$!
REPLAY_FLOWS=$FLOWS REPLAY_LOG=$LOG REPLAY_SEQ=seq.txt REPLAY_ROUNDS=${ROUNDS:-3} \
  mitmdump --mode reverse:https://127.0.0.1:9@443 --mode reverse:http://127.0.0.1:9@80 \
  --listen-host 0.0.0.0 --set connection_strategy=lazy --set keep_host_header=true \
  -s replay.py -q > results/$SC.mitm.out 2>&1 & MP=$!
trap 'kill $DNS $MP 2>/dev/null' EXIT
mark() { echo "$(date +%s.%N | cut -c1-14) $*" >> $LOG; }
runcmd() {  # Start > Run; the dialog can take a while to come up on a busy VM
  $VM/vm.py keys shift; sleep 5; $VM/vm.py keys ctrl-esc; sleep 2; $VM/vm.py keys r; sleep 8
  $VM/vm.py keys ctrl-a; $VM/vm.py type "$1{ENTER}"; }
$VM/reset.sh >/dev/null
unshare -m sh -c "mount --bind /tmp/resolv.ds /etc/resolv.conf && exec $VM/run.sh" > $VM/qemu.out 2>&1 &
$VM/boot.sh 200
runcmd 'd:\setup.bat'; sleep 15
mark "warmup"; runcmd 'd:\run.bat'; sleep $WARM
$VM/vm.py shot rp-$SC-warm >/dev/null
$VM/vm.py keys alt-f; sleep 3; $VM/vm.py keys x; sleep 90
mark "measure"; runcmd 'd:\run2.bat'
# Watchdog: a page whose scripts keep the browser busy for more than
# PAGE_LIMIT s is abandoned (logged as "skip"); the replay server's
# /__ds/next answers on any host name.
s=0; lastnav=""; since=0
while ! grep -q " done$" $LOG && [ $s -lt ${LIMIT:-7200} ]; do
  sleep 20; s=$((s+20)); since=$((since+20))
  nav=$(grep " nav " $LOG | tail -1)
  if [ "$nav" != "$lastnav" ]; then lastnav=$nav; since=0
  elif [ $since -ge ${PAGE_LIMIT:-480} ]; then
    mark "skip"; $VM/vm.py keys ctrl-l; sleep 3; $VM/vm.py type 'http://next.ds/__ds/next?from=watchdog{ENTER}'; since=0
  fi
done
$VM/vm.py shot rp-$SC-end >/dev/null
$VM/vm.py keys alt-f; sleep 3; $VM/vm.py keys x; sleep 20
$VM/vm.py cmd quit >/dev/null 2>&1
python3 rsum.py $LOG
