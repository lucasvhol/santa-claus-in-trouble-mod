// The Definitive edition's guides in a level, in the look of its menus: the finder's compass, the tag at a checkpoint, and the list of checkpoints
// (which is DrawBook's, menu::book::kTravel). Included in overlay_renderer.cpp.
namespace {
constexpr D3DCOLOR kGuideInk = 0xff5c4d45, kGuideSoft = 0xff86756a, kGuideRed = 0xffc9303f, kGuideRedDark = 0xff8e1623, kGuideOrange = 0xffd9782a, kGuideOrangeDark = 0xff8f4a12,
                   kGuidePaper = 0xfffffaf0, kGuidePaperLow = 0xffefe2cc, kGuideGold = 0xffe9bb5c;
}
void OverlayRenderer::CleanLine(float px, float x, float cy, const std::string& s, D3DCOLOR c) {
    UseTex(clean_.Texture());
    clean_.Lay(px, x, cy, s, [&](const CleanText::Glyph& g, float gx, float gy) { QuadRaw(gx, gy, gx + float(g.w), gy + float(g.h), g.u0, g.v0, g.u1, g.v1, c, c); });
    UseTex(atlas_);
}
// A slip of the menus' paper with a thin coloured edge.
void OverlayRenderer::PaperTag(float x, float y, float w, float h, float u, bool garden) {
    const float r = h * 0.5f, a = std::max(1.f, std::round(1.6f * u)), b = a + std::max(1.f, std::round(2.2f * u));
    Shadow(x - b, y - b + 3.f * u, w + 2.f * b, h + 2.f * b, r + b, 10.f * u, 95);
    RoundRect(x - b, y - b, w + 2.f * b, h + 2.f * b, r + b, garden ? kGuideOrange : kGuideRed, garden ? kGuideOrangeDark : kGuideRedDark);
    RoundRect(x - a, y - a, w + 2.f * a, h + 2.f * a, r + a, 0xffffe49a, kGuideGold);
    RoundRect(x, y, w, h, r, kGuidePaper, kGuidePaperLow);
}
// A triangle with smooth edges: it ends half a pixel inside its outline and fades over the next one.
void OverlayRenderer::SmoothTri(float x0, float y0, float x1, float y1, float x2, float y2, D3DCOLOR c) {
    UseTex(atlas_);
    if (alpha_mul_ < 0.999f) c = WithAlpha(c, alpha_mul_);
    const float px[3] = { x0, x1, x2 }, py[3] = { y0, y1, y2 };
    const float turn = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0) > 0.f ? 1.f : -1.f;
    float nx[3], ny[3], ix[3], iy[3], ox[3], oy[3];
    for (int k = 0; k < 3; ++k) {   // which way is out of each side
        const float dx = px[(k + 1) % 3] - px[k], dy = py[(k + 1) % 3] - py[k], l = std::max(0.01f, std::hypot(dx, dy));
        nx[k] = dy / l * turn; ny[k] = -dx / l * turn;
    }
    for (int k = 0; k < 3; ++k) {
        const int b = (k + 2) % 3;
        const float m = 0.5f / std::max(0.2f, 1.f + nx[k] * nx[b] + ny[k] * ny[b]), mx = (nx[k] + nx[b]) * m, my = (ny[k] + ny[b]) * m;
        ix[k] = px[k] - mx - 0.5f; iy[k] = py[k] - my - 0.5f; ox[k] = px[k] + mx - 0.5f; oy[k] = py[k] + my - 0.5f;
    }
    const float u = (white_.u0 + white_.u1) * 0.5f, v = (white_.v0 + white_.v1) * 0.5f;
    const D3DCOLOR none = c & 0xffffff;
    const auto put = [&](float x, float y, D3DCOLOR col) { verts_.push_back(Vertex{ x, y, 0.f, 1.f, col, u, v }); };
    for (int k = 0; k < 3; ++k) put(ix[k], iy[k], c);
    for (int k = 0; k < 3; ++k) {
        const int n = (k + 1) % 3;
        put(ix[k], iy[k], c); put(ix[n], iy[n], c); put(ox[k], oy[k], none);
        put(ix[n], iy[n], c); put(ox[n], oy[n], none); put(ox[k], oy[k], none);
    }
}
// One thing to collect, h high, in the middle of a place.
void OverlayRenderer::CollectIcon(int family, int kind, float cx, float cy, float h) {
    kind = std::clamp(kind, 0, 2);
    const int id = family == 2 && skin::HaveEggs() ? skin::kEggs + kind : family == 1 && skin::HaveVegetables() ? skin::kCarrot + kind : skin::kPresentPurple + kind;
    skin::UvRect r{};
    if (!skin::SpriteUv(id, r)) return;
    const float k = h / std::max(r.w, r.h), w = r.w * k, high = r.h * k;
    SkinSprite(id, cx - w * 0.5f, cy - high * 0.5f, w, high);
    UseTex(atlas_);
}

