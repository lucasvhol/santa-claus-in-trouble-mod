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

enum Screen { kNone, kSets, kLevels, kGo, kSettings };
constexpr int kSetCount = 7, kChapterMost = 6, kLevelMost = 4, kChoiceRows = 4;
// What can have the focus.
enum Id { kNobody = -1, kSet0 = 0, kChapter0 = 100, kLevel0 = 200, kChoice0 = 300, kLook = 310, kBack = 311, kOriginal = 312, kStart = 313, kAnim = 314, kCam = 315, kFootBack = 320, kCat0 = 400, kRow0 = 500 };

constexpr Box SetBox(int i) { return i == 0 ? In(28, 76, 1340, 150) : In(i & 1 ? 28.f : 706.f, 246.f + 148.f * float((i - 1) / 2), 662, 132); }
constexpr Box ChapterBox(int count, int i) { return count > 5 ? In(24, 82.f + 72.f * float(i), 376, 62) : In(24, 82.f + 86.f * float(i), 376, 72); }
constexpr Box LevelBox(int i) { return In(424, 82.f + 130.f * float(i), 944, 116); }
constexpr Box kLegend = In(24, 524, 376, 200), kStory = In(424, 612, 944, 112);
constexpr Box kHero = In(28, 78, 440, 346), kLookBox = In(134, 436, 334, 50), kAnimBox = In(134, 492, 334, 50), kCamBox = In(134, 548, 334, 50), kCard = In(28, 608, 440, 92);
constexpr float kFoot = 60.f;   // the hero's name below him
constexpr Box ChoiceBox(int i) { return In(676, 78.f + 96.f * float(i), 692, 82); }
constexpr Box ChoiceLabel(int i) { return In(500, 78.f + 96.f * float(i), 176, 82); }
constexpr Box kAbout = In(500, 470, 868, 230);
constexpr Box kBackBox = In(28, 722, 190, 66), kOriginalBox = In(234, 722, 234, 66), kStartBox = In(1068, 718, 300, 72);
constexpr Box kHints = In(28, 748, 900, 36), kFootBackBox = In(1178, 738, 190, 50);
constexpr Box Part(const Box& b, int count, int i) { const float w = (b.w - 8.f) / float(count); return { b.x + 4.f + w * float(i), b.y + 4.f, w, b.h - 8.f }; }

// Settings: the categories on the left, one list on the right with a box of words below it. The list shows whole rows and moves by rows.
constexpr int kCatMost = 9;
constexpr Box CatBox(int i) { return In(24, 82.f + 72.f * float(i), 296, 62); }
constexpr Box kSetStory = In(350, 612, 1018, 112), kSetHero = In(1060, 82, 308, 516), kScrollBar = In(1378, 82, 9, 514);
constexpr float kListTop = 78.f, kListH = 524.f, kHeadH = 48.f, kRowH = 58.f;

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
    int look = 0, anims = 0, cam = 0, who = 0;
    Level card;
    std::string cardLine, start = "Start", board[2];
    bool startOff = false;
    // Settings
    struct Row { enum Kind { Head, Switch, Pills, Step, Rail, Press, Info, Swatches } kind = Info; std::string label, value; std::vector<std::string> names; std::vector<unsigned> colours; /* 0: rainbow */ int now = -1; float at = 0.f, normal = -1.f; };
    std::vector<std::string> cats;
    std::vector<Row> rows;
    int cat = 0, top = 0;              // top: the first row that shows
    bool hero = false, peek = false, inLevel = false;   // Santa beside the list; the page is out of the way; over a paused level
    std::string boxTag;
};

