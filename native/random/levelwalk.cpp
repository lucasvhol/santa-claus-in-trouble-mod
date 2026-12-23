// Ported from the author's earlier santa-patcher project (patcher/levelwalk.cpp), v9 Random chapter.
// Level pieces as boxes and the walk graph (levelwalk.h).
#include "random/levelwalk.hpp"
#include <algorithm>
#include <cmath>
#include <climits>
#include <cstring>
#include <queue>
#include <regex>

namespace levelwalk {
namespace {

std::vector<float> Numbers(const std::string& s) {
    static const std::regex num(R"(-?[0-9]*\.?[0-9]+(?:[eE][-+]?[0-9]+)?)");
    std::vector<float> out;
    for (std::sregex_iterator n(s.begin(), s.end(), num), end; n != end; ++n) out.push_back(std::stof(n->str()));
    return out;
}

// Half extents (x, y, z) after a rotation given in degrees about x, y, z. Quarter turns swap axes;
// anything else takes the circumscribed size in that plane.
void Rotate(float h[3], const std::vector<float>& rot) {
    auto plane = [&](int i, int j, float deg) {
        const float a = fmodf(fabsf(deg), 180.f);
        if (a < 1.f) return;
        if (fabsf(a - 90.f) < 1.f) { std::swap(h[i], h[j]); return; }
        const float r = hypotf(h[i], h[j]);
        h[i] = h[j] = r;
    };
    if (rot.size() >= 3) {
        plane(1, 2, rot[0]);   // about x: y <-> z
        plane(0, 2, rot[1]);   // about y: x <-> z
        plane(0, 1, rot[2]);   // about z: x <-> y
    }
}

// PhysicBody ("name") { Shape Box "mat" hx hy hz [Rot a b c] [Pos x y z] | Capsule "mat" r h | Sphere "mat" r }
std::unordered_map<std::string, std::vector<Box>> LoadPhysics(const std::string& text) {
    std::unordered_map<std::string, std::vector<Box>> out;
    static const std::regex body(R"(PhysicBody\s*\(\s*\"([^\"]+)\"\s*\)\s*\{([^}]*)\})");
    static const std::regex shape(R"(Shape\s+(\w+)\s+\"[^\"]*\"([^\n]*))");
    for (std::sregex_iterator it(text.begin(), text.end(), body), end; it != end; ++it) {
        std::vector<Box> boxes;
        const std::string inner = (*it)[2];
        for (std::sregex_iterator s(inner.begin(), inner.end(), shape); s != end; ++s) {
            const std::string kindName = (*s)[1];
            std::string rest = (*s)[2];
            if (size_t c = rest.find("//"); c != std::string::npos) rest.resize(c);
            const size_t rot = rest.find("Rot"), pos = rest.find("Pos");
            const std::vector<float> size = Numbers(rest.substr(0, std::min(rot, pos)));
            std::vector<float> r, p;
            if (rot != std::string::npos) r = Numbers(rest.substr(rot + 3, pos != std::string::npos && pos > rot ? pos - rot - 3 : std::string::npos));
            if (pos != std::string::npos) p = Numbers(rest.substr(pos + 3, rot != std::string::npos && rot > pos ? rot - pos - 3 : std::string::npos));
            while (p.size() < 3) p.push_back(0.f);
            float h[3];
            if (kindName == "Box" && size.size() >= 3) { h[0] = size[0]; h[1] = size[1]; h[2] = size[2]; }
            else if (kindName == "Capsule" && size.size() >= 2) { h[0] = h[2] = size[0]; h[1] = size[0] + size[1] * 0.5f; }
            else if (kindName == "Sphere" && !size.empty()) { h[0] = h[1] = h[2] = size[0]; }
            else continue;
            Rotate(h, r);
            boxes.push_back({p[0], p[2], h[0], h[2], p[1] - h[1], p[1] + h[1]});
        }
        if (!boxes.empty()) out[(*it)[1]] = std::move(boxes);
    }
    return out;
}

// .crf mesh: "fknc", u32 version, ..., f32 min[3], f32 max[3] at byte 28 (mesh units, x Scaling).
bool MeshBounds(const std::string& crf, float scaling, Box& b) {
    if (crf.size() < 52 || memcmp(crf.data(), "fknc", 4) != 0) return false;
    float v[6];
    memcpy(v, crf.data() + 28, sizeof v);
    for (float f : v) if (!std::isfinite(f) || fabsf(f) > 1000.f) return false;
    if (v[3] < v[0] || v[5] < v[2] || v[4] < v[1]) return false;
    b.ox = (v[0] + v[3]) * 0.5f * scaling;
    b.oz = (v[2] + v[5]) * 0.5f * scaling;
    b.hx = (v[3] - v[0]) * 0.5f * scaling;
    b.hz = (v[5] - v[2]) * 0.5f * scaling;
    b.y0 = v[1] * scaling;   // trees hang below their origin (trunk), tree tops are flat discs at 0
    b.y1 = v[4] * scaling;
    return true;
}

// The edges of a mesh that lie at its lowest end and carry something above them.
void MeshFoot(const std::string& d, float scaling, std::vector<Edge>& foot) {
    const auto u32 = [&](size_t at) { uint32_t v = 0; if (at + 4 <= d.size()) memcpy(&v, d.data() + at, 4); return v; };
    static const uint8_t kTail[8] = { 0x21, 0x80, 0x01, 0x0C, 0x20, 0, 0, 0 };
    struct Part { std::vector<Vec3> at; std::vector<float> light; size_t corners, triangles; };
    std::vector<Part> parts;
    float low = 1e9f, high = -1e9f;
    size_t from = 0x34;
    for (uint32_t k = 0, all = u32(0x18); k < all && k < 40; ++k) {
        bool found = false;
        for (size_t q = from; q < from + 600 && q + 8 < d.size(); ++q) {
            const size_t nv = u32(q), nt = u32(q + 4), v = q + 17 + nt * 6;
            if (!nv || nv > 65000 || !nt || nt > 65000 || v + nv * 40 > d.size() || memcmp(d.data() + v - 8, kTail, 8) != 0) continue;
            Part a{ std::vector<Vec3>(nv), std::vector<float>(nv * 2), q + 8, nt };
            memcpy(a.light.data(), d.data() + v + nv * 32 + 8 <= d.data() + d.size() - nv * 8 ? d.data() + v + nv * 32 + 8 : d.data() + v, nv * 8);
            for (size_t i = 0; i < nv; ++i) {
                memcpy(&a.at[i], d.data() + v + i * 32, 12);
                low = std::min(low, a.at[i].y); high = std::max(high, a.at[i].y);
            }
            parts.push_back(std::move(a));
            from = v + nv * 40;
            found = true;
            break;
        }
        if (!found) break;
    }
    const float still = low + 0.02f * (high - low);
    for (size_t part = 0; part < parts.size(); ++part) {
        const Part& a = parts[part];
        for (size_t t = 0; t < a.triangles; ++t) {
            uint16_t c[3];
            memcpy(c, d.data() + a.corners + t * 6, 6);
            if (c[0] >= a.at.size() || c[1] >= a.at.size() || c[2] >= a.at.size()) continue;
            for (int k = 0; k < 3; ++k) {
                const Vec3 &p = a.at[c[k]], &q = a.at[c[(k + 1) % 3]];
                if (p.y > still || q.y > still || a.at[c[(k + 2) % 3]].y <= still || std::hypot(p.x - q.x, p.z - q.z) * scaling < 0.02f) continue;
                Edge e{ p.x * scaling, p.z * scaling, q.x * scaling, q.z * scaling, int(part) };
                // 0.2 m up from it, and as far in from its ends: the lightmap is blurred at the borders of its squares.
                const uint16_t r = c[(k + 2) % 3];
                const float up = std::min(0.4f, 0.2f / std::max(0.01f, (a.at[r].y - low) * scaling)), in = std::min(0.4f, 0.2f / (std::hypot(p.x - q.x, p.z - q.z) * scaling));
                const auto at = [&](float t, int j) {
                    const float along = a.light[c[k] * 2u + j] * (1.f - t) + a.light[c[(k + 1) % 3] * 2u + j] * t;
                    return along + (a.light[r * 2u + j] - along) * up;
                };
                e.au = at(in, 0); e.av = at(in, 1); e.bu = at(1.f - in, 0); e.bv = at(1.f - in, 1);
                foot.push_back(e);
            }
        }
    }
}

constexpr float kCell = 6.f;

Vec3 Centre(const Rect& r) { return {(r.x0 + r.x1) * 0.5f, r.y1, (r.z0 + r.z1) * 0.5f}; }

}  // namespace

const ElementInfo& Elements::Get(uint32_t id) const {
    static const ElementInfo none;
    auto it = info.find(id);
    return it == info.end() ? none : it->second;
}

Elements LoadElements(const std::string& text, const std::string& physicsText, const ReadFn& readMesh) {
    Elements e;
    const auto physics = LoadPhysics(physicsText);
    static const std::regex head(R"(Element\s*\(\s*(\d+)\s*,\s*\"([^\"]+)\"\s*,\s*(\w+)\s*\))");
    static const std::regex phys(R"(Physic\s+\"([^\"]+)\")");
    static const std::regex res(R"(Resource\s+\"([^\"]+)\")");
    static const std::regex scal(R"(Scaling\s+(-?[0-9.]+))");
    static const std::regex radiusRe(R"(Radius\s+(-?[0-9.]+))");
    std::vector<std::smatch> heads;
    for (std::sregex_iterator it(text.begin(), text.end(), head), end; it != end; ++it) heads.push_back(*it);
    for (size_t i = 0; i < heads.size(); ++i) {
        const auto& m = heads[i];
        const uint32_t id = uint32_t(std::stoul(m[1]));
        ElementInfo info;
        info.name = m[2];
        info.cls = m[3];
        const size_t from = size_t(m.position(0) + m.length(0));
        const size_t to = i + 1 < heads.size() ? size_t(heads[i + 1].position(0)) : text.size();
        const std::string bodyText = text.substr(from, to - from);
        const std::string& cls = info.cls;
        Kind k = kOther;
        if (cls == "Rectform" || cls == "Platform") k = kFloor;
        else if (cls == "Decoration") k = kDeco;
        else if (cls == "Wall" || cls == "Pillar" || cls == "Mover" || cls == "SelfRotating" || cls == "SelfMoving" ||
                 cls == "Dynamic" || cls == "Jumper") k = kSolid;
        else if (cls == "Bonus") {
            const char last = info.name.back();
            const int t = last == 'A' ? 0 : last == 'B' ? 1 : last == 'C' ? 2 : -1;
            if (t >= 0) { k = Kind(kPresentA + t); e.presentId[t] = id; }
        }
        else if (cls == "Extralife") k = kLife;
        else if (cls.rfind("Enemy", 0) == 0) k = kEnemy;
        else if (cls == "Savepoint") k = kSave;
        else if (cls == "Exit") k = kExit;
        info.kind = k;
        info.randomRotation = bodyText.find("RandomRotation") != std::string::npos;
        info.oneWay = bodyText.find("DisableLooping") != std::string::npos;
        std::smatch sm;
        if (std::regex_search(bodyText, sm, phys)) {
            info.physic = sm[1];
            auto it = physics.find(sm[1]);
            if (it != physics.end()) info.boxes = it->second;
        }
        if (std::regex_search(bodyText, sm, scal)) info.scaling = std::stof(sm[1]);
        if (std::regex_search(bodyText, sm, res)) info.resource = sm[1];
        if (readMesh && !info.resource.empty() && (k == kDeco || k == kFloor || k == kSolid || k == kExit)) {
            std::string name = info.resource, crf;
            std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return char(tolower(c)); });
            if (readMesh("assets/" + name, crf)) info.hasVisual = MeshBounds(crf, info.scaling, info.visual);
            if (info.hasVisual) for (const char* with : { "Wall_", "BuildWall_", "House_", "Kamin", "Castle_", "Tower_", "Candy_Cane_Tall", "Candle_Tall", "Toadstool" })
                if (info.name.rfind(with, 0) == 0) { MeshFoot(crf, info.scaling, info.foot); break; }
        }
        // Floors and walls without a physics body collide with their mesh (tree tops, wall ends): a
        // cylinder of the element's Radius when it has one, else the mesh bounds.
        if (info.boxes.empty() && (k == kFloor || k == kSolid || k == kExit)) {
            float radius = 0;
            if (std::regex_search(bodyText, sm, radiusRe)) radius = std::stof(sm[1]);
            if (radius > 0.05f) {
                Box b{0, 0, radius, radius, info.hasVisual ? info.visual.y0 : -0.5f, info.hasVisual ? info.visual.y1 : 0.f};
                if (b.y1 - b.y0 < 0.2f) b.y0 = b.y1 - 0.2f;
                info.boxes.push_back(b);
                info.meshCollision = true;
            } else if (info.hasVisual && info.visual.hx > 0.05f && info.visual.hz > 0.05f) {
                info.boxes.push_back(info.visual);
                info.meshCollision = true;
            }
        }
        // Spinning pieces (propellers, rolling logs): "TypeParam Steady ax ay az ..." degrees per second.
        // Their boxes become what they sweep: a yaw spin covers a circle, a roll about x or z a disc
        // standing in that plane (its top rises to the radius).
        static const std::regex spin(R"(TypeParam\s+Steady\s+(-?[0-9.]+)\s+(-?[0-9.]+)\s+(-?[0-9.]+))");
        if (cls == "SelfRotating" && !info.boxes.empty() && std::regex_search(bodyText, sm, spin)) {
            const float ax = fabsf(std::stof(sm[1])), ay = fabsf(std::stof(sm[2])), az = fabsf(std::stof(sm[3]));
            Box u{0, 0, 0, 0, 1e9f, -1e9f};
            float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
            for (const Box& b : info.boxes) {
                x0 = std::min(x0, b.ox - b.hx); x1 = std::max(x1, b.ox + b.hx);
                z0 = std::min(z0, b.oz - b.hz); z1 = std::max(z1, b.oz + b.hz);
                u.y0 = std::min(u.y0, b.y0); u.y1 = std::max(u.y1, b.y1);
            }
            const float rx = std::max(fabsf(x0), fabsf(x1)), rz = std::max(fabsf(z0), fabsf(z1));
            const float ry = std::max(fabsf(u.y0), fabsf(u.y1));
            if (ay >= ax && ay >= az && ay > 0) { const float r = hypotf(rx, rz); u.hx = u.hz = r; }
            else if (ax >= az && ax > 0) { const float r = hypotf(ry, rz); u.ox = (x0 + x1) * 0.5f; u.hx = (x1 - x0) * 0.5f; u.hz = r; u.y0 = -r; u.y1 = r; }
            else if (az > 0) { const float r = hypotf(ry, rx); u.oz = (z0 + z1) * 0.5f; u.hz = (z1 - z0) * 0.5f; u.hx = r; u.y0 = -r; u.y1 = r; }
            if (u.hx > 0) info.boxes = {u};
        }
        e.info[id] = std::move(info);
    }
    return e;
}

