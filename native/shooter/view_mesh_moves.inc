// v104: what his left hand does while he loads and while he looks a weapon over: all of it before his eyes. (Until then
// a reload sent the hand 42 cm straight down with whatever it held, and nothing of it was seen but the weapon tilting.)
// One table a weapon: where his palm is at which moment, when it holds something, when the bolt, the slide or the key is
// worked, how the weapon is turned toward him meanwhile, and what is heard. The three styles share them: their clips,
// bolts and grips are at the same places; what differs is asked of the model (Knob, Seat).
namespace moves {

enum From { Rest, Seat, Work, Away };                  // what a place is counted from: where the hand belongs; where the thing goes in; the bolt or key; out of the picture
struct Key { float t; int from; float x, y, z, rz = 0.f, rx = 0.f; };   // m from there, and degrees his hand is turned
struct Plan {
    std::vector<Key> keys;
    float seat[3] = {};                                // his palm from the middle of what he holds, when that is home
    float hold[2][2] = { { 2.f, 2.f }, { 2.f, 2.f } }; // when he holds something (from, home); two for two rounds
    float work[2] = { 2.f, 2.f };                      // when the bolt, the slide or the key is worked
    int turns = 0;                                     // the key: so many half turns
    float pose[6] = {};                                // the weapon meanwhile: right, up, ahead (m), yaw, pitch, roll
    std::vector<LoadSound> heard;
};

// Which of its own moving parts he works: the end of the bolt's handle, the back of the pistol's slide.
bool Knob(const Model& mo, math::Gun g, float out[3]) {
    float side = 1e9f, sum[3] = {};
    int n = 0;
    for (const Part& p : mo.parts) if (p.id == kSlide && !p.hand) for (const Vtx& v : p.v) side = std::min(side, v.p[0]);
    if (side > 1e8f || g == math::Gun::Pistol) { out[0] = -0.016f; out[1] = 0.040f; out[2] = -0.040f; return g == math::Gun::Pistol; }
    for (const Part& p : mo.parts) if (p.id == kSlide && !p.hand) for (const Vtx& v : p.v)
        if (v.p[0] < side + 0.006f) { for (int k = 0; k < 3; ++k) sum[k] += v.p[k]; ++n; }
    for (int k = 0; k < 3; ++k) out[k] = sum[k] / float(std::max(1, n));
    return side < -0.02f;
}
bool Keyed(const Model& mo, math::Gun g) { return g == math::Gun::Smg && mo.plain; }   // the Original SMG: a wheel of tinsel, and the key that winds it

const Plan& PlanOf(math::Gun g) {
    static Plan made[2][int(math::Gun::Count)];
    static bool done[2][int(math::Gun::Count)] = {};
    const Model& mo = Weapon(g);
    const int own = mo.plain ? 1 : 0, i = std::clamp(int(g), 0, int(math::Gun::Count) - 1);
    Plan& p = made[own][i];
    if (done[own][i]) return p;
    done[own][i] = true;
    const auto seat = [&p](float x, float y, float z) { p.seat[0] = x; p.seat[1] = y; p.seat[2] = z; };
    const auto pose = [&p](std::initializer_list<float> v) { std::copy(v.begin(), v.end(), p.pose); };
    const auto hold = [&p](int n, float from, float home) { p.hold[n][0] = from; p.hold[n][1] = home; };
    switch (g) {
    case math::Gun::Pistol:                            // the old charge pulled down out of the grip, a new one pushed up, the slide drawn
        seat(-0.030f, -0.012f, 0.010f);
        pose({ -0.095f, 0.115f, 0.045f, -44.f, 14.f, -6.f });
        hold(0, 0.20f, 0.60f);
        p.work[0] = 0.74f; p.work[1] = 0.88f;
        p.keys = { { 0.f, Rest }, { 0.15f, Seat }, { 0.20f, Seat }, { 0.29f, Seat, -0.012f, -0.120f, -0.022f, 6.f }, { 0.37f, Seat, -0.120f, -0.172f, -0.050f, 24.f },
                   { 0.41f, Seat, -0.115f, -0.168f, -0.050f, 24.f }, { 0.52f, Seat, -0.010f, -0.118f, -0.022f, 6.f }, { 0.60f, Seat }, { 0.63f, Seat, 0.f, 0.004f, 0.f },
                   { 0.73f, Work, -0.045f, -0.030f, 0.120f, -30.f, 50.f }, { 0.89f, Work, -0.045f, -0.030f, 0.120f, -30.f, 50.f }, { 1.f, Rest } };
        p.heard = { { 0.21f, 0 }, { 0.585f, 1 }, { 0.79f, 2 } };
        break;
    case math::Gun::Smg:
        seat(-0.060f, -0.030f, 0.f);
        pose({ -0.085f, 0.095f, 0.050f, -40.f, 9.f, 6.f });
        hold(0, 0.17f, 0.57f);
        if (own) {                                     // the spent wheel out to the side, a full one in, and the key wound
            p.work[0] = 0.67f; p.work[1] = 0.90f; p.turns = 3;
            p.keys = { { 0.f, Rest }, { 0.13f, Seat }, { 0.17f, Seat }, { 0.25f, Seat, -0.085f, -0.030f, -0.010f }, { 0.35f, Seat, -0.225f, -0.168f, -0.040f, 14.f },
                       { 0.39f, Seat, -0.220f, -0.168f, -0.040f, 14.f }, { 0.50f, Seat, -0.085f, -0.030f, -0.010f }, { 0.57f, Seat }, { 0.60f, Seat },
                       { 0.67f, Work, 0.f, 0.f, 0.f, -55.f, 70.f }, { 0.90f, Work, 0.f, 0.f, 0.f, -55.f, 70.f }, { 1.f, Rest } };
            p.heard = { { 0.18f, 0 }, { 0.555f, 1 }, { 0.69f, 6 }, { 0.77f, 6 }, { 0.845f, 6 } };
        } else {
            seat(-0.034f, -0.030f, 0.004f);
            p.work[0] = 0.72f; p.work[1] = 0.88f;
            p.keys = { { 0.f, Rest }, { 0.13f, Seat, 0.f, 0.f, 0.f, -14.f }, { 0.17f, Seat, 0.f, 0.f, 0.f, -14.f }, { 0.26f, Seat, -0.016f, -0.115f, -0.010f, -8.f }, { 0.36f, Seat, -0.170f, -0.168f, -0.040f, 16.f },
                       { 0.40f, Seat, -0.165f, -0.164f, -0.040f, 16.f }, { 0.50f, Seat, -0.014f, -0.112f, -0.010f, -8.f }, { 0.57f, Seat, 0.f, 0.f, 0.f, -14.f }, { 0.60f, Seat, 0.f, 0.004f, 0.f, -14.f },
                       { 0.71f, Work, -0.034f, -0.016f, 0.f, -55.f }, { 0.89f, Work, -0.034f, -0.016f, 0.f, -55.f }, { 1.f, Rest } };
            p.heard = { { 0.18f, 0 }, { 0.555f, 1 }, { 0.77f, 2 } };
        }
        break;
    case math::Gun::Rifle:                             // the empty clip rocked out, a full one in, the bolt drawn by its knob
        seat(-0.034f, -0.016f, 0.004f);
        pose({ -0.105f, 0.085f, 0.030f, -34.f, 7.f, 5.f });
        hold(0, 0.17f, 0.57f);
        p.work[0] = 0.73f; p.work[1] = 0.88f;
        p.keys = { { 0.f, Rest }, { 0.13f, Seat, 0.f, 0.f, 0.f, -14.f }, { 0.17f, Seat, 0.f, 0.f, 0.f, -14.f }, { 0.26f, Seat, -0.018f, -0.105f, 0.018f, -8.f, 10.f }, { 0.36f, Seat, -0.180f, -0.164f, -0.020f, 16.f },
                   { 0.40f, Seat, -0.175f, -0.160f, -0.020f, 16.f }, { 0.50f, Seat, -0.016f, -0.105f, 0.018f, -8.f, 10.f }, { 0.57f, Seat, 0.f, 0.f, 0.f, -14.f }, { 0.60f, Seat, 0.f, 0.004f, 0.f, -14.f },
                   { 0.72f, Work, -0.036f, -0.014f, 0.f, -55.f }, { 0.89f, Work, -0.036f, -0.014f, 0.f, -55.f }, { 1.f, Rest } };
        p.heard = { { 0.18f, 0 }, { 0.555f, 1 }, { 0.78f, 2 } };
        break;
    case math::Gun::Shotgun:                           // two loads laid in from the side one after the other, and the pump
        seat(-0.020f, -0.046f, -0.006f);
        pose({ -0.105f, 0.085f, 0.030f, -34.f, 8.f, 14.f });
        hold(0, 0.10f, 0.37f); hold(1, 0.43f, 0.66f);
        p.work[0] = 0.80f; p.work[1] = 0.96f;
        p.keys = { { 0.f, Rest }, { 0.13f, Seat, -0.200f, -0.170f, 0.f, 14.f }, { 0.27f, Seat, -0.075f, -0.030f, -0.012f, 4.f }, { 0.37f, Seat }, { 0.39f, Seat },
                   { 0.49f, Seat, -0.200f, -0.165f, 0.f, 14.f }, { 0.58f, Seat, -0.075f, -0.030f, -0.012f, 4.f }, { 0.66f, Seat }, { 0.68f, Seat }, { 0.79f, Rest }, { 1.f, Rest } };
        p.heard = { { 0.36f, 4 }, { 0.65f, 4 }, { 0.84f, 2 } };
        if (own) {                                     // v106: through its hearth (view_mesh_load.inc has his hand's way)
            p.work[0] = 0.875f; p.work[1] = 0.985f;
            p.heard = { { 0.115f, 0 }, { 0.375f, 4 }, { 0.65f, 4 }, { 0.735f, 1 }, { 0.90f, 2 } };
        }
        break;
    case math::Gun::Icicle:                            // a fresh stick of ice under it, and the bolt over
        seat(-0.030f, -0.030f, 0.004f);
        pose({ -0.105f, 0.080f, 0.040f, -34.f, 7.f, 2.f });
        hold(0, 0.15f, 0.54f);
        p.work[0] = 0.68f; p.work[1] = 0.88f;
        p.keys = { { 0.f, Rest }, { 0.11f, Seat, 0.f, 0.f, 0.f, -10.f }, { 0.15f, Seat, 0.f, 0.f, 0.f, -10.f }, { 0.23f, Seat, -0.020f, -0.070f, 0.f, -6.f }, { 0.33f, Seat, -0.180f, -0.180f, -0.020f, 14.f },
                   { 0.37f, Seat, -0.175f, -0.175f, -0.020f, 14.f }, { 0.47f, Seat, -0.018f, -0.068f, 0.f, -6.f }, { 0.54f, Seat, 0.f, 0.f, 0.f, -10.f }, { 0.57f, Seat, 0.f, 0.003f, 0.f, -10.f }, { 0.67f, Rest }, { 1.f, Rest } };
        p.heard = { { 0.16f, 0 }, { 0.525f, 1 }, { 0.72f, 3 } };
        break;
    case math::Gun::Bauble:                            // two baubles into the drum, which goes on one place for each
        seat(-0.010f, -0.050f, -0.020f);
        pose({ -0.110f, 0.070f, 0.060f, -30.f, 6.f, 10.f });
        hold(0, 0.08f, 0.36f); hold(1, 0.42f, 0.66f);
        p.keys = { { 0.f, Rest }, { 0.12f, Seat, -0.200f, -0.150f, -0.040f, 14.f }, { 0.27f, Seat, -0.080f, -0.015f, -0.015f, -20.f }, { 0.36f, Seat, 0.f, 0.f, 0.f, -30.f }, { 0.38f, Seat, 0.f, 0.f, 0.f, -30.f },
                   { 0.48f, Seat, -0.200f, -0.150f, -0.040f, 14.f }, { 0.58f, Seat, -0.080f, -0.015f, -0.015f, -20.f }, { 0.66f, Seat, 0.f, 0.f, 0.f, -30.f }, { 0.68f, Seat, 0.f, 0.f, 0.f, -30.f }, { 0.86f, Rest }, { 1.f, Rest } };
        p.heard = { { 0.345f, 4 }, { 0.40f, 5 }, { 0.645f, 4 }, { 0.70f, 5 } };
        break;
    case math::Gun::Star:                              // a new star pressed into the back of it, and it runs up
        seat(-0.020f, -0.050f, -0.030f);
        pose({ -0.120f, 0.050f, 0.085f, -20.f, 4.f, 6.f });
        hold(0, 0.12f, 0.58f);
        p.work[0] = 0.60f; p.work[1] = 0.88f;
        p.keys = { { 0.f, Rest }, { 0.14f, Seat, -0.200f, -0.115f, -0.060f, 14.f }, { 0.30f, Seat, -0.085f, 0.010f, -0.090f, -10.f }, { 0.44f, Seat, -0.004f, 0.f, -0.075f, -16.f }, { 0.58f, Seat, 0.f, 0.f, 0.f, -16.f },
                   { 0.64f, Seat, 0.f, 0.f, 0.f, 26.f }, { 0.67f, Seat, 0.f, 0.f, 0.f, 26.f }, { 0.84f, Rest }, { 1.f, Rest } };
        p.heard = { { 0.57f, 1 }, { 0.63f, 5 } };
        break;
    default: break;
    }
    return p;
}

// Where what he holds goes in: the clip's middle; the side of the chimney or of the breech; the drum; the back of the cannon.
void SeatAt(math::Gun g, const Model& mo, float out[3]) {
    float c[3] = { mo.clip[0], mo.clip[1], mo.clip[2] };
    switch (g) {
    case math::Gun::Shotgun: c[0] = mo.plain ? -0.034f : -0.020f; c[1] = mo.plain ? 0.010f : 0.004f; c[2] = 0.095f; break;
    case math::Gun::Bauble: c[0] = -0.040f; c[1] = g_look >= 2 ? look3::launcher::axis : -0.022f; c[2] = g_look >= 2 ? 0.141f : 0.150f; break;
    case math::Gun::Star: c[0] = 0.f; c[1] = 0.041f; c[2] = -0.128f; break;
    default: break;
    }
    for (int k = 0; k < 3; ++k) out[k] = c[k];
}

struct Palm { float p[3]; float rz, rx; };
// From key to key without a corner: at each it goes on the way it came, unless that would swing past it.
Palm Along(const std::vector<Key>& keys, float t, const float (&anchor)[4][3]) {
    const auto at = [&](size_t i, int k) { const Key& q = keys[i]; return k == 0 ? anchor[q.from][0] + q.x : k == 1 ? anchor[q.from][1] + q.y : k == 2 ? anchor[q.from][2] + q.z : k == 3 ? q.rz : q.rx; };
    size_t n = 0;
    while (n + 2 < keys.size() && t >= keys[n + 1].t) ++n;
    const float t0 = keys[n].t, t1 = keys[n + 1].t, span = std::max(1e-4f, t1 - t0), u = Clamp01((t - t0) / span);
    const auto way = [&](size_t i, int k) {            // how fast it goes through key i
        if (i == 0 || i + 1 >= keys.size()) return 0.f;
        const float a = (at(i, k) - at(i - 1, k)) / std::max(1e-4f, keys[i].t - keys[i - 1].t), b = (at(i + 1, k) - at(i, k)) / std::max(1e-4f, keys[i + 1].t - keys[i].t);
        return a * b <= 0.f ? 0.f : 2.f * a * b / (a + b);
    };
    float v[5];
    for (int k = 0; k < 5; ++k) {
        const float a = at(n, k), b = at(n + 1, k), ma = way(n, k) * span, mb = way(n + 1, k) * span, u2 = u * u, u3 = u2 * u;
        v[k] = (2 * u3 - 3 * u2 + 1) * a + (u3 - 2 * u2 + u) * ma + (3 * u2 - 2 * u3) * b + (u3 - u2) * mb;
    }
    return { { v[0], v[1], v[2] }, v[3], v[4] };
}
M34 About(const Model& mo, const Palm& p, const M34& more = {}) {
    return Mul(Move(p.p[0], p.p[1], p.p[2]), Mul(RotZ(p.rz), Mul(RotX(p.rx), Mul(more, Move(-mo.left[0], -mo.left[1], -mo.left[2])))));
}
M34 Undo(const M34& m) {                               // of one that only turns and moves
    M34 o;
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) o.r[i][j] = m.r[j][i];
    for (int i = 0; i < 3; ++i) o.r[i][3] = -(o.r[i][0] * m.r[0][3] + o.r[i][1] * m.r[1][3] + o.r[i][2] * m.r[2][3]);
    return o;
}

