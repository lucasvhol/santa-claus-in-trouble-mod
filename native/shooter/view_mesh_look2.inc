// v64 Blizzard: the second look of the weapons. Part of view_mesh.cpp (it uses that file's makers and helpers and is
// included in the middle of it); kept apart because it is long.
//
// The same weapons rebuilt on the outlines of real firearms, slim and in true proportion (the handles on the side he
// sees, as the old tactical shooters drew them), and finished in the game's own colours: Santa's red, the trolls'
// emerald, gold, warm painted wood, blued steel, snow lying on what faces up. Our own models; no maker's marks anywhere.
namespace look2 {
constexpr uint32_t kR = 0xFFB3301C, kRD = 0xFF7E2014, kG = 0xFF1E8052, kGD = 0xFF145A3A, kAu = 0xFFD9AA3C, kAuD = 0xFFA07A24,
                   kW = 0xFF8C5A32, kWD = 0xFF5E3A20, kSt = 0xFF3C4A66, kStD = 0xFF283248, kAg = 0xFF8E98A6, kCr = 0xFFE4DDCC,
                   kSn = 0xFFEAF0F6, kBk = 0xFF14161C;

void Snow(const Kit& k, int id, float y, float z, float hx, float hz) {   // lying on something's top
    Maker s = k(paint::kFur, id);
    s.RBox(0.f, y, z, hx, 0.0016f, hz, 0.0014f, kSn, 0.03f);
}
// A magazine that curves forward as it goes down: six short pieces along an arc from its top at (y0, z0), a band on
// one of them, a plate under the last.
void Curved(const Kit& k, float y0, float z0, float len, float lean0, float bend, float hx, float hz, uint32_t c, uint32_t band) {
    constexpr int kN = 20;   // v80: twenty rounded pieces: one smooth curved body
    float y = y0, z = z0;
    for (int i = 0; i < kN; ++i) {
        const float ang = lean0 + bend * (float(i) + 0.5f) / float(kN), seg = len / float(kN), r = ang * kPi / 180.f;
        const bool banded = i == kN - 5 || i == kN - 6;
        Maker m = k(banded ? paint::kMetal : paint::kLacquer, kClip, Mul(Move(0.f, y, z), RotX(ang)));
        m.RBox(0.f, -seg * 0.5f, 0.f, hx + (banded ? 0.0007f : 0.f), seg * 0.5f + 0.0035f, hz + (banded ? 0.0007f : 0.f), 0.0034f, banded ? band : c, 0.004f);   // (square ends, well into each other: one curved body, not beads)
        y -= seg * std::cos(r);
        z += seg * std::sin(r);
        if (i == kN - 1) {
            Maker pl = k(paint::kMetal, kClip, Mul(Move(0.f, y, z), RotX(ang)));
            pl.RBox(0.f, 0.f, 0.f, hx + 0.0012f, 0.0030f, hz + 0.0015f, 0.0015f, kStD, 0.03f);
        }
    }
}
void GripOf(const Kit& k, float lean, float hx, float len, float hz, int mat, uint32_t c, uint32_t cap) {
    const M34 at = RotX(lean);
    Maker g = k(mat, kFixed, at), m = k(paint::kMetal, kFixed, at);
    g.RBox(0.f, -len * 0.5f + 0.004f, 0.f, hx, len * 0.5f, hz, 0.0070f, c);
    m.RBox(0.f, -len + 0.002f, 0.f, hx + 0.0008f, 0.0035f, hz + 0.0010f, 0.0020f, cap, 0.03f);
}
// A sprig of holly on a weapon's left side (the side he sees): two leaves and two berries, big enough to read.
void Holly(Maker& lac, float x, float y, float z, float size = 1.f) {
    // Folded leaves with pointed lobes and a raised central vein.
    for (float side : {-1.f,1.f}) {
        constexpr float width[]={1,6,4,8,5,7,3,4,0};
        for (int j=0;j<=8;++j) {
            const float t=j/8.f, dz=side*(.002f+.028f*t), arch=std::sin(t*kPi);
            for (int k=-1;k<=1;++k) {
                const float p[]={x-size*(.001f+arch*(k?.0008f:.003f)),
                    y+size*(.003f*t+.001f*k*width[j]),z+dz*size};
                const float normal[]={-1.f,.55f*k,side*.24f*(t-.5f)};
                const uint16_t v=lac.Add(p,normal,k<0?0xff125c3a:k?0xff258557:0xff65b568);
                if (j && k>-1) {
                    if (side>0) lac.Quad(v-4,v-1,v,v-3);
                    else lac.Quad(v-3,v,v-1,v-4);
                }
            }
        }
    }
    for (float dz : { -0.0035f, 0.0035f }) lac.Ball(x - 0.0012f * size, y + (dz > 0.f ? 0.0024f : -0.0018f) * size, z + dz * size, 0.0038f * size, 0.0038f * size, 0.0038f * size, 0xFFD2281E, 10, 8);
}
void Finish(Model& mo) { mo.own = true; mo.slim[0] = mo.slim[1] = 1.f; }

// The Cracker Pistol: a service pistol with a squared slide and a long frame with a rail under its front; the frame
// in Santa's red, knitted green panels on the grip with a gold star, snow along the slide.
Model Pistol() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    const float lean = -13.f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), plain = k(paint::kPlain);
    lac.RBox(0.f, 0.0080f, 0.064f, 0.0116f, 0.0105f, 0.1100f, 0.0050f, kR, 0.004f);            // the frame, right to the mouth (v80: softer edges)
    lac.RBox(0.f, 0.0135f, -0.052f, 0.0095f, 0.0055f, 0.0110f, 0.0035f, kR);                   // the tang over his hand
    met.Bar(0.f, 0.0350f, 0.170f, 0.188f, 0.0066f, 0.0066f, kAg, 14);                          // the barrel's end
    plain.Bar(0.f, 0.0350f, 0.1882f, 0.1886f, 0.0042f, 0.0042f, kBk, 12);
    // The guard: squared, with a flat front.
    met.RBox(0.f, -0.0310f, 0.050f, 0.0055f, 0.0024f, 0.0300f, 0.0015f, kStD, 0.03f);
    met.RBox(0.f, -0.0160f, 0.0790f, 0.0055f, 0.0170f, 0.0026f, 0.0015f, kStD, 0.03f);
    { Maker t = k(paint::kMetal, kFixed, Mul(Move(0.f, -0.006f, 0.046f), RotX(-14.f))); t.RBox(0.f, -0.008f, 0.f, 0.0024f, 0.0105f, 0.0030f, 0.0018f, kAu, 0.02f); }
    // v80: few and bold: two cream bands round the frame's front as on a cracker's end, a sprig of holly on his side.
    for (float z : { 0.146f, 0.162f }) lac.RBox(0.f, 0.0080f, z, 0.0119f, 0.0108f, 0.0042f, 0.0040f, kCr, 0.003f);
    lac.Ball(-0.0122f, 0.0085f, 0.022f, 0.0012f, 0.0052f, 0.0105f, kGD, 10, 6);
    lac.Ball(-0.0122f, 0.0085f, 0.050f, 0.0012f, 0.0052f, 0.0105f, kGD, 10, 6);
    for (float z : { 0.0330f, 0.0390f }) lac.Ball(-0.0130f, z > 0.036f ? 0.0105f : 0.0068f, z, 0.0030f, 0.0030f, 0.0030f, kR, 10, 7);
    GripOf(k, lean, 0.0116f, 0.112f, 0.0200f, paint::kLacquer, kR, kStD);
    for (float side : { -1.f, 1.f }) {
        Maker pn = k(paint::kLacquer, kFixed, RotX(lean));
        pn.RBox(side * 0.0118f, -0.058f, 0.f, 0.0016f, 0.0380f, 0.0140f, 0.0016f, kG, 0.004f);  // green cheeks (v80: smooth, no longer knitted)
        Maker st{ met.part, Mul(RotX(lean), Mul(Move(side * 0.0138f, -0.050f, 0.f), RotY(-side * 90.f))) };   // v80: its face outward (it was lit from behind)
        st.Star(0.f, 0.f, 0.f, 0.0100f, 0.0042f, 5, kAu, kAu, kPi * 0.5f);
    }
    { Maker ring = k(paint::kLacquer, kFixed, Mul(RotX(lean), Mul(Move(0.f, -0.116f, -0.014f), RotY(90.f)))); ring.Ring(0.f, 0.f, 0.f, 0.0060f, 0.0018f, kCr, 12, 6); }   // for a cord
    met.RBox(0.f, 0.0240f, -0.0600f, 0.0030f, 0.0070f, 0.0040f, 0.0018f, kStD, 0.02f);         // the hammer's spur
    // The magazine in the grip: its plate is seen; in a reload all of it.
    { Maker mg = k(paint::kMetal, kClip, RotX(lean)); mg.RBox(0.f, -0.064f, 0.001f, 0.0080f, 0.0520f, 0.0150f, 0.0030f, kAg); mg.RBox(0.f, -0.1175f, 0.002f, 0.0120f, 0.0035f, 0.0215f, 0.0018f, kStD, 0.03f); }
    RightArm(fixed, lean);
    LeftArm(fixed, -0.072f, 0.004f, 2);
    // The slide, squared, with its grooves at the back and the sights.
    Maker sl = k(paint::kMetal, kSlide), slp = k(paint::kPlain, kSlide);
    sl.RBox(0.f, 0.0340f, 0.060f, 0.0120f, 0.0150f, 0.1160f, 0.0048f, kSt, 0.004f);   // v80: softer edges, four wide grooves
    for (int i = 0; i < 4; ++i)
        for (float side : { -1.f, 1.f }) slp.Box(side * 0.0122f, 0.0345f, -0.044f + 0.0110f * float(i), 0.0004f, 0.0090f, 0.0030f, kStD);
    slp.Box(0.0122f, 0.0400f, 0.055f, 0.0004f, 0.0060f, 0.0180f, kBk);                         // where the case leaves
    for (float side : { -1.f, 1.f }) { Maker ln = k(paint::kLacquer, kSlide); ln.RBox(side * 0.0122f, 0.0300f, 0.070f, 0.0009f, 0.0022f, 0.0640f, 0.0008f, kAu, 0.004f); }   // a gold band
    sl.RBox(0.f, 0.0510f, 0.166f, 0.0014f, 0.0026f, 0.0045f, 0.0008f, kAg, 0.02f);
    for (float side : { -1.f, 1.f }) sl.RBox(side * 0.0058f, 0.0512f, -0.048f, 0.0022f, 0.0028f, 0.0035f, 0.0008f, kAg, 0.02f);
    Snow(k, kSlide, 0.0496f, 0.060f, 0.0070f, 0.0900f);
    Flash(mo.parts[2], 6, 0.9f);
    mo.muzzle[0] = 0.f; mo.muzzle[1] = 0.035f; mo.muzzle[2] = 0.196f;
    mo.hold[0] = -0.012f; mo.hold[1] = 0.004f; mo.hold[2] = 0.010f;
    mo.turn = 4.f; mo.flash = 0.9f; mo.lift = 7.f; mo.back = 0.030f;
    mo.port[0] = 0.014f; mo.port[1] = 0.042f; mo.port[2] = 0.060f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.120f; mo.clip[2] = -0.020f;
    mo.slideBack = 0.040f;
    Finish(mo);
    return mo;
}

