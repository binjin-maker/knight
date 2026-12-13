#include "game.h"

#ifdef _WIN32
#define KS_RSEC ".section .rdata,\"dr\"\n"
#else
#define KS_RSEC ".section .rodata\n"
#endif
#define INCBIN(sym, file)                                                                                         \
    __asm__(KS_RSEC ".balign 16\n.globl " #sym "\n" #sym ":\n.incbin \"" file "\"\n.globl " #sym "_end\n" #sym \
            "_end:\n.byte 0\n.text\n");                                                                            \
    extern const unsigned char sym[], sym##_end[];

#define X(n) INCBIN(sfxd_##n, "res/sfx/" #n ".ogg")
#include "sfx_list.h"
#undef X

INCBIN(mu_title, "res/music/title.ogg")
INCBIN(mu_lobby, "res/music/lobby.ogg")
INCBIN(mu_forest_a, "res/music/forest_a.ogg")
INCBIN(mu_forest_b, "res/music/forest_b.ogg")
INCBIN(mu_forest_c, "res/music/forest_c.ogg")
INCBIN(mu_ice_a, "res/music/ice_a.ogg")
INCBIN(mu_ice_b, "res/music/ice_b.ogg")
INCBIN(mu_ice_c, "res/music/ice_c.ogg")
INCBIN(mu_crypt_a, "res/music/crypt_a.ogg")
INCBIN(mu_crypt_b, "res/music/crypt_b.ogg")
INCBIN(mu_crypt_c, "res/music/crypt_c.ogg")
INCBIN(mu_desert_a, "res/music/desert_a.ogg")
INCBIN(mu_desert_b, "res/music/desert_b.ogg")
INCBIN(mu_desert_c, "res/music/desert_c.ogg")
INCBIN(mu_swamp_a, "res/music/swamp_a.ogg")
INCBIN(mu_swamp_b, "res/music/swamp_b.ogg")
INCBIN(mu_swamp_c, "res/music/swamp_c.ogg")
INCBIN(mu_volcano_a, "res/music/volcano_a.ogg")
INCBIN(mu_volcano_b, "res/music/volcano_b.ogg")
INCBIN(mu_volcano_c, "res/music/volcano_c.ogg")
INCBIN(mu_castle_a, "res/music/castle_a.ogg")
INCBIN(mu_castle_b, "res/music/castle_b.ogg")
INCBIN(mu_castle_c, "res/music/castle_c.ogg")
INCBIN(mu_lab_a, "res/music/lab_a.ogg")
INCBIN(mu_lab_b, "res/music/lab_b.ogg")
INCBIN(mu_lab_c, "res/music/lab_c.ogg")
INCBIN(mu_boss1, "res/music/boss1.ogg")
INCBIN(mu_boss2, "res/music/boss2.ogg")
INCBIN(mu_boss3, "res/music/boss3.ogg")
INCBIN(mu_boss3b, "res/music/boss3b.ogg")
INCBIN(mu_ending, "res/music/ending.ogg")

static const unsigned char *const MD[MU_COUNT] = {mu_title, mu_lobby, mu_forest_a, mu_forest_b, mu_forest_c, mu_ice_a, mu_ice_b, mu_ice_c, mu_crypt_a, mu_crypt_b, mu_crypt_c, mu_desert_a, mu_desert_b, mu_desert_c, mu_swamp_a, mu_swamp_b, mu_swamp_c, mu_volcano_a, mu_volcano_b, mu_volcano_c, mu_castle_a, mu_castle_b, mu_castle_c, mu_lab_a, mu_lab_b, mu_lab_c, mu_boss1, mu_boss2, mu_boss3, mu_boss3b, mu_ending};
static const unsigned char *const ME[MU_COUNT] = {mu_title_end, mu_lobby_end, mu_forest_a_end, mu_forest_b_end, mu_forest_c_end, mu_ice_a_end, mu_ice_b_end, mu_ice_c_end, mu_crypt_a_end, mu_crypt_b_end, mu_crypt_c_end, mu_desert_a_end, mu_desert_b_end, mu_desert_c_end, mu_swamp_a_end, mu_swamp_b_end, mu_swamp_c_end, mu_volcano_a_end, mu_volcano_b_end, mu_volcano_c_end, mu_castle_a_end, mu_castle_b_end, mu_castle_c_end, mu_lab_a_end, mu_lab_b_end, mu_lab_c_end, mu_boss1_end, mu_boss2_end, mu_boss3_end, mu_boss3b_end, mu_ending_end};
static const unsigned char *const SD_[S_COUNT] = {
#define X(n) sfxd_##n,
#include "sfx_list.h"
#undef X
};
static const unsigned char *const SE_[S_COUNT] = {
#define X(n) sfxd_##n##_end,
#include "sfx_list.h"
#undef X
};
static const char *const SNAMES[S_COUNT] = {
#define X(n) #n,
#include "sfx_list.h"
#undef X
};

