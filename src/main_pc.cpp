#include <functional>
#include <cmath>
#ifndef __vita__
// On a PC, for looking at the program with no console: no picture; the GPU's work is listed or kept in a file.
#include "ctr.h"
#include "hud.h"
#include "cheats.h"
bool gHudHelp; volatile bool gHudAway;
#include "pica.h"
#include "dsp.h"
#include <cstdlib>
#include <unistd.h>
#include <time.h>
extern u64 gRead; extern u32 gPad;
#include "render.h"
#include <map>
static std::map<u64, std::string> gRecipes; static FILE* gList; static int gScene = -1;
int devTexture(int old, int, int, int, const u32* const*) { static int n; return old < 0 ? n++ : old; }
int devAlpha(int old, int w, int h, int l, const u8*, bool) { return devTexture(old, w, h, l, nullptr); }
int devNative(int old, int w, int h, int l, const u8*, u32) { return devTexture(old, w, h, l, nullptr); }
void devDrop(int) {}
int devTarget(int, int) { static int n = 1 << 20; return n++; }
void devCopy(int, int, float, float) {}
void devClear(u32) {}
void devClearDepth() {}
int devFog(int old, const float*, int) { return old < 0 ? 0 : old; }
static bool gTr[2]; static int gDr[2], gPresents; extern int gFrameNow;
#include <array>
#include <unordered_map>
// STILL=1: whether what is drawn from stays as it is between the program's notices of having written
static std::vector<std::array<u32, 3>> gNotices; static u32 gNotice = 1; static u32 gNoticeBytes;
void renderTouched(u32, u32); u32 toPhysical(const void*); extern int gFrameNow; int gOffSay;
void gpuTouched(const void* p, u32 n) { static const bool real = getenv("REAL"); if (real) { if (u32 a = toPhysical(p)) renderTouched(a, n); static int now; if (gFrameNow != now) { now = gFrameNow; renderFrame(); } static int last; if (gFrameNow >= last + 200) { printf("COST frame %d: a frame %.1f hashes of %.1f KB, %.1f notices of %.0f KB\n", gFrameNow, gCost.hashes / 200., gCost.bytes / 204800., gCost.notices / 200., gCost.noticed / 200.); memset(&gCost, 0, sizeof gCost); last = gFrameNow; } } if (getenv("OFFS")) { static int k; if (gFrameNow >= 2700 && k++ < 40) printf("NOTICE frame %d %08x %x\n", gFrameNow, toPhysical(p), n); if (u32 a = toPhysical(p)) renderTouched(a, n); } if (!getenv("STILL")) return; u32 a = (u32)(uintptr_t)p; gNotice++; gNoticeBytes += n; if (gNotices.size() > 4000) gNotices.erase(gNotices.begin(), gNotices.begin() + 2000); gNotices.push_back({a, a + n, gNotice}); }
static void still(const Draw& d) {
    struct Seen { u64 hash; u32 when; int frame; }; static std::unordered_map<u64, Seen> all; static u64 same, touched, changed, broken, fresh, bytes; static int last;
    for (int i = 0; i < d.streams; i++) { const Stream& s = d.stream[i]; if (!s.size) continue; u64 h = 7; const u8* b = s.at; for (u32 k = 0; k < s.size; k++) h = (h ^ b[k]) * 0x100000001b3ull; u64 key = (u64)(u32)(uintptr_t)s.at << 32 | s.size; auto it = all.find(key); if (it == all.end()) { fresh += s.size; all[key] = {h, gNotice, gFrameNow}; continue; }
        Seen& q = it->second; bool t = false; for (size_t j = gNotices.size(); j-- && gNotices[j][2] > q.when;) if (gNotices[j][0] < (u32)(uintptr_t)s.at + s.size && (u32)(uintptr_t)s.at < gNotices[j][1]) { t = true; break; }
        if (h == q.hash) (t ? touched : same) += s.size; else if (t) changed += s.size; else { broken += s.size; static int said; if (gFrameNow - q.frame <= 3 && said++ < 300) printf("BROKEN %p %u frame %d, seen in %d\n", s.at, s.size, gFrameNow, q.frame); } q = {h, gNotice, gFrameNow}; }
    if (gFrameNow >= last + 200) { printf("STILL frame %d: same %llu KB, noticed but the same %llu, changed %llu, changed with no notice %llu, new %llu; notices %u KB in %u\n", gFrameNow, same >> 10, touched >> 10, changed >> 10, broken >> 10, fresh >> 10, gNoticeBytes >> 10, gNotice); same = touched = changed = broken = fresh = 0; gNoticeBytes = 0; last = gFrameNow; }
}
void devDraw(const Draw& d) { static const bool st = getenv("STILL"); if (st) still(d); if (d.off < 0) { if (gTr[d.target]) { gPresents++; if (getenv("SEQ")) printf("seq %d present before a draw on %d, had %d %d draws%s%s\n", gFrameNow, d.target, gDr[0], gDr[1], gTr[0] ? " upper" : "", gTr[1] ? " lower" : ""); gTr[0] = gTr[1] = false; gDr[0] = gDr[1] = 0; } gDr[d.target]++; }
    if (gList) for (bool v : {true, false}) { const Recipe& q = recipeNow(v); if (!gRecipes.count(q.key)) { std::string l = recipeLine(q); gRecipes[q.key] = l; fprintf(gList, "%s # %d\n", l.c_str(), gScene); fflush(gList); } } }
