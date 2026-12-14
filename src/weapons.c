#include "game.h"

Pickup pick[MAX_PICK];
FloorWpn fw[MAX_FW];
Chest chests[MAX_CHEST];
Prop props[MAX_PROP];

static float fireCd2, noAmmoT, beamSfxT, beamTick, beamCostT;

const char *wclass_name(int cls) {
    static const char *N[WC_COUNT] = {"Pistol", "SMG", "Rifle", "Shotgun", "Sniper", "Machine Gun", "Laser", "Blaster", "Launcher", "Bow", "Crossbow",
                                      "Staff", "Sword", "Spear", "Axe", "Hammer", "Dagger", "Fist", "Throwing", "Special", "Special"};
    return cls >= 0 && cls < WC_COUNT ? N[cls] : "?";
}

int weapon_by_name(const char *n) {
    for (int i = 0; i < NWEAPON; i++)
        if (!strcmp(WDEF[i].name, n)) return i;
    return 0;
}

void weapon_found(int wid) {
    if (wid < 0 || wid >= NWEAPON) return;
    SD.found[wid / 8] |= (unsigned char)(1 << (wid % 8));
}

bool weapon_is_found(int wid) { return wid >= 0 && wid < NWEAPON && (SD.found[wid / 8] & (1 << (wid % 8))); }

int weapon_energy_cost(int wid) { return WDEF[wid].cost; }

static bool is_melee(const WeaponDef *w) { return (w->flags & WF_MELEE) != 0; }

int roll_weapon_basic(int area) {
    static const float W[3][3] = {{60, 40, 0}, {38, 50, 12}, {22, 50, 28}};
    int row = area > 2 ? 2 : area;
    float x = frand() * 100;
    int rar = x < W[row][0] ? 0 : x < W[row][0] + W[row][1] ? 1 : 2;
    int cand[NWEAPON], n = 0;
    for (int i = 0; i < NWEAPON; i++)
        if (WDEF[i].rar == rar) cand[n++] = i;
    int pickw = cand[rand() % n];
    for (int k = 0; k < 3; k++) {
        int c = cand[rand() % n];
        if (!weapon_is_found(c)) { pickw = c; break; }
    }
    return pickw;
}

int roll_weapon_doom(int dun, const int *avoid, int navoid) {
    float leg = fminf(3.f + 0.75f * (dun - 1), 8.f), epic = fminf(25.f + 2.5f * (dun - 1), 35.f);
    float x = frand() * 100;
    int rar = x < leg ? 4 : x < leg + epic ? 3 : 2;
    int cand[NWEAPON], n = 0;
    for (int i = 0; i < NWEAPON; i++) {
        if (WDEF[i].rar != rar) continue;
        bool dup = false;
        for (int k = 0; k < navoid; k++) dup |= avoid[k] == i;
        if (!dup) cand[n++] = i;
    }
    if (!n) return roll_weapon(2, 1);
    int pickw = cand[rand() % n];
    for (int k = 0; k < 3; k++) {
        int c = cand[rand() % n];
        if (!weapon_is_found(c)) { pickw = c; break; }
    }
    return pickw;
}

int roll_weapon(int area, int bump) {
    static const float W[4][6] = {{40, 34, 18, 6, 1.6f, 0.4f}, {20, 30, 28, 15, 5, 2}, {8, 18, 30, 26, 13, 5}, {2, 8, 24, 32, 22, 12}};
    int row = area + bump;
    if (row > 3) row = 3;
    float tot = 0;
    for (int r = 0; r < 6; r++) tot += W[row][r];
    float x = frand() * tot;
    int rar = 0;
    for (int r = 0; r < 6; r++) {
        if (x < W[row][r]) { rar = r; break; }
        x -= W[row][r];
    }
    int cand[NWEAPON], n = 0;
    for (int i = 0; i < NWEAPON; i++)
        if (WDEF[i].rar == rar) cand[n++] = i;
    if (!n) return rand() % NWEAPON;
    int pickw = cand[rand() % n];
    for (int k = 0; k < 3; k++) {
        int c = cand[rand() % n];
        if (!weapon_is_found(c)) { pickw = c; break; }
    }
    return pickw;
}

Vector2 player_hand(void) { return (Vector2){P.pos.x + P.face * 3.f, P.pos.y - 5.f}; }

Vector2 weapon_muzzle(int wid, Vector2 hand, float ang, int face) {
    const WeaponDef *w = &WDEF[wid];
    float rx = (float)(w->mx - w->gx), ry = face < 0 ? (float)(w->gy - w->my) : (float)(w->my - w->gy);
    float c = cosf(ang), s = sinf(ang);
    return (Vector2){hand.x + rx * c - ry * s, hand.y + rx * s + ry * c};
}

static Color shot_col(const WeaponDef *w) {
    if (w->elem) return elem_col(w->elem);
    switch (w->proj) {
    case PJ_ORB: case PJ_BOLTP: return w->rar >= 2 ? rarity_col(w->rar) : rgba(120, 220, 255, 255);
    case PJ_SPARK: return rgba(210, 160, 255, 255);
    default: return rgba(255, 220, 90, 255);
    }
}

