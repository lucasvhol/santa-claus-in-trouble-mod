// v100, "Original": the weapons as the game itself would have made them: few triangles, crooked hand-cut shapes, painted
// panels of its own pictures (original_art.hpp), soft light and no shine. The models are made by tools/original_weapons
// and read from the module; his hands, the mouth and the places of what moves are the Festive ones, so every animation
// holds. Corners carry their colour halved (pictures are drawn times two) and how much they glow (255 - alpha).
namespace look4 {

// A part's surface: 0 and up one of the Original style's, -1 and down one of the mod's own materials (-1 - it; v101).
bool Read(int index, Model& mo) {
    baked::Reader r{ nullptr, 0 };
    uint32_t parts = 0;
    if (!art::ModelAt(index, r) || !r.read(&parts)) return false;
    for (uint32_t n = 0; n < parts; ++n) {
        Part p;
        int32_t head[2];
        if (!r.read(head, 2) || !r.array(p.v) || !r.array(p.ix) || head[1] < -int(paint::kArt) || head[1] >= paint::kArtCount) return false;
        p.id = head[0];
        p.mat = head[1] < 0 ? -1 - head[1] : paint::kArt + head[1];
        for (uint16_t i : p.ix) if (i >= p.v.size()) return false;
        mo.parts.push_back(std::move(p));
    }
    return true;
}

// v110: where each weapon of the look without the decoration is in the file (tools/original_weapons/plain.py); its own number: it is the same in both.
constexpr int kPlainer[8] = { 0, 39, 40, 41, 4, 45, 42, 43 }, kPlainBauble = 44;

template <int kGun, bool kPlain = false> Model Make() {
    static constexpr Model (*const festive[8])() = { look3::Knife, look3::Pistol, look3::Smg, look3::Rifle, look3::Shotgun, look3::Icicle, look3::Bauble, look3::Star };
    Model mo = festive[kGun]();                       // its measures, and where his hands go
    std::vector<Part> keep;
    for (Part& p : mo.parts) if (p.id == kFlash) keep.push_back(std::move(p));
    mo.parts = std::move(keep);
    mo.plain = Read(kPlain ? kPlainer[kGun] : kGun, mo);
    return mo.plain ? mo : festive[kGun]();           // (the file is not in this module: the Festive one)
}

// v101: weapons of the older styles made anew in the same tool, in the mod's own shiny materials. Their measures, the
// mouth's flash and his hands stay those of the model they replace; if the file is not there, that model is used.
template <Model (*kOld)(), int kIndex> Model Anew() {
    Model mo = kOld();
    std::vector<Part> old = std::move(mo.parts);
    mo.parts.clear();
    if (!Read(kIndex, mo)) { mo.parts = std::move(old); return mo; }
    for (Part& p : mo.parts)                          // (built at its final size: Weapon slims every model)
        for (Vtx& v : p.v) { v.p[0] /= mo.slim[0]; v.p[1] /= mo.slim[0]; v.p[2] /= mo.slim[1]; }
    for (Part& p : old) if (p.id == kFlash) mo.parts.push_back(std::move(p));
    mo.made = true;
    return mo;
}
// ... and single pieces: the stocks of the Minimal ones, the bow of the Minimal Candy Knife.
template <Model (*kRest)(), int kIndex> Model With() { Model mo = kRest(); Read(kIndex, mo); return mo; }
Model KnifeBow() {
    Model mo = MakeSack();
    Model bow;
    if (!Read(17, bow)) return mo;
    std::erase_if(mo.parts, [](const Part& p) { return p.id == kDetail; });
    for (Part& p : bow.parts) mo.parts.push_back(std::move(p));
    return mo;
}

// A piece of him in a painted surface of its own: the light and dark of its corners stay, the colour is the picture's.
void Dress(Part& p, int mat) {
    if (p.v.empty() || art::Count() == 0) return;
    float most = mat == art::kFelt ? 255.f : 1.f;
    const auto light = [](uint32_t c) { return float(std::max({ (c >> 16) & 255, (c >> 8) & 255, c & 255 })); };
    for (const Vtx& v : p.v) most = std::max(most, light(v.c));
    for (Vtx& v : p.v) {
        const uint32_t k = uint32_t(std::clamp((0.30f + 0.70f * light(v.c) / most) * 128.f, 0.f, 255.f));
        v.c = 0xFF000000u | k << 16 | k << 8 | k;
    }
    p.mat = mat;
}
void Mittens(Model& mo) { if (mo.plain) for (Part& p : mo.parts) if (p.arm && p.mat == paint::kGlove) Dress(p, art::kFelt); }

const Model* Round(math::Gun g, bool plain) {
    static Model made[4];
    static int state[4] = {};
    const int i = g == math::Gun::Shotgun ? 0 : g == math::Gun::Bauble ? (plain ? 3 : 1) : g == math::Gun::Star ? 2 : -1;
    if (i < 0) return nullptr;
    if (!state[i]) state[i] = Read(i == 3 ? kPlainBauble : 8 + i, made[i]) ? 1 : -1;
    return state[i] > 0 ? &made[i] : nullptr;
}

// The pieces that hang or turn elsewhere than on the Festive ones.
float Wound(float reload);                             // v104: the SMG's key in a reload, half turns; its wheel spun by his hand (view_mesh.cpp)
float Spun(float inspect);
float Straightened(float inspect);                     // the rifle's bow, pulled straight
float Grate(float reload);                             // v106: the shotgun's, let down in a reload
bool Move(math::Gun g, int part, const Anim& a, M34& out) {
    const float t = std::max(0.f, a.shot), kick = std::sin(27.f * t) * std::exp(-7.f * t);
    const auto about = [](float x, float y, float z, const M34& turn) { return Mul(vm::Move(x, y, z), Mul(turn, vm::Move(-x, -y, -z))); };
    if (g == math::Gun::Smg) {
        if (part == kTrim) {                          // the key in his side: a sixth of a turn with every shot
            const float turn = 60.f * (float(a.shots % 6) - 1.f + Sm(0.f, .075f, t)) + 180.f * Wound(a.reload);
            out = about(0.f, .035f, .030f, RotX(turn));
            return true;
        }
        if (part == kDetail) { out = about(-.021f, .014f, .283f, Mul(RotX(20.f * kick + 9.f * a.land + 5.f * a.fall), RotZ(9.f * a.swayX))); return true; }   // the scarf's end
        if (part == kClip) {                          // the wheel, about its own axle
            out = Mul(vm::Move(0.f, -.040f, .108f),
                      Mul(RotX(40.f * (float(a.shots % 9) - 1.f + Sm(0.f, .075f, t)) + 720.f * Spun(a.inspect)), vm::Move(0.f, .040f, -.108f)));
            return true;
        }
    }
    if (g == math::Gun::Shotgun && part == kDetail) {      // the hearth's grate, hinged below: it hangs open, and rattles with a shot
        out = about(-.0252f, .0085f, .030f, RotZ(122.f * Grate(a.reload) + 5.f * std::fabs(kick)));
        return true;
    }
    if (g == math::Gun::Bauble && part == kDetail) {       // v109: the small baubles on their hook swing
        out = about(-.0500f, .0480f, .0665f, Mul(RotX(26.f * kick + 10.f * a.land + 5.f * a.fall + 2.f * std::sin(1.9f * a.time)), RotZ(-9.f * a.swayX + 2.f * std::sin(1.4f * a.time))));
        return true;
    }
    if (g == math::Gun::Star && part == kDetail) {         // the planets go round the little sun, faster for a moment with a shot
        out = about(0.f, 0.f, .0530f, RotY(38.f * a.time + 300.f * Sm(0.f, .80f, t)));
        return true;
    }
    if (g == math::Gun::Rifle && part == kDetail) { out = about(0.f, .0612f, .030f, Mul(RotZ(-5.f * a.swayX), RotX(9.f * kick + Straightened(a.inspect)))); return true; }   // the bow
    return false;
}

} // namespace look4
