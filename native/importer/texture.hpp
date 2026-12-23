#pragma once
// Pictures of the old games (DDS 16/24/32 bit, TGA) to the DXT1 / DXT5 with mipmaps the HD game uses.
#include <cstdint>
#include <string>
#include <vector>

namespace scit::importer {
struct Picture {
    int w = 0, h = 0;
    std::vector<uint8_t> px;   // RGBA
    bool alpha = false;
    uint8_t* At(int x, int y) { return &px[(size_t(y) * w + x) * 4]; }
    const uint8_t* At(int x, int y) const { return &px[(size_t(y) * w + x) * 4]; }
};
bool DecodePicture(const std::string& file, Picture& out, std::string& err);   // DDS or TGA, by content
// Twice the size, `times` times: the old pictures are 5:6:5 / 4:4:4:4 colour, so their steps are smoothed, the edges
// kept, and then sharpened a little.
Picture Enhance(const Picture& in, int times);
// The shine map the HD game wants beside each picture: dim, from the picture's own brightness.
Picture Shine(const Picture& in, float strength);
std::string EncodeDds(const Picture& in);      // DXT5 if it has alpha, else DXT1; all mipmaps
bool WriteBmp(const std::wstring& path, const Picture& p);
} // namespace scit::importer
