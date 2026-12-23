// v81, "Festive": the weapons as Christmas things first and weapons second, the opposite of the plain second look
// ("Minimal", view_mesh_look2.inc): round, turned and wound shapes, rich ornament, a drawn dark rim (Model::ink).
// His hands, the mouth, the clip and the parts that move are where the second look has them, so every animation holds.
namespace look3 {
using namespace look2;

// A round rod along a bent line in the weapon's upright plane (x = 0): the line is given by a few points (y, z, how
// thick), rounded off between them, and the rod's corners go round it as they go along it, so bands of two colours wind
// round it as on a candy cane (`red` of every `of` corners are the first colour; the same colour twice: plain).
struct Bend { float y, z, r; };
void Wound(Maker& m, const Bend* in, int count, uint32_t a, uint32_t b, int red = 3, int of = 6, float once = 0.085f, int seg = 24, bool capA = true, bool capB = true) {
    std::vector<Bend> p;
    constexpr int kSub = 6;
    for (int i = 0; i + 1 < count; ++i) {
        const Bend& p0 = in[std::max(0, i - 1)], & p1 = in[i], & p2 = in[i + 1], & p3 = in[std::min(count - 1, i + 2)];
        for (int n = 0; n < kSub; ++n) {
            const float t = float(n) / float(kSub), t2 = t * t, t3 = t2 * t;
            const auto cr = [&](float q0, float q1, float q2, float q3) { return 0.5f * (2.f * q1 + (q2 - q0) * t + (2.f * q0 - 5.f * q1 + 4.f * q2 - q3) * t2 + (3.f * q1 - q0 - 3.f * q2 + q3) * t3); };
            p.push_back({ cr(p0.y, p1.y, p2.y, p3.y), cr(p0.z, p1.z, p2.z, p3.z), p1.r + (p2.r - p1.r) * t });
        }
    }
    p.push_back(in[count - 1]);
    const int n = int(p.size());
    std::vector<float> run(size_t(n), 0.f), ty(size_t(n), 0.f), tz(size_t(n), 0.f);
    for (int i = 1; i < n; ++i) run[size_t(i)] = run[size_t(i - 1)] + std::sqrt((p[i].y - p[i - 1].y) * (p[i].y - p[i - 1].y) + (p[i].z - p[i - 1].z) * (p[i].z - p[i - 1].z));
    for (int i = 0; i < n; ++i) {
        const Bend& u = p[size_t(std::max(0, i - 1))], & v = p[size_t(std::min(n - 1, i + 1))];
        const float dy = v.y - u.y, dz = v.z - u.z, l = std::max(1e-6f, std::sqrt(dy * dy + dz * dz));
        ty[size_t(i)] = dy / l; tz[size_t(i)] = dz / l;
    }
    const float wind = a == b ? 0.f : 2.f * kPi / once;
    const auto corner = [&](int i, int s, float out[3], float nrm[3]) {
        const float th = 2.f * kPi * float(s) / float(seg) + wind * run[size_t(i)], c = std::cos(th), sn = std::sin(th);
        nrm[0] = c; nrm[1] = sn * tz[size_t(i)]; nrm[2] = -sn * ty[size_t(i)];
        out[0] = p[size_t(i)].r * nrm[0]; out[1] = p[size_t(i)].y + p[size_t(i)].r * nrm[1]; out[2] = p[size_t(i)].z + p[size_t(i)].r * nrm[2];
    };
    for (int i = 0; i + 1 < n; ++i)
        for (int s = 0; s < seg; ++s) {
            const uint32_t col = s % of < red ? a : b;
            float q[4][3], nn[4][3];
            corner(i, s, q[0], nn[0]); corner(i, s + 1, q[1], nn[1]); corner(i + 1, s + 1, q[2], nn[2]); corner(i + 1, s, q[3], nn[3]);
            const uint16_t a0 = m.Add(q[0], nn[0], col), a1 = m.Add(q[1], nn[1], col), a2 = m.Add(q[2], nn[2], col), a3 = m.Add(q[3], nn[3], col);
            m.Quad(a0, a1, a2, a3);
        }
    if (capA) m.Ball(0.f, p[0].y, p[0].z, p[0].r, p[0].r, p[0].r, b, 14, 8);
    if (capB) m.Ball(0.f, p[size_t(n - 1)].y, p[size_t(n - 1)].z, p[size_t(n - 1)].r, p[size_t(n - 1)].r, p[size_t(n - 1)].r, b, 14, 8);
}
// A ribbon tied in a bow, lying across the top of something at (y, z).
void Bow(Maker& lac, float y, float z, uint32_t c, uint32_t dark, float size = 1.f) {
    for (float side : { -1.f, 1.f }) {
        // A hollow loop, pinched where the tail passes under the knot.
        Maker loop{lac.part,Mul(lac.at,Mul(Move(side*.016f*size,y+.005f*size,z),
            Mul(RotZ(side*13.f),Scale(1.65f*size,.72f*size,1.40f*size))))};
        loop.Ring(0,0,0,.0082f,.0025f,c,22,7);
        loop.Ring(0,0,-.0023f,.0082f,.00045f,0xffffce7b,22,4);
        lac.Ball(side * 0.0100f * size, y - 0.0030f * size, z - 0.0100f * size, 0.0040f * size, 0.0030f * size, 0.0130f * size, dark, 10, 6);
    }
    lac.Ball(0.f, y + 0.0030f * size, z, 0.0060f * size, 0.0058f * size, 0.0060f * size, dark, 12, 8);
    lac.Star(0,y+.003f*size,z-.006f*size,.0048f*size,.002f*size,5,0xffffefbe,0xffd69a3d);
}

// Silent Night. The threaded barrel stays fixed under the cycling slide.
Model Pistol() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed=mo.parts[0];
    mo.parts[1].id=kSlide;
    mo.ink=true;
    constexpr float lean=-13.f, by=.033f;
    constexpr uint32_t kFoil=0xffbc823a,kFoilL=0xffffd784,kRedD=0xff173c33,kRed=0xff633123,kPaper=0xff995330;
    constexpr uint32_t pine=0xff20634d, dark=0xff102829, ivory=0xffffedd0;
    const Kit k{mo};
    Maker met=k(paint::kMetal), lac=k(paint::kLacquer);
    Maker sl=k(paint::kLacquer,kSlide), sm=k(paint::kMetal,kSlide);
    constexpr uint32_t berry=0xffb52330, garnet=0xff761321;
    sl.RBox(0,by,.028f,.013f,.015f,.087f,.004f,berry);
    sl.RBox(0,.047f,.028f,.009f,.0015f,.083f,.001f,garnet);
    for(float side:{-1.f,1.f}){
        // v101: one cream panel in a gold frame and one big star: seen from where his eye is (it was three specks).
        sl.RBox(side*.0129f,by,.036f,.0007f,.0108f,.0500f,.0006f,kFoilL);
        sl.RBox(side*.0133f,by,.036f,.0007f,.0092f,.0484f,.0006f,ivory);
        for(int j=0;j<3;++j){
            Maker inlay{sm.part,Mul(Move(side*.0142f,by,.008f+.028f*j),RotY(-side*90.f))};
            inlay.Star(0,0,0,j==1?.0100f:.0060f,j==1?.0044f:.0027f,5,0xffd23a34,0xffa81c26,kPi*.5f);
        }
    }
    sm.RBox(0,.020f,.028f,.0132f,.001f,.086f,.0007f,kFoil);
    sm.RBox(0,by,-.059f,.010f,.012f,.001f,.001f,kFoil);
    sl.RBox(0,by,-.060f,.0087f,.0107f,.0007f,.0006f,pine);
    sm.Star(0,by,-.0612f,.0088f,.0038f,5,kFoilL,kFoil,kPi*.5f);
    sm.RBox(.007f,.044f,.054f,.0063f,.0043f,.017f,.002f,dark);
    sm.RBox(.007f,.044f,.054f,.005f,.0045f,.014f,.002f,kFoil);
    sm.RBox(.013f,.036f,.032f,.001f,.002f,.009f,.001f,dark);
    for(float side:{-1.f,1.f}) {
        for(int i=0;i<7;++i) {
            Maker groove{sm.part,Mul(Move(side*.01345f,by,-.049f+.004f*i),RotX(-16))};
            groove.RBox(0,0,0,.00075f,.009f,.001f,.0005f,dark);
        }
        met.RBox(side*.012f,.014f,-.008f,.002f,.003f,.014f,.001f,kFoil);
        sm.RBox(.006f*side,.050f,-.048f,.003f,.003f,.004f,.001f,dark);
        sm.Ball(.006f*side,.051f,-.052f,.0015f,.0015f,.001f,ivory);
        for(int j=0;j<3;++j) {
            Maker line{sm.part,Mul(Move(side*.0132f,by,.086f),RotX(j*60.f))};
            line.RBox(0,0,0,.0004f,.007f,.0006f,.0003f,kFoilL);
        }
    }
    sm.RBox(0,.050f,.104f,.0018f,.003f,.004f,.001f,kFoilL);
    met.Bar(0,by,.074f,.136f,.008f,.008f,dark,24);
    met.Bar(0,by,.119f,.132f,.010f,.012f,kFoil,24);
    lac.Bar(0,by,.131f,.253f,.014f,.014f,kRedD,32);
    for(float z:{.133f,.141f,.237f,.249f})
        met.Ring(0,by,z,.014f,.0011f,kFoilL,32);
    for(int i=0;i<3;++i){   // v101: three broad bands of paper (five thin lines)
        const float z=.150f+i*.027f;
        lac.Bar(0,by,z,z+.017f,.0146f,.0146f,i%2?ivory:berry,32);
        for(float e:{0.f,.017f}) met.Ring(0,by,z+e,.0144f,.0008f,kFoilL,32,6);
    }
    met.Ring(0,by,.253f,.009f,.004f,dark,32);
    met.Bar(0,by,.253f,.2535f,.006f,.006f,0xff090c0b);
    lac.RBox(0.f, 0.0100f, 0.030f, 0.0108f, 0.0092f, 0.0620f, 0.0080f, kRedD, 0.003f);
    lac.RBox(0.f, 0.0125f, -0.039f, 0.0095f, 0.0075f, 0.0220f, 0.0040f, kRedD, 0.003f);        // the tang over his hand
    lac.RBox(0,.006f,-.006f,.010f,.009f,.024f,.006f,kRedD);
    // Closed bow joins the front strap to the dust cover. The trigger pivots under the frame.
    lac.RBox(0,-.011f,.063f,.005f,.015f,.003f,.002f,kRedD);
    lac.RBox(0,-.024f,.036f,.005f,.003f,.029f,.0025f,kRedD);
    met.RBox(0,-.026f,.037f,.0048f,.001f,.026f,.0008f,kFoil);
    Maker trigger{met.part,Mul(Move(0,-.005f,.048f),RotY(90))};
    trigger.Ring(0,0,0,.011f,.0021f,kFoilL,18,8,-69.f,48.f);
    met.RBox(0,0,.037f,.004f,.005f,.004f,.002f,kFoil);
    {
        const M34 at = RotX(lean);
        Maker g = k(paint::kWood, kFixed, at), m = k(paint::kMetal, kFixed, at);
        g.RBox(0.f, -0.052f, 0.f, 0.0120f, 0.0560f, 0.0200f, 0.0105f, kRed, 0.003f);
        m.RBox(0.f, -0.110f, 0.f, 0.0130f, 0.0040f, 0.0212f, 0.0036f, kFoil, 0.003f);           // a gold foot
        for (float side : { -1.f, 1.f }) {
            g.Ball(side * 0.0118f, -0.058f, 0.f, 0.0024f, 0.0330f, 0.0125f, kPaper, 16, 10);       // a cream oval on each cheek
            Maker st{ m.part, Mul(at, Mul(Move(side * 0.0146f, -0.058f, 0.f), RotY(-side * 90.f))) };
            st.Star(0.f, 0.f, 0.f, 0.0100f, 0.0044f, 5, kFoilL, kFoil, kPi * 0.5f);
        }
    }
    // The magazine in the grip: its plate is seen; in a reload all of it.
    { Maker mg = k(paint::kMetal, kClip, RotX(lean)); mg.RBox(0.f, -0.064f, 0.001f, 0.0080f, 0.0520f, 0.0150f, 0.0040f, kAg, 0.004f); mg.RBox(0.f, -0.1175f, 0.002f, 0.0122f, 0.0035f, 0.0205f, 0.0030f, kFoilL, 0.004f); }
    RightArm(fixed, lean);
    LeftArm(fixed, -0.072f, 0.004f, 2);
    Flash(mo.parts[2], 5, .32f);
    mo.muzzle[2]=.258f; mo.muzzle[1]=by; mo.muzzle[0]=0;
    mo.hold[0] = -0.012f; mo.hold[1] = 0.004f; mo.hold[2] = 0.010f;
    mo.turn = 4.f; mo.flash = .35f; mo.lift = 4.f; mo.back = .018f;
    mo.port[0] = 0.014f; mo.port[1] = 0.042f; mo.port[2] = 0.060f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.120f; mo.clip[2] = -0.020f;
    mo.slideBack = 0.040f;
    Finish(mo);
    return mo;
}

