#include "game.h"

void upd_boot(void);
void upd_start(void);
int upd_state(void);
const char *upd_remote(void);
void upd_restart(void);
static const char VERSION_MARK[] = "KNVERSION:" GAME_VERSION ":END";
const char *upd_local_version(void) { return VERSION_MARK + 10; }
enum { U_IDLE, U_CHECKING, U_UPTODATE, U_DOWNLOADING, U_READY, U_FAILED, U_OFFLINE };

Game G;
Vector2 mouseW, mouseV;
float gtime;
static bool quitReq;
static float updReadyT;
static const char *testMode;
static int testFrames, testFrame;
static const char *testShot;
bool testFire, testRelease;

const char *BIOME_NAMES[NBIOME] = {"Verdant Ruins", "Frostbite Caverns", "Sunken Crypt", "Sandscour Tomb", "Toxic Mire", "Ember Depths", "Iron Citadel", "Neon Laboratory"};
static const float AMBIENT[NBIOME] = {1.0f, 0.95f, 0.5f, 1.0f, 0.72f, 0.55f, 0.8f, 0.62f};
static const Color AMBCOL[NBIOME] = {{255, 255, 255, 255}, {225, 238, 255, 255}, {150, 140, 205, 255}, {255, 240, 220, 255},
                                     {200, 230, 180, 255}, {255, 170, 140, 255}, {230, 220, 255, 255}, {170, 210, 255, 255}};

const char *upd_status_text(Color *c) {
    static char b[96];
    switch (upd_state()) {
    case U_CHECKING: *c = rgba(170, 160, 190, 255); return "Checking for updates...";
    case U_UPTODATE: *c = rgba(120, 220, 120, 255); return "Up to date";
    case U_DOWNLOADING: *c = rgba(255, 210, 90, 255); snprintf(b, sizeof b, "Downloading v%s...", upd_remote()); return b;
    case U_READY: *c = rgba(120, 220, 120, 255); snprintf(b, sizeof b, "v%s downloaded - restarting...", upd_remote()); return b;
    case U_FAILED: *c = rgba(255, 120, 120, 255); return "Update failed (will retry next launch)";
    case U_OFFLINE: *c = rgba(170, 160, 190, 255); return "Offline";
    default: *c = rgba(170, 160, 190, 255); return "";
    }
}

static void pick_music(void) {
    music_play(MU_TRACK(curBiome, (G.musShift[G.area] + G.level) % 3), 1.5f);
}

static void level_banner(void) {
    char a[64], b[64];
    if (G.mode == MODE_DOOM) {
        snprintf(b, sizeof b, "Dungeon %d  -  three guardians await", G.doomDun);
        ui_banner("DIE OF DOOM", b);
        return;
    }
    snprintf(a, sizeof a, "%d-%d", G.area + 1, G.level + 1);
    snprintf(b, sizeof b, "%s%s", BIOME_NAMES[curBiome], G.level == 4 ? "  -  Guardian's Lair" : "");
    ui_banner(a, b);
}

static void seed_level(void) {
    G.levelSeed = ((unsigned)rand() << 16) ^ (unsigned)rand() ^ (unsigned)(GetTime() * 1000.0);
    srand(G.levelSeed);
}

void game_start_run(void) {
    if (runSaved) run_abandon_saved();
    memset(G.buffs, 0, sizeof G.buffs);
    G.mode = MODE_RUN;
    G.blessOwed = G.blessOf = 0;
    G.area = 0;
    G.level = 0;
    G.kills = G.bossKills = G.chestsOpened = 0;
    G.runTime = 0;
    G.bossIdx = -1;
    G.statueBonus = 0;
    G.won = false;
    G.biome[0] = rand() % 2;
    G.biome[1] = 2 + rand() % 3;
    G.biome[2] = 5 + rand() % 3;
    for (int a = 0; a < 3; a++) G.musShift[a] = rand() % 3;
    player_reset(SD.hero, false);
    seed_level();
    world_gen(0, 0);
    G.state = ST_PLAY;
    G.paused = false;
    level_banner();
    pick_music();
    buff_pick_roll();
    run_write();
}

void game_start_doom(void) {
    if (runSaved) run_abandon_saved();
    memset(G.buffs, 0, sizeof G.buffs);
    G.mode = MODE_DOOM;
    G.doomDun = 1;
    G.doomRoom = 0;
    G.doomChest = false;
    G.doomPace = 1;
    G.doomPrev[0] = G.doomPrev[1] = G.doomPrev[2] = -1;
    G.blessOwed = G.blessOf = 0;
    G.area = 0;
    G.level = 4;
    G.kills = G.bossKills = G.chestsOpened = 0;
    G.runTime = 0;
    G.bossIdx = -1;
    G.statueBonus = 0;
    G.won = false;
    for (int a = 0; a < 3; a++) G.musShift[a] = rand() % 3;
    player_reset(SD.hero, false);
    P.gold = 100;
    seed_level();
    world_gen_doom();
    G.state = ST_PLAY;
    G.paused = false;
    level_banner();
    pick_music();
    buff_pick_roll();
    if (SD.bestDoom < 1) SD.bestDoom = 1;
    run_write();
}

static float doom_pace(int dun) { return fminf(1.f + 0.1f * (dun - 1), 1.6f); }

bool game_continue_run(void) {
    RunSave r;
    if (!run_read(&r)) { run_delete(); return false; }
    memset(G.buffs, 0, sizeof G.buffs);
    G.area = r.area;
    G.level = r.level;
    for (int k = 0; k < 3; k++) { G.biome[k] = r.biome[k]; G.musShift[k] = r.mus[k]; }
    G.mode = r.mode == MODE_DOOM ? MODE_DOOM : MODE_RUN;
    G.doomDun = r.dun < 1 ? 1 : r.dun;
    G.doomRoom = r.droom;
    G.doomChest = r.dchest;
    G.doomPace = doom_pace(G.doomDun);
    for (int k = 0; k < 3; k++) G.doomPrev[k] = r.dprev[k];
    G.blessOwed = r.bless < 0 ? 0 : r.bless > 2 ? 2 : r.bless;
    G.blessOf = r.blessOf;
    G.blessT = 0.6f;
    G.kills = r.kills;
    G.bossKills = r.bossKills;
    G.chestsOpened = r.chests;
    G.runTime = r.time;
    G.bossIdx = -1;
    G.statueBonus = 0;
    G.won = false;
    memcpy(G.buffs, r.buffs, sizeof G.buffs);
    player_reset(r.hero, false);
    P.hpMax = r.hpMax;
    P.hp = r.hp < 1 ? 1 : r.hp > r.hpMax ? r.hpMax : r.hp;
    P.armorMax = r.armorMax;
    P.armor = r.armor > r.armorMax ? r.armorMax : r.armor;
    P.energyMax = r.energyMax > 0 ? r.energyMax : P.energyMax;
    P.energy = r.energy > P.energyMax ? P.energyMax : r.energy;
    P.crit = r.crit;
    P.gold = r.gold;
    P.goldTotal = r.goldTotal;
    P.skillCharges = r.skillCharges;
    if (r.wcount > 0) {
        P.wcount = r.wcount;
        for (int k = 0; k < 3; k++) P.wpn[k] = k < r.wcount ? r.wpn[k] : -1;
        P.wcur = r.wcur >= 0 && r.wcur < r.wcount ? r.wcur : 0;
    }
    G.levelSeed = r.seed;
    srand(r.seed);
    if (G.mode == MODE_DOOM) {
        world_gen_doom();
        doom_restore();
    } else world_gen(G.area, G.level);
    G.state = ST_PLAY;
    G.paused = false;
    G.buffPick = false;
    level_banner();
    pick_music();
    if (r.pick) {
        for (int k = 0; k < 3; k++) G.buffChoice[k] = r.pickc[k];
        G.buffPick = true;
        G.buffSel = 0;
    }
    return true;
}

void game_next_level(void) {
    if (G.mode == MODE_DOOM) {
        for (int k = 0; k < 3; k++) G.doomPrev[k] = rooms[G.doomArena[k]].biome;
        G.doomDun++;
        G.doomRoom = 0;
        G.doomChest = false;
        G.doomPace = doom_pace(G.doomDun);
        player_reset(P.hero, true);
        G.bossIdx = -1;
        seed_level();
        world_gen_doom();
        level_banner();
        pick_music();
        if (G.doomDun > SD.bestDoom) SD.bestDoom = G.doomDun;
        run_write();
        return;
    }
    G.level++;
    bool newArea = false;
    if (G.level > 4) {
        G.level = 0;
        G.area++;
        newArea = true;
        if (G.area > 2) { G.area = 2; G.level = 4; game_over(true); return; }
    }
    player_reset(P.hero, true);
    G.bossIdx = -1;
    seed_level();
    world_gen(G.area, G.level);
    level_banner();
    pick_music();
    if (newArea) buff_pick_roll();
    int depth = G.area * 5 + G.level;
    if (depth > SD.bestDepth) SD.bestDepth = depth;
    run_write();
}

void game_to_lobby(void) {
    G.mode = MODE_RUN;
    G.blessOwed = G.blessOf = 0;
    world_gen_lobby();
    player_reset(SD.hero, false);
    Vector2 c = room_center(0);
    P.pos = (Vector2){c.x, c.y + 10};
    cam = (Vector2){P.pos.x - VW / 2.f, P.pos.y - VH / 2.f};
    G.state = ST_LOBBY;
    G.paused = false;
    G.buffPick = false;
    memset(G.buffs, 0, sizeof G.buffs);
    G.bossIdx = -1;
    music_play(MU_LOBBY, 1.2f);
}

void game_over(bool won) {
    int gems = run_gems(G.mode, P.goldTotal, G.kills, G.bossKills, G.area, G.doomDun, won, buff_has(B_GEMS));
    G.gemsEarned = gems;
    SD.gems += gems;
    SD.runs++;
    if (won) SD.wins++;
    SD.kills += G.kills;
    save_write();
    run_delete();
    G.state = ST_DEAD;
    G.won = won;
    G.deathT = 0;
    G.paused = false;
    G.buffPick = false;
    if (won) music_play(MU_ENDING, 1.0f);
    else music_play(-1, 2.0f);
}

