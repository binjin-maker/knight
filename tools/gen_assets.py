#!/usr/bin/env python3
# Generates res/atlas.png + build/assets_gen.h (sprite rects) + build/weapons_gen.h (weapon table).
import os, math, random, hashlib
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
OUT_PNG = os.path.join(ROOT, "res", "atlas.png")
OUT_H = os.path.join(ROOT, "build", "assets_gen.h")
OUT_W = os.path.join(ROOT, "build", "weapons_gen.h")
PREVIEW = os.environ.get("KS_PREVIEW")

def hx(s, a=255):
    s = s.lstrip("#")
    return (int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16), a)

def shade(c, f):
    return (max(0, min(255, int(c[0] * f))), max(0, min(255, int(c[1] * f))), max(0, min(255, int(c[2] * f))), c[3] if len(c) > 3 else 255)

def mix(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3)) + (255,)

def lift(c, d):
    return (max(0, min(255, c[0] + d)), max(0, min(255, c[1] + d)), max(0, min(255, c[2] + d)), 255)

OUTLINE = hx("1b1424")
CLEAR = (0, 0, 0, 0)

def rng_for(key):
    return random.Random(int(hashlib.md5(key.encode()).hexdigest()[:8], 16))

# ---------------------------------------------------------------- packer
sprites = []   # (name, img, px, py)
groups = {}

def add(name, img, px=None, py=None):
    if px == "bc": px, py = img.width // 2, img.height - 1
    if px is None: px = img.width // 2
    if py is None: py = img.height // 2
    sprites.append((name, img, px, py))
    return len(sprites) - 1

def group(name, imgs, px=None, py=None):
    base = len(sprites)
    for i, im in enumerate(imgs):
        add(f"{name}_{i}", im, px, py)
    groups[name] = (base, len(imgs))
    return base

def new(w, h):
    return Image.new("RGBA", (w, h), CLEAR)

def outline(im, col=OUTLINE, diag=False):
    w, h = im.size
    src = im.load()
    out = new(w + 2, h + 2)
    out.paste(im, (1, 1))
    o = out.load()
    for y in range(h + 2):
        for x in range(w + 2):
            if o[x, y][3] > 0: continue
            hit = False
            nb = [(1, 0), (-1, 0), (0, 1), (0, -1)]
            if diag: nb += [(1, 1), (-1, -1), (1, -1), (-1, 1)]
            for dx, dy in nb:
                sx, sy = x + dx - 1, y + dy - 1
                if 0 <= sx < w and 0 <= sy < h and src[sx, sy][3] > 0:
                    hit = True; break
            if hit: o[x, y] = col
    return out

def ascii_img(rows, pal):
    h = len(rows); w = max(len(r) for r in rows)
    im = new(w, h); p = im.load()
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch in pal and pal[ch] is not None:
                p[x, y] = pal[ch]
    return im

def flip(im):
    return im.transpose(Image.FLIP_LEFT_RIGHT)

# ---------------------------------------------------------------- biomes / tiles
BIOMES = [
    # name, floorA, floorB, seam, wallCap, wallFace, mortar, accent
    dict(key="forest", A="5f8a4e", B="587f48", seam="3f5c35", cap="4c6b4a", face="6e7b6a", mortar="4a5446", acc="8fc964", detail="7fae5c"),
    dict(key="ice", A="a9d3ea", B="9fc8e2", seam="7aa3c4", cap="dff3ff", face="7ea6c9", mortar="5d84a8", acc="ffffff", detail="c8ecff"),
    dict(key="crypt", A="5a5266", B="534b5e", seam="3a3444", cap="3d3547", face="5c5068", mortar="372f42", acc="9b7fb8", detail="6f6580"),
    dict(key="desert", A="d9b47a", B="d1ab70", seam="a9814d", cap="c99a5c", face="b98448", mortar="8a5f30", acc="f3d9a0", detail="e6c690"),
    dict(key="swamp", A="5c6b3e", B="556339", seam="3d4628", cap="4a4f31", face="6b5a3c", mortar="463a25", acc="9fbf3f", detail="728a45"),
    dict(key="volcano", A="4a3a3a", B="443434", seam="2b2020", cap="3a2a2a", face="5a3d35", mortar="2e1b17", acc="ff7a2a", detail="5e4646"),
    dict(key="castle", A="8a8a96", B="7f7f8b", seam="5c5c68", cap="6b6b7a", face="9a9aa8", mortar="5a5a66", acc="c23b3b", detail="9c9caa"),
    dict(key="lab", A="5d6b7a", B="566373", seam="3a4552", cap="3e4a57", face="6f8094", mortar="404c5a", acc="4ff0ff", detail="7a8a9c"),
    dict(key="hall", A="8e5c3a", B="875739", seam="55331f", cap="4a3226", face="6e2430", mortar="4a1a20", acc="e8b84a", detail="a0704a"),
]
NB = len(BIOMES)

def hall_wall(var):
    im = new(16, 48); p = im.load()
    paper, stripe, motif, gold = hx("6e2430"), hx("762838"), hx("8e3c48"), hx("c09a4a")
    for x in range(16):
        p[x, 0] = hx("2a1810"); p[x, 1] = hx("d4ac58") if x % 4 else hx("a8843c"); p[x, 2] = hx("8a5a32"); p[x, 3] = hx("4e3220")
        for y in range(4, 30):
            r = (y - 4) % 12
            c = stripe if x in (0, 8) else paper
            if (r == 0 or r == 2) and x == 4: c = motif
            if r == 1 and x in (3, 5): c = motif
            if r == 1 and x == 4: c = gold
            if (r == 6 or r == 8) and x == 12: c = motif
            if r == 7 and x in (11, 13): c = motif
            if r == 7 and x == 12: c = gold
            if y == 4: c = shade(c, 0.7)
            p[x, y] = c
        p[x, 30] = hx("3e1a20"); p[x, 31] = hx("b07c48"); p[x, 32] = hx("7a4e2c"); p[x, 33] = hx("4a2e1c")
        for y in range(34, 44):
            lx = x % 8
            if lx in (0, 7) or y in (34, 43): c = hx("5a3a22")
            elif lx == 1 or y == 35: c = hx("82583a")
            elif lx == 6 or y == 42: c = hx("4e3220")
            else: c = hx("6c4430") if (y + var) % 5 else hx("664030")
            p[x, y] = c
        p[x, 44] = hx("3a2418"); p[x, 45] = hx("6e4628"); p[x, 46] = hx("5a3a22"); p[x, 47] = hx("2a1810")
    return im

def plank_tile(b, alt, var):
    r = rng_for(f"plank{alt}{var}")
    base = hx(b["B"] if alt else b["A"]); seam = hx(b["seam"])
    im = new(16, 16); p = im.load()
    for pl in range(4):
        pc = lift(base, (-6, 4, -2, 7)[(pl + alt * 2 + var) % 4])
        for yy in range(3):
            for x in range(16):
                p[x, pl * 4 + yy] = lift(pc, 5) if yy == 0 else pc if yy == 1 else lift(pc, -5)
        for x in range(16): p[x, pl * 4 + 3] = seam
        for _ in range(r.randint(1, 2)):
            gx, gy, gl = r.randint(0, 13), pl * 4 + r.randint(0, 2), r.randint(2, 5)
            for k in range(gl):
                if gx + k < 16: p[gx + k, gy] = lift(pc, -13)
        if r.random() < 0.3:
            jx = r.randint(1, 14)
            for yy in range(3): p[jx, pl * 4 + yy] = seam
            p[jx + 1, pl * 4] = lift(pc, 14)
        if var == 5 and pl == 2:
            kx = r.randint(4, 11); p[kx, pl * 4 + 1] = lift(pc, -26); p[kx + 1, pl * 4 + 1] = lift(pc, -16)
    return im

def floor_tile(b, alt, var):
    if b["key"] == "hall": return plank_tile(b, alt, var)
    r = rng_for(f"floor{b['key']}{alt}{var}")
    base = hx(b["B"] if alt else b["A"])
    seam = hx(b["seam"])
    im = new(16, 16); p = im.load()
    key = b["key"]
    for y in range(16):
        for x in range(16):
            c = base
            n = r.random()
            if n < 0.12: c = lift(c, -6)
            elif n < 0.2: c = lift(c, 6)
            p[x, y] = c
    if key in ("forest", "crypt", "castle", "swamp", "volcano"):
        # flagstones: 2x2 stones per tile with seams
        for y in range(16):
            p[0, y] = lift(base, 10) if y % 8 != 7 else seam
        for x in range(16):
            p[x, 0] = lift(base, 10)
        for x in range(16):
            p[x, 15] = seam
        for y in range(16):
            p[15, y] = seam
        if key in ("forest", "crypt", "swamp"):
            off = 7 if var % 2 else 8
            for x in range(1, 15): p[x, off] = seam
            for x in range(1, 15): p[x, off + 1] = lift(base, 8)
            mx = 5 + var % 5
            for y in range(1, off): p[mx, y] = seam
            for y in range(off + 2, 15): p[(mx + 6) % 14 + 1, y] = seam
    elif key == "ice":
        for x in range(16): p[x, 15] = seam; p[x, 0] = lift(base, 18)
        for y in range(16): p[15, y] = seam; p[0, y] = lift(base, 14)
        for i in range(r.randint(0, 2)):
            cx, cy = r.randint(3, 12), r.randint(3, 12)
            for k in range(r.randint(2, 5)):
                if 0 < cx < 15 and 0 < cy < 15: p[cx, cy] = lift(base, 30)
                cx += r.choice([-1, 0, 1]); cy += r.choice([-1, 1])
    elif key == "desert":
        for x in range(16): p[x, 15] = seam; p[x, 0] = lift(base, 12)
        for y in range(16): p[15, y] = seam; p[0, y] = lift(base, 8)
        if var % 3 == 0:
            for x in range(2, 14): p[x, 7] = lift(base, -14)
    elif key == "lab":
        for x in range(16): p[x, 15] = seam; p[x, 0] = lift(base, 16)
        for y in range(16): p[15, y] = seam; p[0, y] = lift(base, 12)
        for (cx, cy) in ((3, 3), (12, 3), (3, 12), (12, 12)):
            p[cx, cy] = lift(base, -22)
        if var % 4 == 1:
            for x in range(4, 12): p[x, 8] = lift(base, -10)
    if key == "castle" and alt:
        for y in range(1, 15):
            for x in range(1, 15):
                p[x, y] = mix(p[x, y], hx("8e3a3a"), 0.55)
    if key == "volcano" and var in (2, 5):
        cx = r.randint(3, 12)
        for y in range(2, 14):
            if 0 < cx < 15: p[cx, y] = hx("ff6a1a") if y % 3 else hx("ffb347")
            cx += r.choice([-1, 0, 1])
    # cracks / detail
    if var in (3, 6):
        cx, cy = r.randint(3, 12), r.randint(3, 12)
        for k in range(r.randint(3, 6)):
            if 0 < cx < 15 and 0 < cy < 15: p[cx, cy] = seam
            cx += r.choice([-1, 1]); cy += r.choice([-1, 0, 1])
    return im

def wall_face(b, var):
    if b["key"] == "hall":
        return hall_wall(var).crop((0, 40, 16, 48))
    r = rng_for(f"face{b['key']}{var}")
    face = hx(b["face"]); mortar = hx(b["mortar"])
    im = new(16, 8); p = im.load()
    key = b["key"]
    for y in range(8):
        for x in range(16):
            c = face
            if r.random() < 0.15: c = lift(c, -8)
            p[x, y] = c
    if key == "lab":
        for x in range(16): p[x, 0] = lift(face, 25); p[x, 7] = shade(face, 0.55)
        for y in range(1, 7): p[0, y] = mortar
        for x in range(2, 14, 4): p[x, 3] = lift(face, -25); p[x + 1, 3] = lift(face, -25)
        if var % 2 == 0:
            for x in range(5, 11): p[x, 5] = hx(b["acc"])
    else:
        rowsy = (0, 4)
        for ri, y0 in enumerate(rowsy):
            off = (ri * 4 + var * 3) % 8
            for x in range(16):
                p[x, y0] = mortar if y0 > 0 else lift(face, 18)
            for x in range(off % 8, 16, 8):
                for y in range(y0 + 1, y0 + 4): p[x, y] = mortar
            for x in range(16):
                if p[x, y0 + 1] != mortar: p[x, y0 + 1] = lift(p[x, y0 + 1], 12)
        for x in range(16): p[x, 7] = shade(face, 0.6)
        if key == "forest" and var % 3 == 0:
            for x in range(r.randint(0, 6), 16, r.randint(3, 6)):
                for y in range(0, r.randint(2, 5)): p[x, y] = hx(b["acc"]) if y % 2 == 0 else hx("4f7a3a")
        if key == "ice":
            for x in range(16):
                if r.random() < 0.5: p[x, 0] = hx("ffffff")
    return im

def wall_cap(b, mask):
    # mask bits: 1=N wall,2=E wall,4=S wall,8=W wall
    cap = hx(b["cap"])
    im = new(16, 16); p = im.load()
    r = rng_for(f"cap{b['key']}{mask}")
    for y in range(16):
        for x in range(16):
            c = cap
            n = r.random()
            if n < 0.1: c = lift(c, -6)
            elif n < 0.18: c = lift(c, 6)
            p[x, y] = c
    hi = lift(cap, 26); lo = shade(cap, 0.7)
    if not mask & 1:
        for x in range(16): p[x, 0] = OUTLINE; p[x, 1] = hi
    if not mask & 4:
        for x in range(16): p[x, 15] = lo
    if not mask & 8:
        for y in range(16): p[0, y] = OUTLINE; p[1, y] = hi if y > 0 else p[1, y]
    if not mask & 2:
        for y in range(16): p[15, y] = OUTLINE; p[14, y] = lo if y > 1 else p[14, y]
    if b["key"] == "ice":
        for y in range(2, 6):
            for x in range(16):
                if p[x, y] != OUTLINE and r.random() < 0.3: p[x, y] = hx("ffffff")
    if b["key"] == "volcano" and mask in (5, 15, 10, 7, 13):
        cx = r.randint(4, 11)
        for y in range(3, 13):
            p[cx, y] = hx("ff6a1a"); cx += r.choice([-1, 0, 1]); cx = max(3, min(12, cx))
    return im

def door_tile(b, frame):
    # closed door: iron bars rising (16x24 incl. 8px rise)
    im = new(16, 24); p = im.load()
    metal = hx("6d6f7d"); dark = hx("3c3d48"); glow = hx(b["acc"])
    for y in range(24):
        for x in range(16):
            if x in (1, 5, 10, 14):
                p[x, y] = metal if y % 6 else lift(metal, 30)
            elif x in (2, 6, 11):
                p[x, y] = dark
    for x in range(16):
        p[x, 0] = OUTLINE; p[x, 1] = lift(metal, 40); p[x, 2] = metal; p[x, 21] = dark; p[x, 22] = metal; p[x, 23] = OUTLINE
    for x in (3, 8, 12):
        p[x, 11] = glow if frame else lift(glow, -40)
        p[x, 12] = glow
    return im

def shadow_tile():
    im = new(16, 16); p = im.load()
    for y in range(6):
        a = int(110 * (1 - y / 6))
        for x in range(16): p[x, y] = (10, 6, 16, a)
    return im

for bi, b in enumerate(BIOMES):
    group(f"FLOOR{bi}", [floor_tile(b, alt, v) for alt in (0, 1) for v in range(8)], 0, 0)
    group(f"FACE{bi}", [wall_face(b, v) for v in range(4)], 0, 0)
    group(f"CAP{bi}", [wall_cap(b, m) for m in range(16)], 0, 0)
    group(f"DOOR{bi}", [door_tile(b, f) for f in range(2)], 0, 8)
group("SHADOWN", [shadow_tile()], 0, 0)

# ---------------------------------------------------------------- decor & obstacles (per biome)
def blob(w, h, col, hi=None, lo=None, seed="b"):
    im = new(w, h); p = im.load()
    cx, cy = (w - 1) / 2, (h - 1) / 2
    for y in range(h):
        for x in range(w):
            d = ((x - cx) / (w / 2)) ** 2 + ((y - cy) / (h / 2)) ** 2
            if d <= 1.0:
                c = col
                if hi and (x - cx) + (y - cy) < -w * 0.25: c = hi
                if lo and (x - cx) + (y - cy) > w * 0.3: c = lo
                p[x, y] = c
    return im

def make_crate(top, side, band, key):
    im = new(16, 20); p = im.load()
    for y in range(20):
        for x in range(16):
            if y < 6: c = top if (x + y) % 5 else lift(top, -10)
            else: c = side if x % 5 else shade(side, 0.75)
            p[x, y] = c
    for x in range(16): p[x, 5] = shade(side, 0.6); p[x, 6] = lift(side, 20)
    for y in range(6, 20): p[0, y] = shade(side, 0.6); p[15, y] = shade(side, 0.6)
    for x in range(16):
        p[x, 12] = band; p[x, 13] = shade(band, 0.7)
    for y in range(6, 20):
        p[2, y] = band; p[13, y] = band
    return outline(im)

def make_barrel(col, band, sym):
    im = new(14, 18); p = im.load()
    for y in range(18):
        for x in range(14):
            edge = min(x, 13 - x)
            if y < 4:
                c = lift(col, 30) if 2 <= x <= 11 else col
            else:
                c = col if edge > 2 else shade(col, 0.75)
                if 4 <= x <= 6: c = lift(c, 25)
            p[x, y] = c
    for x in range(14):
        p[x, 4] = band; p[x, 15] = band
    for y in range(2):
        for x in (5, 6, 7, 8):
            p[x, 8 + y] = sym
    p[6, 10] = sym; p[7, 10] = sym; p[6, 11] = sym; p[7, 12] = sym
    return outline(im)

def make_pillar(col, hi, lo):
    im = new(14, 26); p = im.load()
    for y in range(26):
        for x in range(14):
            if y < 5 or y > 21:
                c = hi if y < 5 else col
            else:
                c = col if 2 < x < 11 else lo
                if 4 <= x <= 5: c = hi
                if x in (0, 1, 12, 13): c = CLEAR
            p[x, y] = c
    for x in range(14): p[x, 4] = lo; p[x, 22] = lo
    return outline(im)

def make_rock(col):
    im = blob(16, 13, col, lift(col, 25), shade(col, 0.7))
    p = im.load()
    for x in range(4, 9): p[x, 3] = lift(col, 40)
    return outline(im)

def make_tomb(col):
    im = new(12, 17); p = im.load()
    for y in range(17):
        for x in range(12):
            if y < 4 and (x - 5.5) ** 2 + (y - 4) ** 2 > 36: continue
            c = col if 2 < x < 9 else shade(col, 0.8)
            if x == 3: c = lift(col, 20)
            p[x, y] = c
    for x in (5, 6): p[x, 5] = shade(col, 0.5); p[x, 6] = shade(col, 0.5); p[x, 7] = shade(col, 0.5)
    for x in (4, 5, 6, 7): p[x, 6] = shade(col, 0.5)
    return outline(im)

def make_cactus():
    g = hx("4f9a3e"); d = hx("3a7a2e"); l = hx("7cc75a")
    rows = ["....gg....", "...gllg...", "...glgg...", "g..glgg...", "gg.glgg.gg", "ggggggg.gg",
            ".gglggg.gg", "...glgggg.", "...glggg..", "...glgg...", "...glgg...", "...gggg...", "..pppppp..", "..pPPPPp.."]
    im = ascii_img(rows, {"g": g, "l": l, "p": hx("b5603f"), "P": hx("8a4a30")})
    return outline(im)

def make_crystal(col):
    rows = ["....c....", "...cCc...", "...cCc..c", "..cCCcc.C", "..cCCcc.C", ".ccCCccCc", ".ccCCcccc", "ccccccccc", ".ddddddd."]
    im = ascii_img(rows, {"c": col, "C": lift(col, 60), "d": shade(col, 0.6)})
    return outline(im)

def make_server():
    im = new(14, 24); p = im.load()
    body = hx("2d3440"); hi = hx("46505f")
    for y in range(24):
        for x in range(14):
            p[x, y] = body if 1 < x < 12 else hi
    for y in range(4, 22, 4):
        for x in range(3, 11): p[x, y] = hx("1a1e26")
        p[4, y + 1] = hx("4ff0ff"); p[6, y + 1] = hx("7dff7a") if y % 8 else hx("ff5a5a")
    for x in range(14): p[x, 0] = hi; p[x, 1] = hi
    return outline(im)

def make_stump():
    rows = ["..bbbbbb..", ".bTTTTTTb.", "bTtttttTTb", "bTtTTTttTb", ".bTTTTTTb.", ".BBBBBBBB.", ".BbBBBbBB.", "BBbBBBbBBB", "BbBBbBBbBB"]
    im = ascii_img(rows, {"b": hx("6b4a2e"), "B": hx("5a3c24"), "T": hx("c9a06a"), "t": hx("a07a48")})
    return outline(im)

def make_iceblock():
    im = new(16, 20); p = im.load()
    for y in range(20):
        for x in range(16):
            c = hx("bfe8ff") if y < 6 else hx("8cc8ef")
            if (x + y) % 7 == 0: c = hx("e8f8ff")
            p[x, y] = (c[0], c[1], c[2], 235)
    for x in range(16): p[x, 6] = hx("6aa6d4")
    return outline(im, hx("2c4c74"))

def make_weaponrack():
    im = new(16, 22); p = im.load()
    wood = hx("8a5a32"); dk = hx("5e3a1e")
    for y in range(22):
        for x in range(16):
            if x in (1, 2, 13, 14) or y in (4, 5, 17, 18): p[x, y] = wood if y % 3 else dk
    for i, x in enumerate((4, 7, 10)):
        for y in range(1, 20): p[x, y] = hx("b8bcc8") if y < 14 else hx("6b4a2e")
        p[x, 0] = hx("e6e8f0")
    return outline(im)

def make_lavarock():
    im = make_rock(hx("3b2b2b")); p = im.load()
    for x in range(5, 11): p[x, 8] = hx("ff6a1a")
    p[7, 7] = hx("ffb347"); p[8, 9] = hx("ff6a1a")
    return im

def make_mushroom():
    rows = ["..rrrrr..", ".rrwrrrr.", "rrrrrwrrr", "rwrrrrrrr", "..sssss..", "...sss...", "...sSs...", "..sssss.."]
    return outline(ascii_img(rows, {"r": hx("b84a8a"), "w": hx("f0d0f0"), "s": hx("e8dcc0"), "S": hx("c8b890")}))

OBST = []  # per biome: (breakable crate, solid1, solid2, barrel)
for b in BIOMES:
    k = b["key"]
    if k == "forest": crate = make_crate(hx("b8864f"), hx("9a6a3c"), hx("6b4426"), k); s1 = make_stump(); s2 = make_rock(hx("8a8f84"))
    elif k == "ice": crate = make_crate(hx("c9a978"), hx("a5845a"), hx("7aa6c8"), k); s1 = make_iceblock(); s2 = make_crystal(hx("8fd8ff"))
    elif k == "crypt": crate = make_crate(hx("8a6a52"), hx("6b4f3c"), hx("4a3a5a"), k); s1 = make_tomb(hx("8a8496")); s2 = make_pillar(hx("6e6680"), hx("8f86a3"), hx("4c4558"))
    elif k == "desert": crate = make_crate(hx("d4a96a"), hx("b9884a"), hx("8a5f30"), k); s1 = make_cactus(); s2 = make_pillar(hx("d8b37a"), hx("ecd09a"), hx("a8834a"))
    elif k == "swamp": crate = make_crate(hx("8a7a4a"), hx("6b5c34"), hx("4a5a2a"), k); s1 = make_mushroom(); s2 = make_stump()
    elif k == "volcano": crate = make_crate(hx("6a4a3a"), hx("553a2c"), hx("aa4a2a"), k); s1 = make_lavarock(); s2 = make_pillar(hx("4a3a3a"), hx("6a5050"), hx("2e2222"))
    elif k == "castle": crate = make_crate(hx("b08050"), hx("8e643c"), hx("5a5a66"), k); s1 = make_weaponrack(); s2 = make_pillar(hx("a0a0ae"), hx("c4c4d0"), hx("6e6e7c"))
    elif k == "lab": crate = make_crate(hx("7a8696"), hx("5f6a78"), hx("e0c040"), k); s1 = make_server(); s2 = make_pillar(hx("5a6676"), hx("7c8a9c"), hx("3c4652"))
    else: crate = make_crate(hx("b8864f"), hx("9a6a3c"), hx("6b4426"), k); s1 = make_weaponrack(); s2 = make_pillar(hx("a0a0ae"), hx("c4c4d0"), hx("6e6e7c"))
    barrel = make_barrel(hx("c8402e"), hx("5a2a22"), hx("ffd23a"))
    OBST.append((crate, s1, s2, barrel))
for bi in range(NB):
    c, s1, s2, br = OBST[bi]
    group(f"OBST{bi}", [c, s1, s2, br], "bc")

