// The Blizzard cut, chapter 1 (random/blueprint_cut.inc). The test level is 1-2; the other three are the originals as they are.
R"PLAN(
cut 601 from 101
# ------------------------------------------------------------------------------------------------------------------
# 1-2: the way through the village. Six places to fight on the same route: the first yard, the court, the climb, the yard you
# drop into, the village square (the Tinsel SMG lies right before it) and the courtyard at the end. The stepped square with the
# life stays what it was, a detour, with more to fight on it. Between them the narrow ways and jumps of the original.
cut 602 from 102 time 900 name The Village Square

# the first yard: a field where the path went round
floor -27 0 5 1 0
floor -24 -12 5 1 0
move DECO_Fir_Tree -26 -2 2  -31 -3 6
move DECO_Fir_Tree_Small -18 -2 0.5  -16 -3 7
move DECO_Fir_Tree -21 -2 -15.5  -20 -4 -19
foe Wintertroll_Auto -24 0 0 e
foe Wintertroll_Auto -21 0 -12 e

# the court: a terrace on its west side
floor -75 -23 2 4 6
move Sign -72 6 -12  -73 7.4 -10.2
put BuildWall_Single -72 8 -14
foe Wintertroll_Auto -72 6 -23 n
foe Snowman_Auto -75 6 -17 e

# the climb: a snowman at the top instead of a troll
drop Wintertroll_Auto -67 -39 -65 -37
foe Snowman_Auto -66 11 -38 n
foe Wintertroll_Auto -63 9 -35 n

# the yard below the long drop: from the edge above you can shoot down into it first
floor -75 -66 7 5 2
move DECO_Fir_Tree_Small -75 -5 -51  -82 -5 -50
put BuildWall_Single -72 4 -63
put BuildWall_Single -60 4 -60
foe Wintertroll_Auto -72 2 -57 e
foe Wintertroll_Auto -63 2 -63 n
foe Wintertroll_Auto -69 2 -66 n
foe Snowman_Auto -75 2 -66 n

# the village square, twice as wide; its two raised sides stay
floor -69 -119 9 4 0
floor -66 -107 7 1 0
floor -66 -122 7 1 0
move Sign -46.5 2 -113  -42.6 2 -113
move Sign -68 2 -113  -71.4 2 -113
put BuildWall_Single -66 2 -119
put BuildWall_Single -48 2 -119
put BuildWall_Single -51 2 -107
put DECO_Lantern -69 0 -110
put DECO_Lantern -45 0 -119
foe Wintertroll_Auto -45 0 -116 w
foe Snowman_Auto -66 1 -113 e
foe Snowman_Auto -48 1 -113 w

# the stepped square (a detour): one ring of ground more
floor -84 -176 7 7 0
drop Wintertroll_Auto -76 -171 -74 -169
put BuildWall_Single -84 2 -161
put BuildWall_Single -66 2 -173
foe Snowman_Auto -75 1 -170 e
foe Wintertroll_Auto -72 0 -176 n

# the second plate of ice, a row wider on both sides
floor -28 -188 5 4 3 ice
foe Wintertroll_Auto -19 3 -179 w
foe Snowman_Auto -16 3 -188 w

# the courtyard before the exit, with a second way in along the west
floor -3 -307 7 6 2
floor -6 -292 1 5 2
move DECO_Fir_Tree_Big -1 -5 -296  -15 -5 -301
move Sign -5.5 3 -279  -9.6 3 -277
put BuildWall_Single 3 4 -298
put BuildWall_Single 12 4 -301
put BuildWall_Single 0 4 -307
put BuildWall_Single 15 4 -292
foe Snowman_Standing 0 4 -307 n
foe Snowman_Standing 15 4 -292 w
foe Wintertroll_Auto -3 2 -295 n
foe Wintertroll_Auto 3 2 -292 n
foe Wintertroll_Auto 6 2 -302 n
foe Wintertroll_Auto 15 2 -298 n
cut 603 from 103
cut 604 from 104
)PLAN",
