// main.ctx (little-endian):
//   u32 0, u32 entriesPerLanguage, u32 maxId, u32 languageCount,
//   languageCount x { u32 codeLen, char code[codeLen], u32 blockOffset }   (offsets from the end of this table)
//   blocks: entriesPerLanguage x { u32 id, u32 wcharCount, char16 text[wcharCount] }
// The game looks strings up by id, so a new id only needs one entry per language.
//
// interface.cui window: u32 templateIndex, u32 nameLen, name, u32 elementCount, elements, u32 n, n x 36 bytes.
// Element: u8 layer, u32 flags, u32 style, u32 sub, u8 kind, u8 align, u16 nSounds, nSounds x 6 bytes,
// u32 nameLen, name, u8, u8, u16 x,y,w,h, u32 textId, table, cmd, a, user, -1, 4 x u32 alt texts,
// u32 childCount, children. The u32 before the "<default>" window is the number of windows.
#include "menu/menu_files.hpp"
#include "menu/title_case.hpp"
#include "core/config.hpp"
#include "diagnostics/logger.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <set>
#include <vector>

namespace scit::menu {
namespace {

uint32_t U32(const std::string& s, size_t p) { uint32_t v; memcpy(&v, s.data() + p, 4); return v; }
uint16_t U16(const std::string& s, size_t p) { uint16_t v; memcpy(&v, s.data() + p, 2); return v; }
void PutU32(std::string& s, size_t p, uint32_t v) { memcpy(&s[p], &v, 4); }
void PutU16(std::string& s, size_t p, uint16_t v) { memcpy(&s[p], &v, 2); }
std::string Le32(uint32_t v) { return std::string(reinterpret_cast<const char*>(&v), 4); }

// ---- string table -----------------------------------------------------------------------------------
struct Lang { std::string code; size_t begin = 0, end = 0; std::u16string options; std::set<char16_t> glyphs; };

const struct { const char* code; const char16_t* text; } kLabels[] = {
    { "eng", u"Mod Options" },      { "ger", u"Mod-Optionen" },     { "fre", u"Options du mod" },
    { "ita", u"Opzioni mod" },      { "spa", u"Opciones del mod" }, { "por", u"Opções do mod" },
    { "dut", u"Mod-opties" },       { "rus", u"Настройки мода" },   { "pol", u"Opcje moda" },
    { "cze", u"Nastavení módu" },   { "slo", u"Nastavenia módu" },  { "tur", u"Mod Seçenekleri" },
    { "ukr", u"Налаштування мода" },
};

constexpr const char16_t* kModeName = u"Blizzard";

// What the game itself calls chapter 6 (string id kRandomNameId, empty in the game).
const struct { const char* code; const char16_t* text; } kRandomLabels[] = {
    { "eng", u"Hard" },        { "ger", u"Schwer" },      { "fre", u"Difficile" },
    { "ita", u"Difficile" },   { "spa", u"Difícil" },     { "por", u"Difícil" },
    { "dut", u"Moeilijk" },    { "rus", u"Сложно" },      { "pol", u"Trudne" },
    { "cze", u"Těžké" },       { "slo", u"Ťažké" },       { "tur", u"Zor" },
    { "ukr", u"Складно" },
};

// One language block, copied with string `id` set to `text` (the entry keeps its place).
std::string RewriteBlock(const std::string& in, size_t begin, uint32_t per, uint32_t id, const std::u16string& text) {
    std::string out;
    size_t q = begin;
    for (uint32_t e = 0; e < per; ++e) {
        const uint32_t eid = U32(in, q), n = U32(in, q + 4);
        const size_t len = 8 + size_t(n) * 2;
        if (eid == id) {
            out += Le32(eid) + Le32(uint32_t(text.size()));
            out.append(reinterpret_cast<const char*>(text.data()), text.size() * 2);
        } else {
            out.append(in, q, len);
        }
        q += len;
    }
    return out;
}

// The Definitive edition: the English game writes "New Game" and "Music Volume", but "Continue playing" and "Back to main menu". All one way now.
void OneWayOfWriting(std::string& block) {
    static const std::u16string kThese[] = { u"Back to main menu", u"Continue playing", u"Purple gifts collected", u"Yellow gifts collected", u"Colored gifts collected", u"Time left", u"Total points",
                                             u"Points for remaining lives", u"Your final score is", u"Best previous score", u"Save password", u"Create account", u"Upload score", u"Save to local scorelist",
                                             u"Enter your name", u"Show local gamers", u"Show my score", u"Show friends", u"Show overall", u"Total players", u"Demo chapter", u"Goto webpage" };
    for (size_t q = 0; q + 8 <= block.size();) {
        const size_t n = U32(block, q + 4);
        if (q + 8 + n * 2 > block.size()) return;
        std::u16string text(n, u'\0');
        if (n) memcpy(&text[0], block.data() + q + 8, n * 2);
        for (const auto& t : kThese) if (text == t) { text = TitleCase(text); memcpy(&block[q + 8], text.data(), n * 2); break; }
        q += 8 + n * 2;
    }
}

bool PatchStrings(const std::string& in, std::string& out, uint32_t& newId, uint32_t& modeId, std::string& note,int edition) {
    bool fps=edition>=3;
    if (in.size() < 16 || U32(in, 0) != 0) { note = "main.ctx: unexpected header"; return false; }
    const uint32_t per = U32(in, 4), maxId = U32(in, 8), count = U32(in, 12);
    if (!per || per > 4096 || !maxId || maxId > 65535 || !count || count > 64) { note = "main.ctx: unexpected header values"; return false; }
    std::vector<Lang> langs(count);
    std::vector<uint32_t> offs(count);
    size_t p = 16;
    for (uint32_t i = 0; i < count; ++i) {
        if (p + 4 > in.size()) { note = "main.ctx: truncated language table"; return false; }
        const uint32_t n = U32(in, p);
        if (n == 0 || n > 8 || p + 8 + n > in.size()) { note = "main.ctx: bad language code"; return false; }
        langs[i].code.assign(in, p + 4, n);
        offs[i] = U32(in, p + 4 + n);
        p += 8 + n;
    }
    const size_t dataStart = p;
    std::set<uint32_t> used;
    for (uint32_t i = 0; i < count; ++i) {
        Lang& l = langs[i];
        size_t q = l.begin = dataStart + offs[i];
        for (uint32_t e = 0; e < per; ++e) {
            if (q + 8 > in.size()) { note = "main.ctx: truncated block " + l.code; return false; }
            const uint32_t id = U32(in, q), n = U32(in, q + 4);
            if (id > maxId || q + 8 + size_t(n) * 2 > in.size()) { note = "main.ctx: bad entry in " + l.code; return false; }
            std::u16string text(n, u'\0');
            if (n) memcpy(&text[0], in.data() + q + 8, size_t(n) * 2);
            for (char16_t c : text) l.glyphs.insert(c);
            if (id == 2) l.options = text;   // the game's own "Options"
            used.insert(id);
            q += 8 + size_t(n) * 2;
        }
        l.end = q;
    }
    // The blocks must tile the data exactly, or the format isn't what we think it is.
    std::vector<std::pair<size_t, size_t>> spans;
    for (auto& l : langs) spans.push_back({ l.begin, l.end });
    std::sort(spans.begin(), spans.end());
    size_t at = dataStart;
    for (auto& s : spans) { if (s.first != at) { note = "main.ctx: blocks don't tile"; return false; } at = s.second; }
    if (at != in.size()) { note = "main.ctx: data after the last block"; return false; }

    newId = modeId = 0;
    for (uint32_t id = maxId; id-- > 1;) if (!used.count(id)) { newId = id; break; }
    for (uint32_t id = newId; id-- > 1;) if (!used.count(id)) { modeId = id; break; }   // v54
    if (!newId || !modeId) { note = "main.ctx: no free string id"; return false; }

    std::string header = in.substr(0, 16), table, data;
    const bool lone=edition==6 || edition==7;   // one of the two mods alone, with the main menu of front.inc
    const uint32_t own = lone ? 4 : core::kDefinitive && edition==4 ? 7 : 0;   // "Co-op" and the others of the mod's own main menu
    PutU32(header, 4, per + (edition>=4?6+own:fps?4:2));
    if(fps) PutU32(header,8,maxId+(edition>=4?4+own:2));
    for (auto& l : langs) {
        // The game's fonts are packed glyph atlases: only use characters the language already shows.
        std::u16string label;
        for (auto& k : kLabels) if (l.code == k.code) label = k.text;
        for (char16_t c : label) if (c != u' ' && !l.glyphs.count(c)) { label.clear(); break; }
        if (label.empty()) label = (l.options.empty() ? std::u16string(u"Options") : l.options) + u" (MOD)";
        // The Random chapter's name: the language's own word, else the English one, else left empty.
        std::u16string rnd;
        for (auto& k : kRandomLabels) if (l.code == k.code) rnd = k.text;
        auto drawable = [&](const std::u16string& t) {
            for (char16_t c : t) if (c != u' ' && !l.glyphs.count(c)) return false;
            return !t.empty();
        };
        if (!drawable(rnd)) rnd = u"Hard";
        if (!drawable(rnd)) rnd.clear();
        table += Le32(uint32_t(l.code.size())) + l.code + Le32(uint32_t(data.size()));
        std::string block = RewriteBlock(in, l.begin, per, kRandomNameId, rnd);
        if (core::kDefinitive && l.code == "eng") OneWayOfWriting(block);
        data += block;
        if(fps) label=u"Settings";
        data += Le32(newId) + Le32(uint32_t(label.size()));
        data.append(reinterpret_cast<const char*>(label.data()), label.size() * 2);
        // v54: the shooter mode's name, the same word everywhere, less any letter this language's font lacks.
        std::u16string mode;
        for (char16_t c : std::u16string(kModeName)) if (c == u' ' || l.glyphs.count(c)) mode += c;
        if(fps) mode=u"Play Blizzard";
        data += Le32(modeId) + Le32(uint32_t(mode.size()));
        data.append(reinterpret_cast<const char*>(mode.data()), mode.size() * 2);
        if(fps){
            unsigned id=maxId;
            const std::vector<std::u16string> words=core::kDefinitive
                ?std::vector<std::u16string>{u"Restart Level",u"Controls",u"Play",u"Characters",u"Co-op",u"Continue",u"Start Game",u"Extras",u"Back",u"Add Your Old Games",u" "}
                :std::vector<std::u16string>{lone?u"Restart Level":u"Restart level",u"Controls",edition==5?u"Play Platform":u"Play",edition==5?u"Platform setup":u"Game Modes",u"Co-op",u"Continue",u"Extras",u"Back"};
            for(const std::u16string& text:words){
                if((edition==3 && id==maxId+2) || id==maxId+4+own)break;
                data+=Le32(++id)+Le32(uint32_t(text.size()));
                data.append(reinterpret_cast<const char*>(text.data()),text.size()*2);
            }
        }
    }
    out = header + table + data;
    return true;
}

// ---- menu layout ------------------------------------------------------------------------------------
size_t FindName(const std::string& s, const std::string& name, size_t from) {
    return s.find(Le32(uint32_t(name.size())) + name, from);   // position of the u32 length
}

// The element-count position right after the window's name.
size_t FindWindow(const std::string& s, const char* name) {
    for (size_t p = FindName(s, name, 0); p != std::string::npos; p = FindName(s, name, p + 1)) {
        const size_t c = p + 4 + strlen(name);
        if (c + 5 <= s.size() && U32(s, c) > 0 && U32(s, c) < 64 && s[c + 4] == 2) return c;
    }
    return std::string::npos;
}

struct Button { size_t begin = 0, end = 0, after = 0; };   // after = first byte after the name

bool FindButton(const std::string& s, size_t window, const char* name, Button& b) {
    const size_t lenPos = FindName(s, name, window);
    if (lenPos == std::string::npos || lenPos < 17 || lenPos - window > 0x800) return false;
    b.begin = lenPos - 17;
    b.after = lenPos + 4 + strlen(name);
    b.end = b.after + 54;
    if (b.end > s.size() || s[b.begin] != 2 || U32(s, b.begin + 1) != 0x10 || U32(s, b.begin + 13) != 0x0303 ||
        U32(s, b.end - 4) != 0 || U32(s, b.after + 26) != 0)
        return false;
    for (size_t i = b.end - 24; i < b.end - 4; ++i) if (uint8_t(s[i]) != 0xFF) return false;
    return true;
}

std::string CloneButton(const std::string& s, const Button& src, const char* name, uint16_t y, uint32_t textId, uint32_t cmd) {
    const size_t n = strlen(name);
    std::string r = s.substr(src.begin, 17) + Le32(uint32_t(n)) + name + s.substr(src.after, src.end - src.after);
    const size_t a = 17 + 4 + n;
    PutU16(r, a + 4, y);
    PutU32(r, a + 10, textId);
    PutU32(r, a + 18, cmd);
    return r;
}

bool SkipElement(const std::string& s, size_t& p, int depth = 0) {
    if (depth > 4 || p + 17 > s.size()) return false;
    const uint16_t sounds = U16(s, p + 15);
    p += 17 + size_t(sounds) * 6;
    if (p + 4 > s.size()) return false;
    const uint32_t n = U32(s, p);
    if (n > 256 || p + 4 + n + 54 > s.size()) return false;
    p += 4 + n + 50;
    const uint32_t children = U32(s, p);
    p += 4;
    if (children > 256) return false;
    for (uint32_t i = 0; i < children; ++i) if (!SkipElement(s, p, depth + 1)) return false;
    return true;
}

// The position of the window-count u32, or npos if the file doesn't walk cleanly to its end.
size_t WalkWindows(const std::string& s, uint32_t& windows, uint32_t& maxTemplate) {
    const std::string first = Le32(0) + Le32(9) + "<default>";
    const size_t start = s.find(first);
    if (start == std::string::npos || start < 4) return std::string::npos;
    windows = U32(s, start - 4);
    maxTemplate = 0;
    size_t p = start;
    for (uint32_t w = 0; w < windows; ++w) {
        if (p + 8 > s.size()) return std::string::npos;
        maxTemplate = std::max(maxTemplate, U32(s, p));
        const uint32_t n = U32(s, p + 4);
        if (n > 256 || p + 8 + n + 4 > s.size()) return std::string::npos;
        p += 8 + n;
        const uint32_t count = U32(s, p);
        p += 4;
        if (count > 512) return std::string::npos;
        for (uint32_t e = 0; e < count; ++e) if (!SkipElement(s, p)) return std::string::npos;
        if (p + 4 > s.size()) return std::string::npos;
        const uint32_t extra = U32(s, p);
        p += 4 + size_t(extra) * 36;   // per-window key records (loader 0x483D00)
    }
    return p == s.size() ? start - 4 : std::string::npos;
}

std::string Element(uint8_t layer, uint32_t flags, uint32_t style, uint8_t kind, uint8_t align, const std::string& name,
                    uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t textId, uint32_t cmd, uint32_t a, uint32_t user) {
    std::string r(1, char(layer));
    r += Le32(flags) + Le32(style) + Le32(0xFFFFFFFF);
    r += char(kind); r += char(align); r += std::string(2, '\0');
    r += Le32(uint32_t(name.size())) + name + std::string(2, '\0');
    for (uint16_t v : { x, y, w, h }) r.append(reinterpret_cast<const char*>(&v), 2);
    r += Le32(textId) + Le32(0) + Le32(cmd) + Le32(a) + Le32(user) + Le32(0xFFFFFFFF);
    r += std::string(16, '\xFF') + Le32(0);
    return r;
}

// A frame box (the chapter select's Frame: layer 1, style 2, no text, no command).
std::string FrameElement(const std::string& name, uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    std::string r = Element(1, 0x00, 2, 0, 3, name, x, y, w, h, 0xFFFFFFFF, 0, 0xFFFFFFFF, 0);
    // The field after the text id is -1 in the game's frames (0 for text elements).
    const size_t at = 17 + 4 + name.size() + 2 + 8 + 4;
    for (int i = 0; i < 4; ++i) r[at + size_t(i)] = '\xFF';
    return r;
}

// "ModOptions" (v12): the hub, the pages and the Hard list in one window, built from the game's own widgets so
// the mod knows every element's index by name: FrameHub1..8, FramePage1..8, FrameSets, FrameBtn<set><n>, Title, TitleSets,
// Label0..7, Value0..7, Hub0..7, Set0..3, Btn0..6, Help, Note, Back, Pages (see native_menu.cpp). Layout in the game's
// 1024 x 700 menu space, inside the parchment of FrameTemplateDefault (64..960 x 66..638).
// v17: one help line at a fixed place above OK. v41: the choice of levels stands exactly where New Game's chapters do.
std::string ModOptionsWindow(uint32_t tmpl, uint32_t textId) {
    std::string els;
    int count = 0;
    auto add = [&](const std::string& e) { els += e; ++count; };
    // v12.1: a frame for every row count, so the frame fits its rows.
    for (int n = 1; n <= kHubRows; ++n)
        add(FrameElement("FrameHub" + std::to_string(n), 184, 136, 656, uint16_t(16 + 44 * n)));   // like the chapter list (v13: 44 apart, as the pages)
    for (int n = 1; n <= kNativeRows; ++n)
        add(FrameElement("FramePage" + std::to_string(n), 84, 136, 856, uint16_t(16 + 44 * n)));
    // New Game's own places: title 106, rows from 176 every 47, the frame 8 around them.
    add(FrameElement("FrameSets", 184, 168, 656, uint16_t(8 + 47 * kLevelSets)));
    add(FrameElement("FrameStages", 184, 226, 656, 258));
    add(FrameElement("FrameChapters", 184, 168, 656, 8 + 47 * 5));
    add(FrameElement("FrameCampaign", 184, 168, 656, 8 + 47 * 7));
    add(FrameElement("FrameSix", 184, 168, 656, 8 + 47 * 6));
    for (int i=0;i<4;++i)
        add(Element(2,0x10,9,3,3,"Stage"+std::to_string(i),192,uint16_t(234+66*i),640,44,textId,uint32_t(kCmdHub+i),1,uint32_t(i)));
    // v41: the buttons' box, 16 below the settings' box.
    for (int s = 0; s < kButtonSets; ++s)
        for (int n = 1; n <= kButtonMost[s]; ++n)
            add(FrameElement("FrameBtn" + std::to_string(s) + std::to_string(n), 84, uint16_t(168 + 44 * kButtonAfter[s]), 856, uint16_t(16 + 44 * n)));
    add(Element(2, 0x00, 5, 1, 3, "Title", 192, 88, 640, 44, textId, 0, 0xFFFFFFFF, 0));
    // v36: the page arrows: a selector without a text around the title, its arrows just outside the title's box.
    add(Element(2, 0x10, 9, 3, 3, "Pages", 148, 88, 728, 44, textId, uint32_t(kCmdPage), 1, 0));
    add(Element(2, 0x00, 5, 1, 3, "TitleSets", 192, 106, 640, 54, textId, 0, 0xFFFFFFFF, 0));
    for (int i = 0; i < kNativeRows; ++i)
        add(Element(2, 0x10, 8, 1, 1, "Label" + std::to_string(i), 110, uint16_t(148 + 44 * i), kLabelW, 40, textId, 0, 0xFFFFFFFF, uint32_t(i + 1)));
    for (int i = 0; i < kNativeRows; ++i)
        add(Element(2, 0x10, 9, 3, 3, "Value" + std::to_string(i), 490, uint16_t(144 + 44 * i), kValueW, 44, textId, uint32_t(kCmdRow + 2 * i), 1,
                    uint32_t(i)));
    for (int i = 0; i < kHubRows; ++i)   // the chapter select's Episode buttons: 640 wide (v13: 44 apart, 8 of them fit)
        add(Element(2, 0x10, 9, 3, 3, "Hub" + std::to_string(i), 192, uint16_t(144 + 44 * i), 640, 44, textId, uint32_t(kCmdHub + i), 1,
                    uint32_t(i)));
    for (int i = 0; i < kSetRows; ++i)
        add(Element(2, 0x10, 9, 3, 3, "Set" + std::to_string(i), 192, uint16_t(176 + 47 * i), 640, 44, textId, uint32_t(kCmdHub + i), 1,
                    uint32_t(i)));
    for (int s = 0; s < kButtonSets; ++s)
        for (int k = 0; k < kButtonMost[s]; ++k) {
            const int i = kButtonFirst[s] + k;
            add(Element(2, 0x10, 9, 3, 3, "Btn" + std::to_string(i), 192, uint16_t(176 + 44 * (kButtonAfter[s] + k)), 640, 44, textId, uint32_t(kCmdButton + i), 1, uint32_t(i)));
        }
    if (core::kDefinitive) {
        const auto box = [&](const char* name, int i, const UnitBox& b, int cmd) {
            add(Element(2, 0x10, 9, 3, 3, name + std::to_string(i), uint16_t(b.x), uint16_t(b.y), uint16_t(b.w), uint16_t(b.h), textId, uint32_t(cmd + i), 1, uint32_t(i)));
        };
        for (int i = 0; i < kCards; ++i) box("Card", i, CardBox(i), kCmdCard);
        for (int i = 0; i < kChapterRows; ++i) box("Chap", i, ChapterBox(i), kCmdChapterRow);
        for (int i = 0; i < kLevelCards; ++i) box("Lvl", i, LevelBox(i), kCmdLevel);
        for (int i = 0; i < kCast; ++i) box("Cast", i, CastBox(i), kCmdCast);
        for (int i = 0; i < kPicks; ++i) box("Pick", i, PickBox(i), kCmdPick + i);
        for (int i = 0; i < kPlayRows; ++i) box("Opt", i, OptBox(i), kCmdRow + 2 * kPlayRow + i);
        add(Element(2, 0x10, 9, 3, 3, "Go", uint16_t(kGoBox.x), uint16_t(kGoBox.y), uint16_t(kGoBox.w), uint16_t(kGoBox.h), textId, uint32_t(kCmdGo), 1, 0));
        add(FrameElement("FrameCast", 84, uint16_t(136 + 44 * kCastRow), 856, uint16_t(16 + 44 * kCastRows)));
        add(FrameElement("FramePlay", 84, uint16_t(136 + 44 * kPlayRow), 856, uint16_t(16 + 44 * kPlayRows)));
    }
    // The Help screen's text, centred between the tallest frame (ends at 504) and OK.
    add(Element(2, 0x01, 10, 1, 3, "Help", 104, kHelpY, kHelpW, 52, textId, 0, 0xFFFFFFFF, 0));
    // Button hints in the row labels' font, small, left of OK.
    add(Element(2, 0x11, 8, 1, 0, "Note", 96, 580, kNoteW, 28, textId, 0, 0xFFFFFFFF, 1));
    add(Element(2, 0x10, 1, 3, 3, "Back", 400, 567, 224, 44, 0x35, kCmdBack, 1, 0));   // the game's "Confirm" text
    const std::string name = "ModOptions";
    return Le32(tmpl) + Le32(uint32_t(name.size())) + name + Le32(uint32_t(count)) + els + Le32(0);
}

uint32_t BE32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }
uint64_t BE64(const uint8_t* p) { return (uint64_t(BE32(p)) << 32) | BE32(p + 4); }

bool ReadWholeFile(const std::wstring& path, std::string& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz{};
    GetFileSizeEx(h, &sz);
    bool ok = sz.QuadPart >= 0 && sz.QuadPart < (64 << 20);
    if (ok) {
        out.resize(size_t(sz.QuadPart));
        DWORD got = 0;
        ok = out.empty() || (ReadFile(h, out.data(), DWORD(out.size()), &got, nullptr) && got == out.size());
    }
    CloseHandle(h);
    return ok;
}

bool WriteWholeFileAtomic(const std::wstring& path, const std::string& data) {
    const std::wstring tmp = path + L".tmp";
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    const BOOL ok = WriteFile(h, data.data(), DWORD(data.size()), &wrote, nullptr);
    CloseHandle(h);
    if (!ok || wrote != data.size()) { DeleteFileW(tmp.c_str()); return false; }
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp.c_str());
        return false;
    }
    return true;
}