void draw_prop(Prop *pr) {
    float x = pr->pos.x, y = pr->pos.y;
    switch (pr->kind) {
    case PR_STATUE:
        spr(G_SHADOW + 2, x, y + 1, false, rgba(255, 255, 255, 90));
        spr(G_STATUE + pr->sub, x, y, false, pr->used ? rgba(170, 170, 170, 255) : WHITE);
        if (!pr->used) {
            glow_add(x, y - 10, 18, rgba(255, 230, 150, 60));
            light_add(x, y - 8, 70, rgba(255, 230, 170, 255));
            if (fmodf(gtime, 0.3f) < 0.017f) part_add(PA_EMBER, (Vector2){x + frange(-6, 6), y - frange(4, 14)}, (Vector2){0, -10}, 0.8f, 1, rgba(255, 230, 140, 255));
        }
        break;
    case PR_MERCHANT: {
        spr(G_SHADOW + 1, x, y + 1, false, rgba(255, 255, 255, 90));
        bool flip = P.pos.x < x;
        spr(G_MERCHANT, x, y - (((int)(gtime * 2)) % 2), flip, WHITE);
        spr(G_SHOPTABLE, x, y + 22, false, WHITE);
        light_add(x, y, 80, rgba(255, 230, 190, 255));
    } break;
    case PR_PORTAL: {
        float sx = x - icam.x, sy = y - icam.y;
        Color c1 = pr->sub == 0 ? rgba(110, 200, 255, 255) : pr->sub == 2 ? rgba(90, 255, 120, 255) : rgba(170, 110, 255, 255);
        for (int k = 4; k >= 0; k--) {
            float r = 6 + k * 3 + sinf(gtime * 3 + k) * 1.2f;
            DrawEllipse((int)sx, (int)sy, r, r * 0.55f, cfade(c1, 0.12f + 0.12f * (4 - k)));
        }
        for (int k = 0; k < 3; k++) {
            float a = gtime * 3 + k * 2.094f;
            DrawEllipseLines((int)sx, (int)sy, 14 + sinf(a) * 2, 8 + cosf(a) * 1, cfade(WHITE, 0.6f));
        }
        DrawEllipse((int)sx, (int)sy, 6, 3, rgba(255, 255, 255, 220));
        glow_add(x, y - 2, 30, cfade(c1, 0.5f));
        light_add(x, y, 120, c1);
        if (fmodf(gtime, 0.05f) < 0.017f) {
            float a = frange(0, 6.28f);
            part_add(PA_DOT, (Vector2){x + cosf(a) * 16, y + sinf(a) * 9}, (Vector2){-cosf(a) * 20, -sinf(a) * 12 - 10}, 0.7f, 1, c1);
        }
    } break;
    case PR_HERO: {
        bool mine = pr->sub == P.hero;
        bool near = vdist(P.pos, pr->pos) < 24;
        spr(G_PEDESTAL + (mine || near), x, y + 4, false, WHITE);
        if (mine) {
            float p = 0.5f + 0.5f * sinf(gtime * 3);
            glow_add(x, y, 12, rgba(255, 220, 120, (int)(60 + 60 * p)));
            if (fmodf(gtime + pr->sub, 0.4f) < 0.017f) part_add(PA_DOT, (Vector2){x + frange(-7, 7), y}, (Vector2){0, -14}, 0.8f, 1, rgba(255, 230, 150, 255));
            break;
        }
        int base = G_HERO_VANGUARD + pr->sub * G_HERO_VANGUARD_N;
        bool unlocked = SD.unlocked & (1u << pr->sub);
        int f = ((int)(gtime * 2 + pr->sub)) % 2;
        bool flip = P.pos.x < x;
        if (unlocked) spr(base + f, x, y, flip, WHITE);
        else {
            spr(G_HSTATUE + pr->sub, x, y, flip, WHITE);
            char b[16];
            snprintf(b, sizeof b, "%d", HDEF[pr->sub].price);
            int w = tiny_w(b, 1);
            DrawRectangle((int)(x - icam.x - w / 2.f - 8), (int)(y - icam.y + 6), w + 14, 8, rgba(30, 22, 40, 220));
            spr(G_GEM, x - w / 2.f - 3, y + 11, false, WHITE);
            tiny_num(b, (int)(x - icam.x - w / 2.f + 3), (int)(y - icam.y + 7), rgba(140, 210, 255, 255), 1);
        }
        if (near && unlocked) glow_add(x, y - 6, 14, rgba(255, 220, 120, 50));
    } break;
    case PR_DECOR: {
        bool candle = pr->sub == G_CANDLE;
        if (pr->sub == G_DOOMFIRE) {
            spr(G_SHADOW, x, y + 1, false, rgba(255, 255, 255, 70));
            spr(G_DOOMFIRE + (((int)(gtime * 7 + x)) & 1), x, y, false, WHITE);
            float fl = 0.85f + 0.15f * sinf(gtime * 10 + x);
            glow_add(x, y - 13, 9 * fl, rgba(90, 255, 120, 150));
            light_add(x, y - 12, 80 * fl, rgba(120, 255, 150, 255));
            if (fmodf(gtime + x * 0.07f, 0.25f) < 0.017f) part_add(PA_EMBER, (Vector2){x + frange(-2, 2), y - 15}, (Vector2){frange(-5, 5), -frange(14, 26)}, 0.8f, 1, rgba(150, 255, 170, 255));
            break;
        }
        if (pr->sub == G_FIREPLACE) {
            spr(G_FIREPLACE, x, y, false, WHITE);
            int f = ((int)(gtime * 9)) % 3;
            spr(G_FIRE + f, x, y - 3, false, WHITE);
            float fl = 0.85f + 0.15f * sinf(gtime * 9) * sinf(gtime * 5.3f);
            glow_add(x, y - 8, 20 * fl, rgba(255, 150, 60, 140));
            light_add(x, y + 4, 170 * fl, rgba(255, 170, 100, 255));
            if (fmodf(gtime, 0.12f) < 0.017f) part_add(PA_EMBER, (Vector2){x + frange(-6, 6), y - 8}, (Vector2){frange(-8, 8), -frange(20, 40)}, 0.9f, 1, rgba(255, 170, 60, 255));
            break;
        }
        spr(G_SHADOW, x, y + 1, false, rgba(255, 255, 255, 70));
        spr(pr->sub + (candle ? (((int)(gtime * 6 + x)) & 1) : 0), x, y, false, WHITE);
        if (candle) {
            float fl = 0.85f + 0.15f * sinf(gtime * 11 + x);
            glow_add(x, y - 9, 9 * fl, rgba(255, 200, 90, 140));
            light_add(x, y - 8, 75 * fl, rgba(255, 210, 150, 255));
        } else if (fmodf(gtime + x * 0.13f, 1.7f) < 0.02f) {
            part_add(PA_DOT, (Vector2){x + frange(-4, 4), y - frange(1, 4)}, (Vector2){0, -6}, 0.4f, 1, rgba(255, 250, 200, 255));
        }
    } break;
    case PR_CODEX: {
        spr(G_SHADOW, x, y + 1, false, rgba(255, 255, 255, 70));
        spr(G_LECTERN, x, y, false, WHITE);
        float p = 0.6f + 0.4f * sinf(gtime * 2.5f);
        glow_add(x, y - 13, 10, rgba(190, 140, 255, (int)(90 * p)));
        light_add(x, y - 10, 70, rgba(200, 160, 255, 255));
        if (fmodf(gtime, 0.35f) < 0.017f) part_add(PA_DOT, (Vector2){x + frange(-4, 4), y - 14}, (Vector2){0, -10}, 0.9f, 1, rgba(210, 170, 255, 255));
    } break;
    }
}

static void draw_fw(FloorWpn *f) {
    const WeaponDef *w = &WDEF[f->wid];
    float bob = f->z + (f->price == 0 ? sinf(f->t * 3) * 1.5f + 2 : 1);
    spr(G_SHADOW, f->pos.x, f->pos.y + 2, false, rgba(255, 255, 255, 80));
    Color rc = rarity_col(w->rar);
    const SprRect *s = &SPR[w->spr];
    float cx = f->pos.x - (s->w / 2.f - s->px), cy = f->pos.y - bob - (s->h / 2.f - s->py);
    if (w->rar >= 1) {
        Color oc = cfade(rc, 0.55f + 0.25f * sinf(gtime * 4));
        spr_solid(w->spr, cx + 1, cy, false, oc);
        spr_solid(w->spr, cx - 1, cy, false, oc);
        spr_solid(w->spr, cx, cy + 1, false, oc);
        spr_solid(w->spr, cx, cy - 1, false, oc);
    }
    spr(w->spr, cx, cy, false, WHITE);
    if (w->rar >= 3) glow_add(f->pos.x, f->pos.y - bob, 12, cfade(rc, 0.35f));
    if (f->price > 0) {
        char b[16];
        snprintf(b, sizeof b, "%d", f->price);
        int tw = tiny_w(b, 1);
        spr(G_COIN, f->pos.x - tw / 2.f - 3, f->pos.y + 11, false, WHITE);
        tiny_num(b, (int)(f->pos.x - icam.x - tw / 2.f + 2), (int)(f->pos.y + 9 - icam.y), P.gold >= f->price ? rgba(255, 230, 120, 255) : rgba(255, 110, 110, 255), 1);
    }
}

void draw_entities_range(float y0, float y1) {
    for (int i = 0; i < MAX_PROP; i++)
        if (props[i].on && props[i].pos.y >= y0 && props[i].pos.y < y1) draw_prop(&props[i]);
    for (int i = 0; i < MAX_CHEST; i++)
        if (chests[i].on && chests[i].pos.y >= y0 && chests[i].pos.y < y1) chests_draw_one(&chests[i]);
    for (int i = 0; i < MAX_FW; i++)
        if (fw[i].on && fw[i].pos.y >= y0 && fw[i].pos.y < y1) draw_fw(&fw[i]);
    for (int i = 0; i < MAX_EN; i++) {
        if (!en[i].on) continue;
        float fy = en[i].pos.y + EDEF[en[i].type].r * 0.4f + 2;
        if (fy >= y0 && fy < y1) enemy_draw(&en[i]);
    }
    if (P.pos.y >= y0 && P.pos.y < y1) {
        player_draw();
        light_add(P.pos.x, P.pos.y - 6, 120, rgba(255, 240, 220, 255));
    }
}

static void update_camera(float dt, bool snap) {
    Vector2 look = {(mouseV.x - VW / 2.f) * 0.2f, (mouseV.y - VH / 2.f) * 0.2f};
    Vector2 tgt = {P.pos.x - VW / 2.f + look.x, P.pos.y - 8 - VH / 2.f + look.y};
    if (snap) { cam = tgt; return; }
    float k = clampf(dt * 7, 0, 1);
    cam.x += (tgt.x - cam.x) * k;
    cam.y += (tgt.y - cam.y) * k;
}

static void game_update(float dt) {
    if (G.hitStop > 0) { G.hitStop -= dt; dt *= 0.15f; }
    beams_new_frame();
    player_update(dt);
    player_weapon_update(dt);
    if (G.state == ST_PLAY) world_update(dt);
    enemies_update(dt);
    allies_update(dt);
    zones_update(dt);
    warns_update(dt);
    bullets_update(dt);
    muzzles_update(dt);
    pickups_update(dt);
    fws_update(dt);
    chests_update(dt);
    for (int i = 0; i < MAX_PROP; i++)
        if (props[i].on) props[i].t += dt;
    if (G.state == ST_PLAY) {
        G.runTime += dt;
        if (P.dead && P.deadT > 1.6f) game_over(false);
    } else if (G.state == ST_LOBBY && P.dead) {
        P.dead = false;
        P.hp = P.hpMax;
    }
}


Vector2 testMove;
static short bfsPrev[MAP_H][MAP_W];
static int pathX[4096], pathY[4096], pathN, pathI;
static float pathT;

