#!/bin/bash
# Media playback test in the Me VM: plays H.264/AAC MP4, VP8, VP9 and MP3
# clips from http://10.0.2.2:8000/media/ and logs what the browser reports.
set -u
cd "$(dirname "$0")"
NAME=${1:-media}; PREFS=${2:-}
LOG=results/$NAME.log; mkdir -p results; : > $LOG
VM=/home/claude/mevm
python3 server.py $LOG & SRV=$!
trap 'kill $SRV 2>/dev/null' EXIT
{ tr -d '\r' < /home/claude/stage/x/USER.JS
  cat <<'P'
user_pref("browser.startup.homepage", "http://10.0.2.2:8000/media/index.html");
user_pref("browser.startup.page", 1);
user_pref("browser.shell.checkDefaultBrowser", false);
user_pref("media.autoplay.enabled", true);
P
  [ -n "$PREFS" ] && tr -d '\r' < "$PREFS" | grep '^user_pref'
} | sed 's/$/\r/' > /tmp/USER.JS
MTOOLS_SKIP_CHECK=1 mcopy -o -i $VM/xfer.img@@32256 /tmp/USER.JS ::USER.JS
$VM/reset.sh >/dev/null
$VM/run.sh > $VM/qemu.out 2>&1 &
$VM/boot.sh 200
$VM/vm.py keys ctrl-esc; sleep 1; $VM/vm.py keys r; sleep 3
$VM/vm.py type 'd:\run.bat{ENTER}'
s=0; i=0
while ! grep -q " done$" $LOG && [ $s -lt 2400 ]; do
  sleep 15; s=$((s+15)); i=$((i+1)); $VM/vm.py shot media-$i >/dev/null
done
$VM/vm.py shot media-end >/dev/null
$VM/vm.py cmd quit >/dev/null 2>&1
grep -E "done|bbb|h264|ERROR" $LOG | tail -4
