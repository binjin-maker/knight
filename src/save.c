#include "game.h"
#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir(p, 0755)
#endif

SaveData SD;
Settings SV = {0.8f, 0.8f, 1, 0, 1, 0};

static char savePath[512];

static const char *save_file(void) {
    if (savePath[0]) return savePath;
    char dir[400];
#ifdef _WIN32
    const char *ad = getenv("APPDATA");
    snprintf(dir, sizeof dir, "%s\\Knightshade", ad ? ad : ".");
    MKDIR(dir);
    snprintf(savePath, sizeof savePath, "%s\\save.txt", dir);
#else
    const char *home = getenv("HOME");
    snprintf(dir, sizeof dir, "%s/.knightshade", home ? home : ".");
    MKDIR(dir);
    snprintf(savePath, sizeof savePath, "%s/save.txt", dir);
#endif
    return savePath;
}

bool runSaved;
char runLabel[96], runShort[24];

int run_gems(int mode, int goldTotal, int kills, int bossKills, int area, int dun, bool won, bool gemsBuff) {
    int gems = mode == MODE_DOOM ? goldTotal / 2 + kills / 3 + bossKills * 35 + (dun - 1) * 50
                                 : goldTotal / 2 + kills / 3 + bossKills * 40 + area * 25 + (won ? 250 : 0);
    return gemsBuff ? gems * 5 / 4 : gems;
}

static const char *run_file(void) {
    static char p[520];
    if (!p[0]) {
        snprintf(p, sizeof p, "%s", save_file());
        char *slash = strrchr(p, '/');
        char *bs = strrchr(p, '\\');
        if (bs > slash) slash = bs;
        if (slash) strcpy(slash + 1, "run.txt");
        else snprintf(p, sizeof p, "run.txt");
    }
    return p;
}

static int find_weapon(const char *n) {
    for (int i = 0; i < NWEAPON; i++) if (!strcmp(WDEF[i].name, n)) return i;
    return -1;
}

static int find_buff(const char *n) {
    for (int i = 0; i < NBUFF; i++) if (!strcmp(buff_name(i), n)) return i;
    return -1;
}

static int find_hero(const char *n) {
    for (int i = 0; i < NHERO; i++) if (!strcmp(HDEF[i].name, n)) return i;
    return -1;
}

void run_write(void) {
    if (G.state != ST_PLAY) return;
    char tmp[540];
    snprintf(tmp, sizeof tmp, "%s.tmp", run_file());
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    fprintf(f, "v=1\nhero=%s\narea=%d\nlevel=%d\nbiome=%d,%d,%d\nmus=%d,%d,%d\nseed=%u\n", HDEF[P.hero].name, G.area, G.level,
            G.biome[0], G.biome[1], G.biome[2], G.musShift[0], G.musShift[1], G.musShift[2], G.levelSeed);
    fprintf(f, "kills=%d\nbosskills=%d\nchests=%d\ntime=%.1f\n", G.kills, G.bossKills, G.chestsOpened, G.runTime);
    fprintf(f, "hp=%d\nhpmax=%d\narmor=%d\narmormax=%d\nenergy=%d\nenergymax=%d\ncrit=%d\ngold=%d\ngoldtotal=%d\ncharges=%d\n",
            P.hp, P.hpMax, P.armor, P.armorMax, P.energy, P.energyMax, P.crit, P.gold, P.goldTotal, P.skillCharges);
    fprintf(f, "mode=%d\ndun=%d\ndroom=%d\ndchest=%d\n", G.mode, G.doomDun, G.doomRoom, G.doomChest ? 1 : 0);
    fprintf(f, "bless=%d\nblessof=%d\ndprev=%d,%d,%d\n", G.blessOwed, G.blessOf, G.doomPrev[0], G.doomPrev[1], G.doomPrev[2]);
    fprintf(f, "wcur=%d\n", P.wcur);
    for (int k = 0; k < P.wcount && k < 3; k++) if (P.wpn[k] >= 0) fprintf(f, "wpn=%s\n", WDEF[P.wpn[k]].name);
    for (int i = 0; i < NBUFF; i++) if (G.buffs[i] > 0) fprintf(f, "buff=%s|%d\n", buff_name(i), G.buffs[i]);
    if (G.buffPick) for (int k = 0; k < 3; k++) fprintf(f, "pick=%s\n", buff_name(G.buffChoice[k]));
    fprintf(f, "end=1\n");
    fclose(f);
    remove(run_file());
    rename(tmp, run_file());
    save_write();
    run_refresh();
}