static float weapon_range_life(const WeaponDef *w) {
    if (w->proj == PJ_FLAME) return 0.45f;
    if (w->speed <= 0) return 1.5f;
    float range = w->cls == WC_SNIPER ? 520 : w->cls == WC_SHOTGUN ? 200 : 340;
    return clampf(range / w->speed, 0.35f, 2.6f);
}

static void fire_shot(int wid, Vector2 hand, float aim, int face, float chargeK, bool silent) {
    const WeaponDef *w = &WDEF[wid];
    float dm = w->dmg * player_dmg_mult(w->cls) * (1.f + G.area * 0.12f);
    if (chargeK >= 0) dm *= 0.45f + 0.85f * chargeK;
    int count = w->count + ((w->cls == WC_SHOTGUN && buff_has(B_PELLETS)) ? 2 : 0);
    float spread = w->spread * DEG2RAD * (buff_has(B_STEADY) ? 0.6f : 1.f);
    Vector2 m = weapon_muzzle(wid, hand, aim, face);
    if (solid_at(m.x, m.y)) m = hand;
    Color col = shot_col(w);
    int crit = w->crit + P.crit + (buff_has(B_STEADY) ? 10 : 0) + (P.statue == 2 && P.statueT > 0 ? 20 : 0);
    bool ring = w->spread >= 359;
    for (int k = 0; k < count; k++) {
        float a;
        if (ring) a = aim + k * 6.2832f / count;
        else if (count > 1 && w->cls != WC_SHOTGUN) a = aim + (k - (count - 1) * 0.5f) * (spread / fmaxf(1, count - 1));
        else a = aim + frange(-spread * 0.5f, spread * 0.5f);
        float sp = w->speed * frange(0.94f, 1.06f) * (chargeK >= 0 ? 0.7f + 0.3f * chargeK : 1.f);
        if (w->cls == WC_SHOTGUN) sp *= frange(0.85f, 1.1f);
        Bullet *b = bullet_add(false, w->proj, m, a, sp, dm, col);
        if (!b) continue;
        b->flags = w->flags;
        b->elem = w->elem;
        b->crit = rand() % 100 < crit;
        b->radius = w->radius;
        b->life = b->maxLife = weapon_range_life(w) * frange(0.95f, 1.05f);
        if (w->flags & WF_HOMING) b->homing = buff_has(B_STEADY) ? 5.f : 3.5f;
        if (w->flags & WF_BOUNCE) b->bounce = 2;
        if (buff_has(B_RICOCHET)) b->bounce += 1;
        if (w->flags & WF_BIG) b->r = 5;
        if (w->proj == PJ_ARROW && w->pspr > 0) b->pspr = w->pspr;
        if (w->proj == PJ_FLAME) { b->r = 2; b->flags |= WF_PIERCE; }
        if (chargeK >= 0.99f) b->flags |= WF_PIERCE;
        if ((w->flags & (WF_ARC | WF_RAIN))) {
            Vector2 tgt = mouseW;
            float d = vdist(hand, tgt);
            if (d > 170) tgt = Vector2Add(hand, Vector2Scale(Vector2Subtract(tgt, hand), 170 / d));
            if (count > 1) tgt = (Vector2){tgt.x + frange(-18, 18), tgt.y + frange(-18, 18)};
            b->flags |= WF_ARC;
            b->start = m;
            b->tgt = tgt;
            b->life = b->maxLife = 0.45f + vdist(m, tgt) / 400.f;
        }
        if (w->proj == PJ_GRENADE && !(b->flags & WF_ARC)) b->life = b->maxLife = 0.8f;
    }
    if (!silent) sfx_w(w->sfx, 0.55f);
    {
        bool energy = w->proj == PJ_ORB || w->proj == PJ_BOLTP || w->proj == PJ_SPARK || w->cls == WC_STAFF || w->cls == WC_SPECIAL_GUN || w->cls == WC_BLASTER;
        bool none = w->cls == WC_BOW || w->cls == WC_CROSSBOW || w->cls == WC_THROW || w->proj == PJ_FLAME || w->proj == PJ_BUBBLE;
        int size = (w->cls == WC_SHOTGUN || w->cls == WC_LAUNCHER || w->cls == WC_SNIPER) ? 2 : (w->cls == WC_RIFLE || w->cls == WC_MG) ? 1 : 0;
        if (!none) muzzle_flash(m, aim, size, energy ? col : BLANK);
        bool brass = w->cls == WC_PISTOL || w->cls == WC_SMG || w->cls == WC_RIFLE || w->cls == WC_MG || w->cls == WC_SNIPER || w->cls == WC_SHOTGUN;
        if (brass && !energy) {
            Color cc = w->cls == WC_SHOTGUN ? rgba(210, 60, 50, 255) : rgba(232, 190, 80, 255);
            float side = -face * frange(25, 55);
            part_add(PA_SQUARE, hand, (Vector2){side, -frange(45, 80)}, frange(0.5f, 0.8f), w->cls == WC_SHOTGUN ? 2 : 1, cc);
        }
        if (!energy && !none && (w->cls == WC_SHOTGUN || w->cls == WC_SNIPER || w->cls == WC_LAUNCHER || rand() % 3 == 0))
            part_add(PA_SMOKE, Vector2Add(m, vpolar(aim, 3)), Vector2Add(vpolar(aim, 18), (Vector2){0, -8}), 0.4f, size + 1.5f, rgba(200, 200, 205, 110));
    }
    float rk = w->cls == WC_SHOTGUN || w->cls == WC_LAUNCHER || w->cls == WC_SNIPER ? 3.5f : 1.8f;
    P.recoil = rk;
    if (w->cls == WC_SNIPER || w->cls == WC_LAUNCHER) shake_add(1.5f);
    if (w->cls == WC_SHOTGUN) shake_add(1.0f);
}

