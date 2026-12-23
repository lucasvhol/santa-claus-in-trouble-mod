#pragma once
// The way into a level: Which levels, Chapter and level, Before you go. The overlay draws these screens whole (overlay/overlay_front.inc) and
// menu/front.inc handles their keys, pad and mouse; the game's own menu waits behind, switched off. Everything here is plain data and
// arithmetic, on a page of 1920 x 1080 that is scaled to the screen.
#include <string>
#include <vector>

namespace scit::menu::front {

struct Box { float x, y, w, h; bool Has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
constexpr float kW = 1920.f, kH = 1080.f;
constexpr Box kPanel{ 180.f, 60.f, 1560.f, 960.f };
constexpr float kBorder = 82.f;
constexpr Box In(float x, float y, float w, float h) { return { kPanel.x + kBorder + x, kPanel.y + kBorder + y, w, h }; }   // inside the frame: 1396 x 796

enum Screen { kNone, kSets, kLevels, kGo };
constexpr int kSetCount = 7, kChapterMost = 6, kLevelMost = 4, kChoiceRows = 4;
// What can have the focus.
enum Id { kNobody = -1, kSet0 = 0, kChapter0 = 100, kLevel0 = 200, kChoice0 = 300, kLook = 310, kBack = 311, kOriginal = 312, kStart = 313, kFootBack = 320 };

constexpr Box SetBox(int i) { return i == 0 ? In(28, 76, 1340, 150) : In(i & 1 ? 28.f : 706.f, 246.f + 148.f * float((i - 1) / 2), 662, 132); }
constexpr Box ChapterBox(int count, int i) { return count > 5 ? In(24, 82.f + 72.f * float(i), 376, 62) : In(24, 82.f + 86.f * float(i), 376, 72); }
constexpr Box LevelBox(int i) { return In(424, 82.f + 130.f * float(i), 944, 116); }
constexpr Box kLegend = In(24, 524, 376, 200), kStory = In(424, 612, 944, 112);
constexpr Box kHero = In(28, 78, 440, 444), kLookBox = In(28, 536, 440, 56), kCard = In(28, 608, 440, 92);
constexpr float kFoot = 60.f;   // the hero's name below him
constexpr Box ChoiceBox(int i) { return In(676, 78.f + 96.f * float(i), 692, 82); }
constexpr Box ChoiceLabel(int i) { return In(500, 78.f + 96.f * float(i), 176, 82); }
constexpr Box kAbout = In(500, 470, 868, 230);
constexpr Box kBackBox = In(28, 722, 190, 66), kOriginalBox = In(234, 722, 234, 66), kStartBox = In(1068, 718, 300, 72);
constexpr Box kHints = In(28, 748, 900, 36), kFootBackBox = In(1178, 738, 190, 50);
constexpr Box Part(const Box& b, int count, int i) { const float w = (b.w - 8.f) / float(count); return { b.x + 4.f + w * float(i), b.y + 4.f, w, b.h - 8.f }; }

struct View {
    int screen = kNone, focus = kNobody, part = -1;   // part: the option under the pointer
    bool pad = false;
    std::string title;
    struct Set { std::string name, line, wait; int scene = 0, seed = 0, done = 0, total = 0; bool day = false; } set[kSetCount];
    struct Chapter { std::string name; int done = 0, total = 0; } chapter[kChapterMost];
    struct Level { std::string name, line; int scene = 0, seed = 0, number = 0, medals = 0; bool day = false, here = true; } level[kLevelMost];
    int chapters = 0, levels = 0, chosen = 0;
    std::string limit;                 // the time for the fourth medal, "Under 1:45"
    std::string boxTitle, box, more;   // the box of words; more: what is still to win
    struct Choice { std::string label; std::vector<std::string> name, line; int now = 0; } choice[kChoiceRows];
    struct Line { std::string text; bool on; };
    std::vector<Line> about;           // the choice looked at, an option a line; empty: box
    int look = 0, who = 0;
    Level card;
    std::string cardLine, start = "Start", board[2];
    bool startOff = false;
};

// The item at a point of the page, and which part of it.
inline int At(const View& v, float x, float y, int& part) {
    part = -1;
    if (v.screen == kSets) {
        for (int i = 0; i < kSetCount; ++i) if (SetBox(i).Has(x, y)) return kSet0 + i;
        return kFootBackBox.Has(x, y) ? kFootBack : kNobody;
    }
    if (v.screen == kLevels) {
        for (int i = 0; i < v.chapters; ++i) if (ChapterBox(v.chapters, i).Has(x, y)) return kChapter0 + i;
        for (int i = 0; i < v.levels; ++i) if (LevelBox(i).Has(x, y)) return kLevel0 + i;
        return kFootBackBox.Has(x, y) ? kFootBack : kNobody;
    }
    if (v.screen != kGo) return kNobody;
    for (int i = 0; i < kChoiceRows; ++i) if (ChoiceBox(i).Has(x, y)) {
        const int n = int(v.choice[i].name.size());
        for (int k = 0; k < n; ++k) if (Part(ChoiceBox(i), n, k).Has(x, y)) part = k;
        return kChoice0 + i;
    }
    if (kLookBox.Has(x, y)) { part = Part(kLookBox, 2, 0).Has(x, y) ? 0 : 1; return kLook; }
    return kBackBox.Has(x, y) ? int(kBack) : kOriginalBox.Has(x, y) ? int(kOriginal) : kStartBox.Has(x, y) ? int(kStart) : int(kNobody);
}

// One step of the arrows, the d-pad or the stick. Left and right on a choice (and on his look) change it and do not move: the same item comes back.
inline int Step(const View& v, int f, int dx, int dy) {
    if (v.screen == kSets) {
        if (f < kSet0 || f >= kSet0 + kSetCount) return kSet0;
        if (dx) return f == 0 ? f : dx > 0 ? (f & 1 ? f + 1 : f) : f & 1 ? f : f - 1;
        if (dy > 0) return f == 0 ? 1 : f + 2 < kSetCount ? f + 2 : f;
        return f == 0 ? f : f < 3 ? 0 : f - 2;
    }
    if (v.screen == kLevels) {
        if (f >= kLevel0 && f < kLevel0 + v.levels) {
            if (dx) return dx < 0 ? kChapter0 + v.chosen : f;
            const int l = f - kLevel0 + dy;
            return l < 0 || l >= v.levels ? f : kLevel0 + l;
        }
        if (f < kChapter0 || f >= kChapter0 + v.chapters) return v.levels ? int(kLevel0) : kChapter0 + v.chosen;
        if (dx) return dx > 0 && v.levels ? int(kLevel0) : f;
        const int c = f - kChapter0 + dy;
        return c < 0 || c >= v.chapters ? f : kChapter0 + c;
    }
    if (v.screen != kGo) return f;
    // His look, the four choices, then the row of Back, All original and Start.
    if (f == kStart || f == kOriginal || f == kBack) {
        if (dy < 0) return kChoice0 + kChoiceRows - 1;
        if (dy > 0) return f;
        return dx < 0 ? (f == kStart ? kOriginal : kBack) : f == kBack ? kOriginal : kStart;
    }
    if (dx) return f;
    if (f == kLook) return dy > 0 ? int(kChoice0) : f;
    if (f >= kChoice0 && f < kChoice0 + kChoiceRows) {
        const int i = f - kChoice0 + dy;
        return i < 0 ? int(kLook) : i >= kChoiceRows ? int(kStart) : kChoice0 + i;
    }
    return kStart;
}

// Where the page stands on a screen of w x h.
struct Fit { float scale, x, y; };
inline Fit FitTo(float w, float h) { const float s = w / kW < h / kH ? w / kW : h / kH; return { s, (w - kW * s) * 0.5f, (h - kH * s) * 0.5f }; }

} // namespace scit::menu::front
