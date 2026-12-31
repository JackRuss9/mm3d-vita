#include "hud.h"
#include <cstring>
#include <cmath>
#include <unordered_map>
#include <vector>
int gHudOn; bool gHudMap = true;
struct Box { float x, y, w, h; };
struct Kept { Draw d; float c[96][4], fixed[12][4]; std::vector<u8> data; std::vector<u16> index; std::vector<Box> quad; bool quads, cover; }; // quads: made of rectangles whose places are among the constants; cover: a shade over all of it
static std::vector<Kept*> gKept; static size_t gCount; static bool gDone, gPutting; static volatile int gState, gTab; static std::unordered_map<u64, Recipe> gRecipe; static float gShade;
int hudTab() { return gState == HUD_ITEMS ? gTab : 0; }
int hudState() { return gHudOn ? gState : HUD_OTHER; }
// the pieces while playing: which part of the lower screen (by a rectangle's middle), how large and where its corner comes to
struct Piece { float x0, y0, x1, y1, size, x, y; bool map; };
static const Piece kPlay[] = {
    {64, 0, 256, 38, 2, 24 - 160, 10, false},             // hearts and magic
    {0, 64, 56, 98, 1.8f, 22, 92 - 126, false},           // rupees
    {0, 144, 56, 178, 1.8f, 22, 134 - 268, false},        // keys, or what else is counted
    {256, 118, 320, 180, 1.45f, 650 - 370, 14 - 176, false}, {256, 62, 320, 118, 1.45f, 720 - 384, 14 - 99, false}, // Y, X
    {256, 0, 320, 60, 1.45f, 796 - 384, 10 - 3, false}, {256, 184, 320, 240, 1.45f, 872 - 384, 10 - 270, false},    // I, II
    {64, 38, 256, 200, 1.25f, 740 - 100, 222 - 50, true}, // the map
};
static const Piece kMap[] = {{64, 198, 262, 242, 1.7f, 960 / 2 - 162 * 1.7f, 544 - 238 * 1.7f, false}, {0, 198, 58, 242, 1.7f, 0, 544 - 240 * 1.7f, false}};
static const Piece kTune[] = {{0, 0, 320, 240, 1.4f, 960 - 448, 544 - 336, false}};
static const Piece kTitle[] = {{40, 100, 280, 150, 1.4f, 480 - 224, 418 - 128 * 1.4f, false}};
static const Piece* gPieces; static int gPieceCount;
static bool is(const Box& b, float x, float y, float w, float h) { return fabsf(b.x - x) < 1 && fabsf(b.y - y) < 1 && fabsf(fabsf(b.w) - w) < 1 && fabsf(fabsf(b.h) - h) < 1; }
static bool has(float x, float y, float w, float h) { for (size_t i = 0; i < gCount; i++) for (const Box& b : gKept[i]->quad) if (is(b, x, y, w, h)) return true; return false; }
static bool panel(const Box& b) { // what is behind the pieces
    if ((b.w == 160 || b.w == 320) && b.h == 240) return true; if (gState != HUD_PLAY) return false;
    return b.h >= 100 || is(b, 64, 0, 192, 38) || is(b, 0, 64, 56, 32) || is(b, 0, 144, 56, 32) || is(b, 264, 0, 56, 56) || is(b, 264, 184, 56, 56);
}
bool hudTake(const Draw& d) {
    if (!gHudOn || gPutting || d.target != 1 || d.off >= 0) return false; if (gDone) { gCount = 0; gDone = false; }
    if (gCount == gKept.size()) gKept.push_back(new Kept()); Kept& k = *gKept[gCount++]; k.d = d; memcpy(k.c, d.c, sizeof k.c); memcpy(k.fixed, d.fixed, sizeof k.fixed); k.d.c = k.c; k.d.fixed = k.fixed; k.quad.clear();
    size_t n = 0; for (int i = 0; i < d.streams; i++) n += (d.stream[i].size + 15) & ~15u; k.data.resize(n); n = 0; for (int i = 0; i < d.streams; i++) { memcpy(k.data.data() + n, d.stream[i].at, d.stream[i].size); k.d.stream[i].at = k.data.data() + n; n += (d.stream[i].size + 15) & ~15u; }
    k.index.resize(d.count); for (u32 i = 0; i < d.count; i++) k.index[i] = d.indices ? (d.wide ? ((const u16*)d.indices)[i] : ((const u8*)d.indices)[i]) : (u16)i; k.d.indices = k.index.data(); k.d.wide = true;
    if (!gRecipe.count(d.vsKey)) gRecipe[d.vsKey] = recipeNow(true); if (!gRecipe.count(d.fsKey)) gRecipe[d.fsKey] = recipeNow(false);
    k.quads = d.attributes == 1 && d.stream[0].stride == 16 && d.prim == 0 && d.count % 6 == 0; k.cover = d.count == 4 && d.sampler[0].texture < 0;
    if (k.quads) for (u32 i = 0; i < d.count; i += 6) { int b = 10 + (int)((const float*)(k.data.data() + k.index[i] * 16))[0]; if (b < 0 || b > 92) { k.quads = false; k.quad.clear(); break; } k.quad.push_back({k.c[b + 1][0], k.c[b + 2][0], k.c[b + 1][3], k.c[b + 2][2]}); }
    return true;
}
static void put(const Draw& d) { recipeSet(gRecipe[d.vsKey], gRecipe[d.fsKey]); gPutting = true; devDraw(d); gPutting = false; }
void hudLower() {
    if (!gHudOn || gDone) return; gDone = true; gShade = 0; for (size_t i = 0; i < gCount; i++) if (gKept[i]->cover && gKept[i]->c[8][3] > gShade) gShade = gKept[i]->c[8][3];
    int s; const bool back = has(0, 204, 56, 36);
    if (has(0, 64, 56, 32)) s = HUD_PLAY; else if (back && (has(264, 0, 56, 56) || has(262, 0, 56, 200) || has(74, 204, 92, 36) || has(66, 204, 92, 36) || has(154, 204, 92, 36))) s = HUD_ITEMS; else if (back && has(64, 200, 196, 40)) s = HUD_MAP;
    else if (has(200, 56, 86, 96) || has(9, 94, 54, 40)) s = HUD_TUNE; else if (back && has(24, 73, 272, 132)) s = HUD_BOOK;
    else { s = HUD_NONE; for (size_t i = 0; i < gCount; i++) { const Kept& k = *gKept[i]; if (!k.quads && !k.cover) s = HUD_OTHER; for (const Box& b : k.quad) if (!((b.w == 160 || b.w == 320 || b.w == -160) && b.h == 240) && !(b.y > 206 && (b.w * b.h < 700 || is(b, 44, 215, 232, 24)))) s = is(b, 56, 112, 208, 32) && s != HUD_OTHER ? HUD_TITLE : HUD_OTHER; } } // (alone: how to go to the console's menu)
    gTab = has(66, 204, 100, 36) ? 1 : has(154, 204, 100, 36) ? 2 : 0; gState = s; gPieces = s == HUD_PLAY ? kPlay : s == HUD_MAP ? kMap : s == HUD_TUNE ? kTune : s == HUD_TITLE ? kTitle : nullptr; gPieceCount = s == HUD_PLAY ? sizeof kPlay / sizeof *kPlay : s == HUD_MAP ? 2 : s == HUD_TUNE || s == HUD_TITLE ? 1 : 0;
    if (s == HUD_ITEMS || s == HUD_BOOK || s == HUD_OTHER) for (size_t i = 0; i < gCount; i++) put(gKept[i]->d);
}
void hudUpper() {
    if (!gHudOn || !gDone || !gPieceCount || gShade > .4f) return;
    for (size_t i = 0; i < gCount; i++) {
        Kept& k = *gKept[i]; if (k.cover) continue; static u16 at[4096]; Draw d = k.d; if (k.index.size() > 4096) continue;
        for (int p = 0; p < gPieceCount; p++) {
            const Piece& q = gPieces[p]; if (q.map && !gHudMap) continue; u32 n = 0;
            if (k.quads) { for (size_t j = 0; j < k.quad.size(); j++) { const Box& b = k.quad[j]; float x = b.x + b.w / 2, y = b.y + b.h / 2; if (panel(b) || x < q.x0 || x >= q.x1 || y < q.y0 || y >= q.y1) continue; memcpy(at + n, &k.index[j * 6], 12); n += 6; } }
            else if (q.map || gState == HUD_TUNE) { n = (u32)k.index.size(); memcpy(at, k.index.data(), n * 2); }
            if (!n) continue; d.indices = at; d.count = n; d.target = 0; d.depthTest = 1; d.depthWrite = 0; const float w = 320 * q.size / 960, h = 240 * q.size / 544; d.view[3] = w; d.view[1] = 1 - q.x / 960 - w; d.view[2] = h; d.view[0] = 1 - q.y / 544 - h; put(d);
        }
    }
}
int hudParts(HudPart* p) {
    int s = hudState(), n = 0; const HudPart all = {0, {0, 0, 1, 1}, {0, 0, 960, 544}};
    if (s == HUD_ITEMS) { p[n++] = {0, {0, 0, 1, .1375f}, {0, 0, 960, 74.8f}}; p[n++] = {0, {.11f, .1375f, .78f, .8625f}, {0, 172, 425, 282}}; p[n++] = {1, {0, 0, 1, 1}, {425, 109, 535, 401}}; }
    else if (s == HUD_BOOK) { p[n++] = {0, {0, 0, 1, 1}, {0, 112, 533, 320}}; p[n++] = {1, {0, 0, 1, 1}, {533, 112, 427, 320}}; }
    else if (s == HUD_OTHER) { p[n++] = {0, {0, 0, 1, 1}, {0, 170, 340, 204}}; p[n++] = {1, {0, 0, 1, 1}, {340, 40, 620, 465}}; }
    else p[n++] = all;
    return n;
}
bool hudTouch(float x, float y, u16* tx, u16* ty) {
    auto in = [&](float X, float Y) { if (X < 0 || Y < 0 || X >= 320 || Y >= 240) return false; *tx = (u16)X; *ty = (u16)Y; return true; };
    HudPart p[4]; int n = hudParts(p); for (int i = 0; i < n; i++) if (p[i].screen == 1) return in((x - p[i].to[0]) / p[i].to[2] * 320, (y - p[i].to[1]) / p[i].to[3] * 240);
    const int s = gState; const bool play = s == HUD_PLAY; const Piece* q = play ? kPlay : s == HUD_MAP ? kMap : kTune; const int c = play ? sizeof kPlay / sizeof *kPlay : s == HUD_MAP ? 2 : s == HUD_TUNE;
    for (int i = 0; i < c; i++) { if (play && i < 5) continue; float X = (x - q[i].x) / q[i].size, Y = (y - q[i].y) / q[i].size; if (X >= q[i].x0 && X < q[i].x1 && Y >= q[i].y0 && Y < q[i].y1) { if (q[i].map) { if (!gHudMap) continue; X = 160; Y = 220; } return in(X, Y); } } // (I and II; the small map opens the large one)
    return false;
}
