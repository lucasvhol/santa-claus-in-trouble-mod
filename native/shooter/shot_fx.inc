// v104: his own shots and moves, with the same pictures and pieces as the creatures' attacks (included by attack_fx.cpp):
// the flash at the muzzle, the line a shot leaves, where it meets the level, what flies off a creature it meets, the snow
// a slide throws up and the streaks of a dash. Until then all of it was flat and drawn over the picture.

// A splinter of wood: Splinter's shape in the game's planks.
const vm::Part& Chip(int kind) {
    static vm::Part made[2];
    vm::Part& p = made[kind & 1];
    if (!p.ix.empty()) return p;
    p = Splinter(kind);
    static const int plank = art::Find("plank");
    p.mat = plank < 0 ? int(paint::kWood) : plank;
    for (vm::Vtx& v : p.v) {
        const uint32_t l = (v.c >> 8 & 255);
        v.c = 0xFF000000u | std::min(255u, l * 13 / 10) << 16 | std::min(255u, l * 11 / 10) << 8 | l * 8 / 10;
    }
    return p;
}
void Shard(const Stage& s, const vm::Part& part, V3 p, float yaw, float roll, float size) {
    if (size < .004f || !s.Sees(s.In(p), size)) return;
    vm::BuildPart(part, vm::Mul(s.view.at, vm::Mul(vm::Move(p.x, p.y, p.z), vm::Mul(vm::RotY(yaw), vm::Mul(vm::RotX(roll), vm::Scale(size, size, size))))), s.solid);
}
struct Lie { V3 x, y; };                              // two ways along a surface
Dye Chipped(const float (&c)[3]) { return { 1.55f * c[0], 1.45f * c[1], 1.15f * c[2] }; }   // the clods are painted blue-white: this takes them to the surface's colour
Lie Along(V3 n) { const V3 x = Norm(math::Cross(std::fabs(n.y) > .9f ? V3{ 1, 0, 0 } : V3{ 0, 1, 0 }, n), { 1, 0, 0 }); return { x, math::Cross(n, x) }; }

