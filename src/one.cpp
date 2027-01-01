// All on one screen: what the 3DS has only on the glass has a button. The game keeps the menu that is open, *(0x72F5BC) + 8,
// and the one that comes next, + 0xC, and goes from any to any by itself: L and R write the next one (where these are is from
// Project Restoration). What the menus do as they come and go (0x179E7C: how far each of their films goes) is made many times
// faster then, and the last picture stays until the next menu is complete: from one to the other at once, with nothing between.
#include "ctr.h"
#include "hud.h"
int gBookKey; /* SELECT was kept down */ bool gMapKey; /* SELECT was pressed and let go, with nothing else */ extern u32 gPad; extern bool gTouch; extern u16 gTouchX, gTouchY; bool gHudHold; extern volatile bool gHudAway; static volatile int gFast;
static void film(u32* r) { if (gFast) ((float*)r)[-18] *= 12; } // (s0 of the program: it is kept just before r)
void oneHooks() { gHooks.push_back({0x179E7C, film}); }
void oneScreen(bool on, bool play) { // each 60th of a second, with gPad as the player has it
    static u32 last, was, taps, x, y; static int held, settle; static bool eat; static int closing; const bool map = gMapKey; gMapKey = false; const u32 down = gPad & ~last; last = gPad; u32* menus = (u32*)place(0x72F5BC); const u32* screens = (const u32*)place(0x656B00);
    static int away; if (menus[2] == (u32)(uintptr_t)place(0x6F7FBC) || menus[2] == (u32)(uintptr_t)place(0x6F79DC)) away = 30; else if (away) away--; gHudAway = !menus[1] || away; /* the title, the files, and what is left of them as they go */ if (!on || !menus[1]) { gFast = 0; gHudHold = false; held = 0; was = menus[2]; return; } static const u8 kOrder[4] = {3, 5, 6, 4}; // gear, map, masks, items
    auto isMenu = [&](u32 s) { if (s) for (int i : kOrder) if (s == screens[i]) return true; return false; };
    int page = -1; const u32 at = menus[3] ? menus[3] : menus[2]; if (at) for (int i = 0; i < 4; i++) if (at == screens[kOrder[i]]) page = i; if (page == 1 && *(const u8*)(uintptr_t)(screens[5] + 0x78E)) page = -1; // (that map is for flying)
    auto press = [&](u32 X, u32 Y) { x = X; y = Y; taps = 8; };
    auto open = [&](int k) { u8* g = (u8*)(uintptr_t)*(u32*)(uintptr_t)(menus[1] + 0x16C); if (!g || g[0x13D] != 4 || menus[3] || menus[2] != screens[1] || *(u16*)(g + 0xAAC)) return; *(u16*)(g + 0xAAC) = 1; g[0xCCAC] = 0; if (!g[0xCAAD]) *(u32*)(g + 0xCAB0) = 0; menus[3] = screens[k]; held = 1; }; // (the place stops; no black bars)
    if (play && page < 0) { gPad &= ~8u; if (down & 8) open(4), eat = true; else if (down & 64) press(28, 28); else if (down & 128) press(28, 212); else if (map) open(5); } if (play && page < 0) { gPad &= ~4u; if (gBookKey) { gBookKey--; gPad |= 4; } } else gBookKey = 0; // (the cross to the sides is the game's: Tatl is heard with it)
    if (page >= 0) { gPad &= ~0x300u; const int by = down & 0x200 ? 3 : down & 0x100 ? 1 : 0; if (by) { const u32 to = screens[kOrder[(page + by) & 3]]; if (to && to != menus[2]) { menus[3] = to; gHudHelp = false; } } if (down & 8) eat = true, closing = 6; }
    if (closing) { closing--; gPad |= 2; } if (!(last & 8)) eat = false; if (eat) gPad &= ~8u; // (START closes, as B does)
    if (taps) { taps--; gTouch = true; gTouchX = (u16)x; gTouchY = (u16)y; }
    // from one to another
    if (menus[3] && (isMenu(menus[3]) || isMenu(menus[2]))) { if (!held) held = 1; }
    if (menus[2] != was) { if (isMenu(menus[2]) || isMenu(was)) { if (!held) held = 1; settle = 6; } was = menus[2]; }
    if (held) { gFast = 1; held++; if (!menus[3] && settle && !--settle) held = 0; if (held > 45) held = 0; } else gFast = 0; gHudHold = held > 0;
}
