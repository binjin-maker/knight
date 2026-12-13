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

void save_write(void) {
    FILE *f = fopen(save_file(), "w");
    if (!f) return;
    fprintf(f, "gems=%d\nruns=%d\nwins=%d\nkills=%d\nbest=%d\nhero=%d\nunlocked=%u\n", SD.gems, SD.runs, SD.wins, SD.kills, SD.bestDepth, SD.hero, SD.unlocked);
    fprintf(f, "found=");
    for (size_t i = 0; i < sizeof SD.found; i++) fprintf(f, "%02x", SD.found[i]);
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
        else if (!strcmp(line, "hero")) SD.hero = iv >= 0 && iv < NHERO ? iv : 0;
        else if (!strcmp(line, "unlocked")) SD.unlocked = (unsigned)strtoul(v, NULL, 10) | 0x7;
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
