#pragma once
// Plays the mod's generated move clips (anim_data) through the game's own animation player.
// Ported and trimmed from the author's santa-patcher (proxy/anim.cpp).
//
// The hook: CCharacter::Update calls PlayerAnim::Update(locoState) at 0x4275E8 (E8 -> 0x42A4F0; thiscall,
// ecx = PlayerAnim = player+0x9D8, dt in xmm1, one stack argument, ret 4). The mod's thunk saves xmm0-7, asks
// moves::AnimRequest() for a clip, and either starts / drives that clip on the native animator
// (PlayerAnim+0xA00, start function 0x4897C0, crossfaded) or hands back to the game's own chooser.
// Clips are generated once per session from Santa's installed rig; nothing in the game files changes.
namespace scit::anim {

void Install();             // startup (known build only)
const char* Status();
bool Cheering();            // Deluxe: the last present of the level was found this moment, and he is not standing: his arm goes up as he runs

} // namespace scit::anim