static void melee_swing(int wid, Vector2 hand, float aim) {
    const WeaponDef *w = &WDEF[wid];
    float dm = w->dmg * player_dmg_mult(w->cls) * (1.f + G.area * 0.12f);
    float reach = w->radius * (buff_has(B_REACH) ? 1.5f : 1.f);
    float arc = w->cls == WC_SPEAR ? 0.7f : w->cls == WC_DAGGER ? 1.6f : (w->cls == WC_AXE || w->cls == WC_HAMMER) ? 2.6f : 2.2f;
    int crit = w->crit + P.crit + (buff_has(B_STEADY) ? 10 : 0);
    melee_arc_hit(P.pos, aim, reach, arc, dm, w->elem, crit, w->flags);
    P.meleeT = P.meleeDur = 0.18f;
    P.meleeAng = aim;
    P.meleeReach = reach;
    P.meleeArc = arc;
    P.meleeDir = -P.meleeDir;
    if (P.meleeDir == 0) P.meleeDir = 1;
    sfx_w(w->sfx, 0.55f);
    if (w->flags & WF_WAVE) {
        Bullet *b = bullet_add(false, PJ_WAVE, Vector2Add(hand, vpolar(aim, 8)), aim, 240, dm * 0.8f, w->elem ? elem_col(w->elem) : rarity_col(w->rar));
        if (b) { b->flags = WF_PIERCE | (w->flags & WF_HOMING); b->life = b->maxLife = 0.55f; b->elem = w->elem; b->r = 6; if (w->flags & WF_HOMING) b->homing = 2; }
    }
    if (w->flags & WF_NOVA) {
        for (int k = 0; k < 8; k++) {
            Bullet *b = bullet_add(false, PJ_ORB, P.pos, k * 0.785f, 180, dm * 0.4f, w->elem ? elem_col(w->elem) : rgba(255, 220, 120, 255));
            if (b) { b->life = b->maxLife = 0.45f; b->elem = w->elem; }
        }
        part_add(PA_RING, P.pos, (Vector2){0, 0}, 0.3f, reach + 10, rgba(255, 240, 200, 255));
        shake_add(2);
    }
    if (w->flags & WF_RAIN) {
        for (int k = 0; k < 3; k++) zone_add(5, (Vector2){mouseW.x + frange(-30, 30), mouseW.y + frange(-30, 30)}, 18, 0.7f + k * 0.15f, false);
    }
    if (w->cls == WC_HAMMER || w->cls == WC_AXE) shake_add(1.2f);
}

