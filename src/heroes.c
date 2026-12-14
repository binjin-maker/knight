#include "game.h"

Player P;

const HeroDef HDEF[NHERO] = {
    {"Vanguard", "the Steadfast", "Dual Wield", "Fires both weapons at once for 6s.", 0, 7, 6, 180, 0, 0, 0, 84, 16, "Old Pistol", "Elite Pistol"},
    {"Drifter", "the Quick", "Combat Roll", "Roll through danger, untouchable. 2 charges.", 1, 5, 4, 180, 10, 0, 1, 90, 2.2f, "Rusty Revolver", "Desert Hawk"},
    {"Hexer", "the Stormcaller", "Chain Lightning", "Lightning arcs between up to 6 foes and stuns them.", 2, 3, 5, 260, 5, 0, 2, 82, 8, "Wand of Sparks", "Thunder Staff"},
    {"Ranger", "of the Wilds", "Thornbind", "Vines root and shred every foe in an area.", 3, 5, 3, 200, 10, 350, 3, 88, 11, "Short Bow", "Hunter's Bow"},
    {"Alchemist", "the Brewer", "Toxic Flask", "Lob a flask that leaves a lingering poison cloud.", 4, 6, 4, 180, 5, 450, 4, 84, 8, "Dart Pistol", "Toxic Revolver"},
    {"Tinker", "the Builder", "Auto-Turret", "Deploy a turret that shoots nearby foes for 14s.", 5, 6, 4, 190, 0, 600, 5, 84, 15, "Nail Gun", "Rivet Driver"},
    {"Nocturne", "the Pale", "Blood Drain", "Drain life from nearby foes and heal yourself.", 6, 6, 4, 180, 5, 750, 6, 86, 14, "Bone Toss", "Feather Darts"},
    {"Templar", "the Radiant", "Holy Aegis", "Become untouchable for 3s and reflect bullets.", 7, 4, 8, 160, 0, 900, 7, 82, 16, "Mace", "Morning Star"},
    {"Cleric", "the Merciful", "Sanctuary", "A holy circle that heals and restores armor.", 8, 4, 5, 230, 0, 1000, 8, 82, 22, "Apprentice Wand", "Wizard's Wand"},
    {"Berserker", "the Unbroken", "Whirlwind", "Spin with your blade, shredding foes and bullets.", 9, 8, 3, 160, 0, 1200, 9, 86, 11, "Hatchet", "Viking Axe"},
    {"Unit-7", "the Machine", "Missile Swarm", "Unleash 10 homing missiles.", 10, 4, 7, 210, 0, 1350, 10, 82, 13, "Zapper", "Ion Blaster"},
    {"Shade", "the Silent", "Shadow Strike", "Dash through foes. Kills refresh the cooldown.", 11, 4, 4, 180, 20, 1500, 11, 92, 6, "Shuriken", "Ninja Stars"},
};

const char *const BUFF_NAMES[NBUFF] = {
    "Piercing Crits", "Wide Blasts", "Extra Pellets", "Deflection", "Quick Draw", "Armor Cap", "Sure-Footed", "Antidote",
    "Fireproof", "Haggler", "Vampiric", "Strong Brews", "Energy Siphon", "Time Warp", "Gem Hunter", "Vitality",
    "Pack Leader", "Shield Burst", "Crate Raider", "Steady Hands", "Quick Recovery", "Statue Echo", "Frostproof",
    "Ricochet", "Third Hand", "Elemental Crits", "Arcane Focus", "Plated", "Long Reach", "Big Battery", "Combo Shot", "Trigger Happy"};
