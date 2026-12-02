# New Moon for Windows 9x (no KernelEx)

Experimental MinGW-w64 build of New Moon (roytam1's UXP `custom` branch) that
runs natively on Windows 98/Me without KernelEx.

## Status (tested on Windows Me in QEMU)

Working:

- Startup, profile creation, session restore, the full browser UI
- HTTP and HTTPS (TLS 1.3, certificate verification against the built-in roots)
- Address bar, search bar (DuckDuckGo), bookmarks (toolbar, menu, sidebar,
  Ctrl+D), history (sidebar, address bar suggestions)
- Text rendering through GDI, including web fonts (`@font-face`)
- JavaScript with the JIT; heavy sites such as duckduckgo.com, Wikipedia and
  Hacker News load
- WebCrypto (all primitives in `compat/test/crypto.html` pass)

Known limits:

- Only tested on Windows Me. Windows 98 SE should behave the same but is untested.
- The code is compiled for Pentium III (SSE). A Pentium II, K6 or older CPU
  needs a rebuild with `-march=pentium2` in `mozconfig` (untested).
- No CJK glyphs unless a CJK TrueType font is installed (Me ships none).
- Bitmap fonts (MS Sans Serif, MS Serif, ...) are hidden from web content and
  mapped to TrueType equivalents, because 9x can't draw glyph indices with them.
- SQLite runs without WAL or memory-mapped I/O on 9x (rollback journal).
- Slow: first start takes minutes on an emulated machine; expect real hardware
  of the era to be slow too.

## Layout

- `compat/` - w9xcompat: replacement import libraries. Every Windows API that
  9x lacks, or only has as a failing Unicode stub, is bound lazily on first
  call: the real function on NT, unicows.dll or our own fallback on 9x.
  `apis.txt` lists them; fallbacks live in `src/fb/<dll>/`. Build with
  `compat/build.sh` (output in `compat/out/lib`). `me_imports.py` checks
  built binaries against Windows Me's exports (`me-exports.json`).
  Set `W9XCOMPAT_LOG=1` to log every resolved fallback to `w9xcompat.log`;
  crashes on 9x are written to `C:\w9xcrash.txt` (`tools/symcrash.py`
  symbolizes them).
- `toolchain/` - compiler wrappers (POSIX-thread MinGW-w64 GCC 13, adds the
  w9xcompat library path at link time), a windres wrapper, and
  `relink-stage.sh` (relink, then stage a test copy onto the VM's transfer disk).
- `mozconfig` - build configuration.
- `vm/` - QEMU scripts for a Windows Me test VM (`msbatch.inf.template`
  is the unattended-setup file; fill in your own product key). `full.sh`
  boots, starts New Moon, runs a test script (`goals.sh`, `pages.sh`, ...)
  and collects the logs.

## Building (Linux, cross)

1. Python 2.7 on PATH, the `toolchain/` wrappers on PATH, autoconf 2.13, yasm.
2. `compat/build.sh`
3. `cp w9x/mozconfig .mozconfig && ./mach build && ./mach package`
4. `w9x/installer/make-installer.sh <objdir> <unicows.dll> <outdir>` builds the
   setup program (ANSI NSIS, runs on 9x) and a zip.
5. For a hand-made copy, put `unicows.dll` (Microsoft Layer for Unicode redistributable) next to
   `palemoon.exe`.

## Notable 9x fixes (beyond missing APIs)

- `GetGlyphOutline` fails when its MAT2 is in read-only memory; GGO_METRICS
  is emulated; ETO_PDY is emulated in `ExtTextOutW`.
- Loading unicows.dll (and other DLLs) unmasks x87 overflow/zero-divide
  exceptions on the loading thread; `LoadLibrary*` restore the control word.
- `LockFileEx`/`UnlockFileEx` emulated with `LockFile` (SQLite needs them).
- The 9x CryptoAPI rejects `CRYPT_SILENT` (Places uses it for bookmark GUIDs).
- World transforms emulated with `MM_ANISOTROPIC`; `AddFontMemResourceEx`
  through a temporary font file.

The TryEnterCriticalSection fallback and some kernel32 fixes are adapted from
KernelEx (GPL v2).
