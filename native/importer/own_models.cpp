#include "importer/own_models.hpp"
#include "importer/own_maker.hpp"
#include "importer/own_toys.hpp"
#include "importer/texture.hpp"
#include "random/own_pieces.hpp"
#include "random/pak_index.hpp"
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <vector>

namespace scit::importer {
using namespace own;
namespace {
// One picture for everything: stripes in the left three quarters (once around the cane, repeating along it), snow in the right one.
constexpr int kSide = 512;
Picture Candy() {
    Picture p;
    p.w = p.h = kSide;
    p.px.resize(size_t(kSide) * kSide * 4);
    for (int y = 0; y < kSide; ++y) for (int x = 0; x < kSide; ++x) {
        const float u = (float(x) + 0.5f) / kSide, v = (float(y) + 0.5f) / kSide, g = Grain(x, y) - 0.5f;
        float c[3];
        if (u > 0.79f) {
            for (int k = 0; k < 3; ++k) c[k] = (k == 0 ? 226.f : k == 1 ? 234.f : 246.f) + 14.f * g;
        } else {
            const float around = (u - kStripesFrom) / (kStripesTo - kStripesFrom);
            float s = 2.f * v + around;   // two turns of the stripe in one picture
            s -= std::floor(s);
            // A broad red stripe, white, one thin red line, white.
            constexpr float e = 0.012f;
            const float red = std::max(Soft(0.f, e * 2, s) - Soft(0.46f - e, 0.46f + e, s), Soft(0.69f - e, 0.69f + e, s) - Soft(0.77f - e, 0.77f + e, s));
            const float middle = 1.f - std::fabs(s - 0.23f) / 0.23f;   // the red is deeper in its middle, as boiled sugar is
            const float wr[3] = { 246.f, 241.f, 232.f }, rr[3] = { 206.f - 26.f * std::max(0.f, middle), 26.f, 34.f };
            for (int k = 0; k < 3; ++k) c[k] = wr[k] + (rr[k] - wr[k]) * red + 10.f * g;
        }
        uint8_t* q = p.At(x, y);
        for (int k = 0; k < 3; ++k) q[k] = uint8_t(std::clamp(c[k], 0.f, 255.f));
        q[3] = 255;
    }
    return p;
}

// The glass of the baubles: five columns of colour, each lighter above and dark along the middle, as a mirror of snow and sky is.
constexpr int kGlass = 256;
Picture Glass() {
    static const float kColours[5][3] = { { 214, 26, 34 }, { 238, 178, 46 }, { 46, 98, 206 }, { 255, 236, 176 }, { 246, 190, 58 } };   // red, gold, blue, the light, the star
    Picture p;
    p.w = p.h = kGlass;
    p.px.resize(size_t(kGlass) * kGlass * 4);
    for (int y = 0; y < kGlass; ++y) for (int x = 0; x < kGlass; ++x) {
        const int c = std::min(4, x * 5 / kGlass);
        const float v = (float(y) + 0.5f) / kGlass;   // 0 the top
        float light = c >= 3 ? 1.f - 0.18f * v : 0.72f + 0.42f * std::exp(-std::pow((v - 0.22f) / 0.13f, 2.f)) - 0.30f * std::exp(-std::pow((v - 0.56f) / 0.10f, 2.f)) + 0.22f * Soft(0.62f, 0.95f, v);
        const float white = c >= 3 ? 0.f : 0.45f * std::exp(-std::pow((v - 0.20f) / 0.07f, 2.f));
        uint8_t* q = p.At(x, y);
        for (int k = 0; k < 3; ++k) q[k] = uint8_t(std::clamp(kColours[c][k] * light + 255.f * white, 0.f, 255.f));
        q[3] = 255;
    }
    return p;
}

// A cut trunk with its rings on top and snow round the edge, long enough that its foot stays in the mist while it goes up. The game's own
// (tree.crf) is open at the top: a second piece lies there, which would not come along. Its bark and rings are the game's pictures.
std::string Trunk() {
    constexpr int kAround = 24;
    constexpr float kRadius = 2.1f, kRepeat = 8.f;   // the bark repeats every 8 m, as in a stacked trunk of the originals
    constexpr int kPieces = 5;   // 40 m: down into the valley, also when it stands high (SC_Trunk, what he can touch, is the upper 16 m)
    const auto wide = [](int k) { return kRadius * (0.985f + 0.03f * std::sin(float(k % kAround) * 2.1f) * std::cos(float(k % kAround) * 0.7f)); };
    const auto edge = [&](int k, float grow) { const float a = 2 * kPi * float(k) / kAround; return V3{ std::cos(a) * wide(k) * grow, 0.f, std::sin(a) * wide(k) * grow }; };
    Maker bark, top, snow;
    bark.part.texture = "tree_giant_01";
    top.part.texture = "tree_giant_cut_01";
    for (int half = 0; half < 2; ++half) for (int j = 0; j < kPieces; ++j) {   // the picture goes half around, twice
        const int first = int(bark.part.v.size());
        for (int r = 0; r <= 1; ++r) for (int k = 0; k <= kAround / 2; ++k) {
            const float y = -kRepeat * float(j + r);
            ModelVertex q;
            q.p = edge(half * kAround / 2 + k, 1.f - 0.004f * y);
            q.n = Unit(q.p);
            q.p.y = y;
            q.u = 0.016f + 0.666f * float(k) / float(kAround / 2);
            q.v = float(r);
            bark.part.v.push_back(q);
        }
        const uint32_t row = kAround / 2 + 1;
        for (uint32_t k = 0; k + 1 < row; ++k) { const uint32_t a = uint32_t(first) + k; bark.Tri(a, a + 1, a + row); bark.Tri(a + 1, a + 1 + row, a + row); }
    }
    for (int k = -1; k < kAround; ++k) {
        ModelVertex q;
        q.p = k < 0 ? V3{} : edge(k, 1.f);
        q.n = { 0, 1, 0 };
        q.u = 0.5f + 0.48f * q.p.x / kRadius;
        q.v = 0.5f - 0.48f * q.p.z / kRadius;
        top.part.v.push_back(q);
    }
    for (uint32_t k = 0; k < kAround; ++k) top.Tri(0, 1 + k, 1 + (k + 1) % kAround);
    // The snow: from the wood up over the rim and hanging down outside, longer here and there.
    constexpr int kFine = 2 * kAround;
    const auto turn = [](int k) { return 2 * kPi * float(k % kFine) / kFine; };
    for (int k = 0; k < kFine; ++k) {
        const float a = turn(k), hang = 0.26f + 0.16f * std::sin(3 * a + 0.4f) + 0.13f * std::sin(7 * a) + 0.07f * std::sin(11 * a + 1.f), in = 0.81f + 0.05f * std::sin(5 * a + 2.f);
        const V3 e = Mul(Add(edge(k / 2, 1.f), edge((k + 1) / 2, 1.f)), 0.5f), out = Unit(e);
        const struct { float grow, y, side, up; } ring[6] = { { in, 0.004f, -0.4f, 0.9f }, { in + 0.07f, 0.06f, 0.f, 1.f }, { 1.f, 0.055f, 0.5f, 0.85f }, { 1.05f, -0.05f, 1.f, 0.2f }, { 1.05f, -0.7f * hang, 1.f, 0.f },
                                                              { 1.01f, -hang, 0.8f, -0.4f } };
        for (int j = 0; j < 6; ++j) {
            ModelVertex q;
            q.p = Mul(e, ring[j].grow);
            q.p.y = ring[j].y;
            q.n = Unit({ out.x * ring[j].side, ring[j].up, out.z * ring[j].side });
            q.u = kSnowFrom + (kSnowTo - kSnowFrom) * float(j) / 5.f;
            q.v = 0.1f + 0.8f * std::fabs(float(k) / kAround - 1.f);
            snow.part.v.push_back(q);
        }
    }
    for (uint32_t k = 0; k < kFine; ++k) for (uint32_t j = 0; j < 5; ++j) {
        const uint32_t a = k * 6 + j, b = (k + 1) % kFine * 6 + j;
        snow.Tri(a, b, a + 1);
        snow.Tri(b, b + 1, a + 1);
    }
    return bark.File({ std::move(top.part), std::move(snow.part) });
}

bool ReadFileAt(const std::wstring& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), {});
    return true;
}
bool WriteFileAt(const std::wstring& path, const std::string& data) {
    const std::wstring tmp = path + L".tmp";
    bool ok = false;
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        ok = f && f.write(data.data(), std::streamsize(data.size()));
    }
    if (ok && MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    DeleteFileW(tmp.c_str());
    return false;
}
std::wstring Wide(const std::string& s) { std::wstring w(s.begin(), s.end()); std::replace(w.begin(), w.end(), L'/', L'\\'); return w; }
constexpr const wchar_t* kStamp = L"assets\\sc_pieces.txt";
const char* const kNames[] = { "assets/sc_stakes_a.crf", "assets/sc_stakes_b.crf", "assets/sc_stakes_c.crf", "assets/sc_cane.crf", "assets/sc_cane_tall.crf", "assets/sc_trunk.crf", "assets/sc_bauble_a.crf", "assets/sc_bauble_b.crf",
                               "assets/sc_bauble_c.crf", "assets/sc_light.crf", "assets/sc_star.crf", "textures/sc_candy_c.dds", "textures/sc_candy_x.dds", "textures/sc_glass_c.dds", "textures/sc_glass_x.dds",
                               "assets/sc_toadstool.crf", "assets/sc_toadstool_tall.crf", "assets/sc_toadstool_high.crf", "assets/sc_toadstools.crf", "assets/sc_plank.crf", "assets/sc_floe.crf",
                               "assets/sc_log.crf", "assets/sc_log_roll.caf", "assets/sc_log_big.crf", "assets/sc_log_big_roll.caf", "assets/sc_block_a.crf", "assets/sc_block_b.crf",
                               "assets/sc_block_c.crf", "assets/sc_block_d.crf", "assets/sc_gift_a.crf", "assets/sc_gift_b.crf", "assets/sc_gift_c.crf", "assets/sc_drum.crf", "assets/sc_jack.crf",
                               "assets/sc_jack_case.crf", "assets/sc_nutcracker.crf", "assets/sc_airship.crf", "assets/sc_tower.crf", "assets/sc_keep.crf", "assets/sc_castle_wall.crf",
                               "assets/sc_parapet.crf", "assets/sc_snowfort.crf", "assets/sc_candle.crf", "assets/sc_candle_tall.crf", "assets/sc_garland_way.crf", "assets/sc_wreath.crf",
                               "assets/sc_garland_bow.crf", "assets/sc_sleigh.crf", "textures/sc_toys_c.dds", "textures/sc_toys_x.dds", "assets/sc_float_a.crf", "assets/sc_float_b.crf",
                               "assets/sc_float_c.crf", "assets/sc_mountain_a.crf", "assets/sc_mountain_b.crf", "assets/sc_icicle.crf", "assets/sc_icicles.crf", "assets/sc_ice_arch.crf", "assets/sc_house.crf",
                               "assets/sc_clock_tower.crf", "assets/sc_windmill.crf", "assets/sc_sails.crf", "assets/sc_carousel.crf", "assets/sc_carousel_pole.crf", "assets/sc_lighthouse.crf", "assets/sc_beacon.crf",
                               "assets/sc_star_float.crf", "assets/sc_wagon_a.crf", "assets/sc_wagon_b.crf", "assets/sc_engine.crf", "assets/sc_viaduct.crf", "assets/sc_belfry.crf", "assets/sc_bell.crf",
                               "assets/sc_ferris.crf", "assets/sc_ferris_frame.crf", "assets/sc_factory.crf", "assets/sc_frame.crf", "assets/sc_lantern.crf", "assets/sc_vane.crf", "assets/sc_vane_pole.crf", "assets/sc_crystals.crf" };
