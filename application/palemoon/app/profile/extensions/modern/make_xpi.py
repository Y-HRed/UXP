# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at http://mozilla.org/MPL/2.0/.

"""Zip a theme source directory into an XPI: make_xpi.py <srcdir> <out.xpi>"""
import os
import sys
import zipfile

SKIP = ('.md', 'UPSTREAM-COMMIT')

def main(src, out):
    tmp = out + '.tmp'
    with zipfile.ZipFile(tmp, 'w', zipfile.ZIP_DEFLATED) as z:
        for root, dirs, files in os.walk(src):
            dirs.sort()
            for f in sorted(files):
                if f.endswith(SKIP) or f in SKIP:
                    continue
                path = os.path.join(root, f)
                z.write(path, os.path.relpath(path, src).replace(os.sep, '/'))
    if os.path.exists(out):
        os.remove(out)
    os.rename(tmp, out)

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
