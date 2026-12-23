#pragma once
// settings/elements.txt of the HD game: every kind of piece with its lines, by name and by number.
#include "importer/old_formats.hpp"
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace scit::importer {
// The two lists' names for one piece: "Stump_Singel_Board" / "Stump_Single_Board", "Mover LARGE" / "Mover_Large".
inline std::string Norm(std::string n) {
    n = Key(n);
    for (char& c : n) if (c == ' ') c = '_';
    if (const auto i = n.find("singel"); i != std::string::npos) n.replace(i, 6, "single");
    if (n.size() > 2 && n.compare(n.size() - 2, 2, ".x") == 0) n.resize(n.size() - 2);
    return n;
}
inline bool Starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }

struct HdElement { std::string cls; std::vector<std::string> lines; std::string name; uint32_t id = 0; };
struct HdList {
    std::map<std::string, HdElement> byName;
    std::map<uint32_t, HdElement> byId;
};
inline HdList ParseHd(const std::string& text) {
    HdList out;
    std::istringstream in(text);
    HdElement e;
    std::string name;
    uint32_t id = 0;
    bool body = false;
    for (std::string l; std::getline(in, l);) {
        if (const auto c = l.find("//"); c != std::string::npos) l.resize(c);
        const auto a = l.find_first_not_of(" \t\r");
        if (a == std::string::npos) continue;
        l = l.substr(a, l.find_last_not_of(" \t\r") + 1 - a);
        if (Starts(l, "Element")) {
            const auto p = l.find('('), q1 = l.find('"'), q2 = l.find('"', q1 + 1), c = l.find(',', q2), z = l.find(')', c);
            if (p == std::string::npos || z == std::string::npos) continue;
            id = uint32_t(atoi(l.c_str() + p + 1));
            name = Norm(l.substr(q1 + 1, q2 - q1 - 1));
            e = {};
            e.id = id;
            e.name = l.substr(q1 + 1, q2 - q1 - 1);
            for (char ch : l.substr(c + 1, z - c - 1)) if (isalpha(uint8_t(ch))) e.cls += ch;
        } else if (l[0] == '{') body = true;
        else if (l[0] == '}') { if (body) out.byName[name] = out.byId[id] = e; body = false; }
        else if (body) e.lines.push_back(l);
    }
    return out;
}
} // namespace scit::importer
