#include "game.h"

static const Color UI_BG = {24, 18, 34, 225};
static const Color UI_BD = {90, 76, 120, 255};
static const Color UI_TXT = {236, 230, 246, 255};
static const Color UI_DIM = {150, 140, 170, 255};
static const Color UI_GOLD = {255, 214, 90, 255};

void ui_banner(const char *a, const char *b) {
    snprintf(G.banner, sizeof G.banner, "%s", a);
    snprintf(G.banner2, sizeof G.banner2, "%s", b ? b : "");
    G.bannerT = 2.6f;
}

void ui_msg(const char *m) {
    snprintf(G.msg, sizeof G.msg, "%s", m);
    G.msgT = 1.6f;
}

static bool hover(float x, float y, float w, float h) { return mouseV.x >= x && mouseV.x < x + w && mouseV.y >= y && mouseV.y < y + h; }
static bool clicked(float x, float y, float w, float h) { return hover(x, y, w, h) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT); }

static void bar(float x, float y, float w, float h, float frac, Color c, Color bg) {
    DrawRectangle((int)x, (int)y, (int)w, (int)h, rgba(20, 12, 28, 255));
    DrawRectangle((int)x + 1, (int)y + 1, (int)w - 2, (int)h - 2, bg);
    int fw = (int)((w - 2) * clampf(frac, 0, 1));
    if (fw > 0) {
        DrawRectangle((int)x + 1, (int)y + 1, fw, (int)h - 2, c);
        DrawRectangle((int)x + 1, (int)y + 1, fw, 1, rgba(255, 255, 255, 90));
    }
}

static void stat_bar(float x, float y, int icon, int cur, int max, Color c) {
    spr_ui(G_ICON + icon, x, y, WHITE);
    float bw = 70;
    bar(x + 11, y, bw, 9, max > 0 ? (float)cur / max : 0, c, rgba(50, 40, 60, 255));
    char b[24];
    snprintf(b, sizeof b, "%d/%d", cur, max);
    int w = tiny_w(b, 1);
    tiny_num(b, (int)(x + 11 + bw / 2 - w / 2), (int)y + 2, WHITE, 1);
}

static void skill_icon(float x, float y) {
    const HeroDef *h = &HDEF[P.hero];
    panel(x, y, 26, 26, UI_BG, UI_BD);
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
    spr_ui(base, x + 5, y + 4, WHITE);
    float f = skill_cd_frac();
    if (f > 0.001f) {
        int hgt = (int)(22 * f);
        DrawRectangle((int)x + 2, (int)y + 2 + (22 - hgt), 22, hgt, rgba(10, 6, 16, 170));
    } else {
        float p = 0.5f + 0.5f * sinf(gtime * 6);
        DrawRectangleLines((int)x + 1, (int)y + 1, 24, 24, cfade(UI_GOLD, 0.4f + p * 0.5f));
    }
    if (P.hero == 1) {
        for (int k = 0; k < 2; k++) DrawRectangle((int)x + 4 + k * 5, (int)y + 21, 3, 2, k < P.skillCharges ? UI_GOLD : rgba(60, 50, 70, 255));
    }
}

static void weapon_panel(float x, float y) {
    if (P.wcount == 0) return;
    int wid = P.wpn[P.wcur];
    const WeaponDef *w = &WDEF[wid];
    panel(x, y, 96, 34, UI_BG, UI_BD);
    const SprRect *s = &SPR[w->spr];
    float sc = (s->w <= 26 && s->h <= 11) ? 2.f : 1.f;
    float iy = s->h > 20 ? y + 11 : y + 12;
    spr_ui_scaled(w->spr, x + 30 - s->w * sc / 2, iy - s->h * sc / 2, sc, WHITE);
    text(w->name, x + 4, y + 23, 10, rarity_col(w->rar));
    char b[16];
    snprintf(b, sizeof b, "%d", w->cost);
    spr_ui(G_ICON + 2, x + 64, y + 5, WHITE);
    tiny_num(b, (int)x + 72, (int)y + 6, w->cost ? rgba(120, 190, 255, 255) : rgba(160, 255, 160, 255), 2);
    if (P.wcount > 1) {
        int w2 = P.wpn[(P.wcur + 1) % P.wcount];
        const SprRect *s2 = &SPR[WDEF[w2].spr];
        panel(x + 54, y - 18, 42, 16, UI_BG, UI_BD);
        float s2c = fminf(1.f, fminf(36.f / s2->w, 14.f / s2->h));
        spr_ui_scaled(WDEF[w2].spr, x + 77 - s2->w * s2c / 2.f, y - 10 - s2->h * s2c / 2.f, s2c, rgba(255, 255, 255, 200));
        text("Q", x + 56, y - 16, 10, UI_DIM);
    }
}

