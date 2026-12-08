#!/bin/bash
# Startup A/B: for each variant, stage the files, then bench.sh it.
#   abstart.sh variant...   (base | al | alnp | nopre)
#   base  = saved stage (/home/claude/stage-base-NM)
#   al    = base + 4 KB file alignment (align4k.py)
#   alnp  = al + launcher without the DLL preload on 9x
#   nopre = base + launcher without the DLL preload
#   ...-pr = also the new nss3.dll (PR_Now fast path on 9x)
cd "$(dirname "$0")"
SRC=/home/claude/src/uxp
for v in "$@"; do
  rm -rf /home/claude/stage/x/NM && cp -a /home/claude/stage-base-NM /home/claude/stage/x/NM
  case $v in *pr) i686-w64-mingw32-strip -s -o /home/claude/stage/x/NM/nss3.dll /home/claude/src/obj-mingw/dist/bin/nss3.dll
                  python3 $SRC/w9x/tools/rebase.py /home/claude/stage/x/NM >/dev/null;; esac
  case $v in *al*) python3 $SRC/w9x/tools/align4k.py /home/claude/stage/x/NM >/dev/null;; esac
  case $v in *np|*np-pr|nopre) cp /home/claude/darkside-nopre.exe /home/claude/stage/x/NM/darkside.exe
                        case $v in al*) python3 $SRC/w9x/tools/align4k.py /home/claude/stage/x/NM/darkside.exe >/dev/null;; esac;; esac
  /home/claude/mevm/mkxfer.sh /home/claude/stage/x >/dev/null
  [ -n "$NOSTOP" ] || /home/claude/buildctl.sh STOP
  ${BENCH:-./bench.sh} st-$v > /tmp/st-$v.out 2>&1
  [ -n "$NOSTOP" ] || /home/claude/buildctl.sh CONT
  tail -12 /tmp/st-$v.out
done