const char *const BUFF_DESCS[NBUFF] = {
    "Critical hits pierce through enemies.", "Explosions and lasers are 40% bigger.", "Shotguns fire 2 extra pellets.",
    "Melee swings send bullets back at enemies.", "Charge weapons charge 40% faster.", "A hit that breaks your armor can't reach your health.",
    "Immune to contact damage.", "Immune to poison and slows. Your poison hurts more.", "Immune to burning and lava. Your fire hurts more.",
    "Shop and statue prices are 30% lower.", "8% chance to heal 1 HP on kill.", "Potions are 50% stronger.",
    "Kills often restore energy.", "Enemy bullets are 20% slower. Bigger pickup magnet.", "+25% gems at the end of the run.",
    "+4 max HP and heal 4.", "Turrets and allies hit 50% harder.", "Losing your armor blasts away nearby bullets.",
    "Broken crates can drop health potions.", "Less spread, +10% crit, stronger homing.", "Skill cooldowns are 25% shorter.",
    "Statue blessings are twice as strong.", "Immune to freezing. Your freezes last longer.", "Bullets and lasers bounce off walls.",
    "Carry a third weapon.", "Elemental crits hit 25% harder.", "Staffs and wands deal 30% more damage.", "+1 max armor.",
    "Melee reach +50%.", "+100 max energy.", "Burst weapons fire an extra shot.", "+10% fire rate."};

bool buff_has(int b) { return b >= 0 && b < NBUFF && G.buffs[b] > 0; }
const char *buff_name(int b) { return BUFF_NAMES[b]; }
const char *buff_desc(int b) { return BUFF_DESCS[b]; }

void buff_pick_roll(void) {
    int pool[NBUFF], n = 0;
    for (int i = 0; i < NBUFF; i++)
        if (!G.buffs[i]) pool[n++] = i;
    for (int k = 0; k < 3; k++) {
        if (n == 0) { G.buffChoice[k] = rand() % NBUFF; continue; }
        int j = rand() % n;
        G.buffChoice[k] = pool[j];
        pool[j] = pool[--n];
    }
    G.buffPick = true;
    G.buffSel = 0;
    G.buffOpenT = 0;
}

void buff_take(int b) {
    G.buffs[b]++;
    if (b == B_VITALITY) { P.hpMax += 4; P.hp += 4; }
    if (b == B_PLATED) { P.armorMax += 1; P.armor = P.armorMax; }
    if (b == B_BATTERY) { P.energyMax += 100; P.energy += 100; }
    if (b == B_THIRDHAND) {}
    G.buffPick = false;
    if (G.blessOwed > 0) {
        G.blessOwed--;
        buff_pick_roll();
    } else G.blessOf = 0;
    run_write();
    sfx(S_buff, 0.7f, 1.f);
    part_burst(P.pos, 24, 90, 0.8f, 2, rgba(255, 230, 120, 255), PA_DOT);
}

static const char *STATUE_NAMES[6] = {"Statue of the Warrior", "Statue of the Priest", "Statue of the Hunter", "Statue of the Sage", "Statue of the Guardian", "Statue of the Engineer"};
static const char *STATUE_DESCS[6] = {"+30% damage on this floor", "Regenerate energy on this floor", "+20% crit chance on this floor",
                                      "Skills recharge 40% faster on this floor", "+2 max armor on this floor", "+15% fire rate on this floor"};
const char *statue_name(int k) { return STATUE_NAMES[k % 6]; }
const char *statue_desc(int k) { return STATUE_DESCS[k % 6]; }
int statue_price(int k) {
    int base = (k == 1 ? 14 : 18) + G.area * 8;
    return buff_has(B_HAGGLE) ? base * 7 / 10 : base;
}

static float echo(void) { return buff_has(B_ECHO) ? 2.f : 1.f; }

void statue_use(Prop *pr) {
    if (pr->used) { ui_msg("The statue is silent."); return; }
    int price = statue_price(pr->sub);
    if (P.gold < price) { sfx(S_error, 0.5f, 1.f); ui_msg("Not enough gold"); return; }
    P.gold -= price;
    pr->used = true;
    P.statue = pr->sub;
    P.statueT = 9999;
    if (pr->sub == 4) { P.armorMax += (int)(2 * echo()); P.armor = P.armorMax; G.statueBonus = (int)(2 * echo()); }
    sfx(S_levelup, 0.7f, 1.f);
    part_burst(pr->pos, 30, 70, 1.0f, 2, rgba(255, 240, 160, 255), PA_EMBER);
    ui_banner(statue_name(pr->sub), statue_desc(pr->sub));
}

