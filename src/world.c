#include "game.h"

unsigned char tile[MAP_H][MAP_W], tvar[MAP_H][MAP_W], door[MAP_H][MAP_W], thp[MAP_H][MAP_W];
signed char troom[MAP_H][MAP_W];
static signed char droom[MAP_H][MAP_W];
static unsigned char tdeco[MAP_H][MAP_W];
Room rooms[MAX_ROOMS];
int curBiome;
static int grid[GRID][GRID];

static const int GF[9] = {G_FLOOR0, G_FLOOR1, G_FLOOR2, G_FLOOR3, G_FLOOR4, G_FLOOR5, G_FLOOR6, G_FLOOR7, G_FLOOR8};
static const int GFACE[9] = {G_FACE0, G_FACE1, G_FACE2, G_FACE3, G_FACE4, G_FACE5, G_FACE6, G_FACE7, G_FACE8};
static const int GCAP[9] = {G_CAP0, G_CAP1, G_CAP2, G_CAP3, G_CAP4, G_CAP5, G_CAP6, G_CAP7, G_CAP8};
static const int GDOOR[9] = {G_DOOR0, G_DOOR1, G_DOOR2, G_DOOR3, G_DOOR4, G_DOOR5, G_DOOR6, G_DOOR7, G_DOOR8};
static const int GOBST[9] = {G_OBST0, G_OBST1, G_OBST2, G_OBST3, G_OBST4, G_OBST5, G_OBST6, G_OBST7, G_OBST8};
static const int GDECOR[9] = {G_DECOR0, G_DECOR1, G_DECOR2, G_DECOR3, G_DECOR4, G_DECOR5, G_DECOR6, G_DECOR7, G_DECOR8};
static Vector2 hallDais, hallRug, doomDais;
static unsigned char tbio[MAP_H][MAP_W];
static bool tbioOn;
typedef struct { int g; float x, y; } WallDecor;
static WallDecor hallWall[24];
static int nHallWall, hallX0 = -1, hallX1, hallY0;

static inline bool inb(int x, int y) { return x >= 0 && y >= 0 && x < MAP_W && y < MAP_H; }

bool tsolid(int tx, int ty) {
    if (!inb(tx, ty)) return true;
    unsigned char t = tile[ty][tx];
    if (t == T_FLOOR) return door[ty][tx] == 2;
    return true;
}

static bool tsolid_fly(int tx, int ty) {
    if (!inb(tx, ty)) return true;
    unsigned char t = tile[ty][tx];
    if (t == T_WALL || t == T_VOID) return true;
    return door[ty][tx] == 2;
}

bool tblock_bullet(int tx, int ty) { return tsolid(tx, ty); }

bool solid_at(float x, float y) { return tsolid((int)floorf(x / TILE), (int)floorf(y / TILE)); }

static bool box_hits(float x, float y, float r, bool fly) {
    int x0 = (int)floorf((x - r) / TILE), x1 = (int)floorf((x + r - 0.01f) / TILE);
    int y0 = (int)floorf((y - r) / TILE), y1 = (int)floorf((y + r - 0.01f) / TILE);
    for (int ty = y0; ty <= y1; ty++)
        for (int tx = x0; tx <= x1; tx++)
            if (fly ? tsolid_fly(tx, ty) : tsolid(tx, ty)) return true;
    return false;
}

bool box_free(float x, float y, float r, bool fly) { return !box_hits(x, y, r, fly); }

Vector2 find_free_spot(Vector2 p, float r, bool fly, int room) {
    if (box_free(p.x, p.y, r, fly) && (room < 0 || in_room(room, p, r))) return p;
    for (float rad = 4; rad <= 96; rad += 4) {
        int n = (int)(rad * 0.8f) + 6;
        float off = frand() * 6.2832f;
        for (int k = 0; k < n; k++) {
            float a = off + k * 6.2832f / n;
            Vector2 q = {p.x + cosf(a) * rad, p.y + sinf(a) * rad};
            if (box_free(q.x, q.y, r, fly) && (room < 0 || in_room(room, q, r + 1))) return q;
        }
    }
    return room >= 0 ? room_center(room) : p;
}

static bool move_axis(Vector2 *p, float d, bool xAxis, float r, bool fly) {
    if (d == 0) return false;
    Vector2 n = *p;
    if (xAxis) n.x += d; else n.y += d;
    if (!box_hits(n.x, n.y, r, fly)) { *p = n; return false; }
    float s = d > 0 ? 1.f : -1.f, left = fabsf(d);
    while (left > 0) {
        float m = fminf(left, 0.5f);
        Vector2 q = *p;
        if (xAxis) q.x += s * m; else q.y += s * m;
        if (box_hits(q.x, q.y, r, fly)) break;
        *p = q;
        left -= m;
    }
    return true;
}

bool move_circle(Vector2 *p, Vector2 d, float r) {
    bool h = move_axis(p, d.x, true, r, false);
    h |= move_axis(p, d.y, false, r, false);
    return h;
}

bool move_circle_fly(Vector2 *p, Vector2 d, float r) {
    bool h = move_axis(p, d.x, true, r, true);
    h |= move_axis(p, d.y, false, r, true);
    return h;
}

int room_of_tile(int tx, int ty) {
    if (!inb(tx, ty)) return -1;
    return troom[ty][tx];
}

int room_of(Vector2 p) {
    for (int i = 0; i < G.nrooms; i++) {
        Room *r = &rooms[i];
        if (p.x >= r->x * TILE && p.x < (r->x + r->w) * TILE && p.y >= r->y * TILE && p.y < (r->y + r->h) * TILE) return i;
    }
    return -1;
}

bool in_room(int ri, Vector2 p, float m) {
    if (ri < 0) return false;
    Room *r = &rooms[ri];
    return p.x >= r->x * TILE + m && p.x < (r->x + r->w) * TILE - m && p.y >= r->y * TILE + m && p.y < (r->y + r->h) * TILE - m;
}

Vector2 room_center(int ri) {
    Room *r = &rooms[ri];
    return (Vector2){(r->x + r->w / 2) * TILE + 8.f, (r->y + r->h / 2) * TILE + 8.f};
}

Vector2 room_rand_pos(int ri, float margin) {
    Room *r = &rooms[ri];
    for (int k = 0; k < 200; k++) {
        float x = frange(r->x * TILE + margin, (r->x + r->w) * TILE - margin);
        float y = frange(r->y * TILE + margin, (r->y + r->h) * TILE - margin);
        if (!box_hits(x, y, 7, false)) return (Vector2){x, y};
    }
    return room_center(ri);
}

bool line_clear(Vector2 a, Vector2 b) {
    float x0 = a.x / TILE, y0 = a.y / TILE, x1 = b.x / TILE, y1 = b.y / TILE;
    int tx = (int)floorf(x0), ty = (int)floorf(y0), ex = (int)floorf(x1), ey = (int)floorf(y1);
    float dx = x1 - x0, dy = y1 - y0;
    int sx = dx > 0 ? 1 : -1, sy = dy > 0 ? 1 : -1;
    float tdx = fabsf(dx) > 1e-6f ? fabsf(1.f / dx) : 1e30f, tdy = fabsf(dy) > 1e-6f ? fabsf(1.f / dy) : 1e30f;
    float tmx = fabsf(dx) > 1e-6f ? (dx > 0 ? (tx + 1 - x0) : (x0 - tx)) * tdx : 1e30f;
    float tmy = fabsf(dy) > 1e-6f ? (dy > 0 ? (ty + 1 - y0) : (y0 - ty)) * tdy : 1e30f;
    for (int guard = 0; (tx != ex || ty != ey) && guard < 600; guard++) {
        if (tmx < tmy) { tmx += tdx; tx += sx; } else { tmy += tdy; ty += sy; }
        if (tx == ex && ty == ey) break;
        if (tsolid(tx, ty)) return false;
    }
    return true;
}