// ---- chapter select ---------------------------------------------------------------------------------
// NewGame (template 4): Episode buttons (cmd 0xC, user 0..4) at y 176 + 52 i inside Frame (168, h 268),
// EpisodeLock icons 24 above their button, then Frame (452, h 68) around ClassicMode (464), Back at 549.
// v41: which levels these are is asked before it opens, so nothing is added or moved any more. Only the box around
// Classic Mode gets a name of its own, to be hidden with it: Classic Mode plays the original levels.
constexpr const char* kClassicBox = "FrameClassic";
struct Elem { std::string name; size_t begin = 0, after = 0, end = 0; };

bool WalkWindowElements(const std::string& s, size_t countPos, std::vector<Elem>& out) {
    const uint32_t count = U32(s, countPos);
    size_t p = countPos + 4;
    for (uint32_t i = 0; i < count; ++i) {
        Elem e;
        e.begin = p;
        if (p + 17 > s.size()) return false;
        const uint16_t sounds = U16(s, p + 15);
        const size_t np = p + 17 + size_t(sounds) * 6;
        if (np + 4 > s.size()) return false;
        const uint32_t n = U32(s, np);
        if (n > 256 || np + 4 + n > s.size()) return false;
        e.name.assign(s, np + 4, n);
        e.after = np + 4 + n;
        if (!SkipElement(s, p)) return false;
        e.end = p;
        out.push_back(e);
    }
    return true;
}

