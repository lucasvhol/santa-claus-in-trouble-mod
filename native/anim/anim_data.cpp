// Ported from the author's earlier santa-patcher project (proxy/animation_data.cpp).
#include "anim/anim_data.hpp"
#include <algorithm>
#include <array>
#include <initializer_list>
#include <string>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace santa_anim {
static_assert(sizeof(Track) == 16 && sizeof(Value) == 32, "CAF record layout");
#if INTPTR_MAX == INT32_MAX
static_assert(sizeof(NativeClip) == 0x60, "game CAnimation layout");
static_assert(offsetof(NativeClip, tracks) == 0x0C && offsetof(NativeClip, values) == 0x2C, "game array offsets");
#endif
namespace {
constexpr float pi = 3.14159265358979323846f;
constexpr uint32_t root = 0xBE74ED39, pelvis = 0xD94FED21;
constexpr uint32_t spine = 0x34B6367E, spine1 = 0xE657EA37, neck = 0xEAF470D0, head = 0x6D16501F;
constexpr uint32_t lThigh = 0xBDE4298F, rThigh = 0x84384A64;
constexpr uint32_t lCalf = 0x91B403E2, rCalf = 0x4E642A01;
constexpr uint32_t lFoot = 0x7460FC51, rFoot = 0xABB0D5B2;
constexpr uint32_t lToe = 0x052E0E46, rToe = 0xDAFE27A5;
constexpr uint32_t lArm = 0xAF3C6113, rArm = 0xCB3EF8F0;
constexpr uint32_t lForearm = 0x8F0F4F55, rForearm = 0xE63E6C4C;
constexpr uint32_t lClavicle = 0x3C176694, rClavicle = 0x5815FF77;
constexpr uint32_t ponytail = 0x7EC55A83, ponytail2 = 0x251117FA;
// The rabbit: his two ears hang on the head by the names of a pony tail. 1 is his right one, 2 his left one.
constexpr uint32_t ear1 = ponytail, ear2 = 0xE7CC0B39;
struct Reader {
    const std::string& data;
    size_t pos = 0;
    void Read(void* dst, size_t len) {
        if (pos > data.size() || len > data.size() - pos) throw std::runtime_error("truncated animation/model");
        if (len) std::memcpy(dst, data.data() + pos, len);
        pos += len;
    }
    uint32_t U32() { uint32_t v; Read(&v, 4); return v; }
    void Skip(size_t len) { if (len > data.size() - pos) throw std::runtime_error("truncated skeleton"); pos += len; }
};
template<class T> void Append(std::string& out, const T& value) {
    out.append(reinterpret_cast<const char*>(&value), sizeof(value));
}
template<class T> void AppendVector(std::string& out, const std::vector<T>& v) {
    if (!v.empty()) out.append(reinterpret_cast<const char*>(v.data()), v.size() * sizeof(T));
}
Vec4 Mul(const Vec4& a, const Vec4& b) {
    return {a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1],
            a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0],
            a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3],
            a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2]};
}
Vec4 Inverse(Vec4 q) {
    float n=0; for(float v:q) n+=v*v;
    if (n < 1e-8f) return {0,0,0,1};
    for(int i=0;i<4;++i) q[i] *= (i==3?1.f:-1.f)/n;
    return q;
}
Vec4 Unit(Vec4 q) { float n=0; for(float v:q)n+=v*v; if(n<1e-8f)return {0,0,0,1}; for(float& v:q)v/=std::sqrt(n); return q; }
Vec4 Axis(int axis, float degrees) { Vec4 q{0,0,0,std::cos(degrees*pi/360.f)}; q[axis]=std::sin(degrees*pi/360.f); return q; }
Vec4 Turn(const Vec4& v, const Vec4& q) { Vec4 p=v;p[3]=0; p=Mul(Mul(q,p),Inverse(q));p[3]=v[3];return p; }
float Smooth(float a,float b,float t) { t=std::clamp((t-a)/(b-a),0.f,1.f);return t*t*(3.f-2.f*t); }
void FinishTangents(Clip& c, uint32_t samples, bool cyclic) {
    for(const Track& t:c.tracks) {
        if (t.count != samples) continue;
        for(uint32_t j=0;j<samples;++j) {
            const uint32_t prev=j?j-1:(cyclic?samples-2:0), next=j+1<samples?j+1:(cyclic?1:samples-1);
            const float dt=(j==0 || j+1==samples) && !cyclic ? 1.f/float(samples-1) : 2.f/float(samples-1);
            for(int k=0;k<4;++k) c.values[t.first+j].tangent[k]=(c.values[t.first+next].pose[k]-c.values[t.first+prev].pose[k])/dt;
        }
    }
}
template<class F> Clip Bake(const Clip& base, uint32_t samples, float duration, bool cyclic, F modify) {
    Clip out;out.duration=duration;out.loop=cyclic?1u:0u;out.events=std::string(4,'\0');
    out.tracks.reserve(base.tracks.size());out.times.reserve(base.tracks.size()*samples);out.values.reserve(base.tracks.size()*samples);
    for(const Track& src:base.tracks) {
        Track dst{uint32_t(out.times.size()),samples,src.kind,src.bone};out.tracks.push_back(dst);
        for(uint32_t j=0;j<samples;++j) {
            const float phase=float(j)/float(samples-1);
            Vec4 pose=modify(src,phase,Sample(base,src,phase));
            // Preserve quaternion hemisphere continuity and the original length of unedited keys. The
            // first key takes the sign of the source clip's key, so a blend between this clip and a stock
            // one (or another generated one) never passes through a near-zero quaternion: the game's
            // crossfade showed that as Santa shrinking for a moment.
            if(src.kind==1) {
                const Vec4 ref=j?out.values.back().pose:Sample(base,src,phase);
                float dot=0;for(int k=0;k<4;++k)dot+=pose[k]*ref[k];if(dot<0)for(float& v:pose)v=-v;
            }
            out.times.push_back(phase);out.values.push_back({pose,{0,0,0,0}});
        }
        if(cyclic)out.values[dst.first+samples-1].pose=out.values[dst.first].pose;
    }
    FinishTangents(out,samples,cyclic);return out;
}
}

