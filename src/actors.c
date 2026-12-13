#include "game.h"

Enemy en[MAX_EN];
Ally allies[MAX_ALLY];
Zone zones[MAX_ZONE];
bool move_circle_fly(Vector2 *p, Vector2 d, float r);

enum { AI_MELEE, AI_SHOOT, AI_CHARGE, AI_TURRET, AI_SNIPER, AI_BOMBER, AI_SUMMON, AI_FLYER, AI_TELE, AI_SLIME, AI_SHIELD, AI_LOBBER, AI_DUMMY, AI_BOSS };
enum { A_NONE, A_SINGLE, A_TRIPLE, A_BURST, A_RING8, A_RING12, A_SPIRAL, A_SHOTGUN, A_LOB, A_SNIPE, A_SUMMON, A_SWING };

#define CR(r, g, b) {r, g, b, 255}
const EnemyDef EDEF[] = {
    {"Goblin", ES_GOBLIN, 16, 46, AI_MELEE, A_SWING, 0.9f, 0, 1, 1, 6, 0, S_die_mon, CR(255, 120, 80), 0, 2},
    {"Goblin Gunner", ES_GOBLIN_RED, 14, 40, AI_SHOOT, A_SINGLE, 0.7f, 105, 1, 0, 6, 0, S_die_mon, CR(255, 110, 60), 0, 2},
    {"Goblin Shaman", ES_SHAMAN, 18, 34, AI_SUMMON, A_TRIPLE, 0.28f, 90, 1, 0, 6, 0, S_die_mon, CR(200, 120, 255), 0, 3},
    {"Bristle Boar", ES_BOAR, 26, 40, AI_CHARGE, A_NONE, 0.5f, 0, 0, 2, 7, 0, S_die_mon2, CR(255, 120, 80), 0, 3},
    {"Spitter Bloom", ES_PLANT, 22, 0, AI_TURRET, A_RING8, 0.45f, 80, 1, 0, 6, EF_STATIC | EF_NOKNOCK, S_die_mon2, CR(255, 110, 170), 0, 2},
    {"Moss Slime", ES_SLIME, 18, 50, AI_SLIME, A_NONE, 1.2f, 0, 0, 1, 6, EF_SPLIT, S_pop, CR(120, 230, 90), 0, 2},
    {"Frost Goblin", ES_GOBLIN_ICE, 16, 40, AI_SHOOT, A_TRIPLE, 0.6f, 100, 1, 0, 6, 0, S_die_mon, CR(140, 220, 255), EL_ICE, 2},
    {"Yeti", ES_YETI, 44, 36, AI_CHARGE, A_RING8, 0.45f, 90, 1, 2, 7, EF_HEAVY, S_die_mon2, CR(160, 220, 255), EL_ICE, 4},
    {"Snowman", ES_SNOWMAN, 24, 16, AI_LOBBER, A_LOB, 0.45f, 110, 1, 0, 6, EF_NOKNOCK, S_pop, CR(230, 245, 255), EL_ICE, 3},
    {"Bomb Penguin", ES_PENGUIN, 10, 72, AI_BOMBER, A_NONE, 1.f, 0, 2, 1, 6, 0, S_pop, CR(255, 180, 60), 0, 2},
    {"Frost Bloom", ES_PLANT_ICE, 24, 0, AI_TURRET, A_SPIRAL, 0.35f, 85, 1, 0, 6, EF_STATIC | EF_NOKNOCK, S_die_mon2, CR(140, 220, 255), EL_ICE, 3},
    {"Ice Slime", ES_SLIME_ICE, 18, 50, AI_SLIME, A_NONE, 1.2f, 0, 0, 1, 6, EF_SPLIT, S_pop, CR(140, 220, 255), EL_ICE, 2},
    {"Bone Archer", ES_SKELETON, 14, 40, AI_SHOOT, A_SINGLE, 0.8f, 150, 1, 0, 6, 0, S_die_hum, CR(240, 230, 210), 0, 2},
    {"Grave Knight", ES_SKELETON_DARK, 20, 62, AI_MELEE, A_SWING, 1.1f, 0, 1, 1, 6, 0, S_die_hum, CR(255, 80, 80), 0, 3},
    {"Wraith", ES_GHOST, 20, 30, AI_TELE, A_RING8, 0.4f, 85, 1, 0, 6, EF_FLY, S_die_mon2, CR(170, 170, 255), 0, 3},
    {"Crypt Bat", ES_BAT, 9, 74, AI_FLYER, A_NONE, 0.3f, 100, 1, 1, 5, EF_FLY, S_die_mon, CR(200, 120, 255), 0, 1},
    {"Watcher", ES_EYE, 28, 0, AI_TURRET, A_SPIRAL, 0.32f, 80, 1, 0, 6, EF_FLY | EF_STATIC | EF_NOKNOCK, S_die_mon2, CR(255, 90, 160), 0, 3},
    {"Cultist", ES_CULTIST, 22, 30, AI_TELE, A_TRIPLE, 0.45f, 95, 1, 0, 6, 0, S_die_hum, CR(255, 90, 210), 0, 3},
    {"Mummy", ES_MUMMY, 36, 30, AI_MELEE, A_SWING, 0.8f, 0, 1, 1, 6, EF_HEAVY, S_die_mon2, CR(255, 200, 120), 0, 3},
    {"Sand Scorpion", ES_SCORPION, 18, 44, AI_SHOOT, A_TRIPLE, 0.6f, 100, 1, 0, 7, 0, S_die_mon, CR(255, 190, 90), 0, 2},
    {"Venom Scorpion", ES_SCORPION_VENOM, 20, 44, AI_SHOOT, A_SHOTGUN, 0.45f, 95, 1, 0, 7, 0, S_die_mon, CR(190, 120, 255), EL_POISON, 3},
    {"Dune Crab", ES_CRAB, 24, 44, AI_CHARGE, A_NONE, 0.5f, 0, 0, 2, 7, 0, S_die_mon, CR(255, 120, 80), 0, 3},
    {"Bog Toad", ES_FROG, 24, 30, AI_LOBBER, A_LOB, 0.4f, 100, 1, 0, 7, 0, S_die_mon2, CR(140, 230, 90), EL_POISON, 3},
    {"Toxic Toad", ES_FROG_TOXIC, 26, 32, AI_SHOOT, A_SHOTGUN, 0.45f, 90, 1, 0, 7, 0, S_die_mon2, CR(190, 120, 255), EL_POISON, 3},
    {"Gnat", ES_MOSQUITO, 8, 80, AI_FLYER, A_SINGLE, 0.35f, 100, 1, 1, 5, EF_FLY, S_die_mon, CR(255, 90, 90), 0, 1},
    {"Toxic Slime", ES_SLIME_TOXIC, 20, 50, AI_SLIME, A_NONE, 1.2f, 0, 0, 1, 6, EF_SPLIT, S_pop, CR(190, 120, 255), EL_POISON, 2},
    {"Ember Imp", ES_IMP, 20, 44, AI_SHOOT, A_BURST, 0.5f, 120, 1, 0, 6, 0, S_die_mon, CR(255, 140, 50), EL_FIRE, 3},
    {"Magma Golem", ES_GOLEM, 54, 32, AI_CHARGE, A_RING12, 0.4f, 90, 1, 2, 7, EF_HEAVY, S_die_mon2, CR(255, 120, 40), EL_FIRE, 5},
    {"Lava Slime", ES_SLIME_LAVA, 22, 50, AI_SLIME, A_NONE, 1.2f, 0, 0, 1, 6, EF_SPLIT, S_pop, CR(255, 140, 50), EL_FIRE, 2},
    {"Fire Bat", ES_BAT_FIRE, 10, 76, AI_FLYER, A_SINGLE, 0.3f, 110, 1, 1, 5, EF_FLY, S_die_mon, CR(255, 140, 50), EL_FIRE, 1},
    {"Fire Bloom", ES_PLANT_FIRE, 26, 0, AI_TURRET, A_RING12, 0.35f, 85, 1, 0, 6, EF_STATIC | EF_NOKNOCK, S_die_mon2, CR(255, 140, 50), EL_FIRE, 3},
    {"Flame Cultist", ES_CULTIST_FIRE, 24, 30, AI_TELE, A_RING8, 0.45f, 95, 1, 0, 6, 0, S_die_hum, CR(255, 150, 60), EL_FIRE, 3},
    {"Iron Guard", ES_KNIGHT, 38, 34, AI_SHIELD, A_SWING, 0.8f, 0, 1, 1, 7, EF_SHIELD | EF_HEAVY, S_die_hum, CR(255, 200, 80), 0, 4},
    {"Red Knight", ES_KNIGHT_RED, 30, 58, AI_MELEE, A_SWING, 1.0f, 0, 1, 1, 7, 0, S_die_hum, CR(255, 80, 80), 0, 4},
    {"Dark Magus", ES_KNIGHT_DARK, 30, 30, AI_TELE, A_SPIRAL, 0.35f, 90, 1, 0, 7, 0, S_die_hum, CR(200, 100, 255), 0, 4},
    {"Stone Sentinel", ES_GOLEM_STONE, 54, 30, AI_CHARGE, A_RING8, 0.45f, 90, 1, 2, 7, EF_HEAVY, S_die_mon2, CR(130, 230, 255), 0, 5},
    {"Sentry Bot", ES_ROBOT, 24, 38, AI_SHOOT, A_BURST, 0.55f, 120, 1, 0, 6, 0, S_die_bot, CR(80, 230, 255), 0, 3},
    {"Laser Bot", ES_ROBOT_RED, 22, 34, AI_SNIPER, A_SNIPE, 0.35f, 300, 2, 0, 6, 0, S_die_bot, CR(255, 80, 80), 0, 3},
    {"Hover Drone", ES_DRONE, 16, 60, AI_FLYER, A_TRIPLE, 0.45f, 105, 1, 0, 6, EF_FLY, S_die_bot, CR(255, 80, 80), 0, 2},
    {"Gun Turret", ES_TURRET, 32, 0, AI_TURRET, A_RING8, 0.5f, 95, 1, 0, 6, EF_STATIC | EF_NOKNOCK, S_die_bot, CR(255, 80, 80), 0, 3},
    // bosses (index 40..47)
    {"Thornmaw", G_BOSS_thornmaw, 620, 0, AI_BOSS, 0, 1, 90, 1, 2, 14, EF_BOSS | EF_STATIC | EF_NOKNOCK, S_exp_big, CR(255, 90, 200), 0, 30},
    {"Yeti Monarch", G_BOSS_yeti_king, 680, 40, AI_BOSS, 1, 1, 95, 1, 2, 13, EF_BOSS | EF_NOKNOCK, S_exp_big, CR(150, 220, 255), EL_ICE, 30},
    {"Bone Tyrant", G_BOSS_bone_tyrant, 1050, 36, AI_BOSS, 2, 1, 90, 1, 2, 12, EF_BOSS | EF_NOKNOCK, S_exp_big, CR(240, 230, 210), 0, 40},
    {"Dune Pharaoh", G_BOSS_pharaoh, 1050, 34, AI_BOSS, 3, 1, 90, 1, 2, 12, EF_BOSS | EF_NOKNOCK, S_exp_big, CR(255, 210, 90), 0, 40},
    {"Bog Queen", G_BOSS_bog_queen, 1100, 30, AI_BOSS, 4, 1, 90, 1, 2, 14, EF_BOSS | EF_NOKNOCK, S_exp_big, CR(170, 240, 90), EL_POISON, 40},
    {"Magma Colossus", G_BOSS_magma_colossus, 1500, 30, AI_BOSS, 5, 1, 95, 2, 2, 13, EF_BOSS | EF_NOKNOCK, S_exp_big, CR(255, 130, 40), EL_FIRE, 60},
    {"Grand Warden", G_BOSS_grand_warden, 1450, 46, AI_BOSS, 6, 1, 100, 2, 2, 12, EF_BOSS | EF_NOKNOCK, S_exp_big, CR(255, 210, 90), 0, 60},
    {"Overseer X", G_BOSS_overseer, 1500, 34, AI_BOSS, 7, 1, 100, 2, 2, 13, EF_BOSS | EF_NOKNOCK, S_exp_big, CR(255, 70, 70), 0, 60},
    // minions (48..)
    {"Slimelet", ES_SLIME, 7, 62, AI_SLIME, A_NONE, 1.4f, 0, 0, 1, 4, EF_MINION, S_pop, CR(120, 230, 90), 0, 0},
    {"Goblin Runt", ES_GOBLIN, 9, 52, AI_MELEE, A_SWING, 1.0f, 0, 1, 1, 6, EF_MINION, S_die_mon, CR(255, 120, 80), 0, 0},
    {"Thornling", ES_PLANT, 18, 0, AI_TURRET, A_SINGLE, 0.5f, 90, 1, 0, 6, EF_STATIC | EF_NOKNOCK | EF_MINION, S_die_mon2, CR(255, 110, 170), 0, 0},
    {"Skeleton", ES_SKELETON, 12, 50, AI_MELEE, A_SWING, 1.0f, 0, 1, 1, 6, EF_MINION, S_die_hum, CR(240, 230, 210), 0, 0},
    {"Training Dummy", ES_GOLEM_STONE, 99999, 0, AI_DUMMY, A_NONE, 0, 0, 0, 0, 7, EF_DUMMY | EF_STATIC | EF_NOKNOCK, S_hit, CR(255, 255, 255), 0, 0},
};
const int NEDEF = (int)(sizeof EDEF / sizeof EDEF[0]);
#define E_BOSS0 40
#define E_SLIMELET 48
#define E_RUNT 49
#define E_THORNLING 50
#define E_SKELMIN 51

