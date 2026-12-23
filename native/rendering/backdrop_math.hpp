#pragma once
// The parts of rendering/backdrop.cpp that need no game and no device: the mist's colour and height, and which of
// the game's vertex shaders draws what. Tested in tests/native_tests.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace scit::rendering::backdrop {

namespace mist {

// The game's fog as its settings hold it: a colour, and the heights between which it thickens downward
// (none above heightFrom + heightSpan, nothing but fog below heightFrom). The originals: black, -15 m, 18 m.
struct Fog {
    float colour[3]{};
    float heightFrom = 0.f, heightSpan = 0.f;
};

inline bool Same(const Fog& a, const Fog& b) {
    for (int i = 0; i < 3; ++i) if (std::fabs(a.colour[i] - b.colour[i]) > 1e-4f) return false;
    return std::fabs(a.heightFrom - b.heightFrom) < 1e-3f && std::fabs(a.heightSpan - b.heightSpan) < 1e-3f;
}

inline int Byte(float f) { return std::clamp(int(std::lround(f * 255.f)), 0, 255); }

// The mist for a level. `sky`: its two sky colours (SkyColors, as the settings hold them: beyond 1 is usual, the
// sky picture is dark). `strength`: 1 soft, 2 bright. A level whose fog already has a colour keeps it.
// The colour is a step of 1/255, so the sky's lower half (drawn from bytes) and the fogged walls meet exactly.
// v85 `routeLow` (when `route`): the lowest floor of the level's route. The mist then lies just under it, thick
// slowly over 18 m (v86), so what the route stands on is clear and what hangs below it sinks. Without: 5 m (7 m)
// higher than the level's own height fog, as in v84.
inline Fog Make(const Fog& level, const float sky[6], int strength, bool route = false, float routeLow = 0.f, bool dark = false) {
    Fog f = level;
    const float own = std::max({ level.colour[0], level.colour[1], level.colour[2] });
    if (own <= 0.02f) {
        const float* low = sky[0] + sky[1] + sky[2] >= sky[3] + sky[4] + sky[5] ? sky : sky + 3;
        float c[3];
        for (int i = 0; i < 3; ++i) c[i] = std::max(0.f, low[i]) * 0.18f * 0.45f;   // 0.18: the sky picture's grey
        const float grey = (0.3f * c[0] + 0.5f * c[1] + 0.2f * c[2]) * 1.4f;
        // v99: a deep blue, well under the path's own light, so the path stands out as it does over the original's black
        // (before: a grey violet as bright as the path).
        const float more = strength >= 2 ? 0.50f : 0.38f, sheer = 0.10f * std::max(c[2] - c[1], 0.f);
        for (int i = 0; i < 3; ++i) c[i] = std::min((c[i] + (grey - c[i]) * 0.08f + (i == 1 ? sheer : 0.f)) * more, 0.45f);
        if (std::max({ c[0], c[1], c[2] }) < 0.02f) { c[0] += 0.024f; c[1] += 0.027f; c[2] += 0.036f; }   // a sky with no colour: a dark grey still
        for (int i = 0; i < 3; ++i) f.colour[i] = float(Byte(c[i])) / 255.f;
    }
    // Quantize both built-in and sky-derived colours to the lower sky's byte palette.
    if (dark) for (float& c : f.colour) c = float(Byte(c * (own <= 0.02f ? 0.72f : 0.50f))) / 255.f;
    if (route) {
        // v99: a night's lies deeper and thickens more slowly: the valley is seen, the path is never touched.
        const bool night = own <= 0.02f;
        const float top = routeLow - (strength >= 2 ? 0.8f : 1.5f) - (night ? 0.8f : 0.f);
        const float thick = (strength >= 2 ? 14.f : 18.f) + (night ? 5.f : 0.f);   // v86: it thickens slowly (v85: 7 / 9 m, a hard floor)
        f.heightFrom = std::round((top - thick) * 10.f) / 10.f;
        f.heightSpan = thick;
    } else if (level.heightSpan > 8.f) {
        // Higher up, with the same upper edge: the floor the level stands on stays almost clear, what hangs below it sinks.
        const float lift = strength >= 2 ? 7.f : 5.f;
        f.heightFrom = level.heightFrom + lift;
        f.heightSpan = level.heightSpan - lift;
    }
    return f;
}

} // namespace mist

