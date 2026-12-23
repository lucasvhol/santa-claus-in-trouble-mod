#pragma once
// Readers for Joymania's older games (Santa Claus in Trouble 2002, ...Again 2003, Rosso Rabbit in Trouble 2003).
// Pure code: nothing here touches the running game. Every read is bounds-checked: the files come from the player's disk.
#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace scit::importer {

// xmas.xpk / bb.xpk: u32 n, nameOffset[n], u32 nameBytes, names, u32 total, size[n], time[n], offset[n], raw data.
class Xpk {
public:
    bool Open(const std::wstring& path, std::string& err);
    bool Load(std::string bytes, std::string& err);
    bool Read(const std::string& name, std::string& out) const;   // any case, / or backslash
    std::vector<std::string> Names() const;
private:
    std::string data_;
    std::map<std::string, std::pair<size_t, size_t>> files_;
};
std::string Key(std::string name);   // lower case, forward slashes

// Raw deflate. `window` (optional) is history from the block before (MSZIP). used: bytes of src read.
bool Inflate(const uint8_t* src, size_t len, std::string& out, size_t maxOut, size_t* used = nullptr);

// DirectX .x (binary, plain or MSZIP) as a tree.
struct XNode {
    std::string type, name;
    std::vector<double> num;            // integers and floats in order
    std::vector<std::string> str;
    std::vector<std::unique_ptr<XNode>> kids;
    const XNode* Kid(const char* t) const;
};
bool ParseX(const std::string& file, XNode& root, std::string& err);

// .ani: u32 clips, clips x {u32 5, "ANIM\0", u32 nodes, nodes x {u32 keys, keys x {u32 tick, f32 m[16], f32 scale[3]}}}.
// Nodes are those of the .x file's AnimationSet, in reverse. 160 ticks = one frame of 30.
struct AniKey { uint32_t tick = 0; std::array<float, 16> m{}; };
using AniClip = std::vector<std::vector<AniKey>>;   // [node][key]
bool ParseAni(const std::string& file, std::vector<AniClip>& out, std::string& err);

struct OldRecord { int element = -1; std::string name; float a[3]{}, b[3]{}; uint32_t rot = 0; int path = -1; };
struct OldPath { int id = 0; std::vector<std::array<float, 3>> points; };
struct OldLevel { std::vector<OldRecord> records; std::vector<OldPath> paths; };
bool ParseOldDat(const std::string& file, OldLevel& out, std::string& err);   // 2002: names in the records
bool ParseOldLvl(const std::string& file, OldLevel& out, std::string& err);   // 2003: indices into elements.txt

struct OldElement {
    std::string name, file, type;
    float radius = 0, scaling = 1, speed = 0, range = 0, jumpHeight = 0;
    int walkAnim = 0;
    std::vector<std::string> misc, sound;
    bool noCameraCollision = false, noRotation = false, noShadow = false;
};
std::vector<OldElement> ParseOldElements(const std::string& text);

} // namespace scit::importer