static const int ROSTER[8][6] = {
    {0, 1, 2, 3, 4, 5}, {6, 7, 8, 9, 10, 11}, {12, 13, 14, 15, 16, 17}, {18, 19, 20, 21, 1, 15},
    {22, 23, 24, 25, 4, 2}, {26, 27, 28, 29, 30, 31}, {32, 33, 34, 35, 12, 17}, {36, 37, 38, 39, 36, 38}};

int biome_roster(int b, int i) { return ROSTER[b][i % 6]; }
int biome_roster_n(int b) { (void)b; return 6; }
int boss_type_for(int b) { return E_BOSS0 + b; }

void enemies_clear(void) { memset(en, 0, sizeof en); }

int enemies_alive(int room) {
    int n = 0;
    for (int i = 0; i < MAX_EN; i++)
        if (en[i].on && en[i].room == room && !(EDEF[en[i].type].flags & EF_DUMMY)) n++;
    return n;
}

static int sprite_of(const EnemyDef *d) {
    if (d->flags & EF_BOSS) return d->spr;
    return G_ENEMY[d->spr];
}

int enemy_spawn(int type, Vector2 p, int room, bool elite) {
    for (int i = 0; i < MAX_EN; i++) {
        if (en[i].on) continue;
        Enemy *e = &en[i];
        memset(e, 0, sizeof *e);
        const EnemyDef *d = &EDEF[type];
        e->on = true;
        e->type = type;
        e->pos = p;
        e->room = room;
        float scale = 1.f + 0.55f * G.area + 0.06f * G.level;
        if (d->flags & (EF_BOSS | EF_DUMMY)) scale = 1.f;
        e->hpMax = e->hp = d->hp * scale * (elite ? 1.8f : 1.f);
        e->elite = elite;
        e->spawnT = (d->flags & (EF_BOSS | EF_DUMMY)) ? 0 : 0.7f;
        e->atkT = frange(0.8f, 1.8f);
        e->face = 1;
        e->animT = frand() * 10;
        e->aux[0] = frand() * 6.28f;
        return i;
    }
    return -1;
}

Enemy *nearest_enemy(Vector2 p, float maxd, int room) {
    Enemy *best = NULL;
    float bd = maxd;
    for (int i = 0; i < MAX_EN; i++) {
        Enemy *e = &en[i];
        if (!e->on || e->spawnT > 0) continue;
        if (room >= 0 && e->room != room) continue;
        float d = vdist(p, e->pos);
        if (d < bd) { bd = d; best = e; }
    }
    return best;
}

static Color ecol(Enemy *e) { return EDEF[e->type].bcol; }

static int eb_type(Enemy *e) {
    switch (EDEF[e->type].elem) {
    case EL_ICE: return PJ_ICE;
    case EL_FIRE: return PJ_FIRE;
    case EL_POISON: return PJ_GLOB;
    default: return PJ_ORB;
    }
}

static void fire_pattern(Enemy *e, int atk) {
    const EnemyDef *d = &EDEF[e->type];
    float a = angle_to(e->pos, P.pos);
    float sp = d->bspd * (buff_has(B_SLOWBUL) ? 0.8f : 1.f);
    int dm = d->bdmg;
    Color c = ecol(e);
    int ty = eb_type(e);
    bool el = e->elite;
    switch (atk) {
    case A_SINGLE:
        enemy_shoot(e, a, sp, dm, c, d->ai == AI_SHOOT && e->type == 12 ? PJ_ARROW : ty);
        if (el) { enemy_shoot(e, a - 0.25f, sp, dm, c, ty); enemy_shoot(e, a + 0.25f, sp, dm, c, ty); }
        break;
    case A_TRIPLE:
        for (int k = -1; k <= 1; k++) enemy_shoot(e, a + k * 0.28f, sp, dm, c, ty);
        if (el) for (int k = -2; k <= 2; k += 4) enemy_shoot(e, a + k * 0.28f, sp, dm, c, ty);
        break;
    case A_BURST:
        e->burstLeft = el ? 5 : 3;
        e->aux[3] = 0;
        break;
    case A_RING8: enemy_ring(e, el ? 12 : 8, e->aux[0], sp, dm, c); e->aux[0] += 0.4f; break;
    case A_RING12: enemy_ring(e, el ? 18 : 12, e->aux[0], sp, dm, c); e->aux[0] += 0.26f; break;
    case A_SPIRAL: e->burstLeft = el ? 16 : 10; e->aux[3] = 0; break;
    case A_SHOTGUN:
        for (int k = 0; k < (el ? 7 : 5); k++) enemy_shoot(e, a + frange(-0.45f, 0.45f), sp * frange(0.8f, 1.1f), dm, c, ty);
        break;
    case A_LOB: {
        Bullet *b = bullet_add(true, d->elem == EL_POISON ? PJ_GLOB : PJ_SNOWBALL, e->pos, a, 0, dm, c);
        if (b) {
            Vector2 tp = {P.pos.x + P.vel.x * 0.5f + frange(-10, 10), P.pos.y + P.vel.y * 0.5f + frange(-10, 10)};
            b->flags = WF_ARC;
            b->start = e->pos;
            b->tgt = tp;
            b->maxLife = b->life = 1.0f;
            b->elem = d->elem;
            b->r = 4;
        }
        if (el) {
            Bullet *b2 = bullet_add(true, PJ_SNOWBALL, e->pos, a, 0, dm, c);
            if (b2) { b2->flags = WF_ARC; b2->start = e->pos; b2->tgt = (Vector2){P.pos.x + frange(-40, 40), P.pos.y + frange(-40, 40)}; b2->maxLife = b2->life = 1.1f; b2->elem = d->elem; b2->r = 4; }
        }
    } break;
    case A_SNIPE: {
        Bullet *b = bullet_add(true, PJ_BOLTP, e->pos, e->aux[2], sp, dm, rgba(255, 80, 80, 255));
        if (b) b->r = 3;
        sfx_at(S_laser_m, e->pos, 0.5f, 0.8f);
    } break;
    default: break;
    }
    if (atk != A_BURST && atk != A_SPIRAL && atk != A_SNIPE && atk != A_NONE) sfx_at(S_shot_enemy, e->pos, 0.35f, frange(0.8f, 1.0f));
}