static bool walkable(int x, int y) { return x >= 0 && y >= 0 && x < MAP_W && y < MAP_H && !tsolid(x, y); }

static void plan_path(Vector2 to) {
    int sx = (int)(P.pos.x / TILE), sy = (int)(P.pos.y / TILE), tx = (int)(to.x / TILE), ty = (int)(to.y / TILE);
    static int qx[MAP_W * MAP_H], qy[MAP_W * MAP_H];
    for (int y = 0; y < MAP_H; y++) for (int x = 0; x < MAP_W; x++) bfsPrev[y][x] = -1;
    int h = 0, t = 0;
    qx[t] = sx; qy[t] = sy; t++;
    bfsPrev[sy][sx] = (short)(sy * MAP_W + sx) & 0x7fff;
    bool found = false;
    while (h < t) {
        int x = qx[h], y = qy[h]; h++;
        if (x == tx && y == ty) { found = true; break; }
        int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
        for (int k = 0; k < 4; k++) {
            int nx = x + dx[k], ny = y + dy[k];
            if (!walkable(nx, ny) || bfsPrev[ny][nx] != -1) continue;
            bfsPrev[ny][nx] = (short)k;
            qx[t] = nx; qy[t] = ny; t++;
        }
    }
    pathN = 0; pathI = 0;
    if (!found) return;
    int x = tx, y = ty, n = 0;
    while (!(x == sx && y == sy) && n < 4096) {
        pathX[n] = x; pathY[n] = y; n++;
        int k = bfsPrev[y][x];
        int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
        x -= dx[k]; y -= dy[k];
    }
    for (int i = 0; i < n; i++) { pathX[i] = pathX[n - 1 - i]; pathY[i] = pathY[n - 1 - i]; }
    pathN = n;
}

static Vector2 sim_goal(void) {
    int cr = G.curRoom;
    if (cr >= 0 && rooms[cr].state == 1) {
        Enemy *e = nearest_enemy(P.pos, 999, cr);
        if (e) {
            Vector2 away = Vector2Subtract(P.pos, e->pos);
            float d = Vector2Length(away);
            if (d < 1) away = (Vector2){1, 0}, d = 1;
            Vector2 g = Vector2Add(e->pos, Vector2Scale(away, 50 / d));
            if (solid_at(g.x, g.y)) g = e->pos;
            return g;
        }
        return room_center(cr);
    }
    for (int i = 0; i < MAX_CHEST; i++) if (chests[i].on && !chests[i].open) return chests[i].pos;
    for (int i = 0; i < G.nrooms; i++) if (rooms[i].type == R_COMBAT && rooms[i].state == 0) return room_center(i);
    if (G.mode == MODE_DOOM)
        for (int k = 0; k < 3; k++) if (rooms[G.doomArena[k]].state == 0) return room_center(G.doomArena[k]);
    if (G.bossRoom >= 0 && rooms[G.bossRoom].state == 0) return room_center(G.bossRoom);
    for (int i = 0; i < MAX_PROP; i++) if (props[i].on && props[i].kind == PR_PORTAL) return props[i].pos;
    return P.pos;
}

static void run_sim(int frames) {
    G.fade = 0; G.fadeDir = 0;
    bool doom = getenv("KS_DOOM") != NULL;
    if (doom) game_start_doom(); else game_start_run();
    G.devGod = 1;
    testFire = true;
    float dt = 1.f / 60;
    int lastLevel = -1;
    float levelClock = 0;
    for (int f = 0; f < frames; f++) {
        if (G.buffPick) buff_take(G.buffChoice[rand() % 3]);
        int lv = doom ? G.doomDun * 10 + G.doomRoom : G.area * 5 + G.level;
        if (lv != lastLevel) {
            if (doom) printf("doom %d cleared %d arena-biomes %d,%d,%d bosskills %d hp %d t=%.0fs\n", G.doomDun, G.doomRoom, rooms[G.doomArena[0]].biome, rooms[G.doomArena[1]].biome, rooms[G.doomArena[2]].biome, G.bossKills, P.hp, f * dt);
            else printf("level %d-%d biome %d rooms %d t=%.0fs kills=%d\n", G.area + 1, G.level + 1, curBiome, G.nrooms, f * dt, G.kills);
            fflush(stdout); lastLevel = lv; levelClock = 0;
        }
        levelClock += dt;
        pathT -= dt;
        Vector2 goal = sim_goal();
        if (levelClock > 240) {
            printf("STUCK on %d-%d room %d state %d wave %d/%d pend %d player(%.0f,%.0f)\n", G.area + 1, G.level + 1, G.curRoom, G.curRoom >= 0 ? rooms[G.curRoom].state : -9,
                   G.curRoom >= 0 ? rooms[G.curRoom].wave : -1, G.curRoom >= 0 ? rooms[G.curRoom].waves : -1, G.curRoom >= 0 ? rooms[G.curRoom].spawnPending : -1, P.pos.x, P.pos.y);
            for (int i = 0; i < MAX_EN; i++) if (en[i].on) printf("   en %s room %d pos(%.0f,%.0f) solid=%d spawnT=%.2f hp=%.0f d=%.0f st=%d\n", EDEF[en[i].type].name, en[i].room, en[i].pos.x, en[i].pos.y, solid_at(en[i].pos.x, en[i].pos.y), en[i].spawnT, en[i].hp, vdist(en[i].pos, P.pos), en[i].state);
            printf("   goal(%.0f,%.0f) path %d/%d weapon %s energy %d\n", goal.x, goal.y, pathI, pathN, WDEF[P.wpn[P.wcur]].name, P.energy);
            G.fadeDir = 1; G.fadeAction = 2; levelClock = 0;
        }
        if (pathT <= 0) { plan_path(goal); pathT = 0.4f; }
        Vector2 mv = {0, 0};
        if (pathI < pathN) {
            Vector2 wp = {pathX[pathI] * TILE + 8.f, pathY[pathI] * TILE + 8.f};
            if (vdist(wp, P.pos) < 6) pathI++;
            mv = Vector2Normalize(Vector2Subtract(wp, P.pos));
        }
        testMove = mv;
        Enemy *t = nearest_enemy(P.pos, 400, -1);
        mouseW = t ? t->pos : goal;
        extern bool testRelease;
        testRelease = (f % 50) == 0;
        if (P.energy < 10 && P.wcount > 1 && WDEF[P.wpn[P.wcur]].cost > 0) { P.wcur = (P.wcur + 1) % P.wcount; }
        for (int i = 0; i < MAX_CHEST; i++) if (chests[i].on && !chests[i].open && vdist(chests[i].pos, P.pos) < 18) chest_open(&chests[i]);
        FloorWpn *fwp = fw_nearest(P.pos, 18);
        if (fwp && fwp->price == 0 && rand() % 2) player_take_weapon(fwp);
        if (f % 600 == 0) skill_use();
        game_update(dt);
        parts_update(dt);
        dnums_update(dt);
        if (G.fadeDir > 0) { G.fade = 0; G.fadeDir = 0; if (G.fadeAction == 2) game_next_level(); G.fadeAction = 0; }
        if (G.state == ST_DEAD) { printf("RUN OVER won=%d at %d-%d after %.0fs kills %d\n", G.won, G.area + 1, G.level + 1, f * dt, G.kills); if (G.won) return; if (doom) game_start_doom(); else game_start_run(); G.devGod = 1; }
    }
    if (doom) {
        int fwn = 0, rar[6] = {0};
        for (int i = 0; i < MAX_FW; i++) if (fw[i].on) { fwn++; rar[WDEF[fw[i].wid].rar]++; }
        printf("sim end in doom %d cleared %d bosskills %d chests %d floor-weapons %d (r%d e%d l%d)\n", G.doomDun, G.doomRoom, G.bossKills, G.chestsOpened, fwn, rar[2], rar[3], rar[4]);
    } else printf("sim end at %d-%d kills %d\n", G.area + 1, G.level + 1, G.kills);
}

static void handle_codes(void) {
    int ch;
    while ((ch = GetCharPressed()) > 0) {
        if (ch < '0' || ch > '9') continue;
        size_t n = strlen(G.devBuf);
        if (n >= 7) { memmove(G.devBuf, G.devBuf + 1, n); n--; }
        G.devBuf[n] = (char)ch;
        G.devBuf[n + 1] = 0;
        n = strlen(G.devBuf);
        if (n >= 4 && !strcmp(G.devBuf + n - 4, "2323")) {
            G.devOpen = 1;
            G.devSel = 0;
            G.devBuf[0] = 0;
            sfx(S_levelup, 0.5f, 1.4f);
        }
    }
}

static void draw_world_scene(void) {
    gfx_begin_world();
    world_draw();
    allies_draw();
    bullets_draw();
    warns_draw_top();
    muzzles_draw();
    parts_draw(true);
    dnums_draw();
    gfx_draw_glows();
    float amb = G.state == ST_LOBBY ? 0.64f : AMBIENT[curBiome];
    Color ac = G.state == ST_LOBBY ? rgba(255, 215, 175, 255) : AMBCOL[curBiome];
    static float la = -1, lr, lg, lb;
    static int lstate = -1;
    static unsigned lseed;
    if (la < 0 || lstate != G.state || lseed != G.levelSeed) { la = amb; lr = ac.r; lg = ac.g; lb = ac.b; }
    float k = 1.f - expf(-GetFrameTime() * 3.5f);
    la += (amb - la) * k; lr += (ac.r - lr) * k; lg += (ac.g - lg) * k; lb += (ac.b - lb) * k;
    lstate = G.state;
    lseed = G.levelSeed;
    gfx_lighting(la, rgba((int)lr, (int)lg, (int)lb, 255));
}

