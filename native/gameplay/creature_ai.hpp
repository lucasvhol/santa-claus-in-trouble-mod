#pragma once
// v20: creatures that notice Santa, chase him and strike after a warning, and how fast all creatures are. The
// decisions are in creature_brain.hpp. Game thread only. Playing together (v123) each game thinks for those that are after its own player,
// by the leader's rules, and shows the others' as puppets (herd.hpp): the questions below are answered for those too.
#include <cstdint>
#include <string>
#include <vector>

struct ScBeast;
namespace scit::gameplay::herd { struct Path; }

namespace scit::gameplay::creature_ai {

void Frame(bool newLevel, bool paused, double dt);   // from modes::Frame, in a level
void Leave();                                        // not in a level
void Probe(void* controller);                        // inside Santa's controller move: the only place for rays

// v40 the safe start (safe_start.hpp), only where creatures fight.
void Shelter();                                      // he was just put somewhere
void EndShelter();                                   // he swings: it's over
bool Sheltered();                                    // creatures and their snowballs can't hurt him

bool Managed(uint8_t* elem);                         // off its own path right now
bool Harmless(uint8_t* elem);                        // staggered, or open after a strike
bool Preparing(uint8_t* elem);
bool CanSpecial(uint8_t* elem);
void StartSpecial(uint8_t* elem, float hold, float over = 0.f);   // hold: s it stands still for it; over: s until it has reached him (v120)
void Breathe();                                             // v120: a hit cost him a bell: room for him
bool HasHim(uint8_t* elem);                                 // v120: it noticed him (those that never leave their place always have)
bool Fair();                                                // v120: he has solid ground under him, and has had for a moment
// v121: the mark over each that is about to strike, run, leap or throw (the platform game with creatures that come for him).
struct Sign { float at[3]{}; float size = 1.f; bool gold = false; };
void Signs(std::vector<Sign>& out);
bool Measured();
bool Free();                                         // nothing else is on its way to him
std::string Doing(const uint8_t* elem);               // for the log
bool Walled(uint8_t* elem);                          // v64: off its path with something between it and him
bool Danger(uint8_t* elem);                          // about to strike, or striking
bool Rushing(uint8_t* elem, float* dx = nullptr, float* dz = nullptr);   // v38: and which way
bool Charging(uint8_t* elem);                        // v37: running at him
bool Hit(uint8_t* elem, const float* from = nullptr);                             // survived a hit: staggers. False = not a walker
// v66 (Blizzard): it was shot from far away. For `seconds` it and every walker within `around` m of it know where he
// is, however far and whether they see him: they leave their paths and come, weaving, and those that throw do so from
// further off.
void Rouse(uint8_t* elem, float seconds, float around);
// v67 (Blizzard): a walker that cannot get to him throws, and if that goes on, warps to a place near him. A warp that
// has just begun, once: where it leaves and where it will be `seconds` later. False: none.
struct WarpEvent { float from[3], to[3], seconds; };
bool TakeWarp(WarpEvent& e);
// v68 (Blizzard): a throw of one of them, once: the mode makes its own projectile of it. False: none.
struct TossEvent { uint8_t* elem; float from[3], to[3]; };
bool TakeToss(TossEvent& e);
// v70 (Blizzard): this one has a brain of its own (it leaves its path, throws, warps); and: nobody may attack yet.
bool Has(const uint8_t* elem);
bool Airborne(const uint8_t* elem);                   // v71: in a leap right now
bool Quiet();
// v118 (Blizzard): what this one is at right now, for its movement (shooter/creature_pose.hpp, enum Act): since when (s), how
// long its sign is, and whether that is over and it does it. False: nothing.
bool Acting(const uint8_t* elem, int& act, float& t, float& len, bool& goes);
// v69 (Blizzard): a shot is heard: all of them within `around` m of `at` know where he is for `seconds`.
void RouseAround(const float* at, float around, float seconds);
// v114 (Blizzard, on their paths): he fired along this line. Those it meets or goes close by, and those beside them,
// answer from where they are; the ones not far off come for him. `wide`: m from the line that still count.
void ShotAt(const float* from, const float* dir, float length, float wide);
bool Planted(const uint8_t* elem);                    // v116: it has a brain, but what it stands on moves: it never leaves its path
float AngryFor(const uint8_t* elem);                  // s it has been coming for him; 0: it is not
// v69 (Blizzard, Nightmare): this one came back as a frost shade: faster, and it knows where he is.
void SetShade(uint8_t* elem);
// v77 (Blizzard, Extra creatures): this walker, just brought back, is to stand at `to` (a place on the ground): it is
// roused, taken off its path and warps there in `seconds`, shown as any warp. `floorOff`: how far above the ground it
// stands where it is now (the caller can measure, this file cannot from afar). False: not a walker.
bool SetDown(uint8_t* elem, const float* to, float seconds, float floorOff);
void ClearShades();
int Warps();
// v61 (Blizzard): a hard hit it survived: staggers for `seconds` and is thrown `metres` back from him, where there is
// floor. Also in the middle of its own attack. False = not a walker.
bool Shove(uint8_t* elem, float seconds, float metres, const float* from = nullptr);   // v125 from: the partner pushed it, from there
// v61: it is going down and someone else moves it until it is marked defeated: nothing here touches it meanwhile.
void Hold(uint8_t* elem);
bool Parry(uint8_t* elem);                           // guarded against its strike
// v24 Fierce
bool Fierce(uint8_t* elem);                          // a walker in the Fierce style: no harmless moment after every hit
bool Unmoved(uint8_t* elem);                         // its attack goes on when it is hit
bool SwingParry(uint8_t* elem);                      // a well-timed swing: dizzy, the next hit counts double. False = not the moment
bool TakeOpen(uint8_t* elem);                        // that next hit: true once
bool Dizzy(uint8_t* elem, float seconds);            // v26: its own snowball came back
bool Perched();                                      // v49: Santa has long stood where none of them gets to: a snowball pushes him off
void HurtSanta(uint8_t* elem);                       // it backs off for a moment
// v123, for herd.cpp.
bool Off(const uint8_t* elem);                       // off its path, after this player
void Mine(std::vector<ScBeast>& out);                // those that are
bool LetGo(uint8_t* elem, herd::Path& path);         // the partner's game has it now. True: it was off its path here, which goes on so
void PlayRate(uint8_t* elem, const uint8_t* type, float k);   // x its walking animation at the pace creatures have now
void PuppetCue(uint8_t* elem, uint32_t rises);       // what the partner's just began to do is heard here too
void Struck(uint8_t* elem, int how, const float from[3], float seconds);   // the partner's Santa (at `from`) hit it (0), parried it (1), made it dizzy (2)
void OthersTurn(float over);                         // something of the partner's creatures is coming at him too: over s

} // namespace scit::gameplay::creature_ai