bool Validate(const Clip& c,std::string& error) {
    auto fail=[&](const char* s){error=s;return false;};
    if(c.tracks.empty() || c.tracks.size()>4096 || c.times.empty() || c.times.size()>1000000 || c.times.size()!=c.values.size())return fail("invalid track/key counts");
    if(!std::isfinite(c.duration) || c.duration<=0 || c.duration>600 || c.loop>1)return fail("invalid duration/loop flag");
    for(size_t i=0;i<c.tracks.size();++i) {
        const Track& t=c.tracks[i];
        if(t.kind>1 || !t.count || t.count>=65535 || t.first>c.times.size() || t.count>c.times.size()-t.first)return fail("invalid track range/type");
        for(size_t k=0;k<i;++k)if(c.tracks[k].bone==t.bone && c.tracks[k].kind==t.kind)return fail("duplicate bone channel");
        for(uint32_t j=0;j<t.count;++j) {
            float v=c.times[t.first+j];
            // Stock idle clips contain a duplicate final key on a few channels.
            if(!std::isfinite(v) || v<0 || v>1 || (j && v<c.times[t.first+j-1]))return fail("invalid/unsorted key times");
        }
    }
    for(const Value& v:c.values)for(int i=0;i<4;++i)if(!std::isfinite(v.pose[i]) || !std::isfinite(v.tangent[i]))return fail("non-finite animation values");
    error.clear();return true;
}
bool Decode(const std::string& bytes,Clip& out,std::string& error) {
    try {
        Reader r{bytes};Clip c;uint32_t n=r.U32();if(!n || n>4096)throw std::runtime_error("unsupported track count");
        c.tracks.resize(n);r.Read(c.tracks.data(),size_t(n)*16);
        n=r.U32();if(!n || n>1000000)throw std::runtime_error("unsupported key count");
        c.times.resize(n);r.Read(c.times.data(),size_t(n)*4);c.values.resize(n);r.Read(c.values.data(),size_t(n)*32);
        r.Read(&c.duration,4);c.loop=r.U32();c.events=bytes.substr(r.pos);
        if(c.events.size()<4)throw std::runtime_error("missing event list");
        if(!Validate(c,error))return false;
        out=std::move(c);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
std::string Encode(const Clip& c) {
    std::string err;if(!Validate(c,err))throw std::runtime_error(err);
    std::string out;Append(out,uint32_t(c.tracks.size()));AppendVector(out,c.tracks);Append(out,uint32_t(c.times.size()));
    AppendVector(out,c.times);AppendVector(out,c.values);Append(out,c.duration);Append(out,c.loop);out+=c.events;return out;
}
bool ReadSkeleton(const std::string& bytes,std::vector<Bone>& out,std::string& error) {
    try {
        Reader r{bytes};if(r.U32()!=0x636E6B66 || r.U32()!=1)throw std::runtime_error("unsupported CRF header");
        uint32_t directory=r.U32();r.U32();uint32_t chunks=r.U32();
        if(chunks>4096 || directory>bytes.size() || size_t(chunks)*32>bytes.size()-directory)throw std::runtime_error("invalid CRF directory");
        uint32_t sk=0,skSize=0;
        for(uint32_t i=0;i<chunks;++i) {r.pos=size_t(directory)+size_t(i)*32;uint32_t type=r.U32();r.U32();uint32_t offset=r.U32(),size=r.U32();if(type==0xB8FA7643){sk=offset;skSize=size;}}
        if(!sk || sk>bytes.size() || skSize>bytes.size()-sk)throw std::runtime_error("missing/invalid skeleton chunk");
        r.pos=sk;if(r.U32()!=1)throw std::runtime_error("unsupported skeleton version");uint32_t n=r.U32();if(!n || n>4096)throw std::runtime_error("invalid skeleton size");
        std::vector<Bone> bones(n);
        for(uint32_t i=0;i<n;++i){r.pos=size_t(sk)+8+size_t(i)*64+12;bones[i].parent=int32_t(r.U32());if(bones[i].parent>=int(i) || bones[i].parent < -1)throw std::runtime_error("invalid skeleton hierarchy");}
        r.pos=size_t(sk)+8+size_t(n)*64;if(r.U32()!=n)throw std::runtime_error("bone-name count mismatch");
        std::vector<bool> seen(n,false);
        for(uint32_t i=0;i<n;++i) {uint32_t h=r.U32(),id=r.U32(),len=r.U32();if(id>=n || seen[id] || !len || len>256)throw std::runtime_error("invalid bone name");
            seen[id]=true;bones[id].hash=h;bones[id].name.resize(len);r.Read(bones[id].name.data(),len);uint32_t children=r.U32();if(children>n)throw std::runtime_error("invalid child list");r.Skip(size_t(children)*4);}
        if(r.pos>size_t(sk)+skSize)throw std::runtime_error("bone map extends beyond skeleton chunk");
        out=std::move(bones);error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
const Track* Find(const Clip& c,uint32_t bone,uint32_t kind) {for(const Track& t:c.tracks)if(t.bone==bone && t.kind==kind)return &t;return nullptr;}
Clip Still(const Clip& c,float phase) {
    Clip out;
    out.duration=c.duration;out.loop=c.loop;out.events=std::string(4,'\0');
    for(const Track& t:c.tracks) {
        out.tracks.push_back({uint32_t(out.times.size()),1,t.kind,t.bone});
        out.times.push_back(0.f);
        out.values.push_back({t.kind==1?Unit(Sample(c,t,phase)):Sample(c,t,phase),{0,0,0,0}});
    }
    return out;
}
bool HasEars(const std::vector<Bone>& bones) {
    int on=0;
    for(const Bone& b:bones) if((b.hash==ear1||b.hash==ear2) && b.parent>=0 && bones[size_t(b.parent)].hash==head) ++on;
    return on==2;
}
Vec4 Sample(const Clip& c,const Track& t,float u) {
    if(t.count==1)return c.values[t.first].pose;
    u=std::clamp(u,0.f,1.f);uint32_t a=t.first,b=t.first+t.count-1;
    auto begin=c.times.begin()+t.first,end=begin+t.count;
    if(!c.loop && u<=*begin)return c.values[a].pose;
    if(!c.loop && u>=*(end-1))return c.values[b].pose;
    auto it=std::upper_bound(begin,end,u);
    if(it==begin){a=b;b=t.first;}else if(it==end){a=b;b=t.first;}else {b=uint32_t(it-c.times.begin());a=b-1;}
    float ta=c.times[a],tb=c.times[b];if(b<=a){if(u<ta)ta-=1;else tb+=1;}
    float dt=tb-ta;if(dt<1e-7f)return c.values[a].pose;
    float f=(u-ta)/dt,f2=f*f,f3=f2*f;Vec4 v{};
    for(int k=0;k<4;++k)v[k]=(2*f3-3*f2+1)*c.values[a].pose[k]+(f3-2*f2+f)*dt*c.values[a].tangent[k]+(-2*f3+3*f2)*c.values[b].pose[k]+(f3-f2)*dt*c.values[b].tangent[k];
    return v;
}
std::vector<Vec4> JointPositions(const Clip& c,const std::vector<Bone>& bones,float phase) {
    std::vector<Vec4> positions(bones.size()),rotations(bones.size());
    for(size_t i=0;i<bones.size();++i) {
        const auto* pos=Find(c,bones[i].hash,0);const auto* rot=Find(c,bones[i].hash,1);
        auto p=pos?Sample(c,*pos,phase):Vec4{0,0,0,1};
        // The game's bone matrices multiply row vectors. In column-vector notation this
        // uses the inverse of the quaternion stored in the CAF.
        auto q=rot?Inverse(Unit(Sample(c,*rot,phase))):Vec4{0,0,0,1};
        if(bones[i].parent>=0) {
            const size_t parent=size_t(bones[i].parent);
            p=Turn(p,rotations[parent]);
            for(int k=0;k<3;++k)p[k]+=positions[parent][k];
            q=Mul(rotations[parent],q);
        }
        positions[i]=p;rotations[i]=q;
    }
    return positions;
}
void JointPose(const Clip& c,const std::vector<Bone>& bones,float phase,std::vector<Vec4>& positions,std::vector<Vec4>& rotations) {
    positions.assign(bones.size(),Vec4{0,0,0,1}); rotations.assign(bones.size(),Vec4{0,0,0,1});
    for(size_t i=0;i<bones.size();++i) {
        const auto* pos=Find(c,bones[i].hash,0);const auto* rot=Find(c,bones[i].hash,1);
        auto p=pos?Sample(c,*pos,phase):Vec4{0,0,0,1};
        auto q=rot?Inverse(Unit(Sample(c,*rot,phase))):Vec4{0,0,0,1};
        if(bones[i].parent>=0) {
            const size_t parent=size_t(bones[i].parent);
            p=Turn(p,rotations[parent]);
            for(int k=0;k<3;++k)p[k]+=positions[parent][k];
            q=Mul(rotations[parent],q);
        }
        positions[i]=p;rotations[i]=q;
    }
}
// ---- generated clips ------------------------------------------------------------------------------
// Rig conventions, read off contact sheets (tools/animation_tool --sheet, MakeProbe):
//   world: +Y up, -Z forward, -X is Santa's right. Thighs hang from Spine, so only Spine1 turns the chest alone.
//   root  (p * Axis): 0+ pitch forward, 2- lean right.     spine1 / head: 1+ lean right, 2+ pitch back, 0 yaw.
//   thigh: 2+ swing forward, 1+ swing toward +X (left leg out, right leg in).   calf: 2+ bend the knee.
//   foot: 2- toes up.   left upper arm: 2- swing down/back, 1- raise sideways.  The right arm carries the sack.
namespace {
bool IsBootBone(const Bone& b) { return b.name.find("Foot")!=std::string::npos || b.name.find("Toe")!=std::string::npos; }
// World positions from key `j` of a baked clip (every track has the same number of keys).
std::vector<Vec4> KeyPositions(const Clip& c,const std::vector<Bone>& bones,uint32_t j) {
    std::vector<Vec4> positions(bones.size()),rotations(bones.size());
    for(size_t i=0;i<bones.size();++i) {
        const auto* pos=Find(c,bones[i].hash,0);const auto* rot=Find(c,bones[i].hash,1);
        auto p=pos?c.values[pos->first+std::min(j,pos->count-1)].pose:Vec4{0,0,0,1};
        auto q=rot?Inverse(Unit(c.values[rot->first+std::min(j,rot->count-1)].pose)):Vec4{0,0,0,1};
        if(bones[i].parent>=0) {
            const size_t parent=size_t(bones[i].parent);
            p=Turn(p,rotations[parent]);
            for(int k=0;k<3;++k)p[k]+=positions[parent][k];
            q=Mul(rotations[parent],q);
        }
        positions[i]=p;rotations[i]=q;
    }
    return positions;
}
float LowestBoot(const std::vector<Vec4>& pose,const std::vector<Bone>& bones) {
    float y=std::numeric_limits<float>::max();
    for(size_t i=0;i<bones.size();++i) if(IsBootBone(bones[i])) y=std::min(y,pose[i][1]);
    return y;
}
// Moves the root up or down on every key so the lower boot rests on the floor (the floor is where the
// boots are in `idle`). `contact` 1 keeps a boot on the floor, 0 only stops boots sinking through it.
void GroundBoots(Clip& c,const Clip& idle,const std::vector<Bone>& bones,uint32_t samples,bool cyclic,float contact) {
    const Track* rootPos=Find(c,root,0);
    if(!rootPos || rootPos->count!=samples) return;
    const float floor=LowestBoot(KeyPositions(idle,bones,0),bones);
    for(uint32_t j=0;j<samples;++j) {
        const float gap=floor-LowestBoot(KeyPositions(c,bones,j),bones);   // > 0: boots are under the floor
        c.values[rootPos->first+j].pose[1]+=gap>0?gap:gap*contact;
    }
    if(cyclic) c.values[rootPos->first+samples-1].pose=c.values[rootPos->first].pose;
    FinishTangents(c,samples,cyclic);
}
Vec4 Nlerp(Vec4 a,const Vec4& b,float t,bool rotation) {
    float dot=0; for(int k=0;k<4;++k) dot+=a[k]*b[k];
    const float sign=rotation && dot<0?-1.f:1.f;
    for(int k=0;k<4;++k) a[k]=a[k]*(1.f-t)+sign*b[k]*t;
    return rotation?Unit(a):a;
}
bool IsLegBone(uint32_t b) { return b==lThigh||b==rThigh||b==lCalf||b==rCalf||b==lFoot||b==rFoot||b==lToe||b==rToe; }
// Moves the root on every key so `boneHash` stays where it is in `idle`: a rotation of the whole body
// then turns about that bone instead of about the floor under the boots.
void PinBone(Clip& c,const Clip& idle,const std::vector<Bone>& bones,uint32_t boneHash,uint32_t samples) {
    const Track* rootPos=Find(c,root,0);
    size_t at=bones.size();
    for(size_t i=0;i<bones.size();++i) if(bones[i].hash==boneHash) at=i;
    if(!rootPos || rootPos->count!=samples || at==bones.size()) return;
    const Vec4 rest=KeyPositions(idle,bones,0)[at];
    for(uint32_t j=0;j<samples;++j) {
        const Vec4 now=KeyPositions(c,bones,j)[at];
        for(int k=0;k<3;++k) c.values[rootPos->first+j].pose[k]+=rest[k]-now[k];
    }
    FinishTangents(c,samples,false);
}
// A full turn leaves a quaternion at minus its starting value (the same pose). Blending that into the
// next clip could take the long way round, so the track changes sign in the middle instead: key `mid`
// becomes a copy of the key before it with the opposite sign, a millionth of the clip later, and every
// later key is negated. The clip then ends on the same values it started from.
void CloseFullTurn(Clip& c,uint32_t bone) {
    const Track* t=Find(c,bone,1);
    if(!t || t->count<8) return;
    const Value &a=c.values[t->first], &b=c.values[t->first+t->count-1];
    float dot=0; for(int k=0;k<4;++k) dot+=a.pose[k]*b.pose[k];
    if(dot>=0) return;                                       // no full turn in this clip
    const uint32_t mid=t->first+t->count/2;
    c.values[mid]=c.values[mid-1];
    c.times[mid]=c.times[mid-1]+1e-6f;
    for(uint32_t i=mid;i<t->first+t->count;++i) for(int k=0;k<4;++k) { c.values[i].pose[k]=-c.values[i].pose[k]; c.values[i].tangent[k]=-c.values[i].tangent[k]; }
}

// ---- v5.37: aiming limbs by direction instead of guessed local axes ---------------------------------------------
// The arm poses before v5.37 were tuned by rotating a bone about one of its local axes read off small probe sheets,
// and some were wrong (the springy jump's "fist up" swung the arm out sideways). AimBones instead turns a bone so
// that its child joint points along a direction given in the chest's idle frame (+Y up, -Z forward, +X Santa's
// left), solving the local rotation from the clip's own forward kinematics. The hand and fingers follow unchanged.
size_t BoneAt(const std::vector<Bone>& bones,uint32_t hash) { for(size_t i=0;i<bones.size();++i) if(bones[i].hash==hash) return i; return bones.size(); }
void KeyPose(const Clip& c,const std::vector<Bone>& bones,uint32_t j,std::vector<Vec4>& positions,std::vector<Vec4>& rotations) {
    positions.assign(bones.size(),Vec4{0,0,0,1}); rotations.assign(bones.size(),Vec4{0,0,0,1});
    for(size_t i=0;i<bones.size();++i) {
        const auto* pos=Find(c,bones[i].hash,0);const auto* rot=Find(c,bones[i].hash,1);
        auto p=pos?c.values[pos->first+std::min(j,pos->count-1)].pose:Vec4{0,0,0,1};
        auto q=rot?Inverse(Unit(c.values[rot->first+std::min(j,rot->count-1)].pose)):Vec4{0,0,0,1};
        if(bones[i].parent>=0) {
            const size_t parent=size_t(bones[i].parent);
            p=Turn(p,rotations[parent]);
            for(int k=0;k<3;++k)p[k]+=positions[parent][k];
            q=Mul(rotations[parent],q);
        }
        positions[i]=p;rotations[i]=q;
    }
}
Vec4 Norm3(Vec4 v) { const float l=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]); if(l<1e-6f) return {0,1,0,0}; return {v[0]/l,v[1]/l,v[2]/l,0}; }
// The shortest rotation taking direction a onto direction b.
Vec4 FromTo(Vec4 a,Vec4 b) {
    a=Norm3(a); b=Norm3(b);
    const float d=a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
    if(d<-0.9999f) { Vec4 ax=std::fabs(a[0])<0.9f?Vec4{0,-a[2],a[1],0}:Vec4{a[2],0,-a[0],0}; ax=Norm3(ax); return {ax[0],ax[1],ax[2],0}; }
    return Unit({a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0],1.f+d});
}
struct Aim { uint32_t bone; Vec4 dir; float weight; };   // dir in the chest's idle frame; the child is the bone's first child
template<class F> void AimBones(Clip& c,const Clip& idle,const std::vector<Bone>& bones,uint32_t samples,bool cyclic,F aims) {
    std::vector<Vec4> ip,ir,pos,rot;
    KeyPose(idle,bones,0,ip,ir);
    const size_t chest=BoneAt(bones,spine1);
    std::vector<Aim> list;
    for(uint32_t j=0;j<samples;++j) {
        list.clear();
        aims(float(j)/float(samples-1),list);
        for(const Aim& a:list) {
            if(a.weight<=0.f) continue;
            const size_t bi=BoneAt(bones,a.bone);
            if(bi==bones.size() || bones[bi].parent<0) continue;
            size_t ci=bones.size();
            for(size_t k=bi+1;k<bones.size() && ci==bones.size();++k) if(bones[k].parent==int(bi)) ci=k;
            const Track* tr=Find(c,a.bone,1);
            if(ci==bones.size() || !tr || tr->count!=samples) continue;
            KeyPose(c,bones,j,pos,rot);
            const Vec4 frame=Mul(rot[chest],Inverse(ir[chest]));
            const Vec4 want=Norm3(Turn(Norm3(a.dir),frame));
            const Vec4 now=Norm3({pos[ci][0]-pos[bi][0],pos[ci][1]-pos[bi][1],pos[ci][2]-pos[bi][2],0});
            const Vec4 w=Nlerp({0,0,0,1},FromTo(now,want),std::min(a.weight,1.f),true);
            const Vec4 local=Mul(Inverse(rot[size_t(bones[bi].parent)]),Mul(w,rot[bi]));   // what forward kinematics uses
            Vec4 stored=Unit(Inverse(local));                                               // ... is the inverse of the key
            const Vec4& ref=j?c.values[tr->first+j-1].pose:c.values[tr->first].pose;
            float d=0; for(int k=0;k<4;++k) d+=stored[k]*ref[k];
            if(d<0) for(float& v:stored) v=-v;
            c.values[tr->first+j].pose=stored;
        }
    }
    if(cyclic) for(const Track& t:c.tracks) if(t.kind==1 && t.count==samples) c.values[t.first+samples-1].pose=c.values[t.first].pose;
    FinishTangents(c,samples,cyclic);
}
Vec4 Dir(float x,float y,float z) { return {x,y,z,0}; }
// A direction blended from keyed directions by weights (the weights need not add up to 1).
Vec4 Blend(std::initializer_list<std::pair<float,Vec4>> parts) {
    Vec4 s{0,0,0,0};
    for(const auto& p:parts) { const Vec4 d=Norm3(p.second); for(int k=0;k<3;++k) s[k]+=p.first*d[k]; }
    return Norm3(s);
}
}

// v5.37 pose checks: an elbow folded past 150 degrees, a hand inside the body, and (where asked) the free hand
// not raised: the kinds of mistakes a guessed axis makes.
std::vector<std::string> PoseProblems(const Clip& c,const Clip& idle,const std::vector<Bone>& bones,float armUpFrom,float armUpTo) {
    std::vector<std::string> out;
    auto at=[&](const char* n){ for(size_t i=0;i<bones.size();++i) if(bones[i].name==n) return i; return bones.size(); };
    const size_t lu=at("Bip01LUpperArm"),lf=at("Bip01LForearm"),lh=at("Bip01LHand"),ru=at("Bip01RUpperArm"),rf=at("Bip01RForearm"),rh=at("Bip01RHand");
    const size_t sp=at("Bip01Spine"),nk=at("Bip01Neck");
    if(lu==bones.size()||rh==bones.size()||sp==bones.size()||nk==bones.size()) return out;
    (void)idle;
    bool fold=false,inside=false,notUp=false;
    for(int k=0;k<=24;++k) {
        const float u=std::min(0.999f,float(k)/24.f);
        const auto p=JointPositions(c,bones,u);
        auto sub=[&](size_t a,size_t b){ return Norm3({p[a][0]-p[b][0],p[a][1]-p[b][1],p[a][2]-p[b][2],0}); };
        for(const auto& arm:{std::array<size_t,3>{lu,lf,lh},std::array<size_t,3>{ru,rf,rh}}) {
            const Vec4 a=sub(arm[1],arm[0]),b=sub(arm[2],arm[1]);
            const float bend=std::acos(std::clamp(a[0]*b[0]+a[1]*b[1]+a[2]*b[2],-1.f,1.f))*180.f/pi;
            if(bend>150.f && !fold) { fold=true; out.push_back("elbow folded past 150 degrees at phase "+std::to_string(u).substr(0,4)); }
            // The hand's distance from the spine-to-neck line.
            const Vec4 s0=p[sp],s1=p[nk],h=p[arm[2]];
            const Vec4 ax=Norm3({s1[0]-s0[0],s1[1]-s0[1],s1[2]-s0[2],0});
            const float t=(h[0]-s0[0])*ax[0]+(h[1]-s0[1])*ax[1]+(h[2]-s0[2])*ax[2];
            const float len=std::sqrt((s1[0]-s0[0])*(s1[0]-s0[0])+(s1[1]-s0[1])*(s1[1]-s0[1])+(s1[2]-s0[2])*(s1[2]-s0[2]));
            if(t>0.f && t<len) {
                float d2=0; for(int i=0;i<3;++i) { const float v=h[i]-(s0[i]+ax[i]*t); d2+=v*v; }
                if(std::sqrt(d2)<0.1f && !inside) { inside=true; out.push_back("a hand inside the body at phase "+std::to_string(u).substr(0,4)); }
            }
        }
        if(armUpFrom>=0.f && u>=armUpFrom && u<=armUpTo) {
            const Vec4 up=sub(lh,lu);
            const float ang=std::acos(std::clamp(up[1],-1.f,1.f))*180.f/pi;
            if(ang>40.f && !notUp) { notUp=true; out.push_back("free arm not raised (it points "+std::to_string(int(ang))+" degrees from straight up at phase "+std::to_string(u).substr(0,4)+")"); }
        }
    }
    return out;
}

Clip MakeDash(const Clip& idle,const std::vector<Bone>& bones,const DashStyle& d) {
    // Two moves, each usable on the ground or in the air (d.flip). The spin: a skater's twirl. Santa drops into a crouch, spins once on one boot with the other
    // leg tucked and his free arm flung out, leaning the way he travels. The flip: a tucked somersault
    // in the travel direction. The root never travels: the controller owns all movement.
    const uint32_t samples=37;
    const float len=std::max(0.001f,std::sqrt(d.side*d.side+d.forward*d.forward));
    const float F=std::max(0.f,d.forward/len), B=std::max(0.f,-d.forward/len), S=d.side/len, aS=std::fabs(S);
    const float lead=d.lead<0?-1.f:1.f;           // +1: the right leg is the free leg; a combo alternates it
    const float spin=aS>0.3f?(S>0?1.f:-1.f):lead; // side dashes turn into the dash, the others alternate
    // Tipping toward the travel direction, about a horizontal axis (root: 0+ pitches forward, 2- leans right).
    const float ax=(F-B), az=-S;
    auto Tip=[&](float degrees) { Vec4 q{ax*std::sin(degrees*pi/360.f),0,az*std::sin(degrees*pi/360.f),std::cos(degrees*pi/360.f)}; return q; };
    Clip c=Bake(idle,samples,0.30f,false,[&](const Track& t,float u,Vec4 p){
        if(t.kind!=1) return p;
        const float W=Smooth(0.f,0.10f,u)*(1.f-Smooth(0.10f,0.30f,u))*(d.air?0.4f:1.f);     // wind-up crouch
        const float P=Smooth(0.04f,0.24f,u)*(1.f-Smooth(0.74f,1.f,u));     // the held pose
        const float turn=Smooth(0.05f,0.92f,u);                            // share of the full turn done
        const float late=Smooth(0.25f,0.55f,u)*(1.f-Smooth(0.75f,1.f,u));  // follow-through
        const bool right=t.bone==rThigh||t.bone==rCalf||t.bone==rFoot||t.bone==rToe;
        if(d.flip) {
            if(t.bone==root)   return Mul(p,Tip(360.f*turn));
            if(t.bone==spine1) return Mul(p,Axis(2,-26.f*P));
            if(t.bone==head)   return Mul(p,Axis(2,-22.f*P));
            if(IsLegBone(t.bone)) {
                const float mine=right?1.f:-1.f, open=mine*lead>0?1.f:0.75f;   // one knee a little higher
                if(t.bone==lThigh||t.bone==rThigh) return Mul(p,Axis(2,98.f*P*open));
                if(t.bone==lCalf||t.bone==rCalf)   return Mul(p,Axis(2,112.f*P*open));
                if(t.bone==lFoot||t.bone==rFoot)   return Mul(p,Axis(2,-18.f*P));
                return p;
            }
            if(t.bone==lArm)     return Mul(Mul(p,Axis(2,38.f*P)),Axis(1,-18.f*P));
            if(t.bone==lForearm) return Mul(p,Axis(2,62.f*P));
            if(t.bone==rArm)     return Mul(p,Axis(1,10.f*P));
            if(t.bone==ponytail || t.bone==ponytail2) return Mul(p,Axis(2,(t.bone==ponytail?26.f:16.f)*late));
            return p;
        }
        if(t.bone==root)   return Mul(p,Mul(Axis(1,360.f*spin*turn),Tip(d.lean*0.8f*P+6.f*W)));
        if(t.bone==spine1) return Mul(Mul(p,Axis(0,14.f*spin*P)),Axis(2,-6.f*P));
        if(t.bone==head)   return Mul(p,Axis(0,18.f*spin*P));
        if(IsLegBone(t.bone)) {
            const float mine=right?1.f:-1.f;
            const bool free=mine*lead>0;                    // this leg is tucked; the other one carries the spin
            const float flex=24.f*W+(free?46.f:10.f)*P, knee=48.f*W+(free?86.f:22.f)*P, out=(free?16.f:4.f)*P;
            if(t.bone==lThigh||t.bone==rThigh) return Mul(Mul(p,Axis(1,-mine*out)),Axis(2,flex));
            if(t.bone==lCalf||t.bone==rCalf)   return Mul(p,Axis(2,knee));
            if(t.bone==lFoot||t.bone==rFoot)   return Mul(p,Axis(2,-(22.f*W+(free?-14.f:8.f)*P)));
            return p;
        }
        // The free arm is flung out by the spin; the sack swings out a little on the other side.
        if(t.bone==lArm)     return Mul(Mul(p,Axis(1,-62.f*P)),Axis(2,-10.f*W));
        if(t.bone==lForearm) return Mul(p,Axis(2,18.f*P));
        if(t.bone==rArm)     return Mul(p,Axis(1,24.f*P));
        if(t.bone==ponytail || t.bone==ponytail2) return Mul(p,Axis(1,-(t.bone==ponytail?24.f:15.f)*spin*late));
        return p;
    });
    if(d.flip) {
        // Turn about the middle of the body, and rise so the head clears the ground (a small hop when it starts on the ground).
        PinBone(c,idle,bones,spine,samples);
        if(const Track* rp=Find(c,root,0)) {
            for(uint32_t j=0;j<samples;++j) c.values[rp->first+j].pose[1]+=(d.air?0.22f:0.34f)*std::sin(pi*Smooth(0.05f,0.92f,float(j)/float(samples-1)));
            FinishTangents(c,samples,false);
        }
    }
    else if(!d.air) GroundBoots(c,idle,bones,samples,false,1.f);
    if(d.flip && !d.air) GroundBoots(c,idle,bones,samples,false,0.f);   // the boots may leave the floor, not sink into it
    CloseFullTurn(c,root);
    return c;
}

float PlantPhase(const Clip& c,const std::vector<Bone>& bones,bool rightLeg) {
    // Height of the leg's lowest boot bone through the cycle; the plant is where it comes down to within
    // a quarter of its travel above its lowest point, after its highest point.
    const int n=100;
    std::vector<float> h(n,0.f);
    for(int i=0;i<n;++i) {
        const auto pose=JointPositions(c,bones,float(i)/float(n));
        float y=std::numeric_limits<float>::max();
        for(size_t b=0;b<bones.size();++b) {
            const uint32_t id=bones[b].hash;
            if(rightLeg?(id==rFoot||id==rToe):(id==lFoot||id==lToe)) y=std::min(y,pose[b][1]);
        }
        h[size_t(i)]=y;
    }
    int top=0; float lo=h[0];
    for(int i=0;i<n;++i) { if(h[size_t(i)]>h[size_t(top)]) top=i; lo=std::min(lo,h[size_t(i)]); }
    const float limit=lo+0.25f*(h[size_t(top)]-lo);
    for(int k=1;k<=n;++k) if(h[size_t((top+k)%n)]<=limit) return float((top+k)%n)/float(n);
    return 0.25f;
}


void SetStrafeTurn(Clip& c,const Clip& walk,int direction,const StrafeStyle& style,float amount) {
    const float dir=direction<0?-1.f:1.f, a=std::clamp(amount,0.f,1.f);
    for(Track& t:c.tracks) {
        if(t.kind!=1 || (t.bone!=root && t.bone!=spine1 && t.bone!=head) || t.count<3) continue;
        const Track* src=Find(walk,t.bone,1);
        if(!src) continue;
        for(uint32_t j=0;j<t.count;++j) {
            const float u=c.times[t.first+j];
            Vec4 p=Sample(walk,*src,std::min(u,0.9999f));
            const float sway=std::sin(2.f*pi*u);
            if(t.bone==root)        p=Mul(p,Mul(Axis(1,-dir*style.hipTurn*a),Axis(2,-dir*style.lean*a)));
            else if(t.bone==spine1) p=Mul(p,Axis(0,(dir*style.hipTurn*style.chestBack+style.sway*sway)*a));
            else                    p=Mul(p,Axis(0,dir*style.hipTurn*style.headBack*a));
            const Vec4 ref=j?c.values[t.first+j-1].pose:Sample(walk,*src,0.f);
            float dot=0; for(int k=0;k<4;++k) dot+=p[k]*ref[k];
            if(dot<0) for(float& v:p) v=-v;
            c.values[t.first+j].pose=p;
        }
        if(c.loop) c.values[t.first+t.count-1].pose=c.values[t.first].pose;
        const uint32_t n=t.count;
        for(uint32_t j=0;j<n;++j) {
            const uint32_t prev=j?j-1:n-2, next=j+1<n?j+1:1;
            const float dt=2.f/float(n-1);
            for(int k=0;k<4;++k) c.values[t.first+j].tangent[k]=(c.values[t.first+next].pose[k]-c.values[t.first+prev].pose[k])/dt;
        }
    }
}

float StanceSpeed(const Clip& c,const std::vector<Bone>& bones) {
    // Per boot: its lowest height over the cycle; while within 2 cm of it the boot is planted, and its
    // horizontal speed relative to the root then is how fast the ground passes under Santa.
    const int n=120;
    std::vector<std::vector<Vec4>> poses(n);
    for(int i=0;i<n;++i) poses[size_t(i)]=JointPositions(c,bones,float(i)/float(n));
    std::vector<float> speeds;
    for(const uint32_t foot:{lFoot,rFoot}) {
        size_t fi=bones.size();
        for(size_t b=0;b<bones.size();++b) if(bones[b].hash==foot) fi=b;
        if(fi==bones.size()) continue;
        float lo=1e9f; for(int i=0;i<n;++i) lo=std::min(lo,poses[size_t(i)][fi][1]);
        for(int i=0;i<n;++i) {
            const auto& a=poses[size_t(i)]; const auto& b=poses[size_t((i+1)%n)];
            if(a[fi][1]>lo+0.02f || b[fi][1]>lo+0.02f) continue;
            const float dx=(b[fi][0]-b[0][0])-(a[fi][0]-a[0][0]), dz=(b[fi][2]-b[0][2])-(a[fi][2]-a[0][2]);
            speeds.push_back(std::sqrt(dx*dx+dz*dz)*float(n)/std::max(0.001f,c.duration));
        }
    }
    if(speeds.empty()) return 0.f;
    std::sort(speeds.begin(),speeds.end());
    return speeds[speeds.size()/2];
}

namespace {
// q^k for a unit quaternion: the same axis, k times the angle.
Vec4 Pow(Vec4 q,float k) {
    q=Unit(q); if(q[3]<0) for(float& v:q) v=-v;
    const float w=std::clamp(q[3],-1.f,1.f), s=std::sqrt(std::max(0.f,1.f-w*w));
    if(s<1e-6f) return {0,0,0,1};
    const float half=std::acos(w)*k, sh=std::sin(half)/s;
    return {q[0]*sh,q[1]*sh,q[2]*sh,std::cos(half)};
}
// Average pose of every track over a looping clip (rotations: sign-aligned sum, normalized).
struct Means { std::vector<Vec4> v; };
Means TrackMeans(const Clip& c,int n=48) {
    Means m; m.v.resize(c.tracks.size());
    for(size_t i=0;i<c.tracks.size();++i) {
        Vec4 sum{0,0,0,0}; const Vec4 first=Sample(c,c.tracks[i],0.f);
        for(int s=0;s<n;++s) {
            Vec4 p=Sample(c,c.tracks[i],float(s)/float(n));
            if(c.tracks[i].kind==1) { p=Unit(p); float d=0; for(int k=0;k<4;++k) d+=p[k]*first[k]; if(d<0) for(float& x:p) x=-x; }
            for(int k=0;k<4;++k) sum[k]+=p[k];
        }
        if(c.tracks[i].kind==1) m.v[i]=Unit(sum); else { for(float& x:sum) x/=float(n); m.v[i]=sum; }
    }
    return m;
}
// Scales a rotation's swing around the track's average pose (k > 1 livelier, < 1 calmer).
Vec4 Swing(const Vec4& mean,const Vec4& p,float k) {
    if(std::fabs(k-1.f)<1e-4f) return p;
    return Mul(mean,Pow(Mul(Inverse(mean),Unit(p)),k));
}
size_t TrackIndex(const Clip& c,const Track& t) { return size_t(&t-c.tracks.data()); }
// Which leg is ahead through a loop: +1 the left boot fully forward, -1 the right (from the boot
// positions along the body's forward axis, -Z), at `samples` evenly spaced phases.
std::vector<float> LegLead(const Clip& c,const std::vector<Bone>& bones,uint32_t samples) {
    size_t lf=bones.size(),rf=bones.size();
    for(size_t b=0;b<bones.size();++b){ if(bones[b].hash==lFoot) lf=b; if(bones[b].hash==rFoot) rf=b; }
    std::vector<float> f(samples,0.f);
    if(lf==bones.size()||rf==bones.size()) return f;
    float big=1e-4f;
    for(uint32_t j=0;j<samples;++j) {
        const auto pose=JointPositions(c,bones,std::min(float(j)/float(samples-1),0.9999f));
        f[j]=pose[rf][2]-pose[lf][2];   // > 0: the left boot is further forward (-Z)
        big=std::max(big,std::fabs(f[j]));
    }
    for(float& v:f) v/=big;
    return f;
}
float At(const std::vector<float>& f,float u) { if(f.empty()) return 0.f; const float x=std::clamp(u,0.f,1.f)*float(f.size()-1); const size_t i=std::min(size_t(x),f.size()-2); const float t=x-float(i); return f[i]*(1.f-t)+f[i+1]*t; }
}

Clip MakeRun(const Clip& walk,const Clip& idle,const std::vector<Bone>& bones,const RunStyle& s) {
    const uint32_t samples=49;
    const Means m=TrackMeans(walk);
    // Hips twist with the legs (the hip of the leg in front goes forward) and the shoulders twist the
    // other way, past square: the counter-rotation of a real run that the stock cycle barely has.
    const std::vector<float> lead=LegLead(walk,bones,97);
    // v5.37 follow-through: the hat chain and the sack's bones (and the forearms, a little) trail the body.
    // Each bone further down the hat / sack chain trails a little more (a wave down the chain); only the first one
    // swings wider (a wider swing on every bone multiplied down the chain and whipped the hat around).
    std::vector<std::pair<uint32_t,int>> trailing;   // bone, depth in its chain
    for(size_t i=0;i<bones.size();++i) {
        const Bone& b=bones[i];
        if(b.name.find("Ponytail")==std::string::npos && b.name.rfind("Box",0)!=0) continue;
        int depth=0;
        for(int p=b.parent;p>=0;p=bones[size_t(p)].parent) {
            const std::string& n=bones[size_t(p)].name;
            if(n.find("Ponytail")==std::string::npos && n.rfind("Box",0)!=0) break;
            ++depth;
        }
        trailing.push_back({b.hash,depth});
    }
    auto depthOf=[&](uint32_t h){ for(const auto& t:trailing) if(t.first==h) return t.second; return -1; };
    auto lagged=[&](const Track& t,float u,float lag){ float v=u-lag; if(v<0.f) v+=1.f; return Sample(walk,t,std::min(v,0.9999f)); };
    Clip c=Bake(walk,samples,walk.duration,true,[&](const Track& t,float u,Vec4 p){
        const Vec4& mean=m.v[TrackIndex(walk,t)];
        if(t.kind==0) {
            if(t.bone==root) p[1]=mean[1]+(p[1]-mean[1])*s.bounce;
            return p;
        }
        const float f=At(lead,u);
        if(s.lag>0.f) {
            if(const int dp=depthOf(t.bone); dp>=0) return Swing(mean,lagged(t,u,s.lag*(1.f+0.4f*float(dp))),dp==0?s.hatSwing:1.f);
            if(t.bone==lForearm) return Mul(Swing(mean,lagged(t,u,0.5f*s.lag),s.armSwing),Axis(2,s.elbow));
            if(t.bone==rForearm) return Mul(Swing(mean,lagged(t,u,0.5f*s.lag),s.sackSwing),Axis(2,0.6f*s.elbow));
        }
        // v5.37 heel -> toe: the boot in front lands toes up (heel first), the one behind pushes off toes down.
        // (foot: 2- toes up; f > 0: the left boot is ahead.)
        if(s.footRoll>0.f) {
            if(t.bone==lFoot) return Mul(p,Axis(2,-s.footRoll*f));
            if(t.bone==rFoot) return Mul(p,Axis(2,s.footRoll*f));
        }
        if(t.bone==root)                         return Mul(Mul(p,Axis(0,s.lean)),Axis(1,-s.hipTwist*f));
        if(t.bone==spine1)                       return Mul(Swing(mean,p,s.chestSwing),Axis(0,s.hipTwist*1.6f*f));   // counters root Axis(1,-x) (see MakeStrafe)
        if(t.bone==head || t.bone==neck)         return Swing(mean,p,s.headSwing);
        // v5.26: both forearms held bent (elbow) on top of the swing.
        if(t.bone==lArm)                         return Swing(mean,p,s.armSwing);
        if(t.bone==lForearm)                     return Mul(Swing(mean,p,s.armSwing),Axis(2,s.elbow));
        if(t.bone==lClavicle)                    return Swing(mean,p,1.f+(s.armSwing-1.f)*0.5f);
        if(t.bone==rArm)                         return Swing(mean,p,s.sackSwing);
        if(t.bone==rForearm)                     return Mul(Swing(mean,p,s.sackSwing),Axis(2,0.6f*s.elbow));
        if(t.bone==ponytail || t.bone==ponytail2) return Swing(mean,p,1.3f);
        // Longer strides: at the stock stride the boots pass at about half the run speed (VisualScaling 1.5),
        // so the stock run slides; matching it by rate alone gives a frantic 9 steps per second.
        if(t.bone==lThigh || t.bone==rThigh)     return Swing(mean,p,s.stride);
        if(t.bone==lCalf || t.bone==rCalf)       return Swing(mean,p,s.knee>=0.f?s.knee:1.f+(s.stride-1.f)*0.6f);
        return p;
    });
    GroundBoots(c,idle,bones,samples,true,0.f);   // the bigger bounce must not push a boot into the floor
    return c;
}

Clip MakeStrafe(const Clip& walk,int direction,const StrafeStyle& style,const Clip* idle,const std::vector<Bone>* bones) {
    // The game's own run cycle with the hips turned toward the way Santa travels and the chest and head
    // turned back toward where he faces. The legs keep the run's hops and timing, now along the travel
    // direction, the step events stay where the boots land, and the arms, sack and hat keep the run's
    // bounce. v5.7: the run's longer stride (style.stride), so at the speed that keeps the boots on the
    // ground the steps aren't hurried (the stock stride needed ~7.5 steps a second at strafe speed).
    const uint32_t samples=49;
    const float dir=direction<0?-1.f:1.f;         // +1: Santa moves to his right
    const Means m=TrackMeans(walk);
    Clip c=Bake(walk,samples,walk.duration,true,[&](const Track& t,float u,Vec4 p){
        if(t.kind!=1) return p;
        const float sway=std::sin(2.f*pi*u);      // one sway per two steps
        const Vec4& mean=m.v[TrackIndex(walk,t)];
        if(t.bone==root)   return Mul(p,Mul(Axis(1,-dir*style.hipTurn),Axis(2,-dir*style.lean)));
        if(t.bone==spine1) return Mul(p,Axis(0,dir*style.hipTurn*style.chestBack+style.sway*sway));
        if(t.bone==head)   return Mul(p,Axis(0,dir*style.hipTurn*style.headBack));
        if(t.bone==lThigh || t.bone==rThigh) return Swing(mean,p,style.stride);
        if(t.bone==lCalf || t.bone==rCalf)   return Swing(mean,p,1.f+(style.stride-1.f)*0.6f);
        return p;
    });
    if(idle && bones && std::fabs(style.stride-1.f)>0.01f) GroundBoots(c,*idle,*bones,samples,true,0.f);   // longer steps must not push a boot into the floor
    return c;
}

Clip MakeSidestep(const Clip& walk,int direction,const Clip& idle,const std::vector<Bone>& bones,int style) {
    if(style==2) return MakeJigStep(idle,walk,bones,direction);
    if(style==1) return MakeStrafe(walk,direction,{},&idle,&bones);
    const Clip base=MakeRun(walk,idle,bones,StrafeRunStyle());
    return MakeStrafe(base,direction,{},&idle,&bones);
}

Clip MakeJigStep(const Clip& idle,const Clip& walk,const std::vector<Bone>& bones,int direction,const JigStyle& style) {
    // v5.0-v5.3's sidestep, restored as the "Classic jig" (v5.11; the user missed it). A sidestep on the
    // walk cycle's own timing. From the stock walk, per leg: where the boot is in its stride (-1 behind ..
    // +1 in front) and how high it is lifted. Both legs only open outward: the leading leg reaches out
    // while lifted and is pulled back under the body while planted; the trailing leg is pushed out while
    // planted and closes while lifted. They never cross.
    const uint32_t samples=49;
    const float dir=direction<0?-1.f:1.f;         // +1: Santa moves to his right
    int hip[2]={-1,-1}, toe[2]={-1,-1};           // 0 left, 1 right
    for(size_t i=0;i<bones.size();++i) {
        if(bones[i].hash==lThigh) hip[0]=int(i);
        if(bones[i].hash==rThigh) hip[1]=int(i);
        if(bones[i].hash==lToe) toe[0]=int(i);
        if(bones[i].hash==rToe) toe[1]=int(i);
    }
    if(hip[0]<0||hip[1]<0||toe[0]<0||toe[1]<0) throw std::runtime_error("leg bones not found");
    std::vector<float> stride[2], lift[2];
    float maxStride=0.01f, maxLift=0.001f, floor=std::numeric_limits<float>::max();
    for(uint32_t j=0;j<samples;++j) {
        const auto pose=JointPositions(walk,bones,j+1==samples?0.f:float(j)/float(samples-1));
        for(int s=0;s<2;++s) {
            const Vec4 &h=pose[size_t(hip[s])], &f=pose[size_t(toe[s])];
            stride[s].push_back(std::atan2(h[2]-f[2],h[1]-f[1]));
            lift[s].push_back(f[1]);
            maxStride=std::max(maxStride,std::fabs(stride[s].back()));
            floor=std::min(floor,f[1]);
        }
    }
    for(int s=0;s<2;++s) for(float& v:lift[s]) { v-=floor; maxLift=std::max(maxLift,v); }
    Clip c=Bake(idle,samples,walk.duration,true,[&](const Track& t,float u,Vec4 p){
        const uint32_t j=std::min(samples-1,uint32_t(u*float(samples-1)+0.5f));
        if(t.kind!=1) return p;
        if(IsLegBone(t.bone)) {
            const int s=t.bone==rThigh||t.bone==rCalf||t.bone==rFoot||t.bone==rToe?1:0;
            const float mine=s?1.f:-1.f;
            const float n=stride[s][j]/maxStride, up=lift[s][j]/maxLift;
            const bool leading=mine*dir>0;
            const float out=style.stride*(leading?(n+1.f)*0.5f:(1.f-n)*0.5f);
            if(t.bone==lThigh||t.bone==rThigh) return Mul(Mul(p,Axis(1,-mine*out)),Axis(2,style.kneeLift*0.45f*up));
            if(t.bone==lCalf||t.bone==rCalf)   return Mul(p,Axis(2,style.kneeLift*up));
            if(t.bone==lFoot||t.bone==rFoot)   return Mul(p,Axis(2,-style.kneeLift*0.5f*up));
            return p;
        }
        const float sway=std::sin(2.f*pi*u);      // one sway per two steps
        if(t.bone==root)   return Mul(p,Axis(2,-dir*style.lean));
        if(t.bone==pelvis) return Mul(p,Axis(0,3.f*sway));
        if(t.bone==spine)  return p;              // the legs hang from it
        // Everything above the hips keeps part of the walk's swing, so the arms, head and hat stay alive.
        if(const Track* w=Find(walk,t.bone,1)) p=Nlerp(p,Sample(walk,*w,j+1==samples?0.f:u),style.upperBody,true);
        if(t.bone==spine1) p=Mul(p,Axis(1,-dir*style.lean*0.6f));   // the chest stays a little more upright
        return p;
    });
    GroundBoots(c,idle,bones,samples,true,1.f);
    return c;
}

Clip MakeBackpedal(const Clip& walk,const Clip& idle,const std::vector<Bone>& bones,const BackStyle& s) {
    const uint32_t samples=49;
    const Means m=TrackMeans(walk);
    const std::vector<float> lead=LegLead(walk,bones,97);
    Clip c=Bake(walk,samples,walk.duration,true,[&](const Track& t,float u,Vec4){
        // Backwards in time, like the game's own backward walk (the run played at a negative rate).
        Vec4 p=Sample(walk,t,1.f-u);
        if(t.kind==0) return p;
        const Vec4& mean=m.v[TrackIndex(walk,t)];
        const float f=At(lead,1.f-u);   // the same legs, backwards in time
        if(t.bone==root)                         return Mul(Mul(p,Axis(0,-1.5f)),Axis(1,-3.f*f));
        if(t.bone==spine1)                       return Mul(Mul(Swing(mean,p,0.8f),Axis(2,s.chestBack)),Axis(0,3.f*1.5f*f));
        if(t.bone==head || t.bone==neck)         return Swing(mean,p,s.headSwing);
        if(t.bone==lThigh || t.bone==rThigh)     return Swing(mean,p,s.stride);
        if(t.bone==lCalf || t.bone==rCalf || t.bone==lFoot || t.bone==rFoot) return Swing(mean,p,0.5f+0.5f*s.stride);
        if(t.bone==lArm)                         return Mul(Swing(mean,p,s.armSwing),Axis(1,-s.armsOut));
        if(t.bone==lForearm || t.bone==lClavicle) return Swing(mean,p,s.armSwing);
        if(t.bone==rArm || t.bone==rForearm)     return Swing(mean,p,0.5f+0.5f*s.armSwing);
        return p;
    });
    GroundBoots(c,idle,bones,samples,true,0.f);
    return c;
}

LeanTrack PrepareLean(const Clip& c) {
    LeanTrack t;
    if(const Track* r=Find(c,root,1)) {
        t.first=r->first; t.count=r->count;
        for(uint32_t j=0;j<r->count;++j) t.base.push_back(c.values[r->first+j].pose);
    }
    return t;
}
void ApplyLean(Clip& c,const LeanTrack& t,float rightDegrees) {
    if(!t.count || t.first+t.count>c.values.size() || t.base.size()!=t.count) return;
    const Vec4 tilt=Axis(2,-rightDegrees);   // root: 2- leans right
    for(uint32_t j=0;j<t.count;++j) c.values[t.first+j].pose=Mul(t.base[j],tilt);
    // Tangents of this track only (FinishTangents' cyclic rule).
    const uint32_t n=t.count;
    for(uint32_t j=0;j<n;++j) {
        const uint32_t prev=j?j-1:n-2, next=j+1<n?j+1:1;
        const float dt=2.f/float(n-1);
        for(int k=0;k<4;++k) c.values[t.first+j].tangent[k]=(c.values[t.first+next].pose[k]-c.values[t.first+prev].pose[k])/dt;
    }
}
// Dev: one test rotation per frame, to read each joint's local axes off a contact sheet.
// ---- v5.24 movement-set moves ------------------------------------------------------------------------
namespace {
bool IsRight(uint32_t b) { return b==rThigh||b==rCalf||b==rFoot||b==rToe; }
// The tuck shared by the pound, the ball and the kick: knees to the chest, the back rounded, the head
// down, the free arm around the shins (the sack arm hugs in a little). k: 0 none .. 1 tight.
Vec4 Tuck(const Track& t,Vec4 p,float k) {
    if(t.bone==spine1) return Mul(p,Axis(2,-34.f*k));
    if(t.bone==head)   return Mul(p,Axis(2,-26.f*k));
    if(t.bone==lThigh||t.bone==rThigh) return Mul(p,Axis(2,112.f*k));
    if(t.bone==lCalf||t.bone==rCalf)   return Mul(p,Axis(2,128.f*k));
    if(t.bone==lFoot||t.bone==rFoot)   return Mul(p,Axis(2,-16.f*k));
    if(t.bone==lArm)     return Mul(Mul(p,Axis(2,48.f*k)),Axis(1,-8.f*k));
    if(t.bone==lForearm) return Mul(p,Axis(2,74.f*k));
    if(t.bone==rArm)     return Mul(p,Axis(1,10.f*k));
    return p;
}
// A crouch on the boots: thighs forward, knees bent, the feet turned back flat (foot = thigh - knee).
Vec4 Squat(const Track& t,Vec4 p,float k,float depth) {
    const float thigh=78.f*depth, knee=124.f*depth;
    if(t.bone==lThigh||t.bone==rThigh) return Mul(p,Axis(2,thigh*k));
    if(t.bone==lCalf||t.bone==rCalf)   return Mul(p,Axis(2,knee*k));
    if(t.bone==lFoot||t.bone==rFoot)   return Mul(p,Axis(2,-(knee-thigh)*k));
    if(t.bone==root)   return Mul(p,Axis(0,18.f*depth*k));
    if(t.bone==spine1) return Mul(p,Axis(2,-16.f*depth*k));
    if(t.bone==head)   return Mul(p,Axis(2,12.f*depth*k));   // eyes stay ahead
    return p;
}
// Moves the root so the lowest joint of the whole body rests on the floor (the ball rolls on it).
void GroundBody(Clip& c,const Clip& idle,const std::vector<Bone>& bones,uint32_t samples) {
    const Track* rootPos=Find(c,root,0);
    if(!rootPos || rootPos->count!=samples) return;
    const float floor=LowestBoot(KeyPositions(idle,bones,0),bones);
    for(uint32_t j=0;j<samples;++j) {
        const auto pose=KeyPositions(c,bones,j);
        float low=std::numeric_limits<float>::max();
        for(const auto& v:pose) low=std::min(low,v[1]);
        c.values[rootPos->first+j].pose[1]+=floor-low;
    }
    FinishTangents(c,samples,false);
}
Clip Flip(const Clip& idle,const std::vector<Bone>& bones,float side,float forward,float duration) {
    DashStyle st; st.air=true; st.flip=true; st.side=side; st.forward=forward;
    Clip c=MakeDash(idle,bones,st);
    c.duration=duration;
    return c;
}
}

const char* MoveClipName(int id) {
    static const char* names[kMvCount]={"crouch","jump2","jump3","longjump","backflip","sideflip_left","sideflip_right","wallkick",
                                        "pound_spin","pound_drop","pound_land","skid","ball","jumpup","land",
                                        "hang","climb","roll","sidehop_left","sidehop_right","guard","swipe1","swipe2","slam","spin_attack",
                                        "jump_attack","jump_attack_land","knockback","ready","whirl","slide","flop","flop_land","jump_arc","settle","finish",
                                        "glide","glide_right","glide_left","glide_back","dive","dive_right","dive_left","dive_back","wall_slide"};
    return id>=0 && id<kMvCount ? names[id] : "none";
}
bool MoveClipLoops(int id) { return id==kMvBall; }

Clip MakeMove(int id,const Clip& idle,const std::vector<Bone>& bones) {
    switch(id) {
    case kMvJump3:     return Flip(idle,bones,0.f,1.f,0.6f);    // tucked forward somersault (phase = the rise)
    case kMvBack:      return Flip(idle,bones,0.f,-1.f,0.7f);   // backward
    case kMvWall:      return MakeStunt(id,idle,bones);
    case kMvGlide:     return MakeGlide(idle,bones,0.f);
    case kMvGlideR:    return MakeGlide(idle,bones,90.f);
    case kMvGlideL:    return MakeGlide(idle,bones,-90.f);
    case kMvGlideB:    return MakeGlide(idle,bones,180.f);
    case kMvSideL:     return Flip(idle,bones,-1.f,0.f,0.6f);   // cartwheel
    case kMvSideR:     return Flip(idle,bones,1.f,0.f,0.6f);
    case kMvPoundSpin: return Flip(idle,bones,0.f,1.f,0.25f);
    case kMvRoll: { DashStyle st; st.flip = true; st.air = false; st.forward = 1.f; Clip c = MakeDash(idle, bones, st); c.duration = 0.4f; return c; }   // v5.30: a forward roll on the ground
    default: break;
    }
    if(id==kMvBall) {
        // One forward roll per cycle in the tight tuck, turning about the middle of the body, resting on the floor.
        const uint32_t samples=37;
        Clip c=Bake(idle,samples,0.5f,false,[&](const Track& t,float u,Vec4 p){
            if(t.kind!=1) return p;
            if(t.bone==root) return Mul(p,Axis(0,360.f*u));
            return Tuck(t,p,1.f);
        });
        PinBone(c,idle,bones,spine,samples);
        GroundBody(c,idle,bones,samples);
        CloseFullTurn(c,root);   // ends on the values it starts with: it loops without a seam
        c.loop=1;
        return c;
    }
    const uint32_t samples=25;
    float duration=0.3f;
    switch(id) {
    case kMvCrouch: case kMvSkid: duration=0.15f; break;   // the pose builds up, then is held (phase 1)
    case kMvLong: duration=0.2f; break;
    case kMvJump2: duration=0.5f; break;
    case kMvKick: duration=0.4f; break;
    case kMvPoundDrop: duration=0.1f; break;
    case kMvPoundLand: duration=0.3f; break;
    case kMvJumpUp: duration=0.25f; break;
    case kMvLand: duration=0.22f; break;
    case kMvHang: case kMvGuard: case kMvReady: duration=0.15f; break;            // held
    case kMvJumpAtk: duration=0.2f; break;                          // held
    case kMvClimb: duration=0.55f; break;
    case kMvSideHopL: case kMvSideHopR: duration=0.35f; break;
    case kMvSwipe1: case kMvSwipe2: duration=0.35f; break;
    case kMvSlam: duration=0.45f; break;
    case kMvSpinAtk: duration=0.5f; break;
    case kMvJumpAtkLand: duration=0.25f; break;
    case kMvKnock: duration=0.35f; break;
    case kMvWhirl: duration=0.45f; break;                           // v5.36 Whirlwind
    case kMvSlide: case kMvFlop: duration=0.15f; break;             // held
    case kMvFlopLand: duration=0.35f; break;
    case kMvJumpArc: duration=1.f; break;                           // v5.37: phase-driven (vy)
    case kMvSettle: duration=0.4f; break;
    default: break;
    }
    Clip c=Bake(idle,samples,duration,false,[&](const Track& t,float u,Vec4 p){
        if(t.kind!=1) return p;
        const float mine=IsRight(t.bone)?1.f:-1.f;
        switch(id) {
        case kMvCrouch:
            return Squat(t,p,Smooth(0.f,1.f,u),1.f);
        case kMvSkid: {
            // Leaning back with the front (left) boot braced ahead, the free arm thrown out for balance.
            const float k=Smooth(0.f,1.f,u);
            if(t.bone==root)   return Mul(p,Axis(0,-22.f*k));
            if(t.bone==spine1) return Mul(p,Axis(2,-10.f*k));
            if(t.bone==lThigh) return Mul(p,Axis(2,38.f*k));
            if(t.bone==lCalf)  return Mul(p,Axis(2,8.f*k));
            if(t.bone==lFoot)  return Mul(p,Axis(2,-24.f*k));
            if(t.bone==rThigh) return Mul(p,Axis(2,-6.f*k));
            if(t.bone==rCalf)  return Mul(p,Axis(2,52.f*k));
            if(t.bone==rFoot)  return Mul(p,Axis(2,-30.f*k));
            if(t.bone==lArm)   return Mul(p,Axis(1,-72.f*k));
            if(t.bone==rArm)   return Mul(p,Axis(1,26.f*k));
            return p;
        }
        case kMvLong: {
            // A dive: the body tipped level, the free arm reaching ahead, the legs together behind, toes pointed.
            const float k=Smooth(0.f,1.f,u);
            if(t.bone==root)   return Mul(p,Axis(0,82.f*k));
            if(t.bone==spine1) return Mul(p,Axis(2,4.f*k));    // chest barely up: the whole body is the arrow
            if(t.bone==head)   return Mul(p,Axis(2,24.f*k));   // looking ahead, not at the floor
            // (v5.37: the free arm is aimed after the bake: Axis(2,150) folded it back against the belly.)
            if(t.bone==rArm)   return Mul(p,Axis(1,18.f*k));
            if(t.bone==lThigh||t.bone==rThigh) return Mul(Mul(p,Axis(2,-14.f*k)),Axis(1,mine*4.f*k));
            if(t.bone==lCalf||t.bone==rCalf)   return Mul(p,Axis(2,16.f*k));
            if(t.bone==lFoot||t.bone==rFoot)   return Mul(p,Axis(2,34.f*k));
            return p;
        }
        case kMvJump2: {
            // A bigger hop: the free arm flung high, the legs split front and back, then back to the jump pose.
            const float k=Smooth(0.f,0.25f,u)*(1.f-Smooth(0.65f,1.f,u));
            if(t.bone==lArm)   return Mul(p,Axis(1,-130.f*k));
            if(t.bone==lForearm) return Mul(p,Axis(2,-20.f*k));
            if(t.bone==rArm)   return Mul(p,Axis(1,30.f*k));
            if(t.bone==spine1) return Mul(p,Axis(2,10.f*k));
            if(t.bone==head)   return Mul(p,Axis(2,8.f*k));
            if(t.bone==lThigh) return Mul(p,Axis(2,52.f*k));
            if(t.bone==lCalf)  return Mul(p,Axis(2,40.f*k));
            if(t.bone==rThigh) return Mul(p,Axis(2,-34.f*k));
            if(t.bone==rCalf)  return Mul(p,Axis(2,58.f*k));
            return p;
        }
        case kMvKick: {
            // Pressed against the wall (a quick half tuck), then spread wide pushing off it.
            const float press=Smooth(0.f,0.12f,u)*(1.f-Smooth(0.12f,0.3f,u));
            const float spread=Smooth(0.15f,0.35f,u)*(1.f-Smooth(0.75f,1.f,u));
            p=Tuck(t,p,0.5f*press);
            if(t.bone==root)   return Mul(p,Axis(0,-14.f*spread));
            if(t.bone==spine1) return Mul(p,Axis(2,12.f*spread));
            if(t.bone==lArm)   return Mul(p,Axis(1,-85.f*spread));
            if(t.bone==rArm)   return Mul(p,Axis(1,35.f*spread));
            if(t.bone==lThigh||t.bone==rThigh) return Mul(Mul(p,Axis(1,-mine*24.f*spread)),Axis(2,-10.f*spread));
            if(t.bone==lCalf||t.bone==rCalf)   return Mul(p,Axis(2,20.f*spread));
            return p;
        }
        case kMvPoundDrop:
            return Tuck(t,p,0.8f);
        case kMvPoundLand: {
            // The impact: from the tuck straight into a deep squat, arms out, then up again.
            const float k=1.f-Smooth(0.35f,1.f,u), tuck=1.f-Smooth(0.f,0.15f,u);
            p=Tuck(t,p,0.8f*tuck);
            p=Squat(t,p,k*(1.f-tuck),1.1f);
            if(t.bone==lArm) return Mul(p,Axis(1,-45.f*k));
            if(t.bone==rArm) return Mul(p,Axis(1,20.f*k));
            return p;
        }
        case kMvJumpUp: {
            // The springy jump: the free arm punched straight up, one knee high, the other leg trailing with the toes
            // pointed, the chest a little back and the eyes up. Held while Santa rises.
            // v5.37: the arms are aimed after the bake (AimBones): Axis(1,-150) on the upper arm swung it out sideways.
            const float k=Smooth(0.f,1.f,u);
            if(t.bone==spine1)   return Mul(p,Axis(2,8.f*k));
            if(t.bone==head)     return Mul(p,Axis(2,10.f*k));
            if(t.bone==lThigh)   return Mul(p,Axis(2,78.f*k));
            if(t.bone==lCalf)    return Mul(p,Axis(2,96.f*k));
            if(t.bone==lFoot)    return Mul(p,Axis(2,-18.f*k));
            if(t.bone==rThigh)   return Mul(p,Axis(2,-14.f*k));
            if(t.bone==rCalf)    return Mul(p,Axis(2,26.f*k));
            if(t.bone==rFoot)    return Mul(p,Axis(2,22.f*k));
            return p;
        }
        case kMvLand: {
            // A quick give at the knees on landing, the free arm out a little for balance, then up again.
            // v5.37: the arms come down from the fall pose (aimed after the bake), the hat follows through.
            const float k=Smooth(0.f,0.3f,u)*(1.f-Smooth(0.45f,1.f,u));
            p=Squat(t,p,k,0.6f);
            return p;
        }
        case kMvJumpArc: {
            // v5.37 the Lively jump, phase-driven by the vertical speed: take-off (0) -> rise -> top (0.5) -> fall (1).
            // Body and legs here; the arms and the hat are aimed after the bake. (foot: 2- toes up, + pointed.)
            const float off=1.f-Smooth(0.f,0.16f,u);
            const float rise=Smooth(0.04f,0.2f,u)*(1.f-Smooth(0.42f,0.56f,u));
            const float top=Smooth(0.38f,0.5f,u)*(1.f-Smooth(0.56f,0.68f,u));
            const float fall=Smooth(0.55f,0.8f,u);
            if(t.bone==root)   return Mul(p,Axis(0,6.f*off+2.f*rise-4.f*fall));
            if(t.bone==spine1) return Mul(p,Axis(2,-4.f*off+7.f*rise+2.f*top-3.f*fall));
            if(t.bone==head)   return Mul(p,Axis(2,6.f*rise-8.f*top-10.f*fall));
            // The push (legs long, toes pointed) -> the leading knee up, the other trailing -> a short tuck at the top ->
            // both legs reaching down for the ground, a little bent, toes up.
            if(t.bone==lThigh) return Mul(p,Axis(2,-6.f*off+58.f*rise+40.f*top+18.f*fall));
            if(t.bone==lCalf)  return Mul(p,Axis(2,4.f*off+76.f*rise+62.f*top+26.f*fall));
            if(t.bone==lFoot)  return Mul(p,Axis(2,20.f*off+10.f*rise-4.f*top-10.f*fall));
            if(t.bone==rThigh) return Mul(p,Axis(2,-12.f*off+10.f*rise+34.f*top+10.f*fall));
            if(t.bone==rCalf)  return Mul(p,Axis(2,8.f*off+48.f*rise+58.f*top+30.f*fall));
            if(t.bone==rFoot)  return Mul(p,Axis(2,24.f*off+18.f*rise-6.f*fall));
            return p;
        }
        case kMvSettle: {
            // v5.37 stopping from a run: the weight rocks forward, back a little past upright, then settles.
            const float fwd=Smooth(0.f,0.2f,u)*(1.f-Smooth(0.2f,0.5f,u)), back=Smooth(0.35f,0.55f,u)*(1.f-Smooth(0.6f,1.f,u));
            p=Squat(t,p,0.25f*fwd,1.f);
            if(t.bone==root)   return Mul(p,Axis(0,7.f*fwd-3.f*back));
            if(t.bone==spine1) return Mul(p,Axis(2,-5.f*fwd+3.f*back));
            if(t.bone==head)   return Mul(p,Axis(2,4.f*fwd-2.f*back));
            return p;
        }
        // ---- v5.30 Adventurer. The sack arm (right): Axis 0+ raises it overhead, Axis 1+ swings it out to the
        // side (probe sheets); spine1 / root Axis 0 / 1 turn the body (yaw), which sweeps the held-out arm.
        case kMvHang: {
            // Both arms up on the edge, the body hanging, the legs a little bent.
            const float k=Smooth(0.f,1.f,u);
            if(t.bone==lArm)   return Mul(p,Axis(1,-160.f*k));
            if(t.bone==rArm)   return Mul(p,Axis(0,140.f*k));
            if(t.bone==lThigh||t.bone==rThigh) return Mul(p,Axis(2,(t.bone==lThigh?18.f:8.f)*k));
            if(t.bone==lCalf||t.bone==rCalf)   return Mul(p,Axis(2,26.f*k));
            if(t.bone==lFoot||t.bone==rFoot)   return Mul(p,Axis(2,14.f*k));
            if(t.bone==head)   return Mul(p,Axis(2,12.f*k));   // looking up at the edge
            return p;
        }
        case kMvClimb: {
            // Pull up (arms from overhead down to a push), the left knee comes up onto the edge, then stand.
            const float pull=1.f-Smooth(0.f,0.55f,u), knee=Smooth(0.25f,0.55f,u)*(1.f-Smooth(0.75f,1.f,u));
            const float lean=Smooth(0.2f,0.5f,u)*(1.f-Smooth(0.8f,1.f,u));
            if(t.bone==lArm)   return Mul(p,Axis(1,-160.f*pull-20.f*(1.f-pull)*(1.f-Smooth(0.8f,1.f,u))));
            if(t.bone==rArm)   return Mul(p,Axis(0,140.f*pull));
            if(t.bone==root)   return Mul(p,Axis(0,28.f*lean));
            if(t.bone==lThigh) return Mul(p,Axis(2,92.f*knee));
            if(t.bone==lCalf)  return Mul(p,Axis(2,110.f*knee));
            if(t.bone==rThigh) return Mul(p,Axis(2,-10.f*knee));
            if(t.bone==rCalf)  return Mul(p,Axis(2,30.f*knee));
            return p;
        }
        case kMvSideHopL: case kMvSideHopR: {
            // A quick sideways hop: the body leans into it, the knees tuck a little.
            // v5.33: a clearer tuck, the arms out for balance.
            const float k=Smooth(0.f,0.2f,u)*(1.f-Smooth(0.7f,1.f,u)), side=id==kMvSideHopR?1.f:-1.f;
            p=Tuck(t,p,0.7f*k);
            if(t.bone==root) return Mul(p,Axis(2,-side*22.f*k));
            if(t.bone==lArm) return Mul(p,Axis(1,-70.f*k));
            if(t.bone==rArm) return Mul(p,Axis(1,30.f*k));
            return p;
        }
        case kMvReady: {
            // v5.33: the combat stance while locked on: side-on, knees bent, the sack held out low and ready, the free
            // arm forward, the eyes on the target.
            const float k=Smooth(0.f,1.f,u);
            p=Squat(t,p,0.3f*k,1.f);
            if(t.bone==root)     return Mul(p,Axis(1,16.f*k));
            if(t.bone==spine1)   return Mul(p,Axis(0,-6.f*k));
            if(t.bone==head)     return Mul(p,Axis(0,31.f*k));   // v18.1: the idle pose looks off to his right
            if(t.bone==rArm)     return Mul(Mul(p,Axis(1,32.f*k)),Axis(2,14.f*k));
            if(t.bone==rForearm) return Mul(p,Axis(2,28.f*k));
            if(t.bone==lArm)     return Mul(p,Axis(2,26.f*k));
            if(t.bone==lForearm) return Mul(p,Axis(2,36.f*k));
            return p;
        }
        case kMvGuard: {
            // The sack held up in front, the free arm forward, a low ready stance.
            const float k=Smooth(0.f,1.f,u);
            p=Squat(t,p,0.35f*k,1.f);
            if(t.bone==head)     return Mul(p,Axis(0,50.f*k));   // v18.1: eyes on what comes
            if(t.bone==rArm)     return Mul(p,Axis(2,48.f*k));
            if(t.bone==rForearm) return Mul(p,Axis(2,40.f*k));
            if(t.bone==lArm)     return Mul(p,Axis(2,34.f*k));
            if(t.bone==lForearm) return Mul(p,Axis(2,30.f*k));
            return p;
        }
        case kMvSwipe1: case kMvSwipe2: {
            // v5.33: wind up (the sack drawn back, the elbow bent), step in with the left foot, the hips lead the
            // swing and the chest whips round after them, the arm straightens through it; a held follow-through.
            const float dir=id==kMvSwipe1?1.f:-1.f;
            const float wind=Smooth(0.f,0.22f,u), back=Smooth(0.75f,1.f,u);
            const float hips=Smooth(0.18f,0.45f,u), chest=Smooth(0.22f,0.52f,u);
            const float rootYaw=dir*(35.f*wind-95.f*hips)*(1.f-back);
            const float chestYaw=dir*(55.f*wind-135.f*chest)*(1.f-back);
            const float out=Smooth(0.f,0.18f,u)*(1.f-back);
            const float step=Smooth(0.12f,0.38f,u)*(1.f-back);
            const float elbow=wind*(1.f-chest);
            p=Squat(t,p,0.45f*out,1.f);
            if(t.bone==root)     return Mul(Mul(p,Axis(1,rootYaw)),Axis(0,5.f*step));
            if(t.bone==spine1)   return Mul(p,Axis(0,chestYaw));
            if(t.bone==head)     return Mul(p,Axis(0,-0.5f*(rootYaw+chestYaw)));   // eyes stay on the target
            if(t.bone==rArm)     return Mul(Mul(p,Axis(1,80.f*out)),Axis(0,18.f*out));
            if(t.bone==rForearm) return Mul(p,Axis(2,45.f*elbow));
            if(t.bone==lArm)     return Mul(Mul(p,Axis(1,-40.f*out)),Axis(2,22.f*chest*(1.f-back)));
            if(t.bone==lThigh)   return Mul(p,Axis(2,14.f*step));
            if(t.bone==lCalf)    return Mul(p,Axis(2,8.f*step));
            if(t.bone==rThigh)   return Mul(p,Axis(2,-8.f*step));
            if(t.bone==rCalf)    return Mul(p,Axis(2,14.f*step));
            return p;
        }
        case kMvSlam: {
            // v5.33: a crouch and the sack drawn up overhead with the chest arched back, a step in, then brought
            // down hard in front with a deep bend, held a moment on the ground before standing.
            const float raise=Smooth(0.f,0.3f,u), down=Smooth(0.3f,0.45f,u), back=Smooth(0.75f,1.f,u);
            const float arm=(120.f*raise-140.f*down)*(1.f-back);
            const float bend=down*(1.f-back);
            const float dip=Smooth(0.f,0.12f,u)*(1.f-Smooth(0.12f,0.3f,u));
            const float step=Smooth(0.15f,0.4f,u)*(1.f-back);
            p=Squat(t,p,0.3f*dip+0.75f*bend,1.f);
            if(t.bone==rArm)     return Mul(p,Axis(0,arm));
            if(t.bone==rForearm) return Mul(p,Axis(2,30.f*raise*(1.f-down)));
            if(t.bone==spine1)   return Mul(p,Axis(2,14.f*raise*(1.f-down)-32.f*bend));
            if(t.bone==head)     return Mul(p,Axis(2,10.f*bend));
            if(t.bone==lArm)     return Mul(p,Axis(1,-30.f*raise*(1.f-down)-45.f*bend));
            if(t.bone==lThigh)   return Mul(p,Axis(2,26.f*step));
            if(t.bone==lCalf)    return Mul(p,Axis(2,20.f*step));
            if(t.bone==rThigh)   return Mul(p,Axis(2,-12.f*step));
            return p;
        }
        case kMvSpinAtk: {
            // One full turn with the sack held straight out, low on the knees.
            const float out=Smooth(0.f,0.15f,u)*(1.f-Smooth(0.85f,1.f,u));
            p=Squat(t,p,0.5f*out,1.f);
            if(t.bone==root) return Mul(p,Axis(1,360.f*Smooth(0.05f,0.9f,u)));
            if(t.bone==rArm) return Mul(p,Axis(1,80.f*out));
            if(t.bone==lArm) return Mul(p,Axis(1,-60.f*out));
            return p;
        }
        case kMvJumpAtk: {
            // In the air: the sack raised overhead, the knees drawn up, ready to bring it down.
            const float k=Smooth(0.f,1.f,u);
            p=Tuck(t,p,0.35f*k);
            if(t.bone==rArm) return Mul(p,Axis(0,120.f*k));
            if(t.bone==lArm) return Mul(p,Axis(1,-45.f*k));
            return p;
        }
        case kMvJumpAtkLand: {
            // Landing: the sack brought down on the ground in front, a deep crouch, then up.
            const float down=Smooth(0.f,0.3f,u), rise=Smooth(0.5f,1.f,u);
            p=Squat(t,p,0.8f*down*(1.f-rise),1.f);
            if(t.bone==rArm)   return Mul(p,Axis(0,(120.f-140.f*down)*(1.f-rise)));
            if(t.bone==spine1) return Mul(p,Axis(2,-24.f*down*(1.f-rise)));
            return p;
        }
        case kMvKnock: {
            // Thrown back by a hit: the body tips back, the arms fly out (v5.33: a sharper jolt first, further back).
            const float k=Smooth(0.f,0.12f,u)*(1.f-Smooth(0.6f,1.f,u));
            p=Tuck(t,p,0.4f*k);
            if(t.bone==spine1) return Mul(p,Axis(2,14.f*k));
            if(t.bone==root) return Mul(p,Axis(0,-34.f*k));
            if(t.bone==lArm) return Mul(p,Axis(1,-70.f*k));
            if(t.bone==rArm) return Mul(p,Axis(1,45.f*k));
            if(t.bone==head) return Mul(p,Axis(2,15.f*k));
            return p;
        }
        // ---- v5.36 Whirlwind ----
        case kMvWhirl: {
            // Two fast turns on bent knees, both arms flung out wide (the sack swinging round), the chest a little forward.
            const float out=Smooth(0.f,0.12f,u)*(1.f-Smooth(0.88f,1.f,u));
            p=Squat(t,p,0.35f*out,1.f);
            if(t.bone==root)     return Mul(p,Axis(1,720.f*Smooth(0.04f,0.94f,u)));
            if(t.bone==rArm)     return Mul(p,Axis(1,85.f*out));
            if(t.bone==rForearm) return Mul(p,Axis(2,-10.f*out));
            if(t.bone==lArm)     return Mul(p,Axis(1,-85.f*out));
            if(t.bone==spine1)   return Mul(p,Axis(2,-8.f*out));
            return p;
        }
        case kMvSlide: {
            // Low and leaning back, the left leg stretched out ahead with the toes up, the right one folded under,
            // the free arm out behind for balance and the sack arm out to the side. Held while sliding.
            const float k=Smooth(0.f,1.f,u);
            if(t.bone==root)   return Mul(p,Axis(0,-38.f*k));
            if(t.bone==spine1) return Mul(p,Axis(2,-12.f*k));
            if(t.bone==head)   return Mul(p,Axis(2,-6.f*k));
            if(t.bone==lThigh) return Mul(p,Axis(2,70.f*k));
            if(t.bone==lCalf)  return Mul(p,Axis(2,6.f*k));
            if(t.bone==lFoot)  return Mul(p,Axis(2,24.f*k));
            if(t.bone==rThigh) return Mul(p,Axis(2,40.f*k));
            if(t.bone==rCalf)  return Mul(p,Axis(2,120.f*k));
            if(t.bone==rFoot)  return Mul(p,Axis(2,-30.f*k));
            if(t.bone==lArm)   return Mul(p,Axis(1,-50.f*k));
            if(t.bone==rArm)   return Mul(p,Axis(1,40.f*k));
            return p;
        }
        case kMvFlop: case kMvFlopLand: {
            // The belly flop: the body tipped flat face down, arms and legs spread wide, the head up. The landing
            // starts flat on the floor, holds a moment, then pushes back up to standing.
            const float k=id==kMvFlop ? Smooth(0.f,1.f,u) : 1.f-Smooth(0.45f,1.f,u);
            const float push=id==kMvFlopLand ? Smooth(0.35f,0.6f,u)*(1.f-Smooth(0.85f,1.f,u)) : 0.f;
            if(t.bone==root)     return Mul(p,Axis(0,85.f*k));
            if(t.bone==spine1)   return Mul(p,Axis(2,10.f*k));
            if(t.bone==head)     return Mul(p,Axis(2,30.f*k));
            if(t.bone==lArm)     return Mul(p,Axis(1,-100.f*k+30.f*push));
            if(t.bone==rArm)     return Mul(p,Axis(1,90.f*k-25.f*push));
            if(t.bone==lForearm||t.bone==rForearm) return Mul(p,Axis(2,30.f*push));
            if(t.bone==lThigh||t.bone==rThigh) return Mul(Mul(p,Axis(1,mine*22.f*k)),Axis(2,-12.f*k));
            if(t.bone==lCalf||t.bone==rCalf)   return Mul(p,Axis(2,14.f*k));
            return p;
        }
        default: return p;
        }
    });
    if(id==kMvCrouch || id==kMvSkid || id==kMvPoundLand || id==kMvLand ||
       id==kMvGuard || id==kMvReady || id==kMvSwipe1 || id==kMvSwipe2 || id==kMvSlam || id==kMvSpinAtk || id==kMvJumpAtkLand || id==kMvWhirl ||
       id==kMvSettle) GroundBoots(c,idle,bones,samples,false,1.f);
    // v5.37: arms (and the hat) aimed by direction in the chest's idle frame (+Y up, -Z forward, +X Santa's left).
    uint32_t hat=0;
    for(const Bone& b:bones) if(b.name=="Bip01Ponytail1") hat=b.hash;
    if(id==kMvJumpUp) AimBones(c,idle,bones,samples,false,[&](float u,std::vector<Aim>& a){
        const float k=Smooth(0.f,1.f,u);
        a.push_back({lArm,Dir(0.15f,1.f,-0.15f),k});        // the fist punched straight up
        a.push_back({lForearm,Dir(0.1f,1.f,-0.2f),k});
        a.push_back({rArm,Dir(-0.3f,-0.85f,0.4f),0.4f*k});  // the sack drawn back a little
    });
    if(id==kMvJumpArc) AimBones(c,idle,bones,samples,false,[&](float u,std::vector<Aim>& a){
        const float off=1.f-Smooth(0.f,0.16f,u);
        const float rise=Smooth(0.04f,0.2f,u)*(1.f-Smooth(0.42f,0.56f,u));
        const float top=Smooth(0.38f,0.5f,u)*(1.f-Smooth(0.56f,0.68f,u));
        const float fall=Smooth(0.55f,0.8f,u);
        // The free arm swings forward and up with the push, is high at the rise, opens out at the top and stays up and
        // out for balance in the fall; the elbow follows a little behind.
        a.push_back({lArm,Blend({{off,Dir(0.25f,-0.35f,-0.9f)},{rise,Dir(0.3f,0.85f,-0.4f)},{top,Dir(0.8f,0.45f,-0.2f)},{fall,Dir(0.75f,0.6f,0.1f)}}),1.f});
        a.push_back({lForearm,Blend({{off,Dir(0.2f,-0.1f,-1.f)},{rise,Dir(0.15f,0.95f,-0.3f)},{top,Dir(0.85f,0.5f,-0.1f)},{fall,Dir(0.6f,0.8f,0.f)}}),1.f});
        // The sack arm stays low (the sack's weight) and drifts out to the side as Santa falls.
        a.push_back({rArm,Blend({{off,Dir(-0.25f,-0.85f,0.45f)},{rise,Dir(-0.3f,-0.9f,0.3f)},{top,Dir(-0.55f,-0.75f,0.15f)},{fall,Dir(-0.7f,-0.45f,0.1f)}}),0.7f});
        // The hat's tip lags: down while rising, up in the fall.
        if(hat) a.push_back({hat,Blend({{off+rise,Dir(0.1f,-0.65f,0.75f)},{top,Dir(0.1f,-0.1f,1.f)},{fall,Dir(0.1f,0.6f,0.8f)}}),0.6f});
    });
    if(id==kMvLong) AimBones(c,idle,bones,samples,false,[&](float u,std::vector<Aim>& a){
        // The dive: the free arm reaching ahead past the head (the chest frame turns with the body, so that is "up").
        const float k=Smooth(0.f,1.f,u);
        a.push_back({lArm,Dir(0.2f,1.f,-0.25f),k});
        a.push_back({lForearm,Dir(0.15f,1.f,-0.3f),k});
    });
    if(id==kMvLand) AimBones(c,idle,bones,samples,false,[&](float u,std::vector<Aim>& a){
        // From the fall's balance pose the free arm drops past the body a little, then settles at rest.
        const float s=Smooth(0.15f,0.5f,u), w=1.f-Smooth(0.55f,1.f,u);
        a.push_back({lArm,Blend({{1.f-s,Dir(0.7f,0.45f,-0.1f)},{s,Dir(0.3f,-0.9f,-0.3f)}}),w});
        if(hat) a.push_back({hat,Dir(0.1f,0.4f,0.9f),0.5f*(1.f-Smooth(0.f,0.6f,u))});
    });
    if(id==kMvSettle) AimBones(c,idle,bones,samples,false,[&](float u,std::vector<Aim>& a){
        const float fwd=Smooth(0.f,0.2f,u)*(1.f-Smooth(0.2f,0.6f,u));
        a.push_back({lArm,Dir(0.2f,-0.6f,-0.75f),0.8f*fwd});
        a.push_back({rArm,Dir(-0.3f,-0.8f,-0.5f),0.4f*fwd});
        if(hat) a.push_back({hat,Dir(0.1f,-0.5f,0.85f),0.5f*fwd});
    });
    if(id==kMvLong || id==kMvFlop) PinBone(c,idle,bones,spine,samples);
    if(id==kMvSlide || id==kMvFlopLand) GroundBody(c,idle,bones,samples);   // v5.36: low / lying on the floor
    if(id==kMvSpinAtk || id==kMvWhirl) CloseFullTurn(c,root);   // whole turns: back where it started without a seam
    c.loop=0;
    return c;
}

Clip MakeProbe(const Clip& idle, int set) {
    struct T { uint32_t bone; int axis; float deg; };
    static const T sets[3][12] = {
        { {0,0,0}, {lCalf,2,-60}, {lFoot,2,-30}, {lFoot,2,30}, {rCalf,2,-60}, {lToe,2,30}, {lToe,2,-30}, {lArm,0,-40}, {lArm,1,-40}, {lArm,2,-40}, {rArm,1,-40}, {rArm,2,-40} },
        { {0,0,0}, {lArm,0,40}, {lArm,1,40}, {lArm,2,40}, {rArm,0,40}, {rArm,1,40}, {rArm,2,40}, {lForearm,2,40}, {rForearm,2,40}, {lClavicle,1,30}, {lClavicle,2,30}, {lForearm,1,40} },
        { {0,0,0}, {spine,0,30}, {spine,1,30}, {spine,2,30}, {pelvis,0,30}, {pelvis,1,30}, {pelvis,2,30}, {head,0,30}, {head,1,30}, {head,2,30}, {ponytail,1,40}, {ponytail,2,40} } };
    return Bake(idle,12,1.f,false,[&](const Track& t,float u,Vec4 p){
        const T& k=sets[set][int(u*11.f+0.5f)];
        if(t.kind==1 && k.bone && t.bone==k.bone) p=Mul(p,Axis(k.axis,k.deg));
        return p;
    });
}
void RuntimeClip::Bind(const char* label) {
    native={};native.loop=clip.loop;native.duration=clip.duration;native.trackCount=uint32_t(clip.tracks.size());
    native.tracks={clip.tracks.data(),clip.tracks.data(),uint32_t(clip.tracks.size()),uint32_t(clip.tracks.size())};
    native.times={clip.times.data(),clip.times.data(),uint32_t(clip.times.size()),uint32_t(clip.times.size())};
    native.values={clip.values.data(),clip.values.data(),uint32_t(clip.values.size()),uint32_t(clip.values.size())};
    std::strncpy(native.name,label,15);native.nameLength=uint32_t(std::strlen(native.name));
}

// ---- v18.1: the sidestep, built from the boots up ------------------------------------------------------------------
// v17.2's sidestep was the forward run with the hips turned 15 degrees: the legs pumped forward and back while he
// travelled sideways. Here each boot gets a path over the ground first: while planted it stays on one spot of the
// floor, then it lifts and swings to the next. The legs are solved to reach it (two bones and a knee), the hips turn
// part of the way into the movement, and the chest and the eyes stay on the target.
namespace {
Vec4 About(Vec4 axis,float degrees) { axis=Norm3(axis); const float s=std::sin(degrees*pi/360.f); return {axis[0]*s,axis[1]*s,axis[2]*s,std::cos(degrees*pi/360.f)}; }
Vec4 Cross(const Vec4& a,const Vec4& b) { return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0],0}; }
Vec4 Sub(const Vec4& a,const Vec4& b) { return {a[0]-b[0],a[1]-b[1],a[2]-b[2],0}; }
Vec4 Add(const Vec4& a,const Vec4& b,float k=1.f) { return {a[0]+b[0]*k,a[1]+b[1]*k,a[2]+b[2]*k,0}; }
float Len(const Vec4& a) { return std::sqrt(a[0]*a[0]+a[1]*a[1]+a[2]*a[2]); }
// Horizontal direction `degrees` from where he faces (-Z), + = to his right (-X); and the turn that makes it.
Vec4 Way(float degrees) { return {-std::sin(degrees*pi/180.f),0,-std::cos(degrees*pi/180.f),0}; }
Vec4 YawTo(float degrees) { return Axis(1,degrees); }
float Heading(const Vec4& v) { return std::atan2(-v[0],-v[2])*180.f/pi; }
// The rotation that takes the frame (a along the bone, f roughly ahead) to (b, g).
Vec4 FrameTurn(const Vec4& a,const Vec4& f,const Vec4& b,const Vec4& g) {
    const Vec4 first=FromTo(a,b);
    const Vec4 bn=Norm3(b);
    auto flat=[&](Vec4 v){ const float d=v[0]*bn[0]+v[1]*bn[1]+v[2]*bn[2]; return Norm3({v[0]-bn[0]*d,v[1]-bn[1]*d,v[2]-bn[2]*d,0}); };
    const Vec4 f1=flat(Turn(f,first)), g1=flat(g);
    const Vec4 c=Cross(f1,g1);
    const float ang=std::atan2(c[0]*bn[0]+c[1]*bn[1]+c[2]*bn[2],f1[0]*g1[0]+f1[1]*g1[1]+f1[2]*g1[2])*180.f/pi;
    return Mul(About(bn,ang),first);
}
struct Rig {   // local offsets and rotations (column-vector sense), and the world pose made from them
    const std::vector<Bone>& bones;
    std::vector<Vec4> lp,lr,p,r;
    void Solve(size_t from=0) {
        p.resize(lp.size()); r.resize(lr.size());
        for(size_t i=from;i<bones.size();++i) {
            if(bones[i].parent<0) { p[i]=lp[i]; r[i]=lr[i]; continue; }
            const size_t q=size_t(bones[i].parent);
            p[i]=Add(p[q],Turn(lp[i],r[q])); r[i]=Mul(r[q],lr[i]);
        }
    }
    void SetWorld(size_t i,const Vec4& w) { lr[i]=bones[i].parent<0?w:Mul(Inverse(r[size_t(bones[i].parent)]),w); Solve(i); }
};
// Turns thigh and calf so the ankle comes to `ankle`, the knee bent toward kneeWay; the short legs may stretch a little.
void PlantLeg(Rig& k,const Rig& rest,const size_t* leg,const Vec4& ankle,const Vec4& kneeWay,float stretch) {
    const size_t th=leg[0],ca=leg[1],fo=leg[2];
    const Vec4 hip=k.p[th];
    float l1=Len(k.lp[ca]),l2=Len(k.lp[fo]);
    Vec4 d=Sub(ankle,hip);
    float dist=Len(d);
    const float room=(l1+l2)*0.995f;
    if(dist>room) {                                     // the short legs stretch a little rather than let the boot slide
        const float more=std::min(dist/room,stretch);
        l1*=more; l2*=more;
        for(int c=0;c<3;++c) { k.lp[ca][c]*=more; k.lp[fo][c]*=more; }
        dist=std::min(dist,(l1+l2)*0.995f);
    }
    dist=std::max(dist,std::fabs(l1-l2)*1.02f);
    const Vec4 dn=Norm3(d), knee=kneeWay;
    // The knee bends toward where the boot points.
    const float c1=std::clamp((l1*l1+dist*dist-l2*l2)/(2.f*l1*dist),-1.f,1.f);
    const float kd=knee[0]*dn[0]+knee[1]*dn[1]+knee[2]*dn[2];
    const Vec4 bend=Norm3(Add(knee,dn,-kd));
    const Vec4 kneeAt=Add(Add(hip,dn,l1*c1),bend,l1*std::sqrt(std::max(0.f,1.f-c1*c1)));
    const Vec4 ankleAt=Add(hip,dn,dist);
    // Both bones turn about the knee's hinge, so they are lined up by it (it never runs along a bone).
    const Vec4 restHinge=Cross(Way(Heading(Sub(rest.p[leg[3]],rest.p[fo]))),{0,-1,0,0}),hinge=Cross(bend,dn);
    const Vec4 thighRest=Sub(rest.p[ca],rest.p[th]),calfRest=Sub(rest.p[fo],rest.p[ca]);
    k.SetWorld(th,Mul(FrameTurn(thighRest,restHinge,Sub(kneeAt,hip),hinge),rest.r[th]));
    k.SetWorld(ca,Mul(FrameTurn(calfRest,restHinge,Sub(ankleAt,kneeAt),hinge),rest.r[ca]));
}
}

