#include "overlay/overlay_renderer.hpp"
#include "rendering/santa_preview.hpp"
#include "rendering/portraits.hpp"
#include "rendering/banners.hpp"
#include "rendering/logos.hpp"
#include "menu/menu_files.hpp"
#include "overlay/game_skin.hpp"
#include "overlay/game_font.hpp"
#include "inika_bold.h"
#include "menu/native_menu.hpp"
#include "audio/audio_config.hpp"
#include "core/leaderboard_guard.hpp"
#include "core/plugin_main.hpp"
#include "core/version_text.hpp"
#include "diagnostics/logger.hpp"
#include "display/display_manager.hpp"
#include "gameplay/adventure.hpp"
#include "gameplay/bells.hpp"
#include "menu/front.hpp"
#include "rendering/portraits.hpp"
#include "menu/definitive_flow.hpp"
#include "gameplay/collectibles.hpp"
#include "overlay/garden_frame.hpp"
#include "gameplay/adventure_math.hpp"
#include "gameplay/fun.hpp"
#include "gameplay/hazards.hpp"
#include "gameplay/lock_on.hpp"
#include "gameplay/team.hpp"
#include "gameplay/pit_rescue.hpp"
#include "gameplay/gameplay_qol.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/travel.hpp"
#include "gameplay/modes.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/random_chapter.hpp"
#include "gameplay/ghost.hpp"
#include "game/game_api.hpp"
#include "rendering/world_camera.hpp"
#include "gameplay/mode_math.hpp"
#include "hooks/hook_manager.hpp"
#include "input/input_manager.hpp"
#include "performance/frame_limiter.hpp"
#include "rendering/render_manager.hpp"

#include "night/night.hpp"
#include "shooter/shooter.hpp"
#include "shooter/viewmodel.hpp"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <iterator>
#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

namespace scit::overlay {

// ============================================================================
// Row model
// ============================================================================

enum class RowKind { Section, Toggle, Choice, Action, Info };

struct UiRow {
    RowKind kind = RowKind::Info;
    std::string label;
    std::string value;          // Choice / Info / Action caption
    bool on = false;            // Toggle state
    bool at_min = false;        // Choice: dim the left arrow
    bool at_max = false;        // Choice: dim the right arrow
    bool dimmed = false;        // parent feature switched off
    const char* help = "";
    const char* tag = nullptr;  // small chip after the label
    bool tag_inactive = false;  // grey "not active yet" style vs blue "restart" style
    D3DCOLOR value_color = 0;   // Info rows: custom value colour (0 = default)
    std::function<void(int)> change; // -1 / +1 step, 0 = activate

    bool Selectable() const { return kind == RowKind::Toggle || kind == RowKind::Choice || kind == RowKind::Action; }
};

namespace {

constexpr DWORD kFvf = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;

// ---- palette -------------------------------------------------------------
constexpr D3DCOLOR Argb(int a, int r, int g, int b) { return D3DCOLOR_ARGB(a, r, g, b); }

constexpr D3DCOLOR kPanelTop = Argb(255, 24, 31, 46);
constexpr D3DCOLOR kPanelBot = Argb(255, 15, 20, 31);
constexpr D3DCOLOR kHeaderTop = Argb(255, 182, 36, 44);
constexpr D3DCOLOR kHeaderBot = Argb(255, 124, 20, 28);
constexpr D3DCOLOR kSidebar = Argb(255, 18, 24, 36);
constexpr D3DCOLOR kGold = Argb(255, 236, 190, 96);
constexpr D3DCOLOR kText = Argb(255, 241, 244, 249);
constexpr D3DCOLOR kTextMuted = Argb(255, 152, 165, 186);
constexpr D3DCOLOR kTextDim = Argb(255, 102, 113, 132);
constexpr D3DCOLOR kRowSel = Argb(255, 38, 51, 73);
constexpr D3DCOLOR kRowHover = Argb(255, 29, 39, 57);
constexpr D3DCOLOR kToggleOn = Argb(255, 66, 176, 112);
constexpr D3DCOLOR kToggleOff = Argb(255, 62, 72, 90);
constexpr D3DCOLOR kGreen = Argb(255, 124, 222, 152);
constexpr D3DCOLOR kAmber = Argb(255, 247, 192, 92);
constexpr D3DCOLOR kRed = Argb(255, 242, 112, 112);
constexpr D3DCOLOR kCard = Argb(255, 23, 31, 46);
constexpr D3DCOLOR kTagRestartBg = Argb(255, 46, 86, 140);
constexpr D3DCOLOR kTagInactiveBg = Argb(255, 58, 64, 78);

D3DCOLOR WithAlpha(D3DCOLOR c, float mul) {
    const float a = static_cast<float>((c >> 24) & 0xFF) * std::clamp(mul, 0.0f, 1.0f);
    return (static_cast<DWORD>(a + 0.5f) << 24) | (c & 0x00FFFFFFu);
}

D3DCOLOR Lerp(D3DCOLOR a, D3DCOLOR b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    auto ch = [&](int shift) {
        const float x = static_cast<float>((a >> shift) & 0xFF);
        const float y = static_cast<float>((b >> shift) & 0xFF);
        return static_cast<DWORD>(x + (y - x) * t + 0.5f) << shift;
    };
    return ch(24) | ch(16) | ch(8) | ch(0);
}

// ---- utf-8 ---------------------------------------------------------------
uint32_t NextCodepoint(std::string_view s, size_t& i) {
    const auto c = static_cast<unsigned char>(s[i++]);
    if (c < 0x80) return c;
    int extra = 0;
    uint32_t cp = 0;
    if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }
    else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }
    else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; extra = 3; }
    else return '?';
    while (extra-- > 0 && i < s.size()) {
        cp = (cp << 6) | (static_cast<unsigned char>(s[i++]) & 0x3F);
    }
    return cp;
}

// Symbols used by the UI beyond plain ASCII.
constexpr uint32_t kExtraCodepoints[] = {
    0x2190, 0x2191, 0x2192, 0x2193, // arrows
    0x2022, 0x00B7,                 // bullet, middle dot
    0x2039, 0x203A,                 // single angle quotes (stepper chevrons)
    0x00B0, 0x00D7, 0x2026,         // degree, multiply, ellipsis
    0x2013, 0x2014,                 // dashes
};

// ---- option stepping helpers --------------------------------------------
template <class T>
int NearestIndex(const T* opts, size_t n, T v) {
    int best = 0;
    double bestD = 1e30;
    for (size_t i = 0; i < n; ++i) {
        const double d = std::fabs(static_cast<double>(opts[i]) - static_cast<double>(v));
        if (d < bestD) { bestD = d; best = static_cast<int>(i); }
    }
    return best;
}

// dir -1/+1 clamps at the ends; dir 0 (Enter / click) wraps around.
template <class T>
void StepOption(T& v, const T* opts, size_t n, int dir) {
    int i = NearestIndex(opts, n, v);
    if (dir == 0) i = (i + 1) % static_cast<int>(n);
    else i = std::clamp(i + dir, 0, static_cast<int>(n) - 1);
    v = opts[i];
}

template <class T>
void FillLimits(UiRow& row, const T* opts, size_t n, T v) {
    const int i = NearestIndex(opts, n, v);
    row.at_min = (i == 0);
    row.at_max = (i == static_cast<int>(n) - 1);
}

std::string Fmt(const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return buf;
}

const char* kTabNames[] = {
    "Overview", "Display", "Graphics", "Performance", "Camera",
    "Controls", "Gameplay", "Audio", "Diagnostics",
};

const char* kTabBlurbs[] = {
    "How the mod is running, and how this menu behaves.",
    "Window mode, sync and monitor. Applied when the game next resets its display.",
    "Image-quality options layered on the original renderer.",
    "Frame-rate cap and on-screen performance readouts.",
    "Field of view and widescreen handling. Changes are live.",
    "Controller and mouse tuning. Changes are live.",
    "Practice tools and movement assists.",
    "Per-channel volume control.",
    "Hook status and a report you can attach to bug reports.",
};

constexpr const char* kTagRestart = "Restart";
constexpr const char* kTagSoon = "Not active yet";

} // namespace

const Glyph* FontData::Find(uint32_t cp) const {
    if (cp >= 32 && cp < 128) {
        const Glyph& g = ascii[cp - 32];
        return g.valid ? &g : nullptr;
    }
    for (const auto& [code, g] : extra) {
        if (code == cp) return &g;
    }
    return nullptr;
}

// ============================================================================
// Lifetime
// ============================================================================

OverlayRenderer& OverlayRenderer::Instance() {
    static OverlayRenderer inst;
    return inst;
}

// v17: every frame, also when there is nothing to draw: the game's menu art is loaded and on the graphics card
// long before the gift finder first shows (it used to start loading on the first draw, and the finder showed
// its plain fallback look until it was there).
void OverlayRenderer::Preload(IDirect3DDevice9* device) {
    if (!device || skin_tex_ || skin_upload_failed_) return;
    StartSkin();
    EnsureSkin(device);
}

// The game's art is still on its way: draw nothing instead of the fallback look (that one is for a failed load).
bool OverlayRenderer::SkinPending() const { return !skin_tex_ && !skin_upload_failed_ && !skin::Failed(); }

void OverlayRenderer::StartSkin() {
    static bool started = false;
    if (started) return;
    started = true;
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const std::wstring dir = exe;
    const size_t sl = dir.find_last_of(L"\\/");
    skin::StartLoad(sl == std::wstring::npos ? L"." : dir.substr(0, sl));
}

void OverlayRenderer::Initialize(IDirect3DDevice9* device) {
    if (!device) return;
    StartSkin();
    if (!state_block_) {
        device->CreateStateBlock(D3DSBT_ALL, &state_block_);
    }
}

void OverlayRenderer::OnDeviceLost() {
    if (state_block_) {
        state_block_->Release();
        state_block_ = nullptr;
    }
}

void OverlayRenderer::OnDeviceReset(IDirect3DDevice9* device) {
    Initialize(device);
}

void OverlayRenderer::Shutdown() {
    OnDeviceLost();
    ReleaseAtlas();
    if (skin_tex_) {
        skin_tex_->Release();
        skin_tex_ = nullptr;
    }
    if (font_tex_) {
        font_tex_->Release();
        font_tex_ = nullptr;
    }
    if(preview_tex_){preview_tex_->Release();preview_tex_=nullptr;}
    clean_.Release();
    garden::Release();
    rendering::portraits::Release();
    if (hud_tex_) {
        hud_tex_->Release();
        hud_tex_ = nullptr;
    }
}

void OverlayRenderer::ReleaseAtlas() {
    if (atlas_) {
        atlas_->Release();
        atlas_ = nullptr;
    }
    atlas_scale_ = 0.0f;
}

double OverlayRenderer::Now() const {
    static LARGE_INTEGER freq{};
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    LARGE_INTEGER t{};
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / static_cast<double>(freq.QuadPart);
}

float OverlayRenderer::S(float units) const {
    return std::round(units * scale_);
}

// ============================================================================
// Atlas: fonts, shapes and cursor baked into one texture
// ============================================================================

namespace {

struct Packer {
    int size;
    int x = 1, y = 1, row_h = 0;
    explicit Packer(int s) : size(s) {}
    bool Place(int w, int h, int& ox, int& oy) {
        if (x + w + 1 > size) {
            x = 1;
            y += row_h + 1;
            row_h = 0;
        }
        if (y + h + 1 > size || w + 2 > size) return false;
        ox = x;
        oy = y;
        x += w + 1;
        row_h = std::max(row_h, h);
        return true;
    }
};

struct FontSpec {
    float units;
    int weight;
    const wchar_t* face;
};
constexpr FontSpec kFontSpecs[] = {
    {23.0f, FW_BOLD, L"Segoe UI"},     // Title
    {18.0f, FW_SEMIBOLD, L"Segoe UI"}, // Heading
    {15.0f, FW_NORMAL, L"Segoe UI"},   // Body
    {12.5f, FW_NORMAL, L"Segoe UI"},   // Small
    {27.0f, FW_BOLD, L"Inika"},        // GameTitle
    {19.0f, FW_BOLD, L"Inika"},        // GameBody
    {14.0f, FW_BOLD, L"Inika"},        // GameSmall
};
static_assert(sizeof(kFontSpecs) / sizeof(kFontSpecs[0]) == static_cast<size_t>(FontId::Count));

// Inika Bold, registered privately for this process (GDI then finds it by name).
void RegisterGameFont() {
    static bool done = false;
    if (done) return;
    done = true;
    DWORD n = 0;
    if (!AddFontMemResourceEx(const_cast<unsigned char*>(kInikaBold), static_cast<DWORD>(sizeof kInikaBold), nullptr, &n)) {
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Warn, "overlay", "could not register the Inika font; Segoe UI is used");
    }
}

struct PendingGlyph {
    int font;
    uint32_t cp;
    ABC abc;
    int x, y, w, h;
};

} // namespace

bool OverlayRenderer::BuildAtlas(IDirect3DDevice9* device, float scale) {
    ReleaseAtlas();

    HDC hdc = CreateCompatibleDC(nullptr);
    if (!hdc) return false;
    RegisterGameFont();

    HFONT fonts[static_cast<int>(FontId::Count)]{};
    std::vector<uint32_t> cps;
    for (uint32_t c = 32; c < 127; ++c) cps.push_back(c);
    for (uint32_t c : kExtraCodepoints) cps.push_back(c);

    std::vector<PendingGlyph> glyphs;
    for (int f = 0; f < static_cast<int>(FontId::Count); ++f) {
        const int px = std::max(8, static_cast<int>(std::lround(kFontSpecs[f].units * scale)));
        fonts[f] = CreateFontW(-px, 0, 0, 0, kFontSpecs[f].weight, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                               ANTIALIASED_QUALITY, VARIABLE_PITCH | FF_SWISS, kFontSpecs[f].face);
        SelectObject(hdc, fonts[f]);
        TEXTMETRICW tm{};
        GetTextMetricsW(hdc, &tm);
        fonts_[f] = FontData{};
        fonts_[f].height = tm.tmHeight;
        fonts_[f].ascent = tm.tmAscent;
        for (uint32_t cp : cps) {
            const wchar_t wc = static_cast<wchar_t>(cp);
            WORD gi = 0;
            if (cp > 127 && (GetGlyphIndicesW(hdc, &wc, 1, &gi, GGI_MARK_NONEXISTING_GLYPHS) == GDI_ERROR || gi == 0xFFFF)) {
                continue; // font lacks this symbol; Text() falls back to '?'
            }
            ABC abc{};
            if (!GetCharABCWidthsW(hdc, cp, cp, &abc)) {
                SIZE sz{};
                GetTextExtentPoint32W(hdc, &wc, 1, &sz);
                abc.abcA = 0;
                abc.abcB = static_cast<UINT>(sz.cx);
                abc.abcC = 0;
            }
            glyphs.push_back({f, cp, abc, 0, 0, static_cast<int>(abc.abcB) + 2, tm.tmHeight});
        }
    }

    // Shape regions
    const int discSize = 128;
    const int cursorNative = std::max(16, GetSystemMetrics(SM_CXCURSOR));
    const int cursorSize = static_cast<int>(std::lround(cursorNative * std::max(1.0f, scale / 1.5f)));

    int size = 0;
    int whiteX = 0, whiteY = 0, discX = 0, discY = 0, softX = 0, softY = 0, curX = 0, curY = 0;
    for (int trySize : {512, 1024, 2048, 4096}) {
        Packer pk(trySize);
        bool ok = pk.Place(8, 8, whiteX, whiteY) &&
                  pk.Place(discSize + 4, discSize + 4, discX, discY) &&
                  pk.Place(discSize + 4, discSize + 4, softX, softY) &&
                  pk.Place(cursorSize, cursorSize, curX, curY);
        for (auto& g : glyphs) {
            if (!ok) break;
            ok = pk.Place(g.w, g.h, g.x, g.y);
        }
        if (ok) {
            size = trySize;
            break;
        }
    }
    if (size == 0) {
        for (HFONT f : fonts) if (f) DeleteObject(f);
        DeleteDC(hdc);
        return false;
    }

    // Rasterise text with GDI (white on black, greyscale AA)
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = size;
    bmi.bmiHeader.biHeight = -size;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    uint32_t* gdiPx = nullptr;
    HBITMAP bmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, reinterpret_cast<void**>(&gdiPx), nullptr, 0);
    if (!bmp || !gdiPx) {
        if (bmp) DeleteObject(bmp);
        for (HFONT f : fonts) if (f) DeleteObject(f);
        DeleteDC(hdc);
        return false;
    }
    HGDIOBJ oldBmp = SelectObject(hdc, bmp);
    std::memset(gdiPx, 0, static_cast<size_t>(size) * size * 4);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    SetTextAlign(hdc, TA_LEFT | TA_TOP | TA_NOUPDATECP);
    int curFont = -1;
    for (const auto& g : glyphs) {
        if (g.font != curFont) {
            SelectObject(hdc, fonts[g.font]);
            curFont = g.font;
        }
        const wchar_t wc = static_cast<wchar_t>(g.cp);
        RECT clip{g.x, g.y, g.x + g.w, g.y + g.h};
        ExtTextOutW(hdc, g.x + 1 - g.abc.abcA, g.y, ETO_CLIPPED, &clip, &wc, 1, nullptr);
    }
    GdiFlush();

    std::vector<uint32_t> out(static_cast<size_t>(size) * size, 0u);
    for (size_t i = 0; i < out.size(); ++i) {
        const uint32_t p = gdiPx[i];
        const uint32_t cov = std::max({p & 0xFFu, (p >> 8) & 0xFFu, (p >> 16) & 0xFFu});
        if (cov) {
            // Slight gamma lift: GDI greyscale coverage reads thin on dark backgrounds.
            const auto a = static_cast<uint32_t>(std::lround(std::pow(cov / 255.0, 0.82) * 255.0));
            out[i] = (a << 24) | 0x00FFFFFFu;
        }
    }
    auto put = [&](int x, int y, uint32_t argb) { out[static_cast<size_t>(y) * size + x] = argb; };

    // White texel block
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x) put(whiteX + x, whiteY + y, 0xFFFFFFFFu);

    // Anti-aliased disc and soft (shadow) disc, radius 64, inside a 2px clear border
    const float rad = discSize * 0.5f;
    for (int y = 0; y < discSize + 4; ++y) {
        for (int x = 0; x < discSize + 4; ++x) {
            const float dx = (static_cast<float>(x) + 0.5f) - (rad + 2.0f);
            const float dy = (static_cast<float>(y) + 0.5f) - (rad + 2.0f);
            const float d = std::sqrt(dx * dx + dy * dy);
            const float hard = std::clamp(rad - d + 0.5f, 0.0f, 1.0f);
            float t = std::clamp(1.0f - d / rad, 0.0f, 1.0f);
            const float soft = t * t * (3.0f - 2.0f * t);
            put(discX + x, discY + y, (static_cast<uint32_t>(hard * 255.0f + 0.5f) << 24) | 0x00FFFFFFu);
            put(softX + x, softY + y, (static_cast<uint32_t>(soft * 255.0f + 0.5f) << 24) | 0x00FFFFFFu);
        }
    }

    // System arrow cursor, rendered on black and on white to recover its alpha.
    cursor_hot_x_ = cursor_hot_y_ = 0.0f;
    if (HCURSOR cur = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512) /* IDC_ARROW */)) {
        BITMAPINFO cbi = bmi;
        cbi.bmiHeader.biWidth = cursorSize;
        cbi.bmiHeader.biHeight = -cursorSize;
        uint32_t* cpx = nullptr;
        HDC cdc = CreateCompatibleDC(hdc);
        HBITMAP cbmp = CreateDIBSection(cdc, &cbi, DIB_RGB_COLORS, reinterpret_cast<void**>(&cpx), nullptr, 0);
        if (cdc && cbmp && cpx) {
            HGDIOBJ old = SelectObject(cdc, cbmp);
            const size_t n = static_cast<size_t>(cursorSize) * cursorSize;
            std::vector<uint32_t> onBlack(n), onWhite(n);
            std::memset(cpx, 0x00, n * 4);
            DrawIconEx(cdc, 0, 0, cur, cursorSize, cursorSize, 0, nullptr, DI_NORMAL);
            GdiFlush();
            std::memcpy(onBlack.data(), cpx, n * 4);
            std::memset(cpx, 0xFF, n * 4);
            DrawIconEx(cdc, 0, 0, cur, cursorSize, cursorSize, 0, nullptr, DI_NORMAL);
            GdiFlush();
            std::memcpy(onWhite.data(), cpx, n * 4);
            SelectObject(cdc, old);
            for (int y = 0; y < cursorSize; ++y) {
                for (int x = 0; x < cursorSize; ++x) {
                    const size_t i = static_cast<size_t>(y) * cursorSize + x;
                    uint32_t argb = 0;
                    int a = 0;
                    for (int sh = 0; sh <= 16; sh += 8) {
                        a += 255 - (static_cast<int>((onWhite[i] >> sh) & 0xFF) - static_cast<int>((onBlack[i] >> sh) & 0xFF));
                    }
                    a = std::clamp(a / 3, 0, 255);
                    if (a > 0) {
                        argb = static_cast<uint32_t>(a) << 24;
                        for (int sh = 0; sh <= 16; sh += 8) {
                            const int c = std::min(255, static_cast<int>((onBlack[i] >> sh) & 0xFF) * 255 / a);
                            argb |= static_cast<uint32_t>(c) << sh;
                        }
                    }
                    put(curX + x, curY + y, argb);
                }
            }
            ICONINFO ii{};
            if (GetIconInfo(cur, &ii)) {
                cursor_hot_x_ = static_cast<float>(ii.xHotspot) * cursorSize / cursorNative;
                cursor_hot_y_ = static_cast<float>(ii.yHotspot) * cursorSize / cursorNative;
                if (ii.hbmMask) DeleteObject(ii.hbmMask);
                if (ii.hbmColor) DeleteObject(ii.hbmColor);
            }
        }
        if (cbmp) DeleteObject(cbmp);
        if (cdc) DeleteDC(cdc);
    }

    SelectObject(hdc, oldBmp);
    DeleteObject(bmp);
    for (HFONT f : fonts) if (f) DeleteObject(f);
    DeleteDC(hdc);

    // Upload
    if (FAILED(device->CreateTexture(size, size, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &atlas_, nullptr)) || !atlas_) {
        atlas_ = nullptr;
        return false;
    }
    D3DLOCKED_RECT lr{};
    if (FAILED(atlas_->LockRect(0, &lr, nullptr, 0))) {
        ReleaseAtlas();
        return false;
    }
    for (int y = 0; y < size; ++y) {
        std::memcpy(static_cast<uint8_t*>(lr.pBits) + static_cast<size_t>(y) * lr.Pitch,
                    out.data() + static_cast<size_t>(y) * size, static_cast<size_t>(size) * 4);
    }
    atlas_->UnlockRect(0);

    const float inv = 1.0f / static_cast<float>(size);
    auto region = [&](int x, int y, int w, int h) {
        AtlasRegion r;
        r.u0 = x * inv;
        r.v0 = y * inv;
        r.u1 = (x + w) * inv;
        r.v1 = (y + h) * inv;
        r.w = static_cast<float>(w);
        r.h = static_cast<float>(h);
        return r;
    };
    white_ = region(whiteX + 2, whiteY + 2, 4, 4);
    disc_ = region(discX + 2, discY + 2, discSize, discSize);
    soft_ = region(softX + 2, softY + 2, discSize, discSize);
    cursor_ = region(curX, curY, cursorSize, cursorSize);

    for (const auto& g : glyphs) {
        Glyph gl;
        const AtlasRegion r = region(g.x, g.y, g.w, g.h);
        gl.u0 = r.u0; gl.v0 = r.v0; gl.u1 = r.u1; gl.v1 = r.v1;
        gl.w = static_cast<float>(g.w);
        gl.h = static_cast<float>(g.h);
        gl.xoff = static_cast<float>(g.abc.abcA) - 1.0f;
        gl.advance = static_cast<float>(g.abc.abcA + static_cast<int>(g.abc.abcB) + g.abc.abcC);
        gl.valid = true;
        auto& fd = fonts_[g.font];
        if (g.cp >= 32 && g.cp < 128) fd.ascii[g.cp - 32] = gl;
        else fd.extra.emplace_back(g.cp, gl);
    }

    atlas_size_ = size;
    atlas_scale_ = scale;
    diagnostics::Logger::Instance().Log(
        diagnostics::LogLevel::Info, "overlay", "UI atlas built: %dx%d, scale %.2f, %zu glyphs",
        size, size, static_cast<double>(scale), glyphs.size());
    return true;
}

// ============================================================================
// Batched drawing
// ============================================================================

void OverlayRenderer::UseTex(IDirect3DTexture9* tex) {
    if (tex == cur_tex_) return;
    if (!segs_.empty() && segs_.back().first == verts_.size()) segs_.back().second = tex;
    else segs_.emplace_back(verts_.size(), tex);
    cur_tex_ = tex;
}

void OverlayRenderer::Quad(float x0, float y0, float x1, float y1,
                           float u0, float v0, float u1, float v1,
                           D3DCOLOR top, D3DCOLOR bottom) {
    UseTex(atlas_);
    QuadRaw(x0, y0, x1, y1, u0, v0, u1, v1, top, bottom);
}

void OverlayRenderer::QuadRaw(float x0, float y0, float x1, float y1,
                              float u0, float v0, float u1, float v1,
                              D3DCOLOR top, D3DCOLOR bottom) {
    if (x1 <= x0 || y1 <= y0) return;
    if (alpha_mul_ < 0.999f) {
        top = WithAlpha(top, alpha_mul_);
        bottom = WithAlpha(bottom, alpha_mul_);
    }
    // -0.5: D3D9 pixel centres sit on integer coordinates. Without the shift,
    // every texel lands between pixels and text/edges go blurry or shimmer.
    x0 -= 0.5f; y0 -= 0.5f; x1 -= 0.5f; y1 -= 0.5f;
    const Vertex a{x0, y0, 0.0f, 1.0f, top, u0, v0};
    const Vertex b{x1, y0, 0.0f, 1.0f, top, u1, v0};
    const Vertex c{x0, y1, 0.0f, 1.0f, bottom, u0, v1};
    const Vertex d{x1, y1, 0.0f, 1.0f, bottom, u1, v1};
    verts_.push_back(a); verts_.push_back(b); verts_.push_back(c);
    verts_.push_back(c); verts_.push_back(b); verts_.push_back(d);
}

void OverlayRenderer::Rect(float x, float y, float w, float h, D3DCOLOR c) {
    RectV(x, y, w, h, c, c);
}

void OverlayRenderer::RectV(float x, float y, float w, float h, D3DCOLOR top, D3DCOLOR bottom) {
    const float u = (white_.u0 + white_.u1) * 0.5f;
    const float v = (white_.v0 + white_.v1) * 0.5f;
    Quad(x, y, x + w, y + h, u, v, u, v, top, bottom);
}

// Nine-slice of a disc region: corners use the disc quarters, edges and the
// centre stretch the disc's middle row/column. Gives AA rounded rectangles,
// pills and (with the soft disc) drop shadows from a single texture.
void OverlayRenderer::NineSlice(const AtlasRegion& reg, float x, float y, float w, float h, float r,
                                D3DCOLOR top, D3DCOLOR bottom) {
    if (w <= 0 || h <= 0) return;
    r = std::max(0.0f, std::min({r, w * 0.5f, h * 0.5f}));
    const float xs[4] = {x, x + r, x + w - r, x + w};
    const float ys[4] = {y, y + r, y + h - r, y + h};
    const float um = (reg.u0 + reg.u1) * 0.5f;
    const float vm = (reg.v0 + reg.v1) * 0.5f;
    const float us[4] = {reg.u0, um, um, reg.u1};
    const float vs[4] = {reg.v0, vm, vm, reg.v1};
    D3DCOLOR cs[4];
    for (int i = 0; i < 4; ++i) cs[i] = Lerp(top, bottom, (ys[i] - y) / h);
    for (int j = 0; j < 3; ++j) {
        for (int i = 0; i < 3; ++i) {
            Quad(xs[i], ys[j], xs[i + 1], ys[j + 1], us[i], vs[j], us[i + 1], vs[j + 1], cs[j], cs[j + 1]);
        }
    }
}

void OverlayRenderer::RoundRect(float x, float y, float w, float h, float r, D3DCOLOR top, D3DCOLOR bottom) {
    NineSlice(disc_, x, y, w, h, r, top, bottom);
}

void OverlayRenderer::Shadow(float x, float y, float w, float h, float r, float blur, uint8_t alpha) {
    const D3DCOLOR c = Argb(alpha, 0, 0, 0);
    NineSlice(soft_, x - blur, y - blur * 0.5f, w + blur * 2.0f, h + blur * 2.0f,
              r + blur, c, c);
}

void OverlayRenderer::Circle(float cx, float cy, float radius, D3DCOLOR c) {
    Quad(cx - radius, cy - radius, cx + radius, cy + radius, disc_.u0, disc_.v0, disc_.u1, disc_.v1, c, c);
}

