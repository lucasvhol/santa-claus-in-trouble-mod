#include "random/pak_index.hpp"
#include <Windows.h>
#include <cstring>

namespace scit::random {
namespace {
uint32_t BE32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }
uint64_t BE64(const uint8_t* p) { return (uint64_t(BE32(p)) << 32) | BE32(p + 4); }

bool ReadAt(HANDLE h, uint64_t off, void* buf, size_t len) {
    LARGE_INTEGER li;
    li.QuadPart = LONGLONG(off);
    if (!SetFilePointerEx(h, li, nullptr, FILE_BEGIN)) return false;
    auto* p = static_cast<uint8_t*>(buf);
    while (len) {
        const DWORD chunk = DWORD(len > (1u << 30) ? (1u << 30) : len);
        DWORD got = 0;
        if (!ReadFile(h, p, chunk, &got, nullptr) || got != chunk) return false;
        p += chunk;
        len -= chunk;
    }
    return true;
}
} // namespace

PakIndex::~PakIndex() {
    if (handle_) CloseHandle(static_cast<HANDLE>(handle_));
}

bool PakIndex::Open(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER fsz{};
    GetFileSizeEx(h, &fsz);
    uint8_t hdr[0x18];
    if (!ReadAt(h, 0, hdr, sizeof hdr) || memcmp(hdr, "PKBE", 4) != 0) { CloseHandle(h); return false; }
    const uint32_t dirBytes = BE32(hdr + 0x0C), numDirs = BE32(hdr + 0x10);
    if (dirBytes >= (64u << 20)) { CloseHandle(h); return false; }
    std::vector<uint8_t> dir(size_t(dirBytes) + 0x18);
    if (!ReadAt(h, 0, dir.data(), dir.size())) { CloseHandle(h); return false; }
    const uint8_t* d = dir.data();
    const size_t n = dir.size();
    size_t pos = 0x18;
    for (uint32_t di = 0; di < numDirs; ++di) {
        if (pos + 16 > n) break;
        const uint32_t nameLen = BE32(d + pos + 4), count = BE32(d + pos + 8);
        pos += 16;
        if (pos + nameLen > n || !nameLen) break;
        std::string clean;
        for (uint32_t i = 0; i + 1 < nameLen; ++i) { const char c = char(d[pos + i]); clean += c == '\\' ? '/' : c; }
        while (clean.find("//") != std::string::npos) clean.replace(clean.find("//"), 2, "/");
        if (clean.rfind("/bin_win32/", 0) == 0) clean = clean.substr(11);
        if (!clean.empty() && clean[0] == '/') clean = clean.substr(1);
        pos += nameLen;
        for (uint32_t fi = 0; fi < count; ++fi) {
            if (pos + 28 > n) break;
            const uint32_t fl = BE32(d + pos);
            const uint64_t size = BE64(d + pos + 4), off = BE64(d + pos + 12);
            pos += 28;
            if (pos + fl > n || !fl) break;
            const std::string file(reinterpret_cast<const char*>(d + pos), fl - 1);
            pos += fl;
            if (off + size <= uint64_t(fsz.QuadPart)) files_[clean + file] = { off, size };
        }
    }
    handle_ = h;
    return !files_.empty();
}

bool PakIndex::Read(const std::string& name, std::string& out) const {
    const auto it = files_.find(name);
    if (it == files_.end() || !handle_ || it->second.size > (256u << 20)) return false;
    std::lock_guard<std::mutex> lock(mu_);
    out.resize(size_t(it->second.size));
    return out.empty() || ReadAt(static_cast<HANDLE>(handle_), it->second.off, out.data(), out.size());
}

std::vector<std::string> PakIndex::Names() const {
    std::vector<std::string> v;
    v.reserve(files_.size());
    for (const auto& [k, e] : files_) v.push_back(k);
    return v;
}

bool GameData::Open(const std::wstring& dir, std::string& err) {
    if (!data_.Open(dir + L"\\data_win32.pak")) { err = "data_win32.pak missing"; return false; }
    if (!assets_.Open(dir + L"\\data_assets_win32.pak")) { err = "data_assets_win32.pak missing"; return false; }
    if (!textures_.Open(dir + L"\\data_textures_win32.pak")) { err = "data_textures_win32.pak missing"; return false; }
    audio_.Open(dir + L"\\data_audio_win32.pak");   // only the importer reads from it
    return true;
}

bool GameData::Read(const std::string& name, std::string& out) const {
    if (name.rfind("audio/", 0) == 0) return audio_.Read(name, out);
    if (name.rfind("assets/", 0) == 0) return assets_.Read(name, out);
    if (name.rfind("textures/", 0) == 0) return textures_.Read(name, out);
    return data_.Read(name, out);
}

} // namespace scit::random