Clip MakeSideGait(const Clip& walk,const Clip& idle,const std::vector<Bone>& bones,float angle,const SideGait& g) {
    const uint32_t samples=49;
    const float a=angle*pi/180.f, side=std::sin(a), ahead=std::cos(a);
    const Vec4 way=Way(angle), up{0,1,0,0};
    // The hips turn toward the travel; going backwards much less (he would turn his back on the target).
    const float hips=g.hips*side*(ahead<0.f?1.f+0.75f*ahead:1.f);
    const float toes=hips+g.toes*side*(ahead<0.f?1.f+1.0f*ahead:1.f);
    const size_t iRoot=BoneAt(bones,root),iChest=BoneAt(bones,spine1),iHead=BoneAt(bones,head);
    size_t leg[2][4]={{BoneAt(bones,lThigh),BoneAt(bones,lCalf),BoneAt(bones,lFoot),BoneAt(bones,lToe)},
                            {BoneAt(bones,rThigh),BoneAt(bones,rCalf),BoneAt(bones,rFoot),BoneAt(bones,rToe)}};
    for(const auto& l:leg) for(size_t i:l) if(i>=bones.size()) throw std::runtime_error("leg bones not found");
    if(iRoot>=bones.size()||iChest>=bones.size()||iHead>=bones.size()) throw std::runtime_error("body bones not found");
    // The rabbit's "toe" is his heel, right under the ankle; the ball of his paw is the bone after it (the heel's goes with the foot).
    const bool paw=g.hop>0.f && leg[0][3]+1<bones.size() && leg[1][3]+1<bones.size() && bones[leg[0][3]+1].parent==int(leg[0][3]) && bones[leg[1][3]+1].parent==int(leg[1][3]);
    if(paw) { ++leg[0][3]; ++leg[1][3]; }
    const float toeLong=paw?0.135f:0.16f, heelBack=paw?0.085f:0.05f;

    // Above the belt he moves as in the game's own run (its arms, sack, hat and eyes ahead), in step with these legs:
    // the left boot lands where the run's does. (The idle pose looks off to his right, so it only lends the boots.)
    const Means mean=TrackMeans(walk);
    const float plant=PlantPhase(walk,bones,false);
    Rig rest{bones,{},{},{},{}};
    for(const Bone& b:bones) {
        const Track *pt=Find(idle,b.hash,0),*rt=Find(idle,b.hash,1);
        rest.lp.push_back(pt?Sample(idle,*pt,0.f):Vec4{0,0,0,1});
        rest.lr.push_back(rt?Inverse(Unit(Sample(idle,*rt,0.f))):Vec4{0,0,0,1});
    }
    rest.Solve();
    auto Upper=[&](float u,float k) {
        Rig w{bones,{},{},{},{}};
        for(const Bone& b:bones) {
            const Track *pt=Find(walk,b.hash,0),*rt=Find(walk,b.hash,1);
            w.lp.push_back(pt?Sample(walk,*pt,u):Vec4{0,0,0,1});
            Vec4 q=rt?Swing(mean.v[TrackIndex(walk,*rt)],Sample(walk,*rt,u),b.hash==lArm?k*g.arms:k):Vec4{0,0,0,1};
            if(b.hash==lForearm) q=Mul(q,Axis(2,g.elbow)); else if(b.hash==rForearm) q=Mul(q,Axis(2,0.4f*g.elbow));
            w.lr.push_back(Inverse(q));
        }
        w.Solve();
        return w;
    };

    const Rig steady=Upper(0.f,0.f);
    const float T=g.cycle, v=g.speed/1.5f, reach=v*T*g.duty*0.5f;   // a planted boot passes from +reach to -reach
    std::vector<Rig> keys(samples,rest);
    for(uint32_t j=0;j<samples;++j) {
        const float u=float(j%(samples-1))/float(samples-1);
        Rig& k=keys[j];
        const Rig run=Upper(std::min(u,0.9999f),g.upper);
        for(size_t i=0;i<bones.size();++i) if(i!=iRoot && !IsLegBone(bones[i].hash) && bones[i].hash!=pelvis && bones[i].hash!=spine) k.lr[i]=run.lr[i];
        const float w=2.f*pi*(u-plant);                       // 0 = the left boot lands
        const float step=2.f*w;                                 // twice a cycle
        const float mid=2.f*pi*g.duty;                          // the middle of each planting, on `step`'s clock
        const float swing=std::cos(w-pi*g.duty);                // +1 over the left boot's planting, -1 over the right's

        // Body: low over the planted boot, up in between; tipped a little into the movement.
        Vec4 at=rest.p[iRoot];
        at[1]-=g.crouch+g.bob*std::cos(step-mid);
        at=Add(at,way,0.012f*std::sin(step-mid));
        at=Add(at,Way(90.f),-g.transfer*swing);
        const Vec4 tipAxis=Cross(up,way);
        const Vec4 tip=About(tipAxis,g.lean);
        const float twist=g.twist*std::cos((angle-hips)*pi/180.f)*std::cos(w);        // the hip of the leg swinging ahead goes with it
        const Vec4 pelvisYaw=YawTo(hips+twist);
        const Vec4 roll=About(Way(hips),g.roll*swing);
        k.lp[iRoot]=at;
        k.lr[iRoot]=Mul(Mul(tip,roll),Mul(pelvisYaw,rest.r[iRoot]));
        k.Solve();
        // Chest and eyes on the target, with a little of the turn and the tip.
        k.SetWorld(iChest,Mul(Mul(About(tipAxis,g.lean*0.8f+1.5f*std::cos(step-mid-0.6f)),YawTo(g.chest*side-g.transfer*240.f*std::cos(w-.35f))),run.r[iChest]));
        k.SetWorld(iHead,Mul(About(tipAxis,g.lean*0.3f),Nlerp(steady.r[iHead],run.r[iHead],0.25f,true)));   // the run's head swings 30 degrees either way
        // The hat and the sack trail the movement and bounce after the body, each bone further down a little later.
        int depth=0;
        for(size_t i=0;i<bones.size();++i) {
            if(bones[i].name.find("Ponytail")==std::string::npos || g.hop>0.f) continue;
            k.lr[i]=Inverse(Mul(Mul(Inverse(k.lr[i]),Axis(1,-side*(depth<2?g.trail:0.3f*g.trail))),Axis(2,g.flop*std::cos(step-mid-1.2f-0.5f*float(depth)))));
            ++depth;
        }
        k.Solve();
        if(g.hop>0.f) for(size_t i=0;i<bones.size();++i) {   // a rabbit's ears lie back in the wind and beat with the hops
            if(bones[i].name.find("Ponytail")==std::string::npos) continue;
            depth=bones[size_t(bones[i].parent)].hash==head?0:depth+1;
            k.lr[i]=rest.lr[i]; k.Solve(i);
            k.SetWorld(i,Mul(About(tipAxis,-g.hop*(5.f+4.f*std::sin(step-mid-0.7f*float(depth)))),k.r[i]));
        }

        for(int s=0;s<2;++s) {
            const size_t fo=leg[s][2],to=leg[s][3];
            float q=u-plant-(s?0.5f:0.f); q-=std::floor(q);
            // Where the boot belongs: under its hip, drawn in along the way so the legs pass each other.
            const float mine=s?1.f:-1.f, w0=0.5f*Len(Sub(rest.p[leg[0][0]],rest.p[leg[1][0]]));
            const Vec4 out=Add({0,0,0,0},Way(hips+90.f),mine*w0);
            const float along=out[0]*way[0]+out[2]*way[2];
            Vec4 spot=Add(out,way,-along*g.cross);
            spot=Add(spot,way,g.lead*reach);
            float t,h,heel,onToes=0.f;
            if(q<g.duty) {
                const float f=q/g.duty;
                t=reach*(1.f-2.f*f);
                h=0.f;
                heel=g.land*(1.f-Smooth(0.f,g.flat,f))+g.push*Smooth(g.rise,1.f,f);
                if(g.rolls) onToes=g.tip*Smooth(0.68f,1.f,f);
            } else {
                // Off the floor: leaves and lands moving with the ground, so it neither drags nor stamps.
                const float f=(q-g.duty)/(1.f-g.duty),f2=f*f,f3=f2*f,m=-v*T*(1.f-g.duty)*0.35f;
                t=(2*f3-3*f2+1)*-reach+(f3-2*f2+f)*m+(-2*f3+3*f2)*reach+(f3-f2)*m;
                h=g.lift*std::pow(std::sin(pi*f),0.9f)*(1.f+0.3f*std::cos(pi*f));
                // A run swings wider than it stands: the boot kicks out behind, and reaches past its landing spot.
                auto bump=[](float x){ if(x<=0.f||x>=1.f) return 0.f; const float s=std::sin(pi*x); return s*s; };
                t+=g.over*reach*(bump((f-0.5f)/0.5f)-bump(f/0.5f));
                h+=g.kick*bump(f/0.75f);
                heel=g.push*(1.f-Smooth(0.05f,0.6f,f))+g.kick*200.f*bump(f/0.7f)+g.tuck*std::sin(pi*std::min(1.f,f*1.15f))*(f<0.87f?1.f:0.f)+g.land*Smooth(0.6f,1.f,f);
                if(g.rolls) { onToes=g.tip*(1.f-Smooth(0.f,0.35f,f)); h+=g.knee*bump((f-0.3f)/0.65f); }
            }
            // The toes stay flat on the floor while the heel comes up, and follow the boot once it's off (high enough
            // for their tip to clear the floor).
            float tiptoe=-heel*0.6f*std::min(1.f,h/(0.8f*g.lift));
            if(g.rolls) {
                // Coming down with the toes up, they go with the sole; leaving, he stands on their tips for a moment.
                if(heel<0.f) tiptoe=-heel; else tiptoe=-std::max(-tiptoe,onToes);
            }
            if(tiptoe<0.f) h+=(g.rolls?toeLong-0.035f*Smooth(0.f,0.6f,onToes/std::max(1.f,g.tip)):toeLong)*std::sin(-tiptoe*pi/180.f);
            const Vec4 restToe=Sub(rest.p[to],rest.p[fo]);
            const float head0=Heading(restToe);
            const Vec4 turn=YawTo(toes-head0);
            const Vec4 heelAxis=Cross(Way(toes),up);            // raises the heel about the ball of the foot
            const Vec4 pitch=About(heelAxis,-heel);
            const Vec4 flatToe=Turn(restToe,turn);
            // The ball of the boot is what stays put; the ankle turns about it.
            Vec4 ankle0=Add(spot,way,t); ankle0[1]=rest.p[fo][1]+h;
            Vec4 ball=Add(ankle0,flatToe);
            Vec4 ankle=Sub(ball,Turn(flatToe,pitch));
            if(g.rolls && heel<0.f) {                           // on the heel: that is the point that stays
                const Vec4 back=Add(Vec4{0,-rest.p[fo][1],0,0},Way(toes),-heelBack);   // from the ankle, sole flat
                ankle=Sub(Add(ankle0,back),Turn(back,pitch));
            }
            const Vec4 footRot=Mul(Mul(pitch,turn),rest.r[fo]);

            PlantLeg(k,rest,leg[s],ankle,Way(0.5f*(hips+toes)+mine*4.f),g.stretch);
            k.SetWorld(fo,footRot);
            k.SetWorld(to,Mul(Mul(About(heelAxis,tiptoe),turn),rest.r[to]));
        }
    }
    return Bake(idle,samples,T,true,[&](const Track& t,float u,Vec4 p){
        const size_t i=BoneAt(bones,t.bone);
        if(i>=bones.size()) return p;
        const Rig& k=keys[std::min(samples-1,uint32_t(u*float(samples-1)+0.5f))];
        if(t.kind==0) { for(int c=0;c<3;++c) p[c]=k.lp[i][c]; return p; }
        return Unit(Inverse(k.lr[i]));
    });
}