bool PatchChapterSelect(std::string& cui, std::string& note) {
    const size_t w = FindWindow(cui, "NewGame");
    std::vector<Elem> els;
    if (w == std::string::npos || !WalkWindowElements(cui, w, els)) { note = "NewGame window not found"; return false; }
    int episodes = 0;
    const Elem* box = nullptr;
    for (auto& e : els) {
        if (e.name == "Episode" && U32(cui, e.after + 26) < 5) episodes |= 1 << U32(cui, e.after + 26);
        else if (e.name == "Frame" && U16(cui, e.after + 4) == 452) box = &e;
    }
    if (episodes != 31 || !box) { note = "chapter select layout differs"; return false; }
    const std::string name = kClassicBox;
    cui.replace(box->after - 5 - 4, 4 + 5, Le32(uint32_t(name.size())) + name);
    return true;
}

// v31: the level window (NewGameChooseLevel): buttons "Level" 302 wide, 66 apart from 252, so there is room under each
// for a small line: the level's name and the best rank.
bool PatchLevelSelect(std::string& cui) {
    const size_t w = FindWindow(cui, "NewGameChooseLevel");
    std::vector<Elem> els;
    if (w == std::string::npos || !WalkWindowElements(cui, w, els) || els.empty()) return false;
    int levels = 0;
    for (auto& e : els) {
        const uint32_t user = U32(cui, e.after + 26);
        if (e.name != "Level") continue;
        if (user > 3 || U16(cui, e.after + 2) != 168 || U16(cui, e.after + 4) != 252 + 66 * user || U16(cui, e.after + 6) != kLevelInfoW) return false;
        levels |= 1 << user;
    }
    if (levels != 15) return false;
    std::string add;
    for (int i = 0; i < 4; ++i)
        add += Element(2, 0x01, 10, 1, 3, "LevelInfo" + std::to_string(i), 168, uint16_t(300 + 66 * i), kLevelInfoW, 26, kRandomNameId, 0, 0xFFFFFFFF, uint32_t(i));
    cui.insert(els.back().end, add);
    PutU32(cui, w, U32(cui, w) + 4);
    return true;
}

} // namespace