bool sight_clear(Vector2 a, Vector2 b) {
    if (line_clear(a, b)) return true;
    float d = vdist(a, b);
    if (d < 1) return true;
    Vector2 n = {-(b.y - a.y) / d * 3.f, (b.x - a.x) / d * 3.f};
    return line_clear((Vector2){a.x + n.x, a.y + n.y}, (Vector2){b.x + n.x, b.y + n.y}) ||
           line_clear((Vector2){a.x - n.x, a.y - n.y}, (Vector2){b.x - n.x, b.y - n.y});
}

bool walk_clear(Vector2 a, Vector2 b, float r) {
    float d = vdist(a, b);
    int n = (int)(d / 3) + 1;
    for (int i = 1; i <= n; i++) {
        float t = (float)i / n;
        if (box_hits(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, r * 0.9f, false)) return false;
    }
    return true;
}

static short flowd[MAP_H][MAP_W];
static int flowPX = -999, flowPY = -999, flowQ[MAP_W * MAP_H];
static float flowAge = 99;

void flow_update(float dt) {
    flowAge += dt;
    int px = (int)floorf(P.pos.x / TILE), py = (int)floorf(P.pos.y / TILE);
    if (px == flowPX && py == flowPY && flowAge < 0.25f) return;
    flowPX = px; flowPY = py; flowAge = 0;
    memset(flowd, 0xff, sizeof flowd);
    if (!inb(px, py)) return;
    int qh = 0, qt = 0;
    flowd[py][px] = 0;
    flowQ[qt++] = py * MAP_W + px;
    static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    while (qh < qt) {
        int id = flowQ[qh++], x = id % MAP_W, y = id / MAP_W;
        short nd = (short)(flowd[y][x] + 1);
        if (nd > 90) continue;
        for (int k = 0; k < 4; k++) {
            int nx = x + D4[k][0], ny = y + D4[k][1];
            if (!inb(nx, ny) || flowd[ny][nx] >= 0 || tsolid(nx, ny)) continue;
            flowd[ny][nx] = nd;
            flowQ[qt++] = ny * MAP_W + nx;
        }
    }
}

bool flow_dir(Vector2 from, Vector2 *out) {
    int tx = (int)floorf(from.x / TILE), ty = (int)floorf(from.y / TILE);
    if (!inb(tx, ty)) return false;
    int best = flowd[ty][tx] >= 0 ? flowd[ty][tx] : 32767, bx = tx, by = ty;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int nx = tx + dx, ny = ty + dy;
            if ((!dx && !dy) || !inb(nx, ny) || flowd[ny][nx] < 0) continue;
            if (dx && dy && (tsolid(tx + dx, ty) || tsolid(tx, ty + dy))) continue;
            if (flowd[ny][nx] < best) { best = flowd[ny][nx]; bx = nx; by = ny; }
        }
    if (bx == tx && by == ty) return false;
    Vector2 c = {bx * TILE + 8.f, by * TILE + 8.f};
    float d = vdist(from, c);
    if (d < 0.5f) return false;
    *out = (Vector2){(c.x - from.x) / d, (c.y - from.y) / d};
    return true;
}

float ray_wall(Vector2 a, float ang, float maxd) {
    Vector2 d = vpolar(ang, 2);
    Vector2 p = a;
    for (float t = 0; t < maxd; t += 2) {
        p.x += d.x;
        p.y += d.y;
        int tx = (int)floorf(p.x / TILE), ty = (int)floorf(p.y / TILE);
        if (tblock_bullet(tx, ty)) return t;
    }
    return maxd;
}

void room_lock(int ri, bool lock) {
    Room *r = &rooms[ri];
    for (int y = r->y - 1; y <= r->y + r->h; y++)
        for (int x = r->x - 1; x <= r->x + r->w; x++)
            if (inb(x, y) && door[y][x] && droom[y][x] == ri) door[y][x] = lock ? 2 : 1;
    if (lock) {
        // push player out of closing doors into the room
        int tx = (int)(P.pos.x / TILE), ty = (int)(P.pos.y / TILE);
        if (door[ty][tx] == 2) P.pos = room_center(ri);
    }
}

static void put_obst(int x, int y, int kind, int var) {
    if (!inb(x, y) || tile[y][x] != T_FLOOR || door[y][x]) return;
    tile[y][x] = (unsigned char)kind;
    tvar[y][x] = (unsigned char)((tvar[y][x] & 7) | (var << 3));
    thp[y][x] = kind == T_CRATE ? 18 : kind == T_BARREL ? 10 : 0;
    tdeco[y][x] = 0;
}

static void layout_room(int ri) {
    Room *r = &rooms[ri];
    int cx = r->x + r->w / 2, cy = r->y + r->h / 2;
    int hw = r->w / 2, hh = r->h / 2;
    int L = r->layout;
    unsigned char mark[24][24];
    memset(mark, 0, sizeof mark);
    // quadrant design (top-left), mirrored to all four
    switch (L) {
    case 1:
        for (int dy = 0; dy < 2; dy++)
            for (int dx = 0; dx < 2; dx++) mark[hh / 2 - 1 + dy][hw / 2 - 1 + dx] = 1;
        break;
    case 2:
        for (int dx = 3; dx < hw - 1; dx++) mark[hh - 3][dx] = 2;
        break;
    case 3:
        for (int k = 0; k < 3 + rand() % 3; k++) {
            int qx = irange(2, hw - 2), qy = irange(2, hh - 2);
            mark[qy][qx] = 2;
        }
        if (rand() % 3 == 0) mark[irange(2, hh - 2)][irange(2, hw - 2)] = 3;
        break;
    case 4:
        for (int k = 0; k < 3; k++) mark[2][2 + k] = 1, mark[2 + k][2] = 1;
        break;
    case 5:
        mark[hh - 3][hw - 3] = 1;
        mark[2][hw - 3] = 2;
        mark[hh - 3][2] = 2;
        break;
    case 6:
        for (int dx = 2; dx < hw - 1; dx += 2) mark[2][dx] = 1;
        break;
    case 7:
        mark[hh / 2][hw / 2] = 3;
        mark[hh / 2][hw / 2 + 1] = 2;
        mark[hh / 2 + 1][hw / 2] = 2;
        break;
    default: break;
    }
    int solidVar = rand() % 2 ? 1 : 2;
    for (int qy = 0; qy < hh; qy++)
        for (int qx = 0; qx < hw; qx++) {
            if (!mark[qy][qx]) continue;
            int pts[4][2] = {{r->x + qx, r->y + qy}, {r->x + r->w - 1 - qx, r->y + qy}, {r->x + qx, r->y + r->h - 1 - qy}, {r->x + r->w - 1 - qx, r->y + r->h - 1 - qy}};
            for (int k = 0; k < 4; k++) {
                int x = pts[k][0], y = pts[k][1];
                if (abs(x - cx) <= 1 || abs(y - cy) <= 1) continue;
                if (x <= r->x || y <= r->y || x >= r->x + r->w - 1 || y >= r->y + r->h - 1) continue;
                if (mark[qy][qx] == 1) put_obst(x, y, T_BLOCK, solidVar);
                else if (mark[qy][qx] == 2) put_obst(x, y, T_CRATE, 0);
                else put_obst(x, y, T_BARREL, 3);
            }
        }
}

