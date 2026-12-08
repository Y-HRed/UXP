#!/usr/bin/env python3
"""Drive the Windows Me QEMU VM through its HMP monitor socket.

  vm.py cmd "<hmp command>"      run a monitor command, print the reply
  vm.py shot [name]              screenshot -> shots/<name>.png (prints path)
  vm.py text                     print the text-mode screen
  vm.py type "text"              type text ({ENTER} = Enter); ASCII only
  vm.py keys k1 k2 ...           send key combos, e.g. ret, alt-f4, ctrl-alt-delete
  vm.py mouse dx dy [btn]        relative mouse move, optional click (1=left, 2=right)
"""
import os, socket, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
SOCK = os.path.join(HERE, "mon.sock")
SHOTS = os.path.join(HERE, "shots")

KEYMAP = {
    " ": "spc", "\n": "ret", "\t": "tab", "-": "minus", "=": "equal", "[": "bracket_left",
    "]": "bracket_right", ";": "semicolon", "'": "apostrophe", "`": "grave_accent",
    "\\": "backslash", ",": "comma", ".": "dot", "/": "slash",
    "_": "shift-minus", "+": "shift-equal", "{": "shift-bracket_left", "}": "shift-bracket_right",
    ":": "shift-semicolon", '"': "shift-apostrophe", "~": "shift-grave_accent", "|": "shift-backslash",
    "<": "shift-comma", ">": "shift-dot", "?": "shift-slash",
    "!": "shift-1", "@": "shift-2", "#": "shift-3", "$": "shift-4", "%": "shift-5",
    "^": "shift-6", "&": "shift-7", "*": "shift-8", "(": "shift-9", ")": "shift-0",
}


def hmp(command, wait=0.3):
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    s.connect(SOCK)
    s.settimeout(2)
    buf = b""
    try:
        buf += s.recv(65536)  # banner + prompt
    except socket.timeout:
        pass
    s.sendall(command.encode() + b"\n")
    time.sleep(wait)
    out = b""
    try:
        while True:
            chunk = s.recv(65536)
            if not chunk:
                break
            out += chunk
            if out.rstrip().endswith(b"(qemu)"):
                break
    except socket.timeout:
        pass
    s.close()
    text = out.decode(errors="replace").replace("\r", "")
    lines = [l for l in text.split("\n") if not l.startswith("(qemu)") and l.strip() != command.strip()]
    return "\n".join(l for l in lines if l.strip())


def key_for(ch):
    if ch in KEYMAP:
        return KEYMAP[ch]
    if ch.isalpha():
        return ("shift-" + ch.lower()) if ch.isupper() else ch
    if ch.isdigit():
        return ch
    raise ValueError("no key for %r" % ch)


def main():
    a = sys.argv[1:]
    if not a:
        print(__doc__)
        return
    if a[0] == "cmd":
        print(hmp(" ".join(a[1:]), wait=1.0))
    elif a[0] == "shot":
        os.makedirs(SHOTS, exist_ok=True)
        name = a[1] if len(a) > 1 else time.strftime("%H%M%S")
        path = os.path.join(SHOTS, name + ".png")
        if os.path.exists(path):
            os.remove(path)
        for attempt in range(3):
            r = hmp("screendump %s -f png" % path, wait=1.0)
            for _ in range(20):
                if os.path.exists(path) and os.path.getsize(path) > 0:
                    break
                time.sleep(0.2)
            if os.path.exists(path) and os.path.getsize(path) > 0:
                break
        print(path if os.path.exists(path) else "screendump failed: " + r)
    elif a[0] == "text":
        # text-mode screen (screendump renders text mode as black)
        f = os.path.join(HERE, "vga.bin")
        if os.path.exists(f): os.remove(f)
        hmp('pmemsave 753664 4000 "%s"' % f, wait=0.5)
        for _ in range(20):
            if os.path.exists(f) and os.path.getsize(f) == 4000: break
            time.sleep(0.2)
        d = open(f, "rb").read()[0::2].decode("cp437")
        rows = [d[i*80:(i+1)*80].rstrip() for i in range(25)]
        while rows and not rows[-1]: rows.pop()
        print("\n".join(rows))
    elif a[0] == "type":
        text = " ".join(a[1:]).replace("{ENTER}", "\n")
        for ch in text:
            hmp("sendkey " + key_for(ch), wait=0.05)
            time.sleep(0.04)
    elif a[0] == "keys":
        for k in a[1:]:
            hmp("sendkey " + k, wait=0.1)
            time.sleep(0.15)
    elif a[0] == "wheel":
        # wheel notches: positive scrolls down
        for i in range(abs(int(a[1]))):
            hmp("mouse_move 0 0 %d" % (1 if int(a[1]) > 0 else -1), wait=0.05)
            time.sleep(float(a[2]) if len(a) > 2 else 0.1)
    elif a[0] == "mouse":
        dx, dy = int(a[1]), int(a[2])
        # move in steps; PS/2 relative motion is clamped per event
        steps = max(1, max(abs(dx), abs(dy)) // 40)
        for i in range(steps):
            hmp("mouse_move %d %d" % (dx // steps, dy // steps), wait=0.05)
        if len(a) > 3:
            btn = {"1": 1, "2": 2}[a[3]]
            hmp("mouse_button %d" % btn, wait=0.1)
            hmp("mouse_button 0", wait=0.1)
    else:
        print(__doc__)


if __name__ == "__main__":
    main()
