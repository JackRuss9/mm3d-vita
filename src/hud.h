// Everything on one screen: what the lower screen shows is kept instead of drawn, and its pieces are put over the
// picture (while playing) or beside it (menus). Only draws are moved: the program does not know of it.
#pragma once
#include "render.h"
struct HudPart { int screen; float from[4], to[4]; }; // of 0 the upper or 1 the lower screen this part (0 to 1), to here on a picture of 960x544: x, y, width, height
extern int gHudOn; extern bool gHudMap;  // the mode; with the small map
bool hudTake(const Draw& d);             // a device asks before it draws: true, it is kept
void hudLower(); void hudUpper();        // that screen is complete
int hudParts(HudPart* p);                // how the picture is put together, at most 4
bool hudTouch(float x, float y, u16* tx, u16* ty); // a finger on the picture: where it is on the lower screen
enum { HUD_NONE, HUD_PLAY, HUD_ITEMS, HUD_MAP, HUD_TUNE, HUD_BOOK, HUD_OTHER, HUD_TITLE }; int hudState();
int hudTab();                             // of the menu with two: 1 the masks, 2 the items
