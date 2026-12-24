#pragma once
#include "overlay/hud_art.hpp"

#include "core/config.hpp"

#include "overlay/clean_text.hpp"
#include <d3d9.h>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace scit::overlay {

enum class OverlayTab {
    Overview = 0,
    Display,
    Graphics,
    Performance,
    Camera,
    Controls,
    Gameplay,
    Audio,
    Diagnostics,
    Count,
};

// Game* = Inika Bold, the game's menu typeface (for the panels drawn in the game's style).
enum class FontId { Title = 0, Heading, Body, Small, GameTitle, GameBody, GameSmall, Count };

struct Glyph {
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
    float w = 0, h = 0;   // quad size in pixels
    float xoff = 0;       // left bearing
    float advance = 0;
    bool valid = false;
};

struct AtlasRegion {
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
    float w = 0, h = 0;
};

struct FontData {
    int height = 0;
    int ascent = 0;
    Glyph ascii[96]{};                            // 32..127
    std::vector<std::pair<uint32_t, Glyph>> extra; // a few symbols (arrows, bullets...)
    const Glyph* Find(uint32_t cp) const;
};

struct UiRow; // defined in the .cpp
}
namespace scit::shooter { struct Hud; }
namespace scit::menu { struct ListDraw; struct PlayDraw; namespace front { struct View; } namespace together { struct View; } namespace book { struct View; } }
namespace scit::overlay {

class OverlayRenderer {
public:
    static OverlayRenderer& Instance();

    void Initialize(IDirect3DDevice9* device);
    void Preload(IDirect3DDevice9* device);   // every frame: the game's art is ready before the HUD needs it
    void OnDeviceLost();
    void OnDeviceReset(IDirect3DDevice9* device);
    void Shutdown();

    // Whether anything (menu or HUD) needs drawing this frame.
    bool WantsToDraw(const core::ModConfig& cfg, bool overlay_open) const;
    // Draws onto the device's back buffer. Saves and restores all device state.
    void Render(IDirect3DDevice9* device, core::ModConfig& cfg, bool overlay_open);

private:
    OverlayRenderer() = default;

    // --- resources
    bool BuildAtlas(IDirect3DDevice9* device, float scale);
    void ReleaseAtlas();

    // --- batching primitives
    void Quad(float x0, float y0, float x1, float y1,
              float u0, float v0, float u1, float v1,
              D3DCOLOR top, D3DCOLOR bottom);
    void QuadRaw(float x0, float y0, float x1, float y1,
                 float u0, float v0, float u1, float v1,
                 D3DCOLOR top, D3DCOLOR bottom);
    void UseTex(IDirect3DTexture9* tex);   // vertices from here on use `tex` (one draw call per switch)

    // --- the game's menu art (overlay/game_skin.hpp); only when skin_tex_ is loaded
    void Heart(float cx, float cy, float size, bool full, D3DCOLOR line);
    void DrawHearts(float W, float H);
    void DrawBells(float W, float H);
    void DrawOwnTitle(IDirect3DDevice9* device, float H);
    // v25: the game's own counter style (overlay/hud_art.hpp); `hk` = pixels per HUD unit
    void HudIcon(hudart::Icon icon, float cx, float cy, float w, float h);
    void HudNumber(hudart::Style style, std::string_view s, float x, float y, float hk);
    void HudRow(float W, float H, int row, hudart::Icon icon, int count, bool done);
    void DrawCombo(float W, float H);
    void DrawHazards(float W, float H);   // v73
    void DrawLockOn(float W, float H);
    void Bubble(float cx, float cy, float r);
    void DrawTeam(float W, float H);
    void EnsureSkin(IDirect3DDevice9* device);
    void StartSkin();
    bool SkinPending() const;
    void SkinBlit(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, D3DCOLOR tint);
    void SkinSprite(int id, float x, float y, float w, float h, D3DCOLOR tint = 0xFFFFFFFF, bool flipX = false);
    float SkinSpriteH(int id, float x, float y, float h, D3DCOLOR tint = 0xFFFFFFFF, bool flipX = false);
    void SkinSpriteRot(int id, float cx, float cy, float w, float h, float rad, D3DCOLOR tint = 0xFFFFFFFF);
    void Parchment(float x, float y, float w, float h, float border);
    // The sprite with a solid outline (8 offset copies in the outline colour), like the game's HUD art.
    void SkinSpriteOutlined(int id, float x, float y, float w, float h, D3DCOLOR outline);
    // Text in the game's own menu font (FntInika from the paks); falls back to the bundled Inika.
    float GameText(float px, float x, float y, std::string_view s, D3DCOLOR c);
    void GameTextOutlined(float px, float x, float y, std::string_view s, D3DCOLOR c, D3DCOLOR outline);
    float GameMeasure(float px, std::string_view s) const;
    float GameH(float px) const;
    FontId GameFallback(float px) const;
    void DrawModeHud(float W, float H);
    void DrawShooter(float W, float H);
    void DrawFrost(float W, float H, float k);      // v125: the picture of one who is frozen: k 0 .. 1
    void DrawMate(const shooter::Hud& h, float W, float H, float hk);   // v125: the friend in Blizzard   // v54 Blizzard
    void DrawNight(float W, float H);     // v60 Long Night
    void DrawNightBag(float W, float H, const struct NightHudRef& ref);
    float ModeHudBottom() const;       // v8 game modes: creatures left / Time Attack timer
    void DrawModeResults(float W, float H);   // v8: the rank card at the exit
    void DrawGames(float W, float H, bool behind);   // the Definitive edition's title screen: the other game's title
    void DrawVersion(float W, float H);       // v34: the mod's version on the title screen
    void DrawRandomNotice(float W, float H);  // v9: Random chapter notices
    void DrawGhost(float W, float H);
    void DrawPartner(float W, float H);
    void DrawMarker(float W, float H, float wx, float wy, float wz, const std::string& labelOn, const std::string& labelOff,
                    D3DCOLOR labelColor, float alpha, bool arrowOnScreen = true);         // v10: the Time Attack ghost marker
    void Rect(float x, float y, float w, float h, D3DCOLOR c);
    void RectV(float x, float y, float w, float h, D3DCOLOR top, D3DCOLOR bottom);
    void RoundRect(float x, float y, float w, float h, float r, D3DCOLOR top, D3DCOLOR bottom);
    void RoundRect(float x, float y, float w, float h, float r, D3DCOLOR c) { RoundRect(x, y, w, h, r, c, c); }
    void NineSlice(const AtlasRegion& reg, float x, float y, float w, float h, float r, D3DCOLOR top, D3DCOLOR bottom);
    void Shadow(float x, float y, float w, float h, float r, float blur, uint8_t alpha);
    void Circle(float cx, float cy, float radius, D3DCOLOR c);
    void Tri(float x0, float y0, float x1, float y1, float x2, float y2, D3DCOLOR c);
    void DrawCross(const core::ModConfig& c, float x, float y, float cone, float H);
    void CleanLine(float px, float x, float cy, const std::string& s, D3DCOLOR c);   // overlay_guides.inc: the Definitive edition's guides in a level
    void PaperTag(float x, float y, float w, float h, float u, bool garden);
    void SmoothTri(float x0, float y0, float x1, float y1, float x2, float y2, D3DCOLOR c);
    void CollectIcon(int family, int kind, float cx, float cy, float h);
    void DrawCompass(IDirect3DDevice9* device, float W, float H);
    void DrawCheckpoints(IDirect3DDevice9* device, const core::ModConfig& cfg, float W, float H);
    void Flush(IDirect3DDevice9* device);

