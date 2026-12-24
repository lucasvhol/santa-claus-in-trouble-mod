// The way into a level (menu/front.hpp), drawn whole: the game's holly frame, its font, painted banners and Santa himself. Included in
// overlay_renderer.cpp. The places are front.hpp's, so what is drawn is what the pointer finds.
void OverlayRenderer::DrawFront(IDirect3DDevice9* device, const menu::front::View& v, const core::ModConfig& cfg, float W, float H) {
    namespace fr = menu::front;
    const fr::Fit fit = fr::FitTo(W, H);
    const float u = fit.scale;
    const D3DCOLOR kInk = 0xff5c4d45, kSoft = 0xff86756a, kOlive = 0xff8d9b2c, kOliveDeep = 0xff5f6c12, kRim = 0xff8f7a66, kRed = 0xffaf2130, kGold = 0xffffd66e,
                   kCream = 0xfffffbe8, kPaper = 0xfffffaf0, kPaperLow = 0xffefe2cc;
    const auto place = [&](const fr::Box& b) { const float x = std::round(fit.x + b.x * u), y = std::round(fit.y + b.y * u); return fr::Box{ x, y, std::round(fit.x + (b.x + b.w) * u) - x, std::round(fit.y + (b.y + b.h) * u) - y }; };
    RegisterGameFont();
    clean_.Ready();
    clean_.Begin(device, H);
    const auto wide = [&](float px, const std::string& s) { return clean_.Measure(px, s); };
    const auto ink = [&](float px, float x, float cy, const std::string& s, D3DCOLOR c) {
        UseTex(clean_.Texture());
        clean_.Lay(px, x, cy, s, [&](const CleanText::Glyph& g, float gx, float gy) { QuadRaw(gx, gy, gx + float(g.w), gy + float(g.h), g.u0, g.v0, g.u1, g.v1, c, c); });
    };
    const auto shrink = [&](float px, float room, const std::string& s) { const float w = wide(px, s); return w > room && w > 0.f ? px * room / w : px; };
    const auto left = [&](float px, float x, float cy, const std::string& s, D3DCOLOR c) {
        if ((c >> 8 & 255) > 0xd8) ink(px, x, cy + 1.6f * u, s, 0x70303a00);   // light words on green: a shadow holds them
        ink(px, x, cy, s, c);
    };
    const auto middle = [&](float px, float cx, float cy, const std::string& s, D3DCOLOR c) { left(px, std::round(cx - wide(px, s) * 0.5f), cy, s, c); };
    const auto words = [&](float px, float x, float cy, const std::string& s, D3DCOLOR c) { 
        const float o = std::max(1.f, 1.6f * u);
        for (int i = 0; i < 8; ++i) ink(px, x + std::cos(float(i) * 0.7854f) * o, cy + std::sin(float(i) * 0.7854f) * o, s, 0x480b1022);
        ink(px, x, cy + 1.5f * u, s, 0xa00b1022);
        ink(px, x, cy, s, c);
    };
    const auto lines = [&](float px, float room, const std::string& s) {
        std::vector<std::string> out(1);
        for (size_t at = 0; at < s.size();) {
            const size_t end = std::min(s.find(' ', at), s.size());
            const std::string word = s.substr(at, end - at), with = out.back().empty() ? word : out.back() + " " + word;
            if (wide(px, with) <= room || out.back().empty()) out.back() = with; else out.push_back(word);
            at = end + 1;
        }
        return out;
    };
    const auto edge = [&](const fr::Box& b, bool on, float r) {   // quiet, or candy red with gold inside it for what has the focus
        if (on) {
            Shadow(b.x, b.y + 6.f * u, b.w, b.h, r, 16.f * u, 120);
            RoundRect(b.x - 5.f * u, b.y - 5.f * u, b.w + 10.f * u, b.h + 10.f * u, r + 5.f * u, 0xffc9303f, 0xff8e1623);
            RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, r + 2.f * u, 0xffffe49a, 0xffe0a53c);
        } else {
            Shadow(b.x, b.y + 3.f * u, b.w, b.h, r, 8.f * u, 60);
            RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, r + 2.f * u, kRim);
        }
    };
    const auto banner = [&](const fr::Box& b, int scene, int seed, bool day, bool on, bool here, float r) {
        edge(b, on, r);
        IDirect3DTexture9* t = rendering::banners::Get(device, scene, seed, day, int(b.w), int(b.h), r);
        if (!t) { RoundRect(b.x, b.y, b.w, b.h, r, 0xff17284e, 0xff35507e); return; }
        const D3DCOLOR c = !here ? 0xff808080 : on ? 0xffffffff : 0xffe6e6e6;
        UseTex(t);
        QuadRaw(b.x, b.y, b.x + b.w, b.y + b.h, 0, 0, 1, 1, c, c);
        UseTex(atlas_);
    };
    const auto number = [&](float cx, float cy, float r, int n, bool on) {
        Circle(cx, cy, r + 2.f * u, 0xa00b1022);
        Circle(cx, cy, r, on ? kGold : 0xfffff5dc);
        middle(r * 1.12f, cx, cy, std::to_string(n), 0xff8a3b1c);
        UseTex(atlas_);
    };
    // The four medals: finished (a flag), all presents, all creatures (a paw), in time (a clock).
    const auto medal = [&](float cx, float cy, float r, int kind, bool won, bool dark) {
        const D3DCOLOR ink = won ? 0xff6b3f08 : dark ? 0xb0dfe6f5 : 0xff86756a, hole = won ? 0xffeebb55 : dark ? 0xff1c2a50 : 0xffe5d9c4;
        Circle(cx, cy, r, won ? 0xffa8741a : dark ? 0x90c9d2e6 : 0xffa89684);
        Circle(cx, cy, r * 0.88f, hole);
        if (won) Circle(cx - r * 0.16f, cy - r * 0.2f, r * 0.55f, 0x70ffefb4);
        const float s = r / 12.f;   // drawn on 24 x 24
        const auto R = [&](float x, float y, float w, float h) { Rect(cx + x * s * 0.62f, cy + y * s * 0.62f, w * s * 0.62f, h * s * 0.62f, ink); };
        const auto C = [&](float x, float y, float q, D3DCOLOR c) { Circle(cx + x * s * 0.62f, cy + y * s * 0.62f, q * s * 0.62f, c); };
        const auto T = [&](float a, float b, float c, float d, float e, float f) { const float k = s * 0.62f; Tri(cx + a * k, cy + b * k, cx + c * k, cy + d * k, cx + e * k, cy + f * k, ink); };
        if (kind == 0) { R(-7, -10, 2.2f, 20); R(-4, -9, 8, 10); T(3.9f, -9, 11, -9, 3.9f, 1); T(3.9f, -4, 11, 1, 3.9f, 1); }
        else if (kind == 1) { R(-9, -4, 8, 4); R(1, -4, 8, 4); R(-8, 1, 7, 9); R(1, 1, 7, 9); C(-3.6f, -7, 3.2f, ink); C(3.6f, -7, 3.2f, ink); C(-3.6f, -7, 1.3f, hole); C(3.6f, -7, 1.3f, hole); }
        else if (kind == 2) { C(-7.5f, -1, 2.7f, ink); C(-2.8f, -6.4f, 2.9f, ink); C(2.8f, -6.4f, 2.9f, ink); C(7.5f, -1, 2.7f, ink); C(-2.4f, 5, 4.2f, ink); C(2.4f, 5, 4.2f, ink); C(0, 2.4f, 3.8f, ink); }
        else if (v.fps) for (int i = 0; i < 3; ++i) {   // a snowflake
            const float a = 1.0472f * float(i) + 0.5236f, x = std::cos(a), y = std::sin(a), t = 1.3f;
            T(x * 10 - y * t, y * 10 + x * t, x * 10 + y * t, y * 10 - x * t, -x * 10 - y * t, -y * 10 + x * t);
            T(x * 10 + y * t, y * 10 - x * t, -x * 10 + y * t, -y * 10 - x * t, -x * 10 - y * t, -y * 10 + x * t);
            for (const float e : { 1.f, -1.f }) for (const float q : { 1.f, -1.f }) {   // the two short arms near each end
                const float fx = x * 5.2f * e, fy = y * 5.2f * e, gx = std::cos(a + 0.86f * q) * 4.4f * e, gy = std::sin(a + 0.86f * q) * 4.4f * e, nx = -gy * 0.24f, ny = gx * 0.24f;
                T(fx + nx, fy + ny, fx - nx, fy - ny, fx + gx + nx, fy + gy + ny);
                T(fx - nx, fy - ny, fx + gx - nx, fy + gy - ny, fx + gx + nx, fy + gy + ny);
            }
        }
        else { C(0, 0, 10, ink); C(0, 0, 7.2f, hole); R(-1.1f, -5.5f, 2.2f, 7); R(-1.1f, -0.6f, 5.6f, 2.2f); }
        UseTex(atlas_);
    };
    const auto button = [&](const fr::Box& at, const std::string& text, bool on, bool green, bool off, float size) {
        const auto b = place(at);
        const float r = 14.f * u, px = shrink(size * u, b.w - 30.f * u, text);
        edge(b, on, r);
        RoundRect(b.x, b.y, b.w, b.h, r, off ? 0xffb9ad9d : green ? on ? 0xffa1b035 : kOlive : kPaper, off ? 0xff94887a : green ? kOliveDeep : kPaperLow);
        middle(px, b.x + b.w * 0.5f, b.y + b.h * 0.5f, text, green || off ? kCream : on ? 0xff8e2a20 : kInk);
        UseTex(atlas_);
    };
    const auto options = [&](const fr::Box& at, const std::vector<std::string>& name, const std::vector<std::string>* line, int now, bool on) {
        const auto b = place(at);
        const float r = 16.f * u;
        const int n = int(name.size());
        edge(b, on, r);
        RoundRect(b.x, b.y, b.w, b.h, r, kPaper, kPaperLow);
        float size = (line ? 26.f : 24.f) * u, under = 19.f * u;   // one size for all of them
        for (int i = 0; i < n; ++i) {
            const float room = place(fr::Part(at, n, i)).w - 14.f * u;
            size = shrink(size, room, name[size_t(i)]);
            if (line) under = shrink(under, room, (*line)[size_t(i)]);
        }
        for (int i = 0; i < n; ++i) {
            const auto p = place(fr::Part(at, n, i));
            const float g = 2.f * u, cx = p.x + p.w * 0.5f;
            const bool is = i == now;
            if (is) RoundRect(p.x + g, p.y, p.w - 2 * g, p.h, 11.f * u, kOlive, kOliveDeep);
            else if (on && v.part == i) RoundRect(p.x + g, p.y, p.w - 2 * g, p.h, 11.f * u, 0x40c8b48c);
            if (line) {
                middle(size, cx, p.y + p.h * 0.34f, name[size_t(i)], is ? kCream : 0xff6a5a50);
                middle(under, cx, p.y + p.h * 0.70f, (*line)[size_t(i)], is ? 0xffeef0c4 : kSoft);
            } else middle(size, cx, p.y + p.h * 0.5f, name[size_t(i)], is ? kCream : 0xff6a5a50);
            UseTex(atlas_);
        }
    };
    const auto wordBox = [&](const fr::Box& at) {
        const auto b = place(at);
        RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, 15.f * u, 0xffb8a48f);
        RoundRect(b.x, b.y, b.w, b.h, 13.f * u, 0xfff9f2e6, 0xfff3e8dc);
        return b;
    };

    // A dot and whether scores count, and what is in the way below it. right: against the right side of its place.
    const auto board = [&](const fr::Box& at, bool right) {
        if (v.board.empty()) return;
        const auto b = place(at);
        const float px = shrink(21.f * u, b.w - 32.f * u, v.board), low = shrink(18.f * u, b.w - 32.f * u, v.boardWhy), r = 7.5f * u;
        const float w = std::max(wide(px, v.board), v.boardWhy.empty() ? 0.f : wide(low, v.boardWhy)) + 30.f * u;
        const float x = right ? b.x + b.w - w : b.x, cy = v.boardWhy.empty() ? b.y + b.h * 0.5f : b.y + b.h * 0.5f - 13.f * u;
        UseTex(atlas_);
        Circle(x + r + 2.f * u, cy, r + 2.f * u, v.boardOk ? 0x667f8f22 : 0x66e08a2c);
        Circle(x + r + 2.f * u, cy, r, v.boardOk ? 0xff7f8f22 : 0xffe08a2c);
        left(px, x + 30.f * u, cy, v.board, v.boardOk ? kOliveDeep : 0xffa5561a);
        if (!v.boardWhy.empty()) left(low, x + 30.f * u, cy + 26.f * u, v.boardWhy, kSoft);
        UseTex(atlas_);
    };

    // ---- the page: what is behind goes dark, then the frame in mirrored pieces, so that they always meet
    if (v.peek) {   // out of the way, for a look at the level
        const std::string text = v.pad ? "Release Y: back to Settings" : "Release Tab: back to Settings";
        const float px = 26.f * u, w = wide(px, text) + 60.f * u, y = H - 74.f * u;
        RoundRect((W - w) * 0.5f, y, w, 50.f * u, 25.f * u, 0xc00b1022);
        middle(px, W * 0.5f, y + 25.f * u, text, kCream);
        UseTex(atlas_);
        return;
    }
    const fr::Box& panel = fr::PanelOf(v.screen);
    Rect(0, 0, W, H, v.screen == fr::kPause ? 0x58060a1c : 0xb4060a1c);   // paused: the level stays in sight
    {
        const auto p = place(panel);
        const float e = std::round(fr::kBorder * u);
        Shadow(p.x, p.y + 10.f * u, p.w, p.h, 10.f * u, 40.f * u, 170);
        RoundRect(p.x + e * 0.8f, p.y + e * 0.8f, p.w - e * 1.6f, p.h - e * 1.6f, 4.f * u, 0xfff8f0e2, 0xffe8d8d4);
        if (skin_tex_) {
            using namespace skin;
            // The wide striped frame round the game's own atlas, at half its size: a corner and half of a side of it, mirrored for the rest,
            // so that nothing is stretched and every piece meets the next one.
            const float A = kAtlasSize, L = 13.f / A, T = 17.f / A, E = 2.f * fr::kBorder / A;
            const float x0 = p.x, y0 = p.y, x1 = p.x + p.w, y1 = p.y + p.h, mx = std::round((x0 + x1) * 0.5f), my = std::round((y0 + y1) * 0.5f);
            const float ue = L + E, um = ue + (panel.w - 2 * fr::kBorder) / A, ve = T + E, vm = ve + (panel.h - 2 * fr::kBorder) / A;
            for (int i = 0; i < 4; ++i) {
                const bool r = i & 1, d = i & 2;
                const auto blit = [&](float dx0, float dy0, float dx1, float dy1, float u0, float v0, float u1, float v1) {   // given for the upper left quarter
                    if (r) { const float t = x0 + x1 - dx0; dx0 = x0 + x1 - dx1; dx1 = t; std::swap(u0, u1); }
                    if (d) { const float t = y0 + y1 - dy0; dy0 = y0 + y1 - dy1; dy1 = t; std::swap(v0, v1); }
                    SkinBlit(dx0, dy0, dx1, dy1, u0, v0, u1, v1, 0xffffffff);
                };
                blit(x0, y0, x0 + e, y0 + e, L, T, ue, ve);
                blit(x0 + e, y0, mx, y0 + e, ue, T, um, ve);
                blit(x0, y0 + e, x0 + e, my, L, ve, ue, vm);
            }
            SkinSpriteH(kHolly, x0 + e - 24.f * u, y0 + e - 26.f * u, 64.f * u);
            const float hw = SkinSpriteH(kHolly, -4000.f, 0, 64.f * u);
            SkinSpriteH(kHolly, x1 - e + 24.f * u - hw, y0 + e - 26.f * u, 64.f * u, 0xffffffff, true);
        }
        UseTex(atlas_);
    }
    const auto title = place({ panel.x + fr::kBorder, panel.y + fr::kBorder + 6.f, panel.w - 2 * fr::kBorder, 56.f });
    middle(42.f * u, title.x + title.w * 0.5f, title.y + title.h * 0.5f, v.title, kInk);
    if (v.screen == fr::kTogether) { UseTex(atlas_); DrawTogether(device, v.team, v.focus, v.part, cfg, u, fit.x, fit.y); return; }
    if (v.screen != fr::kGo && v.screen != fr::kPause) {
        const auto h = place(fr::kHints);
        const std::string look = !v.inLevel ? "" : v.pad ? "     Y: see the level" : "     Tab: see the level";
        const std::string hint = v.screen == fr::kSettings ? (v.pad ? "LB / RB: section     A: change     B: back" : "Q / E: section     Arrows: change     Esc: back") + look
                                       : v.pad ? v.screen == fr::kLevels ? "LB / RB: chapter     A: choose     B: back" : "A: choose     B: back"
                                       : v.screen == fr::kLevels ? "Q / E: chapter     Enter: choose     Esc: back" : "Enter: choose     Esc: back";
        left(shrink(22.f * u, h.w, hint), h.x, h.y + h.h * 0.5f, hint, kSoft);
        if (v.screen == fr::kSettings) board(fr::kFootBoard, true);
        else if (!v.mate.empty()) {   // the friend is there
            const auto s = place(fr::kFootBoard);
            const std::string text = "Playing with " + v.mate;
            const float px = shrink(22.f * u, s.w - 34.f * u, text), x = s.x + s.w - wide(px, text) - (v.pad ? 0.f : 14.f * u), cy = s.y + s.h * 0.5f;
            UseTex(atlas_);
            Circle(x - 18.f * u, cy, 9.5f * u, 0x667f8f22);
            Circle(x - 18.f * u, cy, 7.5f * u, 0xff7f8f22);
            left(px, x, cy, text, kOliveDeep);
            UseTex(atlas_);
        }
        if (!v.pad) button(fr::kFootBackBox, "Back", v.focus == fr::kFootBack, false, false, 25.f);
    }

    if (v.screen == fr::kSets) {
        const fr::SetPlaces places = fr::PlaceSets(v);
        for (int g = 0; g < fr::kGroupMost; ++g) {
            if (places.head[g].w <= 0.f) continue;
            const auto b = place(places.head[g]);
            left(25.f * u, b.x + 6.f * u, b.y + b.h * 0.45f, v.group[g], kRed);
            UseTex(atlas_);
            Rect(b.x, b.y + b.h - 4.f * u, b.w, std::max(1.f, 2.f * u), 0x80b8a48f);
        }
        for (int i = 0; i < v.sets; ++i) {
            const auto& k = v.set[i];
            const auto b = place(places.box[i]);
            const bool on = v.focus == fr::kSet0 + i, big = b.h > 140.f * u;
            banner(b, k.scene, k.seed, k.day, on, k.wait.empty(), 14.f * u);
            const float x = b.x + 27.f * u, room = b.w * (places.box[i].w > 1000.f ? 0.6f : 0.84f), by = b.y + b.h - (big ? 28.f : 18.f) * u, bw = (big ? 260.f : 190.f) * u, bh = 9.f * u;
            words((big ? 40.f : 31.f) * u, x, b.y + (big ? 48.f : 31.f) * u, k.name, on ? kGold : kCream);
            const std::string& line = k.wait.empty() ? k.line : k.wait;
            words(shrink(21.f * u, room, line), x, b.y + (big ? 94.f : 65.f) * u, line, 0xfffff4da);
            UseTex(atlas_);
            if (k.total <= 0) continue;   // (nothing of it is here yet)
            RoundRect(x - 1.5f * u, by - bh * 0.5f - 1.5f * u, bw + 3.f * u, bh + 3.f * u, bh * 0.5f + 1.5f * u, 0xb00b1022);
            if (k.done > 0) RoundRect(x, by - bh * 0.5f, std::max(bh, bw * float(std::min(k.done, k.total)) / float(k.total)), bh, bh * 0.5f, 0xffffe08a, 0xffe8a835);
            words(18.f * u, x + bw + 14.f * u, by, k.wait.empty() ? std::to_string(k.done) + " of " + std::to_string(k.total) : std::to_string(k.done) + "%", 0xfffff4da);
            UseTex(atlas_);
        }
        return;
    }

    if (v.screen == fr::kLevels) {
        for (int i = 0; i < v.chapters; ++i) {
            const auto& k = v.chapter[i];
            const auto b = place(fr::ChapterBox(v.chapters, i));
            const bool on = v.focus == fr::kChapter0 + i, is = i == v.chosen, all = k.total > 0 && k.done >= k.total;
            const float cy = b.y + b.h * 0.5f, right = b.x + b.w - 20.f * u, px = 22.f * u;
            const std::string count = std::to_string(k.done) + "/" + std::to_string(k.total);
            const float cw = all ? 26.f * u : wide(px, count);
            edge(b, on, 14.f * u);
            RoundRect(b.x, b.y, b.w, b.h, 14.f * u, is ? kOlive : kPaper, is ? kOliveDeep : kPaperLow);
            if (all) {
                if (is) Circle(right - 13.f * u, cy, 17.f * u, kPaper);
                SkinSpriteH(skin::kCheck, right - 26.f * u, cy - 13.f * u, 26.f * u);
            } else left(px, right - cw, cy, count, is ? 0xffe9efb4 : kSoft);
            left(shrink(27.f * u, right - cw - 14.f * u - b.x - 22.f * u, k.name), b.x + 22.f * u, cy, k.name, is ? kCream : on ? 0xff8e2a20 : kInk);
            UseTex(atlas_);
        }
        if (v.order >= 0) {
            const auto b = place(fr::kOrderHead);
            left(25.f * u, b.x + 6.f * u, b.y + b.h * 0.5f, "How to Play Them", kRed);
            options(fr::kOrderBox, { "One by One", "All in a Row" }, nullptr, v.order, v.focus == fr::kOrder);
        }
        for (int i = 0; i < v.levels; ++i) {
            const auto& k = v.level[i];
            const auto b = place(fr::LevelBox(i));
            const bool on = v.focus == fr::kLevel0 + i;
            banner(b, k.scene, k.seed, k.day, on, k.here, 14.f * u);
            const float cy = b.y + b.h * 0.5f, medals = k.here ? 246.f * u : 20.f * u, x = b.x + 98.f * u;
            number(b.x + 50.f * u, cy, 28.f * u, k.number, on);
            words(shrink(35.f * u, b.w - 98.f * u - medals, k.name), x, b.y + 41.f * u, k.name, on ? kGold : kCream);
            words(shrink(21.f * u, b.w - 98.f * u - medals, k.line), x, b.y + 81.f * u, k.line, 0xffffe3a0);
            UseTex(atlas_);
            if (k.here) for (int m = 0; m < 4; ++m) medal(b.x + b.w - (49.f + 55.f * float(3 - m)) * u, cy, 23.f * u, m, (k.medals >> m & 1) != 0, true);
        }
        {
            const auto b = place(fr::kLegend);
            const std::string text[4] = { "Finished", "All presents", "All creatures", v.limit };
            for (int m = 0; m < 4; ++m) {
                const float cy = b.y + (25.f + 50.f * float(m)) * u;
                medal(b.x + 25.f * u, cy, 19.f * u, m, true, false);
                left(20.f * u, b.x + 60.f * u, cy, text[m], kSoft);
                UseTex(atlas_);
            }
        }
        const auto b = wordBox(fr::kStory);
        const float x = b.x + 24.f * u, room = b.w - 48.f * u;
        left(27.f * u, x, b.y + 29.f * u, v.boxTitle, kRed);
        float px = 22.f * u;
        auto text = lines(px, room, v.box);
        while (text.size() > 2 && px > 14.f * u) { px *= 0.95f; text = lines(px, room, v.box); }
        for (size_t i = 0; i < text.size(); ++i) left(px, x, b.y + (text.size() == 1 ? 74.f : 62.f + 29.f * float(i)) * u, text[i], kInk);
        UseTex(atlas_);
        return;
    }

    if (v.screen == fr::kSettings) {
        using R = fr::View::Row;
        for (int i = 0; i < int(v.cats.size()); ++i) {
            const auto b = place(fr::CatBox(i));
            const bool on = v.focus == fr::kCat0 + i, is = i == v.cat;
            edge(b, on, 14.f * u);
            RoundRect(b.x, b.y, b.w, b.h, 14.f * u, is ? kOlive : kPaper, is ? kOliveDeep : kPaperLow);
            left(shrink(28.f * u, b.w - 44.f * u, v.cats[size_t(i)]), b.x + 22.f * u, b.y + b.h * 0.5f, v.cats[size_t(i)], is ? kCream : on ? 0xff8e2a20 : kInk);
            UseTex(atlas_);
        }
        const auto arrow = [&](float cx, float cy, bool right, bool hot) {
            const float s = 9.f * u, d = right ? 1.f : -1.f;
            Tri(cx - s * 0.7f * d, cy - s, cx + s * 0.8f * d, cy, cx - s * 0.7f * d, cy + s, hot ? 0xffd8414f : kRed);
        };
        for (int i = v.top; i < int(v.rows.size()); ++i) {
            const auto& k = v.rows[size_t(i)];
            const fr::Box page = fr::RowBox(v, i);
            if (page.w <= 0.f) break;
            const auto b = place(page);
            const float cy = b.y + b.h * 0.5f;
            if (k.kind == R::Head) {
                const float base = b.y + b.h - 6.f * u;
                left(25.f * u, b.x + 6.f * u, b.y + b.h * 0.5f, k.label, kRed);
                if (!k.value.empty()) left(22.f * u, b.x + b.w - 12.f * u - wide(22.f * u, k.value), b.y + b.h * 0.5f, k.value, kOliveDeep);
                Rect(b.x, base, b.w, std::max(1.f, 2.f * u), 0x80b8a48f);
                continue;
            }
            const bool on = v.focus == fr::kRow0 + i;
            if (k.kind == R::Cards) {   // the same place, both ways
                static const char* const note[2] = { "the game as released", "villages, mist, a finer Santa" };
                const int ring = !on ? -1 : v.part >= 0 ? v.part : std::max(0, k.now);
                for (int n = 0; n < 2; ++n) {
                    const auto q = place(fr::CardBox(v, i, n));
                    const float r = 14.f * u, foot = std::round(fr::kCardFoot * u), floor = q.y + q.h - foot;
                    const bool is = n == k.now;
                    float aspect = 1.f;
                    edge(q, ring == n, r);
                    if (IDirect3DTexture9* t = rendering::logos::Get(device, n ? rendering::logos::kGraphicsRewrapped : rendering::logos::kGraphicsOriginal, aspect)) {
                        const D3DCOLOR lit = is || ring == n ? 0xffffffff : 0xffd2d2d2;
                        UseTex(t);
                        QuadRaw(q.x, q.y, q.x + q.w, floor, 0, 0, 1, 1, lit, lit);
                        UseTex(atlas_);
                    } else RoundRect(q.x, q.y, q.w, q.h - foot * 0.5f, r, 0xff17284e, 0xff35507e);
                    RoundRect(q.x, floor, q.w, foot, r, is ? kOlive : kPaper, is ? kOliveDeep : kPaperLow);
                    Rect(q.x, floor, q.w, r + 1.f, is ? 0xff7c8b22 : kPaper);
                    Rect(q.x, floor, q.w, std::max(1.f, 2.f * u), is ? kOliveDeep : kRim);
                    middle(29.f * u, q.x + q.w * 0.5f, floor + foot * 0.36f, k.names[size_t(n)], is ? kCream : kInk);
                    middle(19.f * u, q.x + q.w * 0.5f, floor + foot * 0.76f, note[n], is ? 0xffeef0c4 : kSoft);
                    UseTex(atlas_);
                }
                continue;
            }
            if (on) {
                RoundRect(b.x - 3.f * u, b.y - 1.f * u, b.w + 6.f * u, b.h + 2.f * u, 14.f * u, 0xffc9303f, 0xff8e1623);
                RoundRect(b.x, b.y + 2.f * u, b.w, b.h - 4.f * u, 11.f * u, 0xfffff7df);
            }
            const fr::Box at = fr::ValueBox(v, i);
            const auto p = place(at);
            // The words that say how it is may be longer than a value's place (what a button does): then they take what they need.
            const float info = k.kind == R::Info ? std::min(wide(24.f * u, k.value), b.w * 0.6f) : p.w;
            left(shrink(27.f * u, b.w - info - 44.f * u, k.label), b.x + 16.f * u, cy, k.label, on ? 0xff8e2a20 : kInk);
            if (k.kind == R::Info) left(shrink(24.f * u, info, k.value), b.x + b.w - 14.f * u - std::min(info, wide(24.f * u, k.value)), cy, k.value, kOliveDeep);
            else if (k.kind == R::Switch) {
                const bool yes = k.now == 1;
                const float h = 38.f * u, y = std::round(cy - h * 0.5f), r = h * 0.5f, kx = yes ? p.x + p.w - r : p.x + r;
                RoundRect(p.x - 2.f * u, y - 2.f * u, p.w + 4.f * u, h + 4.f * u, r + 2.f * u, kRim);
                RoundRect(p.x, y, p.w, h, r, yes ? kOlive : 0xffd9cbb8, yes ? kOliveDeep : 0xffc4b39d);
                Circle(kx, y + r, r - 3.f * u, 0xff9a8670);
                Circle(kx, y + r, r - 5.f * u, kPaper);
            } else if (k.kind == R::Pills) {
                const int n = int(k.names.size());
                RoundRect(p.x - 2.f * u, p.y - 2.f * u, p.w + 4.f * u, p.h + 4.f * u, 14.f * u, 0xffb8a48f);
                RoundRect(p.x, p.y, p.w, p.h, 12.f * u, kPaper, kPaperLow);
                for (int o = 0; o < n; ++o) {
                    const auto q = place(fr::Part(at, n, o));
                    const bool is = o == k.now;
                    if (is) RoundRect(q.x + u, q.y, q.w - 2.f * u, q.h, 9.f * u, kOlive, kOliveDeep);
                    else if (on && v.part == o) RoundRect(q.x + u, q.y, q.w - 2.f * u, q.h, 9.f * u, 0x40c8b48c);
                    middle(shrink(22.f * u, q.w - 12.f * u, k.names[size_t(o)]), q.x + q.w * 0.5f, q.y + q.h * 0.5f, k.names[size_t(o)], is ? kCream : 0xff6a5a50);
                    UseTex(atlas_);
                }
            } else if (k.kind == R::Swatches) {
                const float word = shrink(22.f * u, 96.f * u, k.value);
                left(word, p.x - 14.f * u - wide(word, k.value), cy, k.value, kOliveDeep);
                for (int o = 0; o < int(k.colours.size()); ++o) {
                    const auto q = place(fr::Part(at, int(k.colours.size()), o));
                    const float x = q.x + q.w * 0.5f, r = 14.f * u;
                    const bool is = o == k.now, hot = on && v.part == o;
                    if (is) { Circle(x, cy, r + 5.5f * u, 0xffc9303f); Circle(x, cy, r + 3.f * u, kPaper); }
                    else Circle(x, cy, r + (hot ? 3.5f : 2.f) * u, hot ? 0xffe0a53c : kRim);
                    if (k.colours[size_t(o)]) { Circle(x, cy, r, 0xff000000 | k.colours[size_t(o)]); Circle(x - r * 0.28f, cy - r * 0.32f, r * 0.42f, 0x38ffffff); }
                    else { static constexpr D3DCOLOR bow[] = { 0xffc33a32, 0xffe09a2c, 0xffd8cc3c, 0xff3f9a46, 0xff3460b4, 0xff7a3a9c }; for (int n = 0; n < 6; ++n) Circle(x, cy, r * float(6 - n) / 6.f, bow[n]); }
                }
            } else if (k.kind == R::Step) {
                RoundRect(p.x - 2.f * u, p.y - 2.f * u, p.w + 4.f * u, p.h + 4.f * u, 14.f * u, 0xffb8a48f);
                RoundRect(p.x, p.y, p.w, p.h, 12.f * u, kPaper, kPaperLow);
                arrow(p.x + 24.f * u, cy, false, on && v.part == 0);
                arrow(p.x + p.w - 24.f * u, cy, true, on && v.part == 1);
                middle(shrink(23.f * u, p.w - 96.f * u, k.value), p.x + p.w * 0.5f, cy, k.value, kOliveDeep);
            } else if (k.kind == R::Rail) {
                const auto t = place(fr::RailBox(v, i));
                const float h = 10.f * u, x = t.x + t.w * k.at;
                RoundRect(t.x - 2.f * u, cy - h * 0.5f - 2.f * u, t.w + 4.f * u, h + 4.f * u, h * 0.5f + 2.f * u, kRim);
                RoundRect(t.x, cy - h * 0.5f, t.w, h, h * 0.5f, 0xffe5d9c4);
                if (k.at > 0.01f) RoundRect(t.x, cy - h * 0.5f, std::max(h, t.w * k.at), h, h * 0.5f, kOlive, kOliveDeep);
                if (k.normal >= 0.f) Rect(t.x + t.w * k.normal - u, cy + h * 0.5f + 5.f * u, 2.f * u, 7.f * u, kRim);   // how it was made
                Circle(x, cy, 15.f * u, on ? 0xffc9303f : kRim);
                Circle(x, cy, 12.f * u, kPaper);
                const float px = shrink(23.f * u, 74.f * u, k.value);
                left(px, p.x + p.w - 6.f * u - wide(px, k.value), cy, k.value, kOliveDeep);
            } else {   // a button
                RoundRect(p.x - 2.f * u, p.y - 2.f * u, p.w + 4.f * u, p.h + 4.f * u, 14.f * u, on ? 0xffe0a53c : 0xffb8a48f);
                RoundRect(p.x, p.y, p.w, p.h, 12.f * u, kOlive, kOliveDeep);
                middle(shrink(23.f * u, p.w - 20.f * u, k.value), p.x + p.w * 0.5f, cy, k.value, kCream);
            }
            UseTex(atlas_);
        }
        if (const int room = fr::LastTop(v); room > 0) {
            const auto b = place(fr::kScrollBar);
            const float thumb = std::max(40.f * u, b.h * (1.f - float(room) / float(v.rows.size()))), y = b.y + (b.h - thumb) * float(std::min(v.top, room)) / float(room);
            RoundRect(b.x, b.y, b.w, b.h, b.w * 0.5f, 0x60b8a48f);
            RoundRect(b.x, y, b.w, thumb, b.w * 0.5f, kRed);
        }
        if (v.beside) {   // the weapon (shooter/viewmodel.cpp draws it over this frame) or the crosshair
            const auto b = place(fr::kShow);
            const float r = 16.f * u;
            edge(b, false, r);
            RoundRect(b.x, b.y, b.w, b.h, r, 0xff1f3157, 0xff395680);
            if (v.beside == fr::kCrossBeside) {
                if (IDirect3DTexture9* t = rendering::banners::Get(device, rendering::banners::kWoods, -6, false, int(b.w), int(b.h), r)) {
                    UseTex(t);
                    QuadRaw(b.x, b.y, b.x + b.w, b.y + b.h, 0, 0, 1, 1, 0xffffffff, 0xffffffff);
                    UseTex(atlas_);
                }
                DrawCross(cfg, std::round(b.x + b.w * 0.5f), std::round(b.y + b.h * 0.5f), (0.5f + 0.5f * std::sin(float(Now()) * 2.4f)) * 16.f * H / 1080.f, H);
            } else {
                middle(24.f * u, b.x + b.w * 0.5f, b.y + b.h + 28.f * u, v.besideName, kInk);
                middle(19.f * u, b.x + b.w * 0.5f, b.y + b.h + 56.f * u, "1 to 8: another weapon", kSoft);
                UseTex(atlas_);
            }
        }
        if (v.heroBeside) {   // Santa as these settings make him
            const auto b = place(fr::kSetHero);
            const float r = 16.f * u, floor = b.y + b.h - 34.f * u, side = 470.f * u, cx = b.x + b.w * 0.5f;
            edge(b, false, r);
            if (IDirect3DTexture9* t = rendering::banners::Get(device, rendering::banners::kVillage, -3, false, int(b.w), int(b.h), r)) {
                UseTex(t);
                QuadRaw(b.x, b.y, b.x + b.w, b.y + b.h, 0, 0, 1, 1, 0xffffffff, 0xffffffff);
                UseTex(atlas_);
            } else RoundRect(b.x, b.y, b.w, b.h, r, 0xff17284e, 0xff35507e);
            RoundRect(cx - side * 0.2f, floor - 18.f * u, side * 0.4f, 16.f * u, 8.f * u, 0x50202028);
            if (IDirect3DTexture9* s = rendering::portraits::Get(device, v.who, true, cfg)) {
                const float cut = 0.5f * b.w / side;   // the picture is wider than the frame
                UseTex(s);
                QuadRaw(b.x, floor - side + 71.f * u, b.x + b.w, floor + 71.f * u - 40.f * u, 0.5f - cut, 0, 0.5f + cut, 1.f - 40.f * u / side, 0xffffffff, 0xffffffff);
                UseTex(atlas_);
            }
        }
        const auto b = wordBox(fr::StoryBox(v));
        const float x = b.x + 24.f * u, room = b.w - 48.f * u;
        const bool low = fr::HasCards(v);
        left(27.f * u, x, b.y + (low ? 25.f : 29.f) * u, v.boxTitle, kRed);
        if (!v.boxTag.empty()) left(20.f * u, x + wide(27.f * u, v.boxTitle) + 18.f * u, b.y + 30.f * u, v.boxTag, kOliveDeep);
        float px = 22.f * u;
        auto text = lines(px, room, v.box);
        while (text.size() > (low ? 1u : 2u) && px > 14.f * u) { px *= 0.95f; text = lines(px, room, v.box); }
        for (size_t i = 0; i < text.size(); ++i) left(px, x, b.y + (low ? 60.f : text.size() == 1 ? 74.f : 62.f + 29.f * float(i)) * u, text[i], kInk);
        UseTex(atlas_);
        return;
    }

    if (v.screen == fr::kPause) {
        for (int i = 0; i < fr::kPauseButtons; ++i) {
            const auto b = place(fr::PauseBox(i));
            const bool on = v.focus == fr::kPause0 + i, off = v.off[i];
            edge(b, on, 14.f * u);
            RoundRect(b.x, b.y, b.w, b.h, 14.f * u, off ? 0xffe2d8ca : on ? kOlive : kPaper, off ? 0xffd2c6b6 : on ? kOliveDeep : kPaperLow);
            left(shrink(28.f * u, b.w - 44.f * u, v.button[i]), b.x + 24.f * u, b.y + b.h * 0.5f, v.button[i], off ? 0xffa99c8e : on ? kCream : kInk);
            UseTex(atlas_);
        }
        {
            const auto b = place(fr::kPauseCard);
            banner(b, v.card.scene, v.card.seed, v.card.day, false, true, 14.f * u);
            number(b.x + 50.f * u, b.y + b.h * 0.5f, 28.f * u, v.card.number, false);
            const float x = b.x + 97.f * u, room = b.w - 120.f * u;
            words(shrink(33.f * u, room, v.card.name), x, b.y + 43.f * u, v.card.name, kCream);
            words(shrink(21.f * u, room, v.cardLine), x, b.y + 82.f * u, v.cardLine, 0xffffe3a0);
            UseTex(atlas_);
        }
        for (int i = 0; i < 4; ++i) {
            const auto& k = v.fact[i];
            const auto b = place(fr::PauseRow(i));
            const float cy = b.y + b.h * 0.5f;
            medal(b.x + 28.f * u, cy, 20.f * u, i, k.won, false);
            left(25.f * u, b.x + 66.f * u, cy, k.label, kInk);
            float x = b.x + b.w - 8.f * u - wide(25.f * u, k.value);
            left(25.f * u, x, cy, k.value, i == 0 && k.won ? 0xffa8741a : kOliveDeep);
            if (i == 1) {   // how many of each colour, as the game counts them
                int kinds = 0;
                for (const auto& of : v.colour) kinds += of.total > 0;
                if (kinds > 1) for (int n = 2; n >= 0; --n) {
                    if (!v.colour[n].total) continue;
                    const std::string t = std::to_string(v.colour[n].found) + "/" + std::to_string(v.colour[n].total);
                    x -= 16.f * u + wide(20.f * u, t);
                    left(20.f * u, x, cy, t, kSoft);
                    UseTex(atlas_);
                    const float h = 27.f * u, w = SkinSpriteH(skin::kPresentPurple + n, -4000.f, 0, h);
                    x -= w + 5.f * u;
                    SkinSpriteH(skin::kPresentPurple + n, x, cy - h * 0.55f, h);
                }
            }
            if (!k.note.empty()) left(20.f * u, x - 14.f * u - wide(20.f * u, k.note), cy, k.note, kSoft);
            UseTex(atlas_);
            Rect(b.x, b.y + b.h, b.w, std::max(1.f, 1.5f * u), 0x80b8a48f);
        }
        {
            const bool on = v.focus == fr::kHow;
            if (on) edge(place(fr::kHowBox), true, 14.f * u);
            const auto b = wordBox(fr::kHowBox);
            const float x = b.x + 24.f * u, room = b.w - 48.f * u, cy = b.y + 34.f * u, tw = wide(24.f * u, v.howDo), right = b.x + b.w - 26.f * u;
            left(27.f * u, x, cy, v.howTitle, kRed);
            left(24.f * u, right - 24.f * u - tw, cy, v.howDo, kRed);
            UseTex(atlas_);
            Tri(right - 14.f * u, cy - 9.f * u, right, cy, right - 14.f * u, cy + 9.f * u, kRed);
            for (int i = 0; i < 2; ++i) left(shrink(22.5f * u, room, v.how[i]), x, b.y + (71.f + 32.f * float(i)) * u, v.how[i], kInk);
            UseTex(atlas_);
        }
        const auto h = place(fr::kPauseHints);
        left(shrink(22.f * u, h.w, v.hint), h.x, h.y + h.h * 0.5f, v.hint, kSoft);
        board(fr::kPauseBoard, true);
        return;
    }

    // ---- Before You Go
    {   // Santa in the level's country; he moves while something about him is chosen, or Start has the focus
        const auto b = place(fr::kHero);
        const float foot = fr::kFoot * u, r = 16.f * u, floor = b.y + b.h - foot;
        edge(b, false, r);
        if (IDirect3DTexture9* t = rendering::banners::Get(device, v.card.scene, -v.card.seed, v.card.day, int(b.w), int(b.h), r)) {
            UseTex(t);
            QuadRaw(b.x, b.y, b.x + b.w, b.y + b.h, 0, 0, 1, 1, 0xffffffff, 0xffffffff);
            UseTex(atlas_);
        } else RoundRect(b.x, b.y, b.w, b.h, r, 0xff17284e, 0xff35507e);
        const float side = 398.f * u, cx = b.x + b.w * 0.5f;
        const bool weapon = v.beside == fr::kWeaponBeside;   // drawn over this frame afterwards
        if (!weapon && !v.mate.empty()) for (int i = 1; i >= 0; --i) {   // two of them: the friend a step behind
            const float s = (i ? 330.f : 352.f) * u, x = cx + (i ? 96.f : -84.f) * u, y = floor - (i ? 10.f : 0.f) * u, low = s * 0.116f;
            RoundRect(x - s * 0.2f, y - 18.f * u, s * 0.4f, 16.f * u, 8.f * u, 0x50202028);
            IDirect3DTexture9* p = rendering::portraits::Get(device, v.who, true, cfg, i ? v.mateDye : -1);
            if (!p) continue;
            const float end = std::min(x + s * 0.5f, b.x + b.w), begin = std::max(x - s * 0.5f, b.x);   // (his picture is wider than he is)
            UseTex(p);
            QuadRaw(begin, y - s + low, end, y + low, (begin - x + s * 0.5f) / s, 0, (end - x + s * 0.5f) / s, 1, 0xffffffff, 0xffffffff);
            UseTex(atlas_);
        }
        else if (!weapon) RoundRect(cx - side * 0.2f, floor - 18.f * u, side * 0.4f, 16.f * u, 8.f * u, 0x50202028);
        if (IDirect3DTexture9* p = weapon || !v.mate.empty() ? nullptr : rendering::portraits::Get(device, v.who, true, cfg)) {
            UseTex(p);
            QuadRaw(cx - side * 0.5f, floor - side + 46.f * u, cx + side * 0.5f, floor + 46.f * u, 0, 0, 1, 1, 0xffffffff, 0xffffffff);
            UseTex(atlas_);
        }
        RoundRect(b.x, floor, b.w, foot, r, kOlive, kOliveDeep);
        Rect(b.x, floor, b.w, r, kOlive);
        Rect(b.x, floor, b.w, 3.f * u, kOliveDeep);
        middle(30.f * u, cx, floor + foot * 0.53f, v.hero, kCream);
        UseTex(atlas_);
    }
    for (const auto& [box, id, label] : { std::tuple{ fr::kGraphicsBox, int(fr::kGraphics), v.side[0].label }, { fr::kCamBox, int(fr::kCam), v.side[1].label } }) {
        const auto b = place(box);
        left(23.f * u, place(fr::kHero).x + 2.f * u, b.y + b.h * 0.5f, label, v.focus == id ? kRed : kInk);
    }
    options(fr::kGraphicsBox, v.side[0].name, nullptr, v.side[0].now, v.focus == fr::kGraphics);
    options(fr::kCamBox, v.side[1].name, nullptr, v.side[1].now, v.focus == fr::kCam);
    {
        const auto b = place(fr::kCard);
        banner(b, v.card.scene, v.card.seed, v.card.day, false, v.card.here, 14.f * u);
        number(b.x + 39.f * u, b.y + b.h * 0.5f, 24.f * u, v.card.number, false);
        const float x = b.x + 77.f * u, room = b.w - 92.f * u;
        words(shrink(26.f * u, room, v.card.name), x, b.y + 25.f * u, v.card.name, kCream);
        const std::string& line = v.card.here ? v.cardLine : v.card.line;
        words(shrink(18.f * u, room, line), x, b.y + 54.f * u, line, 0xffffe3a0);
        UseTex(atlas_);
    }
    for (int i = 0; i < fr::kChoiceRows; ++i) {
        const auto& k = v.choice[i];
        const auto b = place(fr::ChoiceLabel(i));
        const bool on = v.focus == fr::kChoice0 + i;
        const float cy = b.y + b.h * (k.now < 0 ? 0.36f : 0.5f);
        left(shrink(30.f * u, b.w - 10.f * u, k.label), b.x, cy, k.label, on ? kRed : kInk);
        if (k.now < 0) left(20.f * u, b.x, b.y + b.h * 0.74f, "Own", kOliveDeep);
        UseTex(atlas_);
        options(fr::ChoiceBox(i), k.name, &k.line, k.now, on);
    }
    {
        const auto b = wordBox(fr::kAbout);
        const float x = b.x + 24.f * u, room = b.w - 48.f * u;
        left(27.f * u, x, b.y + 33.f * u, v.boxTitle, kRed);
        // Every option in a paragraph, the one that is on in green; or the level's story, and what is left to win there.
        struct Text { std::string s; D3DCOLOR c; float gap; };
        std::vector<Text> all;
        if (v.about.empty()) { all.push_back({ v.box, kInk, 0.f }); if (!v.more.empty()) all.push_back({ v.more, kOliveDeep, 0.7f }); }
        else for (const auto& l : v.about) all.push_back({ l.text, l.on ? kOliveDeep : kInk, all.empty() ? 0.f : 0.12f });
        float px = 22.5f * u;
        const float most = b.h - 62.f * u;
        for (;; px *= 0.96f) {
            float h = 0;
            for (const auto& t : all) h += (float(lines(px, room, t.s).size()) + t.gap) * px * 1.38f;
            if (h <= most || px < 13.f * u) break;
        }
        float y = b.y + 58.f * u;
        for (const auto& t : all) {
            y += t.gap * px * 1.38f;
            for (const auto& l : lines(px, room, t.s)) { left(px, x, y + px * 0.69f, l, t.c); y += px * 1.38f; }
        }
        UseTex(atlas_);
    }
    button(fr::kBackBox, "Back", v.focus == fr::kBack, false, false, 27.f);
    button(fr::kOriginalBox, v.all, v.focus == fr::kOriginal, false, false, 27.f);
    {
        const auto b = place(fr::kStartBox);
        const bool on = v.focus == fr::kStart, off = v.startOff;
        edge(b, on, 14.f * u);
        RoundRect(b.x, b.y, b.w, b.h, 14.f * u, off ? 0xffb9ad9d : on ? 0xffa1b035 : kOlive, off ? 0xff94887a : kOliveDeep);
        const float px = 36.f * u, tw = wide(px, v.start), cy = b.y + b.h * 0.5f, x = b.x + (b.w - tw - 48.f * u) * 0.5f;
        Tri(x, cy - 15.f * u, x + 26.f * u, cy, x, cy + 15.f * u, kCream);
        left(px, x + 48.f * u, cy, v.start, kCream);
        UseTex(atlas_);
        board(fr::kGoBoard, false);
    }
}

