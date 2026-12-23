#pragma once
// What the clips can't have: things that hang on a hero and have weight (ears, tail, bow, basket, hat, sack, beard), eyes that blink and look
// at what is near, a body that gives when he lands. Pure maths on the bones as the shader gets them (see foot_fit_math.hpp: model space, +y up,
// he faces -z), once a picture after the clip has posed him; for the Deluxe heroes. Unit-tested; the viewer (preview_scene.hpp) runs the same.
#include <string>

#include "anim/foot_fit_math.hpp"

namespace scit::anim::life {

using namespace footfit;
constexpr float kDeg = 0.01745329f;
inline Mat About(V axis, float degrees) {
    axis = Norm(axis);
    const float c = std::cos(degrees * kDeg), s = std::sin(degrees * kDeg), k = 1.f - c, x = axis[0], y = axis[1], z = axis[2];
    Mat r;
    r.m[0][0] = c + k * x * x; r.m[0][1] = k * x * y - s * z; r.m[0][2] = k * x * z + s * y;
    r.m[1][0] = k * x * y + s * z; r.m[1][1] = c + k * y * y; r.m[1][2] = k * y * z - s * x;
    r.m[2][0] = k * x * z - s * y; r.m[2][1] = k * y * z + s * x; r.m[2][2] = c + k * z * z;
    return r;
}
struct Rigid { Mat r; V t{ 0, 0, 0 }; };                                                  // p' = r p + t
inline V On(const Rigid& a, V p) { return Mul(a.r, p) + a.t; }
inline Rigid Then(const Rigid& second, const Rigid& first) { return { Mul(second.r, first.r), Mul(second.r, first.t) + second.t }; }
inline Rigid TurnAt(const Mat& r, V at) { return { r, at - Mul(r, at) }; }

// ---- who he is ----
struct Link { size_t bone = 0; V joint{}, tip{}; float stiff = 0, damp = 0, air = 0, most = 0; bool first = false; };   // joint, tip: in the unposed model
struct Eye { size_t ball = 0, lid = 0; V at{}; };
struct Body {
    std::vector<int> parent;
    Bind bind;
    std::vector<Link> links;
    std::vector<Eye> eyes;
    size_t head = 0, spine = 0, nose = 999, arm[2] = { 0, 0 }, elbow = 999, wrist = 999, brow[2] = { 0, 0 };
    float shut = 0;                                                                        // degrees a lid turns to close
    std::vector<size_t> withHead;                                                          // bones the old model leaves unused: they are his head's
    bool rabbit = false;
    explicit operator bool() const { return !links.empty(); }
};
constexpr size_t kSantaBeard = 36;             // no point of the shipped model hangs on it
constexpr float kLidOpenRosso = 64.f;          // degrees the lid's edge is above straight ahead in the model

inline Body Know(const std::vector<std::string>& names, const std::vector<int>& parents, const std::vector<std::array<float, 16>>& inverse) {
    Body b;
    if (names.size() != inverse.size() || parents.size() != names.size() || names.size() < 48) return b;
    const auto find = [&](const char* n) { for (size_t i = 0; i < names.size(); ++i) if (names[i] == n) return i; return names.size(); };
    b.parent = parents;
    b.bind = BindPositions(inverse);
    // (the rabbit's old bones carry a scale)
    for (size_t i = 0; i < b.bind.size(); ++i) for (size_t j = 0; j < 3; ++j) {
        const float* r = &inverse[i][j * 4];
        b.bind[i][j] /= std::max(1e-9f, r[0] * r[0] + r[1] * r[1] + r[2] * r[2]);
    }
    b.head = find("Bip01Head"); b.spine = find("Bip01Spine1"); b.arm[0] = find("Bip01LUpperArm"); b.arm[1] = find("Bip01RUpperArm");
    b.elbow = find("Bip01LForearm");
    b.wrist = find("Bip01LHand");
    b.brow[0] = find("KnochenAugenbraun1"); b.brow[1] = find("KnochenAugenbraun2");
    if (std::max({ b.head, b.spine, b.arm[0], b.arm[1], b.brow[0], b.brow[1] }) >= names.size()) return {};
    const auto chain = [&](std::vector<const char*> n, float stiff, float damp, float air, float most, float last) {
        for (size_t k = 0; k < n.size(); ++k) {
            const size_t i = find(n[k]), next = k + 1 < n.size() ? find(n[k + 1]) : names.size();
            if (i >= names.size()) return;
            Link l{ i, b.bind[i], {}, stiff, damp, air, most, k == 0 };
            if (next < names.size()) l.tip = b.bind[next];
            else l.tip = b.bind[i] + Norm(b.bind[i] - b.bind[size_t(std::max(0, parents[i]))]) * last;
            stiff *= 0.80f; damp *= 0.90f; most *= 1.12f;                                  // looser toward the end
            b.links.push_back(l);
        }
    };
    const auto hung = [&](size_t bone, V joint, V tip, float stiff, float damp, float air, float most) {
        if (bone < names.size()) b.links.push_back({ bone, joint, tip, stiff, damp, air, most, true });
    };
    b.rabbit = find("Bip01Ponytail21") < names.size();
    if (b.rabbit) {
        for (const char* ear : { "Bip01Ponytail1", "Bip01Ponytail2" }) {
            const std::string e = ear;
            const std::string n[4] = { e, e + "1", e + "2", e + "3" };
            chain({ n[0].c_str(), n[1].c_str(), n[2].c_str(), n[3].c_str() }, 260.f, 13.f, 0.10f, 17.f, 0.14f);
        }
        chain({ "Bip01Tail", "Bip01Tail1" }, 300.f, 9.f, 0.05f, 20.f, 0.08f);
        hung(find("Box02"), { -0.078f, -0.330f, 0.04f }, { -0.078f, -0.45f, 0.02f }, 340.f, 10.f, 0.04f, 15.f);
        hung(find("Object01"), { -0.42f, -0.315f, 0.148f }, { -0.42f, -0.60f, 0.148f }, 120.f, 4.6f, 0.05f, 24.f);
        b.nose = find("Box03");
        const size_t balls[2] = { find("Cone02"), find("Cone01") };
        for (int s = 0; s < 2; ++s) if (balls[s] < names.size()) b.eyes.push_back({ balls[s], b.brow[1 - s], { s ? -0.156f : 0.f, 0.f, 0.f } });
        b.shut = kLidOpenRosso + 34.f;
    } else {
        chain({ "Bip01Ponytail1", "Bip01Ponytail11", "Bip01Ponytail12", "Bip01Ponytail13", "Bip01Ponytail14" }, 200.f, 11.f, 0.10f, 8.f, 0.10f);
        chain({ "Box25", "Box26", "Box27", "Box28" }, 170.f, 7.5f, 0.02f, 7.f, 0.09f);
        hung(kSantaBeard, { 0.f, 0.925f, -0.10f }, { 0.f, 0.76f, -0.18f }, 220.f, 10.f, 0.09f, 20.f);
        b.withHead = { kSantaBeard };
    }
    return b;
}

// ---- what happens to him (from the game, or the viewer's) ----
struct Motion {
    float dt = 0.f;
    V feet{};                      // in the level, metres
    float turn = 180.f;            // degrees that take the model's axes to the level's
    float size = 1.5f;             // metres in a model unit
    bool ground = true, look = false, sway = true, edge = false, cheer = false;   // edge: he stands with his toes over nothing
    V at{};                        // what he looks at, in the level
    int hurry = 0;                 // for pictures: 1 = no waiting, blink now
};
struct Point { V p{}, v{}, goal{}; };
struct State {
    bool on = false;
    std::vector<Point> point;
    std::vector<Rigid> move;       // what is done to each bone after the clip
    std::vector<Mat> own;          // ... and what turns it in the unposed model (eyeballs, lids)
    V feet{}, speed{};
    float turn = 0, spin = 0;
    float yaw = 0, pitch = 0, eyeYaw = 0, eyePitch = 0, glance = 0, glanceUp = 0, untilGlance = 1.f;
    float untilSniff = 2.f, sniff = 0.f, untilBlink = 1.5f, blink = 0.f, shut = 0.f, wide = 0.f, squash = 0.f, squashing = 0.f, wave = 0.f, waving = 0.f, fall = 0.f, cheer = 0.f, cheering = 0.f;
    bool ground = true;
    uint32_t dice = 77;
    float Any() { dice = dice * 1664525u + 1013904223u; return float(dice >> 8) / 16777216.f; }
};
inline V ToLevel(const Motion& m, V p, float unit) {
    const float a = m.turn * kDeg, c = std::cos(a), s = std::sin(a), k = m.size / unit;
    return m.feet + V{ (c * p[0] + s * p[2]) * k, p[1] * k, (-s * p[0] + c * p[2]) * k };
}
inline V WayToModel(const Motion& m, V p) {
    const float a = m.turn * kDeg, c = std::cos(a), s = std::sin(a);
    return { c * p[0] - s * p[2], p[1], s * p[0] + c * p[2] };
}
inline float Wrap(float a) { while (a > 180.f) a -= 360.f; while (a < -180.f) a += 360.f; return a; }
inline float Near(float dt, float tau) { return 1.f - std::exp(-dt / tau); }

// Once a picture. `m`: the bones of the clip (and the floor).
inline void Step(const Body& b, State& s, const std::vector<skin::Bone34>& m, const Motion& now) {
    if (m.size() + 2 < b.parent.size() || m.size() <= b.head) return;
    const float unit = ScaleOf(m[b.head]), dt = std::clamp(now.dt, 0.f, 0.05f);
    const bool fresh = !s.on || Len(now.feet - s.feet) > 2.5f || now.dt > 0.5f;
    if (fresh) {
        const uint32_t dice = s.dice;
        s = {};
        s.dice = dice;
        s.point.resize(b.links.size());
        s.own.resize(b.parent.size());
        s.feet = now.feet; s.turn = now.turn; s.on = true; s.ground = now.ground;
    }
    s.move.assign(b.parent.size(), {});
    const V was = s.speed;
    if (dt > 0.f && !fresh) {
        s.speed = s.speed + ((now.feet - s.feet) * (1.f / dt) - s.speed) * Near(dt, 0.03f);
        s.spin += (std::clamp(Wrap(now.turn - s.turn) / dt, -500.f, 500.f) - s.spin) * Near(dt, 0.08f);
    }
    s.feet = now.feet; s.turn = now.turn;

    // The body gives when he lands, and stretches a little as he leaves the floor.
    if (now.sway && now.ground && !s.ground) { s.squashing += std::clamp(-was[1] * 0.30f, 0.f, 3.4f); if (s.fall > 0.55f) s.blink = std::max(s.blink, 0.14f); }
    if (now.sway && !now.ground && s.ground && s.speed[1] > 1.f) s.squashing -= 1.5f;
    s.ground = now.ground;
    s.fall = now.ground ? 0.f : s.fall + dt * (s.speed[1] < -1.f ? 1.f : 0.f);
    for (float left = dt; left > 0.f; left -= 0.004f) {
        const float h = std::min(left, 0.004f);
        s.squashing += (-420.f * s.squash - 17.f * s.squashing) * h;
        s.squash = std::clamp(s.squash + s.squashing * h, -0.07f, 0.12f);
    }

    // Where he looks: at what is near him, else ahead; into a turn; and now and then his eyes wander.
    float toYaw = 0.f, toPitch = 0.f;
    const V headAt = At(m[b.head], b.bind[b.head]);
    V face{ -m[b.head].r[0][2], -m[b.head].r[1][2], -m[b.head].r[2][2] };
    const float faces = std::atan2(-face[0], -face[2]) / kDeg;                             // + = to his right
    if (now.look) {
        const V d = WayToModel(now, now.at - ToLevel(now, headAt, unit));
        const float flat = std::sqrt(d[0] * d[0] + d[2] * d[2]), yaw = std::atan2(-d[0], -d[2]) / kDeg;
        if (flat > 0.35f && std::fabs(yaw) < 105.f) {
            toYaw = std::clamp(Wrap(yaw - faces), -58.f, 58.f);
            toPitch = std::clamp(std::atan2(d[1], flat) / kDeg, -32.f, 32.f);
        }
    } else if (now.ground && now.sway) toYaw = std::clamp(s.spin * 0.11f, -24.f, 24.f);
    s.yaw += (0.62f * toYaw - s.yaw) * Near(dt, 0.16f);
    s.pitch += (0.55f * toPitch - s.pitch) * Near(dt, 0.18f);
    if ((s.untilGlance -= dt) < 0.f) {
        s.glance = s.Any() < 0.45f ? 0.f : (s.Any() - 0.5f) * 34.f; s.glanceUp = s.glance == 0.f ? 0.f : (s.Any() - 0.5f) * 10.f;
        s.untilGlance = s.glance == 0.f ? 1.2f + 2.6f * s.Any() : 0.5f + 0.9f * s.Any();
    }
    const bool wander = b.rabbit && !now.look;   // (Santa's do so by themselves)
    const float ex = std::clamp((b.rabbit || now.look ? toYaw - s.yaw : 0.f) + (wander ? s.glance : 0.f), -24.f, 24.f), ey = std::clamp((b.rabbit || now.look ? toPitch - s.pitch : 0.f) + (wander ? s.glanceUp : 0.f), -14.f, 14.f);
    s.eyeYaw += (ex - s.eyeYaw) * Near(dt, 0.035f);
    s.eyePitch += (ey - s.eyePitch) * Near(dt, 0.035f);
    if ((s.untilBlink -= dt) < 0.f) { s.blink = std::max(s.blink, 0.15f); s.untilBlink = s.Any() < 0.18f ? 0.28f : 2.f + 3.6f * s.Any(); }
    if (now.hurry == 1) s.blink = 0.075f;
    if ((s.untilSniff -= dt) < 0.f) { s.sniff = 0.6f; s.untilSniff = 2.5f + 4.f * s.Any(); }   // a rabbit's nose
    s.sniff = std::max(0.f, s.sniff - dt);
    s.wide += ((s.fall > 0.35f || now.edge ? 1.f : 0.f) - s.wide) * Near(dt, 0.08f);
    s.shut = s.blink > 0.f ? std::sin(3.14159f * std::clamp(s.blink / 0.15f, 0.f, 1.f)) : 0.f;
    s.blink = std::max(0.f, s.blink - dt);
    for (const Eye& e : b.eyes) {
        s.own[e.ball] = Mul(About({ 0, 1, 0 }, s.eyeYaw), About({ 1, 0, 0 }, s.eyePitch));   // (+ = to his right: about +y, as -z goes to -x)
        s.own[e.lid] = About({ 1, 0, 0 }, (0.35f * s.eyePitch + 14.f * s.wide) * (1.f - s.shut) - b.shut * s.shut);   // it goes a little with the eye; wide open when he falls
    }

    // At an edge he waves his arms for balance.
    s.wave += ((now.edge ? 1.f : 0.f) - s.wave) * Near(dt, now.edge ? 0.10f : 0.16f);
    s.waving += dt * 11.f;
    // Glad, whatever else he does: the fist of the free arm goes up, and up again.
    s.cheer += ((now.cheer ? 1.f : 0.f) - s.cheer) * Near(dt, now.cheer ? 0.07f : 0.14f);
    s.cheering = s.cheer > 0.02f ? s.cheering + dt : 0.f;

    // Down the skeleton: what moves a bone moves what hangs on it.
    size_t at = 0;
    std::vector<int> linkOf(b.parent.size(), -1);
    for (const Link& l : b.links) linkOf[l.bone] = int(at++);
    const V wind{ s.speed[0], s.speed[1] * 2.2f, s.speed[2] };
    const auto borrowed = [&](size_t i) { return std::find(b.withHead.begin(), b.withHead.end(), i) != b.withHead.end(); };
    for (int pass = 0; pass < 2; ++pass) for (size_t i = 0; i < std::min(m.size(), b.parent.size()); ++i) {   // those lent to the head after it
        if (borrowed(i) != (pass == 1)) continue;
        const int up = pass ? int(b.head) : b.parent[i];
        Rigid d = up >= 0 && size_t(up) < s.move.size() ? s.move[size_t(up)] : Rigid{};
        if (i == b.head) d = Then(TurnAt(Mul(About({ 0, 1, 0 }, s.yaw), About({ 1, 0, 0 }, s.pitch)), On(d, headAt)), d);
        for (int k = 0; k < 2; ++k) if (i == b.arm[k] && s.wave > 0.01f) {
            const float mine = k ? -1.f : 1.f, w = s.waving + (k ? 1.9f : 0.f), much = s.wave * (k ? 0.45f : 1.f);
            d = Then(TurnAt(Mul(About({ 1, 0, 0 }, 26.f * much * std::cos(w)), About({ 0, 0, 1 }, mine * much * (62.f + 24.f * std::sin(w)))), On(d, At(m[i], b.bind[i]))), d);
        }
        if ((i == b.arm[0] || i == b.elbow) && s.cheer > 0.01f && b.elbow < b.bind.size() && b.wrist < b.bind.size()) {
            const bool fore = i == b.elbow;
            const V at0 = On(d, At(m[i], b.bind[i])), way = Norm(On(d, At(m[i], b.bind[fore ? b.wrist : b.elbow])) - at0);
            const float pump = 0.5f - 0.5f * std::cos(s.cheering * 14.f);
            const V high = fore ? Norm(V{ 0.10f, 0.98f, -0.10f }) : Norm(V{ 0.55f + 0.30f * pump, 0.85f - 0.55f * pump, -0.05f - 0.10f * pump });   // (his left is +x, ahead -z)
            const float full = std::acos(std::clamp(Dot(way, high), -1.f, 1.f)) / kDeg;
            V axis = Cross(way, high);
            if (Len(axis) < 1e-3f) axis = V{ 0.f, 0.f, 1.f };
            d = Then(TurnAt(About(axis, full * s.cheer), at0), d);
        }
        if (linkOf[i] >= 0) {
            const Link& l = b.links[size_t(linkOf[i])];
            const skin::Bone34& bone = pass ? m[b.head] : m[i];
            const V joint = On(d, At(bone, l.joint)), tip = On(d, At(bone, l.tip));
            const V J = ToLevel(now, joint, unit), G = ToLevel(now, tip, unit);
            Point& p = s.point[size_t(linkOf[i])];
            if (fresh || !now.sway) p = { G, s.speed, G };   // (without the Deluxe animations nothing sways)
            const V from = p.goal, step = G - from;
            for (float left = dt; left > 0.f; left -= 0.004f) {
                const float h = std::min(left, 0.004f);
                p.goal = from + step * ((dt - left + h) / dt);                             // it goes there evenly: the same at every picture rate
                // Pulled to its place; slowed against him, and a little against the air.
                const V a = (p.goal - p.p) * l.stiff - (p.v - s.speed) * (l.damp) - wind * (l.damp * l.air);
                p.v = p.v + a * h;
                p.p = p.p + p.v * h;
            }
            p.goal = G;
            const V bone0 = G - J;
            V bone1 = p.p - J;
            const float len = Len(bone0), angle = std::acos(std::clamp(Dot(Norm(bone0), Norm(bone1)), -1.f, 1.f)) / kDeg;
            if (len > 1e-5f && angle > 0.01f) {
                // Softly up to the most it bends.
                const float bend = l.most * std::tanh(angle / l.most);
                const V to = Mul(About(Cross(bone0, bone1), bend), Norm(bone0));
                p.p = J + Norm(bone1) * len;
                if (angle > 75.f) { p.p = J + Mul(About(Cross(bone0, bone1), 75.f), Norm(bone0)) * len; p.v = s.speed; }
                d = Then(TurnAt(FromTo(tip - joint, WayToModel(now, to)), joint), d);
            } else p.p = G;
        }
        s.move[i] = d;
    }
}

// In every pass of the picture.
inline void Apply(const Body& b, const State& s, std::vector<skin::Bone34>& m) {
    if (!s.on || s.move.size() != b.parent.size() || m.size() + 2 < b.parent.size() || m.size() <= b.head) return;
    const skin::Bone34 head = m[b.head];
    for (size_t i : b.withHead) if (i < m.size()) m[i] = head;
    const auto turnFirst = [&](size_t i, V at, const Mat& r) {   // turned in the unposed model, about `at`
        if (i >= m.size()) return;
        const V t = at - Mul(r, at);
        skin::Bone34 o{};
        for (size_t a = 0; a < 3; ++a) {
            for (size_t c = 0; c < 3; ++c) o.r[a][c] = m[i].r[a][0] * r.m[0][c] + m[i].r[a][1] * r.m[1][c] + m[i].r[a][2] * r.m[2][c];
            o.r[a][3] = m[i].r[a][0] * t[0] + m[i].r[a][1] * t[1] + m[i].r[a][2] * t[2] + m[i].r[a][3];
        }
        m[i] = o;
    };
    for (const Eye& e : b.eyes) { turnFirst(e.ball, e.at, s.own[e.ball]); turnFirst(e.lid, e.at, s.own[e.lid]); }
    if (b.nose < b.bind.size() && s.sniff > 0.f) turnFirst(b.nose, b.bind[b.nose] + V{ 0.f, 0.f, 0.05f }, About({ 1, 0, 0 }, 7.f * std::sin(s.sniff * 31.4159f) * std::sin(s.sniff * 5.236f)));
    if (!b.rabbit && s.wide > 0.01f) for (size_t i : b.brow) if (i < m.size())
        for (size_t a = 0; a < 3; ++a) m[i].r[a][3] += m[i].r[a][1] * 0.016f * s.wide;        // up
    const float tall = 1.f - s.squash, broad = 1.f + 0.55f * s.squash;
    for (size_t i = 0; i < m.size() && i < s.move.size(); ++i) {
        const Rigid& d = s.move[i];
        skin::Bone34 o{};
        for (size_t a = 0; a < 3; ++a) {
            for (size_t c = 0; c < 4; ++c) o.r[a][c] = d.r.m[a][0] * m[i].r[0][c] + d.r.m[a][1] * m[i].r[1][c] + d.r.m[a][2] * m[i].r[2][c];
            o.r[a][3] += d.t[a];
            const float k = a == 1 ? tall : broad;
            for (size_t c = 0; c < 4; ++c) o.r[a][c] *= k;
        }
        m[i] = o;
    }
}

// ---- Santa's own additions ----
// His eyes are two flat lenses with one small picture, white with the iris in the middle. The game itself blinks for him, moves that
// picture about and lays his lids over it, half shut at rest (CEyeDynamics, 0x25780; the textures eyes_lid_01): all of that stays the
// game's. Only when something is near is the iris drawn a little further towards it. RGBA in, RGBA out; nothing near: the same picture.
inline void EyePicture(const std::vector<uint8_t>& eye, uint32_t w, uint32_t h, const State& s, std::vector<uint8_t>& out) {
    out = eye;
    const int du = int(std::lround(std::clamp(s.eyeYaw * 0.0045f, -0.08f, 0.08f) * float(w))), dv = int(std::lround(std::clamp(s.eyePitch * 0.0045f, -0.05f, 0.05f) * float(h)));
    if (!du && !dv) return;
    for (int y = 0; y < int(h); ++y) for (int x = 0; x < int(w); ++x)
        std::memcpy(&out[(size_t(y) * w + size_t(x)) * 4], &eye[(size_t(std::clamp(y + dv, 0, int(h) - 1)) * w + size_t(std::clamp(x + du, 0, int(w) - 1))) * 4], 4);
}
// How much of a point of his head goes with the beard.
inline float BeardShare(V p) { return Ease(0.93f, 0.80f, p[1]) * Ease(0.06f, -0.04f, p[2]); }
// A lid over an eye, wide open: a shell about the eye's middle, its edge first. put(point, normal, 0 the edge .. 1 the back).
template <class Put, class Tri> void Lid(V mid, float R, float open, uint32_t first, Put put, Tri tri) {
    constexpr int kAcross = 16, kAlong = 12;
    for (int i = 0; i <= kAlong; ++i) for (int j = 0; j <= kAcross; ++j) {
        // From the edge in front up and over to the back. The first row turns in, so it has a thickness.
        const float along = float(i) / kAlong, t = (open + std::max(0.f, along - 1.f / kAlong) * 112.f) * kDeg, a = (float(j) / kAcross - 0.5f) * 172.f * kDeg;
        const float r = R * (i == 0 ? 1.005f : 1.075f + 0.05f * std::sin(3.14159f * std::min(1.f, along * 2.5f)));
        const V d{ std::sin(a), std::cos(a) * std::sin(t), -std::cos(a) * std::cos(t) };
        put(mid + d * r, i == 0 ? Norm(d * 0.4f + V{ 0, -std::cos(t), -std::sin(t) }) : Norm(d), along, float(j) / kAcross);
    }
    for (int i = 0; i < kAlong; ++i) for (int j = 0; j < kAcross; ++j) {
        const uint32_t a = first + uint32_t(i * (kAcross + 1) + j), c = a + kAcross + 1;
        tri(a, c, a + 1); tri(a + 1, c, c + 1);
    }
}
} // namespace scit::anim::life