MenuFilesResult BuildMenuFiles(const std::string& ctx_in, const std::string& cui_in, std::string& ctx_out, std::string& cui_out, int edition) {
    MenuFilesResult r;
    if (cui_in.find(std::string("\x0A\0\0\0ModOptions", 14)) != std::string::npos) {
        r.note = "interface.cui already has a ModOptions entry (patched pak?)";
        return r;
    }
    std::string ctx;
    if (!PatchStrings(ctx_in, ctx, r.string_id, r.mode_string_id, r.note,edition)) return r;

    std::string cui = cui_in;
    const size_t mainW = FindWindow(cui, "MainMenu"), pauseW = FindWindow(cui, "IngameMenu");
    Button credits, help, quit;
    if (mainW == std::string::npos || pauseW == std::string::npos || pauseW < mainW) { r.note = "interface.cui: menu windows not found"; return r; }
    if (!FindButton(cui, mainW, "Credits", credits) || !FindButton(cui, pauseW, "Help", help) ||
        !FindButton(cui, pauseW, "QuitGame", quit) || credits.end > pauseW) {
        r.note = "interface.cui: menu buttons not found";
        return r;
    }
    // Main menu buttons are 64 apart with a free row at 484 (Credits 420, Quit 540); the pause menu is
    // 62 apart (Help 383), so ours goes to 507 and Quit moves from 540 to 569.
    auto y = [&](const Button& b) { return U16(cui, b.after + 4); };
    const uint16_t pauseY = uint16_t(y(help) + 2 * 62);
    std::string mainBtn = CloneButton(cui, credits, "ModOptions", uint16_t(y(credits) + 64), r.string_id, kCmdModOptionsMain);
    uint32_t mainAdded = 1;
    if (edition != 1 && edition!=4 && edition!=6 && edition!=7) {   // v54: one more row, for the shooter mode, right under New Game. Eight buttons 56 apart take the place of seven 64 apart.
        Button start, boards, options, mainHelp, mainQuit;
        const bool all = FindButton(cui, mainW, "NewGame", start) && FindButton(cui, mainW, "Leaderboards", boards) &&
                         FindButton(cui, mainW, "Options", options) && FindButton(cui, mainW, "Help", mainHelp) &&
                         FindButton(cui, mainW, "QuitGame", mainQuit) && mainQuit.end <= pauseW && y(start) == 164 && y(boards) == 228 &&
                         y(options) == 292 && y(mainHelp) == 356 && y(credits) == 420 && y(mainQuit) == 540;
        if (all) {
            const uint16_t top = 164, step = 56;
            mainBtn = CloneButton(cui, credits, "ModOptions", uint16_t(top + 6 * step), r.string_id, kCmdModOptionsMain) +
                      CloneButton(cui, credits, "Blizzard", uint16_t(top + step), r.mode_string_id, kCmdBlizzard);
            PutU16(cui, boards.after + 4, uint16_t(top + 2 * step));
            PutU16(cui, options.after + 4, uint16_t(top + 3 * step));
            PutU16(cui, mainHelp.after + 4, uint16_t(top + 4 * step));
            PutU16(cui, credits.after + 4, uint16_t(top + 5 * step));
            PutU16(cui, mainQuit.after + 4, uint16_t(top + 7 * step));
            mainAdded = 2;
            r.mode_button = true;
        }
    }
    const std::string pauseBtn = CloneButton(cui, help, "ModOptions", pauseY, r.string_id, kCmdModOptionsPause);
    // Later offsets first, so earlier ones stay valid.
    if (y(quit) < pauseY + 62) PutU16(cui, quit.after + 4, uint16_t(pauseY + 62));
    cui.insert(help.end, pauseBtn);
    PutU32(cui, pauseW, U32(cui, pauseW) + 1);
    cui.insert(credits.end, mainBtn);
    PutU32(cui, mainW, U32(cui, mainW) + mainAdded);
    if(edition>=3){
        // Keep native window metadata and remove only redundant buttons, highest offsets first.
        auto patch=[&](const char* window,const char* name,int pos,unsigned text,unsigned command){
            const auto at=FindWindow(cui,window);
            Button b;
            if(at==std::string::npos || !FindButton(cui,at,name,b)) return false;
            if(pos<0){ cui.erase(b.begin,b.end-b.begin); PutU32(cui,at,U32(cui,at)-1); }
            else{
                PutU16(cui,b.after+4,uint16_t(pos));
                if(text) PutU32(cui,b.after+10,text);
                PutU32(cui,b.after+18,command);
            }
            return true;
        };
        if(edition>=4){
            const bool both=core::kDefinitive && edition==4;
            // The mod's own main menu: Continue with the last level under it, then the others (Rewrapped's 64 apart, the Definitive edition's
            // six 57 apart); Extras has a page of its own in the same place.
            const bool front=edition==6 || edition==7, together=front;   // (v125: Blizzard, 7, has Co-op too)
            const auto id=U32(ctx,8)-(front?4:both?7:0);
            const int down=both?56:0;
            if(!patch("MainMenu","NewGame",front?279:both?268:164,both?id+3:front?0:id-1,0) ||
               !(edition==5||front?patch("MainMenu","ModOptions",-1,0,0):patch("MainMenu","ModOptions",220+down,id,0x45)) ||
               !patch("MainMenu","Options",276+down,r.string_id,kCmdModOptionsMain) ||
               !patch("IngameMenu","Options",445,r.string_id,kCmdModOptionsPause) ||
               !patch("IngameMenu","Help",383,id-3,0x43) ||
               !patch("IngameMenu","ModOptions",507,id-2,0x44))return r;
            if(edition==5){
                Button exitButton;
                if(!FindButton(cui,FindWindow(cui,"MainMenu"),"QuitGame",exitButton))return r;
                PutU16(cui,exitButton.after+4,500);
            }
            Button board;
            if(!FindButton(cui,FindWindow(cui,"MainMenu"),"Leaderboards",board))return r;
            PutU16(cui,board.after+4,uint16_t(332+down));
            Button helpMain;
            if(!FindButton(cui,FindWindow(cui,"MainMenu"),"Help",helpMain))return r;
            PutU16(cui,helpMain.after+4,uint16_t(388+down));
            Button credit;
            if(!FindButton(cui,FindWindow(cui,"MainMenu"),"Credits",credit))return r;
            PutU16(cui,credit.after+4,uint16_t(444+down));
            if(front){
                static constexpr struct { const char* name; int y; } rows[]={{"Options",0},{"Leaderboards",200},{"Help",272},{"Credits",344},{"QuitGame",1}};
                const auto main=FindWindow(cui,"MainMenu");
                for(const auto& row:rows){
                    Button b;
                    if(!FindButton(cui,main,row.name,b))return r;
                    PutU16(cui,b.after+4,uint16_t(row.y>1?row.y:(row.y?471:343)+(together?64:0)));   // 0, 1: below Co-op, when it is there
                }
                Button last;
                if(!FindButton(cui,main,"Credits",last))return r;
                const uint16_t x=U16(cui,last.after+2),w=U16(cui,last.after+6);
                cui.insert(last.end,(together?CloneButton(cui,last,"Coop",343,id+1,kCmdCoopMain):std::string())+CloneButton(cui,last,"GoOn",154,id+2,kCmdGoOn)+
                    CloneButton(cui,last,"Extras",together?471:407,id+3,kCmdExtras)+CloneButton(cui,last,"ExtrasBack",416,id+4,kCmdExtrasBack)+
                    Element(2,0x01,10,1,3,"GoOnInfo",x,206,w,26,kRandomNameId,0,0xFFFFFFFF,0));
                PutU32(cui,main,U32(cui,main)+(together?5:4));
            }
            if(both){
                static constexpr struct { const char* name; int y; } rows[]={{"ModOptions",382},{"Options",439},{"Leaderboards",196},{"Help",262},{"Credits",328},{"QuitGame",553}};
                const auto main=FindWindow(cui,"MainMenu");
                for(const auto& row:rows){
                    Button b;
                    if(!FindButton(cui,main,row.name,b))return r;
                    PutU16(cui,b.after+4,uint16_t(row.y));
                }
                Button last;
                if(!FindButton(cui,main,"Credits",last))return r;
                const uint16_t x=U16(cui,last.after+2),w=U16(cui,last.after+6);
                cui.insert(last.end,CloneButton(cui,last,"Coop",325,id+1,kCmdCoopMain)+CloneButton(cui,last,"GoOn",154,id+2,kCmdGoOn)+
                    CloneButton(cui,last,"Extras",496,id+4,kCmdExtras)+CloneButton(cui,last,"AddGames",394,id+6,kCmdAddGames)+CloneButton(cui,last,"ExtrasBack",478,id+5,kCmdExtrasBack)+
                    Element(2,0x01,10,1,3,"GoOnInfo",x,206,w,26,id+7,0,0xFFFFFFFF,0)+Element(2,0x01,10,1,3,"ExtrasHead",x,150,w,30,id+4,0,0xFFFFFFFF,0));
                PutU32(cui,main,U32(cui,main)+7);
            }
        }else if(!patch("MainMenu","Leaderboards",-1,0,0) || !patch("MainMenu","Blizzard",-1,0,0) ||
           !patch("MainMenu","ModOptions",-1,0,0) ||
           !patch("MainMenu","NewGame",196,r.mode_string_id,kCmdBlizzard) ||
           !patch("MainMenu","Options",260,r.string_id,kCmdModOptionsMain) ||
           !patch("MainMenu","Help",324,0,3) || !patch("MainMenu","Credits",388,0,4) ||
           !patch("MainMenu","QuitGame",500,0,5) ||
           !patch("IngameMenu","Options",445,r.string_id,kCmdModOptionsPause) ||
           !patch("IngameMenu","Help",383,U32(ctx,8)-1,0x43) ||
           !patch("IngameMenu","ModOptions",507,U32(ctx,8),0x44)){
            r.note="Unsupported FPS menu layout";return r;
        }
    }
    std::string chapterNote;
    r.chapters = PatchChapterSelect(cui, chapterNote);
    if (r.chapters && !PatchLevelSelect(cui)) { r.chapters = false; chapterNote = "level window differs"; }

    uint32_t windows = 0, maxTemplate = 0;
    const size_t countPos = WalkWindows(cui, windows, maxTemplate);
    if (countPos == std::string::npos || maxTemplate + 1 != kNativeTemplate) {
        r.note = "interface.cui: layout differs, native window not added";
        return r;
    }
    cui += ModOptionsWindow(kNativeTemplate, r.string_id);
    PutU32(cui, countPos, windows + 1);
    uint32_t w2 = 0, m2 = 0;
    if (WalkWindows(cui, w2, m2) != countPos || w2 != windows + 1) { r.note = "interface.cui: own window didn't validate"; return r; }

    ctx_out = std::move(ctx);
    cui_out = std::move(cui);
    r.ok = r.native_window = true;
    char buf[96];
    snprintf(buf, sizeof buf, "menu entry + native window added (string id %u)", r.string_id);
    r.note = buf;
    r.note += r.chapters ? "; chapter and level windows ready" : "; new chapters off: " + chapterNote;
    r.note += r.mode_button ? "; Blizzard in the main menu" : edition == 1 ? "; no Blizzard button: the platform mod alone is installed"
                                                                           : "; no Blizzard button: the main menu's layout differs";
    return r;
}

