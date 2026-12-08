# Real-site replay for the Me VM

Measures how Darkside copes with real, ad-heavy pages, and what blocking
does about it.

1. `record.sh <name> [seq file]` boots the VM with Darkside pointed at a
   recording mitmproxy (upstream: the build sandbox's egress proxy) and
   visits the pages in `seq.txt` (`<name> <url>` per line), paging down so
   lazy ads load. Darkside trusts the proxy's CA through a test cert DB
   (`certdb/`, made with `certutil -d dbm:`); every flow lands in
   `<name>.flows`. Recordings hold third-party content: keep them local.
2. `replay.sh <scenario> <flows> [prefs.js] [hosts file] [xpi] [warmup s]`
   boots the VM with every DNS name answering 10.0.2.2 after 30 ms
   (`dns.py`, wired in by bind-mounting a resolv.conf for QEMU's slirp),
   serves HTTPS/HTTP from the recording on 443/80 with 60 ms think time
   (`replay.py`, by Host header and path, query-insensitive fallback), and
   injects `harness.js` into the test pages. The harness logs DOMContentLoaded,
   onload, and main-thread lag over the 30 s after load while scrolling, then
   moves on. A watchdog skips pages that hold the browser for 8 minutes.
3. `rsum.py results/<scenario>.log` summarizes; `runall.sh` runs the four
   scenarios in darkside/README.md on a second VM (`/home/claude/mevm2`).