void ui_hud(void) {
    if (G.state == ST_LOBBY) {
        panel(4, 4, 74, 16, UI_BG, UI_BD);
        spr_ui(G_GEM, 8, 7, WHITE);
        char b[32];
        snprintf(b, sizeof b, "%d", SD.gems);
        text(b, 20, 7, 10, rgba(140, 210, 255, 255));
        panel(4, 22, 92, 40, UI_BG, UI_BD);
        stat_bar(8, 26, 0, P.hp, P.hpMax, rgba(230, 60, 70, 255));
        stat_bar(8, 38, 1, P.armor, P.armorMax, rgba(170, 180, 200, 255));
        stat_bar(8, 50, 2, P.energy, P.energyMax, rgba(70, 150, 255, 255));
        weapon_panel(VW - 100, VH - 38);
        skill_icon(VW - 130, VH - 38);
        if (!G.codexOpen && !G.upgOpen && !G.devOpen && !G.paused) {
            const char *hint = "WASD move  LMB fire  RMB skill  Q swap  E use";
            int hw = text_w(hint, 10);
            DrawRectangle(4, VH - 17, hw + 8, 13, rgba(20, 14, 30, 170));
            text(hint, 8, VH - 15, 10, rgba(220, 210, 235, 230));
        }
        return;
    }
    panel(4, 4, 92, 40, UI_BG, UI_BD);
    stat_bar(8, 8, 0, P.hp, P.hpMax, rgba(230, 60, 70, 255));
    stat_bar(8, 20, 1, P.armor, P.armorMax, rgba(170, 180, 200, 255));
    stat_bar(8, 32, 2, P.energy, P.energyMax, rgba(70, 150, 255, 255));
    int bx = 4, by = 47, n = 0;
    for (int i = 0; i < NBUFF; i++) {
        if (!G.buffs[i]) continue;
        spr_ui(G_BUFFICON + i, bx + (n % 7) * 13, by + (n / 7) * 13, WHITE);
        n++;
    }
    if (P.statue >= 0 && P.statueT > 0) {
        spr_ui_scaled(G_STATUE + P.statue, bx + (n % 7) * 13, by + (n / 7) * 13 - 2, 0.75f, WHITE);
    }
    // minimap + level + gold
    float mw = GRID * 9 + 6;
    panel(VW - mw - 4, 4, mw, mw, UI_BG, UI_BD);
    minimap_draw(VW - mw - 1, 7, false);
    char lv[32];
    if (G.mode == MODE_DOOM) snprintf(lv, sizeof lv, "DOOM %d", G.doomDun);
    else snprintf(lv, sizeof lv, "%d-%d", G.area + 1, G.level + 1);
    panel(VW - mw - 4, mw + 6, mw, 24, UI_BG, G.mode == MODE_DOOM ? rgba(70, 170, 95, 255) : UI_BD);
    text(lv, VW - mw + 1, mw + 9, 10, G.mode == MODE_DOOM ? rgba(130, 255, 150, 255) : UI_TXT);
    spr_ui(G_COIN, VW - mw + 1, mw + 20, WHITE);
    char gb[16];
    snprintf(gb, sizeof gb, "%d", P.gold);
    text(gb, VW - mw + 10, mw + 19, 10, UI_GOLD);
    weapon_panel(VW - 100, VH - 38);
    skill_icon(VW - 130, VH - 38);
    // boss bar
    if (G.bossIdx >= 0 && G.bossIdx < MAX_EN && en[G.bossIdx].on && (EDEF[en[G.bossIdx].type].flags & EF_BOSS)) {
        Enemy *e = &en[G.bossIdx];
        G.bossBarT = fminf(1, G.bossBarT + GetFrameTime() * 2);
        float w = fminf(220, VW - 200);
        float x = VW / 2.f - w / 2;
        float y = 8 - (1 - G.bossBarT) * 30;
        text_csh(EDEF[e->type].name, VW / 2.f, y, 10, rgba(255, 220, 200, 255));
        bar(x, y + 12, w, 7, e->hp / e->hpMax, rgba(220, 50, 60, 255), rgba(60, 30, 40, 255));
    }
    if (P.hp <= 2 && !P.dead) {
        float p = 0.35f + 0.25f * sinf(gtime * 5);
        for (int i = 0; i < 6; i++) {
            Color c = rgba(200, 20, 30, (int)(p * 255 * (6 - i) / 12));
            DrawRectangleLines(i, i, VW - i * 2, VH - i * 2, c);
        }
    }
}

