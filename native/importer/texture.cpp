#include "importer/texture.hpp"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>

namespace scit::importer {
namespace {
uint32_t U32(const std::string& s, size_t p) { uint32_t v = 0; if (p + 4 <= s.size()) memcpy(&v, s.data() + p, 4); return v; }
uint8_t Clamp8(float v) { return uint8_t(std::clamp(v + 0.5f, 0.f, 255.f)); }

uint8_t Channel(uint32_t v, uint32_t mask) {
    if (!mask) return 255;
    int shift = 0;
    while (!((mask >> shift) & 1)) ++shift;
    const uint32_t top = mask >> shift;
    return uint8_t((uint64_t((v & mask) >> shift) * 255 + top / 2) / top);
}

void Finish(Picture& p) {
    p.alpha = false;
    for (size_t i = 3; i < p.px.size(); i += 4) if (p.px[i] < 250) { p.alpha = true; break; }
    if (!p.alpha) return;
    // See-through texels take the colour of their nearest solid neighbours, or they show as a dark rim in the mipmaps.
    std::vector<uint8_t> solid(size_t(p.w) * p.h);
    for (size_t i = 0; i < solid.size(); ++i) solid[i] = p.px[i * 4 + 3] > 40;
    for (int pass = 0; pass < 24; ++pass) {
        std::vector<uint8_t> next = solid;
        for (int y = 0; y < p.h; ++y) for (int x = 0; x < p.w; ++x) {
            if (solid[size_t(y) * p.w + x]) continue;
            int r = 0, g = 0, b = 0, n = 0;
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
                const int xx = x + dx, yy = y + dy;
                if (xx < 0 || yy < 0 || xx >= p.w || yy >= p.h || !solid[size_t(yy) * p.w + xx]) continue;
                const uint8_t* q = p.At(xx, yy);
                r += q[0]; g += q[1]; b += q[2]; ++n;
            }
            if (!n) continue;
            uint8_t* o = p.At(x, y);
            o[0] = uint8_t(r / n); o[1] = uint8_t(g / n); o[2] = uint8_t(b / n);
            next[size_t(y) * p.w + x] = 1;
        }
        if (next == solid) break;
        solid.swap(next);
    }
}

bool DecodeTga(const std::string& f, Picture& o) {
    if (f.size() < 18) return false;
    const auto* d = reinterpret_cast<const uint8_t*>(f.data());
    const int type = d[2], bpp = d[16];
    o.w = d[12] | d[13] << 8; o.h = d[14] | d[15] << 8;
    if ((type != 2 && type != 10) || (bpp != 24 && bpp != 32) || !o.w || !o.h || o.w > 4096 || o.h > 4096) return false;
    o.px.resize(size_t(o.w) * o.h * 4);
    size_t p = 18 + size_t(d[0]);
    const size_t bytes = size_t(bpp / 8), total = size_t(o.w) * o.h;
    for (size_t i = 0; i < total;) {
        size_t run = 1;
        bool rle = false;
        if (type == 10) { if (p >= f.size()) return false; rle = (d[p] & 128) != 0; run = (d[p] & 127) + 1u; ++p; }
        for (size_t k = 0; k < run && i < total; ++k, ++i) {
            if (p + bytes > f.size()) return false;
            const int x = int(i % o.w), y = int(i / o.w);
            uint8_t* q = o.At(x, d[17] & 32 ? y : o.h - 1 - y);
            q[0] = d[p + 2]; q[1] = d[p + 1]; q[2] = d[p]; q[3] = bpp == 32 ? d[p + 3] : 255;
            if (!rle || k + 1 == run) p += bytes;
        }
    }
    return true;
}

// The second Santa game has photographs' format for its pictures: Windows reads it.
bool DecodeJpeg(const std::string& f, Picture& o) {
    using Microsoft::WRL::ComPtr;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    bool ok = false;
    {
        ComPtr<IWICImagingFactory> make;
        ComPtr<IWICStream> in;
        ComPtr<IWICBitmapDecoder> d;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICBitmapSource> px;
        UINT w = 0, h = 0;
        if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&make))) && SUCCEEDED(make->CreateStream(&in)) &&
            SUCCEEDED(in->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(f.data())), DWORD(f.size()))) &&
            SUCCEEDED(make->CreateDecoderFromStream(in.Get(), nullptr, WICDecodeMetadataCacheOnLoad, &d)) && SUCCEEDED(d->GetFrame(0, &frame)) &&
            SUCCEEDED(WICConvertBitmapSource(GUID_WICPixelFormat32bppRGBA, frame.Get(), &px)) && SUCCEEDED(px->GetSize(&w, &h)) && w && h && w <= 4096 && h <= 4096) {
            o.w = int(w); o.h = int(h);
            o.px.resize(size_t(w) * h * 4);
            ok = SUCCEEDED(px->CopyPixels(nullptr, w * 4, UINT(o.px.size()), o.px.data()));
        }
    }
    if (SUCCEEDED(com)) CoUninitialize();
    return ok;
}