// ---- v19: standing clips over planted boots -------------------------------------------------------------------------
// The body moves (down, ahead, to his right; pitch forward, roll right, in degrees) while the boots stay where the idle
// pose has them, so the knees do the work.
namespace {
struct Body { float down=0,ahead=0,right=0,pitch=0,roll=0,chest=0,headPitch=0,headYaw=0,arms=0,hat=0,face=0; };   // face: 1 = he looks ahead, not where the idle pose looks
struct Foot { float ahead=0,up=0,about=0,heel=0,right=0; };   // moved from where it stands; turned about his middle (+ = right); heel up, degrees
struct Planted { Foot operator()(float,int) const { return {}; } static constexpr bool still=true; };
// How his head is turned while he runs, on the whole: straight ahead.
Vec4 HeadAhead(const Clip& walk,const std::vector<Bone>& bones) {
    const Means mean=TrackMeans(walk);
    Rig run{bones,{},{},{},{}};
    for(const Bone& b:bones) {
        const Track *wp=Find(walk,b.hash,0),*wr=Find(walk,b.hash,1);
        run.lp.push_back(wp?Sample(walk,*wp,0.f):Vec4{0,0,0,1});
        run.lr.push_back(wr?Inverse(Unit(mean.v[TrackIndex(walk,*wr)])):Vec4{0,0,0,1});
    }
    run.Solve();
    return run.r[BoneAt(bones,head)];
}
// The clip starts in another one's pose from the hips up, and leaves it by weight(u) (1 .. 0).
template<class F> void ComeFrom(Clip& c,const Clip& from,float at,const std::vector<Bone>& bones,F weight) {
    for(const Track& t:c.tracks) {
        const Track* o=Find(from,t.bone,t.kind);
        if(!o || t.kind!=1 || t.bone==root || t.bone==pelvis || IsLegBone(t.bone) || BoneAt(bones,t.bone)>=bones.size()) continue;
        const Vec4 there=Unit(Sample(from,*o,at));
        for(uint32_t j=0;j<t.count;++j) {
            const float w=weight(float(j)/float(t.count-1));
            if(w<=0.f) continue;
            Vec4& v=c.values[t.first+j].pose;
            Vec4 q=Nlerp(Unit(v),there,w,true);
            float d=0; for(int k=0;k<4;++k) d+=q[k]*v[k];
            if(d<0) for(float& x:q) x=-x;
            v=q;
        }
    }
    FinishTangents(c,c.tracks.front().count,false);
}
template<class F,class G=Planted> Clip Standing(const Clip& idle,const std::vector<Bone>& bones,uint32_t samples,float duration,bool cyclic,F pose,G boots={},const Clip* walk=nullptr) {
    const size_t iRoot=BoneAt(bones,root),iChest=BoneAt(bones,spine1),iHead=BoneAt(bones,head);
    const size_t leg[2][4]={{BoneAt(bones,lThigh),BoneAt(bones,lCalf),BoneAt(bones,lFoot),BoneAt(bones,lToe)},
                            {BoneAt(bones,rThigh),BoneAt(bones,rCalf),BoneAt(bones,rFoot),BoneAt(bones,rToe)}};
    for(const auto& l:leg) for(size_t i:l) if(i>=bones.size()) throw std::runtime_error("leg bones not found");
    if(iRoot>=bones.size()||iChest>=bones.size()||iHead>=bones.size()) throw std::runtime_error("body bones not found");
    const bool ears=HasEars(bones);
    Rig rest{bones,{},{},{},{}};
    for(const Bone& b:bones) {
        const Track *pt=Find(idle,b.hash,0),*rt=Find(idle,b.hash,1);
        rest.lp.push_back(pt?Sample(idle,*pt,0.f):Vec4{0,0,0,1});
        rest.lr.push_back(rt?Inverse(Unit(Sample(idle,*rt,0.f))):Vec4{0,0,0,1});
    }
    rest.Solve();
    const Vec4 up{0,1,0,0}, fwdAxis=Cross(up,Way(0.f)), rightAxis=Cross(up,Way(90.f));   // tips forward / to his right
    const Vec4 ahead=walk?HeadAhead(*walk,bones):rest.r[iHead];
    std::vector<Rig> keys(samples,rest);
    for(uint32_t j=0;j<samples;++j) {
        Rig& k=keys[j];
        const Body b=pose(float(cyclic?j%(samples-1):j)/float(samples-1));
        Vec4 at=Add(Add(rest.p[iRoot],Way(0.f),b.ahead),Way(90.f),b.right);
        at[1]-=b.down;
        k.lp[iRoot]=at;
        k.lr[iRoot]=Mul(Mul(About(fwdAxis,b.pitch),About(rightAxis,b.roll)),rest.r[iRoot]);
        k.Solve();
        k.SetWorld(iChest,Mul(Mul(About(fwdAxis,b.pitch+b.chest),About(rightAxis,-0.3f*b.roll)),rest.r[iChest]));
        k.SetWorld(iHead,Mul(Mul(YawTo(b.headYaw),About(fwdAxis,b.headPitch)),b.face>0.f?Nlerp(rest.r[iHead],ahead,b.face,true):rest.r[iHead]));
        int depth=0;
        for(size_t i=0;i<bones.size();++i) {
            if(bones[i].hash==lArm||bones[i].hash==rArm) k.lr[i]=Inverse(Mul(Inverse(k.lr[i]),Axis(1,bones[i].hash==lArm?-b.arms:0.4f*b.arms)));
            if(bones[i].name.find("Ponytail")!=std::string::npos && !ears) { k.lr[i]=Inverse(Mul(Inverse(k.lr[i]),Axis(2,b.hat/float(1+depth)))); ++depth; }
        }
        k.Solve();
        if(ears) for(size_t i=0;i<bones.size();++i) if(bones[i].name.find("Ponytail")!=std::string::npos) {   // both alike, forward and back
            depth=bones[size_t(bones[i].parent)].hash==head?0:depth+1;
            k.SetWorld(i,Mul(About(fwdAxis,0.7f*b.hat/float(1+depth)),k.r[i]));
        }
        for(int s=0;s<2;++s) {
            if constexpr(!requires { G::still; }) {
                const Foot f=boots(float(cyclic?j%(samples-1):j)/float(samples-1),s);
                const Vec4 turn=YawTo(f.about), toe0=Sub(rest.p[leg[s][3]],rest.p[leg[s][2]]);
                const float head0=Heading(toe0)+f.about;
                const Vec4 pitch=About(Cross(Way(head0),up),-f.heel), toe=Turn(toe0,turn);
                Vec4 foot=rest.p[leg[s][2]]; foot[0]-=rest.p[iRoot][0]; foot[2]-=rest.p[iRoot][2];
                foot=Turn(foot,turn); foot[0]+=rest.p[iRoot][0]; foot[2]+=rest.p[iRoot][2];
                foot=Add(Add(foot,Way(0.f),f.ahead),Way(90.f),f.right); foot[1]+=f.up;
                foot=Sub(Add(foot,toe),Turn(toe,pitch));        // the heel comes up about the ball
                PlantLeg(k,rest,leg[s],foot,Way(head0),1.1f);
                k.SetWorld(leg[s][2],Mul(Mul(pitch,turn),rest.r[leg[s][2]]));
                k.SetWorld(leg[s][3],Mul(turn,rest.r[leg[s][3]]));
                continue;
            }
            PlantLeg(k,rest,leg[s],rest.p[leg[s][2]],Way(Heading(Sub(rest.p[leg[s][3]],rest.p[leg[s][2]]))),1.06f);
            k.SetWorld(leg[s][2],rest.r[leg[s][2]]);
            k.SetWorld(leg[s][3],rest.r[leg[s][3]]);
        }
    }
    return Bake(idle,samples,duration,cyclic,[&](const Track& t,float u,Vec4 p){
        const size_t i=BoneAt(bones,t.bone);
        if(i>=bones.size()) return p;
        const Rig& k=keys[std::min(samples-1,uint32_t(u*float(samples-1)+0.5f))];
        if(t.kind==0) { for(int c=0;c<3;++c) p[c]=k.lp[i][c]; return p; }
        return Unit(Inverse(k.lr[i]));
    });
}
}

// The rabbit's idle is a dance on the spot: at no moment does he stand. A pose of his own to build on: both paws flat under the hips
// (each as it is when the dance puts it down), the knees soft, the body between the dance's two sides, his arms as they hang.
Clip MakeRest(const Clip& idle,const std::vector<Bone>& bones) {
    const size_t iRoot=BoneAt(bones,root);
    const size_t leg[2][4]={{BoneAt(bones,lThigh),BoneAt(bones,lCalf),BoneAt(bones,lFoot),BoneAt(bones,lToe)},
                            {BoneAt(bones,rThigh),BoneAt(bones,rCalf),BoneAt(bones,rFoot),BoneAt(bones,rToe)}};
    for(const auto& l:leg) for(size_t i:l) if(i>=bones.size()) throw std::runtime_error("leg bones not found");
    const auto poseAt=[&](float u) {
        Rig k{bones,{},{},{},{}};
        for(const Bone& b:bones) {
            const Track *pt=Find(idle,b.hash,0),*rt=Find(idle,b.hash,1);
            k.lp.push_back(pt?Sample(idle,*pt,u):Vec4{0,0,0,1});
            k.lr.push_back(rt?Inverse(Unit(Sample(idle,*rt,u))):Vec4{0,0,0,1});
        }
        k.Solve();
        return k;
    };
    float when[2]={};
    for(int s=0;s<2;++s) {
        float best=1e9f;
        for(int j=0;j<64;++j) {
            const Rig k=poseAt(float(j)/64.f);
            const float high=k.p[leg[s][2]][1]+2.f*k.p[leg[s][3]][1];
            if(high<best-1e-5f) { best=high; when[s]=float(j)/64.f; }
        }
    }
    const Rig down[2]={poseAt(when[0]),poseAt(when[1])};
    Rig out=down[1];                                            // his right paw down: the arms hang
    for(size_t i=0;i<bones.size();++i) if(bones[i].hash==pelvis||bones[i].hash==spine||bones[i].hash==spine1||bones[i].hash==head||i==iRoot||bones[i].name.find("Ponytail")!=std::string::npos) {
        out.lr[i]=Nlerp(down[0].lr[i],down[1].lr[i],0.5f,true);
        for(int c=0;c<3;++c) out.lp[i][c]=0.5f*(down[0].lp[i][c]+down[1].lp[i][c]);
    }
    out.Solve();
    // Straight ahead, and looking there.
    const float hips=Heading(Cross(Vec4{0,1,0,0},Sub(out.p[leg[0][0]],out.p[leg[1][0]])));
    out.SetWorld(iRoot,Mul(YawTo(-(std::fabs(hips)>90.f?Heading(Cross(Sub(out.p[leg[0][0]],out.p[leg[1][0]]),Vec4{0,1,0,0})):hips)),out.r[iRoot]));
    const float ankle=std::max(down[0].p[leg[0][2]][1],down[1].p[leg[1][2]][1]);
    const float mid=0.5f*(out.p[leg[0][0]][1]+out.p[leg[1][0]][1])-ankle, full=Len(out.lp[leg[0][1]])+Len(out.lp[leg[0][2]]);
    out.lp[iRoot][1]-=mid-0.955f*full;
    out.lp[iRoot][0]-=0.5f*(out.p[leg[0][0]][0]+out.p[leg[1][0]][0]);
    out.Solve();
    for(int s=0;s<2;++s) {
        const size_t fo=leg[s][2],to=leg[s][3];
        const float mine=s?1.f:-1.f, open=9.f*mine;
        Vec4 at=Add(Add(out.p[leg[s][0]],Way(90.f),0.012f*mine),Way(0.f),0.014f); at[1]=ankle;
        PlantLeg(out,down[s],leg[s],at,Way(open),1.05f);
        const Vec4 turn=YawTo(open-Heading(Sub(down[s].p[to],down[s].p[fo])));
        out.SetWorld(fo,Mul(turn,down[s].r[fo]));
        out.SetWorld(to,Mul(turn,down[s].r[to]));
        const size_t tip=to+1;
        if(tip<bones.size() && bones[tip].parent==int(to)) out.SetWorld(tip,Mul(turn,down[s].r[tip]));
    }
    Clip c=Still(idle,0.f);
    for(const Track& t:c.tracks) {
        const size_t i=BoneAt(bones,t.bone);
        if(i>=bones.size()) continue;
        Vec4& v=c.values[t.first].pose;
        if(t.kind==0) { for(int q=0;q<3;++q) v[q]=out.lp[i][q]; }
        else v=Unit(Inverse(out.lr[i]));
    }
    return c;
}

// v22: the planted boot stays on its spot of the floor while he turns over it; then it lifts and steps round after him.
Clip MakeTurnSteps(const Clip& idle,const std::vector<Bone>& bones,bool right) {
    const float T=0.56f, duty=0.62f, way=right?1.f:-1.f, sweep=0.5f*kTurnSpeed*T*duty;
    return Standing(idle,bones,49,T,true,[=](float u) {
        Body b;
        const float over=std::cos(2.f*pi*(u-0.5f*duty));        // +1 the left boot carries him, -1 the right
        b.down=0.022f+0.01f*std::cos(4.f*pi*(u-0.5f*duty)); b.right=-0.028f*over; b.roll=-2.2f*over;
        b.headYaw=-16.f+26.f*way; b.arms=7.f*over; b.hat=5.f*std::sin(4.f*pi*u); b.pitch=2.f;
        return b;
    },[=](float u,int s) {
        float q=u-(s?0.5f:0.f); q-=std::floor(q);
        Foot f;
        if(q<duty) { const float k=q/duty; f.about=way*sweep*(1.f-2.f*k); f.heel=16.f*Smooth(0.75f,1.f,k); return f; }
        const float k=(q-duty)/(1.f-duty), k2=k*k, k3=k2*k, m=-way*kTurnSpeed*T*(1.f-duty)*0.35f;
        f.about=(2*k3-3*k2+1)*-way*sweep+(k3-2*k2+k)*m+(-2*k3+3*k2)*way*sweep+(k3-k2)*m;
        f.up=0.042f*std::pow(std::sin(pi*k),0.9f); f.heel=16.f*(1.f-Smooth(0.f,0.6f,k));
        return f;
    });
}