void PlanShapes(Elements& el) {
    // v32: the shapes of round pieces, for plans. Physics capsules lie along the mesh (levelwalk takes them as upright), and
    // only the middle of a round top is good to stand on.
    for (auto& [id, e] : el.info) {
        const std::string& n = e.name;
        if (n == "Torch" || n == "Smoke" || n == "Danger_A" || n == "Danger_B" || n == "Mushroom_Tree" || n == "DECO_Santa_Claus") {
            e.boxes.clear();
            continue;
        }
        const bool large = n.rfind("Capsule_Large_", 0) == 0;
        if (large || n.rfind("Capsule_A_", 0) == 0 || n.rfind("Capsule_B_", 0) == 0) {
            const char size = n[large ? 14 : 8];
            const float r = large ? 3.05f : 1.55f, half = r + (size == 'A' ? 3.f : size == 'B' ? 6.f : 9.f) - (large ? 1.5f : 0.7f), wide = large ? 1.6f : 0.9f;
            const bool x = n.size() > 2 && n.compare(n.size() - 2, 2, "_X") == 0;
            e.boxes = { { 0, 0, x ? half : wide, x ? wide : half, -r, r } };
        } else if (n == "Capsule_End" || n == "Capsule_Length_A" || n == "Capsule_Length_B" || n == "Capsule_Single") e.boxes = { { 0, 0, 1.5f, 1.5f, -2.8f, 0.f } };
        else if (n.rfind("Cogwheel", 0) == 0) {
            const float r = n.find("Little") != std::string::npos ? 3.9f : 7.7f, thick = r * 0.2f;
            const bool x = n.compare(n.size() - 2, 2, "_X") == 0;
            e.boxes = { { 0, 0, x ? thick : r, x ? r : thick, -r, r } };
        }
        else if (n == "Carousel") e.boxes = { { 0, 0, 4.6f, 4.6f, -0.85f, 0.f } };
        else if (n == "Mushroom_Ice_A") e.boxes = { { 0, 0, 1.7f, 1.7f, 0.f, 3.1f } };
        else if (n == "Mushroom_Ice_B") e.boxes = { { 0, 0, 2.7f, 2.7f, 0.f, 4.7f } };
        else if (n == "Mushroom_Ice_C") e.boxes = { { 0, 0, 3.6f, 3.6f, 0.f, 6.4f } };
        else if (n == "Mushroom_Ice_D") e.boxes = { { 0, 0, 6.f, 6.f, 0.f, 10.4f } };
    }
}

