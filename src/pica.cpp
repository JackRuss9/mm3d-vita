#include "pica.h"
#include <cstring>
#include <cstdio>
Pica gPica;
static float bits(u32 v) { float f; memcpy(&f, &v, 4); return f; }
static float small(u32 v, int e, int m) {
    u32 s = v >> (e + m) & 1, x = v >> m & ((1u << e) - 1), f = v & ((1u << m) - 1), bias = (1u << (e - 1)) - 1;
    if (!x && !f) return bits(s << 31);
    if (x == (1u << e) - 1) return bits(s << 31 | 0x7F000000);
    return bits(s << 31 | (x + 127 - bias) << 23 | f << (23 - m));
}
float picaF24(u32 v) { return small(v, 7, 16); }
float picaF20(u32 v) { return small(v, 7, 12); }
float picaF16(u32 v) { return small(v, 5, 10); }
static void vec24(const u32* w, float* o) { o[3] = picaF24(w[0] >> 8); o[2] = picaF24((w[0] & 0xFF) << 16 | w[1] >> 16); o[1] = picaF24((w[1] & 0xFFFF) << 8 | w[2] >> 24); o[0] = picaF24(w[2] & 0xFFFFFF); }
static void shader(PicaShader& s, u32 reg, u32 v) { // reg from 0x280 or 0x2B0
    if (reg == 0x10) { s.floatAt = v; s.floatHave = 0; }
    else if (reg >= 0x11 && reg <= 0x18) {
        s.floatWords[s.floatHave++] = v; bool full = s.floatAt >> 31;
        if (s.floatHave == (full ? 4u : 3u)) {
            u32 i = s.floatAt & 0xFF; float o[4];
            if (full) for (int k = 0; k < 4; k++) o[3 - k] = bits(s.floatWords[k]); else vec24(s.floatWords, o);
            if (i < 96) memcpy(s.f[i], o, 16);
            s.floatAt++; s.floatHave = 0;
        }
    } else if (reg == 0x1B) s.codeAt = v & 0xFFF;
    else if (reg >= 0x1C && reg <= 0x23) { u32 i = s.codeAt++ & 511; if (s.code[i] != v) { s.code[i] = v; s.dirty = true; } }
    else if (reg == 0x25) s.swizzleAt = v & 0xFFF;
    else if (reg >= 0x26 && reg <= 0x2D) { u32 i = s.swizzleAt++ & 127; if (s.swizzle[i] != v) { s.swizzle[i] = v; s.dirty = true; } }
}
static u32 gLutAt;
static void write(u32 reg, u32 v, u32 mask) {
    Pica& p = gPica; if (reg >= 0x300) return;
    static const u32 kMask[16] = {0, 0xFF, 0xFF00, 0xFFFF, 0xFF0000, 0xFF00FF, 0xFFFF00, 0xFFFFFF, 0xFF000000, 0xFF0000FF, 0xFF00FF00, 0xFF00FFFF, 0xFFFF0000, 0xFFFF00FF, 0xFFFFFF00, 0xFFFFFFFF};
    u32 m = kMask[mask]; v = p.r[reg] = (p.r[reg] & ~m) | (v & m);
    if (reg >= 0x2B0) { shader(p.vs, reg - 0x2B0, v); return; }
    if (reg >= 0x280) return; // (geometry programs are not made)
    if (reg >= 0x1C8 && reg <= 0x1CF) { u32 t = p.r[0x1C5] >> 8 & 31; if (t < 24) { if (p.lut[t][gLutAt] != v) { p.lut[t][gLutAt] = v; p.lutDirty |= 1u << t; } } gLutAt = (gLutAt + 1) & 255; return; }
    if (reg >= 0xE8 && reg <= 0xEF) { u32 i = p.r[0xE6]++ & 127; if (p.fog[i] != v) { p.fog[i] = v; p.fogDirty = true; } return; }
    switch (reg) {
    case 0x1C5: gLutAt = v & 255; break;
    case 0x22E: rDraw(false); break;
    case 0x22F: rDraw(true); break;
    case 0x232: p.fixedAt = v; p.fixedHave = 0; break;
    case 0x233: case 0x234: case 0x235:
        p.fixedWords[p.fixedHave++] = v;
        if (p.fixedHave == 3) { p.fixedHave = 0; u32 i = p.fixedAt & 15; if (i < 12) { vec24(p.fixedWords, p.fixed[i]); p.fixedAt++; } else { static bool said; if (!said) printf("vertices one by one are not made\n"); said = true; } }
        break;
    }
}
// many words for one register, as most of a list is: true, they are done
static bool burst(u32 reg, const u32* w, u32 n) { // w[0] is the first, the others follow after the header's place
    Pica& p = gPica;
    if (reg >= 0x2C1 && reg <= 0x2C8) { PicaShader& s = p.vs; if (s.floatHave) return false; const bool full = s.floatAt >> 31; const u32 k = full ? 4 : 3; if (n % k) return false;
        for (u32 j = 0; j < n; j += k, w += k) { const u32 i = s.floatAt++ & 0xFF; if (i >= 96) continue; if (full) { u32* o = (u32*)s.f[i]; o[3] = w[0]; o[2] = w[1]; o[1] = w[2]; o[0] = w[3]; } else vec24(w, s.f[i]); }
        p.r[reg] = w[-1]; return true; }
    if (reg >= 0x1C8 && reg <= 0x1CF) { const u32 t = p.r[0x1C5] >> 8 & 31; if (t < 24) { u32 diff = 0, at = gLutAt; u32* o = p.lut[t]; for (u32 j = 0; j < n; j++, at = (at + 1) & 255) { diff |= o[at] ^ w[j]; o[at] = w[j]; } if (diff) p.lutDirty |= 1u << t; } gLutAt = (gLutAt + n) & 255; p.r[reg] = w[n - 1]; return true; }
    if (reg >= 0x2CC && reg <= 0x2D3) { PicaShader& s = p.vs; u32 diff = 0; for (u32 j = 0; j < n; j++) { u32& c = s.code[s.codeAt++ & 511]; diff |= c ^ w[j]; c = w[j]; } if (diff) s.dirty = true; p.r[reg] = w[n - 1]; return true; }
    if (reg >= 0x2D6 && reg <= 0x2DD) { PicaShader& s = p.vs; u32 diff = 0; for (u32 j = 0; j < n; j++) { u32& c = s.swizzle[s.swizzleAt++ & 127]; diff |= c ^ w[j]; c = w[j]; } if (diff) s.dirty = true; p.r[reg] = w[n - 1]; return true; }
    return false;
}
void picaRun(const u32* w, u32 n) {
    Pica& p = gPica;
    for (u32 i = 0; i + 1 < n;) {
        u32 v = w[i], h = w[i + 1], reg = h & 0xFFFF, mask = h >> 16 & 15, more = h >> 20 & 0xFF; bool each = h >> 31;
        if (i + 2 + more > n) return;
        if (more >= 2 && !each && mask == 15) { static u32 q[260]; q[0] = v; memcpy(q + 1, w + i + 2, more * 4); if (burst(reg, q, more + 1)) { i += 2 + more; i = (i + 1) & ~1u; continue; } }
        if (each && mask == 15 && reg >= 0x200 && reg + more < 0x228) { p.r[reg] = v; memcpy(p.r + reg + 1, w + i + 2, more * 4); i += 2 + more; i = (i + 1) & ~1u; continue; } // (they only wait to be read)
        write(reg, v, mask); u32 jump = reg;
        for (u32 k = 0; k < more; k++) { if (each) reg++; write(reg, w[i + 2 + k], mask); if ((reg & ~1u) == 0x23C) jump = reg; }
        if ((jump & ~1u) == 0x23C) { // on to another list: its place and size may come in the same writes
            u32 k = jump - 0x23C; const u32* to = (const u32*)physical(gPica.r[0x23A + k] << 3); if (to) picaRun(to, gPica.r[0x238 + k] * 2); return;
        }
        i += 2 + more; i = (i + 1) & ~1u;
    }
}