static FILE* gWave; int gFrameNow; static int gFrame, gStop = 300, gDumpAt = -1; static FILE* gDump; static u64 gHash; static u32 gLists, gBytes, gKinds[8];
static u64 hash(u64 h, const void* p, size_t n) { const u8* b = (const u8*)p; while (n--) h = (h ^ *b++) * 0x100000001b3ull; return h; }
void keepState() {
        if (getenv("CTR_STATE")) { FILE* f = fopen(getenv("CTR_STATE"), "wb"); const Region all[] = {gProgram, gData, gHeap, gLinear, gVram, gShared, {gTls.at - 0x82000, 0xA0000}, {gStackTop - 0x100000, 0x100000}};
            for (const Region& r : all) { u32 h[2] = {(u32)(uintptr_t)r.at, r.size}; fwrite(h, 4, 2, f); fwrite(r.at, 1, r.size, f); } fclose(f); }
}
void gpuCommand(const u32* c) {
    u32 k = c[0] & 0xFF; if (k < 8) gKinds[k]++; if (getenv("KINDS")) { static u32 n[8], b[8]; static int last; if (k < 8) { n[k]++; b[k] += k == 0 ? c[3] : k == 1 ? c[2] : 0; } if (gFrame >= last + 200) { last = gFrame; printf("KINDS %d:", gFrame); for (int i = 0; i < 5; i++) printf(" %d: %.1f x, %.1f KB;", i, n[i] / 200., b[i] / 204800.); printf("\n"); memset(n, 0, sizeof n); memset(b, 0, sizeof b); } }
    if (getenv("SEQ")) { int k = c[0] & 0xFF; if (k == 3) printf("seq %d transfer %08x>%08x %x %x %x\n", gFrame, toPhysical((void*)(uintptr_t)c[1]), toPhysical((void*)(uintptr_t)c[2]), c[3], c[4], c[5]); else if (k == 2) printf("seq %d fill %08x %x, %08x %x (%x)\n", gFrame, toPhysical((void*)(uintptr_t)c[1]), c[2], toPhysical((void*)(uintptr_t)c[4]), c[5], c[7]); }
    if (gDump) fwrite(c, 4, 8, gDump);
    if (gDump) { u32 m[3] = {toPhysical((void*)(uintptr_t)c[1]), toPhysical((void*)(uintptr_t)c[2]), 0}; fwrite(m, 4, 3, gDump); }
    gFrameNow = gFrame; if (k == 2 || k == 3) { u32 q[8]; memcpy(q, c, 32); if (c[1]) q[1] = toPhysical((void*)(uintptr_t)c[1]); if (k == 3) q[2] = toPhysical((void*)(uintptr_t)c[2]); if (k == 2 && c[1]) rFill(q); else if (k == 3 && c[5] & 0x20) rTransfer(q); }
    if (k == 1) picaRun((const u32*)(uintptr_t)c[1], c[2] / 4);
    if (k == 0) { u8* to = (u8*)(uintptr_t)c[2]; memmove(to, (void*)(uintptr_t)c[1], c[3]); gspInterrupt(6); }
    else if (k == 1) { gLists++; gBytes += c[2]; gHash = hash(gHash, (void*)(uintptr_t)c[1], c[2]); if (gDump) fwrite((void*)(uintptr_t)c[1], 1, c[2], gDump); gspInterrupt(5); }
    else if (k == 2) { bool two = c[1] && c[4]; if (c[1] && !two) gspInterrupt(0); if (c[4]) gspInterrupt(two ? 0 : 1); }
    else if (k == 3 || k == 4) { if (k == 3 && !(c[5] & 0x20)) gTr[(c[4] >> 16) == 320 ? 1 : 0] = true; gspInterrupt(4); }
}
static int gMonkey; extern s16 gPadX, gPadY, gPadCX; extern bool gTouch; extern u16 gTouchX, gTouchY;
// From place to place: -g first:last of kAreas (the entrance's upper bits and how many entrances each has). Where the program keeps
// its state is known from MM3D-PC and Project Restoration (GPL-3)
static int gFrom = -1, gTo = -1, gEach = 420; static u8* gPlay; static int gWarpAt = getenv("WARPAT") ? atoi(getenv("WARPAT")) : 1200;
static const u8 kAreas[][2] = {{0x6C, 11}, {0x69, 13}, {0x6A, 10}, {0x6B, 8}, {0x6D, 3}, {0x00, 3}, {0x26, 3}, {0x51, 1}, {0x2B, 1}, {0x5E, 6}, {0x12, 1}, {0x07, 4}, {0x65, 2}, {0x31, 2}, {0x14, 2}, {0x04, 1}, {0x1D, 2}, {0x36, 1}, {0x17, 5}, {0x60, 7}, {0x16, 3}, {0x2A, 15}, {0x1F, 7}, {0x67, 6}, {0x32, 12}, {0x03, 2}, {0x3F, 2}, {0x3E, 2}, {0x3D, 3}, {0x21, 1}, {0x42, 11}, {0x06, 11}, {0x54, 3}, {0x02, 1}, {0x24, 1}, {0x28, 11}, {0x4F, 3}, {0x3B, 4}, {0x61, 1}, {0x43, 5}, {0x18, 3}, {0x1C, 1}, {0x19, 2}, {0x4D, 9}, {0x57, 9}, {0x29, 1}, {0x4B, 2}, {0x5A, 3}, {0x5B, 3}, {0x68, 3}, {0x4A, 5}, {0x45, 5}, {0x2F, 4}, {0x3A, 1}, {0x58, 2}, {0x59, 4}, {0x1E, 2}, {0x41, 1}, {0x34, 14}, {0x5F, 1}, {0x2C, 1}, {0x39, 1}, {0x25, 1}, {0x35, 10}, {0x30, 9}, {0x49, 7}, {0x22, 2}, {0x47, 4}, {0x38, 7}, {0x11, 15}, {0x20, 16}, {0x46, 3}, {0x5C, 2}, {0x50, 3}, {0x40, 6}, {0x05, 2}, {0x2D, 2}, {0x10, 16}, {0x4C, 1}, {0x52, 1}, {0x48, 2}, {0x4E, 3}, {0x5D, 1}, {0x1A, 7}, {0x53, 1}, {0x55, 4}, {0x56, 2}, {0x13, 2}, {0x15, 3}, {0x33, 5}, {0x66, 1}, {0x64, 1}, {0x27, 1}, {0x3C, 1}, {0x44, 2}, {0x63, 1}, {0x01, 1}, {0x23, 10}, {0x1B, 2}, {0x62, 3}, {0x0A, 17}};
static u8* save(u32 o) { return place(0x7751D8 + o); }
static u8* play() { u32 c = *(u32*)place(0x72F5C0); if (c < 0x100000) return nullptr; u32 g = *(u32*)(uintptr_t)(c + 0x16C); if (g < 0x100000 || g & 3) return nullptr; u8* p = (u8*)(uintptr_t)g; return p[0x13D] == 4 ? p : nullptr; }
static void walk() {
    if (gFrame < 600 || !(gPlay = play())) return; gScene = *(u16*)(gPlay + 0x148); if (gFrom < 0) return;
    *(u16*)place(0x775312) = *(u16*)place(0x775314) = 0x140; static const bool items = getenv("ITEMS"); if (items && gFrame % 100 == 0) { for (int i = 0; i < 24; i++) place(0x775354)[i] = (u8)i; memset(place(0x775390), 20, 24); }
    if (gFrame < gWarpAt) return; static int step = gFrom, door; if (step > gTo || step >= (int)(sizeof kAreas / 2)) { printf("walked\n"); hostEnd(0); }
    static const int most = getenv("DOORS") ? atoi(getenv("DOORS")) : 2; int e = kAreas[step][0] << 9 | door << 4; static int form = 0; const u8 f = getenv("FORM") ? (u8)atoi(getenv("FORM")) : (u8)(form++ % 5 ? 4 : form / 5 % 4);
    printf("STEP %d: frame %d, to %04x as %d; was in %d\n", step, gFrame, e, f, gScene); fflush(stdout); *save(0x26) = f; *(u16*)(gPlay + 0xC52E) = (u16)e; gPlay[0xC529] = 0x14; gWarpAt = gFrame + (getenv("EACH") ? atoi(getenv("EACH")) : gEach);
    if (++door >= kAreas[step][1] || door >= most) { door = 0; step++; }
}
static void state() { // FULL=form: as late in a game, with something on each button; TOUCH=frame:x:y:frames,...
    static const char* full = getenv("FULL"); if (full && gFrame >= gWarpAt - 100 && play() && gFrame % 100 == 0 && gFrame < gWarpAt + 1000000) { static bool once; if (!once) { once = true;
        for (int i = 0; i < 24; i++) place(0x775354)[i] = (u8)i, place(0x77536C)[i] = (u8)(0x32 + i); place(0x775316)[0] = 2; place(0x775317)[0] = 0x60; place(0x77531E)[0] = place(0x77531F)[0] = 1; *(u16*)place(0x775318) = 347; *(u32*)place(0x7753CC) = 0x12DB | 2 << 12; *(u32*)place(0x7753D0) = 0x00FFFFFF; memset(place(0x775390), 20, 24); memset(place(0x7753D4), 7, 10); memset(place(0x7753DE), 3, 9);
        u8* b = place(0x77532A); for (int f = 0; f < 4; f++) { static const u8 k[5] = {0, 1, 6, 9, 2}; for (int i = 1; i < 5; i++) b[f * 5 + i] = k[i]; } } }
    static const char* poke = getenv("POKE"); if (poke && gFrame >= gWarpAt - 100 && gFrame % 20 == 0) { u32 o, n, v; if (sscanf(poke, "%x:%x:%x", &o, &n, &v) == 3) memset(save(o), (int)v, n); } // of the saved game: from, how many, with what
    static const char* opens = getenv("OPEN"); if (opens) { // OPEN=frame:screen,...: asks for a menu as the game itself does (3 gear, 4 items, 5 map, 6 masks)
        u32* c = (u32*)place(0x72F5BC); static u32 was[5]; for (const char* q = opens; *q;) { int f, k, z = 0; if (sscanf(q, "%d:%d%n", &f, &k, &z) != 2) break; if (gFrame == f) { c[3] = *(u32*)place(0x656B00 + 4 * k); printf("OPEN %d at %d: %x\n", k, gFrame, c[3]); } q += z; if (*q == ',') q++; }
        { static u32 f; u8* g = c[1] ? (u8*)(uintptr_t)*(u32*)(uintptr_t)(c[1] + 0x16C) : nullptr; if (g && g[0x13D] == 4) { u32 v = *(u32*)(g + 0xAAC) ^ g[0xCCAC] << 16 ^ *(u32*)(g + 0xCAB0) * 3; if (v != f) { f = v; printf("FLAGS frame %d: %x bars %d cab0 %x caad %x fn %x %x\n", gFrame, *(u32*)(g + 0xAAC), g[0xCCAC], *(u32*)(g + 0xCAB0), g[0xCAAD], *(u32*)(g + 0xCAA0), *(u32*)(g + 0xCAA8)); } } }
        if (memcmp(was, c, 20)) { memcpy(was, c, 20); int a = -1, n = -1; for (int k = 0; k < 8; k++) { u32 v = *(u32*)place(0x656B00 + 4 * k); if (v == c[2]) a = k; if (v && v == c[3]) n = k; } printf("SCREEN frame %d: %d, next %d, flags %x\n", gFrame, a, n, c[4]); } }
    static const char* touches = getenv("TOUCH"); if (touches) for (const char* q = touches; *q;) { int f, x, y, n, z = 0; if (sscanf(q, "%d:%d:%d:%d%n", &f, &x, &y, &n, &z) != 4) break; if (gFrame >= f && gFrame < f + n) { gTouch = true; gTouchX = (u16)x; gTouchY = (u16)y; } q += z; if (*q == ',') q++; }
}
static void monkey() { // plays, always alike
    static u32 r = 1; if (!gMonkey || gFrame < 400) return; if (gFrame == 400) r = gMonkey;
    if (gFrame % 12 == 0) { r = r * 1103515245 + 12345; u32 q = r >> 16 & 31; static const u32 k[32] = {1,1,1,1,1,1,1,1,1,8,8,2,0x800,0x400,0x100,0x200,0x10,0x20,0x40,0x80,1,1,0x80,0x10,0,0,0,0,1,1,1,0x80};
        gPad = k[q]; r = r * 1103515245 + 12345; int d = r >> 16 & 15; gPadX = d == 1 ? 150 : d == 2 ? -150 : 0; gPadY = d >= 3 && d < 9 ? 150 : d == 9 ? -150 : 0;
        r = r * 1103515245 + 12345; gTouch = (r >> 16 & 15) == 0; gTouchX = (r >> 20) % 320; gTouchY = (r >> 12) % 240; }
    if (gFrame % 12 == 6) { gPad = 0; gTouch = false; }
    static const char* keys = getenv("KEYS"); static int from = getenv("KEYSFROM") ? atoi(getenv("KEYSFROM")) : 0; if (keys && gFrame >= from) { gPad = 0; gPadX = gPadY = 0; gTouch = false; for (const char* q = keys; *q;) { char* e; u32 f = (u32)strtoul(q, &e, 10), b = *e == ':' ? (u32)strtoul(e + 1, &e, 16) : 0; if ((u32)gFrame >= f && (u32)gFrame < f + 6) { gPad = b & 0xFFFF; gPadY = b >> 16 & 1 ? 150 : b >> 17 & 1 ? -150 : 0; gPadX = b >> 18 & 1 ? 150 : b >> 19 & 1 ? -150 : 0; } q = *e == ',' ? e + 1 : e; if (*e && *e != ',') break; } } // KEYS=frame:buttons,...
    if (getenv("ONE")) { bool main = *(u32*)place(0x72F5C4) && *(u32*)place(0x72F5C4) == *(u32*)place(0x656B04); { static int held; if (gPad & 4) { if (++held == 30) gBookKey = 8; } else { if (held && held < 30) gMapKey = true; held = 0; } } oneScreen(true, main); static bool was, aw; if (was != gHudHold) { was = gHudHold; printf("HOLD %d frame %d\n", was, gFrame); } if (aw != gHudAway) { aw = gHudAway; printf("AWAY %d frame %d\n", aw, gFrame); } }
    static int second = -1; if (second < 0) second = getenv("CSTICK") ? atoi(getenv("CSTICK")) : 0; if (second) gPadCX = (s16)second; // (the second stick held to one side)
}
void gpuSwap(int, const u32*) {}
static void shut();
void gpuVblank() {
    shut();
    { static const char* k = getenv("CHEATS"); if (k) { gCheats.ammo = strchr(k, 'a'); gCheats.health = strchr(k, 'h'); gCheats.jump = strchr(k, 'j'); gCheats.magic = strchr(k, 'm'); gCheats.razor = strchr(k, 'z'); gCheats.rupees = strchr(k, 'r'); gCheats.time = strchr(k, 't'); cheatsApply(); } if (getenv("CLOCK") && gFrame % 200 == 0) printf("CLOCK frame %d: %04x, hearts %x of %x, magic %x, rupees %d, arrows %d\n", gFrame, *(u16*)place(0x7751F8), *(u16*)place(0x775314), *(u16*)place(0x775312), *place(0x775317), *(u16*)place(0x775318), place(0x775390)[1]); }
    if (gLists) { printf("%4d: %u lists %u bytes %016llx read %llu\n", gFrame, gLists, gBytes, (unsigned long long)gHash, (unsigned long long)gRead); fflush(stdout); }
    gLists = gBytes = 0; gHash = 0xcbf29ce484222325ull; gFrame++; monkey(); state(); walk();
    static int kept; static const int most = getenv("DUMPS") ? atoi(getenv("DUMPS")) : 2; if (gDump && ++kept == most) { fclose(gDump); gDump = nullptr; kept = 0; } // (a frame is two of these)
    static const int from = getenv("FROM") ? atoi(getenv("FROM")) : 0; if (gDumpAt > 0 && gFrame >= from && gFrame % gDumpAt == 0) { { char n[32]; snprintf(n, sizeof n, "frame%d.bin", gFrame); gDump = fopen(n, "wb"); } fwrite(gLinear.at, 1, gLinear.size, gDump); fwrite(gVram.at, 1, gVram.size, gDump); fwrite(&gPica, 1, sizeof gPica, gDump); }
    if (gFrame >= gStop) {
        if (getenv("STACKS")) { void stackUse(); stackUse(); } keepState(); if (gWave) fclose(gWave); fflush(stdout); _exit(0); }
}
#include <signal.h>
#include <ucontext.h>
static bool gWords = getenv("WORDS");
void backtrace(u32* r);
static u32 old(u32 a) { if (a - (u32)(uintptr_t)gProgram.at < 0x54B000) return a - (u32)(uintptr_t)gProgram.at + 0x100000; if (a - (u32)(uintptr_t)gData.at < gData.size) return a - (u32)(uintptr_t)gData.at + 0x64B000; return a; }
#include <sys/mman.h>
static u8* gOld; static u32 gOldHits;
static void learn(const char* rom) { (void)rom; gOld = (u8*)mmap((void*)0x100000, 0x6CF000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0); if (gOld != (u8*)0x100000) { perror("no copy"); return; } memcpy(gOld, gProgram.at, 0x54B000); memcpy(gOld + 0x54B000, gData.at, 0x184000); mprotect(gOld, 0x6CF000, PROT_NONE); }
static void shut() { if (gOldHits) { mprotect(gOld, 0x6CF000, PROT_NONE); gOldHits = 0; } }
static void fault(int, siginfo_t* i, void* c) {
    { u32 a = (u32)(uintptr_t)i->si_addr; if (gOld && a >= 0x100000 && a < 0x7CF000) { auto& m = ((ucontext_t*)c)->uc_mcontext; static std::map<u64, int> seen; u64 k = (u64)m.arm_pc << 32 | a; if (!seen[k]++) { printf("OLD: %08x by %06x lr %06x scene %d\n", a, old(m.arm_pc), old(m.arm_lr), gScene); fflush(stdout); } mprotect((void*)(a & ~0xFFFu), 0x1000, PROT_READ | PROT_WRITE); gOldHits++; return; } }
    auto& m = ((ucontext_t*)c)->uc_mcontext; u32* r = (u32*)&m.arm_r0;
    printf("fault: pc %06x lr %06x at %08x\n", old(m.arm_pc), old(m.arm_lr), (u32)(uintptr_t)i->si_addr);
    for (int k = 0; k < 14; k++) printf(" r%d %08x(%06x)", k, r[k], old(r[k])); printf("\n"); fflush(stdout);
    if (gWords) { u32* q = (u32*)(uintptr_t)m.arm_sp; for (int i = 0; i < 90; i++) { u32 v = q[i]; if (i % 10 == 0) printf("\n "); printf(" %x", v); continue; if (v >= 0x100010 && v < 0x61c000) { u32 w = *(u32*)place((v & ~3u) - 4); if ((w >> 24 & 15) == 11 || (v & 1)) printf(" %x:%06x", i * 4, v); } } printf("\n"); }
    u32 f[11] = {}; f[10] = m.arm_sp; if (m.arm_sp) backtrace(f); fflush(stdout); _exit(9);
}
u64 hostTicks(u64 t) { return t; }
bool hostMotion(float* g, float* a) { // TURN=from:to:left:up[:lean] degrees a second, and how far from lying flat the console is held
    static float v[5] = {0, 0, 0, 0, 40}, up[3]; static bool first = true; static u64 last; if (first) { first = false; if (getenv("TURN")) sscanf(getenv("TURN"), "%f:%f:%f:%f:%f", v, v + 1, v + 2, v + 3, v + 4); up[1] = sinf(v[4] / 57.29578f); up[2] = cosf(v[4] / 57.29578f); last = kernelTicks(); }
    float dt = (kernelTicks() - last) / 268111856.f; last = kernelTicks(); bool on = gFrame >= v[0] && gFrame < v[1]; float k = on ? sinf(3.14159f * (gFrame - v[0]) / (v[1] - v[0])) / 57.29578f : 0; static u32 r = 1; for (int i = 0; i < 3; i++) { r = r * 1103515245 + 12345; g[i] = up[i] * v[2] * k + ((r >> 16 & 255) - 127.5f) * 0.0001f; } g[0] += v[3] * k; // (as a hand does it: a perfectly even turn is taken for a fault of the sensor)
    float c[3] = {g[1] * up[2] - g[2] * up[1], g[2] * up[0] - g[0] * up[2], g[0] * up[1] - g[1] * up[0]}, n = 0; for (int i = 0; i < 3; i++) { up[i] -= c[i] * dt; n += up[i] * up[i]; } n = sqrtf(n); for (int i = 0; i < 3; i++) a[i] = up[i] /= n; return true;
}
std::string hostText(const std::string& hint, const std::string& now, int most, bool&) { printf("keyboard: \"%s\", now \"%s\", %d at most\n", hint.c_str(), now.c_str(), most); return "Link"; }
Obj* hostLater(std::function<void()> work) { work(); return nullptr; }
u64 hostClock() { return 4007622840000ull + kernelTicks() / 268112; } // (always the same day: what is played is always alike)
void hostIdle(u64) {}
void hostWake() {}
void hostHeard(int) {}
u32 romRead(int f, void* p, u32 n, u64 at);
Obj* hostRead(int f, void* p, u32 n, u64 at) { romRead(f, p, n, at); return nullptr; }
void hostDspFrame() { s16 b[320]; dspFrame(b); if (gWave) fwrite(b, 4, 160, gWave); servicesDspDone(); }
void hostInput() {}

