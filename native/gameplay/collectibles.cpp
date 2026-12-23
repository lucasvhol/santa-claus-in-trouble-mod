// See collectibles.hpp.
#include "gameplay/collectibles.hpp"
#include "core/config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/heroes.hpp"
#include "gameplay/looks.hpp"
#include "gameplay/random_chapter.hpp"
#include <windows.h>
#include <algorithm>
#include <cstring>
#include <unordered_map>

namespace scit::gameplay::collectibles {
namespace {
constexpr uint32_t kLevelTypes = 0x13A8;
struct Was { uint8_t* own; uint8_t* put; };
std::unordered_map<uint8_t*, Was> g_was;   // element -> the type the level gave it, and the one it has now
int g_set = 0, g_shown = -1;               // the setting, as far as it is in the level

int Variant(uint8_t* type) {
    float v = -1.f;
    return game::ReadF(type + game::kTypeMisc, v) && v >= 0.f && v < 3.f ? int(v) : -1;
}
// The game's three pieces of a family, by variant. False: not all there (Rosso's levels are not imported).
bool Types(int family, uint8_t* out[3]) {
    auto* lvl = static_cast<uint8_t*>(game::Level());
    void *first = nullptr, *last = nullptr;
    out[0] = out[1] = out[2] = nullptr;
    if (!lvl || !game::ReadPtr(lvl + kLevelTypes, first) || !game::ReadPtr(lvl + kLevelTypes + 4, last) || !first || last <= first) return false;
    const size_t n = std::min<size_t>(size_t(static_cast<uint8_t**>(last) - static_cast<uint8_t**>(first)), 9000);
    int best[3]{};
    const uint32_t step = uint32_t(looks::TypeStep());
    for (size_t i = 0; i < n; ++i) {
        void* t = nullptr;
        uint32_t id = 0, beh = 0;
        if (!game::ReadPtr(static_cast<uint8_t**>(first) + i, t) || !t || !game::ReadU32(static_cast<uint8_t*>(t) + game::kTypeId, id) || FamilyOf(id) != family ||
            !game::ReadU32(static_cast<uint8_t*>(t) + game::kTypeBehaviour, beh) || beh != game::kBehaviourPresent) continue;
        // Each kind may be there in several looks: the level's own first, then the usual one.
        const int fits = id - (id & 2047) == step ? 3 : id < 2048 ? 2 : 1;
        if (const int v = Variant(static_cast<uint8_t*>(t)); v >= 0 && fits > best[v]) { out[v] = static_cast<uint8_t*>(t); best[v] = fits; }
    }
    return out[0] && out[1] && out[2];
}
int Own() { return !heroes::RossoLevel() ? kPresents : random_chapter::CurrentHard() == 76 ? kEggs : kVegetables; }
}  // namespace

uint32_t IdOf(int family, int variant) {
    static constexpr uint32_t k[kFamilies][3] = { { 343, 344, 345 }, { 728, 730, 729 }, { 731, 733, 732 } };
    return k[std::clamp(family, 0, 2)][std::clamp(variant, 0, 2)];
}
int FamilyOf(uint32_t id) {
    if (id < 8192) id &= 2047;   // in another look (importer/looks.cpp)
    for (int f = 0; f < kFamilies; ++f) for (int v = 0; v < 3; ++v) if (IdOf(f, v) == id) return f;
    return -1;
}
int Now() { return g_shown >= 0 && game::LevelShown() ? g_shown : Own(); }

void Frame() {
    static double next = 0;
    if (!core::kDefinitive) return;
    if (!game::Level()) { g_was.clear(); g_shown = -1; return; }
    const int want = std::clamp(core::PluginMain::Instance().GetConfig().collectibles, 0, int(kFamilies));
    const double now = double(GetTickCount64()) * .001;
    if (want == g_set && now < next && g_shown >= 0) return;   // a restart puts new pieces there: looked at now and then
    next = now + 0.1;
    uint8_t* to[3]{};
    const bool swap = want > 0 && Types(want - 1, to);
    int changed = 0, seen = 0, kind = -1;
    game::ForEachElement([&](const game::Element& e) {
        if (e.behaviour != game::kBehaviourPresent) return true;
        uint32_t id = 0;
        if (!game::ReadU32(e.type + game::kTypeId, id) || FamilyOf(id) < 0) return true;
        ++seen;
        auto it = g_was.find(e.elem);
        if (it == g_was.end() || it->second.put != e.type) it = g_was.insert_or_assign(e.elem, Was{ e.type, e.type }).first;   // as the level made it
        Was& w = it->second;
        const int v = Variant(w.own);
        uint8_t* put = swap && v >= 0 ? to[v] : w.own;
        if (put != e.type) { game::WriteU32(e.elem + game::kElemType, uint32_t(reinterpret_cast<uintptr_t>(put))); w.put = put; ++changed; }
        if (kind < 0 && game::ReadU32(put + game::kTypeId, id)) kind = FamilyOf(id);
        return true;
    });
    g_set = want;
    g_shown = seen ? kind : Own();
    if (changed) {
        static const char* const name[] = { "presents", "vegetables", "Easter eggs" };
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "items", "%d of %d things to collect are %s now", changed, seen, name[std::clamp(g_shown, 0, 2)]);
    }
}
}  // namespace scit::gameplay::collectibles