// v22: he stops with one boot ahead; the one behind comes up beside it, then the front one draws back under him.
Clip MakeStop(const Clip& idle,const std::vector<Bone>& bones,bool leftAhead,const Clip* walk) {
    return Standing(idle,bones,33,0.5f,false,[walk](float u){
        const float fwd=1.f-Smooth(0.05f,0.5f,u), back=Smooth(0.35f,0.62f,u)*(1.f-Smooth(0.65f,1.f,u));
        Body b;
        b.down=0.034f*fwd+0.01f*back; b.ahead=0.035f*fwd-0.014f*back; b.pitch=8.f*fwd-3.f*back; b.chest=2.f*fwd-2.f*back;
        b.headPitch=2.f*fwd; b.arms=15.f*fwd+6.f*back; b.hat=-20.f*Smooth(0.f,0.2f,u)*fwd+9.f*back;
        if(walk) {   // Deluxe: he goes on over his boots, comes back past upright and rocks once more; his eyes stay ahead till he stands
            const float go=Smooth(0.f,.16f,u)*(1.f-Smooth(.2f,.5f,u)), again=Smooth(.6f,.78f,u)*(1.f-Smooth(.78f,1.f,u));
            b.down+=.020f*go-.006f*back; b.ahead+=.030f*go; b.pitch+=8.f*go-3.5f*back+2.f*again; b.chest+=7.f*go-3.f*back;
            b.headPitch-=4.f*go-2.f*back; b.arms+=17.f*go-9.f*back+4.f*again; b.hat+=26.f*go-16.f*back+7.f*again; b.roll=2.5f*go-1.5f*back;
            b.face=1.f-Smooth(.5f,1.f,u);
        }
        return b;
    },[=](float u,int s) {
        const bool front=(s==0)==leftAhead;
        const float k=front?Smooth(0.5f,0.88f,u):Smooth(0.04f,0.52f,u);
        Foot f;
        f.ahead=(front?0.11f:-0.12f)*(1.f-k); f.up=(front?0.022f:0.04f)*std::sin(pi*k); f.heel=front?0.f:34.f*(1.f-Smooth(0.f,0.75f,k));
        return f;
    },walk);
}

// v23: a push off the boot behind, then low over the other one, which glides; the free arm, the sack and the hat trail.
namespace {
Foot GlideFoot(float way,float u,int s) {
    const float F=std::cos(way*pi/180.f), R=std::sin(way*pi/180.f), fwd=std::max(0.f,F), side=std::fabs(R);
    const float k=Smooth(0.f,0.25f,u), end=Smooth(0.75f,1.f,u);
    Foot f;
    if(side>0.5f) {   // the boot on that side reaches out, the other one drags behind
        const bool lead=(s==1)==(R>0.f);
        f.right=R*(lead?0.11f:-0.09f)*k; f.up=lead?0.03f*std::sin(pi*std::min(1.f,u/0.25f)):0.f; f.heel=lead?0.f:34.f*k;
        return f;
    }
    const bool lead=(s==0)==(fwd>0.f);   // ahead on the left boot, as the run goes on from there; backwards on the right
    const float far1=fwd>0.f?0.17f:0.10f, behind=fwd>0.f?0.27f:0.12f;
    if(fwd>0.f) { f.ahead=lead?far1*k:-behind*k*(1.f-0.35f*end); f.heel=lead?0.f:66.f*k; f.up=lead?0.028f*std::sin(pi*std::min(1.f,u/0.25f)):0.008f*k+0.042f*k*end; }
    else { f.ahead=lead?-far1*k:behind*k; f.heel=lead?18.f*k:0.f; }
    return f;
}
}
Clip MakeGlide(const Clip& idle,const std::vector<Bone>& bones,float way) {
    const float F=std::cos(way*pi/180.f), R=std::sin(way*pi/180.f), fwd=std::max(0.f,F), back=std::max(0.f,-F), side=std::fabs(R);
    Clip c=Standing(idle,bones,33,0.28f,false,[=](float u){
        const float k=Smooth(0.f,0.22f,u), deep=Smooth(0.05f,0.35f,u)*(1.f-0.45f*Smooth(0.7f,1.f,u)), late=Smooth(0.1f,0.4f,u);
        Body b;
        b.down=0.04f*k+(0.045f+0.02f*fwd)*deep; b.ahead=(0.07f*fwd-0.03f*back)*k; b.right=0.03f*R*k;
        b.pitch=(21.f*fwd-9.f*back+4.f*side)*k+16.f*fwd*deep; b.roll=15.f*R*k; b.chest=(9.f*fwd-4.f*back)*deep;
        b.headPitch=5.f*fwd*k; b.headYaw=16.f*R*k; b.arms=(52.f*fwd+26.f*back+30.f*side)*late; b.hat=(-34.f*fwd+18.f*back-10.f*side)*late;
        return b;
    },[=](float u,int s) { return GlideFoot(way,u,s); });
    c.loop=0;
    return c;
}

Clip MakeStand(const Clip& idle,const std::vector<Bone>& bones,int id,bool plus,const Clip* walk) {
    if(plus && id==kStBreathe)return Standing(idle,bones,241,15.f,true,[](float u){
        Body b;
        float breath=std::sin(10*pi*u), shift=std::sin(4*pi*u);
        auto pulse=[u](float start,float end){
            float mid=(start+end)*.5f;
            return Smooth(start,mid,u)*(1-Smooth(mid,end,u));
        };
        float glance=pulse(.17f,.4f), shrug=pulse(.61f,.72f), settle=pulse(.69f,.81f);
        b.down=.015f-.008f*breath+.022f*shrug;
        b.right=.033f*shift; b.roll=2.4f*shift-4*shrug;
        b.chest=-2.5f*breath+5*shrug; b.arms=4*breath+13*shrug-4*settle;
        b.headPitch=-2*breath+8*shrug-5*glance;
        b.headYaw=9*shift-23*glance+12*shrug;
        // The eyes lead, the shoulders follow, the hat trails the return.
        const float nod=pulse(.80f,.87f),look=pulse(.81f,.94f);
        b.headYaw+=19*look;
        b.headPitch+=10*nod-4*look;
        b.right+=.016f*look;
        b.chest+=4*nod;
        b.arms+=6*look;
        b.hat=4*std::sin(10*pi*u-.8f)+9*settle+10*pulse(.83f,.91f)-6*pulse(.90f,.97f);
        return b;
    });
    if(id==kStBreathe) return Standing(idle,bones,97,6.f,true,[](float u){
        // Two breaths a loop, the weight once from one boot to the other, and a slow look around.
        const float breath=std::sin(4.f*pi*u), shift=std::sin(2.f*pi*u);
        Body b;
        b.down=0.012f-0.008f*breath; b.right=0.03f*shift; b.roll=2.f*shift;
        b.chest=-3.f*breath; b.arms=4.5f*breath+1.5f*shift; b.headPitch=-1.5f*std::sin(4.f*pi*u-0.5f);
        b.headYaw=-16.f+16.f*std::sin(2.f*pi*u-0.9f); b.hat=5.f*std::sin(4.f*pi*u-1.4f);
        return b;
    });
    if(id==kStSettle) return Standing(idle,bones,33,0.5f,false,[](float u){
        // Out of the run: the weight carries on over the boots, comes back a little past upright, and rests.
        const float fwd=Smooth(0.f,0.22f,u)*(1.f-Smooth(0.22f,0.55f,u)), back=Smooth(0.35f,0.6f,u)*(1.f-Smooth(0.62f,1.f,u));
        Body b;
        b.down=0.03f*fwd+0.008f*back; b.ahead=0.06f*fwd-0.02f*back; b.pitch=9.f*fwd-3.f*back; b.chest=3.f*fwd-2.f*back;
        b.headPitch=2.f*fwd; b.arms=16.f*fwd+6.f*back; b.hat=-20.f*fwd+9.f*back;
        return b;
    });
    const bool hard=id==kStLandHard;
    Clip c=Standing(idle,bones,33,hard?0.42f:0.26f,false,[hard,plus,walk](float u){
        // The knees give and push back up, with a small rise past rest.
        const float k=Smooth(0.f,hard?0.28f:0.32f,u)*(1.f-Smooth(hard?0.4f:0.38f,0.85f,u)), over=Smooth(0.6f,0.82f,u)*(1.f-Smooth(0.82f,1.f,u));
        const float deep=plus?(walk?(hard?1.32f:.9f):hard?1.1f:.7f):(hard?1.f:0.6f);
        Body b;
        b.down=0.13f*deep*k-0.006f*over; b.ahead=-0.02f*deep*k; b.pitch=20.f*deep*k-1.5f*over; b.chest=6.f*deep*k; b.headPitch=4.f*deep*k;
        b.arms=(hard?42.f:30.f)*std::max(k,1.f-Smooth(0.f,0.3f,u))*(1.f-Smooth(0.5f,1.f,u)); b.hat=18.f*deep*std::sin(pi*std::min(1.f,u*1.3f))*(u<0.5f?1.f:-0.6f)*(u<0.77f?1.f:0.f);
        if(plus){
            const float lag=Smooth(.13f,.44f,u)*(1-Smooth(.44f,.95f,u));
            b.hat=deep*(23*std::sin(2*pi*u)+6*std::sin(4*pi*u))*(1-u);
            b.roll=deep*(4*k-3*over);
            b.right=.016f*deep*(k-over);
            b.arms+=deep*(12*lag-5*over);
            b.chest+=deep*(7*lag-4*over);
            b.headPitch+=deep*(6*lag-8*k)-5*over;
            if(walk) { b.face=1.f-Smooth(.55f,1.f,u); b.arms*=.75f; }   // his eyes stay on the way; only then he looks about again
        }
        return b;
    },Planted{},walk);
    // What the fall did with his arm, his hat and his back is still there as the boots touch, and comes down after them.
    if(plus && walk) ComeFrom(c,MakeJump(*walk,idle,bones,true),1.f,bones,[hard](float u) { return 1.f-Smooth(0.f,hard?.40f:.42f,u); });
    return c;
}

Clip MakeExtra(const Clip& walk,const Clip& idle,const std::vector<Bone>& bones,int id) {
    const float T=kExtraTime[id];
    const bool ears=HasEars(bones);
    const auto bump=[](float a,float b,float t) { const float m=.5f*(a+b); return Smooth(a,m,t)*(1.f-Smooth(m,b,t)); };
    Clip c;
    if(id==kExWobble) {
        c=Standing(idle,bones,65,T,false,[=](float u){
            // The landing first, as on firm ground; then the floor goes on without him: over to one side, to the other, and less each time.
            const float t=u*T, k=Smooth(0.f,.085f,t)*(1.f-Smooth(.10f,.32f,t)), on=Smooth(.08f,.20f,t)*(1.f-Smooth(.55f,1.f,u)), w=2.f*pi*(t-.08f)/.44f;
            Body b;
            b.down=.117f*k+.030f*on; b.pitch=18.f*k+4.f*on*std::cos(w); b.chest=5.4f*k-3.f*on*std::cos(w);
            b.right=.050f*on*std::sin(w); b.roll=14.f*on*std::sin(w); b.arms=18.f*k; b.headPitch=-3.f*k+3.f*on; b.headYaw=4.f*on*std::sin(w-.6f);
            b.hat=20.f*on*std::cos(w-.9f)+14.f*k; b.face=1.f-Smooth(.75f,1.f,u);
            return b;
        },Planted{},&walk);
        ComeFrom(c,MakeJump(walk,idle,bones,true),1.f,bones,[=](float u) { return 1.f-Smooth(0.f,.30f,u*T); });
    } else if(id==kExCheer) {
        const auto high=[=](float t) { return .135f*std::max(0.f,std::sin(pi*std::clamp((t-.17f)/.34f,0.f,1.f)))+.085f*std::max(0.f,std::sin(pi*std::clamp((t-.62f)/.28f,0.f,1.f))); };
        const auto dip=[=](float t) { return bump(0.f,.24f,t)+.8f*bump(.46f,.68f,t)+.7f*bump(.86f,1.12f,t); };
        c=Standing(idle,bones,97,T,false,[=](float u){
            const float t=u*T, up=high(t), d=dip(t), glad=Smooth(.08f,.24f,t)*(1.f-Smooth(1.02f,1.4f,t));
            Body b;
            b.down=.075f*d-up; b.pitch=11.f*d-3.f*glad; b.chest=5.f*d-8.f*glad; b.headPitch=5.f*d-11.f*glad; b.roll=4.f*glad*std::sin(2.f*pi*t/.45f);
            b.hat=30.f*(up*7.f-d*.5f); b.face=Smooth(0.f,.1f,t)*(1.f-Smooth(1.15f,1.5f,t));
            return b;
        },[=](float u,int s) {
            const float up=high(u*T);
            Foot f; f.up=up*(s?.94f:1.f); f.heel=std::min(34.f,up*300.f)*(s?1.f:.7f); f.ahead=(s?-.02f:.02f)*std::min(1.f,up*9.f);
            return f;
        },&walk);
    } else if(id==kExShiver) {
        c=Standing(idle,bones,157,T,false,[=](float u){
            const float t=u*T, on=Smooth(.05f,.45f,t)*(1.f-Smooth(T-.5f,T,t));
            const float shake=on*(.55f+.45f*std::sin(2.f*pi*t/.86f-1.2f)), q=2.f*pi*9.f*t;   // it comes in waves
            Body b;
            b.down=.046f*on+.006f*shake*std::sin(q); b.pitch=9.f*on; b.chest=13.f*on; b.headPitch=11.f*on+2.4f*shake*std::sin(q+1.f);
            b.roll=2.6f*shake*std::sin(q); b.right=.010f*shake*std::sin(q+.5f); b.headYaw=4.2f*shake*std::sin(q*.77f); b.arms=-3.f*on; b.hat=5.f*shake*std::sin(q-1.f);
            b.face=.8f*on;
            return b;
        },Planted{},&walk);
    } else {
        // Three stamps, one boot and the other; the rabbit thumps with one paw, as rabbits do.
        static const float when[4]={.18f,.50f,.82f,1.14f};
        const int times=ears?4:3;
        const auto lift=[=](float t,int s) { float up=0.f; for(int i=0;i<times;++i) if((ears?1:1-i%2)==s) { const float v=(t-when[i])/(ears?.22f:.30f); if(v>0.f&&v<1.f) up=std::max(up,v<.7f?Smooth(0.f,.7f,v):1.f-Smooth(.7f,1.f,v)*1.f); } return up; };
        const auto hit=[=](float t) { float h=0.f; for(int i=0;i<times;++i) h+=bump(when[i]+(ears?.17f:.24f),when[i]+(ears?.32f:.46f),t); return h; };
        c=Standing(idle,bones,113,T,false,[=](float u){
            const float t=u*T, on=Smooth(0.f,.2f,t)*(1.f-Smooth(T-.4f,T,t)), l=lift(t,0), r=lift(t,1), h=hit(t);
            Body b;
            b.down=.008f*on+.022f*h-.008f*(l+r); b.right=.050f*(l-r); b.roll=6.5f*(l-r); b.pitch=3.f*h; b.chest=3.f*on+4.f*h;
            b.headPitch=7.f*on+3.f*h; b.headYaw=ears?0.f:5.f*(r-l); b.arms=7.f*on+6.f*h; b.hat=-9.f*(l+r)+16.f*h; b.face=on*.9f;
            return b;
        },[=](float u,int s) {
            const float v=lift(u*T,s);
            Foot f; f.up=(ears?.080f:.115f)*v; f.ahead=.022f*v; f.heel=ears?-6.f*v:9.f*v;
            if(ears) f.up+=.012f*v;
            return f;
        },&walk);
    }
    if(id==kExStamp) { c.loop=0; return c; }
    AimBones(c,idle,bones,c.tracks.front().count,false,[&](float u,std::vector<Aim>& a) {
        const float t=u*T;
        if(id==kExWobble) {   // out like a tightrope walker's, against the lean
            const float on=Smooth(.02f,.26f,t)*(1.f-Smooth(.58f,1.f,u)), w=2.f*pi*(t-.08f)/.44f, s=std::sin(w-.35f), q=std::cos(w-.35f);
            a.push_back({lArm,Dir(.93f,.16f+.48f*s,-.22f+.25f*q),on});
            a.push_back({lForearm,Dir(.80f,.44f+.50f*s,-.28f+.30f*q),.95f*on});
        } else if(id==kExCheer) {   // the fist up, and twice more
            const float on=Smooth(.03f,.36f,t)*(1.f-Smooth(1.0f,1.47f,t)), pump=bump(.40f,.66f,t)+bump(.80f,1.04f,t);
            a.push_back({lArm,Dir(.50f+.22f*pump,.86f-.62f*pump,-.16f-.12f*pump),on});
            a.push_back({lForearm,Dir(.06f,.98f,-.14f),on});
        } else {   // his free arm across him, the hand rubbing up and down
            const float on=Smooth(.02f,.42f,t)*(1.f-Smooth(T-.5f,T-.02f,t)), rub=std::sin(2.f*pi*t/.36f);
            a.push_back({lArm,Dir(.30f,-.72f,-.62f),on});
            a.push_back({lForearm,Dir(-.66f,.30f+.22f*rub,-.74f),on});
        }
    });
    c.loop=0;
    return c;
}

// v19: the jump, its phase set by the vertical speed: 0 take-off, 0.5 the top, 1 falling as fast as he took off. Boots
// are placed from the hips: the push, one knee up and the other leg trailing, gathered at the top, reaching for the floor.
Clip MakeJump(const Clip& walk,const Clip& idle,const std::vector<Bone>& bones,bool plus) {
    struct Key { float u, leadAhead,leadDown,leadHeel, trailAhead,trailDown,trailHeel, pitch,chest,headPitch; };
    Key keys[]={
        {0.00f, -0.02f,0.335f,48.f, -0.12f,0.325f,62.f, 10.f,  4.f, -4.f},
        {0.22f,  0.16f,0.165f,14.f, -0.19f,0.265f,74.f,  7.f, -6.f, -9.f},
        {0.50f,  0.17f,0.195f, 4.f, -0.15f,0.205f,66.f,  4.f, -2.f,  2.f},
        {0.75f,  0.16f,0.270f,-8.f, -0.06f,0.255f,30.f,  3.f,  2.f,  9.f},
        {1.00f,  0.12f,0.300f,-12.f, 0.00f,0.290f, 8.f,  6.f,  3.f, 12.f}};
    if(plus){
        keys[0].pitch=14; keys[1].leadDown=.14f;keys[1].trailHeel=82;
        keys[2].pitch=1;keys[2].leadAhead=.20f;keys[2].trailDown=.18f;
        keys[1].leadAhead=.18f;keys[1].chest=-10;
        keys[2].trailHeel=77;keys[2].chest=-5;keys[2].headPitch=6;
        keys[3].headPitch=12;keys[3].trailAhead=-.09f;
        keys[3].leadHeel=-14;keys[3].pitch=6;
        keys[4].pitch=11;keys[4].chest=6;keys[4].trailAhead=.03f;
    }
    constexpr int n=int(sizeof keys/sizeof keys[0]);
    auto at=[&](float u,float Key::*m) {   // smooth through the keys
        int i=0; while(i<n-2 && u>keys[i+1].u) ++i;
        const Key &a=keys[i],&b=keys[i+1]; const float h=b.u-a.u,f=std::clamp((u-a.u)/h,0.f,1.f);
        auto slope=[&](int k){ return k<=0||k>=n-1?0.f:(keys[k+1].*m-keys[k-1].*m)/(keys[k+1].u-keys[k-1].u); };
        const float f2=f*f,f3=f2*f;
        return (2*f3-3*f2+1)*(a.*m)+(f3-2*f2+f)*h*slope(i)+(-2*f3+3*f2)*(b.*m)+(f3-f2)*h*slope(i+1);
    };
    const size_t iRoot=BoneAt(bones,root),iChest=BoneAt(bones,spine1),iHead=BoneAt(bones,head);
    const size_t leg[2][4]={{BoneAt(bones,lThigh),BoneAt(bones,lCalf),BoneAt(bones,lFoot),BoneAt(bones,lToe)},
                            {BoneAt(bones,rThigh),BoneAt(bones,rCalf),BoneAt(bones,rFoot),BoneAt(bones,rToe)}};
    for(const auto& l:leg) for(size_t i:l) if(i>=bones.size()) throw std::runtime_error("leg bones not found");
    if(iRoot>=bones.size()||iChest>=bones.size()||iHead>=bones.size()) throw std::runtime_error("body bones not found");
    const Means mean=TrackMeans(walk);
    Rig rest{bones,{},{},{},{}},run=rest;
    for(const Bone& b:bones) {
        const Track *pt=Find(idle,b.hash,0),*rt=Find(idle,b.hash,1),*wp=Find(walk,b.hash,0),*wr=Find(walk,b.hash,1);
        rest.lp.push_back(pt?Sample(idle,*pt,0.f):Vec4{0,0,0,1});
        rest.lr.push_back(rt?Inverse(Unit(Sample(idle,*rt,0.f))):Vec4{0,0,0,1});
        run.lp.push_back(wp?Sample(walk,*wp,0.f):Vec4{0,0,0,1});
        run.lr.push_back(wr?Inverse(Unit(mean.v[TrackIndex(walk,*wr)])):Vec4{0,0,0,1});
    }
    rest.Solve(); run.Solve();
    const Vec4 up{0,1,0,0}, tipAxis=Cross(up,Way(0.f)), heelAxis=Cross(Way(0.f),up);
    const uint32_t samples=41;
    std::vector<Rig> pose(samples,rest);
    for(uint32_t j=0;j<samples;++j) {
        const float u=float(j)/float(samples-1);
        Rig& k=pose[j];
        for(size_t i=0;i<bones.size();++i) if(i!=iRoot && !IsLegBone(bones[i].hash) && bones[i].hash!=pelvis && bones[i].hash!=spine) k.lr[i]=run.lr[i];
        const float pitch=at(u,&Key::pitch);
        k.lr[iRoot]=Mul(About(tipAxis,pitch),rest.r[iRoot]);
        k.Solve();
        k.SetWorld(iChest,Mul(About(tipAxis,pitch+at(u,&Key::chest)),run.r[iChest]));
        k.SetWorld(iHead,Mul(About(tipAxis,at(u,&Key::headPitch)),run.r[iHead]));
        for(int s=0;s<2;++s) {
            const size_t fo=leg[s][2],to=leg[s][3];
            const float ahead=at(u,s?&Key::trailAhead:&Key::leadAhead),down=at(u,s?&Key::trailDown:&Key::leadDown),heel=at(u,s?&Key::trailHeel:&Key::leadHeel);
            const float open=s?6.f:-6.f;
            Vec4 ankle=Add(Add(k.p[leg[s][0]],Way(0.f),ahead),Way(90.f),0.012f*(s?1.f:-1.f)); ankle[1]-=down;
            PlantLeg(k,rest,leg[s],ankle,Way(open),1.08f);
            const Vec4 turn=YawTo(open-Heading(Sub(rest.p[to],rest.p[fo])));
            const Vec4 foot=Mul(About(heelAxis,-heel),turn);
            k.SetWorld(fo,Mul(foot,rest.r[fo]));
            k.SetWorld(to,Mul(Mul(About(heelAxis,-heel*1.15f),turn),rest.r[to]));
        }
    }
    Clip c=Bake(idle,samples,1.f,false,[&](const Track& t,float u,Vec4 p){
        const size_t i=BoneAt(bones,t.bone);
        if(i>=bones.size()) return p;
        const Rig& k=pose[std::min(samples-1,uint32_t(u*float(samples-1)+0.5f))];
        if(t.kind==0) { for(int q=0;q<3;++q) p[q]=k.lp[i][q]; return p; }
        return Unit(Inverse(k.lr[i]));
    });
    uint32_t hat=0;
    const bool ears=HasEars(bones);
    for(const Bone& b:bones) if(!ears && b.name=="Bip01Ponytail1") hat=b.hash;
    AimBones(c,idle,bones,samples,false,[&](float u,std::vector<Aim>& a){
        const float off=1.f-Smooth(0.f,0.2f,u), rise=Smooth(0.04f,0.22f,u)*(1.f-Smooth(0.38f,0.56f,u));
        const float top=Smooth(0.36f,0.52f,u)*(1.f-Smooth(0.56f,0.75f,u)), fall=Smooth(0.55f,0.85f,u);
        // A rabbit's ears lie back in the rise, float at the top and stand up in the fall: both of them, his left one is number 2.
        if(ears) for(int side=0;side<2;++side) {
            const float x=side?1.f:-1.f;
            a.push_back({side?ear2:ear1,Blend({{off+rise,Dir(.30f*x,.42f,.86f)},{top,Dir(.34f*x,.74f,.58f)},{fall,Dir(.22f*x,.97f,.12f)}}),plus?.85f:.65f});
        }
        if(plus){
            const float brace=Smooth(.68f,.96f,u);
            a.push_back({lArm,Blend({{off,Dir(.22f,-.65f,-.75f)},{rise,Dir(.4f,.89f,-.2f)},{top,Dir(.94f,.22f,-.24f)},{fall,Dir(.92f,.25f,.22f)},{brace,Dir(.65f,.61f,-.45f)}}),1.f});
            a.push_back({lForearm,Blend({{off,Dir(.12f,.24f,-.9f)},{rise,Dir(.1f,.83f,.52f)},{top,Dir(.42f,.82f,-.16f)},{fall,Dir(.44f,.79f,.22f)},{brace,Dir(.21f,.79f,-.52f)}}),.92f});
            if(hat)a.push_back({hat,Blend({{off+rise,Dir(.17f,-.81f,.55f)},{top,Dir(-.12f,-.4f,.93f)},{fall,Dir(.2f,.63f,.75f)}}),.84f});
            return;
        }
        // The free arm swings up with the push, opens at the top and balances the fall; the sack's arm stays low.
        a.push_back({lArm,Blend({{off,Dir(0.3f,-0.45f,-0.85f)},{rise,Dir(0.35f,0.75f,-0.55f)},{top,Dir(0.8f,0.3f,-0.35f)},{fall,Dir(0.85f,0.4f,0.f)}}),1.f});
        a.push_back({lForearm,Blend({{off,Dir(0.1f,0.1f,-1.f)},{rise,Dir(0.1f,0.95f,-0.3f)},{top,Dir(0.7f,0.6f,-0.35f)},{fall,Dir(0.6f,0.8f,-0.1f)}}),0.9f});
        if(hat) a.push_back({hat,Blend({{off+rise,Dir(0.1f,-0.65f,0.75f)},{top,Dir(0.1f,-0.1f,1.f)},{fall,Dir(0.1f,0.6f,0.8f)}}),0.7f});
    });
    c.loop=0;
    return c;
}

// Deluxe: the pose of the jump goes by his speed, so where a jump pad throws him up, and in a long fall, it stood still.
// Two loops for there. Up: stretched out, his free arm waving high, the boots kicking slowly behind. Down: his arm goes
// round for balance, the boots run in the air, and he looks where he will land.
Clip MakeAir(const Clip& walk,const Clip& idle,const std::vector<Bone>& bones,bool falling) {
    const Clip jump=MakeJump(walk,idle,bones,true);
    const size_t iRoot=BoneAt(bones,root),iChest=BoneAt(bones,spine1),iHead=BoneAt(bones,head);
    const size_t leg[2][4]={{BoneAt(bones,lThigh),BoneAt(bones,lCalf),BoneAt(bones,lFoot),BoneAt(bones,lToe)},
                            {BoneAt(bones,rThigh),BoneAt(bones,rCalf),BoneAt(bones,rFoot),BoneAt(bones,rToe)}};
    const size_t arm=BoneAt(bones,lArm),fore=BoneAt(bones,lForearm);
    if(std::max({iRoot,iChest,iHead,arm,fore+1})>=bones.size()) throw std::runtime_error("body bones not found");
    for(const auto& l:leg) for(size_t i:l) if(i>=bones.size()) throw std::runtime_error("leg bones not found");
    const auto poseOf=[&](const Clip& c,float u) {
        Rig k{bones,{},{},{},{}};
        for(const Bone& b:bones) {
            const Track *pt=Find(c,b.hash,0),*rt=Find(c,b.hash,1);
            k.lp.push_back(pt?Sample(c,*pt,u):Vec4{0,0,0,1});
            k.lr.push_back(rt?Inverse(Unit(Sample(c,*rt,u))):Vec4{0,0,0,1});
        }
        k.Solve();
        return k;
    };
    const Rig rest=poseOf(idle,0.f), base=poseOf(jump,falling?0.97f:0.22f);
    const Vec4 up{0,1,0,0}, tip=Cross(up,Way(0.f)), lean=Cross(up,Way(90.f)), heelAxis=Cross(Way(0.f),up);
    const uint32_t samples=49;
    std::vector<Rig> keys;
    for(uint32_t j=0;j<samples;++j) {
        const float t=2.f*pi*float(j%(samples-1))/float(samples-1), s1=std::sin(t), c1=std::cos(t);
        Rig k=base;
        const float pitch=falling?2.5f*std::sin(2.f*t):2.5f*s1-3.f, roll=falling?5.f*s1:4.f*c1;
        k.lr[iRoot]=Mul(Mul(About(tip,pitch),About(lean,roll)),base.r[iRoot]);
        k.Solve();
        k.SetWorld(iChest,Mul(Mul(YawTo(falling?9.f*c1:6.f*s1),Mul(About(tip,falling?3.f*c1:-5.f+3.f*s1),About(lean,-0.5f*roll))),base.r[iChest]));
        k.SetWorld(iHead,Mul(About(tip,falling?4.f+2.f*c1:-5.f-2.f*s1),base.r[iHead]));
        for(int s=0;s<2;++s) {
            const size_t fo=leg[s][2],to=leg[s][3];
            const float mine=s?1.f:-1.f, a=t+(s?pi:0.f), go=std::sin(a), lift=std::max(0.f,std::cos(a));
            const float ahead=falling?0.03f+0.135f*go:-0.05f+0.115f*go, down=falling?0.285f-0.075f*lift:0.305f-0.06f*lift, heel=falling?14.f-30.f*go+34.f*lift:46.f-20.f*go;
            Vec4 ankle=Add(Add(k.p[leg[s][0]],Way(0.f),ahead),Way(90.f),(falling?0.035f:0.018f)*mine); ankle[1]-=down;
            PlantLeg(k,rest,leg[s],ankle,Way(6.f*mine),1.08f);
            const Vec4 turn=YawTo(6.f*mine-Heading(Sub(rest.p[to],rest.p[fo])));
            k.SetWorld(fo,Mul(Mul(About(heelAxis,-heel),turn),rest.r[fo]));
            k.SetWorld(to,Mul(Mul(About(heelAxis,-heel*1.1f),turn),rest.r[to]));
        }
        const auto aim=[&](size_t bone,const Vec4& to) { k.SetWorld(bone,Mul(FromTo(Sub(k.p[bone+1],k.p[bone]),to),k.r[bone])); };
        const auto dir=[](float right,float high,float ahead) { return Norm3(Add(Add(Vec4{0,high,0,0},Way(90.f),right),Way(0.f),ahead)); };
        // (his free arm is the left one: right < 0 is away from him)
        if(falling) { aim(arm,dir(-0.95f,0.30f+0.55f*s1,0.62f*c1)); aim(fore,dir(-0.62f,0.62f+0.55f*std::sin(t-0.6f),0.62f*std::cos(t-0.6f))); }
        else { aim(arm,dir(-0.50f-0.10f*s1,0.92f,0.14f)); aim(fore,dir(-0.10f-0.46f*std::sin(t-0.5f),0.95f,0.10f)); }
        keys.push_back(std::move(k));
    }
    Clip c=Bake(idle,samples,falling?kFallTurn:kSoarTurn,true,[&](const Track& t,float u,Vec4 p){
        const size_t i=BoneAt(bones,t.bone);
        if(i>=bones.size()) return p;
        const Rig& k=keys[std::min(samples-1,uint32_t(u*float(samples-1)+0.5f))];
        if(t.kind==0) { for(int q=0;q<3;++q) p[q]=k.lp[i][q]; return p; }
        return Unit(Inverse(k.lr[i]));
    });
    return c;
}

