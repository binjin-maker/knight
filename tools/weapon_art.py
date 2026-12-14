# Weapon smithing: every weapon gets its own pixel-art model built from shaded parts.
import math, hashlib
from PIL import Image, ImageDraw


def hx(s, a=255):
    s = s.lstrip("#")
    return (int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16), a)


def cl(v):
    return max(0, min(255, int(round(v))))


def mix(a, b, t):
    return (cl(a[0] + (b[0] - a[0]) * t), cl(a[1] + (b[1] - a[1]) * t), cl(a[2] + (b[2] - a[2]) * t), a[3])


def lift(c, d):
    return (cl(c[0] + d), cl(c[1] + d), cl(c[2] + d), c[3])


def shade(c, f):
    return (cl(c[0] * f), cl(c[1] * f), cl(c[2] * f), c[3])


def alpha(c, a):
    return (c[0], c[1], c[2], a)


OUT = hx("1b1424")
WARM = (255, 248, 226, 255)
COOL = (36, 24, 62, 255)


def ramp(base, hi=0.58, lt=0.26, dk=0.44):
    b = hx(base) if isinstance(base, str) else base
    return (mix(b, WARM, hi), mix(b, WARM, lt), b, mix(b, COOL, dk))


def R(*c):
    return tuple(hx(x) for x in c)


