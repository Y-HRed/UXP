#!/usr/bin/env python3
"""Lay out PE files with 4 KB file alignment so Windows 98/Me can page their
code straight from the file.

  align4k.py <file or dir> ...

Windows 98 and Me map an image's pages directly from the EXE/DLL only when
every section starts on a page boundary in the file (what MSVC's /OPT:WIN98
did). MinGW's ld uses 512-byte file alignment, so on 9x each of our DLLs is
read in full at load time and copied into swap-backed memory: all 56 MB of
xul.dll, every start, whether the pages are used or not.

This rewrites the section table and moves each section's raw data to a
4 KB-aligned file offset (the image in memory is unchanged: RVAs, sizes in
memory and contents stay as they are). Debug directory file offsets are
fixed up. Run it after rebase.py: a DLL that still has to be relocated at
load time is copied whatever its alignment.

Not used for releases: in the Me VM it made warm starts 5-13 s slower
(page faults from the file cost more than reading the DLLs up front).
"""
import os, struct, sys

PAGE = 0x1000


def up(v, a=PAGE):
    return (v + a - 1) // a * a


def align_file(path):
    d = open(path, 'rb').read()
    if d[:2] != b'MZ':
        return None
    pe = struct.unpack_from('<I', d, 0x3C)[0]
    if d[pe:pe + 4] != b'PE\0\0':
        return None
    nsec, = struct.unpack_from('<H', d, pe + 6)
    symptr, = struct.unpack_from('<I', d, pe + 12)
    optsz, = struct.unpack_from('<H', d, pe + 20)
    opt = pe + 24
    if struct.unpack_from('<H', d, opt)[0] != 0x10B:
        return None                                    # PE32 only
    falign, = struct.unpack_from('<I', d, opt + 36)
    if falign >= PAGE:
        return 'already'
    sec = opt + optsz
    hdr_end = sec + 40 * nsec
    out = bytearray(d[:hdr_end])
    out += b'\0' * (up(hdr_end) - len(out))
    moves = []                                         # (old off, old size, new off)
    secs = []
    last_end = hdr_end
    for i in range(nsec):
        o = sec + 40 * i
        vsize, va, rsize, rptr = struct.unpack_from('<IIII', d, o + 8)
        secs.append((o, vsize, va, rsize, rptr))
        if rsize and rptr:
            last_end = max(last_end, rptr + rsize)
    for o, vsize, va, rsize, rptr in secs:
        if not rsize or not rptr:
            struct.pack_into('<II', out, o + 16, 0, 0)
            continue
        new = len(out)
        out += d[rptr:rptr + rsize]
        out += b'\0' * (up(len(out)) - len(out))
        struct.pack_into('<II', out, o + 16, up(rsize), new)
        moves.append((rptr, rsize, new))
    # what follows the sections: after strip, only the COFF string table
    # (long section names such as /4); keep it at the end of the file
    overlay = d[last_end:]
    if symptr:
        if symptr < last_end:
            return 'skipped: symbol table inside sections'
        struct.pack_into('<I', out, pe + 12, len(out) + symptr - last_end)
        out += overlay
    elif overlay.strip(b'\0'):
        return 'skipped: %d bytes of data after the sections' % len(overlay)

    def newoff(off):
        for old, size, new in moves:
            if old <= off < old + size:
                return new + off - old
        raise ValueError(off)

    # debug directory: data directory 6; entries carry file offsets
    ndirs, = struct.unpack_from('<I', d, opt + 92)
    if ndirs > 6:
        drva, dsize = struct.unpack_from('<II', d, opt + 96 + 8 * 6)
        if drva and dsize:
            for o, vsize, va, rsize, rptr in secs:
                if va <= drva < va + max(vsize, rsize):
                    base = newoff(rptr + drva - va)
                    for k in range(dsize // 28):
                        e = base + 28 * k
                        rawptr, = struct.unpack_from('<I', out, e + 24)
                        if rawptr:
                            struct.pack_into('<I', out, e + 24, newoff(rawptr))
                    break
        if ndirs > 4 and struct.unpack_from('<II', d, opt + 96 + 8 * 4)[1]:
            return 'skipped: signed image'
    struct.pack_into('<I', out, opt + 36, PAGE)        # FileAlignment
    struct.pack_into('<I', out, opt + 60, up(hdr_end))  # SizeOfHeaders
    struct.pack_into('<I', out, opt + 64, 0)           # CheckSum (not checked for user mode)
    with open(path, 'wb') as f:
        f.write(out)
    return '%d -> %d bytes' % (len(d), len(out))


def main():
    for arg in sys.argv[1:]:
        paths = [arg]
        if os.path.isdir(arg):
            paths = [os.path.join(r, n) for r, _, ns in os.walk(arg) for n in ns
                     if n.lower().endswith(('.dll', '.exe'))]
        for p in sorted(paths):
            r = align_file(p)
            if r:
                print('%-50s %s' % (os.path.relpath(p, arg) if os.path.isdir(arg) else p, r))


if __name__ == '__main__':
    main()
