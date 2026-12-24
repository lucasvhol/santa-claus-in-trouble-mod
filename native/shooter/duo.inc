// v125: Blizzard for two (duo_math.hpp has the numbers and the messages, docs/COOP.md "Blizzard" the whole). Included by shooter.cpp.
// Each game plays its own player: what he shoots, what hits him, his weapons and his health. What the other one has to know is told:
// what a creature lost, that it is down, what flies and lies about, and how he is. The creatures themselves go through gameplay/herd.*.
void GoDown(const Target& t, V3 at, float dist, bool head, const enemy::HitBy& by, const guard::Edge* edge);
void Burst(V3 at, int n, enemy::Role role, bool special, bool shotImpact);
void AddSplat(V3 at, V3 off, float size, bool minor);
void AddBits(const Target& t, V3 at, bool head, bool minor);
void Winds(uint8_t* elem, pose::Heave what, float in, bool told);
int FullHealth(uint8_t* elem, enemy::Role role);
namespace co = gameplay::coop;
namespace herd = gameplay::herd;

struct Mate {
    bool here = false, frozen = false;             // in this level with him; frozen in ice
    V3 at{};                                       // their feet
    float yaw = 0.f, dist = 0.f;
    bool holds = false;                            // both hands on their weapon, and where
    V3 grip{};
    int health = math::kHealth, armour = 0, kills = 0, accuracy = 0;
    math::Gun gun = math::Gun::Pistol;
    std::string name;
} g_mate;
duo::Rules g_rules2;
bool g_frozen = false;
double g_mateFrozenAt = -10.0, g_frozenAt = -10.0, g_saidAt = -10.0, g_stepAt = -10.0;
int g_saidWhat[5] = { -1, -1, -1, -1, -1 };
uint32_t g_throwId = 0;
unsigned g_duoLogs = 0;
struct Wound { uint8_t* elem; int damage; bool head; V3 at; };
std::vector<Wound> g_wounds;                       // of this step, to be told
std::unordered_map<uint8_t*, double> g_hurtByMe;   // when he last hit it
struct HeardDown { V2 dir; float back = 0.f; bool over = false; guard::Edge edge{}; };
const HeardDown* g_heard = nullptr;                // GoDown: the partner did it
struct Heard { ScTell t; uint8_t* elem; };
std::vector<Heard> g_told;
struct ToldAct { uint8_t* elem; pose::Act act; float t, len; };
std::vector<ToldAct> g_toldActs;                   // what a creature that is after the partner does where it stands
struct Doing2 { const uint8_t* elem; int act; double since; };
std::vector<Doing2> g_puppetActs;
struct TheirBird { uint8_t* elem; bool dives; double since; V3 last; float climb = 0.f; bool here = true; };
std::vector<TheirBird> g_theirBirds;

void DuoReset() {
    g_wounds.clear(); g_hurtByMe.clear(); g_told.clear(); g_toldActs.clear(); g_puppetActs.clear(); g_theirBirds.clear();
    g_mate.kills = g_mate.accuracy = 0;
    g_saidAt = -10.0;
    g_duoLogs = 0;
}
void Say(duo::Told kind, const uint8_t* elem, V3 at, float a = 0.f, float b = 0.f, float c = 0.f, float d = 0.f, float e = 0.f, float f = 0.f) {
    if (g_mate.here) co::TellPartner({ uint32_t(kind), elem ? herd::IndexOf(elem) : kScNone, { at.x, at.y, at.z }, { a, b, c, d, e, f } });
}
V3 MyFeet() { game::Vec3 f{}; game::GetPos(f); return { f.x, f.y, f.z }; }
float LoudAt(V3 at, float far_ = 40.f) { return std::clamp(1.15f - math::Len(math::Sub(at, MyFeet())) / far_, 0.12f, 1.f); }