// The double jump of a hero with a restless idle (Rosso): one forward turn about his chest, tucked, out of the jump's own
// rising pose and back into its falling one. Every key is a blend of whole poses, so nothing of the idle shows in it.
Clip MakeSomersault(const Clip& walk,const Clip& idle,const std::vector<Bone>& bones,bool plus) {
    const Clip jump=MakeJump(walk,idle,bones,plus);
    const size_t iRoot=BoneAt(bones,root),iChest=BoneAt(bones,spine1),iHead=BoneAt(bones,head);
    const size_t leg[2][4]={{BoneAt(bones,lThigh),BoneAt(bones,lCalf),BoneAt(bones,lFoot),BoneAt(bones,lToe)},
                            {BoneAt(bones,rThigh),BoneAt(bones,rCalf),BoneAt(bones,rFoot),BoneAt(bones,rToe)}};
    const size_t arm[2][3]={{BoneAt(bones,lArm),BoneAt(bones,lForearm),BoneAt(bones,lForearm)+1},{BoneAt(bones,rArm),BoneAt(bones,rForearm),BoneAt(bones,rForearm)+1}};
    const auto poseOf=[&](const Clip& c,float u) {
        Rig k{bones,{},{},{},{}};
        for(const Bone& b:bones) {
            const Track *pt=Find(c,b.hash,0),*rt=Find(c,b.hash,1);
            k.lp.push_back(pt?Sample(c,*pt,u):Vec4{0,0,0,1});
            k.lr.push_back(rt?Inverse(Unit(Sample(c,*rt,u))):Vec4{0,0,0,1});
        }
        k.Solve();
        return k;
    };
    const Vec4 up{0,1,0,0}, tip=Cross(up,Way(0.f)), heelAxis=Cross(Way(0.f),up);
    const Rig rest=poseOf(idle,0.f);
    // The tuck: knees to the belly, soles down, chin in, the free hand on the shins; the basket arm stays close.
    Rig tuck=rest;
    tuck.SetWorld(iChest,Mul(About(tip,26.f),rest.r[iChest]));
    tuck.SetWorld(iHead,Mul(About(tip,44.f),rest.r[iHead]));
    for(int s=0;s<2;++s) {
        const float open=s?10.f:-10.f, heel=s?24.f:18.f;
        Vec4 ankle=Add(tuck.p[leg[s][0]],Way(0.f),s?0.125f:0.145f); ankle[1]-=s?0.095f:0.075f;
        PlantLeg(tuck,rest,leg[s],ankle,Norm3(Add(Way(open),up,0.9f)),1.f);
        const Vec4 turn=Mul(About(heelAxis,-heel),YawTo(open-Heading(Sub(rest.p[leg[s][3]],rest.p[leg[s][2]]))));
        tuck.SetWorld(leg[s][2],Mul(turn,rest.r[leg[s][2]]));
        tuck.SetWorld(leg[s][3],Mul(turn,rest.r[leg[s][3]]));
        const auto aim=[&](size_t bone,size_t child,const Vec4& to) { tuck.SetWorld(bone,Mul(FromTo(Sub(tuck.p[child],tuck.p[bone]),to),tuck.r[bone])); };
        aim(arm[s][0],arm[s][1],s?Dir(-.55f,-.62f,-.42f):Dir(.45f,-.66f,-.60f));
        aim(arm[s][1],arm[s][2],s?Dir(-.05f,-.35f,-.93f):Dir(-.35f,-.45f,-.82f));
    }
    if(HasEars(bones)) for(size_t i=0;i<bones.size();++i) if(bones[i].hash==ear1||bones[i].hash==ear2)   // laid back by the turn, level with each other
        tuck.SetWorld(i,Mul(FromTo(Sub(tuck.p[i+1],tuck.p[i]),Dir(bones[i].hash==ear2?.26f:-.26f,.34f,.90f)),tuck.r[i]));
    const uint32_t samples=61;
    std::vector<Rig> keys;
    for(uint32_t j=0;j<samples;++j) {
        const float u=float(j)/float(samples-1);
        Rig k=poseOf(jump,0.12f+0.38f*u);   // it lasts as long as he rises: the top is phase 0.5
        const Vec4 centre=k.p[iChest];
        const float in=Smooth(0.f,0.30f,u)*(1.f-Smooth(0.62f,0.98f,u));
        for(size_t i=0;i<bones.size();++i) k.lr[i]=Nlerp(k.lr[i],tuck.lr[i],in,true);
        for(size_t i=0;i<bones.size();++i) if(i!=iRoot) for(int c=0;c<3;++c) k.lp[i][c]+=(tuck.lp[i][c]-k.lp[i][c])*in;
        // The turn gathers speed as he tucks and gives it back as he opens: one curve without a corner in it.
        const float v=std::clamp((u-0.02f)/0.94f,0.f,1.f), turn=v*v*v*(v*(6.f*v-15.f)+10.f);
        k.lr[iRoot]=Mul(About(tip,360.f*(0.75f*turn+0.25f*Smooth(0.02f,0.96f,u))),k.lr[iRoot]);
        k.Solve();
        const Vec4 off=Sub(centre,k.p[iChest]);
        for(int c=0;c<3;++c) k.lp[iRoot][c]+=off[c];
        k.lp[iRoot][1]+=0.12f*std::sin(pi*Smooth(0.f,1.f,u));
        k.Solve();
        keys.push_back(std::move(k));
    }
    Clip c=Bake(idle,samples,0.6f,false,[&](const Track& t,float u,Vec4 p){
        const size_t i=BoneAt(bones,t.bone);
        if(i>=bones.size()) return p;
        const Rig& k=keys[std::min(samples-1,uint32_t(u*float(samples-1)+0.5f))];
        if(t.kind==0) { for(int q=0;q<3;++q) p[q]=k.lp[i][q]; return p; }
        return Unit(Inverse(k.lr[i]));
    });
    CloseFullTurn(c,root);
    c.loop=0;
    return c;
}

// v19.1 ledges. The edge's place is known from how he is moved (he hangs 1.55 m below it), so both hands are put on it
// and stay there while the body moves. Units are the rig's (x 1.5 = metres); +Y up, ahead -Z, his right -X.
namespace {
constexpr float kEdgeUp=1.55f/1.5f, kEdgeAhead=0.42f/1.5f;
struct LedgePose {
    float w=1.f;                        // 1 = this pose, 0 = the idle one
    float edge=kEdgeUp, ahead=kEdgeAhead, grip[2]={1.f,1.f}, slide[2]={0,0}, lift[2]={0,0};   // hands: left, right
    float down=0, forth=0, right=0, pitch=0, roll=0, chest=0, headPitch=0, hat=0;
    float legAhead[2]={0.02f,-0.03f}, legDown[2]={0.30f,0.31f}, heel[2]={38.f,46.f};          // ankles from the hips
};
// Upper arm and forearm so the wrist comes to `wrist`, the elbow out to `elbow`; the short arms may stretch a little.
void PlaceArm(Rig& k,const Rig& rest,const size_t* arm,Vec4 wrist,const Vec4& elbow,float weight) {
    const size_t up=arm[0],fo=arm[1],ha=arm[2];
    const Vec4 keepUp=k.lr[up],keepFo=k.lr[fo],from=k.p[up];
    float l1=Len(k.lp[fo]),l2=Len(k.lp[ha]);
    Vec4 d=Sub(wrist,from);
    float dist=Len(d);
    const float more=1.f+(std::clamp(dist/((l1+l2)*0.99f),1.f,1.2f)-1.f)*weight;
    l1*=more; l2*=more;
    for(int c=0;c<3;++c) { k.lp[fo][c]*=more; k.lp[ha][c]*=more; }
    dist=std::clamp(dist,std::fabs(l1-l2)*1.05f,(l1+l2)*0.99f);
    const Vec4 dn=Norm3(d);
    const float c1=std::clamp((l1*l1+dist*dist-l2*l2)/(2.f*l1*dist),-1.f,1.f);
    auto across=[](const Vec4& v,const Vec4& n) { return Norm3(Add(v,n,-(v[0]*n[0]+v[1]*n[1]+v[2]*n[2]))); };
    const Vec4 bend=across(elbow,dn), elbowAt=Add(Add(from,dn,l1*c1),bend,l1*std::sqrt(std::max(0.f,1.f-c1*c1))), handAt=Add(from,dn,dist);
    const Vec4 restDn=Norm3(Sub(rest.p[ha],rest.p[up])), restHinge=Cross(across(Sub(rest.p[fo],rest.p[up]),restDn),restDn), hinge=Cross(bend,dn);
    k.SetWorld(up,Mul(FrameTurn(Sub(rest.p[fo],rest.p[up]),restHinge,Sub(elbowAt,from),hinge),rest.r[up]));
    k.SetWorld(fo,Mul(FrameTurn(Sub(rest.p[ha],rest.p[fo]),restHinge,Sub(handAt,elbowAt),hinge),rest.r[fo]));
    k.lr[up]=Nlerp(keepUp,k.lr[up],weight,true);
    k.lr[fo]=Nlerp(keepFo,k.lr[fo],weight,true);
    k.Solve();
}
template<class F> Clip OnLedge(const Clip& walk,const Clip& idle,const std::vector<Bone>& bones,uint32_t samples,float duration,bool cyclic,F pose) {
    auto named=[&](const char* n) { for(size_t i=0;i<bones.size();++i) if(bones[i].name==n) return i; throw std::runtime_error("ledge bones not found"); };
    const size_t iRoot=named("Bip01"),iChest=named("Bip01Spine1"),iHead=named("Bip01Head");
    const size_t leg[2][4]={{named("Bip01LThigh"),named("Bip01LCalf"),named("Bip01LFoot"),named("Bip01LToe0")},
                            {named("Bip01RThigh"),named("Bip01RCalf"),named("Bip01RFoot"),named("Bip01RToe0")}};
    const size_t arm[2][6]={{named("Bip01LUpperArm"),named("Bip01LForearm"),named("Bip01LHand"),named("Bip01LFinger1"),named("Bip01LFinger2"),named("Bip01LFinger3")},
                            {named("Bip01RUpperArm"),named("Bip01RForearm"),named("Bip01RHand"),named("Bip01RFinger1"),named("Bip01RFinger2"),named("Bip01RFinger3")}};
    const size_t sack[4]={named("Box25"),named("Box26"),named("Box27"),named("Box28")};
    const Means mean=TrackMeans(walk);
    Rig rest{bones,{},{},{},{}},run=rest;
    for(const Bone& b:bones) {
        const Track *pt=Find(idle,b.hash,0),*rt=Find(idle,b.hash,1),*wp=Find(walk,b.hash,0),*wr=Find(walk,b.hash,1);
        rest.lp.push_back(pt?Sample(idle,*pt,0.f):Vec4{0,0,0,1});
        rest.lr.push_back(rt?Inverse(Unit(Sample(idle,*rt,0.f))):Vec4{0,0,0,1});
        run.lp.push_back(wp?Sample(walk,*wp,0.f):Vec4{0,0,0,1});
        run.lr.push_back(wr?Inverse(Unit(mean.v[TrackIndex(walk,*wr)])):Vec4{0,0,0,1});
    }
    rest.Solve(); run.Solve();
    const Vec4 up{0,1,0,0}, tip=Cross(up,Way(0.f)), rollAxis=Cross(up,Way(90.f)), heelAxis=Cross(Way(0.f),up);
    std::vector<Rig> keys(samples,rest);
    for(uint32_t j=0;j<samples;++j) {
        Rig& k=keys[j];
        const LedgePose b=pose(float(cyclic?j%(samples-1):j)/float(samples-1));
        const float w=b.w;
        Vec4 at=Add(Add(rest.p[iRoot],Way(0.f),b.forth),Way(90.f),b.right);
        at[1]-=b.down;
        k.lp[iRoot]=at;
        const Vec4 lean=Mul(About(tip,b.pitch),About(rollAxis,b.roll));
        k.lr[iRoot]=Mul(lean,rest.r[iRoot]);
        k.Solve();
        k.SetWorld(iChest,Nlerp(Mul(lean,rest.r[iChest]),Mul(About(tip,b.pitch+b.chest),Mul(About(rollAxis,-0.4f*b.roll),run.r[iChest])),w,true));
        k.SetWorld(iHead,Nlerp(Mul(lean,rest.r[iHead]),Mul(About(tip,b.headPitch),run.r[iHead]),w,true));
        int depth=0;
        for(size_t i=0;i<bones.size();++i) if(bones[i].name.find("Ponytail")!=std::string::npos) { k.lr[i]=Inverse(Mul(Inverse(k.lr[i]),Axis(2,b.hat/float(1+depth)))); ++depth; }
        k.Solve();
        for(int s=0;s<2;++s) {
            const size_t fo=leg[s][2],to=leg[s][3];
            const float restWay=Heading(Sub(rest.p[to],rest.p[fo])),open=s?9.f:-9.f;
            Vec4 hang=Add(Add(k.p[leg[s][0]],Way(0.f),b.legAhead[s]),Way(90.f),0.01f*(s?1.f:-1.f)); hang[1]-=b.legDown[s];
            const Vec4 ankle=Add(rest.p[fo],Sub(hang,rest.p[fo]),w);
            PlantLeg(k,rest,leg[s],ankle,Way(restWay+(open-restWay)*w),1.08f);
            const Vec4 turn=YawTo((open-restWay)*w), foot=Mul(About(heelAxis,-b.heel[s]*w),turn);
            k.SetWorld(fo,Mul(foot,rest.r[fo]));
            k.SetWorld(to,Mul(foot,rest.r[to]));
        }
        for(int s=0;s<2;++s) {
            const float side=s?1.f:-1.f,g=b.grip[s];
            if(g<=0.f) continue;
            // The wrist a little short of the edge and above it, the fingers over it.
            Vec4 wrist=Add(Way(0.f),Way(90.f),0.f); wrist={0,b.edge+0.005f+b.lift[s],0,0};
            wrist=Add(Add(wrist,Way(0.f),b.ahead-0.035f),Way(90.f),side*0.225f+b.slide[s]);
            const Vec4 keep=k.lr[arm[s][2]];
            PlaceArm(k,rest,arm[s],wrist,Norm3(Add(Add(Way(90.f*side),up,-0.7f),Way(0.f),0.1f)),g);
            const Vec4 fingers=Sub(rest.p[arm[s][4]],rest.p[arm[s][2]]),spread=Sub(rest.p[arm[s][5]],rest.p[arm[s][3]]);
            k.SetWorld(arm[s][2],Mul(FrameTurn(fingers,spread,Norm3(Add(Way(0.f),up,-0.35f)),Way(90.f*side)),rest.r[arm[s][2]]));
            k.lr[arm[s][2]]=Nlerp(keep,k.lr[arm[s][2]],g,true);
            k.Solve();
        }
        // The sack's neck goes with the hand, the sack itself stays on his back.
        const Vec4 body=Mul(k.r[iChest],Inverse(Nlerp(rest.r[iChest],run.r[iChest],w,true)));
        for(int i=0;i<4;++i) {
            const size_t b4=sack[i],par=size_t(bones[b4].parent);
            static const float back[4]={0.f,0.45f,0.9f,1.f};
            const Vec4 follow=Add(k.p[par],Turn(k.lp[b4],Mul(k.r[iChest],Mul(Inverse(rest.r[iChest]),rest.r[par]))));
            Vec4 onBack=Add(k.p[iChest],Turn(Sub(rest.p[b4],rest.p[iChest]),body));
            const float q=back[i]*b.grip[1];
            const Vec4 to=Add(i?follow:Add(k.p[par],Turn(k.lp[b4],k.r[par])),Sub(onBack,i?follow:Add(k.p[par],Turn(k.lp[b4],k.r[par]))),q);
            k.lp[b4]=Turn(Sub(to,k.p[par]),Inverse(k.r[par])); k.lp[b4][3]=1.f;
            k.Solve(b4);
            const Vec4 own=k.r[b4];
            k.SetWorld(b4,Nlerp(own,Mul(body,rest.r[b4]),b.grip[1],true));
        }
    }
    Clip c=Bake(idle,samples,duration,cyclic,[&](const Track& t,float u,Vec4 p){
        const size_t i=BoneAt(bones,t.bone);
        if(i>=bones.size()) return p;
        const Rig& k=keys[std::min(samples-1,uint32_t(u*float(samples-1)+0.5f))];
        if(t.kind==0) { for(int q=0;q<3;++q) p[q]=k.lp[i][q]; return p; }
        return Unit(Inverse(k.lr[i]));
    });
    c.loop=cyclic?1:0;
    return c;
}
}

Clip MakeLedge(const Clip& walk,const Clip& idle,const std::vector<Bone>& bones,int id) {
    // Climbing: the edge as he sees it, while he is carried straight up (until kUpPart) and then 0.5 m ahead.
    auto climb=[&](float startEdge,float duration) {
        return OnLedge(walk,idle,bones,41,duration,false,[startEdge](float u){
            constexpr float kUpPart=0.69f;
            LedgePose b;
            const bool low=startEdge<0.9f;
            b.edge=startEdge-(startEdge+0.1f)*std::min(1.f,u/kUpPart);
            b.ahead=kEdgeAhead-0.333f*Smooth(kUpPart,1.f,u);
            const float start=low?Smooth(0.f,0.16f,u):1.f, end=1.f-Smooth(0.74f,1.f,u);
            b.w=start*end;
            const float let=1.f-Smooth(0.5f,0.68f,u);                         // the hands push off once they are at the hips
            b.grip[0]=start*let; b.grip[1]=start*let;
            b.edge=std::max(b.edge,0.30f);
            const float lean=Smooth(0.2f,0.5f,u)*end, knee=Smooth(0.22f,0.5f,u);
            b.pitch=20.f*lean; b.chest=6.f*lean; b.headPitch=-20.f*(1.f-Smooth(0.1f,0.45f,u))+4.f*lean; b.hat=-14.f*lean;
            // The left boot comes up onto the edge, the right one trails and follows.
            b.legAhead[0]=0.02f+0.17f*knee; b.legDown[0]=0.30f-0.15f*knee; b.heel[0]=38.f-36.f*knee;
            const float trail=Smooth(0.15f,0.45f,u);
            b.legAhead[1]=-0.03f-0.10f*trail; b.legDown[1]=0.31f-0.03f*trail; b.heel[1]=46.f+12.f*trail;
            return b;
        });
    };
    switch(id) {
    case kLeHang: return OnLedge(walk,idle,bones,73,3.f,true,[](float u){
        const float a=2.f*pi*u;
        LedgePose b;
        b.roll=1.6f*std::sin(a); b.right=0.008f*std::sin(a); b.down=-0.012f+0.006f*std::sin(2.f*a); b.headPitch=-16.f+2.f*std::sin(2.f*a+0.6f);
        b.chest=-3.f; b.hat=4.f*std::sin(a-0.8f);
        for(int s=0;s<2;++s) { b.legAhead[s]+=0.014f*std::sin(a-0.7f+(s?0.9f:0.f)); b.heel[s]+=5.f*std::sin(a-1.1f+(s?0.9f:0.f)); }
        return b;
    });
    case kLeShimmy: return OnLedge(walk,idle,bones,49,0.5f,true,[](float u){
        // One cycle = kShimmyCycle to his right (backwards: to his left). Each hand holds on while the body passes it.
        LedgePose b;
        constexpr float cycle=kShimmyCycle/1.5f,duty=0.6f;
        for(int s=0;s<2;++s) {
            float q=u+(s?0.f:0.5f); q-=std::floor(q);
            if(q<duty) b.slide[s]=cycle*(0.5f*duty-q);
            else { const float f=(q-duty)/(1.f-duty); b.slide[s]=cycle*duty*(Smooth(0.f,1.f,f)-0.5f); b.lift[s]=0.045f*std::sin(pi*f); }
        }
        const float a=2.f*pi*u;
        b.roll=4.f*std::sin(2.f*a); b.down=-0.012f+0.012f*std::cos(2.f*a); b.headPitch=-12.f; b.chest=-2.f; b.hat=6.f*std::sin(2.f*a-0.9f);
        for(int s=0;s<2;++s) { b.legAhead[s]+=0.05f*std::sin(a+(s?pi:0.f)); b.legDown[s]-=0.03f*(0.5f+0.5f*std::sin(a+(s?pi:0.f))); b.heel[s]+=10.f*std::sin(a-0.5f+(s?pi:0.f)); }
        return b;
    });
    case kLeClimb: return climb(kEdgeUp,0.65f);
    case kLeLow: return climb(0.62f,0.44f);
    case kLeCatch: return OnLedge(walk,idle,bones,33,0.4f,false,[](float u){
        // Turning around over the edge: a crouch, the hands on it, then the body drops below them.
        LedgePose b;
        const float drop=Smooth(0.3f,1.f,u), crouch=Smooth(0.f,0.3f,u)*(1.f-Smooth(0.4f,0.9f,u));
        b.w=Smooth(0.f,0.25f,u);
        b.edge=std::max(0.22f,kEdgeUp*drop); b.grip[0]=b.grip[1]=Smooth(0.1f,0.4f,u);
        b.pitch=34.f*crouch; b.chest=12.f*crouch-3.f*drop; b.down=0.10f*crouch-0.012f*drop; b.headPitch=10.f*crouch-16.f*drop; b.hat=22.f*std::sin(pi*u);
        for(int s=0;s<2;++s) { b.legDown[s]-=0.14f*crouch; b.legAhead[s]+=0.06f*crouch; b.heel[s]-=14.f*crouch; }
        return b;
    });
    default: break;
    }
    // kLeLeap, already turned away from the wall: the boots push off it behind him, then he stretches out.
    return OnLedge(walk,idle,bones,33,0.4f,false,[](float u){
        LedgePose b;
        const float push=Smooth(0.f,0.3f,u)*(1.f-Smooth(0.45f,1.f,u)), tuck=1.f-Smooth(0.f,0.3f,u), up=Smooth(0.f,0.35f,u);
        b.grip[0]=1.f; b.grip[1]=0.f;
        b.edge=0.80f+0.18f*up-0.14f*Smooth(0.5f,1.f,u); b.ahead=0.10f+0.14f*up; b.slide[0]=-0.10f*Smooth(0.4f,1.f,u);
        b.pitch=16.f*push+4.f; b.chest=-10.f*push; b.headPitch=-8.f*push; b.hat=-26.f*push;
        b.legAhead[0]=-0.12f*tuck-0.15f*push+0.12f*Smooth(0.5f,1.f,u); b.legDown[0]=0.16f*tuck+0.27f*(1.f-tuck); b.heel[0]=30.f+36.f*push-34.f*Smooth(0.5f,1.f,u);
        b.legAhead[1]=-0.12f*tuck-0.17f*push-0.04f*Smooth(0.5f,1.f,u); b.legDown[1]=0.16f*tuck+0.28f*(1.f-tuck); b.heel[1]=34.f+40.f*push;
        return b;
    });
}
// v19.3: the sack swings. Directions are degrees from where he faces, + to his right; heights and lengths in model units.
namespace {
struct SwingKey {
    float u, w;                        // time, how far out of the idle pose
    float hips,chest,pitch,down,forth; // turned to, leaning, lower, ahead
    float hand,reach,high;             // the right wrist around him
    float sack,rise,whip,stretch,grip; // where the sack flies, its tip behind by `whip`, how much it is swung (not carried)
    float left,leftReach,leftHigh;     // the free hand
    float stepL,liftL,stepR,heelR;     // boots
    float hat;
};
constexpr int kSwingFields=sizeof(SwingKey)/sizeof(float);
// A smooth curve through the keys, at rest at both ends.
SwingKey At(const std::vector<SwingKey>& keys,float u) {
    size_t i=0;
    while(i+2<keys.size() && u>keys[i+1].u) ++i;
    const float *a=&keys[i].u,*b=&keys[i+1].u,*before=i?&keys[i-1].u:nullptr,*after=i+2<keys.size()?&keys[i+2].u:nullptr;
    const float h=b[0]-a[0],t=std::clamp((u-a[0])/h,0.f,1.f),t2=t*t,t3=t2*t;
    SwingKey out{}; float* o=&out.u;
    auto slope=[](float l,float r) { return l*r<=0.f?0.f:2.f*l*r/(l+r); };   // no overshoot
    for(int f=0;f<kSwingFields;++f) {
        const float now=(b[f]-a[f])/h;
        const float m0=before?slope((a[f]-before[f])/(a[0]-before[0]),now):0.f, m1=after?slope(now,(after[f]-b[f])/(after[0]-b[0])):0.f;
        o[f]=(2*t3-3*t2+1)*a[f]+(t3-2*t2+t)*h*m0+(3*t2-2*t3)*b[f]+(t3-t2)*h*m1;
    }
    out.u=u;
    return out;
}
// What he carries on his right arm: Santa's sack (four joints from his hand), or Rosso's basket (one piece, hung over the forearm).
struct Load {
    std::vector<size_t> sack;
    size_t basket=0, finger=0, fingers[2]={0,0};
};
Load LoadOf(const std::vector<Bone>& bones) {
    Load l;
    const auto find=[&](const char* n) { size_t i=0; while(i<bones.size() && bones[i].name!=n) ++i; return i; };
    for(const char* n:{"Box25","Box26","Box27","Box28"}) if(const size_t i=find(n);i<bones.size()) l.sack.push_back(i);
    if(l.sack.size()==4) return l;
    l.sack.clear();
    l.basket=find("Object01"); l.finger=find("Bip01RFinger2"); l.fingers[0]=find("Bip01RFinger3"); l.fingers[1]=find("Bip01RFinger1");
    if(std::max({l.basket,l.finger,l.fingers[0],l.fingers[1]})>=bones.size() || bones[l.basket].parent<0) throw std::runtime_error("he carries nothing to swing");
    return l;
}
// The basket's own directions (in its joint's space, from the model): the handle's top, down from there, along the handle.
constexpr Vec4 kBasketTop{0.0010f,0.0032f,-0.0395f,0}, kBasketDown{-0.0000f,-0.0033f,1.0000f,0}, kBasketAlong{-0.0066f,1.0000f,0.0033f,0};
// The basket goes into his hand, the handle sliding there from the forearm by `grip`, its bottom flying toward `out` (`side`: to the right of that).
// turn(0 the hand / 1 the basket, from, to, how far): between two poses.
template<class F> void SwingBasket(Rig& k,const Rig& rest,const Load& l,size_t hand,const Vec4& out,const Vec4& side,float grip,F turn) {
    const size_t me=l.basket,par=size_t(k.bones[me].parent);
    const Vec4 fingers=Sub(rest.p[l.finger],rest.p[hand]), spread=Sub(rest.p[l.fingers[1]],rest.p[l.fingers[0]]), keepHand=k.lr[hand];
    k.SetWorld(hand,Mul(FrameTurn(fingers,spread,out,Vec4{-side[0],-side[1],-side[2],0}),rest.r[hand]));   // the back of the hand up
    k.lr[hand]=turn(0,keepHand,k.lr[hand],grip);
    k.Solve();
    const Vec4 carried=k.r[me], top=Add(k.p[me],Turn(kBasketTop,carried)), palm=Add(k.p[hand],Sub(k.p[l.finger],k.p[hand]),0.75f);
    const Vec4 turned=turn(1,carried,Mul(FrameTurn(Turn(kBasketDown,rest.r[me]),Turn(kBasketAlong,rest.r[me]),out,side),rest.r[me]),grip);
    const Vec4 at=Sub(Add(top,Sub(palm,top),grip),Turn(kBasketTop,turned));
    k.lp[me]=Turn(Sub(at,k.p[par]),Inverse(k.r[par])); k.lp[me][3]=1.f;
    k.Solve(me);
    k.SetWorld(me,turned);
}
}

bool IsSwing(int id) { return id==kMvSwipe1 || id==kMvSwipe2 || id==kMvFinish || id==kMvSpinAtk; }

