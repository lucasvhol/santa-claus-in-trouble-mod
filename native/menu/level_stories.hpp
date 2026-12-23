#pragma once
// The Definitive edition: one scheme for all four games. Every chapter is a place with a name, every level has a name and a line of its
// story, and the numbers run through a game. Written from what stands in each level's file (scit_level_view, and the counts of its
// creatures): a story must not promise what is not there. The chapters of the HD game keep the game's own names; the rest is ours.
//
// The HD game's Prologue is levels 2 to 5 of the first game made larger, its Snowy Roofs levels 7 to 10: the same place has the same name.
#include <algorithm>
#include <iterator>
namespace scit::menu::stories {
struct Text { const wchar_t* name; const wchar_t* story; };

// Santa Claus in Trouble HD, four levels to a chapter.
inline constexpr Text kHd[20] = {
    { L"Frozen Courtyards", L"The first presents lie in old stone courtyards, where the pools have frozen over. Mind the ice." },
    { L"The Troll Village", L"The villagers have locked their doors, for trolls are marching across the squares. Slip past them quietly." },
    { L"The Mountain Road", L"The road leaves the last houses behind and runs towards the white mountains. A few trolls are going the same way." },
    { L"Ice Bridges", L"Long bridges of ice, high over the firs. The snowmen up here do not like visitors, so watch your step." },
    { L"Into the Woods", L"Under the snow the moss is still green. The hedgehogs think this path is theirs, so step around them." },
    { L"Snowman Hill", L"Someone has built a whole row of snowmen up here, and they have learned to throw. Keep moving." },
    { L"The Rope Swings", L"Between the tall trunks, boards swing on long ropes. Wait for yours, jump, and don't look down." },
    { L"The Giant Trees", L"Trunks as tall as church towers, with presents all the way up. Some of the logs turn under your boots." },
    { L"The Stone Wall", L"A wall of rock with little more than ledges to stand on. Yetis live here, and now and then the wall pushes back." },
    { L"Log Bridges", L"Snowy logs reach from cliff to cliff. Penguins wander over them, and the polar bears are in a great hurry." },
    { L"The Frozen Garden", L"Hop over giant mushrooms to a garden of ice behind little fences. Past it, great hammers swing." },
    { L"Hammer Pass", L"Half the squares of this ice chessboard are missing. And once you are across, the hammers are waiting." },
    { L"The Ice Maze", L"Over snowy stumps into a wide maze of ice. Ravens rise and dive along the way, so learn their rhythm." },
    { L"Chimneys and Ravens", L"Nobody knows chimneys better than Santa. Tonight ravens sit between them, and some fires are still burning." },
    { L"The Long Climb", L"Up along narrow walls and snowy ledges, with fire on one side and ravens on the other. Take your time." },
    { L"Fire and Ice", L"Narrow ice between old walls, where flames flare up as you come past. Count to three, then run." },
    { L"Lantern Square", L"Over the rooftops of the old town to the big square, where the lanterns burn all night. The first machines are thumping." },
    { L"Trapdoor Tower", L"Half the boards up here are trapdoors, and propellers turn overhead. The trick is never to stand still." },
    { L"Airship Harbour", L"Striped airships float above the town, and some of them roll beneath your feet. All aboard!" },
    { L"The Great Clockwork", L"Cogwheels as big as houses turn above the town. The last presents are up here, and then it is Christmas." },
};
inline constexpr const wchar_t* kHdChapters[5] = {
    L"Christmas Eve, and the presents are scattered all over the village. The search begins in its quiet courtyards.",
    L"The presents have blown deep into the woods, where the trees grow taller and the animals less friendly.",
    L"High up where the yetis live, only ledges, logs and ice lead on.",
    L"From roof to roof, high above the snow. Santa feels at home up here, and so do the ravens.",
    L"The town has built machines: propellers, hammers and cogwheels. They work all night, even at Christmas.",
};

// The ten levels of 2002.
inline constexpr Text kOld[10] = {
    { L"First Snow", L"Fresh snow, fir trees and the first lost presents. Nobody is in your way here, so take a good look round." },
    kHd[0], kHd[1], kHd[2], kHd[3],
    { L"The Springboards", L"Round springs throw you from ledge to ledge, higher than the houses. Look where you will land." },
    kHd[12], kHd[13], kHd[14], kHd[15],
};
inline constexpr Text kOldChapters[3] = {
    { L"First Steps", L"Where it all began in 2002: snowy paths, stone courtyards and the first trolls." },
    { L"Deep Winter", L"The snow lies deeper, the ice is smoother, and the ravens have woken up." },
    { L"Last Presents", L"Two levels to go. They ask for everything Santa has learned." },
};

// Rosso Rabbit in Trouble: the names are in random/blueprint.cpp (the big mod shows them too), by chapter and by place in the chapter's four.
inline constexpr const wchar_t* kRosso[6][4] = {
    { L"A sunny meadow and a trail of carrots. Nobody is in your way, so try a few long hops.",
      L"Someone has planted sharp stakes along the path. Rosso hops over them, one patch at a time.",
      L"Fallen logs bridge the gaps, and the first hedgehogs are out for a walk.",
      L"So many hedgehogs on one hill! Hop from island to island, and land where they are not." },
    { L"The pines close in. Broken eggshells lie in the grass, and something is hopping about in the shade.",
      L"A whole field of stakes, with tree stumps to hop across. Some of the hedgehogs here give chase.",
      L"Carrots as tall as trees, and they have eyes. For once, Rosso is not hungry.",
      L"From stump to stump under the bare trees. Watch out for hedgehogs that roll." },
    { L"The path winds between trunks as thick as houses. Ravens and chicks watch from the branches.",
      L"Here the trunks themselves go up and down. Hop on, and enjoy the view.",
      L"Behind the last great trees stands a forgotten wall. Dry leaves carry you across the gaps.",
      L"Red toadstools, soft as cushions, high in the air. One good bounce takes you to the next." },
    { L"The old castle has more gaps than stones by now. Toadstools help where the steps are missing.",
      L"A narrow ledge along the old wall, boards that go up and down, and ravens on their way past.",
      L"Snow, in spring! The last of the winter hides between the castle walls.",
      L"The walls end here, and green shoots climb into the sky. It is a long way up." },
    { L"", L"",
      L"From leaf to leaf, between flowers that float. Hedgehogs come rolling the other way.",
      L"Over great flower heads to the last pines. The hedgehogs up here are giants." },
    { L"",
      L"Painted eggs on every wall and ledge. A few have hatched already, and they are in a bad mood.",
      L"Narrow logs between small islands, and eggs that roll. Let them pass first.",
      L"Bounce from toadstool to toadstool and over the plank bridges. The last eggs hang high in the air." },
};
inline constexpr const wchar_t* kRossoChapters[6] = {
    L"The harvest has got away from Rosso, and the trail of carrots begins in his own green meadows.",
    L"Among the pines the grass hides stakes, and the hedgehogs are no longer polite.",
    L"Trees so tall that the way goes up instead of on. Ravens and chicks live at the top.",
    L"An old castle, forgotten and falling down. Something green is growing over it.",
    L"Vines, leaves and flowers as big as tables. One more climb, and everything is home.",
    L"Three extra levels for Easter: painted eggs wherever you look, and some of them have hatched.",
};
} // namespace scit::menu::stories