void OverlayRenderer::Tri(float x0, float y0, float x1, float y1, float x2, float y2, D3DCOLOR c) {
    UseTex(atlas_);
    if (alpha_mul_ < 0.999f) c = WithAlpha(c, alpha_mul_);
    const float u = (white_.u0 + white_.u1) * 0.5f;
    const float v = (white_.v0 + white_.v1) * 0.5f;
    verts_.push_back(Vertex{x0 - 0.5f, y0 - 0.5f, 0.0f, 1.0f, c, u, v});
    verts_.push_back(Vertex{x1 - 0.5f, y1 - 0.5f, 0.0f, 1.0f, c, u, v});
    verts_.push_back(Vertex{x2 - 0.5f, y2 - 0.5f, 0.0f, 1.0f, c, u, v});
}

// ---- Christmas pieces ------------------------------------------------------------------------------------
namespace {
constexpr D3DCOLOR kXmasRed = Argb(255, 196, 32, 44);
constexpr D3DCOLOR kXmasRedDark = Argb(255, 120, 14, 24);
constexpr D3DCOLOR kXmasGreen = Argb(255, 22, 104, 58);
constexpr D3DCOLOR kXmasGreenDark = Argb(255, 10, 52, 30);
constexpr D3DCOLOR kSnow = Argb(255, 250, 250, 255);
constexpr float kTau = 6.2831853f;
} // namespace

// A ring of alternating red / white stripes (candy cane), turning slowly.
void OverlayRenderer::CandyRing(float cx, float cy, float r0, float r1, int segments, float phase) {
    for (int i = 0; i < segments; ++i) {
        const float a0 = phase + kTau * float(i) / float(segments), a1 = phase + kTau * float(i + 1) / float(segments);
        const D3DCOLOR c = (i & 1) ? kSnow : kXmasRed;
        const float x00 = cx + std::cos(a0) * r0, y00 = cy + std::sin(a0) * r0, x01 = cx + std::cos(a0) * r1, y01 = cy + std::sin(a0) * r1;
        const float x10 = cx + std::cos(a1) * r0, y10 = cy + std::sin(a1) * r0, x11 = cx + std::cos(a1) * r1, y11 = cy + std::sin(a1) * r1;
        Tri(x00, y00, x01, y01, x11, y11, c);
        Tri(x00, y00, x11, y11, x10, y10, c);
    }
}

// A wrapped present: red box, gold ribbon and bow. (x, y) = top left of the box, size = box width.
void OverlayRenderer::GiftIcon(float x, float y, float size, D3DCOLOR box, D3DCOLOR ribbon) {
    const float bowH = size * 0.28f;
    const float by = y + bowH;
    RoundRect(x, by, size, size * 0.78f, size * 0.12f, box);
    Rect(x, by + size * 0.18f, size, size * 0.13f, ribbon);                        // lid line
    Rect(x + size * 0.43f, by, size * 0.14f, size * 0.78f, ribbon);               // ribbon down
    const float cx = x + size * 0.5f;
    Tri(cx, by, cx - size * 0.36f, y, cx - size * 0.30f, by, ribbon);             // bow loops
    Tri(cx, by, cx + size * 0.36f, y, cx + size * 0.30f, by, ribbon);
}

// Gift finder: a candy-cane badge at the top centre with a gold arrow toward the present (up = ahead on
// screen), then a red pill with the distance, ABOVE / BELOW, and whether it is a hidden one.
void OverlayRenderer::DrawGiftFinder(float W) {
    const auto v = gameplay::moves::Finder();
    if (!v.visible || SkinPending()) return;
    if (skin_tex_) {
        DrawGiftFinderSkin(W);
        return;
    }
    alpha_mul_ = std::clamp(v.fade, 0.0f, 1.0f);
    const float top = S(16);
    const float t = static_cast<float>(Now());
    if (v.none_left) {
        const char* msg = "ALL PRESENTS FOUND!";
        const float ic = S(18);
        const float w = S(16) + ic + S(10) + Measure(FontId::Body, msg) + S(16), h = S(36);
        const float x = std::round((W - w) * 0.5f);
        Shadow(x, top, w, h, S(12), S(6), 70);
        RoundRect(x - S(2), top - S(2), w + S(4), h + S(4), S(14), kGold);
        RoundRect(x, top, w, h, S(12), kXmasRed, kXmasRedDark);
        GiftIcon(x + S(16), top + (h - ic * 1.06f) * 0.5f, ic, kXmasGreen, kGold);
        Text(FontId::Body, x + S(16) + ic + S(10), top + (h - FontH(FontId::Body)) * 0.5f, msg, kSnow);
        alpha_mul_ = 1.0f;
        return;
    }
    const float rad = S(30);
    const float cx = std::round(W * 0.5f), cy = top + rad + S(6);
    Circle(cx, cy + S(3), rad + S(10), Argb(80, 0, 0, 0));
    CandyRing(cx, cy, rad, rad + S(7), 20, t * 0.6f);
    Circle(cx, cy, rad + S(0.5f), kGold);
    Circle(cx, cy, rad - S(2), kXmasGreenDark);
    Circle(cx, cy - S(3), rad - S(8), Argb(70, 60, 160, 90));   // a soft highlight
    // Arrow: dark outline, then gold.
    const float a = v.angle_deg * 0.017453292f;
    const float sx = std::sin(a), sy = -std::cos(a);
    const float px = -sy, py = sx;
    auto arrow = [&](float grow, D3DCOLOR col) {
        const float tip = rad * 0.74f + grow, back = rad * 0.52f + grow * 0.6f, wing = rad * 0.44f + grow, neck = rad * 0.04f;
        const float tw = rad * 0.16f + grow * 0.6f;
        Tri(cx + sx * tip, cy + sy * tip, cx + sx * neck + px * wing, cy + sy * neck + py * wing,
            cx + sx * neck - px * wing, cy + sy * neck - py * wing, col);
        Tri(cx + sx * neck + px * tw, cy + sy * neck + py * tw, cx - sx * back + px * tw, cy - sy * back + py * tw,
            cx - sx * back - px * tw, cy - sy * back - py * tw, col);
        Tri(cx + sx * neck + px * tw, cy + sy * neck + py * tw, cx - sx * back - px * tw, cy - sy * back - py * tw,
            cx + sx * neck - px * tw, cy + sy * neck - py * tw, col);
    };
    arrow(S(2.5f), kXmasRedDark);
    arrow(0.f, kGold);

    // Distance pill.
    std::string txt = Fmt("%.0f m", static_cast<double>(v.distance));
    if (v.height > 2.5f) txt += "  ABOVE";
    else if (v.height < -2.5f) txt += "  BELOW";
    const float ic = S(16);
    const float pw = S(12) + ic + S(8) + Measure(FontId::Body, txt) + S(14), ph = S(28);
    const float px0 = std::round(cx - pw * 0.5f), py0 = cy + rad + S(12);
    Shadow(px0, py0, pw, ph, S(10), S(5), 60);
    RoundRect(px0 - S(2), py0 - S(2), pw + S(4), ph + S(4), S(12), kGold);
    RoundRect(px0, py0, pw, ph, S(10), kXmasRed, kXmasRedDark);
    GiftIcon(px0 + S(12), py0 + (ph - ic * 1.06f) * 0.5f, ic, kXmasGreen, kGold);
    Text(FontId::Body, px0 + S(12) + ic + S(8), py0 + (ph - FontH(FontId::Body)) * 0.5f, txt, kSnow);
    // Tag line.
    const std::string tag = Fmt("%s  -  %d LEFT", v.hidden ? "HIDDEN GIFT" : "GIFT", v.left);
    const float tw = Measure(FontId::Small, tag);
    Text(FontId::Small, std::round(cx - tw * 0.5f) + S(1), py0 + ph + S(6) + S(1), tag, Argb(160, 0, 0, 0));
    Text(FontId::Small, std::round(cx - tw * 0.5f), py0 + ph + S(6), tag, v.hidden ? kGold : kSnow);
    alpha_mul_ = 1.0f;
}

// Checkpoint travel: the prompt at a point, the list (the game is paused), and the fade around a travel.
void OverlayRenderer::DrawTravel(float W, float H) {
    if (SkinPending()) return;
    if (skin_tex_) {
        DrawTravelSkin(W, H);
        return;
    }
    const auto& v = gameplay::travel::Get();
    const float t = static_cast<float>(Now());
    if (v.prompt && !v.open) {
        const float pulse = 0.85f + 0.15f * std::sin(t * 4.0f);
        const char* msg = "Travel to a checkpoint";
        const float kw = S(28), h = S(38);
        const float w = S(14) + kw + S(6) + Measure(FontId::Small, "/") + S(6) + kw + S(12) + Measure(FontId::Body, msg) + S(16);
        const float x = std::round((W - w) * 0.5f), y = std::round(H * 0.74f);
        Shadow(x, y, w, h, S(12), S(6), 70);
        RoundRect(x - S(2), y - S(2), w + S(4), h + S(4), S(14), WithAlpha(kGold, pulse));
        RoundRect(x, y, w, h, S(12), kXmasGreen, kXmasGreenDark);
        float cx = x + S(14);
        auto key = [&](const char* k) {
            RoundRect(cx, y + S(5), kw, h - S(10), S(6), kGold);
            const float kwid = Measure(FontId::Body, k);
            Text(FontId::Body, cx + (kw - kwid) * 0.5f, y + (h - FontH(FontId::Body)) * 0.5f, k, Argb(255, 60, 30, 6));
            cx += kw;
        };
        key("Y");
        cx += S(6);
        cx += Text(FontId::Small, cx, y + (h - FontH(FontId::Small)) * 0.5f, "/", kSnow) + S(6);
        key("E");
        Text(FontId::Body, cx + S(12), y + (h - FontH(FontId::Body)) * 0.5f, msg, kSnow);
    }

    if (v.open) {
        const float k = std::clamp(v.open_anim, 0.0f, 1.0f);
        alpha_mul_ = k;
        Rect(0, 0, W, H, Argb(150, 4, 8, 14));
        const float rowH = S(44), headH = S(70), footH = S(66);
        const int n = static_cast<int>(v.rows.size());
        const float pw = S(520), ph = headH + rowH * n + footH + S(16);
        const float px = std::round((W - pw) * 0.5f), py = std::round((H - ph) * 0.5f + (1.0f - k) * S(16));
        Shadow(px, py, pw, ph, S(16), S(14), 120);
        RoundRect(px - S(3), py - S(3), pw + S(6), ph + S(6), S(18), kGold);
        RoundRect(px, py, pw, ph, S(16), kXmasGreen, kXmasGreenDark);
        // Header: red band with a candy-cane stripe under it.
        RoundRect(px, py, pw, headH, S(16), kXmasRed, kXmasRedDark);
        Rect(px, py + headH - S(16), pw, S(16), kXmasRedDark);
        const float stripeY = py + headH, stripeH = S(8), sw = S(14);
        for (float sx = 0; sx < pw; sx += sw) Rect(px + sx, stripeY, std::min(sw, pw - sx), stripeH, (int(sx / sw) & 1) ? kXmasRed : kSnow);
        GiftIcon(px + S(22), py + S(18), S(30), kXmasGreen, kGold);
        Text(FontId::Title, px + S(66), py + (headH - FontH(FontId::Title)) * 0.5f, "CHECKPOINT TRAVEL", kGold);
        // Falling snow over the panel.
        for (int i = 0; i < 26; ++i) {
            const float sxp = std::fmod(float(i) * 97.31f + std::sin(t * 0.7f + float(i)) * 9.0f, pw - S(10));
            const float syp = std::fmod(float(i) * 53.7f + t * (14.0f + float(i % 5) * 5.0f) * scale_, ph - S(8));
            Circle(px + S(5) + std::fabs(sxp), py + S(4) + syp, S(1.2f + float(i % 3) * 0.6f), Argb(120, 255, 255, 255));
        }
        // Rows.
        float ry = py + headH + stripeH + S(8);
        for (int i = 0; i < n; ++i) {
            const auto& row = v.rows[static_cast<size_t>(i)];
            const bool sel = i == v.sel;
            if (sel) {
                RoundRect(px + S(12), ry + S(2), pw - S(24), rowH - S(4), S(10), Argb(70, 236, 190, 96));
                Rect(px + S(12), ry + S(8), S(5), rowH - S(16), kXmasRed);
            }
            const float ty = ry + (rowH - FontH(FontId::Heading)) * 0.5f;
            const float nw = Text(FontId::Heading, px + S(30), ty, row.name, sel ? kSnow : Argb(255, 214, 232, 218));
            if (row.here) {
                const char* here = "YOU ARE HERE";
                const float hw = Measure(FontId::Small, here) + S(14);
                const float hx = px + S(30) + nw + S(12), hy = ry + (rowH - S(22)) * 0.5f;
                RoundRect(hx, hy, hw, S(22), S(11), kGold);
                Text(FontId::Small, hx + S(7), hy + (S(22) - FontH(FontId::Small)) * 0.5f, here, Argb(255, 60, 30, 6));
            }
            // Presents still hidden nearest to this point.
            const float ic = S(18);
            const std::string cnt = row.presents > 0 ? Fmt("%d", row.presents) : std::string("ALL FOUND");
            const FontId cf = row.presents > 0 ? FontId::Heading : FontId::Small;
            const float cw = Measure(cf, cnt);
            const float cx = px + pw - S(28) - cw;
            Text(cf, cx, ry + (rowH - FontH(cf)) * 0.5f, cnt, row.presents > 0 ? kGold : kGreen);
            if (row.presents > 0) GiftIcon(cx - S(8) - ic, ry + (rowH - ic * 1.06f) * 0.5f, ic, kXmasRed, kGold);
            ry += rowH;
        }
        // Footer.
        const float fy = ry + S(10);
        Rect(px + S(20), fy, pw - S(40), std::max(1.0f, S(1)), Argb(90, 236, 190, 96));
        std::string info = Fmt("%d presents left in this level", v.left);
        if (v.ahead > 0) info += Fmt("  -  %d near checkpoints ahead", v.ahead);
        Text(FontId::Small, px + S(24), fy + S(10), info, Argb(255, 214, 232, 218));
        Text(FontId::Small, px + S(24), fy + S(32), "A / Enter: travel      B / Esc: back      Up / Down: choose", kGold);
        alpha_mul_ = 1.0f;
    }

    if (v.fade > 0.001f) Rect(0, 0, W, H, Argb(static_cast<int>(std::clamp(v.fade, 0.0f, 1.0f) * 255.0f), 0, 0, 0));
}

// ---- The game's menu art ---------------------------------------------------------------------------------
namespace {
// interface.cui text colours.
constexpr D3DCOLOR kGameRed = Argb(255, 0x6D, 0x18, 0x0C);     // normal text
constexpr D3DCOLOR kGameGreen = Argb(255, 0x3A, 0x4F, 0x1C);   // focused
constexpr D3DCOLOR kGameGrey = Argb(241, 0x60, 0x54, 0x53);    // secondary
constexpr D3DCOLOR kParchUnder = Argb(215, 236, 224, 200);     // under the translucent parchment
constexpr int kPresentIcon[3] = { skin::kPresentPurple, skin::kPresentYellow, skin::kPresentRainbow };
} // namespace

namespace {
// Uploads a decoded image (BGRA levels) as a managed A8R8G8B8 texture with its mip chain.
IDirect3DTexture9* UploadImage(IDirect3DDevice9* device, const skin::Image& img) {
    IDirect3DTexture9* tex = nullptr;
    const UINT levels = static_cast<UINT>(img.levels.size());
    if (FAILED(device->CreateTexture(img.w, img.h, levels, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex, nullptr)) || !tex) return nullptr;
    uint32_t w = img.w, h = img.h;
    for (UINT lv = 0; lv < levels && lv < tex->GetLevelCount(); ++lv) {
        D3DLOCKED_RECT lr{};
        if (FAILED(tex->LockRect(lv, &lr, nullptr, 0))) {
            tex->Release();
            return nullptr;
        }
        const auto& src = img.levels[lv];
        for (uint32_t y = 0; y < h; ++y) {
            std::memcpy(static_cast<uint8_t*>(lr.pBits) + size_t(y) * lr.Pitch, &src[size_t(y) * w * 4], size_t(w) * 4);
        }
        tex->UnlockRect(lv);
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
    }
    return tex;
}
} // namespace

void OverlayRenderer::EnsureSkin(IDirect3DDevice9* device) {
    if (skin_tex_ || skin_upload_failed_ || !device) return;
    const skin::Image* img = skin::Loaded();
    if (!img) return;
    skin_tex_ = UploadImage(device, *img);
    if (!skin_tex_) {
        skin_upload_failed_ = true;
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Warn, "skin", "could not create the menu atlas texture; plain style");
        return;
    }
    skin::ReleaseCpuCopy();
    // The game's font is loaded before the atlas is marked ready (same thread).
    if (const skin::Image* himg = hudart::Loaded()) {   // v25
        hud_tex_ = UploadImage(device, *himg);
        hudart::ReleaseCpuCopy();
    }
    if (const skin::Image* fimg = gamefont::LoadedAtlas()) {
        font_tex_ = UploadImage(device, *fimg);
        gamefont::ReleaseCpuAtlas();
    }
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "skin", "game menu atlas ready%s",
                                        font_tex_ ? ", game font ready" : " (bundled Inika for text)");
}

FontId OverlayRenderer::GameFallback(float px) const {
    return px >= S(26) ? FontId::GameTitle : px >= S(18) ? FontId::GameBody : FontId::GameSmall;
}

float OverlayRenderer::GameH(float px) const {
    const auto* f = gamefont::LoadedFont();
    if (!font_tex_ || !f) return FontH(GameFallback(px));
    return std::round(float(f->ascent + f->descent) * px / float(f->size));
}

float OverlayRenderer::GameMeasure(float px, std::string_view s) const {
    const auto* f = gamefont::LoadedFont();
    if (!font_tex_ || !f) return Measure(GameFallback(px), s);
    const float k = px / float(f->size);
    float w = 0.f;
    for (size_t i = 0; i < s.size();) {
        const uint32_t cp = NextCodepoint(s, i);
        if (cp == ' ') { w += f->space * k; continue; }
        const gamefont::Glyph* g = f->Find(cp);
        if (!g) g = f->Find('?');
        if (!g) continue;
        size_t j = i;
        const uint32_t next = j < s.size() ? NextCodepoint(s, j) : 0;
        w += float(g->Advance() + f->Kern(*g, next)) * k;
    }
    return w;
}

// y = top of the line (like Text()); the baseline is ascent below it.
float OverlayRenderer::GameText(float px, float x, float y, std::string_view s, D3DCOLOR c) {
    const auto* f = gamefont::LoadedFont();
    if (!font_tex_ || !f) {
        const FontId id = GameFallback(px);
        return Text(id, x, y + (GameH(px) - FontH(id)) * 0.5f, s, c);
    }
    const float k = px / float(f->size);
    const float base = y + float(f->ascent) * k;
    float pen = x;
    UseTex(font_tex_);
    for (size_t i = 0; i < s.size();) {
        const uint32_t cp = NextCodepoint(s, i);
        if (cp == ' ') { pen += f->space * k; continue; }
        const gamefont::Glyph* g = f->Find(cp);
        if (!g) g = f->Find('?');
        if (!g || g->u1 <= g->u0) continue;
        const float gx = pen + float(g->a) * k, gy = base + float(g->yoff) * k;
        QuadRaw(gx, gy, gx + float(g->b) * k, gy + float(g->h) * k, g->u0, g->v0, g->u1, g->v1, c, c);
        size_t j = i;
        const uint32_t next = j < s.size() ? NextCodepoint(s, j) : 0;
        pen += float(g->Advance() + f->Kern(*g, next)) * k;
    }
    return pen - x;
}

void OverlayRenderer::GameTextOutlined(float px, float x, float y, std::string_view s, D3DCOLOR c, D3DCOLOR outline) {
    const float o = std::max(1.0f, px / 20.f);
    for (int i = 0; i < 8; ++i) {
        const float a = float(i) * 0.785398f;
        GameText(px, x + std::cos(a) * o, y + std::sin(a) * o, s, outline);
    }
    GameText(px, x, y, s, c);
}

void OverlayRenderer::SkinBlit(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, D3DCOLOR tint) {
    if (!skin_tex_) return;
    if (x0 > x1) { std::swap(x0, x1); std::swap(u0, u1); }
    if (y0 > y1) { std::swap(y0, y1); std::swap(v0, v1); }
    UseTex(skin_tex_);
    QuadRaw(x0, y0, x1, y1, u0, v0, u1, v1, tint, tint);
}

void OverlayRenderer::SkinSprite(int id, float x, float y, float w, float h, D3DCOLOR tint, bool flipX) {
    skin::UvRect r{};
    if (!skin::SpriteUv(id, r)) return;
    if (flipX) std::swap(r.u0, r.u1);
    SkinBlit(x, y, x + w, y + h, r.u0, r.v0, r.u1, r.v1, tint);
}

float OverlayRenderer::SkinSpriteH(int id, float x, float y, float h, D3DCOLOR tint, bool flipX) {
    skin::UvRect r{};
    if (!skin::SpriteUv(id, r) || r.h <= 0.f) return 0.f;
    const float w = r.w * h / r.h;
    SkinSprite(id, x, y, w, h, tint, flipX);
    return w;
}

void OverlayRenderer::SkinSpriteOutlined(int id, float x, float y, float w, float h, D3DCOLOR outline) {
    const float o = std::max(1.5f, S(2.5f));
    for (int i = 0; i < 8; ++i) {
        const float t = float(i) * 0.785398f;
        SkinSprite(id, x + std::cos(t) * o, y + std::sin(t) * o, w, h, outline);
    }
    SkinSprite(id, x, y, w, h);
}

void OverlayRenderer::SkinSpriteRot(int id, float cx, float cy, float w, float h, float rad, D3DCOLOR tint) {
    skin::UvRect r{};
    if (!skin_tex_ || !skin::SpriteUv(id, r)) return;
    if (alpha_mul_ < 0.999f) tint = WithAlpha(tint, alpha_mul_);
    UseTex(skin_tex_);
    const float cs = std::cos(rad), sn = std::sin(rad), hx = w * 0.5f, hy = h * 0.5f;
    auto P = [&](float x, float y, float u, float v) {
        return Vertex{ cx + x * cs - y * sn - 0.5f, cy + x * sn + y * cs - 0.5f, 0.0f, 1.0f, tint, u, v };
    };
    const Vertex a = P(-hx, -hy, r.u0, r.v0), b = P(hx, -hy, r.u1, r.v0), c = P(-hx, hy, r.u0, r.v1), d = P(hx, hy, r.u1, r.v1);
    verts_.push_back(a); verts_.push_back(b); verts_.push_back(c);
    verts_.push_back(c); verts_.push_back(b); verts_.push_back(d);
}

// The game's parchment message panel: the atlas holds its bottom-left quarter (holly on the left and bottom
// edges); the game mirrors it for the other three. Each quarter is a 9-slice so the holly keeps its shape.
void OverlayRenderer::Parchment(float x, float y, float w, float h, float border) {
    using namespace skin;
    border = std::min({ border, w * 0.45f, h * 0.45f });
    Rect(x + border * 0.5f, y + border * 0.5f, w - border, h - border, kParchUnder);
    const float cx = x + w * 0.5f, cy = y + h * 0.5f;
    const float A = kAtlasSize;
    auto quarter = [&](float qx0, float qy0, float qx1, float qy1, bool fx, bool fy) {
        const float ox = fx ? qx1 : qx0, ix = fx ? qx0 : qx1;   // outer / inner x
        const float oy = fy ? qy0 : qy1, iy = fy ? qy1 : qy0;   // outer / inner y
        const float ex = ox + (fx ? -border : border), ey = oy + (fy ? border : -border);
        const float L = kParchL / A, R = kParchR / A, T = kParchT / A, B = kParchB / A, E = kParchEdge / A;
        SkinBlit(ox, oy, ex, ey, L, B, L + E, B - E, 0xFFFFFFFF);          // corner
        SkinBlit(ox, ey, ex, iy, L, B - E, L + E, T, 0xFFFFFFFF);          // side edge
        SkinBlit(ex, oy, ix, ey, L + E, B, R, B - E, 0xFFFFFFFF);          // top / bottom edge
        SkinBlit(ex, ey, ix, iy, L + E, B - E, R, T, 0xFFFFFFFF);          // interior
    };
    quarter(x, y, cx, cy, false, true);
    quarter(cx, y, x + w, cy, true, true);
    quarter(x, cy, cx, y + h, false, false);
    quarter(cx, cy, x + w, y + h, true, false);
}

// Gift finder in the game's style: a parchment medallion with holly, the game's arrow pointing at the
// present (up = ahead on screen), and a parchment plaque with the present's kind, distance and height.
// The gift finder in the style of the game's present counter (top right): no panel, just the game's art and
// outlined text. The candy-cane arrow, then the present of the target's kind beside the distance, then one
// small line.
void OverlayRenderer::DrawGiftFinderSkin(float W) {
    const float kBig = S(34), kGS = S(16);
    const D3DCOLOR kFill = Argb(255, 255, 246, 230), kLine = Argb(235, 74, 14, 6), kTagGold = Argb(255, 255, 214, 96);
    const auto v = gameplay::moves::Finder();
    alpha_mul_ = std::clamp(v.fade, 0.0f, 1.0f);
    const float top = std::max(S(16), ModeHudBottom() + S(8)), cx = std::round(W * 0.5f);   // v19.2: under the mode's line
    if (v.none_left) {
        const char* msg = v.garden == 2 ? "All eggs found!" : v.garden ? "All vegetables found!" : "All presents found!";
        const float ic = S(40), w = ic + S(10) + GameMeasure(kBig, msg);
        const float x = std::round(cx - w * 0.5f);
        SkinSpriteOutlined(skin::kCheck, x, top, ic, ic, kLine);
        GameTextOutlined(kBig, x + ic + S(10), top + (ic - GameH(kBig)) * 0.5f, msg, kFill, kLine);
        alpha_mul_ = 1.0f;
        return;
    }
    // Arrow: the game's arrow points right; the finder's angle is clockwise from "ahead" (up).
    const float aw = S(70), ah = S(50), acy = top + S(34);
    const float a = v.angle_deg * 0.017453292f - 1.5707963f;
    const float o = std::max(1.5f, S(2.5f));
    for (int i = 0; i < 8; ++i) {
        const float t = float(i) * 0.785398f;
        SkinSpriteRot(skin::kArrow, cx + std::cos(t) * o, acy + std::sin(t) * o, aw, ah, a, kLine);
    }
    SkinSpriteRot(skin::kArrow, cx, acy, aw, ah, a);

    // Present + distance, like the counter's sprite and number.
    const std::string dist = Fmt("%.0f m", static_cast<double>(v.distance));
    const float ic = S(44), gap = S(8);
    const float rowW = ic + gap + GameMeasure(kBig, dist);
    const float rx = std::round(cx - rowW * 0.5f), ry = acy + S(36);
    const int kind = std::clamp(v.variant, 0, 2);
    SkinSpriteOutlined(v.garden == 2 && skin::HaveEggs() ? skin::kEggs + kind : v.garden == 1 && skin::HaveVegetables() ? skin::kCarrot + kind : kPresentIcon[kind], rx, ry, ic, ic, kLine);
    GameTextOutlined(kBig, rx + ic + gap, ry + (ic - GameH(kBig)) * 0.5f, dist, kFill, kLine);

    // One small line: above / below, hidden, presents left.
    std::string tag;
    if (v.height > 2.5f) tag = "above  -  ";
    else if (v.height < -2.5f) tag = "below  -  ";
    static const char* const vegetable[] = { "carrot", "turnip", "cabbage", "blue egg", "yellow egg", "red egg" };
    tag += v.hidden ? Fmt("hidden %s  -  %d left", v.garden ? vegetable[kind + (v.garden == 2 ? 3 : 0)] : "gift", v.left) : Fmt("%d left", v.left);
    const float tw = GameMeasure(kGS, tag);
    GameTextOutlined(kGS, std::round(cx - tw * 0.5f), ry + ic + S(2), tag, v.hidden ? kTagGold : kFill, kLine);
    alpha_mul_ = 1.0f;
}

