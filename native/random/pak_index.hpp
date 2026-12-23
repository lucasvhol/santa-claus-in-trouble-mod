#pragma once
// Read-only access to the game's PKBE archives with the directory read once (the Random chapter reads
// hundreds of files: levels, settings, meshes, lightmap pages). Paths are pak-style: "levels/201.dat",
// "settings/elements.txt", "assets/grass_end.crf", "textures/lmaps_201_03.dds". Thread-safe.
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace scit::random {

class PakIndex {
public:
    ~PakIndex();
    bool Open(const std::wstring& path);
    bool Read(const std::string& name, std::string& out) const;
    bool Has(const std::string& name) const { return files_.count(name) != 0; }
    std::vector<std::string> Names() const;

private:
    struct Entry { uint64_t off = 0, size = 0; };
    std::unordered_map<std::string, Entry> files_;
    void* handle_ = nullptr;
    mutable std::mutex mu_;
};

// The three archives in the game folder: data_win32 (levels, settings), data_assets_win32 (assets/),
// data_textures_win32 (textures/). A loose file never overrides here: the generator always works from
// the shipped originals.
class GameData {
public:
    bool Open(const std::wstring& game_dir, std::string& err);
    bool Read(const std::string& name, std::string& out) const;

private:
    PakIndex data_, assets_, textures_, audio_;
};

} // namespace scit::random