// The finder: a small compass at the top. The thing itself in the middle, a pointer on the rim towards it (up = ahead), and below how far, whether it
// is higher or lower, and how many are left.
void OverlayRenderer::DrawCompass(IDirect3DDevice9* device, float W, float H) {
    const auto v = gameplay::moves::Finder();
    if (!v.visible || !skin_tex_ || SkinPending()) return;
    const float u = H / 1080.f, cx = std::round(W * 0.5f), cy = std::round(std::max(82.f * u, ModeHudBottom() + 76.f * u));
    const bool garden = v.garden != 0;
    RegisterGameFont();
    clean_.Ready();
    clean_.Begin(device, H);
    alpha_mul_ = std::clamp(v.fade, 0.f, 1.f);
    const float R = 35.f * u;
    if (!v.none_left) {   // the pointer first: its foot is under the rim
        const float a = v.angle_deg * 0.017453292f, s = std::sin(a), c = -std::cos(a);
        const auto wedge = [&](float tip, float half, D3DCOLOR col) {   // its sides go on under the rim
            const float foot = R - 6.f * u, fx = cx + s * foot, fy = cy + c * foot;
            SmoothTri(cx + s * tip, cy + c * tip, fx - c * half, fy + s * half, fx + c * half, fy - s * half, col);
        };
        wedge(R + 29.f * u, 29.f * u, garden ? kGuideOrangeDark : kGuideRedDark);
        wedge(R + 25.5f * u, 26.f * u, 0xffffe49a);
        wedge(R + 21.f * u, 22.f * u, garden ? kGuideOrange : kGuideRed);
    }
    Shadow(cx - R - 6.f * u, cy - R - 3.f * u, 2.f * R + 12.f * u, 2.f * R + 12.f * u, R + 6.f * u, 10.f * u, 95);
    Circle(cx, cy, R + 6.f * u, garden ? kGuideOrangeDark : kGuideRedDark);
    Circle(cx, cy - 0.5f * u, R + 4.6f * u, garden ? kGuideOrange : kGuideRed);
    Circle(cx, cy, R + 1.8f * u, 0xffffe49a);
    Circle(cx, cy, R, kGuidePaperLow);
    Circle(cx, cy - 1.f * u, R - 1.5f * u, kGuidePaper);
    if (v.none_left) { SkinSprite(skin::kCheck, cx - 21.f * u, cy - 21.f * u, 42.f * u, 42.f * u); UseTex(atlas_); }
    else CollectIcon(v.garden, v.variant, cx, cy, 50.f * u);

    const float px = 23.f * u, little = 19.f * u, h = 34.f * u, y = std::round(cy + R + 25.f * u);
    if (v.none_left) {
        const char* text = v.garden == 2 ? "All Eggs Found" : v.garden ? "All Vegetables Found" : "All Presents Found";
        const float w = clean_.Measure(px, text);
        PaperTag(std::round(cx - w * 0.5f - 18.f * u), y, w + 36.f * u, h, u, garden);
        CleanLine(px, std::round(cx - w * 0.5f), y + h * 0.5f, text, kGuideInk);
    } else {
        const std::string far_ = Fmt("%.0f m", double(v.distance)), left = Fmt("%d left", v.left);
        const int way = v.height > 2.5f ? 1 : v.height < -2.5f ? -1 : 0;
        const float fw = clean_.Measure(px, far_), lw = clean_.Measure(little, left), aw = way ? 20.f * u : 0.f, gap = 13.f * u, w = fw + aw + 2.f * gap + lw;
        float x = std::round(cx - w * 0.5f);
        const float mid = y + h * 0.5f;
        PaperTag(x - 17.f * u, y, w + 34.f * u, h, u, garden);
        CleanLine(px, x, mid, far_, kGuideInk);
        x += fw;
        if (way) {
            const float ax = x + 14.f * u, q = 6.f * u, d = float(way);
            SmoothTri(ax, mid - q * d, ax - q, mid + q * 0.8f * d, ax + q, mid + q * 0.8f * d, garden ? kGuideOrangeDark : kGuideRed);
            x += aw;
        }
        x += gap;
        Rect(std::round(x), y + 8.f * u, std::max(1.f, 1.5f * u), h - 16.f * u, 0xffcdbba2);
        CleanLine(little, x + gap, mid + 0.5f * u, left, kGuideSoft);
    }
    alpha_mul_ = 1.f;
}