Model Knife() { Model mo = MakeSack(true); mo.ink = true; return mo; }

// The Tinsel SMG: a garland reel. A turned green body, a handguard of crimped gold tinsel, a short red bell of a mouth,
// a round drum for a magazine wound with tinsel, a turned stock with candy bands and a big red bow where it joins.
Model Smg() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    mo.ink = true;
    const float lean = -14.f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), plain = k(paint::kPlain);
    static constexpr Maker::Turned kBody[] = { { -0.104f, 0.0110f, kGD, 0.f }, { -0.098f, 0.0150f, kG, 0.f }, { -0.060f, 0.0165f, kG, 0.f }, { 0.040f, 0.0172f, kG, 0.f },
                                               { 0.140f, 0.0165f, kG, 0.f }, { 0.160f, 0.0150f, kGD, 0.f }, { 0.166f, 0.0120f, kGD, 0.f } };
    lac.Lathe(0.f, 0.0340f, kBody, 7, 36);
    lac.RBox(0.f, 0.0140f, 0.040f, 0.0118f, 0.0130f, 0.0900f, 0.0090f, kGD, 0.003f);
    met.RBox(0.f, 0.0020f, 0.030f, 0.0112f, 0.0080f, 0.0520f, 0.0060f, kStD, 0.003f);
    met.RBox(0.f, 0.0020f, 0.104f, 0.0108f, 0.0110f, 0.0170f, 0.0050f, kStD, 0.003f);
    for (float z : { -0.070f, 0.120f }) met.Ring(0.f, 0.0340f, z, 0.0170f, 0.0018f, kAu, 36, 8);
    met.Bar(0.f, 0.0290f, 0.165f, 0.330f, 0.0060f, 0.0060f, kSt, 14);
    {   // the tinsel: ridges of gold, each crimped
        Maker::Turned t[13];
        for (int i = 0; i < 13; ++i) t[i] = { 0.172f + 0.0108f * float(i), i % 2 ? 0.0190f : 0.0152f, i % 2 ? kAu : kAuD, 0.10f };
        met.Lathe(0.f, 0.0270f, t, 13, 80, 16, true, true);
    }
    for (float z : { 0.165f, 0.301f }) lac.Bar(0.f, 0.0270f, z, z + 0.008f, 0.0196f, 0.0196f, kR, 32);
    for(float z:{.171f,.304f,.325f})
        met.Ring(0,.028f,z,z>.31f?.0109f:.0199f,.0012f,kAu,32,6);
    static constexpr Maker::Turned kBell[] = { { 0.309f, 0.0100f, kR, 0.f }, { 0.330f, 0.0104f, kR, 0.f }, { 0.352f, 0.0135f, kR, 0.f }, { 0.368f, 0.0185f, kR, 0.f }, { 0.376f, 0.0202f, kAu, 0.f }, { 0.380f, 0.0198f, kAu, 0.f } };
    lac.Lathe(0.f, 0.0290f, kBell, 6, 36, 0, true, false);
    static constexpr Maker::Turned kMouth[] = { { 0.372f, 0.0170f, kBk, 0.f }, { 0.3725f, 0.0001f, kBk, 0.f } };
    plain.Lathe(0.f, 0.0290f, kMouth, 2, 20, 0, false, false);
    met.RBox(0.f, 0.0470f, 0.352f, 0.0016f, 0.0050f, 0.0016f, 0.0008f, kAu, 0.003f);           // sights: a ring on a post, a bead
    met.Ring(0.f, 0.0590f, 0.352f, 0.0078f, 0.0018f, kAu, 20, 8);
    met.Ball(0.f, 0.0540f, -0.060f, 0.0040f, 0.0050f, 0.0040f, kAu, 10, 8);
    {
        const M34 back = Mul(Move(0.f, 0.0300f, -0.110f), RotX(-4.f));
        Maker st{ lac.part, back };
        static constexpr Maker::Turned kStock[] = { { -0.226f, 0.0140f, kR, 0.f }, { -0.218f, 0.0186f, kR, 0.f }, { -0.204f, 0.0192f, kGD, 0.f }, { -0.100f, 0.0150f, kGD, 0.f }, { -0.010f, 0.0112f, kGD, 0.f }, { 0.014f, 0.0100f, kGD, 0.f } };
        st.Lathe(0.f, -0.004f, kStock, 6, 32);
        for (int j=0; j<5; ++j)
            st.Ring(0,-.004f,-.19f+.016f*float(j),.0188f-.0006f*float(j),.0022f,
                    j%2 ? 0xffffeccc : 0xffefba55,24);
        for (int i = 0; i < 3; ++i) st.Bar(0.f, -0.004f, -0.158f + 0.014f * float(i), -0.146f + 0.014f * float(i), 0.0180f - 0.0006f * float(i), 0.0175f - 0.0006f * float(i), i == 1 ? 0xFFF4F0E8 : kR, 32, false, false);
    }
    Maker ribbon = k(paint::kLacquer, kDetail);
    Bow(ribbon, 0.0520f, -0.098f, kR, kRD, 1.15f);
    Holly(lac, -0.0176f, 0.0340f, 0.030f);
    Guard(mo, 0.045f, kAu);
    GripOf(k, lean, 0.0114f, 0.108f, 0.0195f, paint::kLacquer, kR, kAu);
    {   // the drum: a reel on its side under the well, tinsel round its rim and rings on its faces
        const M34 at = Mul(Move(0.f, -0.0440f, 0.110f), RotY(90.f));
        Maker dm = k(paint::kLacquer, kClip, at), dt = k(paint::kMetal, kClip, at);
        static constexpr Maker::Turned kDrum[] = { { -0.0150f, 0.0290f, kRD, 0.f }, { -0.0128f, 0.0385f, kR, 0.f }, { 0.0128f, 0.0385f, kR, 0.f }, { 0.0150f, 0.0290f, kRD, 0.f } };
        dm.Lathe(0.f, 0.f, kDrum, 4, 44);
        static constexpr Maker::Turned kRim[] = { { -0.0080f, 0.0392f, kAu, 0.05f }, { 0.f, 0.0408f, kAuD, 0.07f }, { 0.0080f, 0.0392f, kAu, 0.05f } };
        dt.Lathe(0.f, 0.f, kRim, 3, 60, 20, false, false);
        for (float face : { -1.f, 1.f }) {
            for (float r : { 0.0120f, 0.0220f }) dt.Ring(0.f, 0.f, face * 0.0152f, r, 0.0016f, kAu, 32, 6);
            dt.Ball(0.f, 0.f, face * 0.0150f, 0.0060f, 0.0060f, 0.0040f, kAu, 12, 8);
        }
        Maker neck = k(paint::kMetal, kClip);
        neck.RBox(0.f, -0.0080f, 0.106f, 0.0085f, 0.0080f, 0.0125f, 0.0040f, kStD, 0.003f);
    }
    RightArm(fixed, lean);
    SmgSupport(fixed,met,lac,kGD,kAu);
    Maker b = k(paint::kMetal, kSlide);                                                        // the cocking knob, on his side
    b.RBox(-0.0120f, 0.0480f, 0.288f, 0.0050f, 0.0022f, 0.0030f, 0.0012f, kAg, 0.03f);
    b.Ball(-0.0190f, 0.0480f, 0.288f, 0.0065f, 0.0065f, 0.0065f, kR, 12, 8);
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

