#pragma once
// Play Together: the co-op page of every edition, in the frame of its other screens (front.hpp, definitive_flow.hpp). Two places side by side, how
// the two of them play, and one button that says what comes next. The overlay draws it (overlay/overlay_together.inc), menu/together.inc fills it
// and does what its items do. Plain data and arithmetic, on the page of 1920 x 1080 the other screens have.
#include <string>
#include <vector>

namespace scit::menu::together {

struct Box { float x, y, w, h; bool Has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
constexpr Box In(float x, float y, float w, float h) { return { 262.f + x, 142.f + y, w, h }; }   // inside the frame: 1396 x 796

constexpr int kRules = 6;
// What can have the focus (numbers of its own: the screens round it have theirs below 600).
enum Id { kNobody = -1, kLook = 600, kOpen = 601, kStyle = 602, kRule0 = 603, kBack = 610, kLeave = 611, kGo = 612 };

struct View {
    struct Seat {
        std::string name, line, tag;   // tag: the golden sign over them ("You Lead")
        int who = -1, dye = -1;        // rendering/portraits.hpp; -1: nobody yet, their place is dark; dye -1: in your own colour
        bool here = false;
    } seat[2];
    int link = 0;                      // between the two: 0 nobody there, 1 on the way, 2 together
    std::string look;                  // the row below you: the colour of the suit, or who you play as
    std::vector<unsigned> colours;     // 0: the rainbow
    std::vector<std::string> looks;
    int lookNow = 0;
    bool openShows = false, open = false;   // Friends Can Join
    std::vector<std::string> style, styleLine;
    int styleNow = 0;
    bool mine = true;                  // these are my choices; else the friend leads and they are theirs
    std::string head, headTag;         // over the rules; on the right: whose they are
    struct Rule { std::string label; std::vector<std::string> names; int now = 0; } rule[kRules];   // no names: on or off
    int ruleCount = kRules;            // Blizzard has four (they stand a little further apart)
    bool rules = false;                // they are in force
    std::string both, own;             // what counts for both, and what stays each player's own
    std::string boxTitle, boxTag, box, more;
    std::string board, boardWhy;       // the line between the buttons
    int dot = 0;                       // its light: 0 grey, 1 orange, 2 green
    std::string go;
    bool goOff = false, goOn = true, leaveShows = false;   // goOn: it leads on to something (an arrow stands before it)
};

inline float SeatH(const View& v) { return v.openShows ? 386.f : 444.f; }
constexpr float kFoot = 82.f;          // the name and a line below them
inline Box SeatBox(const View& v, int i) { return In(28.f + 332.f * float(i), 78, 316, SeatH(v)); }
inline Box LookBox(const View& v) { return In(28, 90.f + SeatH(v), 648, 50); }
constexpr Box kOpenBox = In(28, 534, 648, 50);
constexpr Box kStyleBox = In(708, 78, 660, 82), kRulesBox = In(708, 174, 660, 338), kSharedBox = In(708, 526, 660, 58), kStory = In(28, 598, 1340, 108);
inline float RuleStep(const View& v) { return v.ruleCount < 5 ? 70.f : 48.f; }
inline Box RuleBox(const View& v, int i) { return In(716, 218.f + RuleStep(v) * float(i), 644, RuleStep(v) - 2.f); }
constexpr Box kBackBox = In(28, 722, 190, 66), kLeaveBox = In(234, 722, 316, 66), kGoBox = In(968, 718, 400, 72), kBoard = In(566, 722, 386, 64);
constexpr Box Part(const Box& b, int count, int i) { const float w = (b.w - 8.f) / float(count); return { b.x + 4.f + w * float(i), b.y + 4.f, w, b.h - 8.f }; }
// The part of a row that sets it.
inline Box LookValue(const View& v) { const Box b = LookBox(v); const float w = v.colours.empty() ? 420.f : float(v.colours.size()) * 44.f + 8.f; return { b.x + b.w - 10.f - w, b.y + 3.f, w, b.h - 6.f }; }
inline Box RuleValue(const View& v, int i) { const Box b = RuleBox(v, i); const float w = v.rule[i].names.empty() ? 78.f : 400.f; return { b.x + b.w - 10.f - w, b.y + b.h * 0.5f - 21.f, w, 42.f }; }

inline bool RulesReach(const View& v) { return v.rules; }   // (they can be looked at when the friend leads too: what they do is told below)
inline int First(const View& v) { return v.goOff ? int(kLook) : int(kGo); }
inline bool Has(const View& v, int f) {
    return f == kLook || f == kStyle || f == kBack || (f == kOpen && v.openShows) || (f >= kRule0 && f < kRule0 + v.ruleCount && RulesReach(v)) || (f == kLeave && v.leaveShows) || (f == kGo && !v.goOff);
}

inline int At(const View& v, float x, float y, int& part) {
    part = -1;
    const auto in = [&](const Box& b, int n) { for (int i = 0; i < n; ++i) if (Part(b, n, i).Has(x, y)) part = i; };
    if (LookBox(v).Has(x, y)) { in(LookValue(v), int(v.colours.empty() ? v.looks.size() : v.colours.size())); return kLook; }
    if (v.openShows && kOpenBox.Has(x, y)) { part = 0; return kOpen; }
    if (kStyleBox.Has(x, y)) { in(kStyleBox, int(v.style.size())); return kStyle; }
    if (RulesReach(v)) for (int i = 0; i < v.ruleCount; ++i) if (RuleBox(v, i).Has(x, y)) { if (v.rule[i].names.empty()) part = 0; else in(RuleValue(v, i), int(v.rule[i].names.size())); return kRule0 + i; }
    return kBackBox.Has(x, y) ? int(kBack) : v.leaveShows && kLeaveBox.Has(x, y) ? int(kLeave) : !v.goOff && kGoBox.Has(x, y) ? int(kGo) : int(kNobody);
}

// One step of the arrows, the d-pad or the stick. Up and down go down the left side, then the right one, then to the buttons; left and right change
// what has the focus (the same item comes back), or go from button to button.
inline int Step(const View& v, int f, int dx, int dy) {
    if (!Has(v, f)) return First(v);
    static constexpr int row[3] = { kBack, kLeave, kGo };
    for (int i = 0; i < 3; ++i) {
        if (f != row[i]) continue;
        if (dy < 0) return RulesReach(v) ? int(kRule0) + v.ruleCount - 1 : int(kStyle);
        for (int k = i + dx; dx && k >= 0 && k < 3; k += dx) if (Has(v, row[k])) return row[k];
        return f;
    }
    if (!dy) return f;
    for (int k = f + dy; k >= kLook && k < kRule0 + kRules; k += dy) if (Has(v, k)) return k;
    return dy < 0 ? f : v.goOff ? int(kBack) : int(kGo);
}

} // namespace scit::menu::together
