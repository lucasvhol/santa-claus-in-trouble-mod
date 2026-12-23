// The Long Way Home, chapter 1, "Sunset Town": the last present is delivered: over the square, out past the mill, through the woods and up the hill, while the sun goes down.
// Written by a generator that walks the way (kept with the pictures of the levels, not in this repository): the numbers are its own.
R"PLAN(
# 1-1, Clock Tower Square: once round the square over the roofs, down into the market, up the tower that was in sight all the time.
level 601 like 201 time 1140 face 30 name Clock Tower Square
open
lamps 0.05
fences 0.1
base stone
look roofs
floor -2 -2 5 1 14 d10
floor -2 -1 5 1 14 d10
floor -2 0 5 1 14 d10
floor -2 1 5 1 14 d10
floor -2 2 5 1 14 d10
prop Kamin 1 1 14 2
a -1 1
a 1 -1
plat 14.6 0 3.9 4
roof house 0 5.15 14.6 0 bare
hop pillar d9 -0.5 8.45 15.9
hop pillar d9 0.5 10.15 17.2
plat 18.4 0 12.17 4
roof house 0 13.42 18.4 0 bare
floor -2 16.02 5 1 18.8 d10
floor -2 17.02 5 1 18.8 d10
floor -2 18.02 5 1 18.8 d10
floor -2 19.02 5 1 18.8 d10
save 0 16.02 18.8
walk Wintertroll -1 18.02 18.8  1 18.02 18.8
prop Kamin -1 19.02 18.8 2
b -2 18.02
b 2 18.02
jumper M 0 20.45 18.8
floor -1 21.98 3 1 23 d10
floor -1 22.98 3 1 23 d10
floor -1 23.98 3 1 23 d10
a -1 22.98
a 1 22.98
prop Kamin -1 23.98 23 0
garland 23 0 24.98 0 28.98
line Raven_Elevator -2.5 26.98 25.2  2.5 26.98 25.2
floor -2 29.98 5 1 23.4 d10
floor -2 30.98 5 1 23.4 d10
floor -2 31.98 5 1 23.4 d10
floor -2 32.98 5 1 23.4 d10
save 0 29.98 23.4
foe Snowman_Standing 1 32.98 23.4 s
b -2 31.98
b 2 31.98
hop pillar d9 -0.5 34.68 24.3
hop pillar d9 0.5 36.38 25.2
plat 25.8 0 38.4 4
roof house 0 39.65 25.8 0 bare
floor -1 42.25 4 1 26.2 d10
floor -1 43.25 4 1 26.2 d10
floor -1 44.25 4 1 26.2 d10
floor -1 45.25 4 1 26.2 d10
save 0 42.25 26.2
walk Wintertroll -1 45.25 26.2  2 45.25 26.2
c 2 44.25
plat 25.4 3.9 44.25 4 e
roof house 5.15 44.25 25.4 1 bare
hop pillar d9 8.45 44.75 24.5
hop pillar d9 10.15 43.75 23.6
floor 11.27 41.25 1 6 23.2 d10
floor 12.27 41.25 1 6 23.2 d10
floor 13.27 41.25 1 6 23.2 d10
floor 14.27 41.25 1 6 23.2 d10
save 11.27 45.25 23.2
walk Wintertroll 14.27 46.25 23.2  14.27 41.25 23.2
foe Campfire 12.27 41.25 23.2 w
b 13.27 46.25
b 13.27 41.25
ride Rising_Plank 15.87 44.25 23.4  18.87 44.25 24.8
line Raven_Elevator 17.37 46.75 26.2  17.37 41.75 26.2
floor 20.47 43.25 1 3 24.8 d10
floor 21.47 43.25 1 3 24.8 d10
floor 22.47 43.25 1 3 24.8 d10
c 22.47 43.25
plat 25.4 24.37 44.25 4 e
roof house 25.62 44.25 25.4 1 bare
floor 28.22 43.25 1 3 25.8 d10
floor 29.22 43.25 1 3 25.8 d10
floor 30.22 43.25 1 3 25.8 d10
a 30.22 44.25
plat 25 29.22 38.85 4
roof house 29.22 40.1 25 0 bare
hop pillar d9 29.72 36.8 23.6
hop pillar d9 28.72 35.1 22.2
hop pillar d9 29.72 33.4 20.8
look street
floor 27.22 32.28 4 1 19.4 d10
floor 27.22 31.28 4 1 19.4 d10
floor 27.22 30.28 4 1 19.4 d10
floor 27.22 29.28 4 1 19.4 d10
save 26.0 44.2 25.4
save 29.22 32.28 19.4
walk Wintertroll 30.22 29.28 19.4  27.22 29.28 19.4
a 27.22 30.28
plat 18.6 29.22 24.88 4
roof house 29.22 26.13 18.6 0 bare
hop pillar d9 29.72 22.83 17.2
hop pillar d9 28.72 21.13 15.8
floor 27.22 20.01 5 1 14.8 d10
floor 27.22 19.01 5 1 14.8 d10
floor 27.22 18.01 5 1 14.8 d10
floor 27.22 17.01 5 1 14.8 d10
save 29.22 20.01 14.8
foe Snowman_Standing 30.22 17.01 14.8 n
floor 28.22 16.01 3 1 13.8 d10
floor 28.22 15.01 3 1 12.8 d10
floor 28.22 14.01 3 1 11.8 d10
floor 28.22 13.01 3 1 10.8 d10
floor 28.22 12.01 3 1 9.8 d10
floor 28.22 11.01 3 1 8.8 d10
floor 28.22 10.01 3 1 7.8 d10
floor 28.22 9.01 3 1 7.8 d10
floor 28.22 8.01 3 1 7.8 d10
floor 28.22 7.01 3 1 7.8 d10
road 7.8 27 8 25 8 d10
look yard
floor 13 5 11 1 7.8 d7
floor 12 6 13 1 7.8 d7
floor 12 7 13 1 7.8 d7
floor 12 8 13 1 7.8 d7
floor 12 9 13 1 7.8 d7
floor 12 10 5 1 7.8 d7
floor 20 10 5 1 7.8 d7
floor 12 11 5 1 7.8 d7
floor 20 11 5 1 7.8 d7
floor 12 12 3 1 7.8 d7
floor 16 12 1 1 7.8 d7
floor 20 12 5 1 7.8 d7
floor 12 13 13 1 7.8 d7
floor 12 14 13 1 7.8 d7
floor 12 15 13 1 7.8 d7
floor 12 16 13 1 7.8 d7
floor 13 17 11 1 7.8 d7
prop Fir_Tier_Big 14.00 7.00 10.52 0
prop Fir_Tier_Small 14.00 7.00 12.92 1
prop Fir_Tier_Top 14.00 7.00 14.68 2
prop Fir_Light 15.21 7.00 9.40 0
prop Fir_Light 13.54 8.05 9.77 0
prop Fir_Light 13.01 6.54 10.13 0
prop Fir_Light 14.34 6.03 10.50 0
prop Fir_Light 15.02 7.17 10.86 0
prop Fir_Light 14.06 7.97 11.23 0
prop Fir_Light 13.13 7.29 11.59 0
prop Fir_Light 13.50 6.31 11.96 0
prop Fir_Light 14.46 6.35 12.33 0
prop Fir_Light 14.71 7.20 12.69 0
prop Fir_Light 14.06 7.67 13.06 0
prop Fir_Light 13.34 7.34 13.42 0
prop Fir_Light 13.48 6.57 13.79 0
prop Fir_Light 14.17 6.40 14.15 0
prop Fir_Light 14.56 6.91 14.52 0
prop Fir_Light 14.28 7.42 14.89 0
prop Fir_Light 13.78 7.38 15.25 0
prop Fir_Light 13.62 6.98 15.62 0
prop Fir_Light 13.87 6.70 15.98 0
prop Fir_Light 14.17 6.79 16.35 0
prop Fir_Light 14.20 7.04 16.71 0
prop Fir_Light 14.05 7.14 17.08 0
prop Fir_Bauble_Red 15.15 7.00 9.93 0
prop Fir_Bauble_Gold 13.21 7.73 10.39 0
prop Fir_Bauble_Blue 14.09 5.94 10.84 0
prop Fir_Bauble_Red 14.60 7.78 11.30 0
prop Fir_Bauble_Gold 13.10 6.84 11.76 0
prop Fir_Bauble_Blue 14.71 6.55 12.21 0
prop Fir_Bauble_Red 13.80 7.74 12.67 0
prop Fir_Bauble_Gold 13.62 6.28 13.13 0
prop Fir_Bauble_Blue 14.70 7.25 13.59 0
prop Fir_Bauble_Red 13.38 7.26 14.04 0
prop Fir_Bauble_Gold 14.25 6.46 14.50 0
prop Fir_Bauble_Blue 14.16 7.49 14.96 0
prop Fir_Bauble_Red 13.62 6.78 15.41 0
prop Fir_Bauble_Gold 14.36 6.92 15.87 0
prop Fir_Star 14 7 19.68 2
prop Fir_Tier_Big 22.00 15.00 10.52 0
prop Fir_Tier_Small 22.00 15.00 12.92 1
prop Fir_Tier_Top 22.00 15.00 14.68 2
prop Fir_Light 23.21 15.00 9.40 0
prop Fir_Light 21.54 16.05 9.77 0
prop Fir_Light 21.01 14.54 10.13 0
prop Fir_Light 22.34 14.03 10.50 0
prop Fir_Light 23.02 15.17 10.86 0
prop Fir_Light 22.06 15.97 11.23 0
prop Fir_Light 21.13 15.29 11.59 0
prop Fir_Light 21.50 14.31 11.96 0
prop Fir_Light 22.46 14.35 12.33 0
prop Fir_Light 22.71 15.20 12.69 0
prop Fir_Light 22.06 15.67 13.06 0
prop Fir_Light 21.34 15.34 13.42 0
prop Fir_Light 21.48 14.57 13.79 0
prop Fir_Light 22.17 14.40 14.15 0
prop Fir_Light 22.56 14.91 14.52 0
prop Fir_Light 22.28 15.42 14.89 0
prop Fir_Light 21.78 15.38 15.25 0
prop Fir_Light 21.62 14.98 15.62 0
prop Fir_Light 21.87 14.70 15.98 0
prop Fir_Light 22.17 14.79 16.35 0
prop Fir_Light 22.20 15.04 16.71 0
prop Fir_Light 22.05 15.14 17.08 0
prop Fir_Bauble_Red 23.15 15.00 9.93 0
prop Fir_Bauble_Gold 21.21 15.73 10.39 0
prop Fir_Bauble_Blue 22.09 13.94 10.84 0
prop Fir_Bauble_Red 22.60 15.78 11.30 0
prop Fir_Bauble_Gold 21.10 14.84 11.76 0
prop Fir_Bauble_Blue 22.71 14.55 12.21 0
prop Fir_Bauble_Red 21.80 15.74 12.67 0
prop Fir_Bauble_Gold 21.62 14.28 13.13 0
)PLAN"
R"PLAN(
prop Fir_Bauble_Blue 22.70 15.25 13.59 0
prop Fir_Bauble_Red 21.38 15.26 14.04 0
prop Fir_Bauble_Gold 22.25 14.46 14.50 0
prop Fir_Bauble_Blue 22.16 15.49 14.96 0
prop Fir_Bauble_Red 21.62 14.78 15.41 0
prop Fir_Bauble_Gold 22.36 14.92 15.87 0
prop Fir_Star 22 15 19.68 2
foe Snowman_Standing 15 8 7.8 e
foe Snowman_Standing 15 9.6 7.8 e
foe Snowman_Standing 15 11.2 7.8 e
foe Snowman_Standing 21.2 8 7.8 s
foe Snowman_Standing 19.6 8 7.8 s
walk PolarBear 20.5 10 7.8  20.5 13.5 7.8
walk Wintertroll 17 16 7.8  20 16 7.8
walk Wintertroll 13 13 7.8  13 10 7.8
foe Campfire 16 15 7.8 s
prop Gift_Deco_Red 18 6 11.7 3
prop Toy_Block_B 23 11 10.8 3
prop Gift_Deco_Blue 13.4 14.6 11.7 1
a 21 6
a 16 6
a 13 9
a 20 16
a 23 13
b 18 5
b 12 11
b 18 17
b 24 12
c 15 16
look bare
jumper M 15 12 8
hop snow 17.13 13.4 12.2
hop snow 19.8 12.8 13.7
hop snow 20.4 10.13 15.2
line Raven_Elevator 17.3 12.8 16.7  22.3 12.8 16.7
floor 17 7.5 3 2 16 d2
save 17.0 13.0 7.8
save 18 8.5 16
a 19 7.5
a 17 7.5
jumper M 15.6 10.13 16.2
hop snow 16.2 12.8 21
hop snow 18.87 13.4 22.5
b 18.87 13.4
floor 20.5 10 2 3 23.3 d2
foe Snowman_Standing 21.5 12 23.3 w
b 21.5 10
rise Rising_Plank 18.87 8.6 23.6 25.8
rise Rising_Plank 16.2 9.2 27.8 25.6
rise Rising_Plank 15.6 11.87 27.6 29.8
line Raven_Elevator 13.7 9.2 30.3  18.7 9.2 30.3
floor 17 13.5 3 2 30.1 d2
save 18 13.5 30.1
c 19 14.5
a 17 14.5
jumper M 20.4 11.87 30.3
hop snow 19.8 9.2 35.1
hop snow 17.13 8.6 36.6
a 17.13 8.6
look bare
floor 14.5 9 2 5 37.6 d2
floor 11.5 10 3 3 37.6 d2
prop Tower_Clock 18.00 11.00 37.62 0
exit 12.5 11 37.6
b 15.5 9
b 15.5 13
prop DECO_Lantern 11.15 9.65 38.6 3
prop DECO_Lantern 11.15 12.35 38.6 3
fill
prop House_Deco_03 3.37 -8.15 4.44 2
prop House_Deco_03 -6.16 -0.85 5.45 0
prop House_Deco_03 18.38 29.26 10.83 3
prop House_Deco_03 35.95 40.48 13.31 0
prop House_Deco_02 18.31 36.05 13.40 0
prop House_Deco_05 -0.42 -7.71 2.34 3
prop House_Deco_01 -4.79 43.19 16.02 2
prop House_Deco_05 13.93 -1.35 -3.99 1
prop House_Deco_02 23.66 30.92 7.95 2
prop House_Deco_03 30.86 3.13 -4.16 3
prop House_Deco_05 -8.81 32.43 11.54 2
prop House_Deco_04 21.75 -2.97 -0.56 0
prop House_Deco_05 9.35 -3.94 2.54 3
prop House_Deco_03 -6.56 26.04 11.23 2
prop House_Deco_03 -0.73 50.71 13.27 0
prop House_Deco_03 -6.30 -6.57 1.66 1
prop House_Deco_05 -9.86 17.04 9.16 2
prop House_Deco_03 9.94 34.67 15.91 2
prop House_Deco_01 -8.66 11.75 11.74 1
prop House_Deco_01 26.36 -2.80 -0.60 0
prop House_Deco_01 11.64 54.69 11.03 1
prop House_Deco_05 15.01 32.34 12.45 3
prop House_Deco_01 24.40 25.11 5.96 2
prop House_Deco_05 -5.44 20.03 10.83 2
prop House_Deco_03 21.25 37.58 13.63 1
prop House_Deco_05 36.40 44.78 15.83 1
prop House_Deco_01 33.97 22.19 2.33 2
prop House_Deco_05 35.97 18.97 3.72 2
prop House_Deco_04 4.86 48.50 15.33 3
prop House_Deco_05 6.29 28.80 11.93 3
prop House_Deco_05 -2.28 53.49 14.61 2
prop House_Deco_05 -8.65 6.73 5.40 2
prop House_Deco_03 -5.17 46.36 17.44 3
prop House_Deco_04 36.58 24.99 6.73 1
prop DECO_Fir_Tree 27.80 50.21 17.53 1
prop DECO_Fir_Tree_Big 12.30 -2.90 0.68 1
prop DECO_Fir_Tree 18.65 0.74 -0.62 1
prop DECO_Fir_Tree 24.84 34.23 10.60 2
prop DECO_Fir_Tree_Big 25.20 38.33 16.79 3
prop DECO_Fir_Tree_Big 21.85 49.32 16.23 3
prop DECO_Fir_Tree 17.93 -1.30 -0.09 0
prop DECO_Fir_Tree 35.04 33.48 11.18 2
prop DECO_Fir_Tree 35.67 49.97 19.19 2
prop DECO_Fir_Tree_Big 7.90 39.22 14.90 2
prop DECO_Fir_Tree 28.65 52.88 20.70 3
prop DECO_Fir_Tree_Big -4.19 0.77 5.04 1
prop DECO_Fir_Tree_Big 6.00 -0.56 9.10 0
prop DECO_Fir_Tree 5.50 25.56 14.19 1
prop DECO_Fir_Tree 12.11 35.08 15.37 2
prop DECO_Fir_Tree_Big 20.82 1.89 -0.55 1
prop DECO_Fir_Tree_Big 8.47 6.95 -0.08 2
prop DECO_Fir_Tree_Big 4.36 31.89 17.13 1
prop DECO_Fir_Tree 5.89 17.94 14.40 2
prop DECO_Fir_Tree 21.39 52.41 17.81 1
prop DECO_Fir_Tree 7.55 23.22 16.42 0
prop DECO_Fir_Tree_Big 15.96 23.54 0.55 2
prop DECO_Fir_Tree 18.52 24.93 -0.58 1
prop DECO_Fir_Tree_Big 4.03 39.78 22.03 3
prop DECO_Fir_Tree_Big 7.51 52.62 18.01 0
prop DECO_Fir_Tree 5.21 -3.57 8.64 3
prop DECO_Fir_Tree_Big -7.33 17.50 13.56 0
prop DECO_Fir_Tree 33.39 4.44 0.69 2
prop DECO_Fir_Tree_Big 33.95 6.91 1.15 2
prop DECO_Fir_Tree_Big 3.81 -5.90 7.26 1
prop DECO_Fir_Tree_Big 36.14 2.85 3.38 0
prop DECO_Fir_Tree 14.72 37.60 18.26 3
prop DECO_Fir_Tree -2.94 51.29 20.06 2
prop DECO_Fir_Tree_Big -6.67 2.27 5.05 3
prop DECO_Fir_Tree_Big -2.26 5.56 10.14 1
prop DECO_Fir_Tree 4.96 6.34 7.34 1
prop DECO_Fir_Tree_Big 4.65 37.96 18.98 2
prop DECO_Fir_Tree_Big 26.57 23.30 7.97 0
prop DECO_Fir_Tree_Big 6.98 -7.27 8.40 0
prop DECO_Fir_Tree_Big -6.42 38.89 21.89 0
prop DECO_Fir_Tree 32.87 43.63 18.40 2
prop DECO_Fir_Tree -3.29 25.10 16.69 1
prop DECO_Fir_Tree 4.67 13.09 10.92 3
prop DECO_Fir_Tree_Big 7.10 49.93 17.67 1
prop DECO_Fir_Tree 8.92 18.98 2.65 3
prop DECO_Fir_Tree 18.86 52.15 18.22 2
prop DECO_Fir_Tree_Big 9.61 2.52 1.97 1
prop DECO_Fir_Tree_Big 35.33 10.82 0.82 2
prop DECO_Fir_Tree_Big -5.88 33.52 18.03 1
prop DECO_Fir_Tree_Big -7.72 36.95 18.79 1
prop Hill_01_Large 47.20 20.28 -1.12 2
prop Hill_01_Large 47.12 30.47 0.16 0
prop Hill_01_Large 46.78 39.71 -0.40 2
prop Hill_01_Large 39.09 49.47 3.17 0
prop Hill_01_Large 35.50 55.41 -0.73 2
prop Hill_01_Large 29.06 60.11 0.57 1
prop Hill_01_Large 19.10 65.68 1.94 0
prop Hill_01_Large 10.08 62.68 0.25 2
prop Hill_01_Large 1.92 58.76 -1.97 1
prop Hill_01_Large -6.79 54.23 -0.00 1
prop Hill_01_Large -12.76 48.45 -1.92 2
prop Hill_01_Large -18.06 39.28 1.55 0
prop Hill_01_Large -20.33 34.25 0.62 3
prop Hill_01_Large -21.92 24.48 -1.04 3
prop Hill_01_Large -16.95 9.40 -0.33 1
prop Hill_01_Large -16.46 3.40 3.29 0
prop Hill_01_Large -12.56 -3.50 -0.80 0
prop Hill_01_Large 2.39 -18.35 -1.22 0
prop Hill_01_Large 10.40 -21.84 0.28 0
prop Hill_01_Large 19.66 -18.37 3.40 0
prop Hill_01_Large 27.47 -17.68 2.23 1
prop Hill_01_Large 34.69 -11.41 0.98 2
prop Hill_01_Large 37.82 -8.76 3.32 2
prop Hill_01_Large 46.87 3.60 -1.19 1
prop Hill_01_Large 46.64 14.09 2.42 3
sign s 28.6 43.2 25.8
sign e 17.0 13.3 7.8
sign w 20.4 9.8 15.2
sign n 15.3 10.1 16.2
sign w 18.9 8.3 25.8
sign s 20.7 11.9 30.3
woods 81 10 0 -3 hills 4
)PLAN",
R"PLAN(
# 1-2, Old Windmill: out through the last street, over the frozen canal on floes, through the gate and the fields to the mill.
# Its sails sweep over the way: run between two of them, then up round the mill behind them.
level 602 like 202 time 1140 face 48 name Old Windmill
open
lamps 0.05
fences 0.25
base stone
look street
floor -2 -2 5 1 9 d8
floor -2 -1 5 1 9 d8
floor -2 0 5 1 9 d8
floor -2 1 5 1 9 d8
floor -2 2 5 1 9 d8
a -1 1
a 1 1
road 9 0 3 0 5 d8
floor -1 6 3 1 8.4 d8
floor -1 7 3 1 8.4 d8
floor -1 8 3 1 8.4 d8
a 0 7
road 8.4 2 7 4 7 d8
floor 5 5 1 5 7.8 d8
floor 6 5 1 5 7.8 d8
floor 7 5 1 5 7.8 d8
floor 8 5 1 5 7.8 d8
floor 9 5 1 5 7.8 d8
save 5 8 7.8
walk Wintertroll 8.6 5.6 7.8  8.6 8.4 7.8
b 5 7
b 8 5
floor 6 10 3 1 6.9 d8
floor 6 11 3 1 6 d8
floor 6 12 3 1 5.1 d8
floor 6 13 3 1 4.2 d8
floor 5 14 5 1 4.2 d8
floor 5 15 5 1 4.2 d8
floor 5 16 5 1 4.2 d8
foe Snowman_Standing 5 16 4.2 s
a 6 15
a 8 15
a 9 16
look bare
ride Ice_Floe 7 17.7 4.4  8.5 21.7 3
hop iceL  8.5 24.3 3.4
look street
floor 6.5 25.62 5 1 4.2 d8
floor 6.5 26.62 5 1 4.2 d8
floor 6.5 27.62 5 1 4.2 d8
save 8.5 26.12 4.2
a 7 26.62
a 10.5 26.62
look bare
hop iceL  7.9 29.62 4.5
hop iceL  9.1 31.82 4.8
line Raven_Elevator 6.6 31.82 7.4  11.6 31.82 7.4
ride Ice_Floe 8.5 33.84 5  7 37.84 5.2
line Raven_Elevator 6 35.84 7.6  11 35.84 7.6
hop iceL  7 40.54 5.5
look street
floor 3 41.86 9 1 6 d8
floor 3 42.86 9 1 6 d8
floor 3 43.86 9 1 6 d8
floor 3 44.86 9 1 6 d8
floor 3 45.86 9 1 6 d8
save 7 41.86 6
walk Wintertroll 4 45.46 6  10 45.46 6  10 44.36 6  4 44.36 6  4 45.46 6
walk Wintertroll 5.3 45.46 6  10 45.46 6  10 44.36 6  4 44.36 6  4 45.46 6
walk Wintertroll 6.6 45.46 6  10 45.46 6  10 44.36 6  4 44.36 6  4 45.46 6
walk Wintertroll 7.9 45.46 6  10 45.46 6  10 44.36 6  4 44.36 6  4 45.46 6
b 3 43.86
b 11 45.86
c 11 41.86
a 3 41.86
a 5 45.86
a 9 45.86
floor 12 43.36 1 1 6.8 d8
floor 13 43.36 1 1 7.6 d8
floor 14 43.36 1 1 8.4 d8
road 8.4 15 43.36 17 43.36 d8
prop Castle_Tower 16 45.66 13.4 1
prop Castle_Tower 16 41.06 13.4 3
prop Garland_Bow 16 43.36 13.8 1
look clearing
base snow
floor 18 42.36 1 3 8.7 d8
floor 19 41.36 1 5 8.7 d8
floor 20 41.36 1 5 8.7 d8
floor 21 41.36 1 5 8.7 d8
floor 22 42.36 1 3 8.7 d8
save 20 44.36 8.7
a 21 43.36
a 19 42.36
look bare
road 8.9 23 43.36 26 43.36 d8
mill e 24.5 43.36 8.9 clear
a 26 43.36
look clearing
floor 27 42.36 1 3 9.2 d8
floor 28 42.36 1 3 9.2 d8
floor 29 42.36 1 3 9.2 d8
c 29 42.36
look bare
road 9.4 30 43.36 33 43.36 d8
mill e 31.5 43.36 9.4 clear
a 33 43.36
base grass
look clearing
floor 34 42.36 1 3 9.7 d8
floor 35 41.36 1 5 9.7 d8
floor 36 41.36 1 5 9.7 d8
floor 37 41.36 1 5 9.7 d8
floor 38 41.36 1 5 9.7 d8
floor 39 42.36 1 3 9.7 d8
save 34 43.36 9.7
walk Hedgehog 36.3 44.36 9.7  36.3 42.36 9.7
look bare
base snow
hop ground  40.9 43.76 10.6
hop ground  43 42.96 11.5
line Raven_Elevator 43 45.46 14.1  43 40.46 14.1
road 11.8 44.32 43.36 48.32 43.36 d8
mill e 46.32 43.36 11.8 clear
a 48.32 43.36
look clearing
base grass
floor 49.32 41.36 1 5 12.1 d8
floor 50.32 40.36 1 7 12.1 d8
floor 51.32 39.36 1 9 12.1 d8
floor 52.32 39.36 1 9 12.1 d8
floor 53.32 39.36 1 9 12.1 d8
floor 54.32 40.36 1 7 12.1 d8
floor 55.32 41.36 1 5 12.1 d8
save 49.32 44.36 12.1
walk Hedgehog 52.32 46.36 12.1  52.32 41.36 12.1
walk Hedgehog 53.32 40.36 12.1  54.32 44.36 12.1
foe Campfire 50.32 45.36 12.1 w
b 52.32 47.36
b 52.32 39.36
b 55.32 43.36
a 54.32 45.36
a 51.32 40.36
hop ground  51.92 49.26 13.2
hop ground  52.72 51.36 14.3
log 14.9 52.32 53.48 52.32 57.48
line Raven_Elevator 49.82 55.48 17.3  54.82 55.48 17.3
hop ground  52.32 59.88 15.7
base snow
floor 49.32 61.2 7 1 16.6 d8
floor 48.32 62.2 9 1 16.6 d8
floor 48.32 63.2 9 1 16.6 d8
floor 48.32 64.2 9 1 16.6 d8
floor 48.32 65.2 9 1 16.6 d8
floor 49.32 66.2 7 1 16.6 d8
save 52.32 61.2 16.6
walk Yeti_Little 49.32 63.7 16.6  55.32 63.7 16.6
foe Snowman_Standing 55.32 65.7 16.6 s
foe Snowman_Standing 49.32 65.7 16.6 s
a 49.32 62.7
a 55.32 62.7
a 52.32 64.7
b 51.32 66.2
b 53.32 66.2
look bare
jumper M 52.32 67.63 16.6
hop ground  51.82 70.06 22.6
hop ground  52.82 72.16 23.4
look clearing
look clearing
floor 51.32 73.48 4 1 23.7 d8
floor 50.32 74.48 6 1 23.7 d8
floor 50.32 75.48 6 1 23.7 d8
floor 50.32 76.48 6 1 23.7 d8
floor 51.32 77.48 4 1 23.7 d8
save 52.32 73.48 23.7
walk Yeti_Little 51.32 76.08 23.7  54.32 76.08 23.7
look bare
log 24.3 52.32 79.28 52.32 83.28
line Raven_Elevator 49.82 81.28 26.7  54.82 81.28 26.7
hop ground  52.32 85.78 25.1
look clearing
floor 50.32 87.1 5 1 25.5 d8
floor 50.32 88.1 5 1 25.5 d8
floor 50.32 89.1 5 1 25.5 d8
floor 50.32 90.1 5 1 25.5 d8
save 52.32 87.1 25.5
walk Yeti_Little 51.32 89.2 25.5  54.32 89.2 25.5
b 50.32 89.6
b 54.32 87.6
road 25.9 56 89 59 89 d8
line Raven_Elevator 58 91.5 28.1  58 86.5 28.1
hop ground  60.9 89.4 26.9
hop ground  63 88.6 27.9
log 28.5 65.12 89 68.12 89
floor 69.92 86 1 7 29.1 d8
floor 70.92 86 1 7 29.1 d8
floor 71.92 86 1 7 29.1 d8
floor 72.92 86 1 7 29.1 d8
save 69.92 89 29.1
walk Hedgehog 71.92 91 29.1  71.92 87 29.1
a 70.92 91
a 70.92 87
c 71.92 86
road 29.1 71 85 d8
road 29.1 71 84 71 76 d8
look bare
a 71 83
a 71 80
a 71 77
b 71 81.5
b 71 78.5
prop Tower_Mill 72.90 80.00 29.10 3
turn Mill_Sails_X 71.6 80 38.3 clear
look clearing
floor 70 75 3 1 29.1 d8
floor 70 74 3 1 29.1 d8
floor 70 73 3 1 29.1 d8
look bare
hop snow  73.8 74.3 30.3
hop snow  75.8 73.7 31.5
hop snow  75.46 79 32.7
hop snow  75.44 81.06 33.9
line Raven_Elevator 72.94 81.06 36.9  77.94 81.06 36.9
rise Rising_Plank 74.07 82.49 34.2 36.3
rise Rising_Plank 72.11 82.63 38.2 36.1
hop snow  70.5 81.35 38.9
floor 69 78 3 3 40.1 d3
exit 70 79 40.1
b 69 78
b 71 80
fill
prop House_Deco_02 -7.90 5.59 1.12 3
prop House_Deco_02 84.43 74.63 26.85 2
prop House_Deco_03 29.20 35.50 2.48 0
prop House_Deco_03 56.75 94.42 21.13 1
prop House_Deco_04 43.34 91.09 21.05 1
prop House_Deco_04 63.09 46.42 5.98 3
prop House_Deco_01 47.53 34.87 6.98 0
prop House_Deco_04 43.50 49.37 6.46 3
prop House_Deco_02 13.33 13.93 -1.45 1
prop House_Deco_04 14.03 38.26 -0.55 3
prop House_Deco_04 47.55 56.21 10.64 0
prop House_Deco_04 53.59 34.44 5.30 0
prop DECO_Fir_Tree 42.54 76.80 19.60 3
prop DECO_Fir_Tree 5.06 -8.93 5.03 0
prop DECO_Fir_Tree 60.01 95.23 22.14 2
prop DECO_Fir_Tree 45.85 78.33 20.75 2
prop DECO_Fir_Tree 60.30 84.71 23.64 1
prop DECO_Fir_Tree_Big 62.70 41.61 11.00 3
prop DECO_Fir_Tree_Big 64.53 70.90 24.53 2
prop DECO_Fir_Tree 16.19 31.57 -0.00 3
prop DECO_Fir_Tree 60.17 82.66 22.40 2
prop DECO_Fir_Tree 44.60 61.18 13.63 2
prop DECO_Fir_Tree -2.28 18.84 0.42 0
prop DECO_Fir_Tree_Big 8.84 1.33 5.71 2
prop DECO_Fir_Tree_Big 1.17 15.40 -0.10 3
prop DECO_Fir_Tree_Big 78.71 81.26 30.80 1
prop DECO_Fir_Tree 75.70 86.00 25.17 3
prop DECO_Fir_Tree 14.72 3.00 3.52 3
prop DECO_Fir_Tree 38.08 50.15 8.29 1
prop DECO_Fir_Tree 58.80 60.46 14.02 2
prop DECO_Fir_Tree 54.19 93.62 22.59 0
prop DECO_Fir_Tree_Big 58.27 58.55 12.97 1
prop DECO_Fir_Tree 11.68 20.20 1.30 1
prop DECO_Fir_Tree 34.63 52.01 5.21 0
prop DECO_Fir_Tree 46.50 46.47 7.43 3
prop DECO_Fir_Tree 57.62 84.24 23.25 3
prop DECO_Fir_Tree 2.64 29.10 -0.03 1
prop DECO_Fir_Tree 13.82 16.92 -0.07 3
prop DECO_Fir_Tree 43.70 59.19 12.07 3
prop DECO_Fir_Tree_Big 60.23 41.84 7.35 3
prop DECO_Fir_Tree 77.32 90.06 27.06 0
prop DECO_Fir_Tree 65.74 92.66 24.73 3
prop DECO_Fir_Tree 59.46 73.91 19.25 1
prop DECO_Fir_Tree 50.89 36.10 8.17 1
prop DECO_Fir_Tree -1.64 40.85 3.32 1
prop DECO_Fir_Tree_Big 63.26 58.81 14.17 3
prop DECO_Fir_Tree 1.31 48.77 1.92 0
prop DECO_Fir_Tree 70.88 96.42 26.70 2
prop DECO_Fir_Tree 59.08 56.18 14.76 1
prop DECO_Fir_Tree -7.46 8.35 5.28 2
prop DECO_Fir_Tree -0.71 38.57 3.37 1
prop DECO_Fir_Tree 24.58 34.90 6.12 2
prop DECO_Fir_Tree 54.15 96.10 22.09 1
prop DECO_Fir_Tree 66.72 96.88 26.48 1
prop DECO_Fir_Tree 66.47 80.39 38.92 3
prop DECO_Fir_Tree 15.61 5.55 3.73 1
prop DECO_Fir_Tree_Big 70.79 69.93 27.65 3
prop DECO_Fir_Tree -4.96 11.66 6.97 3
prop DECO_Fir_Tree 26.71 37.61 5.38 0
prop DECO_Fir_Tree_Big 0.38 28.77 0.69 2
prop DECO_Fir_Tree_Big 15.45 52.28 3.78 2
prop DECO_Fir_Tree 64.25 61.71 14.37 1
prop DECO_Fir_Tree 61.51 71.00 21.96 3
prop DECO_Fir_Tree -7.04 2.32 5.51 0
prop DECO_Fir_Tree_Big 16.45 8.76 3.73 2
prop DECO_Fir_Tree -5.08 1.80 6.24 1
prop DECO_Fir_Tree 36.48 36.08 7.94 3
prop DECO_Fir_Tree 47.72 39.46 10.79 1
prop DECO_Fir_Tree 62.92 80.79 38.61 2
prop DECO_Fir_Tree 58.89 33.92 8.71 0
prop DECO_Fir_Tree_Big 39.40 37.06 8.22 3
prop DECO_Fir_Tree 4.91 1.03 7.80 2
prop DECO_Fir_Tree_Big 58.99 48.99 7.15 2
prop DECO_Fir_Tree 43.90 87.27 22.04 0
prop DECO_Fir_Tree 4.76 52.10 2.96 0
prop DECO_Fir_Tree 30.38 48.49 4.73 3
prop DECO_Fir_Tree 79.46 91.62 27.84 1
prop DECO_Fir_Tree_Big 67.42 74.86 26.08 3
prop DECO_Fir_Tree -3.45 -6.96 5.34 0
prop DECO_Fir_Tree_Big 76.20 66.46 29.73 3
prop DECO_Fir_Tree 52.35 31.48 7.21 3
prop DECO_Fir_Tree 79.79 89.54 27.43 3
prop DECO_Fir_Tree 0.01 13.67 1.50 3
prop DECO_Fir_Tree_Big -9.80 -0.17 6.11 0
prop DECO_Fir_Tree 12.57 33.71 2.54 3
prop DECO_Fir_Tree 47.38 87.26 21.53 2
prop DECO_Fir_Tree 14.53 -0.50 4.90 2
prop DECO_Fir_Tree 17.44 22.31 -0.10 0
prop DECO_Fir_Tree 70.77 65.50 25.39 1
prop DECO_Fir_Tree_Big 6.89 -6.64 4.52 0
prop DECO_Fir_Tree -1.54 35.30 2.57 2
prop DECO_Fir_Tree 67.07 68.56 26.56 1
prop Hill_01_Large 92.93 44.23 0.58 2
prop Hill_01_Large 92.80 63.03 5.53 2
prop Hill_01_Large 62.91 100.92 5.68 1
prop Hill_01_Large 49.62 106.74 1.81 0
prop Hill_01_Large 36.59 106.93 5.29 1
prop Hill_01_Large 24.81 107.92 5.80 0
prop Hill_01_Large 13.94 100.16 0.34 1
prop Hill_01_Large -0.25 91.11 5.43 0
prop Hill_01_Large -3.33 86.14 2.50 3
prop Hill_01_Large -10.05 72.25 2.48 0
prop Hill_01_Large -13.61 60.75 2.86 0
prop Hill_01_Large -20.46 42.78 5.29 1
prop Hill_01_Large -16.94 28.36 5.06 2
prop Hill_01_Large -14.07 20.33 6.84 3
prop Hill_01_Large 12.70 -14.36 4.05 0
prop Hill_01_Large 22.69 -16.37 1.14 1
prop Hill_01_Large 37.87 -16.10 0.55 3
prop Hill_01_Large 48.73 -18.88 2.32 1
prop Hill_01_Large 60.79 -9.37 5.26 2
prop Hill_01_Large 71.56 -4.76 1.64 1
prop Hill_01_Large 79.48 6.16 4.16 3
prop Hill_01_Large 86.09 16.13 4.10 0
prop Hill_01_Large 90.82 32.44 0.55 2
prop Hill_01_Small 85.30 44.58 3.92 0
prop Hill_01_Small 82.14 65.68 0.18 0
prop Hill_01_Small 61.61 98.17 1.30 3
prop Hill_01_Small 54.11 100.75 1.43 1
prop Hill_01_Small 35.48 99.66 0.69 3
prop Hill_01_Small 20.01 103.42 2.98 0
prop Hill_01_Small 4.22 91.22 -0.55 3
prop Hill_01_Small -4.44 81.06 0.42 0
prop Hill_01_Small -11.09 59.99 2.03 0
prop Hill_01_Small -16.50 42.97 2.89 1
prop Hill_01_Small -9.90 30.58 0.78 3
prop Hill_01_Small -8.87 14.90 3.42 0
prop Hill_01_Small 10.77 -4.88 -1.00 3
prop Hill_01_Small 21.01 -9.53 0.25 0
prop Hill_01_Small 36.39 -13.27 2.17 2
prop Hill_01_Small 56.65 -5.71 1.47 2
prop Hill_01_Small 63.70 -4.59 0.74 0
prop Hill_01_Small 82.69 14.53 0.74 3
prop Hill_01_Small 84.66 26.41 1.93 2
sign e 7.0 40.9 5.5
sign s 68.5 89.0 28.5
sign e 72.9 80.3 30.0
woods 82 16 0 -4 hills 4
)PLAN",
R"PLAN(
# 1-3, Turning Tree: once round a hollow in the woods, always with the lit fir in the middle; its foot turns, and carries him.
# Turned naughty: the logs of the wood roll by themselves.
level 603 like 203 time 1200 face 60 name Turning Tree
open
lamps 0.03
fences 0.3
look clearing
base grass
floor -1 -2 3 1 8 d7
floor -2 -1 5 1 8 d7
floor -2 0 5 1 8 d7
floor -2 1 5 1 8 d7
floor -1 2 3 1 8 d7
a -1 1
a 1 1
look forest
road 8 0 3 0 5 d7
log 8.6 0 6.8 0 10.8
line Raven_Elevator -2.5 8.8 11  2.5 8.8 11
look clearing
floor -1 12.6 3 1 9 d7
floor -3 13.6 7 1 9 d7
floor -3 14.6 7 1 9 d7
floor -3 15.6 7 1 9 d7
floor -3 16.6 7 1 9 d7
floor -1 17.6 3 1 9 d7
save 0 13.1 9
walk Hedgehog -2 15.6 9  2 15.6 9
walk Hedgehog 2 16.6 9  -2 16.6 9
foe Campfire -2 13.6 9 s
b -3 15.6
b 3 15.6
a 0 17.6
look forest
hop treeS  -0.2 19.52 10.2
hop tree  -0.2 22.16 11.6
hop treeS  -0.2 24.8 12.8
look bare
base snow
floor -1 26.14 3 1 13.4 d7
floor -1 27.14 3 1 13.4 d7
floor -1 28.14 3 1 13.4 d7
floor -1 29.14 3 1 13.4 d7
floor -1 30.14 3 1 13.4 d7
floor -1 31.14 3 1 13.4 d7
floor -1 32.14 3 1 13.4 d7
floor -1 33.14 3 1 13.4 d7
floor -1 34.14 3 1 13.4 d7
walk Rolling_Log 0 33.14 13.4  0 27.14 13.4
a 1 28.14
a -1 30.14
a 1 32.14
b -1 33.14
look clearing
floor -2 35.14 5 1 13.8 d7
floor -3 36.14 7 1 13.8 d7
floor -3 37.14 7 1 13.8 d7
floor -3 38.14 7 1 13.8 d7
floor -2 39.14 5 1 13.8 d7
save 0 35.64 13.8
walk Yeti_Little -1 38.14 13.8  2 38.14 13.8
c -2 38.14
a 0 39.14
look forest
hop ground  4.9 37.44 14.8
hop ground  7 36.84 15.8
log 16.4 9.12 37.14 12.12 37.14
line Raven_Elevator 11.12 39.64 18.8  11.12 34.64 18.8
hop treeS  14.64 37.14 17.2
floor 15.98 35.14 1 4 17.8 d7
floor 16.98 34.14 1 6 17.8 d7
floor 17.98 34.14 1 6 17.8 d7
floor 18.98 34.14 1 6 17.8 d7
floor 19.98 35.14 1 4 17.8 d7
save 15.98 38.14 17.8
walk Hedgehog 18.48 37.14 17.8  18.48 34.14 17.8
foe Snowman_Standing 16.98 34.14 17.8 w
b 18.98 39.14
b 18.98 34.14
a 19.98 37.14
look bare
jumper M 21.41 37.14 17.8
hop treeB  24.56 37.14 23.4
a 24.56 37.14
hop treeS  27.52 37.54 22.6
look clearing
floor 28.86 33.14 1 9 22 d7
floor 29.86 33.14 1 9 22 d7
floor 30.86 33.14 1 9 22 d7
floor 31.86 33.14 1 9 22 d7
floor 32.86 33.14 1 9 22 d7
save 28.86 37.14 22
walk Rolling_Log 31.86 40.14 22  31.86 33.14 22
a 30.86 41.14
a 30.86 33.14
c 32.86 33.14
look forest
hop treeS  31.36 31.22 21
hop treeS  30.36 29.08 20
road 19.4 30.86 27.74 30.86 25.74 d7
line Raven_Elevator 33.36 26.74 21.6  28.36 26.74 21.6
log 19.8 30.86 23.94 30.86 19.94
look clearing
floor 28.86 18.14 4 1 19.2 d7
floor 27.86 17.14 6 1 19.2 d7
floor 27.86 16.14 6 1 19.2 d7
floor 27.86 15.14 6 1 19.2 d7
floor 27.86 14.14 6 1 19.2 d7
floor 28.86 13.14 4 1 19.2 d7
save 31.86 18.14 19.2
walk Yeti_Little 31.86 15.04 19.2  27.86 15.04 19.2
walk Hedgehog 27.86 13.94 19.2  31.86 13.94 19.2
b 32.86 14.64
b 27.86 17.64
a 30.86 13.14
look forest
hop treeS  25.94 15.24 20.1
hop treeS  23.8 16.04 21
line Raven_Elevator 23.8 13.54 23.6  23.8 18.54 23.6
log 21.6 21.66 15.64 18.66 15.64
look bare
floor 16.86 14.64 1 3 22.1 d7
floor 15.86 14.64 1 3 22.1 d7
floor 14.86 14.64 1 3 22.1 d7
floor 13.86 14.64 1 3 22.1 d7
floor 12.86 14.64 1 3 22.1 d7
floor 11.86 14.64 1 3 22.1 d7
floor 10.86 14.64 1 3 22.1 d7
walk Rolling_Log 12.66 15.64 22.1  16.06 15.64 22.1
a 14.86 16.64
a 12.86 14.64
look clearing
floor 9.86 14.64 1 3 22.4 d7
floor 8.86 13.64 1 5 22.4 d7
floor 7.86 13.64 1 5 22.4 d7
floor 6.86 13.64 1 5 22.4 d7
floor 5.86 14.64 1 3 22.4 d7
save 9.86 15.64 22.4
walk Hedgehog 7.26 14.64 22.4  7.26 16.64 22.4
look bare
look bare
road 22 4 16 2 16 d7
a 3 16
hop ground  0.2 16 21.6
spin G -5 16 21.4
prop Fir_Tier_Giant -5.00 16.00 30.80 0
prop Fir_Tier_Giant -5.00 16.00 37.10 1
prop Fir_Tier_Big -5.00 16.00 43.10 2
prop Fir_Tier_Big -5.00 16.00 48.60 3
prop Fir_Tier_Small -5.00 16.00 52.60 0
prop Fir_Light -2.26 16.00 26.20 0
prop Fir_Light -3.98 18.45 26.71 0
prop Fir_Light -6.35 18.19 27.22 0
prop Fir_Light -7.46 16.36 27.73 0
prop Fir_Light -6.86 14.48 28.23 0
prop Fir_Light -5.20 13.68 28.74 0
prop Fir_Light -3.57 14.27 29.25 0
prop Fir_Light -2.86 15.73 29.76 0
prop Fir_Light -3.30 17.20 30.27 0
prop Fir_Light -4.55 17.94 30.78 0
prop Fir_Light -6.37 18.60 31.28 0
prop Fir_Light -7.65 17.06 31.79 0
prop Fir_Light -7.64 15.15 32.30 0
prop Fir_Light -6.46 13.74 32.81 0
prop Fir_Light -4.73 13.41 33.32 0
prop Fir_Light -3.24 14.20 33.83 0
prop Fir_Light -2.58 15.68 34.34 0
prop Fir_Light -2.96 17.18 34.84 0
prop Fir_Light -4.13 18.10 35.35 0
prop Fir_Light -5.55 18.12 35.86 0
prop Fir_Light -6.64 17.32 36.37 0
prop Fir_Light -7.02 16.08 36.88 0
prop Fir_Light -6.61 14.92 37.39 0
prop Fir_Light -5.64 14.25 37.89 0
prop Fir_Light -4.52 14.29 38.40 0
prop Fir_Light -3.35 14.67 38.91 0
prop Fir_Light -2.97 15.87 39.42 0
prop Fir_Light -3.34 17.02 39.93 0
prop Fir_Light -4.25 17.71 40.44 0
prop Fir_Light -5.34 17.75 40.95 0
prop Fir_Light -6.22 17.19 41.45 0
prop Fir_Light -6.59 16.28 41.96 0
prop Fir_Light -6.40 15.37 42.47 0
prop Fir_Light -5.77 14.77 42.98 0
prop Fir_Light -4.95 14.63 43.49 0
prop Fir_Light -4.25 14.95 44.00 0
prop Fir_Light -3.87 15.57 44.51 0
prop Fir_Light -3.90 16.25 45.01 0
prop Fir_Light -3.93 17.11 45.52 0
prop Fir_Light -4.73 17.43 46.03 0
prop Fir_Light -5.52 17.27 46.54 0
prop Fir_Light -6.06 16.74 47.05 0
prop Fir_Light -6.21 16.04 47.56 0
prop Fir_Light -5.97 15.42 48.06 0
prop Fir_Light -5.47 15.07 48.57 0
prop Fir_Light -4.90 15.04 49.08 0
prop Fir_Light -4.46 15.31 49.59 0
prop Fir_Light -4.25 15.73 50.10 0
prop Fir_Light -3.99 16.22 50.61 0
prop Fir_Light -4.32 16.67 51.12 0
prop Fir_Light -4.80 16.84 51.62 0
prop Fir_Light -5.25 16.74 52.13 0
prop Fir_Light -5.54 16.45 52.64 0
prop Fir_Light -5.61 16.09 53.15 0
prop Fir_Light -5.49 15.79 53.66 0
prop Fir_Light -5.26 15.63 54.17 0
prop Fir_Light -5.02 15.63 54.67 0
prop Fir_Light -4.87 15.74 55.18 0
prop Fir_Light -4.82 15.89 55.69 0
prop Fir_Light -4.87 16.00 56.20 0
prop Fir_Bauble_Red -2.37 16.00 27.10 0
prop Fir_Bauble_Gold -6.82 17.66 28.10 0
prop Fir_Bauble_Blue -4.80 13.71 29.10 0
prop Fir_Bauble_Red -3.70 17.70 30.10 0
prop Fir_Bauble_Gold -7.95 15.48 31.10 0
prop Fir_Bauble_Blue -2.61 14.48 32.10 0
prop Fir_Bauble_Red -5.69 18.58 33.10 0
prop Fir_Bauble_Gold -6.16 13.77 34.10 0
prop Fir_Bauble_Blue -2.79 16.80 35.10 0
prop Fir_Bauble_Red -7.02 16.84 36.10 0
prop Fir_Bauble_Gold -4.14 14.17 37.10 0
prop Fir_Bauble_Blue -4.44 17.78 38.10 0
prop Fir_Bauble_Red -6.83 14.94 39.10 0
prop Fir_Bauble_Gold -3.09 15.58 40.10 0
prop Fir_Bauble_Blue -6.03 17.47 41.10 0
prop Fir_Bauble_Red -5.21 14.38 42.10 0
prop Fir_Bauble_Gold -3.88 16.94 43.10 0
prop Fir_Bauble_Blue -6.30 16.06 44.10 0
prop Fir_Bauble_Red -4.19 15.19 45.10 0
prop Fir_Bauble_Gold -5.06 17.48 46.10 0
prop Fir_Bauble_Blue -5.85 14.99 47.10 0
prop Fir_Bauble_Red -3.86 16.15 48.10 0
prop Fir_Bauble_Gold -5.81 16.57 49.10 0
prop Fir_Bauble_Blue -4.82 15.19 50.10 0
prop Fir_Bauble_Red -4.51 16.85 51.10 0
prop Fir_Bauble_Gold -5.79 15.75 52.10 0
prop Fir_Star -5 16 59.00 0
a -2.8 16
a -7.2 16
a -5 18.2
a -5 13.8
b -3.4 17.6
b -6.6 14.4
hop treeS  -6.85 10.93 22.6
hop ground  -9.16 12.25 23.8
hop ground  -10.43 14.65 25
line Raven_Elevator -12.93 14.65 28  -7.93 14.65 28
look clearing
floor -11 17 3 3 26 d9
save 3.0 16.0 22.0
save -10 18 26
a -11 19
a -9 17
c -9 19
look bare
hop snow  -8.45 20.41 27.3
rise Rising_Trunk -5.59 21.57 27.6 30.7
rise Rising_Trunk -2.55 21.03 33.6 30.5
hop snow  -0.47 19.29 34.1
b -0.47 19.29
floor 0 16 3 3 35.1 d3
save 1 17 35.1
b 0 18
b 2 16
foe Snowman_Standing 2 18 35.1 s
jumper M 0 14.57 35.3
hop snow  -2.04 12.48 40.7
hop snow  -4.52 11.43 41.3
hop snow  -7.12 13.09 42.5
a -2.04 12.48
a -4.52 11.43
a -7.12 13.09
hop snow  -7.87 15.6 43.8
hop snow  -7.29 17.79 45.1
floor -5 18 3 3 46.3 d2
exit -4 19 46.3
b -5 18
b -3 20
a -5 20
a -3 18
fill
prop DECO_Fir_Tree 6.40 42.33 13.82 0
prop DECO_Fir_Tree 15.81 43.93 16.98 0
prop DECO_Fir_Tree_Big -8.33 6.54 20.87 3
prop DECO_Fir_Tree 38.54 39.99 19.31 2
prop DECO_Fir_Tree_Big 27.05 47.50 21.39 0
prop DECO_Fir_Tree_Big 21.29 32.08 15.14 3
prop DECO_Fir_Tree_Big -7.90 42.37 11.92 2
prop DECO_Fir_Tree 24.57 10.87 18.11 1
prop DECO_Fir_Tree 26.45 6.96 16.43 0
prop DECO_Fir_Tree 1.67 -5.59 5.85 2
prop DECO_Fir_Tree 9.39 9.70 20.69 1
prop DECO_Fir_Tree -14.43 16.67 24.67 1
prop DECO_Fir_Tree_Big -6.23 -5.38 5.47 3
prop DECO_Fir_Tree 37.56 38.39 21.31 2
prop DECO_Fir_Tree_Big 35.99 32.22 20.00 1
prop DECO_Fir_Tree 19.08 20.45 20.28 1
prop DECO_Fir_Tree -3.55 28.00 11.14 3
prop DECO_Fir_Tree 15.78 22.90 21.30 0
prop DECO_Fir_Tree_Big 30.00 7.83 18.51 1
)PLAN"
R"PLAN(
prop DECO_Fir_Tree 2.07 42.95 12.68 1
prop DECO_Fir_Tree_Big -2.99 5.51 5.03 0
prop DECO_Fir_Tree -6.79 30.67 11.84 2
prop DECO_Fir_Tree_Big 25.09 19.76 18.12 3
prop DECO_Fir_Tree 36.14 41.12 19.18 1
prop DECO_Fir_Tree 34.42 22.87 18.44 2
prop DECO_Fir_Tree -12.34 22.07 23.75 2
prop DECO_Fir_Tree_Big 27.03 24.22 17.88 1
prop DECO_Fir_Tree_Big 26.50 43.52 20.26 0
prop DECO_Fir_Tree_Big 26.30 39.63 20.70 2
prop DECO_Fir_Tree_Big 15.86 8.45 21.23 2
prop DECO_Fir_Tree 0.95 -7.42 5.95 0
prop DECO_Fir_Tree 5.52 -5.95 6.37 0
prop DECO_Fir_Tree 5.65 26.32 12.54 3
prop DECO_Fir_Tree -9.81 25.12 25.96 0
prop DECO_Fir_Tree 25.40 27.73 19.44 3
prop DECO_Fir_Tree -5.61 4.14 6.01 1
prop DECO_Fir_Tree 15.41 29.92 17.20 3
prop DECO_Fir_Tree 38.49 20.16 18.51 1
prop DECO_Fir_Tree_Big 36.07 43.33 19.36 0
prop DECO_Fir_Tree 19.14 8.67 19.96 0
prop DECO_Fir_Tree 23.27 22.73 19.54 0
prop DECO_Fir_Tree 24.77 7.71 16.30 0
prop DECO_Fir_Tree 5.61 5.71 6.73 3
prop DECO_Fir_Tree 13.07 11.98 19.80 0
prop DECO_Fir_Tree_Big 7.44 2.33 6.41 3
prop DECO_Fir_Tree 14.04 40.28 16.09 1
prop DECO_Fir_Tree_Big 36.22 19.22 16.57 2
prop DECO_Fir_Tree -5.75 -3.60 6.16 1
prop DECO_Fir_Tree -9.98 5.54 21.70 3
prop DECO_Fir_Tree_Big 23.37 12.33 19.35 1
prop DECO_Fir_Tree 4.46 29.27 12.34 0
prop DECO_Fir_Tree_Big -0.49 -8.53 6.82 3
prop DECO_Fir_Tree 16.15 20.67 19.94 3
prop DECO_Fir_Tree 8.74 41.15 15.88 2
prop DECO_Fir_Tree 22.77 19.11 18.31 3
prop DECO_Fir_Tree 20.04 27.36 15.78 2
prop DECO_Fir_Tree_Big -8.25 27.63 26.73 2
prop DECO_Fir_Tree -3.09 42.92 11.41 3
prop DECO_Fir_Tree 38.28 44.57 20.53 3
prop DECO_Fir_Tree 12.04 19.80 21.39 2
prop DECO_Fir_Tree 7.24 -1.01 5.28 2
prop DECO_Fir_Tree 31.31 10.06 16.24 2
prop DECO_Fir_Tree 37.27 14.29 16.60 0
prop DECO_Fir_Tree_Big 36.49 25.70 18.46 0
prop DECO_Fir_Tree -11.49 26.32 25.18 1
prop DECO_Fir_Tree 7.57 30.28 11.23 3
prop DECO_Fir_Tree_Big -3.03 -5.75 5.44 2
prop DECO_Fir_Tree 20.92 41.79 16.76 2
prop DECO_Fir_Tree_Big 35.70 38.04 20.43 3
prop DECO_Fir_Tree_Big 36.80 23.89 18.32 3
prop DECO_Fir_Tree 7.36 4.51 6.90 3
prop DECO_Fir_Tree 13.42 33.70 16.73 1
prop DECO_Fir_Tree 33.46 9.78 18.55 3
prop DECO_Fir_Tree 9.38 6.77 20.85 2
prop DECO_Fir_Tree -13.04 7.19 21.65 3
prop DECO_Fir_Tree 27.82 9.33 17.87 0
prop DECO_Fir_Tree 11.32 10.77 20.98 1
prop DECO_Fir_Tree 38.91 34.29 19.12 0
prop DECO_Fir_Tree 5.38 -1.47 6.75 2
prop DECO_Fir_Tree_Big -7.61 32.96 11.02 2
prop DECO_Fir_Tree_Big 20.77 43.73 16.07 1
prop DECO_Fir_Tree 25.73 31.01 20.63 2
prop DECO_Fir_Tree -9.50 38.69 11.83 1
prop DECO_Fir_Tree 24.37 24.44 18.50 1
prop DECO_Fir_Tree 15.90 11.43 20.06 1
prop DECO_Fir_Tree_Big 11.22 43.31 14.36 2
prop DECO_Fir_Tree_Big 14.80 42.44 16.91 2
prop DECO_Fir_Tree 29.52 44.51 20.58 3
prop DECO_Fir_Tree_Big 25.23 45.02 19.44 2
prop DECO_Fir_Tree_Big -17.01 17.98 25.43 0
prop DECO_Fir_Tree 31.88 47.82 19.65 1
prop DECO_Fir_Tree 26.47 11.43 16.58 3
prop DECO_Fir_Tree_Big -6.30 -0.75 5.12 3
prop DECO_Fir_Tree -7.44 4.92 21.11 3
prop DECO_Fir_Tree 10.50 21.23 21.68 2
prop DECO_Fir_Tree -14.70 11.14 22.69 0
prop DECO_Fir_Tree_Big 18.74 30.88 15.44 3
prop DECO_Fir_Tree_Big -7.53 38.73 11.19 2
prop DECO_Fir_Tree 19.06 45.14 16.85 1
prop DECO_Fir_Tree 29.58 46.58 19.64 3
prop DECO_Fir_Tree 7.26 24.02 21.26 3
prop DECO_Fir_Tree_Big -7.12 36.32 10.91 1
prop DECO_Fir_Tree 27.66 45.53 20.46 1
prop DECO_Fir_Tree_Big 37.04 28.10 17.78 2
prop DECO_Fir_Tree 18.98 23.18 20.09 2
prop DECO_Fir_Tree 7.43 32.69 15.25 1
prop DECO_Fir_Tree -3.71 31.83 10.56 1
prop DECO_Fir_Tree -0.41 -6.16 5.96 1
prop DECO_Fir_Tree 37.14 17.29 16.21 0
prop DECO_Fir_Tree_Big 12.69 9.50 20.71 1
prop DECO_Fir_Tree_Big 4.32 8.38 4.43 3
prop DECO_Fir_Tree_Big 36.91 42.52 20.45 1
prop DECO_Fir_Tree_Big 19.52 9.22 19.61 3
prop DECO_Fir_Tree_Big 6.31 27.70 8.51 3
prop DECO_Fir_Tree_Big -5.20 44.87 12.27 1
prop DECO_Fir_Tree_Big 15.69 7.39 20.40 0
prop DECO_Fir_Tree_Big 22.34 30.25 15.19 0
prop DECO_Fir_Tree_Big 3.99 44.79 8.91 1
prop DECO_Fir_Tree_Big 7.98 32.44 13.05 1
prop DECO_Fir_Tree_Big 22.89 19.91 16.56 2
prop DECO_Fir_Tree_Big 27.04 46.57 17.67 2
prop DECO_Fir_Tree_Big 23.46 28.04 17.79 3
prop DECO_Fir_Tree_Big 25.65 21.11 16.20 3
prop DECO_Fir_Tree_Big 18.51 43.94 15.96 1
prop DECO_Fir_Tree_Big 34.88 46.65 20.46 1
prop DECO_Fir_Tree_Big 7.76 24.00 20.51 0
prop DECO_Fir_Tree_Big 20.64 21.39 20.43 2
prop DECO_Fir_Tree_Big 38.22 23.60 15.96 0
prop DECO_Fir_Tree_Big -15.88 8.44 21.57 3
prop DECO_Fir_Tree_Big -8.15 -1.81 6.08 3
prop DECO_Fir_Tree_Giant -7.45 -6.96 4.87 2
prop DECO_Fir_Tree_Giant -6.47 27.06 12.01 2
prop DECO_Fir_Tree_Giant -19.14 27.06 25.69 1
prop DECO_Fir_Tree_Giant 28.63 1.61 14.37 1
prop DECO_Fir_Tree_Giant -10.49 35.24 13.11 1
prop DECO_Fir_Tree_Giant -11.06 41.01 12.11 1
prop DECO_Fir_Tree_Giant 39.01 29.76 20.48 2
prop DECO_Fir_Tree_Giant 11.56 -0.85 5.89 1
prop DECO_Fir_Tree_Giant -17.03 30.41 24.75 3
prop DECO_Fir_Tree_Giant 17.28 28.06 17.72 2
prop DECO_Fir_Tree_Giant 15.81 3.15 21.27 0
prop DECO_Fir_Tree_Giant 25.46 22.81 18.00 3
prop DECO_Fir_Tree_Giant 24.62 49.43 18.69 2
prop DECO_Fir_Tree_Giant -11.67 6.03 23.47 2
prop DECO_Fir_Tree_Giant 25.14 1.95 15.93 0
prop DECO_Fir_Tree_Giant -3.69 -10.21 5.12 2
prop DECO_Fir_Tree_Giant 37.93 22.60 16.72 1
prop DECO_Fir_Tree_Giant 40.97 39.40 19.25 0
prop DECO_Fir_Tree_Giant -12.86 0.77 6.86 1
prop DECO_Fir_Tree_Giant 13.16 7.61 19.30 2
prop DECO_Fir_Tree_Giant 11.44 26.70 16.52 3
prop DECO_Fir_Tree_Giant -16.79 10.41 23.32 1
prop DECO_Fir_Tree_Giant 21.57 23.12 20.06 0
prop DECO_Fir_Tree_Giant 21.10 8.49 20.01 3
prop DECO_Fir_Tree_Giant 30.04 47.83 17.98 3
prop DECO_Fir_Tree_Giant -13.40 -3.74 4.33 1
prop DECO_Fir_Tree_Giant -10.51 -1.94 7.94 3
prop DECO_Fir_Tree_Giant 37.41 45.61 19.92 2
prop DECO_Fir_Tree_Giant -11.86 27.96 25.54 1
prop DECO_Fir_Tree_Giant 9.33 23.20 19.58 3
prop DECO_Fir_Tree_Giant 14.41 -3.12 4.73 2
prop DECO_Fir_Tree_Giant -17.81 6.16 19.53 0
prop DECO_Fir_Tree_Giant 8.94 42.56 14.40 1
prop DECO_Fir_Tree_Giant 35.42 4.36 17.87 3
prop DECO_Fir_Tree_Giant 8.25 48.02 10.86 0
prop DECO_Fir_Tree_Giant 25.35 5.74 15.00 3
prop DECO_Fir_Tree_Giant 1.57 44.74 13.27 3
prop DECO_Fir_Tree_Giant 32.38 2.73 18.25 2
prop DECO_Fir_Tree_Giant 39.14 18.10 17.88 3
prop DECO_Fir_Tree_Giant 18.32 44.93 15.32 2
prop DECO_Fir_Tree_Giant 9.23 4.93 7.70 0
prop DECO_Fir_Tree_Giant 32.12 7.26 14.41 2
prop DECO_Fir_Tree_Giant 9.75 -10.62 5.37 0
prop DECO_Fir_Tree_Giant 6.50 29.62 12.30 0
prop Hill_01_Large 50.20 18.50 9.22 3
prop Hill_01_Large 47.83 25.70 6.76 1
prop Hill_01_Large 45.40 33.87 9.76 0
prop Hill_01_Large 30.98 53.79 9.94 2
prop Hill_01_Large 21.58 58.75 9.17 3
prop Hill_01_Large 16.28 59.41 5.43 1
prop Hill_01_Large 8.57 58.12 7.06 1
prop Hill_01_Large -1.15 56.69 7.05 0
prop Hill_01_Large -10.60 53.89 6.51 0
prop Hill_01_Large -14.61 48.04 6.89 1
prop Hill_01_Large -22.88 41.75 6.14 1
prop Hill_01_Large -23.59 34.73 8.23 3
prop Hill_01_Large -27.48 25.71 5.69 1
prop Hill_01_Large -27.27 19.37 5.70 1
prop Hill_01_Large -26.73 10.14 9.85 3
prop Hill_01_Large -24.78 3.86 6.96 1
prop Hill_01_Large -21.06 -4.34 8.15 2
prop Hill_01_Large -13.28 -10.77 6.57 3
prop Hill_01_Large -5.85 -13.08 4.46 2
prop Hill_01_Large -1.04 -17.36 6.48 2
prop Hill_01_Large 8.33 -20.67 5.03 2
prop Hill_01_Large 16.44 -17.52 8.71 3
prop Hill_01_Large 22.43 -18.47 7.66 3
prop Hill_01_Large 30.21 -13.38 8.01 0
prop Hill_01_Large 36.68 -7.07 7.95 1
prop Hill_01_Large 42.62 -1.43 9.52 1
prop Hill_01_Large 47.90 5.00 5.13 3
prop Hill_01_Large 48.49 9.56 9.99 2
prop Hill_01_Small 45.37 21.91 7.52 2
prop Hill_01_Small 42.01 30.09 7.78 2
prop Hill_01_Small 24.80 52.22 4.55 1
prop Hill_01_Small 15.15 54.96 4.14 0
prop Hill_01_Small 3.34 55.44 5.62 0
prop Hill_01_Small -8.63 50.08 4.39 2
prop Hill_01_Small -15.77 42.21 7.46 3
prop Hill_01_Small -22.40 34.42 3.15 2
prop Hill_01_Small -23.43 24.62 3.63 0
prop Hill_01_Small -25.29 14.95 4.39 1
prop Hill_01_Small -19.36 3.26 5.46 3
prop Hill_01_Small -14.38 -1.37 7.05 0
prop Hill_01_Small -5.84 -10.35 7.00 3
prop Hill_01_Small 0.81 -16.32 6.63 2
prop Hill_01_Small 14.72 -13.79 5.97 1
prop Hill_01_Small 23.50 -11.62 5.34 2
prop Hill_01_Small 34.19 -5.21 3.68 0
prop Hill_01_Small 38.65 0.84 6.81 1
prop Hill_01_Small 42.91 11.97 6.06 1
sign s 27.9 37.5 22.6
sign n -10.3 17.0 26.0
sign w -2.0 12.1 40.7
woods 83 16 0 -4 hills 4
)PLAN",
R"PLAN(
# 1-4, Beacon Hill: a round hill in four steps, each walked half round, with the old watchtower on top and the fire on the tower.
# Turned naughty: logs come rolling round the hill.
level 604 like 204 time 1320 face 32 name Beacon Hill
open
lamps 0.03
fences 0.12
look clearing
base snow
floor -1 -2 3 1 6 d7
floor -2 -1 5 1 6 d7
floor -2 0 5 1 6 d7
floor -2 1 5 1 6 d7
floor -1 2 3 1 6 d7
a -1 1
a 1 1
look forest
road 6 0 3 0 4 d7
hop ground  -0.4 5.9 6.8
hop ground  0.4 8 7.6
road 8 0 9.32 0 10.32 d7
road 8 1 10.32 2 10.32 d7
log 8.6 3.8 10.32 6.8 10.32
line Raven_Elevator 5.8 12.82 11  5.8 7.82 11
look clearing
floor 9 9 1 3 8.9 d7
floor 10 8 1 5 8.9 d7
floor 11 8 1 5 8.9 d7
floor 12 8 1 5 8.9 d7
floor 13 9 1 3 8.9 d7
save 9 10 8.9
walk Hedgehog 11.6 11 8.9  11.6 9 8.9
look bare
hop ground  14.9 10.4 9.8
hop ground  17 9.6 10.7
line Raven_Elevator 17 12.1 13.3  17 7.1 13.3
road 10.9 18.32 10 20.32 10 d7
look clearing
floor 22 8 1 5 11.3 d7
floor 23 7 1 7 11.3 d7
floor 24 7 1 7 11.3 d7
floor 25 7 1 7 11.3 d7
floor 26 8 1 5 11.3 d7
save 22 10 11.3
walk Yeti_Little 24.6 12 11.3  24.6 8 11.3
b 24 13
b 24 7
a 26 10
road 11.3 24 14 d7
hop ground  23.7 15.8 12
hop ground  24.3 17.8 12.7
look bare
floor 22 20 5 1 13.1 d6
floor 20 21 10 1 13.1 d6
floor 21 22 11 1 13.1 d6
floor 15 23 1 1 13.1 d6
floor 21 23 2 1 13.1 d6
floor 26 23 8 1 13.1 d6
floor 14 24 3 1 13.1 d6
floor 30 24 5 1 13.1 d6
floor 13 25 4 1 13.1 d6
floor 31 25 5 1 13.1 d6
floor 12 26 4 1 13.1 d6
floor 33 26 4 1 13.1 d6
floor 12 27 3 1 13.1 d6
floor 34 27 3 1 13.1 d6
floor 11 28 4 1 13.1 d6
floor 34 28 4 1 13.1 d6
floor 11 29 3 1 13.1 d6
floor 35 29 3 1 13.1 d6
floor 10 30 3 1 13.1 d6
floor 36 30 3 1 13.1 d6
floor 10 31 3 1 13.1 d6
floor 36 31 3 1 13.1 d6
floor 10 32 3 1 13.1 d6
floor 36 32 3 1 13.1 d6
floor 9 33 4 1 13.1 d6
floor 36 33 4 1 13.1 d6
floor 9 34 3 1 13.1 d6
floor 37 34 3 1 13.1 d6
floor 9 35 3 1 13.1 d6
floor 37 35 3 1 13.1 d6
floor 9 36 3 1 13.1 d6
floor 37 36 3 1 13.1 d6
floor 9 37 4 1 13.1 d6
floor 36 37 4 1 13.1 d6
floor 10 38 3 1 13.1 d6
floor 36 38 3 1 13.1 d6
floor 10 39 3 1 13.1 d6
floor 36 39 3 1 13.1 d6
floor 10 40 3 1 13.1 d6
floor 36 40 3 1 13.1 d6
floor 11 41 3 1 13.1 d6
floor 35 41 3 1 13.1 d6
floor 11 42 4 1 13.1 d6
floor 34 42 4 1 13.1 d6
floor 12 43 3 1 13.1 d6
floor 34 43 3 1 13.1 d6
floor 12 44 4 1 13.1 d6
floor 33 44 4 1 13.1 d6
floor 13 45 5 1 13.1 d6
floor 31 45 5 1 13.1 d6
floor 14 46 3 1 13.1 d6
floor 30 46 5 1 13.1 d6
floor 15 47 2 1 13.1 d6
floor 21 47 2 1 13.1 d6
floor 26 47 8 1 13.1 d6
floor 21 48 3 1 13.1 d6
floor 28 48 4 1 13.1 d6
floor 20 49 10 1 13.1 d6
floor 22 50 5 1 13.1 d6
floor 22 23 5 1 18.5 d6
floor 19 24 9 1 18.5 d6
floor 18 25 6 1 18.5 d6
floor 25 25 2 1 18.5 d6
floor 16 26 7 1 18.5 d6
floor 26 26 1 1 18.5 d6
floor 31 26 2 1 18.5 d6
floor 15 27 5 1 18.5 d6
floor 30 27 4 1 18.5 d6
floor 15 28 4 1 18.5 d6
floor 30 28 4 1 18.5 d6
floor 14 29 4 1 18.5 d6
floor 31 29 4 1 18.5 d6
floor 13 30 4 1 18.5 d6
floor 32 30 4 1 18.5 d6
floor 13 31 3 1 18.5 d6
floor 33 31 3 1 18.5 d6
floor 13 32 3 1 18.5 d6
floor 33 32 3 1 18.5 d6
floor 12 33 4 1 18.5 d6
floor 33 33 4 1 18.5 d6
floor 12 34 3 1 18.5 d6
floor 34 34 3 1 18.5 d6
floor 12 35 3 1 18.5 d6
floor 34 35 3 1 18.5 d6
floor 12 36 3 1 18.5 d6
floor 34 36 3 1 18.5 d6
floor 12 37 4 1 18.5 d6
floor 33 37 4 1 18.5 d6
floor 13 38 3 1 18.5 d6
floor 33 38 3 1 18.5 d6
floor 13 39 3 1 18.5 d6
floor 33 39 3 1 18.5 d6
floor 13 40 4 1 18.5 d6
floor 32 40 4 1 18.5 d6
floor 14 41 4 1 18.5 d6
floor 31 41 4 1 18.5 d6
floor 15 42 4 1 18.5 d6
floor 30 42 4 1 18.5 d6
floor 15 43 5 1 18.5 d6
floor 29 43 5 1 18.5 d6
floor 16 44 7 1 18.5 d6
floor 30 44 3 1 18.5 d6
floor 18 45 8 1 18.5 d6
floor 30 45 1 1 18.5 d6
floor 19 46 7 1 18.5 d6
floor 22 47 4 1 18.5 d6
floor 23 26 3 1 23.9 d6
floor 23 27 6 1 23.9 d6
floor 23 28 7 1 23.9 d6
floor 18 29 1 1 23.9 d6
floor 26 29 5 1 23.9 d6
floor 17 30 3 1 23.9 d6
floor 28 30 4 1 23.9 d6
floor 16 31 4 1 23.9 d6
floor 29 31 4 1 23.9 d6
floor 16 32 3 1 23.9 d6
floor 30 32 3 1 23.9 d6
floor 16 33 3 1 23.9 d6
floor 30 33 3 1 23.9 d6
floor 15 34 3 1 23.9 d6
floor 31 34 3 1 23.9 d6
floor 15 35 3 1 23.9 d6
floor 31 35 3 1 23.9 d6
floor 15 36 3 1 23.9 d6
floor 31 36 3 1 23.9 d6
floor 16 37 3 1 23.9 d6
floor 30 37 3 1 23.9 d6
floor 16 38 3 1 23.9 d6
floor 30 38 3 1 23.9 d6
floor 16 39 4 1 23.9 d6
floor 29 39 4 1 23.9 d6
floor 17 40 2 1 23.9 d6
floor 28 40 4 1 23.9 d6
floor 26 41 5 1 23.9 d6
floor 22 42 8 1 23.9 d6
floor 22 43 7 1 23.9 d6
floor 23 44 3 1 23.9 d6
floor 23 29 3 1 29.3 d6
floor 21 30 7 1 29.3 d6
floor 20 31 9 1 29.3 d6
floor 19 32 5 1 29.3 d6
floor 25 32 5 1 29.3 d6
floor 19 33 3 1 29.3 d6
floor 27 33 3 1 29.3 d6
floor 18 34 4 1 29.3 d6
floor 27 34 4 1 29.3 d6
floor 18 35 3 1 29.3 d6
floor 28 35 3 1 29.3 d6
floor 18 36 4 1 29.3 d6
floor 27 36 4 1 29.3 d6
floor 19 37 3 1 29.3 d6
floor 27 37 3 1 29.3 d6
floor 19 38 5 1 29.3 d6
floor 25 38 5 1 29.3 d6
floor 20 39 9 1 29.3 d6
floor 21 40 7 1 29.3 d6
floor 23 41 3 1 29.3 d6
save 24 21 13.1
prop Gift_Deco_Red 14.55 24.13 17 1
prop Gift_Deco_Blue 15.57 25.3 17 3
save 37 37 13.1
prop Gift_Deco_Red 14.94 46.19 17 0
prop Gift_Deco_Blue 15.91 44.99 17 1
prop DECO_Fir_Tree_Big 12.73 43.8 13.1 0
prop DECO_Fir_Tree 11.14 40.46 13.1 0
prop DECO_Fir_Tree_Big 10.4 36.91 13.1 0
prop DECO_Fir_Tree 9.92 33.02 13.1 0
prop DECO_Fir_Tree 11.01 29.48 13.1 0
prop DECO_Fir_Tree 13.72 26.97 13.1 0
walk Rolling_Log 30.67 22.46 13.1  32.08 23.32 13.1  33.38 24.34 13.1  34.55 25.5 13.1  35.58 26.79 13.1  36.46 28.19 13.1  37.17 29.68 13.1
walk Rolling_Log 36.5 39.55 13.1  35.92 40.9 13.1  35.2 42.18 13.1  34.34 43.37 13.1  33.35 44.46 13.1  32.25 45.43 13.1  31.05 46.28 13.1
walk Hedgehog 34.09 27.12 13.1  34.4 27.54 13.1  34.69 27.97 13.1  34.97 28.41 13.1  35.23 28.86 13.1  35.47 29.32 13.1  35.69 29.79 13.1
walk Hedgehog 30.8 46.78 13.1  30.42 46.99 13.1  30.03 47.19 13.1  29.64 47.38 13.1  29.24 47.55 13.1  28.84 47.71 13.1  28.43 47.86 13.1
foe Snowman_Standing 33.34 28.46 18.5 e
foe Snowman_Standing 32.73 42.33 18.5 e
a @13.1 28 22  32 24  34 26  37 30  37 39  35 43  33 45  30 47  28 48
b @13.1 30 23  36 28  37 37  36 41  31 47  22 48
c @13.1 22 48
floor 27 48 1 1 14.2 d7.1
floor 26 48 1 1 15.3 d8.2
floor 25 48 1 1 16.4 d9.3
floor 24 48 1 1 17.5 d10.4
save 23 46 18.5
prop Gift_Deco_Red 30.86 44.1 22.4 2
prop Gift_Deco_Blue 29.93 42.87 22.4 0
save 13 35 18.5
prop Gift_Deco_Red 31.77 26.66 22.4 1
prop Gift_Deco_Blue 30.72 27.8 22.4 1
prop DECO_Fir_Tree_Big 32.28 41.95 18.5 0
prop DECO_Fir_Tree 33.51 39.64 18.5 0
prop DECO_Fir_Tree_Big 34.21 37.17 18.5 0
prop DECO_Fir_Tree_Big 34.53 34.63 18.5 0
prop DECO_Fir_Tree 34.66 31.94 18.5 0
prop DECO_Fir_Tree_Big 32.89 29.87 18.5 0
walk PolarBear 20.03 44.83 18.5  18.75 44.21 18.5  17.57 43.43 18.5  16.5 42.5 18.5  15.57 41.43 18.5  14.79 40.25 18.5  14.17 38.97 18.5
walk PolarBear 14.39 30.52 18.5  14.9 29.57 18.5  15.5 28.67 18.5  16.18 27.84 18.5  16.95 27.08 18.5  17.79 26.41 18.5  18.7 25.82 18.5
walk Yeti_Little 20.25 25.73 18.5  20.63 25.58 18.5  21.02 25.45 18.5  21.41 25.34 18.5  21.81 25.24 18.5  22.21 25.16 18.5  22.61 25.1 18.5
foe Campfire 15.6 39.85 18.5 s
foe Campfire 14.66 28.46 18.5 s
foe Snowman_Standing 16.88 39.45 23.9 w
foe Snowman_Standing 17.12 30.18 23.9 w
a @18.5 21 45  19 44  17 42  14 38  14 32  15 30  19 26
)PLAN"
R"PLAN(
b @18.5 17 43  15 40  14 36  17 27  21 25
c @18.5 26 25
jumper M 24 25 18.7
save 25 27 23.9
prop Gift_Deco_Red 17.57 29.6 27.8 1
prop Gift_Deco_Blue 18.75 30.6 27.8 2
save 32 35 23.9
prop Gift_Deco_Red 17.29 40.06 27.8 0
prop Gift_Deco_Blue 18.53 39.12 27.8 0
prop DECO_Fir_Tree_Big 17.1 37.51 23.9 0
prop DECO_Fir_Tree_Big 16.65 35 23.9 0
prop DECO_Fir_Tree 16.89 32.41 23.9 0
walk Wintertroll 27.8 28.42 23.9  28.45 28.84 23.9  29.05 29.32 23.9  29.6 29.87 23.9  30.1 30.46 23.9  30.53 31.1 23.9  30.89 31.79 23.9
walk Wintertroll 30.58 38.8 23.9  30.17 39.43 23.9  29.71 40.02 23.9  29.18 40.56 23.9  28.61 41.04 23.9  27.99 41.47 23.9  27.33 41.83 23.9
walk Wintertroll 26.98 41.11 23.9  27.57 40.79 23.9  28.12 40.41 23.9  28.64 39.97 23.9  29.11 39.49 23.9  29.52 38.96 23.9  29.89 38.4 23.9
rise Rising_Plank 24 42.3 24.7 27.5
a @23.9 27 28  29 29  30 31  31 37  30 40  26 42
b @23.9 28 28  31 33  31 39  28 41
c @23.9 23 43
save 24 40 29.3
save 22.0 32.0 36.5
a @29.3 27 38  29 35  27 32  21 38  19 35  21 32
b @29.3 24 30
c @29.3 26 31
walk PolarBear 27.98 37.3 29.3  28.32 36.57 29.3  28.53 35.8 29.3  28.6 35 29.3  28.53 34.2 29.3  28.32 33.43 29.3  27.98 32.7 29.3
walk PolarBear 20.02 37.3 29.3  19.68 36.57 29.3  19.47 35.8 29.3  19.4 35 29.3  19.47 34.2 29.3  19.68 33.43 29.3  20.02 32.7 29.3
base stone
look bare
floor 22 33 5 5 44.7 d15
ring 22 33 5 5 stone 15 5 2 30.9 1.4 d2
ring 22 33 5 5 stone 25 6 2 37.7 1.2 d2
line Raven_Elevator 21.5 31.4 38.8  26.5 31.4 38.8
look bare
prop Beacon 24.00 36.20 44.70 0
exit 24 34 44.7
b 22 33
b 26 33
a 22 36
a 26 36
wall n 22 37 5 44.7
wall w 22 33 5 44.7
wall e 26 33 5 44.7
fill
prop House_Deco_05 37.02 51.99 6.04 3
prop House_Deco_04 27.71 3.00 4.39 0
prop House_Deco_03 2.57 -8.67 -0.41 2
prop House_Deco_01 14.19 18.91 7.60 0
prop House_Deco_04 34.58 13.58 6.53 0
prop House_Deco_05 18.89 3.28 4.65 0
prop House_Deco_03 46.04 37.24 7.19 1
prop House_Deco_05 41.09 50.36 6.51 2
prop House_Deco_03 -3.83 16.62 0.77 2
prop House_Deco_04 31.19 57.40 7.15 1
prop House_Deco_01 3.41 39.91 6.85 3
prop House_Deco_02 7.02 -7.02 -1.00 0
prop DECO_Fir_Tree 41.01 47.24 10.65 1
prop DECO_Fir_Tree_Big 28.72 13.77 6.81 0
prop DECO_Fir_Tree_Big 4.14 29.65 8.92 0
prop DECO_Fir_Tree_Big 4.95 0.40 4.71 3
prop DECO_Fir_Tree 6.64 25.32 10.19 3
prop DECO_Fir_Tree 5.27 -1.79 3.19 3
prop DECO_Fir_Tree 10.44 2.26 3.98 3
prop DECO_Fir_Tree_Big 1.53 37.13 11.28 3
prop DECO_Fir_Tree -3.93 -6.18 3.45 2
prop DECO_Fir_Tree -1.40 16.06 5.49 1
prop DECO_Fir_Tree 6.50 35.35 8.31 0
prop DECO_Fir_Tree_Big 42.07 33.60 11.21 2
prop DECO_Fir_Tree 6.46 -4.16 2.89 1
prop DECO_Fir_Tree 32.70 15.28 9.84 3
prop DECO_Fir_Tree -7.14 11.81 4.00 0
prop DECO_Fir_Tree_Big 42.85 48.09 11.52 3
prop DECO_Fir_Tree_Big -8.85 4.08 1.42 0
prop DECO_Fir_Tree_Big 2.03 -4.98 3.82 1
prop DECO_Fir_Tree 10.19 22.90 9.81 1
prop DECO_Fir_Tree 38.58 19.33 10.77 0
prop DECO_Fir_Tree 28.85 7.21 8.20 2
prop DECO_Fir_Tree 5.07 46.36 11.46 2
prop DECO_Fir_Tree 40.99 41.49 10.70 3
prop DECO_Fir_Tree -5.10 6.98 4.20 1
prop DECO_Fir_Tree_Big 43.63 29.96 11.90 1
prop DECO_Fir_Tree 33.06 5.67 8.19 0
prop DECO_Fir_Tree 20.79 55.78 8.15 0
prop DECO_Fir_Tree_Big -5.64 -5.18 1.60 0
prop DECO_Fir_Tree 18.16 17.92 11.49 3
prop DECO_Fir_Tree 16.34 50.65 10.74 2
prop DECO_Fir_Tree 31.13 5.46 7.74 1
prop DECO_Fir_Tree_Big 11.40 49.35 9.26 1
prop DECO_Fir_Tree 21.74 -0.88 9.29 0
prop DECO_Fir_Tree_Big 39.40 22.62 9.60 3
prop DECO_Fir_Tree 13.06 3.03 4.51 1
prop DECO_Fir_Tree 6.27 27.65 8.24 2
prop DECO_Fir_Tree 31.87 53.94 11.27 0
prop DECO_Fir_Tree 6.06 6.17 4.61 0
prop DECO_Fir_Tree 8.70 1.14 3.86 1
prop DECO_Fir_Tree_Big 35.00 21.67 11.36 1
prop DECO_Fir_Tree 3.85 16.85 5.55 2
prop DECO_Fir_Tree 45.32 28.11 9.76 2
prop DECO_Fir_Tree_Big 33.39 50.08 10.30 2
prop DECO_Fir_Tree 7.90 21.45 11.56 3
prop DECO_Fir_Tree 19.39 52.81 8.53 2
prop DECO_Fir_Tree_Big 14.24 15.41 7.37 2
prop DECO_Fir_Tree 43.29 41.32 8.44 0
prop DECO_Fir_Tree 43.40 27.96 10.78 3
prop DECO_Fir_Tree 6.36 2.37 4.11 2
prop DECO_Fir_Tree 42.74 24.55 9.18 3
prop DECO_Fir_Tree -0.08 18.19 5.50 0
prop DECO_Fir_Tree 6.35 42.53 8.80 1
prop DECO_Fir_Tree 16.12 3.12 6.55 1
prop DECO_Fir_Tree 22.27 53.24 10.99 2
prop DECO_Fir_Tree_Big 17.65 1.26 8.11 1
prop DECO_Fir_Tree_Big 8.24 -1.47 4.67 3
prop DECO_Fir_Tree_Big -3.66 12.32 3.45 2
prop DECO_Fir_Tree 38.56 46.57 10.19 2
prop DECO_Fir_Tree 28.52 17.32 10.76 2
prop DECO_Fir_Tree 3.77 -6.64 1.98 2
prop DECO_Fir_Tree 9.17 14.53 5.48 2
prop DECO_Fir_Tree 30.04 52.36 10.85 0
prop DECO_Fir_Tree 23.39 0.29 7.48 2
prop DECO_Fir_Tree 46.21 33.44 11.22 3
prop DECO_Fir_Tree 16.03 16.73 8.14 2
prop DECO_Fir_Tree 12.91 0.21 5.13 2
prop DECO_Fir_Tree_Big 37.70 23.51 9.54 0
prop DECO_Fir_Tree 8.50 49.29 9.86 1
prop DECO_Fir_Tree_Big 7.25 46.10 8.37 1
prop DECO_Fir_Tree_Big 6.66 23.02 10.39 3
prop DECO_Fir_Tree 25.73 57.75 9.71 2
prop DECO_Fir_Tree -6.46 -1.71 4.47 3
prop DECO_Fir_Tree_Big 32.57 10.56 8.95 1
prop DECO_Fir_Tree_Big 32.09 17.68 8.88 3
prop DECO_Fir_Tree 8.90 17.23 6.31 0
prop DECO_Fir_Tree_Big 9.52 52.10 8.49 0
prop DECO_Fir_Tree_Big 41.53 21.19 10.47 1
prop DECO_Fir_Tree 42.50 36.16 11.70 0
prop DECO_Fir_Tree_Big -1.98 -4.77 2.59 3
prop DECO_Fir_Tree 24.56 54.59 9.04 3
prop Hill_01_Large 54.93 22.55 2.77 2
prop Hill_01_Large 55.07 33.75 4.95 3
prop Hill_01_Large 50.94 40.24 6.57 2
prop Hill_01_Large 45.20 51.36 0.89 1
prop Hill_01_Large 40.37 55.80 2.23 1
prop Hill_01_Large 36.53 62.00 5.24 2
prop Hill_01_Large 28.37 64.51 0.85 2
prop Hill_01_Large 18.35 64.66 4.54 3
prop Hill_01_Large 8.41 65.66 0.65 1
prop Hill_01_Large 3.20 62.42 2.78 0
prop Hill_01_Large -3.69 56.16 2.73 3
prop Hill_01_Large -10.48 48.63 2.98 0
prop Hill_01_Large -14.26 41.76 6.44 2
prop Hill_01_Large -16.86 35.94 2.79 2
prop Hill_01_Large -18.50 22.49 1.18 3
prop Hill_01_Large -15.68 13.12 2.39 3
prop Hill_01_Large -15.82 6.28 2.39 3
prop Hill_01_Large 0.23 -14.59 4.14 1
prop Hill_01_Large 8.95 -14.90 2.25 2
prop Hill_01_Large 17.56 -17.73 3.60 3
prop Hill_01_Large 27.87 -14.21 6.34 1
prop Hill_01_Large 34.90 -11.47 4.69 2
prop Hill_01_Large 41.11 -8.74 2.24 0
prop Hill_01_Large 47.59 -1.36 3.30 0
prop Hill_01_Large 50.76 6.69 3.77 2
prop Hill_01_Large 54.29 16.51 5.68 2
prop Hill_01_Small 50.96 24.14 1.81 1
prop Hill_01_Small 49.15 33.39 2.10 1
prop Hill_01_Small 42.92 46.87 2.87 3
prop Hill_01_Small 37.18 53.75 -0.80 3
prop Hill_01_Small 28.33 59.82 1.06 3
prop Hill_01_Small 20.63 59.28 2.39 0
prop Hill_01_Small 9.95 59.90 0.70 1
prop Hill_01_Small 1.02 53.87 3.71 2
prop Hill_01_Small -7.30 42.33 1.92 3
prop Hill_01_Small -9.73 35.12 1.00 1
prop Hill_01_Small -12.63 21.81 -0.87 0
prop Hill_01_Small -13.87 13.55 0.21 3
prop Hill_01_Small 7.09 -9.51 -0.24 2
prop Hill_01_Small 19.37 -14.08 2.50 3
prop Hill_01_Small 29.92 -10.41 2.19 2
prop Hill_01_Small 36.79 -3.76 0.77 3
prop Hill_01_Small 46.19 2.55 -0.71 1
prop Hill_01_Small 47.48 12.24 2.29 2
sign e 2.0 10.7 8.0
sign n 20.0 10.0 10.9
sign n 21.7 26.0 18.5
sign n 30.7 35.0 23.9
woods 84 16 0 -4 hills 4
)PLAN",
