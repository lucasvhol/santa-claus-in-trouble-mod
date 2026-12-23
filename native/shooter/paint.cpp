// See paint.hpp.
#include "shooter/paint.hpp"

#include <algorithm>
#include <cmath>

namespace scit::shooter::paint {
namespace {

constexpr float kTwoPi = 6.2831853f;

uint32_t Hash(uint32_t x, uint32_t y, uint32_t s) {
    uint32_t h = x * 0x8DA6B343u ^ y * 0xD8163841u ^ s * 0xCB1AB31Fu;
    h ^= h >> 13; h *= 0x5BD1E995u; h ^= h >> 15;
    return h;
}
float Rand(int x, int y, uint32_t s) { return float(Hash(uint32_t(x), uint32_t(y), s) & 0xFFFF) / 65535.f; }
// Smooth noise that repeats every `px` by `py` cells. 0 .. 1.
float Noise(float x, float y, int px, int py, uint32_t s) {
    const int x0 = int(std::floor(x)), y0 = int(std::floor(y));
    const float fx = x - float(x0), fy = y - float(y0), ux = fx * fx * (3 - 2 * fx), uy = fy * fy * (3 - 2 * fy);
    const auto at = [&](int i, int j) { return Rand(((i % px) + px) % px, ((j % py) + py) % py, s); };
    const float a = at(x0, y0), b = at(x0 + 1, y0), c = at(x0, y0 + 1), d = at(x0 + 1, y0 + 1);
    return (a + (b - a) * ux) * (1 - uy) + (c + (d - c) * ux) * uy;
}
// Several sizes of it on top of each other; u, v in 0 .. 1, `cx` by `cy` cells at the coarsest.
float Cloud(float u, float v, int cx, int cy, int octaves, uint32_t s) {
    float sum = 0.f, amp = 0.5f, total = 0.f;
    for (int o = 0; o < octaves; ++o) {
        sum += Noise(u * float(cx << o), v * float(cy << o), cx << o, cy << o, s + uint32_t(o) * 17u) * amp;
        total += amp;
        amp *= 0.5f;
    }
    return sum / total;
}
uint32_t Grey(float v, float tintR = 1.f, float tintG = 1.f, float tintB = 1.f) {   // v: 0.5 = no change
    const auto ch = [&](float k) { return uint32_t(std::clamp(v * k * 255.f + 0.5f, 0.f, 255.f)); };
    return 0xFF000000u | ch(tintR) << 16 | ch(tintG) << 8 | ch(tintB);
}

} // namespace

void Make(Mat m, std::vector<uint32_t>& out) {
    out.assign(size_t(kSize) * kSize, 0xFF808080u);
    for (int y = 0; y < kSize; ++y)
        for (int x = 0; x < kSize; ++x) {
            const float u = (float(x) + 0.5f) / kSize, v = (float(y) + 0.5f) / kSize;
            uint32_t& px = out[size_t(y) * kSize + x];
            if (m>=kFrostMark) {
                auto ss = [](float e0, float e1, float v) {
                    const float t = std::clamp((v - e0) / (e1 - e0), 0.f, 1.f);
                    return t * t * (3.f - 2.f * t);
                };
                auto mixc = [](uint32_t c0, uint32_t c1, float t) {
                    t = std::clamp(t, 0.f, 1.f);
                    auto ch = [&](int s) {
                        const float a = float((c0 >> s) & 255), b = float((c1 >> s) & 255);
                        return uint32_t(std::clamp(a + (b - a) * t + 0.5f, 0.f, 255.f)) << s;
                    };
                    return ch(16) | ch(8) | ch(0);
                };
                auto bell = [](float v, float c, float w) {
                    const float d = (v - c) / w;
                    return std::exp(-d * d * 2.5f);
                };
                const float dx = 2.f * u - 1.f, dy = 2.f * v - 1.f;
                const float r = std::hypot(dx, dy);
                const float a = std::atan2(dy, dx);
                const float nLow = Cloud(u, v, 4, 4, 3, 71);
                const float nMid = Cloud(u, v, 9, 9, 3, 73);
                const float nFine = Noise(u * 36.f, v * 36.f, 36, 36, 75);
                const float warp = (nLow - 0.5f) * 0.14f + (nMid - 0.5f) * 0.06f;
                const float rw = r + warp;
                // Soft edge fade keeps the circle cleanly feathered inside the quad/fan.
                const float edgeFade = 1.f - ss(0.84f, 0.99f, r);
                uint32_t colour = 0x2C6FB0;
                float alpha = 0.f;

                if (m == kShadow) {
                    const float body = std::max(0.f, 1.f - r * r);
                    colour = mixc(0x142038, 0x24365C, nLow * 0.35f);
                    alpha = 0.48f * std::pow(body, 1.65f);
                } else if (m == kScorch) {
                    // Organic soot wash so the underlying snow or cobblestone reads through.
                    const float soot = (1.f - ss(0.18f, 0.90f, rw)) * (0.28f + 0.28f * nLow + 0.08f * nFine);
                    // Soft domain-warped ember fissures inside the charred patch.
                    const float crackFieldA = std::fabs(Cloud(u + warp * 0.22f, v - warp * 0.18f, 5, 5, 3, 81) - 0.5f);
                    const float crackFieldB = std::fabs(Cloud(u - warp * 0.18f, v + warp * 0.22f, 8, 8, 2, 83) - 0.5f);
                    const float fissureMask = 1.f - ss(0.28f, 0.80f, rw);
                    const float glowWide = (1.f - ss(0.014f, 0.092f, std::min(crackFieldA, crackFieldB))) * fissureMask;
                    const float glowCore = (1.f - ss(0.004f, 0.026f, std::min(crackFieldA, crackFieldB))) * fissureMask;
                    // Smooth softly feathered ember perimeter glow (minimal warp so it reads as heat, not a wavy wire).
                    const float rRim = r + warp * 0.18f;
                    const float rimBreak = 0.62f + 0.38f * nMid;
                    const float rimSoft = bell(rRim, 0.83f, 0.082f) * 0.42f * rimBreak;
                    const float rimCore = bell(rRim, 0.83f, 0.024f) * 0.36f * rimBreak;
                    // Faint glowing spark flecks drifting across the ash.
                    const float spark = ss(0.84f, 0.96f, nFine) * (1.f - ss(0.15f, 0.86f, r)) * (0.5f + 0.5f * nLow);
                    // Soft inner heat bloom.
                    const float heatCenter = (1.f - ss(0.0f, 0.68f, r)) * 0.22f * (0.7f + 0.3f * nMid);

                    colour = mixc(0x1C1217, 0x3D2120, nMid * 0.6f);
                    colour = mixc(colour, 0xCC4416, std::clamp(heatCenter * 2.2f + glowWide * 0.80f + rimSoft * 1.45f, 0.f, 1.f));
                    colour = mixc(colour, 0xFF9C2E, std::clamp(glowCore * 0.85f + rimCore * 1.25f, 0.f, 1.f));
                    colour = mixc(colour, 0xFFE38A, std::clamp(glowCore * glowCore * 0.75f + spark * 0.9f, 0.f, 1.f));
                    alpha = std::clamp(soot + heatCenter * 0.55f + glowWide * 0.34f + glowCore * 0.26f + rimSoft + rimCore + spark * 0.45f, 0.f, 0.78f);
                } else if (m == kThorns) {
                    // Ground contact shadow under the spikes while keeping the terrain readable underneath.
                    const float base = (1.f - ss(0.12f, 0.82f, r + warp * 0.4f)) * (0.24f + 0.22f * nLow + 0.06f * nMid);
                    // Subtle organic ground fissures radiating from the spike cluster.
                    const float crackField = std::fabs(Cloud(u + warp * 0.15f, v - warp * 0.15f, 6, 6, 2, 87) - 0.5f);
                    const float crackMask = (1.f - ss(0.32f, 0.72f, r)) * (0.45f + 0.55f * nMid);
                    const float crackSoft = (1.f - ss(0.015f, 0.085f, crackField)) * crackMask;
                    const float crackCore = (1.f - ss(0.004f, 0.024f, crackField)) * crackMask;
                    // Clean, semi-transparent warning ring with soft feathered glow — unmistakable even on bright grass.
                    const float rRim = r + warp * 0.14f;
                    const float rimBreak = 0.72f + 0.28f * nMid;
                    const float darkHalo = bell(rRim, 0.83f, 0.072f) * 0.44f * rimBreak;
                    const float ringLine = bell(rRim, 0.83f, 0.024f) * 0.56f * rimBreak;
                    // Soft subtle tick glow tucked inside the ring for readability from the platform camera.
                    const float ticks = std::pow(std::max(0.f, std::cos(a * 12.f)), 6.f) * bell(rRim, 0.75f, 0.026f) * 0.34f;

                    colour = mixc(0x21111B, 0x4E1B24, nMid * 0.55f);
                    colour = mixc(colour, 0xA8282E, std::clamp(crackSoft * 0.75f + darkHalo * 1.45f, 0.f, 1.f));
                    colour = mixc(colour, 0xE06834, std::clamp(crackCore * 0.65f + ringLine * 1.15f + ticks * 1.2f, 0.f, 1.f));
                    colour = mixc(colour, 0xFAD292, std::clamp(ringLine * ringLine * 0.70f + ticks * 0.55f, 0.f, 1.f));
                    alpha = std::clamp(base + crackSoft * 0.24f + crackCore * 0.20f + darkHalo + ringLine + ticks, 0.f, 0.74f);
                } else {
                    // kFrostMark / kPortal: luminous crystalline snowflake filigree with feathered ice halo.
                    const bool portal = (m == kPortal);
                    const float sector = std::remainder(a, kTwoPi / 6.f);
                    const float along = r * std::cos(sector), across = r * std::fabs(std::sin(sector));
                    const float armDist = (along > 0.f && along < 0.84f) ? across : 1.f;
                    const float twigA = (across < 0.22f && along > 0.32f) ? std::fabs((along - 0.38f) - across * 0.78f) : 1.f;
                    const float twigB = (across < 0.16f && along > 0.52f) ? std::fabs((along - 0.58f) - across * 0.78f) : 1.f;
                    const float flakeDist = std::min({ armDist, twigA, twigB });
                    const float flakeCore = (1.f - ss(0.008f, 0.022f, flakeDist)) * (1.f - ss(0.76f, 0.88f, r));
                    const float flakeGlow = (1.f - ss(0.014f, 0.055f, flakeDist)) * (1.f - ss(0.72f, 0.88f, r)) * 0.38f;
                    // Delicate star hub.
                    const float hub = (1.f - ss(0.04f, 0.12f, r)) * 0.45f;
                    // Feathered outer perimeter ring + subtle inner ring for portal.
                    const float swirl = portal ? 0.65f + 0.35f * std::sin(a * 3.f + r * 8.f + nLow * 2.f) : 0.72f + 0.28f * nMid;
                    const float outerHalo = bell(r + warp * 0.35f, 0.84f, 0.068f) * 0.30f * swirl;
                    const float outerCore = bell(r + warp * 0.25f, 0.84f, 0.018f) * 0.48f * swirl;
                    const float innerRing = portal ? bell(r, 0.62f, 0.020f) * 0.36f * swirl : 0.f;
                    // Soft frost mist fill.
                    const float mistFill = (1.f - ss(0.10f, 0.90f, r)) * (0.06f + 0.14f * nLow + (portal ? 0.08f * nMid : 0.f));

                    const uint32_t deepCol = portal ? 0x1A6882 : 0x2662A8;
                    const uint32_t midCol  = portal ? 0x5CEEE8 : 0x8ED8FF;
                    const uint32_t tipCol  = portal ? 0xE6FFFF : 0xF0FBFF;
                    colour = mixc(deepCol, midCol, std::clamp(outerHalo * 1.4f + flakeGlow * 1.5f + innerRing * 1.3f, 0.f, 1.f));
                    colour = mixc(colour, tipCol, std::clamp(flakeCore * 0.9f + outerCore * 0.95f + hub * 0.7f, 0.f, 1.f));
                    alpha = std::clamp(mistFill + flakeGlow + flakeCore * 0.62f + hub * 0.5f + outerHalo + outerCore + innerRing, 0.f, portal ? 0.78f : 0.72f);
                }

                alpha *= edgeFade;
                px = (uint32_t(std::clamp(alpha, 0.f, 1.f) * 255.f + 0.5f) << 24) | (colour & 0x00FFFFFFu);
                continue;
            }
            switch (m) {
            case kWood: {   // the grain runs along u: long streaks, a few darker pores, a slow change of tone
                const float streak = Cloud(u, v, 2, 40, 3, 11), tone = Cloud(u, v, 2, 3, 2, 12);
                const float wave = 0.5f + 0.5f * std::sin((v * 14.f + Cloud(u, v, 3, 6, 2, 13) * 2.2f) * kTwoPi);
                const float pore = Noise(u * 64.f, v * 256.f, 64, 256, 14) > 0.93f ? -0.10f : 0.f;
                const float grain=std::pow(1.f-wave,5.f);
                px = Grey(.459f+.070f*streak+.046f*tone+.028f*wave-.054f*grain+.24f*pore,1.04f,1.f,.94f);
                break;
            }
            case kBrick: {  // four rows of two bricks, every other row half a brick on; mortar lighter and a little lower
                const float rows = 4.f, row = std::floor(v * rows), bu = u * 2.f + (int(row) & 1 ? 0.5f : 0.f), fu = bu - std::floor(bu), fv = v * rows - row;
                const float edge = std::min({ fu, 1.f - fu }) * 0.5f * 4.f, edgeV = std::min(fv, 1.f - fv);
                const float joint = std::min(edge / 0.10f, edgeV / 0.13f);
                const int id = int(std::floor(bu)) % 2 + int(row) * 2;
                const float own = Rand(id, 7, 21) * 0.07f - 0.035f, grit = Cloud(u, v, 24, 24, 3, 22) * 0.03f - 0.015f;   // v80: clean bricks
                if (joint < 1.f) px = Grey(0.94f - 0.10f * joint + grit, 0.46f, 0.86f, 1.06f);   // v101: pale mortar whatever the brick's own red (it was a faint line)
                else px = Grey(0.47f + own + grit + 0.05f * std::min(1.f, (joint - 1.f) * 0.6f), 1.03f, 0.98f, 0.96f);
                break;
            }
            case kWool: {   // knitting: rows of little V stitches
                const float cols = 8.f, rws = 8.f, cu = u * cols, cv = v * rws, fu = cu - std::floor(cu), fv = cv - std::floor(cv);
                const float arm = std::fabs(fu - 0.5f) * 2.f;                        // 0 in the middle of a stitch, 1 at its side
                const float line = std::fabs(fv - (0.25f + 0.5f * arm));             // the two arms of the V go up to the sides
                const float yarn = std::clamp(1.f - line / 0.26f, 0.f, 1.f), fuzz = Cloud(u, v, 32, 32, 2, 31) * 0.10f - 0.05f;
                px = Grey(0.36f + 0.24f * yarn * yarn * (3.f - 2.f * yarn) + fuzz - 0.06f * (1.f - arm) * (fv < 0.2f ? 1.f : 0.f));
                break;
            }
            case kFur: {    // short thick fur: many small soft tufts, lighter tips
                const float tuft = Cloud(u, v, 14, 14, 3, 41), fine = Noise(u * 96.f, v * 48.f, 96, 48, 42);
                px = Grey(0.445f + 0.135f * tuft + 0.045f * fine, 1.f, 1.f, 1.02f);
                break;
            }
            case kMetal: {  // brushed along u, with a few fine scratches
                const float brush = Noise(u * 4.f, v * 128.f, 4, 128, 51) * 0.5f + Noise(u * 8.f, v * 256.f, 8, 256, 52) * 0.5f;
                const float scratch = Noise(u * 32.f + v * 6.f, v * 20.f, 32, 20, 53) > 0.965f ? 0.10f : 0.f;
                const float satin = .006f * std::sin(6.283185f * (v * 48.f + .3f * brush));
                px = Grey(0.472f + satin + .2f * scratch + 0.040f * brush + 0.02f * Cloud(u, v, 5, 5, 3, 54), 1.02f, 1.f, 0.97f);   // v79: the dark patches were hard-edged blots; a soft, faint tarnish now
                break;
            }
            case kLacquer: {  // thick toy paint: nearly even, a slow change, and small chips where it has been knocked
                const float slow = Cloud(u, v, 3, 3, 3, 61), chip = Cloud(u, v, 28, 28, 2, 62), brush = Noise(u * 6.f, v * 96.f, 6, 96, 63);
                // v79: the chips were many and dark (a fifth down over a third of the surface: it read as camouflage in
                // the game). Few and shallow now, with a light edge; and a fine orange-peel in the coat itself.
                const float worn = chip > 0.80f ? -0.07f * std::min(1.f, (chip - 0.80f) / 0.03f) : 0.f;
                const float peel = Noise(u * 96.f, v * 96.f, 96, 96, 64) * 0.5f + Noise(u * 48.f, v * 48.f, 48, 48, 65) * 0.5f;
                const float fleck=std::max(0.f,Noise(u*64,v*64,64,64,67)-.85f);
                px = Grey(0.429f + .6f*fleck + 0.103f * slow + 0.032f * brush + 0.024f * peel + worn * .35f);
                break;
            }
            case kIce: {    // clear with milky veils, fine cracks and trapped bubbles
                const float veil = Cloud(u, v, 4, 4, 4, 71);
                const float crackA = std::fabs(Cloud(u, v, 6, 6, 3, 72) - 0.5f), crackB = std::fabs(Cloud(u, v, 5, 7, 3, 73) - 0.5f);
                const float crack = std::clamp(1.f - std::min(crackA, crackB) / 0.012f, 0.f, 1.f);
                const float bubble = Noise(u * 48.f, v * 48.f, 48, 48, 74) > 0.95f ? 0.12f : 0.f;
                px = Grey(0.39f + 0.21f * veil + 0.26f * crack + bubble, 0.89f+.10f*crack, 1.f, 1.10f);
                break;
            }
            case kCloth: {  // v65: the red of his coat: a soft felt, fine threads one way, a nap that catches the light in patches
                const float thread = std::sin((v * 46.f + 0.35f * std::sin(u * 6.28318f * 3.f)) * 6.28318f) * 0.5f + 0.5f;
                const float cross = std::sin(u * 52.f * 6.28318f) * 0.5f + 0.5f;
                px = Grey(0.43f + 0.045f * thread + 0.025f * cross * thread + 0.10f * Cloud(u, v, 4, 4, 3, 95) + 0.035f * Noise(u * 128.f, v * 128.f, 128, 128, 96), 1.f, 0.99f, 0.98f);
                break;
            }
            case kGlove: {  // v101: pressed felt: soft cloudy wool with a short nap (the knitted ribs read as lines drawn round his hand)
                const float cloud = Cloud(u, v, 5, 5, 4, 91), nap = Noise(u * 72.f + 5.f * Cloud(u, v, 6, 6, 2, 94), v * 40.f, 72, 40, 92), fine = Noise(u * 128.f, v * 128.f, 128, 128, 93);
                px = Grey(0.400f + 0.150f * cloud + 0.050f * nap + 0.030f * fine, 1.f, 0.985f, 0.97f);
                break;
            }
            case kSack: {   // coarse cloth: threads over and under
                const float n = 20.f, cu = u * n, cv = v * n, fu = cu - std::floor(cu), fv = cv - std::floor(cv);
                const bool over = (int(std::floor(cu)) + int(std::floor(cv))) & 1;
                const float thread = over ? std::sin(fu * 3.14159f) : std::sin(fv * 3.14159f);
                px = Grey(0.36f + 0.18f * thread + 0.10f * Cloud(u, v, 6, 6, 3, 81) + 0.06f * Noise(cu * 4.f, cv * 4.f, 80, 80, 82), 1.02f, 1.f, 0.95f);
                break;
            }
            default: break;
            }
            if (m != kPlain) {
                // Use and weather on everything: darker patches where hands and soot have been, a few bright nicks.
                const float grime = Cloud(u, v, 3, 3, 4, 91), speck = Noise(u * 40.f, v * 40.f, 40, 40, 92), nick = Noise(u * 56.f + v * 9.f, v * 30.f, 56, 30, 93);
                // v80: the weapons are clean (the look of a new toy): none of it on paint, metal, wood and brick, and
                // only a little on cloth, fur and wool.
                const bool hard = m == kMetal || m == kLacquer || m == kWood || m == kBrick || m == kIce;
                float k = hard ? 1.f : 0.93f + 0.10f * grime;
                (void)speck; (void)nick;
                const auto ch = [&](int shift) { return uint32_t(std::clamp(float((px >> shift) & 255) * k, 0.f, 255.f)) << shift; };
                px = 0xFF000000u | ch(16) | ch(8) | ch(0);
            }
        }
}

} // namespace scit::shooter::paint
