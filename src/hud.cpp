#include "hud.h"
#include "text.h"
#include <cstring>
#include <cmath>
#include <unordered_map>
#include <vector>
volatile bool gHudAway; int gHudOn; bool gHudMap = true; int gHudCut[4]; bool gHudCutOn; // what is put is cut there (in 32s: GXM cuts by tiles)
struct Box { float x, y, w, h; };
struct Kept { Draw d; float c[96][4], fixed[12][4]; std::vector<u8> data; std::vector<u16> index; std::vector<Box> quad; bool quads, cover; }; // quads: made of rectangles whose places are among the constants; cover: a shade over all of it
struct List { std::vector<Kept*> all; size_t n = 0; void clear() { n = 0; } Kept& next() { if (n == all.size()) all.push_back(new Kept()); return *all[n++]; } };
static List gLow, gUp; static bool gDone, gTitle, gTalk /* somebody speaks: the sign that he goes on is where A is */, gGyro, gTwo; /* (B is there too: A is higher then) */ bool gHudPutting, gHudHelp; static volatile int gState, gPage; static std::unordered_map<u64, Recipe> gRecipe; static float gShade, gCursor;
int hudPage() { return gHudOn ? gPage : -1; }
int hudState() { return gHudOn ? gState : HUD_OTHER; }
// the pieces while playing, about as the mod for one screen of Ocarina of Time has them: which part of the lower screen
// (by a rectangle's middle), how large and where its corner comes to
enum { ALL, MAP, RING, LOW, AREA }; // AREA: the place's map, beside that of Termina; RING: only the round button, for I and II, which are square on the 3DS; LOW: higher while the picture has something in that corner
struct Piece { float x0, y0, x1, y1, size, x, y; int kind; };
#define ROUND 1.5f
static const Piece kPlay[] = {
    {64, 0, 256, 38, 1.55f, 24 - 80 * 1.55f, 10, ALL},                                   // hearts and magic
    {0, 64, 56, 98, 1.45f, 22, 512 - 80 * 1.45f, LOW}, {0, 144, 56, 178, 1.45f, 22, 470 - 160 * 1.45f, LOW}, // rupees; keys, or what else is counted
    {256, 62, 320, 118, ROUND, 850 - 295 * ROUND, 154 - 97 * ROUND, RING}, {256, 62, 320, 118, ROUND, 906 - 295 * ROUND, 98 - 97 * ROUND, RING},
    {256, 62, 320, 118, ROUND, 850 - 295 * ROUND, 42 - 97 * ROUND, ALL}, {256, 118, 320, 180, ROUND, 794 - 283 * ROUND, 98 - 146 * ROUND, ALL}, // X, Y
    {256, 184, 320, 240, ROUND, 906 - 292 * ROUND, 98 - 212 * ROUND, ALL}, {256, 0, 320, 60, ROUND, 850 - 292 * ROUND, 154 - 28 * ROUND, ALL}, // II, I
    {6, 6, 50, 50, .85f, 74 - 28 * .85f, 96 - 28 * .85f, ALL}, {6, 190, 50, 234, .85f, 74 - 28 * .85f, 188 - 212 * .85f, ALL}, // looking around, the ocarina
    {64, 38, 256, 200, 1.05f, 782 - 80 * 1.05f, 366 - 40 * 1.05f, MAP},
};
static const Piece kMap[] = {{0, 0, 320, 186, 1.2f, 576, 257, AREA}, {64, 198, 262, 242, 1.7f, 960 / 2 - 162 * 1.7f, 544 - 238 * 1.7f, ALL}, {0, 198, 58, 242, 1.7f, 0, 544 - 240 * 1.7f, ALL}};
static const Piece kTune[] = {{0, 0, 320, 240, 1.4f, 960 - 448, 544 - 336, ALL}};
static const Piece kTitle[] = {{40, 100, 280, 150, 1.4f, 480 - 224, 418 - 128 * 1.4f, ALL}};
static const float FULL = 544 / 240.f, SIDE = (960 - 320 * 544 / 240.f) / 2; // a menu over all of the height
static const Piece kFull[] = {{-400, -400, 800, 800, FULL, SIDE, 0, ALL}};
static bool is(const Box& b, float x, float y, float w, float h) { return fabsf(b.x - x) < 1 && fabsf(b.y - y) < 1 && fabsf(fabsf(b.w) - w) < 1 && fabsf(fabsf(b.h) - h) < 1; }
static bool has(float x, float y, float w, float h) { for (size_t i = 0; i < gLow.n; i++) for (const Box& b : gLow.all[i]->quad) if (is(b, x, y, w, h)) return true; return false; }
static bool back(const Box& b) { return (fabsf(b.w) == 160 || b.w == 320) && b.h == 240; }
static bool ring(const Box& b) { return is(b, 274, 76, 42, 42) || is(b, 276, 78, 38, 38); }
static bool panel(const Box& b) { // what is behind the pieces, while playing
    return b.h >= 100 || is(b, 64, 0, 192, 38) || is(b, 0, 64, 56, 32) || is(b, 0, 144, 56, 32) || is(b, 264, 0, 56, 56) || is(b, 264, 184, 56, 56) || is(b, 0, 0, 56, 56) || is(b, 0, 184, 56, 56) || is(b, 2, 2, 52, 52) || is(b, 2, 186, 52, 52)
        || is(b, 266, 2, 52, 52) || is(b, 266, 186, 52, 52) || is(b, 266, 3, 16, 16) || is(b, 267, 186, 16, 16);
}
static bool squares(const Draw& d) { return d.attributes == 1 && d.stream[0].stride == 16 && d.prim == 0 && d.count % 6 == 0; }
static u32 indexOf(const Draw& d, u32 i) { return d.indices ? (d.wide ? ((const u16*)d.indices)[i] : ((const u8*)d.indices)[i]) : i; }
static bool boxOf(const Draw& d, u32 i, Box& o) { const int b = 10 + (int)((const float*)(d.stream[0].at + indexOf(d, i) * 16))[0]; if (b < 0 || b > 92) return false; o = {d.c[b + 1][0], d.c[b + 2][0], d.c[b + 1][3], d.c[b + 2][2]}; return true; }
static void keep(List& l, const Draw& d) {
    Kept& k = l.next(); k.d = d; memcpy(k.c, d.c, sizeof k.c); memcpy(k.fixed, d.fixed, sizeof k.fixed); k.d.c = k.c; k.d.fixed = k.fixed; k.quad.clear();
    size_t n = 0; for (int i = 0; i < d.streams; i++) n += (d.stream[i].size + 15) & ~15u; k.data.resize(n); n = 0; for (int i = 0; i < d.streams; i++) { memcpy(k.data.data() + n, d.stream[i].at, d.stream[i].size); k.d.stream[i].at = k.data.data() + n; n += (d.stream[i].size + 15) & ~15u; }
    k.index.resize(d.count); for (u32 i = 0; i < d.count; i++) k.index[i] = (u16)indexOf(d, i); k.d.indices = k.index.data(); k.d.wide = true; k.d.own = true;
    if (!gRecipe.count(d.vsKey)) gRecipe[d.vsKey] = recipeNow(true); if (!gRecipe.count(d.fsKey)) gRecipe[d.fsKey] = recipeNow(false);
    k.quads = squares(d); k.cover = d.count == 4 && d.sampler[0].texture < 0; Box b; if (k.quads) for (u32 i = 0; i < d.count; i += 6) { if (!boxOf(k.d, i, b)) { k.quads = false; k.quad.clear(); break; } k.quad.push_back(b); }
}
bool hudTake(const Draw& d) {
    if (!gHudOn || gHudPutting || d.off >= 0) return false;
    if (d.target == 1) { if (gDone) { gLow.clear(); gDone = false; } keep(gLow, d); return true; }
    if (!gDone || !squares(d)) return false; bool a = d.count > 0; Box b; // the upper screen: its buttons, A and B with what they do, go between the others and the map; what a menu says is for later
    for (u32 i = 0; i < d.count && boxOf(d, i, b); i += 6) { if (b.y == 0 && fabsf(b.h - 32) < 1 && fabsf(b.w) > 60) gTitle = true; if (b.y > 120 && b.h > 30 && b.h < 120 && b.w > 150) gTalk = true; if (b.y > 170 && fabsf(b.h - 56) < 1 && b.x < 20) gGyro = true; if (b.x < 300 || b.y < 145 || b.y + b.h > 242) a = false; if (b.x > 325 && b.x < 345 && b.y > 190 && b.h > 30) gTwo = true; }
    if (gState == HUD_PLAY && a && !gTalk && gShade <= .4f) { keep(gUp, d); return true; } if (gState == HUD_ITEMS && gHudHelp) keep(gUp, d); return false;
}
static void put(const Draw& d) { recipeSet(gRecipe[d.vsKey], gRecipe[d.fsKey]); gHudPutting = true; devDraw(d); gHudPutting = false; }
// onto the upper screen: of a picture W units wide, sx and sy of our 960x544 for each, from x, y on
static void place(Draw& d, float W, float x, float y, float sx, float sy) { d.target = 0; d.depthTest = 1; d.depthWrite = 0; const float w = W * sx / 960, h = 240 * sy / 544; d.view[3] = w; d.view[1] = 1 - x / 960 - w; d.view[2] = h; d.view[0] = 1 - y / 544 - h; }
template<class F> static void some(Kept& k, float W, float x, float y, float sx, float sy, F wanted) {
    static u16 at[6144]; if (k.index.size() > 6144) return; u32 n = 0; for (size_t j = 0; j < k.quad.size(); j++) if (wanted(k.quad[j])) { memcpy(at + n, &k.index[j * 6], 12); n += 6; } if (!n) return; Draw d = k.d; d.indices = at; d.count = n; place(d, W, x, y, sx, sy); put(d);
}
// pictures of our own: the cross, and what the buttons are called here
enum { CROSS, ZL, ZR, TO_L, TO_R, HELP, PANEL, OWN }; static int gOwn[OWN] = {-1, -1, -1, -1, -1, -1, -1};
static void ownMake() {
    if (gOwn[0] >= 0) return;
    for (int t = 0; t < OWN; t++) {
        static u32 px[128 * 64]; memset(px, 0, sizeof px); const int w = t == CROSS ? 64 : 128, h = 64;
        auto box = [&](float x0, float y0, float x1, float y1, float r, u32 c, u32 alpha) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float X = x + .5f, Y = y + .5f, dx = X < x0 + r ? x0 + r - X : X > x1 - r ? X - x1 + r : 0, dy = Y < y0 + r ? y0 + r - Y : Y > y1 - r ? Y - y1 + r : 0, e = r + .5f - sqrtf(dx * dx + dy * dy); if (e <= 0) continue; if (e > 1) e = 1; u32& o = px[y * w + x]; u32 q = 0; for (int k = 0; k < 24; k += 8) q |= (u32)((o >> k & 255) * (1 - e) + (c >> k & 255) * e) << k; u32 al = (u32)(alpha * e), was = o >> 24; o = q | (al > was ? al : was) << 24; } };
        if (t == CROSS) { box(20, 2, 44, 62, 5, 0x181818, 230); box(2, 20, 62, 44, 5, 0x181818, 230); box(23, 5, 41, 59, 3, 0xC8D0D0, 230); box(5, 23, 59, 41, 3, 0xC8D0D0, 230); box(24, 24, 40, 40, 8, 0x909898, 230); }
        else if (t == PANEL) box(0, 0, 128, 64, 3, 0x181410, 205);
        else if (t == ZL || t == ZR) textPut(px, w, h, t == ZL ? "ZL" : "ZR", 64, 48, 32, 0x20E8F8, 5);
        else { box(2, 4, 126, 60, 10, 0x202020, 255); box(5, 7, 123, 57, 8, 0x585858, 255); if (t == HELP) textPut(px, w, h, "SELECT ?", 64, 41, 18, 0xFFFFFF, 2); else { const float s = t == TO_L ? 1 : -1, m = 64 - 26 * s; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const float u = (x + .5f - m) * s, v = fabsf(y + .5f - 32); if ((u > -20 && u < 0 && v < (u + 20) * .75f) || (u >= 0 && u < 14 && v < 5)) px[y * w + x] = 0xFFFFFFFF; } textPut(px, w, h, t == TO_L ? "L" : "R", 64 + 26 * s, 45, 26, 0xFFFFFF, 2); } }
        const u32* q = px; gOwn[t] = devTexture(-1, w, h, 1, &q);
    }
}
static void own(int t, float x, float y, float w, float h) { // its middle and size, by a rectangle of the program's as the pattern
    for (size_t i = 0; i < gLow.n; i++) {
        Kept& k = *gLow.all[i]; if (!k.quads || k.d.sampler[0].texture < 0 || k.d.tev[0][0] != 1 || k.d.tev[0][3] != 1 || ((const float*)(k.data.data() + k.index[0] * 16))[0] != 0) continue;
        static float c[96][4]; memcpy(c, k.c, sizeof c); const float q[6][4] = {{0, 3, 20, 1}, {(x - w / 2) / 3, 0, 0, w / 3}, {(y - h / 2) / 544 * 240, 0, h / 544 * 240, 0}, {0, 1, 0, 0}, {0, 0, 0, 1}, {0, 0, 1, 0}}; memcpy(c[10], q[0], 64); memcpy(c[30], q[4], 32); c[10][2] = 30;
        Draw d = k.d; d.c = c; d.count = 6; d.sampler[0].texture = gOwn[t]; d.sampler[0].mip = 0; d.sampler[0].maxLevel = 0; d.sampler[0].magLinear = d.sampler[0].minLinear = 1; d.sampler[0].wrapS = d.sampler[0].wrapT = 0; place(d, 320, 0, 0, 3, FULL); put(d); return;
    }
}
static void cut(int x0, int y0, int x1, int y1) { gHudCutOn = true; gHudCut[0] = x0; gHudCut[1] = y0; gHudCut[2] = x1; gHudCut[3] = y1; }
static bool large() { return gState == HUD_MAP && gHudHelp; }
static bool area() { for (size_t i = 0; i < gLow.n; i++) if (!gLow.all[i]->quads && !gLow.all[i]->cover) return true; return false; } // (the game has a map of this place to show)
void hudLower() {
    if (!gHudOn || gDone) return; gDone = true; gTitle = gGyro = gTwo = gTalk = false; gUp.clear(); gShade = 0; for (size_t i = 0; i < gLow.n; i++) if (gLow.all[i]->cover && gLow.all[i]->c[8][3] > gShade) gShade = gLow.all[i]->c[8][3];
    int s, page = -1; const bool leave = has(0, 204, 56, 36); const bool gear = has(262, 0, 56, 200);
    if (has(0, 64, 56, 32)) s = HUD_PLAY; else if (leave && (has(264, 0, 56, 56) || gear || has(74, 204, 92, 36) || has(66, 204, 92, 36) || has(154, 204, 92, 36))) s = HUD_ITEMS, page = gear ? 0 : has(66, 204, 100, 36) ? 2 : has(154, 204, 100, 36) ? 3 : -1; else if (leave && has(64, 200, 196, 40)) s = HUD_MAP, page = 1;
    else if (has(200, 56, 86, 96) || has(9, 94, 54, 40)) s = HUD_TUNE; else if (leave && has(24, 73, 272, 132)) s = HUD_BOOK;
    else { s = HUD_NONE; for (size_t i = 0; i < gLow.n; i++) { const Kept& k = *gLow.all[i]; if (!k.quads && !k.cover) s = HUD_OTHER; for (const Box& b : k.quad) if (!back(b) && !(b.y > 206 && (b.w * b.h < 700 || is(b, 44, 215, 232, 24)))) s = is(b, 56, 112, 208, 32) && s != HUD_OTHER ? HUD_TITLE : HUD_OTHER; } } // (alone: how to go to the console's menu)
    gState = s; gPage = page; gCursor = 0; for (size_t i = 0; i < gLow.n; i++) for (const Box& b : gLow.all[i]->quad) if (b.w > 49 && b.w < 52 && fabsf(b.w - b.h) < .1f && b.x < 230 && b.w != 50 && b.w != 52) gCursor = b.y;
}
void hudUpper() {
    if (!gHudOn || !gDone) return; int s = gState; if (s == HUD_OTHER && !gTitle && !gHudAway) gState = s = HUD_OVER;
    if (s == HUD_BOOK || (s == HUD_OTHER && gHudHelp)) { for (size_t i = 0; i < gLow.n; i++) put(gLow.all[i]->d); return; } // (both screens, side by side)
    if (gShade > .4f) return; ownMake();
    const bool big = large(), map = s == HUD_MAP && !big && area(); if (map) own(PANEL, 768, 368, 384, 224);
    if (s == HUD_ITEMS || s == HUD_OTHER || big) for (size_t i = 0; i < gLow.n; i++) some(*gLow.all[i], 320, 0, 0, 3, FULL, back);
    const Piece* pieces = s == HUD_PLAY ? kPlay : s == HUD_MAP && !big ? kMap : s == HUD_TUNE ? kTune : s == HUD_TITLE ? kTitle : big || s == HUD_ITEMS || s == HUD_OVER || s == HUD_OTHER ? kFull : nullptr; const int count = !pieces ? 0 : s == HUD_PLAY ? sizeof kPlay / sizeof *kPlay : s == HUD_MAP && !big ? 3 : 1;
    for (size_t i = 0; i < gLow.n; i++) {
        Kept& k = *gLow.all[i]; if (k.cover) continue;
        for (int p = 0; p < count; p++) {
            const Piece& q = pieces[p]; if ((q.kind == MAP && !gHudMap) || (q.kind == AREA && !map)) continue; if (q.kind == AREA) cut(576, 256, 960, 480); else if (q.kind == MAP) cut(736, 320, 960, 544); else gHudCutOn = false; const float y = q.y - (q.kind == LOW && gGyro ? 110 : 0);
            if (q.kind == RING) { bool disc = false; for (const Box& b : k.quad) disc |= is(b, 276, 78, 38, 38); if (!disc) continue; } // (an item has the same place)
            if (k.quads) some(k, 320, q.x, y, q.size, q.size, [&](const Box& b) { const float X = b.x + b.w / 2, Y = b.y + b.h / 2; return !(back(b) || (s == HUD_PLAY && panel(b))) && X >= q.x0 && X < q.x1 && Y >= q.y0 && Y < q.y1 && (q.kind != RING || ring(b)); });
            else if (q.kind == MAP || q.kind == AREA || (s != HUD_PLAY && pieces != kMap)) { Draw d = k.d; place(d, 320, q.x, y, q.size, q.size); put(d); }
        }
    }
    gHudCutOn = false;
    if (s == HUD_PLAY) {
        own(CROSS, 74, 142, 50, 50); own(ZL, 822, 127, 42, 21); own(ZR, 880, 70, 42, 21); // (beside I and II)
        const float a = 1.7f; for (size_t i = 0; i < gUp.n; i++) some(*gUp.all[i], 400, 884 - 368 * a, 236 - (gTwo ? 178 : 214) * a, a, a, [](const Box&) { return true; });
    }
    if (big) own(TO_L, 58, 505, 96, 48), own(TO_R, 902, 505, 96, 48), own(HELP, 58, 40, 96, 48); else if (s == HUD_MAP) { own(TO_L, 300, 36, 96, 48); own(TO_R, 405, 36, 96, 48); if (map) own(HELP, 510, 36, 96, 48); } if (s == HUD_OTHER) own(HELP, 58, 40, 96, 48);
    if (s == HUD_ITEMS) {
        if (gPage >= 0) own(TO_L, 58, 505, 96, 48), own(TO_R, 902, 505, 96, 48); own(HELP, 58, 40, 96, 48);
        if (gHudHelp) for (size_t i = 0; i < gUp.n; i++) some(*gUp.all[i], 400, 0, gCursor > 98 ? -148 * FULL : 0, 2.4f, FULL, [&](const Box& b) { return b.y > 145 && !back(b); });
    }
}
int hudParts(HudPart* p) {
    const int s = hudState(); int n = 0;
    if (s == HUD_BOOK) { p[n++] = {0, {0, 0, 1, 1}, {0, 112, 533, 320}}; p[n++] = {1, {0, 0, 1, 1}, {533, 112, 427, 320}}; }
    else if (s == HUD_OTHER && gHudOn && gHudHelp) { p[n++] = {0, {0, 0, 1, 1}, {0, 170, 340, 204}}; p[n++] = {1, {0, 0, 1, 1}, {340, 40, 620, 465}}; }
    else p[n++] = {0, {0, 0, 1, 1}, {0, 0, 960, 544}};
    return n;
}
bool hudTouch(float x, float y, u16* tx, u16* ty) {
    auto in = [&](float X, float Y) { if (X < 0 || Y < 0 || X >= 320 || Y >= 240) return false; *tx = (u16)X; *ty = (u16)Y; return true; };
    HudPart p[4]; int n = hudParts(p); for (int i = 0; i < n; i++) if (p[i].screen == 1) return in((x - p[i].to[0]) / p[i].to[2] * 320, (y - p[i].to[1]) / p[i].to[3] * 240);
    const int s = gState; const bool play = s == HUD_PLAY; if (s == HUD_NONE) return false; const Piece* q = play ? kPlay : s == HUD_MAP && !large() ? kMap : s == HUD_TUNE ? kTune : s == HUD_TITLE ? kTitle : kFull; const int c = play ? sizeof kPlay / sizeof *kPlay : s == HUD_MAP && !large() ? 3 : 1;
    for (int i = play ? 7 : 0; i < c; i++) { float X = (x - q[i].x) / q[i].size, Y = (y - q[i].y) / q[i].size; if (X >= q[i].x0 && X < q[i].x1 && Y >= q[i].y0 && Y < q[i].y1) { if (q[i].kind == MAP) { if (!gHudMap) continue; X = 160; Y = 220; } return in(X, Y); } } // (I and II, the camera, the ocarina; the small map opens the large one)
    return false;
}