static void carve_room(int ri) {
    Room *r = &rooms[ri];
    for (int y = r->y; y < r->y + r->h; y++)
        for (int x = r->x; x < r->x + r->w; x++) {
            tile[y][x] = T_FLOOR;
            troom[y][x] = (signed char)ri;
        }
}

static void carve_corridor(int a, int b) {
    Room *A = &rooms[a], *B = &rooms[b];
    if (A->gy == B->gy) {
        if (A->gx > B->gx) { Room *t = A; A = B; B = t; int ti = a; a = b; b = ti; }
        int cy = A->y + A->h / 2;
        for (int x = A->x + A->w; x <= B->x - 1; x++)
            for (int y = cy - 1; y <= cy + 1; y++) {
                tile[y][x] = T_FLOOR;
                if (x == A->x + A->w) { door[y][x] = 1; droom[y][x] = (signed char)a; troom[y][x] = -2; }
                else if (x == B->x - 1) { door[y][x] = 1; droom[y][x] = (signed char)b; troom[y][x] = -2; }
                else troom[y][x] = -2;
            }
        A->link[1] = b;
        B->link[3] = a;
    } else {
        if (A->gy > B->gy) { Room *t = A; A = B; B = t; int ti = a; a = b; b = ti; }
        int cx = A->x + A->w / 2;
        for (int y = A->y + A->h; y <= B->y - 1; y++)
            for (int x = cx - 1; x <= cx + 1; x++) {
                tile[y][x] = T_FLOOR;
                if (y == A->y + A->h) { door[y][x] = 1; droom[y][x] = (signed char)a; troom[y][x] = -2; }
                else if (y == B->y - 1) { door[y][x] = 1; droom[y][x] = (signed char)b; troom[y][x] = -2; }
                else troom[y][x] = -2;
            }
        A->link[2] = b;
        B->link[0] = a;
    }
}

static void finish_map(void) {
    for (int y = 1; y < MAP_H - 1; y++)
        for (int x = 1; x < MAP_W - 1; x++) {
            if (tile[y][x] != T_VOID) continue;
            bool nb = false;
            for (int dy = -1; dy <= 1 && !nb; dy++)
                for (int dx = -1; dx <= 1; dx++)
                    if (tile[y + dy][x + dx] != T_VOID && tile[y + dy][x + dx] != T_WALL) { nb = true; break; }
            if (nb) tile[y][x] = T_WALL;
        }
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            if (tile[y][x] == T_WALL) {
                tvar[y][x] = (unsigned char)(rand() % 4);
                if (y + 1 < MAP_H && tile[y + 1][x] == T_FLOOR && troom[y + 1][x] >= 0 && !door[y + 1][x] && rand() % 7 == 0 && (x % 2 == 0)) tvar[y][x] |= 0x80;
            } else if (tile[y][x] == T_FLOOR) {
                int r = rand() % 100;
                int v = r < 55 ? 0 : r < 70 ? 1 : r < 80 ? 2 : r < 86 ? 3 : r < 92 ? 4 : r < 95 ? 5 : r < 98 ? 6 : 7;
                tvar[y][x] = (unsigned char)v;
                if (!door[y][x] && rand() % 100 < 9) tdeco[y][x] = (unsigned char)(1 + rand() % G_DECOR0_N);
            }
        }
}

static void reset_map(void) {
    memset(tile, T_VOID, sizeof tile);
    memset(tvar, 0, sizeof tvar);
    memset(door, 0, sizeof door);
    memset(thp, 0, sizeof thp);
    memset(tdeco, 0, sizeof tdeco);
    memset(troom, -1, sizeof troom);
    memset(droom, -1, sizeof droom);
    memset(rooms, 0, sizeof rooms);
    tbioOn = false;
    doomDais = (Vector2){-999, -999};
    for (int y = 0; y < GRID; y++)
        for (int x = 0; x < GRID; x++) grid[y][x] = -1;
    G.nrooms = 0;
}

static int add_room(int gx, int gy, int type) {
    int i = G.nrooms++;
    Room *r = &rooms[i];
    r->gx = gx;
    r->gy = gy;
    r->type = type;
    for (int k = 0; k < 4; k++) r->link[k] = -1;
    grid[gy][gx] = i;
    return i;
}

static void size_room(int i) {
    Room *r = &rooms[i];
    int w = 11, h = 11;
    switch (r->type) {
    case R_COMBAT: w = 15 + 2 * irange(0, 3); h = 13 + 2 * irange(0, 2); break;
    case R_BOSS: w = 27; h = 23; break;
    case R_SHOP: w = G.mode == MODE_DOOM ? 19 : 13; h = 11; break;
    case R_LOBBY: w = 27; h = 17; break;
    default: break;
    }
    int cx = r->gx * CELL + CELL / 2 + 3, cy = r->gy * CELL + CELL / 2 + 3;
    r->w = w;
    r->h = h;
    r->x = cx - w / 2;
    r->y = cy - h / 2;
    r->layout = r->type == R_COMBAT ? irange(0, 7) : 0;
    r->state = (r->type == R_COMBAT || r->type == R_BOSS) ? 0 : 2;
}

static int bfs_far(int s, int *dist) {
    int q[MAX_ROOMS], qh = 0, qt = 0;
    for (int i = 0; i < G.nrooms; i++) dist[i] = -1;
    dist[s] = 0;
    q[qt++] = s;
    int far = s;
    while (qh < qt) {
        int c = q[qh++];
        if (dist[c] > dist[far]) far = c;
        for (int k = 0; k < 4; k++) {
            int n = rooms[c].link[k];
            if (n >= 0 && dist[n] < 0) { dist[n] = dist[c] + 1; q[qt++] = n; }
        }
    }
    return far;
}

static int degree(int i) {
    int d = 0;
    for (int k = 0; k < 4; k++) d += rooms[i].link[k] >= 0;
    return d;
}

static void props_clear(void) {
    memset(props, 0, sizeof props);
}

static int prop_add(int kind, int sub, Vector2 p, int room, int price) {
    for (int i = 0; i < MAX_PROP; i++) {
        if (props[i].on) continue;
        props[i] = (Prop){true, kind, sub, price, room, p, 0, false};
        return i;
    }
    return -1;
}

static void clear_entities(void) {
    enemies_clear();
    bullets_clear(false);
    memset(pick, 0, sizeof pick);
    memset(fw, 0, sizeof fw);
    memset(chests, 0, sizeof chests);
    memset(allies, 0, sizeof allies);
    memset(zones, 0, sizeof zones);
    memset(part, 0, sizeof part);
    memset(dnum, 0, sizeof dnum);
    beams_clear();
    props_clear();
    warns_clear();
}