void BoxesAt(const ElementInfo& e, const Record& r, Vec3 p, bool visual, std::vector<Rect>& out) {
    auto add = [&](const Box& b) {
        // Quarter turns about y: offsets turn with the piece, half sizes swap on odd turns.
        float ox = b.ox, oz = b.oz, hx = b.hx, hz = b.hz;
        for (int t = 0; t < (r.rotation & 3); ++t) { const float x = ox; ox = oz; oz = -x; std::swap(hx, hz); }
        out.push_back({p.x + ox - hx, p.x + ox + hx, p.z + oz - hz, p.z + oz + hz, p.y + b.y0, p.y + b.y1});
    };
    if (!e.boxes.empty()) for (const Box& b : e.boxes) add(b);
    else if (visual && e.hasVisual) add(e.visual);
    else if (visual) add({0, 0, 1.f, 1.f, -1.f, 1.f});
}

float GapXZ(const Rect& a, const Rect& b) {
    const float dx = std::max(0.f, std::max(b.x0 - a.x1, a.x0 - b.x1));
    const float dz = std::max(0.f, std::max(b.z0 - a.z1, a.z0 - b.z1));
    return hypotf(dx, dz);
}

Limits DefaultLimits() { Limits l; l.up = 3.5f; l.gap = 7.f; return l; }

