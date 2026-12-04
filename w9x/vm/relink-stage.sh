#!/bin/bash
# Relink all binaries against the current w9xcompat libs, then stage a
# stripped copy onto the VM transfer disk (D: in the VM).
set -e
export PATH=/home/claude/src/tc:/opt/py27/bin:$PATH
cd /home/claude/src/obj-mingw
[ -n "$NORELINK" ] || find . -path ./dist -prune -o -path ./_virtualenv -prune -o -path ./application/palemoon/installer -prune -o \( -name "*.dll" -o -name "*.exe" \) -print | grep -v conftest | xargs rm -f
cd /home/claude/src/uxp
./mach build > /home/claude/src/relink.log 2>&1 || true
[ -f /home/claude/src/obj-mingw/dist/bin/xul.dll ] || { echo "LINK FAILED"; grep -B5 collect2 /home/claude/src/relink.log | tail -20; exit 1; }
python3 /home/claude/src/tools/me_imports.py --summary /home/claude/src/obj-mingw/dist/bin
S=/home/claude/stage/x/NM
rm -rf /home/claude/stage/x; mkdir -p $S
cp -rL /home/claude/src/obj-mingw/dist/bin/. $S/
cd $S
for f in *.dll *.exe; do i686-w64-mingw32-strip -s "$f"; done
python3 /home/claude/src/uxp/w9x/tools/rebase.py $S > /dev/null  # fixed DLL bases (see rebase.py)
cp /home/claude/mevm/cd/t1/UNICOWS.DLL $S/unicows.dll
printf '@echo off\r\nset W9XCOMPAT_LOG=1\r\nset W9XCOMPAT_STDIO=C:\\NMOUT.TXT\r\nif not exist C:\\NMPROF\\NUL md C:\\NMPROF\r\nif exist D:\\TESTDB\\CERT8.DB if not exist C:\\NMPROF\\CERT8.DB copy D:\\TESTDB\\*.* C:\\NMPROF > NUL\r\ncopy D:\\USER.JS C:\\NMPROF\\USER.JS > NUL\r\nD:\r\ncd \\NM\r\nset APP=palemoon.exe\r\nif exist darkside.exe set APP=darkside.exe\r\nif exist w9xcompat.log del w9xcompat.log\r\nstart %%APP%% -no-remote -profile C:\\NMPROF\r\n' > /home/claude/stage/x/RUN.BAT
cat > /home/claude/stage/x/USER.JS <<'JS'
user_pref("browser.dom.window.dump.enabled", true);
user_pref("javascript.options.showInConsole", true);
user_pref("browser.startup.homepage", "about:blank");
user_pref("browser.shell.checkDefaultBrowser", false);
user_pref("toolkit.startup.max_resumed_crashes", -1);
user_pref("dom.max_script_run_time", 0);
user_pref("dom.max_chrome_script_run_time", 0);
JS
sed -i 's/$/\r/' /home/claude/stage/x/USER.JS
# Test only: a cert DB that trusts the build sandbox's TLS-intercepting proxy,
# so HTTPS can be tested from the VM. Set TESTCA_DB to a dbm cert DB dir.
if [ -n "$TESTCA_DB" ]; then mkdir -p /home/claude/stage/x/TESTDB; cp "$TESTCA_DB"/*.db /home/claude/stage/x/TESTDB/; fi
cp /home/claude/src/w9x/test/crypto.html /home/claude/stage/x/CRYPTO.HTML
{ cat /home/claude/stage/x/USER.JS; printf 'user_pref("security.tls.version.max", 3);\r\n'; } > /home/claude/stage/x/USER2.JS
printf '@echo off\r\nset W9XCOMPAT_LOG=1\r\nset W9XCOMPAT_STDIO=C:\\NMOUT2.TXT\r\ncopy D:\\USER2.JS C:\\NMPROF\\USER.JS > NUL\r\nD:\r\ncd \\NM\r\nset APP=palemoon.exe\r\nif exist darkside.exe set APP=darkside.exe\r\nstart %%APP%% -no-remote -profile C:\\NMPROF\r\n' > /home/claude/stage/x/RUN2.BAT
/home/claude/src/tc/mgw-gcc -O2 -o $S/loadtest.exe /home/claude/src/w9x/tools/loadtest.c
i686-w64-mingw32-gcc -O2 -o /home/claude/stage/x/WININFO.EXE /home/claude/src/w9x/tools/wininfo.c
i686-w64-mingw32-gcc -O1 -mwindows -o /home/claude/stage/x/GLYPH.EXE /home/claude/src/w9x/test/glyph.c -lgdi32
printf '@echo off\r\nD:\r\ncd \\NM\r\nset APP=palemoon.exe\r\nif exist darkside.exe set APP=darkside.exe\r\nloadtest.exe > C:\\LT.TXT\r\ntype C:\\LT.TXT\r\n' > /home/claude/stage/x/LT.BAT
/home/claude/mevm/mkxfer.sh /home/claude/stage/x | tail -1
echo STAGED
