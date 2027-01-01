// The settings, as in the other ports: D-pad right and Square. The cheats: D-pad left and Circle. settings.txt in the game's folder is made with the
// defaults at the first start and written when the menu closes. Drawn over the finished picture.
#include "vita.h"
#include "moment.h"
#include "../src/ctr.h"
#include "../src/cheats.h"
#include "font8x16.h"
#include <psp2/ctrl.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
struct Item { const char *key, *label; const char* const* names; int count, def, value; bool next; };
static const char* const kLanguage[] = {"AUTO (THE CONSOLE'S)", "ENGLISH", "ESPANOL", "FRANCAIS"};
static const char* const kOnOff[] = {"OFF", "ON"}; static const char* const kShape[] = {"5:3 (THE 3DS'S)", "16:9 (WHOLE SCREEN)"};
static const char* const kCapture[] = {"OFF", "THE PICTURE", "AND THE LAST SECOND"}; static const char* const kLower[] = {"SMALL, IN A CORNER", "LARGE", "HIDDEN", "ALL ON ONE SCREEN"};
static const char* const kTouch[] = {"OFF", "FRONT TOUCH: LEFT, RIGHT", "REAR TOUCH: LEFT, RIGHT", "FRONT AND REAR TOUCH"};
enum { CAPTURE, ORDER, GYRO, TEXT, KEEP, LANGUAGE, LOWER, NATIVE, SHAPE, FPS, MAP, TRIGGERS, FIRST_CHEAT, C_AMMO = FIRST_CHEAT, C_HEALTH, C_MAGIC, C_JUMP, C_RAZOR, C_RUPEES, C_TIME, COUNT };
static Item gItems[COUNT] = {{"capture", "CAPTURE WITH L AND R", kCapture, 3, 0, 0}, {"draw_order", "DRAW SOLID THINGS FIRST (FASTER)", kOnOff, 2, 1, 1}, {"gyroscope", "GYROSCOPE", kOnOff, 2, 1, 1}, {"hd_text", "HD TEXT", kOnOff, 2, 1, 1}, {"keep_vertices", "KEEP VERTICES (FASTER)", kOnOff, 2, 1, 1}, {"language", "LANGUAGE (NEXT START)", kLanguage, 4, 0, 0}, {"lower_screen", "LOWER SCREEN", kLower, 4, 3, 3}, {"native_textures", "NATIVE TEXTURES (FASTER)", kOnOff, 2, 1, 1}, {"screen", "SCREEN", kShape, 2, 1, 1}, {"show_fps", "SHOW FPS", kOnOff, 2, 0, 0}, {"small_map", "SMALL MAP (ONE SCREEN)", kOnOff, 2, 1, 1}, {"zl_zr", "ZL AND ZR", kTouch, 4, 2, 2}, {"cheat_ammo", "ENDLESS ARROWS AND BOMBS", kOnOff, 2, 0, 0}, {"cheat_hearts", "ENDLESS HEARTS", kOnOff, 2, 0, 0}, {"cheat_magic", "ENDLESS MAGIC", kOnOff, 2, 0, 0}, {"cheat_jump", "FLY UP (L AND CIRCLE)", kOnOff, 2, 0, 0}, {"cheat_razor", "RAZOR SWORD STAYS SHARP", kOnOff, 2, 0, 0}, {"cheat_rupees", "RUPEES, ALWAYS FULL", kOnOff, 2, 0, 0}, {"cheat_time", "TIME STANDS STILL", kOnOff, 2, 0, 0}};
static const char* kFile = "ux0:data/mm3d/settings.txt"; static volatile bool gOpen; static int gAt; static int gPage, gWas[2] = {0, FIRST_CHEAT}; // 0 the settings, 1 the cheats (the last of the list)
static int first() { return gPage ? FIRST_CHEAT : 0; } static int last() { return gPage ? COUNT : FIRST_CHEAT; } static bool gChanged;
int menuCapture() { return gItems[CAPTURE].value; }
bool menuOrder() { return gItems[ORDER].value; }
bool menuNative() { return gItems[NATIVE].value; }
void menuCheats(Cheats& c) { c = {gItems[C_AMMO].value != 0, gItems[C_HEALTH].value != 0, gItems[C_JUMP].value != 0, gItems[C_MAGIC].value != 0, gItems[C_RAZOR].value != 0, gItems[C_RUPEES].value != 0, gItems[C_TIME].value != 0}; }
bool menuKeep() { return gItems[KEEP].value; }
int menuLanguage() { static const int k[4] = {0, 1, 5, 2}; return k[gItems[LANGUAGE].value]; } bool menuFps() { return gItems[FPS].value; } bool menuWide() { return gItems[SHAPE].value; } int menuLower() { return gItems[LOWER].value; } bool menuGyro() { return gItems[GYRO].value; } bool menuText() { return gItems[TEXT].value; } bool menuMap() { return gItems[MAP].value; } int menuTriggers() { return gItems[TRIGGERS].value; }
void menuSetLower(int v) { gItems[LOWER].value = v; gChanged = true; }
void menuSave() {
    FILE* f = fopen(kFile, "w"); if (!f) return; fprintf(f, "# Majora's Mask 3D for the Vita\nversion=2\n");
    for (const Item& i : gItems) { fprintf(f, "# %s:", i.label); for (int k = 0; k < i.count; k++) fprintf(f, " %d %s%s", k, i.names[k], k + 1 < i.count ? "," : ""); fprintf(f, " (default %d)\n%s=%d\n", i.def, i.key, i.value); } fclose(f); gChanged = false;
}
void menuLoad() {
    FILE* f = fopen(kFile, "r"); if (f) { char b[256]; int version = 1; while (fgets(b, sizeof b, f)) { char* e = strchr(b, '='); if (b[0] == '#' || !e) continue; *e = 0; if (!strcmp(b, "version")) version = atoi(e + 1); if (version < 2 && (!strcmp(b, "capture") || !strcmp(b, "lower_screen"))) continue; /* (other defaults since then) */ for (Item& i : gItems) if (!strcmp(i.key, b)) { int v = atoi(e + 1); if (v >= 0 && v < i.count) i.value = v; } } fclose(f); }
    menuSave();
}
bool menuPad(uint32_t b) { // true: the pad is the menu's
    static uint32_t was; uint32_t down = b & ~was; was = b; static uint32_t both = 0; static bool held;
    if (held) { if (b & both) return true; held = false; }
    if (!gOpen) { for (int k = 0; k < 2; k++) if (const uint32_t w = k ? SCE_CTRL_LEFT | SCE_CTRL_CIRCLE : SCE_CTRL_RIGHT | SCE_CTRL_SQUARE; (b & (w | SCE_CTRL_LTRIGGER | SCE_CTRL_RTRIGGER)) == w) { both = w; gPage = k; gAt = gWas[k]; gOpen = held = true; return true; } if (gChanged && !b) menuSave(); return false; }
    if (down & SCE_CTRL_DOWN && ++gAt == last()) gAt = first(); if (down & SCE_CTRL_UP && --gAt < first()) gAt = last() - 1; gWas[gPage] = gAt;
    int d = down & (SCE_CTRL_RIGHT | SCE_CTRL_CROSS) ? 1 : down & SCE_CTRL_LEFT ? -1 : 0; if (d) { Item& i = gItems[gAt]; i.value = (i.value + d + i.count) % i.count; gChanged = true; }
    if (down & (SCE_CTRL_CIRCLE | SCE_CTRL_START)) { gOpen = false; held = false; menuSave(); was = b; static bool wait; (void)wait; }
    return true;
}
static void shade(uint32_t* p, int x, int y, int w, int h) { static uint32_t row[960]; for (int j = y; j < y + h; j++) { memcpy(row, p + j * 960 + x, w * 4); for (int i = 0; i < w; i++) row[i] = ((row[i] >> 2) & 0x3F3F3F) | 0xFF000000; memcpy(p + j * 960 + x, row, w * 4); } }
void menuText(uint32_t* p, int x, int y, uint32_t c, const char* s) { for (; *s; s++, x += 10) if (*s > 32 && *s < 127) for (int j = 0; j < 16; j++) for (int i = 0; i < 8; i++) if (kFont[*s - 32][j] >> (7 - i) & 1) { p[(y + j) * 960 + x + i] = c; p[(y + j) * 960 + x + i + 1] = c; } }
static volatile int gFps; void menuSetFps(int f) { gFps = f; }
void menuDraw(void* at) { // by the display's thread
    uint32_t* p = (uint32_t*)at; char b[128];
    if (menuFps()) { snprintf(b, sizeof b, "%d FPS", gFps); shade(p, 0, 0, 80, 20); menuText(p, 6, 2, 0xFFFFFFFF, b); }
    if (const char* t = momentSays()) { shade(p, 330, 500, 300, 24); menuText(p, 344, 504, 0xFFFFFFFF, t); }
    if (!gOpen) return; const int count = last() - first(), row = count > 15 ? 22 : 26, x = 110, w = 740, h = 90 + count * row, y = (544 - h) / 2; shade(p, x, y, w, h);
    menuText(p, x + 20, y + 14, 0xFFFFFFFF, gPage ? "CHEATS" : "SETTINGS"); menuText(p, x + 20, y + h - 30, 0xFFC0C0C0, "UP, DOWN: CHOOSE   LEFT, RIGHT: CHANGE   CIRCLE: CLOSE");
    for (int i = first(); i < last(); i++) { const Item& t = gItems[i]; int r = y + 42 + (i - first()) * row; uint32_t c = i == gAt ? 0xFFFFFFFF : 0xFFB0B0B0; if (i == gAt) menuText(p, x + 6, r, c, ">"); menuText(p, x + 20, r, c, t.label); menuText(p, x + 390, r, t.value == t.def ? (i == gAt ? 0xFFC0C0C0 : 0xFF909090) : 0xFF60E060, t.names[t.value]); }
}