Vec3 Spawn(const level::Level& lv) {
    Vec3 s;
    memcpy(&s, lv.trailer + 8, sizeof s);
    return s;
}

void Graph::Build(const std::vector<Record>& recs, const Elements& el, const Limits& lim, const std::vector<char>* skip,
                  const std::vector<int>* group, const Limits* cross) {
    nodes_.clear();
    recordNodes_.clear();
    links_.clear();
    lim_ = lim;
    hasCross_ = group && cross;
    if (cross) cross_ = *cross;
    std::vector<Rect> rects;
    for (size_t i = 0; i < recs.size(); ++i) {
        const Record& r = recs[i];
        if (r.kind != 1 || (skip && i < skip->size() && (*skip)[i])) continue;
        const ElementInfo& e = el.Get(r.element);
        if (!e.Standable()) continue;
        const bool jumper = e.cls == "Jumper";
        const float run = !e.Moves() ? 0.f : sqrtf((r.b.x - r.a.x) * (r.b.x - r.a.x) + (r.b.y - r.a.y) * (r.b.y - r.a.y) + (r.b.z - r.a.z) * (r.b.z - r.a.z));
        const int samples = run > 0.5f ? 1 + int(ceilf(run / 1.5f)) : 1;
        for (int s = 0; s < samples; ++s) {
            const float t = samples > 1 ? float(s) / float(samples - 1) : 0.f;
            const Vec3 p = {r.a.x + (r.b.x - r.a.x) * t, r.a.y + (r.b.y - r.a.y) * t, r.a.z + (r.b.z - r.a.z) * t};
            rects.clear();
            BoxesAt(e, r, p, false, rects);
            for (const Rect& rc : rects) {
                recordNodes_[int(i)].push_back(int(nodes_.size()));
                nodes_.push_back({rc, int(i), jumper, group && i < group->size() ? (*group)[i] : 0});
            }
        }
    }
    // Flat grid over the level's extent: cell -> node ids (counting pass, then fill).
    gx0_ = gz0_ = 0;
    gnx_ = gnz_ = 0;
    cellStart_.assign(1, 0);
    cellIds_.clear();
    if (nodes_.empty()) return;
    int x0 = INT32_MAX, x1 = INT32_MIN, z0 = INT32_MAX, z1 = INT32_MIN;
    for (const Node& n : nodes_) {
        x0 = std::min(x0, int(floorf(n.r.x0 / kCell))); x1 = std::max(x1, int(floorf(n.r.x1 / kCell)));
        z0 = std::min(z0, int(floorf(n.r.z0 / kCell))); z1 = std::max(z1, int(floorf(n.r.z1 / kCell)));
    }
    gx0_ = x0; gz0_ = z0; gnx_ = x1 - x0 + 1; gnz_ = z1 - z0 + 1;
    cellStart_.assign(size_t(gnx_) * gnz_ + 1, 0);
    auto each = [&](const Rect& r, auto&& f) {
        for (int cx = int(floorf(r.x0 / kCell)); cx <= int(floorf(r.x1 / kCell)); ++cx)
            for (int cz = int(floorf(r.z0 / kCell)); cz <= int(floorf(r.z1 / kCell)); ++cz) f(size_t(cx - gx0_) * gnz_ + size_t(cz - gz0_));
    };
    for (const Node& n : nodes_) each(n.r, [&](size_t c) { ++cellStart_[c + 1]; });
    for (size_t c = 1; c < cellStart_.size(); ++c) cellStart_[c] += cellStart_[c - 1];
    cellIds_.resize(cellStart_.back());
    std::vector<int> fill(cellStart_.begin(), cellStart_.end() - 1);
    for (size_t id = 0; id < nodes_.size(); ++id) each(nodes_[id].r, [&](size_t c) { cellIds_[fill[c]++] = int(id); });
}