    // --- text
    float Text(FontId f, float x, float y, std::string_view s, D3DCOLOR c);
    float Measure(FontId f, std::string_view s) const;
    std::string Fit(FontId f, std::string_view s, float max_w) const;
    int TextWrapped(FontId f, float x, float y, float max_w, std::string_view s, D3DCOLOR c, int max_lines);
    float FontH(FontId f) const { return static_cast<float>(fonts_[static_cast<int>(f)].height); }

    // --- UI
    float S(float units) const;
    void DrawHud(IDirect3DDevice9* device, core::ModConfig& cfg, float W, float H, bool overlay_open);
    void DrawList(const menu::ListDraw& list, float W, float H);   // v91: switches, pills, headers, scroll bar, pointer
    void DrawPlay(IDirect3DDevice9* device, const menu::PlayDraw& d, const core::ModConfig& cfg);   // the Definitive edition's Play and Levels
    void DrawFront(IDirect3DDevice9* device, const menu::front::View& v, const core::ModConfig& cfg, float W, float H);   // the way into a level (menu/front.hpp)
    void DrawBook(IDirect3DDevice9* device, const menu::book::View& v, const core::ModConfig& cfg, float W, float H);   // the Definitive edition's Settings
    void DrawTogether(IDirect3DDevice9* device, const menu::together::View& v, int focus, int part, const core::ModConfig& cfg, float u, float ox, float oy);   // co-op's page, in either's frame (menu/together.hpp)
    float play_w_ = 0.f, play_h_ = 0.f;
    void DrawMenu(core::ModConfig& cfg, float W, float H);
    void BuildRows(core::ModConfig& cfg, std::vector<UiRow>& rows);
    void SetStatus(std::string text, bool good);
    void MarkChanged(const core::ModConfig& cfg);
    double Now() const;

    IDirect3DTexture9* atlas_ = nullptr;
    IDirect3DTexture9* skin_tex_ = nullptr;   // the game's menu atlas (managed pool)
    IDirect3DTexture9* font_tex_ = nullptr;   // the game's menu font, repacked (managed pool)
    IDirect3DTexture9* preview_tex_ = nullptr;
    CleanText clean_;                         // the drawn menus' letters
    IDirect3DTexture9* hud_tex_ = nullptr;
    bool skin_upload_failed_ = false;
    IDirect3DTexture9* cur_tex_ = nullptr;
    std::vector<std::pair<size_t, IDirect3DTexture9*>> segs_;   // texture switches: first vertex, texture
    IDirect3DStateBlock9* state_block_ = nullptr;
    int atlas_size_ = 0;
    float atlas_scale_ = 0.0f;
    float scale_ = 1.0f;
    FontData fonts_[static_cast<int>(FontId::Count)]{};
    AtlasRegion white_{};
    AtlasRegion disc_{};
    AtlasRegion soft_{};
    AtlasRegion cursor_{};
    float cursor_hot_x_ = 0.0f;
    float cursor_hot_y_ = 0.0f;

    struct Vertex {
        float x, y, z, rhw;
        D3DCOLOR color;
        float u, v;
    };
    std::vector<Vertex> verts_;
    float alpha_mul_ = 1.0f;

    // Menu state
    OverlayTab active_tab_ = OverlayTab::Overview;
    int selected_[static_cast<int>(OverlayTab::Count)]{};
    int first_row_[static_cast<int>(OverlayTab::Count)]{};
    bool was_open_ = false;
    double open_time_ = 0.0;
    bool used_gamepad_ = false;
    bool dirty_ = false;
    bool snapshot_taken_ = false;
    std::string saved_snapshot_;
    std::string status_text_;
    bool status_good_ = true;
    double status_time_ = -100.0;
    double first_frame_time_ = -1.0;
    bool menu_ever_opened_ = false;
    float mouse_x_ = -1.0f;
    float mouse_y_ = -1.0f;
};

} // namespace scit::overlay
