#include "rendering/santa_preview.hpp"
#include "anim/preview_scene.hpp"
#include <future>
#include <memory>
#include <unordered_map>

namespace scit::rendering {
namespace {
constexpr int kPreviewSize = 256;
struct Studio {
    Assets actor;
    std::vector<uint8_t> source, finished;
    anim::skin::Cloth sourceCloth, finishedCloth;
    std::unordered_map<std::string, Shot> shots;
    Image frame{ kPreviewSize, kPreviewSize, std::vector<uint8_t>(kPreviewSize * kPreviewSize * 3), std::vector<float>(kPreviewSize * kPreviewSize, 1e9f) };
    int finish = -1;
    int lastAngle = -1;
    const Shot* shot = nullptr;
    std::string spec;
    ULONGLONG start = 0, last = 0;
};
void DownscaleTo(std::vector<uint8_t>& rgba, uint32_t& w, uint32_t& h, uint32_t maxDim) {
    while (w > maxDim && h > maxDim) {
        const uint32_t nw = w / 2, nh = h / 2;
        std::vector<uint8_t> half(size_t(nw) * nh * 4);
        for (uint32_t y = 0; y < nh; ++y)
            for (uint32_t x = 0; x < nw; ++x)
                for (int c = 0; c < 4; ++c) {
                    const size_t p = (size_t(y) * 2 * w + size_t(x) * 2) * 4 + size_t(c);
                    half[(size_t(y) * nw + x) * 4 + size_t(c)] =
                        uint8_t((rgba[p] + rgba[p + 4] + rgba[p + size_t(w) * 4] + rgba[p + size_t(w) * 4 + 4] + 2) / 4);
                }
        rgba.swap(half);
        w = nw;
        h = nh;
    }
}
std::unique_ptr<Studio> OpenStudio(){
    wchar_t file[MAX_PATH]{};
    GetModuleFileNameW(nullptr,file,MAX_PATH);
    std::wstring dir=file;
    auto s=std::make_unique<Studio>();
    if(!Load(dir.substr(0,dir.find_last_of(L"\\/")),s->actor) || s->actor.bones.size()!=48)return {};
    s->source=s->actor.tex;
    s->finished=s->source;
    FinishSuit(s->finished,s->actor.tw,s->actor.th);
    // Keep preview textures at 512x512 (still 2x oversampled for the 256x256 panel) and find the cloth off-thread.
    uint32_t sw = s->actor.tw, sh = s->actor.th;
    DownscaleTo(s->source, sw, sh, 512);
    uint32_t fw = s->actor.tw, fh = s->actor.th;
    DownscaleTo(s->finished, fw, fh, 512);
    s->actor.tw = sw;
    s->actor.th = sh;
    s->sourceCloth = anim::skin::FindCloth(s->source, sw, sh);
    s->finishedCloth = anim::skin::FindCloth(s->finished, fw, fh);
    return s;
}
std::future<std::unique_ptr<Studio>>& Loading(){
    static auto loading=std::async(std::launch::async,[]{
        SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
        return OpenStudio();
    });
    return loading;
}
}
void WarmPreview(){ Loading(); }
bool PreviewFrame(IDirect3DDevice9* device,IDirect3DTexture9*& texture,const menu::SantaView& v,const core::ModConfig& cfg){
    auto& loading=Loading();
    static std::unique_ptr<Studio> studio;
    if(loading.valid()){
        if(loading.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return false;
        try{studio=loading.get();}catch(...){return false;}
    }
    if(!studio)return false;
    auto& s=*studio;
    const auto now=GetTickCount64();
    auto& a=s.actor;
    const int dye=anim::skin::DyeNow(cfg.suit_colour,now), key=(cfg.plusSuit?400:0)+dye;
    bool plus=cfg.santa_anims==3;
    const char* speed[]={"1.7","6","9"};
    std::string spec;
    switch(v.clip){
        case 0:spec=plus?"plusstand:0":cfg.santa_anims?"stand:0":"idle";break;
        case 1:case 2:case 3:spec=cfg.santa_anims?std::string(plus?"plus:":cfg.santa_anims==1?"step:":"go:")+speed[v.clip-1]:"run";break;
        case 4:spec=plus?"plusarc":cfg.santa_anims?"jump":"oldjump";break;
        case 5:spec=plus?"plusstand:3":"stand:3";break;
        default:spec="move:"+std::to_string(kMvSwipe1);
    }
    const bool changed = key != s.finish || s.spec != spec || v.angle != s.lastAngle;
    if (texture && !changed && now - s.last < 40) return true;
    if(key!=s.finish){
        a.tex=cfg.plusSuit?s.finished:s.source;
        a.tailored=cfg.plusSuit;
        if(dye){ uint8_t rgb[3]; anim::skin::DyeColour(dye,rgb); anim::skin::DyeCloth(a.tex, cfg.plusSuit ? s.finishedCloth : s.sourceCloth, rgb, a.tex); }
        s.finish=key;
    }
    if(s.spec!=spec){
        auto it = s.shots.find(spec);
        if (it == s.shots.end()) {
            Shot built;
            if (!MakeShot(a, spec, built)) return false;
            it = s.shots.emplace(spec, std::move(built)).first;
        }
        s.shot = &it->second;
        s.spec = spec;
        s.start = now;
    }
    s.lastAngle = v.angle;
    if (!s.shot) return false;
    float time=float(now-s.start)*.001f;
    float phase=std::fmod(time*s.shot->rate/std::max(.01f,s.shot->clip.duration),1.f);
    float yaw=v.angle==4?180+std::fmod(time*36,360.f):std::array<float,4>{180,135,90,0}[v.angle];
    constexpr int n=kPreviewSize;
    std::fill(s.frame.z.begin(), s.frame.z.end(), 1e9f);
    Draw(a,*s.shot,phase,time*s.shot->mps/kScale,{yaw,8},s.frame,0,0,n,n);
    if(!texture && FAILED(device->CreateTexture(n,n,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&texture,nullptr)))return false;
    D3DLOCKED_RECT lock{};
    if(FAILED(texture->LockRect(0,&lock,nullptr,0)))return false;
    for(int y=0;y<n;++y){
        auto* row=reinterpret_cast<uint32_t*>(static_cast<char*>(lock.pBits)+y*lock.Pitch);
        for(int x=0;x<n;++x){
            auto* q=&s.frame.rgb[(y*n+x)*3];
            if(s.frame.z[y*n+x]>1e8f){
                int glow=std::max(0,80-std::abs(x-128)/3-std::abs(y-120)/3);
                const int dx=x-128,dy=y-218;
                if(y>198){
                    const int shade=std::max(0,62-(dx*dx+dy*dy*14)/76);
                    row[x]=0xffdeefff-shade*0x010101;
                }else{
                    bool flake=((x*191+y*79+x*y*17)%593)==0;
                    row[x]=flake?0xffb5e5ff:0xff102449+glow*0x010101;
                }
            }else row[x]=0xff000000u|(q[0]<<16)|(q[1]<<8)|q[2];
        }
    }
    texture->UnlockRect(0);s.last=now;return true;
}
}