// ---- the muzzle ----
struct Bang { float size, life, smoke; int sparks; Dye star, tail; };
constexpr Bang kBang[int(math::Gun::Count)] = {
    { 0, 0, 0, 0, {}, {} },
    { .13f, .060f, .45f,  2, { 1.f, .74f, .24f }, { 1.f, .45f, .10f } },   // pistol: a cracker, with its paper
    { .10f, .045f, .22f,  3, { 1.f, .72f, .22f }, { 1.f, .42f, .08f } },
    { .13f, .055f, .40f,  4, { 1.f, .76f, .30f }, { 1.f, .46f, .10f } },
    { .21f, .080f, 1.0f, 11, { 1.f, .60f, .18f }, { 1.f, .34f, .06f } },   // shotgun: a chimney
    { .18f, .080f, .55f,  0, { .62f, .88f, 1.f }, { .20f, .52f, 1.f } },   // icicle rifle: cold
    { .18f, .090f, .80f,  4, { 1.f, .84f, .46f }, { 1.f, .52f, .14f } },
    { .24f, .110f, .90f,  9, { 1.f, .86f, .36f }, { 1.f, .56f, .08f } },   // star cannon: gold
};
// what: the weapon; k: how much of it he wants; spin: each shot's own turn; minor: not the fire at the muzzle but what it
// leaves in the air (smoke, sparks, paper), going the way `dir`.
void Flash(const Stage& s, const Shot& q) {
    const int gun = std::clamp(q.what, 0, int(math::Gun::Count) - 1);
    const Bang& b = kBang[gun];
    if (b.life <= 0.f || q.k <= 0.f) return;
    const bool cold = gun == int(math::Gun::Icicle), gold = gun == int(math::Gun::Star);
    const float t = q.age / b.life, z = b.size * q.k;
    const V3 out = Norm(q.dir, s.f);
    if (!q.minor && t < 1.f) {
        const float a = 1.f - t * t, grow = .85f + .35f * t;
        const Stage::How hard{ .hard = true };
        const auto how = [](float turn) { return Stage::How{ .turn = turn, .hard = true }; };
        s.Card(q.at, z * 1.55f, Of(Pic::Soft), b.tail, .50f * a, 0.f, hard);
        s.Card(q.at, z * 1.05f * grow, Of(Pic::Glint), b.tail, a, .15f, how(q.spin + 45.f));
        s.Card(q.at, z * 1.15f * grow, Of(Pic::Glint), b.star, a, .15f, how(q.spin));
        s.Card(q.at, z * .66f * grow, Blaze(3 + int(t * 5.f)), b.star, .9f * a, 0.f, how(q.spin * 1.7f));
        s.Card(q.at, z * .42f, Of(Pic::Soft), cold ? Dye{ .85f, .96f, 1.f } : Dye{ 1.f, .95f, .78f }, a, 0.f, hard);
    }
    if (!q.minor) return;
    const float smoke = q.age / .42f;
    if (smoke < 1.f) for (int j = 0, n = b.smoke > .7f ? 3 : b.smoke > .3f ? 2 : 1; j < n; ++j) {   // it leaves the mouth, rises and thins out
        const float w = b.smoke * (.75f + .5f * H(q.seed + j, 1)), side = H(q.seed + j, 2, -.06f, .06f);
        const V3 p = q.at + out * (.10f + (.70f + .3f * float(j)) * smoke) + s.r * side + s.u * (.02f + .16f * smoke);
        if (cold) s.Card(p, (.05f + .17f * smoke) * (.6f + w), Stage::Burst(j), kPuff, .55f * q.k * (1.f - smoke), 1.f, { .turn = float(j) * 80.f + q.spin, .hard = true });
        else s.Card(p, (.05f + .20f * smoke) * (.6f + w), Puff(3 + int(smoke * 15.f)), { .52f, .54f, .66f }, .34f * std::min(1.f, w) * q.k * (1.f - smoke) * Sm(0.f, .12f, smoke), 1.f, { .turn = float(j) * 80.f + q.spin, .hard = true });
    }
    if (q.age < .24f) for (int j = 0; j < int(float(b.sparks) * q.k + .5f); ++j) {   // sparks: short streaks ahead
        const float a = H(q.seed + j, 3) * kTurn, wide = H(q.seed + j, 4, .05f, .34f), fast = H(q.seed + j, 5, 2.4f, 5.2f), k = q.age / .24f;
        const V3 v = out + s.r * (std::cos(a) * wide) + s.u * (std::sin(a) * wide + .06f);
        const auto at = [&](float w) { return q.at + v * (fast * w) - V3{ 0, 3.f * w * w, 0 }; };
        if (gold) s.Card(at(q.age), .045f * (1.f - .6f * k), Of(Pic::Glint), b.star, 1.f - k, .15f, { .turn = 300.f * q.age + 40.f * float(j), .hard = true });
        else s.Band(at(std::max(0.f, q.age - .030f)), at(q.age), .0035f, b.tail, b.star, 0.f, 1.f - k, 0.f);
    }
    if (gun == int(math::Gun::Pistol) && q.age < .50f) {   // the cracker's paper
        static constexpr Dye kPaper[] = { { .95f, .20f, .16f }, { .98f, .78f, .20f }, { .25f, .72f, .30f }, { .30f, .50f, .98f }, { .92f, .90f, .84f } };
        for (int j = 0, n = int(8.f * q.k + .5f); j < n; ++j) {
            const float k = q.age / .50f, a = H(q.seed + j, 6) * kTurn, wide = H(q.seed + j, 7, .08f, .42f), fast = H(q.seed + j, 8, 1.1f, 2.4f) * (1.f - .5f * k), flip = std::cos(q.age * H(q.seed + j, 9, 14.f, 30.f) + float(j));
            const V3 p = q.at + (out + s.r * (std::cos(a) * wide) + s.u * (std::sin(a) * wide + .10f)) * (fast * q.age) - V3{ 0, 1.5f * q.age * q.age, 0 };
            s.Card(p, .012f, Of(Pic::Paper), kPaper[(q.seed + j) % 5], Sm(1.f, .7f, k), 1.f, { .turn = 200.f * q.age + 70.f * float(j), .aspect = std::max(.15f, std::fabs(flip)) * .8f, .hard = true });
        }
    }
    if (cold && q.age < .35f) for (int j = 0, n = int(6.f * q.k + .5f); j < n; ++j) {
        const float k = q.age / .35f, a = H(q.seed + j, 3) * kTurn, wide = H(q.seed + j, 4, .06f, .30f);
        s.Card(q.at + (out + s.r * (std::cos(a) * wide) + s.u * (std::sin(a) * wide)) * (H(q.seed + j, 5, 1.2f, 2.8f) * q.age), .022f, Of(j % 2 ? Pic::FlakeA : Pic::FlakeB), { .82f, .95f, 1.f }, 1.f - k, 1.f, { .turn = 160.f * q.age + 60.f * float(j), .hard = true });
    }
}