namespace shaders {

enum class What { Other, Sky, Level, LevelInstanced, Screen };

inline uint32_t Fnv(const uint32_t* code, size_t words) {
    uint32_t h = 2166136261u;
    const auto* b = reinterpret_cast<const uint8_t*>(code);
    for (size_t i = 0; i < words * 4; ++i) h = (h ^ b[i]) * 16777619u;
    return h;
}

// `code`: a whole vs_3_0 / ps_3_0 program of `words` tokens (shader_ahead::CodeLength).
//  - Sky: the game's CShdVS_Skydome, the one program its sky ring is drawn with.
//  - Level: the lit pieces of a level (platforms, walls): they alone take a third texture coordinate, the lightmap's.
//  - LevelInstanced (v85): the same, many at once (houses, trees, mushrooms, repeated tiles): the instance's matrix
//    is at c11 + 3 x its number (blend indices x 765).
//  - Screen (v85): a picture made on the screen (interface, snow flakes, the after-effects): no dp4 / m4x4 at all.
inline What Kind(const void* program, size_t words) {
    const auto* code = static_cast<const uint32_t*>(program);
    if (!code || words < 3 || (code[0] >> 16) != 0xFFFE) return What::Other;
    if (words == 63 && Fnv(code, words) == 0xF30EACCFu) return What::Sky;
    bool lightmap = false, bones = false, matrices = false;
    for (size_t i = 1; i < words;) {
        const uint32_t t = code[i];
        if (t == 0x0000FFFF) break;
        if ((t & 0xFFFF) == 0xFFFE) { i += 1 + ((t >> 16) & 0x7FFF); continue; }
        const size_t length = (t >> 24) & 0x0F;
        const uint32_t op = t & 0xFFFF;
        if (op == 0x09 || (op >= 0x14 && op <= 0x18)) matrices = true;   // dp4, m4x4 .. m3x2
        if (op == 0x1F && length == 2 && i + 2 < words) {   // dcl
            const uint32_t usage = code[i + 1] & 0x1F, index = (code[i + 1] >> 16) & 0x0F, reg = code[i + 2];
            const uint32_t type = ((reg >> 28) & 7) | ((reg >> 8) & 0x18);
            if (type == 1) {   // an input
                if (usage == 5 && index == 2) lightmap = true;
                if (usage == 2 || usage == 1) bones = true;
            }
        }
        i += 1 + length;
    }
    if (!matrices) return What::Screen;
    if (!lightmap) return What::Other;
    return bones ? What::LevelInstanced : What::Level;
}

// v85: the lit pieces' pixel programs (a cube map, and a picture read at their second texture coordinate: the
// lightmap, whose green is the light that reaches the spot). Right after that read, one instruction is put in:
// max rN.y, rN.y, c223.x - the light never goes below c223.x. The game never sets c223 (its highest is c32), and
// at 0 nothing changes. False (out untouched) for every other program.
constexpr uint32_t kFloorRegister = 223;
inline bool PatchLightmapFloor(const uint32_t* code, size_t words, std::vector<uint32_t>& out) {
    if (!code || words < 3 || code[0] != 0xFFFF0300u) return false;
    int texcoord1 = -1;
    bool cube = false;
    size_t at = 0;
    uint32_t dest = 0;
    for (size_t i = 1; i < words;) {
        const uint32_t t = code[i];
        if (t == 0x0000FFFF) break;
        if ((t & 0xFFFF) == 0xFFFE) { i += 1 + ((t >> 16) & 0x7FFF); continue; }
        const size_t length = (t >> 24) & 0x0F;
        const uint32_t op = t & 0xFFFF;
        if (op == 0x1F && length == 2 && i + 2 < words) {
            const uint32_t reg = code[i + 2], type = ((reg >> 28) & 7) | ((reg >> 8) & 0x18);
            if (type == 1 && (code[i + 1] & 0x1F) == 5 && ((code[i + 1] >> 16) & 0x0F) == 1) texcoord1 = int(reg & 0x7FF);
            if (type == 10 && ((code[i + 1] >> 27) & 0x0F) == 3) cube = true;
        }
        if (op == 0x42 && length == 3 && i + 3 < words && texcoord1 >= 0 && !at) {   // texld rN, v(texcoord1), s
            const uint32_t d = code[i + 1], s = code[i + 2];
            const uint32_t dType = ((d >> 28) & 7) | ((d >> 8) & 0x18), sType = ((s >> 28) & 7) | ((s >> 8) & 0x18);
            if (dType == 0 && sType == 1 && int(s & 0x7FF) == texcoord1 && ((d >> 16) & 0x2)) { at = i + 4; dest = d & 0x7FF; }
        }
        i += 1 + length;
    }
    if (!cube || !at) return false;
    out.assign(code, code + at);
    const uint32_t add[4] = { 0x0300000Bu, 0x80020000u | dest, 0x80550000u | dest, 0xA0000000u | kFloorRegister };
    out.insert(out.end(), add, add + 4);
    out.insert(out.end(), code + at, code + words);
    return true;
}

} // namespace shaders

} // namespace scit::rendering::backdrop
