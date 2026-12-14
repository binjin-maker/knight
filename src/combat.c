#include "game.h"

Bullet bul[MAX_BUL];
static int bulNext;

typedef struct { Vector2 a, b; float t, w; Color c; } BeamSeg;
#define MAX_BEAM 24
static BeamSeg beams[MAX_BEAM];
static int nbeam;
typedef struct { Vector2 pts[8]; int n; float t; Color c; } Bolt;
#define MAX_BOLT 24
static Bolt bolts[MAX_BOLT];

void beams_clear(void) {
    nbeam = 0;
    memset(bolts, 0, sizeof bolts);
}

void bullets_clear(bool enemyOnly) {
    for (int i = 0; i < MAX_BUL; i++)
        if (bul[i].on && (!enemyOnly || bul[i].enemy)) {
            if (enemyOnly) part_add(PA_DOT, bul[i].pos, (Vector2){0, -10}, 0.3f, 2, bul[i].col);
            bul[i].on = false;
        }
}

Bullet *bullet_add(bool enemy, int type, Vector2 p, float ang, float spd, float dmg, Color col) {
    for (int k = 0; k < MAX_BUL; k++) {
        int i = (bulNext + k) % MAX_BUL;
        if (bul[i].on) continue;
        bulNext = (i + 1) % MAX_BUL;
        Bullet *b = &bul[i];
        memset(b, 0, sizeof *b);
        b->on = true;
        b->enemy = enemy;
        b->type = type;
        b->pos = b->start = p;
        b->vel = vpolar(ang, spd);
        b->speed = spd;
        b->ang = ang;
        b->dmg = dmg;
        b->col = col;
        b->life = b->maxLife = enemy ? 7.f : 2.2f;
        b->r = enemy ? 3.f : 2.5f;
        if (type == PJ_HEAVY) b->r = enemy ? 5 : 3.5f;
        return b;
    }
    return NULL;
}

int enemyShotCount;

void enemy_shoot(Enemy *e, float ang, float spd, int dmg, Color col, int type) {
    enemyShotCount++;
    Bullet *b = bullet_add(true, type, enemy_shot_origin(e, ang), ang, spd, (float)dmg, col);
    if (!b) return;
    b->elem = EDEF[e->type].elem;
    if (type == PJ_HEAVY) b->r = 5;
    if (type == PJ_WAVE) b->r = 6;
}

void enemy_ring(Enemy *e, int n, float off, float spd, int dmg, Color col) {
    int ty = EDEF[e->type].elem == EL_ICE ? PJ_ICE : EDEF[e->type].elem == EL_FIRE ? PJ_FIRE : EDEF[e->type].elem == EL_POISON ? PJ_GLOB : PJ_ORB;
    Vector2 o = enemy_shot_origin(e, e->aim);
    for (int k = 0; k < n; k++) {
        Bullet *b = bullet_add(true, ty, o, off + k * 6.2832f / n, spd, (float)dmg, col);
        if (b) b->elem = EDEF[e->type].elem;
    }
}

void apply_status(Enemy *e, int elem, float power) {
    bool boss = EDEF[e->type].flags & EF_BOSS;
    switch (elem) {
    case EL_FIRE: e->burnT = fmaxf(e->burnT, 3.f * power); break;
    case EL_ICE:
        if (boss) e->slowT = fmaxf(e->slowT, 1.5f);
        else { e->freezeT = fmaxf(e->freezeT, (buff_has(B_FROSTPROOF) ? 2.4f : 1.6f) * power); sfx_at(S_freeze, e->pos, 0.3f, 1.2f); }
        break;
    case EL_POISON: e->poisonT = fmaxf(e->poisonT, 4.f * power); break;
    case EL_SHOCK: if (!boss) e->stunT = fmaxf(e->stunT, 0.35f); break;
    }
}

static void boss_death(Enemy *dead) {
    Enemy boss = *dead, *e = &boss;
    int ri = e->room;
    G.bossKills++;
    for (int pass = 0; pass < 4; pass++) {
        bool any = false;
        for (int i = 0; i < MAX_EN; i++)
            if (en[i].on && en[i].room == ri) { en[i].hp = 0; kill_enemy(&en[i]); any = true; }
        if (!any) break;
    }
    bullets_clear(true);
    warns_clear();
    for (int k = 0; k < 6; k++) {
        Vector2 p = {e->pos.x + frange(-20, 20), e->pos.y + frange(-24, 8)};
        part_add(PA_FLASH, p, (Vector2){0, 0}, 0.4f + k * 0.08f, 16, rgba(255, 240, 200, 255));
        part_burst(p, 14, 140, 0.9f, 3, EDEF[e->type].bcol, PA_SQUARE);
    }
    part_add(PA_RING, e->pos, (Vector2){0, 0}, 0.8f, 120, rgba(255, 255, 255, 255));
    shake_add(8);
    G.hitStop = 0.25f;
    rooms[ri].state = 2;
    room_lock(ri, false);
    Vector2 c = room_center(ri);
    int ar = doom_arena_of(ri);
    if (ar >= 0) {
        G.doomRoom = ar + 1;
        G.doomChest = true;
        doom_reward(ri, true);
        if (ar == 2) {
            G.blessOwed = 2;
            G.blessOf = 2;
            G.blessT = 1.6f;
        }
    } else {
        chest_add(CH_BOSS, (Vector2){c.x - 24, c.y + 10}, ri);
        for (int i = 0; i < MAX_PROP; i++)
            if (!props[i].on) { props[i] = (Prop){true, PR_PORTAL, 1, 0, ri, {c.x + 24, c.y + 10}, 0, false}; break; }
    }
    coins_burst(e->pos, 14 + G.area * 6);
    energy_refill_drop(e->pos, false);
    pickup_add(PK_HP_L, (Vector2){e->pos.x + 10, e->pos.y}, 0);
    music_play(MU_TRACK(curBiome, (G.musShift[G.area] + G.level + 1 + (ar > 0 ? ar : 0)) % 3), 2.0f);
    sfx(S_fanfare, 0.7f, 1.f);
    if (ar == 2) ui_banner("DUNGEON CLEARED", "2 blessings, a Doom chest, then dive deeper");
    else if (ar >= 0) ui_banner("GUARDIAN DEFEATED", "a Doom chest has appeared");
    else ui_banner("GUARDIAN DEFEATED", "a portal has opened");
    G.bossIdx = -1;
    if (ar >= 0) run_write();
}