void ui_prompts(void) {
    if (G.flashT > 0) DrawRectangle(0, 0, VW, VH, cfade(G.flashCol, G.flashT / 0.15f));
    // banner
    if (G.bannerT > 0) {
        float a = fminf(1, fminf(G.bannerT * 2, (2.6f - G.bannerT) * 3));
        float y = VH * 0.22f;
        DrawRectangle(0, (int)y - 6, VW, 38, rgba(10, 6, 16, (int)(110 * a)));
        text_csh(G.banner, VW / 2.f, y, 20, cfade(UI_GOLD, a));
        text_csh(G.banner2, VW / 2.f, y + 20, 10, cfade(UI_TXT, a));
    }
    if (G.msgT > 0) {
        float a = fminf(1, G.msgT * 3);
        text_csh(G.msg, VW / 2.f, VH * 0.72f, 10, cfade(rgba(255, 240, 220, 255), a));
    }
    if (G.paused || G.buffPick || G.codexOpen || G.upgOpen || P.dead) return;
    Vector2 sp = {P.pos.x - icam.x, P.pos.y - icam.y};
    if (G.state == ST_LOBBY)
        for (int i = 0; i < MAX_PROP; i++) {
            Prop *pr = &props[i];
            if (!pr->on || pr->kind != PR_PORTAL || pr->sub != 2 || vdist(pr->pos, P.pos) > 48) continue;
            float px = pr->pos.x - icam.x, py = pr->pos.y - icam.y - 30;
            Color g = rgba(130, 255, 150, 255);
            int n = 2 + (SD.bestDoom > 0) + runSaved;
            float y = py - n * 10;
            text_csh("DIE OF DOOM", px, y, 10, g); y += 10;
            text_csh("Boss after boss after boss", px, y, 10, UI_TXT); y += 10;
            if (SD.bestDoom > 0) {
                char b[48];
                snprintf(b, sizeof b, "Deepest: dungeon %d", SD.bestDoom);
                text_csh(b, px, y, 10, UI_GOLD); y += 10;
            }
            if (runSaved) {
                char b[96];
                snprintf(b, sizeof b, "(abandons your saved run %s)", runShort);
                text_csh(b, px, y, 10, rgba(255, 150, 120, 255));
            }
        }
    // floor weapon info card
    FloorWpn *f = fw_nearest(P.pos, 18);
    if (f) {
        const WeaponDef *w = &WDEF[f->wid];
        char l1[64], l2[64], l3[64];
        snprintf(l1, sizeof l1, "%s", w->name);
        snprintf(l2, sizeof l2, "%s  DMG %d%s  CRIT %d%%", wclass_name(w->cls), w->dmg, w->count > 1 ? (w->count >= 10 ? "x10" : (char[]){'x', (char)('0' + w->count), 0}) : "", w->crit);
        if (f->price > 0) snprintf(l3, sizeof l3, "[E] Buy for %d gold", f->price);
        else snprintf(l3, sizeof l3, "[E] %s   Energy %d", P.wcount >= (buff_has(B_THIRDHAND) ? 3 : 2) ? "Swap" : "Pick up", w->cost);
        int wd = text_w(l2, 10);
        if (text_w(l1, 10) > wd) wd = text_w(l1, 10);
        if (text_w(l3, 10) > wd) wd = text_w(l3, 10);
        float x = f->pos.x - icam.x - wd / 2.f - 5, y = f->pos.y - icam.y - 50;
        if (x < 2) x = 2;
        if (x + wd + 10 > VW - 2) x = VW - wd - 12;
        panel(x, y, wd + 10, 36, UI_BG, rarity_col(w->rar));
        text(l1, x + 5, y + 3, 10, rarity_col(w->rar));
        text(l2, x + 5, y + 13, 10, UI_DIM);
        text(l3, x + 5, y + 24, 10, f->price > 0 && P.gold < f->price ? rgba(255, 110, 110, 255) : UI_TXT);
        return;
    }
    for (int i = 0; i < MAX_CHEST; i++) {
        Chest *c = &chests[i];
        if (c->on && !c->open && vdist(c->pos, P.pos) < 20) { text_csh("[E] Open", sp.x, sp.y - 30, 10, UI_TXT); return; }
    }
    for (int i = 0; i < MAX_PICK; i++) {
        Pickup *k = &pick[i];
        if (k->on && k->price > 0 && vdist(k->pos, P.pos) < 16) {
            const char *nm = k->kind == PK_HP_L ? "Big Health Potion" : k->kind == PK_MIX ? "Mixed Potion" : "Potion";
            char b[64];
            snprintf(b, sizeof b, "[E] %s - %d gold", nm, k->price);
            text_csh(b, sp.x, sp.y - 30, 10, P.gold >= k->price ? UI_TXT : rgba(255, 110, 110, 255));
            return;
        }
    }
    for (int i = 0; i < MAX_PROP; i++) {
        Prop *pr = &props[i];
        if (!pr->on || vdist(pr->pos, P.pos) > 22) continue;
        if (pr->kind == PR_STATUE) {
            char b[96];
            if (pr->used) snprintf(b, sizeof b, "%s (blessed)", statue_name(pr->sub));
            else snprintf(b, sizeof b, "[E] %s - %d gold", statue_name(pr->sub), statue_price(pr->sub));
            text_csh(b, sp.x, sp.y - 40, 10, UI_TXT);
            if (!pr->used) text_csh(statue_desc(pr->sub), sp.x, sp.y - 30, 10, UI_GOLD);
            return;
        }
        if (pr->kind == PR_CODEX) { text_csh("[E] Weapon Codex", sp.x, sp.y - 30, 10, UI_TXT); return; }
        if (pr->kind == PR_PORTAL && G.state == ST_LOBBY && pr->sub == 2) continue;
        if (pr->kind == PR_PORTAL && G.state == ST_LOBBY) {
            if (runSaved) {
                text_csh("Step in to start a NEW run", sp.x, sp.y - 41, 10, UI_TXT);
                char b[128];
                snprintf(b, sizeof b, "(abandons your saved run %s)", runShort);
                text_csh(b, sp.x, sp.y - 30, 10, rgba(255, 150, 120, 255));
            } else text_csh("Step in to start a run", sp.x, sp.y - 30, 10, UI_TXT);
            return;
        }
        if (pr->kind == PR_MERCHANT) { text_csh("Merchant", sp.x, sp.y - 30, 10, UI_DIM); return; }
    }
}

void ui_lobby(void) {
    for (int i = 0; i < MAX_PROP; i++) {
        Prop *pr = &props[i];
        if (!pr->on || pr->kind != PR_HERO || vdist(pr->pos, P.pos) > 24) continue;
        const HeroDef *h = &HDEF[pr->sub];
        bool unlocked = SD.unlocked & (1u << pr->sub);
        int lv = hero_lv(pr->sub), shp, sar, sen, scr;
        float scd;
        hero_stats(pr->sub, lv, &shp, &sar, &sen, &scr, &scd);
        char st[96];
        snprintf(st, sizeof st, "HP %d   Armor %d   Energy %d   Crit %d%%", shp, sar, sen, scr);
        float w = (float)(text_w(st, 10) > text_w(h->desc, 10) ? text_w(st, 10) : text_w(h->desc, 10)) + 14;
        if (w > VW - 8) w = VW - 8;
        float hgt = 78;
        float x = VW / 2.f - w / 2, y = VH - hgt - 28;
        panel(x, y, w, hgt, UI_BG, UI_GOLD);
        char t[64];
        snprintf(t, sizeof t, "%s %s", h->name, h->title);
        text(t, x + 6, y + 4, 10, UI_GOLD);
        char s[96];
        if (unlocked) {
            snprintf(s, sizeof s, "Lv %d", lv);
            text(s, x + w - 6 - text_w(s, 10), y + 4, 10, lv >= HERO_MAXLV ? rgba(255, 170, 60, 255) : rgba(140, 220, 255, 255));
        }
        text(st, x + 6, y + 16, 10, UI_TXT);
        snprintf(s, sizeof s, "Skill: %s", h->skill);
        text(s, x + 6, y + 28, 10, rgba(140, 220, 255, 255));
        text(h->desc, x + 6, y + 39, 10, UI_DIM);
        snprintf(s, sizeof s, "Starts with: %s", hero_start_weapon(pr->sub, lv));
        text(s, x + 6, y + 50, 10, UI_DIM);
        if (P.hero == pr->sub) snprintf(s, sizeof s, lv >= HERO_MAXLV ? "Selected  -  [E] Upgrades (max level)" : "Selected  -  [E] Upgrade hero");
        else if (unlocked) snprintf(s, sizeof s, "[E] Play as %s", h->name);
        else snprintf(s, sizeof s, "[E] Unlock for %d gems", h->price);
        text(s, x + 6, y + 63, 10, !unlocked && SD.gems < h->price ? rgba(255, 110, 110, 255) : UI_TXT);
        return;
    }
}

void ui_cursor(void) {
    const SprRect *s = &SPR[G_CURSOR];
    spr_ui(G_CURSOR, mouseV.x - s->w / 2.f, mouseV.y - s->h / 2.f, WHITE);
}

