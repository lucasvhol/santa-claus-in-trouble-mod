#pragma once
// The Definitive edition's own screens in the full frame: Settings (the others are in definitive_flow.hpp). The overlay draws them whole
// (overlay/overlay_front_definitive.inc) and menu/definitive_front.inc handles their keys, pad and mouse; the game's own menu waits behind,
// switched off. Everything here is plain data and arithmetic, on a page of 1920 x 1080 that is scaled to the screen.
#include "menu/together.hpp"
#include <string>
#include <vector>

namespace scit::menu::book {

struct Box { float x, y, w, h; bool Has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
constexpr float kW = 1920.f, kH = 1080.f;
constexpr Box kPanel{ 180.f, 60.f, 1560.f, 960.f };
constexpr float kBorder = 82.f;
constexpr Box In(float x, float y, float w, float h) { return { kPanel.x + kBorder + x, kPanel.y + kBorder + y, w, h }; }   // inside the frame: 1396 x 796

// What can have the focus.
enum Id { kNobody = -1, kCat0 = 0, kBack = 50, kCards = 60, kHero = 61, kVersion = 62, kVersion2 = 63, kRow0 = 100 };
enum Page { kList, kHeroPage, kCardPage };   // the list alone; the hero's square beside it; the three pictures above it

constexpr Box CatBox(int i) { return In(24, 82.f + 78.f * float(i), 296, 66); }
constexpr Box kBackBox = In(24, 664, 296, 66);
constexpr Box kStory = In(350, 636, 1018, 94);
// Characters: the square with who is played, and the versions below it. With both of them in it there are two lines of those, each with a name before it.
constexpr Box HeroBox(bool both) { return In(350, 82, 420, both ? 366.f : 424.f); }
constexpr Box VersionBox(bool both, int i) { return both ? In(350, 464.f + 64.f * float(i), 420, 52) : In(350, 522, 420, 56); }
constexpr float kVersionName = 92.f;
constexpr Box VersionPills(bool both, int i) { const Box b = VersionBox(both, i); return both ? Box{ b.x + kVersionName, b.y, b.w - kVersionName, b.h } : b; }
constexpr float kFoot = 58.f;   // the hero's name below him, a picture's below it
constexpr Box CardBox(int i, int count) { const float w = (1018.f - 20.f * float(count - 1)) / float(count); return In(350.f + (w + 20.f) * float(i), 84, w, 262); }
constexpr Box kHints = In(28, 746, 760, 40), kBoard = In(800, 746, 568, 40);
constexpr float kHeadH = 46.f, kRowH = 56.f, kLead = 6.f;   // a section's name (a little further from the row above it), a row

constexpr Box Part(const Box& b, int count, int i) { const float w = (b.w - 8.f) / float(count); return { b.x + 4.f + w * float(i), b.y + 4.f, w, b.h - 8.f }; }

// What the other screens show (definitive_flow.hpp).
struct Flow {
    struct Game { std::string name, line; int set = 0, scene = 0, seed = 0, done = 0, total = 0; bool day = false; };
    std::vector<Game> game;
    bool logos = false;                // every game's title is there: they show. All of them or none
    struct Chapter { std::string name; int done = 0, total = 0; };
    std::vector<Chapter> chapter;
    int chosen = 0;
    struct Level { std::string name, line; int number = 1, medals = 0, scene = 0, seed = 0; bool day = false; };   // medals: 1 finished, 2 everything found, 4 fast
    std::vector<Level> level;
    int kind = 0;                      // what lies about there: 0 presents, 1 vegetables, 2 eggs
    std::string meaning[3];            // what the medals stand for
    struct Choice { std::string name; std::vector<std::string> option, line; int now = 0; };
    std::vector<Choice> choice;
    Level card;                        // the level that is about to be played, or is paused
    std::vector<std::string> say;      // the box of words, a line for each choice
    int sayNow = -1;                   // and the one that is on
    std::string hint;
    struct Old { std::string name, year, text, button; bool done = false, off = false; };
    std::vector<Old> old;
    std::string intro;
    int percent = -1;                  // how far the old game is, while it is made ready
    bool closing = false;              // it is: the game has to start again
    std::string button[5], setup;      // the pause menu
    std::string setupTitle = "Your Setup", setupDo = "Change";
    bool off[5]{};
    struct Fact { std::string label, value; int icon = -1; };   // icon: 0-2 the three kinds of kind, 3 the clock
    std::vector<Fact> fact;
    struct Stop { std::string name; int items = 0; bool here = false; };   // the checkpoints one can go to; focus: the one chosen
    std::vector<Stop> stop;
    int top = 0;               // the first that shows
};

struct View {
    bool open = false;
    int screen = 0;                    // 0 Settings, else one of definitive_flow.hpp
    Flow flow;
    together::View team;               // Play Together
    int focus = kNobody, part = -1;    // part: the option under the pointer
    bool pad = false, inLevel = false, peek = false;   // peek: out of the way, for a look at the paused level
    bool garden = false;               // Rosso's frame
    std::string title;
    std::vector<std::string> cats;
    int cat = 0, page = kList, top = 0;   // top: the first row that shows
    struct Row {
        enum Kind { Head, Switch, Pills, Step, Rail, Press, Info, Dots } kind = Info;
        std::string label, value;
        std::vector<std::string> names;
        std::vector<unsigned> colours;   // 0: the rainbow
        int now = -1;
        float at = 0.f, normal = -1.f;
    };
    std::vector<Row> rows;
    int card = 0;                      // Graphics: which of the pictures is on
    std::vector<std::string> cards;
    std::vector<int> cardLook;         // which look each one shows (0 Classic, 1 HD, 2 Deluxe)
    std::string hero;                  // Characters: who is played
    bool heroes = true;                // there is more than one of them
    struct Versions { std::string name; int who = 0, now = 0; std::vector<std::string> names; };   // who: the portrait's number
    std::vector<Versions> version;     // one line, or two with both in the square
    bool Both() const { return version.size() > 1; }
    std::string boxTitle, boxTag, box;
    bool counts = true;                // the line about the leaderboards
    std::string board;
};

constexpr Box ListBox(int page) { return page == kHeroPage ? In(800, 80, 568, 548) : page == kCardPage ? In(350, 362, 1018, 266) : In(350, 80, 1018, 548); }
constexpr Box ScrollBox(int page) { const Box b = ListBox(page); return { b.x + b.w + 14.f, b.y, 9.f, b.h }; }

inline bool IsHead(const View& v, int i) { return v.rows[size_t(i)].kind == View::Row::Head; }
inline bool Pickable(const View& v, int i) { return i >= 0 && i < int(v.rows.size()) && !IsHead(v, i); }
inline float RowHeight(const View& v, int i) { return IsHead(v, i) ? kHeadH + (i > v.top ? kLead : 0.f) : kRowH; }
// Where row i stands; nothing (w = 0) while it does not show.
inline Box RowBox(const View& v, int i) {
    if (i < v.top || i >= int(v.rows.size())) return {};
    const Box list = ListBox(v.page);
    float y = list.y;
    for (int k = v.top; k < i; ++k) y += RowHeight(v, k);
    const float bottom = list.y + list.h, gap = kRowH - 52.f;   // (the last row needs no gap below it)
    if (y + RowHeight(v, i) - gap > bottom) return {};
    if (IsHead(v, i)) {
        if (i + 1 < int(v.rows.size()) && y + RowHeight(v, i) + kRowH - gap > bottom) return {};   // no name at the end without a row under it
        const float lead = i > v.top ? kLead : 0.f;
        return { list.x, y + lead, list.w, 38.f };
    }
    return { list.x, y, list.w, 52.f };
}
inline int LastTop(const View& v) {   // the furthest the list goes
    View t;
    t.page = v.page;
    t.rows = v.rows;
    const int n = int(v.rows.size());
    for (t.top = 0; t.top < n; ++t.top) if (RowBox(t, n - 1).w > 0.f) break;
    return n ? t.top : 0;
}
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
    const float n = float(r.names.size());
    using R = View::Row;
    bool longWord = false;
    for (const auto& s : r.names) longWord = longWord || s.size() > 10;
    const float each = v.page == kHeroPage ? (n < 3.f ? 140.f : 124.f) : n > 4.f ? 132.f : longWord ? 160.f : 140.f;
    const float w = r.kind == R::Switch ? 78.f : r.kind == R::Dots ? float(r.colours.size()) * (r.colours.size() > 6 ? 40.f : 58.f) + 8.f : r.kind == R::Pills ? n * each : r.kind == R::Press ? 140.f : v.page == kHeroPage ? 372.f : 420.f;
    return { b.x + b.w - 12.f - w, b.y + 4.f, w, 44.f };
}
constexpr float kRailWords = 96.f;   // a slider's number stands behind it
inline Box RailBox(const View& v, int i) { const Box b = ValueBox(v, i); return { b.x, b.y, b.w - kRailWords, b.h }; }

// The item at a point of the page, and which part of it.
inline int At(const View& v, float x, float y, int& part) {
    part = -1;
    for (int i = 0; i < int(v.cats.size()); ++i) if (CatBox(i).Has(x, y)) return kCat0 + i;
    if (!v.pad && kBackBox.Has(x, y)) return kBack;
    if (v.page == kHeroPage) {
        const Box h = HeroBox(v.Both());
        if (h.Has(x, y)) { part = x < h.x + h.w * 0.5f ? 0 : 1; return v.heroes ? int(kHero) : int(kNobody); }
        for (int l = 0; l < int(v.version.size()); ++l) if (VersionBox(v.Both(), l).Has(x, y)) {
            const int n = int(v.version[size_t(l)].names.size());
            for (int k = 0; k < n; ++k) if (Part(VersionPills(v.Both(), l), n, k).Has(x, y)) part = k;
            return kVersion + l;
        }
    }
    if (v.page == kCardPage) for (int i = 0; i < int(v.cards.size()); ++i) if (CardBox(i, int(v.cards.size())).Has(x, y)) { part = i; return kCards; }
    for (int i = v.top; i < int(v.rows.size()); ++i) {
        const Box b = RowBox(v, i);
        if (b.w <= 0.f) break;
        if (!b.Has(x, y)) continue;
        if (!Pickable(v, i)) return kNobody;
        const auto& r = v.rows[size_t(i)];
        const Box k = ValueBox(v, i);
        const int n = int(r.kind == View::Row::Dots ? r.colours.size() : r.names.size());
        if (r.kind == View::Row::Pills || r.kind == View::Row::Dots) { for (int o = 0; o < n; ++o) if (Part(k, n, o).Has(x, y)) part = o; }
        else if (r.kind == View::Row::Step) part = k.Has(x, y) ? (x < k.x + k.w * 0.5f ? 0 : 1) : -1;
        else if (r.kind == View::Row::Rail) part = Box{ k.x - 14.f, b.y, k.w - kRailWords + 28.f, b.h }.Has(x, y) ? 0 : -1;
        else part = 0;
        return kRow0 + i;
    }
    return kNobody;
}

// The first thing beside the sections.
inline int FirstItem(const View& v) {
    if (v.page == kHeroPage) return v.heroes ? kHero : kVersion;
    if (v.page == kCardPage) return kCards;
    const int r = FirstRow(v);
    return r < 0 ? int(kNobody) : kRow0 + r;
}
// One step of the arrows, the d-pad or the stick. Left and right on a setting change it and do not move: the same item comes back.
inline int Step(const View& v, int f, int dx, int dy) {
    const int cats = int(v.cats.size()), first = FirstRow(v);
    if (f >= kRow0 && Pickable(v, f - kRow0)) {
        if (dx) return f;
        for (int i = f - kRow0 + dy; i >= 0 && i < int(v.rows.size()); i += dy) if (Pickable(v, i)) return kRow0 + i;
        return dy < 0 && v.page == kHeroPage ? int(v.Both() ? kVersion2 : kVersion) : dy < 0 && v.page == kCardPage ? int(kCards) : f;
    }
    if (f == kHero || f == kVersion || f == kVersion2 || f == kCards) {
        if (dx) return f;
        if (f == kHero) return dy > 0 ? int(kVersion) : f;
        if (f == kVersion && dy > 0 && v.Both()) return kVersion2;
        if (dy > 0) return first < 0 ? f : kRow0 + first;
        return f == kVersion2 ? int(kVersion) : f == kVersion && v.heroes ? int(kHero) : f;
    }
    if (f == kBack) return dx > 0 ? (FirstItem(v) < 0 ? f : FirstItem(v)) : dy < 0 && cats ? kCat0 + cats - 1 : f;
    if (f < kCat0 || f >= kCat0 + cats) return kCat0 + v.cat;
    if (dx) return dx > 0 && FirstItem(v) >= 0 ? FirstItem(v) : f;
    const int c = f - kCat0 + dy;
    return c < 0 ? f : c < cats ? kCat0 + c : v.pad ? f : int(kBack);
}

// Where the page stands on a screen of w x h.
struct Fit { float scale, x, y; };
inline Fit FitTo(float w, float h) { const float s = w / kW < h / kH ? w / kW : h / kH; return { s, (w - kW * s) * 0.5f, (h - kH * s) * 0.5f }; }

} // namespace scit::menu::book