inline float RowHeight(const View& v, int i) { return v.rows[size_t(i)].kind == View::Row::Head ? kHeadH : kRowH; }
// Where row i stands; nothing (w = 0) while it does not show.
inline Box RowBox(const View& v, int i) {
    if (i < v.top || i >= int(v.rows.size())) return {};
    float y = kListTop;
    for (int k = v.top; k < i; ++k) y += RowHeight(v, k);
    if (y + RowHeight(v, i) > kListTop + kListH) return {};
    if (v.rows[size_t(i)].kind == View::Row::Head && i + 1 < int(v.rows.size()) && y + kHeadH + RowHeight(v, i + 1) > kListTop + kListH) return {};   // no name at the end without a row under it
    return In(350, y, v.hero ? 690.f : 1018.f, RowHeight(v, i) - 4.f);
}
inline int LastTop(const View& v) {   // the furthest the list goes
    float h = 0;
    int i = int(v.rows.size());
    while (i > 0 && h + RowHeight(v, i - 1) <= kListH) h += RowHeight(v, --i);
    return i;
}
inline bool Pickable(const View& v, int i) { return i >= 0 && i < int(v.rows.size()) && v.rows[size_t(i)].kind != View::Row::Head; }
inline int FirstRow(const View& v) { for (int i = 0; i < int(v.rows.size()); ++i) if (Pickable(v, i)) return i; return -1; }
inline void Reveal(View& v, int i) {   // moves the list as little as it takes; a section's name comes along with its first row
    if (i < 0 || i >= int(v.rows.size())) return;
    const int from = i > 0 && !Pickable(v, i - 1) ? i - 1 : i;
    if (from < v.top) v.top = from;
    while (v.top < i && RowBox(v, i).w <= 0.f) ++v.top;
}
// The part of a row that sets it, by what it is.
inline Box ValueBox(const View& v, int i) {
    const Box b = RowBox(v, i);
    const auto& r = v.rows[size_t(i)];
    const float most = b.w * 0.6f, n = float(r.names.size());
    const float w = r.kind == View::Row::Switch ? 78.f : r.kind == View::Row::Swatches ? float(r.colours.size()) * 42.f + 8.f : r.kind == View::Row::Pills ? (n * 150.f < most ? n * 150.f : most) : r.kind == View::Row::Press ? 200.f : v.hero ? 330.f : 450.f;
    return { b.x + b.w - 12.f - w, b.y + 5.f, w, b.h - 10.f };
}
constexpr float kRailWords = 96.f;   // a slider's number stands behind it
inline Box RailBox(const View& v, int i) { const Box b = ValueBox(v, i); return { b.x, b.y, b.w - kRailWords, b.h }; }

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
    if (v.screen == kSettings) {
        for (int i = 0; i < int(v.cats.size()); ++i) if (CatBox(i).Has(x, y)) return kCat0 + i;
        for (int i = v.top; i < int(v.rows.size()); ++i) {
            const Box b = RowBox(v, i);
            if (b.w <= 0.f) break;
            if (!b.Has(x, y)) continue;
            if (!Pickable(v, i)) return kNobody;
            const auto& r = v.rows[size_t(i)];
            const Box k = ValueBox(v, i);
            if (r.kind == View::Row::Pills) { for (int n = 0; n < int(r.names.size()); ++n) if (Part(k, int(r.names.size()), n).Has(x, y)) part = n; }
            else if (r.kind == View::Row::Swatches) { part = -1; for (int n = 0; n < int(r.colours.size()); ++n) if (Part(k, int(r.colours.size()), n).Has(x, y)) part = n; }
            else if (r.kind == View::Row::Step) part = k.Has(x, y) ? (x < k.x + k.w * 0.5f ? 0 : 1) : -1;
            else if (r.kind == View::Row::Rail) part = Box{ k.x - 14.f, b.y, k.w - kRailWords + 28.f, b.h }.Has(x, y) ? 0 : -1;
            else part = 0;
            return kRow0 + i;
        }
        return kFootBackBox.Has(x, y) ? kFootBack : kNobody;
    }
    if (v.screen != kGo) return kNobody;
    for (int i = 0; i < kChoiceRows; ++i) if (ChoiceBox(i).Has(x, y)) {
        const int n = int(v.choice[i].name.size());
        for (int k = 0; k < n; ++k) if (Part(ChoiceBox(i), n, k).Has(x, y)) part = k;
        return kChoice0 + i;
    }
    if (kLookBox.Has(x, y)) { part = Part(kLookBox, 2, 0).Has(x, y) ? 0 : 1; return kLook; }
    if (kAnimBox.Has(x, y)) { for (int k = 0; k < 3; ++k) if (Part(kAnimBox, 3, k).Has(x, y)) part = k; return kAnim; }
    if (kCamBox.Has(x, y)) { for (int k = 0; k < 3; ++k) if (Part(kCamBox, 3, k).Has(x, y)) part = k; return kCam; }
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
    if (v.screen == kSettings) {
        const int cats = int(v.cats.size()), first = FirstRow(v);
        if (f >= kRow0 && Pickable(v, f - kRow0)) {
            if (dx) return f;   // changes it
            for (int i = f - kRow0 + dy; i >= 0 && i < int(v.rows.size()); i += dy) if (Pickable(v, i)) return kRow0 + i;
            return f;
        }
        if (f < kCat0 || f >= kCat0 + cats) return kCat0 + v.cat;
        if (dx) return dx > 0 && first >= 0 ? kRow0 + first : f;
        const int c = f - kCat0 + dy;
        return c < 0 || c >= cats ? f : kCat0 + c;
    }
    if (v.screen != kGo) return f;
    // His look, his animations, the camera, the four choices, then the row of Back, All original and Start.
    if (f == kStart || f == kOriginal || f == kBack) {
        if (dy < 0) return kChoice0 + kChoiceRows - 1;
        if (dy > 0) return f;
        return dx < 0 ? (f == kStart ? kOriginal : kBack) : f == kBack ? kOriginal : kStart;
    }
    if (dx) return f;
    if (f == kLook) return dy > 0 ? int(kAnim) : f;
    if (f == kAnim) return dy > 0 ? int(kCam) : int(kLook);
    if (f == kCam) return dy > 0 ? int(kChoice0) : int(kAnim);
    if (f >= kChoice0 && f < kChoice0 + kChoiceRows) {
        const int i = f - kChoice0 + dy;
        return i < 0 ? int(kCam) : i >= kChoiceRows ? int(kStart) : kChoice0 + i;
    }
    return kStart;
}

// Where the page stands on a screen of w x h.
struct Fit { float scale, x, y; };
inline Fit FitTo(float w, float h) { const float s = w / kW < h / kH ? w / kW : h / kH; return { s, (w - kW * s) * 0.5f, (h - kH * s) * 0.5f }; }

} // namespace scit::menu::front