uint16_t To565(const float c[3]) {
    return uint16_t((int(std::clamp(c[0], 0.f, 255.f) * 31.f / 255.f + 0.5f) << 11) | (int(std::clamp(c[1], 0.f, 255.f) * 63.f / 255.f + 0.5f) << 5) |
                    int(std::clamp(c[2], 0.f, 255.f) * 31.f / 255.f + 0.5f));
}
void From565(uint16_t v, float c[3]) {
    c[0] = float(((v >> 11) << 3) | (v >> 13)); c[1] = float((((v >> 5) & 63) << 2) | ((v >> 9) & 3)); c[2] = float(((v & 31) << 3) | ((v >> 2) & 7));
}
// Along the block's main colour axis, then the ends fitted once more to the indices they gave.
void ColourBlock(const uint8_t px[16][4], std::string& out) {
    float mean[3]{}, cov[6]{};
    for (int i = 0; i < 16; ++i) for (int k = 0; k < 3; ++k) mean[k] += px[i][k] / 16.f;
    for (int i = 0; i < 16; ++i) {
        const float r = px[i][0] - mean[0], g = px[i][1] - mean[1], b = px[i][2] - mean[2];
        cov[0] += r * r; cov[1] += r * g; cov[2] += r * b; cov[3] += g * g; cov[4] += g * b; cov[5] += b * b;
    }
    float ax[3] = { 1, 1, 1 };
    for (int it = 0; it < 6; ++it) {
        const float n[3] = { ax[0] * cov[0] + ax[1] * cov[1] + ax[2] * cov[2], ax[0] * cov[1] + ax[1] * cov[3] + ax[2] * cov[4], ax[0] * cov[2] + ax[1] * cov[4] + ax[2] * cov[5] };
        const float m = std::max({ std::fabs(n[0]), std::fabs(n[1]), std::fabs(n[2]), 1e-6f });
        for (int k = 0; k < 3; ++k) ax[k] = n[k] / m;
    }
    float lo = 1e9f, hi = -1e9f;
    const float aa = ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2];
    for (int i = 0; i < 16; ++i) {
        const float t = ((px[i][0] - mean[0]) * ax[0] + (px[i][1] - mean[1]) * ax[1] + (px[i][2] - mean[2]) * ax[2]) / std::max(aa, 1e-6f);
        lo = std::min(lo, t); hi = std::max(hi, t);
    }
    float a[3], b[3];
    for (int k = 0; k < 3; ++k) { a[k] = mean[k] + ax[k] * hi; b[k] = mean[k] + ax[k] * lo; }
    uint16_t c0 = 0, c1 = 0;
    uint32_t bits = 0;
    for (int pass = 0; pass < 2; ++pass) {
        c0 = To565(a); c1 = To565(b);
        if (c0 < c1) { std::swap(c0, c1); }
        float p[4][3];
        From565(c0, p[0]); From565(c1, p[1]);
        for (int k = 0; k < 3; ++k) { p[2][k] = (2 * p[0][k] + p[1][k]) / 3; p[3][k] = (p[0][k] + 2 * p[1][k]) / 3; }
        bits = 0;
        static const float w[4] = { 1.f, 0.f, 2.f / 3, 1.f / 3 };
        float xx = 0, xy = 0, yy = 0, xc[3]{}, yc[3]{};
        for (int i = 0; i < 16; ++i) {
            int best = 0;
            float bd = 1e18f;
            for (int j = 0; j < (c0 == c1 ? 1 : 4); ++j) {
                float e = 0;
                for (int k = 0; k < 3; ++k) { const float z = px[i][k] - p[j][k]; e += z * z; }
                if (e < bd) { bd = e; best = j; }
            }
            bits |= uint32_t(best) << (2 * i);
            const float u = w[best], v = 1 - u;
            xx += u * u; xy += u * v; yy += v * v;
            for (int k = 0; k < 3; ++k) { xc[k] += u * px[i][k]; yc[k] += v * px[i][k]; }
        }
        const float det = xx * yy - xy * xy;
        if (pass || std::fabs(det) < 1e-3f) break;
        for (int k = 0; k < 3; ++k) { a[k] = (xc[k] * yy - yc[k] * xy) / det; b[k] = (yc[k] * xx - xc[k] * xy) / det; }
    }
    out.append(reinterpret_cast<const char*>(&c0), 2);
    out.append(reinterpret_cast<const char*>(&c1), 2);
    out.append(reinterpret_cast<const char*>(&bits), 4);
}
void AlphaBlock(const uint8_t px[16][4], std::string& out) {
    int lo = 255, hi = 0;
    for (int i = 0; i < 16; ++i) { lo = std::min<int>(lo, px[i][3]); hi = std::max<int>(hi, px[i][3]); }
    uint64_t bits = 0;
    if (hi > lo) for (int i = 0; i < 16; ++i) {
        const int s = (px[i][3] - lo) * 7 * 2 / (hi - lo), q = std::min(7, (s + 1) / 2);   // 0 = lo .. 7 = hi
        bits |= uint64_t(q == 7 ? 0 : q == 0 ? 1 : 8 - q) << (3 * i);
    }
    out += char(hi); out += char(lo);
    out.append(reinterpret_cast<const char*>(&bits), 6);
}
Picture Half(const Picture& a) {
    Picture o;
    o.w = std::max(1, a.w / 2); o.h = std::max(1, a.h / 2); o.alpha = a.alpha;
    o.px.resize(size_t(o.w) * o.h * 4);
    for (int y = 0; y < o.h; ++y) for (int x = 0; x < o.w; ++x) for (int k = 0; k < 4; ++k) {
        const int x1 = std::min(a.w - 1, x * 2 + 1), y1 = std::min(a.h - 1, y * 2 + 1), x0 = std::min(a.w - 1, x * 2), y0 = std::min(a.h - 1, y * 2);
        o.At(x, y)[k] = uint8_t((a.At(x0, y0)[k] + a.At(x1, y0)[k] + a.At(x0, y1)[k] + a.At(x1, y1)[k] + 2) / 4);
    }
    return o;
}
} // namespace

