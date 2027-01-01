// Cheats. Where the game keeps each thing is known from MM3D-PC and Project Restoration (GPL-3); the American program, revision 1.
#include "ctr.h"
#include "cheats.h"
extern u32 gPad; Cheats gCheats;
static inline u8& b(u32 a) { return *place(a); } static inline u16& h(u32 a) { return *(u16*)place(a); } static inline u32& w(u32 a) { return *(u32*)place(a); }
void cheatsApply() {
    static bool held; static u16 at; const Cheats& c = gCheats; if (!(c.ammo | c.health | c.jump | c.magic | c.razor | c.rupees | c.time)) { held = false; return; }
    const u32 m = w(0x72F5C0); if (m < 0x100000) return; const u32 q = *(u32*)(uintptr_t)(m + 0x16C); if (q < 0x100000 || q & 3) return; u8* play = (u8*)(uintptr_t)q; if (play[0x13D] != 4) { held = false; return; } // (only while a place is being played)
    // The clock goes a few units at a time; when it goes further at once it is the game's own doing (a song, a new day), and is let be
    if (c.time) { u16& now = h(0x7751F8); const u16 step = (u16)(now - at); if (!held || (step > 0x40 && step < 0xFFC0)) at = now; held = true; if (now != at) now = at; } else held = false;
    const u32 up = w(0x7753CC); // (how much fits: the quiver, the bag, the wallet, the sticks, the nuts)
    if (c.health) { const u16 most = h(0x775312); if (most && h(0x775314) < most) h(0x775314) = most; }
    if (c.magic) { const u8 level = b(0x775316); if (level == 1 || level == 2) b(0x775317) = (u8)(level * 0x30); }
    if (c.rupees) { static const u16 k[4] = {99, 200, 500, 500}; h(0x775318) = k[up >> 12 & 3]; }
    if (c.ammo) { static const u8 q[8] = {0, 30, 40, 50, 50, 50, 50, 50}, bag[8] = {0, 20, 30, 40, 40, 40, 40, 40}, st[8] = {10, 10, 20, 30, 30, 30, 30, 30}, nu[8] = {20, 20, 30, 40, 40, 40, 40, 40};
        const u8 k[7][2] = {{1, q[up & 7]}, {6, bag[up >> 3 & 7]}, {7, bag[up >> 3 & 7]}, {8, st[up >> 17 & 7]}, {9, nu[up >> 20 & 7]}, {10, 20}, {12, 1}}; for (auto& x : k) if (x[1] && b(0x775354 + x[0]) != 0xFF && b(0x775390 + x[0]) < x[1]) b(0x775390 + x[0]) = x[1]; }
    if (c.razor && (b(0x775352) & 15) == 2) h(0x77531A) = 100;
    if (c.jump && (gPad & 0x201) == 0x201) { const u32 link = *(u32*)(play + 0x20DC); if (link >= 0x100000 && !(link & 3) && !(*(u32*)(uintptr_t)(link + 0x11DB0) & 0x20000280)) *(float*)(uintptr_t)(link + 0x68) = 8; } // (not in a scene, nor when the game holds him)
}
