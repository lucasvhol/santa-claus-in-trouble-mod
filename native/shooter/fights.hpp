#pragma once
// v112 Fights. Creatures that stand together when a level begins are a fight. Nothing is locked: he can walk past. When the
// last of them falls he is paid for it: ammunition of the kinds he is shortest of, and a little armour while he has less
// than half (v113: it was full most of the time). Worked out from where they stand, so it is the same in the originals, the
// Blizzard levels and the mod's own chapters. Pure (tested).
#include "shooter/shooter_math.hpp"

#include <cmath>
#include <vector>

namespace scit::shooter::fights {
constexpr float kNear = 10.f, kNearUp = 4.f;   // m from one to the next
constexpr int kFew = 3;                        // fewer are no fight
constexpr int kArmour = 10, kArmourBig = 20, kBig = 5;   // a fight of kBig or more pays the second
constexpr int kArmourTo = 50;                  // fights fill it no further than this

struct Foe { const void* elem = nullptr; math::V3 at; };
struct Fight { int all = 0, left = 0; math::V3 at; };   // at: the middle of it
struct Level {
    std::vector<Foe> foes;
    std::vector<int> of;       // each one's fight, -1: stands alone
    std::vector<Fight> list;
    int won = 0;
};

inline Level Make(const std::vector<Foe>& foes) {
    Level l;
    l.foes = foes;
    l.of.assign(foes.size(), -1);
    std::vector<char> seen(foes.size(), 0);
    for (size_t i = 0; i < foes.size(); ++i) {
        if (seen[i]) continue;
        std::vector<size_t> group{ i };
        seen[i] = 1;
        for (size_t k = 0; k < group.size(); ++k)
            for (size_t j = 0; j < foes.size(); ++j) {
                const math::V3 a = foes[group[k]].at, b = foes[j].at;
                if (seen[j] || std::hypot(a.x - b.x, a.z - b.z) > kNear || std::fabs(a.y - b.y) > kNearUp) continue;
                seen[j] = 1;
                group.push_back(j);
            }
        if (int(group.size()) < kFew) continue;
        Fight f;
        f.all = f.left = int(group.size());
        for (const size_t g : group) {
            l.of[g] = int(l.list.size());
            f.at = math::Add(f.at, math::Mul(foes[g].at, 1.f / float(group.size())));
        }
        l.list.push_back(f);
    }
    return l;
}

// One is down. The fight that ends with it, or null. Each counts once: one that comes back later is no part of it any more.
inline const Fight* Down(Level& l, const void* elem) {
    for (size_t i = 0; i < l.foes.size(); ++i) {
        if (l.foes[i].elem != elem || !elem) continue;
        l.foes[i].elem = nullptr;
        if (l.of[i] < 0) return nullptr;
        Fight& f = l.list[size_t(l.of[i])];
        if (--f.left > 0) return nullptr;
        ++l.won;
        return &f;
    }
    return nullptr;
}

struct Pay { math::Dropped box[2]; int armour = 0; };
// `half`: Nightmare, as with what a single one leaves.
inline Pay PayFor(const Fight& f, math::Kit kit, int armour, bool half) {
    Pay p;
    for (auto& b : p.box) {   // the emptiest kind, then the emptiest beside it
        b = math::Drop(kit, 0.f, 0.f, true);
        if (b.kind == math::Ammo::None) break;
        kit.ammo[int(b.kind)] = math::kAmmoMost[int(b.kind)];
        if (f.all >= 6) b.count = b.count * 3 / 2;
        if (half) b.count = std::max(1, b.count / 2);
    }
    const int pays = f.all >= kBig ? kArmourBig : kArmour;
    p.armour = std::clamp(kArmourTo - armour, 0, half ? pays / 2 : pays);
    return p;
}
} // namespace scit::shooter::fights
