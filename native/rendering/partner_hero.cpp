// See partner_hero.hpp.
#include "rendering/partner_hero.hpp"

#include "anim/santa_skin.hpp"
#include "diagnostics/logger.hpp"
#include "gameplay/heroes.hpp"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <thread>
#include <vector>

namespace scit::rendering::partner_hero {
namespace {

namespace he = gameplay::heroes;
template <class... A> void Log(const char* f, A... a) { diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "partner", f, a...); }

struct Picture {
    std::string dds;                  // the file, until it is on the card
    UINT w = 0, h = 0, levels = 0;
    D3DFORMAT format = D3DFMT_UNKNOWN;
    UINT block = 0;                   // bytes of a 4 x 4 block
    std::string rows[3];              // three rows of blocks of the largest size: how the game's own copy is known again
    IDirect3DTexture9* tex = nullptr;
};
struct Piece {
    UINT vertices = 0, triangles = 0;
    size_t vertexAt = 0, skinAt = 0;
    std::vector<uint16_t> index;
    int picture = 0;                  // into Hero::colour / surface
    IDirect3DVertexBuffer9 *v = nullptr, *s = nullptr;
    IDirect3DIndexBuffer9* i = nullptr;
};
struct Hero {
    std::atomic<int> state{ 0 };      // 0 not asked for, 1 being read, 2 read, 3 on the card, -1 can't
    std::string crf;
    std::vector<Piece> parts;
    size_t body = 0;
    int bones = 0;
    std::vector<Picture> colour, surface;
};
Hero g_hero[he::kHeroes];
bool g_noted = false;

UINT RowBytes(const Picture& p, UINT level) { return std::max(1u, (std::max(1u, p.w >> level) + 3) / 4) * p.block; }
UINT Rows(const Picture& p, UINT level) { return std::max(1u, (std::max(1u, p.h >> level) + 3) / 4); }

bool ReadPicture(const std::string& name, Picture& p) {
    if (!he::ReadAsset("textures/" + name + ".dds", p.dds) || p.dds.size() < 128 || memcmp(p.dds.data(), "DDS ", 4)) return false;
    const auto at = [&](size_t o) { uint32_t v = 0; memcpy(&v, p.dds.data() + o, 4); return v; };
    p.h = at(12); p.w = at(16); p.levels = std::max(1u, UINT(at(28)));
    const uint32_t four = at(84);
    p.format = D3DFORMAT(four);
    p.block = four == MAKEFOURCC('D', 'X', 'T', '1') ? 8u : four == MAKEFOURCC('D', 'X', 'T', '3') || four == MAKEFOURCC('D', 'X', 'T', '5') ? 16u : 0u;
    if (!p.block || !p.w || !p.h || p.w > 8192 || p.h > 8192 || p.levels > 14) return false;
    size_t need = 128;
    for (UINT l = 0; l < p.levels; ++l) need += size_t(RowBytes(p, l)) * Rows(p, l);
    if (p.dds.size() < need) return false;
    for (UINT k = 0; k < 3; ++k) p.rows[k] = p.dds.substr(128 + size_t(RowBytes(p, 0)) * (Rows(p, 0) * (k + 1) / 4), RowBytes(p, 0));
    return true;
}

// The bones of his shader block: chunk bd9d53a3, u32 parts, then for each u32 count and the bones' numbers. All parts of a hero list the same.
int PaletteSize(const std::string& crf) {
    static const char kSig[] = "\xA3\x53\x9D\xBD\x02\0\0";   // 8 bytes with the closing zero
    const size_t k = crf.rfind(std::string(kSig, 8));
    uint32_t at = 0, n = 0;
    if (k == std::string::npos || k + 16 > crf.size()) return 0;
    memcpy(&at, crf.data() + k + 8, 4);
    if (size_t(at) + 8 > crf.size()) return 0;
    memcpy(&n, crf.data() + at + 4, 4);
    return n >= 40 && n <= 64 ? int(n) : 0;
}

bool Read(int id, Hero& h) {
    std::vector<anim::skin::SkinPart> parts;
    std::string why;
    if (!he::ReadAsset(std::string("assets/") + he::At(id).model + ".crf", h.crf) || !anim::skin::ParseSkinnedCrf(h.crf, parts, why)) return false;
    h.bones = PaletteSize(h.crf);
    if (!h.bones || parts.empty()) return false;
    for (auto& p : parts) {
        Piece q;
        q.vertices = p.vertices; q.triangles = p.triangles; q.vertexAt = p.vertexAt; q.skinAt = p.skinAt;
        q.index = std::move(p.index);
        h.parts.push_back(std::move(q));
        if (h.parts.back().vertices > h.parts[h.body].vertices) h.body = h.parts.size() - 1;
    }
    std::string c = he::At(id).picture, x = c;
    x.back() = 'x';
    std::vector<std::pair<std::string, std::string>> names{ { c, x } };
    if (h.parts.size() > 1) names.push_back({ "eyes_01_c", "eyes_01_x" });   // the HD Santa's small part
    for (const auto& n : names) {
        h.colour.emplace_back();
        h.surface.emplace_back();
        if (!ReadPicture(n.first, h.colour.back()) || !ReadPicture(n.second, h.surface.back())) return false;
    }
    for (size_t i = 0; i < h.parts.size(); ++i) h.parts[i].picture = i == h.body ? 0 : 1;
    return true;
}
void Ask(int id) {
    Hero& h = g_hero[id];
    int idle = 0;
    if (!h.state.compare_exchange_strong(idle, 1)) return;
    std::thread([id] {
        bool ok = false;
        try { ok = Read(id, g_hero[id]); } catch (...) {}
        if (!ok) Log("%s can't be read as a partner's model", he::At(id).name);
        g_hero[id].state = ok ? 2 : -1;
    }).detach();
}

bool Upload(IDirect3DDevice9* dev, Picture& p) {
    if (FAILED(dev->CreateTexture(p.w, p.h, p.levels, 0, p.format, D3DPOOL_MANAGED, &p.tex, nullptr))) return false;
    const char* from = p.dds.data() + 128;
    for (UINT l = 0; l < p.levels; ++l) {
        D3DLOCKED_RECT r{};
        if (FAILED(p.tex->LockRect(l, &r, nullptr, 0))) return false;
        for (UINT y = 0; y < Rows(p, l); ++y, from += RowBytes(p, l)) memcpy(static_cast<char*>(r.pBits) + size_t(y) * size_t(r.Pitch), from, RowBytes(p, l));
        p.tex->UnlockRect(l);
    }
    return true;
}
template <class B> bool Fill(B* b, const void* data, UINT size) {
    void* to = nullptr;
    if (!b || FAILED(b->Lock(0, size, &to, 0))) return false;
    memcpy(to, data, size);
    b->Unlock();
    return true;
}
bool Upload(IDirect3DDevice9* dev, Hero& h) {
    for (Piece& p : h.parts) {
        const UINT nv = p.vertices, ni = UINT(p.index.size() * 2);
        if (FAILED(dev->CreateVertexBuffer(nv * 32, D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED, &p.v, nullptr)) || !Fill(p.v, h.crf.data() + p.vertexAt, nv * 32) ||
            FAILED(dev->CreateVertexBuffer(nv * 8, D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED, &p.s, nullptr)) || !Fill(p.s, h.crf.data() + p.skinAt, nv * 8) ||
            FAILED(dev->CreateIndexBuffer(ni, D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_MANAGED, &p.i, nullptr)) || !Fill(p.i, p.index.data(), ni)) return false;
    }
    for (auto* list : { &h.colour, &h.surface }) for (Picture& p : *list) if (!Upload(dev, p)) return false;
    return true;
}
template <class T> void Drop(T*& t) { if (t) { t->Release(); t = nullptr; } }
void Free(Hero& h) {
    for (Piece& p : h.parts) { Drop(p.v); Drop(p.s); Drop(p.i); }
    for (auto* list : { &h.colour, &h.surface }) for (Picture& p : *list) Drop(p.tex);
}

bool SamePicture(IDirect3DTexture9* t, const Picture& p) {
    D3DSURFACE_DESC d{};
    D3DLOCKED_RECT r{};
    if (FAILED(t->GetLevelDesc(0, &d)) || d.Width != p.w || d.Height != p.h || d.Format != p.format || FAILED(t->LockRect(0, &r, nullptr, D3DLOCK_READONLY))) return false;
    bool same = true;
    for (UINT k = 0; k < 3 && same; ++k) same = !memcmp(static_cast<const char*>(r.pBits) + size_t(Rows(p, 0) * (k + 1) / 4) * size_t(r.Pitch), p.rows[k].data(), p.rows[k].size());
    t->UnlockRect(0);
    return same;
}

} // namespace

