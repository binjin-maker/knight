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
    {"Gun Turret", ES_TURRET, 32, 0, AI_TURRET, A_BURST, 0.55f, 120, 1, 0, 6, EF_STATIC | EF_NOKNOCK, S_die_bot, CR(255, 80, 80), 0, 3},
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
    {"Training Dummy", ES_DUMMY, 99999, 0, AI_DUMMY, A_NONE, 0, 0, 0, 0, 6, EF_DUMMY | EF_STATIC | EF_NOKNOCK, S_hit, CR(255, 255, 255), 0, 0},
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

// ---------------------------------------------------------------- enemy weapons
enum { AR_NOHAND = 1, AR_UPRIGHT = 2, AR_MOUNT = 4 };
typedef struct { int type; const char *weapon; Color hand; signed char hx, hy; unsigned char flags; } ArmDef;
static const ArmDef ARMS[] = {
    {0, "Bone Club", CR(111, 191, 74), 4, -5, 0},
    {1, "Snub Nose", CR(208, 88, 58), 4, -5, 0},
    {2, "Hex Rod", CR(111, 191, 74), 4, -5, 0},
    {6, "Frost Shotgun", CR(122, 200, 232), 4, -5, 0},
    {7, "Frost Hammer", CR(240, 244, 255), 6, -6, 0},
    {8, "Snowball Launcher", CR(120, 80, 46), 5, -6, 0},
    {12, "Recurve Bow", CR(232, 224, 208), 4, -6, 0},
    {13, "Rusty Sword", CR(168, 160, 184), 4, -5, 0},
    {14, "Lantern of Souls", CR(220, 230, 255), 7, -6, AR_NOHAND | AR_UPRIGHT},
    {17, "Necro Staff", CR(106, 42, 138), 4, -5, 0},
    {18, "Scimitar", CR(232, 220, 184), 4, -6, 0},
    {26, "Ember Wand", CR(224, 64, 42), 4, -5, 0},
    {27, "Molten Hammer", CR(90, 74, 74), 6, -6, 0},
    {31, "Tome of Fire", CR(168, 58, 42), 6, -5, AR_UPRIGHT},
    {32, "Longsword", CR(154, 160, 176), 4, -5, 0},
    {33, "Halberd", CR(138, 138, 152), 4, -5, 0},
    {34, "Arcane Staff", CR(74, 74, 90), 4, -5, 0},
    {35, "Warhammer", CR(154, 154, 138), 6, -6, 0},
    {36, "Pulse Rifle", CR(200, 204, 216), 4, -6, 0},
    {37, "Railgun", CR(216, 168, 168), 4, -6, 0},
    {38, "Laser Pistol", CR(0, 0, 0), 0, -3, AR_NOHAND | AR_MOUNT},
    {39, "Minigun", CR(0, 0, 0), 0, -10, AR_NOHAND | AR_MOUNT},
    {41, "Frost Hammer", CR(238, 242, 255), 11, -13, 0},
    {42, "Reaper's Scythe", CR(232, 224, 208), 9, -13, 0},
    {43, "Sun Scepter", CR(200, 160, 112), 10, -12, 0},
    {45, "Molten Hammer", CR(74, 58, 58), 11, -12, 0},
    {46, "Claymore", CR(176, 182, 196), 9, -11, 0},
    {47, "Plasma Gatling", CR(192, 200, 212), 10, -9, 0},
    {49, "Dagger", CR(111, 191, 74), 4, -5, 0},
    {51, "Rusty Sword", CR(232, 224, 208), 4, -5, 0},
};
#define NARMS ((int)(sizeof ARMS / sizeof ARMS[0]))
typedef struct { int type; signed char mx, my; } MouthDef;
static const MouthDef MOUTHS[] = {{4, 0, -10}, {10, 0, -10}, {30, 0, -10}, {16, 0, -9}, {19, -3, -13}, {20, -3, -13}, {22, 6, -8}, {23, 6, -8},
                                  {24, 5, -7}, {15, 0, -7}, {29, 0, -7}, {40, 0, -20}, {44, 9, -16}};
static signed char armIdx[64], mouthOn[64], mouthX[64], mouthY[64];
static short armWid[64];

void actors_init(void) {
    memset(armIdx, -1, sizeof armIdx);
    for (int i = 0; i < NARMS; i++) {
        armIdx[ARMS[i].type] = (signed char)i;
        armWid[ARMS[i].type] = (short)weapon_by_name(ARMS[i].weapon);
        if (strcmp(WDEF[armWid[ARMS[i].type]].name, ARMS[i].weapon)) printf("missing enemy weapon %s\n", ARMS[i].weapon);
    }
    for (int i = 0; i < (int)(sizeof MOUTHS / sizeof MOUTHS[0]); i++) {
        mouthOn[MOUTHS[i].type] = 1;
        mouthX[MOUTHS[i].type] = MOUTHS[i].mx;
        mouthY[MOUTHS[i].type] = MOUTHS[i].my;
    }
}

int enemy_weapon_id(int type) {
    if (type < 0 || type >= 64 || armIdx[type] < 0) return -1;
    if (ARMS[armIdx[type]].flags & AR_MOUNT) return -1;
    return armWid[type];
}

static float enemy_hop(Enemy *e) {
    const EnemyDef *d = &EDEF[e->type];
    if (d->flags & EF_BOSS) return (float)e->iaux[3];
    if (d->flags & EF_FLY) return 3 + sinf(e->animT * 6) * 2;
    return 0;
}

static int arm_face(Enemy *e) { return cosf(e->aim) >= 0 ? 1 : -1; }

static Vector2 enemy_hand(Enemy *e) {
    const EnemyDef *d = &EDEF[e->type];
    float fy = e->pos.y + d->r * 0.4f + 2 - enemy_hop(e);
    int ai = armIdx[e->type];
    if (ai < 0) return e->pos;
    return (Vector2){e->pos.x + ARMS[ai].hx * arm_face(e), fy + ARMS[ai].hy};
}

static Vector2 enemy_muzzle(Enemy *e) {
    int ai = armIdx[e->type];
    if (ai < 0) return e->pos;
    int wid = armWid[e->type];
    Vector2 h = enemy_hand(e);
    if (ARMS[ai].flags & AR_UPRIGHT) return (Vector2){h.x + arm_face(e) * 3, h.y - 5};
    if (WDEF[wid].flags & WF_MELEE) return h;
    return weapon_muzzle(wid, h, e->aim, arm_face(e));
}