MAT = {
    "steel": R("f2f6fa", "bcc6d2", "8c98a8", "566070"),
    "worn": R("e0e2e0", "aeb0ac", "82847e", "52524e"),
    "gunmetal": R("b0b8c8", "727a8e", "50566a", "33364a"),
    "black": R("8a8c9c", "555766", "3a3b46", "24242e"),
    "polymer": R("7a7e8a", "4e525e", "373a44", "24262e"),
    "carbon": R("6a6e7a", "44474f", "30323a", "1e2026"),
    "silver": R("ffffff", "e2e6ee", "b8c0cc", "7c8696"),
    "chrome": R("ffffff", "dfe8f2", "a8b6c8", "5e6c82"),
    "gold": R("fff6c0", "ffd94a", "e0a526", "9a5e14"),
    "palegold": R("fffbe0", "f6e09a", "d8b45a", "9a7430"),
    "brass": R("fbe9b0", "dcb768", "b48c3e", "765822"),
    "copper": R("ffd2b0", "e58e56", "b9623a", "7a3822"),
    "bronze": R("f0c890", "c88e4c", "9a6632", "603c1e"),
    "rust": R("e8a070", "b46a3e", "86492c", "54301e"),
    "iron": R("b4b0aa", "86827c", "625e5a", "403c3c"),
    "wood": R("e8a868", "c07c3e", "8e542a", "5a3218"),
    "darkwood": R("b07a48", "7e4e2a", "5c361c", "3a2010"),
    "redwood": R("e08a68", "b0503c", "843228", "521c18"),
    "birch": R("fff0c8", "e2c894", "bea06c", "8a7046"),
    "oak": R("d8b078", "b08850", "866236", "5a3e20"),
    "bone": R("fffcf2", "eee4cc", "cdbd9c", "968866"),
    "ivory": R("ffffff", "f4eedc", "dcd0b2", "a89a7a"),
    "pearl": R("ffffff", "f2f0f8", "d6d4e4", "a4a0bc"),
    "leather": R("d29a64", "a46c3c", "7a4a26", "4c2c16"),
    "olive": R("c2c88a", "959c58", "6c7238", "464a22"),
    "od": R("a8ae7a", "7e8450", "5c6236", "3c4022"),
    "khaki": R("efdcae", "cfb47e", "a88c58", "76603a"),
    "tan": R("f0dcb0", "d2b684", "ac905e", "7a623e"),
    "sand": R("fff0c4", "e8cc8c", "c8a660", "8e7038"),
    "white": R("ffffff", "f2f4f8", "d2d8e2", "98a2b4"),
    "navy": R("8aa0e0", "5266ae", "394986", "232c58"),
    "royal": R("9aa8ff", "5a68e0", "3c44b0", "242870"),
    "blue": R("9ad0ff", "4a9af0", "2a6ad0", "1a3e88"),
    "sky": R("d0f0ff", "8ad0ff", "4a9ae8", "2a5aa8"),
    "teal": R("9af0e4", "44c4b4", "268c82", "145452"),
    "jade": R("b0f4c0", "62cc84", "3a9a5a", "206a3a"),
    "green": R("c0ff98", "74d84e", "40a83a", "22702a"),
    "lime": R("eaffa0", "b4ec4a", "7ec02a", "4a7a18"),
    "red": R("ffa898", "ec5444", "bc2e2e", "7a1a22"),
    "crimson": R("f07888", "c03048", "8c1c34", "561020"),
    "maroon": R("c06070", "8a3040", "64202e", "3e121e"),
    "orange": R("ffd890", "ffa03a", "e0701e", "9a4210"),
    "yellow": R("fffac0", "ffe050", "e8b21e", "a8720e"),
    "pink": R("ffd8ec", "ff96cc", "e264a8", "a83878"),
    "magenta": R("ffb8f0", "e85ad0", "b03aa8", "6e1e72"),
    "purple": R("dcb8ff", "a676ea", "7448b4", "48287a"),
    "violet": R("c8a0ff", "8a5ae0", "6036b4", "3a1e76"),
    "plum": R("a8789c", "744868", "543050", "361c36"),
    "obsidian": R("7a6a94", "4a3e5e", "2e263c", "1a1424"),
    "stone": R("d8d0c0", "aaa292", "807868", "524c44"),
    "slate": R("a2aab8", "707888", "50586a", "333848"),
    "moss": R("a8c080", "78944e", "566e36", "364620"),
    "char": R("8a6a64", "5c4444", "3e2e30", "261c20"),
    "frost": R("ffffff", "d4e8f6", "a2c2dc", "6a8aac"),
    "tox": R("b8c890", "7c8e54", "56663a", "343e22"),
    "storm": R("9aa6d8", "5e6aa4", "3e467a", "262a50"),
    "ghost": R("ffffff", "d8fffa", "9ef0e8", "58b8c0"),
    "crystal": R("ffffff", "d4f6ff", "8ad8f4", "4a96c8"),
    "ice": R("ffffff", "e0f8ff", "a8e4f8", "62acd8"),
    "toyorange": R("ffd49a", "ffa448", "f07a1e", "aa4a10"),
    "toyblue": R("b8e4ff", "5ab4ff", "2a84e8", "1a50a0"),
    "toyyellow": R("fffcc0", "ffec58", "f4c21e", "b48010"),
    "toygreen": R("d4ffb0", "86e85a", "4cbc3a", "2c7c26"),
    "rubber": R("6a6a72", "44444c", "30303a", "1e1e26"),
    "pumpkin": R("ffd08a", "ff9a3a", "e06a1a", "9a4010"),
    "choco": R("b07a58", "7e4e34", "5a3424", "3a2018"),
    "candy": R("ffe0e8", "ff9ab4", "ec5a80", "a8304e"),
    "glass": R("ffffff", "e8f6ff", "c0e0f0", "88b0c8"),
}

GLOW = {
    "fire": R("fffbe0", "ffdf5a", "ff8a24", "c8401a"),
    "ice": R("ffffff", "dcf8ff", "84dcff", "3a98e0"),
    "poison": R("f6ffd0", "c0f878", "6ad84a", "2e9a2a"),
    "shock": R("ffffff", "f0dcff", "c890ff", "8a4ae0"),
    "cyan": R("ffffff", "c8fcff", "5ae6ff", "1a96d8"),
    "red": R("fff2f0", "ffb4a4", "ff4a3a", "b01a2a"),
    "green": R("f8fff0", "b8ffb0", "4af06a", "1aa03a"),
    "gold": R("ffffff", "fff6b0", "ffd84a", "d89a1a"),
    "magenta": R("ffffff", "ffd0f4", "ff5ad4", "b02aa0"),
    "violet": R("ffffff", "e4d0ff", "a070ff", "5a2ad0"),
    "void": R("f0e4ff", "b494ff", "6a3ad8", "2a1a5a"),
    "white": R("ffffff", "ffffff", "e8f0ff", "a8b8e0"),
    "orange": R("fff8e0", "ffd08a", "ff8a3a", "c8501a"),
    "pink": R("ffffff", "ffe0f0", "ff8ac8", "d04a90"),
    "teal": R("ffffff", "c8fff2", "4ae8c8", "1a9a8a"),
    "blue": R("ffffff", "c8dcff", "5a8aff", "2a4ad0"),
}
EL_GLOW = {1: "fire", 2: "ice", 3: "poison", 4: "shock"}