// The Tinsel SMG: a round-topped receiver in the trolls' green, the cocking tube over the barrel with its knob on his
// side, a round handguard wound with gold tinsel, a curved red magazine, a ring for a front sight with a bell under it.
Model Smg() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    const float lean = -14.f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), plain = k(paint::kPlain);
    lac.Bar(0.f, 0.0360f, -0.100f, 0.165f, 0.0150f, 0.0150f, kG, 24);                          // the receiver's round top
    lac.RBox(0.f, 0.0200f, 0.040f, 0.0122f, 0.0140f, 0.1000f, 0.0055f, kG, 0.004f);            // ... and its flat sides (v80: softer edges)
    met.Bar(0.f, 0.0360f, -0.112f, -0.100f, 0.0160f, 0.0160f, kStD, 16);                       // the cap at the back
    met.RBox(0.f, 0.0020f, 0.030f, 0.0112f, 0.0080f, 0.0520f, 0.0050f, kStD, 0.004f);          // the trigger housing
    met.RBox(0.f, 0.0020f, 0.104f, 0.0108f, 0.0110f, 0.0170f, 0.0045f, kStD, 0.004f);          // the magazine's well
    plain.Box(0.0124f, 0.0300f, 0.070f, 0.0004f, 0.0070f, 0.0220f, kBk);                       // where the cases fly out
    met.Bar(0.f, 0.0480f, 0.165f, 0.338f, 0.0082f, 0.0082f, kStD, 14);                         // the cocking tube
    met.Bar(0.f, 0.0480f, 0.338f, 0.344f, 0.0090f, 0.0090f, kAu, 14);
    plain.Box(-0.0084f, 0.0480f, 0.250f, 0.0004f, 0.0022f, 0.0420f, kBk);                      // its slot
    met.Bar(0.f, 0.0290f, 0.165f, 0.372f, 0.0056f, 0.0056f, kSt, 12);                          // the barrel
    met.Bar(0.f, 0.0290f, 0.356f, 0.372f, 0.0072f, 0.0072f, kStD, 12);
    plain.Bar(0.f, 0.0290f, 0.3722f, 0.3726f, 0.0036f, 0.0036f, kBk, 10);
    // The handguard: round, wound with tinsel.
    // v80: clean gold with two wide red bands, in place of the chequered winding.
    met.Bar(0.f, 0.0270f, 0.170f, 0.305f, 0.0172f, 0.0160f, kAu, 24);
    for (float z : { 0.203f, 0.250f }) lac.Bar(0.f, 0.0270f, z, z + 0.020f, 0.0176f, 0.0172f, kR, 24, false, false);
    for (float z : { 0.1685f, 0.3005f }) met.Bar(0.f, 0.0270f, z, z + 0.006f, 0.0182f, 0.0182f, kStD, 24);   // (v101: past the gold's ends: two faces in one place speckled)
    // Sights: a drum at the back, a hooded ring in front; a small bell hangs under the ring.
    met.RBox(0.f, 0.0550f, -0.060f, 0.0070f, 0.0050f, 0.0090f, 0.0020f, kStD, 0.03f);
    met.Bar(0.f, 0.0590f, -0.066f, -0.054f, 0.0062f, 0.0062f, kAg, 12);
    met.RBox(0.f, 0.0520f, 0.326f, 0.0050f, 0.0100f, 0.0070f, 0.0018f, kStD, 0.03f);
    met.Ring(0.f, 0.0690f, 0.326f, 0.0092f, 0.0020f, kAu, 16, 6);
    met.RBox(0.f, 0.0660f, 0.326f, 0.0010f, 0.0050f, 0.0012f, 0.0006f, kAg, 0.02f);
    met.Ball(0.f, 0.0160f, 0.334f, 0.0062f, 0.0066f, 0.0062f, kAu, 10, 7);                     // the bell
    met.Ball(0.f, 0.0090f, 0.334f, 0.0022f, 0.0022f, 0.0022f, kAuD, 6, 4);
    // The stock: fixed, going straight back.
    // (v101: the stock and its bands are one smooth piece of their own: view_mesh_look4.inc, With)
    // v80: few and bold: one gold band along each side, a sprig of holly on his side, candy bands and a sling ring on
    // the stock. (v79's thin line and screws are gone: too small to be anything but noise.)
    for (float side : { -1.f, 1.f }) met.RBox(side * 0.0121f, 0.0150f, 0.040f, 0.0008f, 0.0026f, 0.0900f, 0.0008f, kAu, 0.004f);
    Holly(lac, -0.0136f, 0.0290f, 0.000f, 1.05f);
    {
        const M34 back = Mul(Move(0.f, 0.0300f, -0.110f), RotX(-4.f));
        Maker loop{ k(paint::kMetal).part, Mul(back, Mul(Move(0.f, -0.0300f, -0.196f), RotY(90.f))) };
        loop.Ring(0.f, -0.006f, 0.f, 0.0070f, 0.0016f, kAu, 16, 8);
    }
    met.RBox(0.f, 0.0610f, -0.074f, 0.0062f, 0.0048f, 0.0010f, 0.0006f, kStD, 0.03f);
    Guard(mo, 0.045f, kStD);
    GripOf(k, lean, 0.0114f, 0.108f, 0.0195f, paint::kWood, kWD, kAu);
    Curved(k, 0.0000f, 0.104f, 0.128f, 2.f, 22.f, 0.0080f, 0.0125f, kR, kAu);
    RightArm(fixed, lean);
    SmgSupport(fixed,met,lac,kStD,kAu);
    Maker b = k(paint::kMetal, kSlide);                                                        // the cocking knob, on his side
    b.RBox(-0.0120f, 0.0480f, 0.288f, 0.0050f, 0.0022f, 0.0030f, 0.0012f, kAg, 0.03f);
    b.Ball(-0.0190f, 0.0480f, 0.288f, 0.0060f, 0.0060f, 0.0060f, kR, 10, 6);
    Snow(k, kFixed, 0.0512f, 0.040f, 0.0055f, 0.0850f);
    Flash(mo.parts[2], 5, 0.85f);
    mo.muzzle[1] = 0.029f; mo.muzzle[2] = 0.380f;
    mo.hold[0] = 0.022f; mo.hold[1] = -0.030f; mo.hold[2] = 0.030f;
    mo.turn = 5.f; mo.flash = 0.85f; mo.lift = 2.2f; mo.back = 0.014f;
    mo.port[0] = 0.014f; mo.port[1] = 0.034f; mo.port[2] = 0.070f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.085f; mo.clip[2] = 0.125f;
    mo.slideBack = 0.060f;
    Finish(mo);
    return mo;
}

