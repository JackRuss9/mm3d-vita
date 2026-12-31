// How many programs a list of recipes comes to: texts frame.bin list.txt *.shbin > the list with one line for each, in the same order
#include "../src/render.h"
#include "replay.h"
#include <map>
int devTexture(int, int, int, int, const u32* const*) { return 0; } int devAlpha(int, int, int, int, const u8*, bool) { return 0; } void devDrop(int) {} int devFog(int, const float*, int) { return 0; } int devTarget(int, int) { return 0; } void devCopy(int, int, float, float) {} void devClear(u32) {} void devDraw(const Draw&) {}
int main(int n0, char** v) { renderTouched(0, ~0u); replay(v[1]); for (int i = 3; i < n0; i++) { static u8 d[65536]; FILE* g = fopen(v[i], "rb"); u32 z = (u32)fread(d, 1, sizeof d, g); fclose(g); renderProgram(d, z); } FILE* f = fopen(v[2], "r"); char b[1024]; std::map<std::string, std::string> m; Recipe q; int n = 0; while (fgets(b, 1024, f)) if (recipeRead(b, q)) { n++; if (m.emplace(recipeText(q), recipeLine(q)).second) puts(recipeLine(q).c_str()); }
    int vs = 0; size_t big = 0; for (auto& x : m) { vs += x.second[0] == 'v'; big = std::max(big, x.first.size()); } fprintf(stderr, "%d recipes, %zu programs, %d of vertices, the longest %zu\n", n, m.size(), vs, big); }