struct List { const char* name; const char* const& block; };
const List kLists[] = { { "settings/physics.txt", random::own::kPhysics }, { "settings/elements.txt", random::own::kElements } };   // elements last: they name the bodies
constexpr const char* kRosso = "// Rosso Rabbit in Trouble";      // importer/rosso.cpp writes this line before his pieces
std::string Bare(std::string s) { while (!s.empty() && isspace(uint8_t(s.back()))) s.pop_back(); return s; }
} // namespace

std::map<std::string, std::string> OwnPieceFiles() {
    std::map<std::string, std::string> out;
    {   // five stakes, sucked to a point: the tall one in the middle, the others leaning out over the reach of 1.6 m
        Maker m;
        m.Stake(0.04f, -0.03f, 40, 3, 2.35f, 0.17f);
        m.Stake(0.34f, 0.10f, 12, 24, 1.80f, 0.14f);
        m.Stake(-0.12f, 0.36f, 104, 29, 1.55f, 0.13f);
        m.Stake(-0.36f, -0.06f, 192, 25, 1.90f, 0.14f);
        m.Stake(0.10f, -0.36f, 284, 30, 1.60f, 0.13f);
        m.Mound(0, 0, 0.95f, 0.26f, 3);
        out["assets/sc_stakes_a.crf"] = m.File();
    }
    {   // three stakes round a cane that still has its hook
        Maker m;
        m.Hook(-0.10f, 0.05f, 205, 2.05f, 0.14f, 0.34f, 205, 12, 0.10f);
        m.Stake(0.30f, 0.20f, 35, 20, 2.10f, 0.15f);
        m.Stake(0.12f, -0.34f, 300, 28, 1.65f, 0.13f);
        m.Stake(-0.34f, 0.36f, 132, 27, 1.70f, 0.13f);
        m.Mound(0, 0, 0.95f, 0.26f, 11);
        out["assets/sc_stakes_b.crf"] = m.File();
    }
    {   // the ones that come up out of the snow: upright, longer below, no mound of their own
        Maker m;
        m.Stake(0, 0, 0, 0, 2.30f, 0.17f, 1.2f);
        m.Stake(0.52f, 0.16f, 17, 7, 1.85f, 0.14f, 1.2f);
        m.Stake(-0.16f, 0.52f, 107, 7, 1.70f, 0.14f, 1.2f);
        m.Stake(-0.52f, -0.16f, 197, 7, 1.85f, 0.14f, 1.2f);
        m.Stake(0.16f, -0.52f, 287, 7, 1.70f, 0.14f, 1.2f);
        out["assets/sc_stakes_c.crf"] = m.File();
    }
    {   // the big one beside the way: 9.4 m to the top of its hook, which hangs over to +x
        Maker m;
        m.Hook(0, 0, 0, 9.4f, 0.46f, 1.75f, 200, 16);
        m.Mound(0, 0, 1.7f, 0.55f, 5);
        out["assets/sc_cane.crf"] = m.File();
    }
    {   // the same for the wood beside the way: a long stem down into the mist instead of the mound
        Maker m;
        m.Hook(0, 0, 0, 9.4f, 0.46f, 1.75f, 200, 14, 0.f, 13.f);
        out["assets/sc_cane_tall.crf"] = m.File();
    }
    out["assets/sc_trunk.crf"] = Trunk();
    for (int i = 0; i < 3; ++i) {   // baubles, 1.3 m, with the small gold cap they hang by
        Maker m;
        m.part.texture = "glass";
        m.Ball({ 0, 0, 0 }, 0.65f, i, 14, 10);
        m.Ball({ 0, 0.68f, 0 }, 0.16f, 1, 8, 4);
        out[std::string("assets/sc_bauble_") + char('a' + i) + ".crf"] = m.File();
    }
    {
        Maker m;
        m.part.texture = "glass";
        m.Ball({ 0, 0, 0 }, 0.24f, 3, 8, 6);
        out["assets/sc_light.crf"] = m.File();
    }
    {
        Maker m;
        m.part.texture = "glass";
        m.Star(2.6f, 1.05f, 0.55f);
        out["assets/sc_star.crf"] = m.File();
    }
    const Picture glass = Glass();
    out["textures/sc_glass_c.dds"] = EncodeDds(glass);
    out["textures/sc_glass_x.dds"] = EncodeDds(Shine(glass, 0.55f));
    const Picture candy = Candy();
    out["textures/sc_candy_c.dds"] = EncodeDds(candy);
    out["textures/sc_candy_x.dds"] = EncodeDds(Shine(candy, 0.30f));
    ToyFiles(out);
    return out;
}