def decor_set(b):
    k = b["key"]; out = []
    acc = hx(b["acc"]); det = hx(b["detail"])
    def tuft(c1, c2):
        return ascii_img(["..a..b..", ".a.a.b.b", "a.aab.b.", ".aaabb.."], {"a": c1, "b": c2})
    def pebbles(c):
        return ascii_img([".cc....", "cCc..c.", ".....cC", "..c...."], {"c": c, "C": lift(c, 30)})
    def flower(c):
        return ascii_img([".c.", "cwc", ".c.", ".g."], {"c": c, "w": hx("fff0a0"), "g": hx("4f8a3a")})
    def bones():
        return ascii_img(["w...w..", ".wwww..", "w...w.s", "....sss", "....s.s"], {"w": hx("e8e0d0"), "s": hx("d0c8b8")})
    def crack(c):
        return ascii_img(["c......", ".c...c.", "..ccc..", "..c..c.", ".c....c"], {"c": c})
    def puddle(c):
        return blob(10, 5, c, lift(c, 40), None)
    if k == "forest": out = [tuft(hx("8fc964"), hx("6fa64a")), tuft(hx("a6d978"), hx("7fb85a")), flower(hx("ff7aa8")), flower(hx("ffd84a")), pebbles(hx("8a8f84")), crack(hx("3f5c35"))]
    elif k == "ice": out = [pebbles(hx("ffffff")), crack(hx("7aa3c4")), puddle(hx("c8ecff")), ascii_img(["..w..", ".wCw.", "wCCCw", ".www."], {"w": hx("ffffff"), "C": hx("dff3ff")}), pebbles(hx("bfe0f4")), crack(hx("8ab6d6"))]
    elif k == "crypt": out = [bones(), crack(hx("3a3444")), ascii_img([".www.", "wewew", "wwwww", ".w.w."], {"w": hx("e8e0d0"), "e": hx("2a2030")}), pebbles(hx("7a7088")), ascii_img(["c.c.c", ".ccc.", "ccCcc", ".ccc.", "c.c.c"], {"c": hx("c8c4d8"), "C": hx("ffffff")}), crack(hx("2f2a38"))]
    elif k == "desert": out = [pebbles(hx("b98a50")), crack(hx("a9814d")), bones(), ascii_img(["..s..", ".sss.", "sssss"], {"s": hx("e6c690")}), pebbles(hx("e8cf98")), tuft(hx("a8a050"), hx("8a8a40"))]
    elif k == "swamp": out = [tuft(hx("9fbf3f"), hx("6f8a2f")), puddle(hx("3f6a5a")), make_mushroom().resize((6, 5), Image.NEAREST), pebbles(hx("6b7a4a")), ascii_img([".ggg.", "gGGGg", ".ggg."], {"g": hx("4f8a5a"), "G": hx("7fc08a")}), crack(hx("3d4628"))]
    elif k == "volcano": out = [crack(hx("ff6a1a")), pebbles(hx("2b2020")), ascii_img([".o.", "oOo", ".o."], {"o": hx("ff6a1a"), "O": hx("ffd27a")}), crack(hx("2b2020")), pebbles(hx("6a4a40")), bones()]
    elif k == "castle": out = [crack(hx("5c5c68")), pebbles(hx("a0a0ae")), ascii_img(["rrrrrr", "ryyyyr", "rrrrrr"], {"r": hx("9a2a2a"), "y": hx("d8b040")}), bones(), pebbles(hx("6e6e7c")), crack(hx("6a6a78"))]
    elif k == "lab": out = [ascii_img(["pppp", "pwwp", "pppp"], {"p": hx("e8eef4"), "w": hx("9aa8b8")}), crack(hx("3a4552")), ascii_img(["y.y.y.y", ".y.y.y."], {"y": hx("e0c040")}), pebbles(hx("8a9aac")), ascii_img(["c..c", ".cc.", "c..c"], {"c": hx("4ff0ff")}), crack(hx("2f3844"))]
    else: out = [pebbles(hx("6a4630")), crack(hx("55331f")), pebbles(hx("a0704a")), crack(hx("55331f")), pebbles(hx("6a4630")), crack(hx("55331f"))]
    return out
for bi, b in enumerate(BIOMES):
    group(f"DECOR{bi}", decor_set(b))

def torch(frame):
    fl = [hx("ffd84a"), hx("ff9a2a"), hx("ff5a1a")]
    rows = ["..f..", ".fFf.", ".FYF.", "..w..", ".www.", "..w.."] if frame == 0 else [".f...", "..fF.", ".FYF.", "..w..", ".www.", "..w.."]
    return ascii_img(rows, {"f": fl[2], "F": fl[1], "Y": fl[0], "w": hx("6b4426")})
group("TORCH", [torch(0), torch(1)], 2, 5)

# ---------------------------------------------------------------- heroes
SKIN = hx("f2c6a0"); SKIN_D = hx("d69a78")
HERO_DEFS = []

def hero(name, head, pal, body=None):
    HERO_DEFS.append((name, head, pal, body))

BODY = [
    ".....oaaaaao....",
    "....oaAaaaaAo...",
    "....oAAbbbbAo...",
    ".....oaaaaao....",
]
LEGS = {
    "idle": [".....olo.olo....", ".....oko.oko...."],
    "w1":   ["....olo..olo....", "....oko...oko..."],
    "w2":   [".....oloolo.....", ".....okooko....."],
    "w3":   ["......olo.olo...", ".....oko..oko..."],
}
std = {"o": OUTLINE, "s": SKIN, "S": SKIN_D, "e": hx("1b1424"), "w": hx("ffffff")}

hero("VANGUARD", [
    "........rr......",
    ".......rRr......",
    "....oooooooo....",
    "...ommmmmmmmo...",
    "..ommmmmmmmmmo..",
    "..omMMMMMMMMMo..",
    "..omMMMwMMwMMo..",
    "..ommmmmmmmmmo..",
    "...ommmmmmmmo...",
    "....oooooooo....",
], {"m": hx("d7dbe6"), "M": hx("3a3f52"), "r": hx("e0453a"), "R": hx("a82a2a"), "w": hx("7fe6ff"),
    "a": hx("aab2c4"), "A": hx("6f7890"), "b": hx("8a5a32"), "l": hx("5a6078"), "k": hx("3a3040")})
hero("DRIFTER", [
    "........o.......",
    ".......ogo......",
    ".....oogggoo....",
    "....ogggggggo...",
    "...oggGGGGGggo..",
    "...ogGssssssGo..",
    "...ogGssesesgo..",
    "...ogGssesesgo..",
    "....oGrrrrrrGo..",
    ".....orrrrrro...",
], {"g": hx("3f7a4a"), "G": hx("2a5434"), "r": hx("c0392b"), "a": hx("6b4a32"), "A": hx("4a3222"),
    "b": hx("c9a06a"), "l": hx("3a3a4a"), "k": hx("2a2028")})
hero("HEXER", [
    ".........ooo....",
    "........opPo....",
    ".......oppPo....",
    "......opppPPo...",
    "...oooopppppooo.",
    "..oppppyyyyppppo",
    "...oowwssssswo..",
    "...owwsseseswo..",
    "....owsseseso...",
    ".....ossssso....",
], {"p": hx("7a4ab8"), "P": hx("4f2a80"), "y": hx("f0c040"), "w": hx("e8e4f0"),
    "a": hx("6a3aa8"), "A": hx("44227a"), "b": hx("f0c040"), "l": hx("2e2244"), "k": hx("1f1830")})
hero("RANGER", [
    "................",
    ".....oooooo.....",
    "....oyyyyyyoo...",
    "...oyyyyyyyyyo..",
    "..oyyYYssssssoo.",
    "..oyYsssssssoSo.",
    "..oyYsssesesso..",
    "..oyYsssesesso..",
    "..oyYYssssssso..",
    "..ooyyoooooo....",
], {"y": hx("f3d36a"), "Y": hx("c9a43a"), "a": hx("4f9a4a"), "A": hx("357035"),
    "b": hx("8a5a32"), "l": hx("6b4a32"), "k": hx("4a3222")})
hero("ALCHEMIST", [
    "................",
    ".....oooooo.....",
    "....ohhhhhhoo...",
    "...ohhhhhhhhho..",
    "..ohhGGoGGohho..",
    "..ohhGcoGcohso..",
    "..ohssssssssso..",
    "..ohsssesesso...",
    "...osssesesso...",
    "....oossssoo....",
], {"h": hx("8a5a3a"), "G": hx("c9a06a"), "c": hx("7fe6c0"), "a": hx("e8e8ee"), "A": hx("b0b0c0"),
    "b": hx("4fbf6a"), "l": hx("3a3a4a"), "k": hx("2a2028")})
hero("TINKER", [
    "................",
    ".....oooooo.....",
    "....oyyyyyyo....",
    "...oyyyYyyyyo...",
    "..ooyyyyyyyyyoo.",
    "..oYYYYYYYYYYYo.",
    "...ohhsssssso...",
    "...ohsssesesso..",
    "...ohsssesesso..",
    "....oosssssoo...",
], {"y": hx("f2c230"), "Y": hx("c99a1a"), "h": hx("5a3a2a"), "a": hx("e8803a"), "A": hx("b85a22"),
    "b": hx("5a5a6a"), "l": hx("3a5a8a"), "k": hx("2a2a3a")})
hero("NOCTURNE", [
    "................",
    ".....oooooo.....",
    "....ohhhhhhoo...",
    "...ohhhhhhhhho..",
    "..ohhhhhhhhhhho.",
    "..ohhhppppppphho",
    "..ohhppprprppho.",
    "..ohhppprprppo..",
    "...ohpppppppo...",
    "..rroopppppoorr.",
], {"h": hx("2a2238"), "p": hx("e8dcea"), "r": hx("c0303a"), "a": hx("2a2238"), "A": hx("1a1424"),
    "b": hx("c0303a"), "l": hx("2a2238"), "k": hx("121018")})
hero("TEMPLAR", [
    ".......ww.......",
    "......wwWw......",
    "....oooooooo....",
    "...oggggggggo...",
    "..oggggggggggo..",
    "..ogwwwwwwwwgo..",
    "..ogGGGcGGcGGo..",
    "..oggwggggwggo..",
    "...oggggggggo...",
    "....oooooooo....",
], {"g": hx("f0c84a"), "G": hx("6a4a1a"), "w": hx("ffffff"), "W": hx("d8d8e8"), "c": hx("ffe08a"),
    "a": hx("f4f4fa"), "A": hx("c8c8d8"), "b": hx("f0c84a"), "l": hx("d8d8e8"), "k": hx("8a6a2a")})
hero("CLERIC", [
    "................",
    ".....oooooo.....",
    "....owwwwwwoo...",
    "...owwwwwwwwwo..",
    "..owwgggggggwo..",
    "..owgssssssswo..",
    "..owgsssesesso..",
    "..owgsssesesso..",
    "..owwgssssssso..",
    "...owwooooooo...",
], {"w": hx("f4f0e8"), "g": hx("e0b040"), "a": hx("4a6ac8"), "A": hx("2f4890"),
    "b": hx("e0b040"), "l": hx("2f3a6a"), "k": hx("1f2440")})
hero("BERSERKER", [
    "..w..........w..",
    "..wo.oooooo.ow..",
    "...wommmmmmow...",
    "...ommmmmmmmo...",
    "..ommMmmmmmMmo..",
    "..ommsssssssso..",
    "..orrsssesesso..",
    "..orrrssesesso..",
    "...orrrrrrrro...",
    "....orrrrrro....",
], {"w": hx("f0ead8"), "m": hx("9aa0ae"), "M": hx("6a7080"), "r": hx("c0602a"),
    "a": hx("8a5a3a"), "A": hx("6a4228"), "b": hx("c0b090"), "l": hx("5a4030"), "k": hx("3a2a20"), "s": SKIN})
hero("UNIT7", [
    ".......o........",
    ".......c........",
    "....oooooooo....",
    "...ommmmmmmmo...",
    "...omMMMMMMMo...",
    "...omMccccccMo..",
    "...omMcCccCcMo..",
    "...omMMMMMMMMo..",
    "...ommmmmmmmmo..",
    "....oooooooo....",
], {"m": hx("b8c0cc"), "M": hx("4a5260"), "c": hx("40e8ff"), "C": hx("ffffff"),
    "a": hx("9aa4b4"), "A": hx("6a7484"), "b": hx("40e8ff"), "l": hx("5a6474"), "k": hx("2a3240")})
hero("SHADE", [
    "................",
    ".....oooooo.....",
    "....ohhhhhhoo...",
    "...ohhhhhhhhho..",
    "..ohhhhhhhhhhho.",
    "..ohhhsssesesho.",
    "..ohhsrrrrrrrhro",
    "..ohhrrrrrrrrhrr",
    "...ohhhhhhhho.rr",
    "....oooooooo....",
], {"h": hx("2a2a3a"), "r": hx("d0303a"), "a": hx("2a2a3a"), "A": hx("1a1a26"),
    "b": hx("d0303a"), "l": hx("22222e"), "k": hx("141420")})

HERO_NAMES = []
for name, head, pal, body in HERO_DEFS:
    P = dict(std); P.update(pal)
    frames = []
    for fk in ("idle", "idle2", "w1", "w2", "w3", "w2b"):
        lk = {"idle": "idle", "idle2": "idle", "w1": "w1", "w2": "w2", "w3": "w3", "w2b": "w2"}[fk]
        b = body or BODY
        if fk in ("idle2", "w1", "w3"):
            rows = ["................"] + head + b[:3] + LEGS[lk]
        else:
            rows = head + b + LEGS[lk]
        frames.append(ascii_img(rows, P))
    group(f"HERO_{name}", frames, 8, 15)
    HERO_NAMES.append(name)