void player_weapon_update(float dt) {
    if (P.dead || P.wcount == 0) return;
    int wid = P.wpn[P.wcur];
    const WeaponDef *w = &WDEF[wid];
    Vector2 hand = player_hand();
    float rm = player_rate_mult();
    P.fireCd -= dt * rm;
    fireCd2 -= dt * rm;
    noAmmoT -= dt;
    P.recoil *= powf(0.0005f, dt);
    P.offRecoil *= powf(0.0005f, dt);
    if (P.meleeT > 0) P.meleeT -= dt;
    bool canFire = !G.paused && !G.buffPick && !G.codexOpen && !G.upgOpen && !G.devOpen && G.fade <= 0.01f && P.freezeT <= 0;
    extern bool testFire, testRelease;
    bool held = canFire && (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || (testFire && !testRelease));
    bool released = canFire && (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) || (testFire && testRelease));
    int cost = weapon_energy_cost(wid);
    P.beamOn = 0;
    // free melee bash with a gun when an enemy is right next to you
    if (held && SV.autoMelee && !is_melee(w) && P.fireCd <= 0 && !(w->flags & WF_BEAM)) {
        Enemy *e = nearest_enemy(P.pos, 22, -1);
        if (e && fabsf(remainderf(angle_to(P.pos, e->pos) - P.aim, 6.2832f)) < 1.4f) {
            float dm = (4 + G.area * 3) * (P.hero == 9 ? 2.f : 1.f);
            melee_arc_hit(P.pos, P.aim, 26, 2.4f, dm, 0, P.crit, WF_MELEE);
            P.meleeT = P.meleeDur = 0.2f;
            P.meleeAng = P.aim;
            P.meleeReach = 24;
            P.meleeArc = 2.4f;
            P.meleeDir = P.meleeDir ? -P.meleeDir : 1;
            P.fireCd = 0.38f;
            sfx(S_swing, 0.55f, 1.05f);
            return;
        }
    }
    if (w->flags & WF_BEAM) {
        if (held && P.energy >= (cost > 0 ? 1 : 0)) {
            P.beamOn = 1;
            beamTick -= dt;
            beamCostT -= dt;
            float dm = 0;
            if (beamTick <= 0) {
                beamTick = 0.1f / rm;
                dm = w->dmg * player_dmg_mult(w->cls) * (1.f + G.area * 0.12f);
            }
            if (beamCostT <= 0 && cost > 0) { beamCostT = 0.3f; P.energy -= cost; if (P.energy < 0) P.energy = 0; }
            Color c = w->elem ? elem_col(w->elem) : rarity_col(w->rar < 2 ? 5 : w->rar);
            if (w->rar < 2 && !w->elem) c = rgba(255, 90, 90, 255);
            float width = (w->flags & WF_BIG) ? 5 : 3;
            if (buff_has(B_WIDE)) width *= 1.5f;
            int crit = w->crit + P.crit;
            int n = w->count;
            for (int k = 0; k < n; k++) {
                float a = P.aim + (n > 1 ? (k - (n - 1) * 0.5f) * (w->spread * DEG2RAD / fmaxf(1, n - 1)) : 0);
                beam_fire(weapon_muzzle(wid, hand, P.aim, P.face), a, dm, w->elem, w->flags, c, width, crit);
            }
            beamSfxT -= dt;
            if (beamSfxT <= 0) { beamSfxT = 0.14f; sfx(S_beam, 0.3f, frange(0.95f, 1.05f)); }
            P.recoil = 1;
        } else if (held && noAmmoT <= 0) { sfx(S_noammo, 0.4f, 1.f); noAmmoT = 0.4f; ui_msg("Out of energy!"); }
        return;
    }
    if (w->flags & WF_CHARGE) {
        float ct = 0.75f * (buff_has(B_CHARGE) ? 0.6f : 1.f);
        if (held && P.fireCd <= 0) {
            float before = P.charge;
            P.charge = fminf(1.f, P.charge + dt / ct);
            if (before < 1 && P.charge >= 1) sfx(S_blip, 0.35f, 1.6f);
        }
        if (released && P.charge > 0.08f) {
            if (P.energy < cost) { sfx(S_noammo, 0.4f, 1.f); ui_msg("Out of energy!"); P.charge = 0; return; }
            P.energy -= cost;
            fire_shot(wid, hand, P.aim, P.face, P.charge, false);
            P.charge = 0;
            P.fireCd = P.lastCd = 1.f / w->rate;
        }
        if (!held) P.charge = fmaxf(0, P.charge - dt * 4);
        return;
    }
    if (is_melee(w)) {
        if (held && P.fireCd <= 0) {
            if (P.energy < cost) { if (noAmmoT <= 0) { sfx(S_noammo, 0.4f, 1.f); noAmmoT = 0.4f; ui_msg("Out of energy!"); } return; }
            P.energy -= cost;
            melee_swing(wid, hand, P.aim);
            P.fireCd = 1.f / w->rate;
        }
        return;
    }
    float rate = w->rate;
    if (w->flags & WF_SPIN) {
        if (held) P.spin = fminf(1, P.spin + dt * 1.4f);
        else P.spin = fmaxf(0, P.spin - dt * 2);
        P.spinPh = fmodf(P.spinPh + dt * P.spin * 26, 120.f);
        rate *= 0.3f + 0.7f * P.spin;
    }
    if (P.burstLeft > 0) {
        P.burstT -= dt;
        if (P.burstT <= 0) {
            fire_shot(wid, hand, P.aim, P.face, -1, false);
            P.burstLeft--;
            P.burstT = 0.065f;
        }
    } else if (held && P.fireCd <= 0) {
        if (P.energy < cost) {
            if (noAmmoT <= 0) { sfx(S_noammo, 0.4f, 1.f); noAmmoT = 0.4f; ui_msg("Out of energy!"); }
            return;
        }
        P.energy -= cost;
        if (w->burst > 1) {
            P.burstLeft = w->burst + (buff_has(B_COMBO) ? 1 : 0);
            P.burstT = 0;
        } else fire_shot(wid, hand, P.aim, P.face, -1, false);
        P.fireCd = P.lastCd = 1.f / rate;
        if (P.dualWield) {
            int w2 = P.wcount > 1 ? P.wpn[(P.wcur + 1) % P.wcount] : wid;
            const WeaponDef *ww = &WDEF[w2];
            if (!is_melee(ww) && !(ww->flags & (WF_BEAM | WF_CHARGE))) {
                Vector2 oh = {P.pos.x - P.face * 4.f, P.pos.y - 4.f};
                fire_shot(w2, oh, angle_to(oh, mouseW), P.face, -1, true);
                P.offRecoil = 2;
            }
        }
    }
    (void)fireCd2;
}