// ---------------------------------------------------------------- settings
static const char *SET_NAMES[NSETTINGS] = {"Music volume", "Sound volume", "Screen shake", "Fullscreen", "Auto melee", "Show FPS"};

void ui_settings_draw(float x, float y, int sel) {
    for (int i = 0; i < NSETTINGS; i++) {
        float yy = y + i * 16;
        bool hv = hover(x, yy - 2, 200, 14);
        Color c = (i == sel || hv) ? UI_GOLD : UI_TXT;
        text(SET_NAMES[i], x, yy, 10, c);
        char v[32];
        switch (i) {
        case 0: snprintf(v, sizeof v, "< %d%% >", (int)roundf(SV.volMusic * 100)); break;
        case 1: snprintf(v, sizeof v, "< %d%% >", (int)roundf(SV.volSfx * 100)); break;
        case 2: snprintf(v, sizeof v, "%s", SV.shake ? "On" : "Off"); break;
        case 3: snprintf(v, sizeof v, "%s", SV.fullscreen ? "On" : "Off"); break;
        case 4: snprintf(v, sizeof v, "%s", SV.autoMelee ? "On" : "Off"); break;
        default: snprintf(v, sizeof v, "%s", SV.showFps ? "On" : "Off"); break;
        }
        text(v, x + 130, yy, 10, c);
    }
}

static void setting_change(int i, int dir) {
    switch (i) {
    case 0: SV.volMusic = clampf(SV.volMusic + dir * 0.1f, 0, 1); break;
    case 1: SV.volSfx = clampf(SV.volSfx + dir * 0.1f, 0, 1); sfx(S_blip, 0.6f, 1.f); break;
    case 2: SV.shake = !SV.shake; break;
    case 3: SV.fullscreen = !SV.fullscreen; settings_apply(); break;
    case 4: SV.autoMelee = !SV.autoMelee; break;
    default: SV.showFps = !SV.showFps; break;
    }
    save_write();
}

int ui_settings_input(int sel) {
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) sel = (sel + NSETTINGS - 1) % NSETTINGS;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) sel = (sel + 1) % NSETTINGS;
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) setting_change(sel, -1);
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || IsKeyPressed(KEY_ENTER)) setting_change(sel, 1);
    return sel;
}

static int settings_mouse(float x, float y) {
    for (int i = 0; i < NSETTINGS; i++) {
        float yy = y + i * 16;
        if (clicked(x, yy - 2, 200, 14)) {
            int dir = mouseV.x < x + 150 && i < 2 ? -1 : 1;
            setting_change(i, dir);
            return i;
        }
    }
    return -1;
}

// ---------------------------------------------------------------- title
void ui_title(float dt) {
    G.titleT += dt;
    // backdrop: slowly drifting dungeon floor
    int b = ((int)(G.titleT / 12)) % NBIOME;
    float ox = fmodf(G.titleT * 8, 32), oy = fmodf(G.titleT * 4, 32);
    for (int y = -2; y < VH / 16 + 3; y++)
        for (int x = -2; x < VW / 16 + 3; x++) {
            int alt = (x + y) & 1;
            static const int GF[8] = {G_FLOOR0, G_FLOOR1, G_FLOOR2, G_FLOOR3, G_FLOOR4, G_FLOOR5, G_FLOOR6, G_FLOOR7};
            spr_ui(GF[b] + alt * 8 + ((x * 7 + y * 13) & 3), x * 16 - ox, y * 16 - oy, WHITE);
        }
    DrawRectangle(0, 0, VW, VH, rgba(12, 8, 20, 170));
    for (int i = 0; i < 8; i++) DrawRectangleLines(i, i, VW - i * 2, VH - i * 2, rgba(0, 0, 0, 90 - i * 10));
    // marching heroes
    for (int i = 0; i < NHERO; i++) {
        float x = fmodf(G.titleT * 22 + i * 40, VW + 80) - 40;
        int base = G_HERO_VANGUARD + i * G_HERO_VANGUARD_N;
        int f = 2 + ((int)(G.titleT * 10 + i)) % 4;
        spr_ui(G_SHADOW, x + 3, VH * 0.62f + 14, rgba(255, 255, 255, 90));
        spr_ui(base + f, x, VH * 0.62f, WHITE);
    }
    const SprRect *ls = &SPR[G_LOGO];
    float lsc = VW >= 480 ? 1.f : 0.8f;
    float bob = sinf(G.titleT * 2) * 2;
    spr_ui_scaled(G_LOGO, VW / 2.f - ls->w * lsc / 2, VH * 0.18f + bob, lsc, WHITE);
    text_csh("a pixel dungeon shooter", VW / 2.f, VH * 0.18f + ls->h * lsc + 6, 10, UI_DIM);
    static int sel = 0;
    static int page = 0;
    static int setSel = 0;
    if (page == 0) {
        static const char *withRun[4] = {"CONTINUE", "PLAY", "SETTINGS", "QUIT"};
        static const char *noRun[3] = {"PLAY", "SETTINGS", "QUIT"};
        const char **items = runSaved ? withRun : noRun;
        int n = runSaved ? 4 : 3;
        if (sel >= n) sel = 0;
        int act = -1;
        for (int i = 0; i < n; i++) {
            float y = (runSaved ? VH * 0.69f : VH * 0.74f) + i * 14 + (runSaved && i > 0 ? 9 : 0);
            int w = text_w(items[i], 10);
            bool hv = hover(VW / 2.f - w / 2 - 8, y - 2, w + 16, 12);
            if (hv) sel = i;
            Color c = i == sel ? UI_GOLD : UI_TXT;
            if (i == sel) text_csh(">", VW / 2.f - w / 2 - 8, y, 10, c);
            text_csh(items[i], VW / 2.f, y, 10, c);
            if (runSaved && i == 0) text_csh(runLabel, VW / 2.f, y + 11, 10, rgba(140, 210, 255, 220));
            if (hv && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) act = i;
        }
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) { sel = (sel + n - 1) % n; sfx(S_menu_move, 0.5f, 1.f); }
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) { sel = (sel + 1) % n; sfx(S_menu_move, 0.5f, 1.f); }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) act = sel;
        if (act >= 0 && G.fadeDir == 0) {
            sfx(S_menu_sel, 0.6f, 1.f);
            int a = runSaved ? act : act + 1;
            if (a == 0) { G.fadeDir = 1; G.fadeAction = 5; }
            if (a == 1) { G.fadeDir = 1; G.fadeAction = 3; }
            if (a == 2) { page = 1; setSel = 0; }
            if (a == 3) G.fadeAction = 99;
        }
    } else {
        float x = VW / 2.f - 100, y = VH * 0.66f;
        panel(x - 10, y - 10, 220, NSETTINGS * 16 + 34, UI_BG, UI_BD);
        ui_settings_draw(x, y, setSel);
        int m = settings_mouse(x, y);
        if (m >= 0) setSel = m;
        setSel = ui_settings_input(setSel);
        text_csh("Esc / click here to go back", VW / 2.f, y + NSETTINGS * 16 + 6, 10, UI_DIM);
        if (IsKeyPressed(KEY_ESCAPE) || clicked(x, y + NSETTINGS * 16 + 2, 200, 14)) page = 0;
    }
    Color uc;
    const char *us = upd_status_text(&uc);
    text("v" GAME_VERSION, 6, VH - 24, 10, UI_DIM);
    text(us, 6, VH - 13, 10, uc);
    char g[32];
    snprintf(g, sizeof g, "%d", SD.gems);
    spr_ui(G_GEM, VW - 14 - text_w(g, 10), VH - 13, WHITE);
    text(g, VW - 4 - text_w(g, 10), VH - 13, 10, rgba(140, 210, 255, 255));
}

