from weapon_art import *
from wa_guns import geo, WOODS


# ------------------------------------------------------------------ bows
def arrow_mats(d, bolt=False):
    shaft = d.get("boltm", "birch") if bolt else d.get("shaftm", "birch")
    head = "steel" if shaft in ("iron", "steel") else "silver"
    return shaft, head, d.get("fletch", "e03a3a")


def nock_arrow(s, x0, x1, y, d):
    shaft, head, fl = arrow_mats(d)
    sc = col(shaft) if shaft not in MAT else MAT[shaft][1]
    s.hl(x0, x1, y, sc)
    s.px(x1 + 1, y, MAT[head][1]); s.px(x1 + 2, y, MAT[head][0])
    s.px(x0 + 1, y - 1, fl); s.px(x0 + 1, y + 1, fl); s.px(x0 + 2, y - 1, "ffffff"); s.px(x0 + 2, y + 1, "ffffff")


def projectile_arrow(d, length, thick=1, bolt=False):
    shaft, head, fl = arrow_mats(d, bolt)
    s = Smith("arrow%d%s" % (length, shaft))
    L = length
    if thick == 1:
        s.line([(0, 0), (L - 1, 0)], shaft)
        s.px(L, 0, MAT[head][1]); s.px(L + 1, 0, MAT[head][0])
        s.px(0, -1, fl); s.px(1, -1, fl); s.px(0, 1, fl); s.px(1, 1, fl); s.px(2, -1, "ffffff"); s.px(2, 1, "ffffff")
        s.grip = ((L + 1) // 2, 0)
    else:
        s.rect(0, 0, L - 1, 1, shaft)
        s.poly([(L, -1), (L + 3, 0.5), (L, 2)], head)
        for k in range(3):
            s.px(k, -1 - (k < 2), fl); s.px(k, 2 + (k < 2), fl)
        s.px(3, -1, "ffffff"); s.px(3, 2, "ffffff")
        s.grip = ((L + 3) // 2, 0)
    s.muz = (L + 1, 0)
    return s


def bow(s, d):
    H = d.get("H", 10); dep = d.get("dep", 5); lm = d.get("limb", "wood"); rec = d.get("rec", 0)
    sm = d.get("string", "ffffffff")
    pts = []
    for y in range(-H, H + 1):
        t = y / H
        x = dep * (1 - t * t)
        if rec and abs(t) > 0.65: x += rec * (abs(t) - 0.65) / 0.35
        pts.append((x, y))
    up = [p for p in pts if p[1] <= 0]; dn = [p for p in pts if p[1] >= 0]
    inner = [p for p in pts if abs(p[1]) <= H * 0.6]
    s.line(pts, lm, w=1, style="vbevel")
    s.line([(p[0] + 1, p[1]) for p in inner], lm, w=1, style="vbevel")
    if d.get("thick"): s.line([(p[0] - 1, p[1]) for p in inner], lm, w=1, style="vbevel")
    tx, ty = pts[0]; bx_, by_ = pts[-1]
    smat = "silver" if sm == "ffffffff" else sm
    dr = d.get("draw", 0)
    pull = 0 if dr == 0 else (dep + 2 + 1) // 2 if dr == 1 else dep + 2
    if pull:
        s.line([(min(tx, 0), -H + 1), (-pull, 0)], smat); s.line([(min(bx_, 0), H - 1), (-pull, 0)], smat)
    else:
        s.line([(min(tx, 0), -H + 1), (min(bx_, 0), H - 1)], smat)
    s.rect(int(round(tx)) - 1, -H, int(round(tx)), -H, d.get("tipm", "bone")); s.rect(int(round(bx_)) - 1, H, int(round(bx_)), H, d.get("tipm", "bone"))
    gm = d.get("gripm", "leather")
    s.rect(dep - 1, -2, dep + 2, 2, gm)
    s.hl(dep - 1, dep + 2, -1, getramp(gm)[3]); s.hl(dep - 1, dep + 2, 1, getramp(gm)[3])
    if pull:
        for dy in ((-2, 0, 2) if d.get("arrows") else (0,)):
            nock_arrow(s, -pull, dep + 4, dy, d)
    elif d.get("arrows"):
        for dy in (-3, 0, 3):
            s.line([(0, dy), (dep + 7, dy)], "birch"); s.px(dep + 8, dy, "silver"); s.px(dep + 9, dy, "silver"); s.px(1, dy - 1, "e03a3a"); s.px(1, dy + 1, "e03a3a")
    if d.get("leaves"):
        for y in (-6, 6):
            s.poly([(dep * (1 - (y / H) ** 2) + 1, y), (dep * (1 - (y / H) ** 2) + 4, y - 2 * (1 if y < 0 else -1)), (dep * (1 - (y / H) ** 2) + 2, y + (1 if y < 0 else -1))], "jade")
    if d.get("gem"):
        s.px(dep + 1, 0, d["gem"]); s.px(dep + 2, 0, "ffffff")
    if d.get("fur"):
        s.rect(dep - 1, -4, dep + 2, -3, "khaki"); s.rect(dep - 1, 3, dep + 2, 4, "khaki")
    if d.get("zig"):
        for y in range(-H + 2, H - 1, 3):
            x = dep * (1 - (y / H) ** 2) + 2
            s.top(int(round(x)), y, GLOW[d.get("glow", "shock")][1])
    if d.get("stars"):
        for q in ((dep + 3, -7), (dep + 4, 5), (dep + 2, -3)): s.top(q[0], q[1], "fffbe0")
        s.ell(dep + 3, -2, dep + 6, 2, "palegold")
    if d.get("runes"):
        for y in (-5, -2, 3, 6):
            x = dep * (1 - (y / H) ** 2)
            s.px(int(round(x)) + (1 if abs(y) <= H * 0.6 else 0), y, GLOW[d["runes"]][1])
    s.grip = (dep, 0); s.muz = (dep + 3, 0)
    geo(s, top=(0, dep + 2, -H), barrel=(dep, dep + 2, 0), body=(dep - 1, -2, dep + 2, 2), under=(dep - 1, dep + 2, 3), back=(0, 0), mat=lm, L=dep + 3)


def crossbow(s, d):
    L = d.get("L", 15); sm = d.get("stockm", "wood"); pm = d.get("prod", "iron"); P = d.get("P", 7)
    s.poly([(0, 1), (L, 1), (L, 3), (5, 3), (3, 6), (0, 6)], sm, grain=sm in WOODS)
    s.rect(4, 0, L - 2, 0, d.get("railm", "iron"))
    px_ = L - 3
    s.line([(px_, 0), (px_ - 2, -P // 2), (px_ - 4, -P)], pm, w=2)
    s.line([(px_, 3), (px_ - 2, 3 + P // 2), (px_ - 4, 3 + P)], pm, w=2)
    if d.get("empty"):
        s.line([(px_ - 4, -P), (px_ - 4, 3 + P)], "bone")
    else:
        s.line([(px_ - 4, -P), (4, 1)], "bone"); s.line([(px_ - 4, 3 + P), (4, 2)], "bone")
    bm = d.get("boltm", "birch")
    for dy in (() if d.get("empty") else d.get("bolts", (0,))):
        s.line([(3, dy - 0), (L + 3, dy)], bm); s.px(L + 4, dy, "silver"); s.px(L + 5, dy, "silver"); s.px(3, dy - 1, "e03a3a")
    s.rect(4, 4, 6, 4, "iron"); s.rect(6, 3, 6, 3, "iron")
    if d.get("mag"):
        s.rect(6, -5, 12, -1, d.get("magm", "darkwood"), grain=True); s.line([(4, -6), (13, -2)], "iron")
    if d.get("crank"):
        s.circ(-2, 3, 2, "iron"); s.line([(-2, 3), (-4, 0)], "iron")
    if d.get("small"):
        pass
    s.rect(L, 1, L, 3, "iron")
    s.grip = (3, 4); s.muz = (L + 5, 0)
    geo(s, top=(4, L, 0), barrel=(L - 6, L, 1), body=(0, 1, L, 3), under=(7, L - 1, 4), back=(0, 2), mat=sm, L=L + 5)


# ------------------------------------------------------------------ staffs
def staff(s, d):
    L = d.get("L", 20); sh = d.get("shaft", "wood"); hd = d.get("head", "orb"); G = d.get("glow", "violet")
    gm = "g:" + G
    tw = d.get("twist")
    s.rect(0, 0, L, 1, sh, grain=sh in WOODS, glint=sh not in WOODS)
    if tw:
        for x in range(1, L, 3): s.px(x, 0, getramp(sh)[3]); s.px(x + 1, 1, getramp(sh)[3])
    s.rect(-1, 0, 0, 1, d.get("capm", "iron"))
    for x in d.get("bands", (L // 3, L - 2)): s.rect(x, -1, x, 2, d.get("bandm", "brass"))
    hx0 = L + 1; cy = 0.5
    if hd == "orb":
        s.line([(L - 1, -1), (L + 1, -3), (L + 3, -3)], d.get("clawm", "iron")); s.line([(L - 1, 2), (L + 1, 4), (L + 3, 4)], d.get("clawm", "iron"))
        s.circ(L + 4, 0.5, 3, gm, style="glow"); s.px(L + 3, -1, "ffffff"); mx = L + 8
    elif hd == "crystal":
        s.poly([(L, -1), (L + 3, -4), (L + 9, 0.5), (L + 3, 5), (L, 2)], d.get("crysm", "crystal")); s.px(L + 3, -1, "ffffff"); s.px(L + 5, 0, "ffffff"); mx = L + 10
    elif hd == "cluster":
        for (x0, y0, x1, y1) in ((L, -4, L + 6, 1), (L + 1, 0, L + 8, 4), (L + 3, -6, L + 5, -1)):
            s.poly([(x0, (y0 + y1) / 2), (x0 + 2, y0), (x1, (y0 + y1) / 2), (x0 + 2, y1)], d.get("crysm", "crystal"))
        mx = L + 9
    elif hd == "fork":
        s.line([(L, 0), (L + 3, -3), (L + 7, -3)], d.get("clawm", "silver")); s.line([(L, 1), (L + 3, 4), (L + 7, 4)], d.get("clawm", "silver"))
        s.line([(L + 2, -2), (L + 4, 0), (L + 3, 1), (L + 6, 3)], gm, style="glow"); mx = L + 8
    elif hd == "skull":
        s.ell(L, -3, L + 7, 4, "bone"); s.px(L + 3, 0, OUT); s.px(L + 5, 0, OUT); s.px(L + 3, 0, GLOW[G][1]); s.px(L + 5, 0, GLOW[G][1])
        s.hl(L + 2, L + 6, 3, OUT); s.px(L + 4, 2, OUT); mx = L + 8
    elif hd == "moon":
        s.ell(L, -5, L + 9, 6, d.get("headm", "silver"), style="round")
        s.ell(L - 2, -6, L + 6, 5, d.get("headm", "silver"), style="round") if False else None
        for y in range(-4, 6):
            for x in range(L - 1, L + 6):
                if ((x - (L + 2)) / 4.2) ** 2 + ((y - 0.5) / 5.2) ** 2 < 1: s.cut(x, y)
        s.circ(L + 5, 0.5, 1, gm, style="glow"); mx = L + 10
    elif hd == "sun":
        s.circ(L + 4, 0.5, 3, "gold", style="round")
        for a in range(8):
            ang = a * math.pi / 4
            s.px(int(round(L + 4 + math.cos(ang) * 5)), int(round(0.5 + math.sin(ang) * 5)), "ffd84a")
        s.px(L + 4, 0, "fffbe0"); mx = L + 9
    elif hd == "flame":
        s.line([(L - 1, -1), (L + 2, -2)], "iron"); s.line([(L - 1, 2), (L + 2, 3)], "iron")
        s.poly([(L + 1, -1), (L + 4, -5), (L + 5, -2), (L + 7, -4), (L + 8, 0.5), (L + 5, 4), (L + 1, 3)], "g:fire", style="glow"); mx = L + 9
    elif hd == "flake":
        cx, cy2 = L + 4, 0
        for dx, dy in ((0, -4), (0, 4), (-4, 0), (4, 0), (-3, -3), (3, 3), (-3, 3), (3, -3)):
            s.line([(cx, cy2), (cx + dx, cy2 + dy)], "ice")
        s.px(cx, cy2, "ffffff"); mx = L + 9
    elif hd == "leaf":
        s.line([(L - 2, 0), (L + 1, -3), (L + 4, -2)], "wood", w=1); s.line([(L - 2, 1), (L + 2, 4)], "wood")
        for (x, y, dx, dy) in ((L + 2, -4, 3, -2), (L + 4, -1, 3, 0), (L + 2, 4, 3, 2), (L - 1, -3, -1, -3)):
            s.poly([(x, y), (x + dx, y + dy - 1), (x + dx + 1, y + dy), (x + 1, y + 1)], "jade")
        s.circ(L + 2, 0.5, 1, gm, style="glow"); mx = L + 7
    elif hd == "star":
        x, y = L + 4, 0.5
        s.poly([(x, y - 4), (x + 1, y - 1), (x + 4, y), (x + 1, y + 1), (x, y + 4), (x - 1, y + 1), (x - 4, y), (x - 1, y - 1)], d.get("headm", "gold"))
        s.px(x, 0, "fffbe0"); mx = L + 9
    elif hd == "cloud":
        for (cx, cy2, r) in ((L + 2, -1, 2), (L + 5, -2, 3), (L + 8, -1, 2)): s.circ(cx, cy2, r, "slate")
        s.line([(L + 4, 1), (L + 3, 3), (L + 5, 3), (L + 4, 6)], "g:gold", style="flat"); mx = L + 10
    elif hd == "phoenix":
        s.circ(L + 3, 0.5, 2, "g:fire", style="glow")
        s.poly([(L + 2, -1), (L - 3, -6), (L + 1, -5), (L - 1, -8), (L + 4, -3)], "orange")
        s.poly([(L + 2, 2), (L - 3, 7), (L + 1, 6), (L - 1, 9), (L + 4, 4)], "red")
        s.poly([(L + 5, -1), (L + 9, 0.5), (L + 5, 2)], "gold"); mx = L + 10
    elif hd == "void":
        s.circ(L + 4, 0.5, 4, "g:void", style="glow"); s.circ(L + 4, 0.5, 2, "obsidian", style="flat"); s.px(L + 3, 0, "b494ff"); mx = L + 9
    elif hd == "rainbow":
        s.poly([(L, 0.5), (L + 4, -3), (L + 8, 0.5), (L + 4, 4)], "white")
        for k, c in enumerate(("ff4a4a", "ffd84a", "4af06a", "3a8aff", "a070ff")): s.px(L + 2 + k, 0 + (k % 2), c)
        mx = L + 9
    elif hd == "eye":
        s.ell(L, -3, L + 7, 4, "obsidian"); s.ell(L + 2, -1, L + 5, 2, "g:magenta", style="glow"); s.px(L + 3, 0, OUT); mx = L + 8
    elif hd == "meteor":
        s.circ(L + 4, 0.5, 4, "stone", style="round")
        for q in ((L + 3, -1), (L + 5, 1), (L + 2, 2), (L + 6, -2)): s.px(q[0], q[1], GLOW["fire"][1])
        s.top(L + 9, -2, GLOW["fire"][2]); mx = L + 9
    elif hd == "comet":
        s.circ(L + 6, 0.5, 2, "g:cyan", style="glow")
        for k in range(4): s.top(L + 3 - k, -1 + k % 2, GLOW["cyan"][2 if k < 2 else 3])
        s.line([(L - 1, 0), (L + 4, 0)], "silver"); mx = L + 9
    elif hd == "rune":
        s.poly([(L, -3), (L + 6, -4), (L + 8, 1), (L + 5, 5), (L, 4)], "stone")
        s.pxs([(L + 3, -1), (L + 4, 0), (L + 3, 1), (L + 4, 2), (L + 5, 0)], GLOW[G][1]); mx = L + 9
    elif hd == "spark":
        s.circ(L + 2, 0.5, 1, "gold", style="round")
        for q in ((L + 5, -2), (L + 6, 2), (L + 4, 4), (L + 4, -4), (L + 7, 0)): s.top(q[0], q[1], GLOW[G][1])
        mx = L + 7
    elif hd == "coil":
        for x in range(L - 6, L + 1, 2): s.rect(x, -1, x, 2, "copper")
        s.line([(L + 1, 0), (L + 6, 0)], "silver"); s.top(L + 7, -1, GLOW[G][0]); s.top(L + 8, 0, GLOW[G][1]); s.top(L + 7, 1, GLOW[G][2]); mx = L + 8
    elif hd == "flask":
        s.rect(L + 1, -1, L + 2, 2, "glass"); s.circ(L + 5, 0.5, 3, "glass", style="round"); s.circ(L + 5, 1.5, 2, gm, style="glow")
        s.top(L + 5, -4, GLOW[G][1]); mx = L + 9
    elif hd == "crown":
        s.rect(L, -2, L + 4, 3, d.get("headm", "gold"))
        for k in range(3): s.poly([(L + k * 2, -2), (L + k * 2 + 1, -5), (L + k * 2 + 2, -2)], d.get("headm", "gold"))
        s.circ(L + 7, 0.5, 2, gm, style="glow"); mx = L + 10
    elif hd == "knot":
        s.ell(L - 2, -3, L + 5, 4, sh, style="round"); s.circ(L + 2, 0.5, 1, gm, style="glow")
        s.poly([(L + 3, -3), (L + 6, -6), (L + 5, -2)], "jade"); mx = L + 6
    else:
        mx = L + 2
    if d.get("gems"):
        s.px(L // 2, 0, d["gems"]); s.px(L // 2 + 4, 1, d["gems"])
    if d.get("vine"):
        for x in range(2, L - 2, 3): s.px(x, -1 + (x % 2) * 3, "3f8a3a")
    if d.get("trail"):
        for k in range(3): s.top(L - 3 - k * 3, -2 - k % 2, GLOW[G][2])
    s.grip = (L // 3, 1); s.muz = (mx, 0)
    geo(s, top=(0, L, 0), barrel=(L - 4, L, 0), body=(0, 0, L, 1), under=(L // 2, L - 2, 2), back=(0, 0), mat=sh, L=mx)