float player_dmg_mult(int cls) {
    float m = 1.f;
    if (P.statue == 0 && P.statueT > 0) m *= 1.f + 0.3f * echo();
    if ((cls == WC_STAFF) && buff_has(B_STAFF)) m *= 1.3f;
    if (P.hero == 9 && (cls >= WC_SWORD && cls <= WC_FIST)) m *= 1.3f;
    if (P.hero == 2 && cls == WC_STAFF) m *= 1.15f;
    return m;
}

float player_rate_mult(void) {
    float m = 1.f;
    if (buff_has(B_TRIGGER)) m *= 1.1f;
    if (P.statue == 5 && P.statueT > 0) m *= 1.f + 0.15f * echo();
    return m;
}

static const int HUP_COST[HERO_MAXLV + 1] = {0, 200, 400, 650, 1000, 1400, 1900, 2500, 0};
static const char *const HUP_DESC[HERO_MAXLV + 1] = {"", "", "+1 max HP", "+1 max armor", "Rare starter weapon", "+5% crit chance", "+1 max HP", "Skill 15% faster", "+1 armor, +60 energy"};

int hero_lv(int h) {
    int l = h >= 0 && h < NHERO ? SD.heroLv[h] : 1;
    return l < 1 ? 1 : l > HERO_MAXLV ? HERO_MAXLV : l;
}
int hero_up_cost(int lv) { return lv >= 1 && lv < HERO_MAXLV ? HUP_COST[lv] : 0; }
const char *hero_up_desc(int lv) { return lv >= 2 && lv <= HERO_MAXLV ? HUP_DESC[lv] : ""; }

void hero_stats(int h, int lv, int *hp, int *armor, int *energy, int *crit, float *cd) {
    const HeroDef *d = &HDEF[h];
    *hp = d->hp + (lv >= 2) + (lv >= 6);
    *armor = d->armor + (lv >= 3) + (lv >= 8);
    *energy = d->energy + (lv >= 8 ? 60 : 0);
    *crit = d->crit + (lv >= 5 ? 5 : 0);
    *cd = d->skillCd * (lv >= 7 ? 0.85f : 1.f);
}

const char *hero_start_weapon(int h, int lv) { return lv >= 4 ? HDEF[h].rareWeapon : HDEF[h].startWeapon; }

float hero_cd(void) {
    int hp, ar, en, cr;
    float cd;
    hero_stats(P.hero, hero_lv(P.hero), &hp, &ar, &en, &cr, &cd);
    return cd;
}

bool hero_upgrade(int h) {
    int lv = hero_lv(h), c = hero_up_cost(lv);
    if (lv >= HERO_MAXLV || SD.gems < c) return false;
    SD.gems -= c;
    SD.heroLv[h] = lv + 1;
    save_write();
    return true;
}

void player_reset(int hero, bool keepRun) {
    const HeroDef *h = &HDEF[hero];
    if (!keepRun) {
        memset(&P, 0, sizeof P);
        P.hero = hero;
        int hp, ar, en, cr;
        float cd;
        hero_stats(hero, hero_lv(hero), &hp, &ar, &en, &cr, &cd);
        P.hpMax = P.hp = hp;
        P.armorMax = P.armor = ar;
        P.energyMax = P.energy = en;
        P.crit = cr;
        P.wpn[0] = weapon_by_name(hero_start_weapon(hero, hero_lv(hero)));
        P.wcount = 1;
        P.wcur = 0;
        P.face = 1;
        P.skillCharges = 2;
        weapon_found(P.wpn[0]);
    } else {
        if (G.statueBonus) { P.armorMax -= G.statueBonus; G.statueBonus = 0; }
        P.armor = P.armorMax;
        P.statue = -1;
        P.statueT = 0;
    }
    P.dead = false;
    P.invT = 1.0f;
    P.burnT = P.poisonT = P.freezeT = P.slowT = 0;
    P.skillT = P.skillT2 = 0;
    P.dualWield = false;
    P.charge = P.spin = 0;
    P.burstLeft = 0;
    P.dodgeT = 0;
    P.meleeT = 0;
    if (!keepRun) P.statue = -1;
}

float skill_cd_frac(void) {
    const HeroDef *h = &HDEF[P.hero];
    (void)h;
    if (P.hero == 1) return P.skillCharges > 0 ? 0 : clampf(P.skillCd / hero_cd(), 0, 1);
    return clampf(P.skillCd / hero_cd(), 0, 1);
}