Vector2 enemy_shot_origin(Enemy *e, float ang) {
    const EnemyDef *d = &EDEF[e->type];
    int ai = armIdx[e->type];
    Vector2 o = e->pos;
    if (ai >= 0) {
        const WeaponDef *w = &WDEF[armWid[e->type]];
        bool magic = w->cls == WC_STAFF || w->cls == WC_SPECIAL_GUN || (ARMS[ai].flags & AR_UPRIGHT);
        float diff = fabsf(remainderf(ang - e->aim, 6.2832f));
        if ((d->flags & EF_BOSS) && diff > 0.6f) return e->pos;
        if (!magic && diff > 1.2f) return e->pos;
        o = enemy_muzzle(e);
    } else if (mouthOn[e->type]) {
        float fy = e->pos.y + d->r * 0.4f + 2 - enemy_hop(e);
        int f = (d->flags & (EF_BOSS | EF_STATIC)) ? (e->seen.x < e->pos.x ? -1 : 1) : (int)e->face;
        o = (Vector2){e->pos.x + mouthX[e->type] * f, fy + mouthY[e->type]};
    }
    if (solid_at(o.x, o.y) || !line_clear(e->pos, o)) return e->pos;
    return o;
}

void enemy_fire_fx(Enemy *e) {
    int ai = armIdx[e->type];
    if (ai < 0) return;
    const WeaponDef *w = &WDEF[armWid[e->type]];
    if (w->flags & WF_MELEE) return;
    Vector2 m = enemy_muzzle(e);
    e->recoil = 2.5f;
    Color bc = EDEF[e->type].bcol;
    bool energy = w->proj == PJ_ORB || w->proj == PJ_BOLTP || w->proj == PJ_SPARK || w->cls == WC_STAFF || w->cls == WC_SPECIAL_GUN ||
                  w->cls == WC_LASER || w->cls == WC_BLASTER || (ARMS[ai].flags & AR_UPRIGHT);
    if (w->cls == WC_BOW || w->cls == WC_CROSSBOW) { part_add(PA_DOT, m, vpolar(e->aim, 30), 0.15f, 1, WHITE); return; }
    if (energy) { muzzle_flash(m, e->aim, w->cls == WC_SNIPER ? 1 : 0, bc); return; }
    int size = (w->cls == WC_SHOTGUN || w->cls == WC_LAUNCHER || w->cls == WC_SNIPER) ? 2 : (w->cls == WC_RIFLE || w->cls == WC_MG) ? 1 : 0;
    muzzle_flash(m, e->aim, size, BLANK);
    if (w->cls != WC_LAUNCHER) {
        Vector2 h = enemy_hand(e);
        part_add(PA_SQUARE, h, (Vector2){-cosf(e->aim) * frange(20, 50), -frange(40, 70)}, 0.6f, 1, rgba(230, 190, 80, 255));
    }
}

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
        e->aim = angle_to(p, P.pos);
        e->seen = P.pos;
        e->seenT = 0;
        e->sees = false;
        e->tally = -1;
        e->tallyT = 0;
        e->mv = (Vector2){0, 0};
        if (!(d->flags & (EF_STATIC | EF_DUMMY)) && !box_free(p.x, p.y, d->r, (d->flags & EF_FLY) != 0)) e->pos = find_free_spot(p, d->r, (d->flags & EF_FLY) != 0, room);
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

static Vector2 TP;
static int TA = -1;

static Color ecol(Enemy *e) { return EDEF[e->type].bcol; }

static int eb_type(Enemy *e) {
    switch (EDEF[e->type].elem) {
    case EL_ICE: return PJ_ICE;
    case EL_FIRE: return PJ_FIRE;
    case EL_POISON: return PJ_GLOB;
    default: return PJ_ORB;
    }
}

static Vector2 aimTgt;
static bool aimSees;

static void fire_pattern(Enemy *e, int atk) {
    const EnemyDef *d = &EDEF[e->type];
    float a = angle_to(e->pos, aimTgt);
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
        Bullet *b = bullet_add(true, d->elem == EL_POISON ? PJ_GLOB : PJ_SNOWBALL, enemy_shot_origin(e, a), a, 0, dm, c);
        if (b) {
            Vector2 base = aimSees ? (TA >= 0 ? TP : (Vector2){P.pos.x + P.vel.x * 0.5f, P.pos.y + P.vel.y * 0.5f}) : aimTgt;
            Vector2 tp = {base.x + frange(-10, 10), base.y + frange(-10, 10)};
            b->flags = WF_ARC;
            b->start = b->pos;
            b->tgt = tp;
            b->maxLife = b->life = 1.0f;
            b->elem = d->elem;
            b->r = 4;
        }
        if (el) {
            Bullet *b2 = bullet_add(true, PJ_SNOWBALL, enemy_shot_origin(e, a), a, 0, dm, c);
            if (b2) { b2->flags = WF_ARC; b2->start = b2->pos; b2->tgt = (Vector2){aimTgt.x + frange(-40, 40), aimTgt.y + frange(-40, 40)}; b2->maxLife = b2->life = 1.1f; b2->elem = d->elem; b2->r = 4; }
        }
    } break;
    case A_SNIPE: {
        Bullet *b = bullet_add(true, PJ_BOLTP, enemy_shot_origin(e, e->aux[2]), e->aux[2], sp, dm, rgba(255, 80, 80, 255));
        if (b) b->r = 3;
        sfx_at(S_laser_m, e->pos, 0.5f, 0.8f);
    } break;
    default: break;
    }
    if (atk != A_BURST && atk != A_SPIRAL && atk != A_SNIPE && atk != A_NONE) sfx_at(S_shot_enemy, e->pos, 0.35f, frange(0.8f, 1.0f));
    if (atk != A_BURST && atk != A_SPIRAL && atk != A_NONE) enemy_fire_fx(e);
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
        enemy_shoot(e, e->aim + frange(-0.08f, 0.08f), sp, d->bdmg, ecol(e), eb_type(e));
        enemy_fire_fx(e);
        e->aux[3] = 0.12f;
        sfx_at(S_shot_enemy, e->pos, 0.3f, 1.1f);
    }
    e->burstLeft--;
}