// The mod's own title in the place of the game's, in the main menu.
void OverlayRenderer::DrawOwnTitle(IDirect3DDevice9* device, float H) {
    float aspect = 1.f;
    IDirect3DTexture9* t = rendering::logos::Get(device, core::PluginMain::Instance().UserConfig().fpsShell ? rendering::logos::kBlizzard : rendering::logos::kRewrapped, aspect);
    if (!t) return;
    const float k = H / 1080.f, x = std::round(18.f * k), y = std::round(12.f * k), w = std::round(820.f * k), h = std::round(w / aspect);
    UseTex(t);
    QuadRaw(x, y, x + w, y + h, 0, 0, 1, 1, 0xffffffff, 0xffffffff);
    UseTex(atlas_);
}

// The bells he has, as the game's counters stand on the left, and one small one, pale, for each that is still hidden here.
void OverlayRenderer::DrawBells(float, float H) {
    const auto v = gameplay::bells::Get();
    if (!v.show) return;
    const float hk = game::HudScale(H), step = 46.f * hk, y = 222.f * hk;
    float x = 34.f * hk;
    const auto bell = [&](float cx, float cy, float r, float swing, bool full) {
        const D3DCOLOR line = full ? 0xff4a0e06 : 0xff4b546c, top = full ? 0xffffe28a : 0xffdde4f0, low = full ? 0xffd98a1e : 0xff9aa6bf;
        const float s = std::sin(swing) * r * 0.35f;
        const auto shape = [&](float g, D3DCOLOR a, D3DCOLOR b) {
            Circle(cx, cy - r * 0.35f, r * 0.62f + g, a);
            RoundRect(cx - r * 0.62f - g, cy - r * 0.4f, r * 1.24f + 2 * g, r * 0.95f + g, r * 0.12f, a, b);
            RoundRect(cx - r - g, cy + r * 0.42f - g, 2 * r + 2 * g, r * 0.30f + 2 * g, r * 0.15f + g, b);
        };
        Circle(cx, cy - r * 1.05f, r * 0.24f + 2.f * hk, line);
        Circle(cx + s, cy + r * 0.88f, r * 0.26f + 2.f * hk, line);
        shape(2.4f * hk, line, line);
        Circle(cx, cy - r * 1.05f, r * 0.24f, top);
        Circle(cx + s, cy + r * 0.88f, r * 0.26f, low);
        shape(0.f, top, low);
        if (full) Circle(cx - r * 0.26f, cy - r * 0.45f, r * 0.2f, 0xb0fffbe8);
    };
    const float ring = v.rang < 0.9f ? std::sin(v.rang * 40.f) * (0.9f - v.rang) : 0.f, pop = v.found < 0.4f ? 1.f + 0.6f * (0.4f - v.found) : 1.f;
    for (int i = 0; i < v.bells; ++i, x += step) bell(x + ring * 5.f * hk, y, 17.f * hk * (i + 1 == v.bells ? pop : 1.f), ring * 2.f, true);
    for (int i = 0; i < v.left; ++i, x += step * 0.62f) bell(x - 4.f * hk, y + 3.f * hk, 10.f * hk, 0.f, false);
    UseTex(atlas_);
}
