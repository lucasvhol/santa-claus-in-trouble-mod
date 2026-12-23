// See draw_reach.hpp.
#include "rendering/draw_reach.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <unordered_map>

namespace scit::rendering::draw_reach {
namespace {

using backdrop::plan::Column;

template <class... A> void Log(const char* fmt, A... a) {
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "reach", fmt, a...);
}

constexpr uint32_t kRvaReach = 0x2301D;       // mulss xmm0, [1.02]: the far plane x this is how far a piece's middle may be
constexpr uint32_t kRvaReachWas = 0x69517C - 0x400000;
constexpr uint32_t kRvaNodeReach = 0x55DF8;   // addss xmm0, [20]: the far plane + this, for each mesh
constexpr uint32_t kRvaNodeReachWas = 0x6951FC - 0x400000;
constexpr uint32_t kRvaDetail = 0x36A4E;      // jbe: no coarse model, or nearer than its distance: the fine one
constexpr uint32_t kLevelColumns = 0x1CC3C0;  // vector of columns: +0x08 x, +0x0C z (ints), +0x10 box min, +0x1C box max

// The largest pieces reach 29 m from their middle: 120 m + 60 m leaves nothing out that is not wholly behind the far plane.
const float g_reach = 1.5f, g_nodeReach = 60.f;
bool g_far = false;

std::vector<Column> g_columns;
size_t g_mark = SIZE_MAX;        // a widened column in the game's list, to see that the list was made again
int g_markX = 0, g_markZ = 0;
float g_markSum = 0.f;
bool g_said = false;

bool Write(void* at, const void* bytes, size_t n) {
    DWORD old = 0;
    if (!VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(at, bytes, n);
    VirtualProtect(at, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, n);
    return true;
}
// F3 0F 58/59 05 [address]: an instruction that takes a number of the game's, given one of ours.
bool Operand(uint32_t rva, uint8_t op, uint32_t wasRva, const float* now) {
    uint8_t* p = game::Rva<uint8_t>(rva);
    const uint32_t was = uint32_t(reinterpret_cast<uintptr_t>(game::Rva<uint8_t>(wasRva)));
    if (p[0] != 0xF3 || p[1] != 0x0F || p[2] != op || p[3] != 0x05 || memcmp(p + 4, &was, 4) != 0) return false;
    const uint32_t to = uint32_t(reinterpret_cast<uintptr_t>(now));
    return Write(p + 4, &to, 4);
}

bool Box(uint8_t* column, float box[6]) {
    bool ok = true;
    for (int k = 0; k < 6; ++k) ok = ok && game::ReadF(column + 0x10 + k * 4, box[k]);
    return ok;
}
float Sum(const float box[6]) { return box[0] + 2.f * box[1] + 4.f * box[2] + 8.f * box[3] + 16.f * box[4] + 32.f * box[5]; }
uint64_t Key(int x, int z) { return uint64_t(uint32_t(x)) << 32 | uint32_t(z); }

} // namespace

void Install() {
    if (!game::Ready()) return;
    const bool a = Operand(kRvaReach, 0x59, kRvaReachWas, &g_reach);
    const bool b = Operand(kRvaNodeReach, 0x58, kRvaNodeReachWas, &g_nodeReach);
    g_far = a && b;
    uint8_t* jump = game::Rva<uint8_t>(kRvaDetail);
    bool c = jump[0] == 0x76 && jump[1] == 0x2B;
    const uint8_t always = 0xEB;
    c = c && Write(jump, &always, 1);
    diagnostics::Logger::Instance().Log(g_far && c ? diagnostics::LogLevel::Info : diagnostics::LogLevel::Warn, "reach",
        "pieces are drawn till the fog has closed over them: %s; creatures keep their fine model: %s", g_far ? "yes" : "no, the game's code differs", c ? "yes" : "no, the game's code differs");
}

bool Far() { return g_far; }

void Level(std::vector<Column> columns) {
    g_columns = std::move(columns);
    g_mark = SIZE_MAX;
    g_said = false;
}

void Frame() {
    if (g_columns.empty()) return;
    auto* world = static_cast<uint8_t*>(game::World());
    void *level = nullptr, *begin = nullptr, *end = nullptr;
    if (!world || !game::ReadPtr(world + game::kWorldLevel, level) || !level) return;
    if (!game::ReadPtr(static_cast<uint8_t*>(level) + kLevelColumns, begin) || !game::ReadPtr(static_cast<uint8_t*>(level) + kLevelColumns + 4, end)) return;
    if (!begin || end <= begin) return;
    uint8_t** list = static_cast<uint8_t**>(begin);
    const size_t count = size_t(static_cast<uint8_t**>(end) - list);
    if (count > 20000) return;
    const auto place = [](uint8_t* c, int& x, int& z) {
        int32_t v[2]{};
        for (int i = 0; i < 2; ++i) {
            void* raw = nullptr;
            if (!game::ReadPtr(c + 8 + i * 4, raw)) return false;
            v[i] = int32_t(reinterpret_cast<uintptr_t>(raw));
        }
        x = v[0]; z = v[1];
        return true;
    };
    // The game makes the list again whenever a piece is added: then all of it once more.
    if (g_mark < count) {
        void* c = nullptr;
        int x = 0, z = 0;
        float box[6];
        if (game::ReadPtr(list + g_mark, c) && c && place(static_cast<uint8_t*>(c), x, z) && x == g_markX && z == g_markZ && Box(static_cast<uint8_t*>(c), box) && Sum(box) == g_markSum) return;
    }
    g_mark = SIZE_MAX;
    std::unordered_map<uint64_t, const Column*> at;
    for (const Column& c : g_columns) at.emplace(Key(c.x, c.z), &c);
    int widened = 0;
    for (size_t i = 0; i < count; ++i) {
        void* raw = nullptr;
        int x = 0, z = 0;
        if (!game::ReadPtr(list + i, raw) || !raw || !place(static_cast<uint8_t*>(raw), x, z)) continue;
        const auto found = at.find(Key(x, z));
        if (found == at.end()) continue;
        float box[6];
        if (!Box(static_cast<uint8_t*>(raw), box) || !backdrop::plan::Widen(*found->second, box)) continue;
        memcpy(static_cast<uint8_t*>(raw) + 0x10, box, sizeof box);
        if (g_mark == SIZE_MAX) { g_mark = i; g_markX = x; g_markZ = z; g_markSum = Sum(box); }
        ++widened;
    }
    if (!g_said) {
        g_said = true;
        Log("%d of the level's %zu columns made as large as what stands in them (%zu in the plan)", widened, count, g_columns.size());
    }
    if (!widened) g_columns.clear();   // another level's plan: nothing to look for each picture
}

} // namespace scit::rendering::draw_reach