static void enemy_burst_update(Enemy *e, float dt) {
    if (e->burstLeft <= 0) return;
    e->aux[3] -= dt;
    if (e->aux[3] > 0) return;
    const EnemyDef *d = &EDEF[e->type];
    float sp = d->bspd * (buff_has(B_SLOWBUL) ? 0.8f : 1.f);
    if (d->atk == A_SPIRAL) {
        e->aux[0] += 0.42f;
        enemy_shoot(e, e->aux[0], sp, d->bdmg, ecol(e), eb_type(e));
        enemy_shoot(e, e->aux[0] + 3.14159f, sp, d->bdmg, ecol(e), eb_type(e));
        e->aux[3] = 0.09f;
        if (e->burstLeft % 3 == 0) sfx_at(S_shot_enemy, e->pos, 0.25f, 1.2f);
    } else {
        enemy_shoot(e, angle_to(e->pos, P.pos) + frange(-0.08f, 0.08f), sp, d->bdmg, ecol(e), eb_type(e));
        e->aux[3] = 0.12f;
        sfx_at(S_shot_enemy, e->pos, 0.3f, 1.1f);
    }
    e->burstLeft--;
}

static void spawn_minion(int type, Vector2 near, int room) {
    for (int k = 0; k < 10; k++) {
        Vector2 p = {near.x + frange(-36, 36), near.y + frange(-36, 36)};
        if (!solid_at(p.x, p.y) && in_room(room, p, 18)) {
            int i = enemy_spawn(type, p, room, false);
            if (i >= 0) en[i].spawnT = 0.5f;
            return;
        }
    }
}

static int count_type(int type, int room) {
    int n = 0;
    for (int i = 0; i < MAX_EN; i++)
        if (en[i].on && en[i].type == type && en[i].room == room) n++;
    return n;
}

static void emove(Enemy *e, Vector2 v, float dt) {
    const EnemyDef *d = &EDEF[e->type];
    float sl = e->slowT > 0 ? 0.5f : 1.f;
    Vector2 delta = {(v.x * sl + e->knock.x) * dt, (v.y * sl + e->knock.y) * dt};
    bool hit = (d->flags & EF_FLY) ? move_circle_fly(&e->pos, delta, d->r) : move_circle(&e->pos, delta, d->r);
    if (hit) e->iaux[0]++;
    if (fabsf(v.x) > 2) e->face = v.x > 0 ? 1 : -1;
}

static Vector2 steer_to(Enemy *e, Vector2 tgt, float spd) {
    float a = angle_to(e->pos, tgt);
    if (e->iaux[0] > 10) { e->aux[5] = a + frange(-1.8f, 1.8f); e->iaux[0] = 0; e->stT = 0.5f; }
    if (e->stT > 0) a = e->aux[5];
    return vpolar(a, spd);
}

static void separate(Enemy *e, float dt) {
    if (EDEF[e->type].flags & (EF_STATIC | EF_BOSS)) return;
    for (int j = 0; j < MAX_EN; j++) {
        Enemy *o = &en[j];
        if (o == e || !o->on || o->spawnT > 0) continue;
        float dx = e->pos.x - o->pos.x, dy = e->pos.y - o->pos.y;
        float d2 = dx * dx + dy * dy;
        float rr = EDEF[e->type].r + EDEF[o->type].r;
        if (d2 < rr * rr && d2 > 0.01f) {
            float d = sqrtf(d2);
            float push = (rr - d) * 4 * dt;
            Vector2 dv = {dx / d * push, dy / d * push};
            if (EDEF[e->type].flags & EF_FLY) move_circle_fly(&e->pos, dv, EDEF[e->type].r);
            else move_circle(&e->pos, dv, EDEF[e->type].r);
        }
    }
}

static void contact_damage(Enemy *e) {
    const EnemyDef *d = &EDEF[e->type];
    if (d->contact <= 0 || buff_has(B_TRAPS)) return;
    if (vdist(e->pos, P.pos) < d->r + 5) damage_player(d->contact, EL_NONE);
}

static void boss_update(Enemy *e, float dt);

static void ai_update(Enemy *e, float dt) {
    const EnemyDef *d = &EDEF[e->type];
    float dist = vdist(e->pos, P.pos);
    float spd = d->speed * (e->elite ? 1.1f : 1.f);
    bool los = dist < 260 && line_clear(e->pos, P.pos);
    e->atkT -= dt * (e->elite ? 1.25f : 1.f);
    e->stT -= dt;
    enemy_burst_update(e, dt);
    switch (d->ai) {
    case AI_DUMMY: break;
    case AI_BOSS: boss_update(e, dt); break;
    case AI_MELEE:
    case AI_SHIELD: {
        if (e->state == 0) {
            float s = d->ai == AI_SHIELD ? spd * 0.8f : spd;
            emove(e, steer_to(e, P.pos, s), dt);
            if (d->ai == AI_SHIELD) e->aux[1] = angle_to(e->pos, P.pos);
            if (dist < 24 && e->atkT <= 0) { e->state = 1; e->t = 0; }
        } else if (e->state == 1) {
            e->t += dt;
            if (e->t > 0.38f) {
                if (vdist(e->pos, P.pos) < 28) damage_player(d->bdmg, d->elem);
                part_add(PA_RING, e->pos, (Vector2){0, 0}, 0.2f, 22, rgba(255, 255, 255, 200));
                sfx_at(S_swing, e->pos, 0.4f, 0.8f);
                e->state = 0;
                e->atkT = 1.f / d->rate;
            }
        }
        contact_damage(e);
    } break;
    case AI_SHOOT: {
        e->aux[1] -= dt;
        if (e->aux[1] <= 0) { e->aux[1] = frange(0.8f, 1.8f); e->aux[2] = rand() % 2 ? 1 : -1; }
        Vector2 v = {0, 0};
        float a = angle_to(e->pos, P.pos);
        if (dist > 120 || !los) v = steer_to(e, P.pos, spd);
        else if (dist < 64) v = vpolar(a + 3.14159f, spd);
        else v = vpolar(a + 1.5708f * e->aux[2], spd * 0.7f);
        if (e->state == 1) v = (Vector2){0, 0};
        emove(e, v, dt);
        if (e->state == 0 && e->atkT <= 0 && los && dist < 230) { e->state = 1; e->t = 0; }
        if (e->state == 1) {
            e->t += dt;
            if (e->t > 0.28f) { fire_pattern(e, d->atk); e->state = 0; e->atkT = 1.f / d->rate * frange(0.85f, 1.2f); }
        }
    } break;
    case AI_CHARGE: {
        if (e->state == 0) {
            emove(e, steer_to(e, P.pos, spd * 0.6f), dt);
            if (e->atkT <= 0 && los && dist < 170) { e->state = 1; e->t = 0; e->aux[2] = angle_to(e->pos, P.pos); }
            contact_damage(e);
        } else if (e->state == 1) {
            e->t += dt;
            if (fmodf(e->t, 0.1f) < dt) part_add(PA_SMOKE, (Vector2){e->pos.x, e->pos.y + 4}, (Vector2){frange(-20, 20), -10}, 0.4f, 3, rgba(200, 190, 170, 160));
            if (e->t > 0.6f) { e->state = 2; e->t = 0; e->iaux[0] = 0; sfx_at(S_dodge, e->pos, 0.4f, 0.7f); }
        } else if (e->state == 2) {
            e->t += dt;
            Vector2 p0 = e->pos;
            emove(e, vpolar(e->aux[2], 230), dt);
            contact_damage(e);
            bool stopped = vdist(p0, e->pos) < 230 * dt * 0.3f;
            if (stopped || e->t > 0.75f) {
                e->state = 3;
                e->t = 0;
                if (stopped) { shake_add(2); sfx_at(S_thud, e->pos, 0.5f, 0.8f); }
                if (d->atk == A_RING8 || d->atk == A_RING12) fire_pattern(e, d->atk);
            }
        } else {
            e->t += dt;
            if (e->t > 0.6f) { e->state = 0; e->atkT = 1.f / d->rate; }
        }
    } break;
    case AI_TURRET: {
        if (e->atkT <= 0 && dist < 260) {
            fire_pattern(e, d->atk);
            e->atkT = 1.f / d->rate * frange(0.9f, 1.15f);
        }
    } break;
    case AI_SNIPER: {
        if (e->state == 0) {
            Vector2 v = dist > 150 ? steer_to(e, P.pos, spd) : dist < 90 ? vpolar(angle_to(P.pos, e->pos), spd) : (Vector2){0, 0};
            emove(e, v, dt);
            if (e->atkT <= 0 && los) { e->state = 1; e->t = 0; }
        } else {
            e->t += dt;
            if (e->t < 0.85f) e->aux[2] = angle_to(e->pos, P.pos);
            if (e->t > 1.15f) { fire_pattern(e, A_SNIPE); e->state = 0; e->atkT = 1.f / d->rate; }
        }
    } break;
    case AI_BOMBER: {
        if (e->state == 0) {
            emove(e, steer_to(e, P.pos, spd), dt);
            if (dist < 22) { e->state = 1; e->t = 0; sfx_at(S_blip, e->pos, 0.5f, 1.4f); }
        } else {
            e->t += dt;
            if (e->t > 0.55f) {
                explode(e->pos, 30, 2, true, EL_NONE);
                e->hp = 0;
                kill_enemy(e);
                return;
            }
        }
    } break;
    case AI_SUMMON: {
        Vector2 v = dist < 90 ? vpolar(angle_to(P.pos, e->pos), spd) : dist > 150 ? steer_to(e, P.pos, spd * 0.6f) : (Vector2){0, 0};
        emove(e, v, dt);
        if (e->atkT <= 0) {
            if (count_type(E_RUNT, e->room) < 4 && rand() % 2) {
                for (int k = 0; k < 2; k++) spawn_minion(E_RUNT, e->pos, e->room);
                part_burst(e->pos, 14, 60, 0.5f, 2, rgba(200, 120, 255, 255), PA_DOT);
                sfx_at(S_spawn, e->pos, 0.5f, 0.9f);
            } else if (los) fire_pattern(e, d->atk);
            e->atkT = 1.f / d->rate;
        }
    } break;
    case AI_FLYER: {
        e->aux[1] -= dt;
        if (e->aux[1] <= 0) {
            e->aux[1] = frange(0.5f, 1.1f);
            e->tgt = (Vector2){P.pos.x + frange(-50, 50), P.pos.y + frange(-50, 50)};
        }
        Vector2 v = vpolar(angle_to(e->pos, e->tgt), spd);
        emove(e, v, dt);
        contact_damage(e);
        if (d->atk != A_NONE && e->atkT <= 0 && los) { fire_pattern(e, d->atk); e->atkT = 1.f / d->rate * frange(0.8f, 1.3f); }
    } break;
    case AI_TELE: {
        if (e->state == 0) {
            emove(e, steer_to(e, P.pos, dist > 110 ? spd : 0), dt);
            if (e->atkT <= 0) { e->state = 1; e->t = 0; }
        } else if (e->state == 1) {
            e->t += dt;
            if (e->t > 0.3f) {
                for (int k = 0; k < 20; k++) {
                    float a = frange(0, 6.28f), r = frange(60, 120);
                    Vector2 np = {P.pos.x + cosf(a) * r, P.pos.y + sinf(a) * r};
                    if (in_room(e->room, np, 18) && !solid_at(np.x, np.y)) { e->pos = np; break; }
                }
                part_burst(e->pos, 12, 50, 0.4f, 2, ecol(e), PA_DOT);
                sfx_at(S_teleport, e->pos, 0.35f, 1.2f);
                e->state = 2;
                e->t = 0;
            }
        } else {
            e->t += dt;
            if (e->t > 0.4f) { fire_pattern(e, d->atk); e->state = 0; e->atkT = 1.f / d->rate; }
        }
    } break;
    case AI_SLIME: {
        e->t += dt;
        if (e->t > 0.75f) {
            e->t = frange(-0.2f, 0.1f);
            e->vel = vpolar(angle_to(e->pos, P.pos) + frange(-0.4f, 0.4f), spd * 2.6f);
        }
        e->vel.x *= powf(0.02f, dt);
        e->vel.y *= powf(0.02f, dt);
        emove(e, e->vel, dt);
        contact_damage(e);
    } break;
    case AI_LOBBER: {
        Vector2 v = dist < 90 ? vpolar(angle_to(P.pos, e->pos), spd) : dist > 170 ? steer_to(e, P.pos, spd) : (Vector2){0, 0};
        emove(e, v, dt);
        if (e->atkT <= 0 && dist < 230) { fire_pattern(e, A_LOB); e->atkT = 1.f / d->rate; sfx_at(S_bow, e->pos, 0.35f, 0.6f); }
    } break;
    }
    separate(e, dt);
}

