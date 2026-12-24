#pragma once
// The way into a level: Which Levels, Chapter and level, Before You Go; and Settings, Play Together and the pause menu. The overlay draws these screens whole (overlay/overlay_front.inc) and
// menu/front.inc handles their keys, pad and mouse; the game's own menu waits behind, switched off. Everything here is plain data and
// arithmetic, on a page of 1920 x 1080 that is scaled to the screen.
#include "menu/together.hpp"
#include <algorithm>
#include <string>
#include <vector>

namespace scit::menu::front {

struct Box { float x, y, w, h; bool Has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
constexpr float kW = 1920.f, kH = 1080.f;
constexpr Box kPanel{ 180.f, 60.f, 1560.f, 960.f };
constexpr float kBorder = 82.f;
constexpr Box In(float x, float y, float w, float h) { return { kPanel.x + kBorder + x, kPanel.y + kBorder + y, w, h }; }   // inside the frame: 1396 x 796

enum Screen { kNone, kSets, kLevels, kGo, kSettings, kPause, kTogether };   // kTogether: together.hpp has its places and its own numbers for the focus
constexpr int kSetMost = 9, kGroupMost = 3, kChapterMost = 7, kLevelMost = 4, kChoiceRows = 4;
// What can have the focus.
enum Id { kNobody = -1, kSet0 = 0, kChapter0 = 100, kLevel0 = 200, kChoice0 = 300, kGraphics = 310, kBack = 311, kOriginal = 312, kStart = 313, kCam = 315, kFootBack = 320, kOrder = 321, kPause0 = 330, kHow = 340, kCat0 = 400, kRow0 = 500 };

constexpr Box ChapterBox(int count, int i) { return count > 6 ? In(24, 82.f + 61.5f * float(i), 376, 54) : count > 5 ? In(24, 82.f + 72.f * float(i), 376, 62) : In(24, 82.f + 86.f * float(i), 376, 72); }
constexpr Box LevelBox(int i) { return In(424, 82.f + 130.f * float(i), 944, 116); }
constexpr Box kOrderHead = In(24, 372, 376, 40), kOrderBox = In(24, 416, 376, 54);   // Classic Mode: one by one, or all in a row
constexpr Box kLegend = In(24, 524, 376, 200), kStory = In(424, 612, 944, 112);
constexpr Box kHero = In(28, 78, 440, 432), kGraphicsBox = In(138, 520, 330, 48), kCamBox = In(138, 576, 330, 48), kCard = In(28, 634, 440, 76);
constexpr float kFoot = 56.f;   // the hero's name below him
constexpr Box ChoiceBox(int i) { return In(676, 78.f + 96.f * float(i), 692, 82); }
constexpr Box ChoiceLabel(int i) { return In(500, 78.f + 96.f * float(i), 176, 82); }
constexpr Box kAbout = In(500, 470, 868, 230);
constexpr Box kBackBox = In(28, 722, 190, 66), kOriginalBox = In(234, 722, 234, 66), kStartBox = In(1068, 718, 300, 72);
constexpr Box kHints = In(28, 748, 620, 36), kFootBackBox = In(1178, 738, 190, 50), kFootBoard = In(660, 748, 496, 36), kGoBoard = In(506, 722, 540, 64);

// The pause menu has a smaller page, so that the level stays in sight.
constexpr Box kPausePanel{ 330.f, 110.f, 1260.f, 860.f };
constexpr Box InPause(float x, float y, float w, float h) { return { kPausePanel.x + kBorder + x, kPausePanel.y + kBorder + y, w, h }; }   // 1096 x 696
constexpr const Box& PanelOf(int screen) { return screen == kPause ? kPausePanel : kPanel; }
enum PauseButton { kResume, kCheckpoint, kRestart, kPauseSettings, kLeave, kPauseButtons };
constexpr Box PauseBox(int i) { return InPause(24, 84.f + 84.f * float(i), 420, 70); }
constexpr Box kPauseCard = InPause(476, 84, 596, 116), kHowBox = InPause(476, 456, 596, 146), kPauseHints = InPause(24, 640, 560, 36), kPauseBoard = InPause(600, 640, 472, 36);
constexpr Box PauseRow(int i) { return InPause(476, 212.f + 57.f * float(i), 596, 53); }
constexpr Box Part(const Box& b, int count, int i) { const float w = (b.w - 8.f) / float(count); return { b.x + 4.f + w * float(i), b.y + 4.f, w, b.h - 8.f }; }

// Settings: the categories on the left, one list on the right with a box of words below it. The list shows whole rows and moves by rows.
constexpr int kCatMost = 9;
constexpr Box CatBox(int i) { return In(24, 82.f + 72.f * float(i), 296, 62); }
constexpr Box kSetStory = In(350, 612, 1018, 112), kSetHero = In(1060, 82, 308, 516), kScrollBar = In(1378, 82, 9, 514);
constexpr float kListTop = 78.f, kListH = 524.f, kHeadH = 48.f, kRowH = 58.f;
// A page that begins with cards has its rows a little closer together, and all of them show.
constexpr Box kCardStory = In(350, 640, 1018, 88);
// Blizzard: the weapon as it is set, beside a narrower list; its crosshair stands there too.
enum Beside { kNothing, kWeaponBeside, kCrossBeside };
constexpr Box kShow = In(930, 82, 438, 255);
constexpr float kCardsH = 294.f, kCardsList = 558.f, kCardsHead = 44.f, kCardsRow = 54.f, kCardGap = 18.f, kCardFoot = 70.f;

struct View {
    int screen = kNone, focus = kNobody, part = -1;   // part: the option under the pointer
    bool pad = false;
    std::string title;
    struct Set { std::string name, line, wait; int scene = 0, seed = 0, done = 0, total = 0; bool day = false; int group = 0; } set[kSetMost];
    int sets = 0;                      // how many of them are installed
    std::string group[kGroupMost];
    struct Chapter { std::string name; int done = 0, total = 0; } chapter[kChapterMost];
    struct Level { std::string name, line; int scene = 0, seed = 0, number = 0, medals = 0; bool day = false, here = true; } level[kLevelMost];
    int chapters = 0, levels = 0, chosen = 0;
    int order = -1;                    // Classic Mode: 0 one by one, 1 all in a row; -1: no such choice
    std::string limit;                 // the time for the fourth medal, "Under 1:45"
    std::string boxTitle, box, more;   // the box of words; more: what is still to win
    struct Choice { std::string label; std::vector<std::string> name, line; int now = 0; } choice[kChoiceRows];
    struct Line { std::string text; bool on; };
    std::vector<Line> about;           // the choice looked at, an option a line; empty: box
    struct Side { std::string label; std::vector<std::string> name; int now = 0; } side[2];   // under him: kGraphics and kCam
    std::string hero = "Santa", all = "All Original";
    bool fps = false;                  // Blizzard: the fourth medal is for Hard, and a weapon or a crosshair can stand in a picture's place
    int who = 0;
    Level card;
    std::string cardLine, start = "Start";
    std::string board, boardWhy;       // the leaderboards: whether scores count, and what is in the way
    bool boardOk = false;
    bool startOff = false;
    // Settings
    struct Row { enum Kind { Head, Switch, Pills, Step, Rail, Press, Info, Swatches, Cards } kind = Info; std::string label, value; std::vector<std::string> names; std::vector<unsigned> colours; /* 0: rainbow */ int now = -1; float at = 0.f, normal = -1.f; };
    std::vector<std::string> cats;
    std::vector<Row> rows;
    int cat = 0, top = 0;              // top: the first row that shows
    bool heroBeside = false, peek = false, inLevel = false;   // Santa beside the list; the page is out of the way; over a paused level
    std::string boxTag, besideName;
    int beside = 0;                    // Beside
    // The pause menu
    struct Fact { std::string label, value, note; bool won = false; } fact[4];   // in the medals' order
    struct Colour { int found = 0, total = 0; } colour[3];                       // the presents: purple, yellow, coloured
    std::string button[kPauseButtons], how[2], hint;
    bool off[kPauseButtons]{};
    std::string howTitle = "How You Play", howDo = "Change";
    // Playing together
    together::View team;
    std::string mate;                  // the friend's name while they are there: a sign on the way into a level
    int mateDye = 1;                   // and the colour they are in
};

// Which levels: the sets stand in groups, each under its name; five of a group are three and two. What is installed fills the page.
struct SetPlaces { Box box[kSetMost]{}, head[kGroupMost]{}; int row[kSetMost]{}; };
inline SetPlaces PlaceSets(const View& v) {
    SetPlaces p;
    int in[kGroupMost]{}, groups = 0, rows = 0;
    for (int i = 0; i < v.sets; ++i) ++in[v.set[i].group];
    for (int n : in) if (n) { ++groups; rows += n > 3 ? 2 : 1; }
    if (!rows) return p;
    constexpr float top = 70.f, most = 656.f, gap = 14.f, wide = 1340.f;
    const float name = groups > 1 ? 40.f : 0.f;
    const float h = std::min(rows == 1 ? 300.f : 220.f, (most - name * float(groups) - gap * float(rows - 1)) / float(rows));
    float y = top + (rows == 1 ? 90.f : std::max(0.f, (most - name * float(groups) - gap * float(rows - 1) - h * float(rows)) * 0.3f));
    int i = 0, row = 0;
    for (int g = 0; g < kGroupMost; ++g) {
        if (!in[g]) continue;
        if (name > 0.f) { p.head[g] = In(28, y, wide, name - 6.f); y += name; }
        for (int left = in[g]; left > 0;) {
            const int n = in[g] > 3 && left == in[g] ? 3 : std::min(left, 3);
            const float w = (wide - 16.f * float(n - 1)) / float(n);
            for (int k = 0; k < n; ++k, ++i) { p.box[i] = In(28.f + (w + 16.f) * float(k), y, w, h); p.row[i] = row; }
            left -= n;
            ++row;
            y += h + gap;
        }
    }
    return p;
}

inline bool HasCards(const View& v) { return !v.rows.empty() && v.rows[0].kind == View::Row::Cards; }
inline float ListH(const View& v) { return HasCards(v) ? kCardsList : kListH; }
inline const Box& StoryBox(const View& v) { return HasCards(v) ? kCardStory : kSetStory; }
inline float RowHeight(const View& v, int i) {
    const auto kind = v.rows[size_t(i)].kind;
    return kind == View::Row::Cards ? kCardsH : HasCards(v) ? (kind == View::Row::Head ? kCardsHead : kCardsRow) : kind == View::Row::Head ? kHeadH : kRowH;
}
// Where row i stands; nothing (w = 0) while it does not show.
inline Box RowBox(const View& v, int i) {
    if (i < v.top || i >= int(v.rows.size())) return {};
    float y = kListTop;
    for (int k = v.top; k < i; ++k) y += RowHeight(v, k);
    if (y + RowHeight(v, i) > kListTop + ListH(v)) return {};
    if (v.rows[size_t(i)].kind == View::Row::Head && i + 1 < int(v.rows.size()) && y + RowHeight(v, i) + RowHeight(v, i + 1) > kListTop + ListH(v)) return {};   // no name at the end without a row under it
    return In(350, y, v.heroBeside ? 690.f : v.beside ? 560.f : 1018.f, RowHeight(v, i) - 4.f);
}
inline int LastTop(const View& v) {   // the furthest the list goes
    float h = 0;
    int i = int(v.rows.size());
    while (i > 0 && h + RowHeight(v, i - 1) <= ListH(v)) h += RowHeight(v, --i);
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
    if (r.kind == View::Row::Cards) return b;
    const float most = b.w * 0.6f, n = float(r.names.size());
    const float w = r.kind == View::Row::Switch ? 78.f : r.kind == View::Row::Swatches ? float(r.colours.size()) * 42.f + 8.f : r.kind == View::Row::Pills ? (n * 150.f < most ? n * 150.f : most) : r.kind == View::Row::Press ? 200.f : v.heroBeside ? 330.f : v.beside ? 270.f : 450.f;
    return { b.x + b.w - 12.f - w, b.y + 5.f, w, b.h - 10.f };
}
inline Box CardBox(const View& v, int i, int n) {   // the pictures of a row of cards
    const Box b = RowBox(v, i);
    const float w = (b.w - kCardGap) * 0.5f;
    return { b.x + (w + kCardGap) * float(n), b.y + 4.f, w, b.h - 6.f };
}
constexpr float kRailWords = 96.f;   // a slider's number stands behind it
inline Box RailBox(const View& v, int i) { const Box b = ValueBox(v, i); return { b.x, b.y, b.w - kRailWords, b.h }; }

// The item at a point of the page, and which part of it.
inline int At(const View& v, float x, float y, int& part) {
    part = -1;
    if (v.screen == kTogether) return together::At(v.team, x, y, part);
    if (v.screen == kSets) {
        const SetPlaces p = PlaceSets(v);
        for (int i = 0; i < v.sets; ++i) if (p.box[i].Has(x, y)) return kSet0 + i;
        return kFootBackBox.Has(x, y) ? kFootBack : kNobody;
    }
    if (v.screen == kLevels) {
        for (int i = 0; i < v.chapters; ++i) if (ChapterBox(v.chapters, i).Has(x, y)) return kChapter0 + i;
        for (int i = 0; i < v.levels; ++i) if (LevelBox(i).Has(x, y)) return kLevel0 + i;
        if (v.order >= 0 && kOrderBox.Has(x, y)) { part = Part(kOrderBox, 2, 0).Has(x, y) ? 0 : 1; return kOrder; }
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
            else if (r.kind == View::Row::Cards) { for (int n = 0; n < 2; ++n) if (CardBox(v, i, n).Has(x, y)) part = n; }
            else if (r.kind == View::Row::Swatches) { part = -1; for (int n = 0; n < int(r.colours.size()); ++n) if (Part(k, int(r.colours.size()), n).Has(x, y)) part = n; }
            else if (r.kind == View::Row::Step) part = k.Has(x, y) ? (x < k.x + k.w * 0.5f ? 0 : 1) : -1;
            else if (r.kind == View::Row::Rail) part = Box{ k.x - 14.f, b.y, k.w - kRailWords + 28.f, b.h }.Has(x, y) ? 0 : -1;
            else part = 0;
            return kRow0 + i;
        }
        return kFootBackBox.Has(x, y) ? kFootBack : kNobody;
    }
    if (v.screen == kPause) {
        for (int i = 0; i < kPauseButtons; ++i) if (PauseBox(i).Has(x, y)) return kPause0 + i;
        return kHowBox.Has(x, y) ? kHow : kNobody;
    }
    if (v.screen != kGo) return kNobody;
    for (int i = 0; i < kChoiceRows; ++i) if (ChoiceBox(i).Has(x, y)) {
        const int n = int(v.choice[i].name.size());
        for (int k = 0; k < n; ++k) if (Part(ChoiceBox(i), n, k).Has(x, y)) part = k;
        return kChoice0 + i;
    }
    for (int i = 0; i < 2; ++i) if (const Box& b = i ? kCamBox : kGraphicsBox; b.Has(x, y)) {
        for (int n = int(v.side[i].name.size()), k = 0; k < n; ++k) if (Part(b, n, k).Has(x, y)) part = k;
        return i ? kCam : kGraphics;
    }
    return kBackBox.Has(x, y) ? int(kBack) : kOriginalBox.Has(x, y) ? int(kOriginal) : kStartBox.Has(x, y) ? int(kStart) : int(kNobody);
}

// One step of the arrows, the d-pad or the stick. Left and right on a choice (and on his look) change it and do not move: the same item comes back.
inline int Step(const View& v, int f, int dx, int dy) {
    if (v.screen == kTogether) return together::Step(v.team, f, dx, dy);
    if (v.screen == kSets) {
        if (f < kSet0 || f >= kSet0 + v.sets) return kSet0;
        const SetPlaces p = PlaceSets(v);
        const int at = f - kSet0;
        if (dx) { const int to = at + dx; return to >= 0 && to < v.sets && p.row[to] == p.row[at] ? kSet0 + to : f; }
        int best = at;   // the one in the next row that stands closest above or below
        float off = 0.f;
        for (int i = 0; i < v.sets; ++i) {
            if (p.row[i] != p.row[at] + dy) continue;
            const float mid = p.box[at].x + p.box[at].w * 0.5f, d = std::max(p.box[i].x - mid, mid - p.box[i].x - p.box[i].w);
            if (best == at || d < off) { best = i; off = d; }
        }
        return kSet0 + best;
    }
    if (v.screen == kLevels) {
        if (f >= kLevel0 && f < kLevel0 + v.levels) {
            if (dx) return dx < 0 ? kChapter0 + v.chosen : f;
            const int l = f - kLevel0 + dy;
            return l < 0 || l >= v.levels ? f : kLevel0 + l;
        }
        if (f == kOrder) return dy < 0 ? kChapter0 + v.chapters - 1 : f;   // left and right change it
        if (f < kChapter0 || f >= kChapter0 + v.chapters) return v.levels ? int(kLevel0) : kChapter0 + v.chosen;
        if (dx) return dx > 0 && v.levels ? int(kLevel0) : f;
        const int c = f - kChapter0 + dy;
        return c >= v.chapters && v.order >= 0 ? int(kOrder) : c < 0 || c >= v.chapters ? f : kChapter0 + c;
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
    if (v.screen == kPause) {
        if (f == kHow) return dx < 0 ? int(kPause0) + int(kPauseSettings) : dy < 0 ? int(kPause0) : f;
        if (f < kPause0 || f >= kPause0 + kPauseButtons) return kPause0;
        if (dx) return dx > 0 ? int(kHow) : f;
        for (int i = f - kPause0 + dy; i >= 0 && i < kPauseButtons; i += dy) if (!v.off[i]) return kPause0 + i;
        return f;
    }
    if (v.screen != kGo) return f;
    // Graphics, the camera, the four choices, then the row of Back, All original and Start.
    if (f == kStart || f == kOriginal || f == kBack) {
        if (dy < 0) return kChoice0 + kChoiceRows - 1;
        if (dy > 0) return f;
        return dx < 0 ? (f == kStart ? kOriginal : kBack) : f == kBack ? kOriginal : kStart;
    }
    if (dx) return f;
    if (f == kGraphics) return dy > 0 ? int(kCam) : f;
    if (f == kCam) return dy > 0 ? int(kChoice0) : int(kGraphics);
    if (f >= kChoice0 && f < kChoice0 + kChoiceRows) {
        const int i = f - kChoice0 + dy;
        return i < 0 ? int(kCam) : i >= kChoiceRows ? int(kStart) : kChoice0 + i;
    }
    return kStart;
}

// Where the weapon is drawn: beside Settings' list, or in Santa's frame on Before You Go.
inline Box WeaponPlace(const View& v) { return v.screen == kGo ? Box{ kHero.x + 3.f, kHero.y + kHero.h - kFoot - 254.f, kHero.w - 6.f, 254.f } : kShow; }

// Where the page stands on a screen of w x h.
struct Fit { float scale, x, y; };
inline Fit FitTo(float w, float h) { const float s = w / kW < h / kH ? w / kW : h / kH; return { s, (w - kW * s) * 0.5f, (h - kH * s) * 0.5f }; }

} // namespace scit::menu::front
