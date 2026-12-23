// The Definitive edition's own screens (menu/definitive_front.hpp, definitive_flow.hpp), drawn whole: the game's holly frame or Rosso's, clean letters, painted
// banners and the heroes. Included in overlay_renderer.cpp. The places are definitive_front.hpp's, so what is drawn is what the pointer finds.
void OverlayRenderer::DrawBook(IDirect3DDevice9* device, const menu::book::View& v, const core::ModConfig& cfg, float W, float H) {
    namespace bo = menu::book;
    using R = bo::View::Row;
    const bo::Fit fit = bo::FitTo(W, H);
    const float u = fit.scale;
    const D3DCOLOR kInk = 0xff5c4d45, kSoft = 0xff86756a, kOlive = 0xff8d9b2c, kOliveDeep = 0xff5f6c12, kRim = 0xff8f7a66, kRed = 0xffaf2130, kGold = 0xffffd66e,
                   kCream = 0xfffffbe8, kPaper = 0xfffffaf0, kPaperLow = 0xffefe2cc, kLine = 0xffb8a48f;
    const auto place = [&](const bo::Box& b) { const float x = std::round(fit.x + b.x * u), y = std::round(fit.y + b.y * u); return bo::Box{ x, y, std::round(fit.x + (b.x + b.w) * u) - x, std::round(fit.y + (b.y + b.h) * u) - y }; };
    RegisterGameFont();
    clean_.Ready();
    clean_.Begin(device, H);
    const auto wide = [&](float px, const std::string& s) { return clean_.Measure(px, s); };
    const auto ink = [&](float px, float x, float cy, const std::string& s, D3DCOLOR c) {
        UseTex(clean_.Texture());
        clean_.Lay(px, x, cy, s, [&](const CleanText::Glyph& g, float gx, float gy) { QuadRaw(gx, gy, gx + float(g.w), gy + float(g.h), g.u0, g.v0, g.u1, g.v1, c, c); });
        UseTex(atlas_);
    };
    const auto shrink = [&](float px, float room, const std::string& s) { const float w = wide(px, s); return w > room && w > 0.f ? px * room / w : px; };
    const auto left = [&](float px, float x, float cy, const std::string& s, D3DCOLOR c) {
        if ((c >> 8 & 255) > 0xd8) ink(px, x, cy + 1.6f * u, s, 0x70303a00);   // light words on green: a shadow holds them
        ink(px, x, cy, s, c);
    };
    const auto middle = [&](float px, float cx, float cy, const std::string& s, D3DCOLOR c) { left(px, std::round(cx - wide(px, s) * 0.5f), cy, s, c); };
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
    const auto edge = [&](const bo::Box& b, bool on, float r) {   // quiet, or candy red with gold inside it for what has the focus
        if (on) {
            Shadow(b.x, b.y + 6.f * u, b.w, b.h, r, 16.f * u, 120);
            RoundRect(b.x - 5.f * u, b.y - 5.f * u, b.w + 10.f * u, b.h + 10.f * u, r + 5.f * u, 0xffc9303f, 0xff8e1623);
            RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, r + 2.f * u, 0xffffe49a, 0xffe0a53c);
        } else {
            Shadow(b.x, b.y + 3.f * u, b.w, b.h, r, 8.f * u, 60);
            RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, r + 2.f * u, kRim);
        }
    };
    const auto picture = [&](IDirect3DTexture9* t, const bo::Box& b, float u0, float v0, float u1, float v1, D3DCOLOR c = 0xffffffff) {
        UseTex(t);
        QuadRaw(b.x, b.y, b.x + b.w, b.y + b.h, u0, v0, u1, v1, c, c);
        UseTex(atlas_);
    };
    const auto arrow = [&](float cx, float cy, bool right, D3DCOLOR c, float size = 9.f) {
        const float s = size * u, d = right ? 1.f : -1.f;
        SmoothTri(cx - s * 0.7f * d, cy - s, cx + s * 0.8f * d, cy, cx - s * 0.7f * d, cy + s, c);
    };
    // Choices side by side, one of them on.
    const auto pills = [&](const bo::Box& at, const std::vector<std::string>& name, int now, bool on, float size) {
        const int n = int(name.size());
        const auto b = place(at);
        RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, 14.f * u, kRim);
        RoundRect(b.x, b.y, b.w, b.h, 12.f * u, kPaper, kPaperLow);
        float px = size * u;   // one size for all of them
        for (int o = 0; o < n; ++o) px = shrink(px, place(bo::Part(at, n, o)).w - 12.f * u, name[size_t(o)]);
        for (int o = 0; o < n; ++o) {
            const auto q = place(bo::Part(at, n, o));
            const bool is = o == now;
            if (is) RoundRect(q.x + u, q.y, q.w - 2.f * u, q.h, 9.f * u, kOlive, kOliveDeep);
            else if (on && v.part == o) RoundRect(q.x + u, q.y, q.w - 2.f * u, q.h, 9.f * u, 0x40c8b48c);
            middle(px, q.x + q.w * 0.5f, q.y + q.h * 0.5f, name[size_t(o)], is ? kCream : 0xff6a5a50);
        }
    };

    if (v.peek) {   // out of the way, for a look at the level
        const std::string text = v.pad ? "Release Y: back to the menu" : "Release Tab: back to the menu";
        const float px = 26.f * u, w = wide(px, text) + 60.f * u, y = H - 74.f * u;
        RoundRect((W - w) * 0.5f, y, w, 50.f * u, 25.f * u, 0xc00b1022);
        middle(px, W * 0.5f, y + 25.f * u, text, kCream);
        return;
    }
    // ---- the page: what is behind goes dark, then the frame in mirrored pieces, so that they always meet
    Rect(0, 0, W, H, 0x9c060a1c);
    const bo::Box panel = v.screen == bo::kTravel ? bo::TravelPanel(std::min(int(v.flow.stop.size()), bo::kStopsShown)) : bo::PanelOf(v.screen);
    {
        const auto p = place(panel);
        const float e = std::round(bo::kBorder * u);
        Shadow(p.x, p.y + 10.f * u, p.w, p.h, 10.f * u, 40.f * u, 170);
        RoundRect(p.x + e * 0.8f, p.y + e * 0.8f, p.w - e * 1.6f, p.h - e * 1.6f, 4.f * u, 0xfff8f0e2, 0xffe8d8d4);
        IDirect3DTexture9* own = v.garden && skin_tex_ ? garden::Frame(device, skin_tex_) : nullptr;
        if (skin_tex_) {
            // The wide striped frame round the game's own atlas, at half its size: a corner and half of a side of it, mirrored for the rest.
            const float E = 2.f * bo::kBorder;
            const float x0 = p.x, y0 = p.y, x1 = p.x + p.w, y1 = p.y + p.h, mx = std::round((x0 + x1) * 0.5f), my = std::round((y0 + y1) * 0.5f);
            const float um = E + panel.w - 2 * bo::kBorder, vm = E + panel.h - 2 * bo::kBorder;
            for (int i = 0; i < 4; ++i) {
                const bool r = i & 1, d = i & 2;
                const auto blit = [&](float dx0, float dy0, float dx1, float dy1, float u0, float v0, float u1, float v1) {   // given for the upper left quarter, the atlas in its pixels from there
                    if (r) { const float t = x0 + x1 - dx0; dx0 = x0 + x1 - dx1; dx1 = t; std::swap(u0, u1); }
                    if (d) { const float t = y0 + y1 - dy0; dy0 = y0 + y1 - dy1; dy1 = t; std::swap(v0, v1); }
                    if (own) { UseTex(own); QuadRaw(dx0, dy0, dx1, dy1, u0 / garden::kWide, v0 / garden::kHigh, u1 / garden::kWide, v1 / garden::kHigh, 0xffffffff, 0xffffffff); }
                    else SkinBlit(dx0, dy0, dx1, dy1, (garden::kX + u0) / skin::kAtlasSize, (garden::kY + v0) / skin::kAtlasSize, (garden::kX + u1) / skin::kAtlasSize, (garden::kY + v1) / skin::kAtlasSize, 0xffffffff);
                };
                blit(x0, y0, x0 + e, y0 + e, 0, 0, E, E);
                blit(x0 + e, y0, mx, y0 + e, E, 0, um, E);
                blit(x0, y0 + e, x0 + e, my, 0, E, E, vm);
            }
            IDirect3DTexture9* things = own ? garden::Things(device) : nullptr;
            if (things) {   // over the berries, all round: carrot, egg, flower
                UseTex(things);
                int n = 0, eggs = 0;
                const auto put = [&](float x, float y, bool upright) {
                    const int k = n++ % 3, what = k == 0 ? upright ? garden::kCarrotUp : garden::kCarrotFlat : k == 1 ? (upright ? garden::kEggUp0 : garden::kEgg0) + eggs++ % 4 : n % 2 ? garden::kDaisy : garden::kLilac;
                    const auto t = garden::At(what);
                    const float half = garden::kCell * 0.55f * u, cx = p.x + x * u, cy = p.y + y * u;
                    QuadRaw(cx - half, cy - half, cx + half, cy + half, t.u0, t.v0, t.u1, t.v1, 0xffffffff, 0xffffffff);
                };
                int across = int(std::size(garden::kAlong)), down = int(std::size(garden::kDown));   // as many as half a side has room for
                while (across > 0 && garden::kAlong[across - 1].x > panel.w * 0.5f - 20.f) --across;
                while (down > 0 && garden::kDown[down - 1].y > panel.h * 0.5f - 20.f) --down;
                const auto side = [&](const garden::Spot* spot, int count, bool upright, bool right, bool low) {   // a whole side, clockwise: its first half as it is, then mirrored
                    for (int i = 0; i < 2 * count; ++i) {
                        const garden::Spot at = spot[i < count ? i : 2 * count - 1 - i];
                        const bool back = i >= count, r = upright ? right : back != low, d = upright ? back == right : low;
                        put(r ? panel.w - at.x : at.x, d ? panel.h - at.y : at.y, upright);
                    }
                };
                side(garden::kAlong, across, false, false, false);
                side(garden::kDown, down, true, true, false);
                side(garden::kAlong, across, false, false, true);
                side(garden::kDown, down, true, false, false);
                const auto c = garden::Corner();
                const float cw = 138.f * u, ch = cw * garden::kCornerH / garden::kCornerW, cx = p.x + e - 10.f * u, cy = p.y + e - 12.f * u;
                QuadRaw(cx, cy, cx + cw, cy + ch, c.u0, c.v0, c.u1, c.v1, 0xffffffff, 0xffffffff);
                const float right = p.x + p.w - e + 10.f * u;
                QuadRaw(right - cw, cy, right, cy + ch, c.u1, c.v0, c.u0, c.v1, 0xffffffff, 0xffffffff);
            } else {
                SkinSpriteH(skin::kHolly, x0 + e - 24.f * u, y0 + e - 26.f * u, 64.f * u);
                const float hw = SkinSpriteH(skin::kHolly, -4000.f, 0, 64.f * u);
                SkinSpriteH(skin::kHolly, x1 - e + 24.f * u - hw, y0 + e - 26.f * u, 64.f * u, 0xffffffff, true);
            }
        }
        UseTex(atlas_);
    }
    {
        const auto t = place({ panel.x + bo::kBorder, panel.y + bo::kBorder + 6.f, panel.w - 2.f * bo::kBorder, 56 });
        middle(42.f * u, t.x + t.w * 0.5f, t.y + t.h * 0.5f, v.title, kInk);
    }
    const auto boardLine = [&](const bo::Box& at, bool right) {   // whether scores count
        const auto b = place(at);
        const float px = shrink(21.f * u, b.w - 40.f * u, v.board), x = right ? b.x + b.w - wide(px, v.board) : b.x + 32.f * u, cy = b.y + b.h * 0.5f;
        const D3DCOLOR dot = v.counts ? 0xff7f8f22 : 0xffe08a2c;
        Circle(x - 20.f * u, cy, 11.f * u, (dot & 0xffffff) | 0x66000000);
        Circle(x - 20.f * u, cy, 9.f * u, kPaper);
        Circle(x - 20.f * u, cy, 7.5f * u, dot);
        left(px, x, cy, v.board, v.counts ? kOliveDeep : 0xffa5561a);
    };
    // Who is played, in his own country, his name below him; the versions below that, each line in its box (with a name before the words when there are two).
    const auto heroSquare = [&](const bo::Box& square, bool two, const auto& lineBox, const auto& wordsBox) {
        const auto b = place(square);
        const bool on = v.focus == bo::kHero;
        const float r = 16.f * u, foot = bo::kFoot * u, floor = b.y + b.h - foot, cx = b.x + b.w * 0.5f;
        const bool rosso = !two && !v.version.empty() && v.version[0].who >= 3;
        edge(b, on, r);
        namespace bn = rendering::banners;
        if (IDirect3DTexture9* t = bn::Get(device, rosso ? bn::kMeadow : bn::kVillage, rosso ? -5 : -3, rosso, int(b.w), int(b.h), r)) picture(t, b, 0, 0, 1, 1);
        else RoundRect(b.x, b.y, b.w, b.h, r, 0xff17284e, 0xff35507e);
        for (int h = 0; h < int(v.version.size()) && h < 2; ++h) {
            // Another one was chosen: he turns round once, with a small hop, and the new one is there.
            static int shown[2] = { -1, -1 }, before[2] = { -1, -1 };
            static ULONGLONG since[2]{};
            const ULONGLONG now = GetTickCount64();
            const int who = v.version[size_t(h)].who;
            if (shown[h] != who) { before[h] = shown[h]; shown[h] = who; since[h] = before[h] < 0 ? 0 : now; }
            const float k = std::min(1.f, float(now - since[h]) / 380.f), turn = std::fabs(std::cos(k * 3.14159f)), hop = std::sin(k * 3.14159f) * 16.f * u;
            const float side = (two ? 306.f : 356.f) * u, half = side * 0.5f * std::max(0.04f, turn), top = floor - side + (two ? 36.f : 42.f) * u - hop, x = two ? cx + (h ? 92.f : -92.f) * u : cx;
            RoundRect(x - side * 0.2f, floor - 18.f * u, side * 0.4f, 16.f * u, 8.f * u, 0x50202028);
            if (IDirect3DTexture9* s = rendering::portraits::Get(device, k < 0.5f && before[h] >= 0 ? before[h] : who, true, cfg)) picture(s, { x - half, top, 2.f * half, side }, 0, 0, 1, 1);
        }
        RoundRect(b.x, floor, b.w, foot, r, kOlive, kOliveDeep);
        Rect(b.x, floor, b.w, r, kOlive);
        Rect(b.x, floor, b.w, 3.f * u, on ? kRed : 0xff4c560e);
        const float cy = floor + foot * 0.53f;
        middle(30.f * u, cx, cy, v.hero, kCream);
        if (v.heroes) {
            arrow(b.x + 34.f * u, cy, false, on && v.part == 0 ? kGold : kCream, 11.f);
            arrow(b.x + b.w - 34.f * u, cy, true, on && v.part == 1 ? kGold : kCream, 11.f);
        }
        for (int l = 0; l < int(v.version.size()) && l < 2; ++l) {
            const auto& n = v.version[size_t(l)];
            const bo::Box at = wordsBox(l);
            const bool von = v.focus == bo::kVersion + l;
            const auto q = place(lineBox(l));
            if (two) left(25.f * u, q.x + 4.f * u, q.y + q.h * 0.5f, n.name, von ? 0xff8e2a20 : kInk);
            edge(place(at), von, 12.f * u);
            pills(at, n.names, n.now, von, 25.f);
        }
    };