void kill_enemy(Enemy *e) {
    if (!e->on) return;
    const EnemyDef *d = &EDEF[e->type];
    e->on = false;
    Vector2 p = e->pos;
    part_burst(p, 10, 70, 0.5f, 6, rgba(230, 220, 240, 150), PA_SMOKE);
    part_burst(p, 8, 110, 0.7f, 2, d->bcol, PA_SQUARE);
    sfx_at(d->dsfx, p, 0.45f, frange(0.9f, 1.1f));
    if (d->flags & EF_DUMMY) return;
    if (!(d->flags & EF_MINION)) {
        G.kills++;
        int gold = d->gold * (e->elite ? 2 : 1);
        if (!(d->flags & EF_BOSS)) {
            int n = gold > 0 ? irange(gold / 2, gold) : 0;
            for (int i = 0; i < n; i++) pickup_add(PK_COIN, p, 1);
            int ne = irange(1, 3) + (e->elite ? 2 : 0);
            for (int i = 0; i < ne; i++) pickup_add(PK_ENERGY, p, 5);
            if (rand() % 100 < 3) pickup_add(PK_HP_S, p, 0);
            int wd = enemy_weapon_id(e->type);
            if (wd >= 0 && (e->elite ? rand() % 100 < 35 : rand() % 100 < 2)) fw_drop(wd, p, 0);
        }
        if (buff_has(B_VAMP) && rand() % 100 < 8 && P.hp < P.hpMax) { P.hp++; dnum_text(P.pos, "+1", rgba(255, 90, 120, 255)); sfx(S_heal, 0.4f, 1.4f); }
        if (buff_has(B_SIPHON) && rand() % 100 < 50) { P.energy = (int)fminf(P.energyMax, P.energy + 4); }
        if (P.hero == 11 && P.skillT > 0) P.skillCd = 0;
    }
    if ((d->flags & EF_SPLIT) && !(d->flags & EF_MINION)) {
        for (int k = 0; k < 2; k++) {
            Vector2 sp = find_free_spot((Vector2){p.x + frange(-6, 6), p.y + frange(-6, 6)}, 4, false, e->room);
            int i = enemy_spawn(48, sp, e->room, false);
            if (i >= 0) { en[i].spawnT = 0; en[i].vel = vpolar(frange(0, 6.28f), 120); }
        }
    }
    if (d->flags & EF_BOSS) boss_death(e);
}

void damage_enemy(Enemy *e, float dmg, int elem, bool crit, Vector2 kdir, float knock) {
    if (!e->on || e->spawnT > 0) return;
    const EnemyDef *d = &EDEF[e->type];
    if (d->ai == 8 && e->state == 1 && e->t > 0.15f) return;
    int shown = (int)ceilf(dmg);
    if (shown < 1) shown = 1;
    Color nc = crit ? rgba(255, 120, 60, 255) : elem ? elem_col(elem) : rgba(255, 255, 255, 255);
    dnum_add(e->pos, shown, nc, crit);
    e->flash = 0.06f;
    if (d->flags & EF_DUMMY) {
        e->dmgTaken += dmg;
        e->aux[2] += dmg;
        e->aux[4] = 0.45f;
        return;
    }
    e->hp -= dmg;
    if (!(d->flags & EF_NOKNOCK) && knock > 0) {
        float k = (d->flags & EF_HEAVY) ? 0.35f : 1.f;
        e->knock.x += kdir.x * knock * k;
        e->knock.y += kdir.y * knock * k;
    }
    if (elem) apply_status(e, elem, 1.f);
    if (e->hp <= 0) kill_enemy(e);
}

void damage_player(int dmg, int elem) {
    if (P.dead || P.invT > 0 || P.dodgeT > 0 || G.devGod || G.state != ST_PLAY) {
        if (G.state == ST_LOBBY && !P.dead && P.invT <= 0) { P.invT = 0.6f; P.hurtFlash = 0.3f; sfx(S_hurt, 0.4f, 1.f); }
        return;
    }
    if (P.hero == 7 && P.skillT > 0) return;
    if (P.hero == 11 && P.skillT2 > 0) return;
    if (elem == EL_FIRE && !buff_has(B_FIREPROOF)) P.burnT = fmaxf(P.burnT, 2.f);
    if (elem == EL_POISON && !buff_has(B_ANTIDOTE)) P.poisonT = fmaxf(P.poisonT, 3.f);
    if (elem == EL_ICE && !buff_has(B_FROSTPROOF)) P.freezeT = fmaxf(P.freezeT, 0.5f);
    bool hadArmor = P.armor > 0;
    if (P.armor >= dmg) P.armor -= dmg;
    else if (buff_has(B_ARMORCAP) && P.armor > 0) P.armor = 0;
    else { P.hp -= dmg - P.armor; P.armor = 0; sfx(S_hurt, 0.6f, 1.f); }
    if (hadArmor) sfx(S_armor, 0.5f, 1.1f);
    if (hadArmor && P.armor == 0 && buff_has(B_SHIELDBURST)) {
        for (int i = 0; i < MAX_BUL; i++)
            if (bul[i].on && bul[i].enemy && vdist(bul[i].pos, P.pos) < 90) bul[i].on = false;
        part_add(PA_RING, P.pos, (Vector2){0, 0}, 0.4f, 90, rgba(160, 230, 255, 255));
        sfx(S_exp_s2, 0.5f, 1.4f);
    }
    P.invT = 0.9f;
    P.armorT = 4.f;
    P.hurtFlash = 0.35f;
    shake_add(3);
    G.flashT = 0.15f;
    G.flashCol = rgba(255, 40, 40, 90);
    if (P.hp <= 0) {
        P.hp = 0;
        P.dead = true;
        P.deadT = 0;
        sfx(S_die_player, 0.7f, 1.f);
        part_burst(P.pos, 30, 120, 1.0f, 2, rgba(255, 80, 80, 255), PA_SQUARE);
    }
}