bool run_read(RunSave *r) {
    memset(r, 0, sizeof *r);
    r->dprev[0] = r->dprev[1] = r->dprev[2] = -1;
    r->hero = -1;
    FILE *f = fopen(run_file(), "r");
    if (!f) return false;
    char line[512];
    int npick = 0;
    bool end = false;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char *v = eq + 1;
        int iv = atoi(v);
        if (!strcmp(line, "hero")) r->hero = find_hero(v);
        else if (!strcmp(line, "area")) r->area = iv;
        else if (!strcmp(line, "level")) r->level = iv;
        else if (!strcmp(line, "biome")) sscanf(v, "%d,%d,%d", &r->biome[0], &r->biome[1], &r->biome[2]);
        else if (!strcmp(line, "mus")) sscanf(v, "%d,%d,%d", &r->mus[0], &r->mus[1], &r->mus[2]);
        else if (!strcmp(line, "seed")) r->seed = (unsigned)strtoul(v, NULL, 10);
        else if (!strcmp(line, "kills")) r->kills = iv;
        else if (!strcmp(line, "bosskills")) r->bossKills = iv;
        else if (!strcmp(line, "chests")) r->chests = iv;
        else if (!strcmp(line, "time")) r->time = (float)atof(v);
        else if (!strcmp(line, "hp")) r->hp = iv;
        else if (!strcmp(line, "hpmax")) r->hpMax = iv;
        else if (!strcmp(line, "armor")) r->armor = iv;
        else if (!strcmp(line, "armormax")) r->armorMax = iv;
        else if (!strcmp(line, "energy")) r->energy = iv;
        else if (!strcmp(line, "energymax")) r->energyMax = iv;
        else if (!strcmp(line, "crit")) r->crit = iv;
        else if (!strcmp(line, "gold")) r->gold = iv;
        else if (!strcmp(line, "goldtotal")) r->goldTotal = iv;
        else if (!strcmp(line, "charges")) r->skillCharges = iv;
        else if (!strcmp(line, "wcur")) r->wcur = iv;
        else if (!strcmp(line, "mode")) r->mode = iv;
        else if (!strcmp(line, "dun")) r->dun = iv;
        else if (!strcmp(line, "droom")) r->droom = iv;
        else if (!strcmp(line, "dchest")) r->dchest = iv != 0;
        else if (!strcmp(line, "bless")) r->bless = iv;
        else if (!strcmp(line, "blessof")) r->blessOf = iv;
        else if (!strcmp(line, "dprev")) sscanf(v, "%d,%d,%d", &r->dprev[0], &r->dprev[1], &r->dprev[2]);
        else if (!strcmp(line, "wpn")) { int w = find_weapon(v); if (w >= 0 && r->wcount < 3) r->wpn[r->wcount++] = w; }
        else if (!strcmp(line, "buff")) {
            char *bar = strchr(v, '|');
            int cnt = 1;
            if (bar) { *bar = 0; cnt = atoi(bar + 1); }
            int b = find_buff(v);
            if (b >= 0) r->buffs[b] = cnt > 0 ? cnt : 1;
        } else if (!strcmp(line, "pick")) { int b = find_buff(v); if (b >= 0 && npick < 3) r->pickc[npick++] = b; }
        else if (!strcmp(line, "end")) end = true;
    }
    fclose(f);
    r->pick = npick == 3;
    if (!end || r->hero < 0 || r->area < 0 || r->area > 2 || r->level < 0 || r->level > 4) return false;
    if (r->biome[0] < 0 || r->biome[0] > 1 || r->biome[1] < 2 || r->biome[1] > 4 || r->biome[2] < 5 || r->biome[2] > 7) return false;
    for (int k = 0; k < 3; k++) if (r->mus[k] < 0 || r->mus[k] > 2) r->mus[k] = 0;
    if (r->hpMax < 1) return false;
    if (r->mode == MODE_DOOM && (r->dun < 1 || r->droom < 0 || r->droom > 3)) return false;
    if (r->mode != MODE_DOOM) r->mode = MODE_RUN;
    return true;
}

void run_delete(void) {
    remove(run_file());
    run_refresh();
}

void run_refresh(void) {
    RunSave r;
    runSaved = run_read(&r);
    runLabel[0] = runShort[0] = 0;
    if (!runSaved) return;
    if (r.mode == MODE_DOOM) {
        int next = r.droom > 2 ? 2 : r.droom;
        snprintf(runShort, sizeof runShort, "Doom %d", r.dun);
        snprintf(runLabel, sizeof runLabel, "DOOM %d-%d  %s  -  %s", r.dun, next + 1, BIOME_NAMES[r.biome[next]], HDEF[r.hero].name);
    } else {
        snprintf(runShort, sizeof runShort, "%d-%d", r.area + 1, r.level + 1);
        snprintf(runLabel, sizeof runLabel, "%d-%d  %s  -  %s", r.area + 1, r.level + 1, BIOME_NAMES[r.biome[r.area]], HDEF[r.hero].name);
    }
}

