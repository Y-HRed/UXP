#!/usr/bin/env python3
"""Summarize a DARKSIDE_PROFILE capture (see darksideProfiler.cpp).

  profile.py PROFILE.BIN <dir with unstripped binaries> [--from MS] [--to MS]
             [--thread TID] [--top N] [--stacks N]

Symbolizes with i686-w64-mingw32-addr2line against the DWARF in the
unstripped binaries (normally <objdir>/dist/bin). Prints, per thread, how many
samples it got, the functions it was in most (self), the functions most often
on its stack (inclusive), and the most common stacks.
"""
import argparse, bisect, collections, os, struct, subprocess, sys

ADDR2LINE = "i686-w64-mingw32-addr2line"


def read(path):
    data = open(path, "rb").read()
    mods, samples = [], []
    i = 0
    while i < len(data):
        t = data[i:i + 1]
        i += 1
        if t == b"M":
            base, size, ln = struct.unpack_from("<IIH", data, i)
            i += 10
            name = data[i:i + ln].decode("latin-1")
            i += ln
            mods.append((base, size, name))
        elif t == b"S":
            if i + 10 > len(data):
                break
            ms, tid, n = struct.unpack_from("<IIH", data, i)
            i += 10
            pcs = struct.unpack_from("<%dI" % n, data, i)
            i += 4 * n
            samples.append((ms, tid, pcs))
        else:
            break  # truncated tail
    return mods, samples


def image_base(path):
    with open(path, "rb") as f:
        hdr = f.read(1024)
    pe = struct.unpack_from("<I", hdr, 0x3C)[0]
    return struct.unpack_from("<I", hdr, pe + 24 + 28)[0]


class Symbolizer:
    def __init__(self, mods, bindir):
        self.mods = sorted(mods)
        self.bindir = bindir
        self.cache = {}
        self.files = {}
        for name in os.listdir(bindir):
            self.files[name.lower()] = os.path.join(bindir, name)

    def module(self, pc):
        for base, size, name in self.mods:
            if base <= pc < base + size:
                return base, name
        return None, None

    def resolve_all(self, pcs):
        by_mod = collections.defaultdict(list)
        for pc, k in pcs:
            base, name = self.module(pc)
            if name is None:
                self.cache[(pc, k)] = "?%08x" % pc
                continue
            short = name.replace("\\", "/").split("/")[-1].lower()
            by_mod[(base, short)].append((pc, k))
        for (base, short), lst in by_mod.items():
            path = self.files.get(short)
            if not path:
                for pc, k in lst:
                    self.cache[(pc, k)] = "%s!%x" % (short, pc - base)
                continue
            ib = image_base(path)
            if os.path.getsize(path) > 400 * 1024 * 1024:
                # addr2line needs several GB for xul.dll's DWARF; the COFF
                # symbol table (function names only) is enough here
                addrs, names = self.nm(path)
                for pc, k in lst:
                    a = ib + pc - base - (0 if k == 0 else 1)
                    i = bisect.bisect_right(addrs, a) - 1
                    fn = names[i] if i >= 0 else "%s!%x" % (short, pc - base)
                    self.cache[(pc, k)] = "%s %s" % (short.split(".")[0], fn)
                continue
            # return addresses point after the call; look up pc-1 for callers
            addrs = ["%x" % (ib + pc - base - (0 if k == 0 else 1)) for pc, k in lst]
            out = subprocess.run([ADDR2LINE, "-f", "-C", "-e", path], input="\n".join(addrs),
                                 capture_output=True, text=True).stdout.splitlines()
            for j, (pc, k) in enumerate(lst):
                fn = out[2 * j] if 2 * j < len(out) else "??"
                if fn == "??":
                    fn = "%s!%x" % (short, pc - base)
                self.cache[(pc, k)] = "%s %s" % (short.split(".")[0], fn)

    def nm(self, path):
        out = subprocess.run(["i686-w64-mingw32-nm", "-n", "--defined-only", path],
                             capture_output=True, text=True).stdout.splitlines()
        addrs, names = [], []
        for line in out:
            p = line.split(None, 2)
            if len(p) == 3 and p[1] in "tT":
                addrs.append(int(p[0], 16))
                names.append(p[2].lstrip("_"))
        return addrs, names

    def name(self, pc, leaf):
        return self.cache.get((pc, 0 if leaf else 1), "?%08x" % pc)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("profile")
    ap.add_argument("bindir")
    ap.add_argument("--from", dest="t0", type=int, default=0)
    ap.add_argument("--to", dest="t1", type=int, default=1 << 31)
    ap.add_argument("--thread", type=lambda s: int(s, 0))
    ap.add_argument("--top", type=int, default=25)
    ap.add_argument("--stacks", type=int, default=8)
    a = ap.parse_args()

    mods, samples = read(a.profile)
    samples = [s for s in samples if a.t0 <= s[0] < a.t1 and (a.thread is None or s[1] == a.thread)]
    if not samples:
        sys.exit("no samples")
    sym = Symbolizer(mods, a.bindir)
    want = set()
    for _, _, pcs in samples:
        for k, pc in enumerate(pcs):
            want.add((pc, 0 if k == 0 else 1))
    sym.resolve_all(want)

    by_thread = collections.defaultdict(list)
    for s in samples:
        by_thread[s[1]].append(s)
    span = (samples[-1][0] - samples[0][0]) / 1000.0
    print("%d samples, %.1f s, %d threads" % (len(samples), span, len(by_thread)))
    for tid, lst in sorted(by_thread.items(), key=lambda kv: -len(kv[1])):
        selfc, incl, stacks = collections.Counter(), collections.Counter(), collections.Counter()
        for _, _, pcs in lst:
            names = [sym.name(pc, k == 0) for k, pc in enumerate(pcs)]
            selfc[names[0]] += 1
            for nm in set(names):
                incl[nm] += 1
            stacks[" < ".join(names[:6])] += 1
        print("\n=== thread %#x: %d samples (%.0f-%.0f ms)" % (tid, len(lst), lst[0][0], lst[-1][0]))
        print("-- self")
        for nm, c in selfc.most_common(a.top):
            print("%5.1f%%  %s" % (100.0 * c / len(lst), nm[:150]))
        print("-- inclusive")
        for nm, c in incl.most_common(a.top):
            print("%5.1f%%  %s" % (100.0 * c / len(lst), nm[:150]))
        print("-- stacks")
        for st, c in stacks.most_common(a.stacks):
            print("%5.1f%%  %s" % (100.0 * c / len(lst), st[:400]))


if __name__ == "__main__":
    main()