// ---- the line of a shot: a short bright piece that runs out to where it went ----
struct Line { float wide, longest, stays; Dye core, glow; };
constexpr Line kTrail[int(math::Gun::Count)] = {
    {}, { .010f, 3.0f, .08f, { 1.f, .92f, .66f }, { 1.f, .58f, .16f } }, { .008f, 3.4f, .06f, { 1.f, .90f, .58f }, { 1.f, .54f, .12f } },
    { .010f, 5.0f, .12f, { 1.f, .94f, .74f }, { 1.f, .62f, .22f } }, { .008f, 1.6f, .06f, { 1.f, .76f, .40f }, { 1.f, .36f, .06f } },
    { .014f, 9.0f, .70f, { .86f, .97f, 1.f }, { .26f, .60f, 1.f } }, {}, {},
};
void Trail(const Stage& s, const Shot& q) {           // at: the muzzle; dir: where it ended (a place); what: the weapon
    const int gun = std::clamp(q.what, 0, int(math::Gun::Count) - 1);
    const Line& l = kTrail[gun];
    const V3 way = q.dir - q.at;
    const float far_ = math::Len(way);
    if (l.wide <= 0.f || far_ < 1.2f) return;
    const V3 d = way * (1.f / far_);
    const float cross = std::clamp(far_ / 260.f, .022f, .085f), head = std::min(1.f, q.age / cross) * far_, tail = std::max(0.f, (q.age / cross) * far_ - std::min(l.longest, far_ * .6f));
    const float start = .25f;                         // (not out of his own eye)
    if (tail < far_) {
        const float a = std::max(start, std::min(tail, far_)), b = std::max(a + .02f, head);
        s.Band(q.at + d * a, q.at + d * b, l.wide * 3.2f, l.glow, l.glow, 0.f, .55f, 0.f);
        s.Band(q.at + d * a, q.at + d * b, l.wide, l.core, l.core, 0.f, 1.f, .25f);
    }
    if (q.age < l.stays) {                            // and what hangs in the air after it
        const float a = 1.f - q.age / l.stays, end = std::max(start + .3f, head);
        s.Band(q.at + d * start, q.at + d * end, l.wide * (1.f + 1.5f * (1.f - a)), l.glow, l.glow, .02f, .24f * a, .5f);
        if (gun == int(math::Gun::Icicle)) for (int j = 0; j < 4 + s.Some(8.f); ++j) {
            const float at = start + .8f + (end - start - .8f) * H(q.seed + j, 11);
            s.Card(q.at + d * at + V3{ H(q.seed + j, 12, -.05f, .05f), H(q.seed + j, 13, -.05f, .05f) - .5f * q.age * q.age, H(q.seed + j, 14, -.05f, .05f) }, .030f, Of(j % 2 ? Pic::FlakeA : Pic::FlakeB), { .82f, .94f, 1.f }, .9f * a, 1.f, { .turn = 90.f * q.age + 50.f * float(j) });
        }
    }
}