// The Candy Cane Rifle: one thick cane from its crook (the stock's end) over the receiver to the handguard, red and
// white wound all along it; a red receiver under it, a green magazine, the barrel's gold mouth beyond the cane.
Model Rifle() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    mo.ink = true;
    const float lean = -17.f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), plain = k(paint::kPlain);
    lac.RBox(0.f, 0.0200f, 0.070f, 0.0116f, 0.0150f, 0.1350f, 0.0090f, kR, 0.003f);            // the receiver
    met.RBox(0.f, 0.0050f, 0.030f, 0.0105f, 0.0060f, 0.0600f, 0.0050f, kStD, 0.003f);
    for (float side : { -1.f, 1.f }) met.RBox(side * 0.0116f, 0.0130f, 0.070f, 0.0009f, 0.0024f, 0.1150f, 0.0008f, kAu, 0.004f);
    {
        constexpr float cy = -0.052f, cz = -0.300f, R = 0.034f;
        std::vector<Bend> p;
        for (int n = 10; n >= 0; --n) { const float f = 1.30f * kPi * float(n) / 10.f; p.push_back({ cy + R * std::cos(f), cz - R * std::sin(f), 0.0128f }); }   // the crook
        p.push_back({ -0.0020f, -0.220f, 0.0148f });
        p.push_back({ 0.0180f, -0.130f, 0.0150f });
        p.push_back({ 0.0340f, -0.060f, 0.0135f });
        p.push_back({ 0.0400f, -0.020f, 0.0125f });
        p.push_back({ 0.0400f, 0.090f, 0.0125f });
        p.push_back({ 0.0400f, 0.170f, 0.0125f });
        p.push_back({ 0.0300f, 0.215f, 0.0148f });
        p.push_back({ 0.0290f, 0.300f, 0.0150f });
        p.push_back({ 0.0290f, 0.385f, 0.0148f });
        p.push_back({ 0.0320f, 0.420f, 0.0115f });
        p.push_back({ 0.0330f, 0.460f, 0.0085f });
        Wound(lac, p.data(), int(p.size()), kR, 0xFFF6F1E6, 3, 6, 0.090f, 24);
    }
    met.Bar(0.f, 0.0330f, 0.455f, 0.668f, 0.0058f, 0.0054f, kSt, 14);                          // the barrel beyond the cane
    static constexpr Maker::Turned kEnd[] = { { 0.660f, 0.0056f, kAu, 0.f }, { 0.672f, 0.0074f, kAu, 0.f }, { 0.688f, 0.0082f, kAu, 0.f }, { 0.698f, 0.0110f, kAuD, 0.f }, { 0.702f, 0.0108f, kAuD, 0.f } };
    met.Lathe(0.f, 0.0330f, kEnd, 5, 24, 0, true, false);
    plain.Bar(0.f, 0.0330f, 0.6990f, 0.6994f, 0.0062f, 0.0062f, kBk, 12);
    met.RBox(0.f, 0.0470f, 0.606f, 0.0030f, 0.0120f, 0.0050f, 0.0018f, kAu, 0.003f);           // the front sight: a post and a ring
    met.Ring(0.f, 0.0640f, 0.606f, 0.0062f, 0.0016f, kAu, 18, 8);
    met.Ball(0.f, 0.0225f, 0.612f, 0.0068f, 0.0072f, 0.0068f, kAu, 14, 10);                    // a bell under it
    met.Ball(0.f, 0.0150f, 0.612f, 0.0024f, 0.0024f, 0.0024f, kAuD, 8, 6);
    met.Ball(0.f, 0.0560f, 0.150f, 0.0040f, 0.0048f, 0.0040f, kAu, 10, 8);                     // the back sight: a bead
    plain.Box(-0.0118f, 0.0300f, 0.085f, 0.0004f, 0.0030f, 0.0500f, kBk);                      // the slot the handle runs in
    Maker ribbon = k(paint::kLacquer, kDetail);
    Bow(ribbon, 0.0560f, -0.020f, 0xFF1F8A44, 0xFF146030, 1.1f);
    Holly(lac, -0.0124f, 0.0170f, 0.020f);
    Guard(mo, 0.045f, kAu);
    GripOf(k, lean, 0.0114f, 0.104f, 0.0180f, paint::kLacquer, kG, kAu);
    Curved(k, 0.0080f, 0.112f, 0.150f, 6.f, 36.f, 0.0086f, 0.0160f, kG, kAu);
    RightArm(fixed, lean);
    LeftArm(fixed, 0.012f, 0.292f, 1, 0.0235f);
    Maker b = k(paint::kMetal, kSlide);                                                        // the handle, on his side
    b.RBox(-0.0150f, 0.0300f, 0.110f, 0.0055f, 0.0026f, 0.0036f, 0.0012f, kAu, 0.03f);
    b.Ball(-0.0215f, 0.0300f, 0.110f, 0.0055f, 0.0055f, 0.0062f, kAu, 12, 8);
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