static void draw_slash(void) {
    if (P.meleeT <= 0) return;
    float k = 1.f - P.meleeT / P.meleeDur;
    int wid = P.wpn[P.wcur];
    bool spear = WDEF[wid].cls == WC_SPEAR || WDEF[wid].cls == WC_FIST || WDEF[wid].cls == WC_DAGGER;
    Color c = WDEF[wid].elem && (WDEF[wid].flags & WF_MELEE) ? elem_col(WDEF[wid].elem) : rgba(255, 255, 255, 255);
    if (spear) {
        Vector2 a = Vector2Add(P.pos, vpolar(P.meleeAng, 6));
        Vector2 b = Vector2Add(P.pos, vpolar(P.meleeAng, P.meleeReach * (0.4f + 0.6f * k)));
        DrawLineEx((Vector2){a.x - icam.x, a.y - icam.y - 4}, (Vector2){b.x - icam.x, b.y - icam.y - 4}, 3, cfade(c, 1 - k));
        return;
    }
    float a0 = P.meleeAng - P.meleeArc * 0.5f * P.meleeDir, a1 = P.meleeAng + P.meleeArc * 0.5f * P.meleeDir;
    float head = a0 + (a1 - a0) * fminf(1, k * 1.6f);
    int n = 14;
    for (int i = 0; i < n; i++) {
        float t = (float)i / (n - 1);
        float a = a0 + (head - a0) * t;
        float r = P.meleeReach * 0.85f;
        Vector2 p = Vector2Add(P.pos, vpolar(a, r));
        Vector2 p2 = Vector2Add(P.pos, vpolar(a, r - 4 - 3 * t));
        float al = t * (1 - k) * 1.2f;
        DrawLineEx((Vector2){p2.x - icam.x, p2.y - icam.y - 4}, (Vector2){p.x - icam.x, p.y - icam.y - 4}, 2, cfade(c, al));
    }
}

static int held_spr(int wid, bool off) {
    const WeaponDef *w = &WDEF[wid];
    if (!w->anim || w->afr < 0) return w->spr;
    int f = 0;
    if (w->flags & WF_SPIN) f = ((int)P.spinPh) % w->anim;
    else if (w->cls == WC_BOW) f = off ? 0 : P.charge >= 0.6f ? 2 : P.charge > 0.03f ? 1 : 0;
    else f = !off && P.lastCd > 0 && P.fireCd > P.lastCd * 0.45f ? 1 : 0;
    return w->afr + (f < w->anim ? f : 0);
}

void player_weapon_draw(void) {
    if (P.wcount == 0) return;
    int wid = P.wpn[P.wcur];
    const WeaponDef *w = &WDEF[wid];
    Vector2 hand = player_hand();
    float ang = P.aim;
    bool flipY = P.face < 0;
    if (P.meleeT > 0) {
        float k = 1.f - P.meleeT / P.meleeDur;
        if (w->cls == WC_SPEAR || w->cls == WC_FIST || w->cls == WC_DAGGER) {
            hand = Vector2Add(hand, vpolar(P.meleeAng, sinf(k * 3.14159f) * (w->cls == WC_SPEAR ? 10 : 7)));
            ang = P.meleeAng;
        } else {
            float a0 = P.meleeAng - P.meleeArc * 0.5f * P.meleeDir, a1 = P.meleeAng + P.meleeArc * 0.5f * P.meleeDir;
            ang = a0 + (a1 - a0) * fminf(1, k * 1.6f);
        }
    } else if (is_melee(w)) {
        ang = P.aim - 0.9f * P.face * (flipY ? -1 : 1) * 0.6f;
    }
    Vector2 rp = Vector2Subtract(hand, vpolar(P.aim, P.recoil));
    if (P.dualWield) {
        int w2 = P.wcount > 1 ? P.wpn[(P.wcur + 1) % P.wcount] : wid;
        Vector2 oh = {P.pos.x - P.face * 4.f, P.pos.y - 4.f};
        Vector2 orp = Vector2Subtract(oh, vpolar(angle_to(oh, mouseW), P.offRecoil));
        spr_rot(held_spr(w2, true), orp.x, orp.y, angle_to(oh, mouseW), flipY, WHITE);
        spr(G_HAND, orp.x, orp.y, false, WHITE);
    }
    spr_rot(held_spr(wid, false), rp.x, rp.y, ang, flipY, WHITE);
    spr(G_HAND, rp.x, rp.y, false, WHITE);
    if (P.charge > 0.05f) {
        Vector2 m = weapon_muzzle(wid, hand, P.aim, P.face);
        float r = 2 + P.charge * 4;
        Color c = P.charge >= 1 ? rgba(255, 255, 255, 255) : rgba(255, 220, 120, 200);
        glow_add(m.x, m.y, r * 3, cfade(c, 0.6f));
        DrawCircleLines((int)(m.x - icam.x), (int)(m.y - icam.y), (1 - P.charge) * 10 + 2, cfade(c, 0.8f));
        int bw = 14;
        DrawRectangle((int)(P.pos.x - bw / 2 - icam.x), (int)(P.pos.y - 24 - icam.y), bw, 3, rgba(20, 12, 28, 220));
        DrawRectangle((int)(P.pos.x - bw / 2 - icam.x) + 1, (int)(P.pos.y - 23 - icam.y), (int)((bw - 2) * P.charge), 1, c);
    }
    draw_slash();
}