// The Candy Cane Rifle: a stamped receiver under a red cover, warm wood behind and under it, the handguard striped
// like a cane, a long curved green magazine, the gas tube over the barrel and the sight tower near its end.
Model Rifle() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    const float lean = -17.f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), plain = k(paint::kPlain), wood = k(paint::kWood);
    met.RBox(0.f, 0.0250f, 0.070f, 0.0116f, 0.0190f, 0.1350f, 0.0048f, kSt, 0.004f);           // the receiver (v80: softer edges)
    lac.RBox(0.f, 0.0470f, 0.045f, 0.0108f, 0.0070f, 0.1050f, 0.0055f, kR);                    // its cover
    plain.Box(-0.0118f, 0.0370f, 0.085f, 0.0004f, 0.0036f, 0.0560f, kBk);                      // the slot the handle runs in, on his side
    met.RBox(0.f, 0.0500f, 0.176f, 0.0075f, 0.0070f, 0.0240f, 0.0020f, kStD, 0.03f);           // the rear sight's block
    met.RBox(0.f, 0.0585f, 0.200f, 0.0035f, 0.0018f, 0.0300f, 0.0010f, kAg, 0.03f);
    met.Bar(0.f, 0.0560f, 0.205f, 0.392f, 0.0068f, 0.0068f, kStD, 12);                         // the gas tube
    met.RBox(0.f, 0.0450f, 0.398f, 0.0065f, 0.0170f, 0.0110f, 0.0020f, kStD, 0.03f);           // ... and its block on the barrel
    met.Bar(0.f, 0.0330f, 0.205f, 0.668f, 0.0060f, 0.0056f, kSt, 12);                          // the barrel
    met.Bar(0.f, 0.0330f, 0.668f, 0.694f, 0.0076f, 0.0076f, kStD, 12);                         // its end piece
    plain.Bar(0.f, 0.0330f, 0.6942f, 0.6946f, 0.0036f, 0.0036f, kBk, 10);
    met.Bar(0.f, 0.0215f, 0.400f, 0.660f, 0.0020f, 0.0020f, kAg, 8);                           // the rod under it
    met.RBox(0.f, 0.0470f, 0.606f, 0.0045f, 0.0150f, 0.0090f, 0.0018f, kStD, 0.03f);           // the sight tower
    for (float side : { -1.f, 1.f }) met.RBox(side * 0.0048f, 0.0660f, 0.606f, 0.0012f, 0.0060f, 0.0050f, 0.0008f, kStD, 0.02f);
    met.RBox(0.f, 0.0640f, 0.606f, 0.0008f, 0.0050f, 0.0010f, 0.0005f, kAu, 0.02f);
    for(float side : {-1.f,1.f}) {
        met.Bar(side*.0104f,.043f,-.050f,.147f,.0015f,.0015f,kAu,12);
        met.RBox(side*.0116f,.022f,.115f,.0011f,.006f,.034f,.001f,kStD);
        for(float z : {-.036f,.067f,.163f,.184f})
            met.Ball(side*.012f,.027f,z,.0017f,.0024f,.0024f,kAg,10,6);
        wood.RBox(side*.012f,.026f,.295f,.005f,.012f,.077f,.0045f,kW);
        for(int j=0;j<5;++j)
            met.RBox(side*.0169f,.030f,.240f+.027f*j,.0009f,.0027f,.008f,.0008f,kStD);
    }
    for(float z : {.217f,.367f}) met.Ring(0,.0555f,z,.0106f,.0014f,kAu,24,6);
    // The handguard, lower and upper, in a cane's stripes: wound round it.
    // v80: many thin slices, each a little further round: the red and the cream wind as on a cane (they were squares).
    lac.Bar(0.f, 0.0285f, 0.207f, 0.388f, 0.0150f, 0.0138f, kR, 28, true, true, kCr, 64, 2.2f);
    lac.Bar(0.f, 0.0555f, 0.214f, 0.372f, 0.0104f, 0.0098f, kCr, 28, true, true, kR, 64, 2.2f);
    for (float z : { 0.205f, 0.384f }) met.Bar(0.f, 0.0285f, z, z + 0.006f, 0.0156f, 0.0150f, kStD, 16);
    wood.RBox(0.f, 0.0080f, 0.012f, 0.0108f, 0.0060f, 0.0700f, 0.0030f, kW);                   // wood under the receiver
    // (v101: the stock: see Smg)
    Guard(mo, 0.045f, kStD);
    GripOf(k, lean, 0.0114f, 0.104f, 0.0180f, paint::kWood, kW, kStD);
    Curved(k, 0.0080f, 0.112f, 0.150f, 6.f, 36.f, 0.0086f, 0.0160f, kG, kAu);
    // v79, the small things: a gold line along each side, a ribbon round the stock, a ring for a sling at the gas
    // block and a small bell under the front sight.
    for (float side : { -1.f, 1.f }) met.RBox(side * 0.0116f, 0.0130f, 0.070f, 0.0009f, 0.0024f, 0.1200f, 0.0008f, kAu, 0.004f);   // v80: one bold band
    {
        Maker loop{ met.part, Mul(Move(0.f, 0.0210f, 0.398f), RotY(90.f)) };
        loop.Ring(0.f, 0.f, 0.f, 0.0060f, 0.0011f, kAu, 14, 6);
    }
    met.Ball(0.f, 0.0230f, 0.612f, 0.0058f, 0.0062f, 0.0058f, kAu, 10, 7);
    met.Ball(0.f, 0.0165f, 0.612f, 0.0021f, 0.0021f, 0.0021f, kAuD, 6, 4);
    // A sprig of holly on the receiver's side.
    Holly(lac, -0.0122f, 0.0265f, 0.026f, 1.05f);   // v101: folded leaves standing off the steel (they were sunk into it)
    RightArm(fixed, lean);
    LeftArm(fixed, 0.012f, 0.292f, 1, 0.0235f);
    Maker b = k(paint::kMetal, kSlide);                                                        // the handle, on his side
    b.RBox(-0.0150f, 0.0370f, 0.110f, 0.0055f, 0.0026f, 0.0036f, 0.0012f, kAg, 0.03f);
    b.Ball(-0.0215f, 0.0370f, 0.110f, 0.0048f, 0.0048f, 0.0058f, kAg, 8, 5);
    Snow(k, kFixed, 0.0548f, 0.045f, 0.0050f, 0.0900f);
    Flash(mo.parts[2], 6, 1.1f);
    mo.muzzle[1] = 0.033f; mo.muzzle[2] = 0.702f;
    mo.hold[0] = 0.034f; mo.hold[1] = -0.040f; mo.hold[2] = 0.040f;
    mo.turn = 7.f; mo.lift = 3.f; mo.back = 0.020f; mo.flash = 1.1f;
    mo.port[0] = 0.014f; mo.port[1] = 0.038f; mo.port[2] = 0.080f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.100f; mo.clip[2] = 0.160f;
    mo.slideBack = 0.050f;
    Finish(mo);
    return mo;
}

