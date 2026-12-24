#pragma once
// The Definitive edition's screens round a level, in the same frame as Settings (definitive_front.hpp): Choose a Game, its Levels, Before You Go,
// Add Your Old Games and the pause menu. Where everything stands, what the pointer finds and where a step of the keys leads.
#include "menu/definitive_front.hpp"
#include <algorithm>

namespace scit::menu::book {

enum Screen { kSettings, kGames, kLevels, kGo, kAdd, kPaused, kTravel, kTogether };   // kTravel: gameplay/travel.cpp has its keys; kTogether: together.hpp has its places and its own numbers for the focus
enum FlowId { kGame0 = 200, kChapter0 = 210, kLevel0 = 220, kChoice0 = 230, kAllDefault = 240, kStart = 241, kOld0 = 250, kPause0 = 260, kSetup = 270 };   // and kBack, kHero, kVersion
enum PauseButton { kResume, kCheckpoint, kRestart, kPauseSettings, kLeave, kPauseButtons };

constexpr Box GameBox(int i, int count) {
    return count < 3 ? In(28, 104.f + 264.f * float(i), 1340, 200) : count == 3 ? In(28, 84.f + 182.f * float(i), 1340, 150) : In(28, 82.f + 138.f * float(i), 1340, 124);
}
constexpr Box kWideStory = In(28, 640, 1340, 94);
constexpr Box ChapterBox(int i) { return In(24, 82.f + 78.f * float(i), 376, 66); }
constexpr Box MeaningBox(int i) { return In(24, 562.f + 50.f * float(i), 376, 50); }   // what the medals stand for
constexpr Box LevelBox(int i) { return In(424, 82.f + 130.f * float(i), 944, 116); }
constexpr Box kLevelStory = In(424, 608, 944, 124);

constexpr Box kGoHero = In(28, 78, 440, 441), kGoVersion = In(28, 540, 440, 54), kGoCard = In(28, 610, 440, 92);
constexpr Box ChoiceBox(int i, int count) { return count > 3 ? In(676, 78.f + 96.f * float(i), 692, 82) : In(676, 78.f + 104.f * float(i), 692, 90); }
constexpr float kChoiceName = In(500, 0, 0, 0).x;
constexpr Box GoStory(int count) { return count > 3 ? In(500, 470, 868, 232) : In(500, 412, 868, 290); }
constexpr Box kGoBack = In(28, 722, 190, 66), kAllDefaultBox = In(234, 722, 234, 66), kGoBoard = In(496, 736, 552, 40), kStartBox = In(1068, 718, 300, 72);

constexpr Box OldBox(int i) { return In(28, 140.f + 140.f * float(i), 1340, 120); }
constexpr Box OldButton(int i) { const Box b = OldBox(i); return { b.x + b.w - 254.f, b.y + 33.f, 230, 54 }; }
constexpr Box kOldStory = In(28, 580, 1340, 130), kOldClose = In(1098, 718, 270, 70);

constexpr Box kFlowBack = In(24, 744, 140, 44), kFlowHints = In(28, 746, 1100, 40), kFlowHintsMouse = In(184, 746, 940, 40);

constexpr Box kPausePanel{ 330.f, 110.f, 1260.f, 860.f };
constexpr Box PIn(float x, float y, float w, float h) { return { kPausePanel.x + kBorder + x, kPausePanel.y + kBorder + y, w, h }; }   // inside it: 1096 x 696
constexpr Box PauseBox(int i) { return PIn(24, 84.f + 84.f * float(i), 420, 70); }
constexpr Box kPauseCard = PIn(476, 84, 596, 116), kSetupBox = PIn(476, 468, 596, 118), kPauseHints = PIn(24, 640, 1048, 40);
constexpr Box FactBox(int i) { return PIn(476, 216.f + 58.f * float(i), 596, 54); }

// The checkpoints: as high as the list is long.
constexpr int kStopsShown = 8;
constexpr Box TravelPanel(int rows) { const float h = 2.f * kBorder + 164.f + 72.f * float(rows); return { 510.f, (kH - h) * 0.5f, 900.f, h }; }
constexpr Box StopBox(int i, int rows) { const Box p = TravelPanel(rows); return { p.x + kBorder + 24.f, p.y + kBorder + 74.f + 72.f * float(i), p.w - 2.f * kBorder - 48.f, 60.f }; }

constexpr Box PanelOf(int screen) { return screen == kPaused ? kPausePanel : kPanel; }

inline bool BackShows(const View& v) { return v.screen == kGo || (v.screen != kPaused && v.screen != kTravel && v.screen != kTogether && !v.pad && !v.flow.closing); }
inline Box BackBox(const View& v) { return v.screen == kGo ? kGoBack : kFlowBack; }

// The item at a point of the page, and which part of it.
inline int FlowAt(const View& v, float x, float y, int& part) {
    const Flow& f = v.flow;
    part = -1;
    if (v.screen == kTogether) return together::At(v.team, x, y, part);
    if (BackShows(v) && BackBox(v).Has(x, y)) return kBack;
    switch (v.screen) {
    case kGames: for (int i = 0; i < int(f.game.size()); ++i) if (GameBox(i, int(f.game.size())).Has(x, y)) return kGame0 + i; break;
    case kLevels:
        for (int i = 0; i < int(f.chapter.size()); ++i) if (ChapterBox(i).Has(x, y)) return kChapter0 + i;
        for (int i = 0; i < int(f.level.size()); ++i) if (LevelBox(i).Has(x, y)) return kLevel0 + i;
        break;
    case kGo: {
        if (kGoHero.Has(x, y)) { part = x < kGoHero.x + kGoHero.w * 0.5f ? 0 : 1; return v.heroes ? int(kHero) : int(kNobody); }
        if (kGoVersion.Has(x, y) && !v.version.empty()) { const int n = int(v.version[0].names.size()); for (int k = 0; k < n; ++k) if (Part(kGoVersion, n, k).Has(x, y)) part = k; return kVersion; }
        const int rows = int(f.choice.size());
        for (int i = 0; i < rows; ++i) if (ChoiceBox(i, rows).Has(x, y)) {
            const int n = int(f.choice[size_t(i)].option.size());
            for (int k = 0; k < n; ++k) if (Part(ChoiceBox(i, rows), n, k).Has(x, y)) part = k;
            return kChoice0 + i;
        }
        if (kAllDefaultBox.Has(x, y)) return kAllDefault;
        if (kStartBox.Has(x, y)) return kStart;
        break;
    }
    case kAdd:
        if (f.closing) return kOldClose.Has(x, y) ? int(kStart) : int(kNobody);
        for (int i = 0; i < int(f.old.size()); ++i) if (OldBox(i).Has(x, y)) return kOld0 + i;
        break;
    case kPaused:
        for (int i = 0; i < kPauseButtons; ++i) if (PauseBox(i).Has(x, y)) return kPause0 + i;
        if (kSetupBox.Has(x, y)) return kSetup;
        break;
    }
    return kNobody;
}

// One step of the arrows, the d-pad or the stick. The same item comes back where there is nothing further; left and right on a choice change it.
inline int FlowStep(const View& v, int f, int dx, int dy) {
    if (v.screen == kTogether) return together::Step(v.team, f, dx, dy);
    const Flow& s = v.flow;
    const auto list = [&](int first, int count, int low) {   // one below the other; low: what is under them
        const int i = f - first + dy;
        return dy == 0 || i < 0 ? f : i < count ? first + i : low;
    };
    const int back = BackShows(v) ? int(kBack) : f;
    switch (v.screen) {
    case kGames: {
        const int n = int(s.game.size());
        return f == kBack ? (dy < 0 ? kGame0 + n - 1 : f) : f < kGame0 || f >= kGame0 + n ? int(kGame0) : list(kGame0, n, back);
    }
    case kLevels: {
        const int chapters = int(s.chapter.size()), levels = int(s.level.size());
        if (f >= kChapter0 && f < kChapter0 + chapters) return dx > 0 ? (levels ? kLevel0 + std::min(levels - 1, (f - kChapter0) * 2 / 3) : f) : dx < 0 ? f : list(kChapter0, chapters, back);
        if (f >= kLevel0 && f < kLevel0 + levels) return dx < 0 ? kChapter0 + s.chosen : dx > 0 ? f : list(kLevel0, levels, back);
        return f == kBack && (dy >= 0 && dx <= 0) ? f : f == kBack && dx > 0 && levels ? kLevel0 + levels - 1 : kChapter0 + s.chosen;
    }
    case kGo: {
        const int rows = int(s.choice.size());
        if (f == kBack || f == kAllDefault || f == kStart) {
            static constexpr int k[3] = { kBack, kAllDefault, kStart };
            const int at = f == kBack ? 0 : f == kAllDefault ? 1 : 2;
            return dy < 0 ? (rows ? kChoice0 + rows - 1 : int(kVersion)) : dx ? k[std::clamp(at + dx, 0, 2)] : f;
        }
        if (dx) return f;
        if (f == kHero) return dy > 0 ? int(kVersion) : f;
        if (f == kVersion) return dy > 0 ? (rows ? int(kChoice0) : int(kStart)) : v.heroes ? int(kHero) : f;
        if (f >= kChoice0 && f < kChoice0 + rows) return dy < 0 && f == kChoice0 ? int(kVersion) : list(kChoice0, rows, kStart);
        return kStart;
    }
    case kAdd: {
        const int n = int(s.old.size());
        return s.closing ? int(kStart) : f == kBack ? (dy < 0 ? kOld0 + n - 1 : f) : f < kOld0 || f >= kOld0 + n ? int(kOld0) : list(kOld0, n, back);
    }
    case kPaused: {
        if (f == kSetup) return dx < 0 ? kPause0 + kPauseSettings : f;
        if (f < kPause0 || f >= kPause0 + kPauseButtons) return kPause0;
        if (dx) return dx > 0 ? int(kSetup) : f;
        for (int i = f - kPause0 + dy; i >= 0 && i < kPauseButtons; i += dy) if (!s.off[i]) return kPause0 + i;
        return f;
    }
    }
    return f;
}

} // namespace scit::menu::book
