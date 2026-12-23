// The Definitive edition's New Game, Levels, Play and Characters screens (included in overlay_renderer.cpp): what definitive_play.inc says, drawn over
// the window's empty buttons in the game's font and the window's colours.
namespace {
struct PlayLook { D3DCOLOR top, bottom, bar; };
// Characters' cards: the snowy night of the HD game, the red of the first box, Rosso's spring day.
constexpr PlayLook kPlayLooks[3] = { { 0xff3568ab, 0xff0d2147, 0xff3f74b8 }, { 0xffb4483a, 0xff4b1613, 0xffb23a2c }, { 0xff63b9ec, 0xffc5ecf6, 0xff5d9a2f } };
}

void OverlayRenderer::DrawPlay(IDirect3DDevice9* device, const menu::PlayDraw& d, const core::ModConfig& cfg) {
    const float W = d.sx * play_w_, H = d.sy * play_h_, ox = d.ox * play_w_, oy = d.oy * play_h_;   // pixels per template unit
    const float u = H;
    const D3DCOLOR kInk = 0xff5c4d45, kSoft = 0xff86756a, kOlive = 0xff8d9b2c, kOliveDeep = 0xff5f6c12, kRim = 0xff8f7a66, kRed = 0xffaf2130,
                   kGold = 0xffffd66e, kCream = 0xfffffbe8;
    const auto fit = [&](float px, float room, const std::string& s) { const float w = GameMeasure(px, s); return w > room && w > 0.f ? px * room / w : px; };
    const auto left = [&](float px, float x, float cy, const std::string& s, D3DCOLOR c) { GameText(px, x, cy - GameH(px) * 0.5f, s, c); };
    const auto middle = [&](float px, float cx, float cy, const std::string& s, D3DCOLOR c) { left(px, cx - GameMeasure(px, s) * 0.5f, cy, s, c); };
    const auto place = [&](const menu::UnitBox& b) { return menu::UnitBox{ std::round(ox + b.x * W), std::round(oy + b.y * H), std::round(b.w * W), std::round(b.h * H) }; };
    // A card's edge: quiet, or candy red with gold inside it for the one that is chosen now.
    const auto edge = [&](const menu::UnitBox& b, bool on, float r) {
        if (on) {
            Shadow(b.x, b.y + 4.f * u, b.w, b.h, r, 14.f * u, 110);
            RoundRect(b.x - 5.f * u, b.y - 5.f * u, b.w + 10.f * u, b.h + 10.f * u, r + 5.f * u, 0xffc9303f, 0xff8e1623);
            RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, r + 2.f * u, 0xffffe49a, 0xffe0a53c);
        } else {
            Shadow(b.x, b.y + 3.f * u, b.w, b.h, r, 8.f * u, 60);
            RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, r + 2.f * u, kRim);
        }
    };
    // A card's painted place: a day in spring (look 2), else a snowy night in the look's colours. floor: where he stands.
    const auto scene = [&](const menu::UnitBox& b, int i, float floor, float r) {
            const PlayLook& look = kPlayLooks[i];
            const float sun = b.w < 200.f * u ? 0.2f : 0.82f;   // a small card has its check mark on the right
            RoundRect(b.x, b.y, b.w, b.h, r, look.top, look.bottom);
            if (i == 2) {   // the sun and two green hills
                Circle(b.x + b.w * sun, b.y + 40.f * u, 24.f * u, 0x55fff6c0);
                Circle(b.x + b.w * sun, b.y + 40.f * u, 16.f * u, 0xfffff0a8);
                RoundRect(b.x + 8.f * u, floor - 46.f * u, b.w * 0.62f, 70.f * u, 34.f * u, 0xff86c04a, 0xff5d9a2f);
                RoundRect(b.x + b.w * 0.36f, floor - 32.f * u, b.w * 0.62f, 60.f * u, 28.f * u, 0xff74b23c, 0xff4f8a28);
            } else {        // snow in the air, and on the ground
                for (int n = 0; n < 26; ++n) {
                    const float fx = float((n * 73 + i * 31) % 97) / 97.f, fy = float((n * 41 + i * 17) % 89) / 89.f;
                    Circle(b.x + 12.f * u + fx * (b.w - 24.f * u), b.y + 10.f * u + fy * (floor - b.y - 30.f * u), (1.2f + float(n % 3) * 0.7f) * u, i ? 0x99ffe9dd : 0xaae6f2ff);
                }
                RoundRect(b.x + 6.f * u, floor - 30.f * u, b.w - 12.f * u, 60.f * u, 28.f * u, i ? 0xfffff1ea : 0xfff2f8ff, i ? 0xffe3bfb2 : 0xffb9cfe8);
            }
    };
    // The hero on it, `side` units large; what is wider than the card is cut off (there is nothing of him there).
    const auto hero = [&](const menu::UnitBox& b, int who, float floor, float side, bool runs, bool here) {
        RoundRect(b.x + b.w * 0.5f - side * 0.22f, floor - 21.f * u, side * 0.44f, 14.f * u, 7.f * u, 0x44202028);   // his shadow
        IDirect3DTexture9* t = rendering::portraits::Get(device, who, runs, cfg);
        if (!t) return;
        const float w = std::min(side, b.w), cut = (1.f - w / side) * 0.5f, px = b.x + (b.w - w) * 0.5f, py = floor - side + 14.f * u;
        const D3DCOLOR c = here ? 0xffffffff : 0x66ffffff;
        UseTex(t);
        QuadRaw(px, py, px + w, py + side, cut, 0, 1.f - cut, 1, c, c);
        UseTex(atlas_);
    };

    if (d.screen == 3) {   // Characters: the one looked at runs, the others stand
        for (int i = 0; i < menu::kCast; ++i) {
            const auto& k = d.cast[i];
            const auto b = place(menu::CastBox(i));
            const int look = i == 0 ? 1 : i < 3 ? 0 : 2;
            const float foot = 50.f * u, r = 12.f * u, floor = b.y + b.h - foot;
            edge(b, k.focused, r);
            scene(b, look, floor, r);
            hero(b, i, floor, 170.f * u, k.focused && k.here, k.here);
            RoundRect(b.x, floor, b.w, foot, r, k.chosen ? kOlive : 0xfffffaec, k.chosen ? kOliveDeep : 0xffeddcc2);
            Rect(b.x, floor, b.w, r, k.chosen ? kOlive : 0xfffffaec);
            Rect(b.x, floor, b.w, 3.f * u, k.focused ? kRed : k.chosen ? kOliveDeep : kPlayLooks[look].bar);
            const float mid = b.x + b.w * 0.5f, room = b.w - 14.f * u;
            middle(fit(21.f * u, room, k.name), mid, k.line.empty() ? floor + foot * 0.53f : floor + 19.f * u, k.name, k.chosen ? kCream : k.focused ? 0xff8e2a20 : kInk);
            if (!k.line.empty()) middle(fit(14.f * u, room, k.line), mid, floor + 37.f * u, k.line, k.chosen ? 0xffe9efb4 : kSoft);
            if (k.chosen) {
                Circle(b.x + b.w - 20.f * u, b.y + 20.f * u, 14.f * u, 0xfffffaec);
                SkinSpriteH(skin::kCheck, b.x + b.w - 31.f * u, b.y + 9.f * u, 22.f * u);
            }
            UseTex(atlas_);
        }
        return;
    }
    // A painted banner behind its edge (the plain colour of its sky until it is made, a frame or two), and words that read on it.
    const auto banner = [&](const menu::UnitBox& b, int kind, int seed, bool day, bool on, bool here, float r) {
        edge(b, on, r);
        IDirect3DTexture9* t = rendering::banners::Get(device, kind, seed, day, int(b.w), int(b.h), r);
        if (!t) { RoundRect(b.x, b.y, b.w, b.h, r, 0xff17284e, 0xff35507e); return; }
        const D3DCOLOR c = !here ? 0xff707070 : on ? 0xffffffff : 0xffe2e2e2;
        UseTex(t);
        QuadRaw(b.x, b.y, b.x + b.w, b.y + b.h, 0, 0, 1, 1, c, c);
        UseTex(atlas_);
    };
    const auto words = [&](float px, float x, float cy, const std::string& s, D3DCOLOR c) { GameTextOutlined(px, x, cy - GameH(px) * 0.5f, s, c, 0xc80b1022); };

    if (d.screen == 1) {   // New Game: a banner for each game, with its title
        for (int i = 0; i < menu::kCards; ++i) {
            const auto& k = d.card[i];
            const auto b = place(menu::CardBox(i));
            banner(b, k.scene, k.seed, k.day, k.focused, k.here, 12.f * u);
            {   // the title of the game itself, from the player's own copy
                const float cx = b.x + b.w - 176.f * u, cy = b.y + b.h * 0.5f, most = 70.f * u, wide = 196.f * u;
                const D3DCOLOR c = !k.here ? 0x66ffffff : k.focused ? 0xffffffff : 0xffe8e8e8;
                const auto put = [&](float aspect, const auto& draw) { const float h = std::min(most, wide / aspect), w = h * aspect; draw(std::round(cx - w * 0.5f), std::round(cy - h * 0.5f), std::round(w), std::round(h)); };
                if (i == 0 || i == 3) {
                    if (skin_tex_ && (i == 0 || skin::HaveRossoTitle())) put(i == 0 ? 1392.f / 510.f : 640.f / 240.f, [&](float x, float y, float w, float h) { SkinSprite(i == 0 ? skin::kLogo : skin::kRossoTitle, x, y, w, h, c); });
                } else {
                    float aspect = 1.f;
                    if (IDirect3DTexture9* t = rendering::logos::Get(device, i - 1, aspect)) put(aspect, [&](float x, float y, float w, float h) { UseTex(t); QuadRaw(x, y, x + w, y + h, 0, 0, 1, 1, c, c); });
                }
                UseTex(atlas_);
            }
            const float x = b.x + 26.f * u, room = b.w * 0.60f;
            words(fit(31.f * u, room, k.name), x, b.y + 29.f * u, k.name, k.focused ? 0xffffe49a : kCream);
            words(17.f * u, x, b.y + 57.f * u, k.line, 0xffcfdcf2);
            if (k.here && k.total) {
                const float bx = x + 210.f * u, bw = 190.f * u, bh = 8.f * u, by = b.y + 57.f * u - bh * 0.5f;
                RoundRect(bx - 1.5f * u, by - 1.5f * u, bw + 3.f * u, bh + 3.f * u, bh * 0.5f + 1.5f * u, 0xb00b1022);
                if (k.done > 0) RoundRect(bx, by, std::max(bh, bw * float(std::min(k.done, k.total)) / float(k.total)), bh, bh * 0.5f, 0xffffe08a, 0xffe0a53c);
            }
            if (k.here && k.total && k.done >= k.total) SkinSpriteH(skin::kCheck, b.x + b.w - 46.f * u, b.y + b.h * 0.5f - 15.f * u, 30.f * u);
            UseTex(atlas_);
        }
        return;
    }
    const auto button = [&](const std::string& text, bool on, bool off) {
        const auto b = place(menu::kGoBox);
        edge(b, on, 14.f * u);
        RoundRect(b.x, b.y, b.w, b.h, 14.f * u, off ? 0xffb9ad9d : on ? 0xffa9ba3a : kOlive, off ? 0xff94887a : kOliveDeep);
        const float px = fit(30.f * u, b.w - (off ? 30.f : 78.f) * u, text), tw = GameMeasure(px, text), cx = b.x + b.w * 0.5f + (off ? 0.f : 12.f * u), cy = b.y + b.h * 0.5f;
        if (!off) Tri(cx - tw * 0.5f - 30.f * u, cy - 11.f * u, cx - tw * 0.5f - 12.f * u, cy, cx - tw * 0.5f - 30.f * u, cy + 11.f * u, kCream);
        middle(px, cx, cy, text, kCream);
        UseTex(atlas_);
    };
    if (d.screen == 5) {   // Co-op's lobby: two places
        for (int i = 0; i < 2; ++i) {
            const auto& k = d.seat[i];
            const auto b = place(menu::SeatBox(i));
            const bool here = k.who >= 0, garden = k.who >= 3;
            banner(b, garden ? rendering::banners::kMeadow : i ? rendering::banners::kWoods : rendering::banners::kVillage, 5 + i, garden, false, here, 12.f * u);
            const float hx = b.x + 14.f * u, side = 156.f * u, floor = b.y + b.h - 8.f * u;
            if (here) hero({ hx, b.y, 150.f * u, b.h }, k.who, floor, side, false, true);
            else {   // an empty place
                Circle(hx + 75.f * u, b.y + b.h * 0.5f, 46.f * u, 0x90ffffff);
                Circle(hx + 75.f * u, b.y + b.h * 0.5f, 43.f * u, 0xff2a3550);
                middle(58.f * u, hx + 75.f * u, b.y + b.h * 0.5f, "?", 0xffcfdcf2);
            }
            const float x = b.x + 172.f * u, room = b.x + b.w - 14.f * u - x;
            words(fit(30.f * u, room, k.name), x, b.y + b.h * 0.40f, k.name, here ? kCream : 0xffcfdcf2);
            words(fit(18.f * u, room, k.line), x, b.y + b.h * 0.62f, k.line, here ? 0xffcfdcf2 : 0xffb4c0d6);
            if (k.lead) SkinSpriteH(skin::kHolly, x, b.y + 12.f * u, 30.f * u);
            else if (here) SkinSpriteH(skin::kCheck, b.x + b.w - 40.f * u, b.y + 12.f * u, 26.f * u);
            UseTex(atlas_);
        }
        button(d.goText, d.go, d.goOff);
        return;
    }
    if (d.screen == 4) {   // Play: the hero in one square, his versions below, the settings and a box of words beside him
        const auto& l = d.level[0];
        const auto& h = d.hero;
        // A chosen value's arrow heads: dir -1 left, 1 right.
        const auto arrow = [&](float x, float cy, int dir, float size, D3DCOLOR c) { const float a = size * 0.45f * float(dir), v = size * 0.7f * float(dir); Tri(x - a, cy - v, x + a, cy, x - a, cy + v, c); };
        {
            const auto b = place(menu::PickBox(0));
            const float foot = 46.f * u, floor = b.y + b.h - foot, r = 12.f * u;
            edge(b, h.focused, r);
            IDirect3DTexture9* t = rendering::banners::Get(device, l.scene, -l.seed, l.day, int(b.w), int(b.h), r);   // (not darkened)
            if (t) { UseTex(t); QuadRaw(b.x, b.y, b.x + b.w, b.y + b.h, 0, 0, 1, 1, 0xffffffff, 0xffffffff); UseTex(atlas_); }
            else RoundRect(b.x, b.y, b.w, b.h, r, 0xff17284e, 0xff35507e);
            // Another one was chosen: he turns round once, with a small hop, and the new one is there.
            static int shown = -1, before = -1;
            static ULONGLONG since = 0;
            const ULONGLONG now = GetTickCount64();
            if (shown != h.who) { before = shown; shown = h.who; since = before < 0 ? 0 : now; }
            const float k = std::min(1.f, float(now - since) / 380.f), turn = std::fabs(std::cos(k * 3.14159f)), hop = std::sin(k * 3.14159f) * 16.f * u;
            const int who = k < 0.5f && before >= 0 ? before : h.who;
            const float side = 288.f * u, wide = side * std::max(0.04f, turn), cx = b.x + b.w * 0.5f, py = floor - side + 34.f * u - hop;
            RoundRect(cx - side * 0.2f, floor - 14.f * u, side * 0.4f, 13.f * u, 6.f * u, 0x44202028);
            if (IDirect3DTexture9* p = rendering::portraits::Get(device, who, h.focused || h.versionFocused || d.go || k < 1.f, cfg)) {
                UseTex(p);
                QuadRaw(cx - wide * 0.5f, py, cx + wide * 0.5f, py + side, 0, 0, 1, 1, 0xffffffff, 0xffffffff);
                UseTex(atlas_);
            }
            RoundRect(b.x, floor, b.w, foot, r, h.focused ? 0xffa9ba3a : kOlive, kOliveDeep);
            Rect(b.x, floor, b.w, r, h.focused ? 0xffa9ba3a : kOlive);
            Rect(b.x, floor, b.w, 3.f * u, h.focused ? kRed : kOliveDeep);
            const float cy = floor + foot * 0.54f;
            middle(29.f * u, cx, cy, h.name, kCream);
            arrow(b.x + 28.f * u, cy, -1, 15.f * u, kCream);
            arrow(b.x + b.w - 28.f * u, cy, 1, 15.f * u, kCream);
        }
        if (const int n = int(h.versions.size())) {   // his versions: one of them is on
            const auto b = place(menu::PickBox(1));
            const float r = b.h * 0.5f, cy = b.y + b.h * 0.5f;
            const auto at = [&](int i) { return b.x + b.w * menu::VersionEdge(n, i); };
            edge(b, h.versionFocused, r);
            RoundRect(b.x, b.y, b.w, b.h, r, 0xfffffaec, 0xffeddcc2);
            for (int i = 1; i < n; ++i) if (i != h.version && i - 1 != h.version) Rect(at(i) - 0.75f * u, b.y + 9.f * u, 1.5f * u, b.h - 18.f * u, 0x88806a58);
            for (int i = 0; i < n; ++i) {
                const bool on = i == h.version, have = h.have[size_t(i)];
                const float x = at(i), cell = at(i + 1) - x, px = 20.f * u, mark = on ? 22.f * u : 0.f, tw = GameMeasure(px, h.versions[size_t(i)]);
                if (on) RoundRect(x + 3.f * u, b.y + 3.f * u, cell - 6.f * u, b.h - 6.f * u, r - 3.f * u, kOlive, kOliveDeep);
                const float tx = x + (cell - tw - mark) * 0.5f;
                if (on) { Circle(tx + 7.f * u, cy, 9.5f * u, 0xfffffaec); SkinSpriteH(skin::kCheck, tx - 0.5f * u, cy - 7.5f * u, 15.f * u); UseTex(atlas_); }
                left(px, tx + mark, cy, h.versions[size_t(i)], on ? kCream : have ? kInk : 0x885c4d45);
            }
        }
        for (int i = 0; i < menu::kPlayRows; ++i) {   // the settings, all four alike: a name, and its value between two arrows
            const auto& k = d.option[i];
            const auto b = place(menu::OptBox(i));
            const float r = 14.f * u, cy = b.y + b.h * 0.5f, v0 = ox + menu::kOptValue * W, v1 = b.x + b.w;
            edge(b, k.focused, r);
            RoundRect(b.x, b.y, b.w, b.h, r, 0xfffffaec, 0xffeddcc2);
            left(fit(23.f * u, v0 - b.x - 28.f * u, k.label), b.x + 18.f * u, cy, k.label, k.focused ? 0xff8e2a20 : kInk);
            const float px = fit(23.f * u, v1 - v0 - 76.f * u, k.value);
            middle(px, (v0 + v1) * 0.5f, cy, k.value, kOliveDeep);
            arrow(v0 + 18.f * u, cy, -1, 13.f * u, k.focused ? kRed : 0xffb7a58e);
            arrow(v1 - 18.f * u, cy, 1, 13.f * u, k.focused ? kRed : 0xffb7a58e);
        }
        {   // what it does, or what waits in the level
            const auto b = place(menu::kStoryBox);
            RoundRect(b.x - 1.5f * u, b.y - 1.5f * u, b.w + 3.f * u, b.h + 3.f * u, 12.f * u, 0x808f7a66);
            RoundRect(b.x, b.y, b.w, b.h, 11.f * u, 0xc8fffaec, 0xc8f3e6d0);
            const float x = b.x + 18.f * u, room = b.w - 36.f * u;
            left(fit(23.f * u, room, d.storyTitle), x, b.y + 23.f * u, d.storyTitle, 0xff8e2a20);
            std::vector<std::string> lines;
            float px = 20.f * u;
            for (;; px *= 0.94f) {   // as large as three lines let it be
                lines.assign(1, {});
                for (size_t at = 0; at < d.story.size();) {
                    const size_t end = std::min(d.story.find(' ', at), d.story.size());
                    const std::string word = d.story.substr(at, end - at), with = lines.back().empty() ? word : lines.back() + " " + word;
                    if (GameMeasure(px, with) <= room || lines.back().empty()) lines.back() = with; else lines.push_back(word);
                    at = end + 1;
                }
                if (lines.size() <= 3 || px < 12.f * u) break;
            }
            for (size_t i = 0; i < lines.size(); ++i) left(px, x, b.y + 56.f * u + float(i) * 27.f * u, lines[i], kInk);
        }
        button(d.goText, d.go, d.goOff);
        return;
    }

    for (int i = 0; i < d.chapters; ++i) {
        const auto& k = d.chapter[i];
        const auto b = place(menu::ChapterBox(i));
        const float r = 14.f * u, cy = b.y + b.h * 0.5f;
        if (k.chosen) Tri(b.x + b.w - 1.f, cy - 11.f * u, b.x + b.w + 11.f * u, cy, b.x + b.w - 1.f, cy + 11.f * u, k.focused ? 0xffb02533 : kOliveDeep);
        edge(b, k.focused, r);
        if (k.chosen) RoundRect(b.x, b.y, b.w, b.h, r, kOlive, kOliveDeep);
        else RoundRect(b.x, b.y, b.w, b.h, r, 0xfffffaec, 0xffeddcc2);
        const bool all = k.done >= k.total && k.total > 0;
        const std::string count = std::to_string(k.done) + "/" + std::to_string(k.total);
        const float right = b.x + b.w - 14.f * u, px = 17.f * u, cw = all ? 22.f * u : GameMeasure(px, count);
        if (all && k.chosen) Circle(right - 11.f * u, cy, 14.f * u, 0xfffffaec);   // green on green would not show
        if (all) SkinSpriteH(skin::kCheck, right - 22.f * u, cy - 11.f * u, 22.f * u);
        else left(px, right - cw, cy, count, k.chosen ? 0xffe9efb4 : kSoft);
        UseTex(atlas_);
        const float x = b.x + 16.f * u, room = right - cw - 10.f * u - x;
        left(fit(23.f * u, room, k.name), x, cy, k.name, k.chosen ? kCream : k.focused ? 0xff8e2a20 : kInk);
        UseTex(atlas_);
    }
    for (int i = 0; i < d.levels; ++i) {
        const auto& k = d.level[i];
        const auto b = place(menu::LevelBox(i));
        const float cy = b.y + b.h * 0.5f, cx = b.x + 40.f * u;
        banner(b, k.scene, k.seed, k.day, k.focused, true, 12.f * u);
        Circle(cx, cy, 24.f * u, 0xc80b1022);   // its number in the game
        Circle(cx, cy, 21.5f * u, k.focused ? 0xffffe08a : k.done ? 0xffe0a53c : 0xfff2e8d2);
        const std::string n = std::to_string(k.number);
        middle(25.f * u, cx, cy, n, 0xff5a2a14);
        float right = b.x + b.w - 18.f * u;
        if (k.done) {
            SkinSpriteH(skin::kCheck, right - 26.f * u, cy - 13.f * u, 26.f * u);
            right -= 34.f * u;
            const float px = 20.f * u, w = GameMeasure(px, k.line);
            words(px, right - w, cy, k.line, kGold);
            right -= w + 10.f * u;
        }
        const float x = b.x + 80.f * u;
        words(fit(28.f * u, right - x, k.name), x, cy, k.name, k.focused ? 0xffffe49a : kCream);
        UseTex(atlas_);
    }
}