// Is this one the partner's to deal with? Then nothing of it is begun here.
bool TheirsAt(const uint8_t* elem, V3 at) {
    if (!g_mate.here) return false;
    if (herd::Puppet(elem)) return true;
    if (g_frozen != g_mate.frozen) return g_frozen;     // nobody attacks one who is in ice
    return duo::Theirs(duo::Far(at, MyFeet()), duo::Far(at, g_mate.at), herd::IndexOf(elem), co::Leading());
}

// ---- told ----
void Wounded(uint8_t* elem, int damage, bool head, V3 at) {
    if (!g_mate.here) return;
    g_hurtByMe[elem] = Now();
    for (Wound& w : g_wounds) if (w.elem == elem) { w.damage += damage; w.head = w.head || head; return; }
    g_wounds.push_back({ elem, damage, head, at });
}
void TellWounds() {                                // once a step: all pellets of a shot together
    for (const Wound& w : g_wounds)
        if (const auto hp = g_hp.find(w.elem); hp != g_hp.end()) Say(duo::kWound, w.elem, w.at, float(w.damage), float(hp->second), w.head ? 1.f : 0.f);
    g_wounds.clear();
}
void TellDown(const Falling& f, bool head) {
    std::erase_if(g_wounds, [&](const Wound& w) { return w.elem == f.elem; });
    Say(duo::kDown, f.elem, f.from, f.dir.x, f.dir.z, f.back, float((head ? 1 : 0) | (f.over ? 2 : 0)), f.edge.at, f.edge.drop);
}
void SayThrown(Thrown& p) {
    if (!g_mate.here || p.theirs) return;
    p.id = ++g_throwId & 0xFFFFu;
    const duo::Throw t{ p.kind, p.damage, p.roll, p.quill, p.back, p.grav, p.radius, p.burst, p.id };
    Say(duo::kThrown, p.from, p.pos, p.vel.x, p.vel.y, p.vel.z, duo::Pack0(t), duo::Pack1(t), duo::Pack2(t));
}
void SayGone(const Thrown& p) { if (p.id) Say(duo::kGone, nullptr, p.pos, float(p.id), p.theirs ? 0.f : 1.f); }
void Fling(Thrown p, size_t most = 24) {           // into the air, in both games
    if (g_thrown.size() >= most) return;
    SayThrown(p);
    g_thrown.push_back(p);
}
void Ground(V3 at, float radius, float warn, float life, int kind, int damage, float grow = 0.f) {   // on the ground, in both games
    AddZone(at, radius, warn, life, kind, damage, grow);
    Say(duo::kGround, nullptr, at, radius, warn, life, float(kind + 10 * damage), grow);
}
void SayActs(uint8_t* elem, pose::Act act, float seconds) {
    if (!herd::Puppet(elem)) Say(duo::kWinds, elem, {}, float(act), 0.f, seconds);
}
bool MateMeets(V3 pos, V3 dir, float len, float radius) {
    if (!g_mate.here || g_mate.frozen) return false;
    for (const float h : { 0.45f, 1.2f }) if (const float d = math::HitBall(pos, dir, V3{ g_mate.at.x, g_mate.at.y + h, g_mate.at.z }, 0.42f + radius); d >= 0.f && d <= len + 0.05f) return true;
    return false;
}

// ---- out of health: frozen until the friend comes ----
bool Freeze(const char* what) {
    if (!g_mate.here || !gameplay::team::BubbleAllowed()) return false;
    game::Vec3 at{}, safe{};
    float yaw = 0.f;
    if (!game::GetPos(at)) return false;
    const bool there = g_grounded && !g_onBoard;   // in the air or on something that moves: on the last ground that holds still
    if (there || !gameplay::pit::LastSafe(safe, yaw)) safe = at;
    if (!gameplay::team::Fell(safe, !there, what)) return false;
    g_health = 0;
    return true;
}