static void populate_room(int i) {
    Room *r = &rooms[i];
    Vector2 c = room_center(i);
    switch (r->type) {
    case R_COMBAT: layout_room(i); break;
    case R_EXIT: prop_add(PR_PORTAL, 1, c, i, 0); break;
    case R_CHEST:
        r->rug = 1;
        chest_add(G.area >= 1 && rand() % 4 == 0 ? CH_IRON : CH_WEAPON, c, i);
        prop_add(PR_DECOR, G_CANDLE, (Vector2){c.x - 40, c.y - 26}, i, 0);
        prop_add(PR_DECOR, G_CANDLE, (Vector2){c.x + 40, c.y - 26}, i, 0);
        prop_add(PR_DECOR, G_GOLDPILE, (Vector2){c.x - 34, c.y + 22}, i, 0);
        prop_add(PR_DECOR, G_GOLDPILE + 1, (Vector2){c.x + 30, c.y + 24}, i, 0);
        prop_add(PR_DECOR, G_GOLDPILE + 1, (Vector2){c.x - 26, c.y - 30}, i, 0);
        break;
    case R_STATUE:
        r->rug = 3;
        prop_add(PR_STATUE, irange(0, 5), (Vector2){c.x, c.y - 8}, i, 0);
        break;
    case R_SHOP: {
        r->rug = 2;
        if (G.mode == MODE_DOOM) {
            prop_add(PR_MERCHANT, 0, (Vector2){c.x, c.y - 30}, i, 0);
            for (int k = -1; k <= 1; k += 2) {
                prop_add(PR_DECOR, G_CANDLE, (Vector2){c.x + k * 60, c.y - 30}, i, 0);
                prop_add(PR_DECOR, G_DOOMFIRE, (Vector2){c.x + k * 132, c.y - 52}, i, 0);
            }
            int disc = buff_has(B_HAGGLE) ? 70 : 100, dn = G.doomDun > 0 ? G.doomDun : 1;
            int ws[3];
            for (int k = 0; k < 3; k++) ws[k] = roll_weapon_doom(dn, ws, k);
            float tot = 16;
            for (int k = 0; k < 3; k++) tot += SPR[WDEF[ws[k]].spr].w;
            float x = c.x - 54 + tot / 2;
            for (int k = 0; k < 3; k++) {
                float wd = SPR[WDEF[ws[k]].spr].w;
                x -= wd / 2.f;
                int price = (20 + WDEF[ws[k]].rar * 16 + (dn - 1) * 6) * disc / 100;
                fw_drop(ws[k], (Vector2){roundf(x), c.y + 4}, price);
                x -= wd / 2.f + 8;
            }
            int pks[4] = {PK_HP_L, PK_MIX, PK_EN_L, rand() % 2 ? PK_HP_L : PK_EN_L};
            for (int q = 0; q < 4; q++)
                for (int k = 0; k < MAX_PICK; k++)
                    if (!pick[k].on) {
                        pick[k] = (Pickup){true, pks[q], 0, {c.x + 18 + q * 24, c.y + 4}, {0, 0}, 0, 0, 0, (14 + (dn - 1) * 3) * disc / 100};
                        break;
                    }
            break;
        }
        prop_add(PR_MERCHANT, 0, (Vector2){c.x, c.y - 30}, i, 0);
        prop_add(PR_DECOR, G_CANDLE, (Vector2){c.x - 48, c.y - 30}, i, 0);
        prop_add(PR_DECOR, G_CANDLE, (Vector2){c.x + 48, c.y - 30}, i, 0);
        int disc = buff_has(B_HAGGLE) ? 70 : 100;
        int ws[2] = {roll_weapon(G.area, 1), roll_weapon(G.area, 1)};
        float w0 = SPR[WDEF[ws[0]].spr].w, w1 = SPR[WDEF[ws[1]].spr].w;
        float xs[2] = {c.x - 4 - w1 - 6 - w0 / 2.f, c.x - 4 - w1 / 2.f};
        if (xs[0] > c.x - 42) { xs[0] = c.x - 42; xs[1] = c.x - 14; }
        for (int k = 0; k < 2; k++) {
            int price = (12 + WDEF[ws[k]].rar * 14 + G.area * 6) * disc / 100;
            fw_drop(ws[k], (Vector2){roundf(xs[k]), c.y + 4}, price);
        }
        int pk = rand() % 2 ? PK_HP_L : PK_MIX;
        int pks[2] = {pk, PK_EN_L};
        float px[2] = {c.x + 16, c.x + 40};
        for (int q = 0; q < 2; q++)
            for (int k = 0; k < MAX_PICK; k++)
                if (!pick[k].on) {
                    pick[k] = (Pickup){true, pks[q], 0, {px[q], c.y + 4}, {0, 0}, 0, 0, 0, (14 + G.area * 4) * disc / 100};
                    break;
                }
    } break;
    default: break;
    }
}

void world_gen(int area, int level) {
    reset_map();
    clear_entities();
    curBiome = G.biome[area];
    bool boss = level == 4;
    int sx = irange(0, GRID - 1), sy = irange(0, GRID - 1);
    if (boss) {
        sx = irange(1, 3);
        sy = 4;
        int s = add_room(sx, sy, R_START);
        int m = add_room(sx, 3, R_SHOP);
        int b = add_room(sx, 2, R_BOSS);
        int dirs[2] = {-1, 1};
        int side = dirs[rand() % 2];
        int extra = -1, extra2 = -1;
        if (sx + side >= 0 && sx + side < GRID) extra = add_room(sx + side, 3, R_CHEST);
        if (sx - side >= 0 && sx - side < GRID && rand() % 2) extra2 = add_room(sx - side, 3, R_STATUE);
        for (int i = 0; i < G.nrooms; i++) size_room(i);
        rooms[b].x = rooms[b].x;
        for (int i = 0; i < G.nrooms; i++) carve_room(i);
        carve_corridor(s, m);
        carve_corridor(m, b);
        if (extra >= 0) carve_corridor(m, extra);
        if (extra2 >= 0) carve_corridor(m, extra2);
        G.startRoom = s;
        G.bossRoom = b;
        G.exitRoom = -1;
    } else {
        int target = 9 + (area > 0) + (rand() % 2);
        add_room(sx, sy, R_START);
        int guard = 0;
        while (G.nrooms < target && guard++ < 500) {
            int from = rand() % G.nrooms;
            int d = rand() % 4;
            int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
            int nx = rooms[from].gx + dx[d], ny = rooms[from].gy + dy[d];
            if (nx < 0 || ny < 0 || nx >= GRID || ny >= GRID || grid[ny][nx] >= 0) continue;
            if (degree(from) >= 3) continue;
            int ni = add_room(nx, ny, R_COMBAT);
            rooms[from].link[d] = ni;
            rooms[ni].link[(d + 2) % 4] = from;
        }
        int dist[MAX_ROOMS];
        int ex = bfs_far(0, dist);
        rooms[ex].type = R_EXIT;
        int leaves[MAX_ROOMS], nl = 0, others[MAX_ROOMS], no = 0;
        for (int i = 1; i < G.nrooms; i++) {
            if (i == ex) continue;
            if (degree(i) == 1) leaves[nl++] = i; else others[no++] = i;
        }
        // every floor: one treasure room and one merchant, sometimes a statue and (deeper) a second treasure room
        int want[4], nw = 0;
        want[nw++] = R_CHEST;
        want[nw++] = R_SHOP;
        if (rand() % 2) want[nw++] = R_STATUE;
        if (area >= 1 && rand() % 100 < 35) want[nw++] = R_CHEST;
        int cand[MAX_ROOMS], nc = 0;
        for (int pass = 0; pass < 3; pass++)
            for (int i = 1; i < G.nrooms; i++) {
                if (i == ex) continue;
                bool leaf = degree(i) == 1;
                bool ok = pass == 0 ? (leaf && dist[i] >= 2) : pass == 1 ? leaf : dist[i] >= 1;
                if (!ok) continue;
                bool dup = false;
                for (int k = 0; k < nc; k++) if (cand[k] == i) dup = true;
                if (!dup) cand[nc++] = i;
            }
        int combats = G.nrooms - 2;
        for (int k = 0, w = 0; k < nc && w < nw; k++) {
            if (combats <= 3 && w >= 2) break;
            rooms[cand[k]].type = want[w++];
            combats--;
        }
        (void)leaves; (void)others; (void)nl; (void)no;
        int links[MAX_ROOMS][4];
        for (int i = 0; i < G.nrooms; i++)
            for (int k = 0; k < 4; k++) links[i][k] = rooms[i].link[k];
        for (int i = 0; i < G.nrooms; i++) size_room(i);
        for (int i = 0; i < G.nrooms; i++) carve_room(i);
        for (int i = 0; i < G.nrooms; i++) {
            for (int k = 0; k < 4; k++) rooms[i].link[k] = -1;
        }
        for (int i = 0; i < G.nrooms; i++)
            for (int k = 1; k <= 2; k++)
                if (links[i][k] >= 0) carve_corridor(i, links[i][k]);
        G.startRoom = 0;
        G.exitRoom = ex;
        G.bossRoom = -1;
    }
    finish_map();
    for (int i = 0; i < G.nrooms; i++) populate_room(i);
    rooms[G.startRoom].seen = rooms[G.startRoom].visited = true;
    P.pos = room_center(G.startRoom);
    P.vel = (Vector2){0, 0};
    cam = (Vector2){P.pos.x - VW / 2.f, P.pos.y - VH / 2.f};
    G.curRoom = G.startRoom;
    part_burst(P.pos, 30, 80, 0.8f, 2, rgba(180, 120, 255, 255), PA_DOT);
    part_add(PA_RING, P.pos, (Vector2){0, 0}, 0.6f, 40, rgba(200, 150, 255, 255));
}

