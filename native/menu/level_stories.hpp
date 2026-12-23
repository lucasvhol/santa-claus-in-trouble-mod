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
// The Advent calendar, by the number on the door. The twenty-fifth shows once the others are finished.
inline constexpr const wchar_t* kAdvent[25] = {
    L"Candles light the way out of the village. The first snow has only just fallen.",
    L"The whole village has had a snowball fight here, and the snowmen have not heard that it is over.",
    L"Over the roofs, from chimney to chimney. The planks between them hold, mostly.",
    L"One round about the lit tree on the ice. The penguins were here first, and they do not make room.",
    L"The red caps throw you up, the blue ones throw you higher. Aim before you land.",
    L"Candy canes grow wild in this wood. The small sharp ones sleep under the snow until you come close.",
    L"The trees of this wood breathe. Ride a trunk up, and step off before it sinks again.",
    L"Somebody left a fire burning in the hollow. Hedgehogs like it warm, and some of them are very big.",
    L"The icicles in this cave do not hang very tight. Look up before you walk on.",
    L"The woodcutters have let go of their logs. Step aside, or jump over them.",
    L"A narrow pass, and three yetis with a good arm. The walls of snow are there to hide behind.",
    L"The ice has broken up. Each floe carries you a little way, and none of them waits.",
    L"The street where the toys are wound up. The big wheels turn slowly, so walk with them.",
    L"The hammers of the toy works never miss a beat. Learn it, then go.",
    L"The toys are sent out by air. Step aboard: the airships leave again and again.",
    L"The boxes in this room open by themselves. What jumps out will throw you up to the next shelf.",
    L"The bridge is down and the wall has a hole. That is one way to visit a castle.",
    L"The walk along the castle wall belongs to the ravens. Wait for a gap between their wings.",
    L"The feast is laid and the tree is lit, but the guests are trolls.",
    L"The snowmen hold the wall and throw from the top. Go from cover to cover.",
    L"The watch tower is dressed for the feast. Go round it three times, on garlands, wreaths and baubles.",
    L"The baubles have come loose from their trees. They drift from fir to fir, and so can you.",
    L"From the summit to the village in one long slide. Mind the penguins.",
    L"The last door. A giant Christmas tree stands in the hollow, and the way to its star goes once around it.",
    L"Every present is found and the sleigh is empty. Now there is only the way home.",
};
// The Long Way Home, four levels to a chapter. Every one has a passage where something he knows has turned naughty.
inline constexpr const wchar_t* kHome[20] = {
    L"Once round the square over the roofs, then up the clock tower. The snowmen of the market keep watch.",
    L"Over the canal on drifting ice, past the trolls on parade, and along under the turning sails of the mill.",
    L"The logs of this wood roll by themselves tonight. The great fir in the middle turns, and takes you along.",
    L"Step by step round the hill, up to the fire on the old tower. Logs come rolling down the path.",
    L"Over the frozen bay to the light on the far shore. Every other sheet of the ice bridge turns over.",
    L"Blue mushrooms as big as houses, deep under the ice. The red ones throw you up, ready or not.",
    L"Round and round a crystal as high as a church. Sharp candy canes come up through the ice, so watch the floor.",
    L"Up out of the last cave and on over the stars. The rungs of the ladder turn over, so don't rest on them.",
    L"The wind shoves, turns the mills and tips the boards. Run between two gusts.",
    L"The train is stuck, so walk over its roofs. Where a wagon is missing, polar bears race along the rails.",
    L"The bells of the old abbey ring by themselves in the storm. Wait until each one swings away.",
    L"By airship from peak to peak, until the storm lies below you. The ravens never make room.",
    L"Two old guards let you into the toy town. Jacks leap out of their boxes exactly where you want to walk.",
    L"The clockwork was asleep until you stepped on it. Now every wheel turns, some one way and some the other.",
    L"The fair is closed for the winter. The carousels turn all the same, and nobody can stop them.",
    L"Nobody stands at the levers, and still everything runs: hammers, stamps, drums and cogwheels.",
    L"Step through the golden frames into places you know. In every picture something is not quite right.",
    L"Up the last mountain, to see the sun rise. The icicles over the path are melting already.",
    L"Paper lanterns carry you over the last valley. They drift up and down, and the ravens come along.",
    L"Past the bells, the train and the penguins once more. Everybody is still up. At the end waits your own chimney.",
};
inline constexpr const wchar_t* kHomeChapters[5] = {
    L"The last present is delivered. The sun goes down behind the roofs, and Santa sets out for home.",
    L"Over the frozen lake and through the halls below it, with only the moon for light.",
    L"A storm is blowing on the ridge. There is no way round it, only through it and up over it.",
    L"Northern lights over the toy town. Everybody sleeps, but the machines do not.",
    L"The night is nearly over. One more mountain, one more valley, and there is his own roof.",
};
} // namespace scit::menu::stories