// ---- where a shot meets the level ----
constexpr Pic kDentOf[] = { Pic::DentSnow, Pic::DentStone, Pic::DentWood, Pic::DentIce };
void Dent(const Stage& s, const Shot& q) {            // dir: away from the surface; what: 0 snow, 1 stone, 2 wood, 3 ice; tint: its colour; k: 1 .. 0 as it fades
    const int what = std::clamp(q.what, 0, 3);
    s.Lay(q.at, Norm(q.dir, { 0, 1, 0 }), q.size, Of(kDentOf[what]), { .55f + .45f * q.tint[0], .55f + .45f * q.tint[1], .55f + .45f * q.tint[2] }, q.k, 1.f, what == 2 ? H(q.seed, 1, -12.f, 12.f) : 360.f * H(q.seed, 1), .012f + .0015f * math::Len(q.at - s.eye));
}
void Met(const Stage& s, const Shot& q) {             // the same, just struck: a puff and what it broke off
    const int what = std::clamp(q.what, 0, 3);
    const V3 n = Norm(q.dir, { 0, 1, 0 });
    const Lie lie = Along(n);
    const float k = std::clamp(q.k, 0.f, 1.f), ease = 1.f - (1.f - k) * (1.f - k), z = q.size;
    const Dye dust = what == 0 || what == 3 ? kPuff : Dye{ std::min(1.f, .30f + .62f * q.tint[0]), std::min(1.f, .30f + .62f * q.tint[1]), std::min(1.f, .34f + .62f * q.tint[2]) };
    for (int j = 0, m = 1 + s.Some(3.f); j < m; ++j)
        s.Card(q.at + n * ((.05f + .10f * float(j)) * z * 4.f + .22f * ease * z * 4.f) + V3{ 0, .05f * ease * float(j), 0 }, z * (.55f + .30f * float(j) + 1.35f * ease) * s.thin * (what == 0 ? 1.f : .8f),
               Stage::Burst(q.seed + j), dust, (what == 0 ? .85f : .72f) * (1.f - k) * (1.f - .14f * float(j)), 1.f, { .turn = float(q.seed) * 67.f + 80.f * float(j) });
    if (what == 1 && q.age < .10f) s.Glint(q.at + n * .05f, z * .9f, float(q.seed) * 31.f, 1.f - q.age / .10f);   // a spark off the stone
    const float gone = Sm(1.f, .65f, k);
    for (int j = 0, m = 3 + s.Some(7.f); j < m; ++j) {
        const int i = q.seed * 11 + j;
        const float a = H(i, 2) * kTurn, out = H(i, 3, .3f, 1.5f), up = H(i, 4, 1.2f, 3.1f);
        const V3 v = n * up + (lie.x * std::cos(a) + lie.y * std::sin(a)) * out + V3{ 0, .7f, 0 };
        const V3 p = Thrown(q.at + n * .03f, v, q.age, 11.f, n.y > .7f ? q.at.y + .02f : q.at.y - 9.f);
        const float size = z * H(i, 5, .10f, .26f) * gone, turn = q.age * H(i, 6, 300.f, 1100.f);
        if (what == 2) Shard(s, Chip(i), p, a * kDeg, 80.f + turn, size * 3.4f);
        else if (what == 3) Shard(s, Splinter(i), p, a * kDeg, 80.f + turn, size * 2.6f);
        else s.Solid(j % 2 ? kClod1 : kClod2, p, vm::Mul(vm::RotY(a * kDeg), vm::RotX(turn)), what == 0 ? V3{ size, size, size } : V3{ size, size * .55f, size * .8f }, what == 0 ? kSnow : Chipped(q.tint));
    }
}