void explode(Vector2 p, float r, float dmg, bool enemyOwned, int elem) {
    if (buff_has(B_WIDE) && !enemyOwned) r *= 1.4f;
    part_add(PA_FLASH, p, (Vector2){0, 0}, 0.22f, r * 0.7f, rgba(255, 240, 200, 255));
    part_add(PA_RING, p, (Vector2){0, 0}, 0.35f, r, elem == EL_POISON ? rgba(150, 255, 90, 255) : elem == EL_ICE ? rgba(170, 230, 255, 255) : rgba(255, 200, 100, 255));
    Color sc = elem == EL_POISON ? rgba(120, 200, 60, 160) : elem == EL_ICE ? rgba(200, 230, 255, 170) : rgba(90, 80, 80, 170);
    part_burst(p, (int)(r / 3) + 4, r * 2.2f, 0.7f, r * 0.18f + 2, sc, PA_SMOKE);
    part_burst(p, (int)(r / 2) + 4, r * 4.f, 0.5f, 1, elem == EL_ICE ? rgba(200, 240, 255, 255) : rgba(255, 190, 80, 255), PA_EMBER);
    light_add(p.x, p.y, r * 3, rgba(255, 200, 140, 255));
    glow_add(p.x, p.y, r * 1.2f, rgba(255, 160, 80, 160));
    sfx_at(r > 34 ? S_exp_m : (rand() % 2 ? S_exp_s : S_exp_s2), p, 0.55f, frange(0.9f, 1.1f));
    shake_add(fminf(6, r / 9));
    if (enemyOwned) {
        if (vdist(p, P.pos) < r + 3) damage_player((int)fmaxf(1, dmg), elem);
        allies_hurt_area(p, r + 4, (int)fmaxf(1, dmg));
    } else {
        for (int i = 0; i < MAX_EN; i++) {
            Enemy *e = &en[i];
            if (!e->on || e->spawnT > 0) continue;
            float d = vdist(p, e->pos);
            if (d > r + EDEF[e->type].r) continue;
            float f = 1.f - 0.5f * clampf(d / r, 0, 1);
            Vector2 kd = d > 0.1f ? Vector2Scale(Vector2Subtract(e->pos, p), 1.f / d) : (Vector2){0, -1};
            damage_enemy(e, dmg * f, elem, false, kd, 160);
        }
        if ((elem == EL_NONE || elem == EL_FIRE) && vdist(p, P.pos) < r * 0.45f && !buff_has(B_FIREPROOF) && G.state == ST_PLAY) damage_player(1, EL_NONE);
    }
    world_explode_tiles(p, r);
}

void chain_lightning(Vector2 from, float dmg, int jumps, int skipIdx) {
    int hitIdx[12];
    int nh = 0;
    if (skipIdx >= 0) hitIdx[nh++] = skipIdx;
    Vector2 cur = from;
    Bolt *bo = NULL;
    for (int i = 0; i < MAX_BOLT; i++)
        if (bolts[i].t <= 0) { bo = &bolts[i]; break; }
    if (bo) { bo->n = 1; bo->pts[0] = from; bo->t = 0.18f; bo->c = rgba(210, 160, 255, 255); }
    for (int j = 0; j < jumps; j++) {
        int best = -1;
        float bd = 80;
        for (int i = 0; i < MAX_EN; i++) {
            if (!en[i].on || en[i].spawnT > 0) continue;
            bool skip = false;
            for (int k = 0; k < nh; k++) if (hitIdx[k] == i) skip = true;
            if (skip) continue;
            float d = vdist(cur, en[i].pos);
            if (d < bd) { bd = d; best = i; }
        }
        if (best < 0) break;
        hitIdx[nh++] = best;
        cur = en[best].pos;
        if (bo && bo->n < 8) bo->pts[bo->n++] = cur;
        damage_enemy(&en[best], dmg, EL_SHOCK, false, (Vector2){0, 0}, 0);
    }
    if (bo && bo->n > 1) sfx_at(S_zap, from, 0.3f, frange(1.0f, 1.3f));
}

static void split_bullet(Bullet *b) {
    if (b->gen >= 1) return;
    float base = atan2f(b->vel.y, b->vel.x);
    for (int k = -1; k <= 1; k++) {
        float ang = b->enemy ? base + k * 2.094f + 1.0f : base + k * 0.5f;
        if (b->enemy) ang = frange(0, 6.28f);
        Bullet *n = bullet_add(b->enemy, b->type == PJ_GRENADE ? PJ_PELLET : b->type, b->pos, ang, fmaxf(120, b->speed * 0.8f), b->dmg * (b->enemy ? 1 : 0.5f), b->col);
        if (!n) continue;
        n->gen = b->gen + 1;
        n->elem = b->elem;
        n->life = n->maxLife = b->enemy ? 4 : 0.6f;
        n->r = b->enemy ? 3 : 2;
        n->flags = b->flags & (WF_PIERCE | WF_EXPLODE);
        n->radius = b->radius * 0.5f;
    }
    if (b->enemy) {
        for (int k = 0; k < 5; k++) {
            Bullet *n = bullet_add(true, PJ_ORB, b->pos, k * 1.2566f + frand(), 80, b->dmg, b->col);
            if (n) { n->gen = 1; n->elem = b->elem; }
        }
    }
}

static void bullet_end(Bullet *b) {
    if (b->flags & WF_EXPLODE) explode(b->pos, b->radius > 0 ? b->radius : 20, b->dmg, b->enemy, b->elem);
    if (b->flags & WF_SPLIT) split_bullet(b);
    if (!(b->flags & WF_EXPLODE)) {
        part_burst(b->pos, 4, 50, 0.25f, 1, b->col, PA_DOT);
        if (b->type == PJ_GLOB && b->enemy && b->elem == EL_POISON && (b->flags & WF_ARC)) zone_add(0, b->pos, 20, 3.5f, true);
    }
    if (b->type == PJ_GLOB && !b->enemy && b->elem == EL_POISON && (b->flags & WF_ARC)) {
        zone_add(0, b->pos, b->radius > 30 ? b->radius : 40, 4.5f, false);
        part_burst(b->pos, 16, 60, 0.6f, 6, rgba(120, 220, 60, 150), PA_SMOKE);
    }
    b->on = false;
}

