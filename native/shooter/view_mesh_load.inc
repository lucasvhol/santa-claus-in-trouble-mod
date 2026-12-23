// v106 Blizzard, "Original": how the Chimney Shotgun is fed (included by view_mesh.cpp after view_mesh_moves.inc). The hearth in
// its side is a stove: the grate falls open, two shells go in like logs, nose first, and the grate is shut again. His left
// hand is a second one for it, that holds a shell between the thumb and the mitten; on the way from the pump and back to
// it the hand is closed in a few steps, each made once with the weapon (the knit is one skin, it cannot be bent).
const Model& RoundModel(math::Gun g);
namespace load1 {

using hand::V3;
constexpr int kSteps = 6;
constexpr float kShell = 1.3f, kNose = .0403f, kTail = .0416f;   // how large a shell is drawn; from its middle to its ends
constexpr V3 kGrip{ -.006f, -.0325f, .1500f };                    // the shell's middle in the hand's own frame, along the hand

struct Turned { float w = 1.f, x = 0.f, y = 0.f, z = 0.f; };
Turned Of(const M34& m) {
    const auto& r = m.r;
    Turned q;
    const float t = r[0][0] + r[1][1] + r[2][2];
    if (t > 0.f) { const float s = std::sqrt(t + 1.f) * 2.f; q = { .25f * s, (r[2][1] - r[1][2]) / s, (r[0][2] - r[2][0]) / s, (r[1][0] - r[0][1]) / s }; }
    else if (r[0][0] > r[1][1] && r[0][0] > r[2][2]) { const float s = std::sqrt(1.f + r[0][0] - r[1][1] - r[2][2]) * 2.f; q = { (r[2][1] - r[1][2]) / s, .25f * s, (r[0][1] + r[1][0]) / s, (r[0][2] + r[2][0]) / s }; }
    else if (r[1][1] > r[2][2]) { const float s = std::sqrt(1.f + r[1][1] - r[0][0] - r[2][2]) * 2.f; q = { (r[0][2] - r[2][0]) / s, (r[0][1] + r[1][0]) / s, .25f * s, (r[1][2] + r[2][1]) / s }; }
    else { const float s = std::sqrt(1.f + r[2][2] - r[0][0] - r[1][1]) * 2.f; q = { (r[1][0] - r[0][1]) / s, (r[0][2] + r[2][0]) / s, (r[1][2] + r[2][1]) / s, .25f * s }; }
    return q;
}
M34 Between(const Turned& a, Turned b, float u) {
    float c = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z;
    if (c < 0.f) { b = { -b.w, -b.x, -b.y, -b.z }; c = -c; }
    const float at = std::acos(std::min(1.f, c)), sn = std::sin(at), p = sn < 1e-4f ? 1.f - u : std::sin((1.f - u) * at) / sn, q = sn < 1e-4f ? u : std::sin(u * at) / sn;
    const float w = a.w * p + b.w * q, x = a.x * p + b.x * q, y = a.y * p + b.y * q, z = a.z * p + b.z * q;
    M34 m;
    m.r[0][0] = 1 - 2 * (y * y + z * z); m.r[0][1] = 2 * (x * y - w * z); m.r[0][2] = 2 * (x * z + w * y);
    m.r[1][0] = 2 * (x * y + w * z); m.r[1][1] = 1 - 2 * (x * x + z * z); m.r[1][2] = 2 * (y * z - w * x);
    m.r[2][0] = 2 * (x * z - w * y); m.r[2][1] = 2 * (y * z + w * x); m.r[2][2] = 1 - 2 * (x * x + y * y);
    return m;
}

hand::Pose Pinch() {
    hand::Pose p;
    p.rod = .014f; p.open = 6.5f; p.index = 6.5f; p.seat = .10f; p.spread = 0.f;
    p.thumb1 = { -.30f, -.80f, .52f }; p.thumb2 = { .30f, -.42f, .86f };
    return p;
}
// Which way his hand goes in: the fingers toward the hearth and a little up, the thumb on top, the palm toward him.
M34 Feeding() {
    const V3 z = Unit(V3{ .76f, .50f, .32f }), up{ -.55f, 1.f, -.25f }, x = Unit(up - z * Dot(up, z)), y = Cross(z, x);
    M34 m;
    const V3 way[3] = { x, y, z };
    for (int k = 0; k < 3; ++k) { m.r[0][k] = way[k].x; m.r[1][k] = way[k].y; m.r[2][k] = way[k].z; }
    return m;
}
// Asked for while the weapon is built: `ask` is his hand on the pump. The hands become parts of the weapon that are only
// drawn here (kFeed and on), so they are stored with it (tools/bake_blizzard.cpp).
void Learn(Model& mo, const ArmAsk& ask, const hand::Pose& to, float wide) {   // wide: how much more open the hand is on its way
    const hand::V3 rod = hand::RodAt(ask.pose);
    mo.leftAt = ask.at;
    mo.leftRod[0] = rod.x; mo.leftRod[1] = rod.y; mo.leftRod[2] = rod.z;
    mo.hasGloves = true;
    for (int i = 0; i < kSteps; ++i) {
        const float u = float(i) / float(kSteps - 1);
        const auto mix = [u](float a, float b) { return a + (b - a) * u; };
        const auto mix3 = [&](V3 a, V3 b) { return V3{ mix(a.x, b.x), mix(a.y, b.y), mix(a.z, b.z) }; };
        const auto open = [&](float a, float b) { return 1.f / mix(1.f / a, 1.f / b); };   // (how far the fingers are open goes with one over it)
        hand::Pose p = ask.pose;
        p.rod = mix(p.rod, to.rod); p.index = open(std::max(p.index, p.open), to.index); p.open = open(p.open, to.open); p.seat = mix(p.seat, to.seat);
        p.thumb1 = mix3(p.thumb1, to.thumb1); p.thumb2 = mix3(p.thumb2, to.thumb2);
        if (const float more = 1.f + wide * std::sin(kPi * std::min(1.f, u * 1.02f)); wide > 0.f && i > 0 && i + 1 < kSteps) { p.open *= more; p.index *= more; }
        const hand::Mesh mesh = hand::Make(p);
        Part g;
        g.id = kFeed + i; g.arm = true; g.hand = 1; g.mat = paint::kGlove;
        g.v.reserve(mesh.v.size());
        for (const Vtx& v : mesh.v) { Vtx o = v; Apply(ask.at, v.p, o.p); Turn(ask.at, v.n, o.n); g.v.push_back(o); }
        g.ix = mesh.ix;
        for (size_t k = 0; k + 2 < g.ix.size(); k += 3) std::swap(g.ix[k + 1], g.ix[k + 2]);
        mo.parts.push_back(std::move(g));
    }
}
bool On(math::Gun g, const Model& mo, float r) { return g == math::Gun::Shotgun && mo.plain && r >= 0.f && r < 1.f; }

// When: the grate let down, the first shell, the second, the grate shut, his hand on the pump again.
struct Key { float t, x, y, z; };                      // where the middle of what he holds is, from the middle of the mouth
constexpr float kPick[2] = { .200f, .470f }, kPush[2] = { .335f, .610f }, kIn[2] = { .385f, .660f };
constexpr Key kWay[] = { { .100f, -.052f, .030f, -.010f }, { .135f, -.076f, -.022f, -.014f }, { .200f, -.230f, -.215f, -.040f },
                         { .285f, -.078f, .004f, -.012f }, { .335f, -.056f, .000f, -.007f }, { .385f, -.048f, .000f, -.006f }, { .410f, -.056f, -.002f, -.006f },
                         { .470f, -.220f, -.210f, -.040f }, { .560f, -.078f, .004f, -.012f }, { .610f, -.056f, .000f, -.007f }, { .660f, -.048f, .000f, -.006f }, { .680f, -.062f, -.008f, -.004f },
                         { .705f, -.070f, -.044f, -.014f }, { .745f, -.045f, .018f, -.012f }, { .765f, -.052f, .026f, .000f } };
constexpr float kBack = .870f;                         // on the pump
float Closed(float r) { return Sm(.005f, .100f, r) - Sm(.745f, kBack - .005f, r); }   // 0: round the pump, 1: as he feeds it
float Open(float r) {                                  // the grate: 0 shut .. 1 hanging down; it swings a little there
    if (r < 0.f || r >= 1.f) return 0.f;
    const float t = r - .135f;
    return Sm(.100f, .135f, r) * (1.f + (t > 0.f ? .10f * std::exp(-t * 26.f) * std::sin(t * 90.f) : 0.f)) - Sm(.712f, .745f, r);
}
int Shell(float r) { return r >= kPick[0] && r < kIn[0] ? 0 : r >= kPick[1] && r < kIn[1] ? 1 : -1; }
V3 Mouth(const Model& mo) { return { -.0232f * mo.slim[0], .0245f * mo.slim[0], .030f * mo.slim[1] }; }   // the middle of the hearth's
V3 Way(const Model& mo, float r) {
    constexpr int n = int(std::size(kWay));
    const V3 in = Mouth(mo);
    const auto at = [&](int i) -> V3 {
        if (i < 0 || i >= n) return { mo.left[0], mo.left[1], mo.left[2] };
        return in + V3{ kWay[i].x, kWay[i].y, kWay[i].z };
    };
    const auto when = [&](int i) { return i < 0 ? 0.f : i >= n ? kBack : kWay[i].t; };
    if (r >= kBack) return at(n);
    int i = -1;
    while (i + 1 < n && r >= when(i + 1)) ++i;
    const float t0 = when(i), t1 = when(i + 1), u = Clamp01((r - t0) / (t1 - t0)), span = t1 - t0;
    const auto way = [&](int k, float V3::* c) {      // from key to key without a corner, and never past one
        if (k < 0 || k >= n) return 0.f;
        const float a = (at(k).*c - at(k - 1).*c) / (when(k) - when(k - 1)), b = (at(k + 1).*c - at(k).*c) / (when(k + 1) - when(k));
        return a * b <= 0.f ? 0.f : 2.f * a * b / (a + b);
    };
    V3 out;
    for (float V3::* c : { &V3::x, &V3::y, &V3::z }) {
        const float a = at(i).*c, b = at(i + 1).*c, ma = way(i, c) * span, mb = way(i + 1, c) * span, u2 = u * u, u3 = u2 * u;
        out.*c = (2 * u3 - 3 * u2 + 1) * a + (u3 - 2 * u2 + u) * ma + (3 * u2 - 2 * u3) * b + (u3 - u2) * mb;
    }
    return out;
}
// His hand, from where it is on the pump.
M34 Hand(const Model& mo, float r) {
    const float w = Closed(r);
    const V3 p = Way(mo, r), rod{ mo.leftRod[0], mo.leftRod[1], mo.leftRod[2] }, g = rod + (kGrip - rod) * w;
    const M34 mirror = Scale(-1.f, 1.f, 1.f), turned = Between(Of(Mul(mo.leftAt, mirror)), Of(Feeding()), w);
    return Mul(Mul(Move(p.x, p.y, p.z), Mul(turned, Mul(mirror, Move(-g.x, -g.y, -g.z)))), moves::Undo(mo.leftAt));   // (a turn and a mirror: Undo holds for both)
}
int Glove(float r) { return kFeed + std::clamp(int(Closed(r) * float(kSteps - 1) + .5f), 0, kSteps - 1); }
// The shell he holds: along his hand, then along the way into the hearth, and pushed in by his thumb. What is inside is
// not drawn past the wall (it is longer than the chimney is wide).
void Shells(const Model& mo, float r, std::vector<Part>& out) {
    const int n = Shell(r);
    if (n < 0) return;
    const float in = Sm(kPush[n], kIn[n] - .004f, r), turn = Sm(kPush[n] - .075f, kPush[n] - .015f, r);
    const V3 p = Way(mo, r), along = Unit(V3{ .76f, .50f, .32f } * (1.f - turn) + V3{ .985f, 0.f, .17f } * turn), side = Unit(Cross(V3{ 0.f, 1.f, 0.f }, along)), up = Cross(along, side);
    const V3 mid = p + along * (in * (kTail + .050f));
    const float wall = Mouth(mo).x + .0015f;
    for (const Part& q : RoundModel(math::Gun::Shotgun).parts) {
        Part o = q;
        for (Vtx& v : o.v) {
            const V3 l = (side * v.p[0] + up * v.p[1] + along * v.p[2]) * kShell, m = side * v.n[0] + up * v.n[1] + along * v.n[2];
            V3 e = mid + l;
            if (e.x > wall) e = e - along * ((e.x - wall) / along.x);
            v.p[0] = e.x; v.p[1] = e.y; v.p[2] = e.z;
            v.n[0] = m.x; v.n[1] = m.y; v.n[2] = m.z;
        }
        out.push_back(std::move(o));
    }
}
// The fire takes it: 0 .. 1, right after a shell went in.
float Flares(float r) {
    float f = 0.f;
    for (float t : kIn) if (r > t - .012f && r < t + .10f) f = std::max(f, Sm(t - .012f, t + .006f, r) * (1.f - Sm(t + .02f, t + .10f, r)));
    return f;
}

} // namespace load1