// Checkpoint travel in the game's style: the parchment message panel with holly, Inika text in the menus'
// red, the focused row green with the game's arrow, present icons and the check mark.
void OverlayRenderer::DrawTravelSkin(float W, float H) {
    const float kGT = S(32), kGB = S(22), kGS = S(15);
    const auto& v = gameplay::travel::Get();
    const float t = static_cast<float>(Now());
    if (v.prompt && !v.open) {
        const float pulse = 0.8f + 0.2f * std::sin(t * 4.0f);
        const char* msg = "Travel";
        const float b = S(14), pad = S(12), kw = S(30), kh = S(28), holly = S(26);
        const float w = (b + pad) * 2 + holly + S(6) + kw + S(6) + GameMeasure(kGS, "/") + S(6) + kw + S(12) + GameMeasure(kGB, msg);
        const float h = S(60);
        const float x = std::round((W - w) * 0.5f), y = std::round(H * 0.74f);
        Parchment(x, y, w, h, b);
        float cx = x + b + pad;
        cx += SkinSpriteH(skin::kHolly, cx, y + (h - holly) * 0.5f, holly) + S(6);
        auto key = [&](const char* k) {
            RoundRect(cx, y + (h - kh) * 0.5f, kw, kh, S(6), WithAlpha(kGameGreen, pulse));
            const float kwid = GameMeasure(kGB, k);
            GameText(kGB, cx + (kw - kwid) * 0.5f, y + (h - GameH(kGB)) * 0.5f, k, Argb(255, 255, 248, 232));
            cx += kw;
        };
        key("Y");
        cx += S(6);
        cx += GameText(kGS, cx, y + (h - GameH(kGS)) * 0.5f, "/", kGameGrey) + S(6);
        key("E");
        GameText(kGB, cx + S(12), y + (h - GameH(kGB)) * 0.5f, msg, kGameRed);
    }

    if (v.open) {
        const float k = std::clamp(v.open_anim, 0.0f, 1.0f);
        alpha_mul_ = k;
        Rect(0, 0, W, H, Argb(110, 0, 0, 0));
        const int n = static_cast<int>(v.rows.size());
        const float b = S(40), rowH = S(40), titleH = S(52), footH = S(58);
        std::string info = Fmt("%d presents still hidden", v.left);
        if (v.ahead > 0) info += Fmt("  -  %d near checkpoints ahead", v.ahead);
        const float pw = std::max(S(500), GameMeasure(kGS, info) + 2 * b + S(40));
        const float ph = 2 * b + titleH + rowH * n + footH;
        const float px = std::round((W - pw) * 0.5f), py = std::round((H - ph) * 0.5f + (1.0f - k) * S(14));
        Parchment(px, py, pw, ph, b);
        SkinSpriteH(skin::kHolly, px + b * 0.55f, py + b * 0.45f, S(46));
        const char* title = "Checkpoint Travel";
        GameText(kGT, std::round(px + (pw - GameMeasure(kGT, title)) * 0.5f),
             py + b + (titleH - GameH(kGT)) * 0.4f, title, kGameRed);
        float ry = py + b + titleH;
        for (int i = 0; i < n; ++i) {
            const auto& row = v.rows[static_cast<size_t>(i)];
            const bool sel = i == v.sel;
            const float cy = ry + rowH * 0.5f;
            if (sel) {
                RoundRect(px + b + S(12), ry + S(2), pw - 2 * b - S(24), rowH - S(4), S(8), Argb(120, 255, 248, 225));
                SkinSpriteH(skin::kArrow, px + b + S(18), cy - S(11), S(22));
            }
            const D3DCOLOR col = sel ? kGameGreen : kGameRed;
            const float nx = px + b + S(54);
            const float nw = GameText(kGB, nx, cy - GameH(kGB) * 0.5f, row.name, col);
            if (row.here) GameText(kGS, nx + nw + S(10), cy - GameH(kGS) * 0.5f + S(1), "you are here", kGameGrey);
            const float right = px + pw - b - S(20);
            if (row.presents > 0) {
                const std::string cnt = Fmt("%d", row.presents);
                const float cw = GameMeasure(kGB, cnt);
                GameText(kGB, right - cw, cy - GameH(kGB) * 0.5f, cnt, col);
                const float ih = S(26);
                skin::UvRect r{};
                skin::SpriteUv(skin::kPresentRainbow, r);
                SkinSpriteH(skin::kPresentRainbow, right - cw - S(6) - r.w * ih / r.h, cy - ih * 0.5f, ih);
            } else {
                SkinSpriteH(skin::kCheck, right - S(26), cy - S(13), S(26));
            }
            ry += rowH;
        }
        const float fy = py + ph - b - footH;
        GameText(kGS, std::round(px + (pw - GameMeasure(kGS, info)) * 0.5f), fy + S(12), info, kGameRed);
        const char* hint = "A / Enter  Travel        B / Esc  Back";
        GameText(kGS, std::round(px + (pw - GameMeasure(kGS, hint)) * 0.5f), fy + S(36), hint, kGameGrey);
        alpha_mul_ = 1.0f;
    }

    if (v.fade > 0.001f) Rect(0, 0, W, H, Argb(static_cast<int>(std::clamp(v.fade, 0.0f, 1.0f) * 255.0f), 0, 0, 0));
}

void OverlayRenderer::Flush(IDirect3DDevice9* device) {
    constexpr size_t kMaxVertsPerCall = 6 * 10000;
    auto draw = [&](size_t from, size_t to, IDirect3DTexture9* tex) {
        if (to <= from) return;
        device->SetTexture(0, tex);
        // The skin atlas has mips (it's drawn much smaller than 2048 px); the font atlas has one level.
        device->SetSamplerState(0, D3DSAMP_MIPFILTER, tex && (tex == skin_tex_ || tex == font_tex_ || tex == hud_tex_) ? D3DTEXF_LINEAR : D3DTEXF_NONE);
        for (size_t off = from; off < to; off += kMaxVertsPerCall) {
            const size_t n = std::min(kMaxVertsPerCall, to - off);
            device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(n / 3), verts_.data() + off, sizeof(Vertex));
        }
    };
    size_t from = 0;
    IDirect3DTexture9* tex = atlas_;
    for (const auto& [start, t] : segs_) {
        draw(from, start, tex);
        from = start;
        tex = t;
    }
    draw(from, verts_.size(), tex);
    verts_.clear();
    segs_.clear();
    cur_tex_ = atlas_;
}

// ============================================================================
// Text
// ============================================================================

float OverlayRenderer::Text(FontId f, float x, float y, std::string_view s, D3DCOLOR c) {
    const FontData& fd = fonts_[static_cast<int>(f)];
    float pen = std::round(x);
    const float top = std::round(y);
    for (size_t i = 0; i < s.size();) {
        const uint32_t cp = NextCodepoint(s, i);
        const Glyph* g = fd.Find(cp);
        if (!g) g = fd.Find('?');
        if (!g) continue;
        if (cp != ' ') {
            const float gx = pen + g->xoff;
            Quad(gx, top, gx + g->w, top + g->h, g->u0, g->v0, g->u1, g->v1, c, c);
        }
        pen += g->advance;
    }
    return pen - std::round(x);
}

float OverlayRenderer::Measure(FontId f, std::string_view s) const {
    const FontData& fd = fonts_[static_cast<int>(f)];
    float w = 0.0f;
    for (size_t i = 0; i < s.size();) {
        const uint32_t cp = NextCodepoint(s, i);
        const Glyph* g = fd.Find(cp);
        if (!g) g = fd.Find('?');
        if (g) w += g->advance;
    }
    return w;
}

std::string OverlayRenderer::Fit(FontId f, std::string_view s, float max_w) const {
    if (Measure(f, s) <= max_w) return std::string(s);
    const char* ell = "\xE2\x80\xA6"; // …
    std::string cut(s);
    while (!cut.empty()) {
        // drop one UTF-8 codepoint from the end
        size_t back = cut.size() - 1;
        while (back > 0 && (static_cast<unsigned char>(cut[back]) & 0xC0) == 0x80) --back;
        cut.erase(back);
        if (Measure(f, cut + ell) <= max_w) break;
    }
    while (!cut.empty() && cut.back() == ' ') cut.pop_back();
    return cut + ell;
}

int OverlayRenderer::TextWrapped(FontId f, float x, float y, float max_w, std::string_view s, D3DCOLOR c, int max_lines) {
    const float lineH = std::round(FontH(f) * 1.15f);
    int lines = 0;
    size_t pos = 0;
    while (pos < s.size() && lines < max_lines) {
        size_t best = std::string_view::npos;
        size_t scan = pos;
        while (true) {
            size_t sp = s.find(' ', scan);
            const size_t end = (sp == std::string_view::npos) ? s.size() : sp;
            if (Measure(f, s.substr(pos, end - pos)) > max_w) break;
            best = end;
            if (sp == std::string_view::npos) break;
            scan = sp + 1;
        }
        if (best == std::string_view::npos) best = std::min(s.size(), s.find(' ', pos)); // single long word
        std::string line(s.substr(pos, best - pos));
        if (lines == max_lines - 1 && best < s.size()) line = Fit(f, s.substr(pos), max_w);
        Text(f, x, y + lines * lineH, line, c);
        ++lines;
        pos = best;
        while (pos < s.size() && s[pos] == ' ') ++pos;
    }
    return lines;
}

// ============================================================================
// Frame
// ============================================================================

// v34: the title screen itself: the main menu shows, with no window of the game's or ours over it.
static bool OnTitleScreen() {
    static const bool preview = [] {
        char buf[32]{};
        return GetEnvironmentVariableA("SCIT_UI_PREVIEW", buf, sizeof buf) && strstr(buf, "title");
    }();
    if (preview) return true;
    auto* desk = static_cast<uint8_t*>(game::Desk());
    uint32_t mode = 0, sub = 0;
    return desk && game::ReadU32(desk + game::kDeskMode, mode) && mode == 1 && game::ReadU32(desk + game::kDeskSubScreen, sub) && sub == 6 &&
           game::WindowVisible(game::kDeskMainMenu) && !menu::IsOpen() && !game::InLevel();
}

// The Definitive edition: one of the mod's windows is open over the main menu. The titles stay behind it.
static bool TitleBehind() {
    auto* desk = static_cast<uint8_t*>(game::Desk());
    uint32_t mode = 0;
    return core::kDefinitive && menu::IsOpen() && !game::InLevel() && desk && game::ReadU32(desk + game::kDeskMode, mode) && mode == 1;
}

// The platform mod's own title: the game's menu shows, and what it had there is hidden (menu::OwnTitle).
static bool OwnTitleShows() {
    return menu::OwnTitle() && !game::InLevel() && (OnTitleScreen() || game::WindowVisible(game::kDeskMainMenu));
}

bool OverlayRenderer::WantsToDraw(const core::ModConfig& cfg, bool overlay_open) const {
    menu::ViewTracks tracks;
    menu::SantaView preview;
    menu::ListDraw list;
    if (menu::PreviewSanta(preview) || menu::WeaponTracks(tracks) || menu::ListWidgets(list) || OnTitleScreen() || TitleBehind() || OwnTitleShows()) return true;
    menu::PlayDraw play;
    if (menu::PlayScreen(play) || menu::FrontScreen() || menu::BookScreen() || gameplay::bells::Get().show) return true;
    if (overlay_open || cfg.show_fps_counter || cfg.show_frametime_graph) return true;
    if (cfg.gameplay_enabled && (cfg.practice_mode || cfg.present_tracker)) return true;
    if (gameplay::moves::Finder().visible) return true;
    if (shooter::On() || shooter::Preview()) return true;   // v54
    if (night::On() || night::Preview()) return true;       // v60
    {
        const auto mv = gameplay::modes::Get();   // v8 mode HUD and rank card (v9 fix: drew only alongside other items)
        if (mv.active || mv.results) return true;
    }
    if (gameplay::fun::Get().show || gameplay::pit::Fade() > 0.f) return true;   // v17.1
    // v18 fix: the partner's name, the co-op notices and the Team style drew only alongside other items.
    if (gameplay::coop::Get().show || gameplay::team::Get().show || !gameplay::coop::Notice(GetTickCount64() / 1000.0).empty()) return true;
    if (!gameplay::random_chapter::Notice(GetTickCount64() / 1000.0).empty()) return true;   // v9
    {
        const auto& tv = gameplay::travel::Get();
        if (tv.prompt || tv.open || tv.fade > 0.001f) return true;
    }
    if (cfg.show_f10_hint && !menu_ever_opened_ && !menu::Available()) {
        // Startup hint is visible for a short while after the first frame.
        return first_frame_time_ < 0.0 || Now() - first_frame_time_ < 12.0;
    }
    return false;
}

void OverlayRenderer::SetStatus(std::string text, bool good) {
    status_text_ = std::move(text);
    status_good_ = good;
    status_time_ = Now();
}

void OverlayRenderer::MarkChanged(const core::ModConfig& cfg) {
    dirty_ = core::SerializeConfigToml(cfg) != saved_snapshot_;
}

void OverlayRenderer::Render(IDirect3DDevice9* device, core::ModConfig& cfg, bool overlay_open) {
    if (!device) return;
    if (first_frame_time_ < 0.0) first_frame_time_ = Now();
    if (!snapshot_taken_) {
        saved_snapshot_ = core::SerializeConfigToml(cfg);
        snapshot_taken_ = true;
    }
    if (!WantsToDraw(cfg, overlay_open)) {
        was_open_ = false;
        return;
    }

    IDirect3DSurface9* backBuffer = nullptr;
    if (FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer)) || !backBuffer) return;
    D3DSURFACE_DESC desc{};
    backBuffer->GetDesc(&desc);
    const float W = static_cast<float>(desc.Width);
    const float H = static_cast<float>(desc.Height);

    // UI scale follows the back buffer so the menu reads the same at 720p and 4K.
    float scale = std::min(W / 1150.0f, H / 700.0f);
    scale = std::clamp(std::round(scale * 8.0f) / 8.0f, 0.75f, 3.0f);
    scale_ = scale;
    if (!atlas_ || std::fabs(atlas_scale_ - scale) > 0.01f) {
        if (!BuildAtlas(device, scale)) {
            backBuffer->Release();
            return;
        }
    }
    Initialize(device);
    if (!state_block_) {
        backBuffer->Release();
        return;
    }

    state_block_->Capture();
    IDirect3DSurface9* prevRt = nullptr;
    IDirect3DSurface9* prevDs = nullptr;
    device->GetRenderTarget(0, &prevRt);
    device->GetDepthStencilSurface(&prevDs);
    device->SetRenderTarget(0, backBuffer);
    device->SetDepthStencilSurface(nullptr);
    const D3DVIEWPORT9 vp{0, 0, desc.Width, desc.Height, 0.0f, 1.0f};
    device->SetViewport(&vp);

    // Fixed-function state for 2D: reset everything the game might have left set.
    device->SetVertexShader(nullptr);
    device->SetPixelShader(nullptr);
    device->SetFVF(kFvf);
    device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
    device->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    device->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    device->SetRenderState(D3DRS_LIGHTING, FALSE);
    device->SetRenderState(D3DRS_FOGENABLE, FALSE);
    device->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
    device->SetRenderState(D3DRS_COLORVERTEX, TRUE);
    device->SetRenderState(D3DRS_CLIPPING, TRUE);
    device->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
    device->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
    device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
    device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
    device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    device->SetRenderState(D3DRS_MULTISAMPLEANTIALIAS, FALSE);
    device->SetRenderState(D3DRS_ANTIALIASEDLINEENABLE, FALSE);
    device->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
    device->SetRenderState(D3DRS_COLORWRITEENABLE, 0x0F);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    device->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
    device->SetRenderState(D3DRS_TEXTUREFACTOR, 0xFFFFFFFF);
    device->SetRenderState(D3DRS_WRAP0, 0);
    device->SetTexture(0, atlas_);
    for (DWORD st = 1; st < 8; ++st) device->SetTexture(st, nullptr);
    device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    device->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    device->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
    device->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    device->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    device->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);
    device->SetSamplerState(0, D3DSAMP_MAXANISOTROPY, 1);
    device->SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, 0);
    device->SetSamplerState(0, D3DSAMP_MAXMIPLEVEL, 0);

    EnsureSkin(device);
    if (SUCCEEDED(device->BeginScene())) {
        verts_.clear();
        segs_.clear();
        cur_tex_ = atlas_;
        alpha_mul_ = 1.0f;
        if (overlay_open && !was_open_) {
            open_time_ = Now();
            menu_ever_opened_ = true;
        }
        was_open_ = overlay_open;

        DrawHud(device, cfg, W, H, overlay_open);
        menu::ViewTracks tracks;
        if (!overlay_open && menu::WeaponTracks(tracks)) {
            const float x=W*tracks.left, width=W*(tracks.right-tracks.left), scale=H*tracks.pitch/44.f;
            for(int i=0;i<8;++i){
                if(!(tracks.mask&(1<<i)))continue;
                const float y=H*(tracks.top+i*tracks.pitch), fill=width*tracks.fraction[i];
                const float mark=x+width*tracks.normal[i];
                const bool active=i==tracks.active;
                RoundRect(x-4*scale,y-5*scale,width+8*scale,10*scale,5*scale,0xff553626,0xffab8161);
                RoundRect(x-2*scale,y-3*scale,width+4*scale,6*scale,3*scale,0xff452c21);
                if(fill>0) RoundRect(x-2*scale,y-3*scale,fill+4*scale,6*scale,3*scale,0xffffde71,0xffcf8424);
                Rect(mark-scale,y-8*scale,2*scale,16*scale,0xff936034);
                Circle(x+fill,y,12*scale,0xff55351d);
                Circle(x+fill,y,10*scale,0xffffd66e);
                Circle(x+fill,y,7*scale,active?0xffaf2130:0xff266048);
                Circle(x+fill-2*scale,y-3*scale,2.3f*scale,0xfffff8d7);
            }
        }
        if (core::kDefinitive && !overlay_open) { if (TitleBehind()) DrawGames(W, H, true); else if (OnTitleScreen()) DrawGames(W, H, false); }
        if (!overlay_open && OwnTitleShows()) DrawOwnTitle(device, H);
        menu::PlayDraw play;
        if (!overlay_open && menu::PlayScreen(play)) { play_w_ = W; play_h_ = H; DrawPlay(device, play, cfg); UseTex(atlas_); }
        menu::ListDraw list;
        if (!overlay_open && menu::ListWidgets(list)) DrawList(list, W, H);
        if (!overlay_open) if (const auto* b = menu::BookScreen()) { DrawBook(device, *b, cfg, W, H); UseTex(atlas_); }
        menu::SantaView preview;
        if (!overlay_open) if (const auto* front = menu::FrontScreen()) { DrawFront(device, *front, cfg, W, H); UseTex(atlas_); }
        if(menu::IsOpen() && !menu::FrontScreen() && !core::kDefinitive) rendering::WarmPreview();   // v97: read while the player finds his way to it
        if(!overlay_open && menu::PreviewSanta(preview)){
            float h=H*preview.height, x=W*.5f-h*.5f, y=H*.5f-h*.12f;
            if(preview.left>=0.f){   // v91: beside the window, larger, as far as the screen has room
                const float room=W*(1.f-preview.left)-12.f;
                if(room>=h){
                    h=std::min(h*1.5f,room);
                    x=std::round(W*preview.left);
                    y=std::round(H*preview.top);
                }
            }
            RoundRect(x-4,y-4,h+8,h+8,5,0xff633521,0xffffdb89);
            if(rendering::PreviewFrame(device,preview_tex_,preview,cfg)){
                UseTex(preview_tex_);
                QuadRaw(x,y,x+h,y+h,0,0,1,1,0xffffffff,0xffffffff);
                UseTex(atlas_);
            } else {   // v97: still being read: a quiet winter sky in the frame, not the bare frame
                RoundRect(x,y,h,h,3,0xff102449,0xff3a5f92);
                const std::string wait="One moment...";
                const float px=std::max(12.f,h*.07f), tw=GameMeasure(px,wait);
                GameText(px,x+(h-tw)*.5f,y+h*.5f-GameH(px)*.5f,wait,0xffdeefff);
            }
        }
        if (overlay_open) DrawMenu(cfg, W, H);
        Flush(device);
        device->EndScene();
    }

    // Restore: render target first (it resets the viewport), then the state block.
    device->SetRenderTarget(0, prevRt);
    device->SetDepthStencilSurface(prevDs);
    state_block_->Apply();
    if (prevRt) prevRt->Release();
    if (prevDs) prevDs->Release();
    backBuffer->Release();
}

// ============================================================================
// v91: a long settings page over the game's window (menu::ListWidgets)
// ============================================================================

// In the window's colours: grey-brown labels, olive values, the candy-cane red of its arrows.
void OverlayRenderer::DrawList(const menu::ListDraw& d, float W, float H) {
    const auto X = [&](float tx) { return W * (d.ox + tx * d.sx); };
    const auto Y = [&](float ty) { return H * (d.oy + ty * d.sy); };
    const float u = H * d.sy;   // pixels per template unit
    const D3DCOLOR kInk = 0xff5c4d45, kInkSoft = 0xff7d6c62, kOlive = 0xff8d9b2c, kOliveDeep = 0xff5f6c12, kRim = 0xff8f7a66,
                   kRed = 0xffaf2130, kCream = 0xfffffbe8;
    for (int i = 0; i < 8; ++i) {
        const menu::ListDraw::Slot& s = d.slot[i];
        const float cy = Y(d.rowTop + d.pitch * (float(i) + 0.5f));
        if (s.shape == menu::ListDraw::Header) {
            const float px = 22.f * u, w = GameMeasure(px, s.text), mid = X((d.frameLeft + d.frameRight) * 0.5f - 8.f);
            GameText(px, mid - w * 0.5f, cy - GameH(px) * 0.5f, s.text, 0xff8e2a20);
            const float line = std::max(1.f, 1.5f * u), gap = 16.f * u, l0 = X(d.frameLeft + 26.f), l1 = X(d.frameRight - 40.f);
            if (mid - w * 0.5f - gap > l0) Rect(l0, cy - line * 0.5f, mid - w * 0.5f - gap - l0, line, 0x998f7a66);
            if (l1 > mid + w * 0.5f + gap) Rect(mid + w * 0.5f + gap, cy - line * 0.5f, l1 - (mid + w * 0.5f + gap), line, 0x998f7a66);
            Circle(mid - w * 0.5f - gap * 0.55f, cy, 3.f * u, 0xffaf2130);
            Circle(mid + w * 0.5f + gap * 0.55f, cy, 3.f * u, 0xffaf2130);
            continue;
        }
        if (s.shape == menu::ListDraw::Rail) {   // v97: the slider's whole name, made to fit
            const float room = X(d.valueRight) - X(d.valueLeft) - 24.f * u;
            float px = 25.f * u;
            const float w0 = GameMeasure(px, s.text);
            if (w0 > room && w0 > 0.f) px *= room / w0;
            GameText(px, X((d.valueLeft + d.valueRight) * 0.5f) - GameMeasure(px, s.text) * 0.5f, cy - GameH(px) * 0.5f, s.text, s.focused ? kRed : kOliveDeep);
            continue;
        }
        if (s.shape == menu::ListDraw::Switch) {
            const bool on = s.chosen == 1;
            const float tw = 58.f * u, th = 26.f * u, mid = X((d.valueLeft + d.valueRight) * 0.5f), x = mid - tw * 0.5f - 18.f * u, y = cy - th * 0.5f;
            RoundRect(x - 2.f * u, y - 2.f * u, tw + 4.f * u, th + 4.f * u, th * 0.5f + 2.f * u, s.focused ? kRed : on ? 0xff4f5a10 : kRim);
            if (on) RoundRect(x, y, tw, th, th * 0.5f, kOlive, kOliveDeep);
            else RoundRect(x, y, tw, th, th * 0.5f, 0xffe2d4bf, 0xffcbb79c);
            const float kx = on ? x + tw - th * 0.5f : x + th * 0.5f, r = th * 0.5f - 2.5f * u;
            Circle(kx, cy, r + 1.5f * u, on ? 0xff55351d : 0xff7a6352);
            Circle(kx, cy, r, on ? 0xffffd66e : 0xfffff6e0);
            if (s.focused) Circle(kx, cy, r * 0.55f, kRed);
            Circle(kx - r * 0.3f, cy - r * 0.35f, r * 0.22f, 0xfffff8d7);
            const std::string& word = s.names.size() == 2 ? s.names[on ? 1 : 0] : std::string(on ? "On" : "Off");
            const float px = 22.f * u;
            GameText(px, x + tw + 14.f * u, cy - GameH(px) * 0.5f, word, on ? kOliveDeep : kInkSoft);
            continue;
        }
        if (s.shape == menu::ListDraw::Pills && !s.names.empty()) {
            const float x0 = X(d.valueLeft), x1 = X(d.valueRight), h = 30.f * u, y = cy - h * 0.5f;
            const int n = int(s.names.size());
            const float cell = (x1 - x0) / float(n);
            RoundRect(x0 - 2.f * u, y - 2.f * u, x1 - x0 + 4.f * u, h + 4.f * u, h * 0.5f + 2.f * u, s.focused ? kRed : kRim);
            RoundRect(x0, y, x1 - x0, h, h * 0.5f, 0xfff4ead8, 0xffe6d6bd);
            for (int k = 1; k < n; ++k)
                if (k != s.chosen && k - 1 != s.chosen) Rect(x0 + cell * float(k) - 0.75f * u, y + 6.f * u, 1.5f * u, h - 12.f * u, 0x88806a58);
            if (s.chosen >= 0 && s.chosen < n)
                RoundRect(x0 + cell * float(s.chosen) + 2.f * u, y + 2.f * u, cell - 4.f * u, h - 4.f * u, h * 0.5f - 2.f * u, kOlive, kOliveDeep);
            for (int k = 0; k < n; ++k) {
                float px = 19.f * u;
                const float room = cell - 12.f * u;
                const float w0 = GameMeasure(px, s.names[size_t(k)]);
                if (w0 > room && w0 > 0.f) px *= room / w0;
                const float w = GameMeasure(px, s.names[size_t(k)]);
                GameText(px, x0 + cell * (float(k) + 0.5f) - w * 0.5f, cy - GameH(px) * 0.5f, s.names[size_t(k)], k == s.chosen ? kCream : kInk);
            }
        }
    }
    // The scroll bar: where the eight rows shown stand in the whole list.
    if (d.total > d.shown && d.shown > 0) {
        const float x = X(d.barX), top = Y(d.barTop + 4.f), bottom = Y(d.barBottom - 4.f), w = 6.f * u;
        RoundRect(x - w * 0.5f, top, w, bottom - top, w * 0.5f, 0x558f7a66);
        const float thumb = std::max(24.f * u, (bottom - top) * float(d.shown) / float(d.total));
        const float at = top + (bottom - top - thumb) * float(d.first) / float(std::max(1, d.total - d.shown));
        RoundRect(x - w * 0.5f - 1.f * u, at, w + 2.f * u, thumb, w * 0.5f + 1.f * u, kOlive, kOliveDeep);
    }
    // The game's pointer is a Windows cursor: Windows draws it over all of this, so nothing here covers it.
}

#include "overlay/overlay_play.inc"
#include "overlay/overlay_front.inc"
#include "overlay/overlay_front_definitive.inc"
#include "overlay/overlay_guides.inc"

// ============================================================================
// HUD (visible while playing)
// ============================================================================

