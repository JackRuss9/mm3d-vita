// Everything on one screen: what the lower screen shows is kept instead of drawn, and its pieces are put over the
// picture (while playing) or beside it (menus). Only draws are moved: the program does not know of it.
#pragma once
#include "render.h"
struct HudPart { int screen; float from[4], to[4]; }; // of 0 the upper or 1 the lower screen this part (0 to 1), to here on a picture of 960x544: x, y, width, height
extern int gHudOn; extern bool gHudMap, gHudHelp;  // the mode; with the small map; what the chosen thing is, over a menu
extern bool gHudPutting;                 // what comes now is what was kept
bool hudTake(const Draw& d);             // a device asks before it draws: true, it is kept
void hudLower(); void hudUpper();        // that screen is complete
int hudParts(HudPart* p);                // how the picture is put together, at most 4
bool hudTouch(float x, float y, u16* tx, u16* ty); // a finger on the picture: where it is on the lower screen
enum { HUD_NONE, HUD_PLAY, HUD_ITEMS, HUD_MAP, HUD_TUNE, HUD_BOOK, HUD_OTHER, HUD_TITLE, HUD_OVER }; int hudState();
extern volatile bool gHudAway;             // nobody is playing (the files, the title): what the lower screen has is never over the upper one
int hudPage();                           // of the menus that L and R go through: 0 the gear, 1 the map, 2 the masks, 3 the items; -1 none
extern int gHudCut[4]; extern bool gHudCutOn; // while something is put: cut there
extern bool gMapKey; extern int gBookKey; void oneScreen(bool on, bool play); void oneHooks(); // the buttons (one.cpp)
extern bool gHudHold; // the picture stays as it is: from a menu to the next one the game shows the place for a moment
