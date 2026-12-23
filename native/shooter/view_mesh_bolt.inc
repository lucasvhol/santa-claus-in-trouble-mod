// v107 Blizzard: how the Icicle Rifle's bolt is worked (included by view_mesh.cpp after view_mesh_load.inc). Until now his left
// hand kept the fist it has round the front of the rifle and slid along under the knob. Now it opens on its way, closes round the
// knob, turns it up, draws it back until it stops, pushes it home and turns it down: one clock for the bolt, the hand, the jolt
// the rifle takes and what is heard (BoltSounds).
namespace bolt1 {

using hand::V3;
struct Times { float go, at, up, back0, back1, home0, home1, down0, down1, off; };   // the hand sets out, is there; the bolt up, back, home, down; the hand is where it belongs
constexpr Times kShot { .15f, .34f, .43f, .45f, .57f, .63f, .75f, .77f, .85f, 1.08f };       // s after a shot
constexpr Times kQuick{ .02f, .12f, .17f, .18f, .26f, .29f, .37f, .38f, .43f, .56f };        // ... out of the scope, which is up again after half a second
constexpr Times kLoad { .590f, .670f, .700f, .706f, .748f, .768f, .808f, .815f, .842f, .940f };   // of a reload
constexpr Times kDraw { -1.f, -.5f, .26f, .28f, .42f, .48f, .60f, .62f, .69f, 1.f };         // of coming up: his hand is at it already

struct State { float turn = 0.f, pull = 0.f, hand = 0.f, jolt = 0.f; };
State At(const Times& k, float t) {
    const auto thrown = [](float a, float b, float t) { const float u = Clamp01((t - a) / (b - a)); return u * u * (1.6f - .6f * u); };   // faster and faster, and stopped
    const auto hit = [t](float at, float len) { return t < at ? 0.f : std::exp(-(t - at) / len) * std::sin(std::min(kPi, (t - at) / len * 1.6f)); };
    const float len = (k.back1 - k.back0) * .5f;
    return { Sm(k.at, k.up, t) - thrown(k.down0, k.down1, t), thrown(k.back0, k.back1, t) - thrown(k.home0, k.home1, t),
             Sm(k.go, k.at, t) - Sm(k.down1 + .10f * (k.off - k.down1), k.off, t), hit(k.back1, len) - hit(k.home1, len) + .5f * hit(k.down1, len) };
}
State Now(const Anim& a) {
    if (a.reload >= 0.f && a.reload < 1.f) return At(kLoad, a.reload);
    if (a.inspect >= 0.f && a.inspect < 1.f) return {};
    if (a.raise < 1.f) return At(kDraw, Clamp01(a.raise));
    return At(a.quick ? kQuick : kShot, a.shot);
}
// The bolt itself: about its own line, and along it.
M34 Bolt(const Model& mo, const State& s) {
    return Mul(Move(mo.slideAxis[0], mo.slideAxis[1], -mo.slideBack * s.pull), Mul(RotZ(mo.slideTurn * s.turn), Move(-mo.slideAxis[0], -mo.slideAxis[1], 0.f)));
}
V3 KnobOf(const Model& mo) {                           // the ball's middle (once, while the weapon is made: Model::knob)
    float side = 1e9f, lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1e9f, -1e9f, -1e9f };
    for (const Part& p : mo.parts) if (p.id == kSlide && !p.hand) for (const Vtx& v : p.v) side = std::min(side, v.p[0]);
    for (const Part& p : mo.parts) if (p.id == kSlide && !p.hand) for (const Vtx& v : p.v)
        if (v.p[0] < side + .013f) for (int k = 0; k < 3; ++k) { lo[k] = std::min(lo[k], v.p[k]); hi[k] = std::max(hi[k], v.p[k]); }
    return { (lo[0] + hi[0]) * .5f, (lo[1] + hi[1]) * .5f, (lo[2] + hi[2]) * .5f };
}
hand::Pose Grasp() {                                   // closed round the knob, the thumb over it
    hand::Pose p;
    p.rod = .0125f; p.open = 1.10f; p.index = 1.05f; p.seat = .30f; p.spread = 0.f;
    p.thumb1 = { -.42f, -.66f, .62f }; p.thumb2 = { .10f, -.78f, .62f };
    return p;
}
M34 Held() {                                           // from beside and below: the fingers up round its front, the thumb behind it, his arm down out of the picture
    const V3 z = Unit(V3{ .36f, .74f, .57f }), to{ .06f, .62f, -.78f }, x = Unit(to - z * Dot(to, z)), y = Cross(z, x);
    M34 m;
    const V3 way[3] = { x, y, z };
    for (int k = 0; k < 3; ++k) { m.r[0][k] = way[k].x; m.r[1][k] = way[k].y; m.r[2][k] = way[k].z; }
    return m;
}
bool On(math::Gun g, const Model& mo) { return g == math::Gun::Icicle && mo.hasGloves; }
M34 Slim(const Model& mo, M34 m) { m.r[0][3] *= mo.slim[0]; m.r[1][3] *= mo.slim[0]; m.r[2][3] *= mo.slim[1]; return m; }   // as PartMove's are (Slimmed)
// His hand: `base` is where it would be without this (LeftHand).
M34 Hand(const Model& mo, const M34& base, const State& s) {
    if (s.hand <= 0.f) return base;
    const M34 mirror = Scale(-1.f, 1.f, 1.f), from = Mul(base, mo.leftAt), way = Slim(mo, Bolt(mo, s));
    const V3 rk = hand::RodAt(Grasp()), r0{ mo.leftRod[0], mo.leftRod[1], mo.leftRod[2] }, k{ mo.knob[0], mo.knob[1], mo.knob[2] };
    const float w = s.hand, w2 = 1.f - w, f0[3] = { r0.x, r0.y, r0.z }, f1[3] = { k.x, k.y, k.z };
    float a[3], b[3], p[3];
    Apply(from, f0, a);
    Apply(way, f1, b);
    static constexpr float kOut[2][3] = { { -.055f, -.050f, -.030f }, { -.040f, -.055f, -.010f } };   // round the wood, not through it
    for (int i = 0; i < 3; ++i) p[i] = w2 * w2 * w2 * a[i] + 3.f * w2 * w2 * w * (a[i] + kOut[0][i]) + 3.f * w2 * w * w * (b[i] + kOut[1][i]) + w * w * w * b[i];
    const M34 turned = load1::Between(load1::Of(Mul(from, mirror)), load1::Of(Mul(RotZ(.40f * mo.slideTurn * s.turn), Held())), w);   // (his wrist gives: the arm does not swing as far as the handle)
    const V3 g = r0 + (rk - r0) * w;
    return Mul(Mul(Move(p[0], p[1], p[2]), Mul(turned, Mul(mirror, Move(-g.x, -g.y, -g.z)))), moves::Undo(mo.leftAt));
}
int Glove(const State& s) { return kFeed + std::clamp(int(s.hand * float(load1::kSteps - 1) + .28f), 0, load1::kSteps - 1); }   // closed only when it is there

} // namespace bolt1
