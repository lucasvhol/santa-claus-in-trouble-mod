// See clean_text.hpp.
#include "overlay/clean_text.hpp"

namespace scit::overlay {

uint32_t CleanText::Next(const std::string& s, size_t& i) {
    const auto b = [&](size_t k) { return k < s.size() ? uint8_t(s[k]) : uint8_t(0); };
    const uint8_t c = b(i);
    if (c < 0x80) { ++i; return c; }
    if (c < 0xE0) { const uint32_t v = uint32_t(c & 31) << 6 | (b(i + 1) & 63); i += 2; return v; }
    if (c < 0xF0) { const uint32_t v = uint32_t(c & 15) << 12 | uint32_t(b(i + 1) & 63) << 6 | (b(i + 2) & 63); i += 3; return v; }
    i += 4;
    return '?';
}

bool CleanText::Ready() {
    if (tried_) return font_[0] != nullptr;
    tried_ = true;
    dc_ = CreateCompatibleDC(nullptr);
    if (!dc_) return false;
    const wchar_t* const names[2] = { L"Inika", L"Segoe UI" };
    for (int f = 0; f < 2; ++f)
        font_[f] = CreateFontW(-int(kEm), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, VARIABLE_PITCH | FF_SWISS, names[f]);
    if (!font_[0] || !font_[1]) { font_[0] = nullptr; return false; }
    SelectObject(dc_, font_[0]);
    TEXTMETRICW tm{};
    GetTextMetricsW(dc_, &tm);
    ascent_ = float(tm.tmAscent);
    descent_ = float(tm.tmDescent);
    if (const DWORD n = GetKerningPairsW(dc_, 0, nullptr)) {
        std::vector<KERNINGPAIR> pairs(n);
        for (DWORD i = 0, got = GetKerningPairsW(dc_, n, pairs.data()); i < got; ++i)
            if (pairs[i].iKernAmount) kern_[uint32_t(pairs[i].wFirst) << 16 | pairs[i].wSecond] = float(pairs[i].iKernAmount);
    }
    return true;
}

int CleanText::Face(uint32_t cp) {
    if (const auto it = face_.find(cp); it != face_.end()) return it->second;
    int f = -1;
    for (int i = 0; i < 2 && f < 0; ++i) {
        const wchar_t c = wchar_t(cp);
        WORD at = 0xFFFF;
        SelectObject(dc_, font_[i]);
        if (GetGlyphIndicesW(dc_, &c, 1, &at, GGI_MARK_NONEXISTING_GLYPHS) != GDI_ERROR && at != 0xFFFF) f = i;
    }
    return face_[cp] = f;
}

float CleanText::Advance(uint32_t cp) {
    if (const auto it = advance_.find(cp); it != advance_.end()) return it->second;
    int f = Face(cp);
    if (f < 0) return cp == '?' ? 0.f : Advance('?');
    SelectObject(dc_, font_[f]);
    ABC abc{};
    float w = 0;
    if (GetCharABCWidthsW(dc_, cp, cp, &abc)) w = float(abc.abcA + int(abc.abcB) + abc.abcC);
    return advance_[cp] = w;
}

float CleanText::Kern(uint32_t a, uint32_t b) const {
    if (!a || kern_.empty()) return 0.f;
    const auto it = kern_.find(a << 16 | (b & 0xFFFF));
    return it == kern_.end() ? 0.f : it->second;
}

float CleanText::Measure(float px, const std::string& s) {
    float w = 0;
    uint32_t last = 0;
    for (size_t i = 0; i < s.size();) { const uint32_t cp = Next(s, i); w += Kern(last, cp) + Advance(cp); last = cp; }
    return w * Size(px) / kEm;
}

void CleanText::Clear() {
    glyphs_.clear();
    x_ = y_ = 1;
    row_ = 0;
}

void CleanText::Begin(IDirect3DDevice9* dev, float height) {
    const int want = height > 1500.f ? 2048 : 1024;
    if (tex_ && side_ < want) Release();
    if (!tex_) {
        if (FAILED(dev->CreateTexture(UINT(want), UINT(want), 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex_, nullptr))) { tex_ = nullptr; return; }
        side_ = want;
        Clear();
    }
    if (y_ > side_ * 3 / 4) Clear();   // nearly full (another size of window, many pages seen): from the start again
}

const CleanText::Glyph* CleanText::Find(uint32_t cp, float px, int phase) {
    if (phase > 3) phase = 3;
    int f = Face(cp);
    if (f < 0) { if (cp == '?') return nullptr; cp = '?'; f = Face(cp); if (f < 0) return nullptr; }
    const uint64_t key = uint64_t(cp) << 32 | uint64_t(uint32_t(px * 2.f + 0.5f)) << 2 | uint64_t(phase);
    if (const auto it = glyphs_.find(key); it != glyphs_.end()) return &it->second;
    if (!tex_) return nullptr;
    constexpr int kFine = 4;                             // made four times as large, each way, and averaged
    const double k = double(px) * kFine / double(kEm);
    MAT2 m{};
    const LONG fixed = LONG(std::lround(k * 65536.0));
    memcpy(&m.eM11, &fixed, sizeof fixed);
    memcpy(&m.eM22, &fixed, sizeof fixed);
    GLYPHMETRICS gm{};
    SelectObject(dc_, font_[f]);
    Glyph g;
    const DWORD size = GetGlyphOutlineW(dc_, cp, GGO_GRAY8_BITMAP | GGO_UNHINTED, &gm, 0, nullptr, &m);
    if (size == GDI_ERROR || !size) return &(glyphs_[key] = g);
    std::vector<uint8_t> big(size);
    if (GetGlyphOutlineW(dc_, cp, GGO_GRAY8_BITMAP | GGO_UNHINTED, &gm, size, big.data(), &m) == GDI_ERROR) return &(glyphs_[key] = g);
    const auto floorDiv = [](int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); };
    const int bw = int(gm.gmBlackBoxX), bh = int(gm.gmBlackBoxY), pitch = (bw + 3) & ~3, left = int(gm.gmptGlyphOrigin.x) + phase, top = -int(gm.gmptGlyphOrigin.y);
    g.x = floorDiv(left, kFine);
    g.y = floorDiv(top, kFine);
    g.w = floorDiv(left + bw - 1, kFine) - g.x + 1;
    g.h = floorDiv(top + bh - 1, kFine) - g.y + 1;
    if (x_ + g.w + 1 > side_) { x_ = 1; y_ += row_ + 1; row_ = 0; }
    if (y_ + g.h + 1 > side_ || g.w + 2 > side_) return nullptr;
    std::vector<uint32_t> sum(size_t(g.w) * g.h, 0u);
    for (int y = 0; y < bh; ++y) for (int x = 0; x < bw; ++x)
        if (const uint8_t c = big[size_t(y) * pitch + x]) sum[size_t((top + y - g.y * kFine) / kFine) * g.w + size_t((left + x - g.x * kFine) / kFine)] += c;
    const RECT area{ x_, y_, x_ + g.w, y_ + g.h };
    D3DLOCKED_RECT r{};
    if (FAILED(tex_->LockRect(0, &r, &area, 0))) return nullptr;
    for (int y = 0; y < g.h; ++y) {
        auto* row = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(r.pBits) + size_t(y) * r.Pitch);
        for (int x = 0; x < g.w; ++x) row[x] = std::min(255u, (sum[size_t(y) * g.w + x] * 255u + 512u) / (64u * kFine * kFine)) << 24 | 0x00FFFFFFu;
    }
    tex_->UnlockRect(0);
    const float inv = 1.f / float(side_);
    g.u0 = float(x_) * inv; g.v0 = float(y_) * inv; g.u1 = float(x_ + g.w) * inv; g.v1 = float(y_ + g.h) * inv;
    x_ += g.w + 1;
    row_ = std::max(row_, g.h);
    return &(glyphs_[key] = g);
}

void CleanText::Release() {
    if (tex_) tex_->Release();
    tex_ = nullptr;
    side_ = 0;
    Clear();
}

} // namespace scit::overlay