// ---------------------------------------------------------------- pause
void ui_pause(void) {
    static int page = 0, sel = 0, setSel = 0;
    DrawRectangle(0, 0, VW, VH, rgba(8, 4, 14, 170));
    float w = 220, x = VW / 2.f - w / 2;
    if (page == 0) {
        const char *items[4] = {"RESUME", "SETTINGS", G.state == ST_LOBBY ? "TITLE SCREEN" : "ABANDON RUN", G.state == ST_PLAY ? "SAVE & QUIT" : "QUIT GAME"};
        float y = VH / 2.f - 50;
        panel(x, y - 26, w, G.state == ST_PLAY ? 124 : 100, UI_BG, UI_BD);
        text_csh("PAUSED", VW / 2.f, y - 20, 10, UI_GOLD);
        for (int i = 0; i < 4; i++) {
            float yy = y + i * 16;
            int tw = text_w(items[i], 10);
            bool hv = hover(VW / 2.f - tw / 2 - 10, yy - 2, tw + 20, 13);
            if (hv) sel = i;
            Color c = i == sel ? UI_GOLD : UI_TXT;
            text_csh(items[i], VW / 2.f, yy, 10, c);
            bool go = (hv && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || (i == sel && IsKeyPressed(KEY_ENTER));
            if (go) {
                sfx(S_menu_sel, 0.6f, 1.f);
                if (i == 0) { G.paused = false; sfx(S_pause_out, 0.5f, 1.f); }
                if (i == 1) { page = 1; setSel = 0; }
                if (i == 2) { G.paused = false; if (G.state == ST_LOBBY) { G.state = ST_TITLE; music_play(MU_TITLE, 1.f); } else game_over(false); }
                if (i == 3) G.fadeAction = 99;
            }
        }
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) sel = (sel + 3) % 4;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) sel = (sel + 1) % 4;
        if (G.state == ST_PLAY) {
            float mx = VW / 2.f - (GRID * 22) / 2.f;
            (void)mx;
            char s[96];
            if (G.mode == MODE_DOOM) snprintf(s, sizeof s, "Doom %d   Guardians %d   Time %d:%02d", G.doomDun, G.bossKills, (int)G.runTime / 60, (int)G.runTime % 60);
            else snprintf(s, sizeof s, "Floor %d-%d   Kills %d   Time %d:%02d", G.area + 1, G.level + 1, G.kills, (int)G.runTime / 60, (int)G.runTime % 60);
            text_csh(s, VW / 2.f, y + 70, 10, UI_DIM);
            if (G.mode == MODE_DOOM) snprintf(s, sizeof s, "Run saved at Doom %d - guardian %d of 3", G.doomDun, G.doomRoom > 2 ? 3 : G.doomRoom + 1);
            else snprintf(s, sizeof s, "Run saved at the start of %d-%d", G.area + 1, G.level + 1);
            text_csh(s, VW / 2.f, y + 82, 10, rgba(140, 210, 255, 200));
        }
    } else {
        float y = VH / 2.f - 50;
        panel(x, y - 26, w, NSETTINGS * 16 + 46, UI_BG, UI_BD);
        text_csh("SETTINGS", VW / 2.f, y - 20, 10, UI_GOLD);
        ui_settings_draw(x + 10, y, setSel);
        int m = settings_mouse(x + 10, y);
        if (m >= 0) setSel = m;
        setSel = ui_settings_input(setSel);
        text_csh("Esc / click here to go back", VW / 2.f, y + NSETTINGS * 16 + 4, 10, UI_DIM);
        if (clicked(x, y + NSETTINGS * 16, w, 14)) page = 0;
        if (IsKeyPressed(KEY_ESCAPE)) page = 0;
        return;
    }
    if (gtime != G.openT && IsKeyPressed(KEY_ESCAPE)) { G.paused = false; page = 0; }
}

