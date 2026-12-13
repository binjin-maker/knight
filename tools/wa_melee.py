from weapon_art import *
from wa_guns import geo, WOODS


def hilt(s, gl, gm, pm, gx0=0, cy=0):
    s.rect(gx0 + 1, cy, gx0 + gl, cy + 1, gm, grain=gm in WOODS)
    for x in range(gx0 + 2, gx0 + gl + 1, 2): s.px(x, cy, getramp(gm)[3]) if gm not in WOODS else None
    s.rect(gx0 - 1, cy - 1, gx0, cy + 2, pm, style="round")


def curved(s, b0, L, top, W, curve, widen, mat, a=255):
    pts = []; n = max(1, L - b0)
    for i, x in enumerate(range(b0, L + 1)):
        t = i / n
        off = -int(round(curve * t * t))
        w = W + int(round(widen * math.sin(min(1.0, t * 1.15) * math.pi * 0.5)))
        if t > 0.8: w = max(1, int(round(w * (1 - (t - 0.8) / 0.2 * 0.85))))
        for y in range(top + off, top + off + w): pts.append((x, y))
    s.add(pts, mat, glint=True, a=a)
    edge = [(x, y) for (x, y) in pts if (x, y + 1) not in set(pts)]
    return top - curve


def sword(s, d):
    L = d.get("L", 22); gl = d.get("gl", 4); bm = d.get("blade", "steel"); gm = d.get("gripm", "leather"); pm = d.get("pommel", "brass")
    gdm = d.get("guardm", pm); bt = d.get("bt", "straight"); W = d.get("W", 3); gd = d.get("guard", "bar")
    hilt(s, gl, gm, pm)
    gx = gl + 1; b0 = gx + 1
    top = 0 - (W - 2) // 2 - (W - 2) % 2; bot = top + W - 1
    ed = getramp(bm)[0]
    if bt == "straight":
        s.poly([(b0, top), (L - 2, top), (L + 1, (top + bot) / 2), (L - 2, bot), (b0, bot)], bm, glint=True)
        if W >= 3: s.hl(b0 + 2, L - 4, (top + bot) // 2 + (1 if W == 4 else 0), getramp(bm)[3])
    elif bt == "curved":
        tipy = curved(s, b0, L, top, W, d.get("curve", 3), d.get("widen", 0), bm)
    elif bt == "scimitar":
        tipy = curved(s, b0, L, top, W, d.get("curve", 3), d.get("widen", 2), bm)
    elif bt == "rapier":
        s.rect(b0, 0, L, 0, bm, glint=True); s.px(L + 1, 0, ed)
        top, bot = 0, 0
    elif bt == "leaf":
        s.poly([(b0, top), (b0 + (L - b0) // 2, top - 1), (L - 2, top), (L + 1, (top + bot) / 2), (L - 2, bot), (b0 + (L - b0) // 2, bot + 1), (b0, bot)], bm, glint=True)
        s.hl(b0 + 1, L - 3, (top + bot) // 2, getramp(bm)[3])
    elif bt == "energy":
        s.rect(b0, top, L, bot, "g:" + d.get("glow", "cyan"), style="glow")
        s.px(L + 1, (top + bot) // 2, GLOW[d.get("glow", "cyan")][2])
    elif bt == "crescent":
        tipy = curved(s, b0, L, top, W, d.get("curve", 5), d.get("widen", 2), bm, a=d.get("alpha", 255))
    elif bt == "slab":
        s.poly([(b0, top - 2), (L - 3, top - 2), (L + 1, top), (L + 1, bot + 1), (b0, bot + 2)], bm, glint=True)
        for x in range(b0 + 3, L - 4, 5): s.px(x, bot + 1, getramp(bm)[3]); s.px(x + 1, bot + 2, getramp(bm)[3])
        s.px(b0 + 2, top, getramp(bm)[3]); s.px(b0 + 3, top, getramp(bm)[3])
    elif bt == "wood":
        s.poly([(b0, top), (L - 1, top), (L + 1, (top + bot) / 2), (L - 1, bot), (b0, bot)], d.get("blade", "birch"), grain=True)
    elif bt == "bone":
        s.poly([(b0, top), (L - 1, top), (L + 1, (top + bot) / 2), (L - 1, bot), (b0, bot)], "bone")
        for x in range(b0 + 2, L - 2, 3): s.px(x, top - 1, "eee4cc"); s.px(x + 1, bot, "cdbd9c")
        for x in range(b0 + 2, L - 2, 3): s.rect(x, top - 1, x, top - 1, "bone")
    elif bt == "crystal":
        s.poly([(b0, top), (b0 + 4, top - 1), (L - 4, top - 1), (L + 2, (top + bot) / 2), (L - 4, bot + 1), (b0 + 4, bot + 1), (b0, bot)], d.get("blade", "crystal"))
        for x in range(b0 + 3, L - 2, 4): s.px(x, top, "ffffff"); s.px(x + 1, top + 1, "ffffff")
    elif bt == "glass":
        s.poly([(b0, top), (L - 2, top), (L + 1, (top + bot) / 2), (L - 2, bot), (b0, bot)], "glass", a=190)
        s.hl(b0 + 1, L - 3, top, "ffffff")
    elif bt == "wavy":
        pts = []
        for x in range(b0, L - 1): pts.append((x, top + (1 if (x // 2) % 2 else 0)))
        pts.append((L + 1, (top + bot) / 2))
        for x in range(L - 2, b0 - 1, -1): pts.append((x, bot + (1 if (x // 2) % 2 else 0)))
        s.poly(pts, bm, glint=True)
    # guards
    if gd == "bar":
        gh = d.get("gh", 2)
        s.rect(gx, top - gh, gx, bot + gh, gdm)
        if d.get("guardtips"): s.px(gx, top - gh, d["guardtips"]); s.px(gx, bot + gh, d["guardtips"])
    elif gd == "disc":
        s.ell(gx - 1, top - 2, gx + 1, bot + 2, gdm, style="vbevel")
    elif gd == "swept":
        s.rect(gx, -1, gx, 1, gdm); s.line([(gx, -1), (gx - 2, -3), (gx - 5, -2), (0, 0)], gdm); s.line([(gx, 1), (gx - 3, 3), (0, 1)], gdm)
    elif gd == "wing":
        s.poly([(gx, top), (gx - 2, top - 4), (gx + 1, top - 2), (gx + 1, bot + 2), (gx - 2, bot + 4), (gx, bot)], gdm)
    elif gd == "bat":
        s.poly([(gx, top), (gx - 3, top - 4), (gx - 1, top - 3), (gx + 1, top - 5), (gx + 1, bot + 5), (gx - 1, bot + 3), (gx - 3, bot + 4), (gx, bot)], gdm)
    elif gd == "cross":
        s.rect(gx, top - 3, gx + 1, bot + 3, gdm); s.px(gx, top - 3, getramp(gdm)[0])
    elif gd == "none":
        pass
    if d.get("gem"): s.px(gx, (top + bot) // 2, d["gem"]); s.px(0, 0, d["gem"])
    if d.get("runes"):
        for x in range(b0 + 2, L - 3, 3): s.px(x, (top + bot) // 2, GLOW[d["runes"]][1])
    if d.get("blood"):
        for x in range(L - 7, L - 1, 2): s.px(x, bot, "c02a3a")
        s.px(L - 4, bot + 1, "8c1c34")
    if d.get("eye"):
        s.px(gx + 2, (top + bot) // 2, GLOW["magenta"][1])
    if d.get("flame"):
        for x in range(b0 + 1, L - 2, 3): s.top(x, top - 1, GLOW["fire"][1 + x % 2])
    if d.get("soul"):
        for x in range(b0 + 2, L - 2, 3): s.top(x, top - 1 - (x % 2), GLOW["teal"][2])
    my_ = (top + bot) // 2
    if bt in ("curved", "scimitar", "crescent"): my_ = top - d.get("curve", 3 if bt != "crescent" else 5) + 1
    s.grip = (gl // 2 + 1, 1); s.muz = (L + 1, my_)
    geo(s, top=(b0, L, top), barrel=(b0 + 3, L - 2, (top + bot) // 2), body=(b0, top, L, bot), under=(b0 + 2, L - 3, bot + 1), back=(0, 0), mat=bm, L=L + 1)


def polearm(s, d):
    L = d.get("L", 24); sm = d.get("shaft", "wood"); hm = d.get("headm", "steel"); h = d.get("head", "leaf")
    s.rect(0, 0, L, 1, sm, grain=sm in WOODS, glint=sm not in WOODS)
    s.rect(-1, 0, 0, 1, d.get("capm", "iron"))
    x = L + 1
    if h == "leaf":
        s.poly([(x, 0), (x + 3, -2), (x + 8, 0.5), (x + 3, 3), (x, 1)], hm, glint=True); s.hl(x + 1, x + 6, 0, getramp(hm)[3]); mx = x + 8
    elif h == "pike":
        s.poly([(x, -1), (x + 11, 0.5), (x, 2)], hm, glint=True); mx = x + 11
    elif h == "halberd":
        s.poly([(x - 5, -6), (x - 1, -6), (x, -1), (x, 2), (x - 1, 3), (x - 5, 1)], hm, glint=True)
        s.poly([(x, 0), (x + 7, 0.5), (x, 1)], hm); s.poly([(x - 5, 2), (x - 7, 5), (x - 4, 2)], hm); mx = x + 7
    elif h == "trident":
        s.rect(x - 1, -3, x, 4, hm)
        for dy in (-3, 0.5, 4): s.line([(x, int(dy)), (x + 6, int(dy))], hm); s.px(x + 6, int(dy) - (1 if dy < 0 else -1 if dy > 1 else 0), getramp(hm)[0])
        mx = x + 7
    elif h == "lance":
        s.poly([(x - 2, -4), (x, -4), (x, 5), (x - 2, 5)], hm)
        s.poly([(x + 1, -3), (x + 14, 0.5), (x + 1, 4)], hm, glint=True); mx = x + 14
    elif h == "glaive":
        s.poly([(x, -1), (x + 6, -3), (x + 10, -5), (x + 9, -1), (x + 5, 2), (x, 2)], hm, glint=True); mx = x + 10
    elif h == "partisan":
        s.poly([(x, 0), (x + 3, -1), (x + 9, 0.5), (x + 3, 2), (x, 1)], hm, glint=True)
        s.poly([(x, -1), (x - 2, -4), (x + 2, -1)], hm); s.poly([(x, 2), (x - 2, 5), (x + 2, 2)], hm); mx = x + 9
    elif h == "javelin":
        s.poly([(x, -1), (x + 5, 0.5), (x, 2)], hm, glint=True); mx = x + 5
        s.px(2, -1, "e03a3a"); s.px(3, -1, "e03a3a"); s.px(2, 2, "e03a3a")
    elif h == "lightning":
        s.poly([(x, -1), (x + 4, -2), (x + 3, 0), (x + 9, 0.5), (x + 4, 2), (x + 5, 3), (x, 2)], "g:shock", style="glow"); mx = x + 9
    elif h == "gungnir":
        s.poly([(x, -2), (x + 4, -3), (x + 12, 0.5), (x + 4, 4), (x, 3)], "gold", glint=True)
        s.pxs([(x + 3, 0), (x + 5, 1), (x + 7, 0)], GLOW["shock"][1]); s.rect(x - 2, -1, x - 1, 2, "gold"); mx = x + 12
    elif h == "dragon":
        s.poly([(x - 2, -3), (x + 3, -4), (x + 5, -2), (x + 4, 3), (x - 2, 4)], "red")
        s.px(x + 2, -2, "ffd84a"); s.poly([(x + 4, -1), (x + 12, 0.5), (x + 4, 2)], hm, glint=True); mx = x + 12
    if d.get("tassel"): s.rect(x - 2, 2, x - 2, 4, d["tassel"]); s.rect(x - 3, 3, x - 3, 5, d["tassel"])
    if d.get("bands"):
        for bx in d["bands"]: s.rect(bx, -1, bx, 2, d.get("bandm", "brass"))
    s.grip = (L // 3, 1); s.muz = (mx, 0)
    geo(s, top=(0, L, 0), barrel=(L - 4, L, 0), body=(0, 0, L, 1), under=(L // 2, L - 2, 2), back=(0, 0), mat=sm, L=mx)


def axe(s, d):
    L = d.get("L", 16); sm = d.get("shaft", "wood"); hm = d.get("headm", "steel"); h = d.get("head", "bearded")
    s.rect(0, 0, L, 1, sm, grain=sm in WOODS, glint=sm not in WOODS)
    s.rect(-1, -1, 0, 2, d.get("capm", "iron"))
    x = L - 3
    if h == "hatchet":
        s.poly([(x, -2), (x + 3, -2), (x + 5, -4), (x + 5, 4), (x + 3, 3), (x, 3)], hm, glint=True); top, bot = -4, 4
    elif h == "bearded":
        s.poly([(x, -2), (x + 2, -2), (x + 5, -6), (x + 6, -5), (x + 6, 3), (x + 3, 7), (x + 2, 3), (x, 3)], hm, glint=True); top, bot = -6, 7
    elif h == "double":
        s.poly([(x - 1, -2), (x + 3, -2), (x + 6, -7), (x + 7, -6), (x + 7, 6), (x + 6, 7), (x + 3, 3), (x - 1, 3), (x - 4, 7), (x - 5, 6), (x - 5, -6), (x - 4, -7)], hm, glint=True); top, bot = -7, 7
    elif h == "execution":
        s.poly([(x - 2, -2), (x + 6, -3), (x + 8, -2), (x + 8, 9), (x + 6, 10), (x - 2, 6)], hm, glint=True); top, bot = -3, 10
        s.circ(x + 3, 4, 1, OUT if False else "obsidian", style="flat")
    elif h == "viking":
        s.poly([(x, -2), (x + 2, -2), (x + 4, -5), (x + 6, -6), (x + 6, 4), (x + 4, 8), (x + 2, 8), (x + 2, 3), (x, 3)], hm, glint=True); top, bot = -6, 8
        s.px(x + 3, 1, "ffd84a")
    elif h == "icepick":
        s.poly([(x, -2), (x + 3, -2), (x + 7, -4), (x + 7, 0), (x + 3, 3), (x, 3)], hm, glint=True)
        s.poly([(x, 3), (x + 2, 3), (x - 3, 9)], hm); top, bot = -4, 9
        s.px(x + 5, -2, "ffffff"); s.px(x + 6, -1, "ffffff")
    elif h == "splitter":
        s.poly([(x - 2, -2), (x + 2, -3), (x + 6, -9), (x + 9, -8), (x + 9, 8), (x + 6, 9), (x + 2, 4), (x - 2, 3)], hm, glint=True); top, bot = -9, 9
        for y in range(-6, 7, 3): s.px(x + 7, y, GLOW[d.get("glow", "violet")][1])
    if d.get("twin"):
        s.line([(2, 6), (L - 2, -4)], sm); s.poly([(L - 4, -6), (L, -8), (L + 1, -3), (L - 2, -2)], hm)
    if d.get("blood"): s.px(x + 5, 1, "c02a3a"); s.px(x + 5, 2, "8c1c34")
    if d.get("wrap"):
        for xx in range(2, 6): s.px(xx, 0, d["wrap"])
    s.grip = (3, 1); s.muz = (x + 6, 0)
    geo(s, top=(0, L, top), barrel=(x, x + 5, 0), body=(x, top, x + 6, bot), under=(4, L - 4, 2), back=(0, 0), mat=hm, L=x + 6)


def hammer(s, d):
    L = d.get("L", 16); sm = d.get("shaft", "wood"); hm = d.get("headm", "iron"); h = d.get("head", "war")
    s.rect(0, 0, L, 1, sm, grain=sm in WOODS, glint=sm not in WOODS)
    s.rect(-1, -1, 0, 2, d.get("capm", "iron"))
    x = L - 2
    if h == "war":
        s.rect(x, -4, x + 4, 5, hm, glint=True); s.poly([(x, -1), (x - 5, 0.5), (x, 2)], hm); s.rect(x + 5, -3, x + 5, 4, hm); top, bot = -4, 5
    elif h == "sledge":
        s.rect(x - 1, -5, x + 5, 6, hm, glint=True); s.rect(x + 5, -4, x + 6, 5, hm); top, bot = -5, 6
        s.vl(x + 1, -4, 5, getramp(hm)[3])
    elif h == "mace":
        s.circ(x + 3, 0.5, 3, hm)
        for (dx, dy) in ((0, -5), (0, 5), (-3, -4), (3, -4), (-3, 4), (3, 4), (5, 0)): s.line([(x + 3, 0), (x + 3 + dx, dy)], hm)
        top, bot = -5, 5
    elif h == "star":
        s.line([(L, 0), (L + 3, 0)], "iron")
        s.circ(x + 6, 0.5, 3, hm)
        for (dx, dy) in ((0, -5), (0, 6), (-4, -3), (4, -3), (-4, 4), (4, 4), (5, 0)): s.px(x + 6 + dx, int(dy), getramp(hm)[0])
        for (dx, dy) in ((0, -4), (0, 5), (-4, -3), (4, -3), (-4, 4), (4, 4), (4, 0)): s.rect(x + 6 + dx, int(dy), x + 6 + dx, int(dy), hm)
        top, bot = -5, 6
    elif h == "club":
        s.poly([(L - 6, -1), (L + 2, -3), (L + 5, -2), (L + 6, 1), (L + 5, 4), (L + 2, 5), (L - 6, 2)], d.get("headm", "bone"))
        s.px(L, -1, "fffaf0"); s.px(L + 3, 3, "cdbd9c"); top, bot = -3, 5
    elif h == "rock":
        s.poly([(x - 1, -3), (x + 2, -5), (x + 6, -4), (x + 7, 0), (x + 6, 5), (x + 2, 6), (x - 1, 3)], hm)
        for q in ((x + 2, -2), (x + 4, 1), (x + 1, 3), (x + 5, -2)): s.px(q[0], q[1], GLOW[d.get("glow", "fire")][1])
        top, bot = -5, 6
    if d.get("runes"):
        for q in ((x + 1, -2), (x + 2, 1), (x + 1, 3), (x + 3, -1)): s.px(q[0], q[1], GLOW[d["runes"]][1])
    if d.get("bolt"):
        s.top(x + 6, -5, GLOW["shock"][1]); s.top(x + 7, -6, GLOW["shock"][0]); s.top(x + 7, 6, GLOW["shock"][2])
    if d.get("ice"):
        s.poly([(x, -4), (x + 1, -7), (x + 2, -4)], "ice"); s.poly([(x + 3, -4), (x + 4, -6), (x + 5, -4)], "ice"); s.px(x + 2, -1, "ffffff")
    if d.get("skull"):
        s.pxs([(x + 1, -1), (x + 2, -1), (x + 3, -1), (x + 1, 0), (x + 3, 0), (x + 2, 1)], "e8e0cc"); s.px(x + 2, 0, GLOW["red"][2])
    if d.get("trim"):
        s.hl(x, x + 4, -4 if h == "war" else -5, d["trim"]); s.hl(x, x + 4, 5 if h == "war" else 6, d["trim"])
    if d.get("wrap"):
        for xx in range(2, 6): s.px(xx, 0, d["wrap"])
    s.grip = (3, 1); s.muz = (x + 6, 0)
    geo(s, top=(0, L, top), barrel=(x, x + 4, 0), body=(x, top, x + 5, bot), under=(4, L - 4, 2), back=(0, 0), mat=hm, L=x + 6)


def dagger(s, d):
    k = d.get("kind", "dagger"); bm = d.get("blade", "steel"); gm = d.get("gripm", "leather")
    if k == "twin":
        s.line([(0, 6), (12, -2)], bm, w=2); s.line([(0, -2), (12, 6)], bm, w=2)
        s.rect(0, 5, 2, 6, gm); s.rect(0, -2, 2, -1, gm); s.rect(2, 3, 3, 4, "brass"); s.rect(2, -1, 3, 0, "brass")
        s.grip = (1, 2); s.muz = (13, 2); geo(s, top=(0, 12, -2), barrel=(8, 12, 2), body=(3, -2, 12, 6), under=(4, 10, 7), back=(0, 2), mat=bm, L=13); return
    if k == "butterfly":
        s.rect(0, 0, 5, 0, "silver"); s.rect(0, 2, 5, 2, "silver"); s.rect(0, 1, 5, 1, OUT, style="flat")
        s.poly([(6, 0), (13, 0), (15, 1), (13, 2), (6, 2)], bm, glint=True)
        s.grip = (2, 1); s.muz = (15, 1); geo(s, top=(6, 13, 0), barrel=(8, 13, 1), body=(6, 0, 13, 2), under=(6, 12, 3), back=(0, 1), mat=bm, L=15); return
    gl = 4
    s.rect(1, 0, gl, 1, gm, grain=gm in WOODS)
    s.rect(-1, -1, 0, 2, d.get("pommel", "iron"), style="round")
    s.rect(gl + 1, -2, gl + 1, 3, d.get("guardm", "iron"))
    b0 = gl + 2; L = d.get("L", 13)
    if k == "dagger":
        s.poly([(b0, -1), (L - 2, -1), (L + 1, 0.5), (L - 2, 2), (b0, 2)], bm, glint=True); s.hl(b0 + 1, L - 3, 0, getramp(bm)[3])
    elif k == "stiletto":
        s.poly([(b0, 0), (L + 2, 0.5), (b0, 1)], bm, glint=True)
    elif k == "kris":
        pts = [(b0, -1)] + [(x, -1 + ((x // 2) % 2)) for x in range(b0 + 1, L)] + [(L + 1, 0.5)] + [(x, 2 + ((x // 2) % 2)) for x in range(L - 1, b0, -1)] + [(b0, 2)]
        s.poly(pts, bm, glint=True)
    elif k == "assassin":
        s.poly([(b0, -1), (L - 3, -1), (L + 1, -3), (L, 0), (L - 3, 2), (b0, 2)], bm, glint=True); s.px(L - 1, -2, getramp(bm)[0])
    elif k == "shiv":
        s.poly([(b0, -1), (L - 3, 0), (L, 0.5), (L - 4, 2), (b0, 2)], bm)
        s.rect(1, 0, gl, 1, "khaki"); s.px(L - 3, 1, GLOW["poison"][1]); s.px(L - 6, 1, GLOW["poison"][2])
    elif k == "fang":
        s.poly([(b0, -2), (b0 + 4, -2), (L + 1, 1), (b0 + 3, 3), (b0, 3)], bm)
        s.px(b0 + 2, -1, "ffffff")
    elif k == "shadow":
        s.poly([(b0, -1), (L - 2, -1), (L + 1, 0.5), (L - 2, 2), (b0, 2)], "obsidian", glint=True)
        for x in range(b0 + 1, L - 1, 2): s.px(x, 0, GLOW["void"][1])
        s.top(L - 2, -2, GLOW["void"][2])
    if d.get("glow"):
        for x in range(b0 + 1, L - 2, 3): s.px(x, 0, GLOW[d["glow"]][1])
    s.grip = (2, 1); s.muz = (L + 1, 0)
    geo(s, top=(b0, L, -1), barrel=(b0 + 2, L - 2, 0), body=(b0, -1, L, 2), under=(b0, L - 2, 3), back=(0, 0), mat=bm, L=L + 1)


def fist(s, d):
    k = d.get("kind", "knuckles"); m = d.get("m", "brass")
    if k == "knuckles":
        s.rect(0, 0, 2, 7, m, glint=True)
        for y in (0, 2, 4, 6): s.ell(3, y - 1, 6, y + 1, m, style="flat"); s.px(4, y, OUT); s.px(5, y, OUT)
        s.grip = (1, 4); s.muz = (7, 3)
    elif k in ("gauntlet", "iron", "titan"):
        big = 2 if k == "titan" else 0
        s.rect(0, 0, 3, 6 + big, d.get("cuff", m), glint=True)
        s.rect(4, -1, 9 + big, 7 + big, m, glint=True)
        for y in range(0, 7 + big, 2): s.hl(7 + big, 9 + big, y, getramp(m)[3])
        s.rect(5, 6 + big, 7, 8 + big, m)
        if k == "titan": s.px(5, 2, "e03a3a"); s.px(6, 2, "ffffff"); s.hl(4, 9 + big, -1, "fff6c0")
        s.grip = (2, 3); s.muz = (10 + big, 3)
    elif k == "power":
        s.rect(0, 1, 4, 6, "gunmetal", glint=True); s.rect(1, -1, 3, 0, "black"); s.rect(1, 7, 3, 8, "black")
        s.rect(5, 0, 11, 7, m, glint=True)
        for y in (1, 3, 5): s.hl(9, 11, y, getramp(m)[3])
        s.rect(2, 2, 4, 2, "g:orange", style="flat"); s.rect(2, 5, 4, 5, "g:orange", style="flat")
        s.grip = (2, 4); s.muz = (12, 3)
    elif k == "boxing":
        s.rect(0, 1, 3, 6, "white")
        s.ell(3, -1, 12, 8, m, style="round"); s.ell(3, 4, 7, 9, m, style="round")
        s.px(9, 1, "ffffff")
        s.grip = (2, 3); s.muz = (12, 3)
    geo(s, top=(0, s.muz[0], -1), barrel=(4, s.muz[0], 3), body=(3, -1, s.muz[0], 7), under=(4, 8, 8), back=(0, 3), mat=m, L=s.muz[0])


def throw(s, d):
    k = d["kind"]
    if k == "shuriken":
        s.poly([(0, -5), (1, -1), (5, 0), (1, 1), (0, 5), (-1, 1), (-5, 0), (-1, -1)], "steel"); s.px(0, 0, OUT)
    elif k == "stars":
        for (cx, cy) in ((-4, -2), (2, -4), (0, 3)):
            s.poly([(cx, cy - 3), (cx + 1, cy - 1), (cx + 3, cy), (cx + 1, cy + 1), (cx, cy + 3), (cx - 1, cy + 1), (cx - 3, cy), (cx - 1, cy - 1)], "gunmetal"); s.px(cx, cy, OUT)
    elif k == "kunai":
        s.circ(-6, 0, 1, "black", style="flat"); s.rect(-5, 0, -1, 0, "rubber"); s.rect(-4, 0, -2, 0, "red")
        s.poly([(0, -1), (3, -2), (8, 0), (3, 2), (0, 1)], "steel", glint=True)
    elif k == "boomerang":
        s.poly([(-6, 4), (-1, -4), (2, -4), (7, 3), (5, 5), (0.5, -1), (-3, 5)], "wood", grain=True); s.px(0, -3, "e03a3a"); s.px(1, -3, "ffd84a")
    elif k == "chakram":
        s.circ(0, 0, 5, "gold", style="round"); s.circ(0, 0, 2, "gold", style="flat")
        for x in range(-1, 2):
            for y in range(-1, 2): s.cut(x, y)
        for a in range(6):
            ang = a * math.pi / 3; s.rect(int(round(math.cos(ang) * 6)), int(round(math.sin(ang) * 6)), int(round(math.cos(ang) * 6)), int(round(math.sin(ang) * 6)), "silver")
    elif k == "throwaxe":
        s.rect(-6, 0, 3, 1, "wood", grain=True); s.poly([(2, -3), (5, -4), (6, -1), (6, 3), (3, 3)], "steel", glint=True)
    elif k == "saw":
        s.circ(0, 0, 5, "silver", style="round"); s.circ(0, 0, 1, "gunmetal", style="flat")
        for a in range(12):
            ang = a * math.pi / 6; s.rect(int(round(math.cos(ang) * 6)), int(round(math.sin(ang) * 6)), int(round(math.cos(ang) * 6)), int(round(math.sin(ang) * 6)), "steel")
    elif k == "cards":
        for i, (dx, dy) in enumerate(((-3, -2), (-1, -1), (1, 0))):
            s.rect(dx, dy - 3, dx + 4, dy + 3, "white")
            s.px(dx + 2, dy, "e03a3a" if i != 1 else "1b1424")
    elif k == "bone":
        s.rect(-5, 0, 5, 1, "bone"); s.circ(-6, -1, 1, "bone"); s.circ(-6, 2, 1, "bone"); s.circ(6, -1, 1, "bone"); s.circ(6, 2, 1, "bone")
    elif k == "snowballs":
        for (cx, cy) in ((-3, 1), (2, 1), (0, -3)): s.circ(cx, cy, 2, "white", style="round")
    elif k == "dice":
        s.rect(-5, -4, 0, 1, "white"); s.rect(1, -1, 6, 4, "red")
        for q in ((-4, -3), (-1, 0), (-3, -1)): s.px(q[0], q[1], "1b1424")
        for q in ((2, 0), (5, 3), (3, 2), (4, 1)): s.px(q[0], q[1], "ffffff")
    elif k == "carrots":
        for dy in (-3, 2):
            s.poly([(-6, dy), (-1, dy - 1), (5, dy), (-1, dy + 1)], "orange"); s.rect(-8, dy - 1, -7, dy, "green"); s.px(-7, dy + 1, "green")
    elif k == "donut":
        s.circ(0, 0, 5, "choco", style="round"); s.circ(0, -1, 4, "candy", style="round")
        for x in range(-1, 2):
            for y in range(-1, 2): s.cut(x, y)
        for q in ((-3, -2), (2, -3), (3, 1), (-2, 2)): s.px(q[0], q[1], ["ffd84a", "4af06a", "3a8aff", "ffffff"][q[0] % 4])
    elif k == "fish":
        s.ell(-5, -3, 5, 3, "sky"); s.poly([(-5, 0), (-9, -3), (-9, 3)], "blue"); s.px(3, -1, OUT); s.px(2, 1, "ffffff")
    elif k == "feathers":
        for dy in (-3, 1):
            s.line([(-6, dy + 1), (6, dy)], "ivory"); s.poly([(-6, dy + 1), (-2, dy - 1), (3, dy), (-2, dy + 2)], "white")
            s.px(7, dy, "silver"); s.px(-2, dy, "e03a3a")
    s.grip = (0, 0); s.muz = (7, 0)
    geo(s, top=(-5, 5, -5), barrel=(0, 5, 0), body=(-5, -5, 5, 5), under=(-4, 4, 6), back=(-5, 0), mat="steel", L=7)


def oddmelee(s, d):
    k = d["kind"]
    if k == "pan":
        s.rect(0, 0, 9, 1, "black"); s.rect(0, 0, 3, 1, "darkwood")
        s.ell(10, -5, 20, 6, "black", style="round"); s.ell(12, -3, 18, 4, "gunmetal", style="flat"); s.px(14, -2, "8a8c9c")
        mx = 20
    elif k == "baguette":
        s.ell(0, -1, 24, 3, "orange", style="round")
        for x in range(4, 22, 5): s.line([(x, 0), (x + 2, 2)], "fff0c8")
        mx = 24
    elif k == "wetfish":
        s.ell(2, -3, 20, 4, "sky"); s.poly([(2, 0), (-3, -4), (-2, 0), (-3, 4)], "blue")
        s.px(17, -1, "ffffff"); s.px(17, 0, OUT); s.hl(4, 15, 2, "d0f0ff")
        s.top(10, -5, "8ad0ff"); s.top(14, -6, "c8f0ff"); mx = 20
    elif k == "umbrella":
        s.rect(0, 0, 18, 0, "black"); s.line([(0, 0), (-2, 2), (-1, 4), (1, 4)], "black")
        s.poly([(6, -1), (20, -3), (20, 3), (6, 1)], "red"); s.vl(10, -1, 1, "ff8aa0"); s.vl(15, -2, 2, "ff8aa0"); s.rect(21, 0, 22, 0, "black")
        mx = 22
    elif k == "guitar":
        s.rect(8, -1, 22, 0, "darkwood"); s.rect(22, -2, 25, 1, "black")
        for x in range(10, 21, 3): s.px(x, -1, "silver")
        s.ell(-2, -5, 6, 4, "orange", style="round"); s.ell(4, -4, 10, 3, "orange", style="round"); s.circ(5, -1, 1, "black", style="flat")
        s.hl(0, 22, 0, "e2e6ee") if False else None
        mx = 25
    elif k == "carrot":
        s.poly([(0, -2), (6, -3), (24, 0), (6, 3), (0, 2)], "orange")
        for x in (8, 13, 18): s.px(x, -1, "ffd890")
        s.poly([(0, -1), (-5, -5), (-3, -1)], "green"); s.poly([(0, 0), (-6, 0), (-4, 2)], "toygreen"); s.poly([(0, 1), (-5, 5), (-2, 1)], "green")
        mx = 24
    elif k == "broom":
        s.rect(0, 0, 18, 1, "wood", grain=True); s.rect(18, -1, 19, 2, "red")
        s.poly([(20, -2), (27, -5), (27, 6), (20, 3)], "yellow")
        for y in (-3, 0, 2, 4): s.hl(21, 27, y, "a8720e")
        mx = 27
    elif k == "lollipop":
        s.rect(0, 0, 13, 0, "white"); s.circ(18, 0, 5, "pink", style="round")
        for a in range(0, 360, 60):
            r = math.radians(a); s.px(int(round(18 + math.cos(r) * 3)), int(round(math.sin(r) * 3)), "ffffff")
        s.px(18, 0, "ffffff"); mx = 23
    elif k == "plunger":
        s.rect(0, 0, 16, 1, "birch", grain=True); s.ell(16, -4, 22, 5, "red", style="round"); s.rect(19, -4, 22, 5, "red")
        s.vl(22, -3, 4, "7a1a22"); mx = 22
    elif k == "trident":
        s.rect(0, 0, 18, 1, "gold", glint=True)
        s.rect(18, -4, 19, 5, "gold")
        for dy in (-4, 0, 5): s.rect(19, dy, 25, dy, "gold"); s.px(25, dy, "fff6c0")
        s.poly([(25, -5), (27, -4), (25, -3)], "gold"); s.poly([(25, 4), (27, 5), (25, 6)], "gold"); s.poly([(25, -1), (28, 0.5), (25, 2)], "gold")
        s.px(19, 0, "3a8aff"); mx = 28
    elif k == "scythe":
        s.rect(0, 0, 22, 1, "darkwood", grain=True); s.rect(22, -2, 23, 2, "iron")
        s.poly([(22, -2), (26, -6), (30, -6), (34, -3), (27, -4), (24, -1)], "silver", glint=True)
        s.top(31, -7, GLOW["teal"][2]); mx = 34
    elif k == "pickaxe":
        s.rect(0, 0, 16, 1, "wood", grain=True)
        s.poly([(17, -2), (22, -6), (24, -6), (19, 0.5), (24, 7), (22, 7), (17, 3)], "iron", glint=True); mx = 23
    elif k == "wrench":
        s.rect(0, 0, 16, 1, "steel", glint=True); s.rect(0, -1, 3, 2, "red")
        s.poly([(16, -3), (21, -4), (22, -2), (19, -1), (19, 2), (22, 3), (21, 5), (16, 4)], "steel", glint=True); mx = 22
    elif k == "torch":
        s.rect(0, 0, 14, 1, "darkwood", grain=True); s.rect(14, -2, 17, 3, "khaki")
        for q, c in (((18, -2), 1), ((19, 0), 0), ((18, 3), 2), ((20, -1), 1), ((21, 1), 2), ((19, 2), 1)): s.top(q[0], q[1], GLOW["fire"][c])
        s.rect(18, -1, 19, 2, "g:fire", style="glow"); mx = 21
    elif k == "candycane":
        for x in range(0, 18): s.rect(x, 0, x, 1, "white" if (x // 2) % 2 else "red")
        s.line([(18, 0), (20, -2), (22, -2), (23, 0), (23, 2)], "red", w=2); s.px(21, -2, "ffffff"); mx = 24
    elif k == "rose":
        s.rect(0, 0, 17, 0, "green")
        for x in (4, 9, 13): s.px(x, -1, "toygreen"); s.px(x + 1, 1, "toygreen")
        s.poly([(6, 0), (8, -3), (10, 0)], "toygreen")
        s.circ(20, 0, 3, "red", style="round"); s.px(20, -1, "ff8a9a"); s.px(19, 0, "8c1c34"); s.px(21, 1, "8c1c34"); mx = 23
    elif k == "bone":
        s.rect(0, -1, 20, 2, "bone"); s.circ(-1, -2, 2, "bone"); s.circ(-1, 3, 2, "bone"); s.circ(21, -2, 2, "bone"); s.circ(21, 3, 2, "bone")
        mx = 23
    elif k == "chopsticks":
        s.line([(0, -1), (22, -2)], "redwood"); s.line([(0, 1), (22, 2)], "redwood")
        s.px(0, -1, "gold"); s.px(0, 1, "gold"); s.circ(23, 0, 1, "white", style="flat"); mx = 24
    s.grip = (3, 1 if k not in ("guitar",) else -1); s.muz = (mx, 0)
    geo(s, top=(0, mx, -2), barrel=(mx - 4, mx, 0), body=(mx - 8, -3, mx, 3), under=(4, mx - 4, 4), back=(0, 0), mat="steel", L=mx)
