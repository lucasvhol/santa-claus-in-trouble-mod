#pragma once
// v73: the creatures' own attacks in the platform game (they began in Blizzard, shooter.cpp): things on the ground that
// ask for his feet. A troll off its path slams the ground and a ring of snow runs out (jump it); a snowman or a yeti
// calls icicles down where he stands and a raven lets one fall (leave the mark); a hedgehog leaves spines where it
// rolls; a little yeti's landing sends a small ring out. A hit is a creature's hit: a heart in Adventure, else a bell, a
// throw back where hits do that, or a life (v120; it was a throw back only). The times: gameplay/measure.hpp. Off unless "Own attacks" is on and creatures fight; never in Blizzard.
// v123: playing together by the leader's rules, and what one player's creatures do to the ground is there in the other game too (herd.hpp).
// v74: a yeti also rolls a snowball along the ground (jump it, or break it with a dash or a swing), a walking snowman
// throws three in a row, the big troll and the bears set the ground alight. Stopping one with the swing or the dash gives
// a second without harm and the air dash back. Nothing starts while he rides a moving platform or stands on something
// narrow, and no more large ones run at once than creatures may attack at once.
#include "shooter/attack_fx.hpp"
#include "shooter/shooter.hpp"

struct ScBeast;
struct ScTell;
namespace scit::gameplay::herd { struct Path; }

namespace scit::gameplay::hazards {

void Frame(bool newLevel, bool paused, double dt);   // game thread, in a level, after creature_ai::Frame
void Leave();
inline const uint8_t* watched = nullptr;              // developer check: once a second the log says what this one waits for
bool HasViews();
bool HasPictures();                                   // v121: something of it is to be drawn right now (Pictures)
inline bool rendered = false; // render thread only, reset before each world pass
inline bool Room(bool fair, int active, int attackers) {
    return fair && active < (attackers == 0 ? 3 : attackers);
}
void Mine(std::vector<ScBeast>& out);                 // v123: the ravens in a dive at this player
bool LetGo(uint8_t* elem, herd::Path& path);          // the partner's game has this raven now. True: it was in a dive here, and hung there before
void Hear(const ScTell& t, uint8_t* elem);            // an attack, a snowball that rolls or a mark of one of the partner's
bool Diving(const uint8_t* elem);                     // v120: a raven in its dive: the dive itself says when it hits him, not the touch of its body on the way
int Views(shooter::ZoneView* out, int most);         // render thread: what to draw
// The same as Blizzard draws them (shooter/attack_fx.hpp): the game's own effect pictures and hand-cut models. While its
// sheet is there these are drawn; the views above are for when it can't be read.
void Pictures(std::vector<shooter::afx::Shot>& out);  // render thread
bool Wanted();                                        // this level has such attacks: the sheet is read ahead
constexpr float kLanded = 0.95f;                      // s the icicles are seen flying to pieces
struct Lying {                                        // what lies or runs on the ground, as far as its picture goes
    shooter::math::V3 at;
    int kind = 0;
    float radius = 1.f, age = 0.f, warn = 0.f, life = 1.f, grow = 0.f;
    bool hit = false;
    float away = 1e9f;                                // m from him to its middle: a wave has its gold "now" as it gets to him
};
bool PictureOf(const Lying& z, shooter::afx::Shot& out);   // false: nothing of it is seen

} // namespace scit::gameplay::hazards