static float cd_mult(void) {
    float m = 1.f;
    if (buff_has(B_COOLDOWN)) m *= 0.75f;
    if (P.statue == 3 && P.statueT > 0) m *= buff_has(B_ECHO) ? 0.4f : 0.6f;
    return m;
}

void skill_use(void) {
    const HeroDef *h = &HDEF[P.hero];
    if (P.dead || P.freezeT > 0) return;
    float area = 1.f + G.area * 0.5f;
    if (P.hero == 1) {
        if (P.skillCharges <= 0 || P.dodgeT > 0) return;
        P.skillCharges--;
        if (P.skillCd <= 0) P.skillCd = hero_cd();
        Vector2 d = P.vel;
        if (Vector2Length(d) < 5) d = vpolar(P.aim, 1);
        P.dodgeDir = Vector2Normalize(d);
        P.dodgeT = 0.3f;
        sfx(S_dodge, 0.6f, 1.2f);
        return;
    }
    if (P.skillCd > 0) return;
    P.skillCd = hero_cd() * cd_mult();
    sfx(S_skill, 0.6f, 1.f);
    switch (P.hero) {
    case 0:
        P.dualWield = true;
        P.skillT = 6;
        part_burst(P.pos, 20, 70, 0.5f, 2, rgba(255, 220, 120, 255), PA_DOT);
        break;
    case 2: {
        Enemy *t = nearest_enemy(mouseW, 120, -1);
        if (!t) t = nearest_enemy(P.pos, 200, -1);
        if (!t) { P.skillCd = 0.5f; return; }
        chain_lightning(P.pos, 14 * area, 6, -1);
        for (int i = 0; i < MAX_EN; i++)
            if (en[i].on && vdist(en[i].pos, t->pos) < 110 && !(EDEF[en[i].type].flags & EF_BOSS)) en[i].stunT = fmaxf(en[i].stunT, 1.2f);
        sfx(S_shock, 0.6f, 1.f);
        shake_add(2);
    } break;
    case 3:
        zone_add(2, mouseW, 48, 3.5f, false);
        part_burst(mouseW, 20, 60, 0.6f, 2, rgba(90, 200, 70, 255), PA_DOT);
        break;
    case 4: {
        Bullet *b = bullet_add(false, PJ_GLOB, player_hand(), P.aim, 0, 8 * area, rgba(140, 230, 80, 255));
        if (b) {
            Vector2 tgt = mouseW;
            float d = vdist(P.pos, tgt);
            if (d > 180) tgt = Vector2Add(P.pos, Vector2Scale(Vector2Subtract(tgt, P.pos), 180 / d));
            b->flags = WF_ARC | WF_EXPLODE;
            b->start = player_hand();
            b->tgt = tgt;
            b->life = b->maxLife = 0.6f;
            b->elem = EL_POISON;
            b->radius = 42;
            b->r = 4;
        }
    } break;
    case 5:
        ally_add(0, Vector2Add(P.pos, vpolar(P.aim, 12)), 14);
        part_burst(P.pos, 16, 60, 0.5f, 2, rgba(240, 180, 50, 255), PA_SQUARE);
        break;
    case 6: {
        int healed = 0;
        for (int k = 0; k < 4; k++) {
            Enemy *best = NULL;
            float bd = 100;
            for (int i = 0; i < MAX_EN; i++) {
                Enemy *e = &en[i];
                if (!e->on || e->spawnT > 0 || e->iaux[2] == 777) continue;
                float d = vdist(P.pos, e->pos);
                if (d < bd) { bd = d; best = e; }
            }
            if (!best) break;
            best->iaux[2] = 777;
            for (int s = 0; s < 8; s++) {
                float t = s / 8.f;
                part_add(PA_DOT, (Vector2){best->pos.x + (P.pos.x - best->pos.x) * t, best->pos.y + (P.pos.y - best->pos.y) * t}, Vector2Scale(Vector2Subtract(P.pos, best->pos), 1.5f), 0.4f, 2, rgba(220, 30, 60, 255));
            }
            damage_enemy(best, 24 * area, EL_NONE, false, (Vector2){0, 0}, 0);
            if (healed < 2 && P.hp < P.hpMax) { P.hp++; healed++; }
        }
        for (int i = 0; i < MAX_EN; i++) if (en[i].iaux[2] == 777) en[i].iaux[2] = 0;
        if (healed) { dnum_text(P.pos, healed > 1 ? "+2" : "+1", rgba(255, 60, 90, 255)); sfx(S_heal, 0.5f, 0.8f); }
        else if (!nearest_enemy(P.pos, 100, -1)) P.skillCd = 0.5f;
    } break;
    case 7:
        P.skillT = 3;
        part_add(PA_RING, P.pos, (Vector2){0, 0}, 0.4f, 30, rgba(255, 230, 140, 255));
        break;
    case 8:
        zone_add(3, P.pos, 42, 5.5f, false);
        part_add(PA_RING, P.pos, (Vector2){0, 0}, 0.5f, 42, rgba(140, 255, 160, 255));
        break;
    case 9:
        P.skillT = 2.2f;
        P.skillT2 = 0;
        break;
    case 10:
        P.skillT = 1.0f;
        P.skillT2 = 0;
        P.skillCharges = 10;
        break;
    case 11: {
        Vector2 tgt = mouseW;
        P.dodgeDir = Vector2Normalize(Vector2Subtract(tgt, P.pos));
        P.skillT2 = 0.2f;
        P.skillT = 0.6f;
        for (int i = 0; i < MAX_EN; i++) en[i].iaux[2] = 0;
        sfx(S_dodge, 0.7f, 0.8f);
    } break;
    }
}