void hostEnd(int why) { if (gWave) fclose(gWave); fflush(stdout); _exit(why); }
void hostClear(void* p, u32 n) { __builtin___clear_cache((char*)p, (char*)p + n); }
int main(int n, char** v) {
    setvbuf(stdout, nullptr, _IOFBF, 65536);
    for (int i = 2; i < n; i++) { if (!strcmp(v[i], "-t")) gTrace++; else if (!strcmp(v[i], "-n")) gStop = atoi(v[++i]); else if (!strcmp(v[i], "-l")) gList = fopen(v[++i], "a"); else if (!strcmp(v[i], "-g")) { sscanf(v[++i], "%d:%d", &gFrom, &gTo); extern bool gDspQuick; gDspQuick = true; gStop = 1 << 30; } else if (!strcmp(v[i], "-w")) gWave = fopen(v[++i], "wb"); else if (!strcmp(v[i], "-m")) gMonkey = atoi(v[++i]); else if (!strcmp(v[i], "-d")) gDumpAt = atoi(v[++i]); }
    oneHooks(); if (!memoryInit() || !programLoad(v[1])) return 1;
    romPrograms();
    if (getenv("LEARN")) learn(v[1]);
    struct sigaction a = {}; a.sa_sigaction = fault; a.sa_flags = SA_SIGINFO | SA_ONSTACK; sigaction(SIGSEGV, &a, nullptr); sigaction(SIGILL, &a, nullptr); sigaction(SIGBUS, &a, nullptr);
    fflush(stdout); kernelRun();
}
#endif