template <class F> void Graph::ForCells(float x0, float x1, float z0, float z1, F&& f) const {
    if (!gnx_) return;
    const int cx0 = std::max(int(floorf(x0 / kCell)), gx0_), cx1 = std::min(int(floorf(x1 / kCell)), gx0_ + gnx_ - 1);
    const int cz0 = std::max(int(floorf(z0 / kCell)), gz0_), cz1 = std::min(int(floorf(z1 / kCell)), gz0_ + gnz_ - 1);
    for (int cx = cx0; cx <= cx1; ++cx)
        for (int cz = cz0; cz <= cz1; ++cz) {
            const size_t c = size_t(cx - gx0_) * gnz_ + size_t(cz - gz0_);
            for (int k = cellStart_[c]; k < cellStart_[c + 1]; ++k) f(cellIds_[k]);
        }
}

int Graph::NodeOfRecord(int record) const {
    auto it = recordNodes_.find(record);
    return it == recordNodes_.end() || it->second.empty() ? -1 : it->second.front();
}

template <class F> void Graph::Candidates(const Node& a, float range, F&& f) const {
    if (a.jumper) range = std::max(range, lim_.jumperGap);
    // Each node once: a node spanning several cells is marked when first seen.
    if (mark_.size() != nodes_.size()) mark_.assign(nodes_.size(), 0);
    if (++markGen_ == 0) { std::fill(mark_.begin(), mark_.end(), 0u); markGen_ = 1; }
    ForCells(a.r.x0 - range, a.r.x1 + range, a.r.z0 - range, a.r.z1 + range, [&](int id) {
        if (mark_[id] == markGen_) return;
        mark_[id] = markGen_;
        f(id);
    });
}

