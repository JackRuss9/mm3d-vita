// The text in high definition: the program's letters (16x18 each, in one texture) are drawn again from a free font (font/),
// four times as large, each at the same place and as wide as the one it stands for. Nothing else knows of it.
#pragma once
#include "pica.h"
extern bool gTextHd; bool textLoad(const char* file);
const u8* textAtlas(const u8* tiles, u32 w, u32 h, u32 format); // the same texture in 1024x1024, 8 bits of alpha, in the PICA's order; nullptr: it is no such texture
