#pragma once
// v15 local co-op: which copy of the game this is (two can run side by side), and keeping the second copy
// from writing over the first one's progress.
#include <cstdint>
#include <string>

namespace scit::core::instance {

void Detect();          // once, at start (a named mutex)
int Index();            // 0: the first copy, 1: a second one running beside it
// The second copy reads and writes savegame*.bin / useroptions.bin as *.p2 copies (made on first use).
void InstallSaveRedirect(uintptr_t exeBase);
// Another file for one the game is about to open (gameplay/looks.cpp); true: `out` is it.
using FileSwitch = bool (*)(const std::wstring& path, std::wstring& out);
void SetFileSwitch(FileSwitch f);

} // namespace scit::core::instance
