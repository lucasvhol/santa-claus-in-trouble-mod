// v66 Blizzard: Santa's hands, with a skeleton (included by view_mesh.cpp).
//
// The pose still follows the grip. A single padded knit surface wraps the posed
// bones so that the fingers can curl without exposing the joints.
// The hand's own frame (a right hand; a left one is its mirror image in x): the origin in the wrist, +z along the hand
// toward the fingers, +y out of the back of the hand (the palm faces -y), the thumb on the -x side.
namespace hand {

struct V3 { float x, y, z; };
inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline V3 operator*(V3 a, float k) { return { a.x * k, a.y * k, a.z * k }; }
inline float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 Cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
inline V3 Unit(V3 a) { const float l = std::sqrt(Dot(a, a)); return l > 1e-7f ? a * (1.f / l) : V3{ 0.f, 0.f, 1.f }; }

// His proportions: a broad short hand.
constexpr float kKnuckleZ = 0.084f;                                  // wrist to the knuckles
constexpr float kFingerX[4] = { -0.0285f, -0.0095f, 0.0095f, 0.0275f };   // index .. little finger
constexpr float kFingerLen[4] = { 0.96f, 1.f, 0.95f, 0.80f };
constexpr float kBone[3] = { 0.033f, 0.023f, 0.019f };
constexpr float kFingerR = 0.0146f, kWristR = 0.0280f, kPalmY = -0.0150f;   // kPalmY: where the palm's skin is
constexpr uint32_t kKnit = 0xffb8202bu;

// How a hand is closed.
struct Pose {
    float rod = 0.018f;        // the thickness (radius) of what lies across the palm
    float index = 1.f;         // the index finger wraps a rod this many times thicker: 1 closed like the others, 2.2 half open (at a trigger)
    V3 thumb1{ -0.50f, -0.50f, 0.70f }, thumb2{ -0.10f, -0.62f, 0.78f };   // the way the thumb's two bones point
    float spread = 0.f;        // degrees the fingers fan out
    float open = 1.f;          // all four fingers wrap a rod this many times thicker: above 1 a cupped hand, the tips short of the top
    float seat = 0.45f;        // where the rod lies along the palm: 0 under the knuckles, 1 in the middle of the palm
};
// Where the rod's middle is, in the hand's frame: against the palm's skin.
inline V3 RodAt(const Pose& p) {
    return { 0.f, kPalmY - p.rod, kKnuckleZ - 0.004f - p.seat * 0.036f };
}

struct Mesh {
    std::vector<Vtx> v;
    std::vector<uint16_t> ix;
};
// A rounded bone: a tube from a to b with round ends (ra at a, rb at b). `flat`: squeezed this much along `squeeze`.
inline void Capsule(Mesh& m, V3 a, V3 b, float ra, float rb, uint32_t c, V3 squeeze = { 0, 1, 0 }, float flat = 1.f) {
    constexpr int kAround = 8, kCap = 2;
    const V3 t = Unit(b - a);
    V3 s1 = Cross(t, V3{ 0.f, 1.f, 0.f });
    if (Dot(s1, s1) < 0.01f) s1 = Cross(t, V3{ 1.f, 0.f, 0.f });
    s1 = Unit(s1);
    const V3 s2 = Cross(t, s1);
    const float len = std::sqrt(Dot(b - a, b - a));
    const int rings = 2 * kCap + 2;
    const uint16_t base = uint16_t(m.v.size());
    for (int i = 0; i < rings; ++i) {
        // Along: the first cap (a quarter circle), the tube, the last cap.
        float along, out, nz;
        if (i <= kCap) { const float q = float(i) / float(kCap) * kPi * 0.5f; along = -std::cos(q) * ra; out = std::sin(q) * ra; nz = -std::cos(q); }
        else { const float q = float(i - kCap - 1) / float(kCap) * kPi * 0.5f; along = len + std::sin(q) * rb; out = std::cos(q) * rb; nz = std::sin(q); }
        const float nr = std::sqrt(std::max(0.f, 1.f - nz * nz));
        for (int j = 0; j <= kAround; ++j) {
            const float th = float(j) / float(kAround) * 2.f * kPi;
            const V3 o = s1 * std::cos(th) + s2 * std::sin(th);
            V3 p = a + t * along + o * out, n = o * nr + t * nz;
            if (flat != 1.f) {   // squeezed toward the bone's own line
                const V3 q = Unit(squeeze);
                const V3 mid = a + t * std::clamp(along, 0.f, len);
                const float d = Dot(p - mid, q);
                p = p - q * (d * (1.f - flat));
                n = Unit(n + q * (Dot(n, q) * (1.f / flat - 1.f)));
            }
            Vtx o2{};
            o2.p[0] = p.x; o2.p[1] = p.y; o2.p[2] = p.z;
            o2.n[0] = n.x; o2.n[1] = n.y; o2.n[2] = n.z;
            // Painted shadow, as on his own picture: the side that faces the palm and what it holds is a shade darker.
            const float shade = 0.78f + 0.22f * std::clamp(n.y * 0.8f + 0.6f, 0.f, 1.f);
            const auto ch = [&](int shift) { return uint32_t(std::clamp(float((c >> shift) & 255) * shade, 0.f, 255.f)) << shift; };
            o2.c = 0xFF000000u | ch(16) | ch(8) | ch(0);
            o2.u = float(j) / float(kAround) * 1.f;
            o2.v = (along + ra) * 22.f;
            m.v.push_back(o2);
        }
    }
    for (int i = 0; i + 1 < rings; ++i)
        for (int j = 0; j < kAround; ++j) {
            const uint16_t p0 = uint16_t(base + i * (kAround + 1) + j), p1 = uint16_t(p0 + 1), p2 = uint16_t(p0 + kAround + 1), p3 = uint16_t(p2 + 1);
            m.ix.push_back(p0); m.ix.push_back(p2); m.ix.push_back(p1);
            m.ix.push_back(p1); m.ix.push_back(p2); m.ix.push_back(p3);
        }
}

// Surface nets over a smooth union of the posed bones. Work is done once when
// baking the model. Every cell crossed by the cloth contributes one shared vertex.
struct Knit {
    static constexpr int X=44, Y=52, Z=66;
    static constexpr float step=.0035f;
    std::vector<float> field = std::vector<float>(X*Y*Z,1.f);