int biome_area(int b) { return b <= 1 ? 0 : b <= 4 ? 1 : 2; }

int tbio_at(int x, int y) { return tbioOn ? tbio[y][x] : curBiome; }

int doom_arena_of(int room) {
    if (G.mode != MODE_DOOM || room < 0) return -1;
    for (int k = 0; k < 3; k++)
        if (G.doomArena[k] == room) return k;
    return -1;
}

void doom_reward(int ri, bool chest) {
    Vector2 c = room_center(ri);
    bool last = doom_arena_of(ri) == 2;
    if (chest) chest_add(CH_DOOM, (Vector2){last ? c.x - 36 : c.x, c.y + 12}, ri);
    if (last) prop_add(PR_PORTAL, 2, (Vector2){c.x + 36, c.y + 12}, ri, 0);
}

void world_gen_doom(void) {
    reset_map();
    clear_entities();
    static const int DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};
    int px[4], py[4];
    for (int tries = 0; tries < 400; tries++) {
        px[0] = irange(0, GRID - 1);
        py[0] = irange(0, GRID - 1);
        bool ok = true;
        for (int k = 1; k < 4 && ok; k++) {
            int dirs[4], nd = 0;
            for (int d = 0; d < 4; d++) {
                int nx = px[k - 1] + DX[d], ny = py[k - 1] + DY[d];
                if (nx < 0 || ny < 0 || nx >= GRID || ny >= GRID) continue;
                bool used = false;
                for (int j = 0; j < k; j++) used |= px[j] == nx && py[j] == ny;
                if (!used) dirs[nd++] = d;
            }
            if (!nd) { ok = false; break; }
            int d = dirs[rand() % nd];
            px[k] = px[k - 1] + DX[d];
            py[k] = py[k - 1] + DY[d];
        }
        if (ok) break;
    }
    int shop = add_room(px[0], py[0], R_SHOP);
    for (int k = 0; k < 3; k++) {
        int i = add_room(px[k + 1], py[k + 1], R_BOSS);
        int lo = k == 0 ? 0 : k == 1 ? 2 : 5, n = k == 0 ? 2 : 3, b;
        do b = lo + rand() % n; while (b == G.doomPrev[k]);
        rooms[i].biome = b;
        G.doomArena[k] = i;
        G.biome[k] = rooms[i].biome;
    }
    rooms[shop].biome = rooms[G.doomArena[0]].biome;
    for (int i = 0; i < G.nrooms; i++) size_room(i);
    for (int i = 0; i < G.nrooms; i++) carve_room(i);
    carve_corridor(shop, G.doomArena[0]);
    carve_corridor(G.doomArena[0], G.doomArena[1]);
    carve_corridor(G.doomArena[1], G.doomArena[2]);
    finish_map();
    populate_room(shop);
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            if (tile[y][x] == T_VOID) continue;
            int best = 0, bd = 1 << 30;
            for (int i = 0; i < G.nrooms; i++) {
                Room *r = &rooms[i];
                int dx = x < r->x ? r->x - x : x >= r->x + r->w ? x - (r->x + r->w - 1) : 0;
                int dy = y < r->y ? r->y - y : y >= r->y + r->h ? y - (r->y + r->h - 1) : 0;
                if (dx + dy < bd) { bd = dx + dy; best = i; }
            }
            tbio[y][x] = (unsigned char)rooms[best].biome;
        }
    tbioOn = true;
    Room *r = &rooms[shop];
    Vector2 c = room_center(shop);
    Vector2 sp = {c.x, c.y + 40};
    r->seen = r->visited = true;
    r->state = 2;
    for (int k = 0; k < 4; k++)
        if (r->link[k] >= 0) rooms[r->link[k]].seen = true;
    G.startRoom = shop;
    G.bossRoom = G.doomArena[2];
    G.exitRoom = -1;
    G.curRoom = shop;
    curBiome = r->biome;
    G.area = biome_area(curBiome);
    P.pos = sp;
    P.vel = (Vector2){0, 0};
    cam = (Vector2){P.pos.x - VW / 2.f, P.pos.y - VH / 2.f};
    part_burst(P.pos, 34, 90, 0.9f, 2, rgba(110, 255, 140, 255), PA_DOT);
    part_add(PA_RING, P.pos, (Vector2){0, 0}, 0.7f, 44, rgba(150, 255, 170, 255));
}

void doom_restore(void) {
    int n = G.doomRoom < 0 ? 0 : G.doomRoom > 3 ? 3 : G.doomRoom;
    for (int k = 0; k < n; k++) {
        Room *r = &rooms[G.doomArena[k]];
        r->state = 2;
        r->seen = r->visited = true;
        for (int j = 0; j < 4; j++)
            if (r->link[j] >= 0) rooms[r->link[j]].seen = true;
    }
    if (n == 0) return;
    int last = G.doomArena[n - 1];
    doom_reward(last, G.doomChest);
    Vector2 c = room_center(last);
    P.pos = (Vector2){c.x, c.y + 64};
    P.vel = (Vector2){0, 0};
    cam = (Vector2){P.pos.x - VW / 2.f, P.pos.y - VH / 2.f};
    memset(part, 0, sizeof part);
    part_burst(P.pos, 34, 90, 0.9f, 2, rgba(110, 255, 140, 255), PA_DOT);
    part_add(PA_RING, P.pos, (Vector2){0, 0}, 0.7f, 44, rgba(150, 255, 170, 255));
    G.curRoom = last;
    curBiome = rooms[last].biome;
    G.area = biome_area(curBiome);
}