void OverlayRenderer::DrawHud(IDirect3DDevice9* device, core::ModConfig& cfg, float W, float H, bool overlay_open) {
    const D3DCOLOR kHudFill = Argb(255, 255, 246, 230), kHudLine = Argb(235, 74, 14, 6), kHudGold = Argb(255, 255, 214, 96), kHudDone = Argb(255, 170, 240, 140);
    if (!overlay_open) { if (core::kDefinitive) DrawCompass(device, W, H); else DrawGiftFinder(W); }
    const auto& telem = performance::FrameLimiter::Instance().GetTelemetry();
    const float m = S(14);
    float y = m;
    const float pad = S(10);
    const float pillH = S(28);
    const float r = S(8);

    // The mod's pills stack in the chosen corner (default bottom left: the game's lives and timer are at the top
    // left and its present counter at the top right). Bottom corners stack upward.
    const int corner = std::clamp(cfg.hud_corner, 0, 3);
    const bool onRight = corner == 1 || corner == 3, onBottom = corner >= 2;
    float cursor = onBottom ? H - m : m;
    auto Place = [&](float w, float h, float& x, float& yy) {
        x = onRight ? W - m - w : m;
        if (onBottom) { yy = cursor - h; cursor -= h + S(6); }
        else { yy = cursor; cursor += h + S(6); }
    };

    if (cfg.show_fps_counter) {
        const double fps = telem.avg_fps;
        const D3DCOLOR fc = fps >= 55.0 ? kGreen : (fps >= 29.0 ? kAmber : kRed);
        const std::string big = Fmt("%.0f", fps);
        const std::string sub = Fmt("FPS  %.1f ms", telem.last_frame_ms);
        const float w = pad * 2 + Measure(FontId::Heading, big) + S(6) + Measure(FontId::Small, sub);
        float bx = 0.f, by = 0.f;
        Place(w, pillH, bx, by);
        Shadow(bx, by, w, pillH, r, S(6), 60);
        RoundRect(bx, by, w, pillH, r, Argb(200, 14, 19, 29));
        const float tx = bx + pad;
        const float bw = Text(FontId::Heading, tx, by + (pillH - FontH(FontId::Heading)) * 0.5f, big, fc);
        Text(FontId::Small, tx + bw + S(6), by + (pillH - FontH(FontId::Small)) * 0.5f + S(1), sub, kTextMuted);
    }

    if (cfg.show_frametime_graph) {
        const float gw = S(220), gh = S(62);
        float bx = 0.f, by = 0.f;
        Place(gw, gh, bx, by);
        Shadow(bx, by, gw, gh, r, S(6), 60);
        RoundRect(bx, by, gw, gh, r, Argb(200, 14, 19, 29));
        const float ix = bx + S(8), iy = by + S(18), iw = gw - S(16), ih = gh - S(26);
        Text(FontId::Small, ix, by + S(3), "Frame time", kTextMuted);
        const std::string p95 = Fmt("p95 %.1f ms", telem.p95_frame_ms);
        Text(FontId::Small, bx + gw - S(8) - Measure(FontId::Small, p95), by + S(3), p95, kTextMuted);
        constexpr float kMaxMs = 50.0f;
        // 60 fps and 30 fps guide lines
        for (float guide : {16.67f, 33.33f}) {
            const float gy = iy + ih - (guide / kMaxMs) * ih;
            Rect(ix, std::round(gy), iw, std::max(1.0f, S(1)), Argb(60, 255, 255, 255));
        }
        const size_t n = performance::FrameTelemetry::kHistorySize;
        const float barW = iw / static_cast<float>(n);
        for (size_t i = 0; i < n; ++i) {
            const size_t idx = (telem.history_head + i) % n;
            const float ms = std::clamp(telem.history_ms[idx], 0.0f, kMaxMs);
            const float bh = (ms / kMaxMs) * ih;
            if (bh < 0.5f) continue;
            const D3DCOLOR bc = ms <= 17.5f ? Argb(230, 92, 200, 255) : (ms <= 34.0f ? kAmber : kRed);
            Rect(ix + i * barW, iy + ih - bh, std::max(1.0f, barW - 0.5f), bh, bc);
        }
    }

    if (cfg.gameplay_enabled && cfg.present_tracker) {
        const auto& qst = gameplay::GameplayQol::Instance().GetState();
        if (qst.presents_valid) {
            const int left = qst.presents_total - qst.presents_collected;
            const std::string big = Fmt("%d", left);
            const std::string sub = left == 0 ? "ALL PRESENTS FOUND" : Fmt("OF %d PRESENTS LEFT", qst.presents_total);
            if (skin_tex_) {   // v19.2: as the game's own counters
                const float ic = S(26), kN = S(24), kT = S(16);
                const std::string t = left == 0 ? std::string("all presents found") : std::string("presents left");
                const std::string num = left == 0 ? std::string() : big;
                const float nw = left == 0 ? 0.f : GameMeasure(kN, num) + S(7);
                float gx = 0.f, gy = 0.f;
                Place(ic + S(7) + nw + GameMeasure(kT, t), ic, gx, gy);
                SkinSpriteOutlined(skin::kPresentRainbow, gx, gy, ic, ic, kHudLine);
                if (left != 0) GameTextOutlined(kN, gx + ic + S(7), gy + (ic - GameH(kN)) * 0.5f, num, kHudFill, kHudLine);
                GameTextOutlined(kT, gx + ic + S(7) + nw, gy + (ic - GameH(kT)) * 0.5f, t, left == 0 ? kHudDone : kHudFill, kHudLine);
            } else {
            const float w = pad * 2 + Measure(FontId::Heading, big) + S(8) + Measure(FontId::Small, sub);
            float bx = 0.f, by = 0.f;
            Place(w, pillH, bx, by);
            Shadow(bx, by, w, pillH, r, S(6), 60);
            RoundRect(bx, by, w, pillH, r, Argb(200, 14, 19, 29));
            const float bw = Text(FontId::Heading, bx + pad, by + (pillH - FontH(FontId::Heading)) * 0.5f, big, left == 0 ? kGreen : kGold);
            Text(FontId::Small, bx + pad + bw + S(8), by + (pillH - FontH(FontId::Small)) * 0.5f + S(1), sub, kTextMuted);
            }
        }
    }

    if (cfg.gameplay_enabled && cfg.practice_mode && (!core::PluginMain::Instance().GetBuildInfo().is_known_game_build ||
                                                       gameplay::GameplayQol::Instance().GetState().in_level)) {
        const auto& qst = gameplay::GameplayQol::Instance().GetState();
        const double t = qst.practice_elapsed_sec;
        const int mins = static_cast<int>(t / 60.0);
        const double secs = t - mins * 60.0;
        const std::string tm = Fmt("%02d:%05.2f", mins, secs);
        if (skin_tex_) {   // v19.2: the game's font, no box; gold while it runs
            const float kN = S(24), kT = S(16);
            const float nw = GameMeasure(kN, "00:00.00") + S(8);
            float gx = 0.f, gy = 0.f;
            Place(nw + GameMeasure(kT, "timer"), GameH(kN), gx, gy);
            GameTextOutlined(kN, gx, gy, tm, qst.practice_timer_running ? kHudGold : kHudFill, kHudLine);
            GameTextOutlined(kT, gx + nw, gy + (GameH(kN) - GameH(kT)) * 0.5f, "timer", kHudFill, kHudLine);
        } else {
        const char* lbl = "TIMER";
        const float w = pad * 2 + S(14) + Measure(FontId::Small, lbl) + S(8) + Measure(FontId::Heading, "00:00.00");
        float bx = 0.f, by = 0.f;
        Place(w, pillH, bx, by);
        Shadow(bx, by, w, pillH, r, S(6), 60);
        RoundRect(bx, by, w, pillH, r, Argb(200, 14, 19, 29));
        Circle(bx + pad + S(4), by + pillH * 0.5f, S(4), qst.practice_timer_running ? kGreen : kAmber);
        const float lx = bx + pad + S(14);
        const float lw = Text(FontId::Small, lx, by + (pillH - FontH(FontId::Small)) * 0.5f + S(1), lbl, kTextMuted);
        Text(FontId::Heading, lx + lw + S(8), by + (pillH - FontH(FontId::Heading)) * 0.5f, tm, kGold);
        }
    }

    if (!overlay_open && cfg.show_f10_hint && !menu_ever_opened_ && first_frame_time_ >= 0.0 && !menu::Available()) {
        const double age = Now() - first_frame_time_;
        const float fade = static_cast<float>(std::clamp(std::min(age / 0.4, (12.0 - age) / 1.0), 0.0, 1.0));
        if (fade > 0.0f) {
            alpha_mul_ = fade;
            const char* key = input::InputManager::HotkeyDisplayName(input::InputManager::Instance().GetHotkeyVk());
            const char* msg = core::kDefinitive ? "Settings" : "Rewrapped settings";
            const float kw = Measure(FontId::Small, key) + S(12);
            const float w = pad + kw + S(8) + Measure(FontId::Body, msg) + pad;
            const float h = S(32);
            Shadow(m, y, w, h, r, S(6), 70);
            RoundRect(m, y, w, h, r, Argb(215, 14, 19, 29));
            RoundRect(m + pad, y + S(6), kw, h - S(12), S(4), kGold);
            Text(FontId::Small, m + pad + S(6), y + (h - FontH(FontId::Small)) * 0.5f, key, Argb(255, 40, 26, 8));
            Text(FontId::Body, m + pad + kw + S(8), y + (h - FontH(FontId::Body)) * 0.5f, msg, kText);
            alpha_mul_ = 1.0f;
        }
    }
    if (!overlay_open) { if (core::kDefinitive) DrawCheckpoints(device, cfg, W, H); else DrawTravel(W, H); }
    if (const float f = gameplay::pit::Fade(); f > 0.f) Rect(0, 0, W, H, Argb(int(f * 255.f), 0, 0, 0));   // v17.1
    if (!overlay_open && skin_tex_) {
        DrawHazards(W, H);   // v73
        DrawLockOn(W, H);
        DrawHearts(W, H);
        DrawBells(W, H);
        DrawCombo(W, H);
        DrawGhost(W, H);
        DrawPartner(W, H);
        DrawTeam(W, H);
        DrawModeHud(W, H);
        DrawModeResults(W, H);
        DrawRandomNotice(W, H);
    }
    if (!overlay_open && OnTitleScreen()) DrawVersion(W, H);
    if (!overlay_open) DrawShooter(W, H);   // v54
    if (!overlay_open) DrawNight(W, H);     // v60
}

// v54 Blizzard: the crosshair with its hit mark, the lines of the shots, health bottom left, weapon and ammo bottom right,
// in the game's own digits and lettering.
void OverlayRenderer::DrawShooter(float W, float H) {
    const D3DCOLOR kLine = Argb(235, 74, 14, 6), kCream = Argb(255, 255, 246, 230), kGoldC = Argb(255, 255, 214, 96);
    const auto& ui=core::PluginMain::Instance().GetConfig();
    const float hk = game::HudScale(H)*ui.hudSize, cx = std::round(W * 0.5f), cy = std::round(H * 0.5f);
    if (const shooter::Summary s = shooter::GetSummary(); s.show) {   // the level is over: its count, along the bottom
        const auto clock = [](float t) { return Fmt("%d:%02d.%d", int(t) / 60, int(t) % 60, int(t * 10.f) % 10); };
        const std::string a = Fmt("Creatures %d of %d     Hits %d in 100     Time %s", s.down, s.creatures, s.accuracy, clock(s.time).c_str());   // only letters, digits, : and . (every language's font has them)
        const std::string b = s.record ? (s.best > 0.f ? "A new best. Before " + clock(s.best) : std::string("A first best time")) : "Best " + clock(s.best);
        const float px = 28.f * hk;
        GameTextOutlined(px, cx - GameMeasure(px, a) * 0.5f, H - 96.f * hk, a, kCream, kLine);
        GameTextOutlined(px, cx - GameMeasure(px, b) * 0.5f, H - 58.f * hk, b, s.record ? kGoldC : kCream, kLine);
        return;
    }
    // v66: the crosshair as Mod Options > Blizzard > Crosshair has it. Sizes are pixels of a 1080-line picture.
    const auto cross = [&](float x, float y, float cone) {
        const core::ModConfig& c = core::PluginMain::Instance().GetConfig();
        static constexpr int kRgb[6][3] = { { 255, 246, 230 }, { 255, 255, 255 }, { 255, 214, 96 }, { 120, 235, 110 }, { 245, 70, 60 }, { 110, 195, 255 } };
        const int* rgb = kRgb[std::clamp(c.blizzard_cross_colour, 0, 5)];
        const float alpha = std::clamp(c.blizzard_cross_alpha, 20.f, 100.f) / 100.f;
        const D3DCOLOR col = Argb(int(255.f * alpha), rgb[0], rgb[1], rgb[2]), dark = Argb(int(170.f * alpha), 30, 12, 8);
        const float k = H / 1080.f;
        const float th = std::max(1.f, std::round(c.blizzard_cross_thick * k)), len = std::max(2.f, std::round(c.blizzard_cross_size * k));
        const float still = c.blizzard_cross_gap * k;
        const float gap = std::round(c.blizzard_cross_dynamic ? std::max(still, cone + 2.f * k) : still);
        const bool edge = c.blizzard_cross_outline;
        const auto bar = [&](float bx, float by, float w2, float h2) {
            if (edge) Rect(bx - 1.f, by - 1.f, w2 + 2.f, h2 + 2.f, dark);
            Rect(bx, by, w2, h2, col);
        };
        const auto ring = [&](float r, float w, D3DCOLOR cc) {
            constexpr int kN = 40;
            for (int i = 0; i < kN; ++i) {
                const float a0 = float(i) / float(kN) * 6.2831853f, a1 = float(i + 1) / float(kN) * 6.2831853f;
                const float x0 = std::cos(a0), y0 = std::sin(a0), x1 = std::cos(a1), y1 = std::sin(a1);
                Tri(x + x0 * r, y + y0 * r, x + x1 * r, y + y1 * r, x + x1 * (r + w), y + y1 * (r + w), cc);
                Tri(x + x0 * r, y + y0 * r, x + x1 * (r + w), y + y1 * (r + w), x + x0 * (r + w), y + y0 * (r + w), cc);
            }
        };
        const int style = std::clamp(c.blizzard_cross_style, 0, 4);
        if (style <= 1) {
            bar(x - gap - len, y - th * 0.5f, len, th);
            bar(x + gap, y - th * 0.5f, len, th);
            bar(x - th * 0.5f, y - gap - len, th, len);
            bar(x - th * 0.5f, y + gap, th, len);
            if (style == 1) bar(x - th * 0.5f, y - th * 0.5f, th, th);
        } else if (style == 2) {
            const float d = std::max(2.f, std::round(len * 0.5f));
            bar(x - d * 0.5f, y - d * 0.5f, d, d);
        } else if (style == 3) {
            const float r = c.blizzard_cross_dynamic ? std::max(len, cone + 2.f * k) : len;
            if (edge) ring(r - 1.f, th + 2.f, dark);
            ring(r, th, col);
        }
    };
    // "Try it" is running: how long is left.
    if (const float left = menu::TryLeft(); left > 0.f) {
        const std::string t = Fmt("Back to the settings in %d", int(std::ceil(left)));
        const float px = 26.f * hk;
        GameTextOutlined(px, cx - GameMeasure(px, t) * 0.5f, H * 0.16f, t, kCream, kLine);
    }
    const shooter::Hud h = shooter::GetHud();
    if (h.menu || menu::WeaponPanel()) {
        // A menu is open. On the crosshair's own page it is shown in a box at the left, as large as it is in play;
        // a dynamic one opens and closes there.
        // v67: the weapon is in a panel beside the settings window (shooter/viewmodel.cpp draws it): its frame and
        // what it is; on the crosshair's page the crosshair in the middle of a box above it, as large as in play.
        if (shooter::view::Panel p{}; shooter::view::PanelRect(W, H, p)) {
            const float b = std::max(2.f, std::round(3.f * hk));
            const auto frame = [&](float x, float y, float w, float hh) {
                Rect(x - b, y - b, w + 2.f * b, b, kGoldC); Rect(x - b, y + hh, w + 2.f * b, b, kGoldC);
                Rect(x - b, y, b, hh, kGoldC); Rect(x + w, y, b, hh, kGoldC);
                Rect(x - b - 1.f, y - b - 1.f, w + 2.f * b + 2.f, 1.f, kLine); Rect(x - b - 1.f, y + hh + b, w + 2.f * b + 2.f, 1.f, kLine);
            };
            frame(p.x, p.y, p.w, p.h);
            const float px = 20.f * hk;
            const std::string name = shooter::math::Def(shooter::CurrentGun()).name;
            GameTextOutlined(px, p.x + p.w * 0.5f - GameMeasure(px, name) * 0.5f, p.y + p.h + 8.f * hk, name, kCream, kLine);
            const std::string keys = "1 to 8 change weapon";
            GameTextOutlined(px * 0.8f, p.x + p.w * 0.5f - GameMeasure(px * 0.8f, keys) * 0.5f, p.y + p.h + 34.f * hk, keys, kCream, kLine);
            if (menu::BlizzardPage() == 2) {
                const float half = std::min(92.f * hk, p.w * 0.5f), bx = std::round(p.x + p.w * 0.5f), by = std::round(p.y - half - 26.f * hk);
                RectV(bx - half, by - half, 2.f * half, 2.f * half, Argb(255, 30, 48, 96), Argb(255, 206, 216, 234));   // night sky over snow
                frame(bx - half, by - half, 2.f * half, 2.f * half);
                cross(bx, by, (0.5f + 0.5f * std::sin(float(Now()) * 2.4f)) * 16.f * hk);
            }
        }
        return;
    }
    if (!h.show) return;
    // A hit taken: red from the edges.
    if (h.hurt > 0.f) {
        const int a = int(150.f * h.hurt * h.fx);   // v67: as much as the player wants
        const float e = H * 0.22f;
        RectV(0, 0, W, e, Argb(a, 200, 20, 16), Argb(0, 200, 20, 16));
        RectV(0, H - e, W, e, Argb(0, 200, 20, 16), Argb(a, 200, 20, 16));
    }
    // v62: where shots met snow or a wall: a small dark hole with a pale rim, as large as it would look there, fading.
    for (int i = 0; i < h.marks; ++i) {
        float x = 0.f, y = 0.f, tx = 0.f, ty = 0.f;
        bool on = false;
        const shooter::math::V3& at = h.mark[i].at;
        if (!rendering::world_camera::Project({ at.x, at.y, at.z }, W, H, x, y, &on) || !on) continue;
        if (!rendering::world_camera::Project({ at.x, at.y + 0.07f, at.z }, W, H, tx, ty)) continue;
        const float px = std::clamp(std::fabs(y - ty), 1.f, 14.f * hk), fade = std::clamp((8.f - h.mark[i].age) / 3.f, 0.f, 1.f);
        Circle(x, y, px * 1.5f, Argb(int(90.f * fade), 235, 240, 250));
        Circle(x, y, px, Argb(int(200.f * fade), 30, 32, 40));
    }
    // The lines of the last shots, from the muzzle to where they ended.
    float mx = 0.f, my = 0.f;
    if (h.tracers && shooter::view::MuzzleOnScreen(W, H, mx, my)) {
        for (int i = 0; i < h.tracers; ++i) {
            const shooter::Tracer& t = h.tracer[i];
            float ex = 0.f, ey = 0.f;
            if (!rendering::world_camera::Project({ t.to.x, t.to.y, t.to.z }, W, H, ex, ey)) continue;
            const float dx = ex - mx, dy = ey - my, l = std::sqrt(dx * dx + dy * dy);
            if (l < 4.f) continue;
            const float k = 1.f - t.age / 0.07f, w = 2.2f * hk, nx = -dy / l * w, ny = dx / l * w;
            const D3DCOLOR c = Argb(int(190.f * k * h.fx), 255, 240, 190);
            Tri(mx + nx, my + ny, mx - nx, my - ny, ex, ey, c);
        }
    }
    // What flies, and where something just burst: drawn where they are in the world, as large as they would look there.
    {
        const auto size = [&](const shooter::math::V3& at, float metres, float& x, float& y, float& px) {
            float tx = 0.f, ty = 0.f;
            bool on = false;
            if (!rendering::world_camera::Project({ at.x, at.y, at.z }, W, H, x, y, &on) || !on) return false;
            if (!rendering::world_camera::Project({ at.x, at.y + metres, at.z }, W, H, tx, ty)) return false;
            px = std::clamp(std::fabs(y - ty), 2.f, H * 0.6f);
            return true;
        };
        // v71: what lies or runs on the ground, drawn flat on it: a ring of points round its middle, joined.
        {
            const auto ring = [&](const shooter::math::V3& c, float radius, float widthM, D3DCOLOR col) {
                float px[25], py[25];
                bool ok[25];
                for (int k = 0; k <= 24; ++k) {
                    const float a = float(k) * 0.2618f;
                    bool on = false;
                    ok[k] = rendering::world_camera::Project({ c.x + std::cos(a) * radius, c.y + 0.06f, c.z + std::sin(a) * radius }, W, H, px[k], py[k], &on) && on;
                }
                float cx = 0.f, cy = 0.f, tx = 0.f, ty = 0.f;
                if (!rendering::world_camera::Project({ c.x, c.y, c.z }, W, H, cx, cy) || !rendering::world_camera::Project({ c.x, c.y + widthM, c.z }, W, H, tx, ty)) return;
                const float w = std::clamp(std::fabs(cy - ty), 1.5f, 10.f * hk);
                for (int k = 0; k < 24; ++k) {
                    if (!ok[k] || !ok[k + 1]) continue;
                    const float dx = px[k + 1] - px[k], dy = py[k + 1] - py[k], l = std::sqrt(dx * dx + dy * dy);
                    if (l < 0.5f || l > W * 0.5f) continue;
                    const float nx = -dy / l * w, ny = dx / l * w;
                    Tri(px[k] + nx, py[k] + ny, px[k] - nx, py[k] - ny, px[k + 1] + nx, py[k + 1] + ny, col);
                    Tri(px[k + 1] + nx, py[k + 1] + ny, px[k] - nx, py[k] - ny, px[k + 1] - nx, py[k + 1] - ny, col);
                }
            };
            for (int i = 0; i < (h.flat ? h.nZones : 0); ++i) {   // v72: only where the models can't be drawn
                const shooter::ZoneView& z = h.zone[i];
                float x = 0.f, y = 0.f, px = 0.f;
                switch (z.kind) {
                case 0: case 4: {                                  // a red ring, a second one closing in on it; the icicle on its way down
                    ring(z.at, z.radius, 0.10f, Argb(210, 255, 70, 40));
                    ring(z.at, z.radius * (1.f - 0.85f * z.k), 0.06f, Argb(170, 255, 190, 120));
                    const float high = 16.f * (1.f - z.k) * (1.f - z.k);
                    if (size({ z.at.x, z.at.y + high + 0.2f, z.at.z }, 0.5f, x, y, px)) {
                        Tri(x - px * 0.35f, y - px * 2.2f, x + px * 0.35f, y - px * 2.2f, x, y, Argb(235, 190, 228, 255));
                        Tri(x - px * 0.15f, y - px * 2.2f, x + px * 0.15f, y - px * 2.2f, x, y - px * 0.4f, Argb(235, 240, 250, 255));
                    }
                    break;
                }
                case 1: {                                          // it burns: rings that flicker, and flames
                    const float fade = z.k > 0.8f ? (1.f - z.k) / 0.2f : 1.f, fl = 0.85f + 0.15f * std::sin(z.k * 140.f);
                    ring(z.at, z.radius, 0.10f, Argb(int(200.f * fade), 255, 90, 20));
                    ring(z.at, z.radius * 0.62f * fl, 0.08f, Argb(int(170.f * fade), 255, 160, 40));
                    for (int k = 0; k < 6; ++k) {
                        const float a = float(k) * 1.047f + z.k * 3.f, r = z.radius * (0.25f + 0.5f * float(k % 3) / 2.f);
                        if (!size({ z.at.x + std::cos(a) * r, z.at.y + 0.1f, z.at.z + std::sin(a) * r }, 0.55f * fl, x, y, px)) continue;
                        Tri(x - px * 0.45f, y, x + px * 0.45f, y, x, y - px * 1.6f, Argb(int(200.f * fade), 255, 120, 24));
                        Tri(x - px * 0.22f, y, x + px * 0.22f, y, x, y - px * 0.9f, Argb(int(220.f * fade), 255, 226, 120));
                    }
                    break;
                }
                case 2:                                            // the ring that runs out: white, a blue edge before it
                    ring(z.at, z.radius + 0.25f, 0.10f, Argb(150, 150, 205, 255));
                    ring(z.at, z.radius, 0.20f, Argb(225, 240, 248, 255));
                    break;
                default:                                           // spines: a small dark red ring and its points
                    ring(z.at, z.radius, 0.05f, Argb(170, 200, 50, 30));
                    for (int k = 0; k < 5; ++k) {
                        const float a = float(k) * 1.2566f + float(i);
                        if (!size({ z.at.x + std::cos(a) * z.radius * 0.5f, z.at.y, z.at.z + std::sin(a) * z.radius * 0.5f }, 0.28f, x, y, px)) continue;
                        Tri(x - px * 0.2f, y, x + px * 0.2f, y, x, y - px, Argb(235, 120, 40, 26));
                    }
                    break;
                }
            }
        }
        // v68: what creatures throw. Blue-white: the parry key sends it back. Red: step aside. Gold: on its way back.
        for (int i = 0; i < h.nThrown; ++i) {
            const shooter::ThrownView& p = h.thrown[i];
            float x = 0.f, y = 0.f, px = 0.f;
            if (!size(p.at, p.size, x, y, px)) continue;
            if (p.kind == 5) {                                   // v69: a frost shade: a pale glow about it
                Circle(x, y, px * 1.5f, Argb(46, 170, 220, 255));
                Circle(x, y, px * 1.1f, Argb(40, 225, 245, 255));
                continue;
            }
            const bool red = p.kind == 1 || p.kind == 2 || p.kind == 4 || p.kind == 6, own = p.kind <= 2 || p.kind == 6;
            const int r = p.back ? 255 : red ? 255 : 150, g = p.back ? 215 : red ? 70 : 205, b = p.back ? 110 : red ? 30 : 255;
            for (int k = 3; k >= 1; --k) {                       // where it has just been
                float tx = 0.f, ty = 0.f, tp = 0.f;
                const float back = 0.035f * float(k);
                if (!size({ p.at.x - p.vel.x * back, p.at.y - p.vel.y * back, p.at.z - p.vel.z * back }, p.size, tx, ty, tp)) continue;
                Circle(tx, ty, tp * (1.f - 0.2f * float(k)), Argb(int((red ? 110.f : 70.f) / float(k)), r, g, b));
            }
            Circle(x, y, px * 1.9f + 2.f, Argb(70, r, g, b));
            if (!h.flat && own) {                                // v72: the model is there: only a soft light about it
                Circle(x, y, px * 1.6f + 2.f, Argb(red ? 46 : 30, r, g, b));
                continue;
            }
            if (p.kind == 6) {                                   // v71: the rolling snowball: white, a red rim (not to be parried)
                Circle(x, y, px + 3.f, Argb(255, 220, 60, 34));
                Circle(x, y, px, Argb(255, 232, 240, 250));
                Circle(x - px * 0.3f, y - px * 0.3f, px * 0.4f, Argb(255, 255, 255, 255));
            } else if (own) {
                Circle(x, y, px + 1.5f, red ? Argb(255, 90, 14, 8) : Argb(255, 60, 100, 150));
                Circle(x, y, px, red ? Argb(255, 250, 96, 30) : p.back ? Argb(255, 255, 226, 140) : Argb(255, 226, 242, 255));
                Circle(x - px * 0.28f, y - px * 0.30f, px * 0.36f, red ? Argb(230, 255, 214, 150) : Argb(235, 255, 255, 255));
            } else Circle(x, y, px * 1.35f, Argb(90, r, g, b));
        }
        for (int i = 0; i < h.flying; ++i) {
            float x = 0.f, y = 0.f, px = 0.f;
            if (!size(h.fly[i].at, h.fly[i].gun == shooter::math::Gun::Star ? 0.30f : 0.16f, x, y, px)) continue;
            if (h.fly[i].gun == shooter::math::Gun::Star) {   // a gold star, turning
                const float turn = h.fly[i].age * 9.f;
                Circle(x, y, px * 0.9f, Argb(90, 255, 230, 140));
                for (int k = 0; k < 5; ++k) {
                    const float a = turn + float(k) * 1.2566f, b = a + 0.6283f, c = a - 0.6283f;
                    Tri(x + std::cos(a) * px, y + std::sin(a) * px, x + std::cos(b) * px * 0.42f, y + std::sin(b) * px * 0.42f, x + std::cos(c) * px * 0.42f, y + std::sin(c) * px * 0.42f, kGoldC);
                }
                Circle(x, y, px * 0.44f, kGoldC);
                Circle(x, y, px * 0.2f, Argb(255, 255, 250, 225));
            } else {                                          // a red bauble with its gold cap and a shine
                Circle(x, y, px + 1.5f, kLine);
                Circle(x, y, px, Argb(255, 206, 34, 30));
                Circle(x - px * 0.3f, y - px * 0.32f, px * 0.26f, Argb(255, 255, 210, 200));
                Rect(x - px * 0.25f, y - px * 1.3f, px * 0.5f, px * 0.4f, kGoldC);
            }
        }
        for (int i = 0; i < h.blasts; ++i) {
            float x = 0.f, y = 0.f, px = 0.f;
            if (!size(h.blast[i].at, h.blast[i].reach * 0.5f, x, y, px)) continue;
            const float t = h.blast[i].age / 0.35f, grow = 0.25f + 0.75f * std::sqrt(t);
            Circle(x, y, px * grow, Argb(int(150.f * (1.f - t) * h.fx), 255, 226, 150));
            if (h.fx >= 1.f) Circle(x, y, px * grow * 0.55f, Argb(int(220.f * (1.f - t) * (1.f - t)), 255, 252, 235));   // the white heart of it: only at full
        }
    }
    // v62: behind the scope: everything dark but a round window, with its fine cross and a mark for the range.
    if (h.scope > 0.01f) {
        const float R = H * 0.46f;
        const D3DCOLOR dark = Argb(int(255.f * h.scope), 6, 8, 12), soft = Argb(0, 6, 8, 12);
        Rect(0, 0, cx - R, H, dark);
        Rect(cx + R, 0, W - (cx + R), H, dark);
        Rect(cx - R, 0, 2.f * R, cy - R, dark);
        Rect(cx - R, cy + R, 2.f * R, H - (cy + R), dark);
        const auto TriG = [&](float ax, float ay, float bx, float by, float qx, float qy, D3DCOLOR ca, D3DCOLOR cb, D3DCOLOR cq) {
            UseTex(atlas_);
            const float u = (white_.u0 + white_.u1) * 0.5f, v = (white_.v0 + white_.v1) * 0.5f;
            verts_.push_back(Vertex{ ax - 0.5f, ay - 0.5f, 0.0f, 1.0f, ca, u, v });
            verts_.push_back(Vertex{ bx - 0.5f, by - 0.5f, 0.0f, 1.0f, cb, u, v });
            verts_.push_back(Vertex{ qx - 0.5f, qy - 0.5f, 0.0f, 1.0f, cq, u, v });
        };
        constexpr int seg = 128;
        for (int i = 0; i < seg; ++i) {      // the corners between the square and the circle, and a soft inner edge
            const float a0 = 6.2831853f * float(i) / float(seg), a1 = 6.2831853f * float(i + 1) / float(seg);
            const float c0 = std::cos(a0), s0 = std::sin(a0), c1 = std::cos(a1), s1 = std::sin(a1);
            const float k0 = 1.f / std::max(std::fabs(c0), std::fabs(s0)), k1 = 1.f / std::max(std::fabs(c1), std::fabs(s1));
            const float x0 = cx + c0 * R, y0 = cy + s0 * R, x1 = cx + c1 * R, y1 = cy + s1 * R;
            const float X0 = cx + c0 * R * k0 * 1.01f, Y0 = cy + s0 * R * k0 * 1.01f, X1 = cx + c1 * R * k1 * 1.01f, Y1 = cy + s1 * R * k1 * 1.01f;
            Tri(x0, y0, X0, Y0, X1, Y1, dark);
            Tri(x0, y0, X1, Y1, x1, y1, dark);
            const float r2 = R * 0.90f, u0 = cx + c0 * r2, v0 = cy + s0 * r2, u1 = cx + c1 * r2, v1 = cy + s1 * r2;
            TriG(x0, y0, x1, y1, u0, v0, dark, dark, soft);
            TriG(x1, y1, u1, v1, u0, v0, dark, soft, soft);
            if (ui.blizzard_style==0) {
                // A narrow brass lip outside the sight, lit from the upper left.
                const float shine=.5f-.35f*(s0+c0);
                const auto edge=Argb(int(h.scope*225),int(151+98*shine),int(83+121*shine),int(29+82*shine));
                const auto bevel=Argb(int(h.scope*235),83,43,23);
                const float outer=R+std::max(2.f,4.f*hk);
                const float ax=cx+c0*outer, ay=cy+s0*outer, bx=cx+c1*outer, by=cy+s1*outer;
                TriG(x0,y0,ax,ay,bx,by,edge,bevel,bevel);
                TriG(x0,y0,bx,by,x1,y1,edge,bevel,edge);
            }
        }
        const D3DCOLOR line = Argb(int(230.f * h.scope), 10, 12, 16);
        const float th = std::max(1.f, std::round(1.2f * hk)), thick = std::max(2.f, std::round(3.5f * hk)), gap = R * 0.10f;
        Rect(cx - R, cy - th * 0.5f, R - gap, th, line);  Rect(cx + gap, cy - th * 0.5f, R - gap, th, line);
        Rect(cx - th * 0.5f, cy - R, th, R - gap, line);  Rect(cx - th * 0.5f, cy + gap, th, R - gap, line);
        Rect(cx - R, cy - thick * 0.5f, R * 0.45f, thick, line);  Rect(cx + R * 0.55f, cy - thick * 0.5f, R * 0.45f, thick, line);
        Rect(cx - thick * 0.5f, cy + R * 0.55f, thick, R * 0.45f, line);
        if (ui.blizzard_style==0) {
            // Echo the four-point stars on the telescope at the outer rim.
            const float r=R+std::max(1.f,2.f*hk);
            const auto gilt=Argb(int(245*h.scope),255,214,120);
            for (float side:{-1.f,1.f}) {
                const float x=cx+side*r, y=cy+side*r;
                Tri(x-12*hk,cy,x,cy-4*hk,x,cy+4*hk,gilt);
                Tri(x+12*hk,cy,x,cy-4*hk,x,cy+4*hk,gilt);
                Tri(cx,y-12*hk,cx-4*hk,y,cx+4*hk,y,gilt);
                Tri(cx,y+12*hk,cx-4*hk,y,cx+4*hk,y,gilt);
            }
            for(int i=1;i<=4;++i) {
                const float half=(i%2?4.f:7.f)*hk;
                Rect(cx-half,cy+R*(.1f+.09f*i)-th*.5f,2*half,th,line);
            }
        }
        const float dot=ui.blizzard_style==0 ? std::max(1.5f,1.7f*hk) : 1.f;
        if (ui.blizzard_style==0) Circle(cx,cy,dot+1.f,line);
        Rect(cx-dot,cy-dot,2.f*dot,2.f*dot,Argb(int(255.f*h.scope),255,78,47));
    }
    // The crosshair (v66: as it is set), a gold cross over it when a shot hits, red for the last one.
    // v62: it stands as far open as the next shot may fall (the cone at this view's angle).
    {
        const float cone = std::tan(std::clamp(h.spread, 0.f, 20.f) * 0.0174533f) / std::tan(std::clamp(h.fov, 5.f, 120.f) * 0.5f * 0.0174533f) * H * 0.5f;
        if (h.scope < 0.5f) cross(cx, cy, cone);
        if (ui.hitMarkers && h.hit > 0.f) {
            // A hit in the head: the cross is larger and white-hot, with a second one inside it.
            const D3DCOLOR c = h.kill ? Argb(int(255.f * h.hit), 235, 50, 40) : h.head ? Argb(int(255.f * h.hit), 255, 250, 235) : Argb(int(255.f * h.hit), 255, 214, 96);
            const float big = h.head && h.fx >= 1.f ? 1.45f : 1.f;
            const float a = (9.f + 5.f * (1.f - h.hit)) * hk * big, b = a + 8.f * hk * big, w = 1.6f * hk * big;
            for (int q = 0; q < 4; ++q) {
                const float sx = q & 1 ? 1.f : -1.f, sy = q & 2 ? 1.f : -1.f;
                Tri(cx + sx * a - sy * w, cy + sy * a + sx * w, cx + sx * a + sy * w, cy + sy * a - sx * w, cx + sx * b, cy + sy * b, c);
                if (h.head) Tri(cx + sx * a * 0.45f - sy * w, cy + sy * a * 0.45f + sx * w, cx + sx * a * 0.45f + sy * w, cy + sy * a * 0.45f - sx * w, cx + sx * a * 0.8f, cy + sy * a * 0.8f, Argb(int(255.f * h.hit), 235, 50, 40));
            }
        }
        // v113: the dash: two short strokes left and right under the crosshair, filling while it rests; gold and wider for
        // a moment when a kill gives it back. Nothing while it is ready.
        if (h.dash >= 0.f) {
            const float grow = 1.f + 0.5f * h.dashBack, sw = 17.f * hk * grow, sh = std::max(2.f, 2.6f * hk * grow), sy = cy + 32.f * hk, gap = 3.f * hk;
            const D3DCOLOR full = h.dashBack > 0.f ? Argb(int(235.f * std::min(1.f, h.dashBack * 1.6f)), 255, 214, 96) : Argb(190, 236, 240, 246);
            for (const float side : { -1.f, 1.f }) {
                const float x = side < 0.f ? cx - gap - sw : cx + gap;
                if (h.dashBack <= 0.f) Rect(x - 1.f, sy - 1.f, sw + 2.f, sh + 2.f, Argb(110, 20, 14, 12));
                const float w = sw * std::clamp(h.dash, 0.f, 1.f);
                Rect(side < 0.f ? x + sw - w : x, sy, w, sh, full);
            }
        }
        // The clip being changed: a thin bar that fills under the crosshair.
        if (h.reload >= 0.f) {
            const float bw = 90.f * hk, bh = std::max(3.f, 4.f * hk), by = cy + 46.f * hk;
            Rect(cx - bw * 0.5f - 1.f, by - 1.f, bw + 2.f, bh + 2.f, Argb(170, 30, 12, 8));
            Rect(cx - bw * 0.5f, by, bw * h.reload, bh, kGoldC);
        }
    }
    // v61: danger around the crosshair. A creature about to strike is a red wedge on a ring, where it is (the top is
    // ahead, the bottom behind him); one already running at him is larger and blinks. A hit taken leaves a broad dark
    // red wedge on the side it came from while the red of the edges fades.
    {
        const auto wedge = [&](float angle, float radius, float len, float half, D3DCOLOR c) {
            const float a = angle * 0.0174533f, sx = std::sin(a), sy = -std::cos(a);
            const float bx = cx + sx * radius, by = cy + sy * radius, px = -sy * half, py = sx * half;
            Tri(bx + px, by + py, bx - px, by - py, cx + sx * (radius + len), cy + sy * (radius + len), c);
        };
        const float ring = H * 0.17f;
        for (int i = 0; ui.damageArrows && i < h.threats; ++i) {
            const shooter::Hud::Threat& t = h.threat[i];
            const float blink = t.striking ? 0.6f + 0.4f * std::sin(float(Now()) * 26.f) : 1.f;
            const float close = std::clamp(1.3f - t.dist / 12.f, 0.55f, 1.f);
            const float len = (t.striking ? 30.f : 20.f) * hk * close, half = (t.striking ? 17.f : 12.f) * hk * close;
            wedge(t.angle, ring - 2.f * hk, len + 4.f * hk, half + 3.f * hk, Argb(int(200.f * blink), 60, 8, 4));
            wedge(t.angle, ring, len, half, Argb(int(240.f * blink), 240, 52, 36));
        }
        if (ui.damageArrows && h.hurt > 0.f) wedge(h.hurtFrom, ring + 34.f * hk, 26.f * hk, 44.f * hk, Argb(int(220.f * h.hurt), 170, 16, 12));
    }
    // v61: the weapon this level hides, as a small count over the health until it is found.
    alpha_mul_=ui.hudAlpha;
    // Health with a heart, armour with a shield: two numbers of one kind on one line (v63).
    {
        const float y = H - 74.f * hk, size = 62.f * hk;
        const float beat = h.health <= 25 ? 1.f + 0.1f * std::sin(float(Now()) * 8.f) : 1.f;
        HudIcon(h.health > 0 ? hudart::kHeart : hudart::kHeartLost, 52.f * hk, y + 24.f * hk, size * beat, size * beat);
        const std::string n = Fmt("%d", h.health);
        HudNumber(h.health <= 25 ? hudart::kRed : hudart::kGreen, n, 92.f * hk, y, hk);
        if (h.armour > 0) {
            // The shield: drawn here (the game's pictures have none), in the HUD's own gold with its dark edge.
            const float sx = 92.f * hk + hudart::Measure(n) * hk + 44.f * hk, sy = y + 24.f * hk, r = 21.f * hk;
            HudIcon(hudart::kShield, sx, sy, size, size);
            HudNumber(hudart::kGold, Fmt("%d", h.armour), sx + r + 10.f * hk, y + 12.f * hk, hk * 0.78f);
        }
    }
    // What was just found, over the weapon; a new weapon in large letters under the crosshair.
    if (h.noteAge < 2.5f && h.note[0]) {
        alpha_mul_ = std::clamp((2.5f - h.noteAge) / 0.4f, 0.f, 1.f);
        const float px = (h.noteBig ? 40.f : 24.f) * hk * (h.noteBig ? 1.f + 0.2f * std::max(0.f, 1.f - h.noteAge / 0.25f) : 1.f);
        const float w = GameMeasure(px, h.note);
        if (h.noteBig) GameTextOutlined(px, cx - w * 0.5f, H * 0.66f, h.note, kGoldC, kLine);
        else GameTextOutlined(px, W - 40.f * hk - w, H - 142.f * hk, h.note, kGoldC, kLine);
        alpha_mul_ = 1.f;
    }
    // v63: the weapons he has, for a moment after a change: a short list up the right side, each a small outline with
    // its number; the one in his hands in gold with its name.
    if (h.bar < ui.barTime) {
        alpha_mul_ = ui.hudAlpha*std::clamp((ui.barTime - h.bar) / 0.3f, 0.f, 1.f);
        const float rowH = 34.f * hk, rowW = 132.f * hk, right = W - 40.f * hk;
        int n = 0;
        for (int g = 0; g < int(shooter::math::Gun::Count); ++g) n += (h.have >> g) & 1;
        float y = H - 150.f * hk - float(n) * rowH;
        for (int g = 0; g < int(shooter::math::Gun::Count); ++g) {
            if (!((h.have >> g) & 1)) continue;
            const bool cur = shooter::math::Gun(g) == h.gun, ok = ((h.ready >> g) & 1) != 0;
            const float x = right - rowW - (cur ? 14.f * hk : 0.f);
            RoundRect(x, y + 2.f * hk, rowW + (cur ? 14.f * hk : 0.f), rowH - 4.f * hk, 6.f * hk, cur ? Argb(225, 70, 26, 10) : Argb(183, 30, 14, 8));
            const D3DCOLOR c = cur ? kGoldC : ok ? kCream : Argb(255, 199, 183, 167);
            GameText(20.f * hk, x + 9.f * hk, y + 5.f * hk, Fmt("%d", g + 1), c);
            const float k = 0.92f * hk, ox = x + 30.f * hk + (cur ? 8.f * hk : 0.f), oy = y + 3.f * hk;
            // Miniatures share the same 100 by 30 canvas and point left.
            const auto tone=[&](D3DCOLOR paint){return cur||ok ? paint : paint==0xffffcc64 || paint==kCream ? 0xffede2d3u : 0xffad9d91u;};
            const D3DCOLOR gold=tone(0xffffcc64), red=tone(0xffec5051), pine=tone(0xff40bc98),
                frost=tone(0xff8bdbfa), white=tone(kCream), wood=tone(0xffd99560);
            const auto bar=[&](float x0,float y0,float x1,float y1,float width,D3DCOLOR ink){
                const float dx=x1-x0,dy=y1-y0,f=.5f*width*k/std::sqrt(dx*dx+dy*dy);
                const float u=dy*f,v=-dx*f,ax=ox+x0*k,ay=oy+y0*k,bx=ox+x1*k,by=oy+y1*k;
                Tri(ax+u,ay+v,ax-u,ay-v,bx+u,by+v,ink);
                Tri(ax-u,ay-v,bx-u,by-v,bx+u,by+v,ink);
            };
            const auto dot=[&](float x0,float y0,float radius,D3DCOLOR ink){
                Circle(ox+k*x0,oy+k*y0,k*radius,ink);
            };
            const auto stock=[&](float x0){
                bar(x0,13,91,17,8,wood); bar(90,11,90,24,4,gold);
                bar(x0,10,89,14,2,white);
            };
            const auto grip=[&](float x0){
                bar(x0,14,x0+4,27,8,wood); bar(x0-1,26,x0+9,26,2,gold);
                bar(x0-10,15,x0-8,20,2,gold);bar(x0-8,20,x0,20,2,gold);
            };
            if(cur) {
                RoundRect(x,y+2*hk,4*hk,rowH-4*hk,2*hk,kGoldC);
                Rect(ox,oy+28*k,96*k,hk,Argb(160,255,199,85));
            }
            switch(shooter::math::Gun(g)){
            case shooter::math::Gun::Sack:
                for(int j=0;j<12;++j){
                    const float t=j*.2617994f;
                    bar(23-9*std::sin(t),15+9*std::cos(t),23-9*std::sin(t+.2617994f),
                        15+9*std::cos(t+.2617994f),6,j%4<2?white:red);
                }
                bar(22,6,84,13,6,white);
                for(int j=0;j<7;++j) bar(25+9.f*j,3+j,28+9.f*j,10+j,4,red);
                bar(60,4,68,19,4,pine);bar(68,4,60,19,4,pine);dot(64,11,3,gold);
                break;
            case shooter::math::Gun::Pistol:
                grip(69);bar(10,9,40,9,7,pine);bar(14,6,14,13,2,gold);
                bar(35,5,35,13,3,gold);bar(39,10,81,10,11,red);
                bar(39,15,80,15,2,gold);bar(41,6,77,6,2,white);
                for(int j=0;j<3;++j) bar(70+3*j,8,72+3*j,13,1.5f,gold);
                break;
            case shooter::math::Gun::Smg:
                grip(61);bar(33,13,31,27,9,pine);bar(7,10,26,10,5,gold);
                bar(19,11,73,11,11,red);bar(21,7,70,7,2,white);
                dot(49,13,8,gold);dot(49,13,5,pine);dot(49,13,2,white);
                bar(73,10,89,14,3,gold);bar(89,11,89,21,3,gold);break;
            case shooter::math::Gun::Rifle:
                stock(66);grip(59);bar(3,10,52,10,4,white);bar(22,11,69,11,8,pine);
                bar(42,13,37,26,9,red);bar(45,5,65,5,4,gold);
                bar(26,8,26,15,3,gold);bar(5,7,5,13,4,gold);break;
            case shooter::math::Gun::Shotgun:
                stock(57);bar(4,9,62,9,5,white);bar(5,14,63,14,4,gold);
                bar(18,16,42,16,8,wood);bar(44,12,66,12,12,red);
                for(int j=0;j<4;++j) bar(21+6*j,12,21+6*j,20,2,gold);
                bar(51,17,54,22,3,gold);break;
            case shooter::math::Gun::Icicle:
                stock(65);grip(57);bar(34,13,72,13,8,pine);
                Tri(ox,oy+12*k,ox+41*k,oy+6*k,ox+41*k,oy+17*k,frost);
                bar(13,11,39,8,2,white);bar(39,6,39,18,4,gold);
                bar(46,5,69,5,5,frost);bar(48,2,48,10,4,gold);break;
            case shooter::math::Gun::Bauble:
                grip(60);bar(25,12,84,12,9,pine);bar(10,12,35,12,16,red);
                bar(10,2,10,22,5,gold);bar(32,3,32,21,4,gold);
                dot(45,13,11,gold);dot(45,13,9,red);dot(42,10,3,white);break;
            case shooter::math::Gun::Star:
                grip(59);bar(22,13,83,13,10,red);bar(33,8,75,8,3,white);
                bar(78,5,78,21,5,pine);
                for(int j=0;j<5;++j){
                    const float t=j*1.256637f;
                    bar(22,14,22+12*std::sin(t),14-12*std::cos(t),6,gold);
                }
                dot(22,14,4,white);break;
            default: break;
            }
            if (cur && !(h.noteBig && h.noteAge < 2.5f)) {
                const char* name = shooter::math::Def(h.gun).name;
                GameTextOutlined(20.f * hk, x - 10.f * hk - GameMeasure(20.f * hk, name), y + 5.f * hk, name, kGoldC, kLine);
            }
            y += rowH;
        }
        alpha_mul_ = 1.f;
    }
    // The weapon and what is left for it.
    {
        const float y = H - 74.f * hk;
        // v62: with clips the large number is what is in the clip, and the store stands small beside it.
        const bool clip = h.clip >= 0;
        const int big = clip ? h.clip : h.ammo;
        const std::string n = big < 0 ? std::string() : Fmt("%d", big);
        const std::string store = clip && h.ammo >= 0 ? Fmt("%d", h.ammo) : std::string();
        const float storeW = store.empty() ? 0.f : GameMeasure(26.f * hk, store) + 12.f * hk;
        const char* name = shooter::math::Def(h.gun).name;
        const float nameW = GameMeasure(24.f * hk, name);
        if (!n.empty()) HudNumber(big == 0 ? hudart::kRed : hudart::kGold, n, W - 40.f * hk - storeW - hudart::Measure(n) * hk, y, hk);
        if (!store.empty()) GameTextOutlined(26.f * hk, W - 40.f * hk - storeW + 12.f * hk, y + 14.f * hk, store, h.ammo == 0 ? Argb(255, 235, 80, 60) : kCream, kLine);
        if (h.bar >= ui.barTime) GameTextOutlined(20.f * hk, W - 40.f * hk - GameMeasure(20.f * hk, name), y - (n.empty() ? -10.f : 26.f) * hk, name, kCream, kLine);
        (void)nameW;
    }
    alpha_mul_=1.f;
}

