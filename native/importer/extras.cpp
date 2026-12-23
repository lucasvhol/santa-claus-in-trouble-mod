// The rest of the old games: Rosso's counters (his head and vegetables from his own interface) put into copies of the HD
// game's interface picture, and each game's music, decoded to plain sound.
#include "importer/importer.hpp"
#include "importer/old_formats.hpp"
#include "importer/texture.hpp"
#include "random/pak_index.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>

namespace scit::importer {
namespace {
template <class T> T At(const std::string& d, size_t p) { T v{}; if (p + sizeof v <= d.size()) memcpy(&v, d.data() + p, sizeof v); return v; }

// The HD game's own pictures: DXT5, the first level.
bool DecodeDxt5(const std::string& d, Picture& out) {
    if (d.size() < 128 || d.compare(84, 4, "DXT5")) return false;
    out.h = int(At<uint32_t>(d, 12)); out.w = int(At<uint32_t>(d, 16)); out.alpha = true;
    if (out.w < 4 || out.h < 4 || out.w > 8192 || out.h > 8192 || (out.w & 3) || (out.h & 3) || d.size() < 128 + size_t(out.w) * out.h) return false;
    out.px.assign(size_t(out.w) * out.h * 4, 0);
    size_t p = 128;
    for (int by = 0; by < out.h; by += 4) for (int bx = 0; bx < out.w; bx += 4, p += 16) {
        int a[8] = { uint8_t(d[p]), uint8_t(d[p + 1]) };
        if (a[0] > a[1]) for (int i = 1; i < 7; ++i) a[i + 1] = ((7 - i) * a[0] + i * a[1]) / 7;
        else { for (int i = 1; i < 5; ++i) a[i + 1] = ((5 - i) * a[0] + i * a[1]) / 5; a[6] = 0; a[7] = 255; }
        uint64_t ai = 0;
        memcpy(&ai, d.data() + p + 2, 6);
        const uint16_t q[2] = { At<uint16_t>(d, p + 8), At<uint16_t>(d, p + 10) };
        const uint32_t ci = At<uint32_t>(d, p + 12);
        int c[4][3];
        for (int i = 0; i < 2; ++i) { c[i][0] = (q[i] >> 11) * 255 / 31; c[i][1] = ((q[i] >> 5) & 63) * 255 / 63; c[i][2] = (q[i] & 31) * 255 / 31; }
        for (int k = 0; k < 3; ++k) { c[2][k] = (2 * c[0][k] + c[1][k]) / 3; c[3][k] = (c[0][k] + 2 * c[1][k]) / 3; }
        for (int i = 0; i < 16; ++i) {
            uint8_t* o = out.At(bx + (i & 3), by + (i >> 2));
            for (int k = 0; k < 3; ++k) o[k] = uint8_t(c[(ci >> (2 * i)) & 3][k]);
            o[3] = uint8_t(a[(ai >> (3 * i)) & 7]);
        }
    }
    return true;
}

// `from` (a part of a picture: x0, y0, x1, y1) into the rectangle `to` of `sheet`, as large as fits, in its middle.
void Put(Picture& sheet, const int to[4], const Picture& icons, const int from[4]) {
    int a[4] = { from[2], from[3], from[0], from[1] };   // what is there of it
    for (int y = from[1]; y < from[3]; ++y) for (int x = from[0]; x < from[2]; ++x) if (icons.At(x, y)[3] > 24) {
        a[0] = std::min(a[0], x); a[1] = std::min(a[1], y); a[2] = std::max(a[2], x + 1); a[3] = std::max(a[3], y + 1);
    }
    if (a[2] <= a[0] || a[3] <= a[1]) return;
    for (int y = to[1]; y < to[3]; ++y) for (int x = to[0]; x < to[2]; ++x) memset(sheet.At(x, y), 0, 4);
    const float w = float(a[2] - a[0]), h = float(a[3] - a[1]), scale = std::min((to[2] - to[0] - 8) / w, (to[3] - to[1] - 8) / h);
    const float x0 = (to[0] + to[2] - w * scale) * 0.5f, y0 = (to[1] + to[3] - h * scale) * 0.5f;
    for (int y = std::max(to[1], int(y0)); y < std::min(to[3], int(y0 + h * scale) + 1); ++y)
        for (int x = std::max(to[0], int(x0)); x < std::min(to[2], int(x0 + w * scale) + 1); ++x) {
            const float u = std::clamp((x + 0.5f - x0) / scale + a[0] - 0.5f, float(a[0]), float(a[2] - 1)), v = std::clamp((y + 0.5f - y0) / scale + a[1] - 0.5f, float(a[1]), float(a[3] - 1));
            const int ix = std::min(int(u), a[2] - 2), iy = std::min(int(v), a[3] - 2);
            const float fx = u - ix, fy = v - iy;
            float sum[4]{};
            for (int k = 0; k < 4; ++k) {
                const uint8_t* p = icons.At(ix + (k & 1), iy + (k >> 1));
                const float g = ((k & 1) ? fx : 1 - fx) * ((k >> 1) ? fy : 1 - fy);
                for (int c = 0; c < 3; ++c) sum[c] += g * p[c] * p[3];
                sum[3] += g * p[3];
            }
            uint8_t* o = sheet.At(x, y);
            for (int c = 0; c < 3; ++c) o[c] = uint8_t(std::clamp(sum[3] > 0.f ? sum[c] / sum[3] : 0.f, 0.f, 255.f));
            o[3] = uint8_t(std::clamp(sum[3], 0.f, 255.f));
        }
}

bool Icons(const Sources& s, Files& out, const LogFn& log) {
    std::string sheet, icons, err;
    Picture hd, raw;
    if (!s.hd->Read("textures/ui/ui_main_dm_01.dds", sheet) || !(DecodeDxt5(sheet, hd) || DecodePicture(sheet, hd, err)) || hd.w != 2048 || hd.h != 2048) { log("counters: the HD game's interface picture can't be read " + err); return false; }
    if (!s.rosso->Read("maps/icons.dds", icons) || !DecodePicture(icons, raw, err)) { log("counters: Rosso's icons can't be read " + err); return false; }
    const Picture pic = Enhance(raw, 1);
    const int w = pic.w / 2, h = pic.h / 2;
    // The HD game's places for Santa and the presents A, B, C (native/overlay/game_skin.cpp).
    static const int head[4] = { 966, 210, 1166, 488 }, veg[3][4] = { { 902, 554, 1076, 734 }, { 888, 746, 1078, 884 }, { 886, 894, 1100, 1062 } };
    const int part[4][4] = { { 0, 0, w, h }, { 0, h, w, pic.h }, { w, 0, pic.w, h }, { w, h, pic.w, pic.h } };   // his head, carrot, turnip, cabbage
    Picture egg[3];
    const bool eggs = EggIcons(s, egg, log);
    static const int whole[4] = { 0, 0, 200, 200 };
    for (int kind = 1; kind <= (eggs ? 5 : 3); ++kind) {   // 1 the head, 2 the vegetables, 3 both, 4 the eggs, 5 the head and the eggs
        Picture p = hd;
        p.alpha = true;
        if (kind & 1) Put(p, head, pic, part[0]);
        if (kind & 2) for (int i = 0; i < 3; ++i) Put(p, veg[i], pic, part[1 + i]);
        if (kind & 4) for (int i = 0; i < 3; ++i) Put(p, veg[i], egg[i], whole);
        out["textures/ui/rr_ui_main_" + std::to_string(kind) + ".dds"] = EncodeDds(p);
    }
    return true;
}
// The title of Rosso's own game, from its first screen: for the main menu, beside the HD game's.
// x0 ...: its place on that sheet; high: the height of the picture it goes into (512 wide).
bool Title(const Xpk& game, const char* to, int x0, int y0, int w, int h, int high, Files& out, const LogFn& log) {
    std::string file, err;
    Picture raw;
    if (!game.Read("maps/sc.dds", file) || !DecodePicture(file, raw, err) || raw.w != 512 || raw.h != 512) { log(std::string("title: ") + to + " can't be read " + err); return false; }
    Picture cut;
    cut.w = 512; cut.h = high; cut.alpha = true;
    cut.px.assign(size_t(cut.w) * cut.h * 4, 0);
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) memcpy(cut.At(x + (512 - w) / 2, y + (high - h) / 2), raw.At(x0 + x, y0 + y), 4);
    out[std::string("textures/ui/") + to] = EncodeDds(Enhance(cut, 1));
    return true;
}
} // namespace

