# New Moon for Windows 9x (no KernelEx)

Experimental MinGW-w64 build of New Moon (roytam1's UXP `custom` branch) that
runs natively on Windows 98/Me.

- `compat/` - w9xcompat: replacement import libraries. Every Windows API that
  9x lacks, or only has as a failing Unicode stub, is bound lazily on first
  call: the real function on NT, unicows.dll or our own fallback on 9x.
  `apis.txt` lists them; fallbacks live in `src/fb/<dll>/`. Build with
  `compat/build.sh` (output in `compat/out/lib`). `me_imports.py` checks
  built binaries against Windows Me's exports (`me-exports.json`).
- `toolchain/` - compiler wrappers (POSIX-thread MinGW-w64 GCC 13, adds the
  w9xcompat library path at link time) and a windres wrapper.
- `mozconfig` - build configuration.
- `vm/` - QEMU scripts for a Windows Me test VM (`msbatch.inf.template`
  is the unattended-setup file; fill in your own product key).

Build (Linux, cross): Python 2.7 on PATH, toolchain wrappers on PATH,
`cp w9x/mozconfig .mozconfig`, `./mach build`.
Ship unicows.dll next to the program.

The TryEnterCriticalSection fallback is adapted from KernelEx (GPL v2).