def getramp(m):
    if isinstance(m, tuple):
        if len(m) == 4 and isinstance(m[0], int): return (m, m, m, m)
        return m
    if m.startswith("g:"):
        return GLOW[m[2:]]
    if m in MAT: return MAT[m]
    return ramp(m)


def col(c):
    if not isinstance(c, str): return c
    if ":" in c:
        n, i = c.split(":")
        return (GLOW[n] if n in GLOW and n not in MAT else MAT[n])[int(i)]
    if c in MAT: return MAT[c][2]
    return hx(c)


def H(*a):
    return int(hashlib.md5(repr(a).encode()).hexdigest()[:8], 16)


class Smith:
    def __init__(s, seed="w"):
        s.parts = []
        s.dets = []
        s.after = []
        s.seed = seed
        s.grip = (0, 0)
        s.muz = (0, 0)

    def add(s, pts, mat, style="bevel", glint=None, grain=False, a=255):
        pts = set(pts)
        if pts:
            s.parts.append((pts, getramp(mat), style, glint, grain, a))
        return pts

    def rect(s, x0, y0, x1, y1, mat, style="bevel", **k):
        if x1 < x0: x0, x1 = x1, x0
        if y1 < y0: y0, y1 = y1, y0
        return s.add([(x, y) for y in range(y0, y1 + 1) for x in range(x0, x1 + 1)], mat, style, **k)

    def _raster(s, fn, xs, ys):
        ox, oy = int(math.floor(min(xs))) - 2, int(math.floor(min(ys))) - 2
        w, h = int(math.ceil(max(xs))) - ox + 3, int(math.ceil(max(ys))) - oy + 3
        im = Image.new("L", (w, h), 0)
        fn(ImageDraw.Draw(im), ox, oy)
        p = im.load()
        return [(x + ox, y + oy) for y in range(h) for x in range(w) if p[x, y]]

    def poly(s, pts, mat, style="bevel", **k):
        xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
        res = s._raster(lambda d, ox, oy: d.polygon([(x - ox, y - oy) for x, y in pts], fill=255, outline=255), xs, ys)
        return s.add(res, mat, style, **k)

    def ell(s, x0, y0, x1, y1, mat, style="round", **k):
        res = s._raster(lambda d, ox, oy: d.ellipse([x0 - ox, y0 - oy, x1 - ox, y1 - oy], fill=255, outline=255), [x0, x1], [y0, y1])
        return s.add(res, mat, style, **k)

    def circ(s, cx, cy, r, mat, style="round", **k):
        return s.ell(cx - r, cy - r, cx + r, cy + r, mat, style, **k)

    def line(s, pts, mat, w=1, style="bevel", **k):
        if w <= 1:
            res = []
            for i in range(len(pts) - 1):
                res += bres(pts[i], pts[i + 1])
            return s.add(res, mat, style, **k)
        xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
        res = s._raster(lambda d, ox, oy: d.line([(x - ox, y - oy) for x, y in pts], fill=255, width=w), xs, ys)
        return s.add(res, mat, style, **k)

    def px(s, x, y, c):
        s.dets.append((x, y, col(c)))

    def pxs(s, pts, c):
        for x, y in pts: s.px(x, y, c)

    def hl(s, x0, x1, y, c):
        for x in range(min(x0, x1), max(x0, x1) + 1): s.px(x, y, c)

    def vl(s, x, y0, y1, c):
        for y in range(min(y0, y1), max(y0, y1) + 1): s.px(x, y, c)

    def cut(s, x, y):
        s.dets.append((x, y, None))

    def top(s, x, y, c):  # drawn after outline (glows sticking out, sparkles)
        s.after.append((x, y, col(c)))

    def render(s, bbox=None):
        buf = {}
        for pts, rp, style, glint, grain, a in s.parts:
            for p, c in shade_part(pts, rp, style, glint, grain, s.seed).items():
                buf[p] = c if a == 255 else alpha(c, a)
        for x, y, c in s.dets:
            if c is None: buf.pop((x, y), None)
            else: buf[(x, y)] = c
        ol = {}
        for (x, y) in buf:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                q = (x + dx, y + dy)
                if q not in buf: ol[q] = OUT
        buf.update(ol)
        xs = [p[0] for p in buf]; ys = [p[1] for p in buf]
        for y in range(min(ys) + 1, max(ys)):
            for x in range(min(xs) + 1, max(xs)):
                if (x, y) not in buf and all((x + dx, y + dy) in buf for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    buf[(x, y)] = OUT
        for x, y, c in s.after: buf[(x, y)] = c
        xs = [p[0] for p in buf]; ys = [p[1] for p in buf]
        s.bounds = (min(xs), min(ys), max(xs), max(ys))
        x0, y0, x1, y1 = bbox if bbox else s.bounds
        im = Image.new("RGBA", (x1 - x0 + 1, y1 - y0 + 1), (0, 0, 0, 0))
        pp = im.load()
        for (x, y), c in buf.items(): pp[x - x0, y - y0] = c
        return im, (s.grip[0] - x0, s.grip[1] - y0), (s.muz[0] - x0, s.muz[1] - y0)


def bres(a, b):
    x0, y0 = int(round(a[0])), int(round(a[1])); x1, y1 = int(round(b[0])), int(round(b[1]))
    dx, dy = abs(x1 - x0), -abs(y1 - y0); sx = 1 if x0 < x1 else -1; sy = 1 if y0 < y1 else -1
    err = dx + dy; out = []
    while True:
        out.append((x0, y0))
        if x0 == x1 and y0 == y1: break
        e2 = 2 * err
        if e2 >= dy: err += dy; x0 += sx
        if e2 <= dx: err += dx; y0 += sy
    return out


def shade_part(S, rp, style, glint, grain, seed):
    hi, lt, md, dk = rp
    out = {}
    if style == "flat":
        for p in S: out[p] = md
        return out
    if style == "glow":
        for (x, y) in S:
            n4 = all(((x + dx, y + dy) in S) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            if not n4: out[(x, y)] = md
            else:
                deep = all(((x + dx, y + dy) in S) for dx in (-1, 0, 1) for dy in (-1, 0, 1))
                out[(x, y)] = hi if deep else lt
        return out
    if style == "round":
        xs = [p[0] for p in S]; ys = [p[1] for p in S]
        cx = (min(xs) + max(xs)) / 2; cy = (min(ys) + max(ys)) / 2
        rx = max(1.0, (max(xs) - min(xs)) / 2 + 0.5); ry = max(1.0, (max(ys) - min(ys)) / 2 + 0.5)
        for (x, y) in S:
            nx = (x - cx) / rx; ny = (y - cy) / ry
            l = -0.5 * nx - 0.85 * ny
            edge = not all(((x + dx, y + dy) in S) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            c = hi if l > 0.55 else lt if l > 0.12 else md if l > -0.42 else dk
            if edge and l < -0.1: c = dk
            out[(x, y)] = c
        return out
    # bevel
    for (x, y) in S:
        up = (x, y - 1) in S; dn = (x, y + 1) in S
        if not up: c = lt
        elif not dn: c = dk
        else: c = md
        if style == "vbevel":
            lf = (x - 1, y) in S; rt = (x + 1, y) in S
            c = lt if not lf else dk if not rt else md
        out[(x, y)] = c
    if grain:
        for (x, y) in S:
            if out[(x, y)] == md and H(seed, x // 3, y) % 4 == 0:
                out[(x, y)] = mix(md, dk, 0.55)
    if glint:
        tops = sorted(p for p in S if (p[0], p[1] - 1) not in S and (p[0], p[1] + 1) in S)
        if tops:
            xs = [p[0] for p in tops]; x0 = min(xs); w = max(xs) - x0 + 1
            if glint is True:
                a = x0 + int(w * 0.18); b = a + max(1, w // 5)
            else:
                a, b = glint
            for p in tops:
                if a <= p[0] <= b: out[p] = hi
    return out