static void player_bullet_hit(Bullet *b, Enemy *e, int ei) {
    const EnemyDef *d = &EDEF[e->type];
    if ((d->flags & EF_SHIELD) && e->freezeT <= 0 && e->stunT <= 0) {
        float fa = atan2f(b->pos.y - e->pos.y, b->pos.x - e->pos.x);
        float diff = fabsf(remainderf(fa - e->aux[1], 6.2832f));
        if (diff < 1.0f) {
            part_burst(b->pos, 5, 80, 0.25f, 1, rgba(255, 240, 160, 255), PA_SPARK);
            sfx_at(S_wall, b->pos, 0.4f, 1.6f);
            b->on = false;
            return;
        }
    }
    bool crit = b->crit;
    float dm = b->dmg * (crit ? 2.f : 1.f);
    if (crit && b->elem && buff_has(B_ELEMCRIT)) dm *= 1.25f;
    Vector2 kd = Vector2Normalize(b->vel);
    float kn = (b->flags & WF_KNOCK) ? 220 : 60;
    int elem = b->elem;
    if (elem == EL_FIRE && rand() % 100 > 55) elem = 0;
    if (elem == EL_ICE && rand() % 100 > 30) elem = 0;
    if (elem == EL_POISON && rand() % 100 > 60) elem = 0;
    if (elem == EL_SHOCK && rand() % 100 > 50) elem = 0;
    damage_enemy(e, dm, elem, crit, kd, kn);
    if (b->flags & WF_SLOW) e->slowT = fmaxf(e->slowT, 1.5f);
    if ((b->flags & WF_CHAIN) || (b->elem == EL_SHOCK && rand() % 100 < 35)) chain_lightning(b->pos, b->dmg * 0.6f, 3, ei);
    sfx_at(rand() % 2 ? S_hit : S_hit3, b->pos, 0.3f, frange(0.9f, 1.2f));
    part_burst(b->pos, 3, 70, 0.2f, 1, b->col, PA_SPARK);
    if (b->nhit < 8) b->hit[b->nhit++] = (short)ei;
    bool pierce = (b->flags & WF_PIERCE) || (crit && buff_has(B_CRITPIERCE));
    if (b->flags & WF_NOVA) {
        for (int k = 0; k < 6; k++) {
            Bullet *n = bullet_add(false, PJ_ORB, b->pos, k * 1.047f, 160, b->dmg * 0.35f, b->col);
            if (n) { n->life = n->maxLife = 0.4f; n->r = 2; n->gen = 1; n->hit[0] = (short)ei; n->nhit = 1; }
        }
        b->flags &= ~WF_NOVA;
    }
    if (!pierce || b->type == PJ_FLAME) {
        if (b->type == PJ_FLAME && pierce) return;
        bullet_end(b);
    }
}

static void bullet_wall(Bullet *b, Vector2 prev) {
    int tx = (int)floorf(b->pos.x / TILE), ty = (int)floorf(b->pos.y / TILE);
    unsigned char t = tile[ty][tx];
    if (t == T_CRATE || t == T_BARREL) {
        crate_hit(tx, ty, b->enemy ? 4 : b->dmg);
        if (b->flags & WF_DRILL) return;
    }
    int bounces = b->bounce;
    if (bounces > 0) {
        b->bounce--;
        int ptx = (int)floorf(prev.x / TILE), pty = (int)floorf(prev.y / TILE);
        bool hx = tsolid(tx, pty), hy = tsolid(ptx, ty);
        if (hx || !hy) b->vel.x = -b->vel.x;
        if (hy || !hx) b->vel.y = -b->vel.y;
        b->pos = prev;
        b->nhit = 0;
        part_burst(prev, 2, 40, 0.2f, 1, b->col, PA_DOT);
        return;
    }
    if (!b->enemy) sfx_at(S_wall, b->pos, 0.15f, frange(1.0f, 1.4f));
    b->pos = prev;
    bullet_end(b);
}

void beams_new_frame(void) { nbeam = 0; }

