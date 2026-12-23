#pragma once
// The Definitive edition writes every name in its menus as the games write theirs ("New Game", "Music Volume"): each word with a capital,
// save the small ones in the middle ("Look Up and Down", but "Play As"). Sentences (help, stories, what is going on) are left alone: they never come here.
#include <string>
namespace scit::menu {
template <class S> S TitleCase(S t) {
    using C = typename S::value_type;
    static constexpr const char* kSmall[] = { "a", "an", "and", "as", "at", "by", "for", "from", "in", "of", "on", "or", "per", "the", "to", "with", "x" };
    const auto letter = [](C c) { return (c >= C('a') && c <= C('z')) || (c >= C('A') && c <= C('Z')) || c == C('\'') || c > C(127); };
    const auto digit = [](C c) { return c >= C('0') && c <= C('9'); };
    bool first = true, unit = false;   // unit: after a number ("144 fps")
    for (size_t i = 0; i < t.size();) {
        if (digit(t[i])) { while (i < t.size() && t[i] != C(' ')) ++i; unit = true; first = false; continue; }
        if (!letter(t[i])) { if (t[i] == C(':') || t[i] == C('/') || t[i] == C('(')) first = true; if (t[i] != C(' ')) unit = false; ++i; continue; }
        size_t end = i;
        while (end < t.size() && (letter(t[end]) || t[end] == C('-'))) ++end;   // "Co-op" is one word
        bool minor = false;
        if (!first && end < t.size()) for (const char* s : kSmall) { size_t n = 0; while (s[n] && i + n < end && t[i + n] == C(s[n])) ++n; minor |= !s[n] && i + n == end; }
        if (!minor && !unit && t[i] >= C('a') && t[i] <= C('z')) t[i] = C(t[i] - 32);
        first = unit = false;
        i = end;
    }
    return t;
}
} // namespace scit::menu