void enemies_update(float dt) {
    for (int i = 0; i < MAX_EN; i++) {
        Enemy *e = &en[i];
        if (!e->on) continue;
        const EnemyDef *d = &EDEF[e->type];
        e->animT += dt;
        if (e->flash > 0) e->flash -= dt;
        if (e->spawnT > 0) {
            e->spawnT -= dt;
            if (fmodf(e->spawnT, 0.12f) < dt) part_add(PA_DOT, (Vector2){e->pos.x + frange(-8, 8), e->pos.y + frange(-4, 4)}, (Vector2){0, -30}, 0.5f, 2, rgba(200, 160, 255, 255));
            if (e->spawnT <= 0) {
                part_burst(e->pos, 10, 60, 0.4f, 6, rgba(220, 210, 240, 140), PA_SMOKE);
                sfx_at(S_pop, e->pos, 0.3f, 1.3f);
            }
            continue;
        }
        if (e->room != G.curRoom && !(d->flags & EF_DUMMY) && G.state == ST_PLAY) continue;
        e->knock.x *= powf(0.001f, dt);
        e->knock.y *= powf(0.001f, dt);
        // status
        e->dotT -= dt;
        if (e->burnT > 0) {
            e->burnT -= dt;
            if (fmodf(e->burnT, 0.08f) < dt) part_add(PA_EMBER, (Vector2){e->pos.x + frange(-5, 5), e->pos.y - frange(2, 10)}, (Vector2){frange(-6, 6), -20}, 0.5f, 1, rgba(255, 150, 40, 255));
        }
        if (e->poisonT > 0) {
            e->poisonT -= dt;
            if (fmodf(e->poisonT, 0.15f) < dt) part_add(PA_DOT, (Vector2){e->pos.x + frange(-5, 5), e->pos.y - frange(2, 10)}, (Vector2){0, -14}, 0.6f, 2, rgba(140, 230, 90, 220));
        }
        if (e->dotT <= 0 && (e->burnT > 0 || e->poisonT > 0)) {
            e->dotT = 0.5f;
            float dm = 0;
            if (e->burnT > 0) dm += 2.f * (buff_has(B_FIREPROOF) ? 1.5f : 1.f);
            if (e->poisonT > 0) dm += 1.5f * (buff_has(B_ANTIDOTE) ? 1.5f : 1.f);
            damage_enemy(e, dm * (1 + G.area * 0.4f), EL_NONE, false, (Vector2){0, 0}, 0);
            if (!e->on) continue;
        }
        if (e->slowT > 0) e->slowT -= dt;
        if (e->rootT > 0) e->rootT -= dt;
        if (e->freezeT > 0 || e->stunT > 0) {
            e->freezeT -= dt;
            e->stunT -= dt;
            continue;
        }
        if (e->rootT > 0 && !(d->flags & EF_BOSS)) {
            e->atkT -= dt;
            if (d->ai == AI_SHOOT || d->ai == AI_TURRET) {
                if (e->atkT <= 0 && vdist(e->pos, P.pos) < 230) { fire_pattern(e, d->atk); e->atkT = 1.f / d->rate; }
            }
            enemy_burst_update(e, dt);
            continue;
        }
        ai_update(e, dt);
    }
}

// ---------------------------------------------------------------- bosses
static void boss_pick(Enemy *e, int n) {
    int last = e->iaux[1];
    int k = rand() % n;
    if (k == last && n > 1) k = (k + 1) % n;
    e->iaux[1] = k;
    e->state = 10 + k;
    e->t = 0;
    e->burstLeft = 0;
    e->aux[3] = 0;
}

static void bshoot(Enemy *e, float a, float sp, int ty) {
    const EnemyDef *d = &EDEF[e->type];
    enemy_shoot(e, a, sp * (buff_has(B_SLOWBUL) ? 0.8f : 1.f), d->bdmg, d->bcol, ty);
}

static void bring(Enemy *e, int n, float off, float sp, int ty) {
    for (int k = 0; k < n; k++) bshoot(e, off + k * 6.2832f / n, sp, ty);
}

static void lob_at(Enemy *e, Vector2 tp, int ty, float t, int elem) {
    Bullet *b = bullet_add(true, ty, e->pos, 0, 0, EDEF[e->type].bdmg, EDEF[e->type].bcol);
    if (!b) return;
    b->flags = WF_ARC | WF_SPLIT;
    b->start = e->pos;
    b->tgt = tp;
    b->maxLife = b->life = t;
    b->elem = elem;
    b->r = 5;
}

static Vector2 room_spot(Enemy *e, float margin) { return room_rand_pos(e->room, margin); }

static bool boss_move_to(Enemy *e, Vector2 tgt, float spd, float dt) {
    Vector2 p0 = e->pos;
    float d = vdist(e->pos, tgt);
    if (d < 4) return true;
    emove(e, vpolar(angle_to(e->pos, tgt), fminf(spd, d / dt)), dt);
    return vdist(p0, e->pos) < 0.05f;
}

