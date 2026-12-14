#pragma once
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "assets_gen.h"
#include "weapons_gen.h"

#define GAME_VERSION "1.0.14"
#define TILE 16
#define MAP_W 176
#define MAP_H 176
#define GRID 5
#define CELL 34
#define MAX_ROOMS 25
#define MAX_EN 96
#define MAX_BUL 900
#define MAX_PART 2400
#define MAX_PICK 400
#define MAX_FW 48
#define MAX_CHEST 16
#define MAX_DMG 96
#define MAX_PROP 40
#define MAX_ALLY 12
#define MAX_ZONE 16
#define NBUFF 32
#define NHERO 12

static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float frand(void) { return (float)rand() / (float)RAND_MAX; }
static inline float frange(float a, float b) { return a + (b - a) * frand(); }
static inline int irange(int a, int b) { return a + rand() % (b - a + 1); }
static inline float angle_to(Vector2 a, Vector2 b) { return atan2f(b.y - a.y, b.x - a.x); }
static inline Vector2 vpolar(float ang, float len) { return (Vector2){cosf(ang) * len, sinf(ang) * len}; }
static inline float vdist(Vector2 a, Vector2 b) { return hypotf(a.x - b.x, a.y - b.y); }
static inline Color rgba(int r, int g, int b, int a) { return (Color){(unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a}; }
static inline Color cfade(Color c, float a) { c.a = (unsigned char)clampf(c.a * a, 0, 255); return c; }

enum { T_VOID, T_FLOOR, T_WALL, T_BLOCK, T_CRATE, T_BARREL };
enum { R_START, R_COMBAT, R_CHEST, R_SHOP, R_STATUE, R_EXIT, R_BOSS, R_LOBBY };
enum { EL_NONE, EL_FIRE, EL_ICE, EL_POISON, EL_SHOCK };
enum { ST_TITLE, ST_LOBBY, ST_PLAY, ST_DEAD, ST_WIN };
enum { PK_COIN, PK_ENERGY, PK_HP_S, PK_HP_L, PK_EN_S, PK_EN_L, PK_MIX, PK_GEM };
enum { CH_REWARD, CH_WEAPON, CH_BOSS, CH_IRON, CH_DOOM };
enum { MODE_RUN, MODE_DOOM };
enum { PR_STATUE, PR_MERCHANT, PR_PORTAL, PR_HERO, PR_CODEX, PR_DUMMYSIGN, PR_TORCH, PR_SHOPITEM, PR_DECOR };
enum { PA_DOT, PA_SPARK, PA_SMOKE, PA_RING, PA_FLASH, PA_SQUARE, PA_EMBER, PA_SHARD };

typedef struct {
    int gx, gy, x, y, w, h, type, state, wave, waves, layout;
    int link[4];
    int rug, biome;
    bool seen, visited;
    float t;
    int spawnPending;
} Room;

typedef struct {
    const char *name, *title, *skill, *desc;
    int spr, hp, armor, energy, crit, price, skillId;
    float speed, skillCd;
    const char *startWeapon, *rareWeapon;
} HeroDef;

typedef struct {
    Vector2 pos, vel;
    float aim;
    int face;
    int hp, hpMax, armor, armorMax, energy, energyMax, crit;
    float armorT, invT, hurtFlash;
    int wpn[3], wcount, wcur;
    float fireCd, charge, spin, burstT, recoil, offRecoil;
    int burstLeft;
    float meleeT, meleeDur, meleeAng, meleeReach, meleeArc;
    int meleeDir;
    float skillCd, skillT, skillT2;
    int skillCharges;
    int hero, gold, goldTotal;
    float walkT, dodgeT;
    Vector2 dodgeDir;
    float burnT, poisonT, freezeT, slowT, dotT;
    bool dead;
    float deadT;
    float beamT;
    int beamOn;
    float statueT;
    int statue;
    float energyRegenT;
    int shieldBurstReady;
    float stepT;
    bool dualWield;
    float spinPh, lastCd;
} Player;

typedef struct {
    const char *name;
    int spr, hp;
    float speed;
    int ai, atk;
    float rate, bspd;
    int bdmg, contact;
    float r;
    int flags, dsfx;
    Color bcol;
    int elem, gold;
} EnemyDef;

enum { EF_FLY = 1, EF_HEAVY = 2, EF_NOKNOCK = 4, EF_BOSS = 8, EF_SHIELD = 16, EF_SPLIT = 32, EF_STATIC = 64, EF_DUMMY = 128, EF_MINION = 256 };

typedef struct {
    bool on;
    int type, room;
    Vector2 pos, vel, knock;
    float hp, hpMax;
    float t, atkT, stT, face, flash, spawnT, animT;
    int state, phase, burstLeft;
    float burnT, poisonT, freezeT, slowT, stunT, dotT, rootT;
    bool elite;
    float aux[6];
    int iaux[4];
    Vector2 tgt;
    float dmgTaken;
    float aim, recoil, swingT, lockAng;
    Vector2 seen, mv;
    float seenT;
    bool sees;
    int tally;
    float tallyT;
} Enemy;

typedef struct {
    bool on, enemy;
    int type, elem, pierce, bounce, crit, owner;
    unsigned flags;
    Vector2 pos, vel, start, tgt;
    float dmg, life, maxLife, r, ang, spin, radius, homing, t, z, vz, speed;
    Color col;
    short hit[8];
    int nhit;
    int gen;
    short pspr;
} Bullet;

typedef struct {
    bool on;
    int kind, val;
    Vector2 pos, vel;
    float t, z, vz;
    int price;
} Pickup;

typedef struct {
    bool on;
    int wid, price;
    Vector2 pos;
    float t, z, vz;
} FloorWpn;

typedef struct {
    bool on, open;
    int kind, room;
    Vector2 pos;
    float t;
} Chest;

typedef struct {
    bool on;
    int kind, sub, price, room;
    Vector2 pos;
    float t;
    bool used;
} Prop;

typedef struct {
    Vector2 pos, vel;
    float life, maxLife, size, rot, vr, drag, grav;
    Color col;
    int kind;
} Particle;

typedef struct {
    Vector2 pos;
    float t;
    int val;
    Color col;
    bool crit;
    char txt[28];
} DmgNum;

typedef struct {
    bool on;
    int kind;
    Vector2 pos;
    float t, life, fireT, ang;
    int hp, hpMax;
    float invT, flash;
} Ally;

typedef struct {
    bool on;
    int kind;
    Vector2 pos;
    float r, t, life, tickT;
    bool enemy;
} Zone;

typedef struct {
    int state;
    bool paused;
    int menuSel, menuPage;
    int area, level, biome[3], musShift[3];
    float runTime, levelT, fade, fadeDir;
    int fadeAction;
    int kills, bossKills, chestsOpened;
    int curRoom, nrooms, startRoom, exitRoom, bossRoom;
    bool buffPick;
    int buffChoice[3], buffSel;
    int buffs[NBUFF];
    int bossIdx;
    float bossBarT, bannerT;
    char banner[64], banner2[64];
    float shake, hitStop, flashT;
    Color flashCol;
    int gemsEarned;
    bool won;
    float deathT;
    int codexOpen, codexScroll, codexSel, upgOpen;
    int devOpen, devSel, devGod, devScroll;
    char devBuf[8];
    float msgT;
    char msg[96];
    bool lobbyIntro;
    int lastLevelRoomsCleared;
    float titleT;
    int statueBonus;
    float openT;
    unsigned levelSeed;
    int mode, doomDun, doomRoom, doomArena[3], doomPrev[3];
    bool doomChest;
    float doomPace;
    int blessOwed, blessOf;
    float blessT, buffOpenT;
} Game;

typedef struct {
    float volMusic, volSfx;
    int shake, fullscreen, autoMelee, showFps;
} Settings;

typedef struct {
    int gems, runs, wins, kills, bestDepth, hero, bestDoom;
    int heroLv[NHERO];
    unsigned unlocked;
    unsigned char found[(NWEAPON + 7) / 8];
} SaveData;

typedef struct {
    int hero, area, level, biome[3], mus[3];
    unsigned seed;
    int kills, bossKills, chests;
    float time;
    int hp, hpMax, armor, armorMax, energy, energyMax, crit, gold, goldTotal, skillCharges;
    int wcount, wcur, wpn[3];
    int buffs[NBUFF];
    bool pick;
    int pickc[3];
    int mode, dun, droom, bless, blessOf, dprev[3];
    bool dchest;
} RunSave;

bool run_read(RunSave *r);
void run_write(void);
void run_delete(void);
void run_refresh(void);
int run_gems(int mode, int goldTotal, int kills, int bossKills, int area, int dun, bool won, bool gemsBuff);
void run_abandon_saved(void);
bool game_continue_run(void);
extern bool runSaved;
extern const char *BIOME_NAMES[NBIOME];
extern char runLabel[96], runShort[24];

extern Game G;
extern Player P;
extern Settings SV;
extern SaveData SD;
extern Room rooms[MAX_ROOMS];
extern unsigned char tile[MAP_H][MAP_W], tvar[MAP_H][MAP_W], door[MAP_H][MAP_W], thp[MAP_H][MAP_W];
extern signed char troom[MAP_H][MAP_W];
extern Enemy en[MAX_EN];
extern Bullet bul[MAX_BUL];
extern Particle part[MAX_PART];
extern Pickup pick[MAX_PICK];
extern FloorWpn fw[MAX_FW];
extern Chest chests[MAX_CHEST];
extern Prop props[MAX_PROP];
extern DmgNum dnum[MAX_DMG];
extern Ally allies[MAX_ALLY];
extern Zone zones[MAX_ZONE];
extern const HeroDef HDEF[NHERO];
extern const EnemyDef EDEF[];
extern const int NEDEF;
extern int curBiome;
extern Vector2 cam, icam;
extern int VW, VH, VSCALE;
extern Vector2 mouseW, mouseV;
extern float gtime;

// gfx.c
void gfx_init(void);
void gfx_resize(void);
void gfx_begin_world(void);
void gfx_end_world(void);
void gfx_present(void);
void spr(int id, float x, float y, bool flip, Color tint);
void spr_scaled(int id, float x, float y, bool flip, float sc, Color tint);
void spr_rot(int id, float x, float y, float ang, bool flipY, Color tint);
void spr_rot_piv(int id, float x, float y, float px, float py, float ang, bool flipY, Color tint);
void spr_solid(int id, float x, float y, bool flip, Color c);
void spr_ui(int id, float x, float y, Color tint);
void spr_ui_scaled(int id, float x, float y, float sc, Color tint);
void glow_add(float x, float y, float r, Color c);
void light_add(float x, float y, float r, Color c);
void gfx_draw_glows(void);
void gfx_overlay_begin(void);
void gfx_overlay_end(void);
void gfx_lighting(float ambient, Color amb);
void part_add(int kind, Vector2 p, Vector2 v, float life, float size, Color c);
void part_burst(Vector2 p, int n, float spd, float life, float size, Color c, int kind);
void parts_update(float dt);
void parts_draw(bool top);
void dnum_add(Vector2 p, int v, Color c, bool crit);
void dnum_text(Vector2 p, const char *t, Color c);
void dnums_update(float dt);
void dnums_draw(void);
void tiny_num(const char *s, int x, int y, Color c, int sc);
int tiny_w(const char *s, int sc);
void shake_add(float a);
void muzzle_flash(Vector2 p, float ang, int size, Color energy);
void muzzles_update(float dt);
void muzzles_draw(void);
void text(const char *s, float x, float y, int size, Color c);
void text_c(const char *s, float x, float y, int size, Color c);
void text_sh(const char *s, float x, float y, int size, Color c);
void text_csh(const char *s, float x, float y, int size, Color c);
int text_w(const char *s, int size);
void panel(float x, float y, float w, float h, Color bg, Color border);
Color rarity_col(int r);
Color elem_col(int e);
extern Texture2D atlas;

// world.c
void world_gen(int area, int level);
void world_gen_lobby(void);
void world_gen_doom(void);
void doom_restore(void);
void doom_reward(int ri, bool chest);
int doom_arena_of(int room);
int biome_area(int biome);
int tbio_at(int x, int y);
bool solid_at(float x, float y);
bool tsolid(int tx, int ty);
bool tblock_bullet(int tx, int ty);
bool move_circle(Vector2 *p, Vector2 d, float r);
int room_of(Vector2 p);
int room_of_tile(int tx, int ty);
bool in_room(int r, Vector2 p, float margin);
void world_update(float dt);
void world_draw(void);
void minimap_draw(float x, float y, bool big);
void room_lock(int r, bool lock);
void crate_hit(int tx, int ty, float dmg);
Vector2 room_center(int r);
Vector2 room_rand_pos(int r, float margin);
bool line_clear(Vector2 a, Vector2 b);
Vector2 enemy_hand_pub(Enemy *e);
bool sight_clear(Vector2 a, Vector2 b);
bool walk_clear(Vector2 a, Vector2 b, float r);
void flow_update(float dt);
bool flow_dir(Vector2 from, Vector2 *out);
float ray_wall(Vector2 a, float ang, float maxd);
void world_explode_tiles(Vector2 p, float r);
void world_draw_entities_cb(void (*cb)(float y0, float y1));
bool box_free(float x, float y, float r, bool fly);
Vector2 find_free_spot(Vector2 p, float r, bool fly, int room);

// actors.c
void actors_init(void);
int enemy_weapon_id(int type);
Vector2 enemy_shot_origin(Enemy *e, float ang);
void enemy_fire_fx(Enemy *e);
int enemy_spawn(int type, Vector2 p, int room, bool elite);
void enemies_update(float dt);
void enemy_draw(Enemy *e);
int biome_roster(int biome, int i);
int biome_roster_n(int biome);
int boss_type_for(int biome);
void boss_spawn(int room);
int enemies_alive(int room);
void enemies_clear(void);
Enemy *nearest_enemy(Vector2 p, float maxd, int room);
void allies_update(float dt);
void allies_draw(void);
void zones_update(float dt);
void zones_draw(void);
void warns_update(float dt);
void warns_draw(void);
void warns_draw_top(void);
void warns_clear(void);
int warns_active(void);
void zone_add(int kind, Vector2 p, float r, float life, bool enemyOwned);
int ally_add(int kind, Vector2 p, float life);
void ally_hurt(int i, int dmg);
void allies_hurt_area(Vector2 c, float r, int dmg);

// combat.c
Bullet *bullet_add(bool enemy, int type, Vector2 p, float ang, float spd, float dmg, Color col);
void bullets_update(float dt);
void bullets_draw(void);
void bullets_clear(bool enemyOnly);
void damage_enemy(Enemy *e, float dmg, int elem, bool crit, Vector2 kdir, float knock);
void damage_player(int dmg, int elem);
void explode(Vector2 p, float r, float dmg, bool enemyOwned, int elem);
void kill_enemy(Enemy *e);
void enemy_shoot(Enemy *e, float ang, float spd, int dmg, Color col, int type);
void enemy_ring(Enemy *e, int n, float off, float spd, int dmg, Color col);
void apply_status(Enemy *e, int elem, float power);
void chain_lightning(Vector2 from, float dmg, int jumps, int skipIdx);
bool melee_arc_hit(Vector2 c, float ang, float reach, float arc, float dmg, int elem, int crit, unsigned flags);
void beam_fire(Vector2 a, float ang, float dmg, int elem, unsigned flags, Color col, float width, int crit);
void beams_draw(void);
void beams_clear(void);
void beams_new_frame(void);

// weapons.c
void player_weapon_update(float dt);
void player_weapon_draw(void);
Vector2 weapon_muzzle(int wid, Vector2 hand, float ang, int face);
Vector2 player_hand(void);
int roll_weapon(int area, int bump);
int roll_weapon_doom(int dun, const int *avoid, int navoid);
int weapon_by_name(const char *n);
void fw_drop(int wid, Vector2 p, int price);
void fws_update(float dt);
void fws_draw(void);
FloorWpn *fw_nearest(Vector2 p, float maxd);
void player_take_weapon(FloorWpn *f);
void pickups_update(float dt);
void pickups_draw(void);
Pickup *pickup_add(int kind, Vector2 p, int val);
void coins_burst(Vector2 p, int n);
void energy_burst(Vector2 p, int n);
void energy_refill_drop(Vector2 p, bool wide);
void chests_update(float dt);
void chests_draw_one(Chest *c);
int chest_add(int kind, Vector2 p, int room);
void chest_open(Chest *c);
const char *wclass_name(int cls);
void weapon_found(int wid);
bool weapon_is_found(int wid);
int weapon_energy_cost(int wid);

// heroes.c
void player_reset(int hero, bool keepRun);
#define HERO_MAXLV 8
int hero_lv(int h);
int hero_up_cost(int lv);
const char *hero_up_desc(int lv);
void hero_stats(int h, int lv, int *hp, int *armor, int *energy, int *crit, float *cd);
float hero_cd(void);
const char *hero_start_weapon(int h, int lv);
bool hero_upgrade(int h);
void ui_upgrade(void);
void player_update(float dt);
void player_draw(void);
void skill_use(void);
void skill_update(float dt);
void skill_draw(void);
float skill_cd_frac(void);
bool buff_has(int b);
void buff_pick_roll(void);
void buff_take(int b);
const char *buff_name(int b);
const char *buff_desc(int b);
float player_dmg_mult(int cls);
float player_rate_mult(void);
void statue_use(Prop *pr);
const char *statue_name(int k);
const char *statue_desc(int k);
int statue_price(int k);
extern const char *const BUFF_NAMES[NBUFF];
extern const char *const BUFF_DESCS[NBUFF];
enum {
    B_CRITPIERCE, B_WIDE, B_PELLETS, B_DEFLECT, B_CHARGE, B_ARMORCAP, B_TRAPS, B_ANTIDOTE, B_FIREPROOF, B_HAGGLE, B_VAMP, B_POTIONS,
    B_SIPHON, B_SLOWBUL, B_GEMS, B_VITALITY, B_PACK, B_SHIELDBURST, B_CRATEPOT, B_STEADY, B_COOLDOWN, B_ECHO, B_FROSTPROOF,
    B_RICOCHET, B_THIRDHAND, B_ELEMCRIT, B_STAFF, B_PLATED, B_REACH, B_BATTERY, B_COMBO, B_TRIGGER
};

// ui.c
void ui_hud(void);
void ui_title(float dt);
void ui_pause(void);
void ui_buffpick(void);
void ui_dead(void);
void ui_codex(void);
void ui_dev(void);
void ui_prompts(void);
void ui_lobby(void);
void ui_banner(const char *a, const char *b);
void ui_msg(const char *m);
void ui_cursor(void);
void ui_settings_draw(float x, float y, int sel);
int ui_settings_input(int sel);
#define NSETTINGS 6

// audio.c
enum {
#define X(n) S_##n,
#include "sfx_list.h"
#undef X
    S_COUNT
};
enum { MU_TITLE, MU_LOBBY, MU_BIOME, MU_BOSS1 = MU_BIOME + 24, MU_BOSS2, MU_BOSS3, MU_BOSS3B, MU_ENDING, MU_COUNT };
#define MU_TRACK(b, k) (MU_BIOME + (b) * 3 + (k))
void audio_init(void);
void sfx(int id, float vol, float pitch);
void sfx_at(int id, Vector2 p, float vol, float pitch);
void sfx_w(int swid, float vol);
void music_play(int track, float fade);
void music_update(float dt);
void music_duck(float d);

// main.c
void game_start_run(void);
void game_start_doom(void);
void game_next_level(void);
void game_to_lobby(void);
void game_over(bool won);
void save_write(void);
void save_read(void);
const char *upd_status_text(Color *c);

// save.c
void settings_apply(void);
