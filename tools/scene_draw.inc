// REAL=1 in level_view.cpp: the level drawn through Direct3D 9 off the screen, with the mod's own sky, valley, base and mist
// programs (rendering/backdrop.hlsl, scenery.hlsl) and the HD game's light: its lit pieces' formula (pixel program 31) with the
// numbers of settings/environment_01.txt (times 1.8: measured on walls and snow in pictures of the game). No moving shadows, no glow, no after-effects. Never starts the game.
namespace real {
namespace bd = scit::rendering::backdrop;
namespace bp = scit::rendering::backdrop::plan;
const char* kLit = R"(
float4 rx:register(c0);float4 ry:register(c1);float4 rz:register(c2);float4 rw:register(c3);float4 eye:register(c4);float4 fog:register(c5);
struct V{float4 uv:TEXCOORD0;float2 l:TEXCOORD1;float3 n:TEXCOORD2;float seen:TEXCOORD3;};
V vs(float3 p:POSITION,float3 n:NORMAL,float4 uv:TEXCOORD0,float2 l:TEXCOORD1,out float4 o:POSITION){float4 a=float4(p,1);o=float4(dot(a,rx),dot(a,ry),dot(a,rz),dot(a,rw));
V v;v.uv=uv;v.l=l;v.n=n;v.seen=min(1-saturate(p.y*fog.z+fog.w),saturate(length(p-eye.xyz)*fog.x+fog.y));return v;}
sampler2D t0:register(s0);sampler2D t1:register(s1);sampler2D lm:register(s2);
float4 up:register(c0);float4 down:register(c1);float4 sun:register(c2);float4 toSun:register(c3);float4 mist:register(c4);float4 has:register(c5);
float4 ps(V v):COLOR{float4 a=tex2D(t0,v.uv.xy);clip(a.a-0.4);float4 b=tex2D(t1,v.uv.zw);float3 c=lerp(a.rgb,b.rgb,b.a*has.x);float3 n=normalize(v.n);
float g=max(has.y>0?tex2D(lm,v.l).r:0.93,has.z);float3 light=lerp(down.rgb,up.rgb,n.y*0.5+0.5)*g+sun.rgb*saturate(dot(n,toSun.xyz))*g;return float4(lerp(mist.rgb,c*light*2.0,v.seen),1);}
)";
// What backdrop.cpp makes and draws (MakeBases, DrawScenery), with the same functions.
struct Scene { std::vector<bp::Corner> ground, bases, villages; std::vector<bp::Glow> glows; };
void MakeScene(const bp::Plan& p, const bd::mist::Fog& f, bool day, Scene& s) {
    const bp::Field field = bp::MakeField(p, p.rosso ? 2.f : 4.f);
    bp::Valley v = bp::MakeValley(field, p.routeLow, f.heightFrom, false);
    const bool winterNight = !p.rosso && !day;
    const bp::Palette pal = winterNight ? bp::NightColours(f.colour) : bp::Colours(p.rosso, day);
    const bp::NightSnow snow = bp::SnowAtNight(f.colour);
    const std::vector<bp::Cottage> cottages = winterNight ? bp::Villages(field, v, p.routeLow) : std::vector<bp::Cottage>{};
    bp::Ground(v, winterNight ? snow.c : pal.ground, s.ground, winterNight ? 0.9f : 0.f);
    bp::BuildVillages(cottages, v, snow.c, s.ground, s.villages, s.glows);
    if (winterNight) s.glows.insert(s.glows.end(), p.lights.begin(), p.lights.end());
    if (const char* party = getenv("PARTY"); party && p.home) {   // PARTY=seconds: door 25 so long after he came (-1: not yet), as in backdrop.cpp's PartyGlows
        std::vector<bp::Glow> now;
        for (bp::Glow g : s.glows) {
            const float d = std::hypot(g.x - p.homeAt.x, g.z - p.homeAt.z), lit = d < bp::kPartyDark ? bp::LitAt(atof(party), d) : 1.f;
            if (lit > 0.f) { g.size *= lit; now.push_back(g); }
        }
        if (atof(party) >= 0.0) bp::Fireworks(atof(party), p.homeAt, now);
        s.glows = std::move(now);
    }
    std::vector<bp::Base> got;
    bp::Bases(p, f.heightFrom, false, s.bases, v.Valid() ? &v : nullptr, nullptr, &got, pal);
    if (getenv("FEET")) for (size_t i = 0; i < p.props.size(); ++i) {   // what every house stands on
        const bp::Prop& q = p.props[i];
        if (q.kind != bp::Kind::House) continue;
        const float x = 0.5f * (q.box.x0 + q.box.x1), z = 0.5f * (q.box.z0 + q.box.z1);
        printf("house at %.1f %.1f: %.1f..%.1f, ground %.1f (lowest under it %.1f), mist %.1f, %s, base %d\n", double(x), double(z), double(q.box.y0), double(q.box.y1), double(bp::GroundAt(v, x, z)),
               double(bp::GroundUnder(v, x, z, 0.39f * (q.box.x1 - q.box.x0), 0.39f * (q.box.z1 - q.box.z0))), double(f.heightFrom), q.floating ? "floats" : "held up", int(got[i]));
    }
    printf("%zu cottages\n", cottages.size());
}
void DrawScene(IDirect3DDevice9* dev, const Scene& s, const bd::mist::Fog& f, const bp::Plan& p, bool day, const float* eye, const float* X, const float* Y, const float* Z, const float* W, const float* fog, const float* colour,
               IDirect3DTexture9* cloud, IDirect3DVertexShader9* vs, IDirect3DVertexDeclaration9* layout, IDirect3DPixelShader9* solid, IDirect3DPixelShader9* mist, IDirect3DPixelShader9* ground, IDirect3DPixelShader9* glow, IDirect3DTexture9* const* own, bool hd, const float* light) {
    for (int k = 0; k < 4; ++k) dev->SetVertexShaderConstantF(UINT(249 + k), k == 0 ? X : k == 1 ? Y : k == 2 ? Z : W, 1);
    dev->SetVertexShaderConstantF(253, eye, 1); dev->SetVertexShaderConstantF(254, fog, 1);
    const float sheet[4] = { 40.f, 0.8f, 160.f, eye[1] }, drift[4] = { 1.f, p.rosso ? 1.f : 0.f, day ? 0.f : 1.f, p.rosso && !hd ? -1.f : 1.f };
    for (DWORD k = 1; k < 6; ++k) { dev->SetTexture(k, own[k - 1]); dev->SetSamplerState(k, D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC); dev->SetSamplerState(k, D3DSAMP_MAXANISOTROPY, 4); dev->SetSamplerState(k, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR); dev->SetSamplerState(k, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR); }
    dev->SetPixelShaderConstantF(218, colour, 1); dev->SetPixelShaderConstantF(219, sheet, 1); dev->SetPixelShaderConstantF(220, eye, 1); dev->SetPixelShaderConstantF(221, drift, 1);
    dev->SetPixelShaderConstantF(222, light, 1); dev->SetPixelShaderConstantF(215, light + 12, 1); dev->SetPixelShaderConstantF(217, light + 4, 1); dev->SetPixelShaderConstantF(216, light + 8, 1);
    dev->SetVertexShader(vs); dev->SetVertexDeclaration(layout); dev->SetTexture(0, cloud);
    dev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    const auto put = [&](const std::vector<bp::Corner>& c) { for (size_t at = 0; at < c.size(); at += 60000) dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, UINT(std::min<size_t>(60000, c.size() - at) / 3), &c[at], sizeof(bp::Corner)); };
    dev->SetPixelShader(ground); put(s.ground);
    dev->SetPixelShader(solid); put(s.bases); put(s.villages);
    if (day) return;
    std::vector<bp::Corner> q = bd::Sheets(eye, f.heightFrom);
    dev->SetPixelShader(mist);
    dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE); dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE); dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA); dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    put(q);
    dev->SetPixelShader(glow); dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE); dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
    put(bp::Shine(s.glows, eye));
}
struct LitCorner { float p[3], n[3], uv[4], l[2]; };
IDirect3DTexture9* Upload(IDirect3DDevice9* dev, const Tex& t) {
    IDirect3DTexture9* o = nullptr;
    std::vector<uint32_t> px = t.px;
    int w = t.w, h = t.h, n = 1;
    for (int a = std::max(w, h); a > 1; a /= 2) ++n;
    if (FAILED(dev->CreateTexture(UINT(w), UINT(h), UINT(n), 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &o, nullptr))) return nullptr;
    for (int i = 0; i < n; ++i) {
        D3DLOCKED_RECT l{};
        o->LockRect(UINT(i), &l, nullptr, 0);
        for (int y = 0; y < h; ++y) memcpy(static_cast<char*>(l.pBits) + y * l.Pitch, &px[size_t(y) * w], size_t(w) * 4);
        o->UnlockRect(UINT(i));
        const int nw = std::max(1, w / 2), nh = std::max(1, h / 2);
        std::vector<uint32_t> next(size_t(nw) * nh);
        for (int y = 0; y < nh; ++y) for (int x = 0; x < nw; ++x) {
            uint32_t s[4] = { 0, 0, 0, 0 };
            for (int k = 0; k < 4; ++k) { const uint32_t c = px[size_t(std::min(h - 1, y * 2 + k / 2)) * w + std::min(w - 1, x * 2 + k % 2)]; for (int b = 0; b < 4; ++b) s[b] += c >> (8 * b) & 255; }
            next[size_t(y) * nw + x] = s[0] / 4 | s[1] / 4 << 8 | s[2] / 4 << 16 | s[3] / 4 << 24;
        }
        px.swap(next); w = nw; h = nh;
    }
    return o;
}
// `views` drawn at W x H each into `pic` (RGB). False: no device.
bool Draw(const World& w, const std::vector<Tri>& tris, const std::vector<bake::Page>& pages, const std::vector<View>& views, int W, int H, std::vector<std::vector<uint8_t>>& pic, const level::Level& lv, const std::string& et, const std::string& pt, bool day, bool plain, bool hd, int chapter = 0, int level = 1) {
    const int hour = plain || day ? 0 : SkyOf(chapter, level);   // The Long Way Home: its own light and sky, as in the game
    if (hour == kMorning) day = true;
    // Windows' own (the build folder holds the mod's d3d9.dll, which must not be the one that is loaded here).
    char dir[MAX_PATH]{};
    GetSystemDirectoryA(dir, MAX_PATH);
    const HMODULE own = LoadLibraryA((std::string(dir) + "\\d3d9.dll").c_str()), hlsl = LoadLibraryA((std::string(dir) + "\\d3dcompiler_47.dll").c_str());
    const auto create = own ? reinterpret_cast<IDirect3D9*(WINAPI*)(UINT)>(GetProcAddress(own, "Direct3DCreate9")) : nullptr;
    const auto compile = hlsl ? reinterpret_cast<pD3DCompile>(GetProcAddress(hlsl, "D3DCompile")) : nullptr;
    if (!create || !compile) { printf("no Direct3D 9 here\n"); return false; }
    IDirect3D9* d3d = create(D3D_SDK_VERSION);
    HWND win = CreateWindowA("STATIC", "", WS_POPUP, 0, 0, 16, 16, nullptr, nullptr, nullptr, nullptr);
    D3DPRESENT_PARAMETERS pp{};
    pp.Windowed = TRUE; pp.SwapEffect = D3DSWAPEFFECT_DISCARD; pp.hDeviceWindow = win; pp.BackBufferWidth = pp.BackBufferHeight = 16; pp.BackBufferFormat = D3DFMT_X8R8G8B8;
    IDirect3DDevice9* dev = nullptr;
    if (!d3d || FAILED(d3d->CreateDevice(0, D3DDEVTYPE_HAL, win, D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &pp, &dev))) { printf("no Direct3D device\n"); return false; }
    const auto read = [&](const std::string& n, std::string& out) { out = Read(w.root + "/" + n); return !out.empty(); };
    bp::Plan p = bp::Make(lv, levelwalk::LoadElements(et, pt, read), !Partial());
    if (g_lightmap) printf("%d wall ends lit from the lightmap\n", bp::LightFeet(p, *g_lightmap, [&](uint32_t n, float x, float y) { return n < pages.size() && pages[n].w ? float(pages[n].At(std::clamp(int(x * float(pages[n].w)), 0, pages[n].w - 1), std::clamp(int(y * float(pages[n].h)), 0, pages[n].h - 1))) / 255.f : -1.f; }));
    // settings/environment_01.txt, its last lines; by day the mod's own (backdrop.cpp kDayTone).
    struct Light { float up[4], down[4], sun[4], high[4], low[4], glow1[4], glow2[4], yaw, pitch, fog[3]{}; };
    const Light night{ { .155f, .31f, .651f }, { .0725f, .0725f, .435f }, { .3864f, .3864f, .092f }, { .6f, .6f, 3.f }, { 0, 0, .1f }, { 2.6f, 2.5f, 4.2f, 512 }, { .6f, .5f, 2.3f, 4 }, 100, 40 },
        sunny{ { .297f, .342f, .405f }, { .18f, .207f, .153f }, { .64f, .576f, .435f }, { 2.2f, 3.6f, 4.4f }, { 2.6f, 3.4f, 3.4f }, { 2.4f, 2.2f, 1.6f, 512 }, { .8f, .7f, .5f, 4 }, 110, 46 };
    Light walk = night;
    if (hour) for (const auto& [key, value] : Theme(chapter, L"", level).lines) {
        float v[8]{}; int n = 0; std::istringstream in(value); while (n < 8 && in >> v[n]) ++n;
        const auto put = [&](float* o, int from, float by) { for (int k = 0; k < 3; ++k) o[k] = v[from + k] * by; };
        if (key == "AmbientLightColor 0") put(walk.up, 0, v[3]); else if (key == "AmbientLightColor 1") put(walk.down, 0, v[3]); else if (key == "DirectionalLightColor") put(walk.sun, 0, v[3]);
        else if (key == "DirectionalLightAngles") { walk.yaw = v[0]; walk.pitch = -v[1]; } else if (key == "SkyColors") { put(walk.high, 0, 1); put(walk.low, 3, 1); }
        else if (key == "SkySunColors") { put(walk.glow1, 0, 1); put(walk.glow2, 3, 1); } else if (key == "FogColor") put(walk.fog, 0, 1);
    }
    const Light& li = hour ? walk : day ? sunny : night;
    float sky[6] = { li.high[0], li.high[1], li.high[2], li.low[0], li.low[1], li.low[2] };
    bd::mist::Fog lf{ { 0, 0, 0 }, -15.f, 18.f };
    if (hour) for (int k = 0; k < 3; ++k) lf.colour[k] = li.fog[k];
    else if (day) { lf.colour[0] = .60f; lf.colour[1] = .75f; lf.colour[2] = .82f; }
    const bool dark = getenv("DARK") != nullptr;
    const bd::mist::Fog f = plain ? lf : bd::mist::Make(lf, sky, 2, true, p.routeLow, dark && !day);
    printf("mist %.3f %.3f %.3f from %.1f to %.1f, route %.1f\n", double(f.colour[0]), double(f.colour[1]), double(f.colour[2]), double(f.heightFrom), double(f.heightFrom + f.heightSpan), double(p.routeLow));
    const float fogTerms[4] = { -1.f / 39.f, 119.f / 39.f, -1.f / f.heightSpan, (f.heightFrom + f.heightSpan) / f.heightSpan };
    const float mist4[4] = { f.colour[0], f.colour[1], f.colour[2], 1 };
    Scene s;
    if (!plain) MakeScene(p, f, day, s);

    ID3DBlob *vb = nullptr, *pb = nullptr, *er = nullptr;
    if (FAILED(compile(kLit, strlen(kLit), nullptr, nullptr, nullptr, "vs", "vs_3_0", 0, 0, &vb, &er)) || FAILED(compile(kLit, strlen(kLit), nullptr, nullptr, nullptr, "ps", "ps_3_0", 0, 0, &pb, &er))) { printf("%s\n", er ? static_cast<char*>(er->GetBufferPointer()) : "?"); return false; }
    IDirect3DVertexShader9 *litV, *skyV, *sceneV; IDirect3DPixelShader9 *litP, *skyP, *solidP, *mistP, *groundP, *glowP;
    dev->CreateVertexShader(static_cast<DWORD*>(vb->GetBufferPointer()), &litV); dev->CreatePixelShader(static_cast<DWORD*>(pb->GetBufferPointer()), &litP);
    dev->CreateVertexShader(reinterpret_cast<const DWORD*>(backdropVertexBytecode), &skyV); dev->CreatePixelShader(reinterpret_cast<const DWORD*>(backdropPixelBytecode), &skyP);
    dev->CreateVertexShader(reinterpret_cast<const DWORD*>(sceneryVertexBytecode), &sceneV); dev->CreatePixelShader(reinterpret_cast<const DWORD*>(scenerySolidBytecode), &solidP);
    dev->CreatePixelShader(reinterpret_cast<const DWORD*>(sceneryMistBytecode), &mistP); dev->CreatePixelShader(reinterpret_cast<const DWORD*>(sceneryGroundBytecode), &groundP); dev->CreatePixelShader(reinterpret_cast<const DWORD*>(sceneryGlowBytecode), &glowP);
    IDirect3DVertexDeclaration9 *litD, *skyD, *sceneD;
    const D3DVERTEXELEMENT9 e1[] = { { 0, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0 }, { 0, 12, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_NORMAL, 0 }, { 0, 24, D3DDECLTYPE_FLOAT4, 0, D3DDECLUSAGE_TEXCOORD, 0 }, { 0, 40, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 1 }, D3DDECL_END() };
    const D3DVERTEXELEMENT9 e2[] = { { 0, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0 }, { 0, 12, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 0 }, { 0, 20, D3DDECLTYPE_D3DCOLOR, 0, D3DDECLUSAGE_COLOR, 0 }, D3DDECL_END() };
    const D3DVERTEXELEMENT9 e3[] = { { 0, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0 }, { 0, 12, D3DDECLTYPE_D3DCOLOR, 0, D3DDECLUSAGE_COLOR, 0 }, D3DDECL_END() };
    dev->CreateVertexDeclaration(e1, &litD); dev->CreateVertexDeclaration(e2, &skyD); dev->CreateVertexDeclaration(e3, &sceneD);

    // The level's triangles by picture, second picture and light page.
    std::map<std::tuple<const Tex*, const Tex*, const bake::Page*>, std::vector<LitCorner>> groups;
    for (const Tri& t : tris) {
        if (t.plain) continue;
        auto& g = groups[{ t.t, t.over, t.page }];
        for (int k = 0; k < 3; ++k) g.push_back({ { t.p[k].x, t.p[k].y, t.p[k].z }, { t.n[k].x, t.n[k].y, t.n[k].z }, { t.uv[k * 2], t.uv[k * 2 + 1], t.uv2[k * 2], t.uv2[k * 2 + 1] }, { t.luv[k * 2], t.luv[k * 2 + 1] } });
    }
    std::map<const void*, IDirect3DTexture9*> up;
    if (const auto hills = w.tex.find(bp::kHillPicture); hills != w.tex.end() && g_soft && !plain && !p.rosso) {   // as backdrop.cpp's PutSoft
        float light[16]{}, foot[3];
        for (int k = 0; k < 3; ++k) { light[k] = 1.67f * li.up[k]; light[12 + k] = 1.67f * li.down[k]; light[4 + k] = 1.67f * li.sun[k]; }
        bp::HillSnow(day ? bp::Colours(false, true) : bp::NightColours(f.colour), light, foot);
        std::string dds = Read(w.root + "/textures/" + bp::kHillPicture + ".dds");
        bp::SnowyFoot(dds, foot);
        up[&hills->second] = Upload(dev, Dds(dds));
        printf("snow on the hills' feet: %.2f %.2f %.2f\n", double(foot[0]), double(foot[1]), double(foot[2]));
    }
    for (auto& [k, g] : groups) for (const Tex* t : { std::get<0>(k), std::get<1>(k) }) if (t && !up.count(t)) up[t] = Upload(dev, *t);
    for (const auto& pg : pages) {
        IDirect3DTexture9* o = nullptr; D3DLOCKED_RECT l{};
        if (!pg.w || FAILED(dev->CreateTexture(UINT(pg.w), UINT(pg.h), 1, 0, D3DFMT_L8, D3DPOOL_MANAGED, &o, nullptr))) continue;
        o->LockRect(0, &l, nullptr, 0);
        for (int y = 0; y < pg.h; ++y) memcpy(static_cast<char*>(l.pBits) + y * l.Pitch, &pg.g[size_t(y) * pg.w], size_t(pg.w));
        o->UnlockRect(0); up[&pg] = o;
    }
    IDirect3DTexture9 *skyT = Upload(dev, Dds(Read(w.root + "/textures/sky_01_dm.dds"))), *cloud = nullptr;
    { int n = 0; std::vector<uint8_t> c = bd::CloudPixels(n); Tex t; t.w = t.h = n; t.px.resize(c.size()); for (size_t i = 0; i < c.size(); ++i) t.px[i] = 0xFF000000u | c[i] * 0x10101u; cloud = Upload(dev, t); }

    IDirect3DTexture9* pictures[5]{};
    for (int i = 3; i < 5; ++i) pictures[i] = Upload(dev, Dds(Read(w.root + (i == 3 ? "/textures/buildwalls_01_c.dds" : "/textures/wall_01_c.dds"))));
    for (int i = 0; i < 3; ++i) pictures[i] = Upload(dev, Dds(Read(w.root + "/textures/" + (i == 1 ? "rockwall_01_c" : i ? p.rosso ? "sp_e_giant_01_c" : "tree_giant_01_c" : p.rosso ? "grass_01_c" : "snow_01_c") + ".dds")));
    if (p.rosso) if (const Tex bark = Dds(Read(w.root + "/textures/sp_e_giant_01_c.dds")); bark.w < 2) pictures[2] = Upload(dev, Dds(Read(w.root + "/textures/tree_giant_01_c.dds")));   // as backdrop.cpp: Santa's bark where Rosso's own is not there
    IDirect3DSurface9 *ms = nullptr, *ds = nullptr, *flat = nullptr, *sys = nullptr;
    if (FAILED(dev->CreateRenderTarget(UINT(W), UINT(H), D3DFMT_X8R8G8B8, D3DMULTISAMPLE_4_SAMPLES, 0, FALSE, &ms, nullptr)) || FAILED(dev->CreateDepthStencilSurface(UINT(W), UINT(H), D3DFMT_D24S8, D3DMULTISAMPLE_4_SAMPLES, 0, TRUE, &ds, nullptr))) return false;
    dev->CreateRenderTarget(UINT(W), UINT(H), D3DFMT_X8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE, &flat, nullptr);
    dev->CreateOffscreenPlainSurface(UINT(W), UINT(H), D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM, &sys, nullptr);
    for (size_t i = 0; i < views.size(); ++i) {
        const View& v = views[i];
        const float r = 0.0174533f, cy = std::cos(v.yaw * r), sy = std::sin(v.yaw * r), cp = std::cos(v.pitch * r), sp = std::sin(v.pitch * r), foc = 1.8f, a = float(H) / W, zn = 0.3f, zf = 400.f;
        const V3 F{ sy * cp, sp, cy * cp }, R{ cy, 0, -sy }, U{ -sy * sp, cp, -cy * sp };
        const auto row = [&](const V3& d, float m) { return std::array<float, 4>{ d.x * m, d.y * m, d.z * m, -(d.x * v.x + d.y * v.y + d.z * v.z) * m }; };
        const auto X = row(R, foc * a), Y = row(U, foc), Wr = row(F, 1);
        std::array<float, 4> Z = row(F, zf / (zf - zn)); Z[3] -= zn * zf / (zf - zn);
        const float eye[4] = { v.x, v.y, v.z, 1 };
        dev->SetRenderTarget(0, ms); dev->SetDepthStencilSurface(ds);
        dev->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 1, 0);
        dev->BeginScene();
        for (DWORD k = 0; k < 3; ++k) { dev->SetSamplerState(k, D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC); dev->SetSamplerState(k, D3DSAMP_MAXANISOTROPY, 5); dev->SetSamplerState(k, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR); dev->SetSamplerState(k, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR); }
        dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE); dev->SetRenderState(D3DRS_ZENABLE, TRUE); dev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE); dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        dev->SetVertexShader(litV); dev->SetPixelShader(litP); dev->SetVertexDeclaration(litD);
        for (int k = 0; k < 4; ++k) dev->SetVertexShaderConstantF(UINT(k), (k == 0 ? X : k == 1 ? Y : k == 2 ? Z : Wr).data(), 1);
        dev->SetVertexShaderConstantF(4, eye, 1); dev->SetVertexShaderConstantF(5, fogTerms, 1);
        float toSun[4]{}; bp::ToSun(li.yaw * r, -li.pitch * r, toSun);
        dev->SetPixelShaderConstantF(0, li.up, 1); dev->SetPixelShaderConstantF(1, li.down, 1); dev->SetPixelShaderConstantF(2, li.sun, 1); dev->SetPixelShaderConstantF(3, toSun, 1); dev->SetPixelShaderConstantF(4, mist4, 1);
        float ownLight[16]{};   // as backdrop.cpp's OwnLight
        for (int k = 0; k < 3; ++k) { ownLight[k] = 2.f * li.up[k]; ownLight[12 + k] = 2.f * li.down[k]; ownLight[4 + k] = 2.f * li.sun[k]; ownLight[8 + k] = toSun[k]; }
        { float snow[3]; bp::HillSnow(day ? bp::Colours(false, true) : bp::NightColours(f.colour), ownLight, snow); ownLight[3] = snow[0]; ownLight[15] = snow[1]; ownLight[7] = snow[2]; }
        for (auto& [k, g] : groups) {
            const auto [t, o, pg] = k;
            const float has[4] = { o && o->w > 1 ? 1.f : 0.f, pg && up.count(pg) ? 1.f : 0.f, plain ? 0.f : 0.32f, 0 };
            dev->SetPixelShaderConstantF(5, has, 1);
            dev->SetTexture(0, t ? up[t] : nullptr); dev->SetTexture(1, o ? up[o] : nullptr); dev->SetTexture(2, has[1] > 0 ? up[pg] : nullptr);
            for (size_t at = 0; at < g.size(); at += 60000) dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, UINT(std::min<size_t>(60000, g.size() - at) / 3), &g[at], sizeof(LitCorner));
        }
        // The sky: the mod's ball, or (plain) nothing but black below and the game's ring above.
        {
            struct SkyCorner { float x, y, z, u, v; uint32_t c; };
            std::vector<SkyCorner> q;
            const uint32_t c = plain ? 0u : 0xFF000000u | uint32_t(bd::mist::Byte(f.colour[0])) << 16 | uint32_t(bd::mist::Byte(f.colour[1])) << 8 | uint32_t(bd::mist::Byte(f.colour[2]));
            const auto at = [&](int rr, int aa) { const float e = 1.5707963f - 3.1415927f * rr / 24, t = 6.2831853f * aa / 64; return SkyCorner{ std::cos(e) * std::sin(t), std::sin(e), -std::cos(e) * std::cos(t), .5f + 4.f * aa / 64, hour ? float(hour) : day ? (p.rosso ? 1.f : 2.f) : 0.f, c }; };
            for (int rr = 0; rr < 24; ++rr) for (int aa = 0; aa < 64; ++aa) { const SkyCorner k[4] = { at(rr, aa), at(rr + 1, aa), at(rr, aa + 1), at(rr + 1, aa + 1) }; for (int j : { 0, 1, 2, 2, 1, 3 }) q.push_back(k[j]); }
            const float toGlow[4] = { std::sin(62 * r), 0, std::cos(62 * r), 0 };
            const float daySun[4] = { .5f, .62f, .6f, 0 };
            dev->SetVertexShader(skyV); dev->SetPixelShader(skyP); dev->SetVertexDeclaration(skyD); dev->SetTexture(0, skyT);
            dev->SetVertexShaderConstantF(3, X.data(), 1); dev->SetVertexShaderConstantF(4, Y.data(), 1); dev->SetVertexShaderConstantF(6, Wr.data(), 1); dev->SetVertexShaderConstantF(7, eye, 1);
            dev->SetPixelShaderConstantF(0, day && !hour ? daySun : toGlow, 1); dev->SetPixelShaderConstantF(1, li.glow1, 1); dev->SetPixelShaderConstantF(2, li.glow2, 1); dev->SetPixelShaderConstantF(3, li.low, 1); dev->SetPixelShaderConstantF(4, li.high, 1);
            dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE); dev->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
            dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, UINT(q.size() / 3), q.data(), sizeof(SkyCorner));
        }
        if (!plain) DrawScene(dev, s, f, p, day, eye, X.data(), Y.data(), Z.data(), Wr.data(), fogTerms, mist4, cloud, sceneV, sceneD, solidP, mistP, groundP, glowP, pictures, hd, ownLight);
        dev->EndScene();
        dev->StretchRect(ms, nullptr, flat, nullptr, D3DTEXF_NONE);
        dev->GetRenderTargetData(flat, sys);
        D3DLOCKED_RECT l{};
        sys->LockRect(&l, nullptr, D3DLOCK_READONLY);
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const uint32_t c = reinterpret_cast<uint32_t*>(static_cast<char*>(l.pBits) + y * l.Pitch)[x]; uint8_t* o = &pic[i][(size_t(y) * W + x) * 3]; o[0] = uint8_t(c >> 16); o[1] = uint8_t(c >> 8); o[2] = uint8_t(c); }
        sys->UnlockRect();
    }
    return true;   // the process ends right after: Windows takes the device back
}
} // namespace real
