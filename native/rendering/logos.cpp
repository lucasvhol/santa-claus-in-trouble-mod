#include "rendering/logos.hpp"
#include "overlay/game_skin.hpp"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <windows.h>
#ifndef SCIT_DEFINITIVE_BUILD
#include "picture_title.h"
#include "picture_original.h"
#include "picture_rewrapped.h"
#include "picture_blizzard.h"
#endif
namespace scit::rendering::logos {
namespace {
struct Logo { IDirect3DTexture9* tex = nullptr; float aspect = 1.f; bool tried = false; } g_logo[kTitles];
std::wstring File(int title) {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe;
    dir.resize(dir.find_last_of(L"\\/") + 1);
    static const wchar_t* const name[kTitles] = { L"ct_title", L"ag_title", L"look_0", L"look_1", L"look_2", L"", L"", L"", L"" };
    return dir + L"bin_win32\\textures\\ui\\" + name[title] + L".dds";
}
std::string Bytes(int title) {
#ifndef SCIT_DEFINITIVE_BUILD
    const auto of = [](const auto& a) { return std::string(reinterpret_cast<const char*>(a), sizeof a); };
    if (title == kRewrapped) return of(kPictureTitle);
    if (title == kGraphicsOriginal) return of(kPictureOriginal);
    if (title == kGraphicsRewrapped) return of(kPictureRewrapped);
    if (title == kBlizzard) return of(kPictureBlizzard);
#endif
    if (title >= kRewrapped) return {};
    std::ifstream f(File(title), std::ios::binary);
    return { std::istreambuf_iterator<char>(f), {} };
}
}
IDirect3DTexture9* Get(IDirect3DDevice9* dev, int title, float& aspect) {
    if (title < 0 || title >= kTitles) return nullptr;
    Logo& l = g_logo[title];
    if (!l.tried && dev) {
        l.tried = true;
        const std::string dds = Bytes(title);
        std::vector<uint8_t> rgba;
        uint32_t w = 0, h = 0;
        if (overlay::skin::DecodeDds(dds, rgba, w, h)) {
            const auto image = overlay::skin::BuildMips(rgba, w, h);
            IDirect3DTexture9* t = nullptr;
            if (SUCCEEDED(dev->CreateTexture(w, h, UINT(image.levels.size()), 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t, nullptr))) {
                bool ok = true;
                for (UINT i = 0; i < image.levels.size() && ok; ++i) {
                    D3DLOCKED_RECT r{};
                    ok = SUCCEEDED(t->LockRect(i, &r, nullptr, 0));
                    if (!ok) break;
                    const size_t row = size_t(std::max(1u, w >> i)) * 4, rows = std::max(1u, h >> i);
                    for (size_t y = 0; y < rows; ++y) memcpy(static_cast<char*>(r.pBits) + y * size_t(r.Pitch), &image.levels[i][y * row], row);
                    t->UnlockRect(i);
                }
                if (ok) { l.tex = t; l.aspect = float(w) / float(h); } else t->Release();
            }
        }
    }
    aspect = l.aspect;
    return l.tex;
}
void Release() { for (Logo& l : g_logo) { if (l.tex) l.tex->Release(); l = Logo{}; } }
} // namespace scit::rendering::logos
