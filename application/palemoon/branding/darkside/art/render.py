#!/usr/bin/env python3
"""Render the Darkside artwork: logo, icons, throbber, splash screen, about box.

The logo is the moon's night side: a dark, faintly earthlit disc with a thin
sunlit crescent on one limb. Everything is drawn procedurally with numpy so it
can be re-rendered at any size.

    render.py <outdir>                 previews
    render.py --branding <brandingdir>  all branding files
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

FONT_BOLD = "/usr/share/texmf/fonts/opentype/public/tex-gyre/texgyreadventor-bold.otf"
FONT_REG = "/usr/share/texmf/fonts/opentype/public/tex-gyre/texgyreadventor-regular.otf"


def _noise(n, seed, octaves=5):
    """Smooth value noise in [0,1], n x n."""
    rng = np.random.default_rng(seed)
    out = np.zeros((n, n))
    amp, total = 1.0, 0.0
    for o in range(octaves):
        g = 4 * 2 ** o
        grid = rng.random((g + 1, g + 1))
        img = Image.fromarray((grid * 255).astype(np.uint8)).resize((n, n), Image.BICUBIC)
        out += amp * np.asarray(img, dtype=float) / 255
        total += amp
        amp *= 0.5
    return out / total


def _craters(n, seed, count=18):
    """Height-ish map of soft craters (darker floors, light rims)."""
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[0:n, 0:n] / n
    m = np.zeros((n, n))
    for _ in range(count):
        cx, cy = rng.random(2)
        r = rng.uniform(0.03, 0.16)
        d = np.hypot(x - cx, y - cy) / r
        depth = rng.uniform(0.2, 0.5)
        m -= np.clip(1 - d, 0, 1) ** 2 * depth
        m += np.exp(-((d - 1) ** 2) / 0.03) * depth * 0.25
    return m


def moon(size, phase=None, light_angle=200.0, glow=True, seed=7):
    """RGBA image of the dark moon.

    light_angle: direction the sunlight comes from, in degrees (0 = right,
    90 = up). phase: 0 gives a thin crescent; larger values widen it.
    """
    if phase is None:
        # small sizes need a wider crescent to read at all
        phase = 0.12 if size >= 128 else 0.22 if size >= 32 else 0.32
    ss = 4 if size <= 64 else 2           # supersample small sizes
    n = size * ss
    pad = 0.08 if glow else 0.02
    rad = 0.5 - pad
    y, x = (np.mgrid[0:n, 0:n] + 0.5) / n
    dx, dy = (x - 0.5) / rad, (0.5 - y) / rad
    r2 = dx * dx + dy * dy
    inside = r2 <= 1.0
    dz = np.sqrt(np.clip(1 - r2, 0, 1))

    a = math.radians(light_angle)
    # light comes from behind the moon, so only a crescent is lit
    behind = 0.93 - phase
    lx, ly = math.cos(a) * math.sqrt(1 - behind ** 2), math.sin(a) * math.sqrt(1 - behind ** 2)
    lz = -behind
    lam = dx * lx + dy * ly + dz * lz

    # maria: broad dark patches, as on the real moon
    maria = np.clip((_noise(n, seed + 5, 3) - 0.5) * 3, 0, 1)
    surface = 0.62 + 0.38 * _noise(n, seed) + 0.45 * _craters(n, seed + 1) - 0.25 * maria
    if size <= 48:
        # icons: detail turns to mush at this size; keep the shape clean
        surface = 0.85 + 0.15 * _noise(n, seed, 2)
    surface = np.clip(surface, 0.15, 1.2)

    # sunlit crescent: sharp terminator, slight limb glow
    sun = np.clip(lam * 6, 0, 1) ** 0.8
    # earthshine: very faint blue-grey on the night side, brighter toward the
    # side facing the viewer
    earth = (0.10 + 0.10 * dz) * (1.6 if size <= 32 else 1.0)
    rgb_sun = np.stack([1.0, 0.97, 0.88])[:, None, None] * surface * 1.15
    rgb_night = np.stack([0.30, 0.36, 0.55])[:, None, None] * surface * earth * 2.2
    rgb = rgb_night * (1 - sun) + rgb_sun * sun

    # thin cool rim on the dark limb so the disc reads on dark backgrounds
    rim = np.exp(-((np.sqrt(r2) - 1.0) ** 2) / (0.0012 if size > 48 else 0.006)) * inside
    rgb += np.stack([0.25, 0.32, 0.55])[:, None, None] * rim * (0.9 if size > 48 else 1.6)

    alpha = np.clip((1.0 - np.sqrt(r2)) * n * rad, 0, 1)

    img = np.zeros((n, n, 4))
    img[..., :3] = np.clip(rgb.transpose(1, 2, 0), 0, 1)
    img[..., 3] = alpha

    out = Image.fromarray((img * 255).astype(np.uint8), "RGBA")

    if glow:
        # halo around the lit crescent
        halo = np.clip(sun * inside, 0, 1)
        h = Image.fromarray((halo * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(n * 0.045))
        h = np.asarray(h, dtype=float) / 255 * 0.85
        base = np.zeros((n, n, 4))
        base[..., 0], base[..., 1], base[..., 2] = 0.75, 0.82, 1.0
        base[..., 3] = h * (1 - alpha)
        g = Image.fromarray((base * 255).astype(np.uint8), "RGBA")
        g.alpha_composite(out)
        out = g

    return out.resize((size, size), Image.LANCZOS)


def throbber(size, frames=16, outdir=None, name="throbber"):
    """Frames where the sunlit crescent travels round the limb."""
    imgs = []
    for i in range(frames):
        ang = 90 - 360.0 * i / frames
        imgs.append(moon(size, light_angle=ang, glow=False))
    if outdir:
        # preview GIF on a light toolbar colour
        bg = []
        for im in imgs:
            b = Image.new("RGBA", im.size, (212, 208, 200, 255))
            b.alpha_composite(im)
            bg.append(b.convert("RGB"))
        bg[0].save(os.path.join(outdir, f"{name}{size}-preview.gif"), save_all=True,
                   append_images=bg[1:], duration=70, loop=0)
        strip = Image.new("RGBA", (size * frames, size))
        for i, im in enumerate(imgs):
            strip.paste(im, (i * size, 0))
        strip.save(os.path.join(outdir, f"{name}{size}-strip.png"))
    return imgs


def splash(w=480, h=300):
    """Netscape 7 / Mozilla Suite style splash: night-sky panel, moon, wordmark."""
    y, x = np.mgrid[0:h, 0:w]
    t = y / h
    top = np.array([0.07, 0.10, 0.24])
    bot = np.array([0.00, 0.01, 0.05])
    sky = top[None, None, :] * (1 - t[..., None]) + bot[None, None, :] * t[..., None]
    # subtle diagonal sheen, like the Netscape 7 panels
    sky += 0.05 * np.exp(-((x / w - y / h * 0.6 - 0.15) ** 2) / 0.02)[..., None]
    rng = np.random.default_rng(3)
    img = Image.fromarray((np.clip(sky, 0, 1) * 255).astype(np.uint8), "RGB").convert("RGBA")
    d = ImageDraw.Draw(img)
    for _ in range(170):
        sx, sy = rng.integers(0, w), rng.integers(0, int(h * 0.82))
        v = int(rng.uniform(90, 255))
        if rng.random() < 0.08:
            d.ellipse([sx - 1, sy - 1, sx + 1, sy + 1], fill=(v, v, min(255, v + 20), 255))
        else:
            d.point((sx, sy), fill=(v, v, min(255, v + 20), 255))

    m = moon(300, phase=0.06, light_angle=160)
    img.alpha_composite(m, (w - 230, -40))

    f_big = ImageFont.truetype(FONT_BOLD, 58)
    f_small = ImageFont.truetype(FONT_REG, 13)
    f_tag = ImageFont.truetype(FONT_REG, 15)
    txt = Image.new("RGBA", img.size)
    td = ImageDraw.Draw(txt)
    td.text((30, 150), "Darkside", font=f_big, fill=(236, 240, 255, 255))
    td.text((34, 216), "internet suite for Windows 98 and Me", font=f_tag, fill=(170, 182, 220, 255))
    shadow = txt.filter(ImageFilter.GaussianBlur(3))
    sh = np.asarray(shadow).copy()
    sh[..., :3] = 0
    img.alpha_composite(Image.fromarray(sh), (2, 2))
    img.alpha_composite(txt)

    # status strip
    d = ImageDraw.Draw(img)
    d.rectangle([0, h - 34, w, h], fill=(8, 10, 22, 255))
    d.line([0, h - 34, w, h - 34], fill=(60, 72, 120, 255))
    d.text((40, h - 25), "Starting Darkside...", font=f_small, fill=(190, 198, 225, 255))
    d.text((w - 12, h - 25), "Version 35.0", font=f_small, fill=(120, 130, 170, 255), anchor="ra")
    th = moon(20, light_angle=90, glow=False)
    img.alpha_composite(th, (12, h - 27))
    return img.convert("RGB")


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    moon(1024).save(os.path.join(out, "logo1024.png"))
    for s in (256, 128, 64, 48, 32, 16):
        moon(s, glow=s >= 48).save(os.path.join(out, f"logo{s}.png"))
    throbber(16, outdir=out)
    throbber(32, outdir=out)
    splash().save(os.path.join(out, "splash.png"))


if __name__ == "__main__" and not (len(sys.argv) > 1 and sys.argv[1] == "--branding"):
    main()


# ---------------------------------------------------------------------------
# Branding files

def write_ico(path, images):
    """Write a Windows icon that works on 9x as well as XP+.

    For each image: a 4-bit (16 and 32 px only), an 8-bit and a 32-bit
    (alpha) DIB entry. 9x picks the palette entries, XP the alpha ones.
    No PNG-compressed entries: 9x can't parse them.
    """
    import struct

    def dib(im, bpp):
        w, h = im.size
        rgba = np.asarray(im.convert("RGBA")).astype(float)
        a = rgba[..., 3:4] / 255
        if bpp == 32:
            px = rgba.astype(np.uint8)
            px[rgba[..., 3] < 128] = 0
            bgra = px[..., [2, 1, 0, 3]][::-1]
            xor = bgra.tobytes()
            palette = b""
        else:
            # composite edges onto a mid grey, then quantize
            face = np.array([128, 128, 128], float)  # between title-bar blue and 3D face grey
            rgb = (rgba[..., :3] * a + face * (1 - a)).astype(np.uint8)
            q = Image.fromarray(rgb, "RGB").quantize(colors=15 if bpp == 4 else 255,
                                                     method=Image.MEDIANCUT, dither=Image.NONE)
            pal = q.getpalette()[: (16 if bpp == 4 else 256) * 3]
            pal += [0] * ((16 if bpp == 4 else 256) * 3 - len(pal))
            palette = b"".join(bytes([pal[i * 3 + 2], pal[i * 3 + 1], pal[i * 3], 0])
                               for i in range(len(pal) // 3))
            idx = np.asarray(q).copy()
            # 9x draws icons as (screen AND mask) XOR colour, so a pixel the
            # mask makes transparent must have colour 0 (black) or it shows
            # as a box. Reserve the last palette slot for black.
            n = 16 if bpp == 4 else 256
            used = len(set(idx.flatten().tolist()))
            black = n - 1 if used < n else int(np.argmin(np.asarray(pal).reshape(-1, 3).sum(1)))
            pal[black * 3:black * 3 + 3] = [0, 0, 0]
            palette = b"".join(bytes([pal[i * 3 + 2], pal[i * 3 + 1], pal[i * 3], 0])
                               for i in range(len(pal) // 3))
            idx[rgba[..., 3] < 128] = black
            idx = idx[::-1]
            rows = []
            for r in idx:
                if bpp == 8:
                    b = bytes(r)
                else:
                    b = bytes((int(r[i]) << 4) | (int(r[i + 1]) if i + 1 < w else 0)
                              for i in range(0, w, 2))
                b += b"\0" * ((4 - len(b) % 4) % 4)
                rows.append(b)
            xor = b"".join(rows)
        # AND mask: 1 = transparent
        mask = (rgba[..., 3] < 128)[::-1]
        mrows = []
        for r in mask:
            bits = np.packbits(r.astype(np.uint8)).tobytes()
            bits += b"\0" * ((4 - len(bits) % 4) % 4)
            mrows.append(bits)
        andm = b"".join(mrows)
        hdr = struct.pack("<IiiHHIIiiII", 40, w, h * 2, 1, bpp, 0, len(xor) + len(andm), 0, 0,
                          0 if bpp == 32 else (16 if bpp == 4 else 256), 0)
        return hdr + palette + xor + andm

    entries = []
    for im in images:
        s = im.size[0]
        for bpp in ((4, 8, 32) if s <= 32 else (8, 32)):
            entries.append((s, bpp, dib(im, bpp)))
    out = struct.pack("<HHH", 0, 1, len(entries))
    off = 6 + 16 * len(entries)
    body = b""
    for s, bpp, data in entries:
        out += struct.pack("<BBBBHHII", s if s < 256 else 0, s if s < 256 else 0,
                           16 if bpp == 4 else 0, 0, 1, bpp, len(data), off + len(body))
        body += data
    with open(path, "wb") as f:
        f.write(out + body)


def wordmark(size, color=(236, 240, 255, 255), shadow=True):
    f = ImageFont.truetype(FONT_BOLD, size)
    box = f.getbbox("Darkside")
    im = Image.new("RGBA", (box[2] + size // 6, box[3] + size // 6))
    d = ImageDraw.Draw(im)
    if shadow:
        sh = Image.new("RGBA", im.size)
        ImageDraw.Draw(sh).text((3, 3), "Darkside", font=f, fill=(0, 0, 0, 200))
        im.alpha_composite(sh.filter(ImageFilter.GaussianBlur(max(1, size // 25))))
    d.text((0, 0), "Darkside", font=f, fill=color)
    return im


def night_sky(w, h, seed=3, stars=None):
    y, x = np.mgrid[0:h, 0:w]
    t = y / h
    top = np.array([0.07, 0.10, 0.24])
    bot = np.array([0.00, 0.01, 0.05])
    sky = top[None, None, :] * (1 - t[..., None]) + bot[None, None, :] * t[..., None]
    sky += 0.05 * np.exp(-((x / w - y / h * 0.6 - 0.15) ** 2) / 0.02)[..., None]
    img = Image.fromarray((np.clip(sky, 0, 1) * 255).astype(np.uint8), "RGB").convert("RGBA")
    d = ImageDraw.Draw(img)
    rng = np.random.default_rng(seed)
    for _ in range(stars or int(w * h / 850)):
        sx, sy = rng.integers(0, w), rng.integers(0, h)
        v = int(rng.uniform(90, 255))
        if rng.random() < 0.08:
            d.ellipse([sx - 1, sy - 1, sx + 1, sy + 1], fill=(v, v, min(255, v + 20), 255))
        else:
            d.point((sx, sy), fill=(v, v, min(255, v + 20), 255))
    return img


def document_icon(size):
    """A page with a folded corner and the moon on it (for .htm files)."""
    ss = 8
    n = size * ss
    im = Image.new("RGBA", (n, n))
    d = ImageDraw.Draw(im)
    l, t, r, b = n * 0.16, n * 0.04, n * 0.84, n * 0.96
    fold = n * 0.22
    d.polygon([(l, t), (r - fold, t), (r, t + fold), (r, b), (l, b)], fill=(255, 255, 255, 255),
              outline=(90, 90, 110, 255), width=ss)
    d.polygon([(r - fold, t), (r - fold, t + fold), (r, t + fold)], fill=(210, 214, 228, 255),
              outline=(90, 90, 110, 255), width=ss)
    im = im.resize((size, size), Image.LANCZOS)
    m = moon(max(8, int(size * 0.62)), glow=False)
    im.alpha_composite(m, ((size - m.size[0]) // 2, int(size * 0.30)))
    return im


def branding(dest):
    """Write every branding file into the branding directory `dest`."""
    j = lambda *p: os.path.join(dest, *p)
    icons = {s: moon(s, glow=False) for s in (16, 32, 48, 64, 128, 256)}
    for s in (16, 32, 48):
        icons[s].save(j(f"default{s}.png"))
    icons[128].save(j("mozicon128.png"))
    icons[48].save(j("content", "icon48.png"))
    icons[64].save(j("content", "icon64.png"))
    write_ico(j("firefox.ico"), [icons[48], icons[32], icons[16]])
    write_ico(j("document.ico"), [document_icon(48), document_icon(32), document_icon(16)])

    logo = moon(384)
    logo.save(j("content", "about-logo@2x.png"))
    logo.resize((192, 192), Image.LANCZOS).save(j("content", "about-logo.png"))
    # about.png: logo above the wordmark (about:home, about:)
    ab = Image.new("RGBA", (300, 236))
    ab.alpha_composite(moon(170), (65, 0))
    wm = wordmark(52, color=(40, 44, 70, 255), shadow=False)
    ab.alpha_composite(wm, ((300 - wm.size[0]) // 2, 168))
    ab.save(j("content", "about.png"))

    # about dialog: night sky, moon to the right, wordmark top left
    bg = night_sky(700, 410, seed=11)
    bg.alpha_composite(moon(460, light_angle=160), (380, -60))
    wm = wordmark(64)
    bg.alpha_composite(wm, (40, 40))
    sub = ImageDraw.Draw(bg)
    sub.text((44, 118), "internet suite for Windows 98 and Me",
             font=ImageFont.truetype(FONT_REG, 17), fill=(170, 182, 220, 255))
    bg.convert("RGB").save(j("content", "about-background.png"))

    # Windows 8+ tiles (harmless elsewhere)
    for name, s in (("VisualElements_150.png", 270), ("VisualElements_70.png", 126)):
        moon(s).save(j(name))

    # NSIS images (24-bit BMP)
    wm_img = night_sky(164, 314, seed=5)
    wm_img.alpha_composite(moon(230, light_angle=150), (-40, 60))
    w2 = wordmark(30)
    wm_img.alpha_composite(w2, ((164 - w2.size[0]) // 2, 262))
    wm_img.convert("RGB").save(j("wizWatermark.bmp"))
    hd = Image.new("RGBA", (150, 57), (255, 255, 255, 255))
    hd.alpha_composite(moon(52, glow=False), (92, 2))
    hd.convert("RGB").save(j("wizHeader.bmp"))
    hd.transpose(Image.FLIP_LEFT_RIGHT).convert("RGB").save(j("wizHeaderRTL.bmp"))
    an = Image.new("RGBA", (239, 42), (255, 255, 255, 255))
    w3 = wordmark(34, color=(30, 34, 60, 255), shadow=False)
    an.alpha_composite(w3, (4, 0))
    an.convert("RGB").convert("P", palette=Image.ADAPTIVE).save(j("appname.bmp"))

    # throbber for the browser UI (tab and toolbar), and the splash
    os.makedirs(j("content", "throbber"), exist_ok=True)
    for s in (16, 32, 36):
        fr = throbber(s)
        fr[0].save(j("content", "throbber", f"throbber{s}.png"), save_all=True,
                   append_images=fr[1:], duration=70, loop=0)       # APNG
        fr[0].save(j("content", "throbber", f"throbber{s}-still.png"))
    sp = splash()
    sp.save(j("splash.bmp"))
    # splash throbber strip, composited onto the status strip colour
    strip = Image.new("RGB", (20 * 16, 20), (8, 10, 22))
    for i, f in enumerate(throbber(20)):
        tile = Image.new("RGBA", (20, 20), (8, 10, 22, 255))
        tile.alpha_composite(f)
        strip.paste(tile.convert("RGB"), (i * 20, 0))
    strip.save(j("splash-throbber.bmp"))


if __name__ == "__main__" and len(sys.argv) > 2 and sys.argv[1] == "--branding":
    branding(sys.argv[2])