// v60 Long Night: what is drawn at places in the world (the swing's sweep, the ring, snowballs, what lies about with its
// name, the creatures' health, the numbers of the hits), the pointer, and along the bottom his health and spirit as two
// globes with the five things he can do between them. The bag is a sheet of the game's parchment.
struct NightHudRef { const night::Hud& h; };
namespace {
D3DCOLOR NightRarity(int rarity, int a = 255) {
    switch (rarity) {
    case 1: return D3DCOLOR_ARGB(a, 122, 184, 255);
    case 2: return D3DCOLOR_ARGB(a, 255, 214, 96);
    case 3: return D3DCOLOR_ARGB(a, 255, 138, 56);
    default: return D3DCOLOR_ARGB(a, 255, 246, 230);
    }
}
}

void OverlayRenderer::DrawNight(float W, float H) {
    night::SetScreen(W, H);
    const night::Hud h = night::GetHud();
    if (!h.show) return;
    namespace wc = rendering::world_camera;
    namespace nr = night::rules;
    const D3DCOLOR kLine = Argb(235, 30, 14, 12), kCream = Argb(255, 255, 246, 230), kGoldC = Argb(255, 255, 214, 96);
    const float hk = game::HudScale(H), cx = std::round(W * 0.5f);
    const bool preview = night::Preview() != 0;
    auto at = [&](const nr::V3& p, float& x, float& y) {
        if (preview) { x = W * 0.5f + (p.x - 0.f) * 40.f; y = H * 0.5f - p.z * 24.f - p.y * 30.f; return true; }
        bool on = false;
        return wc::Project({ p.x, p.y, p.z }, W, H, x, y, &on) && on;
    };
    auto band = [&](const nr::V3& c, float r0, float r1, float from, float to, int parts, D3DCOLOR col) {   // a piece of a ring lying on the floor
        float px0 = 0, py0 = 0, qx0 = 0, qy0 = 0;
        bool have = false;
        for (int i = 0; i <= parts; ++i) {
            const float a = (from + (to - from) * float(i) / float(parts)) * 0.017453292f;
            float px = 0, py = 0, qx = 0, qy = 0;
            const bool ok = at({ c.x + std::sin(a) * r0, c.y, c.z + std::cos(a) * r0 }, px, py) && at({ c.x + std::sin(a) * r1, c.y, c.z + std::cos(a) * r1 }, qx, qy);
            if (ok && have) { Tri(px0, py0, qx0, qy0, px, py, col); Tri(qx0, qy0, qx, qy, px, py, col); }
            have = ok;
            px0 = px; py0 = py; qx0 = qx; qy0 = qy;
        }
    };
    if (h.hurt > 0.f) {
        const int a = int(140.f * h.hurt);
        const float e = H * 0.2f;
        RectV(0, 0, W, e, Argb(a, 200, 20, 16), Argb(0, 200, 20, 16));
        RectV(0, H - e, W, e, Argb(0, 200, 20, 16), Argb(a, 200, 20, 16));
    }
    // The sweep of a swing and the ring, on the floor around him.
    for (int i = 0; i < h.arcs; ++i) {
        const night::Arc& a = h.arc[i];
        const float t = std::clamp(a.age / 0.25f, 0.f, 1.f);
        if (a.ring) {
            const float r = a.reach * (0.25f + 0.75f * std::sqrt(t));
            band(a.at, r * 0.82f, r, 0.f, 360.f, 40, Argb(int(200.f * (1.f - t)), 170, 220, 255));
            band(a.at, r * 0.55f, r * 0.82f, 0.f, 360.f, 40, Argb(int(90.f * (1.f - t)), 200, 235, 255));
        } else {
            const float sweep = a.half * (2.f * std::min(1.f, t * 2.2f) - 1.f);   // it passes from one side to the other
            band(a.at, a.reach * 0.45f, a.reach, a.yaw - a.half, a.yaw + sweep, 14, Argb(int(150.f * (1.f - t)), 255, 250, 235));
            band(a.at, a.reach * 0.9f, a.reach, a.yaw - a.half, a.yaw + sweep, 14, Argb(int(230.f * (1.f - t)), 255, 255, 255));
        }
    }
    // What lies about: a beam of its colour and its name.
    for (int i = 0; i < h.drops; ++i) {
        const night::Drop& d = h.drop[i];
        float x, y, tx, ty;
        if (!at(d.at, x, y) || !at({ d.at.x, d.at.y + 2.6f, d.at.z }, tx, ty)) continue;
        const float grow = std::min(1.f, d.age / 0.25f), top = y + (ty - y) * grow, w = (3.f + 2.f * float(d.rarity)) * hk;
        const float pulse = 0.75f + 0.25f * std::sin(float(Now()) * 4.f + float(i));
        RectV(x - w, top, 2.f * w, y - top, NightRarity(d.rarity, 0), NightRarity(d.rarity, int(170.f * pulse)));
        Circle(x, y, 7.f * hk, kLine);
        Circle(x, y, 5.f * hk, NightRarity(d.rarity));
        const float px = 20.f * hk, tw = GameMeasure(px, d.name);
        GameTextOutlined(px, x - tw * 0.5f, top - 26.f * hk, d.name, NightRarity(d.rarity), kLine);
    }
    for (int i = 0; i < h.balls; ++i) {
        float x, y, tx, ty;
        if (!at(h.ball[i], x, y) || !at({ h.ball[i].x, h.ball[i].y + 0.3f, h.ball[i].z }, tx, ty)) continue;
        const float r = std::clamp(std::fabs(y - ty), 3.f, 30.f);
        Circle(x, y, r + 1.5f, Argb(200, 60, 80, 110));
        Circle(x, y, r, Argb(255, 245, 250, 255));
    }
    // The creatures he has hit: what is left of them.
    for (int i = 0; i < h.bars; ++i) {
        const night::FoeBar& b = h.bar[i];
        float x, y;
        if (!at({ b.at.x, b.at.y + (b.big ? 1.9f : 1.3f), b.at.z }, x, y)) continue;
        const float w = (b.big ? 84.f : 52.f) * hk, hh = (b.big ? 8.f : 6.f) * hk;
        Rect(x - w * 0.5f - 2.f, y - 2.f, w + 4.f, hh + 4.f, kLine);
        Rect(x - w * 0.5f, y, w, hh, Argb(255, 70, 20, 18));
        Rect(x - w * 0.5f, y, w * std::clamp(b.left, 0.f, 1.f), hh, b.big ? Argb(255, 255, 150, 40) : Argb(255, 226, 52, 40));
    }
    for (int i = 0; i < h.numbers; ++i) {
        const night::Number& n = h.number[i];
        float x, y;
        if (!at({ n.at.x, n.at.y + n.age * 1.4f, n.at.z }, x, y)) continue;
        alpha_mul_ = std::clamp((0.9f - n.age) / 0.3f, 0.f, 1.f);
        const float px = (n.hard ? 34.f : 24.f) * hk * (1.f + 0.4f * std::max(0.f, 1.f - n.age / 0.12f));
        const std::string s = Fmt("%d", n.amount);
        GameTextOutlined(px, x - GameMeasure(px, s) * 0.5f, y - px, s, n.his ? Argb(255, 255, 90, 70) : n.hard ? kGoldC : kCream, kLine);
        alpha_mul_ = 1.f;
    }
    if (h.pointer && !h.bag) {   // the pointer: a ring with a point
        const float r = 11.f * hk;
        for (int k = 0; k < 16; ++k) {
            const float a = float(k) * 0.3927f, b2 = a + 0.3927f;
            Tri(h.px + std::cos(a) * (r + 2.f), h.py + std::sin(a) * (r + 2.f), h.px + std::cos(b2) * (r + 2.f), h.py + std::sin(b2) * (r + 2.f), h.px + std::cos(a) * (r - 3.f), h.py + std::sin(a) * (r - 3.f), kLine);
            Tri(h.px + std::cos(a) * r, h.py + std::sin(a) * r, h.px + std::cos(b2) * r, h.py + std::sin(b2) * r, h.px + std::cos(a + 0.2f) * (r - 2.f), h.py + std::sin(a + 0.2f) * (r - 2.f), kCream);
        }
        Circle(h.px, h.py, 3.5f * hk, kLine);
        Circle(h.px, h.py, 2.f * hk, kCream);
    }
    // The place and how many are left, small, at the top.
    {
        const std::string s = h.foesAll ? Fmt("%s   %d of %d left", h.place, h.foes, h.foesAll) : std::string(h.place);
        const float px = 22.f * hk;
        GameTextOutlined(px, cx - GameMeasure(px, s) * 0.5f, 14.f * hk, s, kCream, kLine);
    }
    // The two globes.
    auto globe = [&](float gx, float gy, float r, float part, D3DCOLOR deep, D3DCOLOR bright, const std::string& text) {
        Circle(gx, gy, r + 5.f * hk, kLine);
        Circle(gx, gy, r + 2.f * hk, Argb(255, 96, 78, 60));
        Circle(gx, gy, r, Argb(255, 26, 20, 24));
        const int rows = 36;
        const float top = gy + r - 2.f * r * std::clamp(part, 0.f, 1.f), rh = 2.f * r / float(rows);
        for (int k = 0; k < rows; ++k) {
            const float y0 = gy - r + rh * float(k), y1 = y0 + rh;
            if (y1 <= top) continue;
            const float ym = std::max(y0, top), mid = (ym + y1) * 0.5f - gy, half = std::sqrt(std::max(0.f, r * r - mid * mid));
            const float f = float(k) / float(rows - 1);
            const D3DCOLOR c = D3DCOLOR_ARGB(255, int(((bright >> 16) & 255) * (1.f - f) + ((deep >> 16) & 255) * f), int(((bright >> 8) & 255) * (1.f - f) + ((deep >> 8) & 255) * f),
                                             int((bright & 255) * (1.f - f) + (deep & 255) * f));
            Rect(gx - half, ym, 2.f * half, y1 - ym + 0.5f, c);
        }
        Circle(gx - r * 0.38f, gy - r * 0.42f, r * 0.16f, Argb(70, 255, 255, 255));
        const float px = 24.f * hk;
        GameTextOutlined(px, gx - GameMeasure(px, text) * 0.5f, gy - px * 0.55f, text, kCream, kLine);
    };
    const float gr = 56.f * hk, gy = H - 78.f * hk, box = 56.f * hk, gap = 8.f * hk, barW = 5.f * box + 4.f * gap, bx = cx - barW * 0.5f, by = H - 96.f * hk;
    const float beat = h.health * 4 <= h.healthMost ? 1.f + 0.05f * std::sin(float(Now()) * 9.f) : 1.f;
    globe(bx - gr - 34.f * hk, gy, gr * beat, float(h.health) / float(std::max(1, h.healthMost)), Argb(255, 120, 10, 14), Argb(255, 236, 54, 44), Fmt("%d", h.health));
    globe(bx + barW + gr + 34.f * hk, gy, gr, float(h.spirit) / float(std::max(1, h.spiritMost)), Argb(255, 16, 44, 130), Argb(255, 84, 170, 255), Fmt("%d", h.spirit));
    // What he can do: a box each, dark while it waits, its key under it.
    static const char* const kPadKey[int(nr::Skill::Count)] = { "X", "B", "Y", "A", "LB" };
    for (int s = 0; s < int(nr::Skill::Count); ++s) {
        const float x = bx + float(s) * (box + gap), mx = x + box * 0.5f, my = by + box * 0.5f;
        const bool ok = h.can[s];
        RoundRect(x - 3.f, by - 3.f, box + 6.f, box + 6.f, 8.f * hk, kLine);
        RoundRect(x, by, box, box, 6.f * hk, Argb(255, 58, 48, 62), Argb(255, 34, 28, 40));
        const D3DCOLOR ink = ok ? kCream : Argb(255, 120, 110, 110);
        switch (nr::Skill(s)) {
        case nr::Skill::Swing:   // the sweep
            for (int k = 0; k < 6; ++k) {
                const float a = -2.3f + float(k) * 0.32f, b2 = a + 0.32f, r1 = box * 0.36f, r0 = box * (0.10f + 0.035f * float(k));
                Tri(mx + std::cos(a) * r1, my + 6.f * hk + std::sin(a) * r1, mx + std::cos(b2) * r1, my + 6.f * hk + std::sin(b2) * r1, mx + std::cos(a) * r0, my + 6.f * hk + std::sin(a) * r0, ink);
                Tri(mx + std::cos(b2) * r1, my + 6.f * hk + std::sin(b2) * r1, mx + std::cos(b2) * r0, my + 6.f * hk + std::sin(b2) * r0, mx + std::cos(a) * r0, my + 6.f * hk + std::sin(a) * r0, ink);
            }
            break;
        case nr::Skill::Throw:
            Circle(mx + 4.f * hk, my - 2.f * hk, box * 0.2f, ink);
            Tri(mx - box * 0.34f, my + box * 0.22f, mx - box * 0.05f, my + box * 0.02f, mx - box * 0.12f, my + box * 0.16f, ink);
            break;
        case nr::Skill::Ring:
            for (int k = 0; k < 16; ++k) {
                const float a = float(k) * 0.3927f, b2 = a + 0.3927f, r1 = box * 0.34f, r0 = box * 0.24f;
                Tri(mx + std::cos(a) * r1, my + std::sin(a) * r1, mx + std::cos(b2) * r1, my + std::sin(b2) * r1, mx + std::cos(a) * r0, my + std::sin(a) * r0, ok ? Argb(255, 150, 210, 255) : ink);
                Tri(mx + std::cos(b2) * r1, my + std::sin(b2) * r1, mx + std::cos(b2) * r0, my + std::sin(b2) * r0, mx + std::cos(a) * r0, my + std::sin(a) * r0, ok ? Argb(255, 150, 210, 255) : ink);
            }
            Circle(mx, my, box * 0.07f, ink);
            break;
        case nr::Skill::Dash:
            for (int k = 0; k < 2; ++k) {
                const float ox = mx - box * 0.18f + float(k) * box * 0.24f;
                Tri(ox - box * 0.1f, my - box * 0.22f, ox + box * 0.14f, my, ox - box * 0.1f, my + box * 0.22f, ink);
            }
            break;
        default:   // the cup
            Rect(mx - box * 0.2f, my - box * 0.12f, box * 0.34f, box * 0.34f, ok ? Argb(255, 214, 120, 70) : ink);
            Rect(mx + box * 0.14f, my - box * 0.04f, box * 0.1f, box * 0.05f, ink);
            Rect(mx + box * 0.2f, my - box * 0.04f, box * 0.05f, box * 0.2f, ink);
            Rect(mx + box * 0.14f, my + box * 0.12f, box * 0.1f, box * 0.05f, ink);
            Rect(mx - box * 0.2f, my - box * 0.12f, box * 0.34f, box * 0.07f, kCream);
            { const std::string n = Fmt("%d", h.flasks); GameTextOutlined(20.f * hk, x + box - GameMeasure(20.f * hk, n) - 4.f * hk, by + 2.f * hk, n, kGoldC, kLine); }
            break;
        }
        if (h.wait[s] > 0.f) Rect(x, by, box, box * h.wait[s], Argb(170, 8, 6, 12));
        const char* key = h.pad ? kPadKey[s] : nr::kSkills[s].key;
        const float px = 18.f * hk;
        GameTextOutlined(px, mx - GameMeasure(px, key) * 0.5f, by + box + 5.f * hk, key, Argb(255, 214, 204, 190), kLine);
    }
    // The way to the next level, a thin gold line over the boxes, and the level beside it.
    {
        const float y = by - 14.f * hk;
        Rect(bx - 2.f, y - 2.f, barW + 4.f, 6.f * hk + 4.f, kLine);
        Rect(bx, y, barW, 6.f * hk, Argb(255, 60, 48, 30));
        Rect(bx, y, barW * std::clamp(h.xp, 0.f, 1.f), 6.f * hk, kGoldC);
        const std::string s = Fmt("Level %d", h.level);
        GameTextOutlined(20.f * hk, cx - GameMeasure(20.f * hk, s) * 0.5f, y - 28.f * hk, s, kGoldC, kLine);
    }
    if (h.noteAge < 3.f && h.note[0] && !h.bag) {
        alpha_mul_ = std::clamp((3.f - h.noteAge) / 0.5f, 0.f, 1.f);
        const bool up = h.levelUp < 3.f && h.noteAge >= h.levelUp - 0.05f && h.noteAge <= h.levelUp + 0.05f;
        const float px = (up ? 46.f : 28.f) * hk * (1.f + 0.2f * std::max(0.f, 1.f - h.noteAge / 0.2f));
        GameTextOutlined(px, cx - GameMeasure(px, h.note) * 0.5f, up ? H * 0.3f : by - 96.f * hk, h.note, up ? kGoldC : NightRarity(h.noteRarity), kLine);
        alpha_mul_ = 1.f;
    }
    if (h.bag) DrawNightBag(W, H, NightHudRef{ h });
}