static void spawn_minion(int type, Vector2 near, int room) {
    const EnemyDef *d = &EDEF[type];
    bool fly = (d->flags & EF_FLY) != 0;
    Vector2 p = near;
    bool ok = false;
    for (int k = 0; k < 24 && !ok; k++) {
        p = (Vector2){near.x + frange(-40, 40), near.y + frange(-40, 40)};
        ok = in_room(room, p, d->r + 6) && box_free(p.x, p.y, d->r + 1.5f, fly) && line_clear(near, p);
    }
    if (!ok) p = find_free_spot(near, d->r + 1.5f, fly, room);
    int i = enemy_spawn(type, p, room, false);
    if (i >= 0) en[i].spawnT = 0.5f;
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
    e->mv = v;
    if (fabsf(v.x) > 2) e->face = v.x > 0 ? 1 : -1;
}

static Vector2 steer_to(Enemy *e, Vector2 tgt, float spd) {
    const EnemyDef *d = &EDEF[e->type];
    float a = angle_to(e->pos, tgt);
    if (e->iaux[0] > 10) { e->aux[5] = a + frange(-1.8f, 1.8f); e->iaux[0] = 0; e->stT = 0.5f; }
    if (e->stT > 0) return vpolar(e->aux[5], spd);
    if (!(d->flags & EF_FLY) && vdist(tgt, TP) < 1.f && !walk_clear(e->pos, tgt, d->r)) {
        Vector2 fd;
        if (flow_dir(e->pos, &fd)) return (Vector2){fd.x * spd, fd.y * spd};
    }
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

static bool body_hit_at(Enemy *e, Vector2 at, Vector2 p, float pad) {
    const EnemyDef *d = &EDEF[e->type];
    if (d->flags & EF_BOSS) {
        float dx = fabsf(p.x - at.x), dy = p.y - at.y;
        return dx < 18 + pad && dy > -28 - pad && dy < 12 + pad;
    }
    return vdist(at, p) < d->r + 5 + pad;
}

static void body_damage(Enemy *e, Vector2 from, int dmg) {
    for (int k = 1; k <= 4; k++) {
        Vector2 at = {from.x + (e->pos.x - from.x) * k / 4.f, from.y + (e->pos.y - from.y) * k / 4.f};
        if (!buff_has(B_TRAPS) && !P.dead && body_hit_at(e, at, P.pos, 0)) damage_player(dmg, EL_NONE);
        for (int i = 0; i < MAX_ALLY; i++)
            if (allies[i].on && body_hit_at(e, at, allies[i].pos, 1)) ally_hurt(i, dmg);
    }
}

static void contact_damage(Enemy *e) {
    const EnemyDef *d = &EDEF[e->type];
    if (d->contact <= 0) return;
    body_damage(e, e->pos, d->contact);
}

static void melee_hit(Enemy *e, float range, float ang, float arc, int dmg, int elem) {
    if (!P.dead && vdist(e->pos, P.pos) < range && fabsf(remainderf(angle_to(e->pos, P.pos) - ang, 6.2832f)) < arc) damage_player(dmg, elem);
    for (int i = 0; i < MAX_ALLY; i++) {
        Ally *a = &allies[i];
        if (a->on && vdist(e->pos, a->pos) < range && fabsf(remainderf(angle_to(e->pos, a->pos) - ang, 6.2832f)) < arc) ally_hurt(i, dmg);
    }
}

static void area_hit(Vector2 c, float r, int dmg, int elem) {
    if (vdist(c, P.pos) < r) damage_player(dmg, elem);
    allies_hurt_area(c, r + 4, dmg);
}

static void pick_target(Enemy *e, float dt) {
    e->tallyT -= dt;
    if (e->tally >= MAX_ALLY || (e->tally >= 0 && !allies[e->tally].on)) { e->tally = -1; e->tallyT = 0; }
    if (e->tallyT <= 0) {
        e->tallyT = frange(0.5f, 0.9f);
        float dp = vdist(e->pos, P.pos);
        bool sp = !P.dead && dp < 260 && sight_clear(e->pos, P.pos);
        float best = sp ? dp : 1e9f;
        int bi = -1;
        for (int i = 0; i < MAX_ALLY; i++) {
            Ally *a = &allies[i];
            if (!a->on) continue;
            float da = vdist(e->pos, a->pos) * 1.15f;
            if (da >= best || da > 300 || !sight_clear(e->pos, a->pos)) continue;
            best = da;
            bi = i;
        }
        if (bi >= 0 || sp) e->tally = bi;
    }
    TA = e->tally;
    TP = TA >= 0 ? allies[TA].pos : P.pos;
}

static void boss_update(Enemy *e, float dt);

Vector2 enemy_hand_pub(Enemy *e) { return enemy_hand(e); }

static bool perceive(Enemy *e, float dt) {
    const EnemyDef *d = &EDEF[e->type];
    pick_target(e, dt);
    bool los = vdist(e->pos, TP) < 260 && sight_clear(e->pos, TP);
    e->sees = los;
    if (los) { e->seen = TP; e->seenT = 0; } else e->seenT += dt;
    aimSees = los;
    aimTgt = los ? TP : e->seen;
    if (armIdx[e->type] >= 0 || mouthOn[e->type]) {
        if (d->ai == AI_SNIPER && e->state == 1) e->aim = e->aux[2];
        else if (d->ai == AI_CHARGE && (e->state == 1 || e->state == 2)) e->aim = e->aux[2];
        else if (!((d->ai == AI_MELEE || d->ai == AI_SHIELD) && e->state == 1)) {
            float want = e->aim;
            if (los || e->seenT < 1.2f) want = angle_to(enemy_hand(e), aimTgt);
            else if (fabsf(e->mv.x) + fabsf(e->mv.y) > 4) want = atan2f(e->mv.y, e->mv.x);
            e->aim += remainderf(want - e->aim, 6.2832f) * clampf(dt * (los ? 12 : 5), 0, 1);
        }
    }
    return los;
}

static void ai_update(Enemy *e, float dt) {
    const EnemyDef *d = &EDEF[e->type];
    float spd = d->speed * (e->elite ? 1.1f : 1.f);
    bool los = perceive(e, dt);
    float dist = vdist(e->pos, TP);
    e->atkT -= dt * (e->elite ? 1.25f : 1.f);
    e->stT -= dt;
    if (e->recoil > 0) e->recoil = fmaxf(0, e->recoil - dt * 20);
    if (e->swingT > 0) e->swingT -= dt;
    enemy_burst_update(e, dt);
    switch (d->ai) {
    case AI_DUMMY:
        if (e->aux[4] > 0) e->aux[4] -= dt;
        e->aux[3] += dt;
        if (e->aux[3] >= 1.0f) { e->aux[1] = e->aux[1] * 0.4f + e->aux[2] * 0.6f; e->aux[2] = 0; e->aux[3] = 0; }
        break;
    case AI_BOSS: boss_update(e, G.mode == MODE_DOOM ? dt * G.doomPace : dt); break;
    case AI_MELEE:
    case AI_SHIELD: {
        if (e->state == 0) {
            float s = d->ai == AI_SHIELD ? spd * 0.8f : spd;
            emove(e, steer_to(e, TP, s), dt);
            if (d->ai == AI_SHIELD) {
                if (los) e->aux[1] = angle_to(e->pos, TP);
                else if (fabsf(e->mv.x) + fabsf(e->mv.y) > 4) e->aux[1] = atan2f(e->mv.y, e->mv.x);
            }
            if (dist < 26 && e->atkT <= 0) { e->state = 1; e->t = 0; e->lockAng = angle_to(e->pos, TP); e->aim = e->lockAng; }
        } else if (e->state == 1) {
            e->t += dt;
            if (e->t > 0.38f) {
                melee_hit(e, 31, e->lockAng, 1.35f, d->bdmg, d->elem);
                e->swingT = 0.2f;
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
        float a = angle_to(e->pos, TP);
        if (dist > 120 || !los) v = steer_to(e, TP, spd);
        else if (dist < 64) v = vpolar(a + 3.14159f, spd);
        else v = vpolar(a + 1.5708f * e->aux[2], spd * 0.7f);
        if (e->state == 1) v = (Vector2){0, 0};
        emove(e, v, dt);
        if (e->state == 0 && e->atkT <= 0 && los && dist < 230) { e->state = 1; e->t = 0; }
        if (e->state == 1) {
            e->t += dt;
            if (e->t > 0.28f) {
                e->state = 0;
                if (los) { fire_pattern(e, d->atk); e->atkT = 1.f / d->rate * frange(0.85f, 1.2f); }
                else e->atkT = 0.35f;
            }
        }
    } break;
    case AI_CHARGE: {
        if (e->state == 0) {
            emove(e, steer_to(e, TP, spd * 0.6f), dt);
            if (e->atkT <= 0 && los && dist < 170) { e->state = 1; e->t = 0; e->aux[2] = angle_to(e->pos, TP); }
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
                e->swingT = 0.22f;
                if (stopped) { shake_add(2); sfx_at(S_thud, e->pos, 0.5f, 0.8f); }
                if (d->atk == A_RING8 || d->atk == A_RING12) fire_pattern(e, d->atk);
            }
        } else {
            e->t += dt;
            if (e->t > 0.6f) { e->state = 0; e->atkT = 1.f / d->rate; }
        }
    } break;
    case AI_TURRET: {
        if (e->atkT <= 0 && los) {
            fire_pattern(e, d->atk);
            e->atkT = 1.f / d->rate * frange(0.9f, 1.15f);
        }
    } break;
    case AI_SNIPER: {
        if (e->state == 0) {
            Vector2 v = (dist > 150 || e->seenT > 0.6f) ? steer_to(e, TP, spd) : dist < 90 ? vpolar(angle_to(TP, e->pos), spd) : (Vector2){0, 0};
            emove(e, v, dt);
            if (e->atkT <= 0 && los) { e->state = 1; e->t = 0; }
        } else {
            e->t += dt;
            if (e->t < 0.85f) {
                if (los) e->aux[2] = angle_to(e->pos, TP);
                else if (e->seenT > 0.6f) { e->state = 0; e->atkT = 0.5f; break; }
            }
            if (e->t > 1.15f) { fire_pattern(e, A_SNIPE); e->state = 0; e->atkT = 1.f / d->rate; }
        }
    } break;
    case AI_BOMBER: {
        if (e->state == 0) {
            emove(e, steer_to(e, TP, spd), dt);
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
        Vector2 v = dist < 90 ? vpolar(angle_to(TP, e->pos), spd) : (dist > 150 || e->seenT > 0.6f) ? steer_to(e, TP, spd * 0.6f) : (Vector2){0, 0};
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
            e->tgt = (Vector2){TP.x + frange(-50, 50), TP.y + frange(-50, 50)};
        }
        Vector2 v = vpolar(angle_to(e->pos, e->tgt), spd);
        emove(e, v, dt);
        contact_damage(e);
        if (d->atk != A_NONE && e->atkT <= 0 && los) { fire_pattern(e, d->atk); e->atkT = 1.f / d->rate * frange(0.8f, 1.3f); }
    } break;
    case AI_TELE: {
        if (e->state == 0) {
            emove(e, steer_to(e, TP, dist > 110 ? spd : 0), dt);
            if (e->atkT <= 0) { e->state = 1; e->t = 0; }
        } else if (e->state == 1) {
            e->t += dt;
            if (e->t > 0.3f) {
                for (int k = 0; k < 20; k++) {
                    float a = frange(0, 6.28f), r = frange(60, 120);
                    Vector2 np = {TP.x + cosf(a) * r, TP.y + sinf(a) * r};
                    if (in_room(e->room, np, 18) && !solid_at(np.x, np.y) && box_free(np.x, np.y, d->r, (d->flags & EF_FLY) != 0) && sight_clear(np, TP)) { e->pos = np; break; }
                }
                part_burst(e->pos, 12, 50, 0.4f, 2, ecol(e), PA_DOT);
                sfx_at(S_teleport, e->pos, 0.35f, 1.2f);
                e->state = 2;
                e->t = 0;
            }
        } else {
            e->t += dt;
            if (e->t > 0.4f) {
                bool see = sight_clear(e->pos, TP);
                if (see) { aimTgt = TP; aimSees = true; fire_pattern(e, d->atk); }
                e->state = 0;
                e->atkT = see ? 1.f / d->rate : 0.4f;
            }
        }
    } break;
    case AI_SLIME: {
        e->t += dt;
        if (e->t > 0.75f) {
            e->t = frange(-0.2f, 0.1f);
            e->vel = vpolar(angle_to(e->pos, TP) + frange(-0.4f, 0.4f), spd * 2.6f);
        }
        e->vel.x *= powf(0.02f, dt);
        e->vel.y *= powf(0.02f, dt);
        emove(e, e->vel, dt);
        contact_damage(e);
    } break;
    case AI_LOBBER: {
        Vector2 v = dist < 90 ? vpolar(angle_to(TP, e->pos), spd) : (dist > 170 || e->seenT > 2.f) ? steer_to(e, TP, spd) : (Vector2){0, 0};
        emove(e, v, dt);
        if (e->atkT <= 0 && dist < 230 && (los || e->seenT < 2.f)) { fire_pattern(e, A_LOB); e->atkT = 1.f / d->rate; sfx_at(S_bow, e->pos, 0.35f, 0.6f); }
    } break;
    }
    separate(e, dt);
}

void enemies_update(float dt) {
    if (G.state == ST_PLAY) flow_update(dt);
    aimTgt = P.pos;
    aimSees = true;
    TA = -1;
    TP = P.pos;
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
        if (!(d->flags & EF_STATIC) && !box_free(e->pos.x, e->pos.y, d->r - 0.5f, (d->flags & EF_FLY) != 0))
            e->pos = find_free_spot(e->pos, d->r, (d->flags & EF_FLY) != 0, e->room);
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
            bool see = perceive(e, dt);
            if (d->ai == AI_SHOOT || d->ai == AI_TURRET) {
                if (e->atkT <= 0 && see && vdist(e->pos, TP) < 230) { fire_pattern(e, d->atk); e->atkT = 1.f / d->rate; }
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
    if (fabsf(remainderf(a - e->aim, 6.2832f)) < 0.3f) enemy_fire_fx(e);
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
    float a = angle_to(e->pos, aimTgt);
    if (p2 && e->phase == 0) {
        e->phase = 1;
        shake_add(4);
        sfx(S_alarm, 0.4f, 1.2f);
        ui_banner(d->name, "is enraged!");
        bullets_clear(true);
        energy_refill_drop(e->pos, true);
        part_burst(e->pos, 36, 200, 0.7f, 2, rgba(110, 190, 255, 255), PA_SPARK);
        part_add(PA_RING, e->pos, (Vector2){0, 0}, 0.5f, 80, rgba(140, 210, 255, 255));
        sfx(S_energy, 0.7f, 0.7f);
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
            if (e->t < 0.8f) e->aux[1] = angle_to(e->pos, aimTgt);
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
                e->aux[2] = angle_to(e->pos, aimTgt);
                if (fmodf(e->aux[1], 0.1f) < dt) part_add(PA_SMOKE, (Vector2){e->pos.x, e->pos.y + 6}, (Vector2){frange(-20, 20), -10}, 0.4f, 4, rgba(230, 240, 255, 180));
                if (e->aux[1] > 0.55f / rs) { e->iaux[2] = 2; e->aux[1] = 0; sfx_at(S_dodge, e->pos, 0.6f, 0.5f); }
            } else if (e->iaux[2] == 2) {
                e->aux[1] += dt;
                Vector2 p0 = e->pos;
                emove(e, vpolar(e->aux[2], 270 * rs), dt);
                body_damage(e, p0, d->contact > 2 ? d->contact : 2);
                if (vdist(p0, e->pos) < 270 * dt * 0.3f || e->aux[1] > 1.2f) {
                    shake_add(5);
                    e->swingT = 0.25f;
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
            if (e->t < dt * 1.5f) { e->tgt = aimTgt; e->aux[4] = e->pos.x; e->aux[5] = e->pos.y; }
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
                e->swingT = 0.25f;
                sfx_at(S_exp_m, e->pos, 0.7f, 0.6f);
                bring(e, p2 ? 28 : 22, frand(), 100, PJ_ICE);
                part_burst(e->pos, 20, 120, 0.6f, 3, rgba(230, 240, 255, 255), PA_SQUARE);
                area_hit(e->pos, 30, 2, EL_ICE);
            }
            if (e->t > 1.6f) e->state = 0, e->t = 0;
        } else {
            if (e->t > e->aux[3] && e->burstLeft < (p2 ? 4 : 3)) {
                lob_at(e, (Vector2){aimTgt.x + frange(-30, 30), aimTgt.y + frange(-30, 30)}, PJ_SNOWBALL, 1.0f, EL_ICE);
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
                    Vector2 np = {aimTgt.x + cosf(ang) * 80, aimTgt.y + sinf(ang) * 80};
                    if (in_room(e->room, np, 24) && !solid_at(np.x, np.y)) { e->pos = np; break; }
                    ang += 0.4f;
                }
                sfx_at(S_teleport, e->pos, 0.6f, 0.8f);
            }
            if (e->t > 0.6f && e->burstLeft < 3 && e->t > e->aux[3]) {
                for (int k = -3; k <= 3; k++) bshoot(e, angle_to(e->pos, aimTgt) + k * 0.16f, 120, PJ_ORB);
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
                bshoot(e, angle_to(e->pos, aimTgt), 150, PJ_HEAVY);
                e->burstLeft++;
                e->aux[3] = e->t + 0.18f;
            }
            if (e->t > 1.8f) e->state = 0, e->t = 0;
        }
        break;
    case 4: // Bog Queen
        if (st == 0 || st == 3) {
            if (e->t < dt * 1.5f) { e->tgt = aimTgt; e->aux[4] = e->pos.x; e->aux[5] = e->pos.y; }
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
                area_hit(e->pos, 32, 2, EL_POISON);
            }
            if (e->t > T + 0.7f) e->state = 0, e->t = 0;
        } else if (st == 1) {
            if (e->t > e->aux[3] && e->burstLeft < (p2 ? 7 : 5)) {
                Bullet *b = bullet_add(true, PJ_GLOB, e->pos, 0, 0, 1, rgba(170, 240, 90, 255));
                if (b) {
                    b->flags = WF_ARC | WF_EXPLODE;
                    b->start = e->pos;
                    b->tgt = (Vector2){aimTgt.x + frange(-40, 40), aimTgt.y + frange(-40, 40)};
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
                for (int k = 0; k < 7; k++) bshoot(e, angle_to(e->pos, aimTgt) + frange(-0.5f, 0.5f), frange(80, 130), PJ_GLOB);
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
                zone_add(5, (Vector2){aimTgt.x + frange(-50, 50), aimTgt.y + frange(-50, 50)}, 22, 1.0f, true);
                e->burstLeft++;
                e->aux[3] = e->t + 0.18f;
            }
            if (e->t > 3.0f) e->state = 0, e->t = 0;
        } else if (st == 2) {
            boss_move_to(e, TP, 55 * rs, dt);
            contact_damage(e);
            if (fmodf(e->t, 0.35f) < dt) zone_add(1, e->pos, 14, 4, true);
            if (fmodf(e->t, 0.9f) < dt) { bring(e, 12, frand(), 90, PJ_FIRE); shake_add(2); e->swingT = 0.25f; sfx_at(S_thud, e->pos, 0.6f, 0.6f); }
            if (e->t > 3.0f) e->state = 0, e->t = 0;
        } else {
            if (e->t > e->aux[3] && e->burstLeft < 3) {
                Bullet *b = bullet_add(true, PJ_FIRE, e->pos, angle_to(e->pos, aimTgt), 110, 2, rgba(255, 130, 40, 255));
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
                e->aux[2] = angle_to(e->pos, aimTgt);
                if (e->aux[1] > 0.4f / rs) { e->iaux[2] = 2; e->aux[1] = 0; sfx_at(S_swing2, e->pos, 0.7f, 0.6f); }
            } else if (e->iaux[2] == 2) {
                e->aux[1] += dt;
                Vector2 p0 = e->pos;
                emove(e, vpolar(e->aux[2], 300), dt);
                body_damage(e, p0, d->contact > 2 ? d->contact : 2);
                if (e->aux[1] > 0.32f || vdist(p0, e->pos) < 300 * dt * 0.3f) {
                    bring(e, 10, angle_to(e->pos, aimTgt), 110, PJ_WAVE);
                    e->swingT = 0.25f;
                    sfx_at(S_swing_heavy, e->pos, 0.7f, 0.7f);
                    e->burstLeft++;
                    e->iaux[2] = e->burstLeft >= reps ? 3 : 1;
                    e->aux[1] = 0;
                }
            } else { e->iaux[2] = 0; e->state = 0; e->t = 0; }
        } else if (st == 1) {
            if (e->t > e->aux[3] && e->burstLeft < 3) {
                for (int k = -2; k <= 2; k++) bshoot(e, angle_to(e->pos, aimTgt) + k * 0.22f, 130, PJ_WAVE);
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
            boss_move_to(e, TP, 30, dt);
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
                    Vector2 ab = Vector2Subtract(b, e->pos);
                    for (int q = -1; q < MAX_ALLY; q++) {
                        if (q >= 0 && !allies[q].on) continue;
                        Vector2 tp = q < 0 ? P.pos : allies[q].pos;
                        Vector2 ap = Vector2Subtract(tp, e->pos);
                        float tt = clampf(Vector2DotProduct(ap, ab) / fmaxf(1, Vector2DotProduct(ab, ab)), 0, 1);
                        Vector2 cl = Vector2Add(e->pos, Vector2Scale(ab, tt));
                        if (vdist(cl, tp) < 6) { if (q < 0) damage_player(2, EL_NONE); else ally_hurt(q, 2); }
                    }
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
                for (int k = -1; k <= 1; k++) bshoot(e, angle_to(e->pos, aimTgt) + k * 0.2f, 150, PJ_BOLTP);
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
    int ar = doom_arena_of(room);
    if (ar >= 0) {
        type = boss_type_for(rooms[room].biome);
        float a = angle_to(P.pos, c);
        c.x += cosf(a) * 40;
        c.y += sinf(a) * 40;
    } else c.y -= 40;
    int i = enemy_spawn(type, c, room, false);
    if (i < 0) return;
    Enemy *e = &en[i];
    float mult = ar >= 0 ? powf(1.35f, (float)(G.doomDun - 1)) : 1.f;
    e->hpMax = e->hp = EDEF[type].hp * mult;
    e->atkT = 1.5f;
    e->aim = angle_to(e->pos, P.pos);
    G.bossIdx = i;
    G.bossBarT = 0;
    if (ar >= 0) {
        char sub[64];
        snprintf(sub, sizeof sub, "Doom Guardian %d of 3", ar + 1);
        ui_banner(EDEF[type].name, sub);
        part_burst(c, 40, 160, 0.9f, 3, rgba(110, 255, 140, 255), PA_SQUARE);
        part_add(PA_RING, c, (Vector2){0, 0}, 0.7f, 70, rgba(150, 255, 170, 255));
    } else ui_banner(EDEF[type].name, G.area == 2 ? "Final Guardian" : "Guardian of the Depths");
    sfx(S_alarm, 0.5f, 1.f);
    shake_add(3);
    music_play(G.area == 0 ? MU_BOSS1 : G.area == 1 ? MU_BOSS2 : MU_BOSS3, 1.0f);
}

// ---------------------------------------------------------------- drawing
static float weapon_pose(Enemy *e, Vector2 *h) {
    const EnemyDef *d = &EDEF[e->type];
    const WeaponDef *w = &WDEF[armWid[e->type]];
    int wf = arm_face(e);
    float ang = e->aim;
    bool spear = w->cls == WC_SPEAR || w->cls == WC_DAGGER;
    if (!(w->flags & WF_MELEE)) {
        *h = Vector2Subtract(*h, vpolar(e->aim, e->recoil));
        return ang;
    }
    if (d->ai == AI_CHARGE) {
        if (e->state == 1) ang = e->aim - wf * (0.9f + 1.4f * clampf(e->t / 0.6f, 0, 1));
        else if (e->state == 2) ang = e->aux[2] - wf * 1.3f;
        else if (e->swingT > 0) ang = e->aim - wf * 1.3f + wf * 2.6f * (1 - e->swingT / 0.22f);
        else ang = e->aim + wf * 0.9f;
    } else if (d->ai == AI_BOSS) {
        if (e->swingT > 0) ang = e->aim - wf * 1.8f + wf * 3.0f * (1 - e->swingT / 0.25f);
        else ang = e->aim + wf * 0.7f;
    } else if (e->state == 1) {
        float k = clampf(e->t / 0.38f, 0, 1);
        if (spear) { ang = e->lockAng; *h = Vector2Subtract(*h, vpolar(ang, 4 * k)); }
        else ang = e->lockAng - wf * (0.5f + 1.5f * k);
    } else if (e->swingT > 0) {
        float s = 1 - e->swingT / 0.2f;
        if (spear) { ang = e->lockAng; *h = Vector2Add(*h, vpolar(ang, sinf(s * 3.14159f) * 10)); }
        else ang = e->lockAng - wf * 2.0f + wf * 3.2f * s;
    } else ang = e->aim + wf * 0.6f;
    return ang;
}

static void draw_enemy_weapon(Enemy *e, bool behindPass, Color tint) {
    int ai = armIdx[e->type];
    if (ai < 0) return;
    const ArmDef *A = &ARMS[ai];
    const EnemyDef *d = &EDEF[e->type];
    const WeaponDef *w = &WDEF[armWid[e->type]];
    Vector2 h = enemy_hand(e);
    int wf = arm_face(e);
    if (A->flags & AR_UPRIGHT) {
        if (behindPass) return;
        float bob = sinf(e->animT * 3) * 1.5f;
        spr(w->spr, h.x, h.y + bob, wf < 0, tint);
        Vector2 m = enemy_muzzle(e);
        glow_add(m.x, m.y + bob, 9, cfade(d->bcol, 0.45f));
        light_add(m.x, m.y, 60, d->bcol);
        return;
    }
    float ang = weapon_pose(e, &h);
    bool behind = sinf(ang) < -0.5f;
    if (behind != behindPass) return;
    int sid = w->spr;
    if (w->anim && w->afr >= 0) {
        bool aimingNow = (d->ai == AI_SHOOT || d->ai == AI_TELE || d->ai == AI_LOBBER || d->ai == AI_SUMMON || d->ai == AI_SNIPER) && e->state == 1;
        if (w->flags & WF_SPIN) sid = w->afr + (e->sees ? ((int)(e->animT * 22)) % w->anim : 0);
        else if (w->cls == WC_BOW) sid = w->afr + (aimingNow ? 2 : 0);
        else sid = w->afr;
    }
    spr_rot(sid, h.x, h.y, ang, wf < 0, tint);
    if (!(A->flags & AR_NOHAND)) {
        int hx = (int)(roundf(h.x) - icam.x), hy = (int)(roundf(h.y) - icam.y);
        DrawRectangle(hx - 2, hy - 2, 4, 4, rgba(27, 20, 36, 255));
        DrawRectangle(hx - 1, hy - 1, 2, 2, A->hand);
    }
    bool aiming = ((d->ai == AI_SHOOT || d->ai == AI_TELE || d->ai == AI_LOBBER || d->ai == AI_SUMMON) && e->state == 1) || (d->ai == AI_SNIPER && e->state == 1);
    if (aiming && !(w->flags & WF_MELEE)) {
        Vector2 m = enemy_muzzle(e);
        float p = 0.6f + 0.4f * sinf(e->animT * 40);
        glow_add(m.x, m.y, 7, rgba(255, 80, 60, (int)(200 * p)));
        DrawRectangle((int)(roundf(m.x) - icam.x) - 1, (int)(roundf(m.y) - icam.y) - 1, 2, 2, rgba(255, 240, 220, 255));
    }
    if ((w->flags & WF_MELEE) && e->swingT > 0 && d->ai != AI_CHARGE && w->cls != WC_SPEAR) {
        float dur = d->ai == AI_BOSS ? 0.25f : 0.2f;
        float k = 1 - e->swingT / dur;
        float base = d->ai == AI_BOSS ? e->aim : e->lockAng;
        float a0 = base - wf * 1.2f, a1 = base + wf * 1.2f;
        float reach = d->ai == AI_BOSS ? 34 : 22;
        for (int i = 0; i < 12; i++) {
            float t = i / 11.f;
            float a = a0 + (a1 - a0) * t * fminf(1, k * 1.5f);
            Vector2 p = Vector2Add(e->pos, vpolar(a, reach));
            Vector2 q = Vector2Add(e->pos, vpolar(a, reach - 3 - 2 * t));
            DrawLineEx((Vector2){q.x - icam.x, q.y - icam.y - 4}, (Vector2){p.x - icam.x, p.y - icam.y - 4}, 2, rgba(255, 150, 130, (int)(230 * t * (1 - k))));
        }
    }
}

void enemy_draw(Enemy *e) {
    if (getenv("KS_LOS") && e->spawnT <= 0 && !(EDEF[e->type].flags & EF_DUMMY)) {
        Color lc = e->sees ? rgba(60, 255, 90, 200) : rgba(255, 60, 60, 200);
        DrawLine((int)(e->pos.x - icam.x), (int)(e->pos.y - icam.y), (int)(P.pos.x - icam.x), (int)(P.pos.y - icam.y), lc);
        DrawRectangle((int)(e->seen.x - icam.x) - 1, (int)(e->seen.y - icam.y) - 1, 3, 3, rgba(255, 220, 60, 255));
    }
    const EnemyDef *d = &EDEF[e->type];
    int base = sprite_of(d);
    int frame = ((int)(e->animT * 5)) & 1;
    if (d->flags & EF_STATIC) frame = ((int)(e->animT * 2.5f)) & 1;
    if (e->freezeT > 0 || e->stunT > 0) frame = 0;
    float x = e->pos.x, y = e->pos.y + d->r * 0.4f + 2;
    bool boss = d->flags & EF_BOSS;
    float hop = enemy_hop(e);
    if (d->ai == AI_SLIME && e->vel.x * e->vel.x + e->vel.y * e->vel.y > 400) frame = 1;
    if (e->spawnT > 0) {
        float k = e->spawnT / 0.7f;
        DrawCircleLines((int)(x - icam.x), (int)(y - icam.y - 2), 10 * k + 2, rgba(200, 160, 255, (int)(255 * (1 - k))));
        return;
    }
    int shadow = boss ? G_SHADOW + 3 : d->r > 6 ? G_SHADOW + 1 : G_SHADOW;
    spr(shadow, x, y + 1, false, rgba(255, 255, 255, 80));
    bool flip = e->face < 0;
    if (d->ai == AI_DUMMY) flip = P.pos.x < e->pos.x;
    if (d->ai == AI_TURRET || boss) flip = (e->sees || e->seenT < 1.2f ? e->seen.x : e->pos.x + cosf(e->aim)) < e->pos.x;
    if (armIdx[e->type] >= 0 && !(ARMS[armIdx[e->type]].flags & AR_MOUNT)) flip = arm_face(e) < 0;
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
    Color wt = e->freezeT > 0 ? rgba(150, 210, 255, 255) : WHITE;
    wt.a = tint.a;
    draw_enemy_weapon(e, true, wt);
    if (d->flags & EF_DUMMY) {
        float wob = e->aux[4] > 0 ? sinf(e->aux[4] * 40) * 0.22f * (e->aux[4] / 0.45f) : 0;
        spr_rot_piv(base, x, y, 7, 15, wob, false, WHITE);
        if (e->aux[1] > 0.5f) {
            char b[24];
            snprintf(b, sizeof b, "DPS %d", (int)roundf(e->aux[1]));
            text_csh(b, x - icam.x, y - 30 - icam.y, 10, rgba(255, 230, 140, 230));
        }
        return;
    }
    if (sc != 1.f) spr_scaled(base + frame, x, y - hop, flip, sc, tint);
    else spr(base + frame, x + jx, y - hop, flip, tint);
    if (e->flash > 0) spr_solid(base + frame, x + jx, y - hop, flip, rgba(255, 255, 255, 150));
    else if (windup || (d->ai == AI_SHOOT && e->state == 1) || (d->ai == AI_BOMBER && e->state == 1 && ((int)(e->t * 16)) % 2))
        spr_solid(base + frame, x + jx, y - hop, flip, rgba(255, 90, 60, 120));
    draw_enemy_weapon(e, false, wt);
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
        Vector2 m = enemy_shot_origin(e, e->aux[2]);
        float L = ray_wall(m, e->aux[2], 400);
        Vector2 b = Vector2Add(m, vpolar(e->aux[2], L));
        Color lc = e->t > 0.85f ? rgba(255, 255, 255, 220) : rgba(255, 60, 60, 160);
        DrawLineV((Vector2){m.x - icam.x, m.y - icam.y}, (Vector2){b.x - icam.x, b.y - icam.y}, lc);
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
        int hp = buff_has(B_PACK) ? 45 : 30;
        allies[i] = (Ally){true, kind, p, 0, life, 0, P.aim, hp, hp, 0, 0};
        return i;
    }
    return -1;
}

void ally_hurt(int i, int dmg) {
    Ally *a = &allies[i];
    if (!a->on || a->invT > 0 || dmg <= 0) return;
    a->hp -= dmg;
    a->invT = 0.1f;
    a->flash = 0.12f;
    sfx_at(S_armor, a->pos, 0.3f, 1.4f);
    part_burst(a->pos, 4, 50, 0.3f, 1, rgba(255, 220, 120, 255), PA_SPARK);
    if (a->hp <= 0) {
        a->on = false;
        part_add(PA_FLASH, a->pos, (Vector2){0, 0}, 0.2f, 14, rgba(255, 240, 200, 255));
        part_burst(a->pos, 16, 90, 0.6f, 2, rgba(240, 180, 50, 255), PA_SQUARE);
        part_burst(a->pos, 10, 60, 0.7f, 5, rgba(90, 80, 80, 170), PA_SMOKE);
        sfx_at(S_die_bot, a->pos, 0.5f, 1.2f);
    }
}

void allies_hurt_area(Vector2 c, float r, int dmg) {
    for (int i = 0; i < MAX_ALLY; i++)
        if (allies[i].on && vdist(allies[i].pos, c) < r) ally_hurt(i, dmg);
}

void allies_update(float dt) {
    for (int i = 0; i < MAX_ALLY; i++) {
        Ally *a = &allies[i];
        if (!a->on) continue;
        a->t += dt;
        if (a->invT > 0) a->invT -= dt;
        if (a->flash > 0) a->flash -= dt;
        if (a->t > a->life) { a->on = false; part_burst(a->pos, 10, 60, 0.4f, 2, rgba(200, 200, 220, 255), PA_SQUARE); continue; }
        a->fireT -= dt;
        Enemy *t = NULL;
        float bd = 200;
        for (int k = 0; k < MAX_EN; k++) {
            Enemy *e = &en[k];
            if (!e->on || e->spawnT > 0 || (G.curRoom >= 0 && e->room != G.curRoom)) continue;
            float d = vdist(a->pos, e->pos);
            if (d >= bd || !sight_clear(a->pos, e->pos)) continue;
            bd = d;
            t = e;
        }
        if (t) {
            float diff = remainderf(angle_to(a->pos, t->pos) - a->ang, 6.2832f);
            a->ang += diff * clampf(dt * 16, 0, 1);
            if (a->fireT <= 0 && fabsf(diff) < 0.3f) {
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
        bool fl = a->flash > 0;
        DrawRectangle((int)x - 5, (int)y - 2, 10, 7, fl ? WHITE : rgba(40, 40, 50, 255));
        DrawRectangle((int)x - 4, (int)y - 1, 8, 5, fl ? WHITE : rgba(240, 180, 50, 255));
        DrawRectangle((int)x - 3, (int)y - 6, 6, 5, fl ? WHITE : rgba(40, 40, 50, 255));
        DrawRectangle((int)x - 2, (int)y - 5, 4, 3, fl ? WHITE : rgba(160, 170, 190, 255));
        Vector2 m = vpolar(a->ang, 8);
        DrawLineEx((Vector2){x, y - 4}, (Vector2){x + m.x, y - 4 + m.y}, 2, fl ? WHITE : rgba(60, 60, 70, 255));
        if (a->hp < a->hpMax && a->hpMax > 0) {
            float k = clampf((float)a->hp / a->hpMax, 0, 1);
            DrawRectangle((int)x - 7, (int)y - 13, 14, 3, rgba(20, 16, 24, 230));
            DrawRectangle((int)x - 6, (int)y - 12, (int)roundf(12 * k), 1, k > 0.5f ? rgba(120, 230, 110, 255) : k > 0.25f ? rgba(240, 200, 70, 255) : rgba(240, 80, 70, 255));
        }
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
            if (tick && z->kind == 1) allies_hurt_area(z->pos, z->r, 1);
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