// The Chimney Shotgun: the barrel is a brick chimney with a stone cap, a clay pot and snow on it; the receiver is the
// fireplace under its mantel; the pump is a stocking's red leg between two white cuffs, a small stocking hanging from it.
Model Shotgun() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    Part& pump = mo.parts[1];
    pump.id = kSlide;
    mo.ink = true;
    const float lean = -14.f;
    constexpr uint32_t kBrickC = 0xFFB0523A, kStone = 0xFFA8A297, kClay = 0xFFB5603A, kClayD = 0xFF8E4628;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), plain = k(paint::kPlain), brick = k(paint::kBrick), lac = k(paint::kLacquer), fur = k(paint::kFur), wood = k(paint::kWood);
    brick.RBox(0.f, 0.0280f, 0.060f, 0.0122f, 0.0210f, 0.1150f, 0.0050f, kBrickC, 0.004f);     // the fireplace
    met.RBox(0.f, 0.0505f, 0.060f, 0.0140f, 0.0032f, 0.1200f, 0.0026f, kStone, 0.004f);        // its mantel
    plain.Box(0.f, 0.0062f, 0.090f, 0.0080f, 0.0006f, 0.0400f, kBk);
    plain.Box(0.0124f, 0.0340f, 0.085f, 0.0004f, 0.0060f, 0.0260f, kBk);
    for (float side : { -1.f, 1.f }) met.RBox(side * 0.0122f, 0.0125f, 0.060f, 0.0009f, 0.0024f, 0.1060f, 0.0008f, kAu, 0.004f);
    met.RBox(-0.0128f, 0.0285f, 0.012f, 0.0006f, 0.0075f, 0.0220f, 0.0005f, kStD, 0.03f);      // three spare shells in a holder
    for (int n = 0; n < 3; ++n) {
        const float z = -0.002f + 0.014f * float(n);
        lac.Ball(-0.0156f, 0.0270f, z, 0.0040f, 0.0100f, 0.0040f, kR, 12, 8);
        met.Ball(-0.0156f, 0.0365f, z, 0.0042f, 0.0026f, 0.0042f, kAu, 12, 6);
    }
    Holly(lac, -0.0130f, 0.0330f, 0.125f);
    brick.RBox(0.f, 0.0490f, 0.420f, 0.0118f, 0.0108f, 0.2450f, 0.0030f, kBrickC, 0.004f);     // the chimney
    met.RBox(0.f, 0.0490f, 0.668f, 0.0152f, 0.0140f, 0.0050f, 0.0022f, kStone, 0.003f);        // its cap
    static constexpr Maker::Turned kPot[] = { { 0.672f, 0.0088f, kClayD, 0.f }, { 0.678f, 0.0080f, kClay, 0.f }, { 0.694f, 0.0086f, kClay, 0.f }, { 0.698f, 0.0102f, kClay, 0.f }, { 0.702f, 0.0100f, kClayD, 0.f } };
    lac.Lathe(0.f, 0.0490f, kPot, 5, 24, 0, false, false);
    plain.Bar(0.f, 0.0490f, 0.6990f, 0.6994f, 0.0072f, 0.0072f, kBk, 14);
    fur.RBox(0.f, 0.0606f, 0.420f, 0.0085f, 0.0020f, 0.2300f, 0.0018f, kSn, 0.006f);           // snow along its top
    fur.Ball(0.f, 0.0640f, 0.668f, 0.0125f, 0.0045f, 0.0062f, kSn, 14, 8);
    fur.Ball(0.f, 0.0548f, 0.060f, 0.0105f, 0.0036f, 0.0900f, kSn, 16, 8);                     // ... and on the mantel
    met.Bar(0.f, 0.0210f, 0.175f, 0.604f, 0.0080f, 0.0080f, kSt, 16);                          // the tube under it
    met.Bar(0.f, 0.0210f, 0.604f, 0.616f, 0.0092f, 0.0078f, kAu, 16);
    met.RBox(0.f, 0.0310f, 0.586f, 0.0040f, 0.0130f, 0.0055f, 0.0018f, kStD, 0.003f);
    met.Ball(0.f, 0.0660f, 0.640f, 0.0022f, 0.0030f, 0.0022f, kAu, 8, 6);                      // sights: a bead, a ring
    met.RBox(0.f, 0.0560f, -0.020f, 0.0040f, 0.0030f, 0.0060f, 0.0012f, kStD, 0.03f);
    met.Ring(0.f, 0.0640f, -0.020f, 0.0058f, 0.0016f, kAu, 16, 8);
    {
        const M34 back = Mul(Move(0.f, 0.0260f, -0.052f), RotX(-8.f));
        Maker st = k(paint::kWood, kFixed, back), band = k(paint::kLacquer, kFixed, back), bp = k(paint::kMetal, kFixed, back);
        st.RBox(0.f, -0.006f, -0.135f, 0.0112f, 0.0220f, 0.1350f, 0.0100f, kW, 0.004f);
        st.RBox(0.f, -0.016f, -0.215f, 0.0112f, 0.0300f, 0.0550f, 0.0100f, kW, 0.004f);
        for (int j=0; j<3; ++j) {
            const float z = -.045f-.052f*float(j);
            band.RBox(0,-.006f,z,.0122f,.023f,.004f,.003f,0xff246349);
            bp.Ball(-.012f,-.004f,z,.002f,.003f,.003f,0xffffcc61);
        }
        bp.RBox(0.f, -0.016f, -0.273f, 0.0118f, 0.0320f, 0.0040f, 0.0030f, kStD, 0.004f);
        band.RBox(0.f, -0.006f, -0.088f, 0.0127f, 0.0234f, 0.0062f, 0.0020f, kR, 0.003f);
        band.RBox(0.f, -0.006f, -0.100f, 0.0127f, 0.0234f, 0.0062f, 0.0020f, 0xFFF4F0E8, 0.003f);
        band.RBox(0.f, -0.006f, -0.112f, 0.0127f, 0.0234f, 0.0062f, 0.0020f, kR, 0.003f);
    }
    Guard(mo, 0.045f, kAu);
    GripOf(k, lean, 0.0114f, 0.106f, 0.0190f, paint::kWood, kWD, kAu);
    RightArm(fixed, lean);
    {   // the pump: a stocking's leg, with a small stocking hanging from its front
        Maker pl = k(paint::kLacquer, kSlide), pf = k(paint::kFur, kSlide), pm = k(paint::kMetal, kSlide);
        static constexpr Maker::Turned kLeg[] = { { 0.372f, 0.0140f, kRD, 0.f }, { 0.380f, 0.0152f, kR, 0.f }, { 0.480f, 0.0152f, kR, 0.f }, { 0.488f, 0.0140f, kRD, 0.f } };
        pl.Lathe(0.f, 0.0210f, kLeg, 4, 32, 0, false, false);
        for (float z : { 0.360f, 0.484f }) { const Maker::Turned cuff[] = { { z, 0.0130f, kSn, 0.04f }, { z + 0.004f, 0.0172f, kSn, 0.05f }, { z + 0.012f, 0.0172f, kSn, 0.05f }, { z + 0.016f, 0.0130f, kSn, 0.04f } }; pf.Lathe(0.f, 0.0210f, cuff, 4, 36, 9); }
        for (float side : { -1.f, 1.f }) pm.RBox(side * 0.0092f, 0.0210f, 0.270f, 0.0012f, 0.0035f, 0.0920f, 0.0008f, kAg, 0.03f);
        Maker sock = k(paint::kLacquer,kDetail);
        sock.Ball(0.f, -0.0130f, 0.5080f, 0.0070f, 0.0150f, 0.0070f, kR, 14, 10);                 // the small stocking: leg, foot, cuff, toe
        sock.Ball(0.f, -0.0270f, 0.5140f, 0.0068f, 0.0062f, 0.0125f, kR, 14, 10);
        pf.Ball(0.f, 0.0010f, 0.5080f, 0.0086f, 0.0044f, 0.0086f, kSn, 12, 8);
        k(paint::kFur,kDetail).Ball(0.f, -0.0270f, 0.5250f, 0.0050f, 0.0048f, 0.0048f, kSn, 10, 8);
    }
    LeftArm(pump, 0.004f, 0.430f);
    Flash(mo.parts[2], 8, 1.7f);
    mo.muzzle[1] = 0.049f; mo.muzzle[2] = 0.704f;
    mo.hold[0] = 0.020f; mo.hold[1] = -0.040f; mo.hold[2] = 0.040f;
    mo.turn = 7.f; mo.flash = 1.7f; mo.lift = 9.f; mo.back = 0.060f;
    mo.port[0] = 0.014f; mo.port[1] = 0.036f; mo.port[2] = 0.085f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.012f; mo.clip[2] = 0.095f;
    mo.slideBack = 0.085f;
    Finish(mo);
    return mo;
}