bool DecodePicture(const std::string& f, Picture& o, std::string& err) {
    o = {};
    if (f.size() > 128 && memcmp(f.data(), "DDS ", 4) == 0 && (f.compare(84, 4, "DXT1") == 0 || f.compare(84, 4, "DXT5") == 0)) {   // the HD game's own
        o.h = int(U32(f, 12)); o.w = int(U32(f, 16));
        const bool five = f[87] == '5';
        const size_t bw = size_t(o.w + 3) / 4, bh = size_t(o.h + 3) / 4, step = five ? 16 : 8;
        if (o.w <= 0 || o.h <= 0 || o.w > 4096 || o.h > 4096 || f.size() < 128 + bw * bh * step) { err = "short DDS"; return false; }
        o.px.resize(size_t(o.w) * o.h * 4);
        for (size_t b = 0; b < bw * bh; ++b) {
            const auto* s = reinterpret_cast<const uint8_t*>(f.data()) + 128 + b * step;
            uint8_t al[8] = { 255, 255, 255, 255, 255, 255, 255, 255 };
            uint64_t ab = 0;
            if (five) {
                al[0] = s[0]; al[1] = s[1];
                for (int i = 2; i < 8; ++i) al[i] = uint8_t(al[0] > al[1] ? ((8 - i) * al[0] + (i - 1) * al[1]) / 7 : i < 6 ? ((6 - i) * al[0] + (i - 1) * al[1]) / 5 : i == 6 ? 0 : 255);
                for (int i = 0; i < 6; ++i) ab |= uint64_t(s[2 + i]) << (8 * i);
                s += 8;
            }
            const uint16_t c0 = uint16_t(s[0] | s[1] << 8), c1 = uint16_t(s[2] | s[3] << 8);
            float p[4][3];
            From565(c0, p[0]); From565(c1, p[1]);
            const bool three = !five && c0 <= c1;
            for (int k = 0; k < 3; ++k) { p[2][k] = three ? (p[0][k] + p[1][k]) / 2 : (2 * p[0][k] + p[1][k]) / 3; p[3][k] = three ? 0 : (p[0][k] + 2 * p[1][k]) / 3; }
            const uint32_t ix = uint32_t(s[4]) | uint32_t(s[5]) << 8 | uint32_t(s[6]) << 16 | uint32_t(s[7]) << 24;
            for (int i = 0; i < 16; ++i) {
                const int x = int(b % bw) * 4 + i % 4, y = int(b / bw) * 4 + i / 4, q = int(ix >> (2 * i) & 3);
                if (x >= o.w || y >= o.h) continue;
                uint8_t* t = o.At(x, y);
                for (int k = 0; k < 3; ++k) t[k] = uint8_t(p[q][k]);
                t[3] = five ? al[ab >> (3 * i) & 7] : three && q == 3 ? 0 : 255;
                o.alpha |= t[3] < 250;
            }
        }
        return true;
    }
    if (f.size() > 128 + 1024 && memcmp(f.data(), "DDS ", 4) == 0 && (U32(f, 80) & 0x20) && U32(f, 88) == 8) {   // 256 colours
        o.h = int(U32(f, 12)); o.w = int(U32(f, 16));
        if (o.w <= 0 || o.h <= 0 || o.w > 4096 || o.h > 4096 || f.size() < 1152 + size_t(o.w) * o.h) { err = "short DDS"; return false; }
        o.px.resize(size_t(o.w) * o.h * 4);
        for (size_t i = 0; i < size_t(o.w) * o.h; ++i) { memcpy(&o.px[i * 4], f.data() + 128 + size_t(uint8_t(f[1152 + i])) * 4, 3); o.px[i * 4 + 3] = 255; }
        return true;
    }
    if (f.size() > 128 && memcmp(f.data(), "DDS ", 4) == 0) {
        o.h = int(U32(f, 12)); o.w = int(U32(f, 16));
        const uint32_t bits = U32(f, 88), four = U32(f, 84);
        const uint32_t m[4] = { U32(f, 92), U32(f, 96), U32(f, 100), U32(f, 104) };
        if (o.w <= 0 || o.h <= 0 || o.w > 4096 || o.h > 4096 || four || (bits != 16 && bits != 24 && bits != 32) || !m[0]) { err = "unsupported DDS"; return false; }
        const size_t b = bits / 8;
        if (f.size() < 128 + size_t(o.w) * o.h * b) { err = "short DDS"; return false; }
        o.px.resize(size_t(o.w) * o.h * 4);
        for (size_t i = 0; i < size_t(o.w) * o.h; ++i) {
            uint32_t v = 0;
            memcpy(&v, f.data() + 128 + i * b, b);
            for (int k = 0; k < 4; ++k) o.px[i * 4 + k] = Channel(v, m[k]);
        }
    } else if (f.size() > 3 && uint8_t(f[0]) == 0xFF && uint8_t(f[1]) == 0xD8) {
        if (!DecodeJpeg(f, o)) { err = "unreadable JPEG"; return false; }
    } else if (!DecodeTga(f, o)) { err = "unknown picture format"; return false; }
    Finish(o);
    return true;
}

