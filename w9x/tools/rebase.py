#!/usr/bin/env python3
"""Give Darkside's DLLs fixed, non-overlapping base addresses.

  rebase.py <dir> [--base 0x30000000]

MinGW picks each DLL's preferred base from a hash of its name, and several of
ours overlap (xul.dll with hunspell.dll, mozjs.dll with lgpllibs.dll and
mozavcodec.dll, ...). On Windows 9x a DLL that cannot load at its preferred
base is relocated in full at load time: every page of a 56 MB xul.dll is read,
patched and backed by the swap file instead of being paged in from the DLL on
demand. Packing them into one free range avoids that.

Rewrites the DLLs in place (relocations applied, ImageBase updated; the
relocation table is kept, so a clash with something else still loads).
"""
import argparse, os, struct, sys
import pefile

# Ours, roughly in load order. Anything else (unicows.dll, system DLLs) is left alone.
ORDER = ["mozglue.dll", "nss3.dll", "lgpllibs.dll", "mozsqlite3.dll", "hunspell.dll",
         "icu78.dll", "mozjs.dll", "gkmedias.dll", "xul.dll", "freebl3.dll", "softokn3.dll",
         "nssdbm3.dll", "nssckbi.dll", "mozavutil.dll", "mozavcodec.dll",
         "browser/components/browsercomps.dll"]
ALIGN = 0x10000


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("dir")
    ap.add_argument("--base", type=lambda s: int(s, 0), default=0x30000000)
    a = ap.parse_args()

    files = {}
    for root, _, names in os.walk(a.dir):
        for n in names:
            rel = os.path.relpath(os.path.join(root, n), a.dir).replace(os.sep, "/").lower()
            files[rel] = os.path.join(root, n)
    order = [f for f in ORDER if f in files]
    extra = sorted(f for f in files if f.endswith(".dll") and f not in ORDER and f != "unicows.dll")
    addr = a.base
    for rel in order + extra:
        path = files[rel]
        pe = pefile.PE(path, fast_load=True)
        pe.parse_data_directories(directories=[
            pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_BASERELOC"]])
        size = pe.OPTIONAL_HEADER.SizeOfImage
        old = pe.OPTIONAL_HEADER.ImageBase
        if not hasattr(pe, "DIRECTORY_ENTRY_BASERELOC"):
            print("%-36s %08x (no relocations, left)" % (rel, old))
            continue
        if old != addr:
            # Patch the file bytes directly: pefile's own relocate+write also
            # rewrites the import thunks, which breaks the import table.
            data = bytearray(pe.__data__)
            delta = (addr - old) & 0xFFFFFFFF
            for block in pe.DIRECTORY_ENTRY_BASERELOC:
                for e in block.entries:
                    if e.type == 0:            # IMAGE_REL_BASED_ABSOLUTE: padding
                        continue
                    if e.type != 3:            # only HIGHLOW exists in PE32
                        sys.exit("%s: relocation type %d" % (rel, e.type))
                    off = pe.get_offset_from_rva(e.rva)
                    v = struct.unpack_from("<I", data, off)[0]
                    struct.pack_into("<I", data, off, (v + delta) & 0xFFFFFFFF)
            struct.pack_into("<I", data, pe.OPTIONAL_HEADER.get_file_offset() + 28, addr)
            pe.close()
            with open(path, "wb") as f:
                f.write(data)
        print("%-36s %08x -> %08x  size %08x" % (rel, old, addr, size))
        addr = (addr + size + ALIGN - 1) // ALIGN * ALIGN
    print("end %08x" % addr)
    if addr > 0x60000000:
        sys.exit("range too large")


if __name__ == "__main__":
    main()
