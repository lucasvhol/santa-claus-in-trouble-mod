#pragma once
#include <string>

// v98: the PC must never be lost to a game that hangs. A thread of its own looks whether the game still draws. When it
// stands still, where it stands is written to a freeze.txt beside the mod's log; then the mouse and the screen are given back; then
// the game is ended. The same when the game was told to quit and does not go away.
namespace scit::performance::watchdog {

enum class Act { None, Note, LetGo, End };
constexpr double kNote = 4.0, kLetGo = 8.0, kEnd = 20.0;   // seconds without a picture
constexpr double kQuit = 8.0;                              // seconds from the end of the screen device to the end of the game

// What to do now. still: seconds without a picture (loading is not counted); done: what was done in this standstill already.
constexpr Act Next(double still, bool leaving, Act done) {
    if (still >= (leaving ? kQuit : kEnd)) return done < Act::End ? Act::End : Act::None;
    if (!leaving && still >= kLetGo) return done < Act::LetGo ? Act::LetGo : Act::None;
    if (still >= kNote) return done < Act::Note ? Act::Note : Act::None;
    return Act::None;
}

void Start(void* window, const std::wstring& dir);   // from the game's own thread, at the first picture
void Beat();                                         // the game lives: a picture, or a question to the screen device
void Mark(const char* where);                        // a fixed text: the last one is in the report
void Leaving(bool yes);                              // the screen device goes (yes) or was made again (no)
void Ended();                                        // the game reached its own end

// Where a thread of this process is: module+offset of the return addresses on its stack, the innermost first.
std::string Where(void* thread, int most);
void* GameThread();

} // namespace scit::performance::watchdog