static void boss_update(Enemy *e, float dt) {
    const EnemyDef *d = &EDEF[e->type];
    int kind = d->atk;
    bool p2 = e->hp < e->hpMax * 0.5f;
    float rs = p2 ? 1.35f : 1.f;
    float a = angle_to(e->pos, P.pos);
    if (p2 && e->phase == 0) {
        e->phase = 1;
        shake_add(4);
        sfx(S_alarm, 0.4f, 1.2f);
        ui_banner(d->name, "is enraged!");
        bullets_clear(true);
        if (kind == 7 || kind == 5 || kind == 6) music_play(MU_BOSS3B, 1.5f);
    }
    if (e->state == 0) {
        e->t += dt;
        if (kind != 0) emove(e, vpolar(a, d->speed * 0.5f), dt);
        if (e->t > (p2 ? 0.7f : 1.1f)) boss_pick(e, 4);
        contact_damage(e);
        return;
    }
    e->t += dt;
    int st = e->state - 10;
    switch (kind) {
    case 0: // Thornmaw
        if (st == 0) {
            e->aux[3] -= dt;
            if (e->aux[3] <= 0) {
                e->aux[3] = 0.075f / rs;
                e->aux[0] += 0.23f;
                for (int k = 0; k < (p2 ? 3 : 2); k++) bshoot(e, e->aux[0] + k * 6.2832f / (p2 ? 3 : 2), 85, PJ_ORB);
                if (fmodf(e->t, 0.3f) < dt) sfx_at(S_shot_enemy, e->pos, 0.3f, 1.2f);
            }
            if (e->t > 3.2f) e->state = 0, e->t = 0;
        } else if (st == 1) {
            if (e->t > e->aux[3] && e->burstLeft < 4) {
                bring(e, 18, e->burstLeft * 0.17f, 80 + e->burstLeft * 8, PJ_HEAVY);
                e->burstLeft++;
                e->aux[3] = e->t + 0.45f / rs;
                sfx_at(S_shot_enemy, e->pos, 0.5f, 0.8f);
            }
            if (e->burstLeft >= 4 && e->t > 2.2f) e->state = 0, e->t = 0;
        } else if (st == 2) {
            if (e->t < 0.05f) { e->aux[1] = a; e->aux[2] = 0; }
            if (e->t < 0.8f) e->aux[1] = angle_to(e->pos, P.pos);
            if (e->t > 0.9f && e->t < 1.6f) {
                e->aux[3] -= dt;
                if (e->aux[3] <= 0) {
                    e->aux[3] = 0.04f;
                    for (int k = -1; k <= 1; k++) bshoot(e, e->aux[1] + k * 0.5f, 210, PJ_ICE);
                }
            }
            if (e->t > 2.0f) e->state = 0, e->t = 0;
        } else {
            if (e->t < dt * 1.5f) {
                for (int k = 0; k < (p2 ? 3 : 2); k++) spawn_minion(E_THORNLING, room_spot(e, 40), e->room);
                sfx_at(S_spawn, e->pos, 0.6f, 0.7f);
            }
            if (e->t > 0.4f && e->t - dt <= 0.4f) for (int k = -2; k <= 2; k++) bshoot(e, a + k * 0.18f, 120, PJ_HEAVY);
            if (e->t > 1.3f) e->state = 0, e->t = 0;
        }
        break;
    case 1: // Yeti Monarch
        if (st == 0 || st == 3) {
            int reps = p2 ? 4 : 3;
            if (e->iaux[2] == 0) { e->iaux[2] = 1; e->aux[2] = a; e->aux[1] = 0; e->burstLeft = 0; }
            if (e->iaux[2] == 1) {
                e->aux[1] += dt;
                e->aux[2] = angle_to(e->pos, P.pos);
                if (fmodf(e->aux[1], 0.1f) < dt) part_add(PA_SMOKE, (Vector2){e->pos.x, e->pos.y + 6}, (Vector2){frange(-20, 20), -10}, 0.4f, 4, rgba(230, 240, 255, 180));
                if (e->aux[1] > 0.55f / rs) { e->iaux[2] = 2; e->aux[1] = 0; sfx_at(S_dodge, e->pos, 0.6f, 0.5f); }
            } else if (e->iaux[2] == 2) {
                e->aux[1] += dt;
                Vector2 p0 = e->pos;
                emove(e, vpolar(e->aux[2], 270 * rs), dt);
                contact_damage(e);
                if (vdist(p0, e->pos) < 270 * dt * 0.3f || e->aux[1] > 1.2f) {
                    shake_add(5);
                    sfx_at(S_thud, e->pos, 0.8f, 0.6f);
                    bring(e, 16, frand(), 95, PJ_ICE);
                    e->burstLeft++;
                    e->iaux[2] = e->burstLeft >= reps ? 3 : 1;
                    e->aux[1] = 0;
                }
            } else {
                e->iaux[2] = 0;
                e->state = 0;
                e->t = 0;
            }
        } else if (st == 1) {
            if (e->t < dt * 1.5f) { e->tgt = P.pos; e->aux[4] = e->pos.x; e->aux[5] = e->pos.y; }
            float T = 0.9f;
            if (e->t < T) {
                float k = e->t / T;
                e->pos.x = e->aux[4] + (e->tgt.x - e->aux[4]) * k;
                e->pos.y = e->aux[5] + (e->tgt.y - e->aux[5]) * k;
                e->iaux[3] = (int)(sinf(k * 3.14159f) * 40);
            } else if (e->iaux[3] != 0 || e->t - dt < T) {
                e->iaux[3] = 0;
                Vector2 fix = e->pos;
                move_circle(&fix, (Vector2){0, 0}, d->r);
                shake_add(6);
                sfx_at(S_exp_m, e->pos, 0.7f, 0.6f);
                bring(e, p2 ? 28 : 22, frand(), 100, PJ_ICE);
                part_burst(e->pos, 20, 120, 0.6f, 3, rgba(230, 240, 255, 255), PA_SQUARE);
                if (vdist(e->pos, P.pos) < 30) damage_player(2, EL_ICE);
            }
            if (e->t > 1.6f) e->state = 0, e->t = 0;
        } else {
            if (e->t > e->aux[3] && e->burstLeft < (p2 ? 4 : 3)) {
                lob_at(e, (Vector2){P.pos.x + frange(-30, 30), P.pos.y + frange(-30, 30)}, PJ_SNOWBALL, 1.0f, EL_ICE);
                e->burstLeft++;
                e->aux[3] = e->t + 0.4f;
                sfx_at(S_bow, e->pos, 0.5f, 0.5f);
            }
            if (e->t > 0.2f && e->t - dt <= 0.2f && count_type(9, e->room) < 3)
                for (int k = 0; k < 2; k++) spawn_minion(9, e->pos, e->room);
            if (e->t > 2.2f) e->state = 0, e->t = 0;
        }
        break;
    case 2: // Bone Tyrant
        if (st == 0) {
            e->aux[3] -= dt;
            if (e->aux[3] <= 0) {
                e->aux[3] = 0.08f / rs;
                e->aux[0] += 0.3f;
                for (int k = 0; k < 4; k++) bshoot(e, e->aux[0] * (k % 2 ? -1 : 1) + k * 1.5708f, 90, PJ_BONE);
            }
            if (e->t > 3.0f) e->state = 0, e->t = 0;
        } else if (st == 1) {
            if (e->t < dt * 1.5f) {
                for (int k = 0; k < (p2 ? 5 : 3); k++) spawn_minion(E_SKELMIN, room_spot(e, 40), e->room);
                sfx_at(S_spawn, e->pos, 0.7f, 0.6f);
                part_burst(e->pos, 30, 90, 0.7f, 2, rgba(240, 230, 210, 255), PA_DOT);
            }
            if (e->t > 1.0f) e->state = 0, e->t = 0;
        } else if (st == 2) {
            if (e->t < dt * 1.5f) part_burst(e->pos, 20, 60, 0.4f, 3, rgba(120, 80, 160, 255), PA_DOT);
            if (e->t > 0.35f && e->t - dt <= 0.35f) {
                float ang = frange(0, 6.28f);
                for (int k = 0; k < 16; k++) {
                    Vector2 np = {P.pos.x + cosf(ang) * 80, P.pos.y + sinf(ang) * 80};
                    if (in_room(e->room, np, 24) && !solid_at(np.x, np.y)) { e->pos = np; break; }
                    ang += 0.4f;
                }
                sfx_at(S_teleport, e->pos, 0.6f, 0.8f);
            }
            if (e->t > 0.6f && e->burstLeft < 3 && e->t > e->aux[3]) {
                for (int k = -3; k <= 3; k++) bshoot(e, angle_to(e->pos, P.pos) + k * 0.16f, 120, PJ_ORB);
                e->burstLeft++;
                e->aux[3] = e->t + 0.35f / rs;
                sfx_at(S_shot_enemy, e->pos, 0.5f, 0.9f);
            }
            if (e->t > 2.0f) e->state = 0, e->t = 0;
        } else {
            if (e->t < dt * 1.5f) {
                for (int k = 0; k < (p2 ? 8 : 6); k++) {
                    Bullet *b = bullet_add(true, PJ_SKULL, e->pos, k * 6.2832f / (p2 ? 8 : 6), 60, 1, rgba(160, 255, 120, 255));
                    if (b) { b->flags = WF_HOMING; b->homing = 1.6f; b->life = b->maxLife = 4.5f; b->r = 4; }
                }
                sfx_at(S_magic2, e->pos, 0.6f, 0.7f);
            }
            if (e->t > 1.5f) e->state = 0, e->t = 0;
        }
        break;
    case 3: // Dune Pharaoh
        if (st == 0) {
            if (e->t > e->aux[3] && e->burstLeft < (p2 ? 5 : 4)) {
                Room *r = &rooms[e->room];
                bool left = e->burstLeft % 2 == 0;
                float x = left ? (r->x + 0.5f) * TILE : (r->x + r->w - 0.5f) * TILE;
                int gap = irange(2, r->h - 4);
                for (int ty = 0; ty < r->h; ty++) {
                    if (ty >= gap && ty < gap + 3) continue;
                    Bullet *b = bullet_add(true, PJ_ORB, (Vector2){x, (r->y + ty + 0.5f) * TILE}, left ? 0 : 3.14159f, 75, 1, rgba(255, 210, 120, 255));
                    if (b) b->life = b->maxLife = 6;
                }
                e->burstLeft++;
                e->aux[3] = e->t + 0.9f / rs;
                sfx_at(S_magic, e->pos, 0.5f, 0.6f);
            }
            if (e->t > 4.2f) e->state = 0, e->t = 0;
        } else if (st == 1) {
            if (e->t < dt * 1.5f) {
                for (int k = 0; k < (p2 ? 16 : 12); k++) {
                    Bullet *b = bullet_add(true, PJ_ORB, e->pos, frange(0, 6.28f), frange(70, 110), 1, rgba(80, 230, 255, 255));
                    if (b) { b->flags = WF_HOMING; b->homing = 1.1f; b->life = b->maxLife = 4; b->r = 3; }
                }
                sfx_at(S_magic2, e->pos, 0.6f, 1.2f);
            }
            if (e->t > 1.4f) e->state = 0, e->t = 0;
        } else if (st == 2) {
            if (e->t > 0.3f && e->t - dt <= 0.3f) {
                e->pos = room_spot(e, 40);
                part_burst(e->pos, 20, 70, 0.5f, 2, rgba(255, 210, 120, 255), PA_DOT);
                sfx_at(S_teleport, e->pos, 0.6f, 0.8f);
            }
            if (e->t > 0.6f && e->t - dt <= 0.6f) bring(e, p2 ? 24 : 18, frand(), 90, PJ_HEAVY);
            if (e->t > 0.9f && e->t - dt <= 0.9f) bring(e, p2 ? 24 : 18, frand(), 70, PJ_ORB);
            if (e->t > 1.4f) e->state = 0, e->t = 0;
        } else {
            if (e->t < dt * 1.5f && count_type(18, e->room) < 4) {
                for (int k = 0; k < (p2 ? 3 : 2); k++) spawn_minion(18, room_spot(e, 40), e->room);
                sfx_at(S_spawn, e->pos, 0.7f, 0.6f);
            }
            if (e->t > 0.5f && e->t > e->aux[3] && e->burstLeft < 6) {
                bshoot(e, angle_to(e->pos, P.pos), 150, PJ_HEAVY);
                e->burstLeft++;
                e->aux[3] = e->t + 0.18f;
            }
            if (e->t > 1.8f) e->state = 0, e->t = 0;
        }
        break;
    case 4: // Bog Queen
        if (st == 0 || st == 3) {
            if (e->t < dt * 1.5f) { e->tgt = P.pos; e->aux[4] = e->pos.x; e->aux[5] = e->pos.y; }
            float T = 1.0f / rs;
            if (e->t < T) {
                float k = e->t / T;
                e->pos.x = e->aux[4] + (e->tgt.x - e->aux[4]) * k;
                e->pos.y = e->aux[5] + (e->tgt.y - e->aux[5]) * k;
                e->iaux[3] = (int)(sinf(k * 3.14159f) * 50);
            } else if (e->t - dt < T) {
                e->iaux[3] = 0;
                shake_add(6);
                sfx_at(S_exp_m, e->pos, 0.7f, 0.5f);
                bring(e, p2 ? 26 : 20, frand(), 95, PJ_GLOB);
                zone_add(0, e->pos, 34, 5, true);
                if (vdist(e->pos, P.pos) < 32) damage_player(2, EL_POISON);
            }
            if (e->t > T + 0.7f) e->state = 0, e->t = 0;
        } else if (st == 1) {
            if (e->t > e->aux[3] && e->burstLeft < (p2 ? 7 : 5)) {
                Bullet *b = bullet_add(true, PJ_GLOB, e->pos, 0, 0, 1, rgba(170, 240, 90, 255));
                if (b) {
                    b->flags = WF_ARC | WF_EXPLODE;
                    b->start = e->pos;
                    b->tgt = (Vector2){P.pos.x + frange(-40, 40), P.pos.y + frange(-40, 40)};
                    b->maxLife = b->life = 1.1f;
                    b->elem = EL_POISON;
                    b->r = 5;
                }
                e->burstLeft++;
                e->aux[3] = e->t + 0.25f;
                sfx_at(S_pop, e->pos, 0.5f, 0.7f);
            }
            if (e->t > 2.2f) e->state = 0, e->t = 0;
        } else {
            if (e->t < dt * 1.5f && count_type(25, e->room) < 4) {
                for (int k = 0; k < 3; k++) spawn_minion(25, e->pos, e->room);
                sfx_at(S_spawn, e->pos, 0.7f, 0.6f);
            }
            if (e->t > e->aux[3] && e->burstLeft < 3) {
                for (int k = 0; k < 7; k++) bshoot(e, angle_to(e->pos, P.pos) + frange(-0.5f, 0.5f), frange(80, 130), PJ_GLOB);
                e->burstLeft++;
                e->aux[3] = e->t + 0.5f;
            }
            if (e->t > 1.8f) e->state = 0, e->t = 0;
        }
        break;
    case 5: // Magma Colossus
        if (st == 0) {
            if (e->t > e->aux[3] && e->burstLeft < 4) {
                int n = p2 ? 30 : 24;
                int gap = rand() % n;
                for (int k = 0; k < n; k++)
                    if (abs(k - gap) > 1) bshoot(e, k * 6.2832f / n, 70 + e->burstLeft * 10, PJ_FIRE);
                e->burstLeft++;
                e->aux[3] = e->t + 0.6f / rs;
                sfx_at(S_magic, e->pos, 0.5f, 0.5f);
            }
            if (e->t > 3.0f) e->state = 0, e->t = 0;
        } else if (st == 1) {
            if (e->t > e->aux[3] && e->burstLeft < (p2 ? 14 : 10)) {
                zone_add(5, (Vector2){P.pos.x + frange(-50, 50), P.pos.y + frange(-50, 50)}, 22, 1.0f, true);
                e->burstLeft++;
                e->aux[3] = e->t + 0.18f;
            }
            if (e->t > 3.0f) e->state = 0, e->t = 0;
        } else if (st == 2) {
            boss_move_to(e, P.pos, 55 * rs, dt);
            contact_damage(e);
            if (fmodf(e->t, 0.35f) < dt) zone_add(1, e->pos, 14, 4, true);
            if (fmodf(e->t, 0.9f) < dt) { bring(e, 12, frand(), 90, PJ_FIRE); shake_add(2); sfx_at(S_thud, e->pos, 0.6f, 0.6f); }
            if (e->t > 3.0f) e->state = 0, e->t = 0;
        } else {
            if (e->t > e->aux[3] && e->burstLeft < 3) {
                Bullet *b = bullet_add(true, PJ_FIRE, e->pos, angle_to(e->pos, P.pos), 110, 2, rgba(255, 130, 40, 255));
                if (b) { b->flags = WF_SPLIT | WF_BIG; b->r = 7; b->life = b->maxLife = 1.0f; }
                e->burstLeft++;
                e->aux[3] = e->t + 0.55f / rs;
                sfx_at(S_cannon, e->pos, 0.5f, 0.7f);
            }
            if (e->t > 2.0f) e->state = 0, e->t = 0;
        }
        break;
    case 6: // Grand Warden
        if (st == 0) {
            int reps = p2 ? 4 : 3;
            if (e->iaux[2] == 0) { e->iaux[2] = 1; e->aux[1] = 0; e->burstLeft = 0; }
            if (e->iaux[2] == 1) {
                e->aux[1] += dt;
                e->aux[2] = angle_to(e->pos, P.pos);
                if (e->aux[1] > 0.4f / rs) { e->iaux[2] = 2; e->aux[1] = 0; sfx_at(S_swing2, e->pos, 0.7f, 0.6f); }
            } else if (e->iaux[2] == 2) {
                e->aux[1] += dt;
                Vector2 p0 = e->pos;
                emove(e, vpolar(e->aux[2], 300), dt);
                contact_damage(e);
                if (e->aux[1] > 0.32f || vdist(p0, e->pos) < 300 * dt * 0.3f) {
                    bring(e, 10, angle_to(e->pos, P.pos), 110, PJ_WAVE);
                    sfx_at(S_swing_heavy, e->pos, 0.7f, 0.7f);
                    e->burstLeft++;
                    e->iaux[2] = e->burstLeft >= reps ? 3 : 1;
                    e->aux[1] = 0;
                }
            } else { e->iaux[2] = 0; e->state = 0; e->t = 0; }
        } else if (st == 1) {
            if (e->t > e->aux[3] && e->burstLeft < 3) {
                for (int k = -2; k <= 2; k++) bshoot(e, angle_to(e->pos, P.pos) + k * 0.22f, 130, PJ_WAVE);
                e->burstLeft++;
                e->aux[3] = e->t + 0.5f / rs;
                sfx_at(S_swing, e->pos, 0.7f, 0.6f);
            }
            if (e->t > 1.8f) e->state = 0, e->t = 0;
        } else if (st == 2) {
            e->aux[3] -= dt;
            if (e->aux[3] <= 0) {
                e->aux[3] = 0.09f / rs;
                e->aux[0] += 0.21f;
                for (int k = 0; k < 4; k++) bshoot(e, e->aux[0] + k * 1.5708f, 100, PJ_ORB);
            }
            boss_move_to(e, P.pos, 30, dt);
            if (e->t > 2.6f) e->state = 0, e->t = 0;
        } else {
            if (e->t < dt * 1.5f) {
                if (p2 && count_type(33, e->room) < 2) for (int k = 0; k < 2; k++) spawn_minion(33, room_spot(e, 40), e->room);
                else bring(e, 20, frand(), 80, PJ_HEAVY);
                sfx_at(S_spawn, e->pos, 0.6f, 0.6f);
            }
            if (e->t > 1.0f) e->state = 0, e->t = 0;
        }
        break;
    case 7: // Overseer X
        if (st == 0) {
            // twin sweeping lasers: aux1 angle; telegraph 0.8s
            if (e->t < dt * 1.5f) { e->aux[1] = a - 1.6f; e->aux[2] = (rand() % 2) ? 1 : -1; if (e->aux[2] < 0) e->aux[1] = a + 1.6f; }
            if (e->t > 0.8f) e->aux[1] += e->aux[2] * dt * 1.15f * rs;
            e->iaux[3] = e->t > 0.8f ? 2 : 1;
            if (e->t > 0.8f && fmodf(e->t, 0.25f) < dt) sfx_at(S_beam, e->pos, 0.35f, 0.6f);
            if (e->t > 0.8f) {
                for (int k = 0; k < 2; k++) {
                    float ang = e->aux[1] + k * 3.14159f;
                    float L = ray_wall(e->pos, ang, 400);
                    Vector2 b = Vector2Add(e->pos, vpolar(ang, L));
                    Vector2 ab = Vector2Subtract(b, e->pos), ap = Vector2Subtract(P.pos, e->pos);
                    float tt = clampf(Vector2DotProduct(ap, ab) / fmaxf(1, Vector2DotProduct(ab, ab)), 0, 1);
                    Vector2 cl = Vector2Add(e->pos, Vector2Scale(ab, tt));
                    if (vdist(cl, P.pos) < 6) damage_player(2, EL_NONE);
                }
            }
            if (e->t > 3.6f) { e->iaux[3] = 0; e->state = 0; e->t = 0; }
        } else if (st == 1) {
            if (e->t > e->aux[3] && e->burstLeft < (p2 ? 10 : 8)) {
                Bullet *b = bullet_add(true, PJ_MISSILE, e->pos, frange(0, 6.28f), 90, 1, rgba(255, 90, 60, 255));
                if (b) { b->flags = WF_HOMING | WF_EXPLODE; b->homing = 2.0f; b->life = b->maxLife = 4; b->radius = 18; b->r = 3; }
                e->burstLeft++;
                e->aux[3] = e->t + 0.12f;
                sfx_at(S_rocket, e->pos, 0.4f, 1.2f);
            }
            if (e->t > 2.2f) e->state = 0, e->t = 0;
        } else if (st == 2) {
            if (e->t > e->aux[3] && e->burstLeft < 4) {
                Room *r = &rooms[e->room];
                int gap = irange(1, r->w - 5);
                for (int tx = 0; tx < r->w; tx += 1) {
                    if (tx >= gap && tx < gap + 3) continue;
                    Bullet *b = bullet_add(true, PJ_ORB, (Vector2){(r->x + tx + 0.5f) * TILE, (r->y + 0.5f) * TILE}, 1.5708f, 70, 1, rgba(255, 80, 80, 255));
                    if (b) b->life = b->maxLife = 6;
                }
                e->burstLeft++;
                e->aux[3] = e->t + 1.0f / rs;
                sfx_at(S_laser_s, e->pos, 0.5f, 0.6f);
            }
            if (e->t > 4.2f) e->state = 0, e->t = 0;
        } else {
            if (e->t < dt * 1.5f && count_type(38, e->room) < 3) {
                for (int k = 0; k < (p2 ? 3 : 2); k++) spawn_minion(38, e->pos, e->room);
                sfx_at(S_spawn, e->pos, 0.6f, 1.0f);
            }
            if (e->t > 0.4f && e->t > e->aux[3] && e->burstLeft < 3) {
                for (int k = -1; k <= 1; k++) bshoot(e, angle_to(e->pos, P.pos) + k * 0.2f, 150, PJ_BOLTP);
                e->burstLeft++;
                e->aux[3] = e->t + 0.3f;
            }
            if (e->t > 1.6f) e->state = 0, e->t = 0;
        }
        break;
    }
}