// ---- a creature that is hit: snow off it, and a little of what it is made of ----
void Bits(const Stage& s, const Shot& q) {            // dir: toward him; what: enemy::Role; back: in the head; minor: a light hit; k: 0 .. 1
    enum Of_ { Troll, Snowman, Small_, Big, Hedgehog, Raven };   // (the order of enemy::Role: rusher, thrower, leaper, brute, roller, flyer)
    static constexpr int kOf[] = { Troll, Snowman, Small_, Big, Hedgehog, Raven };
    const int what = kOf[std::clamp(q.what, 0, 5)];
    const V3 n = Norm(q.dir);
    const Lie lie = Along(n);
    const float k = std::clamp(q.k, 0.f, 1.f), ease = 1.f - (1.f - k) * (1.f - k), z = q.size, gone = Sm(1.f, .7f, k);
    for (int j = 0, m = 1 + s.Some(q.minor ? 2.f : 4.f); j < m; ++j) {
        const float a = float(j) * 2.4f + float(q.seed), wide = .20f * float(j % 3) * z;
        s.Card(q.at + n * (.06f + (.10f * float(j) + .25f * ease) * z) + lie.x * (std::cos(a) * wide * ease) + lie.y * (std::sin(a) * wide * ease + .12f * ease * z), z * (.17f + .05f * float(j) + .34f * ease) * s.thin, Stage::Burst(q.seed + j),
               what == Raven || what == Hedgehog ? Dye{ .62f, .68f, .82f } : kPuff, .88f * (1.f - k), 1.f, { .turn = float(q.seed) * 67.f + 60.f * float(j) });
    }
    for (int j = 0, m = (q.minor ? 2 : 4) + s.Some(q.minor ? 4.f : 10.f); j < m; ++j) {
        const int i = q.seed * 13 + j;
        const float a = H(i, 2) * kTurn, out = H(i, 3, .4f, 2.0f), turn = q.age * H(i, 6, 200.f, 800.f);
        const V3 v = n * H(i, 4, .5f, 2.1f) + (lie.x * std::cos(a) + lie.y * std::sin(a)) * out + V3{ 0, H(i, 7, .8f, 2.6f), 0 };
        if (what == Raven) {                          // feathers: they do not fall, they sail
            const float ph = q.age * H(i, 8, 3.f, 6.f) + float(i);
            const V3 p = q.at + v * (.42f * (1.f - std::exp(-3.2f * q.age))) + V3{ .10f * std::sin(ph), -.55f * q.age * q.age, .10f * std::cos(ph) };
            s.Card(p, .11f * H(i, 5, .7f, 1.2f), Of(Pic::Feather), kWhite, Sm(1.f, .6f, k), 1.f, { .turn = a * kDeg + 40.f * std::sin(ph) });
            continue;
        }
        const V3 p = Thrown(q.at + n * .05f, v, q.age, 9.5f, q.floorY);
        const float size = H(i, 5, .022f, .050f) * (what == Big ? 1.5f : 1.f) * (.6f + .4f * z) * gone;
        const M34 spun = vm::Mul(vm::RotY(a * kDeg), vm::RotX(turn));
        const int which = j % 2 ? kClod1 : kClod2;
        if (what == Hedgehog) Shard(s, Chip(i), p, a * kDeg, 80.f + turn, size * 3.6f);                                  // its quills
        else if (what == Snowman && j % 5 == 4) s.Solid(which, p, spun, size * .8f, { .10f, .10f, .12f });               // a button of coal
        else if (what == Troll && j % 3 == 1) s.Solid(which, p, spun, V3{ size, size * .35f, size * .8f }, { .30f, .62f, 1.05f });   // its blue coat
        else s.Solid(which, p, spun, size * (what == Snowman ? 1.35f : 1.f), kSnow);
    }
    if (q.back && q.age < .30f) {                     // in the head: gold
        const float h = q.age / .30f;
        s.Glint(q.at + n * .12f, .30f * z * (1.f - .35f * h), 12.f, 1.f - h * h);
        for (int j = 0, m = 2 + s.Some(4.f); j < m; ++j) {
            const float a = float(j) * kTurn / float(m) + .4f;
            s.Glint(q.at + n * .10f + (s.r * std::cos(a) + s.u * std::sin(a)) * ((.12f + .42f * h) * z), .085f * z * (1.f - h), 80.f * h, 1.f - h);
        }
    }
}