void bullets_update(float dt) {
    for (int i = 0; i < MAX_BOLT; i++) if (bolts[i].t > 0) bolts[i].t -= dt;
    for (int i = 0; i < MAX_BUL; i++) {
        Bullet *b = &bul[i];
        if (!b->on) continue;
        b->t += dt;
        b->life -= dt;
        b->spin += dt * 14;
        if (b->flags & WF_ARC) {
            float k = 1.f - b->life / b->maxLife;
            if (k >= 1) {
                b->pos = b->tgt;
                if (b->enemy) {
                    if (b->type == PJ_SNOWBALL) {
                        for (int q = 0; q < 8; q++) {
                            Bullet *n = bullet_add(true, PJ_ICE, b->pos, q * 0.785f, 85, b->dmg, rgba(200, 240, 255, 255));
                            if (n) n->gen = 1;
                        }
                        part_burst(b->pos, 10, 80, 0.4f, 2, rgba(240, 250, 255, 255), PA_SQUARE);
                        sfx_at(S_pop, b->pos, 0.4f, 0.8f);
                        if (vdist(b->pos, P.pos) < 12) damage_player((int)b->dmg, EL_ICE);
                        allies_hurt_area(b->pos, 14, (int)fmaxf(1, b->dmg));
                        b->on = false;
                    } else {
                        if (vdist(b->pos, P.pos) < 12) damage_player((int)b->dmg, b->elem);
                        allies_hurt_area(b->pos, 14, (int)fmaxf(1, b->dmg));
                        bullet_end(b);
                    }
                } else bullet_end(b);
                continue;
            }
            b->pos.x = b->start.x + (b->tgt.x - b->start.x) * k;
            b->pos.y = b->start.y + (b->tgt.y - b->start.y) * k;
            b->z = sinf(k * 3.14159f) * fminf(60, 20 + vdist(b->start, b->tgt) * 0.25f);
            if (b->type == PJ_FIRE || b->type == PJ_ROCKET) part_add(PA_EMBER, (Vector2){b->pos.x, b->pos.y - b->z}, (Vector2){0, 0}, 0.4f, 1, rgba(255, 160, 60, 255));
            continue;
        }
        if (b->life <= 0) { bullet_end(b); continue; }
        if ((b->flags & WF_HOMING) && b->homing > 0) {
            Vector2 tgt;
            bool has = false;
            if (b->enemy) { tgt = P.pos; has = true; }
            else {
                Enemy *e = nearest_enemy(b->pos, 160, -1);
                if (e) { tgt = e->pos; has = true; }
            }
            if (has) {
                float cur = atan2f(b->vel.y, b->vel.x), want = angle_to(b->pos, tgt);
                float diff = remainderf(want - cur, 6.2832f);
                float mx = b->homing * dt;
                cur += clampf(diff, -mx, mx);
                float sp = hypotf(b->vel.x, b->vel.y);
                b->vel = vpolar(cur, sp);
            }
        }
        if (b->flags & WF_RETURN) {
            if (b->t > 0.38f) {
                float sp = fmaxf(hypotf(b->vel.x, b->vel.y), 200);
                b->vel = vpolar(angle_to(b->pos, P.pos), sp);
                if (vdist(b->pos, P.pos) < 10) { b->on = false; continue; }
                b->nhit = b->t > 0.4f && b->nhit > 4 ? 0 : b->nhit;
            }
        }
        if (b->type == PJ_FLAME) {
            b->vel.x *= powf(0.2f, dt);
            b->vel.y *= powf(0.2f, dt);
            b->r = 2 + (1 - b->life / b->maxLife) * 5;
        }
        if (b->type == PJ_BUBBLE && !b->enemy) {
            b->vel.x *= powf(0.4f, dt);
            b->vel.y *= powf(0.4f, dt);
        }
        if (b->type == PJ_ROCKET || b->type == PJ_MISSILE) {
            if (fmodf(b->t, 0.03f) < dt) part_add(PA_SMOKE, b->pos, (Vector2){frange(-8, 8), frange(-8, 8)}, 0.5f, 2, rgba(200, 200, 210, 140));
        }
        if (b->type == PJ_FIRE && fmodf(b->t, 0.05f) < dt) part_add(PA_EMBER, b->pos, (Vector2){frange(-10, 10), frange(-10, 10)}, 0.3f, 1, rgba(255, 170, 60, 255));
        float spd = hypotf(b->vel.x, b->vel.y);
        int steps = (int)(spd * dt / 4) + 1;
        float sdt = dt / steps;
        for (int s = 0; s < steps && b->on; s++) {
            Vector2 prev = b->pos;
            b->pos.x += b->vel.x * sdt;
            b->pos.y += b->vel.y * sdt;
            int tx = (int)floorf(b->pos.x / TILE), ty = (int)floorf(b->pos.y / TILE);
            if (tblock_bullet(tx, ty)) {
                if (b->type == PJ_FLAME && !(tile[ty][tx] == T_CRATE)) { b->vel = (Vector2){0, 0}; b->pos = prev; continue; }
                bullet_wall(b, prev);
                if (!b->on) break;
                continue;
            }
            if (b->enemy) {
                if (P.hero == 7 && P.skillT > 0 && vdist(b->pos, P.pos) < 18) {
                    b->enemy = false;
                    b->vel = vpolar(angle_to(P.pos, b->pos), spd * 1.2f);
                    b->dmg = 6 + G.area * 3;
                    b->life = b->maxLife = 1.5f;
                    b->col = rgba(255, 230, 120, 255);
                    continue;
                }
                if (!P.dead && vdist(b->pos, P.pos) < b->r + 3) {
                    if (P.invT <= 0 && P.dodgeT <= 0) {
                        damage_player((int)b->dmg, b->elem);
                        bullet_end(b);
                    }
                    break;
                }
                bool hitAlly = false;
                for (int k = 0; k < MAX_ALLY; k++)
                    if (allies[k].on && vdist(allies[k].pos, b->pos) < b->r + 5) { ally_hurt(k, (int)fmaxf(1, b->dmg)); bullet_end(b); hitAlly = true; break; }
                if (hitAlly) break;
            } else {
                for (int k = 0; k < MAX_EN && b->on; k++) {
                    Enemy *e = &en[k];
                    if (!e->on || e->spawnT > 0) continue;
                    bool already = false;
                    for (int h = 0; h < b->nhit; h++) if (b->hit[h] == k) already = true;
                    if (already) continue;
                    float rr = b->r + EDEF[e->type].r;
                    float dx = b->pos.x - e->pos.x, dy = b->pos.y - (e->pos.y - 3);
                    if (dx * dx + dy * dy < rr * rr) player_bullet_hit(b, e, k);
                }
            }
        }
    }
}

bool melee_arc_hit(Vector2 c, float ang, float reach, float arc, float dmg, int elem, int crit, unsigned flags) {
    bool any = false;
    bool reflect = (flags & WF_REFLECT) || buff_has(B_DEFLECT);
    for (int i = 0; i < MAX_EN; i++) {
        Enemy *e = &en[i];
        if (!e->on || e->spawnT > 0) continue;
        float d = vdist(c, e->pos);
        if (d > reach + EDEF[e->type].r) continue;
        float da = fabsf(remainderf(angle_to(c, e->pos) - ang, 6.2832f));
        if (da > arc * 0.5f && d > 10) continue;
        bool cr = rand() % 100 < crit;
        Vector2 kd = Vector2Normalize(Vector2Subtract(e->pos, c));
        damage_enemy(e, dmg * (cr ? 2 : 1), elem, cr, kd, (flags & WF_KNOCK) ? 260 : 110);
        part_burst(e->pos, 5, 90, 0.25f, 1, rgba(255, 255, 255, 255), PA_SPARK);
        any = true;
    }
    for (int i = 0; i < MAX_BUL; i++) {
        Bullet *b = &bul[i];
        if (!b->on || !b->enemy || (b->flags & WF_ARC)) continue;
        float d = vdist(c, b->pos);
        if (d > reach + 4) continue;
        float da = fabsf(remainderf(angle_to(c, b->pos) - ang, 6.2832f));
        if (da > arc * 0.5f + 0.3f) continue;
        if (reflect) {
            b->enemy = false;
            float sp = fmaxf(160, hypotf(b->vel.x, b->vel.y) * 1.3f);
            b->vel = vpolar(angle_to(c, b->pos), sp);
            b->dmg = fmaxf(4, dmg * 0.5f);
            b->life = b->maxLife = 1.5f;
            b->col = rgba(255, 240, 140, 255);
            b->nhit = 0;
        } else {
            part_add(PA_DOT, b->pos, (Vector2){0, -20}, 0.3f, 2, b->col);
            b->on = false;
        }
    }
    int x0 = (int)((c.x - reach) / TILE), x1 = (int)((c.x + reach) / TILE), y0 = (int)((c.y - reach) / TILE), y1 = (int)((c.y + reach) / TILE);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            if (x < 0 || y < 0 || x >= MAP_W || y >= MAP_H) continue;
            if (tile[y][x] != T_CRATE && tile[y][x] != T_BARREL) continue;
            Vector2 tc = {x * TILE + 8.f, y * TILE + 8.f};
            if (vdist(tc, c) > reach + 8) continue;
            float da = fabsf(remainderf(angle_to(c, tc) - ang, 6.2832f));
            if (da > arc * 0.5f + 0.4f) continue;
            crate_hit(x, y, dmg);
        }
    return any;
}

