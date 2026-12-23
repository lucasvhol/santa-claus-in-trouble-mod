#pragma once
// The models and pictures of our own pieces (random/own_pieces.hpp), made by the program: nothing of any game's is in them.
#include <map>
#include <string>

namespace scit::importer {
std::map<std::string, std::string> OwnPieceFiles();                 // "assets/sc_cane.crf", "textures/sc_candy_c.dds", ... -> the file
// Puts the pieces where the game finds them when it starts: the models first, then the two lists with our block in them. Writes only
// what is missing or of another version. False (with why in note): the game starts without them, as it would without the mod.
bool EnsureOwnPieces(const std::wstring& gameDir, std::string& note);
void RemoveOwnPieces(const std::wstring& gameDir);                  // and the lists too, where nothing but the game's own lines is left in them
} // namespace scit::importer