void skill_update(float dt) {
    const HeroDef *h = &HDEF[P.hero];
    float area = 1.f + G.area * 0.5f;
    if (P.hero == 1) {
        if (P.skillCharges < 2) {
            P.skillCd -= dt / cd_mult();
            if (P.skillCd <= 0) { P.skillCharges++; P.skillCd = P.skillCharges < 2 ? hero_cd() : 0; }
        } else P.skillCd = 0;
    } else if (P.skillCd > 0) P.skillCd -= dt;
    if (P.skillT > 0) {
        P.skillT -= dt;
        if (P.hero == 0 && P.skillT <= 0) P.dualWield = false;
        if (P.hero == 9) {
            P.skillT2 -= dt;
            if (P.skillT2 <= 0) {
                P.skillT2 = 0.16f;
                melee_arc_hit(P.pos, 0, 34 * (buff_has(B_REACH) ? 1.4f : 1.f), 6.3f, 7 * area, 0, P.crit, WF_MELEE | WF_KNOCK);
                sfx(S_swing, 0.35f, frange(0.9f, 1.2f));
            }
        }
        if (P.hero == 10 && P.skillCharges > 0) {
            P.skillT2 -= dt;
            if (P.skillT2 <= 0) {
                P.skillT2 = 0.09f;
                P.skillCharges--;
                Bullet *b = bullet_add(false, PJ_MISSILE, (Vector2){P.pos.x, P.pos.y - 10}, -1.5708f + frange(-1.2f, 1.2f), 170, 9 * area, rgba(255, 160, 60, 255));
                if (b) { b->flags = WF_HOMING | WF_EXPLODE; b->homing = 5; b->radius = 18; b->life = b->maxLife = 2.5f; }
                sfx(S_rocket, 0.35f, 1.3f);
            }
        }
    }
    if (P.hero == 11 && P.skillT2 > 0) {
        P.skillT2 -= dt;
        Vector2 p0 = P.pos;
        move_circle(&P.pos, Vector2Scale(P.dodgeDir, 560 * dt), 4);
        for (int i = 0; i < MAX_EN; i++) {
            Enemy *e = &en[i];
            if (!e->on || e->spawnT > 0 || e->iaux[2] == 555) continue;
            if (vdist(e->pos, P.pos) < 16) {
                e->iaux[2] = 555;
                damage_enemy(e, 26 * area, EL_NONE, rand() % 100 < 30, P.dodgeDir, 150);
                part_burst(e->pos, 8, 100, 0.3f, 1, rgba(255, 60, 70, 255), PA_SPARK);
            }
        }
        for (int s = 0; s < 3; s++) part_add(PA_SQUARE, Vector2Lerp(p0, P.pos, s / 3.f), (Vector2){0, 0}, 0.3f, 2, rgba(80, 40, 100, 200));
    }
}