// At a checkpoint: the tag that offers the way to the others, with the button of what is being played with. And the list itself.
void OverlayRenderer::DrawCheckpoints(IDirect3DDevice9* device, const core::ModConfig& cfg, float W, float H) {
    const auto& v = gameplay::travel::Get();
    if (!skin_tex_ || SkinPending()) return;
    const bool pad = (cfg.checkpoint_travel || cfg.blizzard_travel || v.prompt || v.open) && menu::UsingPad();   // asked every frame: it goes by what has moved since the last time
    const float u = H / 1080.f;
    static float shown = 0.f;
    static double last = 0.0;
    const double now = Now();
    const float step = float(std::clamp(now - last, 0.0, 0.1));
    last = now;
    shown = std::clamp(shown + (v.prompt && !v.open ? step : -step) / 0.18f, 0.f, v.open ? 0.f : 1.f);
    const bool garden = menu::Garden();
    const std::string k = pad ? "Y" : gameplay::travel::KeyName();   // v127: Blizzard's may be any key, or none
    if (shown > 0.01f && !k.empty()) {
        RegisterGameFont();
        clean_.Ready();
        clean_.Begin(device, H);
        const float ease = 1.f - (1.f - shown) * (1.f - shown);
        alpha_mul_ = ease;
        const std::string text = "Go to Another Checkpoint";
        const float px = 24.f * u, h = 46.f * u, high = 32.f * u, key = pad ? high : std::max(high, clean_.Measure(21.f * u, k) + 18.f * u), tw = clean_.Measure(px, text), w = 9.f * u + key + 13.f * u + tw + 24.f * u;
        const float x = std::round((W - w) * 0.5f), y = std::round(H - 150.f * u + (1.f - ease) * 14.f * u), mid = y + h * 0.5f, kx = x + 9.f * u + key * 0.5f;
        PaperTag(x, y, w, h, u, garden);
        if (pad) { Circle(kx, mid, key * 0.5f, 0xff2b2723); Circle(kx, mid - 0.5f * u, key * 0.5f - 2.f * u, 0xff443d37); }
        else { RoundRect(kx - key * 0.5f, mid - high * 0.5f, key, high, 7.f * u, 0xff8f7a66); RoundRect(kx - key * 0.5f + 1.5f * u, mid - high * 0.5f + 1.5f * u, key - 3.f * u, high - 6.f * u, 6.f * u, 0xffffffff, 0xfff3e8d6); }
        CleanLine(21.f * u, std::round(kx - clean_.Measure(21.f * u, k) * 0.5f), mid - (pad ? 0.f : 1.5f * u), k, pad ? 0xffffc93c : kGuideInk);
        CleanLine(px, x + 9.f * u + key + 13.f * u, mid, text, kGuideInk);
        if (garden) CollectIcon(1, 0, x + w - 3.f * u, y - 1.f * u, 36.f * u);
        else { SkinSpriteH(skin::kHolly, x + w - 26.f * u, y - 18.f * u, 38.f * u); UseTex(atlas_); }
        alpha_mul_ = 1.f;
    }
    if (v.open) {
        namespace bo = menu::book;
        static bo::View p;
        p.open = true;
        p.screen = bo::kTravel;
        p.garden = garden;
        p.pad = pad;
        p.title = "Checkpoints";
        const int n = int(v.rows.size()), family = std::clamp(gameplay::collectibles::Now(), 0, 2), most = std::min(n, bo::kStopsShown);
        p.flow.kind = family;
        p.flow.top = std::clamp(p.flow.top, std::max(0, v.sel - most + 1), std::min(v.sel, n - most));
        p.focus = v.sel;
        p.flow.stop.clear();
        for (const auto& r : v.rows) p.flow.stop.push_back({ r.name, r.presents, r.here });
        static const char* const one[3] = { "present", "vegetable", "egg" };
        const auto many = [&](int k) { return std::to_string(k) + " " + one[family] + (k == 1 ? "" : "s"); };
        p.box = !v.left ? std::string("Everything in this level is found.") : many(v.left) + " left" + (v.ahead ? v.ahead == v.left ? std::string(", all near checkpoints you have not reached yet.") : ", " + std::to_string(v.ahead) + " of them near checkpoints you have not reached yet." : ".");
        p.flow.hint = p.pad ? "A: go there     B: stay here" : "Enter: go there     Esc: stay here";
        DrawBook(device, p, cfg, W, H);
        UseTex(atlas_);
    }
    if (v.fade > 0.001f) Rect(0, 0, W, H, Argb(static_cast<int>(std::clamp(v.fade, 0.0f, 1.0f) * 255.0f), 0, 0, 0));
}