// ---------------------------------------------------------------- floor weapons
void fw_drop(int wid, Vector2 p, int price) {
    for (int i = 0; i < MAX_FW; i++) {
        if (fw[i].on) continue;
        fw[i] = (FloorWpn){true, wid, price, p, 0, 0, price ? 0 : 90};
        return;
    }
}

void fws_update(float dt) {
    for (int i = 0; i < MAX_FW; i++) {
        FloorWpn *f = &fw[i];
        if (!f->on) continue;
        f->t += dt;
        if (f->vz != 0 || f->z > 0) {
            f->vz -= 400 * dt;
            f->z += f->vz * dt;
            if (f->z <= 0) { f->z = 0; f->vz = fabsf(f->vz) > 40 ? -f->vz * 0.35f : 0; }
        }
    }
}

FloorWpn *fw_nearest(Vector2 p, float maxd) {
    FloorWpn *best = NULL;
    float bd = maxd;
    for (int i = 0; i < MAX_FW; i++) {
        if (!fw[i].on) continue;
        float d = vdist(p, fw[i].pos);
        if (d < bd) { bd = d; best = &fw[i]; }
    }
    return best;
}

void player_take_weapon(FloorWpn *f) {
    if (f->price > 0) {
        if (P.gold < f->price) { sfx(S_error, 0.5f, 1.f); ui_msg("Not enough gold"); return; }
        P.gold -= f->price;
        sfx(S_buy, 0.6f, 1.f);
        f->price = 0;
    }
    int slots = buff_has(B_THIRDHAND) ? 3 : 2;
    int wid = f->wid;
    weapon_found(wid);
    if (P.wcount < slots) {
        P.wpn[P.wcount] = wid;
        P.wcur = P.wcount;
        P.wcount++;
        f->on = false;
    } else {
        int old = P.wpn[P.wcur];
        P.wpn[P.wcur] = wid;
        f->wid = old;
        f->price = 0;
        f->z = 4;
        f->vz = 60;
    }
    P.charge = 0;
    P.spin = 0;
    P.burstLeft = 0;
    sfx(S_pickup, 0.6f, 1.f);
    dnum_text((Vector2){P.pos.x, P.pos.y - 14}, WDEF[wid].name, rarity_col(WDEF[wid].rar));
}

void fws_draw(void) {}

// ---------------------------------------------------------------- pickups
Pickup *pickup_add(int kind, Vector2 p, int val) {
    for (int i = 0; i < MAX_PICK; i++) {
        if (pick[i].on) continue;
        float a = frange(0, 6.28f);
        float s = kind == PK_COIN || kind == PK_ENERGY ? frange(30, 90) : 20;
        pick[i] = (Pickup){true, kind, val, p, vpolar(a, s), frand(), 2, frange(60, 120), 0};
        return &pick[i];
    }
    return NULL;
}

void coins_burst(Vector2 p, int n) {
    for (int i = 0; i < n; i++) pickup_add(PK_COIN, p, 1);
}

void energy_burst(Vector2 p, int n) {
    for (int i = 0; i < n; i++) pickup_add(PK_ENERGY, p, 5);
}

void energy_refill_drop(Vector2 p, bool wide) {
    int need = P.energyMax > 0 ? P.energyMax : 180;
    int n = need / 5;
    if (n < 24) n = 24;
    if (n > 48) n = 48;
    int val = (need + n - 1) / n;
    if (val < 5) val = 5;
    float a0 = frange(0, 6.2832f);
    for (int i = 0; i < n; i++) {
        Pickup *k = pickup_add(PK_ENERGY, p, val);
        if (!k) return;
        k->vel = vpolar(a0 + i * 6.2832f / n + frange(-0.2f, 0.2f), wide ? frange(110, 320) : frange(50, 170));
        k->z = 6;
        k->vz = wide ? frange(110, 190) : frange(80, 150);
    }
}