bool EnsureOwnPieces(const std::wstring& gameDir, std::string& note) {
    const std::wstring bin = gameDir + L"\\bin_win32\\";
    random::PakIndex pak;
    if (!pak.Open(gameDir + L"\\data_win32.pak")) { note = "data_win32.pak can't be read"; return false; }
    for (const wchar_t* d : { L"", L"assets", L"textures", L"settings" }) CreateDirectoryW((bin + d).c_str(), nullptr);
    const std::string stamp = "version " + std::to_string(random::own::kVersion) + "\n";
    std::string have;
    bool all = ReadFileAt(bin + kStamp, have) && have == stamp;
    for (const char* n : kNames) all = all && GetFileAttributesW((bin + Wide(n)).c_str()) != INVALID_FILE_ATTRIBUTES;
    if (!all) {
        for (auto& [name, data] : OwnPieceFiles()) if (!WriteFileAt(bin + Wide(name), data)) { note = name + " can't be written"; RemoveOwnPieces(gameDir); return false; }
        if (!WriteFileAt(bin + kStamp, stamp)) { note = "bin_win32 can't be written"; RemoveOwnPieces(gameDir); return false; }
        note = "models made";
    }
    for (const List& l : kLists) {
        std::string game, loose;
        if (!pak.Read(l.name, game)) { note = std::string(l.name) + " is not in data_win32.pak"; RemoveOwnPieces(gameDir); return false; }
        const std::wstring path = bin + Wide(l.name);
        const bool there = ReadFileAt(path, loose);
        // Rosso's lines stay (the two lists have his together: elements.txt has the mark, physics.txt starts as the game's does). Without
        // him the list is the game's own, whatever an older copy of it said.
        const bool more = there && (loose.find(kRosso) != std::string::npos || Bare(random::own::Without(loose)).size() > Bare(game).size() + 200);
        const std::string want = random::own::With(more ? loose : game, l.block);
        if (there && loose == want) continue;
        if (!WriteFileAt(path, want)) { note = std::string(l.name) + " can't be written"; RemoveOwnPieces(gameDir); return false; }
        note += (note.empty() ? "" : ", ") + std::string(l.name) + " written";
    }
    if (note.empty()) note = "up to date";
    return true;
}