// The Chimney Shotgun: a pump gun with a long barrel over its tube; the receiver is brick with a stone and snow on
// top, the mouth is a chimney's pot, the pump is ribbed wood.
Model Shotgun() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    Part& pump = mo.parts[1];
    pump.id = kSlide;
    const float lean = -14.f;
    constexpr uint32_t kBrickC = 0xFFA04A30, kStone = 0xFF8C867C, kSoot = 0xFF24262C;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), plain = k(paint::kPlain), brick = k(paint::kBrick);
    brick.RBox(0.f, 0.0280f, 0.060f, 0.0122f, 0.0210f, 0.1150f, 0.0045f, kBrickC, 0.004f);     // the receiver (v80: softer edges)
    // v101: a fireplace, not a box: a stone at each corner, a foot under it and a mantel that stands out.
    met.RBox(0.f, 0.0500f, 0.060f, 0.0156f, 0.0034f, 0.1200f, 0.0020f, kStone, 0.006f);
    met.RBox(0.f, 0.0080f, 0.060f, 0.0134f, 0.0030f, 0.1160f, 0.0018f, kStone, 0.006f);
    for (float side : { -1.f, 1.f })
        for (int end = 0; end < 2; ++end)
            for (int n = 0; n < 4; ++n)
                met.RBox(side * 0.0112f, 0.0152f + 0.0100f * float(n), end ? 0.1700f - 0.0022f * float(n & 1) : -0.0500f + 0.0022f * float(n & 1), 0.0022f, 0.0046f, (n & 1) ? 0.0062f : 0.0084f, 0.0014f, n & 1 ? 0xFF7E7970 : kStone, 0.004f);
    plain.Box(0.f, 0.0062f, 0.090f, 0.0080f, 0.0006f, 0.0400f, kBk);                           // where the shells go in
    plain.Box(0.0124f, 0.0340f, 0.085f, 0.0004f, 0.0060f, 0.0260f, kBk);                       // ... and come out
    met.Bar(0.f, 0.0400f, 0.175f, 0.682f, 0.0076f, 0.0072f, kSoot, 14);                        // the barrel
    met.Bar(0.f, 0.0210f, 0.175f, 0.604f, 0.0080f, 0.0080f, kSt, 14);                          // the tube under it
    met.Bar(0.f, 0.0210f, 0.604f, 0.616f, 0.0090f, 0.0078f, kAu, 14);
    met.RBox(0.f, 0.0305f, 0.586f, 0.0040f, 0.0190f, 0.0055f, 0.0018f, kStD, 0.03f);           // the clamp that holds them together
    met.RBox(0.f, 0.0400f, 0.686f, 0.0100f, 0.0100f, 0.0060f, 0.0020f, kStone, 0.03f);         // the chimney's pot
    plain.Bar(0.f, 0.0400f, 0.6922f, 0.6926f, 0.0062f, 0.0062f, kBk, 12);
    met.RBox(0.f, 0.0500f, 0.664f, 0.0012f, 0.0040f, 0.0050f, 0.0006f, kAu, 0.02f);            // sights: a bead, a ring
    met.RBox(0.f, 0.0550f, -0.020f, 0.0040f, 0.0030f, 0.0060f, 0.0012f, kStD, 0.03f);
    met.Ring(0.f, 0.0630f, -0.020f, 0.0058f, 0.0016f, kStD, 12, 6);
    // (v101: the stock: see Smg)
    // v79, the small things: gold lines along the brick, three spare shells in a holder on his side, holly, a ribbon
    // round the stock and rings for a sling.
    {
        Maker lac = k(paint::kLacquer);
        for (float side : { -1.f, 1.f })
            met.RBox(side * 0.0136f, 0.0080f, 0.060f, 0.0006f, 0.0014f, 0.1080f, 0.0005f, kAu, 0.004f);
        met.RBox(-0.0128f, 0.0285f, 0.012f, 0.0006f, 0.0075f, 0.0220f, 0.0005f, kStD, 0.03f);
        for (int n = 0; n < 3; ++n) {
            const float z = -0.002f + 0.014f * float(n);
            lac.Ball(-0.0156f, 0.0270f, z, 0.0040f, 0.0100f, 0.0040f, kR, 10, 6);
            met.Ball(-0.0156f, 0.0365f, z, 0.0042f, 0.0026f, 0.0042f, kAu, 10, 5);
        }
        Holly(lac, -0.0128f, 0.0290f, 0.112f, 1.05f);
        Maker loop{ met.part, Mul(Move(0.f, 0.0050f, 0.586f), RotY(90.f)) };
        loop.Ring(0.f, 0.f, 0.f, 0.0062f, 0.0011f, kAu, 14, 6);
    }
    Guard(mo, 0.045f, kStD);
    GripOf(k, lean, 0.0114f, 0.106f, 0.0190f, paint::kWood, kWD, kStD);
    RightArm(fixed, lean);
    // The pump: ribbed wood around the tube, with its bars going back into the receiver.
    Maker pw = k(paint::kWood, kSlide), pm = k(paint::kMetal, kSlide);
    pw.Bar(0.f, 0.0210f, 0.360f, 0.500f, 0.0150f, 0.0150f, kW, 16);
    for (int i = 0; i < 4; ++i) pw.Bar(0.f, 0.0210f, 0.372f + 0.0330f * float(i), 0.388f + 0.0330f * float(i), 0.0158f, 0.0158f, kWD, 20);   // v80: four wide rings
    for (float side : { -1.f, 1.f }) pm.RBox(side * 0.0092f, 0.0210f, 0.270f, 0.0012f, 0.0035f, 0.0920f, 0.0008f, kAg, 0.03f);
    LeftArm(pump, 0.004f, 0.430f);
    { Maker sn = k(paint::kFur); sn.RBox(0.f, 0.0546f, 0.060f, 0.0138f, 0.0030f, 0.1180f, 0.0028f, kSn, 0.006f); for (int n = 0; n < 5; ++n) sn.Ball(0.f, 0.0555f, -0.036f + 0.048f * float(n), 0.0118f, 0.0036f + 0.0008f * float(n & 1), 0.0270f, kSn, 14, 8); }
    { Maker sn = k(paint::kFur); sn.RBox(0.f, 0.0510f, 0.686f, 0.0080f, 0.0016f, 0.0050f, 0.0012f, kSn, 0.03f); }
    Flash(mo.parts[2], 8, 1.7f);
    mo.muzzle[1] = 0.040f; mo.muzzle[2] = 0.700f;
    mo.hold[0] = 0.020f; mo.hold[1] = -0.040f; mo.hold[2] = 0.040f;
    mo.turn = 7.f; mo.flash = 1.7f; mo.lift = 9.f; mo.back = 0.060f;
    mo.port[0] = 0.014f; mo.port[1] = 0.036f; mo.port[2] = 0.085f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.012f; mo.clip[2] = 0.095f;
    mo.slideBack = 0.085f;
    Finish(mo);
    return mo;
}