bool Graph::CanReach(const Node& a, const Node& b) const {
    const float g = GapXZ(a.r, b.r);
    const float dy = b.r.y1 - a.r.y1;
    // Between pieces of different sections only easy jumps count, Jumpers included: a launch aimed by
    // the level designer at their own next piece is no proof of reaching anything else.
    const Limits& L = hasCross_ && a.group != b.group ? cross_ : lim_;
    if (a.jumper && !(hasCross_ && a.group != b.group) && dy <= L.jumperUp && g <= L.jumperGap) return true;
    if (dy > L.up) return false;
    // Higher targets shorten the jump; lower ones lengthen it (more air time), up to 4 m extra.
    const float reach = dy > 0 ? L.gap * (1.f - 0.35f * dy / L.up) : L.gap + std::min(hasCross_ && a.group != b.group ? 1.5f : 4.f, 0.8f * sqrtf(-dy));
    return g <= reach;
}

void Graph::AddLink(int recordA, int recordB) {
    auto& v = links_[recordA];
    if (std::find(v.begin(), v.end(), recordB) == v.end()) v.push_back(recordB);
}

template <class F> void Graph::Linked(int node, F&& f) const {
    auto it = links_.find(nodes_[node].record);
    if (it == links_.end()) return;
    for (int rec : it->second) {
        auto n = recordNodes_.find(rec);
        if (n != recordNodes_.end()) for (int id : n->second) f(id);
    }
}

void Graph::EachNext(int node, const std::function<void(int)>& f) const {
    const Node& a = nodes_[size_t(node)];
    Candidates(a, lim_.gap + 4.f, [&](int v) { if (v != node && CanReach(a, nodes_[size_t(v)])) f(v); });
    Linked(node, [&](int v) { f(v); });
}

float Graph::Need(const Node& a, const Node& b) const {
    const float g = GapXZ(a.r, b.r);
    const float dy = b.r.y1 - a.r.y1;
    if (a.jumper && dy <= lim_.jumperUp && g <= lim_.jumperGap) return 0.f;
    if (dy > lim_.up) return dy - lim_.up > 15.f ? 1e9f : g + 2.f * (dy - lim_.up);
    if (dy > 0) return g / (1.f - 0.35f * dy / lim_.up);
    return std::max(0.f, g - std::min(4.f, 0.8f * sqrtf(-dy)));
}