void ui_buffpick(void) {
    DrawRectangle(0, 0, VW, VH, rgba(8, 4, 14, 160));
    text_csh("CHOOSE A BLESSING", VW / 2.f, VH * 0.2f, 20, UI_GOLD);
    if (G.blessOf > 1) {
        char b[64];
        snprintf(b, sizeof b, "Dungeon cleared  -  blessing %d of %d", G.blessOf - G.blessOwed, G.blessOf);
        text_csh(b, VW / 2.f, VH * 0.2f + 24, 10, rgba(130, 255, 150, 255));
    }
    G.buffOpenT += GetFrameTime();
    bool ready = G.buffOpenT > 0.25f;
    float pop = fminf(1, G.buffOpenT / 0.2f);
    float cw = fminf(130, (VW - 40) / 3.f), ch = 92;
    float total = cw * 3 + 16;
    float x0 = VW / 2.f - total / 2, y = VH / 2.f - ch / 2 + (1 - pop) * 14;
    for (int k = 0; k < 3; k++) {
        int b = G.buffChoice[k];
        float x = x0 + k * (cw + 8);
        bool hv = hover(x, y, cw, ch);
        if (hv) G.buffSel = k;
        bool sel = G.buffSel == k;
        panel(x, y - (sel ? 3 : 0), cw, ch, UI_BG, sel ? UI_GOLD : UI_BD);
        spr_ui_scaled(G_BUFFICON + b, x + cw / 2 - 12, y + 8 - (sel ? 3 : 0), 2.f, WHITE);
        text_csh(buff_name(b), x + cw / 2, y + 38 - (sel ? 3 : 0), 10, sel ? UI_GOLD : UI_TXT);
        // word wrap description
        const char *d = buff_desc(b);
        char line[64];
        line[0] = 0;
        int ln = 0, li = 0;
        const char *p = d;
        while (*p) {
            const char *wend = p;
            while (*wend && *wend != ' ') wend++;
            char word[40];
            int wl = (int)(wend - p);
            if (wl > 38) wl = 38;
            memcpy(word, p, wl);
            word[wl] = 0;
            char test[64];
            snprintf(test, sizeof test, "%s%s%s", line[0] && li ? line : "", li ? " " : "", word);
            if (text_w(test, 10) > cw - 10 && li) {
                text_csh(line, x + cw / 2, y + 52 + ln * 10 - (sel ? 3 : 0), 10, UI_DIM);
                ln++;
                snprintf(line, sizeof line, "%s", word);
                li = 1;
            } else {
                snprintf(line, sizeof line, "%s", test);
                li = 1;
            }
            p = *wend ? wend + 1 : wend;
        }
        if (li) text_csh(line, x + cw / 2, y + 52 + ln * 10 - (sel ? 3 : 0), 10, UI_DIM);
        line[0] = 0;
        if (ready && hv && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { buff_take(b); return; }
        char kb[4] = {(char)('1' + k), 0};
        text_csh(kb, x + cw / 2, y + ch + 4, 10, UI_DIM);
    }
    if (!G.buffPick || !ready) return;
    if (IsKeyPressed(KEY_ONE)) buff_take(G.buffChoice[0]);
    else if (IsKeyPressed(KEY_TWO)) buff_take(G.buffChoice[1]);
    else if (IsKeyPressed(KEY_THREE)) buff_take(G.buffChoice[2]);
    else if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) G.buffSel = (G.buffSel + 2) % 3;
    else if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) G.buffSel = (G.buffSel + 1) % 3;
    else if (IsKeyPressed(KEY_ENTER)) buff_take(G.buffChoice[G.buffSel]);
}

void ui_dead(void) {
    float a = fminf(1, G.deathT * 1.5f);
    DrawRectangle(0, 0, VW, VH, rgba(8, 4, 14, (int)(190 * a)));
    const char *title = G.won ? "VICTORY!" : "YOU DIED";
    text_csh(title, VW / 2.f, VH * 0.2f, 20, cfade(G.won ? UI_GOLD : rgba(255, 90, 90, 255), a));
    char s[96];
    float y = VH * 0.36f;
    const char *rows[6];
    char r0[64], r1[64], r2[64], r3[64], r4[64], r5[64];
    snprintf(r0, sizeof r0, "Hero: %s", HDEF[P.hero].name);
    if (G.mode == MODE_DOOM) snprintf(r1, sizeof r1, "Reached: Doom dungeon %d   (best %d)", G.doomDun, SD.bestDoom);
    else snprintf(r1, sizeof r1, "Reached: %d-%d", G.area + 1, G.level + 1);
    snprintf(r2, sizeof r2, "Time: %d:%02d", (int)G.runTime / 60, (int)G.runTime % 60);
    snprintf(r3, sizeof r3, "Enemies slain: %d   Guardians: %d", G.kills, G.bossKills);
    snprintf(r4, sizeof r4, "Gold collected: %d   Chests: %d", P.goldTotal, G.chestsOpened);
    snprintf(r5, sizeof r5, "Gems earned: %d", G.gemsEarned);
    rows[0] = r0; rows[1] = r1; rows[2] = r2; rows[3] = r3; rows[4] = r4; rows[5] = r5;
    for (int i = 0; i < 6; i++) text_csh(rows[i], VW / 2.f, y + i * 13, 10, cfade(i == 5 ? rgba(140, 210, 255, 255) : UI_TXT, a));
    snprintf(s, sizeof s, "Click to return to the hall");
    if (G.deathT > 1.0f) text_csh(s, VW / 2.f, VH * 0.82f, 10, cfade(UI_DIM, 0.6f + 0.4f * sinf(gtime * 4)));
}