void skill_draw(void) {
    float x = P.pos.x - icam.x, y = P.pos.y - icam.y;
    if (P.hero == 7 && P.skillT > 0) {
        float a = 0.5f + 0.2f * sinf(gtime * 10);
        DrawCircleLines((int)x, (int)y - 6, 16, cfade(rgba(255, 230, 140, 255), a + 0.3f));
        DrawCircle((int)x, (int)y - 6, 15, cfade(rgba(255, 230, 140, 255), 0.18f));
        glow_add(P.pos.x, P.pos.y - 6, 22, rgba(255, 220, 120, 70));
    }
    if (P.hero == 9 && P.skillT > 0) {
        for (int k = 0; k < 3; k++) {
            float a = gtime * 22 + k * 2.094f;
            Vector2 p = {x + cosf(a) * 26, y - 4 + sinf(a) * 18};
            DrawLineEx((Vector2){x, y - 4}, p, 2, rgba(255, 255, 255, 160));
        }
        DrawCircleLines((int)x, (int)y - 4, 30, rgba(255, 255, 255, 90));
    }
    if (P.hero == 0 && P.dualWield) glow_add(P.pos.x, P.pos.y - 6, 14, rgba(255, 210, 120, 60));
}

static void interact(void) {
    for (int i = 0; i < MAX_CHEST; i++) {
        Chest *c = &chests[i];
        if (c->on && !c->open && vdist(c->pos, P.pos) < (c->kind == CH_DOOM ? 26 : 20)) { chest_open(c); return; }
    }
    FloorWpn *f = fw_nearest(P.pos, 18);
    if (f) { player_take_weapon(f); return; }
    for (int i = 0; i < MAX_PICK; i++) {
        Pickup *k = &pick[i];
        if (!k->on || k->price <= 0 || vdist(k->pos, P.pos) > 16) continue;
        if (P.gold < k->price) { sfx(S_error, 0.5f, 1.f); ui_msg("Not enough gold"); return; }
        P.gold -= k->price;
        k->price = 0;
        sfx(S_buy, 0.6f, 1.f);
        return;
    }
    for (int i = 0; i < MAX_PROP; i++) {
        Prop *pr = &props[i];
        if (!pr->on || vdist(pr->pos, P.pos) > 22) continue;
        switch (pr->kind) {
        case PR_STATUE: statue_use(pr); return;
        case PR_MERCHANT: ui_msg("\"Have a look, adventurer!\""); sfx(S_blip, 0.4f, 1.f); return;
        case PR_HERO: {
            int h = pr->sub;
            if (SD.unlocked & (1u << h)) {
                if (P.hero == h) {
                    G.upgOpen = 1;
                    G.openT = gtime;
                    sfx(S_pause_in, 0.5f, 1.f);
                } else {
                    SD.hero = h;
                    Vector2 pp = P.pos;
                    player_reset(h, false);
                    P.pos = pp;
                    sfx(S_menu_sel, 0.6f, 1.f);
                    part_burst(P.pos, 20, 60, 0.5f, 2, rgba(255, 230, 140, 255), PA_DOT);
                    save_write();
                }
            } else if (SD.gems >= HDEF[h].price) {
                SD.gems -= HDEF[h].price;
                SD.unlocked |= 1u << h;
                SD.hero = h;
                Vector2 pp = P.pos;
                player_reset(h, false);
                P.pos = pp;
                sfx(S_fanfare, 0.6f, 1.f);
                ui_banner(HDEF[h].name, "has joined you!");
                save_write();
            } else { sfx(S_error, 0.5f, 1.f); ui_msg("Not enough gems"); }
        } return;
        case PR_CODEX: G.codexOpen = 1; G.codexSel = 0; G.openT = gtime; sfx(S_pause_in, 0.5f, 1.f); return;
        default: break;
        }
    }
}