void Graph::MinimaxTree(int from, int stopAt, std::vector<int>& prev, std::vector<float>& best) const {
    best.assign(nodes_.size(), 1e30f);
    prev.assign(nodes_.size(), -1);
    std::vector<char> done(nodes_.size(), 0);
    using Item = std::pair<float, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> q;
    best[from] = 0;
    q.push({0.f, from});
    while (!q.empty()) {
        auto [w, u] = q.top();
        q.pop();
        if (done[u]) continue;
        done[u] = 1;
        if (u == stopAt) break;
        auto relax = [&](int v, float need) {
            if (done[v] || need > 20.f) return;
            const float nw = std::max(w, need);
            if (nw < best[v]) { best[v] = nw; prev[v] = u; q.push({nw, v}); }
        };
        Candidates(nodes_[u], 20.f, [&](int v) { relax(v, Need(nodes_[u], nodes_[v])); });
        Linked(u, [&](int v) { relax(v, 0.f); });
    }
    for (size_t i = 0; i < nodes_.size(); ++i) if (!done[i]) best[i] = -1.f;
}

std::vector<int> Graph::Bottleneck(int from, int to, float& worst) const {
    worst = -1;
    if (from < 0 || to < 0) return {};
    std::vector<float> best;
    std::vector<int> prev;
    MinimaxTree(from, to, prev, best);
    if (best[to] < 0) return {};
    worst = best[to];
    std::vector<int> path;
    for (int v = to; v >= 0; v = prev[v]) path.push_back(v);
    std::reverse(path.begin(), path.end());
    return path;
}

int Graph::Under(Vec3 p, float below, float slack) const {
    int best = -1;
    ForCells(p.x - slack, p.x + slack, p.z - slack, p.z + slack, [&](int id) {
        const Rect& r = nodes_[id].r;
        if (p.x < r.x0 - slack || p.x > r.x1 + slack || p.z < r.z0 - slack || p.z > r.z1 + slack) return;
        if (r.y1 > p.y + 0.6f || r.y1 < p.y - below) return;
        if (best < 0 || r.y1 > nodes_[best].r.y1) best = id;
    });
    return best;
}

int Graph::Support(Vec3 p) const {
    // Called a few times per level: a plain search is fine. First a piece under the point...
    int best = -1;
    for (size_t i = 0; i < nodes_.size(); ++i) {
        const Rect& r = nodes_[i].r;
        if (p.x < r.x0 - 1.5f || p.x > r.x1 + 1.5f || p.z < r.z0 - 1.5f || p.z > r.z1 + 1.5f) continue;
        if (r.y1 > p.y + 0.6f || r.y1 < p.y - 6.f) continue;
        if (best < 0 || r.y1 > nodes_[best].r.y1) best = int(i);
    }
    if (best >= 0) return best;
    // ...else the nearest piece within 2.5 m (a checkpoint is only touched up close).
    float bd = 2.5f;
    for (size_t i = 0; i < nodes_.size(); ++i) {
        const Rect& r = nodes_[i].r;
        const float dx = std::max(0.f, std::max(r.x0 - p.x, p.x - r.x1));
        const float dz = std::max(0.f, std::max(r.z0 - p.z, p.z - r.z1));
        const float dy = std::max(0.f, std::max(r.y0 - p.y, p.y - r.y1));
        const float d = sqrtf(dx * dx + dy * dy + dz * dz);
        if (d < bd) { bd = d; best = int(i); }
    }
    return best;
}

std::vector<float> Graph::Distances(int from) const {
    std::vector<float> dist(nodes_.size(), -1.f);
    if (from < 0 || from >= int(nodes_.size())) return dist;
    using Item = std::pair<float, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> q;
    std::vector<float> best(nodes_.size(), 1e30f);
    best[from] = 0;
    q.push({0.f, from});
    while (!q.empty()) {
        auto [d, u] = q.top();
        q.pop();
        if (dist[u] >= 0) continue;
        dist[u] = d;
        const Node& a = nodes_[u];
        const Vec3 ca = Centre(a.r);
        auto relax = [&](int v) {
            if (dist[v] >= 0) return;
            const Vec3 cb = Centre(nodes_[v].r);
            const float nd = d + sqrtf((ca.x - cb.x) * (ca.x - cb.x) + (ca.y - cb.y) * (ca.y - cb.y) + (ca.z - cb.z) * (ca.z - cb.z));
            if (nd < best[v]) { best[v] = nd; q.push({nd, v}); }
        };
        Candidates(a, lim_.gap + 4.f, [&](int v) { if (CanReach(a, nodes_[v])) relax(v); });
        Linked(u, relax);
    }
    return dist;
}