void beam_fire(Vector2 a, float ang, float dmg, int elem, unsigned flags, Color col, float width, int crit) {
    Vector2 start = a;
    float dir = ang;
    int segs = (flags & WF_BOUNCE) ? 2 : 1;
    if (buff_has(B_RICOCHET) && segs < 2) segs = 2;
    bool pierce = flags & (WF_PIERCE | WF_BIG);
    for (int s = 0; s < segs; s++) {
        float L = ray_wall(start, dir, 420);
        float stopAt = L;
        int hitIdx = -1;
        Vector2 ab = vpolar(dir, 1);
        if (!pierce) {
            for (int i = 0; i < MAX_EN; i++) {
                Enemy *e = &en[i];
                if (!e->on || e->spawnT > 0) continue;
                Vector2 ap = Vector2Subtract((Vector2){e->pos.x, e->pos.y - 3}, start);
                float t = Vector2DotProduct(ap, ab);
                if (t < 0 || t > stopAt) continue;
                Vector2 cl = Vector2Add(start, Vector2Scale(ab, t));
                if (vdist(cl, (Vector2){e->pos.x, e->pos.y - 3}) < EDEF[e->type].r + width * 0.5f) { stopAt = t; hitIdx = i; }
            }
        }
        Vector2 end = Vector2Add(start, Vector2Scale(ab, stopAt));
        if (dmg > 0) {
            for (int i = 0; i < MAX_EN; i++) {
                Enemy *e = &en[i];
                if (!e->on || e->spawnT > 0) continue;
                if (!pierce && i != hitIdx) continue;
                Vector2 ap = Vector2Subtract((Vector2){e->pos.x, e->pos.y - 3}, start);
                float t = Vector2DotProduct(ap, ab);
                if (t < 0 || t > stopAt + 4) continue;
                Vector2 cl = Vector2Add(start, Vector2Scale(ab, t));
                if (vdist(cl, (Vector2){e->pos.x, e->pos.y - 3}) > EDEF[e->type].r + width * 0.5f + 1) continue;
                bool cr = rand() % 100 < crit;
                int el = elem && rand() % 100 < 25 ? elem : 0;
                damage_enemy(e, dmg * (cr ? 2 : 1), el, cr, ab, 20);
                if (flags & WF_CHAIN && rand() % 100 < 30) chain_lightning(e->pos, dmg * 0.5f, 2, i);
            }
            if (flags & WF_DRILL) {
                int tx = (int)floorf((end.x + ab.x * 3) / TILE), ty = (int)floorf((end.y + ab.y * 3) / TILE);
                crate_hit(tx, ty, dmg * 2);
            } else {
                int tx = (int)floorf((end.x + ab.x * 3) / TILE), ty = (int)floorf((end.y + ab.y * 3) / TILE);
                if (tx >= 0 && ty >= 0 && tx < MAP_W && ty < MAP_H && (tile[ty][tx] == T_CRATE || tile[ty][tx] == T_BARREL)) crate_hit(tx, ty, dmg);
            }
        }
        if (nbeam < MAX_BEAM) beams[nbeam++] = (BeamSeg){start, end, 1, width, col};
        part_add(PA_SPARK, end, vpolar(dir + 3.14159f + frange(-0.8f, 0.8f), frange(40, 90)), 0.2f, 1, col);
        if (s + 1 < segs && hitIdx < 0 && stopAt >= L - 0.5f) {
            Vector2 back = Vector2Subtract(end, Vector2Scale(ab, 2));
            int tx = (int)floorf((end.x + ab.x * 3) / TILE), ty = (int)floorf((end.y + ab.y * 3) / TILE);
            int btx = (int)floorf(back.x / TILE), bty = (int)floorf(back.y / TILE);
            bool hx = tsolid(tx, bty), hy = tsolid(btx, ty);
            Vector2 v = ab;
            if (hx || !hy) v.x = -v.x;
            if (hy || !hx) v.y = -v.y;
            dir = atan2f(v.y, v.x);
            start = back;
        } else break;
    }
}