void player_update(float dt) {
    const HeroDef *h = &HDEF[P.hero];
    if (P.dead) { P.deadT += dt; return; }
    bool input = !G.paused && !G.buffPick && !G.codexOpen && !G.upgOpen && !G.devOpen && G.fade <= 0.01f;
    Vector2 mv = {0, 0};
    if (input) {
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) mv.y -= 1;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) mv.y += 1;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) mv.x -= 1;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) mv.x += 1;
    }
    extern bool testFire;
    extern Vector2 testMove;
    if (testFire && (testMove.x || testMove.y)) mv = testMove;
    if (mv.x || mv.y) mv = Vector2Normalize(mv);
    float spd = h->speed;
    if (P.slowT > 0) spd *= 0.6f;
    if (P.hero == 9 && P.skillT > 0) spd *= 1.3f;
    if (P.freezeT > 0) spd = 0;
    Vector2 tv = Vector2Scale(mv, spd);
    float acc = clampf(dt * 16, 0, 1);
    P.vel.x += (tv.x - P.vel.x) * acc;
    P.vel.y += (tv.y - P.vel.y) * acc;
    if (P.dodgeT > 0) {
        P.dodgeT -= dt;
        move_circle(&P.pos, Vector2Scale(P.dodgeDir, 250 * dt), 4);
        if (fmodf(P.dodgeT, 0.04f) < dt) part_add(PA_SMOKE, (Vector2){P.pos.x, P.pos.y}, (Vector2){0, -6}, 0.35f, 3, rgba(220, 220, 230, 150));
    } else if (!(P.hero == 11 && P.skillT2 > 0)) {
        move_circle(&P.pos, Vector2Scale(P.vel, dt), 4);
    }
    bool moving = Vector2Length(P.vel) > 12;
    if (moving) {
        P.walkT += dt;
        P.stepT -= dt;
        if (P.stepT <= 0) { P.stepT = 0.28f; part_add(PA_SMOKE, (Vector2){P.pos.x - P.vel.x * 0.02f, P.pos.y + 1}, (Vector2){0, -4}, 0.4f, 2, rgba(220, 210, 200, 110)); }
    } else P.walkT = 0;
    Vector2 hand = player_hand();
    P.aim = angle_to(hand, mouseW);
    if (vdist(hand, mouseW) < 3) P.aim = P.face > 0 ? 0 : 3.14159f;
    if (P.meleeT <= 0) P.face = mouseW.x >= P.pos.x ? 1 : -1;
    if (P.invT > 0) P.invT -= dt;
    if (P.hurtFlash > 0) P.hurtFlash -= dt;
    if (P.armorT > 0) P.armorT -= dt;
    else if (P.armor < P.armorMax) {
        P.energyRegenT += dt;
        if (P.energyRegenT >= 1.0f) { P.energyRegenT = 0; P.armor++; sfx(S_blip, 0.15f, 1.8f); }
    }
    if (P.statue == 1 && P.statueT > 0) {
        static float acc2 = 0;
        acc2 += dt * 5 * echo();
        while (acc2 >= 1) { acc2 -= 1; if (P.energy < P.energyMax) P.energy++; }
    }
    P.dotT -= dt;
    if (P.burnT > 0) {
        P.burnT -= dt;
        if (fmodf(P.burnT, 0.1f) < dt) part_add(PA_EMBER, (Vector2){P.pos.x + frange(-4, 4), P.pos.y - frange(2, 12)}, (Vector2){0, -20}, 0.5f, 1, rgba(255, 150, 40, 255));
    }
    if (P.poisonT > 0) {
        P.poisonT -= dt;
        if (fmodf(P.poisonT, 0.15f) < dt) part_add(PA_DOT, (Vector2){P.pos.x + frange(-4, 4), P.pos.y - frange(2, 12)}, (Vector2){0, -14}, 0.6f, 2, rgba(140, 230, 90, 220));
    }
    if (P.dotT <= 0 && (P.burnT > 0 || P.poisonT > 0)) {
        P.dotT = P.burnT > 0 ? 1.0f : 1.5f;
        if (P.invT <= 0) damage_player(1, EL_NONE);
    }
    if (P.freezeT > 0) P.freezeT -= dt;
    if (P.slowT > 0) P.slowT -= dt;
    if (input) {
        float wh = GetMouseWheelMove();
        if ((IsKeyPressed(KEY_Q) || wh != 0) && P.wcount > 1) {
            int dir = wh > 0 ? -1 : 1;
            P.wcur = (P.wcur + dir + P.wcount) % P.wcount;
            P.charge = 0;
            P.spin = 0;
            P.burstLeft = 0;
            sfx(S_swap, 0.5f, 1.f);
            dnum_text((Vector2){P.pos.x, P.pos.y - 14}, WDEF[P.wpn[P.wcur]].name, rarity_col(WDEF[P.wpn[P.wcur]].rar));
        }
        if (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_F)) interact();
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_LEFT_SHIFT)) skill_use();
    }
    skill_update(dt);
    for (int i = 0; i < MAX_PROP; i++) {
        Prop *pr = &props[i];
        if (!pr->on || pr->kind != PR_PORTAL || G.fade > 0.01f) continue;
        if (vdist(pr->pos, P.pos) < 12) {
            if (G.state == ST_LOBBY) { G.fadeDir = 1; G.fadeAction = pr->sub == 2 ? 6 : 1; sfx(S_portal, 0.7f, pr->sub == 2 ? 0.8f : 1.f); }
            else if (G.state == ST_PLAY) { G.fadeDir = 1; G.fadeAction = 2; sfx(S_portal, 0.7f, 1.f); }
        }
    }
}