static bool potion_use(int kind) {
    float mult = buff_has(B_POTIONS) ? 1.5f : 1.f;
    int hp = 0, enr = 0;
    switch (kind) {
    case PK_HP_S: hp = 2; break;
    case PK_HP_L: hp = 4; break;
    case PK_EN_S: enr = 60; break;
    case PK_EN_L: enr = 120; break;
    case PK_MIX: hp = 2; enr = 60; break;
    }
    hp = (int)(hp * mult + 0.5f);
    enr = (int)(enr * mult);
    bool useful = (hp && P.hp < P.hpMax) || (enr && P.energy < P.energyMax);
    if (!useful) return false;
    if (hp) { P.hp = P.hp + hp > P.hpMax ? P.hpMax : P.hp + hp; char b[16]; snprintf(b, sizeof b, "+%d HP", hp); dnum_text(P.pos, b, rgba(255, 90, 100, 255)); }
    if (enr) { P.energy = P.energy + enr > P.energyMax ? P.energyMax : P.energy + enr; }
    P.burnT = P.poisonT = 0;
    sfx(S_heal, 0.6f, 1.f);
    part_burst(P.pos, 12, 50, 0.6f, 2, hp ? rgba(255, 90, 100, 255) : rgba(80, 170, 255, 255), PA_DOT);
    return true;
}

void pickups_update(float dt) {
    float mag = buff_has(B_SLOWBUL) ? 70 : 42;
    for (int i = 0; i < MAX_PICK; i++) {
        Pickup *k = &pick[i];
        if (!k->on) continue;
        k->t += dt;
        if (k->z > 0 || k->vz != 0) {
            k->vz -= 380 * dt;
            k->z += k->vz * dt;
            if (k->z <= 0) { k->z = 0; k->vz = fabsf(k->vz) > 30 ? -k->vz * 0.4f : 0; }
        }
        k->vel.x *= powf(0.05f, dt);
        k->vel.y *= powf(0.05f, dt);
        float d = vdist(k->pos, P.pos);
        bool magnet = (k->kind == PK_COIN || k->kind == PK_ENERGY) && k->t > 0.45f && !P.dead;
        if (magnet && (d < mag || (G.curRoom >= 0 && rooms[G.curRoom].state == 2 && d < 160 && G.state == ST_PLAY && room_of(k->pos) == G.curRoom))) {
            float sp = 160 + (1 - fminf(1, d / 160)) * 220;
            Vector2 dir = Vector2Normalize(Vector2Subtract(P.pos, k->pos));
            k->vel = Vector2Scale(dir, sp);
        }
        Vector2 np = k->pos;
        move_circle(&np, Vector2Scale(k->vel, dt), 2);
        k->pos = np;
        if (d < 8 && k->t > 0.3f) {
            if (k->kind == PK_COIN) {
                P.gold += k->val;
                P.goldTotal += k->val;
                k->on = false;
                sfx(rand() % 2 ? S_coin : S_coin2, 0.3f, frange(0.95f, 1.15f));
            } else if (k->kind == PK_ENERGY) {
                P.energy = P.energy + k->val > P.energyMax ? P.energyMax : P.energy + k->val;
                k->on = false;
                sfx(S_energy, 0.2f, frange(1.1f, 1.4f));
            } else if (k->price == 0 && k->kind != PK_GEM) {
                if (potion_use(k->kind)) k->on = false;
            }
        }
    }
}

void pickups_draw(void) {
    for (int i = 0; i < MAX_PICK; i++) {
        Pickup *k = &pick[i];
        if (!k->on) continue;
        float y = k->pos.y - k->z;
        switch (k->kind) {
        case PK_COIN: {
            int f = ((int)(k->t * 10)) % 4;
            spr(G_SHADOW, k->pos.x, k->pos.y + 2, false, rgba(255, 255, 255, 60));
            spr(G_COIN + f, k->pos.x, y, false, WHITE);
            if (f == 0) glow_add(k->pos.x, y, 5, rgba(255, 220, 80, 80));
        } break;
        case PK_ENERGY: {
            int f = ((int)(k->t * 6)) % 2;
            spr(G_ENERGYORB + f, k->pos.x, y - 1 + sinf(k->t * 6) * 1, false, WHITE);
            glow_add(k->pos.x, y, 7, rgba(80, 160, 255, 120));
        } break;
        default: {
            int sp = k->kind == PK_HP_S ? 0 : k->kind == PK_HP_L ? 1 : k->kind == PK_EN_S ? 2 : k->kind == PK_EN_L ? 3 : 4;
            spr(G_SHADOW, k->pos.x, k->pos.y + 1, false, rgba(255, 255, 255, 70));
            spr(G_POTION + sp, k->pos.x, k->pos.y - 1 - (sinf(k->t * 3) > 0 ? 1 : 0), false, WHITE);
            if (k->price > 0) {
                char b[16];
                snprintf(b, sizeof b, "%d", k->price);
                int w = tiny_w(b, 1);
                spr(G_COIN, k->pos.x - w / 2.f - 3, k->pos.y + 10, false, WHITE);
                tiny_num(b, (int)(k->pos.x - icam.x - w / 2.f + 2), (int)(k->pos.y + 8 - icam.y), P.gold >= k->price ? rgba(255, 230, 120, 255) : rgba(255, 110, 110, 255), 1);
            }
        } break;
        }
    }
}