// Icicle Rifle. A walnut toy with a midnight-blue spyglass and one cut-ice point.
// Keep the stock, bolt and both lens seats in the same coordinate system.
Model Icicle() {
    Model mo;
    mo.parts.reserve(32);
    mo.parts.resize(3);
    mo.parts[1].id = kSlide;
    mo.ink = true;
    const Kit k{mo};
    Maker brass=k(paint::kMetal), enamel=k(paint::kLacquer), wood=k(paint::kWood), ice=k(paint::kIce);
    constexpr uint32_t walnut=0xff98502a, dark=0xff542821, berry=0xffa8212a, red=0xffd93a30,
        ink=0xff14223f, blue=0xff244b84, azure=0xff366a9a, honey=0xffbe7429,
        gold=0xffffc253, light=0xffffe497, pearl=0xfffff2cc;
    constexpr float bore=.043f, eye=.093f, lean=-9.f;

    // Continuous bevelled sections. The comb slopes into the wrist and leaves a
    // channel along the top for the bolt throughout its entire stroke.
    struct Section { float z, bottom, top, half; };
    constexpr Section stock[]={
        {-.348f,-.077f,.024f,.017f}, {-.334f,-.078f,.027f,.020f},
        {-.257f,-.060f,.029f,.020f}, {-.174f,-.040f,.028f,.019f},
        {-.126f,-.020f,.025f,.017f}, {-.081f,-.009f,.023f,.016f},
        {-.042f,-.010f,.024f,.016f}, {-.014f,-.015f,.027f,.017f},
        { .031f,-.007f,.030f,.018f}, { .116f,-.008f,.030f,.018f},
        { .175f,-.006f,.029f,.017f}, { .265f,-.004f,.028f,.017f},
        { .294f, .002f,.028f,.015f}, { .302f, .009f,.026f,.012f}
    };
    constexpr int edges=16;
    const auto corner=[](const Section& s,int i,float p[3],float n[3]) {
        const float a=i*2.f*kPi/edges, x=std::cos(a), y=std::sin(a);
        const float h=(s.top-s.bottom)*.5f;
        p[0]=s.half*std::copysign(std::sqrt(std::abs(x)),x);
        p[1]=s.bottom+h*(1.f+std::copysign(std::sqrt(std::abs(y)),y));
        p[2]=s.z;
        n[0]=std::copysign(std::pow(std::abs(x),1.5f),x)/s.half;
        n[1]=std::copysign(std::pow(std::abs(y),1.5f),y)/h;
    };
    for (int j=1;j<int(std::size(stock));++j) {
        const Section& a=stock[j-1]; const Section& b=stock[j];
        for (int i=0;i<edges;++i) {
            uint16_t q[4];
            for (int m=0;m<4;++m) {
                float p[3],n[3]{},other[3],unused[3];
                const int side=(i+(m==1 || m==2))%edges;
                corner(m<2?a:b,side,p,n);
                corner(m<2?b:a,side,other,unused);
                n[2]=((p[0]-other[0])*n[0]+(p[1]-other[1])*n[1])/(other[2]-p[2]);
                q[m]=wood.Add(p,n,i>=10 && i<=13?dark:walnut);
            }
            wood.Quad(q[0],q[1],q[2],q[3]);
        }
    }
    for(int end:{0,int(std::size(stock))-1}) {
        const auto& s=stock[end];
        const float centre[]={0,(s.top+s.bottom)*.5f,s.z}, n[]={0,0,end?1.f:-1.f};
        const auto mid=wood.Add(centre,n,walnut);
        for(int i=0;i<edges;++i) {
            float p[3],q[3],unused[3];
            corner(s,i,p,unused);
            corner(s,(i+1)%edges,q,unused);
            wood.Tri(mid,wood.Add(p,n,walnut),wood.Add(q,n,walnut));
        }
    }
    // Capped heel and nose. Keep the gold piping on the wood, clear of the mittens.
    enamel.RBox(0,-.026f,-.349f,.019f,.052f,.007f,.006f,berry);
    brass.RBox(0,-.026f,-.344f,.0198f,.0526f,.002f,.0018f,gold);
    brass.RBox(0,.013f,.301f,.013f,.0118f,.003f,.0025f,gold);
    for (float side : {-1.f,1.f}) {
        for(int j=1;j<int(std::size(stock));++j) {
            const auto& a=stock[j-1]; const auto& b=stock[j];
            const float y0=.68f*a.top+.32f*a.bottom, y1=.68f*b.top+.32f*b.bottom;
            const float length=b.z-a.z;
            Maker line{brass.part,Mul(Move(side*a.half*.993f,y0,a.z),
                Mul(RotY(std::atan2(side*(b.half-a.half),length)/kRad),RotX(std::atan2(y1-y0,length)/kRad)))};
            line.Bar(0,0,-.0006f,std::hypot(length,y1-y0)+.0006f,.0012f,.0012f,light,8,false,false);
        }
        // Matching painted panels, with the same four-point stars as the night sky.
        for (int panel=0;panel<2;++panel) {
            float x=side*(panel?.0176f:.0195f), y=panel?.008f:-.017f, z=panel?.079f:-.273f;
            Maker plate{enamel.part,Mul(Move(x,y,z),RotY(-90.f*side))};
            plate.RBox(0,0,0,.038f,.009f,.0016f,.0015f,berry);
            for(int i=-2;i<=2;++i)
                plate.Star(i*.014f,0,-.00185f,i==0?.0072f:.0042f,i==0?.0029f:.0016f,4,pearl,gold);
        }
    }
    GripOf(k,lean,.0128f,.101f,.018f,paint::kWood,dark,gold);
    // Both ends of the guard meet the underside of the stock.
    Maker guard{brass.part,Mul(Move(0,-.005f,.041f),RotY(90))};
    guard.Ring(0,0,0,.021f,.003f,gold,28,8,175,365);
    guard.Ring(-.004f,0,0,.012f,.0022f,honey,16,7,253,370);
    Maker clip=k(paint::kLacquer,kClip), foot=k(paint::kMetal,kClip);
    clip.RBox(0,-.017f,.092f,.011f,.019f,.025f,.004f,blue);
    foot.RBox(0,-.035f,.092f,.0118f,.0028f,.0256f,.0023f,gold);
    for(float side : {-1.f,1.f}) for(int i=-1;i<=1;++i)
        foot.RBox(side*.011f,-.020f,.092f+i*.011f,.0008f,.008f,.0013f,.0007f,honey);

    // The bolt sleeve ends ahead of the handle. The moving shaft stays inside
    // its guide even when fully open, and the handle clears the rear scope foot.
    brass.Bar(0,bore,-.016f,.273f,.016f,.0158f,ink,32);
    for(float z:{-.012f,.178f,.269f}) {
        brass.Bar(0,bore,z-.003f,z+.003f,.0168f,.0168f,honey,32);
        brass.Ring(0,bore,z,.0167f,.0011f,light,32,6);
    }
    Maker bolt=k(paint::kMetal,kSlide), knob=k(paint::kLacquer,kSlide);
    bolt.Bar(0,bore,-.058f,.063f,.0126f,.0126f,0xff94b7cb,28);
    bolt.Bar(0,bore,-.063f,-.051f,.0136f,.0136f,blue,28);
    bolt.Ring(0,bore,-.062f,.0128f,.0016f,gold,28);
    bolt.Star(0,bore,-.0634f,.009f,.0038f,6,pearl,gold);
    Maker stem{bolt.part,Mul(Move(0,bore,-.039f),Mul(RotZ(12.f),RotY(-90.f)))};
    stem.Bar(0,0,.009f,.033f,.0055f,.0037f,gold,16);
    stem.Bar(0,0,.025f,.032f,.005f,.006f,honey,16);
    knob.Ball(-.0352f,bore-.0075f,-.039f,.010f,.010f,.010f,red,20,12);
    bolt.Ring(-.0352f,bore-.0075f,-.039f,.0099f,.0011f,gold,20,6);

    // One tapered crystal. Long, flat facets carry the light all the way to
    // the point. A fluted ferrule seats its wide end in the wooden forearm.
    constexpr Maker::Turned socket[]={{.265f,.016f,honey,0},{.274f,.018f,gold,0},
        {.280f,.018f,berry,0},{.298f,.018f,honey,.025f},{.302f,.0187f,light,.04f},
        {.310f,.0168f,gold,.065f},{.336f,.0145f,gold,.08f}};
    brass.Lathe(0,bore,socket,int(std::size(socket)),40,10);
    constexpr float tip=.794f;
    constexpr uint32_t facet[]={0xff81bee2,0xffc3eeff,0xffe8faff,0xff83bfeb,0xffacdffa,
                                 0xff70acda,0xff4284b2,0xff6baada,0xff488bbe,0xff94cff5};
    constexpr float cuts[][2]={{.330f,.0132f},{.357f,.0148f},{.382f,.0139f},
        {.514f,.0119f},{.633f,.0094f},{.728f,.0057f},{tip,0}};
    for(int j=1;j<int(std::size(cuts));++j) for(int i=0;i<10;++i) {
        const float a=(i+.5f)*kPi/5;
        const float n[]={std::cos(a),std::sin(a),(cuts[j-1][1]-cuts[j][1])/(cuts[j][0]-cuts[j-1][0])};
        uint16_t q[4];
        for(int m=0;m<4;++m) {
            const auto& c=cuts[m<2?j-1:j];
            const float angle=((i+(m==1 || m==2))%10)*kPi/5;
            const float p[]={c[1]*std::cos(angle),bore+c[1]*std::sin(angle),c[0]};
            q[m]=ice.Add(p,n,c[1]==0?kSn:facet[i]);
        }
        ice.Tri(q[0],q[1],q[2]);
        if(cuts[j][1]>0) ice.Tri(q[0],q[2],q[3]);
    }

    // The spyglass, with two saddles fitted to the tube and a pair of enamel
    // adjustment wheels. The lens seats are open at both ends of the profile.
    constexpr Maker::Turned tube[]={
        {-.112f,.0215f,ink,0},{-.109f,.023f,blue,0},{-.088f,.023f,blue,0},
        {-.078f,.022f,azure,0},{-.056f,.016f,blue,0},{-.046f,.015f,blue,0},
        {.155f,.015f,blue,0},{.168f,.016f,azure,0},{.202f,.025f,blue,0},
        {.215f,.026f,blue,0},{.249f,.026f,ink,0},{.252f,.024f,ink,0}};
    enamel.Lathe(0,eye,tube,int(std::size(tube)),40,0,false,false);
    for(float z:{.009f,.144f}) {
        brass.RBox(0,.068f,z,.008f,.012f,.008f,.003f,honey);
        brass.RBox(0,.058f,z,.010f,.003f,.011f,.002f,gold);
        brass.Bar(0,eye,z-.008f,z+.008f,.0174f,.0174f,honey,32);
        for(float dz:{-.006f,.006f}) brass.Ring(0,eye,z+dz,.0174f,.0013f,light,32,6);
        for(float side:{-1.f,1.f}) brass.Ball(side*.008f,.067f,z,.0015f,.003f,.003f,light,10,6);
    }
    for(float z:{-.044f,.164f}) brass.Ring(0,eye,z,.0157f,.0017f,gold,32);
    for(float z:{-.096f,.230f}) {
        const float r=z<0?.023f:.026f;
        enamel.Bar(0,eye,z-.009f,z+.009f,r+.0006f,r+.0006f,berry,40);
        for(float dz:{-.010f,.010f}) brass.Ring(0,eye,z+dz,r+.00055f,.00145f,gold,40,8);
        for(int j=0;j<12;++j) {
            Maker motif{brass.part,Mul(Move(0,eye,z),Mul(RotZ(30.f*j),RotX(-90)))};
            motif.Star(0,0,-r-.00085f,.0067f,.0024f,4,pearl,light);
        }
    }
    for(int j=0;j<2;++j) {
        const auto axes=Mul(Move(0,eye,.074f),j?RotY(-90):RotX(90));
        Maker dial{brass.part,axes}, cap{enamel.part,axes};
        dial.Bar(0,0,.010f,.019f,.010f,.010f,honey,24);
        constexpr Maker::Turned rim[]={{.017f,.010f,gold,0},{.018f,.012f,gold,.055f},
            {.024f,.012f,light,.055f},{.025f,.010f,gold,0}};
        dial.Lathe(0,0,rim,4,40,10,false,true);
        cap.Bar(0,0,.0248f,.0258f,.0091f,.0091f,berry,24);
        Maker face{brass.part,Mul(axes,RotY(180))};
        face.Star(0,0,-.0261f,.0076f,.0033f,6,pearl,light);
    }
    // Shallow convex glass, dark at the edge, with a painted crescent reflection.
    // Shape and colours belong to the lens itself so nothing can drift outside it.
    for(float end : {-1.f,1.f}) {
        const float r=end<0?.019f:.0215f, z=end<0?-.112f:.252f;
        brass.Ring(0,eye,z,r+.002f,.0028f,gold,48,8);
        enamel.Ring(0,eye,z+end*.0006f,r,.0012f,ink,48,6);
        constexpr int sectors=48, bands=10;
        for(int j=0;j<=bands;++j) for(int i=0;i<sectors;++i) {
            const float a=2*kPi*i/sectors, d=float(j)/bands, x=d*std::cos(a), y=d*std::sin(a);
            const float p[]={r*x,eye+r*y,z+end*(.00045f+.0029f*(1.f-d*d))};
            const float n[]={.30f*x,.30f*y,end};
            const float sky=(1.f-y)*.5f*(1.f-.88f*std::pow(d,6.f));
            const float crescent=std::exp(-135.f*(d-.73f)*(d-.73f)-3.f*((x+.46f)*(x+.46f)+(y-.55f)*(y-.55f)));
            const auto byte=[](float v){return uint32_t(std::clamp(v,0.f,255.f));};
            const uint32_t col=0xff000000u | (byte(10+38*sky+180*crescent)<<16) |
                (byte(24+137*sky+202*crescent)<<8) | byte(62+155*sky+186*crescent);
            enamel.Add(p,n,col);
        }
        const uint16_t base=uint16_t(enamel.part.v.size()-(bands+1)*sectors);
        for(int j=1;j<=bands;++j) for(int i=0;i<sectors;++i) {
            const uint16_t u=uint16_t(base+j*sectors+i), v=uint16_t(base+j*sectors+(i+1)%sectors);
            if(j>1) enamel.Tri(u-sectors,v-sectors,v);
            enamel.Tri(u-sectors,v,u);
        }
    }

    RightArm(mo.parts[0],lean);
    LeftArm(mo.parts[0],-.010f,.214f,1,.024f,-28.f,29.f);
    Flash(mo.parts[2],4,.82f);
    for (Vtx& v:mo.parts[2].v) v.c=v.c==0xffffffff?v.c:v.c==kFlashA?0xffe1f8ff:0xff8ccbf0;
    mo.muzzle[1]=bore; mo.muzzle[2]=tip;
    mo.hold[0]=.007f; mo.hold[1]=-.045f; mo.hold[2]=-.006f;
    mo.turn=5.f; mo.lift=5.f; mo.back=.047f; mo.flash=.82f;
    mo.clip[1]=-.042f; mo.clip[2]=.092f;
    mo.slideBack=.055f; mo.slideTurn=-40.f; mo.slideAxis[1]=bore;
    Finish(mo);
    return mo;
}