// The bolt, the slide or the pump in a reload: 0 home .. 1 all the way back. Drawn, and let go of.
float WorkIn(math::Gun g, float r) {
    const Plan& p = PlanOf(g);
    if (p.turns || g == math::Gun::Star || r <= p.work[0] || r >= p.work[1]) return 0.f;
    const float t = (r - p.work[0]) / (p.work[1] - p.work[0]);
    return Sm(0.f, 0.50f, t) - Sm(0.62f, g == math::Gun::Shotgun || g == math::Gun::Icicle ? 1.f : 0.82f, t);
}
// The key: half turns, a stop after each while his hand goes back for the next.
float Wound(math::Gun g, float r) {
    const Plan& p = PlanOf(g);
    if (!p.turns || r <= p.work[0]) return 0.f;
    const float each = (p.work[1] - p.work[0]) / float(p.turns), t = (r - p.work[0]) / each, n = std::floor(t);
    return n >= float(p.turns) ? float(p.turns) : n + Sm(0.05f, 0.62f, t - n);
}
void Anchors(math::Gun g, const Model& mo, const float rest[3], float (&a)[4][3]) {
    const Plan& p = PlanOf(g);
    float in[3], knob[3];
    SeatAt(g, mo, in);
    Knob(mo, g, knob);
    if (Keyed(mo, g)) { knob[0] = -0.075f; knob[1] = 0.005f; knob[2] = 0.020f; }
    for (int k = 0; k < 3; ++k) {
        a[Rest][k] = mo.left[k] + rest[k];
        a[Seat][k] = in[k] + p.seat[k];
        a[Work][k] = knob[k];
        a[Away][k] = mo.left[k];
    }
}
// His palm in a reload. `rest`: where it is from its usual place before and after.
Palm LoadPalm(math::Gun g, const Model& mo, float r, const float rest[3]) {
    const Plan& p = PlanOf(g);
    float a[4][3];
    Anchors(g, mo, rest, a);
    Palm q = Along(p.keys, r, a);
    if (p.turns) {                                     // turning the key: his wrist goes round with it and back
        const float on = Sm(p.work[0] - 0.04f, p.work[0], r) - Sm(p.work[1], p.work[1] + 0.05f, r);
        const float each = (p.work[1] - p.work[0]) / float(p.turns), u = std::max(0.f, (r - p.work[0]) / each), t = Clamp01(u - std::min(std::floor(u), float(p.turns - 1)));
        const float go = Sm(0.05f, 0.62f, t) - Sm(0.66f, 0.98f, t);
        q.rx += on * (-34.f + 68.f * go);
    } else if (g != math::Gun::Shotgun && g != math::Gun::Star && g != math::Gun::Icicle) q.p[2] -= mo.slideBack * WorkIn(g, r) * (g == math::Gun::Pistol ? 1.f : 0.9f);
    return q;
}
// Whether he holds something, and which of the two rounds. -1: nothing.
int Held(math::Gun g, float r) {
    if (r < 0.f || r >= 1.f) return -1;
    const Plan& p = PlanOf(g);
    return r >= p.hold[0][0] && r < p.hold[0][1] ? 0 : r >= p.hold[1][0] && r < p.hold[1][1] ? 1 : -1;
}
// How far the drum has been turned on by what he put into it, places.
float Notches(math::Gun g, float r) {
    if (r < 0.f || r >= 1.f) return 0.f;
    const Plan& p = PlanOf(g);
    return Sm(p.hold[0][1] + 0.02f, p.hold[0][1] + 0.09f, r) + Sm(p.hold[1][1] + 0.02f, p.hold[1][1] + 0.09f, r);
}