#define VOICES 5
static Sound snd[S_COUNT][VOICES];
static int sndNext[S_COUNT];
static float sndLast[S_COUNT];
static bool sndOK;
static int swMap[SW_COUNT];

static Music mus[MU_COUNT];
static bool musOK[MU_COUNT];
static float musVol[MU_COUNT];
static int musCur = -1;
static float musFadeSpd = 1.f, duckV = 1.f, duckTarget = 1.f;

void audio_init(void) {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    for (int i = 0; i < S_COUNT; i++) {
        Wave w = LoadWaveFromMemory(".ogg", SD_[i], (int)(SE_[i] - SD_[i]));
        snd[i][0] = LoadSoundFromWave(w);
        UnloadWave(w);
        for (int v = 1; v < VOICES; v++) snd[i][v] = LoadSoundAlias(snd[i][0]);
        sndLast[i] = -1;
    }
    for (int i = 0; i < SW_COUNT; i++) {
        swMap[i] = S_shot_light;
        for (int k = 0; k < S_COUNT; k++)
            if (!strcmp(SW_NAMES[i], SNAMES[k])) swMap[i] = k;
    }
    sndOK = true;
    SetAudioStreamBufferSizeDefault(8192);
    for (int i = 0; i < MU_COUNT; i++) {
        mus[i] = LoadMusicStreamFromMemory(".ogg", MD[i], (int)(ME[i] - MD[i]));
        musOK[i] = IsMusicValid(mus[i]);
        if (musOK[i]) mus[i].looping = i != MU_ENDING;
        if (getenv("KS_DBG")) fprintf(stderr, "music %d ok=%d len=%.1fs\n", i, musOK[i], musOK[i] ? GetMusicTimeLength(mus[i]) : 0.f);
    }
    SetAudioStreamBufferSizeDefault(2048);
}

void sfx(int id, float vol, float pitch) {
    if (!sndOK || id < 0 || id >= S_COUNT) return;
    float now = (float)GetTime();
    if (now - sndLast[id] < 0.028f) return;
    sndLast[id] = now;
    Sound s = snd[id][sndNext[id]];
    sndNext[id] = (sndNext[id] + 1) % VOICES;
    SetSoundVolume(s, clampf(vol * SV.volSfx, 0, 1));
    SetSoundPitch(s, pitch);
    PlaySound(s);
}

void sfx_at(int id, Vector2 p, float vol, float pitch) {
    float d = vdist(p, P.pos);
    float f = clampf(1.f - (d - 120) / 360.f, 0.15f, 1.f);
    sfx(id, vol * f, pitch);
}

void sfx_w(int swid, float vol) {
    if (swid < 0 || swid >= SW_COUNT) return;
    sfx(swMap[swid], vol, frange(0.94f, 1.06f));
}

void music_play(int track, float fade) {
    if (track == musCur) return;
    musCur = track;
    musFadeSpd = fade > 0.01f ? 1.f / fade : 100.f;
    if (track >= 0 && musOK[track]) {
        if (musVol[track] <= 0.001f) {
            SeekMusicStream(mus[track], 0);
            PlayMusicStream(mus[track]);
        }
    }
}

void music_duck(float d) { duckTarget = d; }

void music_update(float dt) {
    duckV += (duckTarget - duckV) * clampf(dt * 4, 0, 1);
    for (int i = 0; i < MU_COUNT; i++) {
        if (!musOK[i]) continue;
        float tgt = i == musCur ? 1.f : 0.f;
        float d = tgt - musVol[i];
        float sp = musFadeSpd * dt;
        musVol[i] += d > 0 ? fminf(d, sp) : fmaxf(d, -sp);
        if (musVol[i] <= 0.001f && tgt == 0) {
            if (IsMusicStreamPlaying(mus[i])) StopMusicStream(mus[i]);
            musVol[i] = 0;
            continue;
        }
        if (!IsMusicStreamPlaying(mus[i])) {
            if (i == MU_ENDING && musVol[i] > 0.5f) continue;
            PlayMusicStream(mus[i]);
        }
        SetMusicVolume(mus[i], musVol[i] * SV.volMusic * duckV * 0.75f);
        UpdateMusicStream(mus[i]);
    }
}