// ---- how he moves ----
// A place his boots go through in a slide: snow to both sides. dir: his way, as long as he is fast (m/s): it is pushed along
// for a moment, or he would be past it before it is seen.
void Skid(const Stage& s, const Shot& q) {
    const V3 d = Norm({ q.dir.x, 0, q.dir.z }), side{ d.z, 0, -d.x };
    const float fast = math::Len({ q.dir.x, 0, q.dir.z }), k = std::clamp(q.k, 0.f, 1.f), gone = Sm(1.f, .6f, k), along = fast * .42f * (1.f - std::exp(-q.age / .42f));
    const bool snow = q.what == 0 || q.what == 3;
    const Dye dust = snow ? kPuff : Dye{ std::min(1.f, .34f + .6f * q.tint[0]), std::min(1.f, .34f + .6f * q.tint[1]), std::min(1.f, .38f + .6f * q.tint[2]) };
    for (int e = 0; e < 2; ++e) {
        const int i = q.seed * 5 + e;
        const float w = e ? 1.f : -1.f, a = (snow ? .62f : .48f) * (1.f - k);
        const V3 from = q.at + side * (w * .30f) + V3{ 0, .04f, 0 };
        for (int j = 0; j < (s.density > .4f ? 2 : 1); ++j) {
            const V3 v = side * (w * H(i + 90 * j, 2, .7f, 2.2f)) + V3{ 0, H(i + 90 * j, 4, 1.0f, 2.4f), 0 };
            s.Card(Thrown(from, v, q.age, 6.f, q.at.y) + d * (along * (j ? .8f : 1.f)) + V3{ 0, .07f, 0 }, (.11f + .34f * k) * s.thin * H(i, 5, .8f, 1.25f), Stage::Burst(i + j), dust, a, 1.f, { .turn = float(i + 3 * j) * 47.f });
        }
        for (int j = 0; j < 1 + s.Some(2.f); ++j) {
            const int c = i * 3 + j;
            const V3 v = side * (w * H(c, 6, .7f, 2.8f)) + V3{ 0, H(c, 8, 1.6f, 3.2f), 0 };
            s.Solid(c % 2 ? kClod1 : kClod2, Thrown(from, v, q.age, 10.f, q.at.y + .02f) + d * (along * H(c, 7, .8f, 1.35f)), vm::Mul(vm::RotY(float(c) * 71.f), vm::RotX(q.age * 700.f)), H(c, 9, .012f, .034f) * gone, snow ? kSnow : Chipped(q.tint));
        }
    }
}
void Speed(const Stage& s, const Shot& q) {           // snow in the air drawn out to streaks at the edges of what he sees. dir: his way; k: how much
    const V3 d = Norm(q.dir), near_ = std::fabs(d.y) > .9f ? V3{ 1, 0, 0 } : V3{ 0, 1, 0 };
    const V3 x = Norm(math::Cross(near_, d), { 1, 0, 0 }), y = math::Cross(d, x);
    const float mid = 2.9f * math::Dot(d, s.f);           // round him, and as far as he sees: behind his way when he dashes backwards
    for (int j = 0, m = 14 + s.Some(34.f); j < m; ++j) {
        const int i = q.seed * 29 + j;
        const float a = (float(j) + H(i, 1)) * 2.39996f, r = H(i, 2, 1.0f, 2.7f), ph = Fract(q.age * H(i, 3, 2.0f, 3.2f) + H(i, 4)), z = mid + 3.1f - 6.2f * ph;
        const V3 p = s.eye + x * (std::cos(a) * r) + y * (std::sin(a) * r * .8f) + d * z;
        const float l = H(i, 5, .45f, 1.0f);
        s.Band(p + d * l, p, .0075f, { .72f, .84f, 1.f }, { .86f, .94f, 1.f }, 0.f, .78f * q.k * std::sin(kPi * ph), .3f);
    }
}