// ---- heard ----
void HearOne(const ScTell& t, uint8_t* elem, bool step) {
    const V3 at{ t.pos.x, t.pos.y, t.pos.z };
    const auto flag = [&](int i) { return t.a[i] != 0.f; };
    const auto target = [&](Target& out) {
        std::vector<Target> all;
        Targets(all);
        for (const Target& q : all) if (q.elem == elem) { out = q; return true; }
        return false;
    };
    const auto gunOf = [](float x) { return math::Gun(std::clamp(int(x), 0, int(math::Gun::Count) - 1)); };
    Target q{};
    switch (t.kind) {
    case duo::kWound: {
        if (!elem || IsFalling(elem) || !target(q)) return;
        auto hp = g_hp.find(elem);
        if (hp == g_hp.end()) hp = g_hp.emplace(elem, FullHealth(elem, q.role)).first;
        const auto mine = g_hurtByMe.find(elem);
        hp->second = duo::Left(hp->second - std::clamp(int(t.a[0]), 0, 2000), std::max(1, int(t.a[1])), mine == g_hurtByMe.end() ? 1e9 : Now() - mine->second);
        if (hp->second > 0) {
            if (afx::Ready()) AddBits(q, at, flag(2), true); else Burst(at, 1, q.role, flag(2), true);
            return;
        }
        const V2 away{ q.ball[0].x - g_mate.at.x, q.ball[0].z - g_mate.at.z };   // both hit it at once, and together it was enough
        const float l = std::max(0.01f, math::Len(away));
        const HeardDown how{ { away.x / l, away.z / l }, 0.7f };
        g_heard = &how;
        GoDown(q, at, 99.f, flag(2), {}, nullptr);
        g_heard = nullptr;
        ++g_kills;
        if (!g_fall.empty()) TellDown(g_fall.back(), flag(2));
        return;
    }
    case duo::kDown: {
        if (!elem || IsFalling(elem) || !target(q)) return;
        const int bits = int(t.a[3]);
        const float l = std::hypot(t.a[0], t.a[1]);
        HeardDown how{ l > 0.1f ? V2{ t.a[0] / l, t.a[1] / l } : V2{ 0.f, 1.f }, std::clamp(t.a[2], 0.f, 6.f), (bits & 2) != 0 };
        how.edge = { how.dir, std::clamp(t.a[4], 0.f, 8.f), std::clamp(t.a[5], 0.f, 200.f) };
        g_heard = &how;
        GoDown(q, q.ball[0], 99.f, (bits & 1) != 0, {}, nullptr);
        g_heard = nullptr;
        return;
    }
    case duo::kPushed: {
        const float from[3]{ at.x, at.y, at.z };
        if (!elem || IsFalling(elem) || herd::Puppet(elem)) return;
        if (t.a[0] > 0.f) {
            gameplay::creature_ai::Shove(elem, std::min(t.a[0], 5.f), std::clamp(t.a[1], 0.f, 6.f), from);
            for (Act& a : g_acts) if (a.elem == elem && a.tell > 0.f) { a.tell = 0.f; a.wait = 6.f; }   // (parried: its slam does not come)
        } else gameplay::creature_ai::Hit(elem, from);
        return;
    }
    case duo::kThrown: {
        const duo::Throw w = duo::Unthrow(&t.a[3]);
        if (!step || g_thrown.size() >= 40) return;
        Thrown p{ at, { t.a[0], t.a[1], t.a[2] }, 0.f, w.roll ? 6.f : w.back ? 2.5f : 5.f, w.grav, w.radius, w.kind, w.damage, elem, w.back, true, w.burst };
        if (math::Len(p.vel) > 60.f) return;
        p.roll = w.roll;
        p.hp = w.roll ? 60 : 0;
        p.quill = w.quill;
        p.id = w.id;
        p.theirs = true;
        g_thrown.push_back(p);
        sfx::Play(sfx::Id::Spine, 0.8f * LoudAt(at), w.roll ? 0.5f : w.kind == 0 ? 0.72f : w.kind == 2 ? 0.55f : 1.f);
        return;
    }
    case duo::kGone:
        for (size_t i = 0; i < g_thrown.size(); ++i) {
            const Thrown& p = g_thrown[i];
            if (p.id != uint32_t(t.a[0]) || p.theirs != flag(1)) continue;
            AddSplat(p.pos, math::Mul(math::Unit(p.vel), -1.f), p.roll ? p.radius : p.radius * 1.7f, p.quill);
            g_thrown.erase(g_thrown.begin() + i);
            return;
        }
        return;
    case duo::kGround: {
        const int code = std::clamp(int(t.a[3]), 0, 9999), kind = code % 10;
        if (!step || kind > 4) return;
        AddZone(at, std::clamp(t.a[0], 0.1f, 40.f), std::clamp(t.a[1], 0.f, 6.f), std::clamp(t.a[2], 0.f, 12.f), kind, code / 10, std::clamp(t.a[4], 0.f, 20.f));
        if (kind == 2) { Burst(at, 4, enemy::Role::Count, false, false); sfx::Play(sfx::Id::Blast, 0.9f * LoudAt(at, 24.f), 0.7f); }
        else if (kind == 0 || kind == 4) sfx::Play(sfx::Id::WarpOut, 0.6f * LoudAt(at), 1.4f);
        return;
    }
    case duo::kFired: {
        const math::Gun gun = gunOf(t.a[3]);
        const V3 along{ t.a[0], t.a[1], t.a[2] };
        const math::GunDef& def = math::Def(gun);
        sfx::Voice(int(gun), voice::Shot0, 0.75f * LoudAt(at, 55.f), 1.f);
        if (gun == math::Gun::Sack || math::Len(along) < 0.05f) return;
        g_fired[g_nextFired % 6] = { at, math::Unit(along), {}, g_time, gun, int(g_nextFired) };
        ++g_nextFired;
        if (flag(4)) {
            if (g_flying.size() >= 12 || math::Len(along) > 90.f) return;
            Shot s{ at, along, gun, 0.f, {} };
            s.theirs = true;
            g_flying.push_back(s);
            return;
        }
        for (int i = 0, n = def.pellets > 1 ? 5 : 1; i < n; ++i) {
            const auto off = [&] { return n > 1 ? (float(g_rng.Next()) - 0.5f) * 0.12f * math::Len(along) : 0.f; };
            AddTracer(at, math::Add(at, math::Add(along, V3{ off(), off(), off() })));
            g_tracers[(g_tracerAt + 23) % 24].gun = gun;
        }
        return;
    }
    case duo::kWinds:
        if (!elem || IsFalling(elem)) return;
        if (!flag(0)) { Winds(elem, pose::Heave(std::clamp(int(t.a[1]), 0, 2)), std::clamp(t.a[2], 0.05f, 4.f), true); return; }
        std::erase_if(g_toldActs, [&](const ToldAct& a) { return a.elem == elem; });
        if (g_toldActs.size() < 32) g_toldActs.push_back({ elem, pose::Act(std::clamp(int(t.a[0]), 0, int(pose::Act::Spent))), 0.f, std::clamp(t.a[2], 0.05f, 4.f) });
        return;
    case duo::kMate:
        g_mate.health = std::clamp(int(t.a[0]), 0, 999);
        g_mate.armour = std::clamp(int(t.a[1]), 0, 999);
        g_mate.gun = gunOf(t.a[2]);
        g_mate.kills = std::clamp(int(t.a[3]), 0, 9999);
        g_mate.accuracy = std::clamp(int(t.a[4]), 0, 100);
        return;
    case duo::kFoundGun: {
        const math::Gun gun = gunOf(t.a[0]);
        if (!g_rules2.share || g_kit.have[int(gun)]) return;
        g_pick.tried = g_pick.taken = true;
        math::Give(g_kit, gun);
        Note(true, "%s", math::Def(gun).name);
        sfx::Play(sfx::Id::Weapon);
        Log("the partner found the %s: his as well", math::Def(gun).name);
        return;
    }
    default: return;
    }
}
void HearAll(bool step) {                          // step: inside his controller move, where the level can be asked
    if (step) g_stepAt = Now();
    if (g_told.empty()) return;
    const std::vector<Heard> now = std::move(g_told);
    g_told.clear();
    for (const Heard& h : now) HearOne(h.t, h.elem && herd::Lives(h.elem) ? h.elem : nullptr, step);
}