Part PartOf(int hero, UINT numVertices, UINT primCount) {
    if (hero < 0 || hero >= he::kHeroes) return Part::None;
    Ask(hero);
    const Hero& h = g_hero[hero];
    if (h.state < 2) return Part::None;
    for (size_t i = 0; i < h.parts.size(); ++i)
        if (h.parts[i].vertices == numVertices && h.parts[i].triangles == primCount) return i == h.body ? Part::Body : Part::Some;
    return Part::None;
}
int Bones(int hero) { return hero >= 0 && hero < he::kHeroes && g_hero[hero].state >= 2 ? g_hero[hero].bones : 0; }

bool Ready(IDirect3DDevice9* dev, int hero) {
    if (hero < 0 || hero >= he::kHeroes) return false;
    Ask(hero);
    Hero& h = g_hero[hero];
    if (h.state == 2) {
        const bool ok = Upload(dev, h);
        if (!ok) Free(h);
        h.state = ok ? 3 : -1;
        Log(ok ? "%s is ready as a partner's model" : "%s couldn't be put on the graphics card", he::At(hero).name);
    }
    return h.state == 3;
}

bool Draw(IDirect3DDevice9* dev, int hero, int mine) {
    if (!Ready(dev, hero) || mine < 0 || mine >= he::kHeroes || g_hero[mine].state < 2) return false;
    Hero& h = g_hero[hero];
    const Hero& m = g_hero[mine];
    // The game must feed my hero as his file has him, or another file's bytes would mean something else.
    IDirect3DVertexBuffer9 *v = nullptr, *s = nullptr;
    IDirect3DIndexBuffer9* ix = nullptr;
    UINT vOff = 0, vStep = 0, sOff = 0, sStep = 0;
    dev->GetStreamSource(0, &v, &vOff, &vStep);
    dev->GetStreamSource(2, &s, &sOff, &sStep);
    dev->GetIndices(&ix);
    const auto done = [&](bool ok) { Drop(v); Drop(s); Drop(ix); return ok; };
    if (!v || !s || !ix || vStep != 32 || sStep != 8) {
        if (!g_noted) { g_noted = true; Log("my hero is fed another way (%u, %u): no model for the partner", vStep, sStep); }
        return done(false);
    }
    // Where the shader wants the two pictures; the shadow has none.
    IDirect3DBaseTexture9* was[8]{};
    int role[8]{};
    for (DWORD k = 0; k < 8; ++k) {
        IDirect3DTexture9* t = nullptr;
        if (FAILED(dev->GetTexture(k, &was[k])) || !was[k] || was[k]->GetType() != D3DRTYPE_TEXTURE) continue;
        if (FAILED(was[k]->QueryInterface(__uuidof(IDirect3DTexture9), reinterpret_cast<void**>(&t))) || !t) continue;
        role[k] = SamePicture(t, m.colour[0]) ? 1 : SamePicture(t, m.surface[0]) ? 2 : 0;
        t->Release();
    }
    if (!g_noted && (role[0] || role[1] || role[2] || role[3])) {
        g_noted = true;
        Log("the partner's pictures go to stages %d %d %d %d (1 colour, 2 surface)", role[0], role[1], role[2], role[3]);
    }
    for (const Piece& p : h.parts) {
        dev->SetStreamSource(0, p.v, 0, 32);
        dev->SetStreamSource(2, p.s, 0, 8);
        dev->SetIndices(p.i);
        for (DWORD k = 0; k < 8; ++k) if (role[k]) dev->SetTexture(k, (role[k] == 1 ? h.colour : h.surface)[size_t(p.picture)].tex);
        dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, p.vertices, 0, p.triangles);
    }
    // Back as the game left it.
    dev->SetStreamSource(0, v, vOff, vStep);
    dev->SetStreamSource(2, s, sOff, sStep);
    dev->SetIndices(ix);
    for (DWORD k = 0; k < 8; ++k) {
        if (role[k]) dev->SetTexture(k, was[k]);
        Drop(was[k]);
    }
    return done(true);
}

void OnDeviceGone() {
    for (Hero& h : g_hero) if (h.state == 3) { Free(h); h.state = 2; }   // what was read stays: another device gets it again
}

} // namespace scit::rendering::partner_hero