void run_abandon_saved(void) {
    RunSave r;
    if (run_read(&r)) {
        SD.gems += run_gems(r.mode, r.goldTotal, r.kills, r.bossKills, r.area, r.dun, false, r.buffs[B_GEMS] > 0);
        SD.runs++;
        SD.kills += r.kills;
        save_write();
    }
    run_delete();
}

void save_write(void) {
    FILE *f = fopen(save_file(), "w");
    if (!f) return;
    fprintf(f, "gems=%d\nruns=%d\nwins=%d\nkills=%d\nbest=%d\nbestdoom=%d\nhero=%d\nunlocked=%u\n", SD.gems, SD.runs, SD.wins, SD.kills, SD.bestDepth, SD.bestDoom, SD.hero, SD.unlocked);
    fprintf(f, "found=");
    for (size_t i = 0; i < sizeof SD.found; i++) fprintf(f, "%02x", SD.found[i]);
    fprintf(f, "\nherolv=");
    for (int i = 0; i < NHERO; i++) fprintf(f, "%s%d", i ? "," : "", SD.heroLv[i] < 1 ? 1 : SD.heroLv[i]);
    fprintf(f, "\nmusic=%d\nsfx=%d\nshake=%d\nfull=%d\nautomelee=%d\nfps=%d\n", (int)roundf(SV.volMusic * 100), (int)roundf(SV.volSfx * 100), SV.shake, SV.fullscreen, SV.autoMelee, SV.showFps);
    fclose(f);
}

void save_read(void) {
    memset(&SD, 0, sizeof SD);
    SD.unlocked = 0x7;
    FILE *f = fopen(save_file(), "r");
    if (!f) return;
    char line[4096];
    while (fgets(line, sizeof line, f)) {
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char *v = eq + 1;
        int iv = atoi(v);
        if (!strcmp(line, "gems")) SD.gems = iv;
        else if (!strcmp(line, "runs")) SD.runs = iv;
        else if (!strcmp(line, "wins")) SD.wins = iv;
        else if (!strcmp(line, "kills")) SD.kills = iv;
        else if (!strcmp(line, "best")) SD.bestDepth = iv;
        else if (!strcmp(line, "bestdoom")) SD.bestDoom = iv;
        else if (!strcmp(line, "hero")) SD.hero = iv >= 0 && iv < NHERO ? iv : 0;
        else if (!strcmp(line, "unlocked")) SD.unlocked = (unsigned)strtoul(v, NULL, 10) | 0x7;
        else if (!strcmp(line, "herolv")) {
            char *q = v;
            for (int i = 0; i < NHERO && *q; i++) {
                SD.heroLv[i] = (int)strtol(q, &q, 10);
                if (SD.heroLv[i] < 1) SD.heroLv[i] = 1;
                if (SD.heroLv[i] > HERO_MAXLV) SD.heroLv[i] = HERO_MAXLV;
                if (*q == ',') q++;
                else break;
            }
        }
        else if (!strcmp(line, "found")) {
            for (size_t i = 0; i < sizeof SD.found && v[i * 2] && v[i * 2 + 1] && v[i * 2] != '\n'; i++) {
                char h[3] = {v[i * 2], v[i * 2 + 1], 0};
                SD.found[i] = (unsigned char)strtoul(h, NULL, 16);
            }
        } else if (!strcmp(line, "music")) SV.volMusic = clampf(iv / 100.f, 0, 1);
        else if (!strcmp(line, "sfx")) SV.volSfx = clampf(iv / 100.f, 0, 1);
        else if (!strcmp(line, "shake")) SV.shake = iv;
        else if (!strcmp(line, "full")) SV.fullscreen = iv;
        else if (!strcmp(line, "automelee")) SV.autoMelee = iv;
        else if (!strcmp(line, "fps")) SV.showFps = iv;
    }
    fclose(f);
    if (!(SD.unlocked & (1u << SD.hero))) SD.hero = 0;
}

static int winX = 100, winY = 100, winW = 1280, winH = 720;
void settings_apply(void) {
    bool isFull = IsWindowState(FLAG_WINDOW_UNDECORATED);
    if (SV.fullscreen && !isFull) {
        Vector2 wp = GetWindowPosition();
        winX = (int)wp.x; winY = (int)wp.y; winW = GetScreenWidth(); winH = GetScreenHeight();
        int m = GetCurrentMonitor();
        SetWindowState(FLAG_WINDOW_UNDECORATED);
        Vector2 mp = GetMonitorPosition(m);
        SetWindowPosition((int)mp.x, (int)mp.y);
        SetWindowSize(GetMonitorWidth(m), GetMonitorHeight(m));
    } else if (!SV.fullscreen && isFull) {
        ClearWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowSize(winW, winH);
        SetWindowPosition(winX, winY < 30 ? 30 : winY);
    }
}
