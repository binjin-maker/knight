import re, sys, os
sys.path.insert(0, os.path.dirname(__file__))
from PIL import Image, ImageDraw
from wa_designs import render_weapon

WCm = {"WC_" + c.upper(): c for c in ["pistol", "smg", "rifle", "shotgun", "sniper", "mg", "laser", "blaster", "launcher", "bow", "crossbow", "staff",
                                       "sword", "spear", "axe", "hammer", "dagger", "fist", "throw", "special_gun", "special_melee"]}


def load():
    rows = []
    for line in open(os.path.join(os.path.dirname(__file__), "..", "build", "weapons_gen.h")):
        m = re.match(r'\s*\{"([^"]+)",\s*(WC_\w+),\s*(\d+),\s*(\d+),\s*\d+,\s*\d+,\s*\d+,\s*(PJ_\w+)', line)
        if m: rows.append(dict(name=m.group(1), cls=WCm[m.group(2)], rar=int(m.group(3)), elem=int(m.group(4)), proj=m.group(5)[3:].lower()))
    return rows


def sheet(classes, out, sc=4, cols=6):
    ws = [w for w in load() if w["cls"] in classes]
    cells = []
    for w in ws:
        r = render_weapon(w)
        cells.append((w, r))
    cw, ch = 46 * sc, 34 * sc
    rows = (len(cells) + cols - 1) // cols
    im = Image.new("RGBA", (cols * cw, rows * ch), (40, 34, 52, 255))
    d = ImageDraw.Draw(im)
    for i, (w, r) in enumerate(cells):
        x, y = (i % cols) * cw, (i // cols) * ch
        d.rectangle([x + 2, y + 2, x + cw - 3, y + ch - 3], fill=(52, 44, 66, 255))
        if r:
            spr, grip, muz = r
            big = spr.resize((spr.width * sc, spr.height * sc), Image.NEAREST)
            ox = x + (cw - big.width) // 2; oy = y + 10 + (ch - 24 - big.height) // 2
            im.alpha_composite(big, (ox, oy))
            d.rectangle([ox + grip[0] * sc, oy + grip[1] * sc, ox + grip[0] * sc + sc - 1, oy + grip[1] * sc + sc - 1], outline=(0, 255, 0, 255))
            d.rectangle([ox + muz[0] * sc, oy + muz[1] * sc, ox + muz[0] * sc + sc - 1, oy + muz[1] * sc + sc - 1], outline=(255, 0, 0, 255))
        else:
            d.text((x + 10, y + 40), "TODO", fill=(255, 90, 90, 255))
        d.text((x + 6, y + ch - 16), w["name"][:30], fill=(230, 220, 240, 255))
    im.save(out)
    return len(cells)


if __name__ == "__main__":
    cls = sys.argv[1].split(",")
    print(sheet(cls, sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 4))