void boss_spawn(int room) {
    int type = boss_type_for(curBiome);
    Vector2 c = room_center(room);
    c.y -= 40;
    int i = enemy_spawn(type, c, room, false);
    if (i < 0) return;
    Enemy *e = &en[i];
    float mult = G.level == 4 ? 1.f : 1.f;
    e->hpMax = e->hp = EDEF[type].hp * mult;
    e->atkT = 1.5f;
    G.bossIdx = i;
    G.bossBarT = 0;
    ui_banner(EDEF[type].name, G.area == 2 ? "Final Guardian" : "Guardian of the Depths");
    sfx(S_alarm, 0.5f, 1.f);
    shake_add(3);
    music_play(G.area == 0 ? MU_BOSS1 : G.area == 1 ? MU_BOSS2 : MU_BOSS3, 1.0f);
}

// ---------------------------------------------------------------- drawing
void enemy_draw(Enemy *e) {
    const EnemyDef *d = &EDEF[e->type];
    int base = sprite_of(d);
    int frame = ((int)(e->animT * 5)) & 1;
    if (d->flags & EF_STATIC) frame = ((int)(e->animT * 2.5f)) & 1;
    if (e->freezeT > 0 || e->stunT > 0) frame = 0;
    float x = e->pos.x, y = e->pos.y + d->r * 0.4f + 2;
    bool boss = d->flags & EF_BOSS;
    float hop = 0;
    if (boss) hop = (float)e->iaux[3];
    if (d->ai == AI_SLIME && e->vel.x * e->vel.x + e->vel.y * e->vel.y > 400) frame = 1;
    if (d->flags & EF_FLY) hop = 3 + sinf(e->animT * 6) * 2;
    if (e->spawnT > 0) {
        float k = e->spawnT / 0.7f;
        DrawCircleLines((int)(x - icam.x), (int)(y - icam.y - 2), 10 * k + 2, rgba(200, 160, 255, (int)(255 * (1 - k))));
        return;
    }
    int shadow = boss ? G_SHADOW + 3 : d->r > 6 ? G_SHADOW + 1 : G_SHADOW;
    spr(shadow, x, y + 1, false, rgba(255, 255, 255, 80));
    bool flip = e->face < 0;
    if (d->ai == AI_TURRET || d->ai == AI_DUMMY) flip = P.pos.x < e->pos.x;
    if (boss) flip = P.pos.x < e->pos.x;
    float sc = e->type == E_SLIMELET ? 0.5f : 1.f;
    Color tint = WHITE;
    if (e->freezeT > 0) tint = rgba(150, 210, 255, 255);
    else if (e->poisonT > 0) tint = rgba(190, 255, 170, 255);
    if (d->ai == AI_TELE && (e->state == 1)) tint.a = (unsigned char)(255 * (1 - e->t / 0.3f));
    if (e->elite) {
        Color oc = rgba(255, 200, 60, 200);
        float yy = y - hop;
        spr_solid(base + frame, x + 1, yy, flip, oc);
        spr_solid(base + frame, x - 1, yy, flip, oc);
        spr_solid(base + frame, x, yy + 1, flip, oc);
        spr_solid(base + frame, x, yy - 1, flip, oc);
    }
    bool windup = (d->ai == AI_MELEE || d->ai == AI_SHIELD) && e->state == 1;
    bool charging = d->ai == AI_CHARGE && e->state == 1;
    float jx = charging ? frange(-1, 1) : 0;
    if (sc != 1.f) spr_scaled(base + frame, x, y - hop, flip, sc, tint);
    else spr(base + frame, x + jx, y - hop, flip, tint);
    if (e->flash > 0) spr_solid(base + frame, x + jx, y - hop, flip, rgba(255, 255, 255, 150));
    else if (windup || (d->ai == AI_SHOOT && e->state == 1) || (d->ai == AI_BOMBER && e->state == 1 && ((int)(e->t * 16)) % 2))
        spr_solid(base + frame, x + jx, y - hop, flip, rgba(255, 90, 60, 120));
    if (e->freezeT > 0) {
        const SprRect *s = &SPR[base];
        DrawRectangleLines((int)(x - s->w / 2 - icam.x), (int)(y - s->h - icam.y), s->w, s->h, rgba(200, 240, 255, 200));
    }
    if (d->ai == AI_SHIELD) {
        float sa = e->aux[1];
        Vector2 sp = {x + cosf(sa) * 7, y - 6 + sinf(sa) * 5};
        DrawCircle((int)(sp.x - icam.x), (int)(sp.y - icam.y), 4, rgba(120, 130, 150, 255));
        DrawCircle((int)(sp.x - icam.x), (int)(sp.y - icam.y), 3, rgba(200, 170, 70, 255));
    }
    if (d->ai == AI_SNIPER && e->state == 1) {
        float L = ray_wall(e->pos, e->aux[2], 400);
        Vector2 b = Vector2Add(e->pos, vpolar(e->aux[2], L));
        Color lc = e->t > 0.85f ? rgba(255, 255, 255, 220) : rgba(255, 60, 60, 160);
        DrawLineV((Vector2){e->pos.x - icam.x, e->pos.y - icam.y - 4}, (Vector2){b.x - icam.x, b.y - icam.y}, lc);
    }
    if (boss && d->atk == 7 && e->iaux[3]) {
        for (int k = 0; k < 2; k++) {
            float ang = e->aux[1] + k * 3.14159f;
            float L = ray_wall(e->pos, ang, 400);
            Vector2 a0 = {e->pos.x - icam.x, e->pos.y - icam.y - 8};
            Vector2 b = {e->pos.x + cosf(ang) * L - icam.x, e->pos.y + sinf(ang) * L - icam.y};
            if (e->iaux[3] == 1) DrawLineV(a0, b, rgba(255, 60, 60, 140));
            else {
                DrawLineEx(a0, b, 5, rgba(255, 60, 60, 230));
                DrawLineEx(a0, b, 2, rgba(255, 230, 230, 255));
                glow_add(b.x + icam.x, b.y + icam.y, 10, rgba(255, 80, 60, 200));
            }
        }
    }
    if (boss && d->atk == 0 && e->state == 12 && e->t < 0.9f) {
        for (int k = -1; k <= 1; k++) {
            float ang = e->aux[1] + k * 0.5f;
            float L = ray_wall(e->pos, ang, 420);
            Vector2 a0 = {e->pos.x - icam.x, e->pos.y - icam.y};
            Vector2 b = {e->pos.x + cosf(ang) * L - icam.x, e->pos.y + sinf(ang) * L - icam.y};
            DrawLineV(a0, b, rgba(255, 80, 200, (int)(90 + 100 * (e->t / 0.9f))));
        }
    }
    if (boss && (d->atk == 1 || d->atk == 4) && e->iaux[3] > 0) {
        spr(G_SHADOW + 3, e->tgt.x, e->tgt.y + 6, false, rgba(255, 60, 60, 120));
    }
    if (!boss && e->hp < e->hpMax && !(d->flags & EF_DUMMY)) {
        int w = 12;
        int bx = (int)(x - w / 2 - icam.x), by = (int)(y - SPR[base].h - 4 - hop - icam.y);
        DrawRectangle(bx - 1, by - 1, w + 2, 4, rgba(20, 12, 28, 200));
        DrawRectangle(bx, by, (int)(w * e->hp / e->hpMax), 2, e->elite ? rgba(255, 200, 60, 255) : rgba(230, 60, 70, 255));
    }
    (void)glow_add;
}