Picture Enhance(const Picture& in, int times) {
    Picture p = in;
    // 1. The 16-bit colour steps: averaged with neighbours that differ by no more than a step or two.
    {
        Picture s = p;
        for (int y = 0; y < p.h; ++y) for (int x = 0; x < p.w; ++x) {
            float sum[4]{}, n = 0;
            const uint8_t* c = p.At(x, y);
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
                const uint8_t* q = p.At(std::clamp(x + dx, 0, p.w - 1), std::clamp(y + dy, 0, p.h - 1));
                const int d = std::abs(q[0] - c[0]) + std::abs(q[1] - c[1]) + std::abs(q[2] - c[2]);
                if (d > 26 || std::abs(q[3] - c[3]) > 40) continue;
                const float w = (dx || dy ? 0.6f : 1.f) * (1.f - float(d) / 30.f);
                for (int k = 0; k < 4; ++k) sum[k] += w * q[k];
                n += w;
            }
            for (int k = 0; k < 4; ++k) s.At(x, y)[k] = Clamp8(sum[k] / n);
        }
        p = s;
    }
    // 2. Twice the size with a cubic filter, never outside the four texels around it (no halos in an atlas).
    for (int t = 0; t < times; ++t) {
        Picture o;
        o.w = p.w * 2; o.h = p.h * 2; o.alpha = p.alpha;
        o.px.resize(size_t(o.w) * o.h * 4);
        static const float W[2][4] = { { -0.0205078f, 0.2255859f, 0.8701172f, -0.0751953f }, { -0.0751953f, 0.8701172f, 0.2255859f, -0.0205078f } };
        for (int y = 0; y < o.h; ++y) for (int x = 0; x < o.w; ++x) {
            const float fx = (float(x) + 0.5f) / 2 - 0.5f, fy = (float(y) + 0.5f) / 2 - 0.5f;
            const int ix = int(std::floor(fx)), iy = int(std::floor(fy));
            const float* wx = W[fx - float(ix) > 0.5f ? 0 : 1];
            const float* wy = W[fy - float(iy) > 0.5f ? 0 : 1];
            for (int k = 0; k < 4; ++k) {
                float v = 0, lo = 255, hi = 0;
                for (int j = -1; j <= 2; ++j) for (int i = -1; i <= 2; ++i) {
                    const float q = p.At(std::clamp(ix + i, 0, p.w - 1), std::clamp(iy + j, 0, p.h - 1))[k];
                    v += q * wx[i + 1] * wy[j + 1];
                    if ((i == 0 || i == 1) && (j == 0 || j == 1)) { lo = std::min(lo, q); hi = std::max(hi, q); }
                }
                o.At(x, y)[k] = Clamp8(std::clamp(v, lo - 6.f, hi + 6.f));
            }
        }
        p = std::move(o);
    }
    // 3. A light sharpening of the colours.
    Picture s = p;
    for (int y = 0; y < p.h; ++y) for (int x = 0; x < p.w; ++x) for (int k = 0; k < 3; ++k) {
        const float c = p.At(x, y)[k], n = (p.At(std::max(0, x - 1), y)[k] + p.At(std::min(p.w - 1, x + 1), y)[k] + p.At(x, std::max(0, y - 1))[k] + p.At(x, std::min(p.h - 1, y + 1))[k]) / 4.f;
        s.At(x, y)[k] = Clamp8(c + std::clamp((c - n) * 0.9f, -14.f, 14.f));
    }
    return s;
}

