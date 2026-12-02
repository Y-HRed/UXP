#!/usr/bin/env python3
"""Symbolize a w9xcrash.txt using the unstripped binaries in dist/bin."""
import re, subprocess, sys, os
BIN = '/home/claude/src/obj-mingw/dist/bin'
P = 'i686-w64-mingw32-'
bases = {}

def base_of(mod):
    if mod not in bases:
        path = os.path.join(BIN, mod.lower())
        out = subprocess.run([P + 'objdump', '-p', path], capture_output=True, text=True).stdout
        m = re.search(r'ImageBase\s+([0-9a-f]+)', out)
        bases[mod] = (path, int(m.group(1), 16)) if m else (None, 0)
    return bases[mod]

def sym(mod, off):
    path, base = base_of(mod)
    if not path:
        return ''
    out = subprocess.run([P + 'addr2line', '-i', '-f', '-C', '-p', '-e', path, hex(base + off)],
                         capture_output=True, text=True).stdout
    return ' <- '.join(l.replace('/home/claude/src/uxp/', '').replace('/home/claude/src/obj-mingw/dist/include/', '')
                       for l in out.strip().split('\n'))

limit = int(sys.argv[2]) if len(sys.argv) > 2 else 40
n = 0
for line in open(sys.argv[1], errors='replace'):
    line = line.rstrip()
    m = re.search(r'(\S+\.(?:DLL|EXE|dll|exe))\+0x([0-9a-f]+)', line)
    if line.startswith('===='):
        n = 0
    if m and n < limit:
        mod, off = m.group(1), int(m.group(2), 16)
        # return addresses point after the call: back up one byte for stack entries
        s = sym(mod, off - 1 if 'esp+' in line else off)
        print(line.strip()[:60], '|', s[:220])
        n += 1
    elif not m:
        print(line)