static void solid_furniture(int tx, int ty) {
    if (!inb(tx, ty) || tile[ty][tx] != T_FLOOR) return;
    tile[ty][tx] = T_BLOCK;
    tvar[ty][tx] = (unsigned char)((tvar[ty][tx] & 7) | 0x40);
    tdeco[ty][tx] = 0;
}

static void wall_decor(int g, float x, float y) {
    if (nHallWall < 24) hallWall[nHallWall++] = (WallDecor){g, x, y};
}

static void floor_decor(int g, int tx, int ty, float oy) {
    prop_add(PR_DECOR, g, (Vector2){tx * TILE + 8.f, ty * TILE + oy}, 0, 0);
    solid_furniture(tx, ty);
}

void world_gen_lobby(void) {
    reset_map();
    clear_entities();
    curBiome = HALL_BIOME;
    add_room(2, 2, R_LOBBY);
    size_room(0);
    rooms[0].state = 2;
    carve_room(0);
    finish_map();
    Room *r = &rooms[0];
    int x0 = r->x, y0 = r->y, w = r->w, h = r->h;
    for (int y = y0 - 3; y <= y0 + h; y++)
        for (int x = x0 - 1; x <= x0 + w; x++) {
            if (y < y0) tile[y][x] = T_WALL;
            if (tile[y][x] == T_WALL) tvar[y][x] = (unsigned char)(rand() % 4);
            tdeco[y][x] = 0;
        }
    hallX0 = x0; hallX1 = x0 + w - 1; hallY0 = y0;
    nHallWall = 0;
    float L = x0 * TILE, wy = y0 * TILE;
    // back wall
    wall_decor(G_WINDOW, L + 56, wy - 17);
    wall_decor(G_WINDOW, L + 376, wy - 17);
    wall_decor(G_PAINTING, L + 136, wy - 22);
    wall_decor(G_PAINTING + 1, L + 296, wy - 22);
    wall_decor(G_SCONCE, L + 168, wy - 21);
    wall_decor(G_SCONCE, L + 264, wy - 21);
    wall_decor(G_BANNER, L + 184, wy - 28);
    wall_decor(G_BANNER + 1, L + 248, wy - 28);
    // furniture standing against it
    int mid = x0 + w / 2;
    prop_add(PR_DECOR, G_FIREPLACE, (Vector2){mid * TILE + 8.f, wy + 13}, 0, 0);
    for (int k = -1; k <= 1; k++) solid_furniture(mid + k, y0);
    floor_decor(G_PLANT, x0 + 1, y0, 13);
    floor_decor(G_BOOKSHELF, x0 + 6, y0, 12);
    floor_decor(G_BOOKSHELF + 1, x0 + 20, y0, 12);
    floor_decor(G_CLOCK, x0 + 25, y0, 12);
    // big rug with the heroes in a horseshoe around it
    hallRug = (Vector2){mid * TILE + 8.f, wy + 120};
    {
        const int N = 240;
        float a0 = 160 * DEG2RAD, a1 = 380 * DEG2RAD, len[241], rx = 126, ry = 72;
        len[0] = 0;
        for (int i = 1; i <= N; i++) {
            float pa = a0 + (a1 - a0) * (i - 1) / N, ca = a0 + (a1 - a0) * i / N;
            len[i] = len[i - 1] + hypotf(cosf(ca) * rx - cosf(pa) * rx, sinf(ca) * ry - sinf(pa) * ry);
        }
        int seg = 0;
        for (int k = 0; k < NHERO; k++) {
            float want = len[N] * k / (NHERO - 1);
            while (seg < N - 1 && len[seg + 1] < want) seg++;
            float f = (want - len[seg]) / fmaxf(len[seg + 1] - len[seg], 1e-4f);
            float ang = a0 + (a1 - a0) * (seg + f) / N;
            Vector2 hp = {roundf(hallRug.x + cosf(ang) * rx), roundf(hallRug.y + sinf(ang) * ry)};
            prop_add(PR_HERO, k, hp, 0, HDEF[k].price);
        }
    }
    // portal dais at the bottom, flanked by candles
    hallDais = (Vector2){mid * TILE + 8.f, wy + 222};
    prop_add(PR_PORTAL, 0, hallDais, 0, 0);
    prop_add(PR_DECOR, G_CANDLE, (Vector2){hallDais.x - 42, hallDais.y - 2}, 0, 0);
    prop_add(PR_DECOR, G_CANDLE, (Vector2){hallDais.x + 42, hallDais.y - 2}, 0, 0);
    // Die of Doom portal on the left
    doomDais = (Vector2){L + 38, wy + 112};
    prop_add(PR_PORTAL, 2, doomDais, 0, 0);
    prop_add(PR_DECOR, G_DOOMFIRE, (Vector2){doomDais.x - 28, doomDais.y + 5}, 0, 0);
    prop_add(PR_DECOR, G_DOOMFIRE, (Vector2){doomDais.x + 28, doomDais.y + 5}, 0, 0);
    // reading corner
    prop_add(PR_CODEX, 0, (Vector2){(x0 + 4) * TILE + 8.f, wy + 214}, 0, 0);
    prop_add(PR_DECOR, G_CANDLE, (Vector2){(x0 + 2) * TILE + 8.f, wy + 200}, 0, 0);
    floor_decor(G_PLANT, x0, y0 + h - 1, 12);
    floor_decor(G_PLANT + 1, x0 + 8, y0 + h - 1, 12);
    floor_decor(G_PLANT + 1, x0 + w - 9, y0 + h - 1, 12);
    // training corner
    int dummy = enemy_spawn(NEDEF - 1, (Vector2){(x0 + w - 5) * TILE + 8.f, wy + 212}, 0, false);
    if (dummy >= 0) en[dummy].spawnT = 0;
    prop_add(PR_DECOR, G_TARGET, (Vector2){(x0 + w - 2) * TILE + 8.f, wy + 190}, 0, 0);
    put_obst(x0 + w - 1, y0 + h - 5, T_BLOCK, 1);
    put_obst(x0 + w - 2, y0 + h - 1, T_CRATE, 0);
    put_obst(x0 + w - 1, y0 + h - 1, T_CRATE, 0);
    put_obst(x0 + w - 1, y0 + h - 2, T_BARREL, 3);
    G.startRoom = 0;
    G.exitRoom = -1;
    G.bossRoom = -1;
    G.curRoom = 0;
    P.pos = (Vector2){mid * TILE + 8.f, wy + 180};
    cam = (Vector2){P.pos.x - VW / 2.f, P.pos.y - VH / 2.f};
}

static void hall_wall_draw(void) {
    for (int x = hallX0; x <= hallX1; x++) spr(G_HALLWALL + ((x * 7) % 5 == 0), x * TILE, hallY0 * TILE - 48, false, WHITE);
    for (int i = 0; i < nHallWall; i++) {
        WallDecor *d = &hallWall[i];
        if (d->g == G_SCONCE) {
            float fl = 0.85f + 0.15f * sinf(gtime * 12 + d->x);
            spr(G_SCONCE + (((int)(gtime * 7 + d->x)) & 1), d->x, d->y, false, WHITE);
            glow_add(d->x, d->y - 8, 8 * fl, rgba(255, 190, 90, 150));
            light_add(d->x, d->y + 6, 95 * fl, rgba(255, 200, 140, 255));
        } else if (d->g == G_WINDOW) {
            spr(G_WINDOW, d->x, d->y, false, WHITE);
            glow_add(d->x, d->y - 13, 12, rgba(120, 150, 255, 40));
            light_add(d->x, d->y + 26, 70, rgba(150, 175, 255, 255));
        } else spr(d->g, d->x, d->y, false, WHITE);
    }
    light_add(hallRug.x, hallRug.y - 8, 175, rgba(255, 228, 190, 255));
}