// ---------------------------------------------------------------- allies & zones
int ally_add(int kind, Vector2 p, float life) {
    for (int i = 0; i < MAX_ALLY; i++) {
        if (allies[i].on) continue;
        allies[i] = (Ally){true, kind, p, 0, life, 0, 0, 0};
        return i;
    }
    return -1;
}

void allies_update(float dt) {
    for (int i = 0; i < MAX_ALLY; i++) {
        Ally *a = &allies[i];
        if (!a->on) continue;
        a->t += dt;
        if (a->t > a->life) { a->on = false; part_burst(a->pos, 10, 60, 0.4f, 2, rgba(200, 200, 220, 255), PA_SQUARE); continue; }
        a->fireT -= dt;
        Enemy *t = nearest_enemy(a->pos, 200, G.curRoom);
        if (t) {
            a->ang = angle_to(a->pos, t->pos);
            if (a->fireT <= 0 && line_clear(a->pos, t->pos)) {
                float dm = 5 * (buff_has(B_PACK) ? 1.5f : 1.f) * (1 + G.area * 0.3f);
                Bullet *b = bullet_add(false, PJ_BULLET, Vector2Add(a->pos, vpolar(a->ang, 8)), a->ang + frange(-0.05f, 0.05f), 300, dm, rgba(255, 220, 90, 255));
                if (b) b->r = 2;
                a->fireT = 0.18f;
                sfx_at(S_shot_light2, a->pos, 0.25f, 1.3f);
            }
        }
    }
}