Picture Shine(const Picture& in, float strength) {
    Picture o = Half(in);
    for (size_t i = 0; i + 3 < o.px.size(); i += 4) {
        const float l = (0.3f * o.px[i] + 0.59f * o.px[i + 1] + 0.11f * o.px[i + 2]) / 255.f;
        const uint8_t v = Clamp8(255.f * strength * l * l);
        o.px[i] = o.px[i + 1] = o.px[i + 2] = v;
        o.px[i + 3] = 255;
    }
    o.alpha = false;
    return o;
}

std::string EncodeDds(const Picture& in) {
    int mips = 1;
    for (int m = std::max(in.w, in.h); m > 1; m /= 2) ++mips;
    std::string d(128, '\0');
    auto put = [&](size_t p, uint32_t v) { memcpy(d.data() + p, &v, 4); };
    memcpy(d.data(), "DDS ", 4);
    put(4, 124); put(8, 0x000A1007); put(12, uint32_t(in.h)); put(16, uint32_t(in.w));
    put(20, uint32_t(((in.w + 3) / 4) * ((in.h + 3) / 4) * (in.alpha ? 16 : 8)));
    put(28, uint32_t(mips)); put(76, 32); put(80, 4);
    memcpy(d.data() + 84, in.alpha ? "DXT5" : "DXT1", 4);
    put(108, 0x401008);
    Picture p = in;
    for (int m = 0; m < mips; ++m) {
        if (m) p = Half(p);
        for (int y = 0; y < p.h; y += 4) for (int x = 0; x < p.w; x += 4) {
            uint8_t b[16][4];
            for (int j = 0; j < 4; ++j) for (int i = 0; i < 4; ++i) memcpy(b[j * 4 + i], p.At(std::min(p.w - 1, x + i), std::min(p.h - 1, y + j)), 4);
            if (in.alpha) AlphaBlock(b, d);
            ColourBlock(b, d);
        }
    }
    return d;
}

bool WriteBmp(const std::wstring& path, const Picture& p) {
    const int row = (p.w * 3 + 3) & ~3;
    std::string d(54 + size_t(row) * p.h, '\0');
    auto put = [&](size_t o, uint32_t v) { memcpy(d.data() + o, &v, 4); };
    d[0] = 'B'; d[1] = 'M';
    put(2, uint32_t(d.size())); put(10, 54); put(14, 40); put(18, uint32_t(p.w)); put(22, uint32_t(p.h));
    d[26] = 1; d[28] = 24;
    for (int y = 0; y < p.h; ++y) for (int x = 0; x < p.w; ++x) for (int k = 0; k < 3; ++k)
        d[54 + size_t(p.h - 1 - y) * row + size_t(x) * 3 + k] = char(p.At(x, y)[2 - k]);
    std::ofstream f(path, std::ios::binary);
    return bool(f.write(d.data(), std::streamsize(d.size())));
}
} // namespace scit::importer
