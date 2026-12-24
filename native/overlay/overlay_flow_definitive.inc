// The Definitive edition's screens round a level (menu/definitive_flow.hpp): Choose a Game, Levels, Before You Go, Add Your Old Games and the pause
// menu. Included in OverlayRenderer::DrawBook, whose frame, letters and buttons they share.
    if (v.screen == bo::kTogether) { DrawTogether(device, v.team, v.focus, v.part, cfg, u, fit.x, fit.y); return; }
    if (v.screen) {
        const bo::Flow& f = v.flow;
        const auto words = [&](float px, float x, float cy, const std::string& s, D3DCOLOR c) {   // readable on a picture
            const float o = std::max(1.f, 1.6f * u);
            for (int i = 0; i < 8; ++i) ink(px, x + std::cos(float(i) * 0.7854f) * o, cy + std::sin(float(i) * 0.7854f) * o, s, 0x480b1022);
            ink(px, x, cy + 1.5f * u, s, 0xa00b1022);
            ink(px, x, cy, s, c);
        };
        const auto banner = [&](const bo::Box& b, int scene, int seed, bool day, bool on, float r) {
            edge(b, on, r);
            IDirect3DTexture9* t = rendering::banners::Get(device, scene, seed, day, int(b.w), int(b.h), r);
            if (t) picture(t, b, 0, 0, 1, 1, on ? 0xffffffff : 0xffe6e6e6);
            else RoundRect(b.x, b.y, b.w, b.h, r, 0xff17284e, 0xff35507e);
        };
        const auto number = [&](float cx, float cy, float r, int n, bool on) {
            Circle(cx, cy, r + 2.f * u, 0xa00b1022);
            Circle(cx, cy, r, on ? kGold : 0xfffff5dc);
            ink(r * 1.12f, std::round(cx - wide(r * 1.12f, std::to_string(n)) * 0.5f), cy, std::to_string(n), 0xff8a3b1c);
        };
        // The three medals: finished (a flag), everything found (a present, a carrot or an egg), a fast time (a clock).
        const auto medal = [&](float cx, float cy, float r, int kind, bool won, bool dark) {
            const D3DCOLOR in = won ? 0xff6b3f08 : dark ? 0xb0dfe6f5 : 0xff86756a, hole = won ? 0xffeebb55 : dark ? 0xff1c2a50 : 0xffe5d9c4;
            Circle(cx, cy, r, won ? 0xffa8741a : dark ? 0x90c9d2e6 : 0xffa89684);
            Circle(cx, cy, r * 0.88f, hole);
            if (won) Circle(cx - r * 0.16f, cy - r * 0.2f, r * 0.55f, 0x70ffefb4);
            const float k = r / 12.f * 0.62f;   // drawn on 24 x 24
            const auto R4 = [&](float x, float y, float w, float h, D3DCOLOR c) { Rect(cx + x * k, cy + y * k, w * k, h * k, c); };
            const auto C = [&](float x, float y, float q, D3DCOLOR c) { Circle(cx + x * k, cy + y * k, q * k, c); };
            const auto T3 = [&](float a, float b, float c, float d, float e, float g) { SmoothTri(cx + a * k, cy + b * k, cx + c * k, cy + d * k, cx + e * k, cy + g * k, in); };
            if (kind == 0) { R4(-7, -10, 2.2f, 20, in); R4(-4, -9, 8, 10, in); T3(3.9f, -9, 11, -9, 3.9f, 1); T3(3.9f, -4, 11, 1, 3.9f, 1); }
            else if (kind == 2) { C(0, 0, 10, in); C(0, 0, 7.2f, hole); R4(-1.1f, -5.5f, 2.2f, 7, in); R4(-1.1f, -0.6f, 5.6f, 2.2f, in); }
            else if (f.kind == 1) {   // its point at the lower left, two leaves at the upper right
                T3(-10, 10, -2.6f, -5.4f, 5.4f, 2.6f);
                C(1.6f, -1.6f, 5.4f, in);
                T3(2, -5, 3.4f, -12, 7.4f, -5.6f);
                T3(5, -2, 12, -3.4f, 5.6f, -7.4f);
                R4(-3.6f, 1.2f, 4.6f, 1.3f, hole);
            } else if (f.kind == 2) { C(0, 2.2f, 7.6f, in); C(0, -1.2f, 6.6f, in); C(0, -4.6f, 4.9f, in); R4(-6.6f, -1.6f, 13.2f, 1.6f, hole); R4(-7, 3, 14, 1.6f, hole); }
            else { R4(-9, -4, 8, 4, in); R4(1, -4, 8, 4, in); R4(-8, 1, 7, 9, in); R4(1, 1, 7, 9, in); C(-3.6f, -7, 3.2f, in); C(3.6f, -7, 3.2f, in); C(-3.6f, -7, 1.3f, hole); C(3.6f, -7, 1.3f, hole); }
        };
        const auto button = [&](const bo::Box& at, const std::string& text, bool on, bool green, bool off, float size) {
            const auto b = place(at);
            const float r = 14.f * u, px = shrink(size * u, b.w - 30.f * u, text);
            edge(b, on, r);
            RoundRect(b.x, b.y, b.w, b.h, r, off ? 0xffb9ad9d : green ? on ? 0xffa1b035 : kOlive : kPaper, off ? 0xff94887a : green ? kOliveDeep : kPaperLow);
            middle(px, b.x + b.w * 0.5f, b.y + b.h * 0.5f, text, green || off ? kCream : on ? 0xff8e2a20 : kInk);
        };
        const auto paper = [&](const bo::Box& at) {
            const auto b = place(at);
            RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, 15.f * u, kLine);
            RoundRect(b.x, b.y, b.w, b.h, 13.f * u, 0xfffaf4ea, 0xfff5ebe0);
            return b;
        };
        // A name in red, a word beside it, and what there is to say in as many lines as it takes.
        const auto story = [&](const bo::Box& at, size_t most) {
            const auto b = paper(at);
            const float x = b.x + 24.f * u, room = b.w - 48.f * u, head = b.y + (at.h < 100.f ? 23.f : 30.f) * u;
            left(27.f * u, x, head, v.boxTitle, kRed);
            if (!v.boxTag.empty()) left(22.f * u, x + wide(27.f * u, v.boxTitle) + 18.f * u, head + u, v.boxTag, kOliveDeep);
            float px = 22.5f * u;
            auto text = lines(px, room, v.box);
            while (text.size() > most && px > 14.f * u) { px *= 0.96f; text = lines(px, room, v.box); }
            const float step = text.size() * 29.f > at.h - 56.f ? 26.f : 29.f;
            for (size_t i = 0; i < text.size(); ++i) left(px, x, head + (34.f + step * float(i)) * u, text[i], kInk);
        };

        if (v.screen == bo::kTravel) {
            const int n = int(f.stop.size()), most = std::min(n, bo::kStopsShown);
            for (int i = 0; i < most; ++i) {
                const int at = f.top + i;
                const auto& k = f.stop[size_t(at)];
                const auto b = place(bo::StopBox(i, most));
                const bool on = at == v.focus;
                const float cy = b.y + b.h * 0.5f, right = b.x + b.w - 22.f * u;
                edge(b, on, 14.f * u);
                RoundRect(b.x, b.y, b.w, b.h, 14.f * u, on ? kOlive : kPaper, on ? kOliveDeep : kPaperLow);
                if (at == 0) medal(b.x + 36.f * u, cy, 19.f * u, 0, true, false);
                else {
                    Circle(b.x + 36.f * u, cy, 19.f * u, on ? kCream : 0xffd3bf9f);
                    Circle(b.x + 36.f * u, cy, 17.f * u, on ? 0xfffff5dc : 0xfffffaf0);
                    ink(21.f * u, std::round(b.x + 36.f * u - wide(21.f * u, std::to_string(at)) * 0.5f), cy, std::to_string(at), 0xff8a3b1c);
                }
                left(26.f * u, b.x + 70.f * u, cy, k.name, on ? kCream : kInk);
                if (k.here) left(20.f * u, b.x + 70.f * u + wide(26.f * u, k.name) + 16.f * u, cy + u, "You are here", on ? 0xffeef0c4 : kOliveDeep);
                if (k.items > 0) {
                    const std::string count = std::to_string(k.items);
                    CollectIcon(f.kind, f.kind == 0 ? 2 : 0, right - 17.f * u, cy, 36.f * u);
                    left(25.f * u, right - 44.f * u - wide(25.f * u, count), cy, count, on ? kCream : kInk);
                } else { if (on) Circle(right - 17.f * u, cy, 19.f * u, 0xfffff5dc); SkinSpriteH(skin::kCheck, right - 32.f * u, cy - 14.f * u, 28.f * u); UseTex(atlas_); }
            }
            const auto first = place(bo::StopBox(0, most)), end = place(bo::StopBox(most - 1, most));
            const float cx = first.x + first.w * 0.5f, s = 8.f * u;   // there are more above or below
            if (f.top > 0) SmoothTri(cx, first.y - 15.f * u, cx - s, first.y - 7.f * u, cx + s, first.y - 7.f * u, kRed);
            if (f.top + most < n) SmoothTri(cx, end.y + end.h + 15.f * u, cx - s, end.y + end.h + 7.f * u, cx + s, end.y + end.h + 7.f * u, kRed);
            const float y = end.y + end.h;
            middle(shrink(21.f * u, first.w, v.box), cx, y + 34.f * u, v.box, kInk);
            middle(20.f * u, cx, y + 66.f * u, f.hint, kSoft);
            return;
        }

        {   // the bottom line: Back for the mouse, and which buttons do what
            const bool back = bo::BackShows(v) && v.screen != bo::kGo;
            if (back) {
                const auto b = place(bo::kFlowBack);
                const bool on = v.focus == bo::kBack;
                edge(b, on, 12.f * u);
                RoundRect(b.x, b.y, b.w, b.h, 12.f * u, kPaper, kPaperLow);
                arrow(b.x + 24.f * u, b.y + b.h * 0.5f, false, on ? kRed : 0xffb7a58e, 7.f);
                left(24.f * u, b.x + 42.f * u, b.y + b.h * 0.5f, "Back", on ? 0xff8e2a20 : kInk);
            }
            if (v.screen != bo::kGo) {
                const auto h = place(v.screen == bo::kPaused ? bo::kPauseHints : back ? bo::kFlowHintsMouse : bo::kFlowHints);
                left(shrink(21.f * u, h.w, f.hint), h.x, h.y + h.h * 0.5f, f.hint, kSoft);
            }
        }

        if (v.screen == bo::kGames) {
            const int n = int(f.game.size());
            for (int i = 0; i < n; ++i) {
                const auto& k = f.game[size_t(i)];
                const auto b = place(bo::GameBox(i, n));
                const bool on = v.focus == bo::kGame0 + i;
                const float cy = b.y + b.h * 0.5f, x = b.x + 44.f * u;
                banner(b, k.scene, k.seed, k.day, on, 14.f * u);
                float free = b.w - 88.f * u;
                if (f.logos) {   // the titles of the games themselves, from the player's own copies
                    const float cx = b.x + b.w - 193.f * u, high = 88.f * u, most = 236.f * u;
                    const D3DCOLOR c = on ? 0xffffffff : 0xffe8e8e8;
                    const auto fitted = [&](float aspect) { const float h = std::min(high, most / aspect), w = h * aspect; return bo::Box{ std::round(cx - w * 0.5f), std::round(cy - h * 0.5f), std::round(w), std::round(h) }; };
                    free -= 330.f * u;
                    float aspect = 1.f;
                    if (k.set == 0 || k.set == 6) {
                        const auto q = fitted(k.set ? 640.f / 240.f : 1392.f / 510.f);
                        if (skin_tex_ && (k.set == 0 || skin::HaveRossoTitle())) SkinSprite(k.set ? skin::kRossoTitle : skin::kLogo, q.x, q.y, q.w, q.h, c);
                    } else if (IDirect3DTexture9* t = rendering::logos::Get(device, k.set == 7 ? rendering::logos::kClassic : rendering::logos::kAgain, aspect)) picture(t, fitted(aspect), 0, 0, 1, 1, c);
                    UseTex(atlas_);
                }
                words(shrink(43.f * u, free, k.name), x, cy - 20.f * u, k.name, on ? 0xffffe49a : kCream);
                words(23.f * u, x, cy + 28.f * u, k.line, 0xffe3e6f2);
                const float bx = x + std::max(326.f * u, wide(23.f * u, k.line) + 26.f * u), bw = 300.f * u, bh = 13.f * u, by = std::round(cy + 28.f * u - bh * 0.5f);
                RoundRect(bx - 2.f * u, by - 2.f * u, bw + 4.f * u, bh + 4.f * u, bh * 0.5f + 2.f * u, 0xb00b1022);
                if (k.done > 0) RoundRect(bx, by, std::max(bh, bw * float(std::min(k.done, k.total)) / float(k.total)), bh, bh * 0.5f, 0xffffe08a, 0xffe0a53c);
            }
            story(bo::kWideStory, 2);
            return;
        }
        if (v.screen == bo::kLevels) {
            for (int i = 0; i < int(f.chapter.size()); ++i) {
                const auto& k = f.chapter[size_t(i)];
                const auto b = place(bo::ChapterBox(i));
                const bool on = v.focus == bo::kChapter0 + i, is = i == f.chosen;
                const float cy = b.y + b.h * 0.5f, px = 22.f * u;
                edge(b, on, 14.f * u);
                RoundRect(b.x, b.y, b.w, b.h, 14.f * u, is ? kOlive : kPaper, is ? kOliveDeep : kPaperLow);
                const std::string count = std::to_string(k.done) + "/" + std::to_string(k.total);
                const float cw = wide(px, count);
                left(px, b.x + b.w - 22.f * u - cw, cy, count, is ? 0xffeef0c4 : k.done >= k.total ? kOliveDeep : kSoft);
                left(shrink(27.f * u, b.w - cw - 60.f * u, k.name), b.x + 22.f * u, cy, k.name, is ? kCream : on ? 0xff8e2a20 : kInk);
            }
            for (int i = 0; i < 3; ++i) {
                const auto b = place(bo::MeaningBox(i));
                const float cy = b.y + b.h * 0.5f;
                medal(b.x + 25.f * u, cy, 19.f * u, i, true, false);
                left(21.f * u, b.x + 58.f * u, cy, f.meaning[i], kSoft);
            }
            for (int i = 0; i < int(f.level.size()); ++i) {
                const auto& k = f.level[size_t(i)];
                const auto b = place(bo::LevelBox(i));
                const bool on = v.focus == bo::kLevel0 + i;
                const float x = b.x + 98.f * u, room = b.w - 98.f * u - 196.f * u;
                banner(b, k.scene, k.seed, k.day, on, 14.f * u);
                number(b.x + 50.f * u, b.y + b.h * 0.5f, 28.f * u, k.number, on);
                words(shrink(35.f * u, room, k.name), x, b.y + 42.f * u, k.name, on ? kGold : kCream);
                words(21.f * u, x, b.y + 82.f * u, k.line, 0xffffe3a0);
                for (int m = 0; m < 3; ++m) medal(b.x + b.w - (49.f + 55.f * float(2 - m)) * u, b.y + b.h * 0.5f, 23.f * u, m, (k.medals >> m & 1) != 0, true);
            }
            story(bo::kLevelStory, 3);
            return;
        }
        if (v.screen == bo::kGo) {
            heroSquare(bo::kGoHero, false, [](int) { return bo::kGoVersion; }, [](int) { return bo::kGoVersion; });
            {
                const auto b = place(bo::kGoCard);
                banner(b, f.card.scene, f.card.seed, f.card.day, false, 14.f * u);
                number(b.x + 38.f * u, b.y + b.h * 0.5f, 23.f * u, f.card.number, false);
                const float x = b.x + 76.f * u, room = b.w - 90.f * u;
                words(shrink(27.f * u, room, f.card.name), x, b.y + 32.f * u, f.card.name, kCream);
                words(shrink(19.f * u, room, f.card.line), x, b.y + 65.f * u, f.card.line, 0xffffe3a0);
            }
            const int rows = int(f.choice.size());
            for (int i = 0; i < rows; ++i) {
                const auto& k = f.choice[size_t(i)];
                const bo::Box at = bo::ChoiceBox(i, rows);
                const auto b = place(at);
                const bool on = v.focus == bo::kChoice0 + i;
                const int n = int(k.option.size());
                left(29.f * u, fit.x + bo::kChoiceName * u, b.y + b.h * 0.5f, k.name, on ? kRed : kInk);
                edge(b, on, 16.f * u);
                RoundRect(b.x, b.y, b.w, b.h, 16.f * u, kPaper, kPaperLow);
                float size = 26.f * u, under = 19.f * u;   // one size for all of them
                for (int o = 0; o < n; ++o) { const float room = place(bo::Part(at, n, o)).w - 14.f * u; size = shrink(size, room, k.option[size_t(o)]); under = shrink(under, room, k.line[size_t(o)]); }
                for (int o = 0; o < n; ++o) {
                    const auto q = place(bo::Part(at, n, o));
                    const bool is = o == k.now;
                    if (is) RoundRect(q.x + 2.f * u, q.y, q.w - 4.f * u, q.h, 11.f * u, kOlive, kOliveDeep);
                    else if (on && v.part == o) RoundRect(q.x + 2.f * u, q.y, q.w - 4.f * u, q.h, 11.f * u, 0x40c8b48c);
                    middle(size, q.x + q.w * 0.5f, q.y + q.h * 0.34f, k.option[size_t(o)], is ? kCream : 0xff6a5a50);
                    middle(under, q.x + q.w * 0.5f, q.y + q.h * 0.70f, k.line[size_t(o)], is ? 0xffeef0c4 : kSoft);
                }
            }
            if (f.say.empty()) story(bo::GoStory(rows), 6);
            else {   // every choice in a line of its own, the one that is on in green
                const auto b = paper(bo::GoStory(rows));
                const float x = b.x + 24.f * u, room = b.w - 48.f * u;
                left(27.f * u, x, b.y + 32.f * u, v.boxTitle, kRed);
                float px = 22.5f * u;
                for (const auto& s : f.say) px = shrink(px, room - 20.f * u, s);
                for (size_t i = 0; i < f.say.size(); ++i) {
                    const float cy = b.y + (74.f + 38.f * float(i)) * u;
                    const bool is = int(i) == f.sayNow;
                    Circle(x + 6.f * u, cy, 5.f * u, is ? kOlive : 0xffd0c0a8);
                    left(px, x + 20.f * u, cy, f.say[i], is ? kOliveDeep : kInk);
                }
            }
            button(bo::kGoBack, "Back", v.focus == bo::kBack, false, false, 28.f);
            button(bo::kAllDefaultBox, "All Default", v.focus == bo::kAllDefault, false, false, 28.f);
            boardLine(bo::kGoBoard, false);
            {
                const auto b = place(bo::kStartBox);
                const bool on = v.focus == bo::kStart;
                edge(b, on, 14.f * u);
                RoundRect(b.x, b.y, b.w, b.h, 14.f * u, on ? 0xffa1b035 : kOlive, kOliveDeep);
                const float px = 36.f * u, tw = wide(px, "Start"), cx = b.x + b.w * 0.5f + 16.f * u, cy = b.y + b.h * 0.5f;
                arrow(cx - tw * 0.5f - 30.f * u, cy, true, kCream, 13.f);
                middle(px, cx, cy, "Start", kCream);
            }
            return;
        }
        if (v.screen == bo::kAdd) {
            const auto t = place(bo::In(28, 78, 1340, 44));
            middle(24.f * u, t.x + t.w * 0.5f, t.y + t.h * 0.5f, f.intro, kSoft);
            for (int i = 0; i < int(f.old.size()); ++i) {
                const auto& k = f.old[size_t(i)];
                const auto b = place(bo::OldBox(i));
                const bool on = v.focus == bo::kOld0 + i;
                const float x = b.x + 28.f * u;
                edge(b, on, 14.f * u);
                RoundRect(b.x, b.y, b.w, b.h, 14.f * u, kPaper, kPaperLow);
                left(32.f * u, x, b.y + 40.f * u, k.name, on ? 0xff8e2a20 : kInk);
                float after = x + wide(32.f * u, k.name) + 16.f * u;
                left(22.f * u, after, b.y + 42.f * u, k.year, kOliveDeep);
                after += wide(22.f * u, k.year) + 20.f * u;
                if (k.done) { SkinSpriteH(skin::kCheck, after, b.y + 27.f * u, 26.f * u); UseTex(atlas_); left(22.f * u, after + 34.f * u, b.y + 42.f * u, "Added", kOliveDeep); }
                left(shrink(23.f * u, b.w - 330.f * u, k.text), x, b.y + 82.f * u, k.text, 0xff6a5a50);
                const auto q = place(bo::OldButton(i));
                RoundRect(q.x - 2.f * u, q.y - 2.f * u, q.w + 4.f * u, q.h + 4.f * u, 14.f * u, k.off ? 0xffa89684 : on ? 0xffe0a53c : 0xff4c560e);
                RoundRect(q.x, q.y, q.w, q.h, 12.f * u, k.off ? 0xffb9ad9d : kOlive, k.off ? 0xff94887a : kOliveDeep);
                if (f.percent > 0 && !k.off) RoundRect(q.x, q.y, std::max(24.f * u, q.w * float(std::min(f.percent, 100)) * 0.01f), q.h, 12.f * u, 0xffd8b23c, 0xffb0801c);
                middle(shrink(24.f * u, q.w - 24.f * u, k.button), q.x + q.w * 0.5f, q.y + q.h * 0.5f, k.button, kCream);
            }
            story(bo::kOldStory, 3);
            if (f.closing) button(bo::kOldClose, "Close the Game", v.focus == bo::kStart, true, false, 28.f);
            return;
        }
        // Paused
        for (int i = 0; i < bo::kPauseButtons; ++i) {
            const auto b = place(bo::PauseBox(i));
            const bool on = v.focus == bo::kPause0 + i, off = f.off[i];
            edge(b, on, 14.f * u);
            RoundRect(b.x, b.y, b.w, b.h, 14.f * u, off ? 0xffe2d8ca : on ? kOlive : kPaper, off ? 0xffd2c6b6 : on ? kOliveDeep : kPaperLow);
            left(shrink(28.f * u, b.w - 44.f * u, f.button[i]), b.x + 24.f * u, b.y + b.h * 0.5f, f.button[i], off ? 0xffa99c8e : on ? kCream : kInk);
        }
        {
            const auto b = place(bo::kPauseCard);
            banner(b, f.card.scene, f.card.seed, f.card.day, false, 14.f * u);
            number(b.x + 50.f * u, b.y + b.h * 0.5f, 28.f * u, f.card.number, false);
            const float x = b.x + 97.f * u, room = b.w - 120.f * u;
            words(shrink(33.f * u, room, f.card.name), x, b.y + 43.f * u, f.card.name, kCream);
            words(shrink(21.f * u, room, f.card.line), x, b.y + 82.f * u, f.card.line, 0xffffe3a0);
        }
        for (int i = 0; i < int(f.fact.size()); ++i) {
            const auto& k = f.fact[size_t(i)];
            const auto b = place(bo::FactBox(i));
            const float cy = b.y + b.h * 0.5f, px = shrink(25.f * u, b.w - 270.f * u, k.value);
            if (k.icon == 3) medal(b.x + 28.f * u, cy, 18.f * u, 2, true, false);
            else {
                CollectIcon(f.kind, k.icon, b.x + 28.f * u, cy, 38.f * u);
            }
            left(25.f * u, b.x + 66.f * u, cy, k.label, kInk);
            left(px, b.x + b.w - 8.f * u - wide(px, k.value), cy, k.value, kOliveDeep);
            Rect(b.x, b.y + b.h, b.w, std::max(1.f, 1.5f * u), 0x80b8a48f);
        }
        {
            const bool on = v.focus == bo::kSetup;
            if (on) edge(place(bo::kSetupBox), true, 14.f * u);
            const auto b = paper(bo::kSetupBox);
            const float x = b.x + 24.f * u, cy = b.y + 34.f * u, right = b.x + b.w - 26.f * u;
            left(27.f * u, x, cy, f.setupTitle, kRed);
            left(24.f * u, right - 24.f * u - wide(24.f * u, f.setupDo), cy, f.setupDo, kRed);
            arrow(right - 7.f * u, cy, true, kRed, 9.f);
            left(shrink(23.f * u, b.w - 48.f * u, f.setup), x, b.y + 80.f * u, f.setup, kInk);
        }
        return;
    }