int main(void) {
    upd_boot();
    srand(getenv("KS_SEED") ? (unsigned)atoi(getenv("KS_SEED")) : (unsigned)time(NULL));
    save_read();
    run_refresh();
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Knightshade");
    if (getenv("KS_WIN")) { int ww = 1280, wh = 720; sscanf(getenv("KS_WIN"), "%dx%d", &ww, &wh); SetWindowSize(ww, wh); }
    SetWindowMinSize(480, 270);
    SetExitKey(KEY_NULL);
    SetTargetFPS(144);
    gfx_init();
    {
        Image ic = LoadImageFromTexture(atlas);
        const SprRect *s = &SPR[G_HERO_VANGUARD];
        ImageCrop(&ic, (Rectangle){(float)s->x, (float)s->y, (float)s->w, (float)s->h});
        ImageResizeNN(&ic, 64, 64);
        ImageFormat(&ic, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        SetWindowIcon(ic);
        UnloadImage(ic);
    }
    audio_init();
    actors_init();
    upd_start();
    settings_apply();
    HideCursor();
    G.state = ST_TITLE;
    G.bossIdx = -1;
    G.fade = 1;
    G.fadeDir = -1;
    music_play(MU_TITLE, 0.5f);
    if (getenv("KS_SIM")) { run_sim(atoi(getenv("KS_SIM"))); CloseWindow(); return 0; }
    testMode = getenv("KS_TEST");
    testShot = getenv("KS_SHOT");
    testFrames = getenv("KS_FRAMES") ? atoi(getenv("KS_FRAMES")) : 90;
    if (testMode) {
        G.fade = 0; G.fadeDir = 0;
        if (!strncmp(testMode, "lobby", 5)) {
            game_to_lobby(); update_camera(0, true);
            if (strstr(testMode, "codex")) { G.codexOpen = 1; for (int i = 0; i < NWEAPON; i += 2) weapon_found(i); }
            if (strstr(testMode, "upg")) { SD.heroLv[SD.hero] = getenv("KS_LV") ? atoi(getenv("KS_LV")) : 3; player_reset(SD.hero, false); G.upgOpen = 1; G.openT = -1; }
            if (strstr(testMode, "dev")) G.devOpen = 1;
            if (getenv("KS_PXY")) { float dx = 0, dy = 0; sscanf(getenv("KS_PXY"), "%f,%f", &dx, &dy); P.pos.x += dx; P.pos.y += dy; update_camera(0, true); }
            if (strstr(testMode, "hero")) { for (int i = 0; i < MAX_PROP; i++) if (props[i].on && props[i].kind == PR_HERO && props[i].sub == 4) { P.pos = props[i].pos; P.pos.y += 12; } update_camera(0, true); }
        }
        else if (!strcmp(testMode, "bosstest")) {
            int fails = 0;
            float dt = 1.f / 60;
            static const char *ATK[8][6] = {
                {"Orb Spiral", "Heavy Rings", "Ice Stream", "Thornlings", "Root Eruption", "Thorn Bloom"},
                {"Charge", "Leap Slam", "Snow Lobs", "Charge", "Icicle Rain", "Frost Breath"},
                {"Bone Spiral", "Raise Dead", "Shadow Step", "Skull Swarm", "Grave Spikes", "Death March"},
                {"Sand Walls", "Homing Orbs", "Mirage", "Mummies", "Wrath of Ra", "Quicksand"},
                {"Belly Flop", "Acid Rain", "Slimes", "Belly Flop", "Geyser Line", "Bubble Barrage"},
                {"Fire Rings", "Meteors", "Fire Trail", "Fireballs", "Lava Fissures", "Volcanic Core"},
                {"Dashes", "Wave Fans", "Spiral Walk", "Guards", "Judgment Slams", "Iron Rain"},
                {"Lasers", "Missiles", "Bullet Wall", "Drones", "Orbital Strike", "Laser Grid"},
            };
            for (int b = 0; b < NBIOME; b++) {
                for (int st = 0; st < 6; st++) {
                    float durMax = 0, durSum = 0;
                    int hitSum = 0, warnMax = 0, bulMax = 0, runs = 4, leftover = 0, stuck = 0;
                    for (int rep = 0; rep < runs; rep++) {
                        game_start_doom();
                        G.buffPick = false;
                        G.devGod = 0;
                        int ri = G.doomArena[0];
                        rooms[ri].biome = b;
                        Vector2 c = room_center(ri);
                        P.pos = (Vector2){c.x, c.y + 70};
                        for (int f = 0; f < 70; f++) world_update(dt);
                        if (G.bossIdx < 0) { printf("bosstest %d: no boss FAIL\n", b); fails++; break; }
                        Enemy *e = &en[G.bossIdx];
                        if (st == 5) { e->hp = e->hpMax * 0.49f; enemies_update(dt); }
                        for (int i = 0; i < MAX_EN; i++) if (en[i].on && &en[i] != e) { en[i].on = false; }
                        bullets_clear(true);
                        warns_clear();
                        e->spawnT = 0;
                        e->state = 10 + st; e->t = 0; e->burstLeft = 0; e->aux[3] = 0; e->iaux[2] = 0; e->aux[1] = 0;
                        float ang = rep * 1.5708f + 0.4f, dist = rep % 2 ? 130 : 70;
                        P.pos = (Vector2){e->pos.x + cosf(ang) * dist, e->pos.y + sinf(ang) * dist};
                        if (!in_room(ri, P.pos, 20) || solid_at(P.pos.x, P.pos.y)) P.pos = (Vector2){c.x, c.y + 60};
                        P.hp = P.hpMax = 99;
                        P.armor = P.armorMax = 0;
                        P.invT = 0;
                        float done = -1;
                        for (int f = 0; f < 60 * 12; f++) {
                            int hp0 = P.hp;
                            Vector2 keep = P.pos;
                            enemies_update(dt);
                            allies_update(dt);
                            zones_update(dt);
                            warns_update(dt);
                            bullets_update(dt);
                            P.pos = keep;
                            if (P.hp < hp0) hitSum++;
                            if (P.invT > 0) P.invT -= dt;
                            int nw = warns_active(), nb = 0;
                            for (int i = 0; i < MAX_BUL; i++) nb += bul[i].on && bul[i].enemy;
                            if (nw > warnMax) warnMax = nw;
                            if (nb > bulMax) bulMax = nb;
                            if (getenv("KS_DBG") && atoi(getenv("KS_DBG")) == b * 10 + st && rep == 0 && f % 6 == 0) fprintf(stderr, "f%d st%d ia2 %d a1 %.2f bl %d pos %.0f,%.0f\n", f, e->state, e->iaux[2], e->aux[1], e->burstLeft, e->pos.x, e->pos.y);
                            if (!e->on) break;
                            if (e->state == 0) { done = f * dt; break; }
                        }
                        if (done < 0) { printf("bosstest %-14s st%d %-15s: did not finish FAIL\n", EDEF[e->type].name, st, ATK[b][st]); fails++; continue; }
                        durSum += done;
                        if (done > durMax) durMax = done;
                        if (!in_room(ri, e->pos, 4) || solid_at(e->pos.x, e->pos.y)) stuck++;
                        if (st >= 4) {
                            e->state = 10 + st; e->t = 0; e->burstLeft = 0; e->aux[3] = 0; e->iaux[2] = 0; e->aux[1] = 0;
                            for (int f = 0; f < 20; f++) { enemies_update(dt); warns_update(dt); }
                            e->hp = 1;
                            damage_enemy(e, 50, EL_NONE, false, (Vector2){0, 0}, 0);
                            leftover += warns_active();
                            for (int i = 0; i < MAX_EN; i++) leftover += en[i].on && en[i].room == ri;
                        }
                        game_over(false);
                    }
                    bool sig = st >= 4;
                    bool bad = stuck > 0 || leftover > 0 || (sig && warnMax == 0 && bulMax == 0);
                    if (bad) fails++;
                    printf("bosstest %-14s st%d %-15s: avg %.2fs max %.2fs | warns %3d | bullets %3d | stand-still hits %2d/%d%s%s%s\n",
                           EDEF[en[G.bossIdx >= 0 ? G.bossIdx : 0].type].name, st, ATK[b][st], durSum / runs, durMax, warnMax, bulMax, hitSum, runs,
                           stuck ? " | STUCK" : "", leftover ? " | LEFTOVER" : "", bad ? " FAIL" : "");
                }
            }
            printf("bosstest: %d failures\n", fails);
            exit(0);
        }
        else if (!strcmp(testMode, "yetitest")) {
            int fails = 0;
            float dt = 1.f / 60;
            int hitsNew = 0, hitsOld = 0, overl = 0, total = 0;
            for (int dy = -26; dy <= 14; dy += 4)
                for (int run = 0; run < 2; run++) {
                    game_start_doom();
                    G.buffPick = false;
                    int ri = G.doomArena[0];
                    rooms[ri].biome = 1;
                    Vector2 c = room_center(ri);
                    P.pos = (Vector2){c.x, c.y + 70};
                    for (int f = 0; f < 70; f++) world_update(dt);
                    Enemy *e = &en[G.bossIdx];
                    e->pos = (Vector2){c.x - 120, c.y};
                    P.pos = (Vector2){c.x - 40, c.y + dy};
                    P.invT = 0;
                    G.devGod = 0;
                    P.hp = P.hpMax = 99;
                    P.armor = P.armorMax = 0;
                    e->state = 10; e->t = 0; e->iaux[2] = 0; e->aux[1] = 0;
                    int hp0 = P.hp;
                    bool locked = false, overlap = false;
                    for (int f = 0; f < 120; f++) {
                        Vector2 keep = P.pos;
                        enemies_update(dt);
                        P.pos = keep;
                        if (e->iaux[2] == 2 && !locked) { locked = true; e->aux[2] = 0; }
                        if (fabsf(P.pos.x - e->pos.x) < 16 + 5 && P.pos.y - 14 < e->pos.y && P.pos.y > e->pos.y - 31) overlap = true;
                        if (e->iaux[2] != 2 && locked) break;
                        if (P.invT > 0) P.invT = 0;
                    }
                    bool hit = P.hp < hp0;
                    total++;
                    hitsNew += hit;
                    overl += overlap;
                    hitsOld += abs(dy) < 18;
                    if (overlap && !hit) { printf("yetitest dy %d: sprites overlapped but no hit FAIL\n", dy); fails++; }
                    if (!overlap && hit && run == 0) printf("yetitest dy %d: hit without visual overlap\n", dy);
                    game_over(false);
                }
            printf("yetitest: %d charges, visual overlaps %d, hits now %d (old circle would hit about %d) -> %d failures\n", total, overl, hitsNew, hitsOld, fails);
            exit(0);
        }
        else if (!strcmp(testMode, "herotest")) {
            int fails = 0;
            for (int h = 0; h < NHERO; h++) {
                for (int i = 0; i < NHERO; i++) SD.heroLv[i] = 1;
                SD.gems = 9000;
                int spent = 0, steps = 0;
                while (hero_lv(h) < HERO_MAXLV) {
                    int c = hero_up_cost(hero_lv(h)), g0 = SD.gems;
                    if (!hero_upgrade(h)) break;
                    spent += g0 - SD.gems;
                    if (g0 - SD.gems != c) fails++;
                    steps++;
                }
                bool capped = !hero_upgrade(h) && hero_lv(h) == HERO_MAXLV && SD.gems == 9000 - spent;
                SD.hero = h;
                SD.unlocked |= 1u << h;
                game_start_run();
                int hp, ar, en, cr;
                float cd;
                hero_stats(h, HERO_MAXLV, &hp, &ar, &en, &cr, &cd);
                const HeroDef *d = &HDEF[h];
                bool statsOk = P.hpMax == d->hp + 2 && P.armorMax == d->armor + 2 && P.energyMax == d->energy + 60 && P.crit == d->crit + 5 && fabsf(hero_cd() - d->skillCd * 0.85f) < 0.001f && P.hpMax == hp;
                int w0 = weapon_by_name(d->startWeapon), w8 = P.wpn[0];
                #define WGROUP(c) ((c) == WC_STAFF ? 0 : ((c) >= WC_SWORD && (c) <= WC_FIST) || (c) == WC_SPECIAL_MELEE ? 1 : 2)
                bool rareOk = w8 >= 0 && w8 == weapon_by_name(d->rareWeapon) && WDEF[w8].rar == 2 && WGROUP(WDEF[w8].cls) == WGROUP(WDEF[w0].cls);
                SD.heroLv[h] = 3;
                game_over(false);
                game_start_run();
                rareOk = rareOk && P.wpn[0] == w0;
                SD.heroLv[h] = 4;
                game_over(false);
                game_start_run();
                rareOk = rareOk && P.wpn[0] == w8;
                SD.heroLv[h] = HERO_MAXLV;
                static const char *GN[3] = {"magic", "melee", "gun"};
                save_write();
                int keep = SD.heroLv[h];
                SD.heroLv[h] = 1;
                save_read();
                bool persisted = SD.heroLv[h] == keep;
                for (int i = 0; i < NHERO; i++) SD.heroLv[i] = 1;
                SD.gems = 150;
                bool poor = !hero_upgrade(h) && hero_lv(h) == 1 && SD.gems == 150;
                bool ok = steps == HERO_MAXLV - 1 && spent == 8050 && capped && statsOk && persisted && poor && rareOk;
                printf("herotest %-9s: %d upgrades for %d gems, Lv8 HP %d armor %d energy %d crit %d%%, saved %d, broke-guard %d | %s (%s) -> Lv4 %s (%s, rare %d) -> %s\n",
                       d->name, steps, spent, P.hpMax, P.armorMax, P.energyMax, P.crit, persisted, poor, d->startWeapon, GN[WGROUP(WDEF[w0].cls)], d->rareWeapon, GN[WGROUP(WDEF[w8].cls)], WDEF[w8].rar, ok ? "OK" : "FAIL");
                if (!ok) fails++;
                game_over(false);
            }
            printf("herotest: %d failures\n", fails);
            exit(0);
        }
        else if (!strcmp(testMode, "allytest")) {
            int fails = 0;
            float dt = 1.f / 60;
            for (int trial = 0; trial < 4; trial++) {
                game_start_run();
                G.buffPick = false;
                G.devGod = 1;
                int ri = -1, best = 0;
                for (int i = 0; i < G.nrooms; i++) if (rooms[i].type == R_COMBAT && rooms[i].w * rooms[i].h > best) { best = rooms[i].w * rooms[i].h; ri = i; }
                Room *r = &rooms[ri];
                for (int y = r->y; y < r->y + r->h; y++) for (int x = r->x; x < r->x + r->w; x++) if (tile[y][x] != T_FLOOR) tile[y][x] = T_FLOOR;
                for (int i = 0; i < MAX_EN; i++) en[i].on = false;
                for (int i = 0; i < MAX_BUL; i++) bul[i].on = false;
                for (int i = 0; i < MAX_ALLY; i++) allies[i].on = false;
                r->state = 1;
                G.curRoom = ri;
                Vector2 c = room_center(ri);
                float hw = (r->w / 2 - 2) * TILE;
                P.pos = (Vector2){c.x - hw, c.y};
                int ai = ally_add(0, (Vector2){c.x + 30, c.y}, 999);
                int spawned = 0;
                for (int k = 0; k < 10; k++) {
                    int t = (trial * 10 + k * 3) % 40;
                    if (t == 5 || t == 13) t++;
                    int i = enemy_spawn(t, (Vector2){c.x + frange(60, hw), c.y + frange(-60, 60)}, ri, false);
                    if (i >= 0) { en[i].spawnT = 0; en[i].hp = en[i].hpMax = 99999; spawned++; }
                }
                int onT = 0, alive = 0;
                float firstHit = -1, destroyed = -1, back = -1;
                for (int f = 0; f < 60 * 40; f++) {
                    if (allies[ai].on) allies[ai].fireT = 99;
                    enemies_update(dt);
                    allies_update(dt);
                    zones_update(dt);
                    warns_update(dt);
                    bullets_update(dt);
                    P.hp = P.hpMax;
                    float tsec = f * dt;
                    if (f == 120) for (int i = 0; i < MAX_EN; i++) if (en[i].on && !(EDEF[en[i].type].flags & EF_MINION)) { alive++; onT += en[i].tally == ai; }
                    if (firstHit < 0 && allies[ai].on && allies[ai].hp < allies[ai].hpMax) firstHit = tsec;
                    if (destroyed < 0 && !allies[ai].on) destroyed = tsec;
                    if (destroyed >= 0 && back < 0) {
                        bool all = true;
                        for (int i = 0; i < MAX_EN; i++) if (en[i].on && en[i].tally != -1) all = false;
                        if (all) back = tsec - destroyed;
                    }
                    if (back >= 0) break;
                }
                bool ok = alive > 0 && onT * 10 >= alive * 7 && firstHit >= 0 && firstHit < 4 && destroyed > 0 && back >= 0 && back < 1.5f;
                printf("allytest %d: %d enemies, %d/%d target the turret after 2s, first hit %.1fs, destroyed %.1fs, all back on player %.2fs later -> %s\n",
                       trial, spawned, onT, alive, firstHit, destroyed, back, ok ? "OK" : "FAIL");
                if (!ok) fails++;

                for (int i = 0; i < MAX_EN; i++) en[i].on = false;
                for (int i = 0; i < MAX_BUL; i++) bul[i].on = false;
                Vector2 A = {c.x - 40, c.y}, B = {c.x + 40, c.y};
                int tx = (int)(c.x / TILE), ty = (int)(c.y / TILE);
                for (int y = ty - 2; y <= ty + 2; y++) tile[y][tx] = T_WALL;
                int tu = ally_add(0, A, 999);
                allies[tu].ang = 3.14159f;
                int ei = enemy_spawn(0, B, ri, false);
                en[ei].spawnT = 0;
                en[ei].freezeT = 999;
                en[ei].hp = en[ei].hpMax = 99999;
                int shotsHidden = 0, shotsSeen = 0;
                float angHidden = 0;
                for (int f = 0; f < 60; f++) {
                    allies_update(dt);
                    for (int i = 0; i < MAX_BUL; i++) if (bul[i].on && !bul[i].enemy) { shotsHidden++; bul[i].on = false; }
                    angHidden = fmaxf(angHidden, fabsf(remainderf(allies[tu].ang - 3.14159f, 6.2832f)));
                }
                for (int y = ty - 2; y <= ty + 2; y++) tile[y][tx] = T_FLOOR;
                for (int f = 0; f < 40; f++) {
                    allies_update(dt);
                    for (int i = 0; i < MAX_BUL; i++) if (bul[i].on && !bul[i].enemy) { shotsSeen++; bul[i].on = false; }
                }
                float aimErr = fabsf(remainderf(allies[tu].ang - angle_to(A, B), 6.2832f));
                bool ok2 = shotsHidden == 0 && angHidden < 0.01f && shotsSeen > 0 && aimErr < 0.1f;
                printf("allytest %d: turret behind wall turned %.3f rad, fired %d | in the open aim error %.3f rad, fired %d -> %s\n", trial, angHidden, shotsHidden, aimErr, shotsSeen, ok2 ? "OK" : "FAIL");
                if (!ok2) fails++;
                game_over(false);
            }
            game_start_doom();
            G.buffPick = false;
            G.devGod = 1;
            int a0 = G.doomArena[0];
            Vector2 c = room_center(a0);
            P.pos = (Vector2){c.x, c.y + 70};
            for (int f = 0; f < 70; f++) world_update(dt);
            int bi = G.bossIdx;
            P.pos = (Vector2){c.x - (rooms[a0].w / 2 - 2) * TILE, c.y + (rooms[a0].h / 2 - 2) * TILE};
            int tb = ally_add(0, (Vector2){en[bi].pos.x + 50, en[bi].pos.y}, 999);
            for (int f = 0; f < 90; f++) { allies[tb].fireT = 99; enemies_update(dt); allies_update(dt); bullets_update(dt); P.hp = P.hpMax; }
            bool bok = en[bi].on && (en[bi].tally == tb || !allies[tb].on || allies[tb].hp < allies[tb].hpMax);
            printf("allytest boss %s: targets turret %d, turret hp %d/%d -> %s\n", EDEF[en[bi].type].name, en[bi].tally == tb, allies[tb].hp, allies[tb].hpMax, bok ? "OK" : "FAIL");
            if (!bok) fails++;
            printf("allytest: %d failures\n", fails);
            exit(0);
        }
        else if (!strcmp(testMode, "enragetest")) {
            int fails = 0;
            for (int b = 0; b < NBIOME; b++) {
                game_start_doom();
                G.buffPick = false;
                G.devGod = 1;
                if (b & 1) P.energyMax += 100;
                int ri = G.doomArena[0];
                rooms[ri].biome = b;
                Vector2 c = room_center(ri);
                P.pos = (Vector2){c.x, c.y + 70};
                for (int f = 0; f < 70; f++) world_update(1.f / 60);
                if (G.bossIdx < 0) { printf("enragetest %d: no boss FAIL\n", b); fails++; continue; }
                Enemy *e = &en[G.bossIdx];
                int n0 = 0, v0 = 0, n1 = 0, v1 = 0, later = 0;
                for (int i = 0; i < MAX_PICK; i++) if (pick[i].on && pick[i].kind == PK_ENERGY) { n0++; v0 += pick[i].val; }
                P.pos = (Vector2){c.x - (rooms[ri].w / 2 - 2) * TILE, c.y - (rooms[ri].h / 2 - 2) * TILE};
                e->hp = e->hpMax * 0.49f;
                enemies_update(1.f / 60);
                for (int i = 0; i < MAX_PICK; i++) if (pick[i].on && pick[i].kind == PK_ENERGY) { n1++; v1 += pick[i].val; }
                Vector2 bp = e->pos;
                for (int f = 0; f < 120; f++) { pickups_update(1.f / 60); if (f % 30 == 0) e->hp = e->hpMax * (0.45f - f * 0.001f); enemies_update(1.f / 60); }
                float sum = 0, mx = 0;
                int inRoom = 0, vl = 0;
                for (int i = 0; i < MAX_PICK; i++)
                    if (pick[i].on && pick[i].kind == PK_ENERGY) {
                        later++;
                        vl += pick[i].val;
                        float d = vdist(pick[i].pos, bp);
                        sum += d;
                        if (d > mx) mx = d;
                        inRoom += room_of(pick[i].pos) == ri && !solid_at(pick[i].pos.x, pick[i].pos.y);
                    }
                int ph = e->phase, etype = e->type;
                for (int t = 0; t < 40; t++)
                    if ((EDEF[t].flags & EF_SPLIT) && !(EDEF[t].flags & EF_MINION)) {
                        for (int k = 0; k < 3; k++) enemy_spawn(t, (Vector2){e->pos.x + 30 * (k - 1), e->pos.y + 30}, ri, false);
                        break;
                    }
                e->hp = 0;
                kill_enemy(e);
                int alive = 0;
                for (int i = 0; i < MAX_EN; i++) alive += en[i].on && en[i].room == ri;
                int vd = 0;
                for (int i = 0; i < MAX_PICK; i++) if (pick[i].on && pick[i].kind == PK_ENERGY) vd += pick[i].val;
                vd -= vl;
                bool ok = v1 - v0 >= P.energyMax && inRoom == later && ph == 1 && sum / (later ? later : 1) > 35 && vd >= P.energyMax && !alive;
                printf("enragetest %-14s: max energy %d | enrage drops %d orbs = %d energy, spread avg %.0fpx max %.0fpx, %d/%d in-room | death drops %d energy, %d left alive -> %s\n",
                       EDEF[etype].name, P.energyMax, n1 - n0, v1 - v0, sum / (later ? later : 1), mx, inRoom, later, vd, alive, ok ? "OK" : "FAIL");
                if (!ok) fails++;
                game_over(false);
            }
            printf("enragetest: %d failures\n", fails);
            exit(0);
        }
        else if (!strcmp(testMode, "doomtest")) {
            int fails = 0;
            for (int dn = 1; dn <= 9; dn += 4) {
                int cnt[6] = {0}, dupes = 0, withLeg = 0, N = 20000;
                for (int t = 0; t < N; t++) {
                    int got[4];
                    bool leg = false;
                    for (int k = 0; k < 4; k++) {
                        got[k] = roll_weapon_doom(dn, got, k);
                        cnt[WDEF[got[k]].rar]++;
                        leg |= WDEF[got[k]].rar == 4;
                        for (int j = 0; j < k; j++) dupes += got[j] == got[k];
                    }
                    withLeg += leg;
                }
                float tot = N * 4.f;
                printf("doomtest loot dungeon %d: rare %.1f%% epic %.1f%% legendary %.1f%% | off-range %d dupes %d | chests with a legendary %.1f%%\n", dn,
                       cnt[2] * 100 / tot, cnt[3] * 100 / tot, cnt[4] * 100 / tot, cnt[0] + cnt[1] + cnt[5], dupes, withLeg * 100.f / N);
                if (cnt[0] + cnt[1] + cnt[5] || dupes || cnt[2] < cnt[3] || cnt[3] < cnt[4]) fails++;
            }
            int repeats = 0, hopsDone = 0;
            for (int trial = 0; trial < 10; trial++) {
                SD.hero = trial % 3;
                game_start_doom();
                buff_take(G.buffChoice[0]);
                G.devGod = 1;
                int hops = trial < 4 ? 0 : trial < 8 ? 1 : 3, clear = trial % 4;
                bool openChest = trial % 2 == 0;
                int pendingMode = trial == 3 ? 1 : trial == 7 ? 2 : 0;
                for (int h = 0; h <= hops; h++) {
                    int want = h < hops ? 3 : clear;
                    for (int k = 0; k < want; k++) {
                        int ri = G.doomArena[k];
                        Vector2 c = room_center(ri);
                        P.pos = (Vector2){c.x, c.y + 60};
                        for (int f = 0; f < 90; f++) world_update(1.f / 60);
                        if (G.bossIdx < 0) { printf("doomtest %d: boss did not spawn in arena %d FAIL\n", trial, k); fails++; break; }
                        Enemy *e = &en[G.bossIdx];
                        int bt = boss_type_for(rooms[ri].biome);
                        float want_hp = EDEF[bt].hp * powf(1.35f, (float)(G.doomDun - 1));
                        bool bok = e->type == bt && fabsf(e->hpMax - want_hp) < 1 && rooms[ri].state == 1 && curBiome == rooms[ri].biome && G.area == biome_area(rooms[ri].biome);
                        e->hp = 0;
                        kill_enemy(e);
                        int dc = 0;
                        for (int i = 0; i < MAX_CHEST; i++) dc += chests[i].on && chests[i].kind == CH_DOOM && !chests[i].open;
                        bok = bok && G.doomRoom == k + 1 && G.doomChest && dc == 1 && rooms[ri].state == 2 && G.blessOwed == (k == 2 ? 2 : 0);
                        if (!bok) { printf("doomtest %d: arena %d kill/reward state wrong (doomRoom %d chest %d dc %d bless %d) FAIL\n", trial, k, G.doomRoom, G.doomChest, dc, G.blessOwed); fails++; }
                        if (openChest || k < want - 1 || h < hops) {
                            int before = 0, after = 0;
                            for (int i = 0; i < MAX_FW; i++) before += fw[i].on;
                            for (int i = 0; i < MAX_CHEST; i++) if (chests[i].on && chests[i].kind == CH_DOOM && !chests[i].open) chest_open(&chests[i]);
                            for (int i = 0; i < MAX_FW; i++) after += fw[i].on;
                            if (after - before != 4 || G.doomChest) { printf("doomtest %d: chest gave %d weapons FAIL\n", trial, after - before); fails++; }
                        }
                        bool lastOfRun = h == hops && k == want - 1;
                        if (k == 2 && !(lastOfRun && pendingMode)) {
                            int nb0 = 0, nb1 = 0;
                            for (int b = 0; b < NBUFF; b++) nb0 += G.buffs[b] > 0;
                            int f = 0;
                            while (!G.buffPick && f++ < 200) world_update(1.f / 60);
                            bool p1 = G.buffPick && G.blessOwed == 1 && G.blessOf == 2 && f > 80;
                            buff_take(G.buffChoice[2]);
                            bool p2 = G.buffPick && G.blessOwed == 0 && G.blessOf == 2;
                            buff_take(G.buffChoice[0]);
                            for (int b = 0; b < NBUFF; b++) nb1 += G.buffs[b] > 0;
                            if (!p1 || !p2 || G.buffPick || G.blessOf != 0 || nb1 - nb0 != 2) { printf("doomtest %d: double blessing wrong (p1 %d p2 %d after %d frames, +%d buffs) FAIL\n", trial, p1, p2, f, nb1 - nb0); fails++; }
                        }
                        if (lastOfRun && pendingMode == 2) {
                            int f = 0;
                            while (!G.buffPick && f++ < 200) world_update(1.f / 60);
                        }
                    }
                    if (h < hops) {
                        bool portal = false;
                        for (int i = 0; i < MAX_PROP; i++) portal |= props[i].on && props[i].kind == PR_PORTAL && props[i].room == G.doomArena[2];
                        if (!portal) { printf("doomtest %d: no exit portal after arena 3 FAIL\n", trial); fails++; }
                        int prev[3];
                        for (int k = 0; k < 3; k++) prev[k] = rooms[G.doomArena[k]].biome;
                        game_next_level();
                        hopsDone++;
                        for (int k = 0; k < 3; k++) repeats += rooms[G.doomArena[k]].biome == prev[k];
                        if (G.buffPick) { printf("doomtest %d: unexpected blessing at dungeon start FAIL\n", trial); fails++; buff_take(G.buffChoice[1]); }
                    }
                }
                bool biomesOk = rooms[G.doomArena[0]].biome <= 1 && rooms[G.doomArena[1]].biome >= 2 && rooms[G.doomArena[1]].biome <= 4 && rooms[G.doomArena[2]].biome >= 5;
                for (int k = 0; k < 3; k++) {
                    Room *r = &rooms[G.doomArena[k]];
                    for (int y = r->y; y < r->y + r->h; y++) for (int x = r->x; x < r->x + r->w; x++) if (tbio_at(x, y) != r->biome) biomesOk = false;
                }
                P.hp = P.hpMax - 1;
                P.gold += 33;
                run_write();
                unsigned hsh = 2166136261u;
                for (int y = 0; y < MAP_H; y++) for (int x = 0; x < MAP_W; x++) { hsh ^= tile[y][x] * 31u + troom[y][x] * 7u + tbio_at(x, y) * 131u; hsh *= 16777619u; }
                Player p0 = P; Game g0 = G;
                int expectRoom = g0.doomRoom > 0 ? g0.doomArena[g0.doomRoom - 1] : g0.startRoom;
                game_to_lobby();
                G.state = ST_TITLE;
                bool ok = game_continue_run();
                unsigned h2 = 2166136261u;
                for (int y = 0; y < MAP_H; y++) for (int x = 0; x < MAP_W; x++) { h2 ^= tile[y][x] * 31u + troom[y][x] * 7u + tbio_at(x, y) * 131u; h2 *= 16777619u; }
                int dc = 0, portals = 0;
                for (int i = 0; i < MAX_CHEST; i++) dc += chests[i].on && chests[i].kind == CH_DOOM && !chests[i].open;
                for (int i = 0; i < MAX_PROP; i++) portals += props[i].on && props[i].kind == PR_PORTAL;
                int cleared = 0;
                for (int k = 0; k < 3; k++) cleared += rooms[G.doomArena[k]].state == 2;
                bool pickSame = G.buffPick == g0.buffPick && (!G.buffPick || !memcmp(G.buffChoice, g0.buffChoice, sizeof G.buffChoice));
                bool blessSame = G.blessOwed == g0.blessOwed && G.blessOf == g0.blessOf && !memcmp(G.doomPrev, g0.doomPrev, sizeof G.doomPrev);
                bool same = ok && G.mode == MODE_DOOM && h2 == hsh && G.doomDun == g0.doomDun && G.doomRoom == g0.doomRoom && G.doomChest == g0.doomChest &&
                            dc == (g0.doomChest ? 1 : 0) && portals == (g0.doomRoom == 3) && cleared == g0.doomRoom && room_of(P.pos) == expectRoom &&
                            P.hp == p0.hp && P.gold == p0.gold && P.wcount == p0.wcount && G.bossKills == g0.bossKills && !memcmp(G.buffs, g0.buffs, sizeof G.buffs) && biomesOk && pickSame && blessSame;
                if (pendingMode == 1) {
                    int f = 0;
                    while (!G.buffPick && f++ < 100) world_update(1.f / 60);
                    same = same && G.buffPick && G.blessOwed == 1;
                }
                printf("doomtest %d: dungeon %d cleared %d chest %d bless-owed %d pick-open %d | map-same %d biomes-ok %d portal %d room-ok %d pick/bless-same %d/%d -> %s   [%s]\n", trial, G.doomDun, G.doomRoom, G.doomChest,
                       g0.blessOwed, g0.buffPick, h2 == hsh, biomesOk, portals, room_of(P.pos) == expectRoom, pickSame, blessSame, same ? "OK" : "FAIL", runLabel);
                if (!same) fails++;
                game_over(false);
                if (runSaved) { printf("doomtest %d: save not deleted on death FAIL\n", trial); fails++; }
            }
            printf("doomtest: boss repeats across %d dungeon transitions: %d\n", hopsDone, repeats);
            if (repeats) fails++;
            for (int d = 1; d <= 8; d++) printf("  dungeon %d: guardian HP x%.2f, speed x%.2f\n", d, powf(1.35f, (float)(d - 1)), fminf(1.f + 0.1f * (d - 1), 1.6f));
            printf("doomtest: %d failures, best doom %d\n", fails, SD.bestDoom);
            exit(0);
        }
        else if (!strcmp(testMode, "runtest")) {
            int fails = 0;
            for (int trial = 0; trial < 4; trial++) {
                SD.hero = trial % 3;
                game_start_run();
                buff_take(G.buffChoice[0]);
                for (int k = 0; k < 2 + trial * 3; k++) {
                    P.gold += 17 * (k + 1); P.goldTotal += 17 * (k + 1); G.kills += 5;
                    if (k == 1) { P.wpn[1] = weapon_by_name("Katana"); P.wcount = 2; P.wcur = 1; }
                    if (k == 3) { buff_take(B_THIRDHAND); P.wpn[2] = weapon_by_name("Pumpkin Cannon"); P.wcount = 3; }
                    if (G.buffPick) buff_take(G.buffChoice[1]);
                    P.hp = P.hpMax - 1;
                    game_next_level();
                }
                bool pickPending = G.buffPick;
                unsigned h = 2166136261u;
                for (int y = 0; y < MAP_H; y++) for (int x = 0; x < MAP_W; x++) { h ^= tile[y][x] * 31u + troom[y][x] * 7u; h *= 16777619u; }
                Player p0 = P; Game g0 = G;
                game_to_lobby();
                player_reset(4, false);
                srand(999); G.biome[0] = 1; world_gen(0, 0);
                G.state = ST_TITLE;
                bool ok = game_continue_run();
                unsigned h2 = 2166136261u;
                for (int y = 0; y < MAP_H; y++) for (int x = 0; x < MAP_W; x++) { h2 ^= tile[y][x] * 31u + troom[y][x] * 7u; h2 *= 16777619u; }
                bool same = ok && h == h2 && G.area == g0.area && G.level == g0.level && P.hero == p0.hero && P.hp == p0.hp && P.hpMax == p0.hpMax &&
                            P.armorMax == p0.armorMax && P.energyMax == p0.energyMax && P.gold == p0.gold && P.goldTotal == p0.goldTotal &&
                            P.wcount == p0.wcount && P.wcur == p0.wcur && !memcmp(G.buffs, g0.buffs, sizeof G.buffs) && G.kills == g0.kills &&
                            G.biome[2] == g0.biome[2] && G.buffPick == pickPending;
                for (int k = 0; k < P.wcount; k++) if (P.wpn[k] != p0.wpn[k]) same = false;
                printf("runtest %d: floor %d-%d hero %s weapons %d buffs-ok %d map-same %d pick %d -> %s\n", trial, G.area + 1, G.level + 1, HDEF[P.hero].name,
                       P.wcount, !memcmp(G.buffs, g0.buffs, sizeof G.buffs), h == h2, G.buffPick, same ? "OK" : "FAIL");
                if (!same) fails++;
                game_over(false);
                RunSave rs;
                if (run_read(&rs) || runSaved) { printf("runtest %d: save not deleted on death FAIL\n", trial); fails++; }
            }
            printf("runtest: %d failures\n", fails);
            exit(0);
        }
        else if (!strcmp(testMode, "aimtest")) {
            extern int enemyShotCount;
            int fails = 0;
            int types[40];
            for (int k = 0; k < 40; k++) types[k] = k;
            for (int ti = 0; ti < 40; ti++) {
                game_start_run(); G.buffPick = false; G.devGod = 1;
                int ri = -1;
                for (int i = 0; i < G.nrooms; i++) if (rooms[i].type == R_COMBAT && rooms[i].w >= 15 && rooms[i].h >= 13) { ri = i; break; }
                if (ri < 0) { printf("aimtest: no room\n"); continue; }
                Room *r = &rooms[ri];
                for (int y = r->y; y < r->y + r->h; y++) for (int x = r->x; x < r->x + r->w; x++) if (tile[y][x] != T_WALL) { tile[y][x] = T_FLOOR; door[y][x] = 0; }
                int cx = r->x + r->w / 2, cy = r->y + r->h / 2;
                for (int y = cy - 3; y <= cy + 3; y++) tile[y][cx] = T_BLOCK;
                for (int i = 0; i < MAX_EN; i++) en[i].on = false;
                G.curRoom = ri; r->state = 1; G.state = ST_PLAY;
                Vector2 epos = {(cx + 3) * TILE + 8.f, cy * TILE + 8.f};
                int ei = enemy_spawn(types[ti], epos, ri, false);
                Enemy *e = &en[ei]; e->spawnT = 0;
                float dt = 1.f / 60;
                P.pos = (Vector2){(cx - 3) * TILE + 8.f, (cy - 1) * TILE + 8.f};
                for (int f = 0; f < 120; f++) { enemies_update(dt); bullets_update(dt); e->pos = epos; }
                int shotsHid = enemyShotCount, movShots = 0;
                for (int f = 0; f < 240; f++) {
                    P.pos = (Vector2){(cx - 3) * TILE + 8.f, (cy + 2.f * sinf(f * 0.05f)) * TILE + 8.f};
                    enemies_update(dt); bullets_update(dt); e->pos = epos;
                }
                movShots = enemyShotCount - shotsHid;
                e->rootT = 99;
                for (int f = 0; f < 90; f++) { enemies_update(dt); bullets_update(dt); e->pos = epos; e->rootT = 99; }
                float aim0 = e->aim; int shots0 = enemyShotCount; float maxDrift = 0;
                for (int f = 0; f < 240; f++) {
                    P.pos = (Vector2){(cx - 3) * TILE + 8.f, (cy + 2.f * sinf(f * 0.05f)) * TILE + 8.f};
                    enemies_update(dt); bullets_update(dt); e->pos = epos; e->rootT = 99;
                    maxDrift = fmaxf(maxDrift, fabsf(remainderf(e->aim - aim0, 6.2832f)));
                }
                int hiddenShots = enemyShotCount - shots0 + movShots;
                e->rootT = 0;
                P.pos = (Vector2){(cx + 7) * TILE + 8.f, (cy - 2) * TILE + 8.f};
                int shots1 = enemyShotCount; bool saw = false; float err = 9;
                for (int f = 0; f < 240; f++) { enemies_update(dt); bullets_update(dt); e->pos = epos; if (e->sees) saw = true; }
                err = fabsf(remainderf(e->aim - angle_to(enemy_hand_pub(e), P.pos), 6.2832f));
                int openShots = enemyShotCount - shots1;
                bool ok = maxDrift < 0.05f && hiddenShots == 0 && saw;
                if (!ok) fails++;
                printf("aimtest %-16s ai=%d hidden: drift=%.3f shots=%d | open: sees=%d shots=%d aimErr=%.2f %s\n", EDEF[e->type].name, EDEF[e->type].ai, maxDrift, hiddenShots, saw, openShots, err, ok ? "OK" : "FAIL");
            }
            printf("aimtest: %d failures\n", fails);
            exit(0);
        }
        else if (!strcmp(testMode, "lostest")) {
            int bad = 0, blocked = 0, total = 0, falseClear = 0;
            for (int lv = 0; lv < 6; lv++) {
                G.area = lv / 2; G.biome[G.area] = lv; G.level = lv % 4; world_gen(G.area, G.level);
                for (int k = 0; k < 40000; k++) {
                    Room *r = &rooms[rand() % G.nrooms];
                    Vector2 a = {(r->x + frand() * r->w) * TILE, (r->y + frand() * r->h) * TILE}, b = {(r->x + frand() * r->w) * TILE, (r->y + frand() * r->h) * TILE};
                    if (solid_at(a.x, a.y) || solid_at(b.x, b.y)) continue;
                    total++;
                    bool fast = line_clear(a, b), fine = true;
                    float d = vdist(a, b); int n = (int)(d / 0.2f) + 1;
                    int ta = (int)floorf(a.x / TILE) + (int)floorf(a.y / TILE) * 1000, tb = (int)floorf(b.x / TILE) + (int)floorf(b.y / TILE) * 1000;
                    for (int i = 1; i < n && fine; i++) {
                        float t = (float)i / n, x = a.x + (b.x - a.x) * t, y = a.y + (b.y - a.y) * t;
                        int tt = (int)floorf(x / TILE) + (int)floorf(y / TILE) * 1000;
                        if (tt != ta && tt != tb && solid_at(x, y)) fine = false;
                    }
                    if (!fine) blocked++;
                    if (fast != fine) { bad++; if (fast && !fine) falseClear++; }
                }
            }
            printf("lostest: %d segments, %d blocked, %d mismatches (%d false-clear)\n", total, blocked, bad, falseClear);
            exit(0);
        }
        else if (!strncmp(testMode, "doom", 4) && strcmp(testMode, "doomtest")) {
            int dn = 1, cl = 0;
            sscanf(testMode, "doom:%d:%d", &dn, &cl);
            game_start_doom();
            G.buffPick = false;
            G.devGod = 1;
            if (dn != 1 || cl > 0) {
                G.doomDun = dn;
                G.doomRoom = cl;
                G.doomChest = cl > 0;
                G.doomPace = fminf(1.f + 0.1f * (dn - 1), 1.6f);
                srand(G.levelSeed);
                world_gen_doom();
                doom_restore();
            }
            if (getenv("KS_BOSS")) {
                int want = atoi(getenv("KS_BOSS")), k = want <= 1 ? 0 : want <= 4 ? 1 : 2;
                for (unsigned sd = 1; sd < 400; sd++) {
                    G.levelSeed = sd * 7919u;
                    srand(G.levelSeed);
                    G.doomRoom = k;
                    world_gen_doom();
                    if (rooms[G.doomArena[k]].biome == want) break;
                }
                doom_restore();
                Vector2 c = room_center(G.doomArena[k]);
                P.pos = (Vector2){c.x, c.y + 70};
            }
            if (strstr(testMode, "open")) for (int i = 0; i < MAX_CHEST; i++) if (chests[i].on && chests[i].kind == CH_DOOM) chest_open(&chests[i]);
            if (strstr(testMode, "near")) { Vector2 c = room_center(G.doomArena[0]); P.pos = (Vector2){c.x, c.y + 70}; }
            if (strstr(testMode, "corr")) {
                int k = cl > 0 && cl < 3 ? cl : 1;
                Vector2 a0 = room_center(G.doomArena[k - 1]), a1 = room_center(G.doomArena[k]);
                P.pos = (Vector2){(a0.x + a1.x) / 2, (a0.y + a1.y) / 2};
            }
            if (strstr(testMode, "save")) run_write();
            if (strstr(testMode, "dead")) { G.kills = 12; P.goldTotal = 260; G.bossKills = 4; game_over(false); G.deathT = 3; }
            if (strstr(testMode, "pause")) G.paused = true;
            if (getenv("KS_PXY")) { float dx = 0, dy = 0; sscanf(getenv("KS_PXY"), "%f,%f", &dx, &dy); P.pos.x += dx; P.pos.y += dy; }
            P.invT = 0;
            if (strstr(testMode, "fire")) testFire = true;
            update_camera(0, true);
        }
        else if (!strncmp(testMode, "play", 4)) {
            int bi = 0, lv = 0;
            sscanf(testMode, "play:%d:%d", &bi, &lv);
            game_start_run();
            G.buffPick = false;
            G.area = bi <= 1 ? 0 : bi <= 4 ? 1 : 2;
            G.biome[G.area] = bi;
            G.level = lv;
            world_gen(G.area, G.level);
            G.devGod = 1;
            int target = -1;
            for (int i = 0; i < G.nrooms; i++) if (rooms[i].type == (lv == 4 ? R_BOSS : R_COMBAT)) { target = i; break; }
            if (target >= 0) P.pos = room_center(target);
            if (getenv("KS_ROOM") && *getenv("KS_ROOM")) {
                int rt = atoi(getenv("KS_ROOM"));
                for (int i = 0; i < G.nrooms; i++) if (rooms[i].type == rt) { P.pos = room_center(i); P.pos.y += 34; break; }
            }
            if (getenv("KS_WEAPON") && *getenv("KS_WEAPON")) { P.wpn[0] = weapon_by_name(getenv("KS_WEAPON")); P.energy = P.energyMax = 9999; }
            if (getenv("KS_PROJGRID")) {
                int n = 0;
                for (int i = 0; i < NWEAPON; i++) {
                    if (WDEF[i].pspr <= 0) continue;
                    Vector2 q = {P.pos.x - 150 + (n % 4) * 80, P.pos.y - 70 + (n / 4) * 14};
                    Bullet *b = bullet_add(false, PJ_ARROW, q, 0, 0.001f, 1, WHITE);
                    if (b) { b->pspr = WDEF[i].pspr; b->life = b->maxLife = 999; b->flags = WF_PIERCE; }
                    n++;
                }
            }
            P.invT = 0;
            if (strstr(testMode, "fire")) testFire = true;
            if (strstr(testMode, "buff")) buff_pick_roll();
            if (strstr(testMode, "pause")) G.paused = true;
            if (strstr(testMode, "dead")) { G.kills = 57; P.goldTotal = 340; game_over(false); G.deathT = 3; }
            if (strstr(testMode, "loot")) {
                for (int k = 0; k < 6; k++) fw_drop(roll_weapon(2, 1), (Vector2){P.pos.x - 50 + k * 20, P.pos.y + 30}, k == 2 ? 40 : 0);
                coins_burst(P.pos, 10);
                chest_add(CH_WEAPON, (Vector2){P.pos.x - 40, P.pos.y - 30}, G.curRoom);
                chest_add(CH_BOSS, (Vector2){P.pos.x + 40, P.pos.y - 30}, G.curRoom);
            }
            update_camera(0, true);
        }
    }
    while (!WindowShouldClose() && !quitReq) {
        if (testMode) {
            testFrame++;
            if (strstr(testMode, "clean")) { G.bannerT = 0; G.msgT = 0; }
            if (strstr(testMode, "enrage") && G.bossIdx >= 0 && en[G.bossIdx].phase == 0) en[G.bossIdx].hp = en[G.bossIdx].hpMax * 0.49f;
            if (getenv("KS_ATK") && G.bossIdx >= 0 && en[G.bossIdx].on) {
                static int atkPhase = 0;
                Enemy *e = &en[G.bossIdx];
                int st = atoi(getenv("KS_ATK"));
                float at = getenv("KS_ATKT") ? (float)atof(getenv("KS_ATKT")) : 0.5f;
                if (atkPhase == 0 && e->spawnT <= 0 && (st < 5 || e->phase == 1)) {
                    e->state = 10 + st; e->t = 0; e->burstLeft = 0; e->aux[3] = 0; e->iaux[2] = 0; e->aux[1] = 0;
                    atkPhase = 1;
                } else if (atkPhase == 1 && e->state == 10 + st && e->t >= at) {
                    if (testShot) TakeScreenshot(testShot);
                    break;
                } else if (atkPhase == 1 && e->state != 10 + st) {
                    fprintf(stderr, "attack ended before %.2fs\n", at);
                    if (testShot) TakeScreenshot(testShot);
                    break;
                }
            }
            static bool hidDone = false;
            bool anyReady = false;
            for (int i = 0; i < MAX_EN; i++) if (en[i].on && en[i].room == G.curRoom && en[i].spawnT <= 0 && !(EDEF[en[i].type].flags & (EF_BOSS | EF_DUMMY))) anyReady = true;
            if (getenv("KS_HIDE") && !hidDone && testFrame >= 60 && anyReady) {
                hidDone = true;
                fprintf(stderr, "staged at frame %d\n", testFrame);
                Room *r = &rooms[G.curRoom];
                for (int y = r->y + 1; y < r->y + r->h - 1; y++)
                    for (int x = r->x + 3; x < r->x + r->w - 3; x++)
                        if (tile[y][x] != T_FLOOR && tile[y][x] != T_WALL && tile[y][x + 1] == T_FLOOR && tile[y][x - 1] == T_FLOOR && tile[y][x - 2] == T_FLOOR && tile[y][x + 2] == T_FLOOR) {
                            P.pos = (Vector2){x * TILE - 14.f, y * TILE + 8.f};
                            for (int i = 0; i < MAX_EN; i++)
                                if (en[i].on && en[i].room == G.curRoom && !(EDEF[en[i].type].flags & (EF_BOSS | EF_DUMMY))) { en[i].pos = (Vector2){x * TILE + 30.f, y * TILE + 8.f}; en[i].seenT = 3; en[i].sees = false; break; }
                            y = 9999; break;
                        }
                update_camera(0, true);
            }
            if (testFire) {
                Enemy *t = nearest_enemy(P.pos, 400, -1);
                if (t) mouseW = t->pos;
            }
            if (getenv("KS_WALK") && G.state == ST_PLAY) {
                static float wt = 0; wt += 0.035f;
                Vector2 np = {P.pos.x + cosf(wt) * 1.1f, P.pos.y + sinf(wt) * 1.1f};
                if (box_free(np.x, np.y, 5, false)) P.pos = np;
            }
            if (getenv("KS_SHOTS")) {
                char buf[256]; snprintf(buf, sizeof buf, ",%s,", getenv("KS_SHOTS"));
                char key[16]; snprintf(key, sizeof key, ",%d,", testFrame);
                if (strstr(buf, key)) TakeScreenshot(TextFormat("shot_%04d.png", testFrame));
            }
            if (testFrame == testFrames && testShot) { TakeScreenshot(testShot); if (getenv("KS_DBG")) fprintf(stderr, "P %.1f %.1f inv %.2f hf %.2f dodge %.2f dead %d vel %.1f\n", P.pos.x, P.pos.y, P.invT, P.hurtFlash, P.dodgeT, P.dead, Vector2Length(P.vel)); }
            if (testFrame > testFrames) break;
        }
        float dt = GetFrameTime();
        if (dt > 1.f / 30) dt = 1.f / 30;
        gtime += dt;
        gfx_resize();
        Vector2 m = GetMousePosition();
        mouseV = (Vector2){m.x / VSCALE, m.y / VSCALE};
        if (!testFire) mouseW = (Vector2){floorf(cam.x) + mouseV.x, floorf(cam.y) + mouseV.y};
        else { Enemy *t = nearest_enemy(P.pos, 400, -1); mouseW = t ? t->pos : (Vector2){P.pos.x + 40, P.pos.y}; mouseV = (Vector2){mouseW.x - floorf(cam.x), mouseW.y - floorf(cam.y)}; }
        if (IsKeyPressed(KEY_F11)) { SV.fullscreen = !SV.fullscreen; settings_apply(); save_write(); }
        music_update(dt);
        if (G.bannerT > 0) G.bannerT -= dt;
        if (G.msgT > 0) G.msgT -= dt;
        if (G.flashT > 0) G.flashT -= dt;
        G.shake *= powf(0.002f, dt);
        if (G.shake < 0.05f) G.shake = 0;
        if (G.fadeAction == 99) break;
        // fade transitions
        if (G.fadeDir != 0) {
            G.fade += G.fadeDir * dt * 3.2f;
            if (G.fade >= 1 && G.fadeDir > 0) {
                G.fade = 1;
                switch (G.fadeAction) {
                case 1: game_start_run(); update_camera(0, true); break;
                case 2: game_next_level(); update_camera(0, true); break;
                case 3: case 4: game_to_lobby(); update_camera(0, true); break;
                case 5: if (!game_continue_run()) game_to_lobby(); update_camera(0, true); break;
                case 6: game_start_doom(); update_camera(0, true); break;
                }
                G.fadeAction = 0;
                G.fadeDir = -1;
            } else if (G.fade <= 0 && G.fadeDir < 0) { G.fade = 0; G.fadeDir = 0; }
        }
        if (G.state == ST_TITLE) {
            gfx_begin_world();
            ui_title(dt);
            if (upd_state() == U_READY) {
                updReadyT += dt;
                if (updReadyT > 1.5f) upd_restart();
            }
            if (G.fade > 0) DrawRectangle(0, 0, VW, VH, rgba(0, 0, 0, (int)(255 * G.fade)));
            ui_cursor();
            gfx_present();
            continue;
        }
        bool overlay = G.paused || G.buffPick || G.codexOpen || G.upgOpen || G.devOpen;
        if (G.state == ST_PLAY || G.state == ST_LOBBY) {
            handle_codes();
            if (IsKeyPressed(KEY_ESCAPE) && !G.codexOpen && !G.upgOpen && !G.devOpen && !G.buffPick && !G.paused) {
                G.paused = true;
                G.openT = gtime;
                sfx(S_pause_in, 0.5f, 1.f);
                overlay = true;
            }
            if (!overlay) game_update(dt);
            else if (G.buffPick || G.devOpen) { parts_update(dt * 0.3f); }
            parts_update(overlay ? 0 : dt);
            dnums_update(overlay ? 0 : dt);
            update_camera(overlay ? 0 : dt, false);
        } else if (G.state == ST_DEAD) {
            G.deathT += dt;
            parts_update(dt);
            dnums_update(dt);
            if (G.deathT > 1.0f && (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) && G.fadeDir == 0) {
                G.fadeDir = 1;
                G.fadeAction = 4;
            }
        }
        draw_world_scene();
        if (G.state == ST_PLAY || G.state == ST_LOBBY) {
            ui_hud();
            ui_prompts();
            if (G.state == ST_LOBBY && !overlay) ui_lobby();
            if (IsKeyDown(KEY_TAB) && G.state == ST_PLAY && !overlay) {
                DrawRectangle(0, 0, VW, VH, rgba(8, 4, 14, 150));
                float s = GRID * 22;
                panel(VW / 2.f - s / 2 - 8, VH / 2.f - s / 2 - 8, s + 16, s + 16, rgba(24, 18, 34, 230), rgba(90, 76, 120, 255));
                minimap_draw(VW / 2.f - s / 2, VH / 2.f - s / 2, true);
            }
            if (G.buffPick) ui_buffpick();
            if (G.codexOpen) ui_codex();
            if (G.upgOpen) ui_upgrade();
            if (G.devOpen) ui_dev();
            if (G.paused) ui_pause();
            if (upd_state() == U_READY && G.state == ST_LOBBY) text("Update downloaded - it installs on the title screen or next launch", 6, VH - 24, 10, rgba(120, 220, 120, 255));
        } else if (G.state == ST_DEAD) {
            ui_dead();
        }
        if (G.fade > 0) DrawRectangle(0, 0, VW, VH, rgba(0, 0, 0, (int)(255 * G.fade)));
        ui_cursor();
        gfx_present();
    }
    save_write();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