void player_draw(void) {
    const HeroDef *h = &HDEF[P.hero];
    int base = 0;
    switch (h->spr) {
    case 0: base = G_HERO_VANGUARD; break;
    case 1: base = G_HERO_DRIFTER; break;
    case 2: base = G_HERO_HEXER; break;
    case 3: base = G_HERO_RANGER; break;
    case 4: base = G_HERO_ALCHEMIST; break;
    case 5: base = G_HERO_TINKER; break;
    case 6: base = G_HERO_NOCTURNE; break;
    case 7: base = G_HERO_TEMPLAR; break;
    case 8: base = G_HERO_CLERIC; break;
    case 9: base = G_HERO_BERSERKER; break;
    case 10: base = G_HERO_UNIT7; break;
    default: base = G_HERO_SHADE; break;
    }
    if (P.dead) {
        spr(G_SHADOW, P.pos.x, P.pos.y + 1, false, rgba(255, 255, 255, 90));
        spr_rot_piv(base, P.pos.x, P.pos.y - 2, 8, 8, 1.5708f * P.face, false, rgba(200, 200, 200, 255));
        return;
    }
    int frame;
    bool moving = Vector2Length(P.vel) > 12;
    if (moving) frame = 2 + ((int)(P.walkT * 10)) % 4;
    else frame = ((int)(gtime * 2)) % 2;
    spr(G_SHADOW, P.pos.x, P.pos.y + 1, false, rgba(255, 255, 255, 90));
    skill_draw();
    if (P.invT > 0 && P.hurtFlash <= 0 && ((int)(P.invT * 20)) % 2) return;
    if (P.dodgeT > 0) {
        float a = P.dodgeT / 0.3f * 6.28f;
        spr_rot_piv(base + frame, P.pos.x, P.pos.y - 7, 8, 8, a * P.face, false, WHITE);
        return;
    }
    bool behind = sinf(P.aim) < -0.45f;
    if (behind) player_weapon_draw();
    bool flip = P.face < 0;
    Color tint = WHITE;
    if (P.freezeT > 0) tint = rgba(150, 210, 255, 255);
    if (P.hero == 11 && P.skillT2 > 0) tint = rgba(120, 80, 160, 160);
    spr(base + frame, P.pos.x, P.pos.y, flip, tint);
    if (P.hurtFlash > 0) spr_solid(base + frame, P.pos.x, P.pos.y, flip, rgba(255, 60, 60, (int)(200 * P.hurtFlash / 0.35f)));
    if (!behind) player_weapon_draw();
    if (P.freezeT > 0) DrawRectangleLines((int)(P.pos.x - 8 - icam.x), (int)(P.pos.y - 16 - icam.y), 16, 17, rgba(200, 240, 255, 220));
}