// The same cut and colours appear on the breech, in Santa's hand and in flight.
namespace launcher {
constexpr float axis=.041f;
constexpr uint32_t gold=0xffffc351, honey=0xffbf7128, light=0xffffe59e, ivory=0xfffff4df,
    pine=0xff106354, green=0xff0a3536, ruby=0xffe22832, berry=0xffa3192b,
    ink=0xff112342, blue=0xff264a94, sky=0xff57cbea, walnut=0xff8f4826;

// A pressed, double-sided tree topper. The ridges meet at the centre of each
// face and a narrow darker wall joins the two outlines.
void Topper(Maker metal, Maker enamel, float radius) {
    float outline[10][3];
    for(int i=0;i<10;++i) {
        const float a=kPi*(.5f+.2f*i), r=(i%2?.455f:1.f)*radius;
        outline[i][0]=r*std::cos(a);
        outline[i][1]=r*std::sin(a);
        outline[i][2]=radius*(i%2?.10f:.032f);
    }
    Maker facets{metal.part,Mul(metal.at,RotY(90))};
    facets.Sheet(outline,10,0,0,.31f*radius,gold,honey);
    for(float side:{-1.f,1.f}) {
        metal.Ring(0,0,side*.245f*radius,.184f*radius,.037f*radius,light,16,5);
        enamel.Ball(0,0,side*.249f*radius,.158f*radius,.158f*radius,.112f*radius,sky,14,8);
    }
}

void Ornament(Maker metal, Maker enamel, float r) {
    enamel.Ball(0,0,0,r,r,r,ruby,24,16);
    Maker crown{metal.part,Mul(metal.at,RotX(90))};
    crown.Bar(0,0,.935f*r,1.145f*r,.30f*r,.22f*r,gold,16);
    crown.Ring(0,0,.985f*r,.266f*r,.042f*r,light,16,5);
    metal.Ring(0,1.27f*r,0,.165f*r,.047f*r,gold,16,6);
    // Gilt equator with a row of ivory diamonds pressed into the red glass.
    for(float y:{-.19f,.19f}) crown.Ring(0,0,y*r,.978f*r,.026f*r,gold,24,5);
    for(int i=0;i<10;++i) {
        Maker mark{enamel.part,Mul(enamel.at,RotY(i*36.f))};
        mark.Star(0,0,-1.004f*r,.147f*r,.066f*r,4,ivory,light);
    }
}

// Rolled brass lips with a dark shoulder either side of the highlight.
void Collar(Maker metal,float z,float r,float half) {
    const Maker::Turned p[]={
        {z-half,r-.002f,honey,0},{z-half*.8f,r+.001f,gold,0},
        {z-half*.49f,r+.002f,light,0},{z-half*.28f,r+.0022f,gold,0},
        {z+half*.64f,r+.002f,honey,0},{z+half,r-.002f,honey,0}};
    metal.Lathe(0,axis,p,int(std::size(p)),40,0,false,false);
}

void Inlay(Maker metal,float z,float r,int count,float size) {
    for(int i=0;i<count;++i) {
        const auto frame=Mul(Move(0,axis,z),Mul(RotZ(i*360.f/count),RotX(-90)));
        Maker star{metal.part,frame};
        star.Star(0,0,-r-.0003f,size,size*.42f,4,ivory,gold);
        for(float side:{-1.f,1.f})
            star.Ball(0,side*size*1.65f,-r,.0016f,.0022f,.0012f,light,8,4);
    }
}

Model Make(bool star) {
    Model mo;
    mo.parts.reserve(24);
    mo.parts.resize(1);
    mo.ink=true;
    const Kit k{mo};
    Maker metal=k(paint::kMetal), coat=k(paint::kLacquer), wood=k(paint::kWood);
    Maker wheel=k(paint::kMetal,kTrim), jewels=k(paint::kLacquer,kTrim);
    constexpr float lean=-15.f;
    const uint32_t base=star?ink:green, body=star?blue:pine, band=star?blue:berry;
    // Walnut saddle connects the grip, guard and both halves of the receiver.
    wood.RBox(0,.007f,.027f,.019f,.015f,.093f,.009f,walnut);
    for(float side:{-1.f,1.f})
        metal.Bar(side*.0188f,.002f,-.058f,.110f,.0013f,.0013f,gold,10);
    GripOf(k,lean,.014f,.105f,.020f,paint::kWood,walnut,gold);
    Guard(mo,.044f,gold);
    const Maker::Turned receiver[]={
        {-.101f,.029f,base,0},{-.096f,.035f,base,0},{-.084f,.037f,band,0},
        {-.045f,.037f,base,0},{-.032f,.038f,body,0},{.049f,.038f,body,0},
        {.068f,.041f,base,0},{.082f,.041f,base,0}};
    coat.Lathe(0,axis,receiver,int(std::size(receiver)),48);
    Collar(metal,-.084f,.037f,.005f);
    Collar(metal,-.044f,.037f,.005f);
    Inlay(metal,-.064f,.037f,12,.0069f);
    Collar(metal,.069f,.041f,.009f);
    // The bezel and dial share an axle. Leave the centre clear of the grip.
    metal.Bar(0,axis,-.106f,-.097f,.032f,.033f,honey,40);
    metal.Ring(0,axis,-.104f,.031f,.0036f,gold,40,8);
    coat.Bar(0,axis,-.107f,-.104f,.028f,.028f,base,40);
    metal.Ring(0,axis,-.107f,.0267f,.001f,light,40,6);

    if(star) {
        wheel.at=jewels.at=Move(0,axis,-.110f);
        Topper(wheel,jewels,.025f);
        // A short gold constellation follows the curve of each blue cheek.
        for(float side:{-1.f,1.f}) {
            const float angle[]={27,45,33,57,49};
            const auto map=[&](float degrees,float z) {
                return Mul(Move(0,axis,z),Mul(RotZ(degrees*side),RotX(-90)));
            };
            for(int j=0;j<5;++j) {
                const float z=-.020f+.014f*j;
                Maker node{metal.part,map(angle[j],z)};
                node.Star(0,0,-.0386f,j==2?.006f:.0036f,.0015f,4,ivory,light);
                if(j==0) continue;
                // Narrow strips sit flush with uniform width on the curved cheek.
                constexpr float radius=.03835f, halfWidth=.00065f, dz=.014f;
                const float dAngle=(angle[j]-angle[j-1])*side*kRad;
                const float tx=-radius*dAngle, len=std::hypot(tx,dz);
                const float px=dz/len*halfWidth, py=-tx/len*halfWidth;
                uint16_t prev[2]{};
                for(int step=0;step<=5;++step) {
                    const float u=step*.2f;
                    Maker pen{metal.part,map(angle[j-1]+u*(angle[j]-angle[j-1]),z-dz*(1-u))};
                    const float normal[]={0,0,-1};
                    uint16_t row[2];
                    for(int edge=0;edge<2;++edge) {
                        const float s=edge?1.f:-1.f;
                        const float p[]={s*px,s*py,-radius};
                        row[edge]=pen.Add(p,normal,gold);
                    }
                    if(step) pen.Quad(prev[0],prev[1],row[1],row[0]);
                    prev[0]=row[0]; prev[1]=row[1];
                }
            }
        }
        // Indexed hour marks on the stationary bezel.
        for(int j=0;j<12;++j) {
            Maker tick{metal.part,Mul(Move(0,axis,-.107f),RotZ(30.f*j))};
            tick.RBox(0,.025f,0,.00075f,.00155f,.00065f,.00045f,light);
        }
        // A midnight telescope with one rotating fluted sleeve and a flared bell.
        coat.Bar(0,axis,.077f,.225f,.036f,.036f,ink,40);
        const Maker::Turned sleeve[]={
            {.081f,.036f,honey,0},{.092f,.040f,blue,.042f},
            {.179f,.040f,blue,.042f},{.190f,.036f,honey,0}};
        jewels.at=M34{};
        jewels.Lathe(0,axis,sleeve,4,60,10,false,false);
        wheel.at=M34{};
        for(int j=0;j<10;++j) {
            Maker rib{wheel.part,Mul(Move(0,axis,0),RotZ(36.f*j))};
            rib.Bar(.0412f,0,.091f,.180f,.0012f,.0012f,gold,8);
        }
        Collar(metal,.086f,.041f,.008f);
        Collar(metal,.186f,.041f,.008f);
        const Maker::Turned tube[]={
            {.192f,.037f,ink,0},{.218f,.034f,blue,0},{.307f,.034f,ink,0},
            {.324f,.040f,ink,0},{.388f,.040f,blue,0},{.421f,.044f,blue,0}};
        coat.Lathe(0,axis,tube,6,44,0,false,false);
        Collar(metal,.217f,.034f,.005f);
        Collar(metal,.311f,.036f,.006f);
        Collar(metal,.326f,.040f,.006f);
        Inlay(metal,.355f,.040f,10,.010f);
        Collar(metal,.385f,.040f,.005f);
        const Maker::Turned bell[]={
            {.411f,.042f,honey,0},{.418f,.045f,gold,.022f},{.440f,.052f,gold,.095f},
            {.447f,.056f,light,.125f},{.451f,.056f,gold,.125f},{.454f,.052f,honey,.121f}};
        metal.Lathe(0,axis,bell,6,60,5,false,false);
        // Return the lip into the throat, so the muzzle is open from any angle.
        const Maker::Turned inside[]={{.412f,.036f,ink,0},{.450f,.044f,honey,.105f},{.454f,.052f,honey,.121f}};
        metal.Lathe(0,axis,inside,3,60,5,true,false);
        mo.muzzle[2]=.454f;
    } else {
        // A garnet dome under the cap and bow. Six ornaments sit between the
        // end plates of a revolving drum, each held by two small brass cups.
        Maker dome{coat.part,Move(0,axis,-.106f)};
        dome.Ball(0,0,0,.019f,.019f,.015f,ruby,28,16);
        Maker cap{metal.part,Mul(Move(0,axis,-.110f),RotX(90))};
        cap.Bar(0,0,.016f,.022f,.006f,.0045f,gold,16);
        metal.Ring(0,axis+.024f,-.110f,.0032f,.0009f,light,16,6);
        metal.Bar(0,axis,.078f,.204f,.021f,.021f,green,32);
        for(float z:{.086f,.193f}) {
            coat.Bar(0,axis,z-.009f,z+.009f,.045f,.045f,berry,40);
            Collar(metal,z,.045f,.007f);
        }
        for(int j=0;j<6;++j) {
            const M34 frame=Mul(Move(0,axis,.1395f),RotZ(j*60.f));
            Maker cup{wheel.part,frame}, gem{jewels.part,frame};
            cup.Bar(0,.033f,-.046f,.046f,.008f,.008f,honey,12);
            for(float side:{-1.f,1.f})
                cup.Ring(0,.033f,side*.019f,.010f,.0025f,gold,16,5);
            gem.Ball(0,.033f,0,.0153f,.0153f,.024f,j%2?pine:ruby,18,12);
            cup.Ring(0,.033f,0,.0153f,.00115f,light,18,5);
        }
        const Maker::Turned barrel[]={
            {.201f,.040f,green,0},{.224f,.034f,pine,0},{.313f,.034f,berry,0},
            {.330f,.039f,berry,0},{.384f,.039f,green,0},{.409f,.041f,green,0}};
        coat.Lathe(0,axis,barrel,6,40,0,false,false);
        Collar(metal,.226f,.034f,.005f);
        Collar(metal,.312f,.034f,.005f);
        Collar(metal,.331f,.039f,.005f);
        Inlay(metal,.357f,.039f,10,.009f);
        Collar(metal,.383f,.039f,.005f);
        metal.Bar(0,axis,.402f,.420f,.041f,.042f,gold,40,false,false);
        metal.Ring(0,axis,.420f,.038f,.004f,light,40,8);
        metal.Bar(0,axis,.401f,.420f,.032f,.034f,green,40,true,false);
        mo.muzzle[2]=.424f;
    }
    RightArm(mo.parts[0],lean);
    LeftArm(mo.parts[0],.006f,.265f,1,.034f);
    mo.muzzle[1]=axis;
    mo.hold[0]=.026f; mo.hold[1]=-.064f; mo.hold[2]=.053f;
    mo.turn=star?3.6f:5.f; mo.lift=star?5.4f:6.f; mo.back=star?.068f:.052f;
    mo.flash=star?1.45f:1.12f;
    Finish(mo);
    return mo;
}
} // namespace launcher

