import re
from weapon_art import *
from wa_guns import *
from wa_magic import *
from wa_melee import *

TIERS = ["Veteran", "Elite", "Royal", "Ancient", "Mythic"]
TIER_MAT = {
    "Veteran": dict(m1="od", m2="gunmetal", m3="tan", wood="oak"),
    "Elite": dict(m1="black", m2="polymer", m3="polymer", wood="carbon"),
    "Royal": dict(m1="white", m2="gold", m3="royal", wood="royal"),
    "Ancient": dict(m1="bronze", m2="stone", m3="stone", wood="stone"),
    "Mythic": dict(m1="pearl", m2="palegold", m3="palegold", wood="pearl"),
}
EL_MAT = {1: dict(m1="char", m2="gunmetal", m3="redwood", wood="redwood"),
          2: dict(m1="frost", m2="steel", m3="navy", wood="birch"),
          3: dict(m1="tox", m2="gunmetal", m3="black", wood="darkwood"),
          4: dict(m1="storm", m2="gunmetal", m3="black", wood="darkwood")}


GUNS = {"semi", "revolver", "derringer", "flintlock", "longgun", "gatling", "energy", "launcher", "crossbow"}


def apply_tier(s, tier, a=""):
    if not tier or not hasattr(s, "g"): return
    g = s.g
    bx, by0, bx1, by1 = g["body"]
    x0, x1, ty = g["top"]
    gx, gy = s.grip
    if tier == "Veteran":
        for y in (gy - 1, gy + 1): s.hl(gx - 1, gx + 1, y, "efdcae")
        s.px(bx + 2, by0, "b0b8c8"); s.px(bx + 5, by0, "b0b8c8"); s.px(bx1 - 2, by1, "33364a")
    elif tier == "Elite":
        if a in GUNS:
            for x in range(x0 + 1, x1, 2): s.rect(x, ty - 1, x, ty - 1, "black")
        s.hl(bx + 1, bx1 - 1, by1, "e03a3a")
    elif tier == "Royal":
        s.hl(bx, bx1, by0, "ffd84a")
        for x in range(bx + 2, bx1 - 1, 3): s.px(x, (by0 + by1) // 2 + (1 if by1 - by0 > 2 else 0), "ffd84a")
        s.px(gx, gy, "ffd84a"); s.px(gx, gy + 1, "e03a5a")
        if a in GUNS:
            cx = (x0 + x1) // 2
            s.rect(cx - 1, ty - 2, cx + 1, ty - 1, "gold"); s.px(cx - 1, ty - 3, "ffd84a"); s.px(cx + 1, ty - 3, "ffd84a")
        else:
            s.px(bx + 1, (by0 + by1) // 2, "3a8aff"); s.px(bx + 2, (by0 + by1) // 2, "ffffff")
    elif tier == "Ancient":
        my = (by0 + by1) // 2
        for i, x in enumerate(range(bx + 2, bx1 - 1, 3)):
            s.px(x, my, GLOW["teal"][1 + (i % 2)])
        s.px(bx + 1, by1, "566e36"); s.px(bx + 4, by1, "78944e"); s.px(bx1 - 3, by0, "3e2e30")
    elif tier == "Mythic":
        cx = bx + (bx1 - bx) // 2; cy = (by0 + by1) // 2
        s.rect(cx - 1, cy, cx + 1, cy, "g:magenta", style="flat"); s.px(cx, cy, "ffffff")
        s.hl(bx, bx1, by0, "fff6b0")
        wx, wy = g["back"]
        s.poly([(wx, wy), (wx - 4, wy - 4), (wx - 3, wy - 1), (wx - 5, wy - 2), (wx - 3, wy + 1)], "white")
        s.top(s.muz[0] + 1, s.muz[1] - 2, GLOW["gold"][1])


# name -> (archetype, params)
D = {}
# pistols
D["Old Pistol"] = ("semi", dict(L=11, slide="worn", grip="wood", acc=("medal",)))
D["Rusty Revolver"] = ("revolver", dict(bl=6, frame="rust", grip="darkwood"))
D["Sidearm"] = ("semi", dict(L=12, slide="black", frame="polymer", grip="polymer", acc=("light", "check")))
D["Snub Nose"] = ("revolver", dict(bl=2, frame="black", grip="rubber"))
D["Pocket Pistol"] = ("semi", dict(L=8, sh=2, gw=3, gh=4, slide="silver", grip="pearl"))
D["Duelist"] = ("flintlock", dict(bl=13, wood="darkwood", metal="silver", barrel="steel", silver=True))
D["Twin Barrel Pistol"] = ("derringer", dict(frame="steel", grip="wood", bl=7))
D["Hand Cannon"] = ("revolver", dict(bl=7, big=1, frame="gunmetal", cyl="steel", grip="darkwood", rib=True))
D["Desert Hawk"] = ("semi", dict(L=15, sh=4, slide="sand", frame="gunmetal", grip="black", acc=("check",), front="flat", de=True))
D["Burst Pistol"] = ("semi", dict(L=12, slide="black", frame="black", grip="polymer", mag=3, acc=("comp",), compmat="orange"))
D["Ricochet Pistol"] = ("semi", dict(L=12, slide="teal", frame="gunmetal", grip="black", acc=("comp",), compmat="silver"))
D["Seeker Pistol"] = ("semi", dict(L=12, slide="gunmetal", frame="black", grip="black", acc=("scope", "laser")))
D["Ghost Pistol"] = ("semi", dict(L=12, slide="ghost", frame="ghost", grip="ghost", a=170))
D["Golden Gun"] = ("semi", dict(L=14, slide="gold", frame="gold", grip="ivory", bx=2, acc=("medal",)))
D["Flintlock"] = ("flintlock", dict(bl=11))
D["Signal Flare"] = ("flare", dict())
D["Nail Gun"] = ("nailgun", dict())
D["Rivet Driver"] = ("nailgun", dict(body="slate", nose="steel", hose=True))
D["Pea Shooter"] = ("peashooter", dict())
D["Dart Pistol"] = ("dartgun", dict())
D["Water Pistol"] = ("waterpistol", dict())
D["Star Pistol"] = ("semi", dict(L=12, slide="navy", frame="navy", grip="black", star=True))
D["Hex Pistol"] = ("semi", dict(L=12, slide="obsidian", frame="obsidian", grip="purple", hex=True))
D["Stun Gun"] = ("stungun", dict())
D["Marshal's Colt"] = ("revolver", dict(bl=9, frame="silver", grip="ivory", medal=True, rib=True))
D["Six Shooter"] = ("revolver", dict(bl=7, frame="gunmetal", grip="wood"))
D["Plasma Pistol"] = ("energy_pistol", dict(body="white", glow="green", kind="plasma"))
D["Laser Pistol"] = ("energy_pistol", dict(body="crimson", glow="red", kind="laser", grip="black"))
D["Toy Blaster"] = ("toyblaster", dict())
D["Coin Flipper"] = ("coinflipper", dict())
D["Mini Cannon"] = ("minicannon", dict())
D["Card Shark"] = ("cardshark", dict())
D["Infinity Pistol"] = ("semi", dict(L=13, slide="pearl", frame="palegold", grip="palegold", inf=True))
D["The Pacifier"] = ("pacifier", dict())

# smgs
SMG = dict(stock="wire", sl=4, rl=8, rh=4, hl=4, bl=3, gx=2, mag="box", mx=5, ml=4, hg="box")
def smg(**k):
    d = dict(SMG); d.update(k); return ("longgun", d)
D["Buzzer"] = smg(rcv="toyyellow", hgm="black", gripm="black", magm="black", stock="none", ex=("bee",), muzzle="flash", ml=3)
D["Hornet"] = smg(rcv="orange", hgm="black", gripm="black", magm="black", mag="curved", stock="fold", muzzle="sting", ex=("bee",), hl=5)
D["Wasp"] = smg(rcv="black", hgm="toyyellow", gripm="black", mag="top", magm="toyyellow", stock="skel", stockm="black", hl=5, bl=4, muzzle="sting")
D["Spitfire"] = smg(rcv="od", hgm="wood", stockm="wood", stock="solid", sl=6, gripm="wood", mag="curved", magm="gunmetal", muzzle="flash", ex=("roundel",), hl=6)
D["Vector"] = smg(rcv="black", rshape="tall", hgm="polymer", gripm="polymer", stock="fold", stockm="polymer", mag="box", mx=4, ml=5, optic="rds", rh=5, hy0=1, hy1=3, ex=("rail",))
D["Street Sweeper"] = smg(rcv="slate", hgm="black", gripm="black", mag="drum", magm="gunmetal", mx=5, dr=3, stock="solid", stockm="black", hl=6, muzzle="brake")
D["Machine Pistol"] = smg(rcv="gunmetal", stock="none", sl=1, rl=7, hl=2, bl=2, mag="grip", gx=1, ml=4, gripm="black", rh=3)
D["Gremlin"] = smg(rcv="moss", hgm="rust", gripm="leather", magm="iron", stock="wire", stockm="rust", mag="curved", ex=("tape", "spikes"), muzzle="comp", mzm="rust")
D["Needler"] = smg(rcv="purple", rshape="round", hgm="violet", gripm="plum", stock="none", mag="none", ex=("needles",), hl=5, bl=2, muzzle="emitter", glow="pink", mzm="violet")
D["Pixel Pew"] = smg(rcv="white", hgm="white", gripm="black", stock="pad", stockm="white", mag="box", magm="black", ex=("pixels",), muzzle="none", optic="none")
D["Bee Swarm"] = smg(rcv="toyyellow", hgm="black", gripm="black", stock="none", mag="honey", mx=4, ex=("bee", "honeydrip"), muzzle="sting", hl=5)
D["Tommy"] = smg(rcv="gunmetal", hgm="wood", hy0=1, hy1=4, stockm="wood", stock="classic", sl=7, gripm="wood", mag="drum", magm="black", dr=3, ex=("fins",), bl=5, hl=3, guardm="gunmetal")
D["Ratatat"] = smg(rcv="gunmetal", hgm="black", gripm="red", mag="box", ml=7, magm="black", stock="pad", stockm="red", muzzle="brake", ex=("stripe",), stripec="e03a3a")
D["Cyclone"] = smg(rcv="teal", hgm="white", gripm="black", stock="none", mag="drum", magm="white", dr=3, ex=("swirl",), hg="shroud", hl=6, bl=1, muzzle="emitter", glow="teal", mzm="white")
D["Hailstorm SMG"] = smg(rcv="frost", hgm="white", gripm="navy", stock="wire", stockm="frost", mag="drum", magm="glass", dr=3, ex=("hail",), muzzle="comp", mzm="ice", forceel=True)
D["Plague Bringer"] = smg(rcv="tox", hgm="black", gripm="leather", stock="classic", stockm="darkwood", sl=6, mag="none", ex=("canisters", "beak"), hl=6, muzzle="supp", supl=5, mzm="black", forceel=True)

# rifles
RIF = dict(stock="solid", sl=7, rl=9, rh=4, hl=7, bl=4, gx=2, mag="box", mx=6, ml=4, hg="box", optic="iron", muzzle="flash")
def rif(**k):
    d = dict(RIF); d.update(k); return ("longgun", d)
D["Assault Rifle"] = rif(rcv="gunmetal", rshape="slope", stockm="wood", hgm="wood", hg="taper", gripm="wood", mag="curved", magm="orange", ml=5, muzzle="comp", mzm="black")
D["Carbine"] = rif(rcv="black", stockm="polymer", sl=6, hgm="polymer", hg="vent", hl=5, gripm="black", magm="black", optic="carry", muzzle="flash")
D["Battle Rifle"] = rif(rcv="od", stockm="black", hgm="black", hg="vent", hl=8, gripm="black", magm="od", ml=5, muzzle="brake", ex=("handle",), bl=5)
D["Burst Rifle"] = rif(rcv="sand", stock="none", sl=1, rl=14, gx=8, mx=3, ml=4, hgm="black", hl=4, bl=4, gripm="black", magm="black", optic="none", ex=("handle", "bipodf"), muzzle="flash")
D["Tracer Rifle"] = rif(rcv="gunmetal", stockm="black", hgm="black", hg="rail", gripm="black", magm="glass", optic="holo", ex=("tracer",), muzzle="comp", mzm="orange")
D["Old Musket"] = rif(stock="musket", sl=8, rl=4, rcv="iron", hl=10, hg="none", bl=9, barrel="iron", grip=False, mag="none", optic="iron", stockm="wood", ex=("bands", "flintlock"), muzzle="crown")
D["Scout Rifle"] = rif(rcv="gunmetal", stockm="green", stock="thumb", hgm="green", hg="taper", gripm="green", mag="box", ml=3, magm="black", optic="scope", ox=7, ex=("bolt",), bl=6, muzzle="crown")
D["Ranger Rifle"] = rif(rcv="gunmetal", stockm="wood", stock="classic", grip=False, hgm="wood", hg="taper", hl=8, mag="none", optic="scope", ex=("bolt", "sling"), bl=5, muzzle="crown")
D["Pulse Rifle"] = rif(rcv="olive", stockm="gunmetal", stock="wire", hgm="olive", hl=9, hy0=0, hy1=4, rh=5, gripm="black", mag="box", mx=5, magm="black", ex=("pulse",), muzzle="flash", bl=3, optic="none")
D["Storm Carbine"] = rif(rcv="navy", stockm="black", sl=6, hgm="black", hg="vent", hl=5, gripm="black", magm="navy", optic="rds", ex=("bolt_decal",), muzzle="brake")
D["Longshot AR"] = rif(rcv="black", stockm="tan", hgm="tan", hg="rail", hl=9, bl=7, gripm="black", magm="tan", optic="lscope", ox=1, ex=("bipodf",), muzzle="brake")
D["Hunter's Rifle"] = rif(rcv="gunmetal", stockm="redwood", stock="classic", grip=False, hgm="redwood", hg="taper", hl=7, mag="none", optic="scope", ex=("bolt", "orange_band"), bl=6, muzzle="crown")
D["Lever Action"] = rif(rcv="brass", stockm="wood", stock="classic", grip=False, hgm="wood", hg="taper", hl=5, bl=7, barrel="gunmetal", mag="none", ex=("lever", "tubemag"), optic="iron", muzzle="crown")
D["Bullpup"] = rif(rcv="jade", stock="none", sl=1, rl=13, gx=8, mx=3, ml=4, gripm="black", hgm="jade", hl=3, bl=5, magm="glass", optic="scope", ox=6, scopem="jade", ex=("fgrip",), muzzle="flash")
D["Siege Rifle"] = rif(rcv="slate", rh=5, stockm="black", hgm="slate", hl=9, hy0=0, hy1=4, bl=6, bt=2, gripm="black", magm="black", ml=5, optic="lscope", ox=1, ex=("bipod", "plates", "gold_trim"), muzzle="brake", mzm="gold")
D["Golden Eagle"] = rif(rcv="gold", stockm="ivory", hgm="gold", hg="taper", gripm="ivory", magm="gold", optic="scope", ox=2, scopem="gold", ex=("eagle",), muzzle="crown")
D["Ironclad"] = rif(rcv="iron", rh=5, stockm="iron", hgm="iron", hy0=0, hy1=4, gripm="leather", magm="iron", ex=("rivets", "plates"), muzzle="brake", mzm="iron")
D["Red Comet"] = rif(rcv="red", stockm="white", hgm="red", hg="taper", hl=8, gripm="white", magm="white", optic="rds", ex=("comet",), muzzle="emitter", glow="orange", mzm="palegold", bl=5)

# shotguns
SG = dict(stock="classic", sl=7, rl=6, rh=4, hl=8, bl=4, bt=2, by=0, hg="pump", grip=False, mag="none", muzzle="crown", optic="none", rshape="box")
def sg(**k):
    d = dict(SG); d.update(k); return ("longgun", d)
D["Old Shotgun"] = sg(rcv="iron", stockm="wood", hg="fore", hl=5, bl=8, barrel="iron", pumpm="wood")
D["Double Barrel"] = sg(rcv="steel", stockm="darkwood", hg="fore", hl=5, bl=8, bt=1, dbl=True, pumpm="darkwood", ex=("hammers",))
D["Pump Shotgun"] = sg(rcv="gunmetal", stockm="wood", pumpm="wood", hl=10, bl=3)
D["Blunderbuss"] = sg(stock="musket", sl=8, rl=4, rcv="brass", hl=6, hg="none", bl=6, barrel="brass", stockm="redwood", muzzle="bell", bt=2, ex=("flintlock",))
D["Scattergun"] = sg(stock="pad", sl=4, rcv="gunmetal", stockm="black", grip=True, gx=0, gripm="wood", hg="fore", hl=4, bl=3, bt=3, pumpm="wood", muzzle="bell")
D["Auto Shotgun"] = sg(stock="solid", sl=6, rcv="black", rh=5, stockm="black", grip=True, gx=1, gripm="black", hg="vent", hl=7, hy0=0, hy1=3, mag="drum", mx=6, dr=3, magm="gunmetal", bl=3, ex=("handle",), muzzle="brake")
D["Slug Gun"] = sg(rcv="gunmetal", stockm="wood", pumpm="black", hl=9, bl=5, bt=2, optic="iron", ex=("saddle",), shellc="toyorange", muzzle="comp")
D["Flak Cannon"] = sg(stock="solid", sl=6, rcv="od", rh=6, stockm="od", grip=True, gripm="black", hg="shroud", hl=8, hy0=0, hy1=5, bl=3, bt=3, by=1, mag="drum", magm="brass", mx=4, dr=3, muzzle="brake", mzm="gunmetal")
D["Riot Gun"] = sg(stock="fold", sl=1, rcv="black", grip=True, gx=1, gripm="polymer", pumpm="polymer", hl=9, bl=3, ex=("saddle", "light"), shellc="red", muzzle="crown")
D["Coach Gun"] = sg(rcv="steel", stockm="wood", hg="fore", hl=4, bl=5, bt=1, dbl=True, ex=("hammers",), pumpm="wood")
D["Sawed-Off"] = sg(stock="none", sl=2, rcv="gunmetal", grip=True, gx=-1, gripm="wood", hg="fore", hl=3, bl=2, bt=1, dbl=True, pumpm="wood", ex=("hammers",))
D["Bouncer"] = sg(stock="pad", sl=4, rcv="pink", stockm="rubber", grip=True, gx=0, gripm="rubber", hg="box", hgm="rubber", hl=5, bl=3, muzzle="spring", ex=("balls",))
D["Hydra"] = sg(rcv="jade", stockm="darkwood", pumpm="jade", hl=7, bl=2, muzzle="hydra", mzm="jade", ex=("scales",))
D["Doomsayer"] = sg(rcv="obsidian", stockm="crimson", stock="solid", grip=True, gripm="black", pumpm="crimson", hl=8, bl=2, muzzle="skull", ex=("runes_red",))
D["Laser Shotgun"] = sg(stock="solid", rcv="white", stockm="white", grip=True, gripm="black", hg="box", hgm="white", hy0=0, hy1=3, hl=7, bl=1, bt=2, barrel="gunmetal", ex=("emit3",), muzzle="none")
D["Star Burst"] = sg(rcv="purple", stockm="navy", pumpm="navy", hl=8, bl=3, muzzle="star", ex=("stars",))
D["Party Popper"] = sg(stock="pad", sl=4, rcv="toyblue", stockm="toyyellow", grip=True, gx=0, gripm="toyyellow", hg="box", hgm="toyorange", hl=3, bl=1, muzzle="cone", mzm="candy")
D["Hedge Trimmer"] = sg(stock="none", sl=1, rcv="toygreen", rh=5, grip=True, gx=2, gripm="black", hg="none", hl=1, bl=1, muzzle="blades", ex=("trimmer",))
D["Dragon's Breath"] = sg(rcv="crimson", stockm="black", stock="solid", grip=True, gripm="black", pumpm="gold", hl=8, bl=2, muzzle="dragon", mzm="red", hornm="gold", glow="fire", forceel=False)
D["Thunderclap"] = sg(rcv="storm", stockm="black", stock="solid", grip=True, gripm="black", hg="fore", pumpm="gold", hl=6, bl=6, bt=1, dbl=True, ex=("coils",), muzzle="crown")

# snipers
SN = dict(stock="thumb", sl=8, rl=9, rh=4, hl=8, bl=8, bt=1, gx=2, mag="box", mx=6, ml=3, hg="taper", optic="lscope", ox=1, ex=("bolt",), muzzle="brake")
def sn(**k):
    d = dict(SN); d.update(k); return ("longgun", d)
D["Long Rifle"] = sn(stock="classic", grip=False, rcv="gunmetal", stockm="wood", hgm="wood", hl=10, bl=9, mag="none", muzzle="crown", ex=("bolt", "sling"))
D["Marksman"] = sn(stock="solid", rcv="od", stockm="black", hgm="od", hg="vent", gripm="black", magm="black", ml=4, optic="scope", ex=("bipodf",), bl=6)
D["Deadeye"] = sn(rcv="black", stockm="crimson", hgm="black", gripm="black", magm="black", optic="xscope", scopem="crimson", ex=("bolt", "skullmark"), muzzle="comp")
D["Railgun"] = sn(stock="solid", rcv="white", stockm="gunmetal", hgm="white", hg="box", hy0=0, hy1=3, hl=7, bl=0, gripm="black", magm="g:cyan", optic="scope", ex=("rails",), muzzle="none", glow="cyan")
D["Anti-Material"] = sn(stock="solid", rcv="tan", rh=5, stockm="tan", hgm="tan", hg="rail", hy0=0, hy1=3, hl=9, bl=8, bt=2, gripm="black", magm="black", ml=4, optic="xscope", ex=("bipod", "bolt"), muzzle="brake", mzm="black")
D["Hunter"] = sn(stock="thumb", rcv="gunmetal", stockm="oak", hgm="oak", gripm="oak", optic="lscope", ex=("bolt", "camo", "sling"), muzzle="crown")
D["Whisper"] = sn(rcv="black", stockm="carbon", hgm="carbon", gripm="black", magm="black", bl=4, muzzle="supp", supl=9, mzm="carbon", optic="lscope", ex=("bolt",))
D["Gauss Rifle"] = sn(stock="solid", rcv="gunmetal", stockm="black", hgm="gunmetal", hl=5, bl=10, bt=1, gripm="black", magm="g:blue", ex=("gauss",), glow="blue", muzzle="emitter", mzm="copper")
D["Eagle Eye"] = sn(rcv="palegold", stockm="ivory", hgm="palegold", gripm="ivory", magm="gold", scopem="gold", optic="xscope", ex=("bolt", "eagle"), muzzle="crown")
D["Executioner"] = sn(stock="solid", rcv="obsidian", stockm="crimson", hgm="obsidian", gripm="black", magm="crimson", scopem="obsidian", optic="xscope", ex=("bolt", "skullmark", "runes_red"), muzzle="brake", mzm="crimson")
D["Ice Queen's Kiss"] = sn(rcv="frost", stockm="white", hgm="ice", gripm="navy", magm="glass", scopem="frost", optic="lscope", ex=("bolt", "crystals", "heart"), muzzle="crown", barrel="silver")
D["Godslayer"] = sn(stock="solid", rcv="pearl", stockm="white", hgm="palegold", gripm="palegold", magm="g:gold", scopem="palegold", optic="xscope", ex=("halo",), muzzle="emitter", glow="gold", mzm="gold", bl=9)

# machine guns
D["Gatling Gun"] = ("gatling", dict(housing="brass", barrel="iron", clampm="brass", ammo="hopper", hopperm="brass", ex=("crank",), handle=False))
D["Minigun"] = ("gatling", dict(housing="gunmetal", barrel="steel", motor="black", ammo="box", boxm="od", bl=13))
D["Light Machine Gun"] = ("longgun", dict(stock="solid", sl=6, rl=9, rh=4, hl=8, bl=5, gx=2, rcv="od", stockm="black", hgm="black", hg="vent", gripm="black", mag="box", mx=6, ml=3, magm="od", ex=("bipod", "handle"), muzzle="flash", optic="iron"))
D["Chaingun"] = ("gatling", dict(housing="slate", barrel="steel", nb=2, ammo="belt", bl=12, ex=("jacket",)))
D["Bullet Hose"] = ("gatling", dict(housing="orange", barrel="gunmetal", motor="black", ammo="drum", boxm="black", bl=11, nb=3))
D["Heavy MG"] = ("gatling", dict(housing="gunmetal", barrel="steel", nb=2, bl=13, ammo="box", boxm="od", handle=False, ex=("spade", "jacket")))
D["Vulcan"] = ("gatling", dict(housing="red", barrel="steel", motor="black", nb=4, bl=14, clampm="gold", ammo="box", boxm="black"))
D["Gold Gatling"] = ("gatling", dict(housing="gold", barrel="palegold", motor="gold", nb=3, bl=13, clampm="gold", ammo="box", boxm="crimson", ex=("gems",)))
D["Plasma Gatling"] = ("gatling", dict(housing="white", barrel="gunmetal", motor="gunmetal", nb=3, bl=12, clampm="teal", ammo="box", boxm="g:cyan", ex=("glowb",), glow="cyan"))
D["Snow Blower"] = ("blower", dict(kind="snow"))
D["Leaf Blower"] = ("blower", dict(kind="leaf"))
D["Chaos Engine"] = ("gatling", dict(housing="obsidian", barrel="crimson", motor="plum", nb=4, bl=13, clampm="purple", ammo="box", boxm="plum", ex=("chaos",)))

# lasers
def en(**k): return ("energy", k)
D["Laser Rifle"] = en(body="sleek", L=18, m1="white", m2="gunmetal", glow="red", em="ring", stock=True, stockm="gunmetal", stripe=True, cells=2)
D["Beam Cannon"] = en(body="cannon", L=16, m1="slate", m2="gunmetal", glow="cyan", em="dish", cells=3, gx=3)
D["Prism"] = en(body="sleek", L=13, m1="pearl", m2="silver", glow="violet", em="prism", cells=1)
D["Fish Laser"] = en(body="fish", L=15, m1="sky", m2="gunmetal", finm="blue", glow="cyan", em="lens", gx=4)
D["Mining Laser"] = en(body="boxy", L=14, m1="toyyellow", m2="black", glow="orange", em="nozzle", hazard=True, cells=1)
D["Death Ray"] = en(body="ring", L=16, m1="black", m2="gold", ringm="gold", finm="crimson", glow="red", em="orb", skulldeco=True)
D["Sunbeam"] = en(body="sleek", L=15, m1="palegold", m2="orange", glow="fire", em="sun", cells=2)
D["Ion Lance"] = en(body="lance", L=14, m1="storm", m2="silver", glow="shock", em="none", cells=0, fins=2)
D["Cryo Beam"] = en(body="sleek", L=15, m1="white", m2="frost", glow="ice", em="ring", tank=True)
D["Bio Beam"] = en(body="sleek", L=15, m1="tox", m2="black", glow="poison", em="nozzle", tank=True)
D["Pocket Laser"] = en(body="pointer", L=9, m1="silver", m2="black", glow="red", em="none", gh=3)
D["Twin Lasers"] = en(body="boxy", L=12, m1="crimson", m2="gunmetal", glow="red", em="twin", cells=2)
D["Disco Ray"] = en(body="round", L=12, m1="purple", m2="silver", glow="magenta", em="disco", stripe=True)
D["Welder"] = en(body="welder", L=15, m1="slate", m2="black", glow="blue", em="nozzle")
D["Sunflare"] = en(body="ring", L=16, m1="palegold", m2="orange", ringm="gold", finm="orange", glow="fire", em="sun", cells=0)

# blasters
D["Plasma Rifle"] = en(body="sleek", L=16, m1="gunmetal", m2="black", glow="green", em="ring", stock=True, stockm="black", cells=3)
D["Ion Blaster"] = en(body="boxy", L=12, m1="storm", m2="black", glow="shock", em="fork", cells=1)
D["Photon Gun"] = en(body="round", L=11, m1="white", m2="slate", glow="gold", em="lens")
D["Particle Blaster"] = en(body="sleek", L=14, m1="slate", m2="gunmetal", glow="cyan", em="ring", accel=True)
D["Neutron Blaster"] = en(body="round", L=13, m1="jade", m2="gunmetal", glow="green", em="atom", stripe=True)
D["Bubble Blaster"] = en(body="round", L=11, m1="pink", m2="toyblue", glow="pink", em="ring", tank=True)
D["Gravity Gun"] = en(body="boxy", L=12, m1="orange", m2="gunmetal", glow="orange", em="claws", hazard=True)
D["Plasma Cannon"] = en(body="cannon", L=15, m1="gunmetal", m2="black", glow="green", em="ring", tank=True, gx=3)
D["Splitter"] = en(body="sleek", L=12, m1="teal", m2="gunmetal", glow="teal", em="fork")
D["Nova Blaster"] = en(body="sleek", L=14, m1="navy", m2="white", glow="white", em="sun", cells=2)
D["Orbiter"] = en(body="round", L=13, m1="slate", m2="silver", glow="blue", em="orb", orbit=True)
D["Quasar"] = en(body="ring", L=16, m1="obsidian", m2="violet", ringm="violet", finm="magenta", glow="violet", em="spike", cells=0)
D["Zapper"] = en(body="ring", L=11, m1="toyyellow", m2="silver", ringm="silver", finm="red", glow="shock", em="lens")
D["Ray Gun"] = en(body="ring", L=13, m1="red", m2="silver", ringm="silver", finm="red", glow="green", em="orb")
D["Black Hole Gun"] = en(body="cannon", L=13, m1="obsidian", m2="plum", glow="void", em="blackhole", gx=3)
D["Rainbow Gun"] = en(body="boxy", L=13, m1="white", m2="silver", glow="pink", em="prism", rainbow=True)

# launchers
def ln(**k): return ("launcher", k)
D["Bazooka"] = ln(kind="tube", m1="od", m2="black", L=22)
D["Rocket Launcher"] = ln(kind="rpg", m1="gunmetal", m2="black", L=16, headm="olive")
D["Grenade Launcher"] = ln(kind="gl", m1="black", m2="polymer", drumm="gunmetal", L=24)
D["Mortar"] = ln(kind="mortar", m1="od", m2="gunmetal", L=16, gx=5)
D["Swarm Launcher"] = ln(kind="pod", m1="slate", m2="black", L=18, rows=3, cols=3, H=8, tips=["e03a3a"])
D["Firework Launcher"] = ln(kind="firework", m1="crimson", m2="gold", L=16, rows=3, cols=2, H=7, tips=["e03a3a", "ffd84a", "3a8aff", "4af06a", "ff5ad4", "a070ff"])
D["Snowball Launcher"] = ln(kind="snow", m1="toyblue", L=18, gx=5)
D["Cluster Bomb"] = ln(kind="cluster", m1="od", m2="gunmetal", L=18, rows=2, cols=2, H=6, tips=["ffd84a"])
D["Doom Launcher"] = ln(kind="doom", m1="obsidian", m2="crimson", L=20)
D["Hand Mortar"] = ln(kind="handmortar", m1="iron")
D["Seeker Pod"] = ln(kind="seeker", m1="white", m2="gunmetal", L=16, rows=2, cols=2, H=6, tips=["ff4a3a"])
D["Carpet Bomber"] = ln(kind="carpet", m1="gunmetal", m2="black", L=20, rows=4, cols=2, H=9, tips=["ffd84a"])
D["Pumpkin Cannon"] = ln(kind="pumpkin")
D["Volcano"] = ln(kind="volcano", m1="char", m2="black", L=20)
D["Thunderstrike"] = ln(kind="thunder", m1="storm", m2="black", L=20)
D["Plague Mortar"] = ln(kind="plague", m1="tox", m2="black", L=18)
D["Hydra Launcher"] = ln(kind="hydra", m1="jade", m2="gold", L=18, headm="jade")

# special guns
D["Spellbook"] = ("book", dict(cover="purple", trim="gold", emblem="star", glow="gold"))
D["Grimoire"] = ("book", dict(cover="obsidian", trim="iron", emblem="eye", glow="red", chains=True))
D["Tome of Fire"] = ("book", dict(cover="red", trim="gold", emblem="flame", glow="fire"))
D["Tome of Frost"] = ("book", dict(cover="navy", trim="silver", emblem="flake", glow="ice"))
D["Tome of Thunder"] = ("book", dict(cover="storm", trim="gold", emblem="bolt", glow="gold"))
D["Tome of Plague"] = ("book", dict(cover="tox", trim="bronze", emblem="skull", glow="poison", ribbon=True))
D["Bubble Wand"] = ("trinket", dict(kind="bubblewand"))
D["Lantern of Souls"] = ("trinket", dict(kind="lantern"))
D["Party Horn"] = ("trinket", dict(kind="horn"))
D["Drum of War"] = ("trinket", dict(kind="drum"))
D["Dice Cannon"] = ("trinket", dict(kind="dice"))
D["Magic Cane"] = ("trinket", dict(kind="cane"))

# bows
D["Short Bow"] = ("bow", dict(H=8, dep=4, limb="wood"))
D["Long Bow"] = ("bow", dict(H=10, dep=4, limb="oak", tipm="iron"))
D["Recurve Bow"] = ("bow", dict(H=10, dep=5, rec=2, limb="darkwood", tipm="bone"))
D["Triple Bow"] = ("bow", dict(H=10, dep=5, limb="wood", arrows=True))
D["Elven Bow"] = ("bow", dict(H=10, dep=6, rec=2, limb="silver", leaves=True, gem="4af06a", gripm="jade", tipm="jade"))
D["Hunter's Bow"] = ("bow", dict(H=10, dep=5, limb="darkwood", fur=True, gripm="leather"))
D["Storm Bow"] = ("bow", dict(H=10, dep=5, rec=1, limb="storm", zig=True, glow="shock", gripm="black", tipm="silver"))
D["Celestial Bow"] = ("bow", dict(H=10, dep=6, rec=2, limb="pearl", stars=True, gripm="navy", tipm="gold"))
D["Golden Bow"] = ("bow", dict(H=10, dep=6, rec=1, limb="gold", gem="e03a3a", gripm="crimson", tipm="ivory", thick=True))

# crossbows
D["Crossbow"] = ("crossbow", dict())
D["Repeater Crossbow"] = ("crossbow", dict(mag=True, stockm="redwood"))
D["Heavy Crossbow"] = ("crossbow", dict(L=17, P=9, prod="steel", stockm="darkwood", crank=True))
D["Hand Crossbow"] = ("crossbow", dict(L=10, P=5, prod="steel", stockm="darkwood"))
D["Siege Ballista"] = ("crossbow", dict(L=21, P=11, prod="iron", stockm="oak", boltm="iron", crank=True))
D["Triple Crossbow"] = ("crossbow", dict(bolts=(-2, 0, 2), stockm="wood", prod="bronze"))

# staffs & wands
def st(**k): return ("staff", k)
D["Apprentice Wand"] = st(L=10, shaft="birch", head="spark", glow="gold", bands=(3,))
D["Oak Staff"] = st(L=20, shaft="oak", head="knot", glow="green")
D["Fire Staff"] = st(L=20, shaft="redwood", head="orb", glow="fire", clawm="iron")
D["Ice Staff"] = st(L=20, shaft="silver", head="crystal", crysm="ice", bandm="frost")
D["Thunder Staff"] = st(L=20, shaft="navy", head="fork", glow="shock", clawm="silver", bandm="silver")
D["Poison Staff"] = st(L=20, shaft="darkwood", head="flask", glow="poison")
D["Meteor Staff"] = st(L=21, shaft="darkwood", head="meteor", glow="fire", bandm="iron")
D["Blizzard Staff"] = st(L=21, shaft="frost", head="flake", glow="ice", bandm="silver")
D["Arcane Staff"] = st(L=21, shaft="obsidian", head="orb", glow="violet", clawm="gold", bandm="gold")
D["Druid's Staff"] = st(L=21, shaft="wood", head="leaf", glow="green", vine=True)
D["Bone Wand"] = st(L=11, shaft="bone", head="skull", glow="green", bands=(), capm="bone")
D["Starlight Wand"] = st(L=11, shaft="palegold", head="star", headm="gold", bands=(4,), bandm="white")
D["Staff of Storms"] = st(L=21, shaft="storm", head="cloud", glow="shock", bandm="silver")
D["Phoenix Staff"] = st(L=21, shaft="redwood", head="phoenix", glow="fire", bandm="gold")
D["Frostbite Scepter"] = st(L=18, shaft="silver", head="crown", headm="ice", glow="ice", bandm="ice")
D["Plague Scepter"] = st(L=18, shaft="bronze", head="crown", headm="bronze", glow="poison", bandm="tox")
D["Void Staff"] = st(L=22, shaft="obsidian", head="void", glow="void", bandm="plum", twist=True)
D["Rainbow Wand"] = st(L=11, shaft="white", head="rainbow", bands=(4,), bandm="pink")
D["Necro Staff"] = st(L=21, shaft="bone", head="skull", glow="green", twist=True, bandm="iron")
D["Hex Rod"] = st(L=18, shaft="plum", head="eye", glow="magenta", twist=True, bandm="gold")
D["Crystal Staff"] = st(L=21, shaft="silver", head="cluster", crysm="crystal", bandm="crystal")
D["Sun Scepter"] = st(L=18, shaft="gold", head="sun", glow="gold", bandm="white")
D["Moon Staff"] = st(L=21, shaft="silver", head="moon", headm="silver", glow="blue", bandm="navy")
D["Wand of Sparks"] = st(L=10, shaft="copper", head="spark", glow="shock", bands=(4,), bandm="gunmetal")
D["Lightning Rod"] = st(L=19, shaft="steel", head="coil", glow="shock", bands=())
D["Comet Staff"] = st(L=21, shaft="navy", head="comet", glow="cyan", trail=True, bandm="silver")
D["Elder Staff"] = st(L=22, shaft="darkwood", head="rune", glow="teal", twist=True, gems="4ae8c8")
D["Wizard's Wand"] = st(L=12, shaft="darkwood", head="spark", glow="gold", bands=(2, 4), bandm="gold")
D["Starfall"] = st(L=22, shaft="pearl", head="star", headm="palegold", glow="gold", trail=True, bandm="gold")

# swords
def sw(**k): return ("sword", k)
D["Rusty Sword"] = sw(L=19, blade="rust", gripm="leather", pommel="iron", guardm="iron")
D["Short Sword"] = sw(L=16, blade="steel", gripm="leather", pommel="iron", guardm="iron")
D["Broadsword"] = sw(L=22, W=4, blade="steel", gripm="leather", pommel="brass", guardm="brass", gh=3)
D["Longsword"] = sw(L=26, W=3, gl=5, blade="silver", gripm="darkwood", pommel="iron", guardm="iron", gh=3)
D["Katana"] = sw(L=26, bt="curved", W=2, curve=3, gl=6, blade="chrome", gripm="black", pommel="gold", guard="disc", guardm="gold")
D["Rapier"] = sw(L=24, bt="rapier", blade="silver", gripm="black", pommel="silver", guard="swept", guardm="silver")
D["Claymore"] = sw(L=30, W=4, gl=6, blade="steel", gripm="leather", pommel="iron", guardm="iron", gh=4, guardtips="ffd84a")
D["Sabre"] = sw(L=24, bt="curved", W=2, curve=3, widen=1, blade="steel", gripm="ivory", pommel="brass", guard="swept", guardm="brass")
D["Cutlass"] = sw(L=20, bt="scimitar", W=3, blade="steel", gripm="darkwood", pommel="brass", guard="swept", guardm="brass")
D["Knight's Blade"] = sw(L=24, W=3, blade="silver", gripm="royal", pommel="gold", guardm="gold", gh=3, gem="3a8aff")
D["Energy Sword"] = sw(L=22, bt="energy", W=3, glow="cyan", gripm="gunmetal", pommel="silver", guardm="silver")
D["Moonblade"] = sw(L=22, bt="crescent", W=2, curve=5, widen=2, blade="pearl", gripm="navy", pommel="silver", guard="wing", guardm="silver", runes="blue")
D["Sunblade"] = sw(L=24, W=4, blade="palegold", gripm="redwood", pommel="gold", guard="wing", guardm="gold", flame=True, runes="fire")
D["Excalibur"] = sw(L=28, W=3, gl=5, blade="chrome", gripm="royal", pommel="gold", guard="wing", guardm="gold", gem="3a8aff", runes="cyan")
D["Blood Blade"] = sw(L=24, W=3, blade="crimson", gripm="black", pommel="obsidian", guardm="obsidian", blood=True, gh=3)
D["Zweihander"] = sw(L=32, W=4, gl=8, blade="steel", gripm="leather", pommel="iron", guard="cross", guardm="iron")
D["Scimitar"] = sw(L=22, bt="scimitar", W=3, blade="silver", gripm="crimson", pommel="gold", guardm="gold", gh=2)
D["Laser Sword"] = sw(L=24, bt="energy", W=2, glow="red", gripm="black", pommel="silver", guard="none")
D["Wooden Sword"] = sw(L=18, bt="wood", W=3, blade="birch", gripm="wood", pommel="wood", guardm="wood")
D["Bone Sword"] = sw(L=20, bt="bone", W=3, gripm="leather", pommel="bone", guardm="bone")
D["Crystal Sword"] = sw(L=24, bt="crystal", W=3, blade="crystal", gripm="purple", pommel="silver", guardm="silver")
D["Cursed Blade"] = sw(L=24, W=3, blade="obsidian", gripm="plum", pommel="purple", guard="bat", guardm="obsidian", eye=True, runes="violet")
D["Dragon Slayer"] = sw(L=30, bt="slab", W=5, gl=6, blade="iron", gripm="leather", pommel="iron", guardm="iron", gh=2)
D["Glass Sword"] = sw(L=22, bt="glass", W=3, gripm="white", pommel="glass", guardm="glass")
D["Gladius"] = sw(L=17, bt="leaf", W=3, blade="steel", gripm="bone", pommel="brass", guardm="brass", gh=1)
D["Soul Reaver"] = sw(L=28, bt="crescent", W=3, curve=4, widen=2, alpha=215, blade="ghost", gripm="obsidian", pommel="teal", guard="bat", guardm="slate", soul=True, runes="teal")

# polearms
def pa(**k): return ("polearm", k)
D["Spear"] = pa(L=22, shaft="wood", head="leaf", headm="steel")
D["Pike"] = pa(L=28, shaft="oak", head="pike", headm="iron")
D["Halberd"] = pa(L=24, shaft="darkwood", head="halberd", headm="steel", bands=(18,))
D["Trident Spear"] = pa(L=22, shaft="bronze", head="trident", headm="bronze")
D["Lance"] = pa(L=18, shaft="white", head="lance", headm="silver", bands=(6, 12), bandm="royal")
D["Glaive"] = pa(L=22, shaft="redwood", head="glaive", headm="silver", tassel="e03a3a")
D["Dragon Lance"] = pa(L=24, shaft="crimson", head="dragon", headm="palegold", bands=(8, 16), bandm="gold")
D["Partisan"] = pa(L=24, shaft="darkwood", head="partisan", headm="steel", tassel="ffd84a")
D["Javelin"] = pa(L=16, shaft="birch", head="javelin", headm="iron")
D["Lightning Spear"] = pa(L=24, shaft="storm", head="lightning", bands=(6, 12, 18), bandm="copper")
D["Gungnir"] = pa(L=26, shaft="darkwood", head="gungnir", bands=(5, 10, 15, 20), bandm="gold")

# axes
def ax(**k): return ("axe", k)
D["Hatchet"] = ax(L=12, shaft="wood", head="hatchet", headm="steel")
D["Battle Axe"] = ax(L=16, shaft="darkwood", head="bearded", headm="steel", wrap="leather")
D["Great Axe"] = ax(L=18, shaft="darkwood", head="double", headm="iron", wrap="leather")
D["Executioner's Axe"] = ax(L=17, shaft="obsidian", head="execution", headm="iron", blood=True)
D["Viking Axe"] = ax(L=17, shaft="oak", head="viking", headm="steel", wrap="khaki")
D["Twin Axe"] = ax(L=14, shaft="wood", head="bearded", headm="silver", twin=True)
D["Woodcutter"] = ax(L=15, shaft="birch", head="hatchet", headm="red")
D["Ice Pick Axe"] = ax(L=15, shaft="frost", head="icepick", headm="ice")
D["Worldsplitter"] = ax(L=19, shaft="obsidian", head="splitter", headm="violet", glow="magenta", wrap="gold")

# hammers
def hm(**k): return ("hammer", k)
D["Warhammer"] = hm(L=16, shaft="darkwood", head="war", headm="iron", wrap="leather")
D["Sledgehammer"] = hm(L=18, shaft="birch", head="sledge", headm="gunmetal")
D["Thunder Hammer"] = hm(L=17, shaft="storm", head="sledge", headm="storm", runes="shock", bolt=True, trim="ffd84a")
D["Earthshaker"] = hm(L=18, shaft="oak", head="sledge", headm="stone", runes="green", trim="566e36")
D["Mace"] = hm(L=14, shaft="iron", head="mace", headm="iron")
D["Morning Star"] = hm(L=13, shaft="darkwood", head="star", headm="iron")
D["Frost Hammer"] = hm(L=17, shaft="silver", head="sledge", headm="ice", ice=True)
D["Molten Hammer"] = hm(L=17, shaft="char", head="sledge", headm="char", runes="fire", trim="ff8a24")
D["Doom Hammer"] = hm(L=18, shaft="obsidian", head="sledge", headm="obsidian", skull=True, runes="red", trim="crimson")
D["Bone Club"] = hm(L=10, shaft="bone", head="club", headm="bone", capm="bone")
D["Meteor Hammer"] = hm(L=17, shaft="char", head="rock", headm="stone", glow="fire")

# daggers & fists
D["Dagger"] = ("dagger", dict(kind="dagger"))
D["Stiletto"] = ("dagger", dict(kind="stiletto", blade="silver", gripm="black", L=15))
D["Kris"] = ("dagger", dict(kind="kris", blade="steel", gripm="darkwood", guardm="gold", L=15))
D["Assassin's Blade"] = ("dagger", dict(kind="assassin", blade="gunmetal", gripm="black", guardm="crimson", L=14))
D["Shadow Dagger"] = ("dagger", dict(kind="shadow", gripm="plum", guardm="obsidian", L=14))
D["Poison Shiv"] = ("dagger", dict(kind="shiv", blade="iron", L=12))
D["Twin Daggers"] = ("dagger", dict(kind="twin", blade="steel", gripm="leather"))
D["Butterfly Knife"] = ("dagger", dict(kind="butterfly", blade="chrome"))
D["Frost Fang"] = ("dagger", dict(kind="fang", blade="ice", gripm="frost", guardm="silver", L=13, glow="ice"))
D["Venom Fang"] = ("dagger", dict(kind="fang", blade="bone", gripm="tox", guardm="tox", L=13, glow="poison"))
D["Brass Knuckles"] = ("fist", dict(kind="knuckles", m="brass"))
D["Gauntlets"] = ("fist", dict(kind="gauntlet", m="steel", cuff="leather"))
D["Power Fist"] = ("fist", dict(kind="power", m="toyyellow"))
D["Iron Fist"] = ("fist", dict(kind="iron", m="iron", cuff="iron"))
D["Boxing Gloves"] = ("fist", dict(kind="boxing", m="red"))
D["Titan Gauntlet"] = ("fist", dict(kind="titan", m="gold", cuff="crimson"))

# throwables
for nm, k in (("Shuriken", "shuriken"), ("Kunai", "kunai"), ("Boomerang", "boomerang"), ("Chakram", "chakram"), ("Throwing Axe", "throwaxe"),
              ("Saw Blade", "saw"), ("Ninja Stars", "stars"), ("Card Deck", "cards"), ("Bone Toss", "bone"), ("Snowballs", "snowballs"),
              ("Lucky Dice", "dice"), ("Carrot Darts", "carrots"), ("Donut Discs", "donut"), ("Fish Toss", "fish"), ("Feather Darts", "feathers")):
    D[nm] = ("throw", dict(kind=k))

# odd melee
for nm, k in (("Frying Pan", "pan"), ("Baguette", "baguette"), ("Wet Fish", "wetfish"), ("Umbrella", "umbrella"), ("Air Guitar", "guitar"),
              ("Giant Carrot", "carrot"), ("Broom", "broom"), ("Lollipop", "lollipop"), ("Plunger", "plunger"), ("Trident", "trident"),
              ("Reaper's Scythe", "scythe"), ("Pickaxe", "pickaxe"), ("Wrench", "wrench"), ("Torch Club", "torch"), ("Candy Cane", "candycane"),
              ("Thorny Rose", "rose"), ("Giant Bone", "bone"), ("Chopsticks", "chopsticks")):
    D[nm] = ("oddmelee", dict(kind=k))

# family bases: name suffix -> (archetype, params with m1/m2/m3/wood slots)
BASES = {
    "Pistol": ("semi", dict(L=12, slide="$m1", frame="$m2", grip="$m3")),
    "Revolver": ("revolver", dict(bl=7, frame="$m1", cyl="$m2", grip="$wood")),
    "Rifle": ("longgun", dict(RIF, rcv="$m1", stockm="$wood", hgm="$m2", gripm="$m3", magm="$m2", mag="curved", ml=5, muzzle="comp", mzm="$m2")),
    "Carbine": ("longgun", dict(RIF, rcv="$m1", sl=5, stockm="$m2", stock="wire", hgm="$m2", hg="vent", hl=5, bl=3, gripm="$m3", magm="$m2", optic="rds")),
    "Battle Rifle": ("longgun", dict(RIF, rcv="$m1", rh=5, hy0=0, hy1=4, stockm="$wood", hgm="$m2", hl=8, bl=5, gripm="$m3", magm="$m2", ml=5, muzzle="brake", mzm="$m2", ex=("handle",))),
    "Shotgun": ("longgun", dict(SG, rcv="$m1", stockm="$wood", pumpm="$m2", hl=9, bl=3)),
    "Scattergun": ("longgun", dict(SG, stock="pad", sl=4, rcv="$m1", stockm="$m2", grip=True, gx=0, gripm="$m3", hg="fore", hl=4, bl=3, bt=3, pumpm="$m2", muzzle="bell")),
    "Breath": ("longgun", dict(SG, rcv="$m1", stockm="$wood", stock="solid", grip=True, gripm="$m3", pumpm="$m2", hl=7, bl=2, muzzle="dragon", mzm="$m1", hornm="bone")),
    "Sniper": ("longgun", dict(SN, rcv="$m1", stockm="$wood", hgm="$m2", gripm="$m3", magm="$m2", scopem="$m2")),
    "Gatling": ("gatling", dict(housing="$m1", barrel="$m2", clampm="$m3", ammo="box", boxm="$m2")),
    "Laser": ("energy", dict(body="sleek", L=16, m1="$m1", m2="$m2", glow="red", em="ring", stock=True, stockm="$m2", cells=2, stripe=True)),
    "Blaster": ("energy", dict(body="boxy", L=12, m1="$m1", m2="$m2", glow="cyan", em="lens", cells=2)),
    "Bazooka": ("launcher", dict(kind="tube", m1="$m1", m2="$m2", L=21)),
    "Launcher": ("launcher", dict(kind="rpg", m1="$m1", m2="$m2", L=16, headm="$m2", shieldm="$wood")),
    "Bow": ("bow", dict(H=10, dep=5, rec=1, limb="$m1", gripm="$m3", tipm="$m2")),
    "Crossbow": ("crossbow", dict(stockm="$wood", prod="$m1", railm="$m2")),
    "Wand": ("staff", dict(L=11, shaft="$wood", head="$head", glow="$glow", bands=(4,), bandm="$m2", crysm="ice")),
    "Staff": ("staff", dict(L=21, shaft="$wood", head="$head", glow="$glow", bandm="$m2", crysm="ice", clawm="$m2")),
    "Sword": ("sword", dict(L=24, W=3, blade="$m1", gripm="$m3", pommel="$m2", guardm="$m2", gh=3)),
    "Blade": ("sword", dict(L=24, W=3, blade="$m1", gripm="$m3", pommel="$m2", guardm="$m2", gh=2)),
    "Spear": ("polearm", dict(L=24, shaft="$wood", head="partisan", headm="$m1", bands=(18,), bandm="$m2")),
    "Hammer": ("hammer", dict(L=17, shaft="$wood", head="war", headm="$m1", wrap="$m3")),
    "SMG": ("longgun", dict(SMG, rcv="$m1", hgm="$m2", gripm="$m3", stockm="$m2", magm="$m2", muzzle="comp", mzm="$m2")),
    "Uzi": ("longgun", dict(SMG, rcv="$m1", stock="fold", stockm="$m2", sl=2, rl=9, hl=1, bl=3, mag="grip", gx=3, ml=4, gripm="$m3", magm="$m2", optic="iron", ex=("ribs",))),
}

ARCH = {"sword": sword, "polearm": polearm, "axe": axe, "hammer": hammer, "dagger": dagger, "fist": fist, "throw": throw, "oddmelee": oddmelee, "bow": bow, "crossbow": crossbow, "staff": staff, "launcher": launcher, "book": book, "trinket": trinket, "energy": energy, "gatling": gatling, "blower": blower, "longgun": longgun, "semi": semi, "revolver": revolver, "derringer": derringer, "flintlock": flintlock, "flare": flare, "nailgun": nailgun,
        "peashooter": peashooter, "waterpistol": waterpistol, "toyblaster": toyblaster, "dartgun": dartgun, "stungun": stungun,
        "energy_pistol": energy_pistol, "coinflipper": coinflipper, "minicannon": minicannon, "cardshark": cardshark, "pacifier": pacifier}


EL_GLOWN = {1: "fire", 2: "ice", 3: "poison", 4: "shock"}


def resolve(w):
    n = w["name"]
    if n in D:
        a, p = D[n]
        return a, dict(p), None
    words = n.split(" ")
    tier = words[0] if words[0] in TIERS else None
    rest = " ".join(words[1:]) if (tier or w.get("elem")) else n
    for k in sorted(BASES, key=len, reverse=True):
        if rest.endswith(k):
            a, p = BASES[k]
            mats = dict(TIER_MAT[tier] if tier else EL_MAT.get(w.get("elem"), TIER_MAT["Veteran"]))
            el = w.get("elem", 0)
            mats["head"] = {1: "flame", 2: "cluster", 3: "flask", 4: "fork"}.get(el) or {"Veteran": "orb", "Elite": "crystal", "Royal": "crown", "Ancient": "rune", "Mythic": "star"}.get(tier, "orb")
            mats["glow"] = EL_GLOWN.get(el) or {"Veteran": "orange", "Elite": "red", "Royal": "blue", "Ancient": "teal", "Mythic": "magenta"}.get(tier, "violet")
            p = {kk: (mats[v[1:]] if isinstance(v, str) and v.startswith("$") else v) for kk, v in p.items()}
            if w.get("elem"): p["glow"] = EL_GLOWN[w["elem"]]
            if a == "bow": p["runes"] = mats["glow"]
            if a == "staff" and tier == "Mythic": p["headm"] = "palegold"; p["trail"] = True
            if a == "staff" and tier == "Royal": p["headm"] = "gold"
            elif tier and a == "energy": p["glow"] = {"Veteran": "orange", "Elite": "red", "Royal": "blue", "Ancient": "teal", "Mythic": "magenta"}[tier]
            return a, p, tier
    return None, None, None


def special_marks(s, d):
    g = getattr(s, "g", None)
    if not g: return
    bx, by0, bx1, by1 = g["body"]
    if d.get("star"):
        cx = bx + 5; cy = (by0 + by1) // 2
        s.pxs([(cx, cy - 1), (cx - 1, cy), (cx, cy), (cx + 1, cy), (cx, cy + 1)], "ffd84a")
        s.top(s.muz[0], s.muz[1] - 2, GLOW["gold"][1]); s.top(s.muz[0] + 1, s.muz[1] - 1, GLOW["gold"][2])
    if d.get("hex"):
        for i, x in enumerate(range(bx + 2, bx1 - 1, 2)): s.px(x, by0 + 1 + (i % 2), GLOW["violet"][1])
        s.px(s.grip[0], s.grip[1], GLOW["magenta"][2])
    if d.get("inf"):
        cx = bx + 5; cy = by0 + 1
        s.pxs([(cx - 2, cy), (cx - 1, cy - 1), (cx, cy), (cx + 1, cy + 1), (cx + 2, cy), (cx + 1, cy - 1), (cx - 1, cy + 1)], GLOW["magenta"][1])
        s.hl(bx, bx1, by0, "fff6b0")
        s.rect(s.grip[0] - 1, s.grip[1] - 1, s.grip[0], s.grip[1] + 1, "g:magenta", style="glow")


def build_weapon(w, extra=None):
    a, p, tier = resolve(w)
    if a is None:
        return None
    if extra: p.update(extra)
    s = Smith(w["name"])
    ARCH[a](s, p)
    special_marks(s, p)
    if (w.get("elem") and w["name"] not in D and a not in ("staff", "bow")) or p.get("forceel"):
        apply_element(s, w.get("elem"), p)
    muz = s.muz
    if p.get("empty") and a == "launcher": s.muz = (p.get("L", 16) + 1, s.muz[1])
    apply_tier(s, tier, a)
    s.muz = muz
    if p.get("a"):
        s.parts = [(pts, rp, st, gl, gr, p["a"]) for pts, rp, st, gl, gr, _ in s.parts]
    return s


def anim_frames(w):
    a, p, tier = resolve(w)
    if a == "gatling" and "spin" in w.get("flags", ""):
        n = p.get("nb", 3)
        return [dict(spin=k) for k in range(n)]
    if a == "bow":
        return [dict(draw=0), dict(draw=1), dict(draw=2)]
    if a == "crossbow" or (a == "launcher" and p.get("kind") == "rpg"):
        return [dict(empty=False), dict(empty=True)]
    return []


def render_anim(w):
    frames = anim_frames(w)
    if not frames: return []
    ss = [build_weapon(w, f) for f in frames]
    for s in ss: s.render()
    bb = (min(s.bounds[0] for s in ss), min(s.bounds[1] for s in ss), max(s.bounds[2] for s in ss), max(s.bounds[3] for s in ss))
    return [s.render(bb) for s in ss]


def render_arrow(w):
    a, p, tier = resolve(w)
    if a == "bow":
        dep = p.get("dep", 5)
        return projectile_arrow(p, dep + 5 + dep + 2).render()
    if a == "crossbow":
        L = p.get("L", 15)
        return projectile_arrow(p, L + 1, thick=2 if L >= 19 else 1, bolt=True).render()
    return None


def render_weapon(w):
    a, p, tier = resolve(w)
    s = Smith(w["name"])
    if a is None:
        return None
    if a == "gatling": p["spin"] = 0
    ARCH[a](s, p)
    special_marks(s, p)
    if (w.get("elem") and w["name"] not in D and a not in ("staff", "bow")) or p.get("forceel"):
        apply_element(s, w.get("elem"), p)
    apply_tier(s, tier, a)
    if p.get("a"):
        s.parts = [(pts, rp, st, gl, gr, p["a"]) for pts, rp, st, gl, gr, _ in s.parts]
    return s.render()