bool PakReadFile(const std::wstring& pak, const std::string& name, std::string& out) {
    HANDLE h = CreateFileW(pak.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    auto readAt = [&](uint64_t off, void* buf, DWORD len) {
        LARGE_INTEGER li;
        li.QuadPart = LONGLONG(off);
        DWORD got = 0;
        return SetFilePointerEx(h, li, nullptr, FILE_BEGIN) && ReadFile(h, buf, len, &got, nullptr) && got == len;
    };
    bool ok = false;
    uint8_t hdr[0x18];
    LARGE_INTEGER fsz{};
    GetFileSizeEx(h, &fsz);
    if (readAt(0, hdr, sizeof hdr) && !memcmp(hdr, "PKBE", 4)) {
        const uint32_t dirBytes = BE32(hdr + 0x0C), numDirs = BE32(hdr + 0x10);
        std::vector<uint8_t> dir(size_t(dirBytes) + 0x18);
        if (dirBytes < (64u << 20) && readAt(0, dir.data(), DWORD(dir.size()))) {
            const uint8_t* d = dir.data();
            const size_t n = dir.size();
            size_t pos = 0x18;
            bool done = false;
            for (uint32_t di = 0; di < numDirs && !done; ++di) {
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
                    if (pos + 28 > n) { done = true; break; }
                    const uint32_t fl = BE32(d + pos);
                    const uint64_t size = BE64(d + pos + 4), off = BE64(d + pos + 12);
                    pos += 28;
                    if (pos + fl > n || !fl) { done = true; break; }
                    const std::string file(reinterpret_cast<const char*>(d + pos), fl - 1);
                    pos += fl;
                    if (clean + file != name) continue;
                    done = true;
                    if (off + size > uint64_t(fsz.QuadPart) || size > (64u << 20)) break;
                    out.resize(size_t(size));
                    ok = size == 0 || readAt(off, out.data(), DWORD(size));
                    break;
                }
            }
        }
    }
    CloseHandle(h);
    return ok;
}