// Microsoft ADPCM (or plain) .wav to plain 16 bit.
bool PlainWav(const std::string& in, std::string& out) {
    if (in.size() < 44 || in.compare(0, 4, "RIFF") || in.compare(8, 4, "WAVE")) return false;
    size_t fmt = 0, data = 0, size = 0;
    for (size_t p = 12; p + 8 <= in.size();) {
        const uint32_t n = At<uint32_t>(in, p + 4);
        if (!in.compare(p, 4, "fmt ")) fmt = p + 8;
        if (!in.compare(p, 4, "data")) { data = p + 8; size = std::min<size_t>(n, in.size() - data); break; }
        if (n > in.size() - p - 8) break;
        p += 8 + n + (n & 1);
    }
    if (!fmt || !data) return false;
    const int tag = At<uint16_t>(in, fmt), channels = At<uint16_t>(in, fmt + 2), block = At<uint16_t>(in, fmt + 12);
    if (tag == 1) { out = in; return true; }
    if (tag != 2 || channels < 1 || channels > 2 || block < 7 * channels) return false;
    const int perBlock = At<uint16_t>(in, fmt + 18), sets = At<uint16_t>(in, fmt + 20);
    if (sets < 1 || sets > 32) return false;
    static const int adapt[16] = { 230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230 };
    std::vector<int16_t> pcm;
    pcm.reserve(size * 2);
    for (size_t at = data; at + size_t(7 * channels) <= data + size; at += size_t(block)) {
        const size_t end = std::min(at + size_t(block), data + size);
        int c1[2]{}, c2[2]{}, delta[2]{}, s1[2]{}, s2[2]{};
        size_t p = at;
        for (int c = 0; c < channels; ++c) {
            const int k = std::min<int>(uint8_t(in[p++]), sets - 1);
            c1[c] = At<int16_t>(in, fmt + 22 + size_t(k) * 4);
            c2[c] = At<int16_t>(in, fmt + 24 + size_t(k) * 4);
        }
        for (int c = 0; c < channels; ++c, p += 2) delta[c] = At<int16_t>(in, p);
        for (int c = 0; c < channels; ++c, p += 2) s1[c] = At<int16_t>(in, p);
        for (int c = 0; c < channels; ++c, p += 2) s2[c] = At<int16_t>(in, p);
        for (int c = 0; c < channels; ++c) pcm.push_back(int16_t(s2[c]));
        for (int c = 0; c < channels; ++c) pcm.push_back(int16_t(s1[c]));
        int64_t left = int64_t(perBlock - 2) * channels;
        for (int c = 0; p < end && left > 0; ++p)
            for (int half = 0; half < 2 && left > 0; ++half, --left, c = (c + 1) % channels) {
                const int n = half ? in[p] & 15 : (uint8_t(in[p]) >> 4), signedN = n >= 8 ? n - 16 : n;
                const int v = std::clamp((s1[c] * c1[c] + s2[c] * c2[c]) / 256 + signedN * delta[c], -32768, 32767);
                s2[c] = s1[c];
                s1[c] = v;
                delta[c] = std::max(16, adapt[n] * delta[c] / 256);
                pcm.push_back(int16_t(v));
            }
    }
    const uint32_t bytes = uint32_t(pcm.size() * 2), rate = At<uint32_t>(in, fmt + 4);
    const auto u32 = [&](uint32_t v) { out.append(reinterpret_cast<const char*>(&v), 4); };
    const auto u16 = [&](uint32_t v) { out.append(reinterpret_cast<const char*>(&v), 2); };
    out = "RIFF"; u32(36 + bytes); out += "WAVEfmt "; u32(16); u16(1); u16(uint32_t(channels)); u32(rate); u32(rate * uint32_t(channels) * 2); u16(uint32_t(channels) * 2); u16(16);
    out += "data"; u32(bytes);
    out.append(reinterpret_cast<const char*>(pcm.data()), bytes);
    return true;
}