void ui_codex(void) {
    DrawRectangle(0, 0, VW, VH, rgba(8, 4, 14, 238));
    int found = 0;
    for (int i = 0; i < NWEAPON; i++) found += weapon_is_found(i);
    char t[64];
    snprintf(t, sizeof t, "WEAPON CODEX   %d / %d found", found, NWEAPON);
    text_csh(t, VW / 2.f, 8, 10, UI_GOLD);
    int cell = 30;
    int cols = (VW - 20) / cell;
    int rows = (NWEAPON + cols - 1) / cols;
    int visRows = (VH - 70) / 22;
    float wh = GetMouseWheelMove();
    if (wh != 0) G.codexScroll -= (int)wh;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) G.codexScroll++;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) G.codexScroll--;
    if (G.codexScroll > rows - visRows) G.codexScroll = rows - visRows;
    if (G.codexScroll < 0) G.codexScroll = 0;
    float x0 = (VW - cols * cell) / 2.f, y0 = 24;
    int hov = -1;
    for (int r = 0; r < visRows; r++) {
        for (int c = 0; c < cols; c++) {
            int i = (r + G.codexScroll) * cols + c;
            if (i >= NWEAPON) break;
            float x = x0 + c * cell, y = y0 + r * 22;
            bool hv = hover(x, y, cell - 2, 20);
            if (hv) hov = i;
            DrawRectangle((int)x, (int)y, cell - 2, 20, hv ? rgba(70, 56, 96, 255) : rgba(36, 28, 50, 255));
            const SprRect *s = &SPR[WDEF[i].spr];
            float sc = fminf(1.f, fminf((cell - 4.f) / s->w, 17.f / s->h));
            float sx = x + (cell - 2) / 2.f - s->w * sc / 2, sy = y + 10 - s->h * sc / 2;
            if (weapon_is_found(i)) {
                spr_ui_scaled(WDEF[i].spr, sx, sy, sc, WHITE);
                DrawRectangle((int)x, (int)y + 18, cell - 2, 2, rarity_col(WDEF[i].rar));
            } else spr_ui_scaled(WDEF[i].spr, sx, sy, sc, rgba(0, 0, 0, 200));
        }
    }
    if (hov >= 0) {
        const WeaponDef *w = &WDEF[hov];
        float y = VH - 40;
        panel(10, y, VW - 20, 34, UI_BG, rarity_col(w->rar));
        if (weapon_is_found(hov)) {
            text(w->name, 16, y + 4, 10, rarity_col(w->rar));
            char s[128];
            snprintf(s, sizeof s, "%s   Damage %d%s   Energy %d   Crit %d%%   Rate %.1f/s", wclass_name(w->cls), w->dmg, w->count > 1 ? " (multi)" : "", w->cost, w->crit, w->rate);
            text(s, 16, y + 16, 10, UI_TXT);
        } else {
            text("???", 16, y + 4, 10, UI_DIM);
            text("Find this weapon in the dungeon to reveal it.", 16, y + 16, 10, UI_DIM);
        }
    } else text_csh("Scroll to browse.  Esc or E to close.", VW / 2.f, VH - 20, 10, UI_DIM);
    if (gtime != G.openT && (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_E))) { G.codexOpen = 0; sfx(S_pause_out, 0.5f, 1.f); }
}

// ---------------------------------------------------------------- dev menu (code 2323)
static int devWeapon = 0;
void ui_dev(void) {
    const char *items[10] = {"God mode", "+1000 gems", "+500 gold", "Full heal + energy", "Give weapon", "Unlock all heroes", "Kill room enemies", "Skip to next floor", "Reveal whole codex", "Close"};
    float w = 230, h = 10 * 14 + 30;
    float x = VW / 2.f - w / 2, y = VH / 2.f - h / 2;
    panel(x, y, w, h, rgba(20, 30, 24, 235), rgba(90, 220, 120, 255));
    text_csh("DEV MENU (2323)", VW / 2.f, y + 5, 10, rgba(120, 255, 150, 255));
    for (int i = 0; i < 10; i++) {
        float yy = y + 20 + i * 14;
        bool hv = hover(x + 6, yy - 2, w - 12, 13);
        if (hv) G.devSel = i;
        Color c = i == G.devSel ? rgba(255, 240, 120, 255) : UI_TXT;
        char lab[96];
        if (i == 0) snprintf(lab, sizeof lab, "God mode: %s", G.devGod ? "ON" : "OFF");
        else if (i == 4) snprintf(lab, sizeof lab, "Give weapon: < %s >", WDEF[devWeapon].name);
        else snprintf(lab, sizeof lab, "%s", items[i]);
        text(lab, x + 10, yy, 10, i == 4 ? (i == G.devSel ? c : rarity_col(WDEF[devWeapon].rar)) : c);
        bool go = (hv && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || (i == G.devSel && IsKeyPressed(KEY_ENTER));
        if (i == 4 && i == G.devSel) {
            if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) || (hv && GetMouseWheelMove() > 0)) devWeapon = (devWeapon + NWEAPON - 1) % NWEAPON;
            if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || (hv && GetMouseWheelMove() < 0)) devWeapon = (devWeapon + 1) % NWEAPON;
        }
        if (!go) continue;
        sfx(S_menu_sel, 0.5f, 1.f);
        switch (i) {
        case 0: G.devGod = !G.devGod; break;
        case 1: SD.gems += 1000; save_write(); break;
        case 2: P.gold += 500; break;
        case 3: P.hp = P.hpMax; P.armor = P.armorMax; P.energy = P.energyMax; break;
        case 4: fw_drop(devWeapon, (Vector2){P.pos.x + 14 * P.face, P.pos.y + 4}, 0); weapon_found(devWeapon); break;
        case 5: SD.unlocked = (1u << NHERO) - 1; save_write(); break;
        case 6:
            for (int k = 0; k < MAX_EN; k++)
                if (en[k].on && !(EDEF[en[k].type].flags & EF_DUMMY)) { en[k].spawnT = 0; damage_enemy(&en[k], 999999, 0, false, (Vector2){0, 0}, 0); }
            break;
        case 7: if (G.state == ST_PLAY) { G.devOpen = 0; G.fadeDir = 1; G.fadeAction = 2; } break;
        case 8: memset(SD.found, 0xff, sizeof SD.found); save_write(); break;
        case 9: G.devOpen = 0; break;
        }
    }
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) G.devSel = (G.devSel + 9) % 10;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) G.devSel = (G.devSel + 1) % 10;
    if (IsKeyPressed(KEY_ESCAPE)) G.devOpen = 0;
}