Clip MakeSwing(int id,const Clip& walk,const Clip& idle,const std::vector<Bone>& bones) {
    auto named=[&](const char* n) { for(size_t i=0;i<bones.size();++i) if(bones[i].name==n) return i; throw std::runtime_error("swing bones not found"); };
    const size_t iRoot=named("Bip01"),iChest=named("Bip01Spine1"),iHead=named("Bip01Head");
    const size_t leg[2][4]={{named("Bip01LThigh"),named("Bip01LCalf"),named("Bip01LFoot"),named("Bip01LToe0")},
                            {named("Bip01RThigh"),named("Bip01RCalf"),named("Bip01RFoot"),named("Bip01RToe0")}};
    const size_t arm[2][3]={{named("Bip01LUpperArm"),named("Bip01LForearm"),named("Bip01LHand")},{named("Bip01RUpperArm"),named("Bip01RForearm"),named("Bip01RHand")}};
    const Load load=LoadOf(bones);
    const std::vector<size_t>& sack=load.sack;
    const bool turning=id==kMvFinish || id==kMvSpinAtk, air=id==kMvSpinAtk;
    std::vector<SwingKey> keys;
    //       u    w   hips chest pitch down forth  hand reach high   sack rise whip str grip  left reach high   stepL lift stepR heel  hat
    if(id==kMvSwipe1) keys={   // from his right across to his left
        {0.00f,0.f,   0,   0,   0,0.00f, 0.00f,   40,0.30f,0.80f,  150,  10,  0,1.00f,0.f,  -60,0.32f,0.55f,  0.00f,0.00f, 0.00f, 0,   0},
        {0.17f,1.f,  38,  62,  -4,0.05f,-0.04f,  118,0.50f,0.80f,  165,   5, 20,1.05f,1.f,  -25,0.36f,0.66f,  0.07f,0.07f, 0.00f, 0,  10},
        {0.28f,1.f,   8,  25,   6,0.08f, 0.04f,   70,0.58f,0.72f,   98,   0, 35,1.25f,1.f,  -60,0.40f,0.66f,  0.18f,0.00f, 0.00f, 8,  18},
        {0.38f,1.f, -22, -22,  10,0.09f, 0.08f,    8,0.58f,0.66f,   14,  -2, 25,1.35f,1.f, -100,0.40f,0.62f,  0.18f,0.00f, 0.00f,22,  22},
        {0.50f,1.f, -38, -55,   8,0.08f, 0.08f,  -52,0.54f,0.68f,  -70,   4, 18,1.25f,1.f, -125,0.38f,0.56f,  0.18f,0.00f, 0.00f,30,  -4},
        {0.64f,1.f, -44, -68,   5,0.07f, 0.07f,  -74,0.46f,0.74f, -122,  12,  8,1.08f,1.f, -135,0.36f,0.54f,  0.18f,0.00f, 0.00f,32, -16},
        {0.78f,1.f, -42, -64,   4,0.06f, 0.06f,  -70,0.45f,0.75f, -126,   8,  0,1.00f,1.f, -130,0.36f,0.54f,  0.18f,0.00f, 0.00f,30,  -6},
        {0.89f,0.5f,-18, -26,   2,0.03f, 0.03f,  -25,0.40f,0.88f,  -70,  40,  0,1.00f,0.6f,-95,0.34f,0.55f,  0.09f,0.05f, 0.00f, 8,  -2},
        {1.00f,0.f,   0,   0,   0,0.00f, 0.00f,   20,0.34f,1.00f,    0,  70,  0,1.00f,0.f,  -60,0.32f,0.55f,  0.00f,0.00f, 0.00f, 0,   0}};
    else if(id==kMvSwipe2) keys={   // back from where the first one ended, rising
        {0.00f,1.f, -42, -64,   4,0.06f, 0.06f,  -70,0.45f,0.72f, -126,   4,  0,1.00f,1.f, -130,0.36f,0.54f,  0.18f,0.00f, 0.00f,30,  -6},
        {0.14f,1.f, -50, -78,   8,0.10f, 0.03f,  -84,0.44f,0.62f, -142,  -4,-15,1.02f,1.f, -120,0.34f,0.58f,  0.18f,0.00f, 0.00f,34, -10},
        {0.27f,1.f, -18, -30,   9,0.11f, 0.07f,  -48,0.56f,0.60f,  -86,  -6,-35,1.25f,1.f,  -80,0.38f,0.64f,  0.18f,0.00f, 0.00f,22, -20},
        {0.38f,1.f,  12,  18,   6,0.08f, 0.09f,   12,0.60f,0.68f,   -2,   4,-25,1.35f,1.f,  -70,0.42f,0.70f,  0.18f,0.00f, 0.00f,10, -24},
        {0.50f,1.f,  30,  52,   2,0.05f, 0.08f,   72,0.58f,0.80f,   84,  16,-18,1.25f,1.f,  -60,0.44f,0.74f,  0.18f,0.00f, 0.00f, 2,   4},
        {0.64f,1.f,  36,  64,   0,0.04f, 0.06f,   98,0.52f,0.88f,  130,  26, -6,1.10f,1.f,  -55,0.42f,0.72f,  0.18f,0.00f, 0.00f, 0,  16},
        {0.78f,1.f,  32,  56,   0,0.04f, 0.04f,   92,0.48f,0.88f,  140,  22,  0,1.00f,1.f,  -55,0.40f,0.68f,  0.18f,0.00f, 0.00f, 0,   6},
        {0.89f,0.5f, 14,  25,   0,0.02f, 0.02f,   66,0.39f,0.87f,  156,  21,  0,1.00f,0.6f,-58,0.36f,0.61f,  0.09f,0.05f, 0.00f, 0,   2},
        {1.00f,0.f,   0,   0,   0,0.00f, 0.00f,   40,0.30f,0.85f,  170,  20,  0,1.00f,0.f,  -60,0.32f,0.55f,  0.00f,0.00f, 0.00f, 0,   0}};
    else keys={   // a full turn to his left around the near boot, the sack at arm's length
        {0.00f,air?0.f:1.f,0,0, 0,0.00f, 0.00f,   60,0.40f,0.84f,  150,  15,  0,1.00f,air?0.f:1.f,-60,0.34f,0.60f, 0.00f,0.00f,0.00f,0, 0},
        {0.14f,1.f,  18,  36,  -2,0.09f, 0.00f,   92,0.52f,0.74f,  128,   2, 18,1.15f,1.f,  -80,0.38f,0.66f,  0.04f,0.00f, 0.00f, 0,  14},
        {0.30f,1.f,   0,   8,   7,0.11f, 0.02f,   74,0.62f,0.68f,   90,  -3, 24,1.38f,1.f, -100,0.42f,0.72f,  0.05f,0.00f,-0.04f,18,  26},
        {0.60f,1.f,   0,   4,   7,0.10f, 0.02f,   70,0.62f,0.70f,   86,  -1, 20,1.38f,1.f, -100,0.42f,0.74f,  0.05f,0.00f,-0.04f,18,  24},
        {0.78f,1.f,  -6, -10,   3,0.07f, 0.03f,   58,0.56f,0.76f,   66,   8, -6,1.18f,1.f,  -90,0.40f,0.70f,  0.06f,0.00f,-0.02f,10,  -8},
        {1.00f,0.f,   0,   0,   0,0.00f, 0.00f,   40,0.30f,0.85f,  150,  15,  0,1.00f,0.f,  -60,0.32f,0.55f,  0.00f,0.00f, 0.00f, 0,   0}};
    // Join the combo at its actual cut pose. The finisher used to reset
    // both feet and the torso for one frame before spinning.
    if (id == kMvSwipe2)
        keys.front()={0.f,1.f,-44,-68,5,.07f,.07f,-74,.46f,.74f,-122,12,8,1.08f,1.f,-135,.36f,.54f,.18f,0,0,32,-16};
    if (id == kMvFinish)
        keys.front()={0.f,1.f,36,64,0,.04f,.06f,98,.52f,.88f,130,26,-6,1.10f,1.f,-55,.42f,.72f,.18f,0,0,0,16};
    const uint32_t samples=65;
    const float duration=turning?0.45f:0.40f;
    const Means mean=TrackMeans(walk);
    Rig rest{bones,{},{},{},{}},run=rest;
    for(const Bone& b:bones) {
        const Track *pt=Find(idle,b.hash,0),*rt=Find(idle,b.hash,1),*wp=Find(walk,b.hash,0),*wr=Find(walk,b.hash,1);
        rest.lp.push_back(pt?Sample(idle,*pt,0.f):Vec4{0,0,0,1});
        rest.lr.push_back(rt?Inverse(Unit(Sample(idle,*rt,0.f))):Vec4{0,0,0,1});
        run.lp.push_back(wp?Sample(walk,*wp,0.f):Vec4{0,0,0,1});
        run.lr.push_back(wr?Inverse(Unit(mean.v[TrackIndex(walk,*wr)])):Vec4{0,0,0,1});
    }
    rest.Solve(); run.Solve();
    const Vec4 up{0,1,0,0}, tip=Cross(up,Way(0.f)), heelAxis=Cross(Way(0.f),up);
    auto out=[&](float way,float rise) { const float e=rise*pi/180.f; const Vec4 f=Way(way); return Vec4{f[0]*std::cos(e),std::sin(e),f[2]*std::cos(e),0}; };
    std::vector<Rig> made(samples,rest);
    for(uint32_t j=0;j<samples;++j) {
        Rig& k=made[j];
        const float u=float(j)/float(samples-1);
        // Bring the wrist across earlier in the active window. The sack and
        // hat drag behind it, then settle over the planted front boot.
        const float phase=turning ? u : u+.078f*Smooth(.05f,.27f,u)-.058f*Smooth(.28f,.62f,u)-.02f*Smooth(.62f,1.f,u);
        const SwingKey b=At(keys,phase);
        const float w=b.w;
        Vec4 at=Add(rest.p[iRoot],Way(0.f),b.forth);
        at[1]-=b.down*(air?0.3f:1.f);
        k.lp[iRoot]=at;
        const Vec4 lean=Mul(YawTo(b.hips),About(tip,b.pitch));
        k.lr[iRoot]=Mul(lean,rest.r[iRoot]);
        k.Solve();
        k.SetWorld(iChest,Nlerp(Mul(lean,rest.r[iChest]),Mul(Mul(YawTo(b.chest),About(tip,b.pitch*1.4f)),run.r[iChest]),w,true));
        k.SetWorld(iHead,Nlerp(Mul(lean,rest.r[iHead]),Mul(Mul(YawTo(0.22f*b.chest),About(tip,0.3f*b.pitch)),run.r[iHead]),w,true));   // eyes on the target
        int depth=0;
        for(size_t i=0;i<bones.size();++i) if(bones[i].name.find("Ponytail")!=std::string::npos) {
            if(bones[i].hash==ear2) depth=0;   // the other ear begins again
            const float lag=.024f*depth*Smooth(0.f,.18f,u)*(1.f-Smooth(.68f,1.f,u));
            const float hat=At(keys,phase-lag).hat;
            k.lr[i]=Inverse(Mul(Inverse(k.lr[i]),Axis(1,hat/float(1+depth))));
            ++depth;
        }
        k.Solve();
        for(int s=0;s<2;++s) {
            const size_t fo=leg[s][2],to=leg[s][3];
            const float way=Heading(Sub(rest.p[to],rest.p[fo]))*(1.f-0.5f*w)+(s?0.35f*b.hips*w:0.f);
            Vec4 ankle=Add(rest.p[fo],Way(0.f),s?b.stepR:b.stepL);
            ankle[1]+=(s?0.f:b.liftL);
            float heel=s?b.heelR:0.f;
            if(heel>0.f) ankle[1]+=0.10f*std::sin(heel*pi/180.f);
            if(air) {   // knees up, boots together behind
                Vec4 hang=Add(k.p[leg[s][0]],Way(0.f),s?-0.10f:0.03f); hang[1]-=s?0.27f:0.24f;
                ankle=Add(ankle,Sub(hang,ankle),w); heel=(s?46.f:24.f)*w;
            }
            PlantLeg(k,rest,leg[s],ankle,Way(way),1.08f);
            const Vec4 foot=Mul(Mul(YawTo(way-Heading(Sub(rest.p[to],rest.p[fo]))),About(heelAxis,-heel)),Vec4{0,0,0,1});
            k.SetWorld(fo,Mul(foot,rest.r[fo]));
            k.SetWorld(to,Mul(air?foot:YawTo(way-Heading(Sub(rest.p[to],rest.p[fo]))),rest.r[to]));
        }
        auto around=[&](float way,float reach,float high) { Vec4 v=Add(Vec4{k.p[iRoot][0],0,k.p[iRoot][2],0},Way(way),reach); v[1]=high-0.6f*b.down; return v; };
        PlaceArm(k,rest,arm[0],around(b.left,b.leftReach,b.leftHigh),Norm3(Add(Way(b.left-70.f),up,-0.8f)),w);
        const float g=b.grip;
        PlaceArm(k,rest,arm[1],around(b.hand,b.reach,b.high),Norm3(Add(Way(b.chest+100.f),up,-0.9f)),g);
        // The hand turns with the sack, the sack stretches out from it, its tip a little behind.
        const Vec4 restSide=Way(270.f),keep=k.lr[arm[1][2]];
        if(sack.empty()) SwingBasket(k,rest,load,arm[1][2],out(b.sack+0.5f*b.whip,b.rise),Way(b.sack+0.5f*b.whip+90.f),g,[](int,const Vec4& a,const Vec4& to,float t) { return Nlerp(a,to,t,true); });
        else {
            const Vec4 restOut=Norm3(Sub(rest.p[sack[2]],rest.p[sack[0]]));
            k.SetWorld(arm[1][2],Mul(FrameTurn(restOut,restSide,out(b.sack,b.rise),Way(b.sack+90.f)),rest.r[arm[1][2]]));
            k.lr[arm[1][2]]=Nlerp(keep,k.lr[arm[1][2]],g,true);
            k.Solve();
        }
        for(int i=0;i<int(sack.size());++i) {
            const size_t me=sack[i],par=size_t(bones[me].parent);
            const float way=b.sack+b.whip*float(i)/3.f;
            const Vec4 restDir=Norm3(i<3?Sub(rest.p[sack[i+1]],rest.p[me]):Sub(rest.p[me],rest.p[sack[2]])), dir=out(way,b.rise);
            if(i) {
                const Vec4 want=Add(k.p[par],out(b.sack+b.whip*float(i-1)/3.f,b.rise),Len(rest.lp[me])*b.stretch);
                const Vec4 to=Add(k.p[me],Sub(want,k.p[me]),g);
                k.lp[me]=Turn(Sub(to,k.p[par]),Inverse(k.r[par])); k.lp[me][3]=1.f;
                k.Solve(me);
            }
            k.SetWorld(me,Nlerp(k.r[me],Mul(FrameTurn(restDir,restSide,dir,Way(way+90.f)),rest.r[me]),g*(i?1.f:0.5f),true));
        }
        if(turning) { k.lr[iRoot]=Mul(YawTo(-360.f*Smooth(0.08f,0.80f,u)),k.lr[iRoot]); k.Solve(); }
    }
    Clip c=Bake(idle,samples,duration,false,[&](const Track& t,float u,Vec4 p){
        const size_t i=BoneAt(bones,t.bone);
        if(i>=bones.size()) return p;
        const Rig& k=made[std::min(samples-1,uint32_t(u*float(samples-1)+0.5f))];
        if(t.kind==0) { for(int q=0;q<3;++q) p[q]=k.lp[i][q]; return p; }
        return Unit(Inverse(k.lr[i]));
    });
    c.loop=0;
    if(turning) CloseFullTurn(c,root);
    return c;
}

// v44: the dash in the air. He throws himself toward where it goes: body tipped over, chin up, the free arm swept back, the
// sack flying out behind him, boots streaming after. Then the hips drop back under him while the sack and the hat swing past.
// It begins in the jump's pose at its highest point and ends in the one the fall goes on with, so it needs no seam.
// 0 .. kDiveHold is the dash itself, the rest the way out of it.
Clip MakeDive(int id,const Clip& walk,const Clip& idle,const std::vector<Bone>& bones,bool plus) {
    // Deluxe: the dash along the ground is the same dive, not so deep and over his boots.
    const bool floor=plus && id>=kMvGlide && id<=kMvGlideB;
    if(floor) id+=kMvDive-kMvGlide;
    const float angle=id==kMvDiveR?90.f:id==kMvDiveL?-90.f:id==kMvDiveB?180.f:0.f;
    const float F=std::cos(angle*pi/180.f), R=std::sin(angle*pi/180.f), fwd=std::max(0.f,F), back=std::max(0.f,-F), side=std::fabs(R);
    auto named=[&](const char* n) { for(size_t i=0;i<bones.size();++i) if(bones[i].name==n) return i; throw std::runtime_error("dive bones not found"); };
    const size_t iRoot=named("Bip01"),iSpine=named("Bip01Spine"),iChest=named("Bip01Spine1"),iHead=named("Bip01Head");
    const size_t leg[2][4]={{named("Bip01LThigh"),named("Bip01LCalf"),named("Bip01LFoot"),named("Bip01LToe0")},
                            {named("Bip01RThigh"),named("Bip01RCalf"),named("Bip01RFoot"),named("Bip01RToe0")}};
    const size_t arm[2][3]={{named("Bip01LUpperArm"),named("Bip01LForearm"),named("Bip01LHand")},{named("Bip01RUpperArm"),named("Bip01RForearm"),named("Bip01RHand")}};
    const Load load=LoadOf(bones);
    const std::vector<size_t>& sack=load.sack;
    const Clip jump=MakeJump(walk,idle,bones);   // (out of the Deluxe jump his free hand would turn over half way)
    auto rig=[&](const Clip& c,float u) {
        Rig k{bones,{},{},{},{}};
        for(const Bone& b:bones) {
            const Track *pt=Find(c,b.hash,0),*rt=Find(c,b.hash,1);
            k.lp.push_back(pt?Sample(c,*pt,u):Vec4{0,0,0,1});
            k.lr.push_back(rt?Inverse(Unit(Sample(c,*rt,u))):Vec4{0,0,0,1});
        }
        k.Solve();
        return k;
    };
    const Rig rest=rig(idle,0.f);
    const uint32_t samples=49;
    const Vec4 up{0,1,0,0}, way=Way(angle), tip=Cross(up,way), tipAhead=Cross(up,Way(0.f));
    const float tilt=floor?38.f*fwd+20.f*back+27.f*side:60.f*fwd+38.f*back+46.f*side;
    auto mix=[](const Vec4& a,const Vec4& b,float t) { return Vec4{a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t,a[2]+(b[2]-a[2])*t,0}; };
    // `back` along the way he came, `right` to his right, `high` up: a direction.
    auto dir=[&](float behind,float right,float high) { Vec4 v=Add(Add(Vec4{0,high,0,0},way,-behind),Way(90.f),right); return Norm3(v); };
    // Turns from a to b at an even pace. Each joint keeps the way round it began with: the shortest one can change sides
    // while both poses move, and the hand would flip over.
    std::array<Vec4,9> began{};
    auto even=[&](size_t joint,const Vec4& a,const Vec4& b,float t) {
        Vec4 d=Unit(Mul(Inverse(a),b));
        Vec4& was=began[joint];
        const bool fresh=was[0]==0.f&&was[1]==0.f&&was[2]==0.f&&was[3]==0.f;
        if(fresh?d[3]<0.f:d[0]*was[0]+d[1]*was[1]+d[2]*was[2]+d[3]*was[3]<0.f) for(float& q:d) q=-q;
        was=d;
        const float n=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]), half=std::atan2(n,d[3])*t, f=n>1e-5f?std::sin(half)/n:0.f;
        return Unit(Mul(a,Vec4{d[0]*f,d[1]*f,d[2]*f,std::cos(half)}));
    };
    auto hold=[](float u,float in0,float in1,float out0,float out1) { return Smooth(in0,in1,u)*(1.f-Smooth(out0,out1,u)); };
    std::vector<Rig> made;
    for(uint32_t j=0;j<samples;++j) {
        const float real=float(j)/float(samples-1);
        const float u=!floor?real:real<0.78f?real/0.78f*kDiveHold:kDiveHold+(real-0.78f)/0.22f*0.27f;   // it is over as he runs on
        Rig k=rig(jump,0.5f+0.14f*u);
        const Rig base=k;
        // The body leads, the boots follow, the arms after them, the sack and the hat last.
        const float body=hold(u,0.f,0.17f,0.54f,0.88f), legs=hold(u,0.03f,0.24f,0.56f,0.92f), arms=hold(u,0.02f,0.22f,0.62f,0.97f);
        const float bag=hold(u,0.04f,0.26f,0.64f,0.97f), hat=hold(u,0.06f,0.30f,0.66f,1.f);
        const float past=Smooth(0.56f,0.78f,u), rock=std::sin(pi*std::clamp((u-0.72f)/0.28f,0.f,1.f));   // swings past; a little too far, then level
        const float lean=tilt*body*(0.94f+0.10f*Smooth(0.17f,0.55f,u))-7.f*rock;   // still stretching while he flies
        const Vec4 over=About(tip,lean), pinned=k.p[iSpine];
        k.lr[iRoot]=Mul(over,base.r[iRoot]);
        k.Solve();
        k.SetWorld(iChest,Mul(Mul(About(tip,lean*(0.84f*fwd+1.1f*back+0.8f*side)),YawTo((14.f*fwd-10.f*back+10.f*R)*arms)),base.r[iChest]));
        k.SetWorld(iHead,Mul(Mul(YawTo(22.f*R*body),About(tipAhead,(4.f*fwd+6.f*back)*body)),base.r[iHead]));   // eyes ahead
        const Vec4 at=Add(Sub(pinned,k.p[iSpine]),way,0.05f*body);
        for(int c=0;c<3;++c) k.lp[iRoot][c]+=at[c];
        k.lp[iRoot][1]-=0.03f*body;
        if(floor) k.lp[iRoot][1]-=(0.055f+0.02f*fwd)*Smooth(0.f,0.12f,real)*(1.f-0.5f*Smooth(0.75f,1.f,real));
        k.Solve();
        for(int s=0;s<2 && floor;++s) {   // (as Standing puts them)
            const Foot f=GlideFoot(angle,real,s);
            const Vec4 toe=Sub(rest.p[leg[s][3]],rest.p[leg[s][2]]);
            const float head0=Heading(toe);
            const Vec4 pitch=About(Cross(Way(head0),up),-f.heel);
            Vec4 foot=Add(Add(rest.p[leg[s][2]],Way(0.f),f.ahead),Way(90.f),f.right); foot[1]+=f.up;
            foot=Sub(Add(foot,toe),Turn(toe,pitch));
            PlantLeg(k,rest,leg[s],foot,Way(head0),1.14f);
            k.SetWorld(leg[s][2],Mul(pitch,rest.r[leg[s][2]]));
            k.SetWorld(leg[s][3],rest.r[leg[s][3]]);
        }
        for(int s=0;s<2 && !floor;++s) {
            const size_t fo=leg[s][2],to=leg[s][3];
            const float full=Len(Sub(rest.p[fo],rest.p[leg[s][0]]));
            // The near boot a little bent, the other one stretched; a small kick as he lets go.
            const bool bent=side>0.5f?(s==0)==(R>0.f):s==0;
            const float kick=0.05f*std::sin(pi*std::clamp(u/0.5f,0.f,1.f))*(bent?1.f:-1.f);
            const float far1=lean+(fwd>0.5f?(bent?8.f:22.f):bent?-8.f:8.f);
            Vec4 d=Add(Vec4{0,-std::cos(far1*pi/180.f)+kick,0,0},way,-std::sin(far1*pi/180.f));
            d=Add(d,Way(90.f),(s?0.10f:-0.10f)*(1.f-side));
            const Vec4 want=Add(k.p[leg[s][0]],Norm3(d),full*(bent?0.86f:1.02f));
            const Vec4 ankle=Add(k.p[fo],Sub(want,k.p[fo]),legs), knee=Turn(Way(s?6.f:-6.f),About(tip,lean*0.8f));
            const Vec4 foot0=k.r[fo],toe0=k.r[to];
            PlantLeg(k,rest,leg[s],ankle,knee,1.08f);
            const Vec4 point=Mul(About(tip,lean),About(tipAhead,bent?52.f:38.f));   // toes stretched
            k.SetWorld(fo,Nlerp(foot0,Mul(point,rest.r[fo]),legs,true));
            k.SetWorld(to,Nlerp(toe0,Mul(point,rest.r[to]),legs,true));
        }
        // The free arm back along the body; backwards both arms stay ahead of him.
        const Vec4 sh0=k.p[arm[0][0]],sh1=k.p[arm[1][0]];
        // To his left the free arm is the one ahead: it lies along the body, or it would go through his belly.
        const Vec4 l=side>0.5f&&R<0.f?Norm3(Add(dir(0.41f,0.f,-1.f),Way(0.f),0.35f)):dir(1.f,-0.55f*fwd-0.45f*back-0.15f*side,-0.18f*fwd+0.1f*back+0.28f*side), r=side>0.5f&&R>0.f?dir(0.35f,0.2f,-0.45f):dir(1.f,0.42f*(fwd+back),0.02f*fwd+0.12f*back+0.1f*side);
        const Vec4 r1=side>0.5f&&R>0.f?Norm3(Add(r,Way(180.f),0.8f)):r;
        // The hand travels around the body from where the jump holds it. (Turning the arm from one pose to the other took
        // the short way round, which changes sides half way.)
        auto swing=[&](int a,const Vec4& shoulder,const Vec4& to,const Vec4& pole,float w) {
            const Vec4 wrist=Sub(k.p[arm[a][2]],shoulder), elbow=Norm3(Sub(k.p[arm[a][1]],shoulder));
            const float len=Len(wrist);
            const Vec4 out1=Add(Way(a?90.f:-90.f),Way(0.f),0.3f);
            const Vec4 d=Norm3(Add(mix(Norm3(wrist),to,w),out1,2.4f*w*(1.f-w)));
            const Vec4 up0=k.lr[arm[a][0]],fo0=k.lr[arm[a][1]];
            PlaceArm(k,rest,arm[a],Add(shoulder,d,len+(0.31f-len)*w),Norm3(mix(elbow,pole,w)),1.f);
            const float turn=Smooth(0.f,0.7f,w);
            k.lr[arm[a][0]]=even(size_t(a)*2,up0,k.lr[arm[a][0]],turn); k.lr[arm[a][1]]=even(size_t(a)*2+1,fo0,k.lr[arm[a][1]],turn);
            k.Solve();
        };
        swing(0,sh0,l,Norm3(Add(Way(-90.f),up,0.5f)),arms);
        swing(1,sh1,r1,Norm3(Add(Way(90.f),up,0.4f)),bag);
        // The sack flies straight behind, its tip trailing the hand; on the way out it swings up past him onto the shoulder.
        const Vec4 trail=side>0.5f&&R>0.f?Norm3(Add(dir(1.f,0.f,-0.05f),Way(180.f),0.7f)):dir(1.f,0.22f*(fwd+back),0.06f);
        const Vec4 restSide=Way(270.f),keep=k.lr[arm[1][2]];
        auto fly=[&](float lag) {   // lag 0 at the hand, 1 at the tip
            const float drop=0.18f*(1.f-Smooth(0.05f+0.10f*lag,0.28f+0.12f*lag,u)), rise=0.75f*past*(1.f-0.35f*lag);
            const float sway=0.05f*lag*std::sin(2.f*pi*1.5f*u);
            return Norm3(Add(trail,up,rise-drop+sway));
        };
        auto flat=[&](const Vec4& v) { return Norm3(Cross(up,v)); };
        const float stretch=1.f+0.16f*hold(u,0.08f,0.26f,0.5f,0.75f);
        if(sack.empty()) SwingBasket(k,rest,load,arm[1][2],fly(0.4f),flat(fly(0.4f)),bag,[&](int i,const Vec4& a,const Vec4& to,float t) { return even(4+size_t(i),a,to,t); });
        else {
            const Vec4 restOut=Norm3(Sub(rest.p[sack[2]],rest.p[sack[0]]));
            k.SetWorld(arm[1][2],Mul(FrameTurn(restOut,restSide,fly(0.f),flat(fly(0.f))),rest.r[arm[1][2]]));
            k.lr[arm[1][2]]=even(4,keep,k.lr[arm[1][2]],bag);
            k.Solve();
        }
        for(int i=0;i<int(sack.size());++i) {
            const size_t me=sack[i],par=size_t(bones[me].parent);
            const Vec4 to=fly(float(i)/3.f), restDir=Norm3(i<3?Sub(rest.p[sack[i+1]],rest.p[me]):Sub(rest.p[me],rest.p[sack[2]]));
            if(i) {
                const Vec4 want=Add(k.p[par],fly(float(i-1)/3.f),Len(rest.lp[me])*stretch), set=Add(k.p[me],Sub(want,k.p[me]),bag);
                k.lp[me]=Turn(Sub(set,k.p[par]),Inverse(k.r[par])); k.lp[me][3]=1.f;
                k.Solve(me);
            }
            k.SetWorld(me,even(5+size_t(i),k.r[me],Mul(FrameTurn(restDir,restSide,to,flat(to)),rest.r[me]),bag*(i?1.f:0.5f)));
        }
        // The hat streams behind, then flops up past his head.
        int depth=0;
        for(size_t i=0;i+1<bones.size();++i) if(bones[i].name.find("Ponytail")!=std::string::npos) {
            if(bones[i].hash==ear2) depth=0;
            size_t child=bones.size();
            for(size_t q=0;q<bones.size();++q) if(bones[q].parent==int(i)) { child=q; break; }
            const Vec4 now=child<bones.size()?Sub(k.p[child],k.p[i]):Turn(Sub(rest.p[i],rest.p[size_t(bones[i].parent)]),Mul(k.r[i],Inverse(rest.r[i])));
            const Vec4 want=Norm3(mix(back>0.5f?dir(0.35f,0.55f,0.9f-0.35f*float(depth)):dir(1.f,0.f,0.12f-0.10f*float(depth)),dir(0.7f-0.4f*back,0.f,0.75f),past));
            k.SetWorld(i,Mul(Nlerp({0,0,0,1},FromTo(now,want),hat*0.85f,true),k.r[i]));
            ++depth;
        }
        made.push_back(k);
    }
    Clip c=Bake(idle,samples,floor?0.28f:0.36f,false,[&](const Track& t,float u,Vec4 p){
        const size_t i=BoneAt(bones,t.bone);
        if(i>=bones.size()) return p;
        const Rig& k=made[std::min(samples-1,uint32_t(u*float(samples-1)+0.5f))];
        if(t.kind==0) { for(int q=0;q<3;++q) p[q]=k.lp[i][q]; return p; }
        return Unit(Inverse(k.lr[i]));
    });
    c.loop=0;
    return c;
}