void beams_draw(void) {
    for (int i = 0; i < nbeam; i++) {
        BeamSeg *s = &beams[i];
        Vector2 a = {roundf(s->a.x) - icam.x, roundf(s->a.y) - icam.y}, b = {roundf(s->b.x) - icam.x, roundf(s->b.y) - icam.y};
        float w = s->w * (0.85f + 0.15f * sinf(gtime * 40));
        DrawLineEx(a, b, w + 2, cfade(s->c, 0.45f));
        DrawLineEx(a, b, w, s->c);
        DrawLineEx(a, b, fmaxf(1, w * 0.4f), rgba(255, 255, 255, 240));
        DrawCircleV(b, w * 0.8f + 1, s->c);
        DrawCircleV(b, w * 0.4f, WHITE);
        DrawCircleV(a, w * 0.6f + 1, s->c);
        int n = (int)(vdist(s->a, s->b) / 24) + 1;
        for (int k = 0; k <= n; k++) {
            float t = (float)k / n;
            glow_add(s->a.x + (s->b.x - s->a.x) * t, s->a.y + (s->b.y - s->a.y) * t, w * 2.5f, cfade(s->c, 0.35f));
        }
        light_add(s->b.x, s->b.y, 50, s->c);
    }
    for (int i = 0; i < MAX_BOLT; i++) {
        Bolt *bo = &bolts[i];
        if (bo->t <= 0 || bo->n < 2) continue;
        for (int k = 0; k + 1 < bo->n; k++) {
            Vector2 a = bo->pts[k], b = bo->pts[k + 1];
            Vector2 prev = a;
            for (int s = 1; s <= 5; s++) {
                float t = s / 5.f;
                Vector2 p = {a.x + (b.x - a.x) * t + (s < 5 ? frange(-4, 4) : 0), a.y + (b.y - a.y) * t + (s < 5 ? frange(-4, 4) : 0)};
                DrawLineEx((Vector2){prev.x - icam.x, prev.y - icam.y - 3}, (Vector2){p.x - icam.x, p.y - icam.y - 3}, 2, bo->c);
                DrawLineV((Vector2){prev.x - icam.x, prev.y - icam.y - 3}, (Vector2){p.x - icam.x, p.y - icam.y - 3}, WHITE);
                prev = p;
            }
            glow_add(b.x, b.y - 3, 12, cfade(bo->c, 0.6f));
        }
    }
}

static int pjs_for(int type) {
    switch (type) {
    case PJ_ARROW: return PJS_ARROW;
    case PJ_ROCKET: return PJS_ROCKET;
    case PJ_MISSILE: return PJS_MISSILE;
    case PJ_GRENADE: return PJS_GRENADE;
    case PJ_SHURIKEN: return PJS_SHURIKEN;
    case PJ_BOOMERANG: return PJS_BOOMERANG;
    case PJ_SAW: return PJS_SAW;
    case PJ_STAR: return PJS_STAR;
    case PJ_NOTE: return PJS_NOTE;
    case PJ_BONE: return PJS_BONE;
    case PJ_CARD: return PJS_CARD;
    case PJ_LEAF: return PJS_LEAF;
    case PJ_FEATHER: return PJS_FEATHER;
    case PJ_FISH: return PJS_FISH;
    case PJ_BUBBLE: return PJS_BUBBLE;
    case PJ_SNOWBALL: return PJS_SNOWBALL;
    case PJ_COINP: return PJS_COINP;
    case PJ_PETAL: return PJS_PETAL;
    case PJ_KUNAI: return PJS_KUNAI;
    case PJ_AXE: return PJS_AXE;
    case PJ_SKULL: return PJS_SKULL;
    case PJ_DICE: return PJS_DICE;
    case PJ_CARROT: return PJS_CARROT;
    case PJ_DONUT: return PJS_DONUT;
    default: return -1;
    }
}

static bool spins(int type) {
    return type == PJ_SHURIKEN || type == PJ_BOOMERANG || type == PJ_SAW || type == PJ_BONE || type == PJ_CARD || type == PJ_AXE ||
           type == PJ_DICE || type == PJ_DONUT || type == PJ_STAR || type == PJ_COINP || type == PJ_PETAL || type == PJ_LEAF;
}

