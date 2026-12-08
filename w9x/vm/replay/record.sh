#!/bin/bash
# Record what Darkside itself requests on real sites: the browser in the Me VM
# goes through mitmproxy (upstream: the container's egress proxy), which saves
# every flow to <name>.flows. Pages come from seq.txt.
#   record.sh <name>
set -u
cd "$(dirname "$0")"
NAME=$1; SEQ=${2:-seq.txt}
VM=/home/claude/mevm
STAGE=/home/claude/stage/x
rm -rf $STAGE/TESTDB; mkdir -p $STAGE/TESTDB; cp certdb/*.db $STAGE/TESTDB/
for f in $STAGE/TESTDB/*.db; do mv "$f" "$(dirname $f)/$(basename $f | tr a-z A-Z)"; done
$VM/mkxfer.sh $STAGE >/dev/null
FIRST=$(head -1 $SEQ | cut -d' ' -f2)
{ tr -d '\r' < $STAGE/USER.JS
  cat <<P
user_pref("browser.startup.homepage", "$FIRST");
user_pref("browser.startup.page", 1);
user_pref("browser.shell.checkDefaultBrowser", false);
user_pref("browser.sessionstore.resume_from_crash", false);
user_pref("browser.showQuitWarning", false);
user_pref("browser.warnOnQuit", false);
user_pref("network.proxy.type", 1);
user_pref("network.proxy.http", "10.0.2.2");
user_pref("network.proxy.http_port", 8080);
user_pref("network.proxy.ssl", "10.0.2.2");
user_pref("network.proxy.ssl_port", 8080);
user_pref("network.proxy.share_proxy_settings", true);
P
} | sed 's/$/\r/' > /tmp/USER.JS
MTOOLS_SKIP_CHECK=1 mcopy -o -i $VM/xfer.img@@32256 /tmp/USER.JS ::USER.JS
mitmdump --mode upstream:http://127.0.0.1:43551 --listen-host 0.0.0.0 -p 8080 \
  --set ssl_verify_upstream_trusted_ca=/root/.ccr/ca-bundle.crt -w $NAME.flows -q &
MP=$!
trap 'kill $MP 2>/dev/null' EXIT
visit() {  # wait for the page, then page down through it so lazy ads load
  sleep 240
  for i in $(seq 1 12); do $VM/vm.py keys pgdn; sleep 6; done
  sleep 60; $VM/vm.py shot rec-$1 >/dev/null
}
$VM/reset.sh >/dev/null
$VM/run.sh > $VM/qemu.out 2>&1 &
$VM/boot.sh 200
$VM/vm.py keys ctrl-esc; sleep 1; $VM/vm.py keys r; sleep 3
$VM/vm.py type 'd:\run.bat{ENTER}'
n=0
while read name url; do
  n=$((n+1))
  if [ $n -gt 1 ]; then
    $VM/vm.py keys ctrl-l; sleep 4; $VM/vm.py keys ctrl-l; sleep 2; $VM/vm.py type "$url{ENTER}"
  fi
  visit $name
done < $SEQ
$VM/vm.py keys alt-f; sleep 3; $VM/vm.py keys x; sleep 30
$VM/vm.py cmd quit >/dev/null 2>&1
kill $MP; sleep 2
ls -la $NAME.flows