void OverlayRenderer::DrawNightBag(float W, float H, const NightHudRef& ref) {
    const night::Hud& h = ref.h;
    namespace nr = night::rules;
    const D3DCOLOR kInk = Argb(255, 74, 14, 6), kSoft = Argb(255, 120, 78, 52), kLine = Argb(235, 30, 14, 12), kPick = Argb(70, 120, 60, 20);
    // As large as the game's own windows, smaller where the picture is.
    const float full = game::HudScale(H), hk = full * std::min({ 1.f, W / (980.f * full), H / (700.f * full) });
    const float pw = 940.f * hk, ph = 650.f * hk, x0 = std::round((W - pw) * 0.5f), y0 = std::round((H - ph) * 0.5f - 10.f * hk);
    Rect(0, 0, W, H, Argb(120, 6, 4, 10));
    Parchment(x0, y0, pw, ph, 28.f * hk);
    const float pad = 40.f * hk, row = 30.f * hk, px = 22.f * hk, tiny = 18.f * hk;
    const float colA = x0 + pad, colB = x0 + 330.f * hk, colC = x0 + 620.f * hk, top = y0 + 36.f * hk;
    auto name = [&](const nr::Item& it, float x, float y, bool picked, float w) {
        if (picked) RoundRect(x - 8.f * hk, y - 2.f * hk, w, row - 5.f * hk, 5.f * hk, kPick);
        if (!it.Is()) { GameText(px, x, y, "-", kSoft); return; }
        const std::string n = nr::NameOf(it);
        float size = px;
        while (size > 13.f * hk && GameMeasure(size, n) > w - 14.f * hk) size -= hk;
        GameTextOutlined(size, x, y + (px - size) * 0.5f, n, NightRarity(it.rarity), kLine);
    };
    GameText(26.f * hk, colA, top, "Worn", kInk);
    for (int i = 0; i < int(nr::Slot::Count); ++i) {
        const float y = top + 40.f * hk + float(i) * (row + 22.f * hk);
        GameText(tiny, colA, y, nr::kSlotName[i], kSoft);
        name(h.hero.worn[i], colA, y + 20.f * hk, h.pick == i, 270.f * hk);
    }
    GameText(26.f * hk, colB, top, "Bag", kInk);
    for (int i = 0; i < nr::kBag; ++i)
        name(h.hero.bag[i], colB, top + 40.f * hk + float(i) * (row - 5.f * hk), h.pick == int(nr::Slot::Count) + i, 280.f * hk);
    // The one picked, line by line, and under it what he wears in its place.
    const int bag = h.pick - int(nr::Slot::Count);
    const nr::Item& it = bag >= 0 ? h.hero.bag[bag] : h.hero.worn[h.pick];
    float y = top;
    auto card = [&](const nr::Item& t, const char* title) {
        GameText(tiny, colC, y, title, kSoft);
        y += 22.f * hk;
        if (!t.Is()) { GameText(px, colC, y, "Nothing", kSoft); y += row; return; }
        const std::string n = nr::NameOf(t);
        float size = 24.f * hk;
        while (size > 14.f * hk && GameMeasure(size, n) > 280.f * hk) size -= hk;
        GameTextOutlined(size, colC, y, n, NightRarity(t.rarity), kLine);
        y += row;
        GameText(tiny, colC, y, Fmt("%s %s, level %d", nr::kRarityName[t.rarity], nr::kSlotName[t.slot], int(t.level)), kSoft);
        y += 24.f * hk;
        GameText(px, colC, y, Fmt(t.slot == 0 ? "%d damage" : "%d armour", int(t.power)), kInk);
        y += row - 4.f * hk;
        for (int k = 0; k < t.affixes; ++k) { GameText(tiny + 2.f * hk, colC, y, nr::LineOf(t.affix[k]), Argb(255, 40, 70, 150)); y += 24.f * hk; }
        y += 10.f * hk;
    };
    card(it, bag >= 0 ? "In the bag" : "Worn");
    if (bag >= 0 && it.Is()) card(h.hero.worn[it.slot], "Worn now");
    // What it all adds up to.
    {
        const float sy = y0 + ph - 112.f * hk;
        const std::string a = Fmt("Level %d     Health %d     Damage %d     Armour %d", h.hero.level, h.stats.health, int(h.stats.damage + 0.5f), h.stats.armour);
        const std::string b = Fmt("Speed %d%%     Hard hits %d%%     Quicker %d%%     Finds %d%%", int(h.stats.speed * 100.f + 0.5f), int(h.stats.crit * 100.f + 0.5f),
                                  int(h.stats.haste * 100.f - 99.5f), h.stats.luck);
        GameText(tiny + 2.f * hk, colA, sy, a, kInk);
        GameText(tiny + 2.f * hk, colA, sy + 24.f * hk, b, kInk);
        const std::string keys = h.pad ? "Up and Down: choose     A: wear or take off     X: throw away     B: close"
                                       : "W and S: choose     Enter: wear or take off     Delete: throw away     Tab: close";
        GameText(tiny, x0 + (pw - GameMeasure(tiny, keys)) * 0.5f, sy + 58.f * hk, keys, kSoft);
    }
}

// v17.1: a heart in the style of the game's counters (thick dark outline, a light spot); empty = dark.
void OverlayRenderer::Heart(float cx, float cy, float s, bool full, D3DCOLOR line) {
    auto shape = [&](float x, float y, D3DCOLOR c) {
        Circle(x - 0.24f * s, y - 0.16f * s, 0.27f * s, c);
        Circle(x + 0.24f * s, y - 0.16f * s, 0.27f * s, c);
        Tri(x - 0.465f * s, y - 0.01f * s, x + 0.465f * s, y - 0.01f * s, x, y + 0.5f * s, c);
        Tri(x - 0.24f * s, y - 0.16f * s, x + 0.24f * s, y - 0.16f * s, x, y + 0.2f * s, c);
    };
    const float o = std::max(1.5f, S(2.5f));
    for (int i = 0; i < 8; ++i) {
        const float a = float(i) * 0.785398f;
        shape(cx + std::cos(a) * o, cy + std::sin(a) * o, line);
    }
    shape(cx, cy, full ? Argb(255, 214, 38, 30) : Argb(255, 96, 62, 54));
    if (full) Circle(cx - 0.25f * s, cy - 0.21f * s, 0.085f * s, Argb(255, 255, 206, 190));
}

// v25: the mod's counters as two more rows of the game's present counter (IngameRightUpper: a block 213 wide in the top
// right corner, rows 80 apart, the number centred in 56..128, the icon around 160, the check over its left side).
void OverlayRenderer::HudIcon(hudart::Icon icon, float cx, float cy, float w, float h) {
    hudart::Sprite s;
    if (!hud_tex_ || !hudart::IconOf(icon, s)) return;
    UseTex(hud_tex_);
    QuadRaw(cx - w * 0.5f, cy - h * 0.5f, cx + w * 0.5f, cy + h * 0.5f, s.u0, s.v0, s.u1, s.v1, 0xFFFFFFFF, 0xFFFFFFFF);
}
void OverlayRenderer::HudNumber(hudart::Style style, std::string_view s, float x, float y, float hk) {
    if (!hud_tex_) return;
    UseTex(hud_tex_);
    for (char c : s) {
        hudart::Digit d;
        if (!hudart::DigitOf(style, c, d)) continue;
        const float x0 = std::round(x + d.x * hk), y0 = std::round(y + d.y * hk);
        QuadRaw(x0, y0, x0 + d.s.w * hk, y0 + d.s.h * hk, d.s.u0, d.s.v0, d.s.u1, d.s.v1, 0xFFFFFFFF, 0xFFFFFFFF);
        x += d.advance * hk;
    }
}
void OverlayRenderer::HudRow(float W, float H, int row, hudart::Icon icon, int count, bool done) {
    const float hk = game::HudScale(H), left = W - 213.f * hk, top = float(row) * 80.f * hk;
    const std::string n = Fmt("%d", count);
    HudNumber(hudart::kGreen, n, left + (56.f + 36.f) * hk - hudart::Measure(n) * 0.5f * hk, top + 18.f * hk, hk);
    hudart::Sprite s;
    if (!hudart::IconOf(icon, s)) return;
    const float k = std::min(92.f / s.w, 86.f / s.h) * (icon == hudart::kDanger ? 1.f : 0.96f) * hk;
    HudIcon(icon, left + 160.f * hk, top + 56.f * hk, s.w * k, s.h * k);
    if (done) SkinSprite(skin::kCheck, left + 98.f * hk, top + 30.f * hk, 69.f * hk, 68.f * hk);
}

// v17.1 Adventure, redrawn in v25: the health under the game's lives and clock (top left), and the next heart, which
// fills up by quarters.
void OverlayRenderer::DrawHearts(float, float H) {
    const auto v = gameplay::adventure::Get();
    if (!v.show) return;
    const D3DCOLOR kLine = Argb(235, 74, 14, 6), kTagGold = Argb(255, 255, 214, 96);
    const float hk = game::HudScale(H), size = 62.f * hk, step = 47.f * hk, x0 = 33.f * hk, y = 222.f * hk;
    const float t = static_cast<float>(Now());
    for (int i = 0; i < v.max; ++i) {
        // The heart just lost shakes; the last one beats.
        const float shake = i == v.hearts && v.hurt > 0.f ? std::sin(t * 60.f) * 4.f * hk * v.hurt : 0.f;
        const float beat = v.hearts == 1 && i == 0 ? 1.f + 0.1f * std::sin(t * 7.f) : 1.f;
        HudIcon(i < v.hearts ? hudart::kHeart : hudart::kHeartLost, x0 + step * float(i) + shake, y, size * beat, size * beat);
    }
    const bool note = v.note_age < 2.5f && v.note[0];
    if (v.max < gameplay::adv::kMaxHearts) {
        const float pop = note ? 1.f + 0.25f * std::max(0.f, 1.f - v.note_age / 0.35f) : 1.f;
        HudIcon(hudart::Icon(hudart::kNext0 + std::clamp(v.pieces, 0, 3)), x0 + step * float(v.max) + 3.f * hk, y, size * 0.88f * pop, size * 0.88f * pop);
    }
    if (note) GameTextOutlined(22.f * hk, 12.f * hk, y + 30.f * hk, v.note, kTagGold, kLine);
}

// v17.2 lock-on: a pointer over the creature (red when it is about to strike) with the hits it still takes.
// v73: the creatures' attacks on the ground in the platform game (gameplay/hazards.hpp): the same flat signs.
void OverlayRenderer::DrawHazards(float W, float H) {
    shooter::ZoneView zs[24];
    const int n = gameplay::hazards::Views(zs, 24);
    if (n <= 0) return;
    const float hk = game::HudScale(H);
    const auto size = [&](const shooter::math::V3& at, float metres, float& x, float& y, float& px) {
        float tx = 0.f, ty = 0.f;
        bool on = false;
        if (!rendering::world_camera::Project({ at.x, at.y, at.z }, W, H, x, y, &on) || !on) return false;
        if (!rendering::world_camera::Project({ at.x, at.y + metres, at.z }, W, H, tx, ty)) return false;
        px = std::clamp(std::fabs(y - ty), 2.f, H * 0.6f);
        return true;
    };
        // v71: what lies or runs on the ground, drawn flat on it: a ring of points round its middle, joined.
        {
            const auto ring = [&](const shooter::math::V3& c, float radius, float widthM, D3DCOLOR col) {
                float px[25], py[25];
                bool ok[25];
                for (int k = 0; k <= 24; ++k) {
                    const float a = float(k) * 0.2618f;
                    bool on = false;
                    ok[k] = rendering::world_camera::Project({ c.x + std::cos(a) * radius, c.y + 0.06f, c.z + std::sin(a) * radius }, W, H, px[k], py[k], &on) && on;
                }
                float cx = 0.f, cy = 0.f, tx = 0.f, ty = 0.f;
                if (!rendering::world_camera::Project({ c.x, c.y, c.z }, W, H, cx, cy) || !rendering::world_camera::Project({ c.x, c.y + widthM, c.z }, W, H, tx, ty)) return;
                const float w = std::clamp(std::fabs(cy - ty), 1.5f, 10.f * hk);
                for (int k = 0; k < 24; ++k) {
                    if (!ok[k] || !ok[k + 1]) continue;
                    const float dx = px[k + 1] - px[k], dy = py[k + 1] - py[k], l = std::sqrt(dx * dx + dy * dy);
                    if (l < 0.5f || l > W * 0.5f) continue;
                    const float nx = -dy / l * w, ny = dx / l * w;
                    Tri(px[k] + nx, py[k] + ny, px[k] - nx, py[k] - ny, px[k + 1] + nx, py[k + 1] + ny, col);
                    Tri(px[k + 1] + nx, py[k + 1] + ny, px[k] - nx, py[k] - ny, px[k + 1] - nx, py[k + 1] - ny, col);
                }
            };
            for (int i = 0; i < n; ++i) {
                const shooter::ZoneView& z = zs[i];
                float x = 0.f, y = 0.f, px = 0.f;
                switch (z.kind) {
                case 0: case 4: {                                  // a red ring, a second one closing in on it; the icicle on its way down
                    ring(z.at, z.radius, 0.10f, Argb(210, 255, 70, 40));
                    ring(z.at, z.radius * (1.f - 0.85f * z.k), 0.06f, Argb(170, 255, 190, 120));
                    if (gameplay::hazards::rendered) break;
                    const float high = 16.f * (1.f - z.k) * (1.f - z.k);
                    if (size({ z.at.x, z.at.y + high + 0.2f, z.at.z }, 0.5f, x, y, px)) {
                        Tri(x - px * 0.35f, y - px * 2.2f, x + px * 0.35f, y - px * 2.2f, x, y, Argb(235, 190, 228, 255));
                        Tri(x - px * 0.15f, y - px * 2.2f, x + px * 0.15f, y - px * 2.2f, x, y - px * 0.4f, Argb(235, 240, 250, 255));
                    }
                    break;
                }
                case 1: {                                          // it burns: rings that flicker, and flames
                    const float fade = z.k > 0.8f ? (1.f - z.k) / 0.2f : 1.f, fl = 0.85f + 0.15f * std::sin(z.k * 140.f);
                    ring(z.at, z.radius, 0.10f, Argb(int(200.f * fade), 255, 90, 20));
                    ring(z.at, z.radius * 0.62f * fl, 0.08f, Argb(int(170.f * fade), 255, 160, 40));
                    if (gameplay::hazards::rendered) break;
                    for (int k = 0; k < 6; ++k) {
                        const float a = float(k) * 1.047f + z.k * 3.f, r = z.radius * (0.25f + 0.5f * float(k % 3) / 2.f);
                        if (!size({ z.at.x + std::cos(a) * r, z.at.y + 0.1f, z.at.z + std::sin(a) * r }, 0.55f * fl, x, y, px)) continue;
                        Tri(x - px * 0.45f, y, x + px * 0.45f, y, x, y - px * 1.6f, Argb(int(200.f * fade), 255, 120, 24));
                        Tri(x - px * 0.22f, y, x + px * 0.22f, y, x, y - px * 0.9f, Argb(int(220.f * fade), 255, 226, 120));
                    }
                    break;
                }
                case 2:                                            // the ring that runs out: white, a blue edge before it
                    if (gameplay::hazards::rendered) break;
                    ring(z.at, z.radius + 0.25f, 0.10f, Argb(150, 150, 205, 255));
                    ring(z.at, z.radius, 0.20f, Argb(225, 240, 248, 255));
                    break;
                case 6: {                                          // v74: a snowball rolling along the ground: its shadow, the ball, a band that turns
                    ring(z.at, z.radius * 0.9f, 0.05f, Argb(110, 60, 80, 120));
                    if (gameplay::hazards::rendered) break;
                    if (!size({ z.at.x, z.at.y + z.radius, z.at.z }, z.radius, x, y, px)) break;
                    Circle(x, y, px * 1.08f, Argb(235, 150, 190, 235));
                    Circle(x, y, px, Argb(245, 244, 250, 255));
                    const float a = z.k * 7.f;
                    Circle(x + std::cos(a) * px * 0.45f, y + std::sin(a) * px * 0.45f, px * 0.22f, Argb(150, 170, 205, 240));
                    Circle(x - std::cos(a) * px * 0.5f, y - std::sin(a) * px * 0.5f, px * 0.16f, Argb(130, 170, 205, 240));
                    break;
                }
                case 7:                                            // v74: the ground is about to burn: an orange ring, a second one closing in
                    ring(z.at, z.radius, 0.10f, Argb(215, 255, 130, 30));
                    ring(z.at, z.radius * (1.f - 0.85f * z.k), 0.06f, Argb(180, 255, 215, 110));
                    break;
                default:                                           // spines: a small dark red ring and its points
                    ring(z.at, z.radius, 0.05f, Argb(170, 200, 50, 30));
                    if (gameplay::hazards::rendered) break;
                    for (int k = 0; k < 5; ++k) {
                        const float a = float(k) * 1.2566f + float(i);
                        if (!size({ z.at.x + std::cos(a) * z.radius * 0.5f, z.at.y, z.at.z + std::sin(a) * z.radius * 0.5f }, 0.28f, x, y, px)) continue;
                        Tri(x - px * 0.2f, y, x + px * 0.2f, y, x, y - px, Argb(235, 120, 40, 26));
                    }
                    break;
                }
            }
        }
}

void OverlayRenderer::DrawLockOn(float W, float H) {
    const auto v = gameplay::lock::Get();
    const D3DCOLOR kFill = Argb(255, 255, 246, 230), kLine = Argb(235, 74, 14, 6), kTagGold = Argb(255, 255, 214, 96);
    if (v.hint > 0.f) {
        alpha_mul_ = v.hint;
        const float gs = S(24);
        const std::string key = v.pad ? "LT" : "Right mouse", what = "Lock on";
        const float kw = GameMeasure(gs, key), gap = S(12), w = kw + gap + GameMeasure(gs, what);
        const float x = std::round((W - w) * 0.5f), y = std::round(H * 0.8f);
        GameTextOutlined(gs, x, y, key, kTagGold, kLine);
        GameTextOutlined(gs, x + kw + gap, y, what, kFill, kLine);
        alpha_mul_ = 1.0f;
    }
    if (!v.show) return;
    const float t = static_cast<float>(Now());
    float x = W * 0.5f, y = H * 0.45f;
    bool on = true;
    if (!v.preview && (!rendering::world_camera::Project(v.head, W, H, x, y, &on) || !on)) return;
    // v19.4: its own pointer, not the gift finder's arrow: a cut gem, point down, two faces a side.
    auto pointer = [&](float tip, float w, float h, float o, bool red) {
        const float top = tip - h, shoulder = top + h * 0.26f;
        auto gem = [&](float g, D3DCOLOR c) {   // the outline, `g` larger all around
            Tri(x - w * 0.5f - g * 1.2f, shoulder, x, top - g * 1.2f, x + w * 0.5f + g * 1.2f, shoulder, c);
            Tri(x - w * 0.5f - g * 1.2f, shoulder, x + w * 0.5f + g * 1.2f, shoulder, x, tip + g * 1.9f, c);
        };
        gem(o * 1.6f, Argb(90, 74, 14, 6));
        gem(o, kLine);
        const D3DCOLOR light = red ? Argb(255, 255, 112, 88) : Argb(255, 255, 240, 160), mid = red ? Argb(255, 236, 44, 28) : Argb(255, 255, 206, 70),
                       dark = red ? Argb(255, 168, 18, 12) : Argb(255, 224, 150, 28);
        const float in = x - w * 0.12f;
        Tri(x - w * 0.5f, shoulder, x, top, in, shoulder, light);
        Tri(x, top, x + w * 0.5f, shoulder, in, shoulder, mid);
        Tri(x - w * 0.5f, shoulder, in, shoulder, x, tip, mid);
        Tri(in, shoulder, x + w * 0.5f, shoulder, x, tip, dark);
    };
    if (v.next) {   // v19.1: small and faint, the creature lock-on would take
        alpha_mul_ = 0.5f;
        pointer(y - S(4), S(17), S(21), std::max(1.f, S(1.5f)), false);
        alpha_mul_ = 1.0f;
        return;
    }
    const float drop = std::clamp(v.age / 0.16f, 0.f, 1.f), size = v.danger ? 1.12f + 0.1f * std::sin(t * 16.f) : 1.f;
    const float ph = S(36) * size, tip = y - S(5) - S(6) * (0.5f + 0.5f * std::sin(t * (v.danger ? 16.f : 5.f))) - S(46) * (1.f - drop) * (1.f - drop);
    alpha_mul_ = 0.3f + 0.7f * drop;
    pointer(tip, S(28) * size, ph, std::max(1.5f, S(2.2f)), v.danger);
    alpha_mul_ = 1.0f;
    const float hs = S(16), step = S(19);
    for (int i = 0; i < v.total && v.total > 1; ++i)
        Heart(x + (float(i) - float(v.total - 1) * 0.5f) * step, tip - ph - S(14), hs, i < v.left, kLine);
}

// v17.1 Fun: the present combo, under the gift finder's place.
void OverlayRenderer::DrawCombo(float W, float H) {
    const auto v = gameplay::fun::Get();
    if (!v.show) return;
    const D3DCOLOR kFill = Argb(255, 255, 246, 230), kLine = Argb(235, 74, 14, 6), kTagGold = Argb(255, 255, 214, 96);
    alpha_mul_ = std::clamp(v.fade, 0.f, 1.f);
    const float pop = 1.f + 0.35f * std::clamp(1.f - v.age / 0.18f, 0.f, 1.f);
    const float big = S(40) * pop, call = S(26) * pop;
    const std::string n = Fmt("x%d", v.count);
    const float ic = S(42) * pop, gap = S(6), w = ic + gap + GameMeasure(big, n);
    const float x = std::round((W - w) * 0.5f), cy = std::round(std::max(H * 0.29f, gameplay::moves::Finder().visible ? std::max(S(16), ModeHudBottom() + S(8)) + S(176) : 0.f));   // clear of the finder
    SkinSpriteOutlined(skin::kPresentRainbow, x, cy - ic * 0.5f, ic, ic, kLine);
    GameTextOutlined(big, x + ic + gap, cy - GameH(big) * 0.5f, n, kFill, kLine);
    if (v.call[0]) GameTextOutlined(call, std::round((W - GameMeasure(call, v.call)) * 0.5f), cy + S(24), v.call, kTagGold, kLine);
    alpha_mul_ = 1.0f;
}