void ui_upgrade(void) {
    int h = P.hero, lv = hero_lv(h);
    const HeroDef *d = &HDEF[h];
    DrawRectangle(0, 0, VW, VH, rgba(8, 4, 14, 205));
    float w = 320, hh = 226;
    float x = roundf(VW / 2.f - w / 2), y = roundf(VH / 2.f - hh / 2);
    panel(x, y, w, hh, UI_BG, UI_GOLD);
    char s[96];
    snprintf(s, sizeof s, "%s %s", d->name, d->title);
    text(s, x + 8, y + 6, 10, UI_GOLD);
    snprintf(s, sizeof s, "Lv %d / %d", lv, HERO_MAXLV);
    text(s, x + w - 8 - text_w(s, 10), y + 6, 10, lv >= HERO_MAXLV ? rgba(255, 170, 60, 255) : rgba(140, 220, 255, 255));

    int base = G_HERO_VANGUARD + h * G_HERO_VANGUARD_N;
    float bob = sinf(gtime * 3) * 1.5f;
    panel(x + 8, y + 20, 56, 64, rgba(30, 24, 42, 255), UI_BD);
    spr_ui_scaled(base + ((int)(gtime * 4) % 2), x + 36 - SPR[base].w * 1.5f, y + 50 - SPR[base].h * 1.5f + bob, 3.f, WHITE);

    int hp0, ar0, en0, cr0, hp1, ar1, en1, cr1;
    float cd0, cd1;
    hero_stats(h, lv, &hp0, &ar0, &en0, &cr0, &cd0);
    hero_stats(h, lv < HERO_MAXLV ? lv + 1 : lv, &hp1, &ar1, &en1, &cr1, &cd1);
    const char *names[5] = {"Max HP", "Max armor", "Max energy", "Crit chance", "Skill cooldown"};
    char now[5][24], add[5][24];
    int v0[4] = {hp0, ar0, en0, cr0}, v1[4] = {hp1, ar1, en1, cr1};
    for (int k = 0; k < 4; k++) {
        snprintf(now[k], 24, k == 3 ? "%d%%" : "%d", v0[k]);
        add[k][0] = 0;
        if (v1[k] > v0[k]) snprintf(add[k], 24, k == 3 ? "+%d%%" : "+%d", v1[k] - v0[k]);
    }
    snprintf(now[4], 24, "%.1fs", cd0);
    add[4][0] = 0;
    if (cd1 < cd0) snprintf(add[4], 24, "-%.1fs", cd0 - cd1);
    for (int k = 0; k < 5; k++) {
        float yy = y + 22 + k * 12;
        text(names[k], x + 72, yy, 10, UI_DIM);
        text(now[k], x + 160, yy, 10, UI_TXT);
        if (add[k][0]) text(add[k], x + 160 + text_w(now[k], 10) + 6, yy, 10, rgba(120, 240, 120, 255));
    }
    const char *wn0 = hero_start_weapon(h, lv), *wn1 = hero_start_weapon(h, lv < HERO_MAXLV ? lv + 1 : lv);
    text("Starter", x + 72, y + 82, 10, UI_DIM);
    text(wn0, x + 116, y + 82, 10, rarity_col(WDEF[weapon_by_name(wn0)].rar));
    if (wn1 != wn0) {
        snprintf(s, sizeof s, "> %s", wn1);
        text(s, x + 116 + text_w(wn0, 10) + 5, y + 82, 10, rgba(120, 240, 120, 255));
    }
    snprintf(s, sizeof s, "Skill: %s", d->skill);
    text(s, x + 72, y + 95, 10, rgba(140, 220, 255, 255));

    float ly = y + 110;
    for (int L = 2; L <= HERO_MAXLV; L++) {
        int row = L - 2, col = row / 4, r = row % 4;
        float xx = x + 8 + col * 154, yy = ly + r * 13;
        bool got = L <= lv, next = L == lv + 1;
        Color c = got ? rgba(120, 220, 120, 255) : next ? UI_GOLD : UI_DIM;
        DrawRectangle((int)xx, (int)yy + 2, 7, 7, rgba(20, 16, 26, 255));
        DrawRectangleLines((int)xx, (int)yy + 2, 7, 7, c);
        if (got) DrawRectangle((int)xx + 2, (int)yy + 4, 3, 3, c);
        snprintf(s, sizeof s, "Lv%d %s", L, hero_up_desc(L));
        text(s, xx + 11, yy, 10, c);
    }

    int cost = hero_up_cost(lv);
    bool maxed = lv >= HERO_MAXLV, afford = SD.gems >= cost;
    float bw = 150, bh = 22, bx = roundf(x + w / 2 - bw / 2), by = y + hh - 52;
    bool hv = !maxed && hover(bx, by, bw, bh);
    panel(bx, by, bw, bh, hv && afford ? rgba(70, 56, 30, 255) : rgba(34, 28, 44, 255), maxed ? rgba(255, 170, 60, 255) : afford ? UI_GOLD : rgba(140, 70, 70, 255));
    if (maxed) text_csh("MAX LEVEL", bx + bw / 2, by + 6, 10, rgba(255, 170, 60, 255));
    else {
        snprintf(s, sizeof s, "UPGRADE   %d", cost);
        float tw = text_w(s, 10) + 12;
        text(s, bx + bw / 2 - tw / 2, by + 6, 10, afford ? UI_GOLD : rgba(255, 120, 110, 255));
        spr_ui(G_GEM, bx + bw / 2 + tw / 2 - 9, by + 6, WHITE);
    }
    snprintf(s, sizeof s, "You have %d", SD.gems);
    float tw2 = text_w(s, 10) + 12;
    text(s, x + w / 2 - tw2 / 2, by + bh + 5, 10, UI_TXT);
    spr_ui(G_GEM, x + w / 2 + tw2 / 2 - 9, by + bh + 5, WHITE);
    text_csh("Applies to new runs  -  ESC / right-click to close", x + w / 2, y + hh - 12, 10, UI_DIM);

    bool buy = !maxed && ((hv && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(KEY_ENTER));
    if (buy) {
        if (hero_upgrade(h)) {
            Vector2 pp = P.pos;
            player_reset(h, false);
            P.pos = pp;
            P.invT = 0;
            sfx(S_levelup, 0.7f, 1.f);
            part_burst(P.pos, 30, 90, 0.8f, 2, rgba(255, 230, 140, 255), PA_DOT);
            char sb[48];
            snprintf(sb, sizeof sb, "Lv %d  -  %s", hero_lv(h), hero_up_desc(hero_lv(h)));
            ui_banner(d->name, sb);
        } else {
            sfx(S_error, 0.5f, 1.f);
            ui_msg("Not enough gems");
        }
    }
    if (gtime != G.openT && (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_E) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))) {
        G.upgOpen = 0;
        sfx(S_pause_out, 0.5f, 1.f);
    }
}