void allies_draw(void) {
    for (int i = 0; i < MAX_ALLY; i++) {
        Ally *a = &allies[i];
        if (!a->on) continue;
        spr(G_SHADOW, a->pos.x, a->pos.y + 5, false, rgba(255, 255, 255, 90));
        float x = a->pos.x - icam.x, y = a->pos.y - icam.y;
        DrawRectangle((int)x - 5, (int)y - 2, 10, 7, rgba(40, 40, 50, 255));
        DrawRectangle((int)x - 4, (int)y - 1, 8, 5, rgba(240, 180, 50, 255));
        DrawRectangle((int)x - 3, (int)y - 6, 6, 5, rgba(40, 40, 50, 255));
        DrawRectangle((int)x - 2, (int)y - 5, 4, 3, rgba(160, 170, 190, 255));
        Vector2 m = vpolar(a->ang, 8);
        DrawLineEx((Vector2){x, y - 4}, (Vector2){x + m.x, y - 4 + m.y}, 2, rgba(60, 60, 70, 255));
        if (a->life - a->t < 2 && ((int)(a->t * 8)) % 2) DrawRectangle((int)x - 1, (int)y - 9, 2, 2, rgba(255, 80, 80, 255));
    }
}

void zone_add(int kind, Vector2 p, float r, float life, bool enemyOwned) {
    for (int i = 0; i < MAX_ZONE; i++) {
        if (zones[i].on) continue;
        zones[i] = (Zone){true, kind, p, r, 0, life, 0, enemyOwned};
        return;
    }
}

// kinds: 0 poison, 1 fire, 2 vines, 3 heal, 4 ice, 5 meteor warning
void zones_update(float dt) {
    for (int i = 0; i < MAX_ZONE; i++) {
        Zone *z = &zones[i];
        if (!z->on) continue;
        z->t += dt;
        if (z->t > z->life) {
            if (z->kind == 5) {
                explode(z->pos, z->r + 6, 2, true, EL_FIRE);
                zone_add(1, z->pos, z->r * 0.7f, 2.5f, true);
            }
            z->on = false;
            continue;
        }
        z->tickT -= dt;
        bool tick = z->tickT <= 0;
        if (tick) z->tickT = z->kind == 3 ? 1.2f : 0.4f;
        if (z->kind == 5) continue;
        if (z->kind == 3) {
            if (tick && vdist(P.pos, z->pos) < z->r && P.hp < P.hpMax && z->t > 0.5f) {
                P.hp++;
                P.armor = P.armorMax;
                dnum_text(P.pos, "+1", rgba(120, 255, 120, 255));
                sfx(S_heal, 0.4f, 1.3f);
            }
            continue;
        }
        if (z->enemy) {
            if (tick && vdist(P.pos, z->pos) < z->r) {
                if (z->kind == 0) { if (!buff_has(B_ANTIDOTE)) P.poisonT = fmaxf(P.poisonT, 2.0f); }
                else if (z->kind == 1) { if (!buff_has(B_FIREPROOF)) damage_player(1, EL_FIRE); }
                else if (z->kind == 4) P.slowT = 1.f;
            }
        } else if (tick) {
            for (int k = 0; k < MAX_EN; k++) {
                Enemy *e = &en[k];
                if (!e->on || e->spawnT > 0 || vdist(e->pos, z->pos) > z->r + EDEF[e->type].r) continue;
                float dm = (z->kind == 2 ? 4 : 5) * (1 + G.area * 0.45f);
                if (z->kind == 0) { e->poisonT = fmaxf(e->poisonT, 2.5f); }
                if (z->kind == 2 && !(EDEF[e->type].flags & EF_BOSS)) e->rootT = fmaxf(e->rootT, 0.6f);
                if (z->kind == 1) e->burnT = fmaxf(e->burnT, 2.f);
                damage_enemy(e, dm, EL_NONE, false, (Vector2){0, 0}, 0);
            }
        }
    }
}

void zones_draw(void) {
    for (int i = 0; i < MAX_ZONE; i++) {
        Zone *z = &zones[i];
        if (!z->on) continue;
        float k = fminf(1, z->t * 4) * fminf(1, (z->life - z->t) * 2);
        float x = z->pos.x - icam.x, y = z->pos.y - icam.y;
        Color c;
        switch (z->kind) {
        case 0: c = rgba(120, 220, 60, 255); break;
        case 1: c = rgba(255, 110, 30, 255); break;
        case 2: c = rgba(90, 170, 60, 255); break;
        case 3: c = rgba(120, 255, 160, 255); break;
        case 4: c = rgba(150, 220, 255, 255); break;
        default: c = rgba(255, 60, 60, 255); break;
        }
        if (z->kind == 5) {
            float p = z->t / z->life;
            DrawCircleLines((int)x, (int)y, z->r, cfade(c, 0.9f));
            DrawCircle((int)x, (int)y, z->r * p, cfade(c, 0.35f));
            continue;
        }
        DrawEllipse((int)x, (int)y, z->r, z->r * 0.8f, cfade(c, 0.28f * k));
        DrawEllipseLines((int)x, (int)y, z->r, z->r * 0.8f, cfade(c, 0.6f * k));
        if (fmodf(z->t, 0.1f) < 0.017f) {
            float a = frange(0, 6.28f), r = frange(0, z->r);
            part_add(z->kind == 1 ? PA_EMBER : PA_DOT, (Vector2){z->pos.x + cosf(a) * r, z->pos.y + sinf(a) * r * 0.8f}, (Vector2){0, -16}, 0.6f, 2, c);
        }
        if (z->kind == 1) light_add(z->pos.x, z->pos.y, z->r * 2.5f, rgba(255, 140, 60, 255));
        if (z->kind == 2) {
            for (int v = 0; v < 6; v++) {
                float a = v * 1.047f + z->t * 0.5f;
                float r = z->r * 0.7f;
                DrawLineEx((Vector2){x + cosf(a) * r * 0.3f, y + sinf(a) * r * 0.24f}, (Vector2){x + cosf(a) * r, y + sinf(a) * r * 0.8f}, 2, cfade(rgba(60, 140, 40, 255), k));
            }
        }
    }
}