int StartNode(const Graph& g, const level::Level& lv) { return g.Under(Spawn(lv), 40.f); }

int TargetNode(const Graph& g, const level::Level& lv, const Elements& el, int record) {
    const Record& r = lv.records[record];
    int n = el.Of(r.element) == kExit ? g.NodeOfRecord(record) : -1;
    return n >= 0 ? n : g.Support(r.a);
}

std::vector<std::pair<int, int>> LearnLinks(const level::Level& lv, const Elements& el, const Limits& lim, int& unresolved) {
    Graph g;
    g.Build(lv.records, el, lim);
    std::vector<std::pair<int, int>> links;
    unresolved = 0;
    const int start = StartNode(g, lv);
    std::vector<int> targets;
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const Kind k = lv.records[i].kind == 1 ? el.Of(lv.records[i].element) : kOther;
        if (k == kSave || k == kExit) targets.push_back(TargetNode(g, lv, el, int(i)));
    }
    if (start < 0) { unresolved = int(targets.size()); return links; }
    // Each round: the easiest routes from the start (one minimax search), and for every target the rules
    // can't reach yet, the moves on its route that the rules don't allow become links. One or two
    // rounds per level.
    for (int round = 0; round < 6; ++round) {
        const auto dist = g.Distances(start);
        std::vector<int> todo;
        for (int t : targets) if (t >= 0 && dist[t] < 0) todo.push_back(t);
        if (todo.empty()) break;
        std::vector<int> prev;
        std::vector<float> best;
        g.MinimaxTree(start, -1, prev, best);
        bool added = false;
        const auto& nodes = g.Nodes();
        for (int t : todo) {
            for (int v = t; v >= 0 && prev[v] >= 0; v = prev[v]) {
                const auto& a = nodes[prev[v]];
                const auto& b = nodes[v];
                if (a.record == b.record || dist[prev[v]] >= 0 && dist[v] >= 0) continue;
                // Allowed by the rules, or already linked: nothing to learn.
                const float need = g.Need(a, b);
                const bool rulesOk = b.r.y1 - a.r.y1 <= lim.up && need <= lim.gap;
                if (rulesOk || std::find(links.begin(), links.end(), std::make_pair(a.record, b.record)) != links.end()) continue;
                links.push_back({a.record, b.record});
                g.AddLink(a.record, b.record);
                added = true;
            }
        }
        if (!added) break;
    }
    const auto dist = g.Distances(start);
    for (int t : targets) unresolved += t < 0 || dist[t] < 0;
    return links;
}

}  // namespace levelwalk

namespace levelwalk {
std::vector<int> Graph::Route(int from, int to) const {
    if (from < 0 || to < 0 || from >= int(nodes_.size()) || to >= int(nodes_.size())) return {};
    using Item = std::pair<float, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> q;
    std::vector<float> best(nodes_.size(), 1e30f);
    std::vector<int> prev(nodes_.size(), -1);
    std::vector<char> done(nodes_.size(), 0);
    best[from] = 0;
    q.push({0.f, from});
    while (!q.empty()) {
        auto [d, u] = q.top();
        q.pop();
        if (done[u]) continue;
        done[u] = 1;
        if (u == to) break;
        const Node& a = nodes_[u];
        const Vec3 ca = Centre(a.r);
        auto relax = [&](int v) {
            if (done[v]) return;
            const Vec3 cb = Centre(nodes_[v].r);
            const float nd = d + sqrtf((ca.x - cb.x) * (ca.x - cb.x) + (ca.y - cb.y) * (ca.y - cb.y) + (ca.z - cb.z) * (ca.z - cb.z));
            if (nd < best[v]) { best[v] = nd; prev[v] = u; q.push({nd, v}); }
        };
        Candidates(a, lim_.gap + 4.f, [&](int v) { if (CanReach(a, nodes_[v])) relax(v); });
        Linked(u, relax);
    }
    if (!done[to]) return {};
    std::vector<int> path;
    for (int v = to; v >= 0; v = prev[v]) path.push_back(v);
    std::reverse(path.begin(), path.end());
    return path;
}
}  // namespace levelwalk