void bullets_draw(void) {
    for (int i = 0; i < MAX_BUL; i++) {
        Bullet *b = &bul[i];
        if (!b->on) continue;
        float x = roundf(b->pos.x) - icam.x, y = roundf(b->pos.y - b->z) - icam.y;
        if (x < -30 || y < -30 || x > VW + 30 || y > VH + 30) continue;
        float ang = atan2f(b->vel.y, b->vel.x);
        Color c = b->col;
        bool big = b->flags & WF_BIG;
        if (b->flags & WF_ARC) {
            spr(G_SHADOW, b->pos.x, b->pos.y + 2, false, rgba(255, 255, 255, 90));
            if (b->enemy) {
                float k = 1.f - b->life / b->maxLife;
                DrawCircleLines((int)(b->tgt.x - icam.x), (int)(b->tgt.y - icam.y), 8 + 4 * (1 - k), rgba(255, 70, 70, 160));
            }
        }
        int ps = pjs_for(b->type);
        if (b->enemy && b->type != PJ_ARROW && b->type != PJ_SKULL && b->type != PJ_MISSILE && b->type != PJ_BONE && b->type != PJ_SNOWBALL) {
            float r = b->r;
            if (b->type == PJ_WAVE) {
                Vector2 n = vpolar(ang + 1.5708f, 1);
                for (int k = -5; k <= 5; k++) {
                    float off = fabsf((float)k) * 0.5f;
                    DrawRectangle((int)(x + n.x * k - cosf(ang) * off), (int)(y + n.y * k - sinf(ang) * off), 2, 2, k == 0 || abs(k) < 4 ? rgba(255, 250, 240, 255) : c);
                }
                glow_add(b->pos.x, b->pos.y, 10, cfade(c, 0.5f));
                continue;
            }
            if (b->type == PJ_ICE || b->type == PJ_BOLTP) {
                Vector2 d = vpolar(ang, 4);
                DrawLineEx((Vector2){x - d.x, y - d.y}, (Vector2){x + d.x, y + d.y}, 4, rgba(30, 20, 40, 255));
                DrawLineEx((Vector2){x - d.x, y - d.y}, (Vector2){x + d.x, y + d.y}, 2.5f, c);
                DrawLineV((Vector2){x - d.x * 0.5f, y - d.y * 0.5f}, (Vector2){x + d.x * 0.5f, y + d.y * 0.5f}, WHITE);
                glow_add(b->pos.x, b->pos.y, 8, cfade(c, 0.5f));
                continue;
            }
            DrawCircle((int)x, (int)y, r + 1, rgba(30, 20, 40, 255));
            DrawCircle((int)x, (int)y, r, c);
            DrawCircle((int)x, (int)y, fmaxf(1, r - 1.5f), rgba(255, 245, 235, 255));
            glow_add(b->pos.x, b->pos.y - b->z, r * 3, cfade(c, 0.45f));
            continue;
        }
        if (b->pspr > 0) {
            spr_rot(b->pspr, b->pos.x, b->pos.y - b->z, ang, false, WHITE);
            continue;
        }
        if (ps >= 0) {
            float a = spins(b->type) ? b->spin : ang;
            spr_rot(G_PROJ + ps, b->pos.x, b->pos.y - b->z, a, false, WHITE);
            if (b->type == PJ_ROCKET || b->type == PJ_MISSILE) glow_add(b->pos.x - cosf(ang) * 5, b->pos.y - sinf(ang) * 5, 8, rgba(255, 160, 60, 180));
            continue;
        }
        switch (b->type) {
        case PJ_BULLET:
        case PJ_PELLET: {
            float r = b->type == PJ_PELLET ? 1.5f : 2.f;
            if (big) r += 1.5f;
            DrawCircle((int)x, (int)y, r + 1, rgba(40, 24, 20, 255));
            DrawCircle((int)x, (int)y, r, c);
            DrawRectangle((int)x - 1 + (r > 2), (int)y - 1 + (r > 2), 1, 1, WHITE);
            glow_add(b->pos.x, b->pos.y, r * 3, cfade(c, 0.35f));
        } break;
        case PJ_HEAVY: {
            float r = big ? 5 : 3.5f;
            Vector2 d = vpolar(ang, 2);
            DrawCircle((int)(x - d.x), (int)(y - d.y), r, cfade(c, 0.5f));
            DrawCircle((int)x, (int)y, r + 1, rgba(40, 24, 20, 255));
            DrawCircle((int)x, (int)y, r, c);
            DrawCircle((int)x, (int)y, r - 1.5f, rgba(255, 250, 220, 255));
            glow_add(b->pos.x, b->pos.y, r * 3, cfade(c, 0.4f));
        } break;
        case PJ_ORB:
        case PJ_SPARK: {
            float r = big ? 6 : 3;
            Color oc = b->type == PJ_SPARK ? rgba(210, 160, 255, 255) : c;
            DrawCircle((int)x, (int)y, r + 1, cfade(oc, 0.5f));
            DrawCircle((int)x, (int)y, r, oc);
            DrawCircle((int)x, (int)y, r * 0.5f, WHITE);
            if (b->type == PJ_SPARK && ((int)(b->t * 30)) % 2) {
                for (int k = 0; k < 2; k++) {
                    Vector2 d = vpolar(frange(0, 6.28f), r + 3);
                    DrawLineV((Vector2){x, y}, (Vector2){x + d.x, y + d.y}, WHITE);
                }
            }
            glow_add(b->pos.x, b->pos.y, r * 3.5f, cfade(oc, 0.5f));
            light_add(b->pos.x, b->pos.y, 40, oc);
        } break;
        case PJ_BOLTP: {
            Vector2 d = vpolar(ang, big ? 7 : 5);
            DrawLineEx((Vector2){x - d.x, y - d.y}, (Vector2){x + d.x, y + d.y}, big ? 4 : 3, c);
            DrawLineV((Vector2){x - d.x * 0.6f, y - d.y * 0.6f}, (Vector2){x + d.x, y + d.y}, WHITE);
            glow_add(b->pos.x, b->pos.y, 10, cfade(c, 0.5f));
        } break;
        case PJ_FIRE: {
            float r = big ? 6 : 3.5f;
            DrawCircle((int)x, (int)y, r + 1, rgba(200, 60, 20, 255));
            DrawCircle((int)x, (int)y, r, rgba(255, 140, 40, 255));
            DrawCircle((int)x + 1, (int)y - 1, r * 0.5f, rgba(255, 240, 150, 255));
            glow_add(b->pos.x, b->pos.y, r * 4, rgba(255, 130, 40, 150));
            light_add(b->pos.x, b->pos.y, 50, rgba(255, 160, 80, 255));
        } break;
        case PJ_ICE: {
            Vector2 d = vpolar(ang, big ? 6 : 4);
            DrawLineEx((Vector2){x - d.x, y - d.y}, (Vector2){x + d.x, y + d.y}, big ? 4 : 3, rgba(120, 200, 255, 255));
            DrawLineV((Vector2){x - d.x * 0.5f, y - d.y * 0.5f}, (Vector2){x + d.x, y + d.y}, WHITE);
            glow_add(b->pos.x, b->pos.y, 9, rgba(140, 220, 255, 140));
        } break;
        case PJ_GLOB: {
            float r = big ? 5 : 3;
            DrawCircle((int)x, (int)y, r + 1, rgba(40, 90, 30, 255));
            DrawCircle((int)x, (int)y, r, rgba(130, 230, 80, 255));
            DrawRectangle((int)x - 1, (int)y - 1, 1, 1, rgba(230, 255, 200, 255));
            glow_add(b->pos.x, b->pos.y, r * 3, rgba(130, 230, 80, 120));
        } break;
        case PJ_WAVE: {
            Vector2 n = vpolar(ang + 1.5708f, 1);
            float L = big ? 9 : 7;
            for (int k = (int)-L; k <= (int)L; k++) {
                float off = (k * k) / (L * 1.6f);
                float px = x + n.x * k - cosf(ang) * off, py = y + n.y * k - sinf(ang) * off;
                DrawRectangle((int)px, (int)py, 2, 2, abs(k) < L - 2 ? WHITE : c);
            }
            glow_add(b->pos.x, b->pos.y, 12, cfade(c, 0.5f));
        } break;
        case PJ_FLAME: {
            float k = 1.f - b->life / b->maxLife;
            Color fc = b->elem == EL_ICE ? rgba(170, 230, 255, 255) : b->elem == EL_POISON ? rgba(140, 230, 90, 255) : b->elem == EL_SHOCK ? rgba(200, 150, 255, 255) : rgba(255, 150, 50, 255);
            Color fc2 = b->elem == EL_FIRE || b->elem == EL_NONE ? rgba(255, 70, 30, 255) : fc;
            Color cc = k < 0.4f ? rgba(255, 240, 180, 255) : k < 0.7f ? fc : fc2;
            DrawCircle((int)x, (int)y, b->r, cfade(cc, 1.f - k * 0.6f));
            glow_add(b->pos.x, b->pos.y, b->r * 3, cfade(fc, 0.35f * (1 - k)));
            light_add(b->pos.x, b->pos.y, 30, fc);
        } break;
        default:
            DrawCircle((int)x, (int)y, 2, c);
            break;
        }
    }
    beams_draw();
}
