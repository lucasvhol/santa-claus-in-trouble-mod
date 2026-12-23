#pragma once

// v43: the stutter record. Writes to the log how long each slow picture took in a level and where the time went.
namespace scit::performance::hitches {

enum class Made { Texture, Buffer, Shader };

void Created(Made what);         // the game made something on the graphics card
void ScreenSet(int hz, bool vsync);
int ScreenHz();
bool Vsync();

// Once per picture. The four parts in ms: the game's own work (with the mod's hooks in it), the mod's work around the picture,
// waiting for the screen / graphics card, waiting in the frame limiter.
void Frame(double game, double modBefore, double modAfter, double screen, double limiter);
// v46: the mod's work after the picture starts this part of it (nullptr: done). The slowest one is named in the record.
void Step(const char* name);
// Developer check: the pictures since the last call, how long each took on average and how much of that was only waiting for the limiter.
int Taken(double& ms, double& waited);
void Summary();                  // the level or the game ends

} // namespace scit::performance::hitches