void crate_hit(int tx, int ty, float dmg) {
    if (!inb(tx, ty)) return;
    unsigned char t = tile[ty][tx];
    if (t != T_CRATE && t != T_BARREL) return;
    int hp = thp[ty][tx] - (int)ceilf(dmg);
    Vector2 c = {tx * TILE + 8.f, ty * TILE + 8.f};
    if (hp > 0) {
        thp[ty][tx] = (unsigned char)hp;
        part_burst(c, 3, 50, 0.4f, 1, t == T_CRATE ? rgba(170, 120, 70, 255) : rgba(200, 60, 40, 255), PA_SQUARE);
        return;
    }
    tile[ty][tx] = T_FLOOR;
    thp[ty][tx] = 0;
    if (t == T_CRATE) {
        part_burst(c, 12, 90, 0.6f, 2, rgba(170, 120, 70, 255), PA_SQUARE);
        part_burst(c, 6, 40, 0.5f, 6, rgba(140, 120, 110, 120), PA_SMOKE);
        sfx_at(S_bonk, c, 0.6f, 0.8f);
        int roll = rand() % 100;
        if (roll < 22) pickup_add(PK_COIN, c, 1);
        else if (roll < 34) pickup_add(PK_ENERGY, c, 4);
        if (buff_has(B_CRATEPOT) && rand() % 100 < 12) pickup_add(PK_HP_S, c, 0);
    } else {
        explode(c, 36, 14, false, EL_FIRE);
    }
}

void world_explode_tiles(Vector2 p, float r) {
    int x0 = (int)((p.x - r) / TILE), x1 = (int)((p.x + r) / TILE), y0 = (int)((p.y - r) / TILE), y1 = (int)((p.y + r) / TILE);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            if (!inb(x, y)) continue;
            if ((tile[y][x] == T_CRATE || tile[y][x] == T_BARREL) && vdist(p, (Vector2){x * TILE + 8.f, y * TILE + 8.f}) < r + 8) crate_hit(x, y, 99);
        }
}

static void spawn_wave(int ri) {
    Room *r = &rooms[ri];
    int n = 3 + G.area + rand() % 3 + (r->w * r->h > 300 ? 1 : 0);
    if (r->wave == r->waves - 1) n += 1;
    int nr = biome_roster_n(curBiome);
    for (int k = 0; k < n; k++) {
        int type = biome_roster(curBiome, rand() % nr);
        Vector2 p;
        int tries = 0;
        do { p = room_rand_pos(ri, 22); } while (vdist(p, P.pos) < 70 && tries++ < 40);
        bool elite = frand() < 0.06f + G.area * 0.07f + G.level * 0.02f;
        enemy_spawn(type, p, ri, elite);
    }
    r->wave++;
}

void world_update(float dt) {
    if (G.blessOwed > 0 && !G.buffPick && !P.dead) {
        G.blessT -= dt;
        if (G.blessT <= 0) {
            G.blessOwed--;
            buff_pick_roll();
            run_write();
        }
    }
    int ri = room_of(P.pos);
    G.curRoom = ri;
    if (ri < 0) return;
    Room *r = &rooms[ri];
    if (tbioOn && r->biome != curBiome) {
        curBiome = r->biome;
        G.area = biome_area(curBiome);
    }
    if (!r->visited) {
        r->visited = true;
        r->seen = true;
        if (r->type == R_CHEST) { ui_msg("Treasure room!"); sfx(S_fanfare, 0.35f, 1.3f); }
        else if (r->type == R_SHOP) ui_msg("A merchant! Walk up to an item and press E to buy");
        else if (r->type == R_STATUE) ui_msg("An ancient statue... press E to pray for a blessing");
        for (int k = 0; k < 4; k++)
            if (r->link[k] >= 0) rooms[r->link[k]].seen = true;
    }
    for (int k = 0; k < 4; k++)
        if (r->link[k] >= 0) rooms[r->link[k]].seen = true;
    if (r->state == 0 && in_room(ri, P.pos, 14)) {
        r->state = 1;
        r->t = 0;
        room_lock(ri, true);
        sfx(S_slam, 0.7f, 0.8f);
        if (r->type == R_BOSS && G.mode == MODE_DOOM) {
            r->spawnPending = 1;
            run_write();
        } else if (r->type == R_BOSS) {
            boss_spawn(ri);
        } else {
            r->waves = 2 + (G.area >= 1 && rand() % 2) + (G.area >= 2 ? 1 : 0) * (rand() % 2);
            r->wave = 0;
            r->spawnPending = 1;
        }
    }
    if (r->state == 1) {
        r->t += dt;
        if (r->type == R_BOSS) {
            if (r->spawnPending && r->t > 0.9f) { r->spawnPending = 0; boss_spawn(ri); }
            return;
        }
        if (r->spawnPending) {
            if (r->t > 0.35f) { spawn_wave(ri); r->spawnPending = 0; }
            return;
        }
        if (enemies_alive(ri) == 0) {
            if (r->wave < r->waves) {
                r->spawnPending = 1;
                r->t = 0;
            } else {
                r->state = 2;
                room_lock(ri, false);
                sfx(S_clear, 0.6f, 1.f);
                sfx(S_door, 0.5f, 1.f);
                Vector2 c = room_center(ri);
                int tx = (int)(c.x / TILE), ty = (int)(c.y / TILE);
                if (tile[ty][tx] != T_FLOOR) c = room_rand_pos(ri, 30);
                chest_add(CH_REWARD, c, ri);
                G.lastLevelRoomsCleared++;
            }
        }
    }
}

// ---------------------------------------------------------------- drawing
extern void draw_entities_range(float y0, float y1);

static int cap_mask(int x, int y) {
    int m = 0;
    if (inb(x, y - 1) && tile[y - 1][x] == T_WALL) m |= 1;
    if (inb(x + 1, y) && tile[y][x + 1] == T_WALL) m |= 2;
    if (inb(x, y + 1) && tile[y + 1][x] == T_WALL) m |= 4;
    if (inb(x - 1, y) && tile[y][x - 1] == T_WALL) m |= 8;
    return m;
}