// ---- looking it over: when its side is turned to him his left hand comes up and does one small thing to it ----
struct Touch {
    float from = 2.f, on = 2.f, off = 2.f, to = 2.f;   // his hand sets out, is there, has done it, is gone
    float a[3] = {}, b[3] = {};                        // where it lays its palm, and where it leaves it
    float rz = 0.f, rx = 0.f;
};
Touch TouchOf(math::Gun g, const Model& mo) {
    Touch t;
    const auto set = [&t](std::initializer_list<float> v) { const float* p = v.begin(); t.from = p[0]; t.on = p[1]; t.off = p[2]; t.to = p[3]; for (int k = 0; k < 3; ++k) { t.a[k] = p[4 + k]; t.b[k] = p[7 + k]; } t.rz = p[10]; t.rx = p[11]; };
    switch (g) {
    case math::Gun::Pistol: set({ .54f, .66f, .76f, .88f, -.060f, .004f, .130f, -.060f, .004f, .030f, -30.f, 50.f }); break;         // a hand along its side
    case math::Gun::Smg: if (mo.plain) set({ .54f, .66f, .71f, .84f, -.086f, -.030f, .096f, -.082f, -.085f, .130f, -34.f, 0.f });    // the wheel spun
                         else set({ .54f, .66f, .72f, .84f, -.050f, -.115f, .120f, -.036f, -.105f, .122f, -14.f, 0.f }); break;    // the clip pushed home
    case math::Gun::Rifle: if (mo.plain) set({ .54f, .66f, .76f, .88f, -.050f, .022f, .060f, -.056f, .034f, .010f, -48.f, 0.f });   // the bow set right
                           else set({ .54f, .66f, .74f, .86f, -.052f, -.004f, .260f, -.052f, -.004f, .150f, -58.f, 0.f }); break;
    case math::Gun::Shotgun: set({ .54f, .65f, .77f, .88f, -.040f, .046f, .420f, -.048f, .046f, .110f, -66.f, 0.f }); break;        // the snow wiped off its roof
    case math::Gun::Icicle: set({ .16f, .27f, .37f, .48f, -.044f, -.004f, .420f, -.044f, -.008f, .300f, -56.f, 0.f }); break;      // frost brushed off the ice at its end
    case math::Gun::Bauble: set({ .16f, .27f, .32f, .45f, -.070f, .040f, .140f, -.070f, -.040f, .150f, -44.f, 0.f }); break;        // the drum spun
    case math::Gun::Star: set({ .16f, .27f, .33f, .46f, -.070f, .020f, .100f, -.066f, .014f, -.020f, -50.f, 0.f }); break;          // patted along its barrel
    default: break;
    }
    return t;
}
constexpr float kGone[3] = { -0.07f, -0.32f, -0.06f };
Palm InspectPalm(math::Gun g, const Model& mo, float i, const float rest[3]) {
    const Touch t = TouchOf(g, mo);
    float a[4][3] = {};
    for (int k = 0; k < 3; ++k) { a[Rest][k] = mo.left[k] + rest[k]; a[Seat][k] = t.a[k]; a[Work][k] = t.b[k]; a[Away][k] = mo.left[k] + kGone[k]; }
    const float side = -0.10f;
    std::vector<Key> keys = { { 0.f, Rest }, { std::min(0.12f, t.from), Away }, { t.from, Away, side }, { t.on, Seat, 0.f, 0.f, 0.f, t.rz, t.rx }, { t.off, Work, 0.f, 0.f, 0.f, t.rz, t.rx },
                              { std::min(t.to, 0.86f), Away, side }, { 0.87f, Away, side }, { 1.f, Rest } };
    return Along(keys, i, a);
}
// ---- v105: the parry: the weapon goes between him and what comes, stands there, and comes back ----
struct Guard { float x, y, z, yaw, pitch, roll, turn; };   // from where it is held to where it stands
constexpr Guard kGuards[int(math::Gun::Count)] = {
    { -.115f, .092f, .090f, -14.f,  14.f,  24.f, -34.f },  // the cane: laid across before him, its crook to the left, to catch with
    {  .030f, -.012f, -.050f, 15.f, 11.f,  13.f, 0.f },    // the pistol: drawn back, and his left fist goes out (GuardFist)
    { -.050f, .050f, .060f, -58.f, 12.f,  20.f, 0.f },     // the long ones: a bar across, in both hands
    { -.040f, .050f, .070f, -54.f, 12.f,  22.f, 0.f },
    { -.040f, .045f, .070f, -54.f, 14.f,  26.f, 0.f },
    { -.040f, .040f, .070f, -54.f, 12.f,  20.f, 0.f },
    { -.075f, -.020f, .130f, -26.f, 46.f,  16.f, 0.f },     // the two tubes: pushed up before him like a shield
    { -.075f, -.020f, .130f, -26.f, 46.f, -12.f, 0.f },
};
// The Minimal knife and pistol are held in one hand, the blade the other way up: a swat across.
constexpr Guard kSwat[2] = { { -.115f, .055f, .060f, -26.f, 10.f, 34.f, 0.f }, { -.070f, .045f, .070f, -30.f, 12.f, 36.f, 0.f } };
const Guard& GuardOf(math::Gun g, const Model& mo) { return !mo.ink && g <= math::Gun::Pistol ? kSwat[int(g)] : kGuards[int(g)]; }
// How far it is there: at once (the first tenth of a second counts most), held, and back a little past its place.
float Guarded(const Anim& a) {
    if (a.parry < 0.f || a.parry >= 1.f) return 0.f;
    const float p = a.parry, since = p * kGuardTime;
    float on = Sm(-.05f, .14f, p) * (1.f - Sm(.50f, .90f, p)) - .07f * std::sin(kPi * Clamp01((p - .84f) / .16f));
    if (a.shot >= 0.f && a.shot < since) on *= 1.f - Sm(0.f, .05f, a.shot);   // he fires out of it: the weapon is needed in front
    return on * (p < .14f ? Sm(0.f, .05f, p) * .5f + .5f * Sm(0.f, .12f, p) : 1.f);
}
struct Given { float back, shake, off; };              // what it does when it meets something
Given Gave(const Anim& a) {
    if (a.met < 0.f || a.met > .6f) return {};
    const float t = a.met;
    return { Sm(0.f, .025f, t) * std::exp(-11.f * std::max(0.f, t - .025f)), std::sin(58.f * t) * std::exp(-10.f * t), Sm(.05f, .15f, t) - Sm(.18f, .46f, t) };
}
M34 GuardFist(const Model& mo, const Anim& a) {       // the pistol's: his left fist, knuckles first
    const float on = Guarded(a), out = on * (.72f + .28f * std::sin(kPi * Clamp01(a.parry / .42f))) - .22f * Gave(a).back + .10f * Gave(a).off;
    return Mul(Move(-.085f * on, .075f * on, .235f * out), Mul(Move(mo.left[0], mo.left[1], mo.left[2]), Mul(Mul(RotX(-34.f * on), RotZ(24.f * on)), Move(-mo.left[0], -mo.left[1], -mo.left[2]))));
}
// 0 not yet .. 1 done: what his touch does (the wheel and the drum run on by themselves).
float Touched(math::Gun g, const Model& mo, float i, bool runs) {
    if (i < 0.f || i >= 1.f) return 0.f;
    const Touch t = TouchOf(g, mo);
    if (!runs) return Sm(t.on, t.off, i);
    const float u = Clamp01((i - t.on) / std::max(0.05f, 0.97f - t.on));
    return 1.f - (1.f - u) * (1.f - u) * (1.f - u);
}

} // namespace moves