// ---- v97: the moves of Adventure and Extra moves, made like the swings and the dive: planted or trailing boots, a sack with
// weight and a hat that follows. The clips they replace turned single joints and then stood still while a move went on.
namespace {
struct StuntKey {
    float u=0, w=1;                                     // time; how far out of the idle pose
    float yaw=0, pitch=0, roll=0, chest=0, twist=0, head=0;   // degrees: turned right, leaning ahead, leaning right; the chest's own; the chin down
    float down=0, forth=0, side=0;                      // the body, in model units
    float hand=60, reach=.32f, high=.85f, grip=1;       // the right wrist around him, and how much the arm follows it
    float sack=-30, rise=150, drag=0, stretch=1, hold=1; // where the sack flies (rise over 90 = up and over behind him), its tip later by `drag`
    float left=-60, leftReach=.32f, leftHigh=.6f, leftGrip=1;
    float air=0;                                        // 0 boots on the floor, 1 hanging from the hips
    float aL=0, dL=.27f, sL=0, hL=0, aR=0, dR=.28f, sR=0, hR=0;   // each ankle: ahead, below the hip, outward, heel up
    float hatBack=.5f, hatUp=-.5f, hatW=0;
};
constexpr int kStuntFields=sizeof(StuntKey)/sizeof(float);
StuntKey StuntAt(const std::vector<StuntKey>& keys,float u) {
    u=std::clamp(u,0.f,1.f);
    size_t i=0;
    while(i+2<keys.size() && u>keys[i+1].u) ++i;
    const float *a=&keys[i].u,*b=&keys[i+1].u,*before=i?&keys[i-1].u:nullptr,*after=i+2<keys.size()?&keys[i+2].u:nullptr;
    const float h=b[0]-a[0],t=std::clamp((u-a[0])/h,0.f,1.f),t2=t*t,t3=t2*t;
    StuntKey out{}; float* o=&out.u;
    auto slope=[](float l,float r) { return l*r<=0.f?0.f:2.f*l*r/(l+r); };
    for(int f=0;f<kStuntFields;++f) {
        const float now=(b[f]-a[f])/h;
        const float m0=before?slope((a[f]-before[f])/(a[0]-before[0]),now):now, m1=after?slope(now,(after[f]-b[f])/(after[0]-b[0])):0.f;
        o[f]=(2*t3-3*t2+1)*a[f]+(t3-2*t2+t)*h*m0+(3*t2-2*t3)*b[f]+(t3-t2)*h*m1;
    }
    out.u=u;
    return out;
}
std::vector<StuntKey> StuntKeys(int id,float& duration) {
    std::vector<StuntKey> k;
    auto key=[&](float u,auto set) { StuntKey q=k.empty()?StuntKey{}:k.back(); q.u=u; set(q); k.push_back(q); };   // what is not named goes on
    auto rest=[&](float u) { key(u,[](StuntKey& q){ const float at=q.u; const float sack=q.sack; q=StuntKey{}; q.u=at; q.w=0; q.grip=q.leftGrip=q.hold=0; q.sack=sack>40.f||sack<-60.f?sack*.4f:sack; q.rise=70; q.hatW=0; }); };
    switch(id) {
    case kMvJumpAtk:   // up over the head, arched back; then falling with the sack streaming above him
        duration=.6f;
        key(0,[](StuntKey& q){ q.pitch=-2; q.air=.7f; q.aL=.05f; q.aR=-.05f; q.hL=28; q.hR=36; q.hatW=.4f; });
        key(.17f,[](StuntKey& q){ q.pitch=-15; q.chest=-14; q.head=8; q.hand=22; q.reach=.13f; q.high=1.20f; q.sack=0; q.rise=138; q.drag=18; q.stretch=1.12f; q.left=-32; q.leftReach=.44f; q.leftHigh=.92f;
            q.air=1; q.aL=.13f; q.dL=.20f; q.hL=24; q.aR=.00f; q.dR=.23f; q.hR=62; q.hatBack=1; q.hatUp=-.35f; q.hatW=.8f; });
        key(.36f,[](StuntKey& q){ q.pitch=-9; q.chest=-10; q.rise=122; q.drag=-8; q.high=1.23f; q.aL=.15f; q.hatBack=.8f; q.hatUp=.35f; });
        key(.68f,[](StuntKey& q){ q.pitch=5; q.chest=-4; q.hand=14; q.reach=.17f; q.rise=106; q.drag=-16; q.stretch=1.2f; q.left=-26; q.leftHigh=.84f; q.aL=.17f; q.dL=.215f; q.aR=-.05f; q.dR=.25f; q.hatBack=.35f; q.hatUp=1; });
        key(1,[](StuntKey& q){ q.pitch=9; q.chest=-2; q.rise=101; q.drag=-10; q.leftHigh=.88f; q.dL=.225f; q.hatBack=.5f; });
        break;
    case kMvJumpAtkLand:   // the sack comes down in front of him with the whole body behind it
        duration=.36f;
        key(0,[](StuntKey& q){ q.pitch=9; q.hand=12; q.reach=.2f; q.high=1.16f; q.sack=0; q.rise=96; q.drag=14; q.stretch=1.2f; q.left=-28; q.leftReach=.42f; q.leftHigh=.85f; q.air=.8f; q.aL=.16f; q.dL=.24f; q.aR=-.06f; q.hR=30; q.hatBack=.4f; q.hatUp=1; q.hatW=.8f; });
        key(.14f,[](StuntKey& q){ q.pitch=27; q.chest=10; q.head=-12; q.down=.12f; q.hand=6; q.reach=.50f; q.high=.52f; q.rise=12; q.drag=34; q.stretch=1.34f; q.left=-105; q.leftReach=.42f; q.leftHigh=.62f; q.air=0; q.aL=.13f; q.aR=-.10f; q.hR=34; });
        key(.26f,[](StuntKey& q){ q.pitch=32; q.chest=14; q.down=.17f; q.reach=.50f; q.high=.40f; q.rise=-14; q.drag=-4; q.stretch=1.16f; q.left=-122; q.leftHigh=.70f; q.hatBack=.35f; q.hatUp=.7f; });
        key(.42f,[](StuntKey& q){ q.pitch=28; q.chest=11; q.down=.155f; q.high=.42f; q.rise=-11; q.drag=3; q.stretch=1.05f; q.hatBack=.5f; q.hatUp=-.7f; });
        key(.70f,[](StuntKey& q){ q.pitch=13; q.chest=4; q.head=-4; q.down=.07f; q.hand=26; q.reach=.42f; q.high=.62f; q.rise=8; q.drag=-12; q.left=-90; q.leftReach=.36f; q.leftHigh=.62f; q.aL=.07f; q.aR=-.05f; q.hR=14; q.hold=.8f; q.hatW=.4f; });
        rest(1);
        break;
    case kMvPoundDrop:   // boots first, both arms up, everything loose above him
        duration=.5f;
        key(0,[](StuntKey& q){ q.pitch=14; q.air=1; q.aL=.13f; q.dL=.17f; q.hL=30; q.aR=.10f; q.dR=.17f; q.hR=38; q.hand=40; q.reach=.3f; q.high=.95f; q.sack=0; q.rise=140; q.left=-45; q.leftReach=.34f; q.leftHigh=.9f; q.hatBack=.4f; q.hatUp=1; q.hatW=.7f; });
        key(.24f,[](StuntKey& q){ q.pitch=2; q.chest=6; q.head=14; q.hand=30; q.reach=.18f; q.high=1.20f; q.rise=98; q.drag=-10; q.stretch=1.28f; q.left=-40; q.leftReach=.24f; q.leftHigh=1.14f; q.aL=.09f; q.dL=.235f; q.hL=-6; q.aR=.06f; q.dR=.245f; q.hR=-2; q.hatBack=.1f; q.hatW=.9f; });
        key(.50f,[](StuntKey& q){ q.roll=2; q.rise=90; q.drag=10; q.leftHigh=1.10f; q.dR=.23f; q.hatBack=-.2f; });
        key(.75f,[](StuntKey& q){ q.roll=-2; q.rise=99; q.drag=-10; q.leftHigh=1.15f; q.dL=.225f; q.dR=.245f; q.hatBack=.25f; });
        key(1,[](StuntKey& q){ q.roll=0; q.rise=92; q.drag=6; q.leftHigh=1.11f; q.dL=.235f; q.hatBack=0; });
        break;
    case kMvPoundLand:   // squashed flat by the landing, the sack thumps down beside him, then he springs up
        duration=.36f;
        key(0,[](StuntKey& q){ q.pitch=3; q.chest=6; q.hand=32; q.reach=.22f; q.high=1.12f; q.sack=20; q.rise=94; q.drag=8; q.stretch=1.2f; q.left=-42; q.leftReach=.28f; q.leftHigh=1.06f; q.air=0; q.aL=.08f; q.dL=.25f; q.aR=.05f; q.dR=.26f; q.hatBack=.1f; q.hatUp=1; q.hatW=.9f; });
        key(.13f,[](StuntKey& q){ q.pitch=15; q.chest=14; q.head=-6; q.down=.165f; q.hand=66; q.reach=.46f; q.high=.62f; q.sack=62; q.rise=22; q.drag=40; q.stretch=1.28f; q.left=-78; q.leftReach=.46f; q.leftHigh=.60f; q.air=0; q.aL=.10f; q.aR=-.07f; q.sL=.11f; q.sR=.11f; });
        key(.27f,[](StuntKey& q){ q.pitch=17; q.chest=16; q.down=.175f; q.high=.50f; q.rise=-10; q.drag=-6; q.stretch=1.08f; q.leftHigh=.52f; q.hatBack=.35f; q.hatUp=.35f; });
        key(.45f,[](StuntKey& q){ q.pitch=12; q.chest=9; q.down=.15f; q.rise=-5; q.drag=4; q.hatBack=.5f; q.hatUp=-.8f; });
        key(.72f,[](StuntKey& q){ q.pitch=-3; q.chest=-2; q.head=0; q.down=-.012f; q.high=.80f; q.reach=.40f; q.rise=24; q.drag=-16; q.leftReach=.38f; q.leftHigh=.76f; q.sL=.03f; q.sR=.03f; q.hold=.7f; q.hatUp=.3f; q.hatW=.5f; });
        rest(1);
        break;
    case kMvKnock:   // the hit takes the body; arms, sack, boots and hat are left behind in front of him
        duration=.35f;
        key(0,[](StuntKey& q){ q.w=.6f; q.pitch=-6; q.air=.3f; q.hatW=.3f; q.grip=.6f; q.leftGrip=.6f; q.hold=.6f; q.sack=30; q.rise=60; });
        key(.16f,[](StuntKey& q){ q.w=1; q.grip=q.leftGrip=q.hold=1; q.pitch=-27; q.chest=24; q.head=24; q.forth=-.05f; q.hand=30; q.reach=.50f; q.high=.80f; q.sack=14; q.rise=8; q.drag=18; q.stretch=1.24f; q.left=-24; q.leftReach=.52f; q.leftHigh=.84f; q.air=1; q.aL=.21f; q.dL=.19f; q.hL=-24; q.aR=.15f; q.dR=.21f; q.hR=-14; q.hatBack=-1; q.hatUp=.25f; q.hatW=.9f; });
        key(.40f,[](StuntKey& q){ q.pitch=-33; q.chest=6; q.head=2; q.hand=62; q.high=.92f; q.sack=30; q.rise=26; q.drag=-14; q.left=-62; q.leftReach=.48f; q.leftHigh=.98f; q.aL=.17f; q.dL=.22f; q.aR=.07f; q.dR=.24f; q.hatBack=-.3f; q.hatUp=1; });
        key(.68f,[](StuntKey& q){ q.pitch=-10; q.chest=-4; q.head=-6; q.forth=-.02f; q.down=.07f; q.hand=76; q.reach=.42f; q.high=.70f; q.rise=4; q.drag=14; q.stretch=1.05f; q.left=-80; q.leftReach=.42f; q.leftHigh=.72f; q.air=.1f; q.aL=.08f; q.hL=0; q.aR=-.07f; q.hR=12; q.hatBack=.8f; q.hatUp=.2f; });
        rest(1);
        break;
    case kMvKick:   // off the wall behind him: both boots push, he stretches out and opens up for the way down
        duration=.4f;
        key(0,[](StuntKey& q){ q.pitch=12; q.chest=8; q.air=1; q.aL=-.15f; q.dL=.16f; q.hL=64; q.aR=-.12f; q.dR=.17f; q.hR=70; q.hand=80; q.reach=.3f; q.high=.8f; q.sack=-10; q.rise=165; q.left=-70; q.leftReach=.28f; q.leftHigh=.68f; q.hatBack=.6f; q.hatUp=-.4f; q.hatW=.6f; });
        key(.20f,[](StuntKey& q){ q.pitch=25; q.chest=-6; q.head=-14; q.hand=118; q.reach=.40f; q.high=.78f; q.rise=182; q.drag=-12; q.stretch=1.2f; q.left=-16; q.leftReach=.46f; q.leftHigh=1.02f; q.aL=-.19f; q.dL=.27f; q.hL=74; q.aR=-.15f; q.dR=.28f; q.hR=78; q.hatBack=1; q.hatUp=-.15f; q.hatW=.9f; });
        key(.48f,[](StuntKey& q){ q.pitch=10; q.chest=-3; q.head=-4; q.hand=92; q.high=.84f; q.rise=160; q.drag=10; q.stretch=1.08f; q.left=-46; q.leftReach=.48f; q.leftHigh=1.0f; q.aL=.13f; q.dL=.21f; q.hL=20; q.aR=-.10f; q.dR=.25f; q.hR=58; q.hatUp=.3f; });
        key(1,[](StuntKey& q){ q.pitch=2; q.chest=0; q.head=4; q.hand=80; q.reach=.36f; q.high=.84f; q.sack=-20; q.rise=146; q.drag=-6; q.stretch=1; q.left=-74; q.leftReach=.46f; q.leftHigh=.92f; q.aL=.07f; q.dL=.27f; q.hL=2; q.aR=-.05f; q.dR=.28f; q.hR=14; q.hatBack=.5f; q.hatUp=.7f; q.hatW=.6f; });
        break;
    case kMvGuard:   // up behind the sack; then he breathes there (kStanceIn .. 1 goes round)
        duration=1.95f;
        key(0,[](StuntKey& q){ q.w=.4f; q.grip=q.leftGrip=q.hold=.3f; q.sack=40; q.rise=60; });
        key(kStanceIn,[](StuntKey& q){ q.w=1; q.grip=q.leftGrip=q.hold=1; q.yaw=-8; q.pitch=7; q.chest=6; q.head=-4; q.down=.075f; q.forth=-.01f; q.hand=34; q.reach=.42f; q.high=.80f; q.sack=-62; q.rise=6; q.drag=-8; q.stretch=.96f; q.left=-34; q.leftReach=.42f; q.leftHigh=.64f; q.aL=.09f; q.aR=-.08f; q.hR=12; q.sL=.02f; q.sR=.02f; });
        key(.55f,[](StuntKey& q){ q.pitch=8.5f; q.down=.086f; q.high=.785f; q.rise=2; q.drag=-3; q.leftHigh=.625f; q.roll=1; });
        key(1,[](StuntKey& q){ q.pitch=7; q.down=.075f; q.high=.80f; q.rise=6; q.drag=-8; q.leftHigh=.64f; q.roll=0; });
        break;
    case kMvSlide:   // on his belly, the free hand ahead, the boots in the air behind him; the rest rocks while he slides
        duration=.75f;
        key(0,[](StuntKey& q){ q.w=.5f; q.pitch=40; q.air=.6f; q.aL=-.1f; q.dL=.17f; q.aR=-.14f; q.dR=.17f; q.grip=q.leftGrip=q.hold=.5f; q.hatW=.4f; });
        key(kStanceIn,[](StuntKey& q){ q.w=1; q.grip=q.leftGrip=q.hold=1; q.pitch=80; q.chest=-14; q.head=-56; q.down=.60f; q.air=1; q.aL=-.27f; q.dL=.00f; q.hL=158; q.sL=.03f; q.aR=-.26f; q.dR=-.03f; q.hR=166; q.sR=.03f; q.hand=62; q.reach=.42f; q.high=.62f; q.sack=172; q.rise=26; q.drag=-14; q.stretch=1.12f; q.left=-14; q.leftReach=.60f; q.leftHigh=.62f; q.hatBack=1; q.hatUp=.25f; q.hatW=.85f; });
        key(.32f,[](StuntKey& q){ q.roll=4; q.rise=20; q.drag=6; q.dL=-.05f; q.dR=.00f; q.leftHigh=.66f; q.hatUp=.5f; });
        key(.55f,[](StuntKey& q){ q.roll=0; q.rise=28; q.drag=-10; q.dL=.00f; q.dR=-.05f; q.leftHigh=.62f; q.hatUp=.2f; });
        key(.78f,[](StuntKey& q){ q.roll=-4; q.rise=21; q.drag=6; q.dL=-.04f; q.dR=-.01f; q.leftHigh=.65f; q.hatUp=.45f; });
        key(1,[](StuntKey& q){ q.roll=0; q.rise=26; q.drag=-14; q.dL=.00f; q.dR=-.03f; q.leftHigh=.62f; q.hatUp=.25f; });
        break;
    case kMvWall:   // v120: braced against the wall, sliding; the rest shakes a little while he does
        duration=.8f;
        key(0,[](StuntKey& q){ q.w=.5f; q.air=1; q.aL=.08f; q.dL=.22f; q.aR=.04f; q.dR=.26f; q.grip=q.leftGrip=q.hold=.5f; q.sack=-10; q.rise=120; q.hatW=.4f; });
        key(kStanceIn,[](StuntKey& q){ q.w=1; q.grip=q.leftGrip=q.hold=1; q.pitch=-9; q.chest=5; q.head=16; q.forth=-.02f; q.hand=36; q.reach=.20f; q.high=.98f; q.rise=112; q.drag=-10; q.stretch=1.08f;
            q.left=-20; q.leftReach=.27f; q.leftHigh=1.02f; q.aL=.15f; q.dL=.15f; q.hL=-42; q.sL=.03f; q.aR=.13f; q.dR=.25f; q.hR=-34; q.sR=.03f; q.hatBack=.35f; q.hatUp=.75f; q.hatW=.85f; });
        key(.40f,[](StuntKey& q){ q.pitch=-7.5f; q.leftHigh=1.035f; q.rise=106; q.drag=6; q.dL=.156f; q.dR=.244f; q.roll=1.2f; q.hatUp=.95f; });
        key(.70f,[](StuntKey& q){ q.pitch=-10; q.leftHigh=1.01f; q.rise=115; q.drag=-6; q.dL=.146f; q.dR=.254f; q.roll=-1; q.hatUp=.65f; });
        key(1,[](StuntKey& q){ q.pitch=-9; q.leftHigh=1.02f; q.rise=112; q.drag=-10; q.dL=.15f; q.dR=.25f; q.roll=0; q.hatUp=.75f; });
        break;
    case kMvReady:   // side on, the sack low and drawn back, the free hand out toward the creature
        duration=1.95f;
        key(0,[](StuntKey& q){ q.w=.4f; q.grip=q.leftGrip=q.hold=.3f; q.sack=80; q.rise=50; });
        key(kStanceIn,[](StuntKey& q){ q.w=1; q.grip=q.leftGrip=q.hold=1; q.yaw=16; q.twist=10; q.pitch=6; q.chest=4; q.down=.06f; q.hand=98; q.reach=.44f; q.high=.62f; q.sack=140; q.rise=2; q.drag=-10; q.left=-18; q.leftReach=.44f; q.leftHigh=.74f; q.aL=.11f; q.aR=-.09f; q.hR=10; q.sL=.015f; q.sR=.02f; });
        key(.55f,[](StuntKey& q){ q.down=.074f; q.twist=12; q.pitch=7; q.high=.60f; q.rise=-3; q.drag=-4; q.sack=143; q.leftHigh=.72f; q.left=-15; q.aL=.11f; });
        key(1,[](StuntKey& q){ q.down=.06f; q.twist=10; q.pitch=6; q.high=.62f; q.rise=2; q.drag=-10; q.sack=140; q.leftHigh=.74f; q.left=-18; });
        break;
    default: {   // kMvSideHopL / R: off the far boot, the near one reaching for the floor, the sack swinging after him
        duration=.35f;
        const bool toRight=id==kMvSideHopR;
        const float s=toRight?1.f:-1.f;
        auto legs=[&](StuntKey& q,float nearOut,float nearDown,float farOut,float farDown,float farHeel) {   // near = the side he goes to
            (toRight?q.sR:q.sL)=nearOut; (toRight?q.dR:q.dL)=nearDown; (toRight?q.sL:q.sR)=farOut; (toRight?q.dL:q.dR)=farDown; (toRight?q.hL:q.hR)=farHeel; };
        key(0,[&](StuntKey& q){ q.w=.8f; q.roll=5*s; q.down=.05f; q.sack=toRight?170.f:120.f; q.rise=20; q.hatW=.3f; });
        key(.18f,[&](StuntKey& q){ q.w=1; q.roll=17*s; q.pitch=6; q.down=.01f; q.air=.9f; legs(q,.14f,.24f,.13f,.30f,52); q.hand=toRight?105.f:80.f; q.reach=.42f; q.high=.82f; q.sack=toRight?205.f:92.f; q.rise=14; q.drag=-12; q.stretch=1.16f; q.left=toRight?-88.f:-64.f; q.leftReach=.48f; q.leftHigh=.90f; q.hatBack=.7f; q.hatUp=.1f; q.hatW=.7f; });
        key(.48f,[&](StuntKey& q){ q.roll=12*s; q.pitch=4; q.down=0; q.air=1; legs(q,.11f,.23f,.02f,.21f,44); q.leftHigh=1.0f; q.rise=24; q.drag=8; q.hatUp=.6f; });
        key(.76f,[&](StuntKey& q){ q.roll=-7*s; q.pitch=8; q.chest=5; q.down=.10f; q.air=0; legs(q,.07f,.27f,.04f,.27f,10); q.high=.66f; q.sack=toRight?150.f:125.f; q.rise=2; q.drag=14; q.stretch=1; q.leftReach=.42f; q.leftHigh=.68f; q.hatBack=.2f; q.hatUp=-.9f; q.hold=.8f; });
        rest(1);
        break;
    }
    }
    return k;
}
}

Clip MakeStunt(int id,const Clip& idle,const std::vector<Bone>& bones) {
    auto named=[&](const char* n) { for(size_t i=0;i<bones.size();++i) if(bones[i].name==n) return i; throw std::runtime_error("move bones not found"); };
    const size_t iRoot=named("Bip01"),iSpine=named("Bip01Spine"),iChest=named("Bip01Spine1"),iHead=named("Bip01Head");
    const size_t leg[2][4]={{named("Bip01LThigh"),named("Bip01LCalf"),named("Bip01LFoot"),named("Bip01LToe0")},
                            {named("Bip01RThigh"),named("Bip01RCalf"),named("Bip01RFoot"),named("Bip01RToe0")}};
    const size_t arm[2][3]={{named("Bip01LUpperArm"),named("Bip01LForearm"),named("Bip01LHand")},{named("Bip01RUpperArm"),named("Bip01RForearm"),named("Bip01RHand")}};
    const size_t sack[4]={named("Box25"),named("Box26"),named("Box27"),named("Box28")};
    float duration=.35f;
    const std::vector<StuntKey> keys=StuntKeys(id,duration);
    Rig rest{bones,{},{},{},{}};
    for(const Bone& b:bones) {
        const Track *pt=Find(idle,b.hash,0),*rt=Find(idle,b.hash,1);
        rest.lp.push_back(pt?Sample(idle,*pt,0.f):Vec4{0,0,0,1});
        rest.lr.push_back(rt?Inverse(Unit(Sample(idle,*rt,0.f))):Vec4{0,0,0,1});
    }
    rest.Solve();
    const uint32_t samples=65;
    const Vec4 up{0,1,0,0}, tip=Cross(up,Way(0.f));
    const bool ground=id==kMvJumpAtkLand||id==kMvPoundLand||id==kMvSideHopL||id==kMvSideHopR||id==kMvKnock;
    const bool goesRound=id==kMvGuard||id==kMvReady||id==kMvSlide||id==kMvWall;   // from kStanceIn to the end, again and again
    const size_t iEyes=named("KnochenAugen");
    const float lookTurn=Heading(Sub(rest.p[iEyes],rest.p[iHead]));   // standing, he looks off to his right; in these moves ahead
    std::vector<Rig> made(samples,rest);
    for(uint32_t j=0;j<samples;++j) {
        Rig& k=made[j];
        const float u=float(j)/float(samples-1);
        const StuntKey b=StuntAt(keys,u);
        const Vec4 lean=Mul(YawTo(b.yaw*b.w),Mul(About(Way(0.f),-b.roll*b.w),About(tip,b.pitch*b.w)));
        k.lr[iRoot]=Mul(lean,rest.r[iRoot]);
        k.Solve();
        const Vec4 body=Add(Add(Add(Sub(rest.p[iSpine],k.p[iSpine]),Way(0.f),b.forth),Way(90.f),b.side),up,-b.down*(1.f-.7f*std::clamp(b.air,0.f,1.f)));
        for(int c=0;c<3;++c) k.lp[iRoot][c]+=body[c];
        k.Solve();
        k.SetWorld(iChest,Mul(Mul(Mul(YawTo(b.twist*b.w),About(tip,b.chest*b.w)),lean),rest.r[iChest]));
        k.SetWorld(iHead,Mul(Mul(YawTo((.25f*(b.yaw+b.twist)-lookTurn)*b.w),Mul(About(Way(0.f),-.35f*b.roll*b.w),About(tip,(.35f*b.pitch+b.head)*b.w))),rest.r[iHead]));   // the eyes stay ahead
        for(int s=0;s<2;++s) {
            const size_t fo=leg[s][2],to=leg[s][3];
            const float own=Heading(Sub(rest.p[to],rest.p[fo])), out=s?90.f:-90.f, a=s?b.aR:b.aL, d=s?b.dR:b.dL, wide=s?b.sR:b.sL, heel=(s?b.hR:b.hL)*b.w, air=std::clamp(b.air,0.f,1.f);
            const float way=own*(1.f-.5f*b.w)+.4f*b.yaw*b.w;
            Vec4 floor=Add(Add(rest.p[fo],Way(0.f),a*b.w),Way(out),wide*b.w);
            if(heel>0.f) floor[1]+=.10f*std::sin(heel*pi/180.f);
            Vec4 hang=Add(Add(k.p[leg[s][0]],Way(b.yaw),a),Way(out),wide); hang[1]-=d;
            Vec4 ankle=Add(floor,Sub(hang,floor),air*b.w);
            if(ground && heel>0.f) ankle[1]=std::max(ankle[1],rest.p[fo][1]+1.5f*Len(rest.lp[to])*std::sin(std::min(heel,90.f)*pi/180.f));   // the toes stay above the floor
            PlantLeg(k,rest,leg[s],ankle,Add(Way(way),Vec4{0,.35f*air,0,0}),1.08f);
            const Vec4 turn=YawTo(way-own), heelAxis=Cross(Way(0.f),up), foot=Mul(turn,About(heelAxis,-heel));
            k.SetWorld(fo,Mul(foot,rest.r[fo]));
            k.SetWorld(to,Mul(air>.5f||heel<0.f?foot:turn,rest.r[to]));
        }
        auto around=[&](float way,float reach,float high) { Vec4 v=Add(Vec4{k.p[iSpine][0],0,k.p[iSpine][2],0},Way(way),reach); v[1]=high-.6f*b.down; return v; };
        PlaceArm(k,rest,arm[0],around(b.left,b.leftReach,b.leftHigh),Norm3(Add(Way(b.left-70.f),up,-.8f)),std::clamp(b.leftGrip,0.f,1.f));
        const float g=std::clamp(b.grip,0.f,1.f), hold=std::clamp(b.hold,0.f,1.f);
        PlaceArm(k,rest,arm[1],around(b.hand,b.reach,b.high),Norm3(Add(Way(b.twist+100.f),up,-.7f)),g);
        // The sack leaves the hand along `rise` in the plane of `sack`, over his head if need be; its tip comes after by `drag`.
        auto dir=[&](float lag) { const float e=(b.rise+b.drag*lag)*pi/180.f; const Vec4 f=Way(b.sack); return Vec4{f[0]*std::cos(e),std::sin(e),f[2]*std::cos(e),0}; };
        const Vec4 across=Way(b.sack+90.f), restOut=Norm3(Sub(rest.p[sack[2]],rest.p[sack[0]])), restSide=Way(270.f), keep=k.lr[arm[1][2]];
        k.SetWorld(arm[1][2],Mul(FrameTurn(restOut,restSide,dir(0.f),across),rest.r[arm[1][2]]));
        k.lr[arm[1][2]]=Nlerp(keep,k.lr[arm[1][2]],hold,true);
        k.Solve();
        for(int i=0;i<4;++i) {
            const size_t me=sack[i],par=size_t(bones[me].parent);
            const Vec4 restDir=Norm3(i<3?Sub(rest.p[sack[i+1]],rest.p[me]):Sub(rest.p[me],rest.p[sack[2]]));
            if(i) {
                const Vec4 want=Add(k.p[par],dir(float(i-1)/3.f),Len(rest.lp[me])*b.stretch), set=Add(k.p[me],Sub(want,k.p[me]),hold);
                k.lp[me]=Turn(Sub(set,k.p[par]),Inverse(k.r[par])); k.lp[me][3]=1.f;
                k.Solve(me);
            }
            k.SetWorld(me,Nlerp(k.r[me],Mul(FrameTurn(restDir,restSide,dir(float(i)/3.f),across),rest.r[me]),hold*(i?1.f:.5f),true));
        }
        int depth=0;
        for(size_t i=0;i+1<bones.size();++i) if(bones[i].name.find("Ponytail")!=std::string::npos) {   // each part of the hat a little later
            float then=u-.035f*float(depth);
            if(goesRound && u>=kStanceIn && then<kStanceIn) then+=1.f-kStanceIn;
            const StuntKey h=StuntAt(keys,then);
            size_t child=bones.size();
            for(size_t q=0;q<bones.size();++q) if(bones[q].parent==int(i)) { child=q; break; }
            const Vec4 now=child<bones.size()?Sub(k.p[child],k.p[i]):Turn(Sub(rest.p[i],rest.p[size_t(bones[i].parent)]),Mul(k.r[i],Inverse(rest.r[i])));
            const Vec4 want=Norm3(Add(Vec4{0,h.hatUp,0,0},Way(180.f),h.hatBack));
            k.SetWorld(i,Mul(Nlerp({0,0,0,1},FromTo(now,want),.8f*std::clamp(h.hatW,0.f,1.f),true),k.r[i]));
            ++depth;
        }
    }
    Clip c=Bake(idle,samples,duration,false,[&](const Track& t,float u,Vec4 p){
        const size_t i=BoneAt(bones,t.bone);
        if(i>=bones.size()) return p;
        const Rig& k=made[std::min(samples-1,uint32_t(u*float(samples-1)+.5f))];
        if(t.kind==0) { for(int q=0;q<3;++q) p[q]=k.lp[i][q]; return p; }
        return Unit(Inverse(k.lr[i]));
    });
    c.loop=0;
    return c;
}
}