void world_draw(void) {
    int b = curBiome;
    int tx0 = (int)floorf(cam.x / TILE) - 2, ty0 = (int)floorf(cam.y / TILE) - 2;
    int tx1 = tx0 + VW / TILE + 5, ty1 = ty0 + VH / TILE + 5;
    if (tx0 < 0) tx0 = 0;
    if (ty0 < 0) ty0 = 0;
    if (tx1 > MAP_W - 1) tx1 = MAP_W - 1;
    if (ty1 > MAP_H - 1) ty1 = MAP_H - 1;
    for (int y = ty0; y <= ty1; y++)
        for (int x = tx0; x <= tx1; x++) {
            unsigned char t = tile[y][x];
            if (t == T_VOID || t == T_WALL) continue;
            int alt = (x + y) & 1;
            if (tbioOn) b = tbio[y][x];
            spr(GF[b] + alt * 8 + (tvar[y][x] & 7), x * TILE, y * TILE, false, WHITE);
            if (tdeco[y][x] && t == T_FLOOR) {
                int d = GDECOR[b] + tdeco[y][x] - 1;
                spr(d, x * TILE + 8 + ((x * 7 + y * 3) % 5) - 2, y * TILE + 8 + ((x * 3 + y * 5) % 5) - 2, (x + y) % 2, WHITE);
            }
            if (y > 0 && (tile[y - 1][x] == T_WALL || door[y - 1][x] == 2)) spr(G_SHADOWN, x * TILE, y * TILE, false, WHITE);
        }
    if (G.state == ST_LOBBY && G.nrooms > 0 && rooms[0].type == R_LOBBY) {
        Room *lr = &rooms[0];
        (void)lr;
        spr(G_HALLRUG, hallRug.x - 88, hallRug.y - 52, false, WHITE);
        spr(G_DAIS, hallDais.x, hallDais.y + 2, false, WHITE);
        spr(G_DOOMDAIS, doomDais.x, doomDais.y + 2, false, WHITE);
    }
    for (int i = 0; i < G.nrooms; i++) {
        if (!rooms[i].rug) continue;
        Vector2 c = room_center(i);
        float oy = rooms[i].type == R_SHOP ? -10 : rooms[i].type == R_STATUE ? -14 : -12;
        if (rooms[i].type == R_SHOP && rooms[i].w >= 19) {
            for (int k = 0; k < 4; k++) spr(G_RUG + rooms[i].rug - 1, c.x - 102 + k * 48 + (k >= 2 ? 12 : 0), c.y + oy, false, WHITE);
        } else if (rooms[i].type == R_SHOP) {
            spr(G_RUG + rooms[i].rug - 1, c.x - 54, c.y + oy, false, WHITE);
            spr(G_RUG + rooms[i].rug - 1, c.x + 6, c.y + oy, false, WHITE);
        } else spr(G_RUG + rooms[i].rug - 1, c.x - 24, c.y + oy, false, WHITE);
    }
    // pickups lie flat on the floor
    pickups_draw();
    zones_draw();
    warns_draw();
    float lastY = -100000;
    for (int y = ty0; y <= ty1 + 1; y++) {
        float lim = y * TILE + 8.f;
        draw_entities_range(lastY, lim);
        lastY = lim;
        if (y > ty1) break;
        for (int x = tx0; x <= tx1; x++) {
            unsigned char t = tile[y][x];
            if (tbioOn) b = tbio[y][x];
            if (t == T_WALL) {
                spr(GCAP[b] + cap_mask(x, y), x * TILE, y * TILE - 8, false, WHITE);
                if (y + 1 < MAP_H && tile[y + 1][x] != T_WALL && tile[y + 1][x] != T_VOID) {
                    spr(GFACE[b] + (tvar[y][x] & 3), x * TILE, y * TILE + 8, false, WHITE);
                    if (tvar[y][x] & 0x80) {
                        int f = ((int)(gtime * 8) + x) & 1;
                        spr(G_TORCH + f, x * TILE + 8, y * TILE + 11, false, WHITE);
                        float fl = 0.85f + 0.15f * sinf(gtime * 13 + x);
                        glow_add(x * TILE + 8, y * TILE + 7, 10 * fl, rgba(255, 150, 60, 110));
                        light_add(x * TILE + 8, y * TILE + 10, 70 * fl, rgba(255, 190, 120, 255));
                    }
                }
            } else if (t == T_FLOOR && door[y][x] == 2) {
                spr(GDOOR[b] + (((int)(gtime * 4)) & 1), x * TILE, y * TILE, false, WHITE);
            } else if (t == T_BLOCK && (tvar[y][x] & 0x40)) {
            } else if (t == T_BLOCK || t == T_CRATE || t == T_BARREL) {
                int k = t == T_CRATE ? 0 : t == T_BARREL ? 3 : ((tvar[y][x] >> 3) & 3);
                if (t == T_BLOCK && k == 0) k = 1;
                spr(G_SHADOW + 1, x * TILE + 8, y * TILE + 14, false, rgba(255, 255, 255, 70));
                spr(GOBST[b] + k, x * TILE + 8, y * TILE + 15, false, WHITE);
            }
        }
        if (G.state == ST_LOBBY && curBiome == HALL_BIOME && y == hallY0 - 1 && hallX0 >= 0) hall_wall_draw();
    }
    draw_entities_range(lastY, 1e9f);
}

void minimap_draw(float ox, float oy, bool big) {
    float cs = big ? 22 : 9;
    float rs = big ? 14 : 6;
    int minx = GRID, miny = GRID, maxx = 0, maxy = 0;
    for (int i = 0; i < G.nrooms; i++) {
        if (!rooms[i].seen) continue;
        if (rooms[i].gx < minx) minx = rooms[i].gx;
        if (rooms[i].gy < miny) miny = rooms[i].gy;
        if (rooms[i].gx > maxx) maxx = rooms[i].gx;
        if (rooms[i].gy > maxy) maxy = rooms[i].gy;
    }
    for (int i = 0; i < G.nrooms; i++) {
        Room *r = &rooms[i];
        if (!r->seen) continue;
        float x = ox + r->gx * cs, y = oy + r->gy * cs;
        for (int k = 1; k <= 2; k++) {
            int n = r->link[k];
            if (n < 0 || !rooms[n].seen) continue;
            if (!r->visited && !rooms[n].visited) continue;
            float nx = ox + rooms[n].gx * cs, ny = oy + rooms[n].gy * cs;
            DrawLine((int)(x + rs / 2), (int)(y + rs / 2), (int)(nx + rs / 2), (int)(ny + rs / 2), rgba(150, 150, 170, 200));
            DrawLine((int)(x + rs / 2) + (k == 2), (int)(y + rs / 2) + (k == 1), (int)(nx + rs / 2) + (k == 2), (int)(ny + rs / 2) + (k == 1), rgba(150, 150, 170, 200));
        }
    }
    for (int i = 0; i < G.nrooms; i++) {
        Room *r = &rooms[i];
        if (!r->seen) continue;
        float x = ox + r->gx * cs, y = oy + r->gy * cs;
        Color fill = r->visited ? rgba(90, 90, 110, 230) : rgba(50, 50, 64, 200);
        if (i == G.curRoom) fill = rgba(230, 230, 240, 240);
        if (r->state == 1) fill = rgba(220, 70, 70, 240);
        float s = r->type == R_BOSS ? rs + 2 : rs;
        DrawRectangle((int)x, (int)y, (int)s, (int)s, rgba(20, 16, 28, 255));
        DrawRectangle((int)x + 1, (int)y + 1, (int)s - 2, (int)s - 2, fill);
        int ic = -1;
        if (r->type == R_CHEST) ic = 0;
        if (r->type == R_SHOP) ic = 1;
        if (r->type == R_EXIT) ic = 2;
        if (r->type == R_BOSS) ic = r->state == 2 ? 2 : 3;
        if (r->type == R_STATUE) ic = 4;
        if (ic >= 0) {
            const SprRect *q = &SPR[G_MINI + ic];
            spr_ui(G_MINI + ic, x + s / 2 - q->w / 2.f, y + s / 2 - q->h / 2.f, WHITE);
        }
    }
    (void)minx; (void)miny; (void)maxx; (void)maxy;
}