// ---------------------------------------------------------------- chests
int chest_add(int kind, Vector2 p, int room) {
    for (int i = 0; i < MAX_CHEST; i++) {
        if (chests[i].on) continue;
        chests[i] = (Chest){true, false, kind, room, p, 0};
        part_burst(p, 14, 60, 0.5f, 5, rgba(255, 255, 255, 140), PA_SMOKE);
        return i;
    }
    return -1;
}

void chest_open(Chest *c) {
    if (c->open) return;
    c->open = true;
    c->t = 0;
    G.chestsOpened++;
    sfx(S_chest, 0.7f, 1.f);
    Vector2 p = {c->pos.x, c->pos.y - 4};
    part_burst(p, 16, 80, 0.6f, 2, rgba(255, 230, 140, 255), PA_DOT);
    switch (c->kind) {
    case CH_REWARD: {
        coins_burst(p, irange(3, 7) + G.area * 2);
        energy_burst(p, irange(3, 6));
        if (rand() % 100 < 16) pickup_add(rand() % 2 ? PK_HP_S : PK_EN_S, p, 0);
        sfx(S_coins, 0.5f, 1.f);
    } break;
    case CH_DOOM: {
        int got[4], best = 0;
        static const float OX[4] = {-30, 30, -30, 30}, OY[4] = {18, 18, 40, 40};
        for (int k = 0; k < 4; k++) {
            got[k] = roll_weapon_doom(G.doomDun, got, k);
            if (WDEF[got[k]].rar > best) best = WDEF[got[k]].rar;
            for (int i = 0; i < MAX_FW; i++)
                if (!fw[i].on) { fw[i] = (FloorWpn){true, got[k], 0, {p.x + OX[k], p.y + OY[k]}, -k * 0.12f, 6 + k * 2, 110 + k * 12}; break; }
        }
        coins_burst(p, 10 + G.area * 4);
        energy_burst(p, 6);
        part_burst(p, 30, 120, 0.8f, 3, rgba(110, 255, 140, 255), PA_SQUARE);
        part_add(PA_RING, p, (Vector2){0, 0}, 0.6f, 60, rgba(150, 255, 170, 255));
        sfx(S_coins, 0.6f, 0.9f);
        if (best >= 4) {
            part_add(PA_RING, p, (Vector2){0, 0}, 0.9f, 110, rarity_col(4));
            part_burst(p, 40, 170, 1.1f, 3, rarity_col(4), PA_SPARK);
            sfx(S_fanfare, 0.7f, 1.25f);
            ui_msg("LEGENDARY drop!");
            shake_add(3);
        } else if (best >= 3) ui_msg("Epic loot!");
        if (G.mode == MODE_DOOM) {
            G.doomChest = false;
            run_write();
        }
    } break;
    case CH_WEAPON:
    case CH_IRON:
    case CH_BOSS: {
        int wid = c->kind == CH_WEAPON ? roll_weapon_basic(G.area) : roll_weapon(G.area, 1);
        for (int i = 0; i < MAX_FW; i++)
            if (!fw[i].on) { fw[i] = (FloorWpn){true, wid, 0, {p.x, p.y + 12}, 0, 6, 120}; break; }
        if (c->kind == CH_BOSS) { coins_burst(p, 8 + G.area * 4); sfx(S_coins, 0.6f, 0.9f); }
        if (c->kind == CH_IRON) pickup_add(PK_MIX, (Vector2){p.x + 12, p.y + 10}, 0);
    } break;
    }
}

void chests_update(float dt) {
    for (int i = 0; i < MAX_CHEST; i++)
        if (chests[i].on) chests[i].t += dt;
}

void chests_draw_one(Chest *c) {
    int base = G_CHEST + c->kind * 2 + (c->open ? 1 : 0);
    spr(G_SHADOW + 1, c->pos.x, c->pos.y + 1, false, rgba(255, 255, 255, 90));
    float bob = 0;
    if (!c->open && c->t < 0.3f) bob = (0.3f - c->t) * 20;
    spr(base, c->pos.x, c->pos.y - bob, false, WHITE);
    if (c->kind == CH_DOOM) {
        float pl = 0.75f + 0.25f * sinf(gtime * 3);
        glow_add(c->pos.x, c->pos.y - 9, (c->open ? 14 : 22) * pl, rgba(90, 255, 120, c->open ? 40 : 90));
        light_add(c->pos.x, c->pos.y - 8, (c->open ? 70 : 110) * pl, rgba(130, 255, 150, 255));
        if (!c->open && fmodf(gtime, 0.12f) < 0.017f) part_add(PA_EMBER, (Vector2){c->pos.x + frange(-12, 12), c->pos.y - frange(4, 18)}, (Vector2){0, -14}, 0.9f, 1, rgba(140, 255, 160, 255));
    } else if (!c->open && c->kind != CH_REWARD) glow_add(c->pos.x, c->pos.y - 6, 14, c->kind == CH_BOSS ? rgba(255, 120, 80, 70) : rgba(120, 170, 255, 60));
}