// ---- v105: a parry meets something: a hard star where the two touch, a ring, and what flies off ----
void Clash(const Stage& s, const Shot& q) {
    const float k = std::clamp(q.k, 0.f, 1.f), ease = 1.f - (1.f - k) * (1.f - k) * (1.f - k), z = q.size, flash = std::max(0.f, 1.f - k * 2.6f);
    const bool gold = q.what >= 2;
    const Dye hue = gold ? Dye{ 1.f, .74f, .28f } : q.what == 1 ? Dye{ .50f, .78f, 1.f } : Dye{ .72f, .82f, 1.f }, core = gold ? Dye{ 1.f, .95f, .78f } : Dye{ .92f, .97f, 1.f };
    const float turn = 14.f + 23.f * float(q.seed % 3);
    if (flash > 0.f) {
        const float grow = .75f + .45f * (1.f - flash);
        s.Card(q.at, z * .95f, Of(Pic::Soft), hue, .55f * flash, 0.f);
        s.Card(q.at, z * 1.10f * grow, Of(Pic::Glint), hue, flash, .20f, { .turn = turn });
        s.Card(q.at, z * .72f * grow, Of(Pic::Glint), core, flash, .30f, { .turn = turn + 45.f });
        s.Card(q.at, z * .26f, Of(Pic::Soft), core, flash, .2f);
    }
    if (q.what > 0) s.Card(q.at, z * (.25f + .85f * ease), Of(Pic::Rings), hue, .60f * (1.f - k) * (1.f - k), 0.f, { .turn = turn * 2.f });
    const float gone = 1.f - Sm(.45f, 1.f, k);
    for (int j = 0, m = 4 + s.Some(q.what > 0 ? 7.f : 3.f); j < m; ++j) {   // sparks, straight out and slowing down
        const int i = q.seed * 17 + j;
        const float a = (float(j) + H(i, 1, .1f, .9f)) / float(m) * kTurn, far = z * H(i, 2, .7f, 1.5f), len = z * H(i, 3, .16f, .34f) * (1.f - ease * .7f);
        const V3 way = Norm(s.r * std::cos(a) + s.u * std::sin(a) + s.f * H(i, 4, -.3f, .5f)), tip = q.at + way * (z * .10f + far * ease) - V3{ 0, .25f * k * k, 0 };
        s.Band(tip, tip - way * len, z * .020f, core, hue, gone, .15f * gone, .25f);
    }
    for (int j = 0, m = gold ? 2 + s.Some(4.f) : s.Some(4.f); j < m; ++j) {   // a few little stars, or crumbs of snow
        const int i = q.seed * 23 + j;
        const float a = H(i, 5) * kTurn, out = z * H(i, 6, .8f, 2.0f);
        const V3 p = Thrown(q.at, s.r * (std::cos(a) * out) + V3{ 0, H(i, 7, .6f, 2.0f), 0 } + s.f * (std::sin(a) * out * .6f), q.age, 6.f, q.at.y - 9.f);
        if (gold) s.Glint(p, z * .22f * gone, float(i) * 31.f, gone);
        else s.Solid(j % 2 ? kClod1 : kClod2, p, vm::Mul(vm::RotY(a * kDeg), vm::RotX(700.f * q.age)), z * H(i, 8, .03f, .07f) * gone, kSnow);
    }
}
