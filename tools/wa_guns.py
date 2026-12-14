from weapon_art import *

WOODS = {"wood", "darkwood", "redwood", "birch", "oak", "choco"}


def grip_poly(s, x, y, w, h, mat, slant=1, round_=False):
    pts = [(x, y), (x + w - 1, y), (x + w - 1 - slant, y + h - 1), (x - slant, y + h - 1)]
    if round_:
        pts = [(x, y), (x + w - 1, y), (x + w - 1 - slant, y + h - 2), (x + w - 2 - slant, y + h - 1), (x - slant + 1, y + h - 1), (x - slant, y + h - 2)]
    return s.poly(pts, mat, grain=mat in WOODS)


def guard(s, x, y, mat, w=3):
    s.rect(x, y + 1, x + w, y + 1, mat)
    s.rect(x + w, y, x + w, y, mat)
    s.rect(x + 1, y, x + 1, y, "black", style="flat")


def geo(s, **k):
    if not hasattr(s, "g"): s.g = {}
    s.g.update(k)


# ------------------------------------------------------------------ pistols
def semi(s, d):
    L = d.get("L", 11); sh = d.get("sh", 3)
    sl = d.get("slide", "gunmetal"); fr = d.get("frame", sl); gp = d.get("grip", "black")
    gw = d.get("gw", 4); gh = d.get("gh", 5); slant = d.get("slant", 1)
    grip_poly(s, 0, sh, gw, gh, gp, slant)
    if d.get("mag"):
        m = d["mag"]
        s.rect(-slant, sh + gh, gw - 2 - slant, sh + gh + m - 1, fr)
    else:
        s.rect(-slant, sh + gh - 1, gw - 1 - slant, sh + gh - 1, fr)
    s.rect(1, sh, L - 3, sh, fr)
    guard(s, gw, sh + 1, fr)
    s.rect(0, 0, L - 1, sh - 1, sl, glint=True)
    if d.get("front", "bevel") == "bevel": s.cut(L - 1, 0)
    bx = d.get("bx", 0)
    s.rect(L, sh // 2, L + bx, sh // 2, d.get("barrel", "steel"))
    s.rect(1, -1, 1, -1, sl); s.rect(L - 2, -1, L - 2, -1, sl)
    dk = getramp(sl)[3]
    for x in (1, 3): s.vl(x, 0, sh - 2, dk)
    s.hl(L // 2, L // 2 + 1, 1, dk)
    mx = L + bx + 1
    acc = d.get("acc", ())
    if "comp" in acc:
        cm = d.get("compmat", sl)
        s.rect(L + bx + 1, 0, L + bx + 3, sh - 1, cm, glint=True)
        s.px(L + bx + 2, 0, getramp(cm)[3])
        mx = L + bx + 4
    if "light" in acc:
        s.rect(L - 6, sh + 1, L - 2, sh + 1, "black"); s.px(L - 2, sh + 1, "fff8d0")
    if "laser" in acc:
        s.rect(L - 5, sh + 1, L - 2, sh + 1, "black"); s.px(L - 2, sh + 1, "ff3a3a")
    if "rds" in acc:
        s.rect(3, -2, 6, -1, "black"); s.px(6, -2, "ff4a4a"); s.px(3, -2, "8a8c9c")
    if "scope" in acc:
        s.rect(2, -3, 8, -2, "black", glint=True); s.rect(1, -3, 1, -2, "black"); s.rect(9, -4, 9, -1, "black"); s.px(9, -3, "7ae0ff")
        s.rect(4, -1, 4, -1, "black"); s.rect(7, -1, 7, -1, "black")
    if "medal" in acc:
        s.px(gw // 2 - 1, sh + 2, "ffd84a")
    if "check" in acc:
        dg = getramp(gp)[3]
        for yy in range(sh + 1, sh + gh - 1):
            for xx in range(-1, gw):
                if (xx + yy) % 2 == 0 and (xx, yy) != (gw // 2 - 1, sh + 2): s.px(xx - (yy - sh) * slant // gh, yy, dg)
    if d.get("de"):
        for q in ((L - 1, 0), (L - 2, 0), (L - 1, 1), (L - 3, 0)): s.cut(q[0], q[1])
        s.rect(2, -1, L - 4, -1, sl); s.cut(4, -1); s.cut(7, -1)
        s.hl(L - 7, L - 3, 2, getramp(sl)[3]); s.hl(L - 7, L - 4, 1, getramp(sl)[1])
        s.px(L - 1, 2, OUT)
    s.grip = (gw // 2 - 1, sh + 2); s.muz = (mx, sh // 2)
    geo(s, top=(0, L - 1, 0), barrel=(L - 3, L + bx, sh // 2), body=(0, 0, L - 1, sh - 1), under=(gw + 4, L - 3, sh + 1), back=(0, 1), mat=sl, L=L)


def revolver(s, d):
    bl = d.get("bl", 6); big = d.get("big", 0)
    fr = d.get("frame", "gunmetal"); cy = d.get("cyl", fr); gp = d.get("grip", "wood"); br = d.get("barrel", fr)
    ch = 4 + big
    gx = 1
    s.poly([(gx, ch), (gx + 3 + big, ch), (gx + 2 + big, ch + 3), (gx + 1 + big, ch + 5 + big), (gx - 2, ch + 5 + big), (gx - 2, ch + 3)], gp, grain=gp in WOODS)
    if d.get("medal"): s.px(gx, ch + 2, "ffd84a")
    s.rect(1, -1, 9 + big, ch - 1, fr)
    s.poly([(0, 0), (1, -3 - big), (2, -3 - big), (2, 0)], fr)
    s.rect(3, 0, 8 + big, ch - 1, cy, glint=True)
    dkc = getramp(cy)[3]
    for x in range(4, 8 + big, 2): s.vl(x, 1, ch - 2, dkc)
    bt = 2 + big
    s.rect(10 + big, 0, 9 + big + bl, bt - 1, br, glint=True)
    if d.get("rib"): s.rect(10 + big, -1, 9 + big + bl, -1, br)
    if big: s.rect(8 + big + bl, 0, 9 + big + bl, bt - 1, br); s.px(9 + big + bl, bt // 2, OUT)
    if bl > 3: s.rect(10 + big, bt, 10 + big + min(bl - 2, 4), bt, br)
    s.rect(8 + big + bl, -1 - (1 if d.get("rib") else 0), 8 + big + bl, -1 - (1 if d.get("rib") else 0), fr)
    s.rect(5, ch + 1, 8, ch + 1, fr); s.rect(8, ch, 8, ch, fr); s.rect(5, ch, 5, ch, "black", style="flat")
    s.grip = (gx, ch + 2); s.muz = (10 + big + bl, bt // 2)
    geo(s, top=(1, 9 + big + bl, -1), barrel=(10 + big, 9 + big + bl, bt // 2), body=(1, -1, 9 + big, ch - 1), under=(10 + big, 9 + big + bl, bt), back=(1, 0), mat=fr, L=10 + big + bl)


def derringer(s, d):
    fr = d.get("frame", "silver"); gp = d.get("grip", "pearl"); bl = d.get("bl", 6)
    s.poly([(0, 5), (3, 5), (2, 8), (-1, 9), (-2, 8), (-1, 6)], gp, grain=gp in WOODS)
    s.rect(0, -1, 4, 5, fr, glint=True)
    s.rect(5, 0, 4 + bl, 1, fr, glint=True); s.rect(5, 3, 4 + bl, 4, fr, glint=True)
    for x in range(5, 5 + bl): s.cut(x, 2)
    s.rect(4 + bl, -1, 4 + bl, 1, fr); s.rect(4 + bl, 3, 4 + bl, 5, fr)
    s.px(4 + bl, 0, OUT); s.px(4 + bl, 4, OUT)
    s.poly([(0, -1), (0, -3), (2, -3), (2, -1)], fr)
    s.rect(4, 6, 4, 6, fr); s.px(2, 1, "ffd84a")
    s.grip = (1, 6); s.muz = (5 + bl, 2)
    geo(s, top=(0, 4 + bl, 0), barrel=(5, 4 + bl, 2), body=(0, -1, 4, 5), under=(5, 4 + bl, 6), back=(0, 1), mat=fr, L=5 + bl)


def flintlock(s, d):
    wd = d.get("wood", "redwood"); mt = d.get("metal", "brass"); bl = d.get("bl", 11); br = d.get("barrel", "iron")
    s.poly([(4, 1), (5 + bl - 3, 1), (5 + bl - 3, 3), (6, 3), (4, 5), (1, 9), (-2, 9), (-2, 7), (1, 3)], wd, grain=True)
    s.rect(-2, 8, 0, 9, mt)
    s.rect(4, 0, 4 + bl, 1, br, glint=True)
    s.rect(3 + bl, -1, 5 + bl, 2, br)
    s.px(5 + bl, 0, OUT); s.px(5 + bl, 1, OUT)
    s.rect(6, 2, 4 + bl - 2, 2, mt)
    s.poly([(2, -1), (3, -3), (4, -3), (4, -1)], "iron")
    s.rect(3, 0, 5, 1, mt)
    s.rect(4, 5, 6, 5, mt); s.rect(6, 4, 6, 4, mt)
    if d.get("silver"): s.rect(8, 0, 9, 1, "silver"); s.rect(13, 0, 14, 1, "silver")
    s.grip = (0, 6); s.muz = (6 + bl, 0)
    geo(s, top=(4, 4 + bl, 0), barrel=(6, 4 + bl, 0), body=(1, 1, 8, 4), under=(6, 2 + bl, 3), back=(0, 3), mat=br, L=6 + bl)


def flare(s, d):
    b = d.get("body", "toyorange"); s.rect(0, 0, 7, 3, b, glint=True)
    grip_poly(s, 0, 4, 4, 5, b, 1, round_=True)
    s.rect(7, -1, 12, 4, b, glint=True); s.rect(12, -1, 12, 4, getramp(b)[3])
    s.rect(11, 0, 12, 3, "black", style="flat"); s.px(12, 1, "ffd84a"); s.px(12, 2, "ff8a2a")
    s.rect(-1, -2, 1, -1, "black")
    guard(s, 4, 4, "black")
    s.vl(7, -1, 4, getramp(b)[3])
    s.hl(1, 3, 6, "fff2d0")
    s.grip = (1, 6); s.muz = (13, 1)
    geo(s, top=(0, 12, -1), barrel=(8, 12, 1), body=(0, 0, 7, 3), under=(8, 12, 5), back=(0, 1), mat=b, L=13)


def nailgun(s, d):
    b = d.get("body", "toyyellow"); n = d.get("nose", "black")
    s.rect(2, 0, 11, 4, b, glint=True)
    s.rect(12, 1, 15, 3, n); s.rect(16, 2, 16, 2, "silver")
    s.poly([(3, 5), (7, 5), (6, 10), (2, 10)], "black")
    s.rect(7, 5, 8, 5, b)
    for k in range(4): s.rect(10 + k - 1, 5 + k, 11 + k - 1, 5 + k, "silver")
    s.hl(2, 11, 2, getramp(b)[3])
    s.px(4, 1, "1b1424"); s.px(6, 1, "1b1424")
    if d.get("hose"):
        s.line([(2, 9), (-1, 10), (-3, 8), (-4, 5)], "rubber", w=2)
        s.rect(1, 8, 2, 9, "brass")
    s.grip = (4, 7); s.muz = (17, 2)
    geo(s, top=(2, 15, 0), barrel=(12, 16, 2), body=(2, 0, 11, 4), under=(12, 15, 4), back=(2, 1), mat=b, L=17)


def peashooter(s, d):
    s.ell(2, -1, 15, 5, "green")
    s.rect(14, 0, 16, 4, "green"); s.ell(15, 0, 18, 4, "toygreen")
    s.px(17, 2, "1b1424"); s.px(16, 2, "2c7c26")
    for k, x in enumerate((5, 8, 11)): s.circ(x, 1, 1, "lime")
    s.poly([(0, 2), (-3, -1), (-4, 1), (-3, 4), (0, 3)], "toygreen")
    s.line([(4, 5), (3, 7), (2, 10)], "toygreen", w=2)
    s.poly([(5, 6), (8, 8), (6, 9)], "green")
    s.grip = (3, 7); s.muz = (19, 2)
    geo(s, top=(3, 15, -1), barrel=(14, 18, 2), body=(2, -1, 15, 5), under=(8, 15, 5), back=(1, 1), mat="green", L=19)


def waterpistol(s, d):
    b = d.get("body", "toyorange"); t = d.get("tank", "toyblue")
    s.rect(1, 1, 12, 4, b, glint=True)
    s.rect(13, 2, 15, 3, b); s.rect(16, 2, 16, 3, "toyyellow")
    s.ell(2, -4, 10, 1, "glass")
    s.rect(4, -1, 8, 0, "g:blue", style="flat"); s.px(5, -2, "ffffff")
    grip_poly(s, 1, 5, 4, 5, t, 1, round_=True)
    for y in (6, 8): s.hl(0, 3, y, getramp(t)[3])
    s.rect(6, 5, 9, 6, b); s.px(6, 5, "toyyellow" if False else "fff2a0")
    s.rect(5, 5, 5, 6, "toyyellow")
    s.grip = (2, 7); s.muz = (17, 2)
    geo(s, top=(1, 15, 1), barrel=(13, 16, 2), body=(1, 1, 12, 4), under=(10, 15, 5), back=(1, 2), mat=b, L=17)


def toyblaster(s, d):
    b = d.get("body", "toyblue"); a = d.get("acc", "toyorange")
    s.rect(1, 0, 12, 4, b, glint=True)
    s.rect(2, -2, 7, -1, a); s.rect(8, -1, 8, -1, a)
    s.rect(13, 1, 15, 3, a)
    s.rect(16, 1, 18, 3, "toyblue"); s.rect(18, 1, 19, 3, "toyorange"); s.px(19, 2, "ffd0a0")
    grip_poly(s, 1, 5, 4, 5, "toyyellow", 1, round_=True)
    guard(s, 5, 5, a)
    s.hl(9, 12, 2, getramp(b)[3]); s.px(10, 1, "ffffff")
    s.grip = (2, 7); s.muz = (20, 2)
    geo(s, top=(1, 15, 0), barrel=(13, 19, 2), body=(1, 0, 12, 4), under=(9, 15, 5), back=(1, 1), mat=b, L=20)


def dartgun(s, d):
    b = d.get("body", "tox")
    s.rect(0, 0, 8, 3, b, glint=True)
    s.rect(9, 1, 16, 2, "gunmetal", glint=True)
    s.rect(9, 3, 13, 4, "silver"); s.px(13, 3, "8c98a8")
    s.rect(17, 1, 18, 2, "khaki"); s.rect(19, 1, 20, 2, "silver"); s.px(21, 1, "e0e8f0")
    s.px(18, 0, "ffd84a"); s.px(18, 3, "ffd84a")
    s.rect(2, -3, 5, -1, "glass"); s.rect(3, -2, 4, -1, "g:poison", style="flat"); s.rect(2, -4, 5, -4, "black")
    grip_poly(s, 0, 4, 4, 5, "black", 1)
    guard(s, 4, 4, b)
    s.grip = (1, 6); s.muz = (21, 1)
    geo(s, top=(0, 16, 0), barrel=(9, 16, 1), body=(0, 0, 8, 3), under=(9, 13, 5), back=(0, 1), mat=b, L=21)


def stungun(s, d):
    b = d.get("body", "toyyellow")
    s.poly([(0, 0), (10, 0), (12, 2), (12, 4), (0, 4)], b, glint=True)
    s.rect(13, 1, 14, 1, "silver"); s.rect(13, 3, 14, 3, "silver")
    s.top(15, 1, GLOW["shock"][1]); s.top(15, 2, GLOW["shock"][2]); s.top(15, 3, GLOW["shock"][1])
    grip_poly(s, 1, 5, 4, 5, "black", 1, round_=True)
    guard(s, 5, 5, "black")
    s.hl(2, 9, 2, "1b1424"); s.px(3, 2, GLOW["shock"][2]); s.px(5, 2, GLOW["shock"][2]); s.px(7, 2, "3a3b46")
    s.grip = (2, 7); s.muz = (16, 2)
    geo(s, top=(0, 10, 0), barrel=(12, 14, 2), body=(0, 0, 11, 4), under=(8, 12, 5), back=(0, 1), mat=b, L=16)


def energy_pistol(s, d):
    b = d.get("body", "white"); gl = d.get("glow", "cyan"); kind = d.get("kind", "plasma")
    if kind == "plasma":
        s.poly([(0, 1), (2, -1), (9, -1), (11, 1), (11, 4), (0, 4)], b, glint=True)
        s.rect(12, 1, 15, 3, "gunmetal")
        s.rect(16, 0, 17, 4, b); s.rect(17, 1, 17, 3, "g:" + gl, style="flat")
        s.circ(5, 1, 2, "g:" + gl, style="glow")
        s.hl(12, 15, 1, getramp("gunmetal")[3])
    else:
        s.poly([(0, 0), (12, 0), (14, 2), (12, 4), (0, 4)], b, glint=True)
        s.rect(15, 1, 16, 3, "black"); s.rect(17, 2, 17, 2, "g:" + gl)
        for x in (4, 7, 10): s.rect(x, -2, x, -1, b)
        s.hl(2, 10, 2, GLOW[gl][2]); s.px(12, 2, GLOW[gl][1])
    grip_poly(s, 1, 5, 4, 5, d.get("grip", "gunmetal"), 1, round_=True)
    s.rect(1, 6, 1, 8, "g:" + gl, style="flat") if kind == "laser" else None
    guard(s, 5, 5, b)
    s.grip = (2, 7); s.muz = (18, 2)
    geo(s, top=(0, 15, -1), barrel=(12, 17, 2), body=(0, -1, 11, 4), under=(9, 13, 5), back=(0, 1), mat=b, L=18)


def coinflipper(s, d):
    s.rect(0, 0, 10, 4, "gold", glint=True)
    s.rect(11, 1, 14, 3, "brass", glint=True); s.px(14, 2, OUT)
    s.circ(5, -2, 2, "gold", style="round"); s.px(5, -2, "a86a1a"); s.px(4, -3, "fffbe0")
    s.rect(3, -1, 7, -1, "black", style="flat")
    grip_poly(s, 0, 5, 4, 5, "maroon", 1, round_=True)
    s.px(1, 7, "ffd84a")
    guard(s, 4, 5, "brass")
    s.hl(1, 9, 2, "a86a1a")
    s.grip = (1, 7); s.muz = (15, 2)
    geo(s, top=(0, 14, 0), barrel=(11, 14, 2), body=(0, 0, 10, 4), under=(8, 14, 5), back=(0, 1), mat="gold", L=15)


def minicannon(s, d):
    s.poly([(2, -1), (12, 0), (12, 4), (2, 5)], "black", glint=True)
    s.rect(12, -1, 14, 5, "black"); s.rect(13, 0, 14, 4, "iron"); s.rect(14, 1, 14, 3, "black", style="flat")
    for x in (4, 9): s.rect(x, -1, x, 5, "brass")
    s.circ(1, 2, 2, "black")
    s.line([(0, 0), (-1, -2), (0, -3)], "khaki"); s.top(0, -4, GLOW["fire"][1])
    s.poly([(3, 5), (7, 5), (6, 10), (2, 10)], "wood", grain=True)
    s.grip = (4, 7); s.muz = (15, 2)
    geo(s, top=(2, 14, -1), barrel=(12, 14, 2), body=(2, -1, 12, 5), under=(8, 12, 5), back=(1, 1), mat="black", L=15)


def cardshark(s, d):
    s.rect(0, 0, 11, 3, "black", glint=True)
    s.rect(12, 1, 14, 2, "gold")
    s.rect(4, -5, 8, -1, "white")
    s.px(6, -3, "e03a3a"); s.px(5, -4, "e03a3a"); s.px(7, -4, "e03a3a"); s.px(6, -2, "e03a3a")
    s.rect(3, -1, 9, -1, "crimson")
    s.hl(1, 10, 3, "crimson")
    grip_poly(s, 0, 4, 4, 5, "crimson", 1, round_=True)
    s.px(1, 6, "ffd84a")
    guard(s, 4, 4, "gold")
    s.grip = (1, 6); s.muz = (15, 1)
    geo(s, top=(0, 14, 0), barrel=(12, 14, 1), body=(0, 0, 11, 3), under=(8, 13, 4), back=(0, 1), mat="black", L=15)


def pacifier(s, d):
    s.rect(0, 0, 12, 4, "sky", glint=True)
    s.rect(13, 1, 14, 3, "white")
    s.ell(15, -2, 18, 6, "pink"); s.ell(16, 0, 17, 4, "candy")
    s.circ(20, 2, 2, "pink", style="round"); s.px(20, 2, "1b1424")
    grip_poly(s, 0, 5, 4, 5, "white", 1, round_=True)
    guard(s, 4, 5, "white")
    s.px(3, 1, "ffd8ec"); s.px(7, 1, "ffd8ec"); s.px(5, 2, "ffffff")
    s.grip = (1, 7); s.muz = (21, 2)
    geo(s, top=(0, 14, 0), barrel=(13, 14, 2), body=(0, 0, 12, 4), under=(8, 13, 5), back=(0, 1), mat="sky", L=21)


# ------------------------------------------------------------------ modifiers
def apply_element(s, el, d):
    if not el or not hasattr(s, "g"): return
    g = s.g
    x0, x1, ty = g["top"]
    bx0, bx1, by = g["barrel"]
    L = g["L"]
    if el == 1:  # fire: heat vents, flame decal, fuel cell
        bx, by0, bx1b, by1 = g["body"]
        my = (by0 + by1) // 2
        for x in range(bx + 4, bx1b - 1, 2): s.px(x, my, GLOW["fire"][1]); s.px(x, my + 1, GLOW["fire"][2])
        fx, fy = g["back"]
        s.px(fx + 1, by1, "ffd84a"); s.px(fx + 2, by1, "ff8a24"); s.px(fx + 2, by1 - 1, "ffd84a"); s.px(fx + 3, by1, "ff5a1a")
        ux0, ux1, uy = g["under"]
        if ux1 - ux0 >= 3:
            s.rect(ux0, uy, ux0 + 3, uy + 1, "red", glint=True); s.px(ux0, uy, "ffd84a")
        s.rect(bx1, by - 1, bx1, by + 1, "char"); s.px(bx1, by, GLOW["fire"][1])
    elif el == 2:  # ice: crystal growth, icicle, frost
        for k, x in enumerate((x0 + (x1 - x0) // 4, x0 + (x1 - x0) * 2 // 3)):
            h = 3 if k == 0 else 2
            s.poly([(x - 1, ty), (x, ty - h), (x + 1, ty - h + 1), (x + 2, ty)], "ice")
        s.rect(bx1 - 1, by + 1, bx1 - 1, by + 3, "ice"); s.px(bx1 - 1, by + 3, "ffffff")
        bx, by0, bx1b, by1 = g["body"]
        for x in range(bx + 1, bx1b, 3): s.px(x, by0, "ffffff")
    elif el == 3:  # poison: vial, drips
        vx = x0 + (x1 - x0) // 3
        s.rect(vx, ty - 4, vx + 2, ty - 1, "glass"); s.rect(vx, ty - 2, vx + 2, ty - 1, "g:poison", style="flat"); s.rect(vx, ty - 5, vx + 2, ty - 5, "black")
        s.px(vx, ty - 4, "ffffff")
        s.rect(bx1 - 2, by + 1, bx1 - 2, by + 2, "g:poison", style="flat")
        bx, by0, bx1b, by1 = g["body"]
        s.px(bx + 2, by1, GLOW["poison"][2]); s.px(bx + 3, by1, GLOW["poison"][1])
    elif el == 4:  # shock: coils, arc, bolt decal
        for x in range(bx0, bx1 + 1, 2):
            s.rect(x, by - 1, x, by + 1, "copper")
        s.top(bx1 + 1, by - 1, GLOW["shock"][1]); s.top(bx1 + 2, by, GLOW["shock"][2])
        bx, by0, bx1b, by1 = g["body"]
        my = (by0 + by1) // 2
        for i, (dx, dy) in enumerate(((2, -1), (3, -1), (3, 0), (4, 0), (4, 1))):
            s.px(bx + dx + 1, my + dy, GLOW["shock"][1] if i % 2 else "fff08a")


# ------------------------------------------------------------------ long guns
def longgun(s, d):
    sl = d.get("sl", 6); rl = d.get("rl", 8); rh = d.get("rh", 4); hl = d.get("hl", 6); bl = d.get("bl", 4); bt = d.get("bt", 1)
    m1 = d.get("rcv", "gunmetal"); m2 = d.get("hgm", m1); sm = d.get("stockm", m1); gm = d.get("gripm", "black"); bm = d.get("barrel", "steel")
    mm = d.get("magm", m1)
    by = d.get("by", 1)
    X0 = sl; X1 = sl + rl - 1
    H0 = X1 + 1; H1 = H0 + hl - 1
    B0 = H1 + 1; B1 = B0 + bl - 1
    st = d.get("stock", "solid")
    # stock
    if st == "solid":
        s.poly([(X0, 0), (0, 0), (0, rh + 2), (2, rh + 2), (X0, rh - 1)], sm, grain=sm in WOODS)
        s.rect(0, 0, 1, rh + 2, d.get("padm", "black"))
    elif st == "classic":
        s.poly([(X0, 0), (0, 1), (0, rh + 3), (2, rh + 3), (X0 - 2, rh + 1), (X0 + 2, rh + 1), (X0 + 2, rh - 1)], sm, grain=sm in WOODS)
        s.rect(0, 1, 0, rh + 3, d.get("padm", "darkwood"))
    elif st == "thumb":
        s.poly([(X0, 0), (0, 0), (0, rh + 3), (3, rh + 3), (X0, rh + 2)], sm, grain=sm in WOODS)
        for y in range(rh - 1, rh + 1):
            for x in range(X0 - 4, X0 - 1): s.cut(x, y)
        s.rect(0, 0, 1, rh + 3, "black")
    elif st == "wire":
        s.line([(X0, 1), (1, 1), (0, 2), (0, rh + 1), (X0, rh - 1)], sm)
        s.rect(0, 1, 0, rh + 1, sm)
    elif st == "skel":
        s.poly([(X0, 0), (0, 0), (0, rh + 2), (X0, rh)], sm)
        for y in range(2, rh + 1):
            for x in range(3, X0 - 1):
                if y < rh + (x - X0) * 2 // X0 + 1: s.cut(x, y)
    elif st == "pad":
        s.rect(X0 - 3, 1, X0 - 1, rh - 1, sm); s.rect(X0 - 4, 0, X0 - 4, rh, "black")
    elif st == "fold":
        s.rect(X0 + 1, rh, X0 + rl - 2, rh, sm)
    elif st == "musket":
        s.poly([(X0, 0), (0, 2), (0, rh + 4), (2, rh + 4), (X0 - 1, rh + 1), (X1 + hl, rh), (X1 + hl, 1), (X0, 1)], sm, grain=True)
        s.rect(0, 2, 0, rh + 4, "brass")
    # receiver
    rs = d.get("rshape", "box")
    if rs == "box":
        s.rect(X0, 0, X1, rh - 1, m1, glint=True)
    elif rs == "slope":
        s.poly([(X0, 1), (X0 + 2, 0), (X1, 0), (X1, rh - 1), (X0, rh - 1)], m1, glint=True)
    elif rs == "round":
        s.rect(X0, 0, X1, rh - 1, m1, glint=True); s.cut(X0, 0); s.cut(X1, 0)
    elif rs == "tall":
        s.rect(X0, -1, X1, rh - 1, m1, glint=True)
    # grip
    gx = X0 + d.get("gx", 1)
    if d.get("grip", True):
        grip_poly(s, gx, rh, 3, d.get("gh", 4), gm, 1)
        guard(s, gx + 3, rh, d.get("guardm", m1))
    # magazine
    mt = d.get("mag", "box"); mx = X0 + d.get("mx", rl - 4); ml = d.get("ml", 4)
    if mt == "box":
        s.rect(mx, rh, mx + 2, rh + ml - 1, mm)
        s.hl(mx, mx + 2, rh + ml - 1, getramp(mm)[3])
    elif mt == "curved":
        s.poly([(mx, rh), (mx + 2, rh), (mx + 4, rh + ml - 2), (mx + 4, rh + ml), (mx + 2, rh + ml), (mx, rh + 2)], mm)
    elif mt == "drum":
        r = d.get("dr", 3)
        s.circ(mx + 1, rh + r - 1, r, mm)
        s.circ(mx + 1, rh + r - 1, max(1, r - 2), getramp(mm)[1:] + (getramp(mm)[3],), style="flat")
    elif mt == "top":
        s.rect(X0, -2, X1 - 1, -1, mm, glint=True)
    elif mt == "pan":
        s.ell(X0 + 1, -3, X1 - 1, -1, mm)
    elif mt == "side":
        s.rect(mx, rh, mx + 1, rh + ml, mm)
    elif mt == "grip":
        gh_ = d.get("gh", 4)
        s.rect(gx - 1, rh + gh_, gx + 1, rh + gh_ + ml - 1, mm)
    elif mt == "honey":
        cx, cy = mx + 1, rh + 2
        s.poly([(cx - 2, cy - 3), (cx + 2, cy - 3), (cx + 4, cy), (cx + 2, cy + 3), (cx - 2, cy + 3), (cx - 4, cy)], "yellow")
        for q in ((cx - 1, cy - 1), (cx + 1, cy - 1), (cx, cy + 1), (cx - 2, cy + 1), (cx + 2, cy + 1)): s.px(q[0], q[1], "a8720e")
    # handguard
    hs = d.get("hg", "box")
    hy0 = d.get("hy0", 0); hy1 = d.get("hy1", rh - 1)
    if hs == "box":
        s.rect(H0, hy0, H1, hy1, m2, glint=True, grain=m2 in WOODS)
    elif hs == "vent":
        s.rect(H0, hy0, H1, hy1, m2, glint=True)
        for x in range(H0 + 1, H1, 2): s.px(x, (hy0 + hy1) // 2, OUT)
    elif hs == "taper":
        s.poly([(H0, hy0), (H1, hy0 + 1), (H1, hy1 - 1), (H0, hy1)], m2, glint=True, grain=m2 in WOODS)
    elif hs == "rail":
        s.rect(H0, hy0, H1, hy1, m2)
        for x in range(H0, H1 + 1, 2): s.rect(x, hy0 - 1, x, hy0 - 1, m2)
    elif hs == "shroud":
        s.rect(H0, hy0, H1, hy1, m2, glint=True)
        for x in range(H0 + 1, H1, 3): s.px(x, hy0 + 1, OUT); s.px(x + 1, hy0 + 1, OUT)
    elif hs == "pump":
        ty_ = by + bt * (2 if d.get("dbl") else 1) + (1 if d.get("dbl") else 0)
        s.rect(H0, ty_, B1 - 2, ty_, d.get("tubem", "gunmetal"))
        pl = d.get("pl", 5); px0 = H0 + d.get("pumpx", 1); pm = d.get("pumpm", "wood")
        s.rect(px0, ty_ - 1, px0 + pl - 1, ty_ + 1, pm, grain=pm in WOODS)
        for x in range(px0 + 1, px0 + pl - 1, 2): s.vl(x, ty_, ty_ + 1, getramp(pm)[3])
    elif hs == "fore":
        ty_ = by + bt * (2 if d.get("dbl") else 1) + (1 if d.get("dbl") else 0)
        s.poly([(H0, ty_ - 1), (H0 + hl - 1, ty_ - 1), (H0 + hl - 2, ty_ + 1), (H0, ty_ + 1)], d.get("pumpm", "wood"), grain=True)
    elif hs == "none":
        pass
    # barrel
    bb = d.get("bb", H0 if hs in ("none", "pump", "fore") else B0)
    s.rect(bb, by, B1, by + bt - 1, bm, glint=True)
    if d.get("dbl"):
        s.rect(bb, by + bt + 1, B1, by + 2 * bt, bm, glint=True)
        for x in range(bb + 1, B1 + 1): s.cut(x, by + bt)
    mx_ = B1 + 1
    mz = d.get("muzzle", "none")
    if mz == "brake":
        s.rect(B1 + 1, by - 1, B1 + 3, by + bt, d.get("mzm", "black")); s.px(B1 + 2, by - 1, OUT); s.px(B1 + 2, by + bt, OUT); mx_ = B1 + 4
    elif mz == "supp":
        sln = d.get("supl", 6)
        s.rect(B1 + 1, by - 1, B1 + sln, by + bt, d.get("mzm", "black"), glint=True); mx_ = B1 + sln + 1
    elif mz == "flash":
        s.rect(B1 + 1, by, B1 + 2, by + bt - 1, "black"); s.px(B1 + 2, by, OUT) if bt > 1 else None; mx_ = B1 + 3
    elif mz == "bell":
        s.poly([(B1 + 1, by), (B1 + 4, by - 2), (B1 + 4, by + bt + 1), (B1 + 1, by + bt - 1)], bm); s.vl(B1 + 4, by - 1, by + bt, OUT); mx_ = B1 + 5
    elif mz == "crown":
        s.rect(B1, by - 1 if bt > 1 else by, B1, by + bt, bm); mx_ = B1 + 1
    elif mz == "comp":
        s.rect(B1 + 1, by - 1, B1 + 2, by + bt, d.get("mzm", "gunmetal")); mx_ = B1 + 3
    elif mz == "sting":
        s.poly([(B1 + 1, by - 1), (B1 + 5, by), (B1 + 1, by + bt)], d.get("mzm", "black")); mx_ = B1 + 5
    elif mz == "dragon":
        dm = d.get("mzm", "red"); x = B1 + 1; yt = by - 2; yb = by + bt * (2 if d.get("dbl") else 1) + 1
        s.poly([(x, yt), (x + 4, yt), (x + 7, yt + 2), (x + 4, by + 1), (x, by + 1)], dm, glint=True)
        s.poly([(x, by + 2), (x + 4, by + 2), (x + 6, yb + 1), (x, yb)], dm)
        s.px(x + 3, yt + 1, "ffd84a"); s.poly([(x + 1, yt), (x - 2, yt - 3), (x + 2, yt - 1)], d.get("hornm", "bone"))
        s.px(x + 6, yt + 2, "ffffff"); s.px(x + 5, yb, "ffffff")
        s.top(x + 6, by + 1, GLOW[d.get("glow", "fire")][1]); s.top(x + 7, by + 1, GLOW[d.get("glow", "fire")][2])
        mx_ = x + 7
    elif mz == "spring":
        for k in range(4): s.rect(B1 + 1 + k, by - 1 + (k % 2) * (bt + 1), B1 + 1 + k, by - 1 + (k % 2) * (bt + 1), "silver")
        s.rect(B1 + 1, by, B1 + 4, by + bt - 1, "g:pink", style="flat"); mx_ = B1 + 5
    elif mz == "star":
        x = B1 + 2; y = by + (bt - 1) / 2
        s.poly([(x, y - 3), (x + 1, y - 1), (x + 3, y), (x + 1, y + 1), (x, y + 3), (x - 1, y + 1), (x - 3, y), (x - 1, y - 1)], "gold")
        s.px(int(x), int(round(y)), "fffbe0"); mx_ = B1 + 5
    elif mz == "cone":
        s.poly([(B1 + 1, by), (B1 + 6, by - 3), (B1 + 6, by + bt + 2), (B1 + 1, by + bt - 1)], d.get("mzm", "pink"))
        for k, c in enumerate(("ffd84a", "4af06a", "3a8aff", "ff5ad4")): s.top(B1 + 7 + (k % 2), by - 3 + k * 2, c)
        mx_ = B1 + 7
    elif mz == "skull":
        x = B1 + 1
        s.ell(x, by - 2, x + 5, by + bt + 2, "bone"); s.px(x + 2, by - 1 + 1, OUT); s.px(x + 4, by - 1 + 1, OUT)
        s.px(x + 2, by + 1, GLOW["red"][2]); s.px(x + 4, by + 1, GLOW["red"][2]); s.hl(x + 1, x + 4, by + bt + 1, OUT)
        mx_ = x + 6
    elif mz == "hydra":
        for k, dy in enumerate((-3, 0, 3)):
            x = B1 + 1
            s.line([(x - 2, by), (x + 2, by + dy), (x + 5, by + dy)], d.get("mzm", "jade"), w=2)
            s.px(x + 4, by + dy, "e03a3a"); s.top(x + 6, by + dy, "ff6a6a") if False else None
        mx_ = B1 + 7
    elif mz == "blades":
        s.rect(B1 + 1, by, B1 + 12, by + bt - 1, "steel", glint=True)
        for x in range(B1 + 1, B1 + 13, 2): s.px(x, by - 1, "silver"); s.px(x, by + bt, "silver")
        mx_ = B1 + 13
    elif mz == "emitter":
        s.rect(B1 + 1, by - 1, B1 + 1, by + bt, d.get("mzm", "gunmetal")); s.top(B1 + 2, by, GLOW[d.get("glow", "cyan")][1]); mx_ = B1 + 2
    # optics
    op = d.get("optic", "iron")
    if op == "iron":
        s.rect(B1 - 1 if hs != "none" else B1 - 1, by - 1 - (1 if by > 0 else 0), B1 - 1, by - 1, bm)
        s.rect(X0 + 1, -1, X0 + 1, -1, m1)
    elif op == "rds":
        s.rect(X0 + 2, -2, X0 + 5, -1, "black"); s.px(X0 + 5, -2, "ff4a4a"); s.px(X0 + 2, -2, "8a8c9c")
    elif op == "holo":
        s.rect(X0 + 2, -3, X0 + 6, -1, "black"); s.cut(X0 + 4, -2); s.cut(X0 + 5, -2); s.px(X0 + 4, -2, "ff6a6a")
    elif op in ("scope", "lscope", "xscope"):
        L2 = {"scope": 7, "lscope": 10, "xscope": 13}[op]
        sx0 = X0 + d.get("ox", 1); sy = -3 if op != "xscope" else -4
        sm2 = d.get("scopem", "black")
        s.rect(sx0, sy, sx0 + L2 - 1, sy + 1, sm2, glint=True)
        s.rect(sx0 - 1, sy - 1, sx0, sy + 2, sm2); s.rect(sx0 + L2 - 1, sy - 1 if op != "scope" else sy, sx0 + L2, sy + 2 if op != "scope" else sy + 1, sm2)
        s.px(sx0 + L2, sy, "7ae0ff"); s.px(sx0 + L2, sy + 1, "3a90d8")
        if op != "scope": s.rect(sx0 + L2 // 2, sy - 2, sx0 + L2 // 2 + 1, sy - 1, sm2)
        for x in (sx0 + 2, sx0 + L2 - 3): s.rect(x, sy + 2, x, -1, sm2)
    elif op == "carry":
        s.rect(X0 + 1, -3, X1 - 1, -3, m1); s.rect(X0 + 1, -2, X0 + 2, -1, m1); s.rect(X1 - 2, -2, X1 - 1, -1, m1)
        s.rect(B1 - 2, by - 3, B1 - 2, by - 1, bm)
    # extras
    ex = d.get("ex", ())
    if "bipod" in ex:
        bx_ = H1 - 1
        s.line([(bx_, hy1 + 1), (bx_ - 3, hy1 + 5)], "black"); s.line([(bx_ + 1, hy1 + 1), (bx_ + 3, hy1 + 5)], "black")
    if "bipodf" in ex:
        s.rect(H0 + 1, hy1 + 1, H1 - 1, hy1 + 1, "black")
    if "fgrip" in ex:
        s.rect(H0 + 2, hy1 + 1, H0 + 3, hy1 + 4, "black")
    if "light" in ex:
        s.rect(H1 - 4, hy1 + 1, H1 - 1, hy1 + 1, "black"); s.px(H1 - 1, hy1 + 1, "fff8d0")
    if "laser" in ex:
        s.rect(H1 - 3, hy1 + 1, H1 - 1, hy1 + 1, "black"); s.px(H1 - 1, hy1 + 1, "ff3a3a")
    if "bolt" in ex:
        bxk = X1 - 2
        s.rect(bxk, rh - 1, bxk, rh, "steel"); s.rect(bxk + 1, rh + 1, bxk + 1, rh + 1, "steel")
    if "lever" in ex:
        s.line([(gx + 3, rh), (gx + 6, rh + 2), (gx + 6, rh + 3), (gx + 2, rh + 4)], d.get("leverm", "brass"))
    if "bayonet" in ex:
        s.poly([(B1 - 2, by + bt), (B1 + 6, by + bt), (B1 + 8, by + bt + 1), (B1 - 2, by + bt + 1)], "steel")
    if "sling" in ex:
        s.line([(3, rh + 2), (X0 + 4, rh + 5), (H1 - 2, hy1 + 2)], d.get("slingm", "leather"))
    if "tape" in ex:
        for x in (H0 + 1, H0 + 4): s.vl(x, hy0, hy1, "efdcae")
    if "rail" in ex:
        for x in range(X0, X1, 2): s.rect(x, -1, x, -1, "black")
    if "handle" in ex:
        s.rect(X0 + 2, -3, X1 - 2, -3, m1); s.rect(X0 + 2, -2, X0 + 2, -1, m1); s.rect(X1 - 2, -2, X1 - 2, -1, m1)
    if "stripe" in ex:
        s.hl(X0 + 1, X1 - 1, rh // 2, d.get("stripec", "e03a3a"))
    if "bee" in ex:
        for x in range(X0 + 1, X1, 3): s.vl(x, 0, rh - 1, "1b1424")
    if "roundel" in ex:
        cx, cy = X0 + rl // 2, rh // 2
        s.pxs([(cx, cy - 1), (cx - 1, cy), (cx + 1, cy), (cx, cy + 1)], "2a6ad0"); s.px(cx, cy, "e03a3a")
    if "spikes" in ex:
        for x in (X0 + 2, X0 + 5): s.poly([(x, 0), (x + 1, -2), (x + 2, 0)], "iron")
        s.px(X1 - 1, 1, "c8c4a8"); s.px(X0 + 1, rh - 1, "c8c4a8")
    if "needles" in ex:
        for i, x in enumerate(range(X0 + 1, X1 + hl - 1, 2)):
            h = 3 + (i % 2)
            s.line([(x, -1), (x + 1, -h)], "g:pink", style="glow")
            s.top(x + 1, -h - 1, GLOW["pink"][0])
    if "pixels" in ex:
        cols_ = ["e03a3a", "4af06a", "3a8aff", "ffd84a"]
        for i, x in enumerate(range(X0 + 1, X1, 2)): s.px(x, 1, cols_[i % 4]); s.px(x + 1, 2, cols_[(i + 2) % 4])
        s.rect(B1, by - 1, B1 + 1, by + 1, "white"); s.top(B1 + 2, by, "ff4a4a")
    if "honeydrip" in ex:
        s.rect(mx + 3, rh + 5, mx + 3, rh + 6, "g:gold", style="flat")
    if "fins" in ex:
        for x in range(B0, B1, 2): s.rect(x, by - 1, x, by + bt, "gunmetal")
    if "ribs" in ex:
        for x in range(X0 + 2, X1, 2): s.px(x, 1, getramp(m1)[3])
    if "swirl" in ex:
        cx, cy = X0 + rl // 2, rh // 2
        s.pxs([(cx - 1, cy - 1), (cx, cy - 1), (cx + 1, cy), (cx, cy + 1), (cx - 1, cy)], "ffffff")
    if "hail" in ex:
        for q in ((mx, rh + 2), (mx + 2, rh + 1), (mx + 1, rh + 3), (mx + 2, rh + 4)): s.px(q[0], q[1], "ffffff")
    if "canisters" in ex:
        for k, x in enumerate((X0 + 1, X0 + 5)):
            s.rect(x, rh, x + 2, rh + 3, "glass"); s.rect(x, rh + 1, x + 2, rh + 3, "g:poison", style="glow"); s.rect(x, rh + 4, x + 2, rh + 4, "black")
    if "beak" in ex:
        s.poly([(X0 - 1, -1), (X0 + 4, -1), (X0 + 9, 1), (X0 + 4, 1), (X0 - 1, 1)], "leather")
        s.px(X0 + 1, 0, GLOW["poison"][1])
    if "tracer" in ex:
        s.hl(X0 + 1, H1 - 1, rh - 2, GLOW["orange"][1]); s.px(X0 + 3, rh - 2, "ffffff")
        for k in range(3): s.px(mx + k, rh + 1, "e03a3a")
    if "bands" in ex:
        for x in (H0 + 2, H0 + 7, B0 + 4): s.vl(x, by - 1, by + 1, "brass")
    if "flintlock" in ex:
        s.poly([(X0 + 1, -1), (X0 + 2, -3), (X0 + 3, -3), (X0 + 3, -1)], "iron"); s.rect(X0 + 2, 0, X0 + 4, 1, "brass")
        s.rect(X0 + 3, rh, X0 + 5, rh, "brass"); s.rect(X0 + 5, rh - 1, X0 + 5, rh - 1, "brass")
    if "pulse" in ex:
        s.rect(H0, hy1 + 1, H1 - 1, hy1 + 2, "gunmetal", glint=True); s.rect(H0 + 2, hy1 + 1, H0 + 4, hy1 + 3, "black")
        s.rect(X1 - 3, 1, X1 - 1, 2, "black", style="flat"); s.px(X1 - 3, 1, "ff4a3a"); s.px(X1 - 2, 1, "ff4a3a"); s.px(X1 - 1, 2, "ff4a3a")
    if "bolt_decal" in ex:
        cx = X0 + 2
        s.pxs([(cx + 2, 0), (cx + 1, 1), (cx + 2, 1), (cx + 3, 1), (cx + 2, 2), (cx + 1, 3)], "ffd84a")
        for x in range(H0 + 1, H1, 2): s.px(x, (hy0 + hy1) // 2, GLOW["blue"][2])
    if "orange_band" in ex:
        s.vl(X0 - 3, 1, rh + 1, "ff8a24"); s.vl(X0 - 4, 1, rh + 1, "ff8a24")
    if "tubemag" in ex:
        s.rect(H1 + 1, by + 1, B1 - 1, by + 1, "gunmetal")
    if "plates" in ex:
        for x in range(H0 + 1, H1, 3): s.vl(x, hy0, hy1, getramp(m2)[3]); s.px(x + 1, hy0 + 1, getramp(m2)[0])
    if "rivets" in ex:
        for x in range(X0 + 1, X1, 2): s.px(x, 1, getramp(m1)[0]); s.px(x, rh - 2, getramp(m1)[0])
    if "gold_trim" in ex:
        s.hl(X0, X1, 0, "ffd84a"); s.hl(H0, H1, hy0, "ffd84a")
    if "eagle" in ex:
        s.poly([(X0 - 1, 1), (X0 - 6, -2), (X0 - 4, 1), (X0 - 7, 1), (X0 - 3, 3)], "white")
        s.px(X1 - 2, 1, "e03a3a"); s.px(X1 - 1, 1, "ffffff")
    if "comet" in ex:
        s.hl(X0 - 3, X1, rh // 2, "ffffff"); s.px(X1, rh // 2, "fff6b0"); s.px(X1 + 1, rh // 2, GLOW["orange"][1])
        s.rect(X0 + 3, 1, X0 + 4, 1, "g:orange", style="glow")
    if "hammers" in ex:
        s.poly([(X0, 0), (X0 - 1, -2), (X0 + 1, -2), (X0 + 2, 0)], "iron")
    if "saddle" in ex:
        for k in range(4): s.rect(X0 + 1 + k * 2, 1, X0 + 1 + k * 2, 2, d.get("shellc", "red")); s.px(X0 + 1 + k * 2, 2, "brass")
    if "balls" in ex:
        s.rect(X0 + 1, -3, X1 - 1, -1, "glass")
        for k, c in enumerate(("ff5ad4", "4af06a", "3a8aff", "ffd84a")): s.px(X0 + 2 + k * 2, -2, c)
    if "runes_red" in ex:
        for x in range(X0 + 1, X1, 2): s.px(x, rh // 2, GLOW["red"][1 + (x % 2)])
        for x in (X0 + 2, X0 + 5): s.poly([(x, 0), (x + 1, -2), (x + 2, 0)], "crimson")
    if "coils" in ex:
        for x in range(B0, B1, 2): s.rect(x, by - 1, x, by + bt * 2 + 1, "copper")
        s.top(B1 + 1, by - 1, GLOW["shock"][1]); s.top(B1 + 2, by, GLOW["shock"][2])
    if "emit3" in ex:
        for dy in (-1, 1, 3): s.rect(B1 + 1, by + dy, B1 + 2, by + dy, "g:red", style="flat")
        for x in range(H0 + 1, H1, 2): s.px(x, hy0 + 1, GLOW["red"][2])
    if "stars" in ex:
        for q in ((X0 + 2, 1), (X0 + 5, 2), (H0 + 2, hy0 + 1)): s.px(q[0], q[1], "fffbe0")
    if "trimmer" in ex:
        s.rect(X0 + 1, -2, X0 + 5, -1, "black"); s.rect(X0, -2, X0, 0, "black")
        s.hl(X0 + 1, X1 - 1, rh - 1, "toyorange")
    if "rails" in ex:
        s.rect(H1 - 1, hy0, B1 + 2, hy0, bm, glint=True); s.rect(H1 - 1, hy1, B1 + 2, hy1, bm)
        s.rect(H1, hy0 + 1, B1 + 1, hy1 - 1, "g:" + d.get("glow", "cyan"), style="glow")
    if "gauss" in ex:
        for x in range(B0, B1 - 1, 2): s.rect(x, by - 1, x, by + 1, "copper")
        s.hl(B0, B1 - 2, by, GLOW[d.get("glow", "cyan")][1])
    if "camo" in ex:
        for q in ((2, 1), (3, 3), (5, 2), (X0 - 2, 4), (H0 + 2, hy0 + 1), (H0 + 5, hy1 - 1)): s.px(q[0], q[1], "3e5a2a")
    if "skullmark" in ex:
        cx = X0 + 3; s.pxs([(cx, 1), (cx + 1, 1), (cx + 2, 1), (cx, 2), (cx + 2, 2)], "e8e0cc"); s.px(cx + 1, 2, OUT)
    if "heart" in ex:
        cx = X0 - 4; s.pxs([(cx, 1), (cx + 2, 1), (cx, 2), (cx + 1, 2), (cx + 2, 2), (cx + 1, 3)], "ff5ab0")
    if "crystals" in ex:
        for x in (X0 - 5, X0 + 3, H0 + 3): s.poly([(x - 1, 0), (x, -3), (x + 1, -2), (x + 2, 0)], "ice")
    if "halo" in ex:
        s.ell(X0 - 6, -4, X0 - 1, -2, "gold", style="flat"); s.cut(X0 - 4, -3); s.cut(X0 - 3, -3)
        s.poly([(X0 - 1, 1), (X0 - 6, -1), (X0 - 4, 2), (X0 - 7, 3), (X0 - 2, 4)], "white")
        s.rect(X0 + 3, 1, X0 + 4, 2, "g:gold", style="glow")
    if "wear" in ex:
        for x in range(X0 + 1, X1, 3): s.px(x, 0, getramp(m1)[0])
    s.grip = (gx + 1, rh + 1); s.muz = (mx_, by)
    geo(s, top=(X0, B1, 0 if hs not in ("none", "pump") else 0), barrel=(B0 if hs not in ("none", "pump") else H0 + 2, B1, by), body=(X0, 0, X1, rh - 1),
        under=(H0, H1, hy1 + 1), back=(X0, 1), mat=m1, L=mx_, hg=(H0, H1, hy0, hy1))



def gatling(s, d):
    hm = d.get("housing", "gunmetal"); bm = d.get("barrel", "steel"); nb = d.get("nb", 3); bl = d.get("bl", 12)
    gm = d.get("gripm", "black"); motor = d.get("motor", hm)
    s.ell(-3, -2, 3, 5, motor)
    s.rect(0, -2, 10, 5, hm, glint=True)
    rows = {2: (0, 2), 3: (-1, 1, 3), 4: (-2, 0, 2, 4)}[nb]
    rp = getramp(bm)
    tones = {2: (1, 3), 3: (0, 2, 3), 4: (0, 1, 2, 3)}[nb]
    ph = d.get("spin", 0)
    for i, y in enumerate(rows):
        s.rect(11, y, 10 + bl, y, rp[tones[(i + ph) % nb]], style="flat")
    for x in (12, 11 + bl // 2, 9 + bl): s.rect(x, rows[0] - 1, x, rows[-1] + 1, d.get("clampm", hm))
    s.rect(10 + bl, rows[0] - 1, 10 + bl, rows[-1] + 1, d.get("clampm", hm))
    for y in rows: s.px(10 + bl, y, OUT)
    hd = d.get("handle", True)
    if hd: s.rect(2, -4, 8, -4, hm); s.rect(2, -3, 2, -3, hm); s.rect(8, -3, 8, -3, hm)
    grip_poly(s, 2, 6, 3, 4, gm, 1)
    am = d.get("ammo", "box")
    if am == "box":
        s.rect(5, 6, 10, 9, d.get("boxm", "od"), glint=True); s.px(6, 7, "ffd84a")
        for k in range(4): s.px(11 + k // 2, 6 + k, "brass" if k % 2 == 0 else "b48c3e")
    elif am == "belt":
        for k in range(8): s.px(5 + k, 6 + (k // 3), "brass" if k % 2 == 0 else "7a5822")
    elif am == "hopper":
        s.poly([(3, -3), (8, -3), (9, -6), (2, -6)], d.get("hopperm", "brass"))
    elif am == "drum":
        s.circ(8, 8, 3, d.get("boxm", "gunmetal"))
    s.grip = (3, 7); s.muz = (11 + bl, (rows[0] + rows[-1]) // 2)
    geo(s, top=(0, 10 + bl, -2), barrel=(12, 10 + bl, (rows[0] + rows[-1]) // 2), body=(0, -2, 10, 5), under=(11, 10 + bl, rows[-1] + 2), back=(-2, 1), mat=hm, L=11 + bl)
    ex = d.get("ex", ())
    if "crank" in ex:
        s.line([(4, 1), (6, 4), (8, 4)], "brass"); s.rect(8, 3, 8, 5, "wood")
    if "glowb" in ex:
        for y in rows: s.hl(13, 9 + bl, y, GLOW[d.get("glow", "cyan")][1])
    if "gems" in ex:
        s.px(3, 0, "e03a5a"); s.px(6, 1, "3a8aff"); s.px(9, 0, "4af06a")
    if "spade" in ex:
        s.rect(-4, -1, -4, 4, "black"); s.rect(-6, -1, -5, -1, "black"); s.rect(-6, 4, -5, 4, "black")
    if "chaos" in ex:
        s.rect(4, 0, 6, 2, "g:violet", style="glow"); s.poly([(1, -2), (2, -5), (3, -2)], "crimson"); s.poly([(6, -2), (7, -5), (8, -2)], "crimson")
        for y in rows: s.px(11 + bl // 3, y, GLOW["red"][1])
    if "jacket" in ex:
        s.rect(11, rows[0] - 1, 10 + bl, rows[-1] + 1, hm, glint=True)
        for x in range(12 + ph % 2, 9 + bl, 2): s.px(x, rows[0], OUT); s.px(x + 1 - 2 * (ph % 2), rows[-1], OUT)
        s.rect(10 + bl, rows[1] if len(rows) > 2 else rows[0], 11 + bl, rows[1] if len(rows) > 2 else rows[0], bm)


def blower(s, d):
    kind = d.get("kind", "leaf")
    if kind == "leaf":
        s.ell(-2, -3, 8, 6, "toyorange")
        s.rect(1, -1, 5, 3, "black", style="flat"); s.px(2, 0, "5a5e6a"); s.px(4, 2, "5a5e6a")
        s.rect(8, 0, 22, 2, "toyorange", glint=True); s.rect(20, -1, 23, 3, "black")
        s.rect(2, -5, 6, -4, "black"); s.rect(2, -4, 2, -3, "black"); s.rect(6, -4, 6, -3, "black")
        grip_poly(s, 2, 7, 3, 3, "black", 1)
        s.grip = (3, 8); s.muz = (24, 1)
        geo(s, top=(0, 22, -3), barrel=(9, 22, 1), body=(-2, -3, 8, 6), under=(9, 20, 3), back=(-1, 1), mat="toyorange", L=24)
    else:
        s.rect(0, -1, 10, 6, "red", glint=True)
        s.poly([(3, -1), (5, -6), (9, -7), (9, -5), (6, -4), (6, -1)], "red")
        s.rect(11, -2, 16, 7, "black"); s.rect(12, -1, 16, 6, "gunmetal")
        for y in range(-1, 7, 2): s.hl(12, 16, y, "silver")
        s.rect(-4, 0, -1, 0, "black"); s.rect(-4, 0, -4, 5, "black"); s.rect(-4, 5, -2, 5, "black")
        s.circ(3, 8, 2, "black"); s.circ(8, 8, 2, "black")
        s.px(2, 2, "ffffff"); s.px(3, 2, "ffffff")
        s.grip = (-3, 3); s.muz = (17, 2)
        geo(s, top=(0, 16, -1), barrel=(11, 16, 2), body=(0, -1, 10, 6), under=(11, 16, 7), back=(0, 1), mat="red", L=17)


def energy(s, d):
    b = d.get("body", "sleek"); L = d.get("L", 14); m1 = d.get("m1", "white"); m2 = d.get("m2", "gunmetal"); gl = d.get("glow", "cyan")
    G = "g:" + gl
    gx = d.get("gx", 2)
    top = -1; bot = 4
    if d.get("stock"):
        s.poly([(0, 0), (-6, 0), (-6, 5), (-4, 5), (0, 3)], d.get("stockm", m2))
    if b == "sleek":
        s.poly([(0, 1), (3, -1), (L - 4, -1), (L, 1), (L, 3), (L - 5, 4), (0, 4)], m1, glint=True)
        s.hl(2, L - 3, 2, getramp(m1)[3])
    elif b == "boxy":
        s.rect(0, -1, L, 4, m1, glint=True); s.rect(2, -3, L - 5, -2, m2, glint=True)
    elif b == "round":
        s.ell(0, -2, L, 5, m1); top = -2; bot = 5
    elif b == "cannon":
        s.rect(0, -3, L - 4, 6, m1, glint=True); s.rect(L - 3, -1, L, 4, m2, glint=True); top = -3; bot = 6
    elif b == "lance":
        s.poly([(0, 0), (L - 6, -1), (L + 6, 1), (L + 6, 2), (L - 6, 4), (0, 3)], m1, glint=True)
        s.hl(3, L + 3, 1, GLOW[gl][1]); bot = 4
    elif b == "ring":
        s.ell(0, -2, 8, 5, m1)
        s.rect(8, 1, L, 2, m2, glint=True)
        for x in range(10, L, 3): s.ell(x, -1, x + 1, 4, d.get("ringm", m1), style="vbevel")
        s.poly([(1, -2), (4, -5), (6, -2)], d.get("finm", m2))
        top = -2; bot = 5
    elif b == "fish":
        s.ell(-2, -3, L - 2, 5, m1)
        s.poly([(-1, 1), (-6, -3), (-5, 1), (-6, 5)], d.get("finm", m2))
        s.poly([(3, -3), (6, -5), (8, -3)], d.get("finm", m2)); s.poly([(5, 5), (7, 7), (8, 5)], d.get("finm", m2))
        s.px(L - 5, 0, "ffffff"); s.px(L - 5, 1, OUT); s.px(L - 4, 0, OUT)
        for x in range(2, L - 6, 2): s.px(x, 2 + (x % 4) // 2, getramp(m1)[0])
        top = -3; bot = 5
    elif b == "pointer":
        s.rect(0, 0, L, 1, m1, glint=True); s.rect(2, 2, 3, 2, m2)
        top = 0; bot = 1
    elif b == "welder":
        s.rect(0, 0, 9, 3, m1, glint=True); s.circ(3, 7, 3, "red"); s.circ(9, 7, 3, "steel")
        s.rect(10, 1, L, 2, "brass", glint=True); s.poly([(L + 1, 0), (L + 4, 1), (L + 4, 2), (L + 1, 3)], "brass")
        top = 0; bot = 10
    # grip
    if b not in ("welder",):
        grip_poly(s, gx, bot + 1, 3, d.get("gh", 4), d.get("gripm", m2), 1, round_=True)
        guard(s, gx + 3, bot + 1, m2)
    # emitter
    em = d.get("em", "ring"); ex_ = L + 1; my = 1
    if b in ("lance",): ex_ = L + 7
    if em == "ring":
        s.rect(L + 1, top + 1, L + 1, bot - 1, m2); s.rect(L + 2, 1, L + 2, 2, G, style="flat"); ex_ = L + 3
    elif em == "lens":
        s.circ(L + 1, 1, 2, m2); s.rect(L + 2, 1, L + 2, 1, G, style="flat"); s.top(L + 3, 1, GLOW[gl][1]); ex_ = L + 4
    elif em == "dish":
        s.poly([(L + 1, top), (L + 4, top - 2), (L + 4, bot + 2), (L + 1, bot)], m2)
        s.rect(L + 3, top, L + 4, bot, G, style="glow"); ex_ = L + 5
    elif em == "prism":
        s.poly([(L + 1, -3), (L + 6, 1), (L + 1, 5)], "crystal")
        for k, c in enumerate(("ff4a4a", "ffd84a", "4af06a", "3a8aff", "a070ff")): s.top(L + 7, -1 + k, c)
        ex_ = L + 7
    elif em == "fork":
        s.rect(L + 1, top, L + 5, top + 1, m2, glint=True); s.rect(L + 1, bot - 1, L + 5, bot, m2)
        s.rect(L + 2, top + 2, L + 4, bot - 2, G, style="glow"); ex_ = L + 6
    elif em == "claws":
        for dy, ty in ((top, top - 2), (bot, bot + 2)):
            s.line([(L, dy), (L + 3, ty), (L + 6, (ty + 1) // 1 if ty > 1 else ty + 1)], m2, w=1)
        s.line([(L, 1), (L + 5, 1)], m2); s.top(L + 7, 1, GLOW[gl][1]); ex_ = L + 7
    elif em == "tri":
        for dy in (-1, 1, 3): s.rect(L + 1, dy, L + 2, dy, G, style="flat")
        ex_ = L + 3
    elif em == "orb":
        s.circ(L + 3, 1, 3, G, style="glow"); ex_ = L + 7
    elif em == "disco":
        s.circ(L + 3, 1, 3, "silver")
        for q, c in (((L + 2, 0), "ff5ad4"), ((L + 4, 1), "5ae6ff"), ((L + 3, 3), "ffd84a"), ((L + 1, 2), "4af06a"), ((L + 4, -1), "ffffff")): s.px(q[0], q[1], c)
        s.top(L + 7, -1, "ff5ad4"); s.top(L + 7, 3, "5ae6ff"); ex_ = L + 7
    elif em == "sun":
        s.circ(L + 3, 1, 2, "gold")
        for q in ((L + 3, -3), (L + 3, 5), (L + 7, 1), (L + 6, -2), (L + 6, 4), (L, -2), (L, 4)): s.top(q[0], q[1], GLOW["gold"][1])
        s.px(L + 3, 1, "fffbe0"); ex_ = L + 7
    elif em == "nozzle":
        s.poly([(L + 1, 0), (L + 4, 1), (L + 4, 2), (L + 1, 3)], m2); s.top(L + 5, 1, GLOW[gl][1]); s.top(L + 5, 2, GLOW[gl][2]); ex_ = L + 5
    elif em == "twin":
        s.rect(L + 1, -1, L + 6, -1, m2, glint=True); s.rect(L + 1, 3, L + 6, 3, m2, glint=True)
        s.px(L + 6, -1, GLOW[gl][1]); s.px(L + 6, 3, GLOW[gl][1]); ex_ = L + 7
    elif em == "spike":
        s.poly([(L + 1, -1), (L + 7, 1), (L + 7, 2), (L + 1, 4)], m2); s.hl(L + 2, L + 6, 1, GLOW[gl][1]); ex_ = L + 8
    elif em == "blackhole":
        s.circ(L + 4, 1, 4, "g:violet", style="glow"); s.circ(L + 4, 1, 2, "obsidian", style="flat"); s.px(L + 3, 0, "6a3ad8"); ex_ = L + 9
    elif em == "atom":
        s.circ(L + 3, 1, 1, G, style="flat")
        for q in ((L + 1, -1), (L + 5, 3), (L + 5, -1), (L + 1, 3), (L + 3, -2), (L + 3, 4)): s.top(q[0], q[1], GLOW[gl][2])
        ex_ = L + 6
    elif em == "none":
        ex_ = L + 1
    # cells / fins / decor
    for k in range(d.get("cells", 0)):
        cx = 3 + k * 3
        s.rect(cx, top + 1, cx + 1, top + 2, G, style="glow")
    for k in range(d.get("fins", 0)):
        fx = 3 + k * 3
        s.poly([(fx, top), (fx + 1, top - 2), (fx + 2, top)], m2)
    if d.get("stripe"): s.hl(1, L - 2, bot - 1, GLOW[gl][2])
    if d.get("hazard"):
        for x in range(1, L - 2, 2): s.px(x, bot, "1b1424"); s.px(x + 1, bot, "ffd84a")
    if d.get("tank"):
        s.rect(2, top - 4, 7, top - 1, "glass"); s.rect(3, top - 3, 6, top - 1, G, style="glow"); s.rect(2, top - 5, 7, top - 5, m2)
    if d.get("rainbow"):
        for k, c in enumerate(("ff4a4a", "ffa03a", "ffe050", "4af06a", "3a8aff", "a070ff")): s.hl(1, L - 3, top + 1 + k, c)
    if d.get("accel"):
        s.circ(L // 2, 1, 3, m2, style="flat"); s.circ(L // 2, 1, 1, G, style="flat")
    if d.get("orbit"):
        for q in ((L // 2 - 4, -4), (L // 2 + 4, -4), (L // 2, 7)): s.circ(q[0], q[1], 1, G, style="glow")
        s.ell(L // 2 - 5, -5, L // 2 + 5, 7, "g:" + gl, style="flat") if False else None
    if d.get("skulldeco"):
        cx = 3; s.pxs([(cx, 0), (cx + 1, 0), (cx + 2, 0), (cx, 1), (cx + 2, 1)], "e8e0cc"); s.px(cx + 1, 1, OUT)
    if d.get("rings"):
        for x in range(3, L - 3, 4): s.rect(x, top - 1, x, bot + 1, d.get("ringm", m2))
    s.grip = (gx + 1, bot + 2) if b != "welder" else (2, 2)
    s.muz = (ex_, my)
    geo(s, top=(0, L, top), barrel=(L - 3, L, 1), body=(0, top, L, bot), under=(gx + 5, L - 2, bot + 1), back=(0, 1), mat=m1, L=ex_)


def launcher(s, d):
    k = d.get("kind", "tube"); m1 = d.get("m1", "od"); m2 = d.get("m2", "black"); L = d.get("L", 22)
    G = "g:" + d.get("glow", "fire")
    gx = d.get("gx", 6)
    if k in ("tube", "rpg", "doom", "volcano", "thunder", "hydra", "plague"):
        th = 5 if k != "rpg" else 3
        y0 = 0 if k != "rpg" else 1
        s.rect(0, y0, L, y0 + th, m1, glint=True)
        if k == "tube":
            s.rect(L - 1, y0 - 1, L + 1, y0 + th + 1, m2); s.rect(-1, y0 - 1, 1, y0 + th + 1, m2)
            s.rect(L + 1, y0 + 1, L + 1, y0 + th - 1, OUT, style="flat")
        if k == "rpg":
            s.rect(6, 0, 12, 5, d.get("shieldm", "wood"), grain=True)
            if d.get("empty"):
                s.rect(L - 1, y0 - 1, L + 1, y0 + th + 1, m2); s.rect(L + 1, y0, L + 1, y0 + th, OUT, style="flat")
            else:
                s.poly([(L + 1, 0), (L + 6, -1), (L + 10, 2), (L + 10, 3), (L + 6, 6), (L + 1, 5)], d.get("headm", "olive"), glint=True)
                s.poly([(L + 10, 2), (L + 13, 2), (L + 13, 3), (L + 10, 3)], "red")
            s.poly([(-1, 1), (-4, -1), (-4, 6), (-1, 4)], m1)
        if k == "doom":
            s.ell(L - 2, -3, L + 6, 8, "bone"); s.px(L + 1, 1, OUT); s.px(L + 4, 1, OUT); s.px(L + 1, 2, GLOW["red"][2]); s.px(L + 4, 2, GLOW["red"][2])
            s.rect(L + 6, 2, L + 6, 4, OUT, style="flat")
            for x in (3, 8, 13): s.poly([(x, 0), (x + 1, -3), (x + 2, 0)], "crimson")
            for x in range(2, L - 3, 3): s.px(x, 3, GLOW["red"][1])
        if k == "volcano":
            for q in ((2, 2), (5, 4), (9, 1), (13, 3), (16, 2), (18, 4)): s.px(q[0], q[1], GLOW["fire"][1]); s.px(q[0] + 1, q[1], GLOW["fire"][2])
            s.poly([(L - 1, -1), (L + 3, -3), (L + 3, 8), (L - 1, 6)], "char")
            s.top(L + 4, 1, GLOW["fire"][1]); s.top(L + 4, 4, GLOW["fire"][2]); s.top(L + 2, -4, "8a8478")
        if k == "thunder":
            for x in range(3, L, 3): s.rect(x, -1, x, th + 1, "copper")
            s.rect(L - 3, -5, L - 2, -1, "silver"); s.top(L - 2, -6, GLOW["shock"][0]); s.top(L - 1, -7, GLOW["shock"][2])
        if k == "plague":
            for x in (4, 10): s.rect(x, -3, x + 3, -1, "glass"); s.rect(x, -2, x + 3, -1, "g:poison", style="glow")
            s.rect(L - 1, -1, L + 1, th + 1, "black")
        if k == "hydra":
            for dy in (-3, 2, 7):
                s.line([(L - 1, 2), (L + 3, dy), (L + 7, dy)], d.get("headm", "jade"), w=2); s.px(L + 6, dy, "e03a3a")
        grip_poly(s, gx, y0 + th + 1, 3, 4, d.get("gripm", "black"), 1)
        guard(s, gx + 3, y0 + th + 1, m2)
        grip_poly(s, gx + 8, y0 + th + 1, 2, 3, d.get("gripm", "black"), 0)
        s.rect(gx - 1, -2, gx + 2, -1, m2); s.px(gx + 2, -2, "ff4a3a")
        mx = L + (14 if k == "rpg" else 2 if k == "tube" else 7 if k in ("doom", "hydra") else 4); my = y0 + th // 2
        s.grip = (gx + 1, y0 + th + 2)
        geo(s, top=(0, L, y0), barrel=(L - 5, L, my), body=(0, y0, L, y0 + th), under=(gx + 11, L - 2, y0 + th + 1), back=(0, 2), mat=m1, L=mx)
    elif k == "gl":
        s.poly([(0, 1), (-6, 1), (-6, 6), (-4, 6), (0, 4)], m2)
        s.rect(0, 0, 4, 4, m1, glint=True)
        s.ell(4, -2, 12, 7, d.get("drumm", m1), style="round")
        for x in (6, 8, 10): s.vl(x, -1, 6, getramp(d.get("drumm", m1))[3])
        s.rect(13, 0, L - 6, 4, m1, glint=True); s.rect(L - 5, -1, L - 4, 5, m2); s.rect(L - 4, 1, L - 4, 3, OUT, style="flat")
        grip_poly(s, 1, 5, 3, 4, d.get("gripm", "black"), 1); guard(s, 4, 7, m2)
        s.rect(14, 5, 15, 8, "black")
        s.grip = (2, 7); mx, my = L - 3, 2
        geo(s, top=(0, L - 4, 0), barrel=(13, L - 6, 2), body=(0, 0, 12, 4), under=(14, L - 6, 5), back=(-5, 2), mat=m1, L=mx)
    elif k in ("pod", "firework", "seeker", "carpet", "cluster"):
        H = d.get("H", 6)
        s.rect(0, 0, L, H, m1, glint=True)
        rows = d.get("rows", 2); cols_ = d.get("cols", 3)
        tips = d.get("tips", ["red"])
        for r in range(rows):
            for c in range(cols_):
                cy = 1 + r * (H // rows); cx = L + 1
                s.rect(cx, cy, cx + 1 + c % 2, cy + 1, "black" if k != "firework" else tips[(r * cols_ + c) % len(tips)])
                if k == "firework": s.poly([(cx + 2 + c % 2, cy), (cx + 4 + c % 2, cy + 0.5), (cx + 2 + c % 2, cy + 1)], "ffffff")
                else: s.px(cx + 1 + c % 2, cy, tips[0])
        if k == "firework":
            for x in range(1, L, 3): s.vl(x, 0, H, ["e03a3a", "ffd84a", "3a8aff", "4af06a"][x % 4])
        if k == "seeker":
            s.circ(L // 2, -2, 2, "black"); s.px(L // 2, -2, GLOW["red"][1]); s.px(L // 2 + 1, -3, "ffffff")
        if k == "cluster":
            s.circ(L // 2, H + 3, 3, m2)
            for q in ((L // 2 - 1, H + 2), (L // 2 + 1, H + 4), (L // 2 + 1, H + 2)): s.px(q[0], q[1], "ffd84a")
        if k == "carpet":
            s.rect(-3, 1, -1, H - 1, m2)
        grip_poly(s, gx, H + 1, 3, 4, d.get("gripm", "black"), 1); guard(s, gx + 3, H + 1, m2)
        s.grip = (gx + 1, H + 2); mx, my = L + 5, H // 2
        geo(s, top=(0, L, 0), barrel=(L - 4, L, my), body=(0, 0, L, H), under=(gx + 6, L - 2, H + 1), back=(0, 2), mat=m1, L=mx)
    elif k == "mortar":
        s.rect(0, -1, 2, 7, m2)
        s.rect(3, 0, L - 2, 6, m1, glint=True); s.rect(L - 1, -1, L, 7, m1); s.rect(L, 1, L, 5, OUT, style="flat")
        s.line([(L - 6, 7), (L - 9, 11)], "black"); s.line([(L - 5, 7), (L - 2, 11)], "black")
        grip_poly(s, gx, 7, 3, 3, "black", 1)
        s.grip = (gx + 1, 8); mx, my = L + 1, 3
        geo(s, top=(3, L, 0), barrel=(L - 5, L, 3), body=(3, 0, L - 2, 6), under=(gx + 4, L - 8, 7), back=(3, 2), mat=m1, L=mx)
    elif k == "handmortar":
        s.poly([(0, 2), (5, 1), (5, 4), (0, 3)], "wood", grain=True)
        s.ell(5, -3, 13, 8, m1); s.rect(10, -2, 13, 7, m1); s.rect(12, -1, 13, 6, OUT, style="flat"); s.vl(11, -2, 7, "brass")
        grip_poly(s, 0, 4, 3, 5, "wood", 1)
        s.grip = (1, 6); mx, my = 14, 2
        geo(s, top=(5, 13, -3), barrel=(10, 13, 2), body=(5, -3, 13, 8), under=(6, 12, 8), back=(0, 2), mat=m1, L=mx)
    elif k == "snow":
        s.rect(0, 0, L, 5, m1, glint=True); s.rect(L - 1, -1, L + 1, 6, "frost"); s.rect(L + 1, 1, L + 1, 4, OUT, style="flat")
        s.poly([(4, 0), (3, -5), (11, -5), (10, 0)], "glass")
        for q in ((5, -3), (8, -2), (7, -4), (9, -1)): s.circ(q[0], q[1], 1, "white", style="round")
        grip_poly(s, gx, 6, 3, 4, "navy", 1); guard(s, gx + 3, 6, "navy")
        s.grip = (gx + 1, 7); mx, my = L + 2, 2
        geo(s, top=(0, L, 0), barrel=(L - 5, L, 2), body=(0, 0, L, 5), under=(gx + 5, L - 2, 6), back=(0, 2), mat=m1, L=mx)
    elif k == "pumpkin":
        s.rect(-4, 2, 2, 3, "darkwood")
        s.ell(2, -3, 14, 8, "pumpkin")
        for x in (5, 8, 11): s.vl(x, -2, 7, getramp("pumpkin")[3])
        s.rect(7, -6, 8, -3, "green"); s.poly([(8, -5), (11, -7), (10, -5)], "green")
        s.pxs([(9, 0), (12, 0), (10, 3), (11, 3), (12, 3), (9, 4), (13, 2)], GLOW["fire"][1])
        s.rect(14, 1, 17, 4, "black"); s.rect(17, 2, 17, 3, OUT, style="flat")
        grip_poly(s, 3, 8, 3, 4, "darkwood", 1)
        s.grip = (4, 9); mx, my = 18, 2
        geo(s, top=(2, 17, -3), barrel=(14, 17, 2), body=(2, -3, 14, 8), under=(9, 15, 8), back=(-3, 2), mat="pumpkin", L=mx)
    s.muz = (mx, my)


def book(s, d):
    c = d.get("cover", "purple"); tr = d.get("trim", "gold")
    s.rect(0, 0, 9, 12, c, style="bevel")
    s.rect(0, 0, 1, 12, getramp(c)[3:] * 4 if False else c)
    s.vl(1, 0, 12, getramp(c)[3])
    s.rect(9, 1, 10, 11, "ivory", style="vbevel")
    for y in range(2, 11, 2): s.px(10, y, "cdbd9c")
    s.hl(2, 8, 0, getramp(tr)[1]); s.hl(2, 8, 12, getramp(tr)[2])
    s.px(2, 1, getramp(tr)[1]); s.px(8, 1, getramp(tr)[1]); s.px(2, 11, getramp(tr)[2]); s.px(8, 11, getramp(tr)[2])
    em = d.get("emblem", "star"); cx, cy = 5, 6
    E = {
        "star": [(cx, cy - 2), (cx - 1, cy), (cx, cy - 1), (cx, cy), (cx + 1, cy), (cx - 2, cy - 1), (cx + 2, cy - 1), (cx - 1, cy + 1), (cx + 1, cy + 1)],
        "eye": [(cx - 2, cy), (cx - 1, cy - 1), (cx, cy - 1), (cx + 1, cy - 1), (cx + 2, cy), (cx - 1, cy + 1), (cx, cy + 1), (cx + 1, cy + 1)],
        "flame": [(cx, cy - 3), (cx - 1, cy - 1), (cx, cy - 2), (cx, cy - 1), (cx + 1, cy - 1), (cx - 1, cy), (cx, cy), (cx + 1, cy), (cx, cy + 1), (cx - 2, cy), (cx + 2, cy)],
        "flake": [(cx, cy - 3), (cx, cy - 2), (cx, cy - 1), (cx, cy), (cx, cy + 1), (cx, cy + 2), (cx - 2, cy - 1), (cx - 1, cy - 1), (cx + 1, cy + 1), (cx + 2, cy + 1),
                  (cx - 2, cy + 1), (cx - 1, cy + 1), (cx + 1, cy - 1), (cx + 2, cy - 1)],
        "bolt": [(cx + 1, cy - 3), (cx, cy - 2), (cx, cy - 1), (cx - 1, cy), (cx, cy), (cx + 1, cy), (cx, cy + 1), (cx - 1, cy + 2)],
        "skull": [(cx - 1, cy - 2), (cx, cy - 2), (cx + 1, cy - 2), (cx - 2, cy - 1), (cx + 2, cy - 1), (cx - 2, cy), (cx, cy), (cx + 2, cy), (cx - 1, cy + 1), (cx + 1, cy + 1)],
    }[em]
    s.pxs(E, GLOW[d.get("glow", "gold")][1])
    if em == "eye": s.px(cx, cy, "e03a3a")
    if d.get("chains"):
        s.line([(0, 3), (10, 9)], "iron"); s.rect(4, 5, 5, 6, "iron")
    if d.get("ribbon"): s.rect(6, 12, 6, 15, "red")
    s.grip = (3, 7); s.muz = (11, 6)
    geo(s, top=(0, 9, 0), barrel=(6, 10, 6), body=(0, 0, 9, 12), under=(2, 8, 13), back=(0, 6), mat=c, L=11)


def trinket(s, d):
    k = d["kind"]
    if k == "bubblewand":
        s.rect(0, 2, 9, 3, "pink", glint=True); s.rect(-1, 1, 0, 4, "toyblue")
        s.ell(10, -1, 16, 6, "toyblue", style="flat"); s.ell(11, 0, 15, 5, "glass", style="flat")
        s.cut(13, 2); s.cut(13, 3)
        s.top(17, -3, "c8f0ff"); s.top(18, -2, "ffffff"); s.top(19, 0, "c8f0ff")
        s.grip = (2, 3); s.muz = (16, 2)
    elif k == "lantern":
        s.rect(0, 3, 5, 4, "darkwood", grain=True)
        s.rect(6, -2, 12, -2, "iron"); s.rect(8, -4, 10, -3, "iron")
        s.rect(6, -1, 12, 8, "glass"); s.rect(7, 1, 11, 7, "g:teal", style="glow")
        s.vl(6, -1, 8, "iron"); s.vl(12, -1, 8, "iron"); s.vl(9, -1, 8, "iron")
        s.rect(6, 9, 12, 9, "iron"); s.px(8, 3, "1b1424"); s.px(10, 3, "1b1424")
        s.grip = (2, 4); s.muz = (13, 3)
    elif k == "horn":
        s.poly([(0, 2), (9, 0), (16, -3), (16, 8), (9, 5), (0, 4)], "candy")
        for x in (3, 7, 11): s.vl(x, 0, 6, "ffffff")
        s.rect(16, -3, 16, 8, "gold"); s.rect(16, 0, 16, 5, OUT, style="flat")
        s.rect(-2, 2, 0, 4, "gold")
        s.grip = (2, 3); s.muz = (17, 2)
    elif k == "drum":
        s.rect(0, 0, 12, 9, "red", glint=True); s.rect(0, -1, 12, 0, "white"); s.rect(0, 9, 12, 10, "white")
        for x in range(1, 12, 3): s.line([(x, 1), (x + 2, 8)], "gold")
        s.line([(10, -5), (15, -2)], "birch"); s.line([(13, -6), (16, -1)], "birch"); s.px(10, -5, "ivory")
        s.grip = (3, 5); s.muz = (13, 4)
    elif k == "dice":
        s.rect(0, 0, 7, 7, "white"); s.rect(8, 1, 13, 6, "white"); s.rect(14, 2, 17, 5, "red")
        for q in ((2, 2), (5, 5), (3, 4), (10, 3), (11, 4), (15, 3), (16, 4)): s.px(q[0], q[1], "1b1424" if q[0] < 14 else "ffffff")
        grip_poly(s, 2, 8, 3, 4, "black", 1)
        s.grip = (3, 9); s.muz = (18, 3)
    elif k == "cane":
        s.rect(0, 2, 18, 3, "black", glint=True); s.rect(19, 2, 21, 3, "white")
        s.line([(0, 2), (-2, 0), (-4, 0), (-5, 2)], "black", w=2)
        s.rect(15, 2, 16, 3, "gold"); s.top(23, 0, "fffbe0"); s.top(22, -1, GLOW["gold"][1]); s.top(24, -1, GLOW["gold"][1])
        s.grip = (2, 3); s.muz = (22, 2)
    geo(s, top=(0, 10, 0), barrel=(8, 12, 2), body=(0, 0, 10, 4), under=(4, 10, 5), back=(0, 2), mat="white", L=s.muz[0])