// v8 game modes, in the style of the game's present counter (outlined game font, the game's art, no panel).
// v19.2: one line at the top centre, between the game's lives and its present counter.
float OverlayRenderer::ModeHudBottom() const {   // where the next thing at the top centre may start (0 = nothing there)
    const auto v = gameplay::modes::Get();
    if (!v.active || v.mode == 0 || !skin_tex_) return 0.f;
    return v.mode == 3 ? S(8) + std::max(46.f, GameH(S(30)) + S(2)) + GameH(S(16)) : 0.f;
}
void OverlayRenderer::DrawModeHud(float W, float H) {
    const auto v = gameplay::modes::Get();
    if (!v.active) return;
    namespace mm = gameplay::modemath;
    const float kClock = S(30), kGS = S(16);
    const D3DCOLOR kFill = Argb(255, 255, 246, 230), kLine = Argb(235, 74, 14, 6), kTagGold = Argb(255, 255, 214, 96);
    const D3DCOLOR kLate = Argb(255, 255, 120, 96);
    if (v.mode == 1 || v.mode == 2 || v.mode >= 4) {
        if (!hud_tex_) return;
        int row = 3;   // under the game's three kinds of presents
        if (v.creatures_total > 0) HudRow(W, H, row++, hudart::kDanger, v.creatures_defeated, v.creatures_defeated >= v.creatures_total);
        const auto a = gameplay::adventure::Get();
        if (v.mode >= 4 && a.pieces_total > 0) HudRow(W, H, row++, hudart::kPiece, a.pieces_total - a.pieces_left, a.pieces_left <= 0);
    } else if (v.mode == 3) {
        const bool ranks = core::PluginMain::Instance().GetConfig().ranks;   // v37
        const bool late = ranks && v.time > v.target;
        const std::string tm = mm::FormatTime(v.time);
        // Centred by the width of a fixed text, so it doesn't jitter as the digits run.
        float y = S(8);
        if (hud_tex_) {   // v25: the clock's own digits, red once the target time has passed
            const float hk = game::HudScale(H);
            HudNumber(late ? hudart::kRed : hudart::kGrey, tm, std::round((W - hudart::Measure(v.time >= 600.0 ? "00:00.0" : "0:00.0") * hk) * 0.5f), y, hk);
            y += 46.f * hk;
        } else {
            GameTextOutlined(kClock, std::round((W - GameMeasure(kClock, v.time >= 600.0 ? "00:00.0" : "0:00.0")) * 0.5f), y, tm, late ? kLate : kFill, kLine);
            y += GameH(kClock) + S(2);
        }
        // The next rank still in reach.
        static const double kBand[] = { 1.0, 1.2, 1.5, 2.0 };
        int r = 0;
        while (r < 4 && v.time > v.target * kBand[r]) ++r;
        const std::string t = !ranks ? std::string() : r < 4 ? Fmt("%s under %s", mm::RankLetter(r), mm::FormatTime(v.target * kBand[r]).c_str())
                                    : std::string("D - keep going!");
        if (ranks) GameTextOutlined(kGS, std::round((W - GameMeasure(kGS, t)) * 0.5f), y, t, r == 0 ? kTagGold : kFill, kLine);
    }
}

// v10: the Time Attack ghost (the level's best run): the game's arrow over where it is, half see-through,
// with "Best run" and how far ahead it is; at the screen's edge, pointing at it, when it is off screen.
void OverlayRenderer::DrawGhost(float W, float H) {
    const auto g = gameplay::ghost::Get();
    if (!g.show || !gameplay::modes::Get().active) return;
    const D3DCOLOR kFill = Argb(255, 255, 246, 230), kAhead = Argb(255, 255, 120, 96), kBehind = Argb(255, 170, 240, 140);
    const std::string label = g.finished ? std::string("Best run: finished") : Fmt("Best run  %+.1f s", g.lead);
    DrawMarker(W, H, g.x, g.y, g.z, label, label, g.finished || g.lead > 0.05 ? kAhead : (g.lead < -0.05 ? kBehind : kFill), 0.8f);
}

// v11 co-op: the partner, as the ghost (the arrow over them, their name; at the edge with the distance).
void OverlayRenderer::DrawPartner(float W, float H) {
    const auto p = gameplay::coop::Get();
    if (!p.show) return;
    if (gameplay::team::Get().partner_down) {   // v18
        const std::string text = p.name + ": touch the bubble!";
        DrawMarker(W, H, p.x, p.y + 0.5f, p.z, text, Fmt("%s  %.0f m", text.c_str(), double(p.distance)), Argb(255, 255, 214, 96), 1.0f, true);
        return;
    }
    DrawMarker(W, H, p.x, p.y, p.z, p.name, Fmt("%s  %.0f m", p.name.c_str(), double(p.distance)), Argb(255, 150, 215, 255), 1.0f, !p.model);
}

// v18: a snow bubble, see-through with a bright rim and a light spot.
void OverlayRenderer::Bubble(float cx, float cy, float r) {
    Circle(cx, cy, r, Argb(46, 190, 226, 255));
    const float w = std::max(1.5f, r * 0.07f);
    constexpr int kSeg = 48;
    for (int i = 0; i < kSeg; ++i) {
        const float a0 = float(i) * 6.2831853f / kSeg, a1 = float(i + 1) * 6.2831853f / kSeg;
        const float c0 = std::cos(a0), s0 = std::sin(a0), c1 = std::cos(a1), s1 = std::sin(a1);
        const D3DCOLOR rim = Argb(static_cast<uint8_t>(150 + 70 * std::cos(a0 + 2.3f)), 236, 247, 255);
        Tri(cx + c0 * r, cy + s0 * r, cx + c1 * r, cy + s1 * r, cx + c0 * (r - w), cy + s0 * (r - w), rim);
        Tri(cx + c1 * r, cy + s1 * r, cx + c1 * (r - w), cy + s1 * (r - w), cx + c0 * (r - w), cy + s0 * (r - w), rim);
    }
    Circle(cx - r * 0.42f, cy - r * 0.46f, r * 0.15f, Argb(190, 255, 255, 255));
    Circle(cx - r * 0.20f, cy - r * 0.66f, r * 0.06f, Argb(170, 255, 255, 255));
}

// v18 the Team style: the bubbles, how many are left, and what waits for both.
void OverlayRenderer::DrawTeam(float W, float H) {
    const auto v = gameplay::team::Get();
    if (!v.show) return;
    const D3DCOLOR kFill = Argb(255, 255, 246, 230), kLine = Argb(235, 74, 14, 6), kTagGold = Argb(255, 255, 214, 96);
    const float k = H / 768.f, kGS = S(16), kGT = S(22);
    const float wob = 1.f + 0.03f * std::sin(static_cast<float>(Now()) * 4.f);
    auto around = [&](const game::Vec3& feet, float px) {
        float x = px, y = H * 0.42f, r = S(70);
        if (!v.preview) {
            float tx = 0, ty = 0;
            bool on = false, top = false;
            if (!rendering::world_camera::Project({ feet.x, feet.y + 0.95f, feet.z }, W, H, x, y, &on) || !on ||
                !rendering::world_camera::Project({ feet.x, feet.y + 2.25f, feet.z }, W, H, tx, ty, &top)) return;
            r = std::clamp(std::hypot(tx - x, ty - y), S(6), H * 0.4f);
        }
        Bubble(x, y, r * wob);
    };
    if (v.partner_down) around(v.other, W * 0.62f);
    if (v.down) around(v.me, W * 0.5f);
    auto centred = [&](float gs, float y, const std::string& t, D3DCOLOR c) {
        GameTextOutlined(gs, std::round((W - GameMeasure(gs, t)) * 0.5f), std::round(y), t, c, kLine);
    };
    if (v.left != 255) {   // under the game's lives and clock
        const float r = 15.f * k, x = 12.f * k + r, y = 160.f * k;
        Circle(x, y, r + std::max(1.5f, S(2.5f)), kLine);
        Circle(x, y, r, Argb(255, 118, 178, 222));
        Bubble(x, y, r);
        GameTextOutlined(kGT, x + r + S(8), y - GameH(kGT) * 0.5f, Fmt("x %d", v.left), v.left ? kFill : Argb(255, 255, 120, 96), kLine);
    }
    if (v.down) {
        centred(kGT, H * 0.70f, v.partner + " can get you out", kFill);
        const std::string t = "Hold jump to give up";
        const float y = std::round(H * 0.70f + GameH(kGT) + S(6)), w = GameMeasure(kGS, t);
        centred(kGS, y, t, v.hold > 0.f ? kTagGold : kFill);
        if (v.hold > 0.f) {
            const float bx = std::round((W - w) * 0.5f), by = y + GameH(kGS) + S(5), bh = S(6);
            Rect(bx - S(2), by - S(2), w + S(4), bh + S(4), kLine);
            Rect(bx, by, w * v.hold, bh, kTagGold);
        }
        return;
    }
    if (v.exit_waits) centred(kGT, H * 0.22f, "The exit waits for " + v.partner, kTagGold);
    else if (v.twin_waits) centred(kGT, H * 0.22f, "Twin present: wait for " + v.partner, kTagGold);
    for (const auto& t : v.twin) {
        if (!t.show) continue;
        float x = W * 0.36f, y = H * 0.5f;
        bool on = true;
        if (!v.preview && (!rendering::world_camera::Project({ t.at.x, t.at.y + 1.3f, t.at.z }, W, H, x, y, &on) || !on)) continue;
        const std::string s = t.open ? "Twin present!" : "Twin present: both of you";
        GameTextOutlined(kGS, std::round(x - GameMeasure(kGS, s) * 0.5f), std::round(y - GameH(kGS)), s, t.open ? Argb(255, 170, 240, 140) : kTagGold, kLine);
    }
}

// The game's arrow over a place in the world (a person standing there), outlined, with a label above it;
// off screen it sits at the edge pointing there with labelOff under it.
void OverlayRenderer::DrawMarker(float W, float H, float wx, float wy, float wz, const std::string& labelOn, const std::string& labelOff,
                                 D3DCOLOR labelColor, float alpha, bool arrowOnScreen) {
    const game::Vec3 head{ wx, wy + 2.4f, wz };
    float x = 0, y = 0;
    bool on = false;
    if (!rendering::world_camera::Project(head, W, H, x, y, &on)) return;
    const D3DCOLOR kLine = Argb(235, 74, 14, 6);
    const float kGS = S(16), aw = S(40), ah = S(30), m = S(48);
    alpha_mul_ = alpha;
    float angle = 1.5707963f;   // pointing down at the place
    if (!on) {
        const float cx = W * 0.5f, cy = H * 0.5f;
        angle = std::atan2(y - cy, x - cx);
        x = std::clamp(x, m, W - m);
        y = std::clamp(y, m, H - m);
    }
    const float acy = on ? y - ah * 0.5f : y;
    const float o = std::max(1.5f, S(2.f));
    if (!on || arrowOnScreen) {   // v14: over a drawn partner Santa only the name shows
        for (int i = 0; i < 8; ++i) {
            const float t = float(i) * 0.785398f;
            SkinSpriteRot(skin::kArrow, x + std::cos(t) * o, acy + std::sin(t) * o, aw, ah, angle, kLine);
        }
        SkinSpriteRot(skin::kArrow, x, acy, aw, ah, angle);
    }
    const std::string& label = on ? labelOn : labelOff;
    const float tw = GameMeasure(kGS, label);
    const float ty = on ? acy - ah * 0.5f - GameH(kGS) - S(2) : acy + ah * 0.5f + S(2);
    GameTextOutlined(kGS, std::round(std::clamp(x - tw * 0.5f, S(4), W - tw - S(4))), std::round(ty), label, labelColor, kLine);
    alpha_mul_ = 1.0f;
}

// The Definitive edition is two games in one: Rosso's title at the right, as large as the HD game's own at the left, and an "&" between.
void OverlayRenderer::DrawGames(float W, float H, bool behind) {
    if (!skin_tex_ || !skin::HaveRossoTitle()) return;
    const float u = H / 1080.f, w = 640.f * u, h = 240.f * u, x = W - w - 14.f * u, y = 2.f * u;
    const D3DCOLOR tint = behind ? 0xffb4b0b0 : 0xffffffff;   // as the game dims its own behind a window
    SkinSprite(skin::kRossoTitle, std::round(x), std::round(y), std::round(w), std::round(h), tint);
    const float px = 118.f * u, left = 680.f * u, tw = GameMeasure(px, "&");
    if (x - left > tw + 40.f * u) {
        const float cx = std::round((left + x - tw) * 0.5f), cy = std::round(108.f * u - GameH(px) * 0.5f);
        GameTextOutlined(px, cx, cy, "&", behind ? 0xffb39548 : 0xffffd66e, behind ? 0xff3a1009 : 0xff5a1408);
    }
    UseTex(atlas_);
}

// v34: bottom right, away from the game's buttons (left) and logo (top); v37: above the player's Steam name.
void OverlayRenderer::DrawVersion(float W, float H) {
    static const std::string text = core::kDefinitive ? std::string("Double Trouble Deluxe 0.2") : "Rewrapped " + core::VersionText();
    const float px = S(20), m = S(16);
    static bool logged = false;
    if (!logged) { logged = true; diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "hud", "title screen: %s", text.c_str()); }
    GameTextOutlined(px, std::round(W - m - GameMeasure(px, text)), std::round(H * (1032.f / 1080.f) - S(6) - GameH(px)), text, Argb(235, 255, 246, 230), Argb(200, 74, 14, 6));   // the colours of the counters
}

// v9: a short notice about the Random chapter (not ready yet, replaying the last one), on parchment at
// the bottom centre in the game's font, like the rank card.
void OverlayRenderer::DrawRandomNotice(float W, float H) {
    std::string text = gameplay::random_chapter::Notice(GetTickCount64() / 1000.0);
    if (text.empty()) text = gameplay::coop::Notice(GetTickCount64() / 1000.0);   // v11 co-op notices
    if (text.empty()) return;
    const float kGT = S(20), b = S(18), pad = S(10);
    const float w = GameMeasure(kGT, text) + 2 * (b + pad);
    const float h = GameH(kGT) + 2 * b;
    const float x = std::round((W - w) * 0.5f), y = std::round(H - h - S(28));
    Parchment(x, y, w, h, b);
    GameText(kGT, x + b + pad, y + (h - GameH(kGT)) * 0.5f, text, kGameRed);
}

// The rank card: a parchment strip at the bottom centre, under the game's own results.
void OverlayRenderer::DrawModeResults(float W, float H) {
    const auto v = gameplay::modes::Get();
    if (!v.results || v.rank < 0) return;
    namespace mm = gameplay::modemath;
    const float kRank = S(60), kGT = S(24), kGS = S(15);
    static const D3DCOLOR kRankCol[5] = { Argb(255, 255, 214, 96), Argb(255, 170, 240, 140), Argb(255, 140, 200, 255),
                                          Argb(255, 255, 246, 230), Argb(255, 220, 200, 190) };
    const D3DCOLOR kLine = Argb(235, 74, 14, 6);
    const bool team = v.team_falls >= 0;   // v18
    // v37: without ranks only Time Attack has something to say: the time.
    const bool letters = team || core::PluginMain::Instance().GetConfig().ranks;
    if (!letters && v.mode != 3) return;
    const std::string title = team ? std::string("Team  -  rank") : Fmt(letters ? "%ls  -  rank" : "%ls", gameplay::modes::Name(v.mode));
    std::string info;
    if (v.mode == 0 || v.mode == 2 || v.mode >= 4) info += Fmt("Presents %d/%d    ", v.presents_found, v.presents_total);
    if (v.mode == 1 || v.mode == 2 || v.mode >= 4) info += Fmt("Creatures %d/%d    ", v.creatures_defeated, v.creatures_total);
    info += "Time " + mm::FormatTime(v.result_time);
    if (v.mode == 3 && letters) info += "  (S: " + mm::FormatTime(v.target) + ")";
    const std::string best = team ? (v.team_falls == 0 ? std::string("Never both down!") : Fmt("Both down: %d", v.team_falls)) : v.new_best ? std::string("New best!")
                                        : !letters ? "Best: " + mm::FormatTime(v.best_time)
                                        : Fmt("Best: %s  %s", mm::RankLetter(v.best_rank), mm::FormatTime(v.best_time).c_str());
    const float b = S(22), pad = S(12);
    const float rankW = letters ? GameMeasure(kRank, "S") + S(10) : -S(24);
    const float textW = std::max({ GameMeasure(kGT, title), GameMeasure(kGS, info), GameMeasure(kGS, best) });
    const float w = 2 * (b + pad) + rankW + S(24) + textW;
    const float h = std::max(S(100), GameH(kRank) + 2 * b);
    // Under the game's Continue button (its results screen ends at 605/768 of the height).
    const float x = std::round((W - w) * 0.5f), y = std::round(std::max(H * (615.f / 768.f), H - h - S(8)));
    Parchment(x, y, w, h, b);
    const float rx = x + b + pad;
    if (letters) GameTextOutlined(kRank, rx, y + (h - GameH(kRank)) * 0.5f, mm::RankLetter(v.rank), kRankCol[std::clamp(v.rank, 0, 4)], kLine);
    const float tx = rx + rankW + S(24);
    float ty = y + (h - (GameH(kGT) + GameH(kGS) * 2 + S(10))) * 0.5f;
    GameText(kGT, tx, ty, title, kGameRed);
    ty += GameH(kGT) + S(4);
    GameText(kGS, tx, ty, info, kGameGrey);
    ty += GameH(kGS) + S(6);
    GameText(kGS, tx, ty, best, v.new_best || (team && v.team_falls == 0) ? kGameGreen : kGameGrey);
}

// ============================================================================
// Settings rows per tab
// ============================================================================

void OverlayRenderer::BuildRows(core::ModConfig& cfg, std::vector<UiRow>& rows) {
    auto section = [&](const char* title) {
        UiRow r;
        r.kind = RowKind::Section;
        r.label = title;
        rows.push_back(std::move(r));
    };
    auto toggle = [&](const char* label, bool& v, const char* help, bool dimmed = false, const char* tag = nullptr, bool inactive = false) {
        UiRow r;
        r.kind = RowKind::Toggle;
        r.label = label;
        r.on = v;
        r.help = help;
        r.dimmed = dimmed;
        r.tag = tag;
        r.tag_inactive = inactive;
        r.change = [&v](int) { v = !v; };
        rows.push_back(std::move(r));
    };
    auto info = [&](const char* label, std::string value, const char* help = "", D3DCOLOR color = 0) {
        UiRow r;
        r.kind = RowKind::Info;
        r.label = label;
        r.value = std::move(value);
        r.help = help;
        r.value_color = color;
        rows.push_back(std::move(r));
    };
    auto action = [&](const char* label, const char* caption, const char* help, std::function<void(int)> fn) {
        UiRow r;
        r.kind = RowKind::Action;
        r.label = label;
        r.value = caption;
        r.help = help;
        r.change = std::move(fn);
        rows.push_back(std::move(r));
    };
    auto choice = [&](UiRow r) { r.kind = RowKind::Choice; rows.push_back(std::move(r)); };

    auto& plugin = core::PluginMain::Instance();
    const auto& build = plugin.GetBuildInfo();

    switch (active_tab_) {
    case OverlayTab::Overview: {
        const auto lb = core::EvaluateLeaderboardCompatibility(cfg);
        size_t sigOk = 0;
        for (const auto& s : plugin.GetSignatureResults()) sigOk += s.validated ? 1 : 0;
        section("Status");
        info("Game version", build.build_label, "", build.is_known_game_build ? kText : kAmber);
        info("Mod mode", build.is_known_game_build ? "Active" : "Safe pass-through",
             "", build.is_known_game_build ? kGreen : kAmber);
        info("Leaderboards", lb.leaderboard_compatible ? "Allowed" : "Off while assists are on",
             "", lb.leaderboard_compatible ? kGreen : kAmber);
        info("Graphics card", rendering::RenderManager::Instance().GetCapabilities().adapter_description);
        info("Engine signatures", Fmt("%zu of %zu found", sigOk, plugin.GetSignatureResults().size()),
             "", sigOk == plugin.GetSignatureResults().size() ? kText : kAmber);
        section("Menu");
        toggle("Show menu hint at startup", cfg.show_f10_hint,
               "Shows a small reminder of the menu key for a few seconds when the game starts.");
        toggle("Open this menu at startup", cfg.overlay_start_open,
               "Opens this menu as soon as the game starts. Handy while you are tweaking settings.");
        break;
    }
    case OverlayTab::Display: {
        static const core::WindowMode kModes[] = {core::WindowMode::Vanilla, core::WindowMode::Exclusive,
                                                  core::WindowMode::Windowed, core::WindowMode::Borderless};
        static const char* kModeNames[] = {"Game default", "Fullscreen", "Windowed", "Borderless"};
        UiRow r;
        r.label = "Window mode";
        r.value = kModeNames[static_cast<int>(cfg.window_mode)];
        r.help = "Borderless keeps the game fullscreen but lets you alt-tab instantly.";
        r.tag = kTagRestart;
        r.at_min = cfg.window_mode == kModes[0];
        r.at_max = cfg.window_mode == kModes[3];
        r.change = [&cfg](int d) {
            int i = static_cast<int>(cfg.window_mode);
            i = d == 0 ? (i + 1) % 4 : std::clamp(i + d, 0, 3);
            cfg.window_mode = kModes[i];
        };
        choice(r);

        static const char* kVsyncNames[] = {"Game default", "On", "Off"};
        UiRow v;
        v.label = "Vertical sync";
        v.value = kVsyncNames[static_cast<int>(cfg.vsync)];
        v.help = "On removes screen tearing. Off lowers input delay; pair it with a frame-rate cap.";
        v.tag = kTagRestart;
        v.at_min = static_cast<int>(cfg.vsync) == 0;
        v.at_max = static_cast<int>(cfg.vsync) == 2;
        v.change = [&cfg](int d) {
            int i = static_cast<int>(cfg.vsync);
            i = d == 0 ? (i + 1) % 3 : std::clamp(i + d, 0, 2);
            cfg.vsync = static_cast<core::VSyncMode>(i);
        };
        choice(v);

        const auto& mons = display::DisplayManager::Instance().GetMonitors();
        const int nMon = std::max<int>(1, static_cast<int>(mons.size()));
        UiRow mo;
        mo.label = "Monitor";
        if (cfg.monitor_index >= 0 && cfg.monitor_index < static_cast<int>(mons.size())) {
            const auto& mi = mons[static_cast<size_t>(cfg.monitor_index)];
            mo.value = Fmt("%d  \xC2\xB7  %dx%d", cfg.monitor_index + 1, mi.current_width, mi.current_height);
        } else {
            mo.value = Fmt("%d of %d", cfg.monitor_index + 1, nMon);
        }
        mo.help = "Which display the game opens on.";
        mo.tag = kTagRestart;
        mo.at_min = cfg.monitor_index <= 0;
        mo.at_max = cfg.monitor_index >= nMon - 1;
        mo.change = [&cfg, nMon](int d) {
            cfg.monitor_index = d == 0 ? (cfg.monitor_index + 1) % nMon : std::clamp(cfg.monitor_index + d, 0, nMon - 1);
        };
        choice(mo);

        toggle("Keep mouse inside the window", cfg.confine_cursor,
               "Stops the mouse from drifting onto another monitor while you play. Released while this menu is open.");
        break;
    }
    case OverlayTab::Graphics: {
        const auto& caps = rendering::RenderManager::Instance().GetCapabilities();
        static const int kMsaa[] = {-1, 0, 2, 4, 8};
        UiRow a;
        a.label = "Anti-aliasing";
        a.value = cfg.msaa_samples < 0 ? "Game default" : (cfg.msaa_samples == 0 ? "Off" : Fmt("%dx MSAA", cfg.msaa_samples));
        a.help = "Smooths jagged edges. Unsupported levels fall back to the closest your graphics card offers.";
        a.tag = kTagRestart;
        FillLimits(a, kMsaa, std::size(kMsaa), cfg.msaa_samples);
        a.change = [&cfg](int d) { StepOption(cfg.msaa_samples, kMsaa, std::size(kMsaa), d); };
        choice(a);

        std::vector<int> af = {-1, 2, 4, 8, 16};
        while (af.size() > 2 && af.back() > static_cast<int>(std::max<uint32_t>(2, caps.max_anisotropy))) af.pop_back();
        UiRow f;
        f.label = "Texture filtering";
        f.value = cfg.anisotropy < 0 ? "Game default" : Fmt("%dx anisotropic", cfg.anisotropy);
        f.help = "Keeps floors and distant textures sharp at shallow angles. Almost free on modern GPUs.";
        FillLimits(f, af.data(), af.size(), cfg.anisotropy);
        f.change = [&cfg, af](int d) { StepOption(cfg.anisotropy, af.data(), af.size(), d); };
        choice(f);
        info("GPU maximum", Fmt("%ux anisotropic", caps.max_anisotropy));
        break;
    }
    case OverlayTab::Performance: {
        const auto& telem = performance::FrameLimiter::Instance().GetTelemetry();
        static const int kFps[] = {0, 30, 60, 75, 90, 120, 144};
        UiRow c;
        c.label = "Frame-rate cap";
        c.value = cfg.fps_limit <= 0 ? "Off" : Fmt("%d FPS", cfg.fps_limit);
        c.help = "Limits how fast the game renders. 60 matches the original game's pacing.";
        FillLimits(c, kFps, std::size(kFps), cfg.fps_limit);
        c.change = [&cfg](int d) { StepOption(cfg.fps_limit, kFps, std::size(kFps), d); };
        choice(c);

        static const char* kPacing[] = {"Precise", "Power saving", "None"};
        UiRow p;
        p.label = "Frame pacing";
        p.value = kPacing[static_cast<int>(cfg.frame_pacing)];
        p.help = "Precise gives the smoothest frame times. Power saving uses less CPU but is a little less even.";
        p.dimmed = cfg.fps_limit <= 0;
        p.at_min = static_cast<int>(cfg.frame_pacing) == 0;
        p.at_max = static_cast<int>(cfg.frame_pacing) == 2;
        p.change = [&cfg](int d) {
            int i = static_cast<int>(cfg.frame_pacing);
            i = d == 0 ? (i + 1) % 3 : std::clamp(i + d, 0, 2);
            cfg.frame_pacing = static_cast<core::FramePacingMode>(i);
        };
        choice(p);

        toggle("FPS counter", cfg.show_fps_counter, "Shows the current frame rate in the top-left corner.");
        toggle("Frame-time graph", cfg.show_frametime_graph,
               "Shows recent frame times. Spikes above the lower line are stutters.");
        section("Right now");
        info("Average", Fmt("%.1f FPS", telem.avg_fps));
        info("Frame time", Fmt("%.2f ms  (p95 %.2f ms)", telem.last_frame_ms, telem.p95_frame_ms));
        break;
    }
    case OverlayTab::Camera: {
        const bool off = !cfg.camera_enabled;
        toggle("Camera adjustments", cfg.camera_enabled,
               "Master switch for everything on this page. Off leaves the camera exactly as the game ships.");
        UiRow f;
        f.kind = RowKind::Choice;
        f.label = "Field of view";
        const int fov = static_cast<int>(std::lround(cfg.fov_degrees));
        f.value = fov == 100 ? std::string("100\xC2\xB0  (original)") : Fmt("%d\xC2\xB0", fov);
        f.help = "Wider shows more of the level around Santa. The original game uses 100\xC2\xB0.";
        f.dimmed = off;
        f.at_min = cfg.fov_degrees <= 60.5f;
        f.at_max = cfg.fov_degrees >= 139.5f;
        f.change = [&cfg](int d) {
            if (d == 0) d = 1;
            cfg.fov_degrees = std::clamp(std::round(cfg.fov_degrees / 5.0f) * 5.0f + 5.0f * d, 60.0f, 140.0f);
        };
        rows.push_back(std::move(f));
        toggle("Ultrawide aspect fix", cfg.ultrawide_aspect_fix,
               "Corrects stretching on 21:9 and wider screens.", off);
        toggle("Camera recenter key", cfg.camera_recenter_enabled,
               "Snaps the camera behind Santa with a key press. Waiting on an engine hook.", off, kTagSoon, true);
        break;
    }
    case OverlayTab::Controls: {
        const bool off = !cfg.controls_enabled;
        toggle("Input adjustments", cfg.controls_enabled,
               "Master switch for this page. Off passes controller and mouse input through untouched.");
        static const float kDz[] = {0.0f, 0.05f, 0.10f, 0.15f, 0.20f, 0.25f, 0.30f, 0.35f, 0.40f};
        UiRow l;
        l.label = "Left stick dead zone";
        l.value = Fmt("%d%%", static_cast<int>(std::lround(cfg.left_stick_deadzone * 100)));
        l.help = "Raise this if Santa creeps while the stick is untouched; lower it for finer control.";
        l.dimmed = off;
        FillLimits(l, kDz, std::size(kDz), cfg.left_stick_deadzone);
        l.change = [&cfg](int d) { StepOption(cfg.left_stick_deadzone, kDz, std::size(kDz), d); };
        choice(l);
        UiRow rz = l;
        rz.label = "Right stick dead zone";
        rz.value = Fmt("%d%%", static_cast<int>(std::lround(cfg.right_stick_deadzone * 100)));
        rz.help = "Raise this if the camera drifts on its own.";
        FillLimits(rz, kDz, std::size(kDz), cfg.right_stick_deadzone);
        rz.change = [&cfg](int d) { StepOption(cfg.right_stick_deadzone, kDz, std::size(kDz), d); };
        choice(rz);
        static const float kSens[] = {0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 1.75f, 2.0f};
        UiRow cs;
        cs.label = "Camera stick speed";
        cs.value = Fmt("%.2fx", cfg.right_stick_sensitivity);
        cs.help = "How fast the right stick turns the camera.";
        cs.dimmed = off;
        FillLimits(cs, kSens, std::size(kSens), cfg.right_stick_sensitivity);
        cs.change = [&cfg](int d) { StepOption(cfg.right_stick_sensitivity, kSens, std::size(kSens), d); };
        choice(cs);
        toggle("Invert camera horizontal", cfg.invert_camera_x, "Flips left/right on the camera stick.", off);
        toggle("Invert camera vertical", cfg.invert_camera_y, "Flips up/down on the camera stick.", off);
        static const float kRumble[] = {0.0f, 0.25f, 0.5f, 0.75f, 1.0f};
        UiRow ru;
        ru.label = "Vibration";
        ru.value = cfg.rumble_scale <= 0.01f ? std::string("Off") : Fmt("%d%%", static_cast<int>(std::lround(cfg.rumble_scale * 100)));
        ru.help = "Controller rumble strength.";
        ru.dimmed = off;
        FillLimits(ru, kRumble, std::size(kRumble), cfg.rumble_scale);
        ru.change = [&cfg](int d) { StepOption(cfg.rumble_scale, kRumble, std::size(kRumble), d); };
        choice(ru);
        static const float kMouse[] = {0.25f, 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 2.0f, 2.5f, 3.0f};
        UiRow ms;
        ms.label = "Mouse sensitivity";
        ms.value = Fmt("%.2fx", cfg.mouse_sensitivity);
        ms.help = "Scales mouse camera movement.";
        ms.dimmed = off;
        FillLimits(ms, kMouse, std::size(kMouse), cfg.mouse_sensitivity);
        ms.change = [&cfg](int d) { StepOption(cfg.mouse_sensitivity, kMouse, std::size(kMouse), d); };
        choice(ms);
        info("Custom remaps", Fmt("%zu keys, %zu buttons", cfg.key_remaps.size(), cfg.gamepad_button_remaps.size()),
             "Remaps are edited in scit-enhanced.toml.");
        break;
    }
    case OverlayTab::Gameplay: {
        const bool off = !cfg.gameplay_enabled;
        toggle("Gameplay features", cfg.gameplay_enabled,
               "Master switch for this page. Off plays exactly like the original game.");
        section("Practice");
        toggle("Practice timer", cfg.practice_mode, "Shows a run timer in the corner of the screen.", off);
        if (cfg.practice_mode) {
            const auto& q = gameplay::GameplayQol::Instance().GetState();
            action("Timer", q.practice_timer_running ? "Pause" : "Start",
                   "Starts or pauses the practice timer.",
                   [](int) { gameplay::GameplayQol::Instance().TogglePracticeTimer(); });
            action("Reset timer", "Reset", "Sets the practice timer back to zero.",
                   [](int) { gameplay::GameplayQol::Instance().ResetPracticeTimer(); });
        }
        toggle("Restart level key", cfg.quick_restart_enabled,
               "Restarts the current level (key set in the config, F5 by default).", off);
        section("Movement assists");
        toggle("Jump buffering", cfg.jump_buffering,
               "Replays a jump pressed just before landing (after the double jump).", off);
        {
            static const int kJb[] = {80, 100, 120, 160, 200};
            UiRow r;
            r.label = "Jump buffer window";
            r.value = Fmt("%d ms", cfg.jump_buffer_ms);
            r.help = "How early a jump press still counts.";
            r.dimmed = off || !cfg.jump_buffering;
            FillLimits(r, kJb, std::size(kJb), cfg.jump_buffer_ms);
            r.change = [&cfg](int d) { StepOption(cfg.jump_buffer_ms, kJb, std::size(kJb), d); };
            choice(r);
        }
        toggle("Coyote time", cfg.coyote_time_override,
               "Lets you jump a moment after running off a ledge.", off);
        {
            static const int kCt[] = {100, 150, 200, 250};
            UiRow r;
            r.label = "Coyote time window";
            r.value = cfg.coyote_time_ms == 100 ? std::string("100 ms  (original)") : Fmt("%d ms", cfg.coyote_time_ms);
            r.help = "How long after leaving a ledge a jump still works.";
            r.dimmed = off || !cfg.coyote_time_override;
            FillLimits(r, kCt, std::size(kCt), cfg.coyote_time_ms);
            r.change = [&cfg](int d) { StepOption(cfg.coyote_time_ms, kCt, std::size(kCt), d); };
            choice(r);
        }
        {
            static const float kAir[] = {1.0f, 1.25f, 1.5f, 1.75f};
            UiRow r;
            r.label = "Air control";
            r.value = cfg.air_control_scale <= 1.001f ? std::string("1.00x  (original)") : Fmt("%.2fx", cfg.air_control_scale);
            r.help = "How much you can steer mid-jump.";
            r.dimmed = off;
            FillLimits(r, kAir, std::size(kAir), cfg.air_control_scale);
            r.change = [&cfg](int d) { StepOption(cfg.air_control_scale, kAir, std::size(kAir), d); };
            choice(r);
        }
        toggle("Presents left", cfg.present_tracker, "Counts the presents left in the level.", off);
        toggle("Infinite lives", cfg.infinite_lives, "A death never costs a life.", off);
        break;
    }
    case OverlayTab::Audio: {
        section("Volume (on top of the game's own)");
        for (const auto& ch : audio::GetAudioChannelsSummary()) {
            UiRow r;
            r.kind = RowKind::Info;
            r.label = ch.name;
            r.value = Fmt("%.0f%%", ch.configured_volume * 100.0f);
            r.tag = ch.live_hook_verified ? nullptr : "Not found";
            r.tag_inactive = true;
            rows.push_back(std::move(r));
        }
        section("Change these in Mod Options in the game's menus.");
        break;
    }
    case OverlayTab::Diagnostics: {
        const auto hookSnap = hooks::HookManager::Instance().GetSnapshot();
        info("Active hooks", Fmt("%zu", hookSnap.size()));
        info("Loaded modules", Fmt("%zu", build.modules.size()));
        section("Engine signatures");
        if (plugin.GetSignatureResults().empty()) {
            info("None scanned", "Unknown game build, safe mode", "", kAmber);
        }
        for (const auto& sig : plugin.GetSignatureResults()) {
            info(sig.name.c_str(), sig.validated ? Fmt("OK  (0x%X)", static_cast<unsigned>(sig.rva)) : std::string("Not found"),
                 "", sig.validated ? kGreen : kRed);
        }
        section("Report");
        action("Diagnostic report", "Export", "Writes scit-enhanced-diag.txt next to the game. Attach it to bug reports.",
               [this, &plugin](int) {
                   const bool ok = plugin.ExportDiagnostics();
                   SetStatus(ok ? "Saved scit-enhanced-diag.txt" : "Could not write the diagnostic report", ok);
               });
        break;
    }
    default:
        break;
    }
}