# ---------------------------------------------------------------- enemies (16x16 unless noted)
E = {}
def enemy(key, rows_list, pal, px=None, py=None):
    P = {"o": OUTLINE, "e": hx("1b1424"), "w": hx("ffffff"), "R": hx("ff3a3a")}
    P.update(pal)
    imgs = [ascii_img(r, P) for r in rows_list]
    h = imgs[0].height
    group(f"EN_{key}", imgs, imgs[0].width // 2 if px is None else px, h - 1 if py is None else py)
    E[key] = True

GOB1 = [
    "................",
    "................",
    ".oo..oooooo..oo.",
    ".ogooggggggoogo.",
    "..oggggggggggo..",
    "...oggggggggo...",
    "...oggwegwego...",
    "...oggwegwego...",
    "...oggggggggo...",
    "....oggtttgo....",
    "....ocCCCCco....",
    "...ocCCbbCCco...",
    "....ocCCCCco....",
    ".....oCCCCo.....",
    ".....olo.olo....",
    ".....oko.oko....",
]
GOB2 = GOB1[:14] + ["....olo...olo...", "....oko...oko..."]
enemy("goblin", [GOB1, GOB2], {"g": hx("6fbf4a"), "t": hx("f4f0e0"), "c": hx("8a5a32"), "C": hx("a87040"), "b": hx("d8b050"), "l": hx("5a4030"), "k": hx("3a2a20")})
enemy("goblin_red", [GOB1, GOB2], {"g": hx("d0583a"), "t": hx("f4f0e0"), "c": hx("4a3a5a"), "C": hx("6a5a7a"), "b": hx("ffd040"), "l": hx("3a3048"), "k": hx("22202a")})
enemy("goblin_ice", [GOB1, GOB2], {"g": hx("7ac8e8"), "t": hx("f4f0e0"), "c": hx("e8eef4"), "C": hx("c8d4e0"), "b": hx("5a8ab8"), "l": hx("4a5a7a"), "k": hx("2a3448")})
SHAMAN = [r for r in GOB1]
SHAMAN = [
    "......oppo......",
    ".....opPPpo.....",
    ".oo.oppppppo.oo.",
    ".ogooggggggoogo.",
    "..oggggggggggo..",
    "...oggggggggo...",
    "...oggwegwego...",
    "...oggwegwego...",
    "...oggggggggo...",
    "....oggtttgo....",
    "....opppppppo...",
    "...oppPyyPppo...",
    "...opppppppppo..",
    "...oppppppppo...",
    "....olo..olo....",
    "....oko..oko....",
]
enemy("shaman", [SHAMAN, SHAMAN[:14] + [".....olo.olo....", ".....oko.oko...."]], {"g": hx("6fbf4a"), "t": hx("f4f0e0"), "p": hx("7a3ab8"), "P": hx("b06ae8"), "y": hx("f0c040"), "l": hx("5a4030"), "k": hx("3a2a20")})
BOAR1 = [
    "................",
    "................",
    "................",
    "................",
    "....o.o.o.......",
    "...obobobooo....",
    "..obbbbbbbbbbo..",
    ".obbbbbbbbbbbboo",
    ".obbbbbbbbbweboo",
    ".obbbbbbbbbbbbsS",
    ".obbBBBBBbbbbbso",
    "..obBBBBBBbbtoo.",
    "..obbbbbbbbbbo..",
    "...ooooooooooo..",
    "...olo.olo.olo..",
    "...oko.oko.oko..",
]
BOAR2 = BOAR1[:14] + ["..olo..olo.olo..", "..oko..oko..oko."]
enemy("boar", [BOAR1, BOAR2], {"b": hx("8a5a3a"), "B": hx("6a4228"), "s": hx("e8a0a0"), "S": hx("c87070"), "t": hx("f4f0e0"), "l": hx("5a3a24"), "k": hx("2a1a14")})
enemy("boar_dire", [BOAR1, BOAR2], {"b": hx("5a4a5a"), "B": hx("3a2e3a"), "s": hx("e07070"), "S": hx("a04a4a"), "t": hx("ffffff"), "l": hx("3a2e3a"), "k": hx("1a141a")})
PLANT = [
    "................",
    "......oooo......",
    "....ooppppoo....",
    "...opppPPpppo...",
    "..oppPrrrrPppo..",
    "..opPrrRRrrPpo..",
    "..opPrRwwRrPpo..",
    "..opPrrRRrrPpo..",
    "...opPrrrrPpo...",
    "....ooppppoo....",
    "......oggo......",
    "..ooo.oggo.ooo..",
    ".oglgooggoogglo.",
    "..oggggggggggo..",
    "...oooggggooo...",
    ".....oooooo.....",
]
PLANT2 = ["................"] + PLANT[:9] + PLANT[10:]
enemy("plant", [PLANT, PLANT2], {"p": hx("e05a8a"), "P": hx("ff8ab0"), "r": hx("6a1a3a"), "R": hx("a02a5a"), "w": hx("ffd84a"), "g": hx("4f9a3e"), "l": hx("7cc75a")})
enemy("plant_ice", [PLANT, PLANT2], {"p": hx("6ac8ff"), "P": hx("b0e8ff"), "r": hx("1a3a6a"), "R": hx("2a5aa0"), "w": hx("ffffff"), "g": hx("4f8aa8"), "l": hx("8cc8e0")})
enemy("plant_fire", [PLANT, PLANT2], {"p": hx("ff7a2a"), "P": hx("ffb060"), "r": hx("6a1a0a"), "R": hx("a03a1a"), "w": hx("ffe060"), "g": hx("5a3a2a"), "l": hx("8a5a3a")})
SLIME1 = [
    "................",
    "................",
    "................",
    "................",
    "................",
    "......oooo......",
    "....oogggGoo....",
    "...ogggggGGgo...",
    "..oggwgggggggo..",
    "..ogwwggegeggo..",
    ".oggggggegeggGo.",
    ".ogggggggggggGo.",
    ".oGggggggggggGo.",
    ".oGGggggggggGGo.",
    "..ooGGGGGGGGoo..",
    "....oooooooo....",
]
SLIME2 = ["................"] * 7 + [
    ".....oooooo.....",
    "...oogggggGoo...",
    "..oggwggggggGo..",
    ".oggwwggegegGGo.",
    "ogggggggegeggGGo",
    "oGggggggggggggGo",
    "oGGgggggggggGGGo",
    ".ooGGGGGGGGGGoo.",
    "...oooooooooo...",
]
enemy("slime", [SLIME1, SLIME2], {"g": hx("6fd45a"), "G": hx("3f9a3a"), "w": hx("d8ffd0")})
enemy("slime_lava", [SLIME1, SLIME2], {"g": hx("ff8a3a"), "G": hx("c04a1a"), "w": hx("ffe0a0")})
enemy("slime_toxic", [SLIME1, SLIME2], {"g": hx("a86ad8"), "G": hx("6a3a9a"), "w": hx("f0d8ff")})
enemy("slime_ice", [SLIME1, SLIME2], {"g": hx("8ad8ff"), "G": hx("4a98c8"), "w": hx("ffffff")})
BAT1 = [
    "................",
    "................",
    "................",
    "o..............o",
    "oo....o..o....oo",
    "obo..oboobo..obo",
    "obbo.obbbbo.obbo",
    "obbbobbbbbbobbbo",
    ".obbbbwebewbbbo.",
    "..obbbbbbbbbbo..",
    "...ooobbbbooo...",
    "......otto......",
    ".......oo.......",
    "................",
    "................",
    "................",
]
BAT2 = [
    "................",
    "................",
    "................",
    "................",
    "......o..o......",
    ".....oboobo.....",
    "..ooobbbbbbooo..",
    ".obbbbwebewbbbo.",
    "obbbbbbbbbbbbbbo",
    "obbbooobbbbooobbo"[:16],
    "obbo..obbbbo.obo",
    "obo...ootto..obo",
    "oo.....oo.....oo",
    "o..............o",
    "................",
    "................",
]
enemy("bat", [BAT1, BAT2], {"b": hx("5a3a6a"), "t": hx("f4f0e0")}, 8, 15)
enemy("bat_fire", [BAT1, BAT2], {"b": hx("a83a2a"), "t": hx("ffd84a")}, 8, 15)
SKEL1 = [
    "................",
    ".....oooooo.....",
    "....owwwwwwo....",
    "...owwwwwwwwo...",
    "...owwweeweeo...",
    "...owwweeweeo...",
    "...owwwwwwwwo...",
    "....owwmmwwo....",
    ".....oooooo.....",
    ".....owwwwo.....",
    "....owowwowo....",
    "....oowwwwoo....",
    ".....owowwo.....",
    ".....oooooo.....",
    ".....owo.owo....",
    ".....owo.owo....",
]
SKEL2 = SKEL1[:14] + ["....owo...owo...", "....owo...owo..."]
enemy("skeleton", [SKEL1, SKEL2], {"w": hx("e8e0d0"), "m": hx("8a8070"), "e": hx("2a1a2a")})
enemy("skeleton_dark", [SKEL1, SKEL2], {"w": hx("a8a0b8"), "m": hx("5a5070"), "e": hx("ff3a3a")})
GHOST1 = [
    "................",
    "......oooo......",
    "....oowwwwoo....",
    "...owwwwwwwwo...",
    "..owwwwwwwwwwo..",
    "..owwweewweewo..",
    "..owwweewweewo..",
    "..owwwwwwwwwwo..",
    "..owwwwmmwwwwo..",
    "..owwwwwwwwwwo..",
    "..owwwwwwwwwwo..",
    "..owwwwwwwwwwo..",
    "..owwowwwwowwo..",
    "..owo.owwo.owo..",
    "..oo...oo...oo..",
    "................",
]
GHOST2 = ["................"] + GHOST1[:-1]
enemy("ghost", [GHOST1, GHOST2], {"w": (220, 230, 255, 230), "m": hx("6a6a9a"), "e": hx("2a2a5a")})
YETI1 = [
    "................",
    "....oooooooo....",
    "...owwwwwwwwo...",
    "..owwwwwwwwwwo..",
    "..owwssssssswo..",
    "..owsseseseswo..",
    ".owwssssssssswo.",
    "owwwwsmmmmswwwwo",
    "owwwwwsssswwwwwo",
    "owwowwwwwwwwowwo",
    "owwowwwwwwwwowwo",
    "osso.owwwwo.osso",
    ".oo..owwwwo..oo.",
    ".....oooooo.....",
    "....owwo.owwo...",
    "....oooo.oooo...",
]
YETI2 = YETI1[:14] + ["...owwo...owwo..", "...oooo...oooo.."]
enemy("yeti", [YETI1, YETI2], {"w": hx("f0f4ff"), "s": hx("8ab0d8"), "m": hx("3a5a8a"), "e": hx("1b1424")})
SNOWMAN = [
    "................",
    ".....oooooo.....",
    "....obbbbbbo....",
    "....obbbbbbo....",
    "...oooooooooo...",
    "....owwwwwwo....",
    "...owwewwewwo...",
    "...owwwwnnwwo...",
    "....owwwwwwo....",
    "...orrrrrrrro...",
    "..owwwwwwwwwwo..",
    "..owwwwbwwwwwo..",
    "..owwwwwwwwwwo..",
    "..owwwwbwwwwwo..",
    "...owwwwwwwwo...",
    "....oooooooo....",
]
enemy("snowman", [SNOWMAN, ["................"] + SNOWMAN[:-1]], {"w": hx("f4f8ff"), "b": hx("2a2a3a"), "n": hx("ff8a2a"), "r": hx("c03a3a")})
PENG = [
    "................",
    "................",
    "......oooo......",
    ".....obbbbo.....",
    "....obbbbbbo....",
    "....obwewbwbo...",
    "....obwwwwbyyo..",
    "...obbwwwwwbo...",
    "..obbwwwwwwbbo..",
    "..obbwwwwwwbbo..",
    "..obbwwwwwwbbo..",
    "...obwwwwwwbo...",
    "....obwwwwbo....",
    ".....oooooo.....",
    "....oyyo.oyyo...",
    "....oooo.oooo...",
]
enemy("penguin", [PENG, PENG[:14] + ["...oyyo..oyyo...", "...oooo..oooo..."]], {"b": hx("2a3448"), "w": hx("f4f8ff"), "y": hx("ffb02a")})
MUMMY1 = [
    "................",
    ".....oooooo.....",
    "....owwWwwwo....",
    "...owWwwwWwwo...",
    "...owwwwwwWwo...",
    "...owWRwwRwwo...",
    "...owwwwWwwwo...",
    "....owWwwwwo....",
    ".....oWwwwo.....",
    "....owwWwwWwoooo",
    "...owWwwwwwwwwwo",
    "...owwwWwwwooooo",
    "....owwwwWwo....",
    ".....owwwwo.....",
    ".....owo.owo....",
    ".....oWo.oWo....",
]
MUMMY2 = MUMMY1[:14] + ["....owo...owo...", "....oWo...oWo..."]
enemy("mummy", [MUMMY1, MUMMY2], {"w": hx("e8dcb8"), "W": hx("b8a880"), "R": hx("ff4a2a")})
SCORP1 = [
    "................",
    "..........ooo...",
    ".........osSso..",
    "........osoo.o..",
    "........oso.....",
    ".........oso....",
    "..oo......oso...",
    ".occo..oooooso..",
    ".occoooSsssssso.",
    "..ooSsssssssssso",
    "...osswesweSsso.",
    "..oosssssssssoo.",
    ".oso.osoosoos.o.",
    ".o..os..os..so..",
    "....o...o....o..",
    "................",
]
enemy("scorpion", [SCORP1, ["................"] + SCORP1[:-1]], {"s": hx("c88a3a"), "S": hx("8a5a22"), "c": hx("e0a050")})
enemy("scorpion_venom", [SCORP1, ["................"] + SCORP1[:-1]], {"s": hx("8a4ab8"), "S": hx("5a2a80"), "c": hx("c08ae8")})
FROG1 = [
    "................",
    "................",
    "................",
    "................",
    "...ooo....ooo...",
    "..owewo..owewo..",
    "..owwwooooowwwo.",
    ".oggggggggggggo.",
    ".ogggggggggggggo",
    ".ogrrrrrrrrrrgo.",
    ".oggggggggggggo.",
    "ogGggyyyyyyggGgo",
    "ogGgyyyyyyyygGgo",
    ".oggyyyyyyyyggo.",
    "ogggooooooooggo.",
    "ooo..........ooo",
]
FROG2 = ["................"] * 2 + [
    "...ooo....ooo...",
    "..owewo..owewo..",
    "..owwwooooowwwo.",
    ".oggggggggggggo.",
    ".ogggggggggggggo",
    ".ogrrrrrrrrrrgo.",
    ".oggggggggggggo.",
    ".oGggyyyyyyggGo.",
    "..oGgyyyyyygGo..",
    "..ogyyyyyyyygo..",
    "..ogoooooooogo..",
    ".ogo........ogo.",
]
enemy("frog", [FROG1, FROG2], {"g": hx("5aa84a"), "G": hx("3a7a32"), "y": hx("d8e080"), "r": hx("c04a4a")})
enemy("frog_toxic", [FROG1, FROG2], {"g": hx("8a5ac8"), "G": hx("5a3a9a"), "y": hx("e0f080"), "r": hx("2a1a3a")})
MOSQ = [
    "................",
    "................",
    "...oo......oo...",
    "..owwo....owwo..",
    "..owwwo..owwwo..",
    "...owwwoowwwo...",
    "....oowbbwoo....",
    "......obbo......",
    "....oobbbbo.....",
    "...orbRbbbbo....",
    "..oooobbbbo.....",
    ".o....obbbo.....",
    "......obbo......",
    ".....o.oo.o.....",
    "....o......o....",
    "................",
]
enemy("mosquito", [MOSQ, ["................"] + MOSQ[:-1]], {"w": (200, 230, 255, 200), "b": hx("4a5a3a"), "r": hx("ff4a4a"), "R": hx("d04a4a")}, 8, 15)
IMP1 = [
    "................",
    "...o........o...",
    "...ofo....ofo...",
    "....offoooffo...",
    "....offffffo....",
    "...offffffffo...",
    "...offyeffyeo...",
    "...offyeffyeo...",
    "...offffffffo...",
    "....offmmffo....",
    "...offffffffo...",
    "..offoffffoffo..",
    "...oo.offffo.oo.",
    "......offffo....",
    ".....oFo.oFo....",
    ".....oo...oo....",
]
enemy("imp", [IMP1, ["................"] + IMP1[:-1]], {"f": hx("e0402a"), "F": hx("a02a1a"), "y": hx("ffe040"), "m": hx("4a1010")})
GOLEM1 = [
    "................",
    "...oooooooooo...",
    "..orrrrrrrrrro..",
    "..orRRRRRRRRro..",
    "..orRyyRRyyRro..",
    "..orrrrrrrrrro..",
    "ooorrllrrllrrooo",
    "orrorrrrrrrrorro",
    "orroRRllllRRorro",
    "orrorrrrrrrrorro",
    "oRRoRRRRRRRRoRRo",
    ".oo.orrrrrro.oo.",
    "....orrRRrro....",
    "....orro.orro...",
    "....oRRo.oRRo...",
    "....oooo.oooo...",
]
GOLEM2 = GOLEM1[:13] + ["...orro..orro...", "...oRRo..oRRo...", "...oooo..oooo..."]
enemy("golem", [GOLEM1, GOLEM2], {"r": hx("5a4a4a"), "R": hx("3a2e2e"), "y": hx("ffb030"), "l": hx("ff6a1a")})
enemy("golem_stone", [GOLEM1, GOLEM2], {"r": hx("9a9a8a"), "R": hx("6a6a5e"), "y": hx("7fe6ff"), "l": hx("5ab8d8")})
KNIGHT1 = [
    "................",
    "....oooooooo....",
    "...ommmmmmmmo...",
    "..ommmmmmmmmmo..",
    "..omMMMMMMMMMo..",
    "..omMRMMMMRMMo..",
    "..ommmmmmmmmmo..",
    "...ommmmmmmmo...",
    "....oooooooo....",
    "...ommttttmmo...",
    "..ommtttttmmmo..",
    "..ommttTTttmmo..",
    "...ommttttmmo...",
    "....ommmmmmo....",
    "....omo..omo....",
    "....oMo..oMo....",
]
KNIGHT2 = KNIGHT1[:14] + ["...omo....omo...", "...oMo....oMo..."]
enemy("knight", [KNIGHT1, KNIGHT2], {"m": hx("9aa0b0"), "M": hx("4a5060"), "t": hx("3a5ab0"), "T": hx("f0c040")})
enemy("knight_red", [KNIGHT1, KNIGHT2], {"m": hx("8a8a98"), "M": hx("3a3a48"), "t": hx("b03a3a"), "T": hx("f0c040")})
enemy("knight_dark", [KNIGHT1, KNIGHT2], {"m": hx("4a4a5a"), "M": hx("1a1a24"), "t": hx("5a2a7a"), "T": hx("ff4a4a")})
DRONE1 = [
    "................",
    "................",
    "..oooo....oooo..",
    "..ommmo..ommmo..",
    "...oooo..oooo...",
    "......o..o......",
    "....oooooooo....",
    "...ommmmmmmmo...",
    "..ommMMMMMMmmo..",
    "..omMccccccMmo..",
    "..omMcCcccCMmo..",
    "..ommMMMMMMmmo..",
    "...ommmmmmmmo...",
    "....oooooooo....",
    "......o..o......",
    ".....o....o.....",
]
DRONE2 = [r.replace("ommmo", "oMmMo") for r in DRONE1]
enemy("drone", [DRONE1, DRONE2], {"m": hx("b8c0cc"), "M": hx("4a5260"), "c": hx("ff4a4a"), "C": hx("ffd0d0")}, 8, 15)
BOT1 = [
    "................",
    ".......oo.......",
    ".......oc.......",
    "....oooooooo....",
    "...ommmmmmmmo...",
    "...omMMMMMMmo...",
    "...omMccMccmo...",
    "...omMMMMMMmo...",
    "....oooooooo....",
    "..ooommmmmmooo..",
    ".ommommmmmmommo.",
    ".oMMommccmmoMMo.",
    "..oo.ommmmo.oo..",
    "....oMMMMMMo....",
    "...oMoMooMoMo...",
    "...ooooooooooo..",
]
enemy("robot", [BOT1, ["................"] + BOT1[:-1]], {"m": hx("c8ccd8"), "M": hx("5a6270"), "c": hx("40e8ff")})
enemy("robot_red", [BOT1, ["................"] + BOT1[:-1]], {"m": hx("d8a8a8"), "M": hx("6a3a3a"), "c": hx("ff4a4a")})
TURRET = [
    "................",
    "................",
    "................",
    "................",
    ".....oooooo.....",
    "....ommmmmmo....",
    "...ommccccmmo...",
    "...omcCCCCcmo...",
    "...ommccccmmo...",
    "....ommmmmmo....",
    "...oMMMMMMMMo...",
    "..oMMmmmmmmMMo..",
    "..oMmmmmmmmmMo..",
    "..oMMMMMMMMMMo..",
    "...oooooooooo...",
    "................",
]
enemy("turret", [TURRET, TURRET], {"m": hx("8a94a4"), "M": hx("4a5260"), "c": hx("ff4a4a"), "C": hx("ffb0b0")})
EYE = [
    "................",
    "................",
    ".....oooooo.....",
    "...oopppppPoo...",
    "..oppwwwwwwPPo..",
    ".opwwwwwwwwwPPo.",
    ".opwwwrrrrwwwPo.",
    "opwwwrreerrwwPPo",
    "opwwwrreerrwwPPo",
    ".opwwwrrrrwwwPo.",
    ".opwwwwwwwwwPPo.",
    "..oppwwwwwwPPo..",
    "...oopppppPoo...",
    ".....oooooo.....",
    "......o..o......",
    ".....o....o.....",
]
enemy("eye", [EYE, ["................"] + EYE[:-1]], {"p": hx("c04a7a"), "P": hx("8a2a5a"), "w": hx("f4ecf0"), "r": hx("3a9a4a"), "e": hx("101010")}, 8, 15)
CULTIST = [
    "......oooo......",
    ".....oppppo.....",
    "....oppppppo....",
    "...opppppppPo...",
    "...oppeeeePPo...",
    "...opewyweyPo...",
    "...oppeeeePPo...",
    "....opppppPo....",
    "...oppPPPPppo...",
    "..opppPyyPpppo..",
    "..oppppyypppppo.",
    "..opppppppppppo.",
    "..oPpppppppppPo.",
    "...oPPPPPPPPPo..",
    "....oo.oo.oo....",
    "................",
]
enemy("cultist", [CULTIST, ["................"] + CULTIST[:-1]], {"p": hx("6a2a8a"), "P": hx("4a1a62"), "y": hx("ff5ad0"), "e": hx("1a0a1a")})
enemy("cultist_fire", [CULTIST, ["................"] + CULTIST[:-1]], {"p": hx("a83a2a"), "P": hx("701e14"), "y": hx("ffd040"), "e": hx("1a0a0a")})
CRAB = [
    "................",
    "................",
    "..oo........oo..",
    ".occo......occo.",
    ".occco....occco.",
    "..oocco..occoo..",
    "....oco..oco....",
    "...ooooooooooo..",
    "..orrwerrrwerro.",
    ".orrrrrrrrrrrrro",
    ".orRRRRRRRRRRRro",
    "..orrrrrrrrrrro.",
    ".o.oooooooooo.o.",
    "o.o.o.o..o.o.o.o",
    "................",
    "................",
]
enemy("crab", [CRAB, [r.replace("occo.", ".occo") for r in CRAB]], {"r": hx("e05a3a"), "R": hx("a03a22"), "c": hx("ff8a5a")})

DUMMY1 = [
    "....oooooo......",
    "...ossssssо.....".replace("о", "o"),
    "...osxsxsso.....",
    "...ossxsxso.....",
    "...osssssso.....",
    "....oooooo......",
    "..oooyyyyooo....",
    ".oyyyrrrryyyo...",
    ".oyyrwwwwryyo...",
    "..oyrwrrwryo....",
    "..oyrwwwwryo....",
    "..oyyrrrryyo....",
    "...oyyyyyyo.....",
    ".....obbo.......",
    ".....obbo.......",
    "...oobbbboo.....",
]
DUMMY1 = [r[:16] for r in DUMMY1]
DUMMY2 = ["................"] + DUMMY1[:-1]
enemy("dummy", [DUMMY1, DUMMY2], {"s": hx("c8a868"), "x": hx("3a2414"), "y": hx("d8b860"), "r": hx("c83a3a"), "w": hx("f0ece0"), "b": hx("6a4428")}, 7, 15)

# ---------------------------------------------------------------- bosses (32x32)
def boss(key, rows, pal, frames=None):
    P = {"o": OUTLINE, "e": hx("1b1424"), "w": hx("ffffff")}
    P.update(pal)
    im = ascii_img(rows, P)
    imgs = [im]
    if frames:
        imgs += [ascii_img(f, P) for f in frames]
    else:
        im2 = new(im.width, im.height); im2.paste(im.crop((0, 0, im.width, im.height - 1)), (0, 1))
        imgs.append(im2)
    group(f"BOSS_{key}", imgs, im.width // 2, im.height - 1)

boss("thornmaw", [
    "..........oooooooooooo..........",
    "........oopppppppppppPoo........",
    "......oopppPPPPPPPPPPpPPoo......",
    ".....opppPPpppppppppppPPPPo.....",
    "....oppPPppwwppppppwwpppPPPo....",
    "...oppPpppwwwwppppwwwwpppPPPo...",
    "...opPpppppwwppppppwwppppppPo...",
    "..oppPpppppppppppppppppppppPPo..",
    "..opPppprrrrrrrrrrrrrrrrppppPo..",
    "..opPpprrtrrtrrtrrtrrtrrrpppPo..",
    "..opPpprrrrrrrrrrrrrrrrrrrppPo..",
    "..opPpprRRRRRRRRRRRRRRRRRrppPo..",
    "..opPpprrrrrrrrrrrrrrrrrrrppPo..",
    "..opPpprrtrrtrrtrrtrrtrrrpppPo..",
    "...opPppprrrrrrrrrrrrrrrppppo...",
    "...oppPPpppppppppppppppppPPpo...",
    "....opppPPPPpppppppppPPPPppo....",
    ".....oopppppPPPPPPPPPpppppo.....",
    ".......ooopppppppppppppooo......",
    "..........ooooggggooooo.........",
    "...oooo.......oggo.......oooo...",
    "..ogglgoo.....oggo.....ooglggo..",
    "..oggggggoo...oggo...ooggggggo..",
    "...oggggggggoooggoooggggggggo...",
    "....oogggggggggggggggggggoo.....",
    "......oogggggggggggggggoo.......",
    ".......ooGGGGGGGGGGGGGGoo.......",
    "......oGGGGGGGGGGGGGGGGGGo......",
    ".....oGGGGGGGGGGGGGGGGGGGGo.....",
    "......ooooooooooooooooooooo.....",
    "................................",
    "................................",
], {"p": hx("8a3ab0"), "P": hx("5a2280"), "r": hx("3a0a1a"), "R": hx("c02a4a"), "t": hx("f4f0e0"), "w": hx("ffd84a"),
    "g": hx("3f8a3a"), "l": hx("7cc75a"), "G": hx("5a3a24")})

boss("yeti_king", [
    "................................",
    "..........oo........oo..........",
    ".........oyyo......oyyo.........",
    "..........oyyoooooooyyo.........",
    "..........oooooooooooo..........",
    ".........owwwwwwwwwwwwo.........",
    "........owwwwwwwwwwwwwwo........",
    ".......owwwssssssssssswwo.......",
    ".......owwsseessssseesswo.......",
    ".......owwssRessssseRsswo.......",
    "......owwwsssssssssssssswo......",
    "....oowwwwssmmmmmmmmsswwwwoo....",
    "...owwwwwwssmtttttttmsswwwwwo...",
    "..owwwwwwwwsssssssssswwwwwwwwo..",
    ".owwwwwwowwwwwwwwwwwwwwowwwwwwo.",
    ".owwwwwwowwwwwwwwwwwwwwowwwwwwo.",
    "owwwwwwoowwwwwWWWWwwwwwoowwwwwwo",
    "owwwwwo.owwwwWWWWWWwwwwo.owwwwwo",
    "owwwwwo.owwwwWWWWWWwwwwo.owwwwwo",
    "osssssso.owwwwWWWWwwwwo.osssssso",
    "ossssssso.owwwwwwwwwwo.ossssssso",
    ".oossssoo.owwwwwwwwwwo.oossssoo.",
    "...oooo...owwwwwwwwwwo...oooo...",
    "..........owwwwwwwwwwo..........",
    ".........owwwwwooowwwwwo........",
    "........owwwwwo...owwwwwo.......",
    "........owwwwwo...owwwwwo.......",
    "........osssssso..ossssso.......",
    "........ossssssoo.osssssso......",
    "........oooooooo..oooooooo......",
    "................................",
    "................................",
], {"w": hx("eef2ff"), "W": hx("c0d0ec"), "s": hx("6a8ab8"), "m": hx("2a3a5a"), "t": hx("f4f4f4"), "y": hx("ffd84a"), "R": hx("ff3a3a")})

boss("bone_tyrant", [
    "................................",
    "...........y..y..y..............",
    "..........oyooyooyo.............",
    "..........oyyyyyyyyo............",
    ".........oooooooooooo...........",
    "........owwwwwwwwwwwwo..........",
    ".......owwwwwwwwwwwwwwo.........",
    "......owwwwwwwwwwwwwwwwo........",
    "......owwweeeewwweeeewwo........",
    "......owweeRReeweeRReewo........",
    "......owwweeeewwweeeewwo........",
    "......owwwwwwwweewwwwwwo........",
    ".......owwwwwweeeewwwwo.........",
    "........owwmwmwmwmwwwo..........",
    ".........owmwmwmwmwwo...........",
    "..........oooooooooo............",
    "........ppppowwwwoppppp.........",
    "......ppPPPowwwwwwoPPPpp........",
    ".....pPPPPowwowwowwoPPPPp.......",
    ".....pPPPPowwwwwwwwoPPPPp.......",
    "....owwopPowwowwowwoPpowwo......",
    "....owwopPowwwwwwwwoPpowwo......",
    "....owwopPPowwowwowoPPowwo......",
    ".....oo.pPPowwwwwwoPPPpoo.......",
    "........pPPPowwwwoPPPPp.........",
    "........pPPPPoooooPPPPp.........",
    ".......pPPPPPPPPPPPPPPPp........",
    "......pPPPPPPPPPPPPPPPPPp.......",
    "......owwo..........owwo........",
    "......oooo..........oooo........",
    "................................",
    "................................",
], {"w": hx("e8e0d0"), "e": hx("1a101a"), "R": hx("ff2a4a"), "m": hx("8a8070"), "y": hx("f0c040"), "p": hx("4a2a6a"), "P": hx("2e1844")})

boss("pharaoh", [
    "................................",
    "...........oooooooooo...........",
    "..........obybybybybyo..........",
    ".........obybybybybybyo.........",
    "........obybooooooooybyo........",
    "........obyogggggggoybyo........",
    "........obyoggggggggoyyo........",
    ".......obyogcecggcecgoyyo.......",
    ".......obyoggggggggggoyyo.......",
    ".......obyooggggggggooyyo.......",
    "........obyoogggggggoyyo........",
    "........obyyooggggggooyo........",
    ".........obyyyoooooyyyo.........",
    ".......oooyyyyyyyyyyyyooo.......",
    ".....ooyyyyyrrrrrrrryyyyyoo.....",
    "....oyyyyyrrbbbbbbbbrryyyyyo....",
    "...oyyoggorrbbbbbbbbrroggoyyo...",
    "...oyoggggorrrrrrrrrroggggoyo...",
    "...oyogggggowwwwwwwwogggggoyo...",
    "....oggggo.owwwwwwwwo.oggggo....",
    "....oggggo.owwWwwWwwo.oggggo....",
    ".....oooo..owwwwwwwwo..oooo.....",
    "...........owWwwwWwwo...........",
    "...........owwwwwwwwo...........",
    "...........owwWwwWwwo...........",
    "..........owwwwwwwwwwo..........",
    "..........owwwwwwwwwwo..........",
    ".........owwwwwwwwwwwwo.........",
    ".........oyyyyyyyyyyyyo.........",
    ".........oooooooooooooo.........",
    "................................",
    "................................",
], {"b": hx("2a4ab8"), "y": hx("f0c040"), "g": hx("c8a070"), "c": hx("40e8ff"), "r": hx("c03a3a"), "w": hx("e8dcb8"), "W": hx("b8a880")})

boss("bog_queen", [
    "................................",
    "................................",
    "..........y..y..y...............",
    ".........oyooyooyo..............",
    ".........oyyyyyyyyo.............",
    "......ooooooooooooooo...........",
    ".....ooweewo.....oweewoo........",
    "....oowwwwwoo...oowwwwwoo.......",
    "...oggwwwwwgooooogwwwwwggo......",
    "..oggggwwwgggggggggwwwggggo.....",
    ".ogggggggggggggggggggggggggo....",
    ".oggrrrrrrrrrrrrrrrrrrrrrggo....",
    ".oggrRRRRRRRRRRRRRRRRRRRrggo....",
    ".ogggrrrrrrrrrrrrrrrrrrrgggo....",
    "oggggggggggggggggggggggggggggo..",
    "ogGggggggggggggggggggggggggGgo..",
    "ogGgggyyyyyyyyyyyyyyyyyygggGgo..",
    "ogGggyyyyyyyyyyyyyyyyyyyyggGgo..",
    "ogGggyyyyyyyyyyyyyyyyyyyyggGgo..",
    ".ogggyyyyyyyyyyyyyyyyyyyygggo...",
    ".oGgggyyyyyyyyyyyyyyyyyygggGo...",
    "..oGggggyyyyyyyyyyyyyyggggGo....",
    "..ooGGgggggggggggggggggGGoo.....",
    ".ogGooGGGGGGGGGGGGGGGGGooGgo....",
    "oggGo.ooooooooooooooooo.oGggo...",
    "ogggo...................ogggo...",
    "oooo.....................oooo...",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
], {"g": hx("5a9a4a"), "G": hx("3a6a32"), "y": hx("d8e080"), "r": hx("3a1a2a"), "R": hx("c04a6a"), "w": hx("f8f0d8")})

boss("magma_colossus", [
    "................................",
    "..........oooooooooooo..........",
    ".........orrrrrrrrrrrro.........",
    "........orrRRRRRRRRRRrro........",
    "........orRRyyyRRyyyRRro........",
    "........orRRyYyRRyYyRRro........",
    "........orrRRRRRRRRRRrro........",
    "........orrrrrllllllrrro........",
    ".........orrrrrrrrrrrro.........",
    "....ooooooorrrrrrrrrrooooooo....",
    "...orrrrrooorrrrrrrrooorrrrro...",
    "..orrRRRrrlorrrrrrrrolrrRRRrro..",
    "..orRRRRrrlorrlllllrolrrRRRRro..",
    "..orRRRrrrorrllLLllrrorrrRRRro..",
    "..orrrrrrrorrlLLLLlrrorrrrrrro..",
    "...orrrrroorrllLLllrrooorrrrro..",
    "...orlllro.orrlllllrro.orlllro..",
    "...orLLLro.orrrrrrrrro.orLLLro..",
    "...orrrrro.orRRRRRRRro.orrrrro..",
    "....ooooo..orrrrrrrrro..ooooo...",
    "...........orrrooorrro..........",
    "..........orrrro.orrrro.........",
    "..........orRRro.orRRro.........",
    "..........orrrro.orrrro.........",
    ".........orrrrrooorrrrro........",
    ".........olllllo.olllllo........",
    ".........oooooooooooooo.........",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
], {"r": hx("4a3a3a"), "R": hx("2e2222"), "y": hx("ffb030"), "Y": hx("ffffff"), "l": hx("ff6a1a"), "L": hx("ffd040")})

boss("grand_warden", [
    "................................",
    "..............rr................",
    ".............rRRr...............",
    "...........ooorrooo.............",
    "..........ommmmmmmmo............",
    ".........ommmmmmmmmmo...........",
    "........ommmmmmmmmmmmo..........",
    "........omMMMMMMMMMMMo..........",
    "........omMMRMMMMRMMMo..........",
    "........ommmmmmmmmmmmo..........",
    ".........ommmmmmmmmmo...........",
    "..........oooooooooo............",
    "......oooommmmmmmmmmoooo........",
    ".....ommmmmtttttttttmmmmo.......",
    "....ommmmmmtttTTTttttmmmmo......",
    "....ommoommttTTyTTtttmoommo.....",
    "....ommoommtttTTTttttmoommo.....",
    "....ommoommtttttttttmmoommo.....",
    "....ommo.ommmmmmmmmmmo.ommo.....",
    ".....oo..ommmmmmmmmmmo..oo......",
    ".........oMMMMMMMMMMMo..........",
    ".........ommmmmooommmmo.........",
    ".........ommmmo...ommmmo........",
    ".........ommmmo...ommmmo........",
    "........oMMMMMo...oMMMMMo.......",
    "........oooooo.....oooooo.......",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
], {"m": hx("b0b6c4"), "M": hx("4a5060"), "R": hx("ff3a3a"), "r": hx("e0453a"), "t": hx("3a4ab0"), "T": hx("f0c040"), "y": hx("ffffff")})

boss("overseer", [
    "................................",
    "................................",
    "...........oo......oo...........",
    "...........oc......co...........",
    "..........oooooooooooo..........",
    ".........ommmmmmmmmmmmo.........",
    "........ommMMMMMMMMMMmmo........",
    "........omMcccccccccccMmo.......",
    "........omMcCCccccCCccMmo.......",
    "........omMcccccccccccMmo.......",
    "........ommMMMMMMMMMMmmo........",
    ".....ooooommmmmmmmmmmmooooo.....",
    "....ommmmmoMMMMMMMMMMoommmmo....",
    "...ommMMMmomyyyyyyyymommMMmmo...",
    "...omMooMmomyrrrrrrymommMooMo...",
    "...omMooMmomyrRRRRrymommMooMo...",
    "...ommMMMmomyyyyyyyymommMMmmo...",
    "....ommmmmoMMMMMMMMMMoommmmo....",
    ".....ooooommmmmmmmmmmmooooo.....",
    "........ommMMMMMMMMMMmmo........",
    ".......ommmo........ommmo.......",
    "......ommmo..........ommmo......",
    ".....oMMMo............oMMMo.....",
    ".....ooooo............ooooo.....",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
], {"m": hx("c0c8d4"), "M": hx("4a5260"), "c": hx("ff3a4a"), "C": hx("ffd0d0"), "y": hx("f0c040"), "r": hx("3a0a0a"), "R": hx("ff6a1a")})

BOSS_KEYS = ["thornmaw", "yeti_king", "bone_tyrant", "pharaoh", "bog_queen", "magma_colossus", "grand_warden", "overseer"]

# ---------------------------------------------------------------- props / pickups / npcs
def coin(f):
    w = [5, 4, 2, 4][f]
    im = new(6, 6); p = im.load()
    for y in range(6):
        for x in range(6):
            dx = (x - 2.5) / (w / 2 + 0.01); dy = (y - 2.5) / 3
            if dx * dx + dy * dy <= 1.05:
                p[x, y] = hx("ffd84a") if dx < 0.2 else hx("d8a020")
    if w >= 4: p[2, 1] = hx("fff6c0")
    return outline(im)
group("COIN", [coin(i) for i in range(4)])

def orb(c1, c2, f):
    im = new(5, 5); p = im.load()
    for y in range(5):
        for x in range(5):
            d = (x - 2) ** 2 + (y - 2) ** 2
            if d <= 4: p[x, y] = c1 if d > 1 else c2
    if f: p[1, 1] = (255, 255, 255, 255)
    return outline(im, shade(c1, 0.4))
group("ENERGYORB", [orb(hx("3a9aff"), hx("b0e8ff"), f) for f in range(2)])

def gem():
    rows = ["..ccc..", ".cCCCc.", "cCwCCCc", ".cCCCc.", "..cCc..", "...c..."]
    return outline(ascii_img(rows, {"c": hx("2a8ae0"), "C": hx("6ad0ff"), "w": hx("ffffff")}))
group("GEM", [gem()])

def potion(col, big):
    rows = ["..ooo..", "..oKo..", ".occco.", "ocCCCco", "ocCwCco", "ocCCCco", ".ooooo."] if not big else \
           ["...ooo...", "...oKo...", "..oKKKo..", ".occccco.", "occCCCcco", "occCwCcco", "occCCCcco", ".occccco.", "..ooooo.."]
    pal = {"o": OUTLINE, "K": hx("c8a070"), "c": shade(col, 0.75), "C": col, "w": (255, 255, 255, 255)}
    return ascii_img(rows, pal)
group("POTION", [potion(hx("ff3a4a"), 0), potion(hx("ff3a4a"), 1), potion(hx("3a8aff"), 0), potion(hx("3a8aff"), 1), potion(hx("c04aff"), 1)], "bc")

def chest(kind, opened):
    body = [hx("9a5a2e"), hx("3a6ac8"), hx("c83a3a"), hx("5a5a6a")][kind]
    trim = [hx("d8b050"), hx("f0d060"), hx("ffd84a"), hx("b0b8c8")][kind]
    w, h = (14, 12) if kind == 0 else (18, 14)
    im = new(w, h + 4); p = im.load()
    lid_h = 5 if kind == 0 else 6
    oy = 4
    for y in range(h):
        for x in range(w):
            if y < lid_h:
                if opened: continue
                c = lift(body, 25) if y < 2 else body
            else:
                c = body if y > lid_h else shade(body, 0.6)
                if x in (0, w - 1): c = shade(body, 0.75)
            p[x, y + oy] = c
    for x in range(w):
        if not opened: p[x, oy + lid_h - 1] = trim
        p[x, oy + h - 1] = shade(trim, 0.7)
    for y in range(oy + (lid_h if opened else 0), oy + h):
        p[2, y] = trim; p[w - 3, y] = trim
    if opened:
        for y in range(0, 4):
            for x in range(w):
                p[x, y] = shade(body, 0.85) if y > 0 else lift(body, 20)
        for x in range(2, w - 2):
            p[x, oy + lid_h] = (30, 20, 30, 255)
    else:
        cx = w // 2
        p[cx - 1, oy + lid_h - 1] = hx("fff0a0"); p[cx, oy + lid_h - 1] = hx("fff0a0")
        p[cx - 1, oy + lid_h] = trim; p[cx, oy + lid_h] = trim
    return outline(im)
# ---------------------------------------------------------------- Die of Doom
DK = hx("15111c"); DB0 = hx("241d33"); DB1 = hx("342b4a"); DB2 = hx("483e66"); DB3 = hx("625886")
DG0 = hx("7a5420"); DG1 = hx("b8872c"); DG2 = hx("e6b84a"); DG3 = hx("fff0a0")
DR0 = hx("1d6b34"); DR1 = hx("3fdc66"); DR2 = hx("b4ffbc")
DW0 = hx("ece6d2"); DW1 = hx("b3aa94"); DN = hx("0c0910")

def doom_skull(p, cx, y0):
    rows = [".wwww.", "wwwwww", "wEwwEw", "wewwew", "wwnnww", ".wwww.", ".tbtb."]
    pal = {"w": DW0, "e": DR1, "E": DR2, "n": DN, "t": DW1, "b": DN}
    for dy, r in enumerate(rows):
        for dx, ch in enumerate(r):
            if ch in pal: p[cx - 3 + dx, y0 + dy] = pal[ch]

def doom_rune(p, x0, y0, k):
    glyphs = [["x.x", ".x.", "x.x"], [".x.", "xxx", ".x."], ["xx.", ".x.", ".xx"], ["x.x", "xxx", "x.."]]
    for dy, r in enumerate(glyphs[k % 4]):
        for dx, ch in enumerate(r):
            if ch == "x": p[x0 + dx, y0 + dy] = DR1

def doom_chest(opened):
    W, H = 26, 20
    im = new(W, H); p = im.load()
    for y in range(8, H):
        for x in range(W):
            c = DB1
            if y == 8: c = DB0
            elif y == 9: c = DB2
            elif y == H - 2: c = DB0
            elif y == H - 1: c = DK
            if x == 0 and y < H - 1: c = DB0 if y != 9 else DB1
            if x == W - 1: c = DK
            p[x, y] = c
    if not opened:
        for y in range(0, 8):
            xa = 3 if y == 0 else 1 if y == 1 else 0
            for x in range(xa, W - xa):
                c = DB3 if y <= 1 else DB2 if y <= 3 else DB1
                if x == xa: c = shade(c, 0.85)
                if x == W - 1 - xa: c = shade(c, 0.6)
                p[x, y] = c
        for x in range(1, W - 1): p[x, 7] = DG2 if x % 4 else DG3
        p[0, 7] = DG1; p[W - 1, 7] = DG0
    else:
        for y in range(0, 6):
            xa = 1 if y == 0 else 0
            for x in range(xa, W - xa):
                c = DG2 if y == 0 else DB0 if y == 1 else DK
                p[x, y] = c
        for x in range(1, W - 1):
            p[x, 6] = DR2 if 5 <= x <= 20 else DR1
            p[x, 7] = DR1 if 3 <= x <= 22 else DR0
        for x in range(0, W):
            p[x, 8] = DG2 if x % 4 else DG3
        p[0, 8] = DG1; p[W - 1, 8] = DG0
    for bx in (3, 21):
        for y in range(0, H - 1):
            if opened and y in (6, 7, 8): continue
            if p[bx, y][3] == 0 or p[bx + 1, y][3] == 0: continue
            if not opened and y == 7: continue
            p[bx, y] = DG2
            p[bx + 1, y] = DG1
        for ry in ((2, 11, 15) if not opened else (2, 11, 15)):
            p[bx, ry] = DG3
    for (cx, dirx) in ((0, 1), (W - 1, -1)):
        for k in range(3):
            p[cx + dirx * k, H - 1] = DG1
            p[cx, H - 1 - k] = DG1
        p[cx, H - 1] = DG0
    doom_skull(p, 13, 10)
    if not opened:
        for y in range(5, 10):
            for x in range(11, 15): p[x, y] = DG2 if y < 9 else DG1
        p[12, 6] = DG3; p[13, 6] = DG3
        p[12, 8] = DN; p[13, 8] = DN
    doom_rune(p, 6, 12, 0); doom_rune(p, 17, 12, 1)
    return outline(im)

def doom_dais():
    W, H = 48, 28
    im = new(W, H); p = im.load()
    for y in range(H):
        for x in range(W):
            d = ((x - (W - 1) / 2) / (W / 2)) ** 2 + ((y - (H - 1) / 2) / (H / 2)) ** 2
            if d <= 1.0:
                c = DB0 if d > 0.86 else DB2 if d > 0.8 else DB1
                ang = math.atan2(y - (H - 1) / 2, (x - (W - 1) / 2) * H / W)
                if 0.5 < d < 0.6 and int((ang + 3.2) * 5) % 3 != 0: c = DR1
                if 0.6 <= d < 0.64: c = DK
                if 0.16 < d < 0.22: c = DR2
                if d <= 0.16: c = hx("1a2a20")
                p[x, y] = c
    return outline(im)

def doom_brazier(f):
    top = [["....a....", "...aba...", "..abcba..", "..bcccb.."], ["...a.....", "...aba.a.", "..abcba..", "..bcccb.."]][f]
    rows = top + [".kgggggk.", "..kgggk..", "...kgk...", "....k....", "....k....", "....k....", "...kkk...", "..kkkkk.."]
    pal = {"a": DR1, "b": hx("7dff96"), "c": DR2, "g": DG1, "k": DB2}
    return outline(ascii_img(rows, pal))

group("CHEST", [chest(k, o) for k in range(4) for o in (0, 1)] + [doom_chest(False), doom_chest(True)], "bc")
group("DOOMDAIS", [doom_dais()], None, None)
group("DOOMFIRE", [doom_brazier(0), doom_brazier(1)], "bc")

def statue(col, emblem):
    rows = [
        "....oooooo....",
        "...osssssso...",
        "...osSssSso...",
        "...ossssssoo..",
        "..ooosssssoso.",
        ".osssossssosso",
        ".osossEEssooso",
        ".osossEEssoss.",
        "..o.osssssoo..",
        "....osssssso..",
        "....ossoosso..",
        "..oooooooooooo",
        "..obbbbbbbbbbo",
        "..obBBBBBBBBbo",
        "..obbbbbbbbbbo",
        "..oooooooooooo",
    ]
    return ascii_img(rows, {"o": OUTLINE, "s": col, "S": shade(col, 0.6), "E": emblem, "b": hx("7a7a88"), "B": hx("5a5a66")})
STATUE_COLS = [(hx("d0c8a8"), hx("e0453a")), (hx("c8d0e0"), hx("40a0ff")), (hx("a8d0a8"), hx("4fbf4a")), (hx("d0b0e0"), hx("b05ae0")), (hx("e0d0a0"), hx("f0c040")), (hx("b0b0b8"), hx("40e8ff"))]
group("STATUE", [statue(c, e) for c, e in STATUE_COLS], "bc")

MERCHANT = [
    "......oooo......",
    "....oopppPoo....",
    "...opppppppPo...",
    "..ooooooooooooo.",
    "...osssssssso...",
    "...ossesesso....",
    "...osssssssso...",
    "...ohhhhhhhho...",
    "....ohhhhhho....",
    "...oaaaaaaaao...",
    "..oaaAyyyyAaao..",
    "..oaaaAyyAaaao..",
    "..oaaaaaaaaaao..",
    "...oaaaaaaaao...",
    "....oko..oko....",
    "....ooo..ooo....",
]
group("MERCHANT", [ascii_img(MERCHANT, {"o": OUTLINE, "p": hx("3a7ab0"), "P": hx("2a5a88"), "s": SKIN, "e": hx("1b1424"),
                                       "h": hx("e8e8e8"), "a": hx("8a4a2a"), "A": hx("6a3a20"), "y": hx("f0c040"), "k": hx("3a2a20")})], 8, 15)

def shop_table():
    im = new(20, 12); p = im.load()
    for y in range(12):
        for x in range(20):
            if y < 4: p[x, y] = hx("b08050") if y > 0 else hx("d0a070")
            elif x in (1, 2, 17, 18): p[x, y] = hx("7a5030")
    return outline(im)
group("SHOPTABLE", [shop_table()], "bc")

def crosshair():
    rows = ["....w....", "....w....", "...www...", "...........", "ww.....ww", "...........", "...www...", "....w....", "....w...."]
    rows = ["...www...", "..w...w..", ".w.....w.", "w...w...w", "w..www..w", "w...w...w", ".w.....w.", "..w...w..", "...www..."]
    im = ascii_img(rows, {"w": (255, 255, 255, 255)})
    return outline(im, hx("1b1424"))
group("CURSOR", [crosshair()])

def icon_heart():
    return outline(ascii_img([".rr.rr.", "rwrrrrr", "rrrrrrr", ".rrrrr.", "..rrr..", "...r..."], {"r": hx("ff3a4a"), "w": hx("ffd0d0")}))
def icon_shield():
    return outline(ascii_img(["sssssss", "swsssss", "sssssss", "sssssss", ".sssss.", "..sss..", "...s..."], {"s": hx("b0b8c8"), "w": hx("ffffff")}))
def icon_energy():
    return outline(ascii_img(["...yy", "..yy.", ".yyyy", "yyyy.", "..yy.", ".yy..", "yy..."], {"y": hx("4ab0ff")}))
def icon_skull():
    return outline(ascii_img([".www.", "wwwww", "weweW", "wwwww", ".w.w."], {"w": hx("f0e8e0"), "e": hx("1b1424"), "W": hx("f0e8e0")}))
group("ICON", [icon_heart(), icon_shield(), icon_energy(), icon_skull()])

def mini_icons():
    out = []
    out.append(ascii_img(["yyyyy", "ybbby", "yyyyy", "bbbbb"], {"y": hx("ffd84a"), "b": hx("9a5a2e")}))  # chest
    out.append(ascii_img(["..g..", ".ggg.", "ggggg", ".g.g."], {"g": hx("4fbf6a")}))                       # shop
    out.append(ascii_img([".ppp.", "pp.pp", "p...p", "pp.pp", ".ppp."], {"p": hx("b05ae0")}))              # portal
    out.append(ascii_img([".www.", "wewew", "wwwww", ".w.w."], {"w": hx("ff4a4a"), "e": hx("1b1424")}))    # boss
    out.append(ascii_img(["..s..", ".sss.", "..s..", ".sss."], {"s": hx("d0c8a8")}))                       # statue
    return [outline(i) for i in out]
group("MINI", mini_icons())

# buff icons (12x12) - simple symbol on colored badge
BUFF_SYMS = [
    ("crit_pierce", "ff6a4a", ["..x..", "..x..", "xxxxx", "..x..", "..x.."]),
    ("wide", "4ae0ff", ["x...x", ".x.x.", "..x..", ".x.x.", "x...x"]),
    ("pellets", "ffb04a", ["x.x.x", ".....", "x.x.x", ".....", "x.x.x"]),
    ("deflect", "c0c0d0", ["....x", "...x.", "x.x..", ".x...", "x.x.."]),
    ("charge", "ffd84a", ["xxxx.", "x...x", "xxxx.", "x...x", "xxxx."]),
    ("armorcap", "b0b8c8", ["xxxxx", "x...x", "x...x", ".x.x.", "..x.."]),
    ("traps", "8a9a8a", ["x.x.x", "xxxxx", ".....", "x.x.x", "xxxxx"]),
    ("antidote", "6ad84a", ["..x..", ".xxx.", "xxxxx", ".xxx.", "..x.."]),
    ("fireproof", "ff7a2a", ["..x..", ".xx..", ".xxx.", "xxxxx", ".xxx."]),
    ("haggle", "ffd84a", [".xxx.", "x.x..", ".xxx.", "..x.x", ".xxx."]),
    ("vamp", "e03a5a", ["x...x", "xx.xx", "xxxxx", ".xxx.", "..x.."]),
    ("potions", "ff4a8a", [".xxx.", "..x..", ".xxx.", "xxxxx", ".xxx."]),
    ("siphon", "4ab0ff", ["..xx.", ".xx..", "xxxx.", "..xx.", ".xx.."]),
    ("slowbul", "8a8aff", [".xxx.", "x..xx", "x.x.x", "x...x", ".xxx."]),
    ("gems", "2a8ae0", ["..x..", ".xxx.", "xxxxx", ".xxx.", "..x.."]),
    ("vitality", "ff3a4a", [".x.x.", "xxxxx", "xxxxx", ".xxx.", "..x.."]),
    ("pack", "c8a070", ["x...x", "xx.xx", ".xxx.", ".x.x.", "xx.xx"]),
    ("shieldburst", "a0e8ff", ["x.x.x", ".xxx.", "xxxxx", ".xxx.", "x.x.x"]),
    ("cratepot", "b0804a", ["xxxxx", "x.x.x", "xxxxx", "x.x.x", "xxxxx"]),
    ("steady", "f0f0f0", ["..x..", ".x.x.", "xx.xx", ".x.x.", "..x.."]),
    ("cooldown", "6ae0c0", [".xxx.", "x.x.x", "x.xxx", "x...x", ".xxx."]),
    ("echo", "d0c8a8", ["xx.xx", "xx.xx", ".....", "xx.xx", "xx.xx"]),
    ("frostproof", "8ad8ff", ["x.x.x", ".xxx.", "xx.xx", ".xxx.", "x.x.x"]),
    ("ricochet", "ffe060", ["x....", ".x...", "..x.x", "...x.", "....."]),
    ("thirdhand", "f0c040", ["xx.xx", ".....", "..x..", ".....", "xx.xx"]),
    ("elemcrit", "ff5ad0", ["x.x.x", ".x.x.", "x.x.x", ".x.x.", "x.x.x"]),
    ("staff", "b05ae0", ["....x", "...x.", "..x..", ".x...", "x...."]),
    ("plated", "9aa0b0", ["xxxxx", "xx.xx", "x...x", "xx.xx", "xxxxx"]),
    ("reach", "e0e0f0", ["x....", "xx...", ".xx..", "..xx.", "...xx"]),
    ("battery", "40c0ff", [".xxx.", "xxxxx", "x...x", "xxxxx", "xxxxx"]),
    ("combo", "ff9a3a", ["x.x..", ".x.x.", "..x.x", ".x.x.", "x.x.."]),
    ("trigger", "ffd040", ["xxxx.", "x..x.", "xxxxx", "x....", "x...."]),
]
def buff_icon(col, sym):
    im = new(12, 12); p = im.load()
    c = hx(col)
    for y in range(12):
        for x in range(12):
            d = max(abs(x - 5.5), abs(y - 5.5))
            if d <= 5.5:
                p[x, y] = shade(c, 0.45) if d > 4.5 else shade(c, 0.28)
    for y, row in enumerate(sym):
        for x, ch in enumerate(row):
            if ch == "x": p[x + 3, y + 3] = c
    return im
group("BUFFICON", [buff_icon(c, s) for _, c, s in BUFF_SYMS])

# soft glow (radial) 32x32
def glow(sz):
    im = new(sz, sz); p = im.load()
    c = (sz - 1) / 2
    for y in range(sz):
        for x in range(sz):
            d = math.hypot(x - c, y - c) / (sz / 2)
            a = max(0.0, 1 - d) ** 1.8
            p[x, y] = (255, 255, 255, int(255 * a))
    return im
group("GLOW", [glow(32), glow(64)])

def light(sz):
    im = new(sz, sz); p = im.load()
    c = (sz - 1) / 2
    for y in range(sz):
        for x in range(sz):
            d = math.hypot(x - c, y - c) / (sz / 2)
            a = max(0.0, 1 - d)
            a = a * a * (3 - 2 * a)
            p[x, y] = (255, 255, 255, int(255 * a))
    return im
group("LIGHT", [light(128)])

# projectile sprites (pointing right)
def proj_sprites():
    out = {}
    out["arrow"] = ascii_img(["w.....", ".bbbbbbM", "w.....".ljust(8, ".")], {"w": hx("e8e8f0"), "b": hx("a07a48"), "M": hx("d8dce8")})
    out["arrow"] = ascii_img(["ww........", ".wbbbbbbMM", "ww........"], {"w": hx("f0f0f0"), "b": hx("b08850"), "M": hx("dfe4f0")})
    out["bolt"] = ascii_img([".bbbbbbM", "bbbbbbbM", ".bbbbbbM"], {"b": hx("7a5a3a"), "M": hx("d8dce8")})
    out["rocket"] = ascii_img(["..ffoooo..", ".fFoMMMMr.", "ffFoMMMMrr", ".fFoMMMMr.", "..ffoooo.."], {"f": hx("ff7a2a"), "F": hx("ffd84a"), "o": hx("5a6070"), "M": hx("c0c8d4"), "r": hx("e04a3a")})
    out["missile"] = ascii_img([".ooo.", "oMMMr", ".ooo."], {"o": hx("5a6070"), "M": hx("c0c8d4"), "r": hx("ff4a3a")})
    out["grenade"] = outline(ascii_img([".gg.", "gGgg", "gggg", ".gg."], {"g": hx("4a6a3a"), "G": hx("8ab070")}))
    out["shuriken"] = outline(ascii_img(["...m...", "...mm..", "mm.m...", ".mmmmm.", "...m.mm", "..mm...", "...m..."], {"m": hx("c8d0dc")}))
    out["boomerang"] = outline(ascii_img(["bb.....", "bbb....", ".bbb...", "..bbbbb", "...bbbb"], {"b": hx("c88a3a")}))
    out["saw"] = outline(ascii_img(["..m.m..", ".mmmmm.", "mmMMMmm", ".mMoMm.", "mmMMMmm", ".mmmmm.", "..m.m.."], {"m": hx("c8d0dc"), "M": hx("8a94a4"), "o": hx("3a3a4a")}))
    out["star"] = outline(ascii_img(["..y..", ".yyy.", "yyyyy", ".yyy.", "y...y"], {"y": hx("ffe04a")}))
    out["note"] = outline(ascii_img(["..nnn", "..n.n", "..n.n", "nnn.n", "nnn.."], {"n": hx("ff7ad0")}))
    out["bone"] = outline(ascii_img(["ww...ww", ".wwwww.", "ww...ww"], {"w": hx("f0e8d8")}))
    out["card"] = outline(ascii_img(["wwww", "wrww", "wwww", "wwrw", "wwww"], {"w": hx("f8f8f8"), "r": hx("e03a3a")}))
    out["leaf"] = outline(ascii_img(["..gg", ".gGg", "gGg.", "gg.."], {"g": hx("6fbf4a"), "G": hx("a8e07a")}))
    out["feather"] = outline(ascii_img(["....ww", "..wwW.", ".wWw..", "wW...."], {"w": hx("f0f0ff"), "W": hx("b0c0e0")}))
    out["fish"] = outline(ascii_img(["....oo...", ".oobbbo.o", "obwbbbboo", ".oobbbo.o", "....oo..."], {"b": hx("ff9a3a"), "w": hx("1b1424"), "o": hx("ff9a3a")}))
    out["bubble"] = ascii_img(["..www..", ".w...w.", "w.....w", "w.....w", "w.....w", ".w...w.", "..www.."], {"w": (200, 240, 255, 220)})
    out["snowball"] = outline(ascii_img([".www.", "wwwww", "wwwWw", "wwWWw", ".www."], {"w": hx("ffffff"), "W": hx("c8e0f0")}))
    out["coinp"] = coin(0)
    out["petal"] = outline(ascii_img([".pp", "pPp", "pp."], {"p": hx("ff8ab0"), "P": hx("ffd0e0")}))
    out["kunai"] = outline(ascii_img(["o.....", "obbmmM", "o....."], {"o": hx("6a6a7a"), "b": hx("3a3a4a"), "m": hx("c8d0dc"), "M": hx("ffffff")}))
    out["axe"] = outline(ascii_img(["..mmm", ".mMMm", "bbbbm", ".mMMm", "..mmm"], {"m": hx("c8d0dc"), "M": hx("ffffff"), "b": hx("8a5a32")}))
    out["skull"] = outline(ascii_img([".ggg.", "gegeg", "ggggg", ".g.g."], {"g": hx("a0ff7a"), "e": hx("1b1424")}))
    out["dice"] = outline(ascii_img(["wwwww", "wbwww", "wwbww", "wwwbw", "wwwww"], {"w": hx("f8f8f8"), "b": hx("1b1424")}))
    out["carrot"] = outline(ascii_img(["g.......", "ggooooo.", "g.ooOooo", ".......o"], {"g": hx("4fbf4a"), "o": hx("ff8a2a"), "O": hx("ffb060")}))
    out["donut"] = outline(ascii_img([".ppp.", "ppPpp", "pP.Pp", "ppPpp", ".ppp."], {"p": hx("ff8ab0"), "P": hx("c88a50")}))
    return out
PROJ = proj_sprites()
PROJ_KEYS = list(PROJ.keys())
for k in PROJ_KEYS:
    im = PROJ[k]
    add(f"PJ_{k}", im)
groups["PROJ"] = (len(sprites) - len(PROJ_KEYS), len(PROJ_KEYS))

def hand():
    return ascii_img(["oo", "so"], {"o": OUTLINE, "s": SKIN})
group("HAND", [ascii_img([".oo.", "osso", "osso", ".oo."], {"o": OUTLINE, "s": SKIN})])

# shadow ellipse
def shadow(w, h):
    im = new(w, h); p = im.load()
    for y in range(h):
        for x in range(w):
            if ((x - (w - 1) / 2) / (w / 2)) ** 2 + ((y - (h - 1) / 2) / (h / 2)) ** 2 <= 1: p[x, y] = (0, 0, 0, 255)
    return im
group("SHADOW", [shadow(10, 4), shadow(14, 5), shadow(24, 7), shadow(34, 9)])

# ---------------------------------------------------------------- muzzle flashes, loot room dressing
def flash_sprite(L, S, A, seed, wide=False):
    from PIL import ImageDraw
    r = rng_for(f"flash{L}{S}{seed}")
    H = 2 * S + 3
    W = L + 2
    im = new(W, H); d = ImageDraw.Draw(im)
    oy = H // 2
    tris = [[(0, oy - A), (0, oy + A), (L, oy + r.choice([-0.5, 0, 0.5]))]]
    for sgn in (-1, 1):
        ang = sgn * r.uniform(0.62, 0.85)
        ln = S * r.uniform(1.05, 1.3)
        tris.append([(0, oy - 1), (0, oy + 1), (math.cos(ang) * ln, oy + math.sin(ang) * ln)])
        if wide:
            ang2 = sgn * r.uniform(1.15, 1.35)
            tris.append([(0, oy - 1), (0, oy + 1), (math.cos(ang2) * ln * 0.7, oy + math.sin(ang2) * ln * 0.7)])
    for sc, col in ((1.0, hx("d8401a")), (0.84, hx("ff8a24")), (0.62, hx("ffe060")), (0.36, hx("fffbe8"))):
        for t in tris:
            d.polygon([(x * sc, oy + (y - oy) * sc) for x, y in t], fill=col)
    d.rectangle([0, oy - 1, 1, oy + 1], fill=hx("fffbe8"))
    return im

def star_sprite(n):
    im = new(n, n); p = im.load(); c = (n - 1) / 2
    for y in range(n):
        for x in range(n):
            dx, dy = abs(x - c), abs(y - c)
            if (dx <= 0.6 and dy <= c) or (dy <= 0.6 and dx <= c) or (dx + dy <= c * 0.55):
                p[x, y] = (255, 255, 255, 255)
    return im

group("MUZZLE", [flash_sprite(7, 4, 2, 0), flash_sprite(7, 4, 2, 1), flash_sprite(11, 5, 2, 0), flash_sprite(11, 5, 2, 1),
                 flash_sprite(13, 7, 3, 0, True), flash_sprite(13, 7, 3, 1, True)], 0, None)
for i in range(6):
    nm, im, px, py = sprites[groups["MUZZLE"][0] + i]
    sprites[groups["MUZZLE"][0] + i] = (nm, im, 0, im.height // 2)
group("STAR", [star_sprite(7), star_sprite(11)])

def rug(main, trim, dark, seed):
    W, H = 48, 32
    im = new(W, H); p = im.load(); r = rng_for(seed)
    for y in range(H):
        for x in range(W):
            edge = min(x, y, W - 1 - x, H - 1 - y)
            if edge == 0: c = dark
            elif edge <= 2: c = trim if (x + y) % 4 else lift(trim, -30)
            elif edge == 3: c = dark
            else:
                c = main
                cx, cy = abs(x - W / 2 + 0.5), abs(y - H / 2 + 0.5)
                if abs(cx * 0.6 + cy - 8) < 0.8: c = trim
                elif cx * 0.6 + cy < 3: c = lift(trim, 20)
                elif (x // 4 + y // 4) % 2 == 0: c = lift(main, -12)
            p[x, y] = c
    for k in range(0, W, 4):
        p[k, 0] = (0, 0, 0, 0); p[k, H - 1] = (0, 0, 0, 0)
    return im
group("RUG", [rug(hx("8e2433"), hx("e8b84a"), hx("4a1018"), "rugA"), rug(hx("2f6a4a"), hx("e8d27a"), hx("173826"), "rugB"),
              rug(hx("3a3a6e"), hx("c8c8e8"), hx("1c1c38"), "rugC")], 0, 0)

def goldpile(v):
    rows = [["....yy....", "..yyYyy...", ".yYyyyYy..", "yyyyYyyyyy", "oyyyyyyyyo"], [".yy..", "yYyy.", "yyyYy", "oyyyo"]][v]
    return outline(ascii_img(rows, {"y": hx("f0c040"), "Y": hx("fff0a0"), "o": hx("b8862a")}))
group("GOLDPILE", [goldpile(0), goldpile(1)], "bc")

def candelabra(f):
    fl = hx("ffd84a") if f == 0 else hx("ffb030")
    rows = [".f.f.f.", ".w.w.w.", ".g.g.g.", ".ggggg.", "...g...", "...g...", "...g...", "..ggg..", ".ggggg."]
    rows[0] = rows[0] if f == 0 else "f..f..f"[:7]
    return outline(ascii_img(rows, {"f": fl, "w": hx("f4f0e0"), "g": hx("c8a040")}))
group("CANDLE", [candelabra(0), candelabra(1)], "bc")

# ---------------------------------------------------------------- the hall (lobby) furniture
def bricks(p, x0, y0, x1, y1, lo, hi, mortar, seed):
    r = rng_for(seed)
    for y in range(y0, y1):
        for x in range(x0, x1):
            row = (y - y0) // 4
            off = 3 if row % 2 else 0
            if (y - y0) % 4 == 3 or (x - x0 + off) % 6 == 5: c = mortar
            else: c = lift(lo if ((x - x0 + off) // 6 + row) % 2 else hi, r.randint(-4, 4))
            p[x, y] = c

def fireplace():
    W, H = 36, 58
    im = new(W, H); p = im.load()
    lo, hi, mortar = hx("8c8278"), hx("9e948a"), hx("5c554e")
    bricks(p, 5, 0, 31, 26, lo, hi, mortar, "chim")
    for y in range(0, 26): p[5, y] = lift(hi, 16); p[30, y] = shade(lo, 0.7)
    for x in range(5, 31): p[x, 0] = hx("6a625a")
    for (sx0, sy0, sx1, sy1) in ((10, 6, 26, 21), (26, 6, 10, 21)):
        n = 16
        for k in range(n + 1):
            x = round(sx0 + (sx1 - sx0) * k / n); y = round(sy0 + (sy1 - sy0) * k / n)
            p[x, y] = hx("e0e4ec") if k > 3 else hx("8a5a32")
            if k <= 3: p[x, y] = hx("c8a040")
    for y in range(9, 19):
        for x in range(14, 23):
            dx = abs(x - 18); dy = y - 9
            if dx <= 4 - max(0, dy - 5) // 1 and not (dy > 6 and dx > 9 - dy):
                edge = dx == 4 - max(0, dy - 5) or y == 9 or dy == 9
                p[x, y] = hx("e8b84a") if edge else hx("9a2a2a") if dx > 1 else hx("e8b84a") if dy in (3, 4) else hx("9a2a2a")
    for x in range(W):
        p[x, 26] = hx("b07c48"); p[x, 27] = hx("7a4e2c"); p[x, 28] = hx("7a4e2c"); p[x, 29] = hx("4a2e1c")
    for cx in (7, 28):
        p[cx, 25] = hx("f0e8d0"); p[cx, 24] = hx("f0e8d0"); p[cx, 23] = hx("ffd84a"); p[cx, 22] = hx("ff9a2a")
    bricks(p, 0, 30, W, 56, lo, hi, mortar, "box")
    for y in range(30, 56): p[0, y] = lift(hi, 16); p[W - 1, y] = shade(lo, 0.7)
    for y in range(37, 56):
        for x in range(9, 27):
            if y < 39 and (x < 11 or x > 24): continue
            if y == 37 and (x < 12 or x > 23): continue
            t = (y - 37) / 18
            p[x, y] = mix(hx("120c10"), hx("2a1c1c"), t)
    for x in range(8, 28):
        if p[x, 36][3] and x in range(11, 25): p[x, 36] = hx("4a423c")
    for x in range(W):
        p[x, 56] = hx("b0a496"); p[x, 57] = hx("7e7266")
    return outline(im)

def fire(f):
    r = rng_for(f"fire{f}")
    W, H = 16, 13
    im = new(W, H); p = im.load()
    for x in range(W):
        h = int(4 + 7 * math.sin((x + 0.5) / W * math.pi) * r.uniform(0.7, 1.15))
        for k in range(h):
            y = H - 1 - k
            t = k / max(h, 1)
            p[x, y] = hx("fff6c8") if t < 0.25 and 4 < x < 12 else hx("ffd84a") if t < 0.5 else hx("ff8a24") if t < 0.8 else hx("d8401a")
    for x in range(2, 14): p[x, H - 1] = hx("5a3a22") if x % 3 else hx("3a2414")
    return im

def bookshelf(v):
    r = rng_for(f"shelf{v}")
    W, H = 20, 34
    im = new(W, H); p = im.load()
    wood, hi, dark = hx("5e3c24"), hx("7a5030"), hx("24140e")
    for y in range(H):
        for x in range(W):
            p[x, y] = wood if x in (0, 1, W - 2, W - 1) or y in (0, 1, 2) or y >= H - 3 else dark
    for x in range(W): p[x, 0] = hi
    for y in range(H): p[0, y] = hi
    cols = [hx("b83a3a"), hx("3a6ab8"), hx("4f9a3e"), hx("8a4ab8"), hx("d8b050"), hx("c87a3a"), hx("e8e0d0"), hx("2e8a8a")]
    for sh in range(4):
        y0 = 3 + sh * 7
        for x in range(2, W - 2): p[x, y0 + 6] = wood
        x = 2
        while x < W - 2:
            if r.random() < 0.1: x += 1; continue
            bw = r.choice([1, 2, 2])
            bh = r.randint(3, 6)
            c = r.choice(cols)
            for xx in range(x, min(W - 2, x + bw)):
                for yy in range(y0 + 6 - bh, y0 + 6): p[xx, yy] = c if xx == x else shade(c, 0.78)
                p[xx, y0 + 6 - bh] = lift(c, 34)
                if bh >= 5: p[xx, y0 + 6 - bh + 2] = hx("e8c860") if xx == x else hx("b89a48")
            x += bw
    for x in range(2, W - 2): p[x, H - 3] = shade(wood, 0.8)
    return outline(im)

def window():
    W, H = 28, 26
    im = new(W, H); p = im.load()
    fr, s1, s2 = hx("5a3a24"), hx("16204a"), hx("34508a")
    for y in range(2, 22):
        for x in range(6, 22):
            if x in (6, 21) or y in (2, 21) or x == 13 or x == 14 or y == 11: p[x, y] = fr
            else: p[x, y] = mix(s1, s2, (y - 2) / 20)
    for (mx, my) in ((9, 5), (10, 5), (9, 6), (10, 6), (8, 6)): p[mx, my] = hx("f4f0d0")
    p[11, 5] = hx("c8c4a8"); p[11, 6] = hx("c8c4a8")
    for (sx, sy) in ((18, 4), (16, 8), (19, 14), (9, 16), (17, 18), (11, 13)): p[sx, sy] = hx("e8f0ff")
    for x in range(4, 24): p[x, 22] = hx("b07c48"); p[x, 23] = hx("7a4e2c"); p[x, 24] = hx("4a2e1c")
    for side in (0, 1):
        for y in range(0, 25):
            for k in range(6):
                x = k if side == 0 else W - 1 - k
                if y > 18 and k > 3 - (y - 19) // 2: continue
                c = hx("9a2a2a") if k % 3 != 1 else hx("7a1e1e")
                if k == 4: c = hx("b83a3a")
                p[x, y] = c
        tie = 15
        for k in range(5):
            x = k if side == 0 else W - 1 - k
            p[x, tie] = hx("e8b84a")
    for x in range(W):
        p[x, 0] = hx("7a1e1e"); p[x, 1] = hx("e8b84a") if x % 3 else hx("c8a040")
    return outline(im)

def painting(v):
    W, H = 18, 14
    im = new(W, H); p = im.load()
    for y in range(H):
        for x in range(W):
            if x in (0, W - 1) or y in (0, H - 1): p[x, y] = hx("a07a28")
            elif x in (1, W - 2) or y in (1, H - 2): p[x, y] = hx("e0b850")
            else:
                if v == 0:
                    c = hx("8ac0e8") if y < 6 else hx("5a9a46") if y < 9 + (x % 4 == 0) else hx("3e7a32")
                    if 5 <= y <= 8 and 9 <= x <= 13 and y >= 5 + abs(x - 11): c = hx("7a8a9a")
                else:
                    c = hx("241e40") if y < 8 else hx("1a1630")
                    if 4 <= y <= 10 and 6 <= x <= 11 and not (y == 4 and x % 2): c = hx("3a3458")
                    if y == 7 and x in (8, 9): c = hx("ffd84a")
                p[x, y] = c
    if v == 0: p[4, 3] = hx("fff6a0"); p[5, 3] = hx("fff6a0"); p[4, 4] = hx("fff6a0")
    else:
        for (sx, sy) in ((3, 3), (13, 3), (15, 6)): p[sx, sy] = hx("ffffff")
        p[14, 3] = hx("f4f0d0")
    return outline(im)

def banner(col, emb):
    rows = ["bbbbbbbbbb", ".cccccccc.", ".cccccccc.", ".ccceeccc.", ".cceeeecc.", ".ccceeccc.", ".cccecccc.", ".cccecccc.",
            ".cccccccc.", ".cccccccc.", ".tttttttt.", ".cccccccc.", ".cccccccc.", ".ccc..ccc.", ".cc....cc.", ".c......c."]
    return outline(ascii_img(rows, {"b": hx("8a6a3a"), "c": col, "e": emb, "t": hx("e8b84a")}))

def sconce(f):
    rows = ["...f...", "..fFf..", "..fYf..", "...w...", "...w...", ".ggggg.", "..GGG..", "...g...", "..ggg..", "..GGG.."] if f == 0 else \
           [".......", "...f...", "..fFf..", "...w...", "...w...", ".ggggg.", "..GGG..", "...g...", "..ggg..", "..GGG.."]
    return outline(ascii_img(rows, {"f": hx("ff9a2a"), "F": hx("ffd84a"), "Y": hx("fff6c8"), "w": hx("f0e8d0"), "g": hx("d8b050"), "G": hx("8a6a28")}))

def plant(v):
    if v == 0:
        rows = ["......g.......", "..g..gGg..g...", ".gGg.gGg.gGg..", "..gGggGggGg...", "g..gGgGgGg..g.", "GggggGGGgggGg.", ".gGgGgGgGgGg..",
                "..ggGgGgGgg...", "gGgggGGGgggGg.", ".gGgGgGgGgGg..", "...ggGGGgg....", "....gGGGg.....", ".....ggg......", "....oooooo....",
                "...oOOOOOOo...", "...oOOOOOOo...", "....oOOOOo....", "....oOOOOo....", ".....oooo....."]
    else:
        rows = ["....gg......", "..gGGgg.....", ".gGgGGgGg...", "gGgGgGGgGg..", ".gGGgGgGGg..", "..ggGgGgg...", "...gGGg.....", "...oooooo...",
                "..oOOOOOOo..", "..oOOOOOOo..", "...oOOOOo...", "....oooo...."]
    return outline(ascii_img(rows, {"g": hx("3f8a3a"), "G": hx("7cc75a"), "o": hx("7a3e22"), "O": hx("b5603f")}))

def pedestal(lit):
    W, H = 18, 10
    im = new(W, H); p = im.load()
    cx = (W - 1) / 2
    for x in range(W):
        dx = (x - cx) / (W / 2)
        if abs(dx) > 1: continue
        hh = 3.2 * math.sqrt(max(0, 1 - dx * dx))
        ytop, ybot = 3 - hh, 3 + hh
        for y in range(H):
            if ytop - 0.5 <= y <= ybot + 0.5:
                c = hx("a49fb8") if y <= ytop + 1 else hx("8a84a0")
                if y >= ybot - 0.6: c = hx("e8b84a") if lit else hx("b08a3a")
                p[x, y] = c
            elif ybot + 0.5 < y <= ybot + 4.5:
                p[x, y] = hx("5e5870") if abs(dx) < 0.55 else hx("4e485e")
    return outline(im)

def target_board():
    rows = ["...rrrr...", "..rwwwwr..", ".rwrrrrwr.", ".rwrwwrwr.", ".rwrwwrwr.", ".rwrrrrwr.", "..rwwwwr..", "...rrrr...", "....bb....", "....bb....", "...b..b...", "..b....b.."]
    return outline(ascii_img(rows, {"r": hx("c83a3a"), "w": hx("f0ece0"), "b": hx("6a4428")}))

def lectern():
    rows = ["wwwwwwwwww", "wwkwwwwkww", "wwkwwwwkww", "rrrrrrrrrr", ".bbbbbbbb.", "...bbbb...", "...bBbb...", "...bBbb...", "...bBbb...", "...bBbb...", "..bbbbbb..", ".bbbbbbbb."]
    return outline(ascii_img(rows, {"w": hx("f4f0e0"), "k": hx("8a8070"), "r": hx("8a2433"), "b": hx("7a4e2c"), "B": hx("5a3620")}))

def clock():
    rows = ["...bbbb...", "..bBBBBb..", ".bbbbbbbb.", ".bwwwwwwb.", ".bwwkwwwb.", ".bwwkwwwb.", ".bwwwkkwb.", ".bwwwwwwb.", ".bbbbbbbb.",
            "..bbbbbb..", "..bddddb..", "..bdgddb..", "..bdgddb..", "..bdgddb..", "..bdgddb..", "..bdgddb..", "..bdOOdb..", "..bdOOdb..",
            "..bddddb..", "..bddddb..", "..bbbbbb..", "..bBbbBb..", "..bbbbbb..", ".bbbbbbbb.", ".bBBBBBBb.", "bbbbbbbbbb"]
    return outline(ascii_img(rows, {"b": hx("6a4428"), "B": hx("8a5a32"), "w": hx("f4f0e0"), "k": hx("2a2028"), "d": hx("2a1810"), "g": hx("c8a040"), "O": hx("e8c050")}))

def big_rug():
    W, H = 176, 104
    main, trim, dark, blue, blue2 = hx("7a2030"), hx("e0b04a"), hx("3e0e18"), hx("2a5a7a"), hx("1e4460")
    im = new(W, H); p = im.load()
    cx, cy = (W - 1) / 2, (H - 1) / 2
    for y in range(H):
        for x in range(2, W - 2):
            edge = min(x - 2, y, W - 3 - x, H - 1 - y)
            dx, dy = abs(x - cx), abs(y - cy)
            if edge == 0: c = dark
            elif edge <= 3: c = trim if (x + y) % 6 else lift(trim, -40)
            elif edge == 4: c = dark
            elif edge <= 8:
                c = blue2 if ((x + y) // 2) % 4 == 0 or ((x - y) // 2) % 4 == 0 else blue
                if edge == 6 and (x % 8 == 0 or y % 8 == 0): c = trim
            elif edge == 9: c = dark
            else:
                c = main
                if (x + y) % 14 == 0 or (x - y) % 14 == 0: c = lift(main, -14)
                dd = dx * 0.55 + dy
                if dd < 6: c = trim
                elif dd < 7.5: c = dark
                elif dd < 21:
                    c = blue
                    if abs(dd - 14) < 0.7: c = trim
                elif dd < 23: c = trim
                elif dd < 24: c = dark
                for (kx, ky) in ((10, 10), (W - 11, 10), (10, H - 11), (W - 11, H - 11)):
                    cd = abs(x - kx) * 0.55 + abs(y - ky)
                    if cd < 13: c = blue if cd < 11.5 else trim
                    if cd < 4: c = trim
            p[x, y] = c
    for y in range(1, H - 1, 2):
        for x in (0, 1, W - 2, W - 1): p[x, y] = hx("e8e0c8")
    return im

def dais():
    W, H = 52, 30
    im = new(W, H); p = im.load()
    for y in range(H):
        for x in range(W):
            d = ((x - (W - 1) / 2) / (W / 2)) ** 2 + ((y - (H - 1) / 2) / (H / 2)) ** 2
            if d <= 1.0:
                c = hx("5a5468") if d > 0.86 else hx("7a7490") if d > 0.8 else hx("6a6480")
                ang = math.atan2(y - (H - 1) / 2, (x - (W - 1) / 2) * H / W)
                if 0.5 < d < 0.6 and int(ang * 6) % 2 == 0: c = hx("6ac8ff")
                if 0.18 < d < 0.24: c = hx("9ae0ff")
                p[x, y] = c
    return outline(im)

def stone_statue(im):
    st = [hx("3e3a46"), hx("5e5a68"), hx("86828f"), hx("b4b0bc"), hx("d4d0da")]
    out = im.copy(); p = out.load()
    for y in range(out.height):
        for x in range(out.width):
            c = p[x, y]
            if c[3] == 0 or c[:3] == OUTLINE[:3]: continue
            lum = (c[0] * 0.3 + c[1] * 0.59 + c[2] * 0.11) / 255
            p[x, y] = st[min(4, int(lum * 5))]
    return out

group("HALLWALL", [hall_wall(0), hall_wall(1)], 0, 0)
group("FIREPLACE", [fireplace()], "bc")
group("FIRE", [fire(i) for i in range(3)], "bc")
group("BOOKSHELF", [bookshelf(0), bookshelf(1)], "bc")
group("WINDOW", [window()], "bc")
group("PAINTING", [painting(0), painting(1)], "bc")
group("BANNER", [banner(hx("9a2a2a"), hx("e8b84a")), banner(hx("2a4a8a"), hx("e8e8f0"))], "bc")
group("SCONCE", [sconce(0), sconce(1)], "bc")
group("PLANT", [plant(0), plant(1)], "bc")
group("PEDESTAL", [pedestal(False), pedestal(True)], "bc")
group("TARGET", [target_board()], "bc")
group("LECTERN", [lectern()], "bc")
group("CLOCK", [clock()], "bc")
group("HALLRUG", [big_rug()], 0, 0)
group("DAIS", [dais()], None, None)
_hs = []
for _hn in HERO_NAMES:
    _hs.append(stone_statue(sprites[groups["HERO_" + _hn][0]][1]))
group("HSTATUE", _hs, 8, 15)

# ---------------------------------------------------------------- logo
FONT5 = {
    "A": [".xxx.", "x...x", "xxxxx", "x...x", "x...x"], "B": ["xxxx.", "x...x", "xxxx.", "x...x", "xxxx."], "C": [".xxxx", "x....", "x....", "x....", ".xxxx"],
    "D": ["xxxx.", "x...x", "x...x", "x...x", "xxxx."], "E": ["xxxxx", "x....", "xxxx.", "x....", "xxxxx"], "G": [".xxxx", "x....", "x..xx", "x...x", ".xxx."],
    "H": ["x...x", "x...x", "xxxxx", "x...x", "x...x"], "I": ["xxx", ".x.", ".x.", ".x.", "xxx"], "K": ["x..x.", "x.x..", "xx...", "x.x..", "x..x."],
    "N": ["x...x", "xx..x", "x.x.x", "x..xx", "x...x"], "O": [".xxx.", "x...x", "x...x", "x...x", ".xxx."], "S": [".xxxx", "x....", ".xxx.", "....x", "xxxx."],
    "T": ["xxxxx", "..x..", "..x..", "..x..", "..x.."], " ": ["..", "..", "..", "..", ".."],
}
def logo(text, scale=3):
    w = sum(len(FONT5[c][0]) + 1 for c in text) - 1
    base = new(w, 5); p = base.load()
    x0 = 0
    for c in text:
        g = FONT5[c]
        for y, row in enumerate(g):
            for x, ch in enumerate(row):
                if ch == "x": p[x0 + x, y] = (255, 255, 255, 255)
        x0 += len(g[0]) + 1
    big = base.resize((w * scale, 5 * scale), Image.NEAREST)
    q = big.load()
    top, bot = hx("ffe9a8"), hx("e0862a")
    for y in range(big.height):
        for x in range(big.width):
            if q[x, y][3]:
                t = y / (big.height - 1)
                q[x, y] = mix(top, bot, t)
                if y % scale == 0 and t < 0.2: q[x, y] = hx("fffbe8")
    o = outline(big, hx("3a1a14"), diag=True)
    o2 = outline(o, hx("1b1424"))
    sh = new(o2.width, o2.height + 3)
    sp = o2.copy(); spp = sp.load()
    for y in range(sp.height):
        for x in range(sp.width):
            if spp[x, y][3]: spp[x, y] = (20, 10, 30, 255)
    sh.paste(sp, (0, 3), sp); sh.paste(o2, (0, 0), o2)
    return sh
group("LOGO", [logo("KNIGHTSHADE", 3)])

# ---------------------------------------------------------------- weapons
RAR_METAL = [("a8aeb8", "6c7280"), ("8fae8a", "4f6e4a"), ("7aa0d8", "3f5c94"), ("b080e0", "5e3a92"), ("f0b84a", "a86a1a"), ("e85a4a", "8a2222")]
ELEM_COL = ["ffd84a", "ff6a2a", "7fdcff", "7ae05a", "c890ff"]
WOOD = ("a8743e", "6e4422")

class Canvas:
    def __init__(s, w, h):
        s.im = new(w, h); s.p = s.im.load(); s.w = w; s.h = h
    def px(s, x, y, c):
        if 0 <= x < s.w and 0 <= y < s.h: s.p[x, y] = c
    def rect(s, x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1): s.px(x, y, c)
    def hline(s, x0, x1, y, c):
        for x in range(x0, x1 + 1): s.px(x, y, c)

def shade_pass(im):
    w, h = im.size; p = im.load()
    for x in range(w):
        top = None
        for y in range(h):
            if p[x, y][3]:
                if top is None:
                    top = y; p[x, y] = lift(p[x, y], 28)
        bot = None
        for y in range(h - 1, -1, -1):
            if p[x, y][3]:
                p[x, y] = shade(p[x, y], 0.72); break
    return im

def draw_gun(spec, r):
    cls = spec["cls"]; rar = spec["rar"]; el = spec["elem"]
    m1, m2 = hx(RAR_METAL[rar][0]), hx(RAR_METAL[rar][1])
    if spec.get("pal"):
        m1, m2 = hx(spec["pal"][0]), hx(spec["pal"][1])
    ec = hx(ELEM_COL[el]) if el else None
    wood = hx(WOOD[0]) if r.random() < 0.4 and rar < 4 else None
    L = {"pistol": 11, "smg": 14, "rifle": 19, "shotgun": 18, "sniper": 25, "mg": 21, "blaster": 15, "laser": 18, "launcher": 22, "special_gun": 16}[cls]
    L += r.randint(-1, 2)
    H = 9 if cls in ("launcher", "mg") else 8
    c = Canvas(L + 2, H + 2)
    by = 2
    bh = 3 if cls in ("pistol", "smg", "blaster") else 3
    if cls == "launcher":
        c.rect(1, 2, L, 5, m1); c.rect(1, 5, L, 5, m2); c.rect(L - 2, 1, L, 6, m2)
        c.rect(5, 6, 7, 8, wood or m2)
        if ec: c.rect(L - 1, 3, L - 1, 4, ec)
        c.px(L, 3, hx("ff5a3a")); c.px(L, 4, hx("ff5a3a"))
        grip = (6, 6); muzzle = (L, 3)
    else:
        bodyEnd = int(L * (0.45 if cls in ("pistol", "blaster") else 0.62))
        c.rect(2, by, bodyEnd, by + bh - 1, m1)
        c.hline(2, bodyEnd, by + bh - 1, m2)
        bar_y = by + (1 if bh >= 3 else 0)
        c.rect(bodyEnd + 1, bar_y, L, bar_y + (1 if cls in ("shotgun", "mg", "sniper") else 0), m2 if cls != "laser" else m1)
        if cls == "shotgun": c.rect(bodyEnd + 1, bar_y + 2, L - 2, bar_y + 2, m2)
        if cls == "mg":
            for k in range(bodyEnd + 1, L, 2): c.px(k, bar_y - 1, m2)
            c.rect(bodyEnd - 3, by + bh, bodyEnd, by + bh + 2, m2)
        # grip
        gx = 3 if cls in ("pistol", "blaster", "smg") else 6
        c.rect(gx, by + bh, gx + 2, by + bh + 3, wood or m2)
        c.px(gx + 3, by + bh, m2)
        if cls in ("rifle", "sniper", "shotgun", "mg", "laser"):
            c.rect(0, by + 1, 2, by + bh + 1, wood or m2)
        if cls in ("smg", "rifle"):
            c.rect(bodyEnd - 4, by + bh, bodyEnd - 2, by + bh + 2 + (1 if cls == "rifle" else 0), m2)
        if cls == "sniper":
            c.rect(bodyEnd - 7, by - 2, bodyEnd - 2, by - 1, hx("3a3a48")); c.px(bodyEnd - 2, by - 2, hx("7fe6ff"))
        if cls in ("laser", "blaster"):
            c.rect(bodyEnd - 1, by - 1, bodyEnd + 1, by + bh, m2)
            c.px(L, bar_y, ec or hx("7fe6ff"))
            for k in range(3, bodyEnd - 1, 3): c.px(k, by + 1, ec or hx("7fe6ff"))
        if rar >= 4:
            c.hline(3, bodyEnd - 1, by, hx("ffe9a8"))
        if ec and cls not in ("laser", "blaster"):
            c.px(bodyEnd - 1, by + 1, ec); c.px(bodyEnd - 2, by + 1, ec)
        grip = (gx + 1, by + bh + 1); muzzle = (L, bar_y)
    im = shade_pass(c.im)
    return outline(im), (grip[0] + 1, grip[1] + 1), (muzzle[0] + 2, muzzle[1] + 1)

def draw_staff(spec, r):
    rar = spec["rar"]; el = spec["elem"]
    ec = hx(ELEM_COL[el] if el else ["c890ff", "7fdcff", "ffd84a", "ff7ad0"][r.randint(0, 3)])
    shaft = hx(WOOD[0]) if r.random() < 0.6 else hx(RAR_METAL[rar][1])
    L = 20 + r.randint(0, 4)
    c = Canvas(L + 4, 9)
    c.rect(0, 4, L - 4, 4, shaft); c.rect(0, 5, L - 4, 5, shade(shaft, 0.7))
    kind = r.randint(0, 3)
    hx0 = L - 4
    if kind == 0:
        c.rect(hx0, 2, hx0 + 3, 7, hx(RAR_METAL[rar][0])); c.rect(hx0 + 1, 3, hx0 + 3, 6, ec); c.px(hx0 + 2, 3, (255, 255, 255, 255))
    elif kind == 1:
        c.px(hx0, 2, shaft); c.px(hx0, 7, shaft); c.rect(hx0 + 1, 1, hx0 + 1, 2, shaft); c.rect(hx0 + 1, 7, hx0 + 1, 8, shaft)
        c.rect(hx0 + 2, 3, hx0 + 4, 6, ec); c.px(hx0 + 3, 3, (255, 255, 255, 255))
    elif kind == 2:
        for k in range(4): c.rect(hx0 + k, 4 - k // 2, hx0 + k, 5 + k // 2, ec)
        c.px(hx0 + 1, 4, (255, 255, 255, 255))
    else:
        c.rect(hx0, 3, hx0 + 4, 6, hx("f0c040")); c.rect(hx0 + 1, 4, hx0 + 3, 5, ec)
    if rar >= 3: c.px(4, 4, hx("f0c040")); c.px(8, 4, hx("f0c040"))
    im = shade_pass(c.im)
    return outline(im), (4, 6), (L + 3, 5)

def draw_blade(spec, r):
    cls = spec["cls"]; rar = spec["rar"]; el = spec["elem"]
    bl = hx(spec["pal"][0]) if spec.get("pal") else hx(["d8dce6", "d8e6d8", "c8d8f0", "e0d0f0", "fff0c0", "ffd0c8"][rar])
    if el: bl = mix(bl, hx(ELEM_COL[el]), 0.55)
    edge = lift(bl, 40)
    if cls == "sword":
        L = 18 + r.randint(0, 6); W = r.choice([2, 3, 3, 4])
        c = Canvas(L + 4, 10)
        cy = 4
        c.rect(0, cy, 3, cy + 1, hx("6a4428"))
        c.rect(4, cy - 2, 4, cy + 3, hx("f0c040") if rar >= 3 else hx("8a8a9a"))
        c.rect(5, cy - (W // 2), L - 1, cy - (W // 2) + W - 1, bl)
        c.hline(5, L - 1, cy - (W // 2), edge)
        c.px(L, cy, bl); c.px(L + 1, cy, edge)
        if el: c.hline(6, L - 3, cy - (W // 2) + W - 1, hx(ELEM_COL[el]))
        grip = (2, cy + 1); muzzle = (L + 1, cy)
    elif cls == "spear":
        L = 24 + r.randint(0, 4)
        c = Canvas(L + 4, 7)
        c.rect(0, 3, L - 5, 3, hx(WOOD[0])); c.rect(0, 4, L - 5, 4, hx(WOOD[1]))
        c.rect(L - 5, 2, L - 1, 5, bl); c.rect(L, 3, L + 1, 4, edge)
        c.px(L - 6, 2, hx("c03a3a")); c.px(L - 6, 5, hx("c03a3a"))
        grip = (6, 4); muzzle = (L + 1, 3)
    elif cls in ("axe", "hammer"):
        L = 16 + r.randint(0, 4)
        c = Canvas(L + 4, 14)
        c.rect(0, 6, L - 2, 7, hx(WOOD[0]))
        if cls == "axe":
            for k in range(6):
                c.rect(L - 6 + k, 1 + k // 2, L - 6 + k, 12 - k // 2, bl if k < 5 else edge)
        else:
            c.rect(L - 4, 2, L + 1, 11, bl); c.rect(L - 4, 2, L + 1, 3, edge); c.rect(L - 3, 6, L, 7, shade(bl, 0.7))
        grip = (3, 7); muzzle = (L + 1, 6)
    elif cls == "dagger":
        L = 11
        c = Canvas(L + 3, 6)
        c.rect(0, 2, 2, 3, hx("4a3a3a")); c.rect(3, 1, 3, 4, hx("8a8a9a")); c.rect(4, 2, L - 1, 3, bl); c.hline(4, L - 1, 2, edge); c.px(L, 2, edge)
        grip = (1, 3); muzzle = (L, 2)
    else:  # fist
        c = Canvas(9, 8)
        c.rect(0, 2, 2, 5, shade(bl, 0.7))
        c.rect(3, 1, 7, 6, bl); c.rect(8, 2, 8, 5, bl)
        for k in (2, 4): c.px(7, k + 1, shade(bl, 0.6)); c.px(8, k + 1, shade(bl, 0.6))
        c.hline(3, 7, 1, edge); c.rect(4, 5, 6, 6, shade(bl, 0.8))
        grip = (2, 4); muzzle = (8, 4)
    im = shade_pass(c.im)
    return outline(im), (grip[0] + 1, grip[1] + 1), (muzzle[0] + 1, muzzle[1] + 1)

def draw_bow(spec, r):
    rar = spec["rar"]; el = spec["elem"]
    limb = hx(WOOD[0]) if rar < 3 else hx(RAR_METAL[rar][0])
    cross = spec["cls"] == "crossbow"
    if cross:
        c = Canvas(16, 13)
        c.rect(0, 6, 12, 7, hx(WOOD[0])); c.rect(0, 7, 12, 7, hx(WOOD[1]))
        for k in range(6):
            c.px(11 - k // 2, 6 - k - 1, limb); c.px(11 - k // 2, 7 + k + 1, limb)
        c.px(13, 6, hx("d8dce8")); c.px(14, 6, hx("d8dce8"))
        if el: c.px(12, 6, hx(ELEM_COL[el]))
        im = shade_pass(c.im)
        return outline(im), (4, 9), (16, 7)
    c = Canvas(9, 19)
    pts = []
    for y in range(19):
        t = (y - 9) / 9.0
        x = int(round(6 - 5 * t * t))
        pts.append((x, y))
        c.px(x, y, limb); c.px(x - 1, y, shade(limb, 0.75))
    for y in range(1, 18): c.px(1, y, (235, 235, 240, 255))
    c.rect(5, 8, 7, 10, hx("6a4428"))
    if el: c.px(6, 4, hx(ELEM_COL[el])); c.px(6, 14, hx(ELEM_COL[el]))
    if rar >= 4: c.px(5, 1, hx("f0c040")); c.px(5, 17, hx("f0c040"))
    im = c.im
    return outline(im), (7, 10), (8, 10)

def draw_throw(spec, r):
    k = spec.get("proj", "shuriken")
    im = PROJ.get(k, PROJ["shuriken"]).copy()
    return im, (im.width // 2, im.height // 2), (im.width - 1, im.height // 2)

SPECIAL_ART = {
    "pan": ([".....oooo.", "...oommmmo", "oooommmmmm", "bbbommmmmm", "oooommmmmm", "...oommmmo", ".....oooo."], {"o": OUTLINE, "m": hx("3a3a44"), "b": hx("6a4428")}),
    "baguette": (["..oooooooooooo..", ".obbcbbbcbbbcbbo", "obbbbbbbbbbbbbbo", ".obbbbbbbbbbbbo.", "..oooooooooooo.."], {"o": OUTLINE, "b": hx("d8a050"), "c": hx("f0d090")}),
    "fish": (["......ooo.....", "..oooobbbooo.o", ".obwbbbbbbbbooo", "obbbbbbbbbbbbbo", ".obbbbbbbbbbooo", "..ooooobbbbo.o", ".......ooo...."], {"o": OUTLINE, "b": hx("5aa8e0"), "w": hx("ffffff")}),
    "umbrella": (["...oooooo..", ".oorrrrrroo", "orrRrrRrrro", "oooooooooo.", ".....o.....", ".....o.....", ".....o.o...", "......o...."], {"o": OUTLINE, "r": hx("e03a5a"), "R": hx("ff8aa0")}),
    "guitar": (["oo...........", "ooooooooo....", "obbbbbbbooo..", "....oooyyyyo.", "....oyyyoyyyo", "....oyyyyyyo.", ".....ooooo..."], {"o": OUTLINE, "b": hx("6a4428"), "y": hx("e0803a")}),
    "carrot": (["g.........", "gg.oooooo.", "ggooooOooo", "g..oooooo.", "........o."], {"g": hx("4fbf4a"), "o": hx("ff8a2a"), "O": hx("ffc080")}),
    "broom": (["...............yy", "bbbbbbbbbbbbbbyyy", "...............yy"], {"b": hx("8a5a32"), "y": hx("e0c070")}),
    "lollipop": ([".........ppp", "........pPpPp", "bbbbbbbbpPPpp", "........pPpPp", ".........ppp"], {"b": hx("f4f4f4"), "p": hx("ff5ab0"), "P": hx("ffffff")}),
    "plunger": (["..........rr", ".........rrrr", "bbbbbbbbbrrrr", ".........rrrr", "..........rr"], {"b": hx("c8a070"), "r": hx("c02a2a")}),
    "trident": (["............y..", "............y.y", "yyyyyyyyyyyyyyy", "............y.y", "............y.."], {"y": hx("f0c040")}),
    "scythe": (["..............mm", ".............mmM", "............mmM.", "bbbbbbbbbbbbmM..", "...........mm...", "..........m....."], {"b": hx("4a3a4a"), "m": hx("c8d0dc"), "M": hx("ffffff")}),
    "book": (["ooooooo", "obbbbbo", "obyyybo", "obbybbo", "obbbbbo", "ooooooo"], {"o": OUTLINE, "b": hx("7a3ab8"), "y": hx("f0c040")}),
    "dice": (["ooooo", "owwwo", "owbwo", "owwwo", "ooooo"], {"o": OUTLINE, "w": hx("f8f8f8"), "b": hx("e03a3a")}),
    "chopsticks": (["....................m", "bbbbbbbbbbbbbbbbbbbm.", "..bbbbbbbbbbbbbbbbbbm"], {"b": hx("c88a3a"), "m": hx("a06a2a")}),
    "wrench": (["..........mm", "mmmmmmmmmmm.", "..........mm"], {"m": hx("a8b0bc")}),
    "pickaxe": (["..........mm..", "...........mm.", "bbbbbbbbbbbmm.", "...........mm.", "..........mm.."], {"b": hx("8a5a32"), "m": hx("a8b0bc")}),
    "torch": (["..........yf", "bbbbbbbbbbyYf", "..........yf"], {"b": hx("6a4428"), "y": hx("ff9a2a"), "Y": hx("ffe060"), "f": hx("ff5a1a")}),
    "candy": (["..........rwr", "bbbbbbbbbwrwr", "..........rwr"], {"b": hx("f4f4f4"), "r": hx("e03a3a"), "w": hx("ffffff")}),
    "rose": (["...........rr", "ggggggggggrRr", "....g......rr"], {"g": hx("3f8a3a"), "r": hx("d02a4a"), "R": hx("ff7a8a")}),
    "bubblewand": (["..........ooo", "bbbbbbbbbo..o", "..........ooo"], {"b": hx("ff8ad0"), "o": hx("9ae8ff")}),
    "bone": (["ww...........ww", ".wwwwwwwwwwwww.", "ww...........ww"], {"w": hx("f0e8d8")}),
    "lantern": (["...oo...", "..oyyo..", "bboyYyo.", "..oyyo..", "...oo..."], {"o": OUTLINE, "b": hx("6a4428"), "y": hx("ffd84a"), "Y": hx("ffffff")}),
    "cane": (["............ww", "...........w..w", "wrwrwrwrwrwr...", ], {"w": hx("ffffff"), "r": hx("e03a3a")}),
    "drum": (["..ooooo..", ".orrrrro.", "owwwwwwwo", "orrrrrrro", ".ooooooo."], {"o": OUTLINE, "r": hx("c03a3a"), "w": hx("f0e8e0")}),
    "horn": (["....oo", "...oyo", "oooyyo", "oyyyyo", "oooooo"], {"o": OUTLINE, "y": hx("f0c040")}),
}
def draw_special(spec, r):
    art = spec.get("art", "pan")
    rows, pal = SPECIAL_ART[art]
    im = ascii_img(rows, pal)
    im = outline(im)
    return im, (2, im.height // 2 + 1), (im.width - 1, im.height // 2)

# weapon class definitions -> (drawer, default stats)
WC = ["pistol", "smg", "rifle", "shotgun", "sniper", "mg", "laser", "blaster", "launcher", "bow", "crossbow", "staff",
      "sword", "spear", "axe", "hammer", "dagger", "fist", "throw", "special_gun", "special_melee"]
PROJ_IDS = ["bullet", "pellet", "heavy", "orb", "boltp", "arrow", "rocket", "grenade", "fire", "ice", "glob", "spark", "wave",
            "shuriken", "boomerang", "bubble", "saw", "star", "note", "bone", "card", "snowball", "leaf", "feather", "coinp",
            "missile", "flame", "petal", "kunai", "axe", "skull", "dice", "carrot", "fish", "donut", "beam", "none"]
FLAGS = {"pierce": 1, "bounce": 2, "homing": 4, "explode": 8, "split": 16, "charge": 32, "beam": 64, "melee": 128, "wave": 256,
         "return": 512, "arc": 1024, "spin": 2048, "chain": 4096, "knock": 8192, "slow": 16384, "reflect": 32768,
         "free": 65536, "auto": 131072, "big": 262144, "drill": 524288, "nova": 1048576, "rain": 2097152}

WEAPONS = []
NAMES = set()
def W(name, cls, rar, dmg, cost, rate, count=1, spread=4, speed=260, proj="bullet", flags="", elem=0, crit=5, radius=0, burst=1, art=None, pal=None, pproj=None, sfx=None):
    if name in NAMES: raise SystemExit("dup weapon " + name)
    NAMES.add(name)
    WEAPONS.append(dict(name=name, cls=cls, rar=rar, dmg=dmg, cost=cost, rate=rate, count=count, spread=spread, speed=speed,
                        proj=proj, flags=flags, elem=elem, crit=crit, radius=radius, burst=burst, art=art, pal=pal, sfx=sfx))

NONE, FIRE, ICE, POI, SHK = 0, 1, 2, 3, 4
EL_PREFIX = {FIRE: ["Flame", "Inferno", "Blaze", "Ember", "Scorch", "Magma", "Pyre", "Cinder"],
             ICE: ["Frost", "Glacial", "Rime", "Blizzard", "Snow", "Polar", "Hail", "Chill"],
             POI: ["Venom", "Toxic", "Blight", "Plague", "Viper", "Bog", "Acid", "Miasma"],
             SHK: ["Volt", "Storm", "Thunder", "Spark", "Static", "Tesla", "Arc", "Surge"]}
EL_PROJ = {FIRE: "fire", ICE: "ice", POI: "glob", SHK: "spark"}

def elemental_family(base, cls, base_rar, dmg, cost, rate, extra, elems=(FIRE, ICE, POI, SHK), idx=0):
    for e in elems:
        nm = f"{EL_PREFIX[e][idx % 8]} {base}"
        kw = dict(extra); kw.setdefault("proj", "bullet")
        if kw["proj"] in ("bullet", "pellet", "heavy", "orb"): kw["proj"] = EL_PROJ[e]
        W(nm, cls, min(5, base_rar + 1), int(dmg * 1.15 + 1), cost + 1, rate, elem=e, **kw)

# --- pistols
W("Old Pistol", "pistol", 0, 4, 0, 4.0, spread=6, flags="free")
W("Rusty Revolver", "pistol", 0, 5, 0, 2.6, spread=4, flags="free")
W("Sidearm", "pistol", 0, 4, 1, 5.0, spread=6)
W("Snub Nose", "pistol", 0, 6, 1, 3.0, spread=8)
W("Pocket Pistol", "pistol", 0, 3, 0, 6.0, spread=10, flags="free")
W("Duelist", "pistol", 1, 7, 1, 3.2, spread=2, crit=15)
W("Twin Barrel Pistol", "pistol", 1, 4, 1, 3.4, count=2, spread=10)
W("Hand Cannon", "pistol", 2, 14, 2, 1.6, proj="heavy", flags="knock", sfx="shot_heavy")
W("Desert Hawk", "pistol", 2, 10, 1, 2.4, proj="heavy", crit=12, sfx="shot_heavy")
W("Burst Pistol", "pistol", 1, 4, 1, 2.2, burst=3)
W("Ricochet Pistol", "pistol", 1, 5, 1, 3.5, flags="bounce")
W("Seeker Pistol", "pistol", 2, 5, 2, 3.0, proj="orb", flags="homing")
W("Ghost Pistol", "pistol", 2, 6, 2, 3.0, proj="orb", flags="pierce", pal=("c8d8ff", "7a8ab8"))
W("Golden Gun", "pistol", 4, 30, 4, 1.4, proj="heavy", crit=30, pal=("f0c040", "a87a1a"), sfx="shot_heavy")
W("Flintlock", "pistol", 1, 16, 1, 1.0, proj="heavy", spread=2, sfx="shot_heavy")
W("Signal Flare", "pistol", 1, 6, 2, 2.0, proj="fire", elem=FIRE, flags="explode", radius=18)
W("Nail Gun", "pistol", 1, 3, 1, 8.0, proj="pellet", spread=8, flags="auto")
W("Rivet Driver", "pistol", 2, 6, 1, 5.0, proj="pellet", flags="pierce|auto")
W("Pea Shooter", "pistol", 0, 3, 0, 5.0, proj="leaf", pal=("6fbf4a", "3a7a2e"), flags="free")
W("Dart Pistol", "pistol", 1, 5, 1, 4.0, proj="boltp", elem=POI)
W("Water Pistol", "pistol", 0, 2, 0, 8.0, proj="bubble", flags="slow|free|auto", pal=("5ab0ff", "2a6ac8"))
W("Star Pistol", "pistol", 3, 9, 2, 3.0, proj="star", flags="bounce", pal=("ffe04a", "c8a020"))
W("Hex Pistol", "pistol", 3, 8, 2, 3.0, proj="skull", flags="homing", pal=("8a4ab8", "4a2a6a"))
W("Stun Gun", "pistol", 1, 4, 2, 2.0, proj="spark", elem=SHK, flags="chain")
W("Marshal's Colt", "pistol", 3, 12, 1, 3.0, proj="heavy", crit=25, sfx="shot_heavy")
W("Six Shooter", "pistol", 2, 7, 1, 2.0, burst=6, spread=10)
W("Plasma Pistol", "pistol", 2, 9, 2, 3.0, proj="orb", pal=("7ae0ff", "2a7aa8"), sfx="laser_s")
W("Laser Pistol", "pistol", 1, 6, 1, 4.0, proj="boltp", pal=("ff6a7a", "a82a3a"), sfx="laser_s")
W("Toy Blaster", "pistol", 0, 3, 0, 4.5, proj="star", flags="free", pal=("ff8ad0", "c04a90"))
W("Coin Flipper", "pistol", 2, 7, 0, 3.0, proj="coinp", flags="free|bounce", pal=("ffd84a", "c89a20"))
W("Mini Cannon", "pistol", 2, 16, 3, 1.2, proj="heavy", flags="explode|knock", radius=20, sfx="cannon")
W("Card Shark", "pistol", 3, 6, 2, 4.0, count=3, spread=24, proj="card", pal=("f8f8f8", "c83a3a"))
elemental_family("Pistol", "pistol", 1, 5, 1, 3.6, {})
elemental_family("Revolver", "pistol", 1, 8, 1, 2.6, {"proj": "heavy"}, idx=1)
# --- smg
W("Buzzer", "smg", 0, 3, 1, 9.0, spread=12, flags="auto", sfx="shot_smg")
W("Hornet", "smg", 1, 3, 1, 11.0, spread=14, flags="auto", sfx="shot_smg")
W("Wasp", "smg", 1, 4, 1, 9.0, spread=10, flags="auto", sfx="shot_smg")
W("Spitfire", "smg", 2, 4, 1, 13.0, spread=14, flags="auto", sfx="shot_smg")
W("Vector", "smg", 2, 5, 1, 11.0, spread=8, flags="auto", sfx="shot_smg")
W("Street Sweeper", "smg", 1, 3, 1, 10.0, count=2, spread=16, flags="auto", sfx="shot_smg")
W("Machine Pistol", "smg", 0, 3, 1, 8.0, spread=12, flags="auto", sfx="shot_smg")
W("Gremlin", "smg", 2, 4, 1, 10.0, flags="auto|bounce", spread=12, sfx="shot_smg")
W("Needler", "smg", 2, 3, 1, 12.0, proj="boltp", flags="auto|homing", spread=10, pal=("ff8ad0", "a03a80"), sfx="laser_s2")
W("Pixel Pew", "smg", 1, 3, 1, 10.0, proj="orb", flags="auto", pal=("7aff7a", "2a8a2a"), sfx="laser_s2")
W("Bee Swarm", "smg", 3, 4, 1, 12.0, proj="star", flags="auto|homing", spread=20, pal=("ffd84a", "2a2a2a"))
W("Tommy", "smg", 2, 5, 1, 11.0, spread=10, flags="auto", pal=("a8743e", "3a3a44"), sfx="shot_smg")
W("Ratatat", "smg", 3, 5, 1, 14.0, spread=12, flags="auto", sfx="shot_smg")
W("Cyclone", "smg", 4, 6, 1, 16.0, spread=14, flags="auto|pierce", sfx="shot_smg")
W("Hailstorm SMG", "smg", 3, 4, 1, 12.0, proj="ice", elem=ICE, flags="auto", spread=12)
elemental_family("SMG", "smg", 1, 3, 1, 10.0, {"flags": "auto", "spread": 12}, idx=2)
elemental_family("Uzi", "smg", 2, 4, 1, 12.0, {"flags": "auto", "spread": 14}, idx=3)
# --- rifles
W("Assault Rifle", "rifle", 1, 5, 1, 7.0, spread=6, flags="auto", sfx="shot_mid")
W("Carbine", "rifle", 0, 5, 1, 5.5, spread=5, flags="auto", sfx="shot_mid")
W("Battle Rifle", "rifle", 2, 9, 1, 4.0, spread=3, flags="auto", sfx="shot_mid")
W("Burst Rifle", "rifle", 1, 5, 1, 2.6, burst=3, spread=3, sfx="shot_mid")
W("Tracer Rifle", "rifle", 2, 6, 1, 8.0, proj="boltp", flags="auto", spread=4, sfx="shot_mid2")
W("Old Musket", "rifle", 0, 14, 1, 1.1, spread=1, proj="heavy", sfx="shot_heavy")
W("Scout Rifle", "rifle", 1, 10, 1, 3.0, spread=1, crit=15, sfx="shot_mid2")
W("Ranger Rifle", "rifle", 2, 8, 1, 5.0, spread=3, flags="auto", crit=10, sfx="shot_mid")
W("Pulse Rifle", "rifle", 2, 6, 1, 3.0, burst=4, proj="orb", spread=3, pal=("7ae0ff", "2a6aa8"), sfx="laser_s")
W("Storm Carbine", "rifle", 3, 7, 1, 7.0, flags="auto|bounce", spread=5, sfx="shot_mid")
W("Longshot AR", "rifle", 3, 9, 1, 6.5, flags="auto|pierce", spread=3, sfx="shot_mid2")
W("Hunter's Rifle", "rifle", 2, 12, 1, 2.6, crit=20, spread=1, sfx="shot_mid2")
W("Lever Action", "rifle", 1, 11, 1, 2.2, spread=2, sfx="shot_heavy")
W("Bullpup", "rifle", 2, 6, 1, 9.0, flags="auto", spread=5, sfx="shot_mid")
W("Siege Rifle", "rifle", 4, 14, 2, 5.0, flags="auto|pierce|knock", spread=3, sfx="shot_heavy")
W("Golden Eagle", "rifle", 4, 12, 1, 7.0, flags="auto", crit=25, spread=3, pal=("f0c040", "8a6a1a"), sfx="shot_mid")
W("Ironclad", "rifle", 3, 8, 1, 8.0, flags="auto", spread=4, pal=("6a6a78", "2a2a34"), sfx="shot_mid")
W("Red Comet", "rifle", 5, 10, 1, 11.0, flags="auto|pierce", spread=3, pal=("e85a4a", "8a2222"), sfx="shot_mid")
elemental_family("Rifle", "rifle", 1, 5, 1, 7.0, {"flags": "auto", "spread": 5}, idx=4)
elemental_family("Carbine", "rifle", 2, 6, 1, 6.0, {"flags": "auto", "spread": 4}, idx=5)
elemental_family("Battle Rifle", "rifle", 3, 9, 1, 4.5, {"flags": "auto", "spread": 3}, idx=6)
# --- shotguns
W("Old Shotgun", "shotgun", 0, 3, 1, 1.6, count=5, spread=30, proj="pellet", sfx="shotgun")
W("Double Barrel", "shotgun", 1, 4, 2, 1.4, count=8, spread=34, proj="pellet", sfx="shotgun2")
W("Pump Shotgun", "shotgun", 1, 4, 1, 1.5, count=6, spread=26, proj="pellet", sfx="shotgun")
W("Blunderbuss", "shotgun", 1, 3, 1, 1.2, count=10, spread=44, proj="pellet", sfx="shotgun2")
W("Scattergun", "shotgun", 0, 3, 1, 1.8, count=6, spread=36, proj="pellet", sfx="shotgun")
W("Auto Shotgun", "shotgun", 2, 3, 1, 3.5, count=5, spread=28, proj="pellet", flags="auto", sfx="shotgun")
W("Slug Gun", "shotgun", 2, 22, 2, 1.3, count=1, spread=2, proj="heavy", flags="pierce|knock", sfx="shotgun2")
W("Flak Cannon", "shotgun", 3, 6, 3, 1.2, count=4, spread=20, proj="heavy", flags="split|explode", radius=14, sfx="cannon")
W("Riot Gun", "shotgun", 2, 4, 2, 1.6, count=7, spread=26, proj="pellet", flags="knock", sfx="shotgun")
W("Coach Gun", "shotgun", 1, 5, 2, 1.2, count=6, spread=22, proj="pellet", sfx="shotgun2")
W("Sawed-Off", "shotgun", 0, 4, 1, 1.4, count=7, spread=48, proj="pellet", sfx="shotgun2")
W("Bouncer", "shotgun", 2, 4, 2, 1.6, count=6, spread=30, proj="pellet", flags="bounce", sfx="shotgun")
W("Hydra", "shotgun", 4, 5, 2, 2.4, count=9, spread=38, proj="pellet", flags="auto", sfx="shotgun")
W("Doomsayer", "shotgun", 5, 7, 3, 2.0, count=12, spread=40, proj="heavy", flags="knock", pal=("e85a4a", "3a1a1a"), sfx="shotgun2")
W("Laser Shotgun", "shotgun", 3, 5, 3, 1.8, count=7, spread=30, proj="boltp", pal=("ff6a7a", "8a2a3a"), sfx="laser_m")
W("Star Burst", "shotgun", 3, 5, 3, 1.6, count=8, spread=360, proj="star", flags="bounce", pal=("ffe04a", "c89a20"))
W("Party Popper", "shotgun", 1, 2, 1, 2.0, count=10, spread=50, proj="petal", pal=("ff8ad0", "8a4ab8"))
W("Hedge Trimmer", "shotgun", 2, 3, 1, 2.2, count=7, spread=34, proj="leaf", pal=("6fbf4a", "3a6a2a"))
elemental_family("Shotgun", "shotgun", 1, 3, 2, 1.6, {"count": 6, "spread": 30, "sfx": "shotgun"}, idx=0)
elemental_family("Scattergun", "shotgun", 2, 4, 2, 1.8, {"count": 7, "spread": 34, "sfx": "shotgun2"}, idx=1)
elemental_family("Breath", "shotgun", 3, 3, 2, 6.0, {"count": 3, "spread": 30, "proj": "flame", "flags": "auto|pierce", "speed": 160}, idx=2)
# --- snipers
W("Long Rifle", "sniper", 1, 24, 2, 1.0, spread=0, speed=520, proj="heavy", crit=25, flags="pierce", sfx="shot_heavy")
W("Marksman", "sniper", 0, 18, 1, 1.2, spread=0, speed=500, proj="heavy", crit=20, sfx="shot_heavy")
W("Deadeye", "sniper", 2, 30, 3, 0.9, spread=0, speed=560, proj="heavy", crit=40, flags="pierce", sfx="shot_heavy")
W("Railgun", "sniper", 3, 40, 6, 0.8, spread=0, speed=900, proj="boltp", flags="pierce|charge", pal=("7ae0ff", "2a4a7a"), sfx="laser_b")
W("Anti-Material", "sniper", 4, 60, 8, 0.6, spread=0, speed=700, proj="heavy", flags="pierce|knock", crit=30, sfx="cannon")
W("Hunter", "sniper", 1, 20, 2, 1.1, spread=0, speed=520, proj="heavy", crit=20, sfx="shot_heavy")
W("Whisper", "sniper", 2, 26, 2, 1.0, spread=0, speed=600, proj="boltp", crit=35, pal=("3a3a44", "1a1a22"), sfx="shot_light")
W("Gauss Rifle", "sniper", 4, 34, 5, 1.2, spread=0, speed=800, proj="boltp", flags="pierce|bounce", pal=("8ad8ff", "2a5a8a"), sfx="laser_b")
W("Eagle Eye", "sniper", 3, 28, 3, 1.2, spread=0, speed=600, proj="heavy", crit=45, sfx="shot_heavy")
W("Executioner", "sniper", 5, 80, 10, 0.55, spread=0, speed=900, proj="heavy", flags="pierce|knock|charge", crit=50, pal=("e85a4a", "2a1a1a"), sfx="cannon")
elemental_family("Sniper", "sniper", 2, 24, 3, 1.0, {"spread": 0, "speed": 560, "flags": "pierce", "sfx": "shot_heavy"}, idx=3)
# --- machine guns
W("Gatling Gun", "mg", 2, 4, 1, 14.0, spread=12, flags="auto|spin", sfx="shot_smg")
W("Minigun", "mg", 3, 4, 1, 20.0, spread=14, flags="auto|spin", sfx="shot_smg")
W("Light Machine Gun", "mg", 1, 5, 1, 9.0, spread=8, flags="auto", sfx="shot_mid")
W("Chaingun", "mg", 2, 5, 1, 12.0, spread=10, flags="auto|spin", sfx="shot_mid")
W("Bullet Hose", "mg", 3, 3, 1, 24.0, spread=18, flags="auto|spin", sfx="shot_smg")
W("Heavy MG", "mg", 2, 8, 1, 7.0, spread=6, flags="auto|knock", proj="heavy", sfx="shot_heavy")
W("Vulcan", "mg", 4, 5, 1, 26.0, spread=12, flags="auto|spin|pierce", sfx="shot_smg")
W("Gold Gatling", "mg", 5, 7, 1, 24.0, spread=10, flags="auto|spin", crit=20, pal=("f0c040", "8a6a1a"), sfx="shot_smg")
W("Plasma Gatling", "mg", 4, 6, 1, 16.0, spread=10, flags="auto|spin", proj="orb", pal=("7ae0ff", "2a5a8a"), sfx="laser_s2")
W("Snow Blower", "mg", 2, 2, 1, 14.0, spread=24, flags="auto", proj="snowball", elem=ICE, speed=180, pal=("e8f4ff", "7aa6c8"))
W("Leaf Blower", "mg", 1, 2, 1, 16.0, spread=30, flags="auto|knock", proj="leaf", speed=200, pal=("6fbf4a", "c88a3a"))
elemental_family("Gatling", "mg", 2, 4, 1, 15.0, {"flags": "auto|spin", "spread": 12, "sfx": "shot_smg"}, idx=4)
# --- lasers (beams)
W("Laser Rifle", "laser", 2, 4, 1, 10.0, proj="beam", flags="beam|auto", pal=("ff6a7a", "8a2a3a"))
W("Beam Cannon", "laser", 3, 7, 2, 10.0, proj="beam", flags="beam|auto|big", pal=("7ae0ff", "2a4a7a"))
W("Prism", "laser", 4, 5, 2, 10.0, proj="beam", flags="beam|auto|bounce", pal=("f0f0ff", "8a8ab8"))
W("Fish Laser", "laser", 3, 6, 2, 10.0, proj="beam", flags="beam|auto", art="fish")
W("Mining Laser", "laser", 1, 3, 1, 10.0, proj="beam", flags="beam|auto|drill", pal=("f0c040", "6a5a2a"))
W("Death Ray", "laser", 5, 12, 3, 10.0, proj="beam", flags="beam|auto|big|pierce", pal=("e85a4a", "2a0a0a"))
W("Sunbeam", "laser", 4, 8, 2, 10.0, proj="beam", flags="beam|auto|big", elem=FIRE, pal=("ffd84a", "c86a1a"))
W("Ion Lance", "laser", 3, 6, 2, 10.0, proj="beam", flags="beam|auto|chain", elem=SHK, pal=("c890ff", "4a2a8a"))
W("Cryo Beam", "laser", 3, 5, 2, 10.0, proj="beam", flags="beam|auto", elem=ICE, pal=("b0e8ff", "3a7aa8"))
W("Bio Beam", "laser", 3, 5, 2, 10.0, proj="beam", flags="beam|auto", elem=POI, pal=("8ae07a", "2a6a2a"))
W("Pocket Laser", "laser", 0, 2, 1, 10.0, proj="beam", flags="beam|auto", pal=("ff6a7a", "6a6a78"))
W("Twin Lasers", "laser", 3, 4, 2, 10.0, count=2, spread=14, proj="beam", flags="beam|auto", pal=("ff6a7a", "3a3a44"))
W("Disco Ray", "laser", 2, 4, 1, 10.0, count=3, spread=40, proj="beam", flags="beam|auto", pal=("ff8ad0", "6a2a8a"))
W("Welder", "laser", 1, 3, 1, 10.0, proj="beam", flags="beam|auto", elem=FIRE, pal=("ffb060", "5a5a66"))
# --- blasters
W("Plasma Rifle", "blaster", 2, 7, 2, 5.0, proj="orb", pal=("7ae0ff", "2a5a8a"), flags="auto", sfx="laser_s")
W("Ion Blaster", "blaster", 2, 8, 2, 4.0, proj="spark", elem=SHK, flags="chain", pal=("c890ff", "4a2a8a"), sfx="laser_s")
W("Photon Gun", "blaster", 1, 6, 1, 5.0, proj="orb", pal=("fff0a0", "8a7a3a"), flags="auto", sfx="laser_s2")
W("Particle Blaster", "blaster", 3, 5, 2, 8.0, count=2, spread=8, proj="orb", flags="auto", sfx="laser_s2")
W("Neutron Blaster", "blaster", 4, 18, 4, 2.0, proj="orb", flags="explode|big", radius=28, pal=("7aff7a", "2a6a2a"), sfx="laser_m")
W("Bubble Blaster", "blaster", 1, 4, 1, 4.0, proj="bubble", flags="slow|bounce", pal=("9ae8ff", "ff8ad0"))
W("Gravity Gun", "blaster", 3, 10, 3, 2.0, proj="orb", flags="pierce|knock|big", pal=("6a3ab8", "1a0a3a"), sfx="laser_m")
W("Plasma Cannon", "blaster", 4, 24, 5, 1.2, proj="orb", flags="explode|big", radius=34, pal=("7ae0ff", "1a3a6a"), sfx="laser_b")
W("Splitter", "blaster", 3, 8, 2, 3.0, proj="orb", flags="split", pal=("ff8ad0", "6a2a6a"), sfx="laser_s")
W("Nova Blaster", "blaster", 4, 6, 3, 2.0, count=12, spread=360, proj="orb", pal=("ffd84a", "8a5a1a"), sfx="laser_m")
W("Orbiter", "blaster", 4, 7, 3, 2.5, proj="orb", flags="homing|pierce", pal=("c890ff", "3a1a5a"), sfx="laser_s")
W("Quasar", "blaster", 5, 12, 3, 4.0, proj="orb", flags="homing|pierce|big", pal=("f0f0ff", "3a3a8a"), sfx="laser_m")
W("Zapper", "blaster", 0, 3, 1, 4.0, proj="spark", elem=SHK, flags="chain", pal=("ffd84a", "5a5a66"), sfx="zap")
W("Ray Gun", "blaster", 1, 5, 1, 4.5, proj="boltp", pal=("7aff7a", "c03a3a"), sfx="laser_s")
elemental_family("Blaster", "blaster", 2, 6, 2, 5.0, {"proj": "orb", "flags": "auto", "sfx": "laser_s"}, idx=5)
# --- launchers
W("Bazooka", "launcher", 1, 20, 4, 1.0, proj="rocket", flags="explode", radius=30, speed=200, sfx="rocket")
W("Rocket Launcher", "launcher", 2, 24, 5, 1.1, proj="rocket", flags="explode", radius=34, speed=220, sfx="rocket")
W("Grenade Launcher", "launcher", 1, 18, 3, 1.4, proj="grenade", flags="explode|arc|bounce", radius=30, speed=180, sfx="cannon")
W("Mortar", "launcher", 2, 26, 4, 0.9, proj="grenade", flags="explode|arc", radius=40, speed=170, sfx="cannon")
W("Swarm Launcher", "launcher", 3, 8, 4, 1.2, count=5, spread=40, proj="missile", flags="explode|homing", radius=16, speed=190, sfx="rocket")
W("Firework Launcher", "launcher", 2, 10, 3, 1.4, count=3, spread=20, proj="rocket", flags="explode|split", radius=20, speed=200, sfx="rocket")
W("Snowball Launcher", "launcher", 1, 12, 2, 1.6, proj="snowball", flags="explode|big", elem=ICE, radius=24, speed=200, sfx="cannon")
W("Cluster Bomb", "launcher", 3, 14, 5, 0.9, proj="grenade", flags="explode|arc|split", radius=26, speed=170, sfx="cannon")
W("Doom Launcher", "launcher", 5, 40, 8, 0.8, proj="rocket", flags="explode|big|knock", radius=52, speed=210, pal=("e85a4a", "2a1a1a"), sfx="rocket")
W("Hand Mortar", "launcher", 0, 14, 2, 1.2, proj="grenade", flags="explode|arc", radius=24, speed=170, sfx="cannon")
W("Seeker Pod", "launcher", 2, 10, 3, 2.0, count=2, spread=30, proj="missile", flags="explode|homing", radius=16, speed=200, sfx="rocket")
W("Carpet Bomber", "launcher", 4, 12, 6, 1.0, count=6, spread=60, proj="grenade", flags="explode|arc", radius=22, speed=170, sfx="cannon")
W("Pumpkin Cannon", "launcher", 2, 18, 3, 1.3, proj="heavy", flags="explode|knock|big", radius=30, speed=200, pal=("ff8a2a", "3a6a2a"), sfx="cannon")
W("Volcano", "launcher", 4, 16, 5, 1.2, count=3, spread=30, proj="fire", flags="explode|arc", elem=FIRE, radius=28, speed=180, sfx="cannon")
W("Thunderstrike", "launcher", 4, 22, 5, 1.0, proj="spark", flags="explode|chain|big", elem=SHK, radius=34, speed=220, sfx="zap")
W("Plague Mortar", "launcher", 3, 16, 4, 1.1, proj="glob", flags="explode|arc", elem=POI, radius=34, speed=170, sfx="cannon")
elemental_family("Bazooka", "launcher", 2, 20, 4, 1.0, {"proj": "rocket", "flags": "explode", "radius": 30, "speed": 210, "sfx": "rocket"}, idx=6)
# --- bows / crossbows
W("Short Bow", "bow", 0, 8, 0, 2.0, proj="arrow", flags="charge|free", speed=360, sfx="bow")
W("Long Bow", "bow", 1, 14, 1, 1.4, proj="arrow", flags="charge|pierce", speed=420, sfx="bow")
W("Recurve Bow", "bow", 1, 10, 1, 2.0, proj="arrow", flags="charge", speed=400, crit=15, sfx="bow")
W("Triple Bow", "bow", 2, 9, 2, 1.6, count=3, spread=18, proj="arrow", flags="charge", speed=380, sfx="bow")
W("Elven Bow", "bow", 3, 14, 1, 2.2, proj="arrow", flags="charge|homing", speed=420, crit=20, sfx="bow")
W("Hunter's Bow", "bow", 2, 16, 1, 1.6, proj="arrow", flags="charge|pierce", speed=440, crit=25, sfx="bow")
W("Storm Bow", "bow", 4, 12, 2, 2.0, count=5, spread=30, proj="arrow", flags="charge", speed=420, sfx="bow")
W("Celestial Bow", "bow", 5, 22, 2, 2.0, count=3, spread=12, proj="arrow", flags="charge|homing|pierce", speed=480, sfx="bow")
W("Crossbow", "crossbow", 0, 12, 1, 1.3, proj="arrow", speed=440, sfx="bow")
W("Repeater Crossbow", "crossbow", 2, 8, 1, 4.0, proj="arrow", flags="auto", speed=440, sfx="bow")
W("Heavy Crossbow", "crossbow", 2, 22, 2, 0.9, proj="arrow", flags="pierce|knock", speed=480, sfx="bow")
W("Hand Crossbow", "crossbow", 1, 9, 1, 2.0, proj="arrow", speed=420, sfx="bow")
W("Siege Ballista", "crossbow", 4, 36, 4, 0.7, proj="arrow", flags="pierce|knock|big", speed=520, sfx="bow")
W("Triple Crossbow", "crossbow", 3, 10, 2, 1.6, count=3, spread=16, proj="arrow", speed=440, sfx="bow")
elemental_family("Bow", "bow", 1, 10, 1, 1.8, {"proj": "arrow", "flags": "charge", "speed": 400, "sfx": "bow"}, idx=7)
elemental_family("Crossbow", "crossbow", 2, 12, 2, 1.4, {"proj": "arrow", "speed": 440, "sfx": "bow"}, idx=0)
# --- staffs & wands
STAFF_LIST = [
    ("Apprentice Wand", 0, 4, 1, 4.0, {"proj": "orb"}),
    ("Oak Staff", 0, 6, 1, 2.6, {"proj": "orb"}),
    ("Fire Staff", 1, 10, 2, 2.0, {"proj": "fire", "elem": FIRE, "flags": "explode", "radius": 16}),
    ("Ice Staff", 1, 8, 2, 2.4, {"proj": "ice", "elem": ICE}),
    ("Thunder Staff", 2, 9, 3, 2.0, {"proj": "spark", "elem": SHK, "flags": "chain"}),
    ("Poison Staff", 1, 6, 2, 2.6, {"proj": "glob", "elem": POI, "flags": "explode", "radius": 18}),
    ("Meteor Staff", 3, 22, 5, 1.0, {"proj": "fire", "elem": FIRE, "flags": "explode|big|rain", "radius": 34}),
    ("Blizzard Staff", 3, 6, 3, 6.0, {"proj": "ice", "elem": ICE, "count": 3, "spread": 30, "flags": "auto"}),
    ("Arcane Staff", 2, 9, 2, 3.0, {"proj": "orb", "flags": "homing"}),
    ("Druid's Staff", 2, 7, 2, 3.0, {"proj": "leaf", "count": 3, "spread": 24}),
    ("Bone Wand", 1, 6, 1, 3.4, {"proj": "bone", "flags": "pierce"}),
    ("Starlight Wand", 3, 7, 2, 4.0, {"proj": "star", "flags": "homing|bounce"}),
    ("Staff of Storms", 4, 10, 4, 3.0, {"proj": "spark", "elem": SHK, "flags": "chain|big", "count": 2, "spread": 20}),
    ("Phoenix Staff", 4, 14, 4, 2.4, {"proj": "fire", "elem": FIRE, "flags": "pierce|big"}),
    ("Frostbite Scepter", 4, 12, 4, 2.6, {"proj": "ice", "elem": ICE, "flags": "split|big"}),
    ("Plague Scepter", 4, 9, 3, 3.0, {"proj": "glob", "elem": POI, "flags": "split|explode", "radius": 18}),
    ("Void Staff", 5, 16, 4, 2.6, {"proj": "orb", "flags": "pierce|big|homing"}),
    ("Rainbow Wand", 3, 6, 2, 5.0, {"proj": "star", "count": 2, "spread": 16}),
    ("Necro Staff", 3, 8, 3, 3.0, {"proj": "skull", "flags": "homing"}),
    ("Hex Rod", 2, 7, 2, 3.6, {"proj": "skull"}),
    ("Crystal Staff", 2, 8, 2, 3.0, {"proj": "ice", "flags": "split"}),
    ("Sun Scepter", 5, 18, 5, 2.4, {"proj": "fire", "elem": FIRE, "flags": "explode|big|nova", "radius": 30}),
    ("Moon Staff", 4, 10, 3, 3.4, {"proj": "orb", "flags": "bounce|pierce"}),
    ("Wand of Sparks", 0, 3, 1, 6.0, {"proj": "spark", "elem": SHK, "flags": "auto"}),
    ("Ember Wand", 1, 5, 1, 4.0, {"proj": "fire", "elem": FIRE}),
    ("Frost Wand", 1, 5, 1, 4.0, {"proj": "ice", "elem": ICE}),
    ("Venom Wand", 1, 4, 1, 4.4, {"proj": "glob", "elem": POI}),
    ("Lightning Rod", 3, 12, 4, 1.6, {"proj": "spark", "elem": SHK, "flags": "chain|pierce"}),
    ("Inferno Staff", 4, 4, 2, 12.0, {"proj": "flame", "elem": FIRE, "flags": "auto|pierce", "count": 2, "spread": 20, "speed": 170}),
    ("Glacier Staff", 4, 20, 5, 1.2, {"proj": "ice", "elem": ICE, "flags": "big|explode|nova", "radius": 30}),
    ("Swamp Staff", 3, 6, 3, 3.0, {"proj": "glob", "elem": POI, "count": 3, "spread": 30, "flags": "explode", "radius": 14}),
    ("Comet Staff", 4, 16, 4, 1.6, {"proj": "star", "flags": "explode|rain", "radius": 26}),
    ("Elder Staff", 5, 12, 4, 3.0, {"proj": "orb", "flags": "homing|split|big"}),
    ("Wizard's Wand", 2, 6, 1, 5.0, {"proj": "orb", "flags": "auto"}),
    ("Spellbook", 2, 7, 2, 3.0, {"proj": "orb", "count": 3, "spread": 30, "art": "book"}),
    ("Grimoire", 4, 9, 3, 3.0, {"proj": "skull", "count": 3, "spread": 30, "flags": "homing", "art": "book"}),
    ("Tome of Fire", 3, 8, 3, 3.0, {"proj": "fire", "elem": FIRE, "count": 3, "spread": 36, "art": "book"}),
    ("Tome of Frost", 3, 7, 3, 3.0, {"proj": "ice", "elem": ICE, "count": 4, "spread": 40, "art": "book"}),
    ("Tome of Thunder", 3, 8, 3, 3.0, {"proj": "spark", "elem": SHK, "count": 3, "spread": 30, "flags": "chain", "art": "book"}),
    ("Tome of Plague", 3, 6, 3, 3.0, {"proj": "glob", "elem": POI, "count": 4, "spread": 40, "art": "book"}),
]
for nm, rar, dmg, cost, rate, kw in STAFF_LIST:
    kw = dict(kw); art = kw.pop("art", None)
    cls = "special_gun" if art else "staff"
    W(nm, cls, rar, dmg, cost, rate, sfx="magic" if rar < 3 else "magic2", art=art, **kw)
# --- swords
SWORDS = [
    ("Rusty Sword", 0, 8, 2.6, {}), ("Short Sword", 0, 9, 2.8, {}), ("Broadsword", 1, 14, 2.0, {}), ("Longsword", 1, 12, 2.4, {}),
    ("Katana", 2, 12, 3.4, {"crit": 20}), ("Rapier", 1, 8, 4.0, {"crit": 25}), ("Claymore", 2, 20, 1.6, {"flags": "knock"}),
    ("Sabre", 1, 10, 3.0, {}), ("Cutlass", 1, 11, 2.8, {}), ("Knight's Blade", 2, 14, 2.6, {}),
    ("Energy Sword", 3, 14, 3.0, {"flags": "wave", "cost": 2, "pal": ("7ae0ff",)}), ("Moonblade", 4, 16, 3.0, {"flags": "wave", "cost": 2, "pal": ("e0e8ff",)}),
    ("Sunblade", 4, 18, 2.8, {"flags": "wave", "cost": 2, "elem": FIRE}), ("Excalibur", 5, 26, 3.0, {"flags": "wave|reflect", "cost": 2, "pal": ("fff0c0",)}),
    ("Blood Blade", 3, 16, 3.0, {"pal": ("ff6a6a",)}), ("Zweihander", 3, 26, 1.4, {"flags": "knock"}), ("Scimitar", 2, 13, 3.0, {}),
    ("Laser Sword", 3, 15, 3.4, {"pal": ("ff6a7a",), "flags": "reflect"}), ("Wooden Sword", 0, 6, 3.0, {"pal": ("c89a5a",)}),
    ("Bone Sword", 1, 10, 2.8, {"pal": ("f0e8d8",)}), ("Crystal Sword", 3, 15, 3.0, {"pal": ("b0e8ff",), "flags": "wave", "cost": 1}),
    ("Cursed Blade", 4, 22, 3.0, {"pal": ("8a4ab8",), "flags": "wave", "cost": 2}), ("Dragon Slayer", 5, 36, 1.6, {"flags": "knock|wave", "cost": 3}),
    ("Glass Sword", 2, 18, 3.2, {"pal": ("e8f8ff",), "crit": 30}), ("Gladius", 1, 11, 3.2, {}),
]
for nm, rar, dmg, rate, kw in SWORDS:
    kw = dict(kw); cost = kw.pop("cost", 0); fl = "melee" + ("|" + kw.pop("flags") if "flags" in kw else "")
    if "pal" in kw: kw["pal"] = (kw["pal"][0], kw["pal"][0])
    W(nm, "sword", rar, dmg, cost, rate, proj="wave" if "wave" in fl else "none", flags=fl, radius=26, sfx="swing", **kw)
elemental_family("Blade", "sword", 2, 13, 0, 2.8, {"proj": "none", "flags": "melee", "radius": 26, "sfx": "swing"}, idx=1)
SPEARS = [("Spear", 0, 10, 2.4), ("Pike", 1, 14, 2.0), ("Halberd", 2, 18, 1.6), ("Trident Spear", 2, 12, 2.8), ("Lance", 3, 22, 1.8),
          ("Glaive", 3, 18, 2.2), ("Dragon Lance", 4, 28, 1.8), ("Partisan", 1, 12, 2.2), ("Javelin", 1, 11, 2.6), ("Lightning Spear", 4, 20, 2.2)]
for nm, rar, dmg, rate in SPEARS:
    W(nm, "spear", rar, dmg, 0, rate, proj="none", flags="melee|pierce", radius=34, elem=SHK if "Lightning" in nm else 0, sfx="stab")
AXES = [("Hatchet", "axe", 0, 12, 2.0), ("Battle Axe", "axe", 1, 18, 1.5), ("Great Axe", "axe", 2, 26, 1.1), ("Executioner's Axe", "axe", 3, 34, 1.0),
        ("Viking Axe", "axe", 2, 20, 1.4), ("Twin Axe", "axe", 3, 16, 2.2), ("Warhammer", "hammer", 1, 20, 1.2), ("Sledgehammer", "hammer", 1, 22, 1.0),
        ("Thunder Hammer", "hammer", 4, 30, 1.1), ("Earthshaker", "hammer", 4, 36, 0.9), ("Mace", "hammer", 0, 14, 1.8), ("Morning Star", "hammer", 2, 18, 1.6),
        ("Frost Hammer", "hammer", 3, 24, 1.2), ("Molten Hammer", "hammer", 3, 26, 1.1), ("Doom Hammer", "hammer", 5, 48, 0.9), ("Woodcutter", "axe", 0, 13, 1.8),
        ("Ice Pick Axe", "axe", 2, 16, 1.8), ("Bone Club", "hammer", 0, 12, 2.0)]
for nm, cls, rar, dmg, rate in AXES:
    el = SHK if "Thunder" in nm else ICE if ("Frost" in nm or "Ice" in nm) else FIRE if "Molten" in nm else 0
    fl = "melee|knock" + ("|nova" if cls == "hammer" and rar >= 3 else "")
    W(nm, cls, rar, dmg, 0, rate, proj="none", flags=fl, radius=30, elem=el, sfx="swing_heavy")
DAGGERS = [("Dagger", 0, 7, 4.0), ("Stiletto", 1, 8, 4.6), ("Kris", 2, 10, 4.4), ("Assassin's Blade", 3, 14, 4.6), ("Shadow Dagger", 4, 16, 5.0),
           ("Poison Shiv", 1, 7, 4.4), ("Twin Daggers", 2, 8, 6.0), ("Butterfly Knife", 1, 8, 5.0)]
for nm, rar, dmg, rate in DAGGERS:
    W(nm, "dagger", rar, dmg, 0, rate, proj="none", flags="melee", radius=20, crit=30, elem=POI if "Poison" in nm else 0, sfx="stab")
FISTS = [("Brass Knuckles", 0, 8, 4.0), ("Gauntlets", 1, 11, 3.6), ("Power Fist", 3, 22, 2.0), ("Iron Fist", 2, 14, 3.0), ("Boxing Gloves", 1, 9, 4.0), ("Titan Gauntlet", 4, 28, 2.2)]
for nm, rar, dmg, rate in FISTS:
    W(nm, "fist", rar, dmg, 0, rate, proj="none", flags="melee|knock", radius=18, sfx="bonk")
THROWS = [("Shuriken", 0, 6, 4.0, "shuriken", "pierce"), ("Kunai", 1, 8, 4.0, "kunai", "pierce"), ("Boomerang", 1, 9, 2.0, "boomerang", "return|pierce"),
          ("Chakram", 3, 14, 2.4, "saw", "return|pierce|bounce"), ("Throwing Axe", 1, 12, 2.0, "axe", "knock"), ("Saw Blade", 2, 10, 2.4, "saw", "bounce|pierce"),
          ("Ninja Stars", 2, 6, 3.0, "shuriken", "pierce"), ("Card Deck", 2, 5, 5.0, "card", ""), ("Bone Toss", 0, 7, 3.0, "bone", ""),
          ("Snowballs", 0, 4, 4.0, "snowball", "slow"), ("Lucky Dice", 3, 12, 3.0, "dice", "bounce"), ("Carrot Darts", 1, 6, 4.0, "carrot", ""),
          ("Donut Discs", 2, 8, 3.0, "donut", "bounce"), ("Fish Toss", 1, 9, 2.6, "fish", "knock"), ("Feather Darts", 2, 6, 5.0, "feather", "homing")]
for nm, rar, dmg, rate, pj, fl in THROWS:
    cnt = 3 if nm in ("Ninja Stars", "Card Deck") else 1
    W(nm, "throw", rar, dmg, 0, rate, count=cnt, spread=18 if cnt > 1 else 2, proj=pj, flags=(fl + "|free").strip("|"), speed=280, sfx="swing2")
# --- specials (fun stuff)
SPECIAL_MELEE = [("Frying Pan", "pan", 1, 12, 2.4, "melee|reflect|knock"), ("Baguette", "baguette", 0, 9, 3.0, "melee"), ("Wet Fish", "fish", 1, 10, 3.0, "melee|knock"),
                 ("Umbrella", "umbrella", 1, 8, 3.0, "melee|reflect"), ("Air Guitar", "guitar", 2, 14, 2.4, "melee|knock|nova"), ("Giant Carrot", "carrot", 0, 10, 2.6, "melee"),
                 ("Broom", "broom", 0, 8, 3.2, "melee|knock"), ("Lollipop", "lollipop", 1, 10, 3.0, "melee"), ("Plunger", "plunger", 0, 9, 3.0, "melee|knock"),
                 ("Trident", "trident", 3, 18, 2.4, "melee|pierce"), ("Reaper's Scythe", "scythe", 4, 26, 1.8, "melee|wave"), ("Pickaxe", "pickaxe", 0, 12, 2.0, "melee|drill"),
                 ("Wrench", "wrench", 0, 10, 2.8, "melee"), ("Torch Club", "torch", 1, 10, 2.6, "melee"), ("Candy Cane", "candy", 2, 12, 3.0, "melee"),
                 ("Thorny Rose", "rose", 2, 11, 3.2, "melee"), ("Giant Bone", "bone", 1, 12, 2.4, "melee|knock"), ("Chopsticks", "chopsticks", 2, 8, 6.0, "melee")]
for nm, art, rar, dmg, rate, fl in SPECIAL_MELEE:
    el = FIRE if art == "torch" else POI if art == "rose" else 0
    W(nm, "special_melee", rar, dmg, 0, rate, proj="wave" if "wave" in fl else "none", flags=fl, radius=26, art=art, elem=el, sfx="swing")
SPECIAL_GUN = [("Bubble Wand", "bubblewand", 1, 4, 1, 5.0, "bubble", "slow|bounce|auto"), ("Lantern of Souls", "lantern", 3, 8, 2, 3.0, "skull", "homing"),
               ("Party Horn", "horn", 1, 3, 1, 6.0, "note", "auto"), ("Drum of War", "drum", 3, 10, 2, 2.0, "note", "knock|nova"),
               ("Dice Cannon", "dice", 2, 12, 2, 2.0, "dice", "bounce"), ("Magic Cane", "cane", 2, 7, 2, 4.0, "star", "homing")]
for nm, art, rar, dmg, cost, rate, pj, fl in SPECIAL_GUN:
    W(nm, "special_gun", rar, dmg, cost, rate, proj=pj, flags=fl, art=art, sfx="magic")

# extra named variants to round out the arsenal (unique legendary/mythic picks)
LEGENDS = [
    ("Dragon's Breath", "shotgun", 5, 4, 2, 8.0, dict(count=4, spread=36, proj="flame", flags="auto|pierce", elem=FIRE, speed=170)),
    ("Ice Queen's Kiss", "sniper", 5, 50, 6, 0.9, dict(spread=0, speed=700, proj="ice", flags="pierce|split", elem=ICE)),
    ("Hydra Launcher", "launcher", 5, 12, 6, 1.4, dict(count=7, spread=60, proj="missile", flags="explode|homing", radius=18, speed=200)),
    ("Thunderclap", "shotgun", 5, 6, 3, 1.6, dict(count=8, spread=40, proj="spark", flags="chain", elem=SHK)),
    ("Plague Bringer", "smg", 5, 5, 1, 14.0, dict(spread=12, proj="glob", flags="auto|split", elem=POI)),
    ("Starfall", "staff", 5, 14, 4, 2.0, dict(proj="star", flags="rain|explode|homing", radius=24)),
    ("Black Hole Gun", "blaster", 5, 30, 8, 0.8, dict(proj="orb", flags="big|pierce|explode|knock", radius=60, pal=("1a1a24", "6a3ab8"))),
    ("Infinity Pistol", "pistol", 5, 10, 0, 5.0, dict(proj="orb", flags="free|homing|pierce", pal=("f0f0ff", "6a3ab8"))),
    ("Godslayer", "sniper", 5, 120, 12, 0.5, dict(spread=0, speed=1000, proj="boltp", flags="pierce|charge|knock", pal=("fff0c0", "c8a020"))),
    ("Chaos Engine", "mg", 5, 6, 1, 22.0, dict(spread=20, flags="auto|spin|bounce", proj="orb", pal=("ff5ad0", "1a1a24"))),
    ("Worldsplitter", "axe", 5, 60, 0, 1.0, dict(proj="wave", flags="melee|wave|knock|nova", radius=34)),
    ("Soul Reaver", "sword", 5, 30, 1, 3.0, dict(proj="wave", flags="melee|wave|reflect|homing", radius=28, pal=("c890ff", "c890ff"))),
    ("Sunflare", "laser", 5, 14, 3, 10.0, dict(proj="beam", flags="beam|auto|big", elem=FIRE, pal=("ffd84a", "8a2a1a"))),
    ("Gungnir", "spear", 5, 40, 0, 2.0, dict(proj="wave", flags="melee|pierce|wave", radius=36, elem=SHK)),
    ("Meteor Hammer", "hammer", 5, 44, 0, 1.0, dict(proj="none", flags="melee|knock|nova|rain", radius=32, elem=FIRE)),
    ("Frost Fang", "dagger", 5, 22, 0, 6.0, dict(proj="none", flags="melee", radius=22, elem=ICE, crit=40)),
    ("Venom Fang", "dagger", 4, 16, 0, 6.0, dict(proj="none", flags="melee", radius=22, elem=POI, crit=35)),
    ("Golden Bow", "bow", 5, 20, 1, 2.4, dict(count=3, spread=10, proj="arrow", flags="charge|pierce", speed=480, pal=("f0c040", "8a6a1a"))),
    ("Rainbow Gun", "blaster", 4, 6, 2, 8.0, dict(count=3, spread=20, proj="star", flags="auto|bounce", pal=("ff8ad0", "7ae0ff"))),
    ("The Pacifier", "pistol", 3, 1, 0, 3.0, dict(proj="bubble", flags="free|slow|knock", pal=("ff8ad0", "f0f0ff"))),
]
for nm, cls, rar, dmg, cost, rate, kw in LEGENDS:
    kw = dict(kw); kw.setdefault("sfx", None)
    W(nm, cls, rar, dmg, cost, rate, **kw)

# pad with rarity-tier remixes of the core classes so every class has a deep pool
TIER_WORDS = ["Veteran", "Elite", "Royal", "Ancient", "Mythic"]
CORE = [("Pistol", "pistol", 5, 1, 4.0, {}), ("SMG", "smg", 3, 1, 10.0, {"flags": "auto", "spread": 12}), ("Rifle", "rifle", 6, 1, 7.0, {"flags": "auto", "spread": 5}),
        ("Shotgun", "shotgun", 4, 2, 1.6, {"count": 6, "spread": 30, "proj": "pellet"}), ("Sniper", "sniper", 24, 2, 1.0, {"spread": 0, "speed": 560, "proj": "heavy", "flags": "pierce"}),
        ("Blaster", "blaster", 7, 2, 4.5, {"proj": "orb"}), ("Launcher", "launcher", 20, 4, 1.0, {"proj": "rocket", "flags": "explode", "radius": 30, "speed": 210}),
        ("Staff", "staff", 8, 2, 2.8, {"proj": "orb"}), ("Sword", "sword", 12, 0, 2.8, {"proj": "none", "flags": "melee", "radius": 26}),
        ("Bow", "bow", 12, 1, 1.8, {"proj": "arrow", "flags": "charge", "speed": 420}), ("Gatling", "mg", 4, 1, 16.0, {"flags": "auto|spin", "spread": 12}),
        ("Laser", "laser", 4, 1, 10.0, {"proj": "beam", "flags": "beam|auto"}), ("Hammer", "hammer", 22, 0, 1.2, {"proj": "none", "flags": "melee|knock", "radius": 30}),
        ("Spear", "spear", 14, 0, 2.2, {"proj": "none", "flags": "melee|pierce", "radius": 34}), ("Crossbow", "crossbow", 14, 1, 1.4, {"proj": "arrow", "speed": 440})]
for ti, tw in enumerate(TIER_WORDS):
    for nm, cls, dmg, cost, rate, kw in CORE:
        mult = 1.25 + ti * 0.3
        kw = dict(kw)
        W(f"{tw} {nm}", cls, min(5, 1 + ti), int(round(dmg * mult)), cost + (1 if ti >= 3 and cost else 0), rate * (1 + ti * 0.05), **kw)

# map sfx default
DEF_SFX = {"pistol": "shot_light", "smg": "shot_smg", "rifle": "shot_mid", "shotgun": "shotgun", "sniper": "shot_heavy", "mg": "shot_smg",
           "laser": "beam", "blaster": "laser_s", "launcher": "rocket", "bow": "bow", "crossbow": "bow", "staff": "magic", "sword": "swing",
           "spear": "stab", "axe": "swing_heavy", "hammer": "swing_heavy", "dagger": "stab", "fist": "bonk", "throw": "swing2",
           "special_gun": "magic", "special_melee": "swing"}
SFX_IDS = ["shot_light", "shot_light2", "shot_mid", "shot_mid2", "shot_heavy", "shot_smg", "shotgun", "shotgun2", "laser_s", "laser_s2",
           "laser_m", "laser_b", "beam", "magic", "magic2", "zap", "rocket", "cannon", "swing", "swing2", "swing_heavy", "stab", "bonk", "bow"]

import sys as _sys
_sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wa_designs import render_weapon as _smith, render_anim as _anim, render_arrow as _arrow

wsprites = []
_seen = {}
for i, w in enumerate(WEAPONS):
    r = rng_for("wpn" + w["name"])
    cls = w["cls"]
    _res = _smith(w)
    if _res is not None:
        im, grip, muz = _res
        _key = im.tobytes() + bytes(im.size)
        if _key in _seen: print("WARNING: identical weapon art:", w["name"], "==", _seen[_key])
        _seen[_key] = w["name"]
    elif w.get("art") and cls in ("special_gun", "special_melee", "laser"):
        im, grip, muz = draw_special(w, r)
    elif cls in ("pistol", "smg", "rifle", "shotgun", "sniper", "mg", "blaster", "laser", "launcher", "special_gun"):
        print("WARNING: no smithed design for", w["name"]); im, grip, muz = draw_gun(w, r)
    elif cls == "staff":
        im, grip, muz = draw_staff(w, r)
    elif cls in ("sword", "spear", "axe", "hammer", "dagger", "fist", "special_melee"):
        im, grip, muz = draw_blade(w, r)
    elif cls in ("bow", "crossbow"):
        im, grip, muz = draw_bow(w, r)
    else:
        w2 = dict(w); w2["proj"] = w["proj"]
        im, grip, muz = draw_throw(w2, r)
    w["grip"] = grip; w["muz"] = muz
    w["spr"] = add(f"W_{i}", im, grip[0], grip[1])
    w["anim"], w["afr"], w["pspr"] = 0, -1, -1
    if _res is not None:
        _fr = _anim(w)
        for _k, (_fim, _fg, _fm) in enumerate(_fr):
            _idx = add(f"W_{i}_f{_k}", _fim, _fg[0], _fg[1])
            if _k == 0: w["afr"] = _idx
            if (_fg[0] - _fm[0], _fg[1] - _fm[1]) != (grip[0] - muz[0], grip[1] - muz[1]): print("WARNING: frame muzzle mismatch", w["name"])
        w["anim"] = len(_fr)
        _ar = _arrow(w)
        if _ar: w["pspr"] = add(f"W_{i}_arrow", _ar[0], _ar[1][0], _ar[1][1])

# ---------------------------------------------------------------- pack atlas
order = sorted(range(len(sprites)), key=lambda i: (-sprites[i][1].height, -sprites[i][1].width))
AW = 1024
x = y = 0; rowh = 0
rects = [None] * len(sprites)
for i in order:
    im = sprites[i][1]
    w, h = im.width + 2, im.height + 2
    if x + w > AW:
        x = 0; y += rowh; rowh = 0
    rects[i] = (x + 1, y + 1, im.width, im.height)
    x += w; rowh = max(rowh, h)
AH = 1
while AH < y + rowh: AH *= 2
atlas = new(AW, AH)
for i, (nm, im, px, py) in enumerate(sprites):
    atlas.paste(im, (rects[i][0], rects[i][1]))
os.makedirs(os.path.dirname(OUT_PNG), exist_ok=True)
os.makedirs(os.path.dirname(OUT_H), exist_ok=True)
atlas.save(OUT_PNG)

with open(OUT_H, "w") as f:
    f.write("// generated by tools/gen_assets.py\n#pragma once\n")
    f.write(f"#define ATLAS_W {AW}\n#define ATLAS_H {AH}\n#define SPR_COUNT {len(sprites)}\n")
    f.write("typedef struct { short x, y, w, h, px, py; } SprRect;\n")
    f.write("static const SprRect SPR[SPR_COUNT] = {\n")
    for i, (nm, im, px, py) in enumerate(sprites):
        r = rects[i]
        f.write(f"  {{{r[0]},{r[1]},{r[2]},{r[3]},{px},{py}}},\n")
    f.write("};\n")
    for k, (base, n) in groups.items():
        f.write(f"#define G_{k} {base}\n#define G_{k}_N {n}\n")
    f.write(f"#define NBIOME {NB - 1}\n#define HALL_BIOME {NB - 1}\n")
    f.write("enum { " + ", ".join(f"PJS_{k.upper()}" for k in PROJ_KEYS) + ", PJS_COUNT };\n")
    f.write("static const char *const HERO_SPR_NAMES[] = {" + ",".join(f'"{n}"' for n in HERO_NAMES) + "};\n")
    f.write(f"#define NHERO_SPR {len(HERO_NAMES)}\n")
    f.write("static const int G_BOSS[] = {" + ",".join(f"G_BOSS_{k}" for k in BOSS_KEYS) + "};\n")
    en_keys = [k for k in E.keys()]
    f.write("enum { " + ", ".join(f"ES_{k.upper()}" for k in en_keys) + ", ES_COUNT };\n")
    f.write("static const int G_ENEMY[] = {" + ",".join(f"G_EN_{k}" for k in en_keys) + "};\n")

def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'
with open(OUT_W, "w") as f:
    f.write("// generated by tools/gen_assets.py\n#pragma once\n")
    f.write("enum { " + ", ".join(f"WC_{c.upper()}" for c in WC) + ", WC_COUNT };\n")
    f.write("enum { " + ", ".join(f"PJ_{p.upper()}" for p in PROJ_IDS) + ", PJ_COUNT };\n")
    for k, v in FLAGS.items():
        f.write(f"#define WF_{k.upper()} {v}u\n")
    f.write("enum { " + ", ".join(f"SW_{s.upper()}" for s in SFX_IDS) + ", SW_COUNT };\n")
    f.write("static const char *const SW_NAMES[SW_COUNT] = {" + ",".join(f'"{s}"' for s in SFX_IDS) + "};\n")
    f.write("typedef struct { const char *name; unsigned char cls, rar, elem, count, burst, crit, proj, sfx; short dmg, cost, spr, gx, gy, mx, my; float rate, spread, speed, radius; unsigned flags; unsigned char anim; short afr, pspr; } WeaponDef;\n")
    f.write(f"#define NWEAPON {len(WEAPONS)}\n")
    f.write("static const WeaponDef WDEF[NWEAPON] = {\n")
    for w in WEAPONS:
        fl = 0
        for t in (w["flags"] or "").split("|"):
            if t: fl |= FLAGS[t]
        pj = w["proj"] if w["proj"] in PROJ_IDS else "bullet"
        sfx = w["sfx"] or DEF_SFX[w["cls"]]
        f.write(f"  {{{cstr(w['name'])}, WC_{w['cls'].upper()}, {w['rar']}, {w['elem']}, {w['count']}, {w['burst']}, {w['crit']}, PJ_{pj.upper()}, SW_{sfx.upper()}, "
                f"{w['dmg']}, {w['cost']}, {w['spr']}, {w['grip'][0]}, {w['grip'][1]}, {w['muz'][0]}, {w['muz'][1]}, {w['rate']:.3f}f, {w['spread']:.2f}f, {w['speed']:.1f}f, {w['radius']:.1f}f, {fl}u, {w['anim']}, {w['afr']}, {w['pspr']}}},\n")
    f.write("};\n")

# window/exe icon from the Vanguard sprite
_hb = groups["HERO_VANGUARD"][0]
_ic = sprites[_hb][1]
_sq = new(16, 16); _sq.paste(_ic, (0, 0), _ic)
_big = _sq.resize((256, 256), Image.NEAREST)
_big.save(os.path.join(ROOT, "res", "knightshade.ico"), sizes=[(16, 16), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
_big.resize((48, 48), Image.NEAREST).save(os.path.join(ROOT, "res", "icon48.png"))
with open(os.path.join(ROOT, "res", "app.rc"), "w") as _f:
    _f.write('1 ICON "knightshade.ico"\n')

print(f"atlas {AW}x{AH}, {len(sprites)} sprites, {len(WEAPONS)} weapons")
if PREVIEW:
    atlas.resize((AW * 2, AH * 2), Image.NEAREST).save(PREVIEW)