void RemoveOwnPieces(const std::wstring& gameDir) {
    const std::wstring bin = gameDir + L"\\bin_win32\\";
    bool any = GetFileAttributesW((bin + kStamp).c_str()) != INVALID_FILE_ATTRIBUTES;
    for (const char* n : kNames) any = any || GetFileAttributesW((bin + Wide(n)).c_str()) != INVALID_FILE_ATTRIBUTES;
    for (const List& l : kLists) { std::string s; any = any || (ReadFileAt(bin + Wide(l.name), s) && random::own::Without(s) != s); }
    if (!any) return;
    random::PakIndex pak;
    const bool open = pak.Open(gameDir + L"\\data_win32.pak");
    // The lists first: a piece whose model is gone would stop the game.
    for (int i = 1; i >= 0; --i) {
        const List& l = kLists[i];
        std::string game, loose;
        const std::wstring path = bin + Wide(l.name);
        if (!ReadFileAt(path, loose)) continue;
        const std::string rest = random::own::Without(loose);
        if (rest == loose) continue;
        if (open && pak.Read(l.name, game) && Bare(rest) == Bare(game)) DeleteFileW(path.c_str());
        else WriteFileAt(path, rest);
    }
    for (const char* n : kNames) DeleteFileW((bin + Wide(n)).c_str());
    DeleteFileW((bin + kStamp).c_str());
}
} // namespace scit::importer
