#pragma once
// Text for the drawn menus (overlay_front.inc): every letter made at the very size it is shown at, from its outline, without hinting and with
// 256 shades of edge, a quarter of a pixel exact sideways and on whole pixels upwards. The bundled Inika; Segoe UI for what it does not have.
#include <d3d9.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace scit::overlay {

class CleanText {
public:
    struct Glyph { float u0 = 0, v0 = 0, u1 = 0, v1 = 0; int x = 0, y = 0, w = 0, h = 0; };   // x, y: its upper left corner from the pen on the baseline
    static float Size(float px) { return std::max(6.f, std::round(px * 2.f) * 0.5f); }          // the sizes that are made: half pixels
    bool Ready();                                       // the fonts are there
    void Begin(IDirect3DDevice9* dev, float height);    // once per frame, before any text: the picture the letters go into
    float Measure(float px, const std::string& s);
    // Calls draw(glyph, x, y) for every letter, at whole pixels. cy: the middle of the line.
    template <class F> void Lay(float px, float x, float cy, const std::string& s, F&& draw) {
        px = Size(px);
        const float base = std::round(cy + (ascent_ - descent_) * 0.5f * px / kEm);
        float pen = x;
        uint32_t last = 0;
        for (size_t i = 0; i < s.size();) {
            const uint32_t cp = Next(s, i);
            pen += Kern(last, cp) * px / kEm;
            last = cp;
            if (cp != ' ') {
                const float q = std::round(pen * 4.f) * 0.25f, whole = std::floor(q);
                if (const Glyph* g = Find(cp, px, int((q - whole) * 4.f + 0.5f)); g && g->w > 0) draw(*g, whole + float(g->x), base + float(g->y));
            }
            pen += Advance(cp) * px / kEm;
        }
    }
    IDirect3DTexture9* Texture() const { return tex_; }
    void Release();

private:
    static constexpr float kEm = 1024.f;
    static uint32_t Next(const std::string& s, size_t& i);
    int Face(uint32_t cp);                              // 0 Inika, 1 Segoe UI, -1 neither
    float Advance(uint32_t cp);
    float Kern(uint32_t a, uint32_t b) const;
    const Glyph* Find(uint32_t cp, float px, int phase);
    void Clear();

    HDC dc_ = nullptr;
    HFONT font_[2]{};
    bool tried_ = false;
    float ascent_ = 0, descent_ = 0;
    std::unordered_map<uint32_t, float> advance_;       // of 1024
    std::unordered_map<uint32_t, int> face_;
    std::unordered_map<uint32_t, float> kern_;
    std::unordered_map<uint64_t, Glyph> glyphs_;
    IDirect3DTexture9* tex_ = nullptr;
    int side_ = 0, x_ = 1, y_ = 1, row_ = 0;
};

} // namespace scit::overlay
