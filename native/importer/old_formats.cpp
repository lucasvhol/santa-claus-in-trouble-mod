#include "importer/old_formats.hpp"
#include <Windows.h>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <sstream>

namespace scit::importer {
namespace {
template <class T> bool Get(const std::string& s, size_t p, T& v) {
    if (p > s.size() || sizeof(T) > s.size() - p) return false;
    memcpy(&v, s.data() + p, sizeof(T));
    return true;
}
struct Bits {
    const uint8_t* p; size_t n, at = 0; uint32_t acc = 0; int have = 0; bool bad = false;
    uint32_t Take(int c) {
        while (have < c) { if (at >= n) { bad = true; return 0; } acc |= uint32_t(p[at++]) << have; have += 8; }
        const uint32_t v = c ? acc & ((1u << c) - 1) : 0;
        acc >>= c; have -= c;
        return v;
    }
};
struct Huff {
    uint16_t count[16]{}, sym[320]{};
    bool Make(const uint8_t* len, int n) {
        memset(count, 0, sizeof count);
        for (int i = 0; i < n; ++i) ++count[len[i]];
        count[0] = 0;
        uint16_t off[16]{};
        for (int i = 1; i < 16; ++i) off[i] = uint16_t(off[i - 1] + count[i - 1]);
        for (int i = 0; i < n; ++i) if (len[i]) sym[off[len[i]]++] = uint16_t(i);
        return true;
    }
    int Read(Bits& b) const {
        int code = 0, first = 0, index = 0;
        for (int l = 1; l < 16; ++l) {
            code |= int(b.Take(1));
            if (b.bad) return -1;
            const int c = count[l];
            if (code - c < first) return sym[index + code - first];
            index += c; first += c; first <<= 1; code <<= 1;
        }
        return -1;
    }
};
} // namespace

bool Inflate(const uint8_t* src, size_t len, std::string& out, size_t maxOut, size_t* used) {
    static const uint16_t lb[] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
    static const uint8_t le[] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
    static const uint16_t db[] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
    static const uint8_t de[] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
    Bits b{ src, len };
    for (bool last = false; !last;) {
        last = b.Take(1) != 0;
        const uint32_t kind = b.Take(2);
        if (b.bad) return false;
        if (kind == 0) {
            b.acc = 0; b.have = 0;
            if (b.at + 4 > len) return false;
            const size_t n = src[b.at] | size_t(src[b.at + 1]) << 8;
            b.at += 4;
            if (n > len - b.at || out.size() + n > maxOut) return false;
            out.append(reinterpret_cast<const char*>(src + b.at), n);
            b.at += n;
            continue;
        }
        if (kind == 3) return false;
        Huff lit, dist;
        uint8_t l[320]{};
        if (kind == 1) {
            for (int i = 0; i < 288; ++i) l[i] = uint8_t(i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8);
            lit.Make(l, 288);
            memset(l, 5, 30);
            dist.Make(l, 30);
        } else {
            const int nl = int(b.Take(5)) + 257, nd = int(b.Take(5)) + 1, nc = int(b.Take(4)) + 4;
            static const uint8_t order[] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
            for (int i = 0; i < nc; ++i) l[order[i]] = uint8_t(b.Take(3));
            Huff ch;
            ch.Make(l, 19);
            uint8_t all[320]{};
            for (int i = 0; i < nl + nd;) {
                const int s = ch.Read(b);
                if (s < 0) return false;
                if (s < 16) { all[i++] = uint8_t(s); continue; }
                uint8_t v = 0;
                int r = 0;
                if (s == 16) { if (!i) return false; v = all[i - 1]; r = 3 + int(b.Take(2)); }
                else if (s == 17) r = 3 + int(b.Take(3));
                else r = 11 + int(b.Take(7));
                if (i + r > nl + nd) return false;
                while (r--) all[i++] = v;
            }
            lit.Make(all, nl);
            dist.Make(all + nl, nd);
        }
        for (;;) {
            const int s = lit.Read(b);
            if (s < 0 || b.bad) return false;
            if (s < 256) { if (out.size() >= maxOut) return false; out += char(s); continue; }
            if (s == 256) break;
            if (s > 285) return false;
            const size_t n = lb[s - 257] + b.Take(le[s - 257]);
            const int d = dist.Read(b);
            if (d < 0 || d > 29) return false;
            const size_t back = db[d] + b.Take(de[d]);
            if (b.bad || back > out.size() || out.size() + n > maxOut) return false;
            for (size_t i = 0, from = out.size() - back; i < n; ++i) out += out[from + i];
        }
    }
    if (used) *used = b.at - size_t(b.have / 8);
    return true;
}

std::string Key(std::string n) {
    for (char& c : n) c = c == '\\' ? '/' : char(tolower(uint8_t(c)));
    return n;
}

bool Xpk::Open(const std::wstring& path, std::string& err) {
    std::ifstream f(path, std::ios::binary);
    if (!f) { err = "archive can't be opened"; return false; }
    std::stringstream ss;
    ss << f.rdbuf();
    return Load(ss.str(), err);
}
bool Xpk::Load(std::string bytes, std::string& err) {
    data_ = std::move(bytes);
    files_.clear();
    uint32_t n = 0, nb = 0;
    err = "not one of the old games' archives";
    if (!Get(data_, 0, n) || !n || n > 20000 || !Get(data_, 4 + size_t(n) * 4, nb) || nb > data_.size()) return false;
    const size_t names = 8 + size_t(n) * 4, table = names + nb + 4;
    if (table + size_t(n) * 12 > data_.size()) return false;
    for (uint32_t i = 0; i < n; ++i) {
        uint32_t no = 0, size = 0, off = 0;
        Get(data_, 4 + size_t(i) * 4, no);
        Get(data_, table + size_t(i) * 4, size);
        Get(data_, table + size_t(n) * 8 + size_t(i) * 4, off);
        if (no >= nb || off > data_.size() || size > data_.size() - off) return false;
        const char* s = data_.data() + names + no;
        files_[Key(std::string(s, strnlen(s, nb - no)))] = { off, size };
    }
    err.clear();
    return true;
}
bool Xpk::Read(const std::string& name, std::string& out) const {
    auto it = files_.find(Key(name));
    if (it == files_.end()) return false;
    out = data_.substr(it->second.first, it->second.second);
    return true;
}
std::vector<std::string> Xpk::Names() const {
    std::vector<std::string> v;
    for (auto& [k, _] : files_) v.push_back(k);
    return v;
}

const XNode* XNode::Kid(const char* t) const {
    for (auto& k : kids) if (k->type == t) return k.get();
    return nullptr;
}

bool ParseX(const std::string& f, XNode& root, std::string& err) {
    err = "not a binary .x model";
    if (f.size() < 24 || memcmp(f.data(), "xof ", 4) != 0) return false;
    const std::string kind = f.substr(8, 4), fs = f.substr(12, 4);
    std::string d;
    if (kind == "bin ") d = f.substr(16);
    else if (kind == "bzip") {   // blocks {u16 out, u16 in, "CK" + deflate}, each with the ones before as history
        for (size_t p = 20; p + 6 <= f.size();) {
            uint16_t us = 0, cs = 0;
            Get(f, p, us); Get(f, p + 2, cs);
            if (cs < 2 || p + 4 + cs > f.size() || f[p + 4] != 'C' || f[p + 5] != 'K') break;
            const size_t want = d.size() + us;
            if (!Inflate(reinterpret_cast<const uint8_t*>(f.data()) + p + 6, cs - 2u, d, want) || d.size() != want) { err = "damaged .x model"; return false; }
            p += 4 + size_t(cs);
        }
    } else return false;
    const size_t fsz = fs == "0064" ? 8 : 4;
    std::vector<XNode*> st{ &root };
    std::string pend[2];
    int np = 0;
    size_t p = 0;
    bool ok = true, templ = false;
    auto str = [&](std::string& s) {
        uint32_t l = 0;
        if (!Get(d, p, l) || p + 4 + l > d.size()) return false;
        s = d.substr(p + 4, l);
        p += 4 + size_t(l);
        return true;
    };
    while (ok && p + 2 <= d.size()) {
        uint16_t t = 0;
        Get(d, p, t);
        p += 2;
        std::string s;
        uint32_t n = 0;
        switch (t) {
        case 1: ok = str(s); if (ok && np < 2) pend[np++] = s; break;
        case 2: ok = str(s); if (ok && !templ) st.back()->str.push_back(s); break;
        case 3: ok = Get(d, p, n); p += 4; if (!templ) st.back()->num.push_back(double(n)); break;
        case 5: p += 16; break;
        case 6:
            ok = Get(d, p, n) && n <= (d.size() - p - 4) / 4; p += 4;
            for (uint32_t i = 0; ok && i < n; ++i, p += 4) { uint32_t v = 0; Get(d, p, v); if (!templ) st.back()->num.push_back(double(v)); }
            break;
        case 7:
            ok = Get(d, p, n) && n <= (d.size() - p - 4) / fsz; p += 4;
            for (uint32_t i = 0; ok && i < n; ++i, p += fsz) {
                double v = 0;
                if (fsz == 8) Get(d, p, v); else { float x = 0; Get(d, p, x); v = double(x); }
                if (!templ) st.back()->num.push_back(v);
            }
            break;
        case 31: templ = true; np = 0; break;
        case 10:
            if (templ) { np = 0; break; }
            {
                auto k = std::make_unique<XNode>();
                if (np) { k->type = pend[0]; k->name = pend[1]; } else k->type = "ref";
                pend[0].clear(); pend[1].clear(); np = 0;
                XNode* raw = k.get();
                st.back()->kids.push_back(std::move(k));
                st.push_back(raw);
                if (st.size() > 200) ok = false;
            }
            break;
        case 11:
            if (templ) { templ = false; np = 0; break; }
            if (st.back()->type == "ref" && np) st.back()->name = pend[0];
            pend[0].clear(); pend[1].clear(); np = 0;
            if (st.size() < 2) ok = false; else st.pop_back();
            break;
        default: break;   // separators and type words
        }
    }
    if (!ok) { err = "damaged .x model"; return false; }
    err.clear();
    return true;
}

bool ParseAni(const std::string& f, std::vector<AniClip>& out, std::string& err) {
    uint32_t n = 0;
    out.clear();
    err = "damaged .ani animation";
    if (!Get(f, 0, n) || !n || n > 64) return false;
    size_t p = 4;
    for (uint32_t c = 0; c < n; ++c) {
        uint32_t nodes = 0;
        if (p + 13 > f.size() || memcmp(f.data() + p + 4, "ANIM", 5) != 0 || !Get(f, p + 9, nodes) || nodes > 512) return false;
        p += 13;
        AniClip clip(nodes);
        for (auto& t : clip) {
            uint32_t k = 0;
            if (!Get(f, p, k) || k > (f.size() - p - 4) / 80) return false;
            p += 4;
            t.resize(k);
            for (auto& key : t) { Get(f, p, key.tick); Get(f, p + 4, key.m); p += 80; }
        }
        out.push_back(std::move(clip));
    }
    if (p != f.size()) return false;
    err.clear();
    return true;
}

bool ParseOldDat(const std::string& f, OldLevel& out, std::string& err) {
    uint32_t n = 0;
    out = {};
    if (!Get(f, 0, n) || f.size() < 4 + size_t(n) * 60) { err = "damaged level"; return false; }
    for (uint32_t i = 0; i < n; ++i) {
        const size_t p = 4 + size_t(i) * 60;
        OldRecord r;
        r.name.assign(f.data() + p, strnlen(f.data() + p, 32));
        Get(f, p + 32, r.a); Get(f, p + 44, r.b); Get(f, p + 56, r.rot);
        out.records.push_back(r);
    }
    return true;
}
bool ParseOldLvl(const std::string& f, OldLevel& out, std::string& err) {
    uint32_t n = 0, np = 0;
    out = {};
    err = "damaged level";
    if (!Get(f, 0, n) || n > 200000 || f.size() < 4 + size_t(n) * 36) return false;
    for (uint32_t i = 0; i < n; ++i) {
        const size_t p = 4 + size_t(i) * 36;
        OldRecord r;
        Get(f, p, r.element); Get(f, p + 4, r.a); Get(f, p + 16, r.b); Get(f, p + 28, r.rot); Get(f, p + 32, r.path);
        out.records.push_back(r);
    }
    size_t p = 4 + size_t(n) * 36;
    if (Get(f, p, np)) {
        p += 4;
        for (uint32_t i = 0; i < np; ++i) {
            OldPath q;
            uint16_t c = 0;
            if (!Get(f, p, q.id) || !Get(f, p + 4, c) || c > (f.size() - p - 6) / 12) return false;
            p += 6;
            q.points.resize(c);
            for (auto& v : q.points) { Get(f, p, v); p += 12; }
            out.paths.push_back(std::move(q));
        }
    }
    err.clear();
    return true;
}

std::vector<OldElement> ParseOldElements(const std::string& text) {
    std::vector<OldElement> out;
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);) {
        if (const auto c = line.find("//"); c != std::string::npos) line.resize(c);
        const size_t a = line.find_first_not_of(" \t\r");
        if (a == std::string::npos) continue;
        const size_t e = std::min(line.find_first_of(" \t\r", a), line.size());
        std::string k = line.substr(a, e - a), v;
        for (char& c : k) c = char(toupper(uint8_t(c)));
        const size_t b = line.find_first_not_of(" \t\r\"", e);
        if (b != std::string::npos) v = line.substr(b, line.find_last_not_of(" \t\r\"") + 1 - b);
        if (k == "ELEMENT") { out.emplace_back(); out.back().name = v; continue; }
        if (out.empty()) continue;
        OldElement& o = out.back();
        const float num = float(atof(v.c_str()));
        if (k == "FILE") o.file = Key(v);
        else if (k == "TYPE") o.type = v;
        else if (k == "RADIUS") o.radius = num;
        else if (k == "SCALING") o.scaling = num;
        else if (k == "SPEED") o.speed = num;
        else if (k == "RANGE") o.range = num;
        else if (k == "JUMPHEIGHT") o.jumpHeight = num;
        else if (k == "WALKANIM") o.walkAnim = int(num);
        else if (k == "MISC") o.misc.push_back(v);
        else if (k == "SOUND") o.sound.push_back(v);
        else if (k == "NOCAMERACOLLISION") o.noCameraCollision = true;
        else if (k == "NOROTATION") o.noRotation = true;
        else if (k == "NOSHADOW") o.noShadow = true;
    }
    return out;
}

} // namespace scit::importer