// ============================================================================
// Settings window
// ============================================================================

void OverlayRenderer::DrawMenu(core::ModConfig& cfg, float W, float H) {
    auto in = input::InputManager::Instance().ConsumeFrameInput();
    if (in.from_gamepad && (in.key_up || in.key_down || in.key_left || in.key_right || in.key_enter ||
                            in.key_tab_next || in.key_tab_prev)) {
        used_gamepad_ = true;
    } else if (in.mouse_moved || in.mouse_clicked || (!in.from_gamepad && (in.key_up || in.key_down || in.key_enter))) {
        used_gamepad_ = false;
    }

    // Window client coords -> back buffer pixels
    if (in.mouse_x >= 0 && in.client_w > 0 && in.client_h > 0) {
        mouse_x_ = static_cast<float>(in.mouse_x) * W / static_cast<float>(in.client_w);
        mouse_y_ = static_cast<float>(in.mouse_y) * H / static_cast<float>(in.client_h);
    } else if (in.mouse_x >= 0) {
        mouse_x_ = static_cast<float>(in.mouse_x);
        mouse_y_ = static_cast<float>(in.mouse_y);
    }
    const float mx = mouse_x_, my = mouse_y_;
    const bool click = in.mouse_clicked;
    auto hit = [&](float x, float y, float w, float h) { return mx >= x && mx < x + w && my >= y && my < y + h; };

    const double t = Now() - open_time_;
    const float fadeIn = static_cast<float>(std::clamp(t / 0.12, 0.0, 1.0));

    // Dim the game behind the window
    alpha_mul_ = fadeIn;
    Rect(0, 0, W, H, Argb(120, 4, 7, 12));

    // Window geometry
    const float pw = S(860), ph = S(600);
    const float px = std::round((W - pw) * 0.5f);
    const float py = std::round((H - ph) * 0.5f + (1.0f - fadeIn) * S(10));
    const float rad = S(14);
    const float headerH = S(66);
    const float footerH = S(54);

    Shadow(px, py, pw, ph, rad, S(26), 150);
    RoundRect(px, py, pw, ph, rad, kPanelTop, kPanelBot);

    // Header (rounded top, square bottom)
    RoundRect(px, py, pw, headerH + rad, rad, kHeaderTop, kHeaderBot);
    RectV(px, py + headerH, pw, rad, Lerp(kPanelTop, kPanelBot, headerH / ph), Lerp(kPanelTop, kPanelBot, (headerH + rad) / ph));
    Rect(px, py + headerH - S(2), pw, S(2), kGold);

    const float titleX = px + S(24);
    Text(FontId::Title, titleX, py + S(9), core::kDefinitive ? "Double Trouble" : "Rewrapped", kText);
    Text(FontId::Small, titleX, py + S(9) + FontH(FontId::Title) - S(2),
         "Santa Claus in Trouble  \xC2\xB7  v" SCIT_ENHANCED_VERSION, Argb(255, 246, 206, 196));

    // Close button
    const float cbS = S(30);
    const float cbX = px + pw - S(16) - cbS, cbY = py + (headerH - cbS) * 0.5f - S(1);
    const bool cbHover = hit(cbX, cbY, cbS, cbS);
    if (cbHover) RoundRect(cbX, cbY, cbS, cbS, S(8), Argb(70, 255, 255, 255));
    const char* xglyph = "\xC3\x97"; // ×
    Text(FontId::Title, cbX + (cbS - Measure(FontId::Title, xglyph)) * 0.5f, cbY + (cbS - FontH(FontId::Title)) * 0.5f, xglyph, kText);
    if (cbHover && click) {
        input::InputManager::Instance().SetOverlayOpen(false);
        return;
    }

    // Status chips
    {
        const auto& build = core::PluginMain::Instance().GetBuildInfo();
        const auto lb = core::EvaluateLeaderboardCompatibility(cfg);
        float cx = cbX - S(12);
        auto chip = [&](const char* text, D3DCOLOR dot) {
            const float w = S(26) + Measure(FontId::Small, text) + S(12);
            const float h = S(26);
            cx -= w;
            const float cy = py + (headerH - h) * 0.5f - S(1);
            RoundRect(cx, cy, w, h, h * 0.5f, Argb(90, 0, 0, 0));
            Circle(cx + S(13), cy + h * 0.5f, S(4), dot);
            Text(FontId::Small, cx + S(23), cy + (h - FontH(FontId::Small)) * 0.5f, text, kText);
            cx -= S(8);
        };
        chip(build.is_known_game_build ? "Active" : "Safe mode", build.is_known_game_build ? kGreen : kAmber);
        if (!lb.leaderboard_compatible) chip("Leaderboards off", kAmber);
    }

    // ---- sidebar
    const float sbX = px + S(14), sbY = py + headerH + S(14);
    const float sbW = S(188);
    const float tabH = S(38), tabGap = S(4);
    const int nTabs = static_cast<int>(OverlayTab::Count);
    for (int i = 0; i < nTabs; ++i) {
        const float ty = sbY + i * (tabH + tabGap);
        const bool active = static_cast<int>(active_tab_) == i;
        const bool hov = hit(sbX, ty, sbW, tabH);
        if (active) {
            RoundRect(sbX, ty, sbW, tabH, S(8), kRowSel);
            RoundRect(sbX, ty + S(9), S(4), tabH - S(18), S(2), kGold);
        } else if (hov) {
            RoundRect(sbX, ty, sbW, tabH, S(8), kRowHover);
        }
        Text(FontId::Body, sbX + S(16), ty + (tabH - FontH(FontId::Body)) * 0.5f, kTabNames[i],
             active ? kText : (hov ? Argb(255, 210, 218, 230) : kTextMuted));
        if (hov && click) active_tab_ = static_cast<OverlayTab>(i);
    }
    const int tabSteps = in.key_tab_next - in.key_tab_prev;
    if (tabSteps != 0) {
        active_tab_ = static_cast<OverlayTab>(((static_cast<int>(active_tab_) + tabSteps) % nTabs + nTabs) % nTabs);
    }
    // vertical divider
    Rect(sbX + sbW + S(13), py + headerH + S(14), std::max(1.0f, S(1)), ph - headerH - footerH - S(28), Argb(255, 34, 44, 62));

    // ---- content
    const int tabIdx = static_cast<int>(active_tab_);
    std::vector<UiRow> rows;
    BuildRows(cfg, rows);

    const float cX = sbX + sbW + S(28);
    const float cW = px + pw - S(22) - cX;
    float cy = py + headerH + S(14);
    Text(FontId::Heading, cX, cy, kTabNames[tabIdx], kText);
    cy += FontH(FontId::Heading) + S(2);
    Text(FontId::Small, cX, cy, Fit(FontId::Small, kTabBlurbs[tabIdx], cW), kTextMuted);
    cy += FontH(FontId::Small) + S(12);

    const float helpH = S(48);
    const float listTop = cy;
    const float listBottom = py + ph - footerH - helpH - S(12);
    const float rowH = S(38), sectionH = S(28), rowGap = S(3);

    // Selection: keep on a selectable row
    int& sel = selected_[tabIdx];
    int& first = first_row_[tabIdx];
    const int nRows = static_cast<int>(rows.size());
    auto selectable = [&](int i) { return i >= 0 && i < nRows && rows[static_cast<size_t>(i)].Selectable(); };
    if (!selectable(sel)) {
        int fix = -1;
        for (int i = std::clamp(sel, 0, std::max(0, nRows - 1)); i < nRows; ++i) if (selectable(i)) { fix = i; break; }
        if (fix < 0) for (int i = std::min(sel, nRows - 1); i >= 0; --i) if (selectable(i)) { fix = i; break; }
        sel = fix;
    }
    auto moveSel = [&](int dir) {
        if (sel < 0) return;
        int i = sel;
        for (int n = 0; n < nRows; ++n) {
            i = (i + dir + nRows) % nRows;
            if (selectable(i)) { sel = i; return; }
        }
    };
    for (int k = 0; k < in.key_down; ++k) moveSel(+1);
    for (int k = 0; k < in.key_up; ++k) moveSel(-1);

    // Scrolling (whole rows)
    auto heightOf = [&](int i) { return rows[static_cast<size_t>(i)].kind == RowKind::Section ? sectionH : rowH; };
    auto lastVisibleFrom = [&](int start) {
        float yy = listTop;
        int last = start - 1;
        for (int i = start; i < nRows; ++i) {
            yy += heightOf(i);
            if (yy > listBottom + 0.5f) break;
            last = i;
            yy += rowGap;
        }
        return last;
    };
    first = std::clamp(first - in.wheel_steps, 0, std::max(0, nRows - 1));
    if (in.wheel_steps == 0 && sel >= 0) {
        if (sel < first) first = sel;
        while (first < sel && lastVisibleFrom(first) < sel) ++first;
        // keep the section header above the first selectable row visible
        if (first > 0 && first == sel && rows[static_cast<size_t>(first - 1)].kind == RowKind::Section) --first;
    }
    while (first > 0 && lastVisibleFrom(first - 1) >= nRows - 1) --first; // don't leave blank space at the end
    const int lastVis = lastVisibleFrom(first);

    bool changed = false;
    auto apply = [&](UiRow& r, int dir) {
        if (r.change) {
            r.change(dir);
            if (r.kind != RowKind::Action) changed = true;
        }
    };

    float ry = listTop;
    for (int i = first; i <= lastVis; ++i) {
        UiRow& r = rows[static_cast<size_t>(i)];
        const float h = heightOf(i);
        if (r.kind == RowKind::Section) {
            Text(FontId::Small, cX + S(2), ry + h - FontH(FontId::Small) - S(4), r.label, kGold);
            ry += h + rowGap;
            continue;
        }
        const bool hov = hit(cX, ry, cW, h);
        if (hov && in.mouse_moved && r.Selectable()) sel = i;
        const bool isSel = (i == sel);
        if (isSel) {
            RoundRect(cX, ry, cW, h, S(8), kRowSel);
            RoundRect(cX, ry + S(10), S(4), h - S(20), S(2), kGold);
        } else if (hov && r.Selectable()) {
            RoundRect(cX, ry, cW, h, S(8), kRowHover);
        }

        const float dimMul = r.dimmed ? 0.55f : 1.0f;
        const D3DCOLOR labelCol = WithAlpha(r.kind == RowKind::Info ? kTextMuted : kText, dimMul);
        const float textY = ry + (h - FontH(FontId::Body)) * 0.5f;

        // Right-hand control geometry
        const float ctrlR = cX + cW - S(14);
        float ctrlW = 0;
        if (r.kind == RowKind::Toggle) ctrlW = S(46);
        else if (r.kind == RowKind::Choice) ctrlW = S(216);
        else if (r.kind == RowKind::Action) ctrlW = std::max(S(96), Measure(FontId::Body, r.value) + S(32));
        else ctrlW = std::min(cW * 0.55f, Measure(FontId::Body, r.value));

        // Label + tag chip
        const float labelMax = cW - S(28) - ctrlW - S(16);
        float lw = Text(FontId::Body, cX + S(16), textY, Fit(FontId::Body, r.label, labelMax), labelCol);
        if (r.tag && lw + S(16) + Measure(FontId::Small, r.tag) + S(16) < labelMax) {
            const float tw = Measure(FontId::Small, r.tag) + S(14);
            const float th = S(20);
            const float tx = cX + S(16) + lw + S(10);
            const float tyy = ry + (h - th) * 0.5f;
            RoundRect(tx, tyy, tw, th, th * 0.5f, WithAlpha(r.tag_inactive ? kTagInactiveBg : kTagRestartBg, dimMul));
            Text(FontId::Small, tx + S(7), tyy + (th - FontH(FontId::Small)) * 0.5f, r.tag,
                 WithAlpha(r.tag_inactive ? Argb(255, 186, 194, 208) : Argb(255, 200, 222, 255), dimMul));
        }

        switch (r.kind) {
        case RowKind::Toggle: {
            const float tw = S(46), th = S(24);
            const float tx = ctrlR - tw, ty = ry + (h - th) * 0.5f;
            RoundRect(tx, ty, tw, th, th * 0.5f, WithAlpha(r.on ? kToggleOn : kToggleOff, dimMul));
            const float kr = th * 0.5f - S(3);
            const float kx = r.on ? tx + tw - th * 0.5f : tx + th * 0.5f;
            Circle(kx, ty + th * 0.5f, kr, WithAlpha(Argb(255, 250, 250, 252), dimMul));
            const char* st = r.on ? "On" : "Off";
            Text(FontId::Small, tx - S(10) - Measure(FontId::Small, st), ry + (h - FontH(FontId::Small)) * 0.5f, st,
                 WithAlpha(r.on ? kText : kTextMuted, dimMul));
            if (hov && click) { apply(r, 0); sel = i; }
            break;
        }
        case RowKind::Choice: {
            const float cw = ctrlW, ch = S(30);
            const float bx = ctrlR - cw, by = ry + (h - ch) * 0.5f;
            RoundRect(bx, by, cw, ch, S(7), WithAlpha(isSel ? Argb(255, 22, 30, 44) : Argb(255, 28, 37, 54), dimMul));
            const float arrowW = S(30);
            const bool hl = hit(bx, by, arrowW, ch);
            const bool hr = hit(bx + cw - arrowW, by, arrowW, ch);
            const char* la = "\xE2\x80\xB9"; // ‹
            const char* ra = "\xE2\x80\xBA"; // ›
            const D3DCOLOR arrowOn = isSel || hov ? kGold : kTextMuted;
            const D3DCOLOR lc = WithAlpha(r.at_min ? kTextDim : (hl ? kText : arrowOn), dimMul * (r.at_min ? 0.6f : 1.0f));
            const D3DCOLOR rc = WithAlpha(r.at_max ? kTextDim : (hr ? kText : arrowOn), dimMul * (r.at_max ? 0.6f : 1.0f));
            Text(FontId::Title, bx + (arrowW - Measure(FontId::Title, la)) * 0.5f, by + (ch - FontH(FontId::Title)) * 0.5f - S(1), la, lc);
            Text(FontId::Title, bx + cw - arrowW + (arrowW - Measure(FontId::Title, ra)) * 0.5f, by + (ch - FontH(FontId::Title)) * 0.5f - S(1), ra, rc);
            const std::string val = Fit(FontId::Body, r.value, cw - arrowW * 2);
            Text(FontId::Body, bx + (cw - Measure(FontId::Body, val)) * 0.5f, by + (ch - FontH(FontId::Body)) * 0.5f, val,
                 WithAlpha(kText, dimMul));
            if (hov && click) {
                sel = i;
                if (hl) apply(r, -1);
                else if (hr) apply(r, +1);
                else apply(r, 0);
            }
            break;
        }
        case RowKind::Action: {
            const float bw = ctrlW, bh = S(28);
            const float bx = ctrlR - bw, by = ry + (h - bh) * 0.5f;
            const bool bhov = hit(bx, by, bw, bh);
            RoundRect(bx, by, bw, bh, S(7), isSel || bhov ? Argb(255, 200, 150, 64) : Argb(255, 58, 72, 96));
            Text(FontId::Body, bx + (bw - Measure(FontId::Body, r.value)) * 0.5f, by + (bh - FontH(FontId::Body)) * 0.5f,
                 r.value, isSel || bhov ? Argb(255, 34, 22, 6) : kText);
            if (hov && click) { apply(r, 0); sel = i; }
            break;
        }
        case RowKind::Info: {
            const std::string val = Fit(FontId::Body, r.value, ctrlW + S(1));
            Text(FontId::Body, ctrlR - Measure(FontId::Body, val), textY, val, r.value_color ? r.value_color : kText);
            break;
        }
        default:
            break;
        }
        ry += h + rowGap;
    }

    // Keyboard / pad changes on the selected row
    if (sel >= 0 && sel < nRows) {
        UiRow& r = rows[static_cast<size_t>(sel)];
        for (int k = 0; k < in.key_left; ++k) apply(r, r.kind == RowKind::Choice ? -1 : 0);
        for (int k = 0; k < in.key_right; ++k) apply(r, r.kind == RowKind::Choice ? +1 : 0);
        for (int k = 0; k < in.key_enter; ++k) apply(r, 0);
    }
    if (changed) MarkChanged(cfg);

    // Scrollbar (only when the page doesn't fit)
    if (first > 0 || lastVis < nRows - 1) {
        float total = 0, before = 0, shown = 0;
        for (int i = 0; i < nRows; ++i) {
            const float hh = heightOf(i) + rowGap;
            total += hh;
            if (i < first) before += hh;
            else if (i <= lastVis) shown += hh;
        }
        const float trackX = cX + cW + S(8), trackW = S(4);
        const float trackH = listBottom - listTop;
        RoundRect(trackX, listTop, trackW, trackH, trackW * 0.5f, Argb(255, 30, 40, 58));
        const float thumbH = std::max(S(24), trackH * shown / total);
        const float thumbY = listTop + (trackH - thumbH) * (before / std::max(1.0f, total - shown));
        RoundRect(trackX, std::min(thumbY, listBottom - thumbH), trackW, thumbH, trackW * 0.5f, Argb(255, 120, 134, 158));
    }

    // Help card for the selected row
    {
        const float hy = py + ph - footerH - helpH - S(4);
        RoundRect(cX, hy, cW, helpH, S(8), kCard);
        const char* help = (sel >= 0 && sel < nRows && rows[static_cast<size_t>(sel)].help && *rows[static_cast<size_t>(sel)].help)
                               ? rows[static_cast<size_t>(sel)].help
                               : (tabIdx == static_cast<int>(OverlayTab::Overview)
                                      ? "Changes apply right away unless marked Restart. Press Save to keep them for next time."
                                      : kTabBlurbs[tabIdx]);
        const float lineH = std::round(FontH(FontId::Small) * 1.15f);
        const int lines = std::max(1, std::min(2, static_cast<int>(Measure(FontId::Small, help) / (cW - S(28))) + 1));
        TextWrapped(FontId::Small, cX + S(14), hy + (helpH - lines * lineH) * 0.5f, cW - S(28), help, Argb(255, 196, 206, 222), 2);
    }

    // ---- footer
    const float fy = py + ph - footerH;
    Rect(px + S(14), fy, pw - S(28), std::max(1.0f, S(1)), Argb(255, 34, 44, 62));
    {
        // key hints
        struct Hint { const char* key; const char* what; };
        static const Hint kKb[] = {{"\xE2\x86\x91\xE2\x86\x93", "Select"}, {"\xE2\x86\x90\xE2\x86\x92", "Change"},
                                   {"Tab", "Page"}, {"Esc", "Close"}};
        static const Hint kPad[] = {{"D-pad", "Select / change"}, {"A", "Toggle"}, {"LB RB", "Page"}, {"B", "Close"}};
        const Hint* hints = used_gamepad_ ? kPad : kKb;
        float hx = px + S(22);
        const float kh = S(22);
        const float ky = fy + (footerH - kh) * 0.5f;
        for (int i = 0; i < 4; ++i) {
            const float kw = Measure(FontId::Small, hints[i].key) + S(14);
            RoundRect(hx, ky, kw, kh, S(5), Argb(255, 44, 56, 78));
            Text(FontId::Small, hx + S(7), ky + (kh - FontH(FontId::Small)) * 0.5f, hints[i].key, kText);
            hx += kw + S(6);
            hx += Text(FontId::Small, hx, ky + (kh - FontH(FontId::Small)) * 0.5f, hints[i].what, kTextMuted) + S(16);
        }

        // Save button
        const char* saveLbl = dirty_ ? "Save changes" : "Saved";
        const float bw = Measure(FontId::Body, saveLbl) + S(36), bh = S(32);
        const float bx = px + pw - S(22) - bw, by = fy + (footerH - bh) * 0.5f;
        const bool bhov = hit(bx, by, bw, bh);
        if (dirty_) {
            RoundRect(bx, by, bw, bh, S(8), bhov ? Argb(255, 250, 206, 112) : Argb(255, 236, 186, 88),
                      bhov ? Argb(255, 228, 170, 70) : Argb(255, 206, 150, 56));
            Text(FontId::Body, bx + S(18), by + (bh - FontH(FontId::Body)) * 0.5f, saveLbl, Argb(255, 40, 24, 6));
        } else {
            RoundRect(bx, by, bw, bh, S(8), Argb(255, 34, 44, 62));
            Text(FontId::Body, bx + S(18), by + (bh - FontH(FontId::Body)) * 0.5f, saveLbl, kTextMuted);
        }
        if (bhov && click && dirty_) {
            const bool saved = core::PluginMain::Instance().SaveConfig();
            if (saved) {
                saved_snapshot_ = core::SerializeConfigToml(cfg);
                dirty_ = false;
            }
            SetStatus(saved ? "Settings saved" : "Could not save scit-enhanced.toml", saved);
        }

        // Toast left of the button
        const double age = Now() - status_time_;
        if (!status_text_.empty() && age < 3.5) {
            const float a = static_cast<float>(std::clamp((3.5 - age) / 0.5, 0.0, 1.0));
            const float sw = Measure(FontId::Small, status_text_);
            const float saved = alpha_mul_;
            alpha_mul_ *= a;
            Text(FontId::Small, bx - S(14) - sw, fy + (footerH - FontH(FontId::Small)) * 0.5f, status_text_,
                 status_good_ ? kGreen : kRed);
            alpha_mul_ = saved;
        } else if (dirty_) {
            const char* note = "Unsaved changes";
            Text(FontId::Small, bx - S(14) - Measure(FontId::Small, note), fy + (footerH - FontH(FontId::Small)) * 0.5f, note, kAmber);
        }
    }

    // Cursor on top of everything (works in exclusive fullscreen, where the OS cursor is hidden)
    alpha_mul_ = 1.0f;
    if (mx >= 0 && my >= 0 && !used_gamepad_) {
        const float x0 = std::round(mx - cursor_hot_x_), y0 = std::round(my - cursor_hot_y_);
        Quad(x0, y0, x0 + cursor_.w, y0 + cursor_.h, cursor_.u0, cursor_.v0, cursor_.u1, cursor_.v1, 0xFFFFFFFF, 0xFFFFFFFF);
    }
}

} // namespace scit::overlay