// Once a picture.
void DuoFrame(float dt) {
    const co::View v = co::Get();
    const bool was = g_mate.here;
    g_mate.here = co::Together() && v.show;
    if (g_mate.here) {
        const ScTeam& t = co::TeamNow();
        g_mate.at = { v.x, v.y, v.z };
        g_mate.yaw = v.yaw;
        g_mate.dist = v.distance;
        g_mate.name = v.name;
        if (t.partner_down && !g_mate.frozen) { g_mateFrozenAt = Now(); sfx::Play(sfx::Id::Break, 0.7f * LoudAt(g_mate.at), 0.55f); }
        g_mate.frozen = t.partner_down != 0;
        g_mate.holds = v.holds;
        g_mate.grip = { v.grip[0], v.grip[1], v.grip[2] };
        duo::Unpack(t.rules.beasts, g_rules2);
    } else g_mate.frozen = false;
    if (was != g_mate.here) {
        Log(g_mate.here ? "together with %s in this level (tougher creatures %s, weapons for both %s)" : "alone in this level again", g_mate.name.c_str(), g_rules2.tough ? "yes" : "no", g_rules2.share ? "yes" : "no");
        g_wounds.clear(); g_told.clear();
        g_saidAt = -10.0;
        if (g_mate.here) g_mate.health = math::kHealth;
    }
    const bool frozen = gameplay::team::Down();
    if (frozen && !g_frozen) {
        g_frozenAt = Now();
        g_vel = g_wish = {};
        g_moves = math::Moves{};
        g_reloadAt = g_inspectAt = g_flourishAt = -1.0;
        g_zoomWant = g_shotsQueued = 0;
        g_punchUp = g_punchSide = 0.f;
        sfx::Play(sfx::Id::Break, 0.9f, 0.55f);
        Log("frozen (%d health left)", g_health);
    }
    g_frozen = frozen;
    for (ToldAct& a : g_toldActs) a.t += dt;
    std::erase_if(g_toldActs, [](const ToldAct& a) { return a.t >= a.len; });
    if (!g_mate.here) return;
    if (Now() - g_stepAt > 0.5) HearAll(false);
    // How he is: at once when it changed, and now and then anyway.
    const uint32_t shots = g_shots - g_lvl.shots, hits = g_hits - g_lvl.hits;
    const int now[5] = { std::max(0, g_health), g_armour, int(g_gun), int(g_kills - g_lvl.kills), shots ? int(std::min(100u, hits * 100u / shots)) : 0 };
    const double since = Now() - g_saidAt;
    if (since > 2.0 || (since > 0.2 && !std::equal(now, now + 4, g_saidWhat))) {
        g_saidAt = Now();
        std::copy_n(now, 5, g_saidWhat);
        Say(duo::kMate, nullptr, {}, float(now[0]), float(now[1]), float(now[2]), float(now[3]), float(now[4]));
    }
    // The ravens that dive at the partner, for their movement.
    for (TheirBird& b : g_theirBirds) b.here = false;
    std::vector<Target> all;
    Targets(all);
    for (const Target& t : all) {
        const uint32_t w = t.role == enemy::Role::Flyer ? herd::State(t.elem) : 0u;
        if (!(w & (herd::kSign | herd::kStrikes))) continue;
        const bool dives = (w & herd::kStrikes) != 0;
        TheirBird* b = nullptr;
        for (TheirBird& q : g_theirBirds) if (q.elem == t.elem) b = &q;
        if (!b) { g_theirBirds.push_back({ t.elem, dives, Now(), t.ball[0] }); continue; }
        b->here = true;
        if (b->dives != dives) { b->dives = dives; b->since = Now(); }
        const V3 step = math::Sub(t.ball[0], b->last);
        if (const float l = math::Len(step); l > 0.001f) b->climb += (step.y / l - b->climb) * std::min(1.f, dt * 9.f);
        b->last = t.ball[0];
    }
    std::erase_if(g_theirBirds, [](const TheirBird& b) { return !b.here && Now() - b.since > 0.1; });
}