// The Icicle Rifle: a long bolt rifle in a green stock with a hole for his thumb, a big scope with frosted glass, the
// barrel a long icicle with a brake at its end, the bolt's knob gold and on his side.
Model Icicle() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    const float lean = -9.f;
    constexpr uint32_t kIce = 0xFFA8D4EA, kIceDeep = 0xFF5E98BE, kFrost = 0xFFD4E2EA;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), plain = k(paint::kPlain), ice = k(paint::kIce), frost = k(paint::kFur);
    // (v101: the stock is one piece of its own: view_mesh_look4.inc, IcicleWhole)
    GripOf(k, lean, 0.0124f, 0.104f, 0.0185f, paint::kLacquer, kG, kGD);
    met.Bar(0.f, 0.0400f, -0.070f, 0.210f, 0.0146f, 0.0146f, kSt, 16);                         // the action
    met.Bar(0.f, 0.0400f, -0.088f, -0.070f, 0.0120f, 0.0146f, kStD, 14, true, false);
    plain.Box(-0.0148f, 0.0420f, 0.040f, 0.0004f, 0.0050f, 0.0300f, kBk);
    ice.Bar(0.f, 0.0400f, 0.205f, 0.800f, 0.0116f, 0.0086f, kIce, 12, true, true, kIceDeep, 12, 1.5f);   // the barrel
    met.Bar(0.f, 0.0400f, 0.200f, 0.216f, 0.0150f, 0.0150f, kAu, 14);
    for (int i = 0; i < 3; ++i) frost.Ring(0.f, 0.0400f, 0.340f + 0.140f * float(i), 0.0105f - 0.0008f * float(i), 0.0026f, kFrost, 12, 6);
    ice.Bar(0.f, 0.0400f, 0.800f, 0.850f, 0.0132f, 0.0132f, kIceDeep, 12);                     // the brake
    for (int i = 0; i < 2; ++i) plain.Box(0.f, 0.0400f, 0.814f + 0.018f * float(i), 0.0136f, 0.0040f, 0.0040f, kBk);
    plain.Bar(0.f, 0.0400f, 0.8502f, 0.8506f, 0.0050f, 0.0050f, kBk, 10);
    // The scope: a big one.
    constexpr float sy = 0.0930f;
    met.Bar(0.f, sy, -0.060f, 0.190f, 0.0124f, 0.0124f, kStD, 16);
    met.Bar(0.f, sy, 0.190f, 0.232f, 0.0124f, 0.0240f, kStD, 16, false, false);
    met.Bar(0.f, sy, 0.232f, 0.300f, 0.0240f, 0.0240f, kSt, 16);
    met.Bar(0.f, sy, 0.296f, 0.303f, 0.0254f, 0.0254f, kAu, 16);
    met.Bar(0.f, sy, -0.096f, -0.060f, 0.0150f, 0.0124f, kStD, 16, true, false);
    met.Bar(0.f, sy, -0.122f, -0.094f, 0.0158f, 0.0158f, kSt, 16);
    ice.Ball(0.f, sy, 0.3000f, 0.0226f, 0.0226f, 0.0050f, kIceDeep, 14, 6);
    ice.Ball(0.0070f, sy + 0.0080f, 0.3048f, 0.0046f, 0.0046f, 0.0012f, 0xFFF2FAFF, 8, 4);
    ice.Ball(0.f, sy, -0.1215f, 0.0134f, 0.0134f, 0.0040f, kFrost, 12, 6);
    met.Bar(0.f, sy + 0.0130f, 0.057f, 0.073f, 0.0064f, 0.0064f, kAu, 10);
    met.RBox(0.f, sy + 0.0180f, 0.065f, 0.0058f, 0.0060f, 0.0058f, 0.0020f, kSt, 0.03f);
    met.RBox(-0.0170f, sy, 0.065f, 0.0060f, 0.0058f, 0.0058f, 0.0020f, kSt, 0.03f);
    for (float rz : { -0.010f, 0.140f }) {
        met.Bar(0.f, sy, rz - 0.008f, rz + 0.008f, 0.0148f, 0.0148f, kAu, 14);
        met.RBox(0.f, 0.0660f, rz, 0.0060f, 0.0140f, 0.0075f, 0.0015f, kStD, 0.03f);
    }
    frost.RBox(0.f, sy + 0.0238f, 0.266f, 0.0100f, 0.0016f, 0.0300f, 0.0014f, kSn, 0.03f);     // rime on the bell
    { Maker mg = k(paint::kMetal, kClip); mg.RBox(0.f, -0.0100f, 0.086f, 0.0095f, 0.0150f, 0.0230f, 0.0030f, kStD); }
    met.RBox(0.f, -0.0060f, 0.275f, 0.0040f, 0.0040f, 0.0060f, 0.0015f, kStD, 0.03f);          // a stud under the front
    Guard(mo, 0.045f, kStD);
    RightArm(fixed, lean);
    LeftArm(fixed, -0.005f, 0.215f, 1, 0.0255f);
    Maker b = k(paint::kMetal, kSlide);                                                        // the bolt's handle, on his side
    b.RBox(-0.0200f, 0.0370f, -0.030f, 0.0080f, 0.0028f, 0.0030f, 0.0014f, kAg, 0.03f);
    b.Ball(-0.0300f, 0.0330f, -0.030f, 0.0072f, 0.0072f, 0.0072f, kAu, 10, 6);
    Flash(mo.parts[2], 4, 0.9f);
    for (Vtx& v : mo.parts[2].v) v.c = v.c == 0xFFFFFFFF ? v.c : v.c == kFlashA ? 0xFFD8F2FF : 0xFF8CCBF0;   // a cold flash
    mo.muzzle[1] = 0.040f; mo.muzzle[2] = 0.860f;
    mo.hold[0] = 0.034f; mo.hold[1] = -0.046f; mo.hold[2] = -0.020f;
    mo.turn = 5.5f; mo.lift = 6.f; mo.back = 0.055f; mo.flash = 0.9f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.040f; mo.clip[2] = 0.086f;
    mo.slideBack = 0.060f; mo.slideTurn = -35.f; mo.slideAxis[0] = 0.f; mo.slideAxis[1] = 0.040f;
    Finish(mo);
    return mo;
}
} // namespace look2