#include "overlay/overlay_flow_definitive.inc"
    {
        const auto h = place(bo::kHints);
        const std::string look = !v.inLevel ? "" : v.pad ? "     Hold Y: see the level" : "     Hold Tab: see the level";
        const std::string hint = (v.pad ? "LB / RB: next section     A: change     B: back" : "Q / E: next section     Arrows: change     Esc: back") + look;
        left(shrink(21.f * u, h.w, hint), h.x, h.y + h.h * 0.5f, hint, kSoft);
        boardLine(bo::kBoard, true);
    }

    for (int i = 0; i < int(v.cats.size()); ++i) {
        const auto b = place(bo::CatBox(i));
        const bool on = v.focus == bo::kCat0 + i, is = i == v.cat;
        edge(b, on, 14.f * u);
        RoundRect(b.x, b.y, b.w, b.h, 14.f * u, is ? kOlive : kPaper, is ? kOliveDeep : kPaperLow);
        left(27.f * u, b.x + 22.f * u, b.y + b.h * 0.5f, v.cats[size_t(i)], is ? kCream : on ? 0xff8e2a20 : kInk);
    }
    if (!v.pad) {
        const auto b = place(bo::kBackBox);
        const bool on = v.focus == bo::kBack;
        edge(b, on, 14.f * u);
        RoundRect(b.x, b.y, b.w, b.h, 14.f * u, kPaper, kPaperLow);
        arrow(b.x + 28.f * u, b.y + b.h * 0.5f, false, on ? kRed : 0xffb7a58e, 8.f);
        left(27.f * u, b.x + 46.f * u, b.y + b.h * 0.5f, "Back", on ? 0xff8e2a20 : kInk);
    }

    if (v.page == bo::kHeroPage) heroSquare(bo::HeroBox(v.Both()), v.Both(), [&](int l) { return bo::VersionBox(v.Both(), l); }, [&](int l) { return bo::VersionPills(v.Both(), l); });
    if (v.page == bo::kCardPage) for (int i = 0; i < int(v.cards.size()); ++i) {
        const auto b = place(bo::CardBox(i, int(v.cards.size())));
        const int look = v.cardLook[size_t(i)];
        const bool on = v.focus == bo::kCards && (v.part >= 0 ? v.part == i : v.card == i), is = v.card == i;
        const float r = 16.f * u, foot = bo::kFoot * u, floor = b.y + b.h - foot, cy = floor + foot * 0.52f;
        edge(b, on, r);
        RoundRect(b.x, b.y, b.w, b.h, r, is ? kOlive : kPaper, is ? kOliveDeep : kPaperLow);
        float aspect = 1.f;
        namespace bn = rendering::banners;
        if (IDirect3DTexture9* t = rendering::logos::Get(device, rendering::logos::kLook0 + look, aspect)) {   // a wider card shows less of its height
            const float show = std::min(1.f, aspect * (b.h - foot) / b.w), top = (1.f - show) * 0.7f;
            const D3DCOLOR tint = is || on ? 0xffffffff : 0xffd8d8d8;
            const float high = b.h - foot;
            const auto strip = [&](float y0, float y1, float in) { picture(t, { b.x + in, b.y + y0, b.w - 2.f * in, y1 - y0 }, in / b.w, top + show * y0 / high, 1.f - in / b.w, top + show * y1 / high, tint); };
            const int steps = std::max(1, int(r));   // its round corners, a line at a time
            for (int k = 0; k < steps; ++k) { const float d = r - (float(k) + 0.5f) * r / float(steps); strip(r * float(k) / float(steps), r * float(k + 1) / float(steps), r - std::sqrt(std::max(0.f, r * r - d * d))); }
            strip(r, high, 0.f);
        } else if ((t = bn::Get(device, bn::kPines, -9, false, int(b.w), int(b.h - foot), r)) != nullptr) picture(t, { b.x, b.y, b.w, b.h - foot }, 0, 0, 1, 1, look == 2 ? 0xffffffff : look ? 0xffa8a8b8 : 0xff808088);
        Rect(b.x, floor, b.w, 2.f * u, is ? 0xff4c560e : kRim);
        middle(29.f * u, b.x + b.w * 0.5f, cy, v.cards[size_t(i)], is ? kCream : kInk);
    }

    for (int i = v.top; i < int(v.rows.size()); ++i) {
        const auto& k = v.rows[size_t(i)];
        const bo::Box page = bo::RowBox(v, i);
        if (page.w <= 0.f) break;
        const auto b = place(page);
        const float cy = b.y + b.h * 0.5f;
        if (k.kind == R::Head) {
            left(25.f * u, b.x, b.y + b.h * 0.42f, k.label, kRed);
            Rect(b.x, b.y + b.h - 2.f * u, b.w, std::max(1.f, 2.f * u), kLine);
            continue;
        }
        const bool on = v.focus == bo::kRow0 + i;
        if (on) {
            RoundRect(b.x - 3.f * u, b.y - 3.f * u, b.w + 6.f * u, b.h + 6.f * u, 15.f * u, 0xffc9303f, 0xff8e1623);
            RoundRect(b.x, b.y, b.w, b.h, 12.f * u, 0xfffff7df);
        }
        const bo::Box at = bo::ValueBox(v, i);
        const auto p = place(at);
        // The words of a line that only tells may be longer than a value's place: they take what they need.
        const float info = k.kind == R::Info ? std::min(wide(23.f * u, k.value), b.w * 0.6f) : p.w;
        left(shrink(27.f * u, b.w - info - 40.f * u, k.label), b.x + 16.f * u, cy, k.label, on ? 0xff8e2a20 : kInk);
        if (k.kind == R::Info) { const float px = shrink(23.f * u, info, k.value); left(px, b.x + b.w - 14.f * u - wide(px, k.value), cy, k.value, kOliveDeep); }
        else if (k.kind == R::Switch) {
            const bool yes = k.now == 1;
            const float h = 38.f * u, y = std::round(cy - h * 0.5f), r = h * 0.5f, kx = yes ? p.x + p.w - r : p.x + r;
            RoundRect(p.x - 2.f * u, y - 2.f * u, p.w + 4.f * u, h + 4.f * u, r + 2.f * u, kRim);
            RoundRect(p.x, y, p.w, h, r, yes ? kOlive : 0xffd9cbb6, yes ? kOliveDeep : 0xffd0c0a8);
            Circle(kx, y + r, r - 2.f * u, kRim);
            Circle(kx, y + r, r - 4.f * u, kCream);
        } else if (k.kind == R::Pills) pills(at, k.names, k.now, on, 22.f);
        else if (k.kind == R::Dots) for (int o = 0; o < int(k.colours.size()); ++o) {
            const auto q = place(bo::Part(at, int(k.colours.size()), o));
            const float x = q.x + q.w * 0.5f, r = (k.colours.size() > 6 ? 13.f : 16.f) * u, ring = r * 0.5f;
            const bool is = o == k.now, hot = on && v.part == o;
            if (is) { Circle(x, cy, r + ring, kRed); Circle(x, cy, r + ring - 3.5f * u, 0xfffff7df); }
            Circle(x, cy, r + 2.f * u, hot ? 0xffe0a53c : kRim);
            if (k.colours[size_t(o)]) { Circle(x, cy, r, 0xff000000 | k.colours[size_t(o)]); Circle(x - r * 0.26f, cy - r * 0.3f, r * 0.46f, 0x40ffffff); }
            else {   // the rainbow, a slice for each colour
                static constexpr D3DCOLOR bow[] = { 0xffdd3333, 0xffee9900, 0xffdddd33, 0xff33aa44, 0xff3366cc, 0xffaa33aa };
                for (int n = 0; n < 24; ++n) { const float a = float(n) * 0.2618f, c = float(n + 1) * 0.2618f; SmoothTri(x, cy, x + std::sin(a) * r, cy - std::cos(a) * r, x + std::sin(c) * r, cy - std::cos(c) * r, bow[n / 4]); }
            }
        } else if (k.kind == R::Step) {
            RoundRect(p.x - 2.f * u, p.y - 2.f * u, p.w + 4.f * u, p.h + 4.f * u, 14.f * u, kRim);
            RoundRect(p.x, p.y, p.w, p.h, 12.f * u, kPaper, kPaperLow);
            arrow(p.x + 24.f * u, cy, false, on && v.part == 0 ? 0xffd8414f : kRed);
            arrow(p.x + p.w - 24.f * u, cy, true, on && v.part == 1 ? 0xffd8414f : kRed);
            middle(shrink(23.f * u, p.w - 96.f * u, k.value), p.x + p.w * 0.5f, cy, k.value, kOliveDeep);
        } else if (k.kind == R::Rail) {
            const auto t = place(bo::RailBox(v, i));
            const float h = 10.f * u, x = t.x + t.w * k.at;
            RoundRect(t.x - 2.f * u, cy - h * 0.5f - 2.f * u, t.w + 4.f * u, h + 4.f * u, h * 0.5f + 2.f * u, kRim);
            RoundRect(t.x, cy - h * 0.5f, t.w, h, h * 0.5f, 0xffe5d9c4);
            if (k.at > 0.01f) RoundRect(t.x, cy - h * 0.5f, std::max(h, t.w * k.at), h, h * 0.5f, kOlive, kOliveDeep);
            if (k.normal >= 0.f) Rect(t.x + t.w * k.normal - u, cy + h * 0.5f + 5.f * u, 2.f * u, 7.f * u, kRim);   // how it was made
            Circle(x, cy, 15.f * u, on ? 0xffc9303f : kRim);
            Circle(x, cy, 12.f * u, kPaper);
            const float px = shrink(23.f * u, 76.f * u, k.value);
            left(px, p.x + p.w - 6.f * u - wide(px, k.value), cy, k.value, kOliveDeep);
        } else {   // a button
            RoundRect(p.x - 2.f * u, p.y - 2.f * u, p.w + 4.f * u, p.h + 4.f * u, 14.f * u, on ? 0xffe0a53c : 0xff4c560e);
            RoundRect(p.x, p.y, p.w, p.h, 12.f * u, kOlive, kOliveDeep);
            middle(shrink(22.f * u, p.w - 20.f * u, k.value), p.x + p.w * 0.5f, cy, k.value, kCream);
        }
    }
    if (const int room = bo::LastTop(v); room > 0) {
        const auto b = place(bo::ScrollBox(v.page));
        const float thumb = std::max(40.f * u, b.h * (1.f - float(room) / float(v.rows.size()))), y = b.y + (b.h - thumb) * float(std::min(v.top, room)) / float(room);
        RoundRect(b.x, b.y, b.w, b.h, b.w * 0.5f, 0xffd9cbb6);
        RoundRect(b.x, y, b.w, thumb, b.w * 0.5f, kOlive);
    }
    {
        const auto b = place(bo::kStory);
        RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, 15.f * u, kLine);
        RoundRect(b.x, b.y, b.w, b.h, 13.f * u, 0xfffaf4ea, 0xfff5ebe0);
        const float x = b.x + 24.f * u, room = b.w - 48.f * u;
        float px = 22.5f * u;
        auto text = lines(px, room, v.box);
        while (text.size() > 2 && px > 14.f * u) { px *= 0.96f; text = lines(px, room, v.box); }
        const bool two = text.size() > 1;
        const float ty = b.y + (two ? 21.f : 30.f) * u;
        left(26.f * u, x, ty, v.boxTitle, kRed);
        if (!v.boxTag.empty()) left(22.f * u, x + wide(26.f * u, v.boxTitle) + 16.f * u, ty + u, v.boxTag, kOliveDeep);
        for (size_t i = 0; i < text.size(); ++i) left(px, x, b.y + (two ? 48.f + 26.f * float(i) : 65.f) * u, text[i], kInk);
    }
}
