// Play Together (menu/together.hpp), drawn into the frame of either edition's screens (DrawFront, DrawBook). Included in overlay_renderer.cpp. The
// places are together.hpp's, so what is drawn is what the pointer finds.
void OverlayRenderer::DrawTogether(IDirect3DDevice9* device, const menu::together::View& v, int focus, int part, const core::ModConfig& cfg, float u, float ox, float oy) {
    namespace tg = menu::together;
    namespace bn = rendering::banners;
    const D3DCOLOR kInk = 0xff5c4d45, kSoft = 0xff86756a, kOlive = 0xff8d9b2c, kOliveDeep = 0xff5f6c12, kRim = 0xff8f7a66, kRed = 0xffaf2130, kCream = 0xfffffbe8, kPaper = 0xfffffaf0, kPaperLow = 0xffefe2cc,
                   kLine = 0xffb8a48f, kPale = 0xffab9d90;
    const auto place = [&](const tg::Box& b) { const float x = std::round(ox + b.x * u), y = std::round(oy + b.y * u); return tg::Box{ x, y, std::round(ox + (b.x + b.w) * u) - x, std::round(oy + (b.y + b.h) * u) - y }; };
    const auto wide = [&](float px, const std::string& s) { return clean_.Measure(px, s); };
    const auto shrink = [&](float px, float room, const std::string& s) { const float w = wide(px, s); return w > room && w > 0.f ? px * room / w : px; };
    const auto ink = [&](float px, float x, float cy, const std::string& s, D3DCOLOR c) {
        UseTex(clean_.Texture());
        clean_.Lay(px, x, cy, s, [&](const CleanText::Glyph& g, float gx, float gy) { QuadRaw(gx, gy, gx + float(g.w), gy + float(g.h), g.u0, g.v0, g.u1, g.v1, c, c); });
        UseTex(atlas_);
    };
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
    const auto edge = [&](const tg::Box& b, bool on, float r) {   // quiet, or candy red with gold inside it for what has the focus
        if (on) {
            Shadow(b.x, b.y + 6.f * u, b.w, b.h, r, 16.f * u, 120);
            RoundRect(b.x - 5.f * u, b.y - 5.f * u, b.w + 10.f * u, b.h + 10.f * u, r + 5.f * u, 0xffc9303f, 0xff8e1623);
            RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, r + 2.f * u, 0xffffe49a, 0xffe0a53c);
        } else {
            Shadow(b.x, b.y + 3.f * u, b.w, b.h, r, 8.f * u, 60);
            RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, r + 2.f * u, kRim);
        }
    };
    const auto paper = [&](const tg::Box& at) {
        const auto b = place(at);
        RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, 15.f * u, kLine);
        RoundRect(b.x, b.y, b.w, b.h, 13.f * u, 0xfff9f2e6, 0xfff3e8dc);
        return b;
    };
    const auto rowOn = [&](const tg::Box& b) {   // a row that has the focus, as in Settings
        RoundRect(b.x - 3.f * u, b.y - 1.f * u, b.w + 6.f * u, b.h + 2.f * u, 14.f * u, 0xffc9303f, 0xff8e1623);
        RoundRect(b.x, b.y + 2.f * u, b.w, b.h - 4.f * u, 11.f * u, 0xfffff7df);
    };
    const D3DCOLOR kThem = v.rules ? 0xffb4b77c : 0xffcfc8ab, kThemLow = v.rules ? 0xff989b5c : 0xffbdb596;   // on, but not mine to change
    const auto pills = [&](const tg::Box& at, const std::vector<std::string>& name, int now, bool on, bool live) {
        const int n = int(name.size());
        const auto p = place(at);
        RoundRect(p.x - 2.f * u, p.y - 2.f * u, p.w + 4.f * u, p.h + 4.f * u, 14.f * u, live ? kLine : 0xffd6cabb);
        RoundRect(p.x, p.y, p.w, p.h, 12.f * u, kPaper, live ? kPaperLow : 0xfff5ecdf);
        float px = 22.f * u;
        for (int o = 0; o < n; ++o) px = shrink(px, place(tg::Part(at, n, o)).w - 12.f * u, name[size_t(o)]);
        for (int o = 0; o < n; ++o) {
            const auto q = place(tg::Part(at, n, o));
            const bool is = o == now;
            if (is) RoundRect(q.x + u, q.y, q.w - 2.f * u, q.h, 9.f * u, live ? kOlive : kThem, live ? kOliveDeep : kThemLow);
            else if (on && part == o) RoundRect(q.x + u, q.y, q.w - 2.f * u, q.h, 9.f * u, 0x40c8b48c);
            middle(px, q.x + q.w * 0.5f, q.y + q.h * 0.5f, name[size_t(o)], is ? kCream : live ? 0xff6a5a50 : kPale);
        }
    };
    const auto toggle = [&](float right, float cy, bool yes, bool live) {
        const float h = 36.f * u, w = 72.f * u, x = right - w, y = std::round(cy - h * 0.5f), r = h * 0.5f, kx = yes ? x + w - r : x + r;
        RoundRect(x - 2.f * u, y - 2.f * u, w + 4.f * u, h + 4.f * u, r + 2.f * u, live ? kRim : 0xffd6cabb);
        RoundRect(x, y, w, h, r, !live ? yes ? kThem : 0xffe9dfd0 : yes ? kOlive : 0xffd9cbb8, !live ? yes ? kThemLow : 0xffe0d5c5 : yes ? kOliveDeep : 0xffc4b39d);
        Circle(kx, y + r, r - 3.f * u, live ? 0xff9a8670 : 0xffd6cabb);
        Circle(kx, y + r, r - 5.f * u, kPaper);
    };
    const auto button = [&](const tg::Box& at, const std::string& text, bool on, float size) {
        const auto b = place(at);
        edge(b, on, 14.f * u);
        RoundRect(b.x, b.y, b.w, b.h, 14.f * u, kPaper, kPaperLow);
        middle(shrink(size * u, b.w - 30.f * u, text), b.x + b.w * 0.5f, b.y + b.h * 0.5f, text, on ? 0xff8e2a20 : kInk);
    };
    const float now = float(GetTickCount64() % 600000) * 0.001f;

    // ---- the two of them, each in a square of their own
    for (int i = 0; i < 2; ++i) {
        const auto& k = v.seat[i];
        const auto b = place(tg::SeatBox(v, i));
        const float r = 16.f * u, foot = tg::kFoot * u, floor = b.y + b.h - foot, cx = b.x + b.w * 0.5f, side = 372.f * u;
        const bool garden = k.who >= 3;
        edge(b, false, r);
        if (IDirect3DTexture9* t = bn::Get(device, garden ? bn::kMeadow : bn::kVillage, i ? -6 : -3, garden, int(b.w), int(b.h), r)) {
            const D3DCOLOR c = k.here ? 0xffffffff : 0xff6c7488;
            UseTex(t);
            QuadRaw(b.x, b.y, b.x + b.w, b.y + b.h, 0, 0, 1, 1, c, c);
            UseTex(atlas_);
        } else RoundRect(b.x, b.y, b.w, b.h, r, 0xff17284e, 0xff35507e);
        RoundRect(cx - side * 0.2f, floor - 18.f * u, side * 0.4f, 16.f * u, 8.f * u, 0x50202028);
        if (IDirect3DTexture9* p = rendering::portraits::Get(device, k.who, k.here, cfg, i ? std::max(0, k.dye) : -1)) {   // a place that waits shows only a shadow
            const float cut = std::max(0.f, 0.5f - 0.5f * b.w / side), x0 = std::max(b.x, cx - side * 0.5f), x1 = std::min(b.x + b.w, cx + side * 0.5f);
            const float breath = v.link == 1 ? 0.5f + 0.5f * std::sin(now * 3.4f) : 0.f;
            const D3DCOLOR c = k.here ? 0xffffffff : D3DCOLOR_ARGB(int(150.f + 70.f * breath), int(16.f + 40.f * breath), int(26.f + 44.f * breath), int(52.f + 60.f * breath));
            UseTex(p);
            QuadRaw(x0, floor - side + 43.f * u, x1, floor + 43.f * u, cut, 0, 1.f - cut, 1, c, c);
            UseTex(atlas_);
        }
        if (!k.here && !v.link) middle(92.f * u, cx, floor - side * 0.46f, "?", 0xd0ffe49a);
        RoundRect(b.x, floor, b.w, foot, r, k.here ? kOlive : 0xffa99f8e, k.here ? kOliveDeep : 0xff80766a);
        Rect(b.x, floor, b.w, r, k.here ? kOlive : 0xffa99f8e);
        Rect(b.x, floor, b.w, 3.f * u, k.here ? 0xff4c560e : 0xff71675b);
        middle(shrink(29.f * u, b.w - 28.f * u, k.name), cx, floor + 30.f * u, k.name, kCream);
        std::string line = k.line;
        if (!k.here && v.link == 1) line += std::string(size_t(1 + int(now * 2.f) % 3), '.');
        const float lp = shrink(20.f * u, b.w - 28.f * u, k.line);
        left(lp, std::round(cx - wide(lp, k.line) * 0.5f), floor + 61.f * u, line, 0xfff2f3cf);
        if (!k.tag.empty()) {   // the leader's golden sign
            const float px = 22.f * u, w = wide(px, k.tag) + 74.f * u, h = 40.f * u, x = std::round(cx - w * 0.5f), y = b.y + 14.f * u;
            Shadow(x, y + 3.f * u, w, h, h * 0.5f, 8.f * u, 110);
            RoundRect(x - 2.f * u, y - 2.f * u, w + 4.f * u, h + 4.f * u, h * 0.5f + 2.f * u, 0xff8a5a10);
            RoundRect(x, y, w, h, h * 0.5f, 0xffffe49a, 0xffe0a53c);
            SkinSpriteH(skin::kHolly, x + 14.f * u, y + 6.f * u, 28.f * u);
            UseTex(atlas_);
            ink(px, x + 52.f * u, y + h * 0.5f, k.tag, 0xff6b3f08);
        }
    }
    {   // what is between them
        const auto a = place(tg::SeatBox(v, 0)), b = place(tg::SeatBox(v, 1));
        const float cx = std::round((a.x + a.w + b.x) * 0.5f), cy = std::round(a.y + (a.h - tg::kFoot * u) * 0.5f), r = 30.f * u;
        Circle(cx, cy + 3.f * u, r + 5.f * u, 0x50101828);
        Circle(cx, cy, r + 3.f * u, v.link == 2 ? 0xff4c560e : kRim);
        Circle(cx, cy, r, v.link == 2 ? 0xfff4f7d8 : kPaper);
        if (v.link == 2) { SkinSpriteH(skin::kCheck, cx - 17.f * u, cy - 17.f * u, 34.f * u); UseTex(atlas_); }
        else if (v.link == 1) for (int d = 0; d < 3; ++d) Circle(cx + (float(d) - 1.f) * 15.f * u, cy, (4.f + 2.2f * std::max(0.f, std::sin(now * 5.f - float(d) * 0.9f))) * u, kRed);
        else { RoundRect(cx - 14.f * u, cy - 3.f * u, 28.f * u, 6.f * u, 3.f * u, kRed); RoundRect(cx - 3.f * u, cy - 14.f * u, 6.f * u, 28.f * u, 3.f * u, kRed); }
    }
    // ---- your colour, or who you play as; and whether friends can join
    {
        const auto b = place(tg::LookBox(v));
        const bool on = focus == tg::kLook;
        const float cy = b.y + b.h * 0.5f;
        if (on) rowOn(b);
        left(27.f * u, b.x + 14.f * u, cy, v.look, on ? 0xff8e2a20 : kInk);
        const tg::Box at = tg::LookValue(v);
        if (v.colours.empty()) pills(at, v.looks, v.lookNow, on, true);
        else for (int o = 0, n = int(v.colours.size()); o < n; ++o) {
            const auto q = place(tg::Part(at, n, o));
            const float x = q.x + q.w * 0.5f, r = 14.5f * u;
            const bool is = o == v.lookNow, hot = on && part == o;
            if (is) { Circle(x, cy, r + 5.5f * u, 0xffc9303f); Circle(x, cy, r + 3.f * u, kPaper); }
            else Circle(x, cy, r + (hot ? 3.5f : 2.f) * u, hot ? 0xffe0a53c : kRim);
            if (v.colours[size_t(o)]) { Circle(x, cy, r, 0xff000000 | v.colours[size_t(o)]); Circle(x - r * 0.28f, cy - r * 0.32f, r * 0.42f, 0x38ffffff); }
            else { static constexpr D3DCOLOR bow[] = { 0xffc33a32, 0xffe09a2c, 0xffd8cc3c, 0xff3f9a46, 0xff3460b4, 0xff7a3a9c }; for (int k = 0; k < 6; ++k) Circle(x, cy, r * float(6 - k) / 6.f, bow[k]); }
        }
    }
    if (v.openShows) {
        const auto b = place(tg::kOpenBox);
        const bool on = focus == tg::kOpen;
        if (on) rowOn(b);
        left(27.f * u, b.x + 14.f * u, b.y + b.h * 0.5f, "Friends Can Join", on ? 0xff8e2a20 : kInk);
        toggle(b.x + b.w - 14.f * u, b.y + b.h * 0.5f, v.open, true);
    }
    // ---- how they play: two big options, and what the second one brings
    {
        const auto b = place(tg::kStyleBox);
        const int n = int(v.style.size());
        const bool on = focus == tg::kStyle;
        edge(b, on, 16.f * u);
        RoundRect(b.x, b.y, b.w, b.h, 16.f * u, kPaper, kPaperLow);
        for (int o = 0; o < n; ++o) {
            const auto p = place(tg::Part(tg::kStyleBox, n, o));
            const bool is = o == v.styleNow;
            const float cx = p.x + p.w * 0.5f, room = p.w - 20.f * u;
            if (is) RoundRect(p.x + 2.f * u, p.y, p.w - 4.f * u, p.h, 11.f * u, v.mine ? kOlive : 0xffa9ab78, v.mine ? kOliveDeep : 0xff888a5a);
            else if (on && part == o) RoundRect(p.x + 2.f * u, p.y, p.w - 4.f * u, p.h, 11.f * u, 0x40c8b48c);
            middle(shrink(28.f * u, room, v.style[size_t(o)]), cx, p.y + p.h * 0.33f, v.style[size_t(o)], is ? kCream : 0xff6a5a50);
            middle(shrink(19.f * u, room, v.styleLine[size_t(o)]), cx, p.y + p.h * 0.70f, v.styleLine[size_t(o)], is ? 0xffeef0c4 : kSoft);
        }
    }
    {
        const auto b = paper(tg::kRulesBox);
        const float cy = b.y + 25.f * u;
        left(25.f * u, b.x + 22.f * u, cy, v.head, v.rules ? kRed : kPale);
        if (!v.headTag.empty()) { const float px = shrink(20.f * u, b.w * 0.6f, v.headTag); left(px, b.x + b.w - 20.f * u - wide(px, v.headTag), cy, v.headTag, v.rules ? kOliveDeep : kSoft); }
        for (int i = 0; i < v.ruleCount; ++i) {
            const auto& k = v.rule[i];
            const auto q = place(tg::RuleBox(v, i));
            const bool on = focus == tg::kRule0 + i, live = v.rules && v.mine;
            const float my = q.y + q.h * 0.5f;
            if (on) rowOn(q);
            else if (i) Rect(q.x + 14.f * u, q.y - 1.f * u, q.w - 28.f * u, std::max(1.f, 1.2f * u), 0x50b8a48f);
            left(25.f * u, q.x + 14.f * u, my, k.label, !v.rules ? kPale : on ? 0xff8e2a20 : kInk);
            if (k.names.empty()) toggle(q.x + q.w - 14.f * u, my, k.now != 0, live);
            else pills(tg::RuleValue(v, i), k.names, k.now, on, live);
        }
    }
    {   // what counts for both of them, and what does not
        const auto b = place(tg::kSharedBox);
        const float px = 21.f * u, x = b.x + 6.f * u, word = std::max(wide(px, "For Both"), wide(px, "Your Own")) + 18.f * u, room = b.w - 12.f * u - word;
        left(px, x, b.y + 15.f * u, "For Both", kRed);
        left(shrink(px, room, v.both), x + word, b.y + 15.f * u, v.both, kInk);
        left(px, x, b.y + 45.f * u, "Your Own", kRed);
        left(shrink(px, room, v.own), x + word, b.y + 45.f * u, v.own, kInk);
    }
    // ---- the box of words
    {
        const auto b = paper(tg::kStory);
        const float x = b.x + 24.f * u, room = b.w - 48.f * u;
        left(27.f * u, x, b.y + 28.f * u, v.boxTitle, kRed);
        if (!v.boxTag.empty()) left(21.f * u, x + wide(27.f * u, v.boxTitle) + 18.f * u, b.y + 29.f * u, v.boxTag, kOliveDeep);
        float px = 22.f * u;
        const std::string all = v.more.empty() ? v.box : v.box + "  " + v.more;
        const bool oneLine = !v.more.empty() && wide(px, all) <= room;   // what is to be noted stands after it, or below it
        auto text = lines(px, room, v.box);
        while (text.size() + (v.more.empty() || oneLine ? 0 : 1) > 2 && px > 14.f * u) { px *= 0.95f; text = lines(px, room, v.box); }
        const bool single = text.size() == 1 && (v.more.empty() || oneLine);
        float cy = b.y + (single ? 71.f : 57.f) * u;
        for (const auto& l : text) { left(px, x, cy, l, kInk); cy += 28.f * u; }
        if (oneLine) left(px, x + wide(px, v.box + "  "), cy - 28.f * u, v.more, kOliveDeep);
        else if (!v.more.empty()) left(px, x, cy, v.more, kOliveDeep);
    }
    // ---- the buttons, and whether they are connected
    button(tg::kBackBox, "Back", focus == tg::kBack, 27.f);
    if (v.leaveShows) button(tg::kLeaveBox, "Stop Playing Together", focus == tg::kLeave, 26.f);
    {
        tg::Box at = tg::kBoard;
        if (!v.leaveShows) { at.w += at.x - tg::kLeaveBox.x; at.x = tg::kLeaveBox.x + 8.f; at.w -= 8.f; }
        const auto b = place(at);
        const D3DCOLOR dot = v.dot == 2 ? 0xff7f8f22 : v.dot == 1 ? 0xffe08a2c : 0xffa99c8e;
        const float r = 7.5f * u, cy = v.boardWhy.empty() ? b.y + b.h * 0.5f : b.y + b.h * 0.5f - 13.f * u, room = b.w - 40.f * u;
        Circle(b.x + r + 6.f * u, cy, r + 2.5f * u, (dot & 0xffffff) | 0x66000000);
        Circle(b.x + r + 6.f * u, cy, r, dot);
        left(shrink(22.f * u, room, v.board), b.x + 34.f * u, cy, v.board, v.dot == 2 ? kOliveDeep : v.dot == 1 ? 0xffa5561a : kSoft);
        if (!v.boardWhy.empty()) left(shrink(18.5f * u, room, v.boardWhy), b.x + 34.f * u, cy + 26.f * u, v.boardWhy, kSoft);
    }
    {
        const auto b = place(tg::kGoBox);
        const bool on = focus == tg::kGo;
        edge(b, on, 14.f * u);
        RoundRect(b.x, b.y, b.w, b.h, 14.f * u, v.goOff ? 0xffb9ad9d : on ? 0xffa1b035 : kOlive, v.goOff ? 0xff94887a : kOliveDeep);
        const float gap = v.goOn ? 44.f * u : 0.f, px = shrink(33.f * u, b.w - 40.f * u - gap, v.go), x = b.x + (b.w - wide(px, v.go) - gap) * 0.5f, cy = b.y + b.h * 0.5f;
        if (v.goOn) Tri(x, cy - 14.f * u, x + 24.f * u, cy, x, cy + 14.f * u, kCream);
        left(px, x + gap, cy, v.go, kCream);
    }
    UseTex(atlas_);
}