MenuFilesResult EnsureMenuFiles(const std::wstring& game_dir, int edition) {
    auto& log = diagnostics::Logger::Instance();
    MenuFilesResult r;
    const std::wstring pak = game_dir + L"\\data_win32.pak";
    const std::wstring uiDir = game_dir + L"\\bin_win32\\ui";
    const std::wstring cuiPath = uiDir + L"\\interface.cui", ctxPath = uiDir + L"\\main.ctx";
    std::string ctxIn, cuiIn;
    if (!PakReadFile(pak, "ui/main.ctx", ctxIn) || !PakReadFile(pak, "ui/interface.cui", cuiIn)) {
        r.note = "could not read ui/main.ctx + ui/interface.cui from data_win32.pak";
        log.Log(diagnostics::LogLevel::Warn, "menu", "%s", r.note.c_str());
        return r;
    }
    std::string ctxOut, cuiOut;
    r = BuildMenuFiles(ctxIn, cuiIn, ctxOut, cuiOut, edition);
    if (!r.ok) {
        // Don't leave stale copies from an older pak behind: the game would show outdated menus.
        DeleteFileW(cuiPath.c_str());
        DeleteFileW(ctxPath.c_str());
        log.Log(diagnostics::LogLevel::Warn, "menu", "Mod Options not added: %s", r.note.c_str());
        return r;
    }
    std::string curCui, curCtx;
    if (ReadWholeFile(cuiPath, curCui) && ReadWholeFile(ctxPath, curCtx) && curCui == cuiOut && curCtx == ctxOut) {
        log.Log(diagnostics::LogLevel::Info, "menu", "Menu files up to date (%s)", r.note.c_str());
        return r;
    }
    CreateDirectoryW((game_dir + L"\\bin_win32").c_str(), nullptr);
    CreateDirectoryW(uiDir.c_str(), nullptr);
    if (!WriteWholeFileAtomic(ctxPath, ctxOut) || !WriteWholeFileAtomic(cuiPath, cuiOut)) {
        DeleteFileW(cuiPath.c_str());
        DeleteFileW(ctxPath.c_str());
        r.ok = r.native_window = false;
        r.note = "could not write bin_win32\\ui (folder read-only?)";
        log.Log(diagnostics::LogLevel::Warn, "menu", "%s", r.note.c_str());
        return r;
    }
    log.Log(diagnostics::LogLevel::Info, "menu", "Menu files written: %s", r.note.c_str());
    return r;
}

} // namespace scit::menu
