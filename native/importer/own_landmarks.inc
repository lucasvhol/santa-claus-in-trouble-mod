// The landmarks of The Long Way Home (chapters 31-35): each of its levels has one great thing that is seen from the start and reached at the
// end. Part of own_toys.cpp: made with its Shaper and its pictures.

// What stands far below: a square or round shaft of the game's stones, 3 m to a picture, down to `to`.
void Shaft(Shaper& w, float half, float from, float to) {
    const int n = std::max(1, int(std::lround(half * 2 / 3.f)));
    for (int k = 0; k < 4; ++k) {
        const uint32_t f = w.Size();
        for (float y = from; y > to + 0.01f; y -= 3.f) for (int i = 0; i < n; ++i) {
            const float x0 = -half + 2 * half * float(i) / float(n), x1 = -half + 2 * half * float(i + 1) / float(n), low = std::max(to, y - 3.f);
            w.Flat({ x0, y, half }, { x1, y, half }, { x1, low, half }, { x0, low, half }, Part(kBrick, 0, 1, 0, (y - low) / 3.f), { 0, 0, 1 });
        }
        w.Move(f, 90.f * float(k), {});
    }
}
// A roof with four sides over a square of `half`, its foot at y.
void Hip(Shaper& roof, Shaper& m, float half, float y, float high) {
    for (int k = 0; k < 4; ++k) {
        const uint32_t f = roof.Size();
        const V3 a{ -half, y, half }, b{ half, y, half }, tip{ 0, y + high, 0 };
        for (int j = 0; j < 3; ++j) {
            const float t0 = float(j) / 3, t1 = float(j + 1) / 3;
            const auto at = [&](const V3& p, float t) { return Add(Mul(p, 1 - t), Mul(tip, t)); };
            roof.Flat(at(a, t1), at(b, t1), at(b, t0), at(a, t0), Part(kSlates, 0.5f * t1, 1 - 0.5f * t1), { 0, half, high });
        }
        roof.Move(f, 90.f * float(k), {});
        const uint32_t g = m.Size();
        m.Box({ -half - 0.1f, y - 0.12f, half - 0.22f }, { half + 0.1f, y + 0.12f, half + 0.12f }, 0.05f, At(kSnow), At(kSnow), At(kSnow));
        m.Move(g, 90.f * float(k), {});
    }
    m.Turn({ { 0, y + high + 0.35f }, { 0.35f, y + high - 0.1f }, { 0.7f, y + high - 0.95f }, { 0.62f, y + high - 1.05f } }, {}, 10, At(kSnow), 2, 0, false, {}, -1.f);
    m.Globe({ 0, y + high + 0.55f, 0 }, 0.30f, 0.30f, 10, 7, At(kGold));
}
void LitWindow(Shaper& m, float y, float deg, float r, float size) {
    const uint32_t f = m.Size();
    m.Flat({ -size, 2 * size, r }, { size, 2 * size, r }, { size, 0, r }, { -size, 0, r }, At(kWindow), { 0, 0, 1 });
    m.Box({ -size * 1.15f, -0.14f, r - 0.1f }, { size * 1.15f, 0.f, r + 0.22f }, 0.03f, At(kSnow), At(kSnow), At(kSnow));
    m.Move(f, deg, { 0, y, 0 });
}
std::string ClockTower() {   // 0 = the foot of the clock's storey; the shaft goes 32 m down, the spire ends at 19 m
    Shaper wall("wall_01"), roof("houses_01"), m;
    Shaft(wall, 2.9f, 0.f, -32.f);
    wall.Box({ -3.35f, -0.5f, -3.35f }, { 3.35f, 0.f, 3.35f }, 0.f, Part(kBrick, 0, 1, 0, 0.16f), Part(kBrick, 0, 1, 0, 0.3f), Part(kBrick, 0, 1, 0, 0.3f));
    Shaft(wall, 3.05f, 6.f, 0.f);
    wall.Box({ -3.45f, 6.f, -3.45f }, { 3.45f, 6.5f, 3.45f }, 0.f, Part(kBrick, 0, 1, 0, 0.16f), Part(kBrick, 0, 1, 0, 0.3f), Part(kBrick, 0, 1, 0, 0.3f));
    for (int k = 0; k < 4; ++k) {
        const uint32_t f = m.Size();
        m.Turn({ { 0, 0 }, { 2.25f, 0 } }, {}, 32, At(kClock), 1, 0, true);   // the face, lying; stood up below
        for (uint32_t i = f; i < m.Size(); ++i) { auto& q = m.part.v[i]; q.p = { q.p.x, 3.1f - q.p.z, 3.10f }; q.n = { 0, 0, 1 }; }
        std::vector<V3> rim;
        for (int i = 0; i <= 32; ++i) { const float a = 2 * kPi * float(i) / 32; rim.push_back({ 2.32f * std::cos(a), 3.1f + 2.32f * std::sin(a), 3.12f }); }
        m.Tube(rim, 0.15f, 6, At(kGold), 0.5f, 0, true);
        const auto hand = [&](float deg, float len, float wide) {   // from twelve, with the clock
            const float a = deg * kPi / 180;
            const V3 d{ std::sin(a), std::cos(a), 0 }, s{ d.y, -d.x, 0 }, c{ 0, 3.1f, 3.17f };
            m.Flat(Add(c, Add(Mul(d, len), Mul(s, -0.3f * wide))), Add(c, Add(Mul(d, len), Mul(s, 0.3f * wide))), Add(c, Add(Mul(d, -0.3f), Mul(s, wide))), Add(c, Add(Mul(d, -0.3f), Mul(s, -wide))), At(kBlack), { 0, 0, 1 });
        };
        hand(147.f, 1.25f, 0.13f);   // five to five: the sun goes down
        hand(-30.f, 1.9f, 0.09f);
        m.Globe({ 0, 3.1f, 3.15f }, 0.16f, 0.16f, 8, 6, At(kGold));
        for (float s : { -1.f, 1.f }) m.Box({ s * 2.95f - 0.3f, 6.5f, 2.65f }, { s * 2.95f + 0.3f, 10.6f, 3.25f }, 0.05f, At(kPlaster), At(kPlaster), At(kPlaster));
        m.Box({ -3.0f, 6.5f, 2.95f }, { 3.0f, 7.3f, 3.15f }, 0.03f, At(kBrown), At(kSnow), At(kBrown));
        LitWindow(m, -5.5f, 0.f, 2.95f, 0.7f);
        LitWindow(m, -12.5f, 0.f, 2.95f, 0.7f);
        m.Move(f, 90.f * float(k), {});
    }
    // the bell in the open storey
    m.Turn({ { 0.12f, 10.4f }, { 0.5f, 10.2f }, { 0.75f, 9.4f }, { 0.95f, 8.5f }, { 1.35f, 7.9f }, { 1.3f, 7.8f }, { 0.8f, 8.3f } }, {}, 18, At(kGold), 2, 0, false, {}, 0.3f);
    m.Globe({ 0, 7.85f, 0 }, 0.22f, 0.22f, 8, 6, At(kIron));
    Hip(roof, m, 3.75f, 10.6f, 8.f);
    return Save({ std::move(wall), std::move(m), std::move(roof) });
}
std::string Windmill() {   // 0 = the ground before its door; the sails turn at 9.2 m, 3.9 m before its middle (+z)
    Shaper stone("wall_01"), roof("houses_01"), m;
    Bricks(stone, 3.9f, 0.9f, -29.1f, 8);
    stone.Turn({ { 3.5f, 0.95f }, { 3.9f, 0.9f } }, {}, 32, Part(kBrick, 0, 1, 0, 0.1f), 8);
    m.Turn({ { 2.45f, 10.2f }, { 2.8f, 7.f }, { 3.15f, 4.f }, { 3.5f, 0.9f } }, {}, 24, At(kPlaster), 6, 1, false, {}, -1.f);
    for (float y : { 9.9f, 3.9f }) m.Turn({ { (y > 5 ? 2.56f : 3.26f), y + 0.16f }, { (y > 5 ? 2.62f : 3.30f), y - 0.16f } }, {}, 24, At(kBrown), 6);
    roof.Turn({ { 0, 13.4f }, { 0.9f, 12.9f }, { 1.9f, 11.7f }, { 2.95f, 10.0f } }, {}, 20, kSlates, 5, 3, false, {}, -1.f);
    m.Snow([](float a) { return V3{ 2.9f * std::cos(a), 0, 2.9f * std::sin(a) }; }, 10.05f, 0.10f, 0.28f, 36, false, 0.84f);
    m.Turn({ { 0, 13.75f }, { 0.6f, 13.4f }, { 1.2f, 12.75f }, { 1.15f, 12.6f } }, {}, 14, At(kSnow), 2, 0, false, [](float a) { return 1.f + 0.1f * std::sin(5 * a); }, -1.f);
    m.Tube({ { 0, 9.2f, 1.6f }, { 0, 9.2f, 4.1f } }, 0.34f, 10, At(kBrown), 0.8f);
    const uint32_t d = m.Size();
    m.Flat({ -0.75f, 2.4f, 3.36f }, { 0.75f, 2.4f, 3.36f }, { 0.75f, 0.f, 3.95f }, { -0.75f, 0.f, 3.95f }, At(kDoor), { 0, 0.2f, 1 });
    m.Move(d, 0, { 0, 0.9f, -0.35f });
    for (float a : { 90.f, 180.f, 270.f }) { LitWindow(m, 5.2f, a, 3.08f, 0.55f); LitWindow(m, 1.8f, a + 45.f, 3.46f, 0.55f); }
    return Save({ std::move(stone), std::move(m), std::move(roof) });
}
std::string Sails() {   // four sails that turn about z; 8.6 m each
    Shaper m;
    for (int k = 0; k < 4; ++k) {
        // each lies along +x here and is stood up: x, y of the picture plane
        std::vector<std::array<V3, 2>> bars;
        const float a = 2 * kPi * float(k) / 4, c = std::cos(a), s = std::sin(a);
        const auto at = [&](float x, float y, float z) { return V3{ x * c - y * s, x * s + y * c, z }; };
        m.Tube({ at(0, 0, 0.1f), at(8.6f, 0, 0.1f) }, 0.15f, 6, At(kBrown), 1.2f);
        m.Tube({ at(1.5f, 1.75f, 0.1f), at(8.5f, 1.75f, 0.1f) }, 0.08f, 5, At(kBrown), 1.2f);
        for (int i = 0; i <= 5; ++i) m.Tube({ at(1.5f + 1.4f * float(i), 0, 0.1f), at(1.5f + 1.4f * float(i), 1.75f, 0.1f) }, 0.06f, 4, At(kBrown), 0.9f);
        for (float z : { 0.02f, 0.05f }) for (int i = 0; i < 5; ++i)
            m.Flat(at(1.5f + 1.4f * float(i), 1.7f, z), at(2.9f + 1.4f * float(i), 1.7f, z), at(2.9f + 1.4f * float(i), 0.05f, z), at(1.5f + 1.4f * float(i), 0.05f, z), At(i & 1 ? kRed : kCream), { 0, 0, z > 0.03f ? 1.f : -1.f });
    }
    m.Globe({ 0, 0, 0.15f }, 0.55f, 0.55f, 12, 8, At(kGold));
    return m.File();
}
void Deer(Shaper& m, V3 at, float deg, bool gold) {   // a toy reindeer on its gold pole
    const uint32_t f = m.Size();
    const Cell coat = At(gold ? kCream : kBrown);
    m.Globe({ 0, 1.35f, 0 }, 0.36f, 0.36f, 10, 7, coat);
    for (uint32_t i = f; i < m.Size(); ++i) { auto& q = m.part.v[i]; q.p.z *= 1.9f; }
    m.Tube({ { 0, 1.45f, 0.45f }, { 0, 2.05f, 0.85f } }, 0.19f, 7, coat, 0.4f);
    const uint32_t h = m.Size();
    m.Globe({}, 0.22f, 0.22f, 8, 6, coat);
    for (uint32_t i = h; i < m.Size(); ++i) { auto& q = m.part.v[i]; q.p.z *= 1.5f; }
    m.Move(h, 0, { 0, 2.12f, 1.02f });
    m.Globe({ 0, 2.10f, 1.36f }, 0.09f, 0.09f, 7, 5, At(kRed));
    for (float s : { -1.f, 1.f }) {
        for (float z : { -0.42f, 0.42f }) m.Tube({ { s * 0.18f, 1.2f, z }, { s * 0.2f, 0.75f, z * 1.5f }, { s * 0.2f, 0.34f, z * 1.1f } }, 0.075f, 5, coat, 0.4f);
        m.Tube({ { s * 0.10f, 2.28f, 0.92f }, { s * 0.34f, 2.62f, 0.80f }, { s * 0.40f, 2.95f, 0.92f } }, 0.045f, 4, At(kGold), 0.3f);
        m.Tube({ { s * 0.34f, 2.62f, 0.80f }, { s * 0.58f, 2.78f, 0.70f } }, 0.035f, 4, At(kGold), 0.3f);
    }
    m.Box({ -0.37f, 1.45f, -0.26f }, { 0.37f, 1.74f, 0.26f }, 0.06f, At(kRed), At(kRed), At(kRed));
    m.Tube({ { 0, 0, 0 }, { 0, 3.3f, 0 } }, 0.06f, 6, At(kGold), 1.1f);
    m.Globe({ 0, 3.4f, 0 }, 0.16f, 0.16f, 8, 6, At(kGold));
    m.Move(f, deg, at);
}
std::string Carousel() {   // the deck that turns: 11.6 m across, its top at 0; six reindeer near its edge
    Shaper m;
    constexpr int kWedge = 24;
    for (int k = 0; k < kWedge; ++k) {
        const float a = 2 * kPi * float(k) / kWedge, b = 2 * kPi * float(k + 1) / kWedge;
        const auto p = [](float r, float t, float y) { return V3{ r * std::cos(t), y, r * std::sin(t) }; };
        const Cell c = At((k / 2) & 1 ? kCream : kRed);
        m.Flat(p(1.2f, a, 0), p(1.2f, b, 0), p(3.5f, b, 0), p(3.5f, a, 0), Part(c, 0, 1, 0, 0.4f), { 0, 1, 0 });
        m.Flat(p(3.5f, a, 0), p(3.5f, b, 0), p(5.6f, b, 0), p(5.6f, a, 0), Part(c, 0, 1, 0.4f, 0.8f), { 0, 1, 0 });
    }
    m.Turn({ { 5.55f, 0.f }, { 5.65f, 0.07f }, { 5.8f, 0.05f }, { 5.85f, -0.1f }, { 5.8f, -0.75f }, { 5.6f, -0.85f } }, {}, 48, At(kBand), 12, 0, false, {}, 0.7f);
    m.Turn({ { 5.6f, -0.85f }, { 3.4f, -1.5f }, { 1.6f, -2.4f }, { 1.2f, -3.4f }, { 0.f, -3.5f } }, {}, 24, At(kGreen), 6, 1, false, {}, -1.f);
    for (int k = 0; k < 24; ++k) { const float a = 2 * kPi * (float(k) + 0.5f) / 24; m.Globe({ 5.88f * std::cos(a), -0.42f, 5.88f * std::sin(a) }, 0.12f, 0.12f, 7, 5, At(kLit)); }
    for (int k = 0; k < 6; ++k) { const float a = 2 * kPi * float(k) / 6; Deer(m, { 4.75f * std::cos(a), 0, 4.75f * std::sin(a) }, a * 180 / kPi, k & 1); }
    return m.File();
}
std::string CarouselPole() {   // the middle that stands still: mirrors, a small striped roof, a star; 24 m of post below
    Shaper m;
    m.Turn({ { 1.1f, 5.2f }, { 1.25f, 5.0f }, { 1.05f, 4.8f }, { 1.05f, 0.5f }, { 1.3f, 0.2f }, { 1.3f, 0.02f } }, {}, 16, At(kGold), 8, 0, false, {}, 0.5f);
    for (int k = 0; k < 8; ++k) {
        const uint32_t f = m.Size();
        m.Flat({ -0.32f, 4.5f, 1.04f }, { 0.32f, 4.5f, 1.04f }, { 0.32f, 0.9f, 1.04f }, { -0.32f, 0.9f, 1.04f }, At(k & 1 ? kSilver : kLit), { 0, 0, 1 });
        m.Move(f, 45.f * float(k), {});
    }
    constexpr int kWedge = 16;
    const auto p = [](float r, float t, float y) { return V3{ r * std::cos(t), y, r * std::sin(t) }; };
    for (int k = 0; k < kWedge; ++k) {
        const float a = 2 * kPi * float(k) / kWedge, b = 2 * kPi * float(k + 1) / kWedge, mid = (a + b) / 2;
        const Cell c = At(k & 1 ? kBalloonCream : kBalloonRed);
        m.Flat(p(0.1f, a, 7.4f), p(0.1f, b, 7.4f), p(2.9f, b, 5.6f), p(2.9f, a, 5.6f), c, { std::cos(mid), 1.2f, std::sin(mid) });
        m.Flat(p(0.1f, a, 6.9f), p(0.1f, b, 6.9f), p(2.9f, b, 5.6f), p(2.9f, a, 5.6f), At(kCream), { -std::cos(mid), -1.2f, -std::sin(mid) });
        m.Flat(p(2.9f, a, 5.6f), p(2.9f, b, 5.6f), p(2.95f, mid, 5.05f), p(2.95f, mid, 5.05f), c, { std::cos(mid), 0, std::sin(mid) });
        m.Globe(p(2.95f, mid, 5.0f), 0.13f, 0.13f, 7, 5, At(kLit));
    }
    m.Globe({ 0, 7.6f, 0 }, 0.35f, 0.35f, 10, 7, At(kGold));
    const uint32_t f = m.Size();
    m.Star(0.9f, 0.4f, 0.22f);
    for (uint32_t i = f; i < m.Size(); ++i) { m.part.v[i].u = At(kGold).u0 + 0.05f; m.part.v[i].v = At(kGold).v0 + 0.03f; }
    m.Move(f, 0, { 0, 8.7f, 0 });
    m.Turn({ { 0.9f, -3.2f }, { 0.9f, -27.f } }, {}, 14, At(kGreen), 7);
    return m.File();
}
std::string Lighthouse() {   // 0 = its rock's top; the light at 19.6 m, the rock goes 28 m down
    Shaper stone("wall_01"), m;
    Bricks(stone, 3.6f, 0.f, -30.f, 8);
    stone.Turn({ { 2.4f, 0.03f }, { 3.6f, 0.f } }, {}, 32, Part(kBrick, 0, 1, 0, 0.3f), 8);
    const auto r = [](float y) { return 2.75f - 0.055f * y; };
    for (int k = 0; k < 6; ++k) { const float y = 2.9f * float(k); m.Turn({ { r(y + 2.9f), y + 2.9f }, { r(y), y } }, {}, 28, At(k & 1 ? kCream : kRed), 7, 1, false, {}, -1.f); }
    m.Turn({ { 1.2f, 17.72f }, { 2.7f, 17.7f }, { 2.75f, 17.5f }, { 1.7f, 16.9f } }, {}, 28, At(kIron), 7);
    for (int k = 0; k < 14; ++k) { const float a = 2 * kPi * float(k) / 14; m.Tube({ { 2.6f * std::cos(a), 17.7f, 2.6f * std::sin(a) }, { 2.6f * std::cos(a), 18.7f, 2.6f * std::sin(a) } }, 0.045f, 4, At(kIron), 1.f); }
    { std::vector<V3> rail; for (int i = 0; i <= 28; ++i) { const float a = 2 * kPi * float(i) / 28; rail.push_back({ 2.6f * std::cos(a), 18.7f, 2.6f * std::sin(a) }); } m.Tube(rail, 0.06f, 5, At(kIron), 0.6f, 0, true); }
    m.Turn({ { 1.35f, 20.6f }, { 1.35f, 18.6f } }, {}, 16, At(kLit), 8);
    m.Turn({ { 1.45f, 18.6f }, { 1.45f, 17.7f } }, {}, 16, At(kRed), 8);
    for (int k = 0; k < 8; ++k) { const float a = 2 * kPi * float(k) / 8; m.Tube({ { 1.4f * std::cos(a), 18.6f, 1.4f * std::sin(a) }, { 1.4f * std::cos(a), 20.6f, 1.4f * std::sin(a) } }, 0.06f, 4, At(kIron), 1.f); }
    m.Turn({ { 0, 22.4f }, { 0.7f, 22.1f }, { 1.35f, 21.4f }, { 1.75f, 20.6f }, { 1.4f, 20.5f } }, {}, 18, At(kRed), 3, 0, false, {}, 0.f);
    m.Snow([](float a) { return V3{ 1.72f * std::cos(a), 0, 1.72f * std::sin(a) }; }, 20.7f, 0.07f, 0.2f, 28, false, 0.8f);
    m.Turn({ { 0, 22.75f }, { 0.5f, 22.4f }, { 0.95f, 21.95f }, { 0.9f, 21.85f } }, {}, 12, At(kSnow), 2, 0, false, {}, -1.f);
    m.Globe({ 0, 23.f, 0 }, 0.26f, 0.26f, 9, 7, At(kGold));
    const uint32_t d = m.Size();
    m.Flat({ -0.8f, 2.6f, 2.68f }, { 0.8f, 2.6f, 2.68f }, { 0.8f, 0, 2.82f }, { -0.8f, 0, 2.82f }, At(kDoor), { 0, 0, 1 });
    m.Move(d, 180.f, {});
    for (int k = 0; k < 4; ++k) LitWindow(m, 4.2f + 3.f * float(k), 180.f + 90.f * float(k), r(5.f + 3.f * float(k)) + 0.05f, 0.48f);
    return Save({ std::move(stone), std::move(m) });
}
std::string Beacon() {   // a great fire in an iron basket; 0 = the floor it stands on
    Shaper m, wood("wood_01");
    m.Turn({ { 1.5f, 0.35f }, { 1.7f, 0.25f }, { 1.75f, -0.1f } }, {}, 16, At(kIron), 4);
    m.Turn({ { 0, 0.36f }, { 1.5f, 0.35f } }, {}, 16, At(kIron), 1, 0, true);
    for (int k = 0; k < 8; ++k) {
        const float a = 2 * kPi * float(k) / 8, c = std::cos(a), s = std::sin(a);
        m.Tube({ { 0.8f * c, 0.3f, 0.8f * s }, { 0.75f * c, 1.2f, 0.75f * s }, { 1.45f * c, 2.0f, 1.45f * s }, { 1.75f * c, 3.3f, 1.75f * s }, { 1.95f * c, 3.7f, 1.95f * s } }, 0.08f, 5, At(kIron), 0.6f);
        wood.Tube({ { 1.2f * c, 1.7f, 1.2f * s }, { -0.6f * c + 0.3f * s, 3.0f, -0.6f * s - 0.3f * c } }, 0.2f, 6, Part(kBoards, 0.02f, 0.18f), 1.f);
    }
    for (float y : { 2.05f, 3.3f }) { std::vector<V3> h; const float r = y > 3 ? 1.78f : 1.5f; for (int i = 0; i <= 24; ++i) { const float a = 2 * kPi * float(i) / 24; h.push_back({ r * std::cos(a), y, r * std::sin(a) }); } m.Tube(h, 0.09f, 5, At(kIron), 0.5f, 0, true); }
    for (int k = 0; k < 9; ++k) {   // the flames, the tallest in the middle
        const float a = 2.4f * float(k), r = k ? 0.35f + 0.09f * float(k) : 0.f, h = k ? 2.6f - 0.16f * float(k) : 3.9f, w = k ? 0.42f : 0.75f;
        m.Turn({ { 0, h }, { 0.28f * w, 0.72f * h }, { 0.8f * w, 0.36f * h }, { w, 0.16f * h }, { 0.6f * w, 0 } }, { r * std::cos(a), 2.3f, r * std::sin(a) }, 8, At(kFlame), 1, 0, false, [=](float t) { return 1.f + 0.2f * std::sin(3 * t + float(k)); }, -1.f);
    }
    return Save({ std::move(m), std::move(wood) });
}
std::string StarFloat() {   // a thick golden star that carries him; its flat top at 0
    Shaper m;
    constexpr float kOut = 3.1f, kIn = 1.85f;
    const auto rim = [](int i, float k) { const float a = kPi / 2 + kPi * float(i % 10) / 5, r = (i % 2 ? kIn : kOut) * k; return V3{ r * std::cos(a), 0, r * std::sin(a) }; };
    const auto low = [](V3 p, float y) { p.y = y; return p; };
    for (int k = 0; k < 10; ++k) {
        const V3 a = rim(k, 1), b = rim(k + 1, 1), c = rim(k, 0.84f), d = rim(k + 1, 0.84f), out = Unit(Add(a, b));
        m.Flat(c, d, {}, {}, Part(At(kGold), 0, 1, 0.0f, 0.3f), { 0, 1, 0 });
        m.Flat(low(a, -0.05f), low(b, -0.05f), d, c, At(kCream), { 0, 1, 0 });
        m.Flat(low(a, -0.05f), low(b, -0.05f), low(b, -0.6f), low(a, -0.6f), Part(At(kGold), 0, 1, 0.2f, 0.9f), out);
        m.Flat(low(a, -0.6f), low(b, -0.6f), { 0, -1.1f, 0 }, { 0, -1.1f, 0 }, Part(At(kGold), 0, 1, 0.5f, 1), { out.x * 0.2f, -1, out.z * 0.2f });
        if (!(k & 1)) m.Globe(low(rim(k, 0.99f), -0.3f), 0.2f, 0.2f, 8, 6, At(kLit));
    }
    return m.File();
}
// ---- the train: it looks to +z; 0 = the roof of a wagon, the rails lie at -3.6 m
void Wheels(Shaper& m, float z, float r, int colour) {
    for (float s : { -1.f, 1.f }) {
        const uint32_t f = m.Size();
        m.Turn({ { r, 0.14f }, { r, -0.14f } }, {}, 16, At(kIron), 4);
        m.Turn({ { 0, 0.16f }, { r * 0.86f, 0.15f }, { r, 0.14f } }, {}, 16, At(colour), 1, 0, true);
        m.Turn({ { r, -0.14f }, { 0, -0.14f } }, {}, 16, At(kIron), 1, 0, true);
        for (uint32_t i = f; i < m.Size(); ++i) { auto& q = m.part.v[i]; q.p = { s * (1.12f + q.p.y), -3.6f + r + q.p.x, z + q.p.z }; q.n = { s * q.n.y, q.n.x, q.n.z }; }
        m.Globe({ s * 1.3f, -3.6f + r, z }, 0.1f, 0.1f, 6, 5, At(kGold));
    }
}
std::string Wagon(int colour) {   // 8.4 m long, 3 m wide
    Shaper m;
    m.Box({ -1.45f, -2.75f, -4.1f }, { 1.45f, -0.35f, 4.1f }, 0.05f, At(colour), At(colour), At(kIron));
    for (float s : { -1.f, 1.f }) {
        for (int i = 0; i < 5; ++i) {
            const float z = -3.2f + 1.6f * float(i);
            m.Flat({ s * 1.47f, -0.75f, z - 0.62f }, { s * 1.47f, -0.75f, z + 0.62f }, { s * 1.47f, -1.95f, z + 0.62f }, { s * 1.47f, -1.95f, z - 0.62f }, At(kPane), { s, 0, 0 });
        }
        m.Box({ s * 1.47f - 0.05f, -2.25f, -4.12f }, { s * 1.47f + 0.05f, -2.10f, 4.12f }, 0.01f, At(kGold), At(kGold), At(kGold));
        m.Box({ -0.6f, -2.7f, s * 4.12f - 0.04f }, { 0.6f, -0.6f, s * 4.12f + 0.04f }, 0.01f, At(kDoor), At(kDoor), At(kDoor));
        m.Tube({ { 0, -3.0f, s * 4.0f }, { 0, -3.0f, s * 4.7f } }, 0.12f, 6, At(kIron), 0.5f);
    }
    // a roof with a bow, thick with snow, flat on top
    m.Box({ -1.65f, -0.42f, -4.3f }, { 1.65f, -0.22f, 4.3f }, 0.05f, At(kGold), At(kGold), At(kGold));
    m.Box({ -1.6f, -0.24f, -4.25f }, { 1.6f, 0.f, 4.25f }, 0.11f, At(kSnow), At(kSnow), kNone);
    for (float s : { -1.f, 1.f }) for (int i = 0; i < 9; ++i) m.Globe({ s * 1.62f, -0.30f - 0.05f * float(i % 3), -3.9f + 0.97f * float(i) }, 0.16f, 0.13f + 0.09f * float(i * 7 % 4) / 3, 7, 5, At(kSnow));
    m.Box({ -1.2f, -3.15f, -3.9f }, { 1.2f, -2.72f, 3.9f }, 0.03f, At(kIron), At(kIron), At(kIron));
    for (float z : { -3.0f, -1.9f, 1.9f, 3.0f }) Wheels(m, z, 0.5f, kRed);
    return m.File();
}
std::string Engine() {   // 9.5 m long: a boiler with a tall chimney, a cab, a lamp and a wreath in front
    Shaper m;
    const auto lying = [&](const Rings& line, float y, int around, Cell c, int wraps) {   // a turned shape along z
        const uint32_t f = m.Size();
        m.Turn(line, {}, around, c, wraps, 0, false, {}, 0.6f);
        for (uint32_t i = f; i < m.Size(); ++i) { auto& q = m.part.v[i]; q.p = { q.p.x, y + q.p.z, q.p.y }; q.n = { q.n.x, q.n.z, q.n.y }; }
    };
    lying({ { 0, 4.75f }, { 0.5f, 4.7f }, { 0.9f, 4.55f }, { 1.12f, 4.4f }, { 1.18f, 4.3f } }, -1.75f, 20, At(kIron), 4);
    lying({ { 1.18f, 4.3f }, { 1.18f, 3.1f } }, -1.75f, 20, At(kBlack), 4);
    lying({ { 1.12f, 3.1f }, { 1.12f, -1.3f } }, -1.75f, 20, At(kGreen), 4);
    for (float z : { 3.1f, 1.6f, 0.1f }) lying({ { 1.17f, z + 0.08f }, { 1.17f, z - 0.08f } }, -1.75f, 20, At(kGold), 4);
    m.Turn({ { 0.62f, 1.5f }, { 0.68f, 1.35f }, { 0.42f, 0.6f }, { 0.34f, -0.2f }, { 0.5f, -0.75f } }, { 0, 0, 3.7f }, 14, At(kBlack), 2, 0, false, {}, 0.f);
    m.Turn({ { 0.66f, 1.4f }, { 0.70f, 1.25f } }, { 0, 0, 3.7f }, 14, At(kGold), 2);
    m.Turn({ { 0, 1.48f }, { 0.6f, 1.46f } }, { 0, 0, 3.7f }, 14, At(kSnow), 1, 0, true);
    m.Turn({ { 0, 0.05f }, { 0.3f, -0.02f }, { 0.44f, -0.3f }, { 0.44f, -0.8f } }, { 0, 0, 1.6f }, 12, At(kGold), 2, 0, false, {}, -1.f);
    m.Turn({ { 0.05f, 0.25f }, { 0.22f, 0.05f }, { 0.3f, -0.25f }, { 0.36f, -0.35f } }, { 0, 0, 0.1f }, 10, At(kGold), 2, 0, false, {}, 0.f);   // its bell
    // the cab
    m.Box({ -1.45f, -2.9f, -4.6f }, { 1.45f, -1.55f, -1.3f }, 0.05f, At(kRed), At(kRed), At(kIron));
    for (float s : { -1.f, 1.f }) for (float z : { -4.45f, -1.45f }) m.Box({ s * 1.35f - 0.1f, -1.6f, z - 0.1f }, { s * 1.35f + 0.1f, -0.3f, z + 0.1f }, 0.02f, At(kRed), At(kRed), At(kRed));
    m.Box({ -1.25f, -1.6f, -1.5f }, { 1.25f, -0.3f, -1.4f }, 0.01f, At(kLit), At(kLit), At(kLit));
    m.Box({ -1.65f, -0.42f, -4.8f }, { 1.65f, -0.22f, -1.0f }, 0.05f, At(kGold), At(kGold), At(kGold));
    m.Box({ -1.6f, -0.24f, -4.75f }, { 1.6f, 0.f, -1.05f }, 0.11f, At(kSnow), At(kSnow), kNone);
    m.Box({ -1.2f, -3.2f, -4.4f }, { 1.2f, -2.75f, 4.2f }, 0.03f, At(kIron), At(kIron), At(kIron));
    for (float z : { -3.4f, -1.7f, 0.0f }) Wheels(m, z, 0.85f, kRed);
    for (float z : { 1.8f, 3.0f }) Wheels(m, z, 0.5f, kRed);
    for (float s : { -1.f, 1.f }) m.Tube({ { s * 1.34f, -2.8f, -3.4f }, { s * 1.34f, -2.8f, 0.1f } }, 0.09f, 5, At(kSilver), 1.f);
    for (int i = 0; i < 7; ++i) m.Tube({ { -1.2f + 0.4f * float(i), -2.9f, 4.2f }, { (-1.2f + 0.4f * float(i)) * 0.35f, -3.5f, 5.4f - 0.18f * std::fabs(float(i) - 3) } }, 0.07f, 4, At(kRed), 0.7f);
    m.Box({ -1.3f, -3.0f, 4.05f }, { 1.3f, -2.7f, 4.35f }, 0.03f, At(kRed), At(kRed), At(kRed));
    { std::vector<V3> w; for (int i = 0; i <= 18; ++i) { const float a = 2 * kPi * float(i) / 18; w.push_back({ 0.72f * std::cos(a), -1.75f + 0.72f * std::sin(a), 4.72f }); } m.Tube(w, 0.15f, 7, At(kPine), 0.25f, 0.5f, true); }
    lying({ { 0, 5.02f }, { 0.3f, 5.0f }, { 0.34f, 4.7f } }, -0.55f, 12, At(kLit), 2);
    lying({ { 0.36f, 5.03f }, { 0.4f, 4.5f } }, -0.55f, 12, At(kGold), 2);
    m.Box({ -1.0f, -0.70f, -1.3f }, { 1.0f, -0.56f, 3.0f }, 0.06f, At(kSnow), At(kSnow), kNone);
    return m.File();
}
std::string Viaduct() {   // 9 m of a railway bridge along x, 4.2 m wide; 0 = its snow, two rails on it; one arch, 32 m of pillar at each end
    Shaper wall("wall_01"), m;
    constexpr float kHalf = 1.95f, kR = 3.f, kSpring = -4.6f;   // the arch springs from the pillars there
    const auto face = [&](float x0, float x1, float y0, float y1, float s) { wall.Flat({ x0, y1, s * kHalf }, { x1, y1, s * kHalf }, { x1, y0, s * kHalf }, { x0, y0, s * kHalf }, Part(kBrick, 0, std::min(1.f, (x1 - x0) / 3.f), 0, std::min(1.f, (y1 - y0) / 3.f)), { 0, 0, s }); };
    for (float s : { -1.f, 1.f }) {
        for (float e : { -1.f, 1.f }) for (float y = -0.4f; y > -32.f; y -= 3.f) face(e < 0 ? -4.5f : 3.f, e < 0 ? -3.f : 4.5f, std::max(-32.f, y - 3.f), y, s);
        for (int i = 0; i < 12; ++i) {   // the wall over the bow
            const float a0 = kPi * float(i) / 12, a1 = kPi * float(i + 1) / 12, x0 = -kR * std::cos(a0), x1 = -kR * std::cos(a1), y0 = kSpring + kR * std::sin(a0), y1 = kSpring + kR * std::sin(a1);
            wall.Flat({ x0, -0.4f, s * kHalf }, { x1, -0.4f, s * kHalf }, { x1, y1, s * kHalf }, { x0, y0, s * kHalf }, Part(kBrick, (x0 + 3.f) / 6.f, (x1 + 3.f) / 6.f, 0, 1.f), { 0, 0, s });
        }
        wall.Box({ -4.5f, -0.75f, s * 2.0f - 0.15f }, { 4.5f, 0.10f, s * 2.0f + 0.15f }, 0.f, Part(kBrick, 0, 1, 0, 0.28f), Part(kBrick, 0, 1, 0, 0.1f), Part(kBrick, 0, 1, 0, 0.1f));
        m.Box({ -4.5f, 0.06f, s * 2.0f - 0.2f }, { 4.5f, 0.2f, s * 2.0f + 0.2f }, 0.05f, At(kSnow), At(kSnow), At(kSnow));
        m.Tube({ { -4.5f, 0.07f, s * 0.95f }, { 4.5f, 0.07f, s * 0.95f } }, 0.07f, 4, At(kSilver), 1.5f);
    }
    for (int i = 0; i < 12; ++i) {
        const float a0 = kPi * float(i) / 12, a1 = kPi * float(i + 1) / 12, x0 = -kR * std::cos(a0), x1 = -kR * std::cos(a1), y0 = kSpring + kR * std::sin(a0), y1 = kSpring + kR * std::sin(a1);
        wall.Flat({ x0, y0, -kHalf }, { x1, y1, -kHalf }, { x1, y1, kHalf }, { x0, y0, kHalf }, Part(kBrick, 0, 0.3f), { std::cos(a0 / 2 + a1 / 2), -std::sin(a0 / 2 + a1 / 2), 0 });
    }
    for (float e : { -1.f, 1.f }) for (float y = kSpring; y > -32.f; y -= 3.f) wall.Flat({ e * kR, y, -kHalf }, { e * kR, y, kHalf }, { e * kR, std::max(-32.f, y - 3.f), kHalf }, { e * kR, std::max(-32.f, y - 3.f), -kHalf }, kBrick, { -e, 0, 0 });
    for (float e : { -1.f, 1.f }) for (float y = -0.4f; y > -32.f; y -= 3.f) wall.Flat({ e * 4.5f, y, -kHalf }, { e * 4.5f, y, kHalf }, { e * 4.5f, std::max(-32.f, y - 3.f), kHalf }, { e * 4.5f, std::max(-32.f, y - 3.f), -kHalf }, kBrick, { e, 0, 0 });
    for (int i = 0; i < 6; ++i) m.Box({ -4.2f + 1.5f * float(i), -0.02f, -1.35f }, { -3.75f + 1.5f * float(i), 0.03f, 1.35f }, 0.f, At(kBrown), At(kBrown), kNone);
    for (int i = 0; i < 3; ++i) m.Flat({ -4.5f + 3.f * float(i), 0, -1.85f }, { -1.5f + 3.f * float(i), 0, -1.85f }, { -1.5f + 3.f * float(i), 0, 1.85f }, { -4.5f + 3.f * float(i), 0, 1.85f }, At(kSnow), { 0, 1, 0 });
    return Save({ std::move(wall), std::move(m) });
}
std::string Belfry() {   // a gate of two pillars with a roof over it, 9 m wide inside; 0 = the way through it, the bell hangs from 7.6 m
    Shaper wall("wall_01"), roof("houses_01"), m;
    for (float s : { -1.f, 1.f }) {
        const uint32_t f = wall.Size();
        Shaft(wall, 0.85f, 8.f, -32.f);
        wall.Move(f, 0, { s * 5.4f, 0, 0 });
        m.Box({ s * 5.4f - 1.05f, 3.4f, -1.05f }, { s * 5.4f + 1.05f, 3.65f, 1.05f }, 0.05f, At(kPlaster), At(kSnow), At(kPlaster));
        m.Tube({ { s * 4.6f, 5.6f, 0 }, { s * 3.0f, 7.6f, 0 } }, 0.16f, 6, At(kBrown), 0.8f);
    }
    m.Box({ -6.6f, 7.4f, -0.3f }, { 6.6f, 7.9f, 0.3f }, 0.05f, At(kBrown), At(kBrown), At(kBrown));
    for (float s : { -1.f, 1.f }) {   // a saddle roof along x
        for (int i = 0; i < 4; ++i) {
            const float x0 = -7.f + 3.5f * float(i), x1 = x0 + 3.5f;
            roof.Flat({ x0, 10.7f, 0 }, { x1, 10.7f, 0 }, { x1, 7.9f, s * 2.0f }, { x0, 7.9f, s * 2.0f }, kSlates, { 0, 2.f, s * 2.8f });
            roof.Flat({ x0, 10.6f, 0 }, { x1, 10.6f, 0 }, { x1, 7.8f, s * 2.0f }, { x0, 7.8f, s * 2.0f }, kPlanksUp, { 0, -2.f, -s * 2.8f });
        }
        m.Box({ -7.05f, 7.76f, s * 1.95f - 0.14f }, { 7.05f, 8.02f, s * 1.95f + 0.14f }, 0.05f, At(kSnow), At(kSnow), At(kSnow));
        roof.Flat({ s * 6.7f, 10.5f, 0 }, { s * 6.7f, 10.5f, 0 }, { s * 6.7f, 7.9f, 1.8f }, { s * 6.7f, 7.9f, -1.8f }, kPlanksUp, { s, 0, 0 });
    }
    m.Box({ -7.1f, 10.5f, -0.3f }, { 7.1f, 10.84f, 0.3f }, 0.1f, At(kSnow), At(kSnow), At(kSnow));
    return Save({ std::move(wall), std::move(m), std::move(roof) });
}
std::string Bell() {   // it swings from 0 on a beam; its rim 6.6 m below, 2.9 m across
    Shaper m;
    constexpr float kY = -3.2f;
    m.Tube({ { 0, 0, -0.75f }, { 0, 0, 0.75f } }, 0.16f, 8, At(kIron), 0.5f);
    for (float z : { -0.22f, 0.22f }) m.Tube({ { 0, 0, z }, { 0, kY - 0.8f, z } }, 0.11f, 7, At(kBrown), 0.8f);
    m.Turn({ { 0.1f, kY - 0.75f }, { 0.55f, kY - 0.85f }, { 0.72f, kY - 1.2f }, { 0.80f, kY - 1.9f }, { 0.95f, kY - 2.6f }, { 1.25f, kY - 3.1f }, { 1.45f, kY - 3.4f }, { 1.36f, kY - 3.42f }, { 0.85f, kY - 2.7f }, { 0.68f, kY - 1.5f }, { 0, kY - 1.1f } }, {}, 24, At(kGold), 3, 0, false, {}, 0.3f);
    for (float y : { -1.75f, -3.0f }) m.Turn({ { y < -2 ? 1.27f : 0.84f, kY + y + 0.09f }, { y < -2 ? 1.31f : 0.86f, kY + y - 0.09f } }, {}, 24, At(kBand), 6);
    m.Tube({ { 0, kY - 1.2f, 0 }, { 0, kY - 3.3f, 0 } }, 0.07f, 6, At(kIron), 0.8f);
    m.Globe({ 0, kY - 3.45f, 0 }, 0.28f, 0.28f, 9, 7, At(kIron));
    m.Bow({ 0, kY - 0.85f, 0.35f }, 0.9f, At(kRed));
    return m.File();
}
std::string FerrisWheel() {   // turns about z; 30 m across, twelve round cabins on its rim
    Shaper m;
    constexpr float kR = 13.f;
    static constexpr int col[4] = { kRed, kGold, kBlue, kGreen };
    for (float z : { -1.2f, 1.2f }) {
        for (float r : { kR, kR - 1.7f }) { std::vector<V3> h; for (int i = 0; i <= 48; ++i) { const float a = 2 * kPi * float(i) / 48; h.push_back({ r * std::cos(a), r * std::sin(a), z }); } m.Tube(h, r > 12 ? 0.17f : 0.10f, 6, At(r > 12 ? kRed : kCream), 1.7f, 0, true); }
        for (int k = 0; k < 12; ++k) {
            const float a = 2 * kPi * float(k) / 12, b = 2 * kPi * (float(k) + 0.5f) / 12, c = 2 * kPi * (float(k) + 1.f) / 12;
            m.Tube({ { 0.9f * std::cos(a), 0.9f * std::sin(a), z * 1.1f }, { kR * std::cos(a), kR * std::sin(a), z } }, 0.10f, 5, At(kCream), 3.f);
            m.Tube({ { (kR - 1.7f) * std::cos(a), (kR - 1.7f) * std::sin(a), z }, { kR * std::cos(b), kR * std::sin(b), z }, { (kR - 1.7f) * std::cos(c), (kR - 1.7f) * std::sin(c), z } }, 0.06f, 4, At(kCream), 1.7f);
        }
        for (int k = 0; k < 48; ++k) { const float a = 2 * kPi * float(k) / 48; m.Globe({ kR * std::cos(a), kR * std::sin(a), z * 1.2f }, 0.17f, 0.17f, 6, 4, At(kLit)); }
    }
    for (int k = 0; k < 12; ++k) {
        const float a = 2 * kPi * float(k) / 12;
        const V3 c{ (kR + 0.1f) * std::cos(a), (kR + 0.1f) * std::sin(a), 0 };
        m.Tube({ { c.x, c.y, -1.2f }, { c.x, c.y, 1.2f } }, 0.10f, 5, At(kIron), 1.f);
        m.Globe(c, 1.35f, 1.35f, 14, 10, At(col[k % 4]), 2);
        for (uint32_t i = 0; i < 1; ++i) { std::vector<V3> h; for (int j = 0; j <= 20; ++j) { const float t = 2 * kPi * float(j) / 20; h.push_back({ c.x + 1.37f * std::cos(t), c.y + 1.37f * std::sin(t), 0 }); } m.Tube(h, 0.1f, 5, At(kCream), 0.5f, 0, true); }
        for (float s : { -1.f, 1.f }) for (int j = 0; j < 5; ++j) { const float t = 2 * kPi * float(j) / 5; m.Globe({ c.x + 0.72f * std::cos(t), c.y + 0.72f * std::sin(t), s * 1.1f }, 0.24f, 0.24f, 7, 5, At(kLit)); }
    }
    m.Tube({ { 0, 0, -2.4f }, { 0, 0, 2.4f } }, 0.75f, 12, At(kGold), 1.2f);
    for (float s : { -1.f, 1.f }) {
        const uint32_t f = m.Size();
        m.Star(2.4f, 1.0f, 0.4f);
        for (uint32_t i = f; i < m.Size(); ++i) { m.part.v[i].u = At(kGold).u0 + 0.05f; m.part.v[i].v = At(kGold).v0 + 0.04f; }
        m.Move(f, 0, { 0, 0, s * 1.75f });
    }
    return m.File();
}
std::string FerrisFrame() {   // the legs that hold it; the middle of the wheel at 0, their feet 16 m down on blocks of stone
    Shaper m, wall("wall_01");
    for (float z : { -2.7f, 2.7f }) {
        for (float s : { -1.f, 1.f }) {
            m.Tube({ { s * 0.4f, 0.3f, z }, { s * 6.6f, -16.f, z * 1.3f } }, 0.42f, 8, At(kGreen), 2.f);
            const uint32_t f = wall.Size();
            Shaft(wall, 1.5f, -15.6f, -45.f);
            wall.Move(f, 0, { s * 6.6f, 0, z * 1.3f });
            m.Box({ s * 6.6f - 1.6f, -15.7f, z * 1.3f - 1.6f }, { s * 6.6f + 1.6f, -15.4f, z * 1.3f + 1.6f }, 0.1f, At(kSnow), At(kSnow), At(kSnow));
        }
        m.Tube({ { -4.f, -9.2f, z * 1.17f }, { 4.f, -9.2f, z * 1.17f } }, 0.22f, 7, At(kGreen), 2.f);
        for (int k = 0; k < 9; ++k) for (float s : { -1.f, 1.f }) { const float t = 0.1f + 0.1f * float(k); m.Globe({ s * (0.4f + 6.2f * t), 0.3f - 16.3f * t, z * (1 + 0.3f * t) + (z > 0 ? 0.45f : -0.45f) }, 0.16f, 0.16f, 6, 4, At(kLit)); }
        m.Globe({ 0, 0, z }, 0.95f, 0.95f, 12, 8, At(kGold));
    }
    return Save({ std::move(m), std::move(wall) });
}
std::string Factory() {   // the toy works: 18 x 11 m, 0 = the yard; a saw-tooth roof with lit glass, two striped chimneys; 30 m of wall below
    Shaper wall("wall_01"), roof("houses_01"), m;
    constexpr float kX = 9.f, kZ = 5.5f, kTop = 7.f;
    for (float y = kTop; y > -30.f; y -= 3.f) {
        const float low = std::max(-30.f, y - 3.f);
        for (float s : { -1.f, 1.f }) {
            for (int i = 0; i < 6; ++i) wall.Flat({ -kX + 3.f * float(i), y, s * kZ }, { -kX + 3.f * float(i + 1), y, s * kZ }, { -kX + 3.f * float(i + 1), low, s * kZ }, { -kX + 3.f * float(i), low, s * kZ }, kBrick, { 0, 0, s });
            for (int i = 0; i < 4; ++i) { const float z = -kZ + 2.75f * float(i); wall.Flat({ s * kX, y, z }, { s * kX, y, z + 2.75f }, { s * kX, low, z + 2.75f }, { s * kX, low, z }, kBrick, { s, 0, 0 }); }
        }
    }
    for (int k = 0; k < 3; ++k) {   // the teeth of the roof
        const float x0 = -kX + 6.f * float(k), x1 = x0 + 6.f;
        for (int i = 0; i < 4; ++i) {
            const float z = -kZ + 2.75f * float(i);
            roof.Flat({ x0, kTop + 3.2f, z }, { x0, kTop + 3.2f, z + 2.75f }, { x1, kTop, z + 2.75f }, { x1, kTop, z }, kSlates, { 0.5f, 1, 0 });
            m.Flat({ x0 - 0.02f, kTop + 3.0f, z + 0.15f }, { x0 - 0.02f, kTop + 3.0f, z + 2.6f }, { x0 - 0.02f, kTop + 0.3f, z + 2.6f }, { x0 - 0.02f, kTop + 0.3f, z + 0.15f }, At(kPane), { -1, 0, 0 });
        }
        for (float s : { -1.f, 1.f }) wall.Flat({ x0, kTop + 3.2f, s * kZ }, { x0 + 0.01f, kTop + 3.2f, s * kZ }, { x1, kTop, s * kZ }, { x0, kTop, s * kZ }, kBrick, { 0, 0, s });
        m.Box({ x0 - 0.25f, kTop + 3.05f, -kZ - 0.25f }, { x0 + 0.65f, kTop + 3.35f, kZ + 0.25f }, 0.1f, At(kSnow), At(kSnow), At(kSnow));
        m.Box({ x1 - 0.7f, kTop - 0.05f, -kZ - 0.2f }, { x1 + 0.1f, kTop + 0.35f, kZ + 0.2f }, 0.1f, At(kSnow), At(kSnow), At(kSnow));
    }
    for (float s : { -1.f, 1.f }) for (int i = 0; i < 5; ++i) { const float x = -7.2f + 3.6f * float(i); for (float y : { 1.4f, -4.2f }) {
        m.Flat({ x - s * 1.05f, y + 3.4f, s * (kZ + 0.04f) }, { x + s * 1.05f, y + 3.4f, s * (kZ + 0.04f) }, { x + s * 1.05f, y, s * (kZ + 0.04f) }, { x - s * 1.05f, y, s * (kZ + 0.04f) }, At(kWindow), { 0, 0, s });
        m.Box({ x - 1.2f, y - 0.2f, s * (kZ + 0.12f) - 0.2f }, { x + 1.2f, y, s * (kZ + 0.12f) + 0.2f }, 0.04f, At(kSnow), At(kSnow), At(kSnow)); } }
    for (float z : { -2.4f, 2.4f }) {   // the chimneys
        const float r = 1.15f;
        for (int k = 0; k < 6; ++k) m.Turn({ { r - 0.05f * float(k + 1), 9.f + 2.f * float(k) }, { r - 0.05f * float(k), 7.f + 2.f * float(k) } }, { 5.8f, 0, z }, 16, At(k & 1 ? kCream : kRed), 4, 1, false, {}, -1.f);
        m.Turn({ { 0.7f, 19.3f }, { 1.05f, 19.25f }, { 1.1f, 18.9f }, { 0.85f, 18.8f } }, { 5.8f, 0, z }, 16, At(kSnow), 4);
        m.Turn({ { 0, 19.0f }, { 0.7f, 19.1f } }, { 5.8f, 0, z }, 12, At(kBlack), 1, 0, true);
    }
    return Save({ std::move(wall), std::move(m), std::move(roof) });
}
std::string Frame() {   // a gold picture frame over the way, seen from both sides; inside 6.6 m wide and 6 m high, its lower bar in the floor
    Shaper m;
    const auto bar = [&](V3 a, V3 b) { m.Box(a, b, 0.14f, At(kGold), At(kGold), At(kGold)); };
    bar({ -4.3f, -0.9f, -0.38f }, { -3.3f, 7.0f, 0.38f });
    bar({ 3.3f, -0.9f, -0.38f }, { 4.3f, 7.0f, 0.38f });
    bar({ -4.3f, 6.0f, -0.38f }, { 4.3f, 7.0f, 0.38f });
    for (float s : { -1.f, 1.f }) {
        for (float x : { -1.f, 1.f }) {
            m.Box({ x * 3.42f - 0.12f, 0.f, s * 0.36f - 0.12f }, { x * 3.42f + 0.12f, 6.1f, s * 0.36f + 0.12f }, 0.05f, At(kRed), At(kRed), At(kRed));
            for (float y : { 0.7f, 2.4f, 4.1f }) m.Globe({ x * 3.85f, y, s * 0.36f }, 0.22f, 0.32f, 9, 6, At(kCream));
            for (float y : { 6.5f }) { m.Globe({ x * 3.8f, y, s * 0.3f }, 0.62f, 0.62f, 12, 8, At(kGold)); m.Globe({ x * 3.8f, y, s * 0.78f }, 0.26f, 0.26f, 9, 6, At(kRed)); }
        }
        m.Box({ -3.4f, 6.08f, s * 0.36f - 0.12f }, { 3.4f, 6.3f, s * 0.36f + 0.12f }, 0.05f, At(kRed), At(kRed), At(kRed));
        for (float x : { -2.2f, 2.2f }) m.Globe({ x, 6.55f, s * 0.36f }, 0.32f, 0.22f, 9, 6, At(kCream));
        const uint32_t f = m.Size();
        m.Flat({ -0.8f, 0.8f, 0 }, { 0.8f, 0.8f, 0 }, { 0.8f, -0.8f, 0 }, { -0.8f, -0.8f, 0 }, At(kStarFace), { 0, 0, 1 });
        m.Move(f, s > 0 ? 0.f : 180.f, { 0, 7.1f, s * 0.42f });
    }
    m.Box({ -0.9f, 6.2f, -0.4f }, { 0.9f, 8.0f, 0.4f }, 0.08f, At(kGold), At(kGold), At(kGold));
    m.Box({ -4.35f, 6.95f, -0.42f }, { -0.85f, 7.15f, 0.42f }, 0.08f, At(kSnow), At(kSnow), At(kSnow));
    m.Box({ 0.85f, 6.95f, -0.42f }, { 4.35f, 7.15f, 0.42f }, 0.08f, At(kSnow), At(kSnow), At(kSnow));
    return m.File();
}
std::string SkyLantern() {   // a paper lantern that carries him: 4.4 m across, its lid at 0
    Shaper m;
    m.Turn({ { 0, 0.f }, { 1.7f, 0.f }, { 2.05f, -0.03f } }, {}, 24, At(kWreathSnow), 1, 0, true);
    m.Turn({ { 2.05f, -0.03f }, { 2.12f, -0.12f }, { 2.08f, -0.34f }, { 1.9f, -0.38f } }, {}, 24, At(kRed), 6, 0, false, {}, 0.5f);
    m.Turn({ { 1.9f, -0.38f }, { 2.2f, -1.0f }, { 2.3f, -1.8f }, { 2.15f, -2.6f }, { 1.75f, -3.2f } }, {}, 24, At(kPaper), 6, 0, false, {}, -1.f);
    for (int k = 0; k < 6; ++k) { const float a = 2 * kPi * float(k) / 6; std::vector<V3> w; for (auto q : { Shaper::Ring{ 1.95f, -0.36f }, { 2.24f, -1.0f }, { 2.34f, -1.8f }, { 2.19f, -2.6f }, { 1.78f, -3.2f } }) w.push_back({ q.r * std::cos(a), q.y, q.r * std::sin(a) }); m.Tube(w, 0.06f, 5, At(kRed), 0.8f); }
    m.Turn({ { 1.78f, -3.15f }, { 1.85f, -3.3f }, { 1.6f, -3.5f }, { 0.f, -3.55f } }, {}, 24, At(kRed), 6, 0, false, {}, 0.4f);
    m.Tube({ { 0, -3.5f, 0 }, { 0, -4.3f, 0 } }, 0.05f, 5, At(kGold), 0.5f);
    m.Turn({ { 0.1f, -4.25f }, { 0.22f, -4.4f }, { 0.16f, -5.4f }, { 0, -5.4f } }, {}, 8, At(kGold), 2, 0, false, {}, 0.f);
    return m.File();
}
std::string VaneTop() {   // the arrow and the reindeer that turn in the wind; 0 = the top of its pole
    Shaper m;
    m.Globe({ 0, 0.3f, 0 }, 0.42f, 0.42f, 12, 8, At(kGold));
    m.Tube({ { -4.2f, 1.1f, 0 }, { 4.f, 1.1f, 0 } }, 0.12f, 6, At(kIron), 1.6f);
    m.Tube({ { 0, 0.3f, 0 }, { 0, 2.0f, 0 } }, 0.10f, 6, At(kIron), 0.8f);
    for (float s : { -1.f, 1.f }) {
        m.Flat({ 5.6f, 1.1f, s * 0.05f }, { 5.6f, 1.1f, s * 0.05f }, { 3.7f, 0.3f, s * 0.05f }, { 3.7f, 1.9f, s * 0.05f }, At(kRed), { 0, 0, s });
        m.Flat({ -5.0f, 2.1f, s * 0.05f }, { -3.4f, 1.6f, s * 0.05f }, { -3.4f, 0.6f, s * 0.05f }, { -5.0f, 0.1f, s * 0.05f }, At(kRed), { 0, 0, s });
    }
    const uint32_t f = m.Size();
    Deer(m, {}, 0.f, true);
    m.Move(f, 90.f, { 0.f, 1.0f, 0 }, 1.15f);
    return m.File();
}
std::string VanePole() {   // 0 = its foot, the arrow turns at 9 m; the four winds below it
    Shaper m;
    m.Turn({ { 0.22f, 9.f }, { 0.36f, 0.6f }, { 0.8f, 0.3f }, { 0.85f, -0.3f } }, {}, 10, At(kIron), 3, 0, false, {}, 0.3f);
    for (float y : { 2.6f, 5.2f, 7.8f }) m.Globe({ 0, y, 0 }, 0.45f, 0.3f, 10, 7, At(kGold));
    for (int k = 0; k < 4; ++k) {
        const uint32_t f = m.Size();
        m.Tube({ { 0, 7.0f, 0 }, { 1.9f, 7.0f, 0 } }, 0.07f, 5, At(kIron), 0.8f);
        m.Globe({ 2.05f, 7.0f, 0 }, 0.26f, 0.26f, 8, 6, At(k == 1 ? kRed : kCream));
        m.Move(f, 90.f * float(k), {});
    }
    return m.File();
}
std::string Crystals() {   // a group of six-sided crystals, the tallest 11 m; their feet 14 m down
    Shaper m;
    const auto one = [&](float x, float z, float lean, float dir, float high, float r, float low) {
        const uint32_t f = m.Size();
        const int n = 4;
        for (int k = 0; k < 6; ++k) {
            const float a = kPi / 3 * float(k), b = kPi / 3 * float(k + 1), mid = (a + b) / 2;
            const V3 out{ std::cos(mid), 0, std::sin(mid) };
            const auto p = [&](float t, float q, float y) { return V3{ q * std::cos(t), y, q * std::sin(t) }; };
            for (int j = 0; j < n; ++j) { const float y1 = high - 1.9f * r - (high - 1.9f * r + low) * float(j) / float(n), y0 = high - 1.9f * r - (high - 1.9f * r + low) * float(j + 1) / float(n); m.Flat(p(a, r, y1), p(b, r, y1), p(b, r, y0), p(a, r, y0), Part(At(kCrystal), 0.5f * float(k & 1), 0.5f + 0.5f * float(k & 1), 0.25f + 0.18f * float(j), 0.43f + 0.18f * float(j)), out); }
            m.Flat({ 0, high, 0 }, { 0, high, 0 }, p(b, r, high - 1.9f * r), p(a, r, high - 1.9f * r), Part(At(kCrystal), 0.5f * float(k & 1), 0.5f + 0.5f * float(k & 1), 0, 0.25f), Unit({ out.x, 0.5f, out.z }));
        }
        const float c = std::cos(lean * kPi / 180), s = std::sin(lean * kPi / 180);
        for (uint32_t i = f; i < m.Size(); ++i) { auto& q = m.part.v[i]; q.p = { q.p.x * c + q.p.y * s, q.p.y * c - q.p.x * s, q.p.z }; q.n = { q.n.x * c + q.n.y * s, q.n.y * c - q.n.x * s, q.n.z }; }
        m.Move(f, dir, { x, 0, z });
    };
    one(0, 0, 3.f, 20.f, 11.f, 1.35f, 14.f);
    one(1.5f, 0.6f, 14.f, 15.f, 7.6f, 0.95f, 12.f);
    one(-1.3f, 0.9f, 17.f, 150.f, 6.6f, 0.85f, 12.f);
    one(-0.6f, -1.5f, 13.f, 250.f, 8.6f, 0.9f, 12.f);
    one(1.2f, -1.2f, 24.f, 315.f, 4.8f, 0.65f, 11.f);
    return m.File();
}
void LandmarkFiles(std::map<std::string, std::string>& out) {
    out["assets/sc_clock_tower.crf"] = ClockTower();
    out["assets/sc_windmill.crf"] = Windmill();
    out["assets/sc_sails.crf"] = Sails();
    out["assets/sc_carousel.crf"] = Carousel();
    out["assets/sc_carousel_pole.crf"] = CarouselPole();
    out["assets/sc_lighthouse.crf"] = Lighthouse();
    out["assets/sc_beacon.crf"] = Beacon();
    out["assets/sc_star_float.crf"] = StarFloat();
    out["assets/sc_wagon_a.crf"] = Wagon(kRed);
    out["assets/sc_wagon_b.crf"] = Wagon(kGreen);
    out["assets/sc_engine.crf"] = Engine();
    out["assets/sc_viaduct.crf"] = Viaduct();
    out["assets/sc_belfry.crf"] = Belfry();
    out["assets/sc_bell.crf"] = Bell();
    out["assets/sc_ferris.crf"] = FerrisWheel();
    out["assets/sc_ferris_frame.crf"] = FerrisFrame();
    out["assets/sc_factory.crf"] = Factory();
    out["assets/sc_frame.crf"] = Frame();
    out["assets/sc_lantern.crf"] = SkyLantern();
    out["assets/sc_vane.crf"] = VaneTop();
    out["assets/sc_vane_pole.crf"] = VanePole();
    out["assets/sc_crystals.crf"] = Crystals();
}