namespace {
// ---- the sound effects ----
struct Pcm { int channels = 0; uint32_t rate = 0; std::vector<int16_t> v; };
bool ReadPcm(const std::string& wav, Pcm& p) {
    std::string in;
    if (!PlainWav(wav, in)) return false;
    size_t fmt = 0;
    for (size_t at = 12; at + 8 <= in.size();) {
        const uint32_t n = At<uint32_t>(in, at + 4);
        if (!in.compare(at, 4, "fmt ")) fmt = at + 8;
        if (!in.compare(at, 4, "data")) {
            const int bits = fmt ? At<uint16_t>(in, fmt + 14) : 0;
            const size_t size = std::min<size_t>(n, in.size() - at - 8);
            if (bits != 8 && bits != 16) return false;
            p.channels = At<uint16_t>(in, fmt + 2);
            p.rate = At<uint32_t>(in, fmt + 4);
            for (size_t i = 0; i + size_t(bits / 8) <= size; i += size_t(bits / 8)) p.v.push_back(bits == 8 ? int16_t((int(uint8_t(in[at + 8 + i])) - 128) * 256) : At<int16_t>(in, at + 8 + i));
            return p.channels >= 1 && p.channels <= 2 && p.rate >= 4000 && !p.v.empty();
        }
        if (n > in.size() - at - 8) break;
        at += 8 + n + (n & 1);
    }
    return false;
}
std::string Wav(const Pcm& p) {
    std::string o;
    const uint32_t bytes = uint32_t(p.v.size() * 2);
    const auto u32 = [&](uint32_t v) { o.append(reinterpret_cast<const char*>(&v), 4); };
    const auto u16 = [&](uint32_t v) { o.append(reinterpret_cast<const char*>(&v), 2); };
    o = "RIFF"; u32(36 + bytes); o += "WAVEfmt "; u32(16); u16(1); u16(uint32_t(p.channels)); u32(p.rate); u32(p.rate * uint32_t(p.channels) * 2); u16(uint32_t(p.channels) * 2); u16(16);
    o += "data"; u32(bytes);
    o.append(reinterpret_cast<const char*>(p.v.data()), bytes);
    return o;
}
float Loudest(const Pcm& p) {   // the loudest tenth of a second
    const size_t step = std::max<size_t>(1, size_t(p.rate / 20) * size_t(p.channels));
    double best = 0;
    for (size_t at = 0; at < p.v.size(); at += step) {
        double sum = 0;
        const size_t end = std::min(p.v.size(), at + step * 2);
        for (size_t i = at; i < end; ++i) sum += double(p.v[i]) * p.v[i];
        best = std::max(best, sum / double(step * 2));
    }
    return float(std::sqrt(best));
}
// Which of the old games' effects is heard for the HD game's (names with their number, 01 and up). `n`: how many the HD game has, `of`: how many
// different ones there are to take in turn (0: one, without a number). By the old games' own lists (sfx.txt) and what their programs play when:
// the same cry for a hit and a fall, no voice while he stands or comes back, and nothing at the end of a level, where the HD game has a fanfare:
// there the checkpoint's chime is heard. What they had no sound for (steps, penguins, trolls, gears) stays the HD game's.
struct Voice { const char* hd; int n; const char* rosso; int rossoOf; const char* old; int oldOf; };
constexpr const char* kNone = "";
constexpr Voice kVoices[] = {
    { "santa_jump_", 3, "jump01", 0, "jump01", 0 }, { "santa_jump_2nd_", 3, "jump01", 0, "jump01", 0 }, { "santa_dying_", 2, "dying01", 0, "dying01", 0 }, { "santa_hurt_", 2, "dying01", 0, "dying01", 0 },
    { "santa_idle_", 5, kNone, 0, kNone, 0 }, { "santa_idle_misc_", 1, kNone, 0, kNone, 0 }, { "santa_respawn_", 1, kNone, 0, kNone, 0 }, { "santa_level_complete_", 2, "waypoint", 0, "waypoint", 0 },
    { "extralife_", 2, "extralife", 0, "extralife", 0 }, { "waypoint_", 1, "waypoint", 0, "waypoint", 0 }, { "jumper_", 1, "jumper01", 0, "jumper01", 0 }, { "present_", 3, "present_0", 3, "present", 0 },
    { "score_", 1, "score", 0, "score", 0 }, { "click_", 1, "klick", 0, "klick", 0 }, { "crow_", 3, "crow0", 3, "crow0", 3 }, { "hedgehog_", 10, "hedgehog_0", 3, nullptr, 0 },
    { "fire_", 1, "fire", 0, nullptr, 0 }, { "fx_torch_", 1, "fire", 0, nullptr, 0 }, { "carrot_", 1, "carrot", 0, nullptr, 0 }, { "goblin_", 6, nullptr, 0, "goblin0", 3 },
};
void Effects(const Sources& s, Files& out, const LogFn& log) {
    for (int game = 0; game < 2; ++game) {
        const Xpk* x = game ? s.classic : s.rosso;
        if (!x) continue;
        int made = 0;
        for (const Voice& v : kVoices) {
            const char* name = game ? v.old : v.rosso;
            const int of = game ? v.oldOf : v.rossoOf;
            if (!name) continue;
            for (int i = 1; i <= v.n; ++i) {
                char hd[64];
                std::snprintf(hd, sizeof hd, "%s%02d.wav", v.hd, i);
                Pcm p, own;
                std::string f;
                if (!*name) { p.channels = 1; p.rate = 22050; p.v.assign(1100, 0); }   // silence, 50 ms
                else if (!x->Read(std::string("sfx/") + name + (of ? std::to_string((i - 1) % of + 1) : std::string()) + ".wav", f) || !ReadPcm(f, p)) { log(std::string("sounds: ") + name + " can't be read"); continue; }
                else if (s.hd->Read(std::string("audio/sounds/") + hd, f) && ReadPcm(f, own)) {   // as loud as the one it stands for: the game's volumes are made for that
                    const float mine = Loudest(p), theirs = Loudest(own);
                    int peak = 1;
                    for (int16_t a : p.v) peak = std::max(peak, std::abs(int(a)));
                    const float k = mine > 1.f ? std::clamp(theirs / mine, 0.25f, std::min(4.f, 32000.f / float(peak))) : 1.f;
                    for (int16_t& a : p.v) a = int16_t(std::clamp(float(a) * k, -32768.f, 32767.f));
                }
                out[std::string("../scit-sounds/") + (game ? "classic/" : "rosso/") + hd] = Wav(p);
                ++made;
            }
        }
        log(std::string(game ? "sounds of 2002: " : "Rosso's sounds: ") + std::to_string(made));
    }
}
} // namespace

bool ImportExtras(const Sources& s, const std::wstring& classicMusic, const std::wstring& rossoMusic, Files& out, const LogFn& log) {
    const auto music = [&](const std::wstring& file, const char* to) {
        if (file.empty()) return;
        std::ifstream f(file, std::ios::binary);
        std::string plain;
        if (PlainWav(std::string(std::istreambuf_iterator<char>(f), {}), plain)) out[std::string("../scit-music/") + to] = std::move(plain);
        else log(std::string("music: not a sound file this can read: ") + to);
    };
    music(classicMusic, "classic/Santa Claus 2002 (main).wav");
    music(rossoMusic, "rosso/Rosso Rabbit.wav");
    Effects(s, out, log);
    // For New Game's banners. Those two may be missing: the banner then has the game's name only.
    if (s.classic) Title(*s.classic, "ct_title.dds", 0, 90, 464, 166, 176, out, log);
    if (s.again) Title(*s.again, "ag_title.dds", 2, 102, 506, 206, 208, out, log);
    return !s.rosso || (Icons(s, out, log) & Title(*s.rosso, "rr_title.dds", 0, 98, 508, 188, 192, out, log));
}
} // namespace scit::importer