Model Bauble() { return launcher::Make(false); }
Model Star() { return launcher::Make(true); }

} // namespace look3

// Workshop shells. Locations are in grip space, before hand and camera transforms.
namespace workshop {
// Enamel ribbon with rolled gilt edges and a narrow contrasting thread.
// The taper follows the underlying turned part, including the ends of the stock.
void Ribbon(Maker m,float y,float start,float end,float r0,float r1,float turns,
            uint32_t body,uint32_t thread,float phase=0.f) {
    constexpr float offsets[]={-.59f,-.53f,-.34f,-.25f,.52f,.59f};
    constexpr float height[]={0,.00065f,.00032f,.00032f,.00065f,0};
    const uint32_t colors[]={0xffffcc6c,body,thread,body,0xffefb34e};
    const int steps=std::max(12,int(std::abs(turns)*28));
    for(int j=0;j<5;++j) {
        for(int i=0;i<=steps;++i) {
            const float t=float(i)/steps, z=start+(end-start)*t;
            for(int k=j;k<=j+1;++k) {
                const float a=phase+2*kPi*turns*t+offsets[k];
                const float radius=r0+(r1-r0)*t+height[k];
                const float n[]={std::cos(a),std::sin(a),(r0-r1)/(end-start)};
                const float point[]={radius*n[0],y+radius*n[1],z};
                const uint16_t v=m.Add(point,n,colors[j]);
                if(i && k==j+1) m.Quad(v-3,v-2,v,v-1);
            }
        }
    }
}

void Shape(Model& model, math::Gun gun) {
    constexpr uint32_t cranberry=0xffb92d38, pine=0xff126451, cream=0xffffedc8,
        honey=0xffdf9844, gold=0xffffc759, navy=0xff293563, cherry=0xff792931,
        snow=0xffebf7ff;
    Kit kit{model};
    Maker wood=kit(paint::kWood), coat=kit(paint::kLacquer), brass=kit(paint::kMetal),
          wool=kit(paint::kWool), moving=kit(paint::kMetal,kTrim);
    const auto badge = [&](float y,float z,float r,uint32_t base) {
        brass.Bar(0,y,z,z+.009f,r,r,gold,24);
        coat.Bar(0,y,z-.002f,z,r*.85f,r*.85f,base,24);
        brass.Ring(0,y,z-.002f,r*.86f,r*.055f,honey,32,6);
        for(int j=0;j<10;++j)
            brass.Ball(r*.765f*std::cos(j*.628319f), y+r*.765f*std::sin(j*.628319f), z-.002f,
                       r*.042f,r*.042f,r*.042f,cream,8,4);
        brass.Star(0,y,z-.0023f,r*.71f,r*.33f,5,cream,gold,1.57f);
    };
    const auto scallop = [&](float x,float y,float z,float step,int count) {
        for (int i=0;i<count;++i)
            wool.Ball(x,y+.002f*std::sin(float(i)*2),z+step*i,.010f,.008f,.013f,snow,10,6);
    };
    // Inlaid stars follow the side of each housing instead of floating above it.
    const auto rosette=[&](float x,float y,float z,float radius,uint32_t enamel) {
        Maker rim{brass.part,Mul(Move(x,y,z),RotY(x<0?90.f:-90.f))};
        Maker face{coat.part,rim.at};
        face.Bar(0,0,-.001f,.001f,radius,radius,enamel,24);
        rim.Ring(0,0,-.001f,radius,.0011f,gold,24,6);
        rim.Star(0,0,-.00125f,radius*.86f,radius*.32f,8,cream,gold,kPi*.25f);
        face.Ball(0,0,-.002f,radius*.22f,radius*.22f,.0015f,cranberry,10,6);
    };
    switch(gun) {
    case math::Gun::Sack: {
        // A small bell hangs from the velvet tie and follows the cane in flight.
        Maker bell=kit(paint::kMetal,kDetail,Mul(Move(-.016f,.021f,-.013f),RotX(-90.f)));
        bell.Bar(0,0,0,.011f,.003f,.008f,honey,16);
        bell.Ring(0,0,.011f,.008f,.0014f,gold,16,5);
        bell.Ball(0,0,.012f,.0035f,.0035f,.0035f,cranberry,10,6);
        break;
    }
    case math::Gun::Pistol: {
        // A coiled peppermint tip and a parcel ribbon carried by the slide.
        Ribbon(coat,.033f,.143f,.235f,.01495f,.01495f,2.25f,cranberry,cream);
        Maker foil=kit(paint::kMetal,kSlide), enamel=kit(paint::kLacquer,kSlide);
        for(float side:{-1.f,1.f}) {
            foil.Bar(side*.009f,.047f,-.051f,.105f,.0012f,.0012f,gold,10);
            for(int j=0;j<7;++j)
                foil.Ball(side*.0138f,.042f,-.017f+.014f*j,.0012f,.0012f,.0012f,cream,8,4);
        }
        enamel.RBox(0,.048f,.019f,.0045f,.001f,.066f,.0008f,pine);
        foil.RBox(0,.049f,.019f,.0007f,.0004f,.066f,.00035f,gold);
        for(int j=0;j<5;++j)
            enamel.Ball(0,.050f,-.030f+.022f*j,.002f,.0013f,.002f,j%2?cream:cranberry,10,5);
        foil.Ring(0,.033f,-.061f,.0075f,.0007f,gold,24,5);
        for (float side : {-1.f,1.f}) {
            Maker rear{foil.part,Mul(Move(.006f*side,.051f,-.053f),RotZ(12.f*side))};
            rear.Ring(0,0,0,.002f,.00045f,gold,12,5);
        }
        break;
    }
    case math::Gun::Smg:
        wood.RBox(0,.026f,.013f,.031f,.036f,.072f,.022f,honey);
        coat.RBox(0,.032f,.012f,.033f,.027f,.066f,.017f,pine);
        // Striped spindle inside the key, gilded stops and an ivory chapter ring.
        {
            Maker spindle{coat.part,Mul(Move(0,.030f,-.110f),RotX(-4.f))};
            Ribbon(spindle,-.004f,-.112f,-.012f,.0186f,.0136f,2.25f,cranberry,cream);
            Maker edge{brass.part,spindle.at};
            for(float z:{-.113f,-.109f,-.014f,-.010f})
                edge.Ring(0,-.004f,z,.0136f-.05f*(z+.012f),.00125f,gold,24,6);
        }
        for(int j=0;j<12;++j) {
            const float a=j*kPi/6;
            Maker mark{brass.part,Mul(Move(0,.032f,-.067f),RotZ(j*30.f))};
            mark.RBox(0,.018f,0,.0011f,j%3?.0018f:.003f,.001f,.0007f,cream);
            coat.Ball(.026f*std::cos(a),.032f+.026f*std::sin(a),-.055f,.0025f,.0025f,.0025f,j%3?gold:cranberry,8,5);
        }
        // Scalloped clockwork housing and a moving enamel dial.
        for(int j=0;j<10;++j) {
            const float a=j*.6283185f;
            coat.Ball(.027f*std::cos(a),.032f+.027f*std::sin(a),-.049f,.009f,.009f,.014f,j%2 ? pine : 0xff388464);
            moving.Ball(.019f*std::cos(a),.032f+.019f*std::sin(a),-.068f,.002f,.002f,.002f,cream,7,4);
        }
        badge(.032f,-.064f,.023f,cranberry);
        moving.Bar(0,.032f,-.087f,-.061f,.005f,.005f,gold);
        for (float side : {-1.f,1.f}) {
            moving.Ring(side*.014f,.032f,-.087f,.012f,.004f,gold,18,6);
            Maker gear=kit(paint::kMetal,kFixed,Mul(Move(side*.034f,.033f,.011f),RotY(90)));
            gear.Ring(0,0,0,.019f,.004f,gold);
            for(int n=0;n<10;++n) gear.Ball(.021f*std::cos(n*.628f),.021f*std::sin(n*.628f),0,.005f,.005f,.004f,honey,8,4);
        }
        break;
    case math::Gun::Rifle:
        // Recessed enamel side panels and a rolled edge around the striped upper cover.
        for (float side : {-1.f,1.f}) {
            brass.RBox(side*.0134f,.023f,.112f,.0015f,.012f,.080f,.0014f,navy);
            coat.RBox(side*.0149f,.021f,.112f,.0012f,.007f,.073f,.0011f,cherry);
            brass.Bar(side*.013f,.034f,.030f,.193f,.0017f,.0017f,gold,12);
            for(float z : {.047f,.119f,.175f})
                brass.Ball(side*.016f,.020f,z,.0016f,.0025f,.0025f,gold,10,6);
            wood.RBox(side*.012f,.018f,.296f,.007f,.013f,.080f,.006f,cherry);
            for(int j=0;j<5;++j)
                brass.RBox(side*.0187f,.022f,.240f+.027f*j,.001f,.003f,.009f,.001f,0xff48202a);
            brass.Bar(side*.018f,.014f,.222f,.370f,.0013f,.0013f,honey,10);
        }
        for(float z : {.213f,.376f}) {
            brass.Bar(0,.023f,z-.005f,z+.005f,.023f,.022f,navy,24);
            brass.Ring(0,.023f,z,.0225f,.0014f,gold,24,6);
        }
        wood.RBox(0,.016f,-.052f,.023f,.026f,.089f,.016f,cherry);
        coat.RBox(0,.026f,-.052f,.024f,.012f,.086f,.011f,pine);
        for(float side : {-1.f,1.f}) {
            Maker runner=kit(paint::kMetal,kFixed,Mul(Move(side*.021f,.009f,-.139f),RotY(90)));
            runner.Ring(0,0,0,.027f,.005f,gold,24,6,0,290);
            runner.RBox(-.075f,-.027f,0,.076f,.004f,.005f,.003f,gold);
            moving.Ball(side*.029f,.005f,-.120f,.011f,.013f,.011f,gold);
            moving.Ball(side*.029f,-.008f,-.120f,.004f,.004f,.004f,cherry);
        }
        // The sleigh bells sway with the runners. A dark slit reads at first-person scale.
        for(float side:{-1.f,1.f}) {
            moving.Ring(side*.029f,.004f,-.120f,.0115f,.00145f,honey,20,5);
            moving.Ball(side*.029f,.002f,-.131f,.003f,.003f,.0014f,0xff50222b,10,5);
            moving.RBox(side*.029f,-.002f,-.130f,.0008f,.0045f,.001f,.0007f,cherry);
            for(int i=0;i<4;++i)
                rosette(side*.016f,.021f,.065f+.031f*i,.0055f,pine);
        }
        // Painted parcel tied down on the sleigh bed.
        coat.RBox(0,.048f,-.096f,.020f,.013f,.024f,.005f,cranberry);
        brass.RBox(0,.048f,-.096f,.004f,.014f,.025f,.003f,gold);
        brass.RBox(0,.048f,-.096f,.021f,.014f,.004f,.003f,gold);
        look3::Bow(coat,.062f,-.096f,cream,honey,.68f);
        badge(.018f,-.149f,.019f,pine);
        break;
    case math::Gun::Shotgun:
        // A gingerbread mantel with piped icing, gumdrops and a fir garland.
        for(float side:{-1.f,1.f}) {
            brass.Bar(side*.044f,.075f,-.058f,.082f,.0018f,.0018f,gold,10);
            for(int i=0;i<9;++i) {
                const float z=-.052f+.016f*i;
                coat.Ball(side*.039f,.068f-.005f*std::sin(i*.7854f),z,.005f,.006f,.012f,
                          i%2?pine:0xff23865b,10,5);
                coat.Ball(side*.043f,.068f-.005f*std::sin(i*.7854f),z,.0035f,.0035f,.0035f,
                          i%3?cranberry:cream,8,5);
            }
            rosette(side*.038f,.036f,.014f,.012f,pine);
        }
        for(int i=0;i<5;++i) {
            coat.Ball(.015f*(i-2),.082f,-.056f,.006f,.006f,.006f,i%2?pine:cranberry,12,6);
            brass.Ball(.015f*(i-2),.085f,-.061f,.0015f,.0015f,.001f,cream,8,4);
        }
        wood.RBox(0,.036f,.012f,.034f,.037f,.063f,.009f,cherry);
        for(float side : {-1.f,1.f}) {
            for(int row=0;row<3;++row) for(int j=0;j<3;++j)
                coat.RBox(side*.033f,.017f+.019f*row,-.025f+.039f*j,.005f,.0085f,.018f,.003f,
                          (j+row)%2 ? 0xffb94732 : 0xffda6942);
            scallop(side*.030f,.082f,-.047f,.020f,7);
        }
        wood.RBox(0,.074f,.012f,.044f,.008f,.073f,.006f,honey);
        // Two piped seams and a star pressed into the top of the mantel.
        for(float side:{-1.f,1.f}) {
            coat.Bar(side*.017f,.082f,-.053f,.076f,.0015f,.0015f,cream,10);
            for(int j=0;j<5;++j)
                coat.Ball(side*.013f,.0825f,-.043f+.025f*j,.0023f,.002f,.0023f,cranberry,8,5);
        }
        kit(paint::kLacquer,kFixed,Mul(Move(0,.083f,.012f),RotX(-90))).Star(0,0,0,.013f,.006f,6,cream,cranberry);
        coat.RBox(0,.032f,-.052f,.026f,.024f,.005f,.005f,0xff382331);
        for(int n=-2;n<=2;++n)
            moving.Ball(.008f*n,.026f,-.059f,.005f,.014f-.003f*std::abs(n),.003f,0xffff9c32);
        break;
    case math::Gun::Icicle:
    case math::Gun::Bauble:
    case math::Gun::Star:
        break; // All fittings are already part of the turned bodies.
    default: break;
    }
}
} // namespace workshop