    static V3 Point(int x,int y,int z) {
        return {step*(x-22),step*(y-36),step*(z-15)};
    }
    void Pad(V3 a,V3 b,float ra,float rb,float flat=1.f,float blend=.012f) {
        V3 axis=b-a;
        axis.y/=flat;
        const float inverse=1.f/Dot(axis,axis);
        const float margin=std::max(ra,rb)+blend+step*2;
        const int x0=std::max(0,22+int((std::min(a.x,b.x)-margin)/step));
        const int x1=std::min(X,23+int((std::max(a.x,b.x)+margin)/step));
        const int y0=std::max(0,36+int((std::min(a.y,b.y)-margin)/step));
        const int y1=std::min(Y,37+int((std::max(a.y,b.y)+margin)/step));
        const int z0=std::max(0,15+int((std::min(a.z,b.z)-margin)/step));
        const int z1=std::min(Z,16+int((std::max(a.z,b.z)+margin)/step));
        for(int z=z0;z<z1;++z) for(int y=y0;y<y1;++y) for(int x=x0;x<x1;++x) {
            V3 d=Point(x,y,z)-a;
            d.y/=flat;
            const float u=std::clamp(Dot(d,axis)*inverse,0.f,1.f);
            d=d-axis*u;
            const float v=(std::sqrt(Dot(d,d))-ra-(rb-ra)*u)*flat;
            float& old=field[x+X*(y+Y*z)];
            const float h=std::max(0.f,blend-std::abs(v-old));
            old=std::min(old,v)-h*h/(4.f*blend);
        }
    }
    void Build(Mesh& mesh) const {
        std::vector<uint16_t> ids(field.size());
        constexpr int stride[]={1,X,X*Y};
        constexpr V3 dir[]={{1,0,0},{0,1,0},{0,0,1}};
        for(int z=1;z<Z-1;++z) for(int y=1;y<Y-1;++y) for(int x=1;x<X-1;++x) {
            const int cell=x+X*(y+Y*z);
            if(std::abs(field[cell])>step*2) continue;
            int crossings=0;
            V3 centre{},normal{};
            for(int axis=0;axis<3;++axis) {
                const int j=(axis+1)%3,k=(axis+2)%3;
                for(int a=0;a<2;++a) for(int b=0;b<2;++b) {
                    const int i=cell+a*stride[j]+b*stride[k];
                    const float d=field[i],e=field[i+stride[axis]];
                    normal=normal+dir[axis]*(e-d);
                    if((d<0)==(e<0)) continue;
                    centre=centre+dir[j]*float(a)+dir[k]*float(b)+dir[axis]*(d/(d-e));
                    ++crossings;
                }
            }
            if(!crossings) continue;
            const V3 p=Point(x,y,z)+centre*(step/float(crossings)), n=Unit(normal);
            ids[cell]=uint16_t(mesh.v.size());
            const float shade=.82f+.18f*std::clamp(n.y+.45f,0.f,1.f);
            const unsigned colour=kKnit;
            auto tint=[&](int shift){ return unsigned(float((colour>>shift)&255)*shade)<<shift; };   // (v101: plain felt, no stripe and no flake)
            mesh.v.push_back({{p.x,p.y,p.z},{n.x,n.y,n.z},0xff000000u|tint(16)|tint(8)|tint(0),
                              (p.x+.34f*p.y)*21.f,p.z*20.f});
            for(int axis=0;axis<3;++axis) {
                if((field[cell]<0)==(field[cell+stride[axis]]<0)) continue;
                int j=stride[(axis+1)%3], k=stride[(axis+2)%3];
                if(field[cell]<0) std::swap(j,k);
                mesh.ix.insert(mesh.ix.end(),{ids[cell],ids[cell-j],ids[cell-j-k],
                                             ids[cell],ids[cell-j-k],ids[cell-k]});
            }
        }
    }
};

// The whole right hand, closed around its rod.
inline Mesh Make(const Pose& pose) {
    Mesh m;
    const V3 rod = RodAt(pose);
    Knit cloth;
    cloth.Pad({0,0,-.022f},{0,0,.027f},kWristR,.032f,.78f);
    cloth.Pad({0,.002f,.032f},{0,.002f,.068f},.036f,.043f,.52f);
    cloth.Pad({-.027f,0,.081f},{.026f,0,.080f},.017f,.017f);
    cloth.Pad({-.021f,-.007f,.027f},{-.030f,-.012f,.051f},.02f,.018f);
    // The fingers: each bone in turn is laid against the rod. In the plane a finger bends in (z along the hand, y
    // through it) the rod is a circle, made larger by half a finger's thickness: a bone runs from its joint along the
    // line that just touches that circle, on the side that has the circle in the finger's bend. So a finger lies
    // straight over the palm as far as the rod and then goes around it, whatever the rod's thickness and place.
    for (int f = 0; f < 4; ++f) {
        const float scale = kFingerLen[f], r0 = kFingerR * (f == 3 ? 0.90f : 1.f);
        const float ro = (pose.rod * (f == 0 ? std::max(pose.index, pose.open) : pose.open)) + r0;
        const float fan = (float(f) - 1.5f) * pose.spread * kRad;
        V3 at{ kFingerX[f], 0.f, kKnuckleZ - (f == 3 ? 0.004f : 0.f) };
        const float cz = rod.z, cy = rod.y - (ro - pose.rod - r0);       // a larger circle (the open index finger) touches the palm at the same place
        float bend = -8.f * kRad;                                        // how far the finger has turned from straight (toward the palm)
        for (int b = 0; b < 3; ++b) {
            const float len = kBone[b] * scale;
            const float dz = cz - at.z, dy = cy - at.y, dist = std::sqrt(dz * dz + dy * dy);
            // The way to the circle's middle, as a turn from straight, less the angle the circle is seen under.
            float want = std::atan2(-dy, dz) - std::asin(std::min(1.f, ro / std::max(dist, 1e-5f)));
            if (dist < ro * 0.98f) want += (ro - dist) / ro * 0.6f;      // inside it (a thick finger on a thin rod): out again
            while (want < bend - kPi) want += 2.f * kPi;
            want = std::clamp(want, bend, bend + (b == 0 ? 95.f : 105.f) * kRad);   // a joint bends one way, and so far
            bend = want;
            V3 to{ at.x + std::sin(fan) * len, at.y - std::sin(bend) * len, at.z + std::cos(bend) * len };
            const float ra = r0 * (1.f - 0.022f * float(b)), rb = r0 * (1.f - 0.022f * float(b + 1));
            cloth.Pad(at,to,ra,rb,1.f,f==0 && pose.index>1.f ? .009f : .018f);
            at = to;
        }
    }
    // The thumb: two bones from the ball of the thumb.
    {
        V3 at{ -0.034f, -0.012f, 0.046f };
        const V3 a1 = at + Unit(pose.thumb1) * 0.032f, a2 = a1 + Unit(pose.thumb2) * 0.026f;
        cloth.Pad(at,a1,.018f,.0175f);
        cloth.Pad(a1,a2,.0175f,.016f);
    }
    cloth.Build(m);
    return m;
}

} // namespace hand
