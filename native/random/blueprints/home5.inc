// The Long Way Home, chapter 5, "Christmas Morning": through pictures of the way here, up to see the sun rise, over the last valley, and home.
// Written by a generator that walks the way (kept with the pictures of the levels, not in this repository): the numbers are its own.
R"PLAN(
# 5-1, Memory Lane: through six golden frames, and behind each a place he knows. In every picture something is wrong.
level 601 like 101 time 1260 face 20 name Memory Lane
open
lamps 0.05
fences 0.15
look clearing
base snow
floor -1 -2 3 1 10 d9
floor -2 -1 5 1 10 d9
floor -2 0 5 1 10 d9
floor -2 1 5 1 10 d9
floor -1 2 3 1 10 d9
a -1 1
a 1 1
road 10 0 3 0 5 d9
prop Picture_Frame 0 4 10 0
a 0 5
look roofs
base stone
plat 10.6 0 6.9 4
roof house 0 8.15 10.6 0 bare
hop pillar d9 -0.5 11.45 11.8
hop pillar d9 0.5 13.15 13
floor -2 14.27 5 1 13.4 d9
floor -2 15.27 5 1 13.4 d9
floor -2 16.27 5 1 13.4 d9
floor -2 17.27 5 1 13.4 d9
save 0 14.27 13.4
prop Kamin -1 17.27 13.4 2
walk Wintertroll -1 16.27 13.4  1 16.27 13.4
b -2 16.27
b 2 16.27
plat 14.2 0 19.17 4
roof house 0 20.42 14.2 0 bare
a 0 19.42
a 0 21.42
hop pillar d9 0 23.72 15
plat 15.8 0 25.74 4
roof house 0 26.99 15.8 0 bare
floor -2 29.59 5 1 16.2 d9
floor -2 30.59 5 1 16.2 d9
floor -2 31.59 5 1 16.2 d9
floor -2 32.59 5 1 16.2 d9
save 1 30.59 16.2
foe Snowman_Standing -1 32.59 16.2 s
foe Snowman_Standing -2 30.59 16.2 s
b -2 31.59
b 2 31.59
c 0 32.59
look clearing
base grass
road 16.2 3 32 5 32 d9
prop Picture_Frame 4 32 16.2 1
a 5 32
look forest
log 16.8 6.8 32 9.8 32
line Raven_Elevator 8.8 34.5 19.2  8.8 29.5 19.2
hop treeS  12.27 32.3 17.9
hop treeS  14.16 31.7 19
b 14.16 31.7
look bare
floor 15.5 31 1 3 19.5 d9
floor 16.5 31 1 3 19.5 d9
floor 17.5 31 1 3 19.5 d9
floor 18.5 31 1 3 19.5 d9
floor 19.5 31 1 3 19.5 d9
floor 20.5 31 1 3 19.5 d9
floor 21.5 31 1 3 19.5 d9
floor 22.5 31 1 3 19.5 d9
floor 23.5 31 1 3 19.5 d9
walk Rolling_Log 22.1 32 19.5  16.5 32 19.5
a 17.5 33
a 19.5 31
a 21.5 33
b 22.5 31
look clearing
floor 24.5 30 1 4 19.8 d9
floor 25.5 29 1 6 19.8 d9
floor 26.5 29 1 6 19.8 d9
floor 27.5 29 1 6 19.8 d9
floor 28.5 30 1 4 19.8 d9
save 5.0 32.0 16.2
save 24.5 32 19.8
walk Hedgehog 27.1 33 19.8  27.1 30 19.8
b 26.5 34
b 26.5 29
a 28.5 32
look cave
base snow
road 19.8 26 35 26 37 d9
prop Picture_Frame 26 36 19.8 0
a 26 37
look bare
cap B 26 39.2 20.4
a 26 39.2
cap A 26 41.45 21.4
pad Toadstool_Tall 26 43 21.2
cap C 26 46 25.6
save 26 46 25.6
a 25 46
a 27 46
tube 25.8 26 48.5 26 52.5
line Raven_Elevator 23.5 50.5 28.4  28.5 50.5 28.4
pad Toadstool_Tall 26 54.8 25.6
cap B 26 57.5 28.2
b 26 57.5
look cave
floor 25 58.9 4 1 28.6 d9
floor 24 59.9 6 1 28.6 d9
floor 24 60.9 6 1 28.6 d9
floor 24 61.9 6 1 28.6 d9
floor 25 62.9 4 1 28.6 d9
save 26 58.9 28.6
walk Penguin_Walk_Only 25 61.2 28.6  29 61.2 28.6
walk PolarBear 29 62.1 28.6  25 62.1 28.6
b 24 61.4
c 26 62.9
look ridge
road 28.6 30 61 32 61 d9
prop Picture_Frame 31 61 28.6 1
a 32 61
look bare
road 28.6 33 61 38 61 d9
push n 34 61 28.6 clear
push n 36.5 61 28.6 clear
a 33 61
a 35.2 61
a 38 61
jumper M 39.43 61 28.6
hop ground  41.86 61.4 34.7
hop ground  43.96 60.6 35.6
b 43.96 60.6
look clearing
floor 45.28 59 1 4 35.9 d9
floor 46.28 58 1 6 35.9 d9
floor 47.28 58 1 6 35.9 d9
floor 48.28 58 1 6 35.9 d9
floor 49.28 59 1 4 35.9 d9
save 45.28 61 35.9
walk Yeti_Little 47.88 62 35.9  47.88 59 35.9
b 47.28 63
b 47.28 58
a 49.28 61
look works
base iron
road 35.9 47 64 47 66 d9
prop Picture_Frame 47 65 35.9 0
a 47 66
road 35.9 47 67 47 70 d9
stamp 47 68 35.9
a 47 67
a 47 70
look bare
cog n L R 47 74.4 29.1
a @44.5 47 74.4
hop pillar d13 47 78.4 37.3
look works
road 37.5 47 79.52 47 84.52 d9
hammer n 47 81.52 37.5
a 47 79.52
a 47 83.52
buffer 47 85.52 37.5
road 37.5 47 86.52 d9
road 39.9 47 87.52 47 88.52 d9
look yard
base stone
floor 46 89.52 4 1 40.2 d9
floor 45 90.52 6 1 40.2 d9
floor 45 91.52 6 1 40.2 d9
floor 45 92.52 6 1 40.2 d9
floor 46 93.52 4 1 40.2 d9
save 47.0 74.4 36.8
save 47 89.52 40.2
walk Wintertroll 46 92.12 40.2  50 92.12 40.2
b 45 91.52
b 50 91.52
c 47 93.52
look clearing
base snow
road 40.2 51 92 53 92 d9
prop Picture_Frame 52 92 40.2 1
a 53 92
look bare
on Carousel 55.9 92 40.6
prop Carousel_Pole 55.9 92 40.6 1
on Toy_Block_B 59.5 92.3 42
prop Toy_Block_C 59.50 92.30 39.15 1
prop Toy_Block_D 59.50 92.30 36.30 2
prop Toy_Block_A 59.50 92.30 33.45 3
on Toy_Block_A 61.2 91.7 43.4
prop Toy_Block_D 61.20 91.70 40.55 1
prop Toy_Block_A 61.20 91.70 37.70 2
prop Toy_Block_B 61.20 91.70 34.85 3
line Raven_Elevator 61.2 94.2 46  61.2 89.2 46
look yard
floor 62.3 90 1 4 43.7 d9
floor 63.3 89 1 6 43.7 d9
floor 64.3 89 1 6 43.7 d9
floor 65.3 89 1 6 43.7 d9
floor 66.3 90 1 4 43.7 d9
save 62.3 92 43.7
walk Hedgehog 64.9 93 43.7  64.9 90 43.7
foe Snowman_Standing 65.8 90 43.7 w
look bare
hop groundS  67.93 92 44.3
look clearing
base snow
road 44.3 69 92 71 92 d9
prop Picture_Frame 70 92 44.3 1
a 71 92
garland 44.3 72 92 76 92
line Raven_Elevator 74 94.5 46.5  74 89.5 46.5
floor 77 90 1 5 44.6 d9
floor 78 89 1 7 44.6 d9
floor 79 88 1 9 44.6 d9
floor 80 88 1 9 44.6 d9
floor 81 88 1 9 44.6 d9
floor 82 88 1 9 44.6 d9
floor 83 89 1 7 44.6 d9
floor 84 90 1 5 44.6 d9
save 77 92 44.6
prop Guest_Snowman 81.5 95 44.6 2
prop Guest_Troll 81.5 89 44.6 2
prop Guest_Penguin 83.1 94 44.6 2
prop Guest_Hedgehog 83.1 90 44.6 2
exit 82.5 92 44.6
b 80.5 96
b 80.5 88
a 79.5 94
a 79.5 90
c 83.8 92
prop Fir_Tier_Big 86.10 92.00 47.34 0
prop Fir_Tier_Small 86.10 92.00 50.64 1
prop Fir_Tier_Top 86.10 92.00 53.06 2
prop Fir_Light 87.48 92.00 45.20 0
prop Fir_Light 85.58 93.19 45.70 0
prop Fir_Light 85.00 91.49 46.21 0
prop Fir_Light 86.47 90.93 46.71 0
prop Fir_Light 87.14 92.17 47.21 0
prop Fir_Light 86.16 92.97 47.71 0
prop Fir_Light 85.26 92.28 48.22 0
prop Fir_Light 85.51 91.18 48.72 0
prop Fir_Light 86.64 91.25 49.22 0
prop Fir_Light 86.92 92.23 49.73 0
prop Fir_Light 86.17 92.76 50.23 0
prop Fir_Light 85.49 92.31 50.73 0
prop Fir_Light 85.64 91.62 51.23 0
prop Fir_Light 86.30 91.28 51.74 0
prop Fir_Light 86.76 91.90 52.24 0
prop Fir_Light 86.43 92.49 52.74 0
prop Fir_Light 85.85 92.44 53.25 0
prop Fir_Light 85.68 91.97 53.75 0
prop Fir_Light 85.96 91.69 54.25 0
prop Fir_Light 86.26 91.80 54.75 0
prop Fir_Light 86.28 92.03 55.26 0
prop Fir_Light 86.13 92.10 55.76 0
prop Fir_Bauble_Red 87.40 92.00 45.81 0
prop Fir_Bauble_Gold 85.21 92.81 46.44 0
prop Fir_Bauble_Blue 86.20 90.91 47.07 0
prop Fir_Bauble_Red 86.71 92.79 47.70 0
prop Fir_Bauble_Gold 85.22 91.84 48.33 0
prop Fir_Bauble_Blue 86.94 91.46 48.96 0
prop Fir_Bauble_Red 85.87 92.87 49.59 0
prop Fir_Bauble_Gold 85.73 91.30 50.21 0
prop Fir_Bauble_Blue 86.75 92.24 50.84 0
prop Fir_Bauble_Red 85.55 92.23 51.47 0
prop Fir_Bauble_Gold 86.40 91.35 52.10 0
prop Fir_Bauble_Blue 86.29 92.59 52.73 0
prop Fir_Bauble_Red 85.65 91.74 53.36 0
prop Fir_Bauble_Gold 86.50 91.91 53.99 0
)PLAN"
R"PLAN(
prop Fir_Star 86.1 92.0 58.06 2
fill
prop DECO_Fir_Tree_Big 54.90 82.69 35.24 3
prop DECO_Fir_Tree_Big 32.85 66.86 26.66 1
prop DECO_Fir_Tree 53.72 63.62 29.98 1
prop DECO_Fir_Tree 74.84 82.74 40.44 3
prop DECO_Fir_Tree_Big 20.65 49.52 21.33 1
prop DECO_Fir_Tree_Big 71.16 95.14 41.84 2
prop DECO_Fir_Tree_Big 7.99 4.99 6.57 1
prop DECO_Fir_Tree 7.55 8.50 8.58 3
prop DECO_Fir_Tree 42.15 94.13 35.81 1
prop DECO_Fir_Tree_Big -5.45 11.32 7.79 0
prop DECO_Fir_Tree_Big 40.90 85.99 34.25 3
prop DECO_Fir_Tree_Big 3.57 -3.14 7.92 3
prop DECO_Fir_Tree -4.09 27.75 12.05 1
prop DECO_Fir_Tree_Big 85.42 81.28 39.03 3
prop DECO_Fir_Tree 52.65 66.52 31.66 3
prop DECO_Fir_Tree 53.76 52.72 30.85 2
prop DECO_Fir_Tree_Big -2.05 35.31 13.60 1
prop DECO_Fir_Tree_Big 27.35 69.25 26.69 1
prop DECO_Fir_Tree 41.48 53.04 34.65 0
prop DECO_Fir_Tree_Big -8.61 34.12 14.61 3
prop DECO_Fir_Tree 57.22 62.91 33.93 1
prop DECO_Fir_Tree_Big 15.50 27.93 13.66 3
prop DECO_Fir_Tree_Big 21.36 42.26 16.15 2
prop DECO_Fir_Tree 5.10 13.60 11.09 1
prop DECO_Fir_Tree_Big 35.64 31.70 18.48 0
prop DECO_Fir_Tree 41.33 91.84 37.46 3
prop DECO_Fir_Tree 77.52 82.56 40.09 0
prop DECO_Fir_Tree_Big 58.22 95.84 39.39 0
prop DECO_Fir_Tree_Big 61.42 84.54 41.27 3
prop DECO_Fir_Tree_Big 47.81 99.03 38.02 2
prop DECO_Fir_Tree_Big 39.59 69.65 34.22 3
prop DECO_Fir_Tree_Big 69.75 83.90 39.84 2
prop DECO_Fir_Tree_Big 87.57 85.72 40.58 1
prop DECO_Fir_Tree 56.28 98.37 38.64 0
prop DECO_Fir_Tree_Big 53.17 74.85 34.16 0
prop DECO_Fir_Tree_Big 57.06 85.50 37.05 3
prop DECO_Fir_Tree_Big 38.38 66.21 27.06 2
prop DECO_Fir_Tree_Big 38.69 88.16 38.02 3
prop DECO_Fir_Tree_Big 19.99 39.07 15.62 3
prop DECO_Fir_Tree_Big 16.81 56.70 23.72 3
prop DECO_Fir_Tree 35.04 36.34 13.85 0
prop DECO_Fir_Tree_Big 30.98 57.79 25.46 3
prop DECO_Fir_Tree 52.22 84.81 35.66 3
prop DECO_Fir_Tree_Big 5.11 7.49 4.88 3
prop DECO_Fir_Tree 74.78 100.47 41.57 0
prop DECO_Fir_Tree_Big 31.85 63.77 26.20 0
prop DECO_Fir_Tree 77.09 100.82 40.19 3
prop DECO_Fir_Tree 4.25 22.45 12.99 0
prop DECO_Fir_Tree 69.50 89.17 40.90 1
prop DECO_Fir_Tree_Big 20.97 60.77 27.01 1
prop DECO_Fir_Tree 34.79 54.04 23.56 2
prop DECO_Fir_Tree_Big 25.08 25.20 18.56 2
prop DECO_Fir_Tree 80.31 103.44 43.31 0
prop DECO_Fir_Tree_Big 32.53 25.16 14.11 0
prop DECO_Fir_Tree_Big -6.98 30.04 11.88 3
prop DECO_Fir_Tree 64.40 83.45 41.90 3
prop DECO_Fir_Tree 67.81 82.16 39.72 3
prop DECO_Fir_Tree 47.59 52.13 32.96 1
prop DECO_Fir_Tree_Big 67.65 84.80 39.48 3
prop DECO_Fir_Tree 22.77 70.01 26.37 3
prop DECO_Fir_Tree 40.62 58.31 23.36 2
prop DECO_Fir_Tree 35.38 68.50 23.22 1
prop DECO_Fir_Tree_Big 69.05 98.37 42.22 3
prop DECO_Fir_Tree_Big 21.64 22.14 17.15 2
prop DECO_Fir_Tree_Big 7.49 2.06 8.62 0
prop DECO_Fir_Tree_Big 8.40 24.05 13.79 1
prop DECO_Fir_Tree -7.58 32.09 10.85 3
prop DECO_Fir_Tree_Big 36.28 28.35 16.98 2
prop DECO_Fir_Tree_Big -7.01 -5.96 5.43 3
prop DECO_Fir_Tree 79.71 83.88 39.01 1
prop DECO_Fir_Tree 29.25 48.22 21.50 2
prop DECO_Fir_Tree 5.57 10.11 10.29 2
prop DECO_Fir_Tree_Big 32.12 47.64 22.42 1
prop DECO_Fir_Tree_Big 0.38 35.83 12.12 3
prop DECO_Fir_Tree 52.01 69.63 30.59 3
prop DECO_Fir_Tree_Big 89.33 97.31 43.39 0
prop DECO_Fir_Tree_Big 58.16 83.28 37.20 2
prop DECO_Fir_Tree -9.76 17.72 10.69 3
prop DECO_Fir_Tree_Big -5.20 19.92 8.93 2
prop DECO_Fir_Tree_Big 76.28 84.82 39.34 2
prop DECO_Fir_Tree 72.27 87.01 42.32 0
prop DECO_Fir_Tree -7.33 0.50 6.77 1
prop DECO_Fir_Tree 10.41 40.04 12.01 1
prop DECO_Fir_Tree_Big 91.34 92.93 40.13 1
prop DECO_Fir_Tree 66.58 100.66 42.53 2
prop DECO_Fir_Tree 23.26 37.47 16.08 2
prop DECO_Fir_Tree_Big 43.01 56.61 30.97 3
prop DECO_Fir_Tree 75.96 98.12 40.04 0
prop DECO_Fir_Tree 21.31 27.44 15.62 0
prop DECO_Fir_Tree 27.41 24.85 15.63 3
prop Hill_01_Large 100.50 45.27 2.99 1
prop Hill_01_Large 95.10 62.34 -0.97 1
prop Hill_01_Large 91.72 76.46 3.38 0
prop Hill_01_Large 70.48 105.43 5.24 3
prop Hill_01_Large 60.49 105.66 0.94 3
prop Hill_01_Large 47.87 112.19 -1.97 1
prop Hill_01_Large 34.28 114.88 2.69 0
prop Hill_01_Large 25.26 110.12 1.62 3
prop Hill_01_Large 12.79 107.49 1.94 3
prop Hill_01_Large -0.18 92.57 2.40 2
prop Hill_01_Large -7.92 85.30 1.24 3
prop Hill_01_Large -13.19 74.08 0.65 2
prop Hill_01_Large -16.58 62.46 3.15 1
prop Hill_01_Large -14.74 48.80 0.57 0
prop Hill_01_Large -16.61 33.50 3.44 3
prop Hill_01_Large -11.26 20.62 5.70 1
prop Hill_01_Large 8.79 -6.97 5.69 2
prop Hill_01_Large 21.17 -14.78 -0.98 1
prop Hill_01_Large 32.05 -19.84 -0.01 3
prop Hill_01_Large 50.01 -18.20 0.13 3
prop Hill_01_Large 60.12 -15.45 -0.67 0
prop Hill_01_Large 71.10 -5.97 -1.78 3
prop Hill_01_Large 80.77 0.81 -0.88 3
prop Hill_01_Large 87.52 7.71 1.12 2
prop Hill_01_Large 92.33 21.06 1.92 0
prop Hill_01_Large 101.68 36.63 4.95 3
prop Mountain_Large 106.94 45.28 11.06 0
prop Mountain_Large 103.99 77.77 11.75 2
prop Mountain_Large 70.31 116.27 11.15 1
prop Mountain_Large 42.69 120.63 8.90 3
prop Mountain_Large 18.50 117.04 3.96 0
prop Mountain_Large -8.71 95.69 2.64 3
prop Mountain_Large -24.35 71.72 8.16 1
prop Mountain_Large -24.99 52.23 3.63 2
prop Mountain_Large -17.75 12.99 6.65 3
prop Mountain_Large 14.09 -22.13 2.81 3
prop Mountain_Large 36.13 -29.43 7.39 2
prop Mountain_Large 66.39 -20.80 9.01 2
prop Mountain_Large 82.99 -12.90 11.37 1
prop Mountain_Large 103.85 15.68 3.76 0
prop Gift_Deco_Red 49.02 54.12 36.92 0
prop Gift_Deco_Red 41.94 80.13 36.97 3
prop Gift_Deco_Red 65.62 97.82 42.07 2
prop Gift_Deco_Red 66.20 85.31 44.48 0
prop Gift_Deco_Red 42.08 65.11 35.46 2
prop Gift_Deco_Red 31.22 54.99 27.74 2
prop Gift_Deco_Red 43.53 85.32 38.53 3
prop Gift_Deco_Blue 20.69 61.78 29.47 3
prop Gift_Deco_Blue 42.52 79.42 37.38 1
prop Gift_Deco_Blue 84.11 101.17 43.39 3
prop Gift_Deco_Blue 20.34 49.48 26.60 0
prop Gift_Deco_Blue 31.08 50.44 24.42 0
prop Gift_Deco_Blue -3.70 10.86 12.51 0
prop Gift_Deco_Blue 41.70 64.86 35.85 1
prop Candy_Cane_Tall -5.78 19.49 12.37 2
prop Candy_Cane_Tall 50.81 75.05 35.15 1
prop Candy_Cane_Tall -5.24 -1.34 8.88 3
prop Candy_Cane_Tall 26.08 66.79 28.74 0
prop Candy_Cane_Tall 75.45 86.65 45.23 0
prop Candy_Cane_Tall 81.40 83.38 45.09 2
prop Candy_Cane_Tall 4.25 25.13 16.21 3
prop Candy_Cane_Tall 89.02 88.30 43.50 3
prop Candy_Cane_Tall 87.14 95.80 44.12 3
prop Candy_Cane_Tall 18.53 38.21 17.91 3
prop Candy_Cane_Tall -7.80 32.86 14.74 2
prop Candy_Cane_Tall 30.37 48.58 25.51 1
sign n 25.2 34.0 19.8
sign n 43.6 60.6 35.6
woods 121 16 0 -4 hills 4
)PLAN",
R"PLAN(
# 5-2, Sunrise Peak: up the last mountain, terrace over terrace, to be at the top when the sun comes over the hills.
# Turned naughty: the sun does its share. The icicles over the way melt, and come down.
level 602 like 401 time 1200 face 62 name Sunrise Peak
open
lamps 0.03
fences 0.12
look clearing
base snow
floor -1 -2 3 1 4 d12
floor -2 -1 5 1 4 d12
floor -2 0 5 1 4 d12
floor -2 1 5 1 4 d12
floor -1 2 3 1 4 d12
a -1 1
a 1 1
look ridge
road 4.4 0 3 0 6 d12
a 0 4
a 0 6
hop ground  -0.4 7.9 5.5
hop ground  0.4 10 6.6
b 0.4 10
look clearing
floor -1 11.32 4 1 7 d12
floor -2 12.32 6 1 7 d12
floor -2 13.32 6 1 7 d12
floor -2 14.32 6 1 7 d12
floor -1 15.32 4 1 7 d12
save 0 11.32 7
walk Hedgehog -1 13.92 7  2 13.92 7
b -2 13.32
b 3 13.32
a 0 15.32
look bare
road 7.4 4 13.32 11 13.32 d12 ice
drip 5 13.32 7.4
drip 7.5 13.32 7.4 late
drip 10 13.32 7.4
a 4 13.32
a 6.2 13.32
a 8.8 13.32
a 11 13.32
look clearing
floor 12 11.32 1 5 7.8 d12
floor 13 11.32 1 5 7.8 d12
floor 14 11.32 1 5 7.8 d12
floor 15 11.32 1 5 7.8 d12
floor 16 11.32 1 5 7.8 d12
save 12 13.32 7.8
walk Yeti_Little 14.6 14.32 7.8  14.6 12.32 7.8
b 14 15.32
b 14 11.32
c 16 13.32
look bare
floor 13 19 3 3 17.8 d40
hop ground  12.3 17.29 8.94
hop ground  10.87 19.33 10.07
hop ground  11.35 21.79 11.21
hop ground  13.44 23.15 12.35
hop ground  15.88 22.59 13.49
hop ground  17.17 20.45 14.62
hop ground  16.52 18.03 15.76
hop ground  14.33 16.82 16.9
a 12.3 17.29
a 11.35 21.79
a 15.88 22.59
a 16.52 18.03
b 10.87 19.33
b 15.88 22.59
b 14.33 16.82
save 14 20 17.8
a 13 20
a 15 20
line Raven_Elevator 13.38 22.59 16.49  18.38 22.59 16.49
log 18.4 14 22.8 14 26.8
line Raven_Elevator 11.5 24.8 20.8  16.5 24.8 20.8
look clearing
floor 12 28.6 6 1 18.8 d12
floor 11 29.6 8 1 18.8 d12
floor 11 30.6 8 1 18.8 d12
floor 11 31.6 8 1 18.8 d12
floor 11 32.6 8 1 18.8 d12
floor 12 33.6 6 1 18.8 d12
save 14 28.6 18.8
walk PolarBear 12 30.9 18.8  17 30.9 18.8
walk Yeti_Little 17 32.5 18.8  12 32.5 18.8
b 11 31.6
b 18 31.6
a 14 33.6
a 16 33.6
c 11 32.1
look bare
jumper M 19.43 31.1 18.8
hop ground  21.86 31.5 25
hop ground  23.96 30.7 26
b 23.96 30.7
road 26.4 25.28 31.1 31.28 31.1 d14 ice
drip 26.28 31.1 26.4
drip 28.78 31.1 26.4 late
drip 30.28 31.1 26.4
a 25.28 31.1
a 27.48 31.1
a 31.28 31.1
look clearing
floor 32.28 29.1 1 5 26.8 d12
floor 33.28 29.1 1 5 26.8 d12
floor 34.28 29.1 1 5 26.8 d12
floor 35.28 29.1 1 5 26.8 d12
floor 36.28 29.1 1 5 26.8 d12
save 32.28 31.1 26.8
foe Snowman_Standing 35.28 29.1 26.8 w
walk Wintertroll 34.88 33.1 26.8  34.88 30.7 26.8
b 33.28 33.1
b 33.28 29.1
a 36.28 31.1
look bare
ride Rising_Plank 34.28 34.7 27  34.28 37.7 28.6
line Raven_Elevator 31.78 36.2 30.2  36.78 36.2 30.2
floor 33 42 3 3 37.6 d40
hop ground  35.87 40.41 29.85
rise Rising_Plank 37.17 42.54 30.15 32.35
hop ground  36.53 44.96 33.06
hop ground  34.34 46.18 34.27
hop ground  31.95 45.46 35.49
hop ground  30.81 43.23 36.7
a 35.87 40.41
a 34.34 46.18
a 30.81 43.23
b 36.53 44.96
b 30.81 43.23
save 34 43 37.6
a 33 43
a 35 43
line Raven_Elevator 28.31 43.23 39.7  33.31 43.23 39.7
hop ground  36.9 43 38.4
road 38.8 38.22 43 42.22 43 d14 ice
drip 39.22 43 38.8
drip 41.22 43 38.8 late
a 38.22 43
a 40.22 43
a 42.22 43
look clearing
floor 43.22 42 1 3 39.2 d12
floor 44.22 40 1 7 39.2 d12
floor 45.22 40 1 7 39.2 d12
floor 46.22 40 1 7 39.2 d12
floor 47.22 40 1 7 39.2 d12
floor 48.22 42 1 3 39.2 d12
save 43.22 43 39.2
walk PolarBear 45.52 45 39.2  45.52 41 39.2
walk Hedgehog 47.12 41 39.2  47.12 45 39.2
b 46.22 46
b 46.22 40
a 48.22 44
a 48.22 42
c 46.32 43
look bare
jumper M 49.65 43 39.2
hop ground  52.08 43.4 45.5
hop ground  54.18 42.6 46.6
a 52.08 43.4
road 47 55.5 43 58.5 43 d12
a 55.5 43
a 58.5 43
line Raven_Elevator 57 45.5 49.2  57 40.5 49.2
look clearing
floor 59.5 41 1 4 47.3 d12
floor 60.5 40 1 6 47.3 d12
floor 61.5 40 1 6 47.3 d12
floor 62.5 40 1 6 47.3 d12
floor 63.5 41 1 4 47.3 d12
save 59.5 43 47.3
walk Wintertroll 62.1 44 47.3  62.1 41 47.3
foe Snowman_Standing 62.9 40 47.3 w
look bare
road 47.7 64.5 43 71.5 43 d14 ice
drip 65.5 43 47.7
drip 68 43 47.7 late
drip 70.5 43 47.7
a 64.5 43
a 69.3 43
a 71.5 43
floor 72.5 42 1 3 48 d12
floor 73.5 42 1 3 48 d12
floor 74.5 42 1 3 48 d12
save 73.5 43 48
floor 79 42 3 3 57.4 d40
hop ground  77.29 41.3 49.21
hop ground  79.33 39.87 50.43
hop ground  81.79 40.35 51.64
hop ground  83.15 42.44 52.86
hop ground  82.59 44.88 54.07
hop ground  80.45 46.17 55.29
hop ground  78.03 45.52 56.5
a 77.29 41.3
a 81.79 40.35
a 82.59 44.88
a 78.03 45.52
b 79.33 39.87
b 82.59 44.88
save 80 43 57.4
a 80 44
a 80 42
line Raven_Elevator 80.09 44.88 57.07  85.09 44.88 57.07
log 58 82.8 43 86.8 43
look clearing
floor 88.6 41 1 5 58.3 d12
floor 89.6 41 1 5 58.3 d12
floor 90.6 41 1 5 58.3 d12
floor 91.6 41 1 5 58.3 d12
floor 92.6 41 1 5 58.3 d12
save 88.6 43 58.3
walk PolarBear 91.2 44 58.3  91.2 42 58.3
look bare
road 58.7 93.6 43 97.6 43 d14 ice
drip 94.6 43 58.7
drip 96.6 43 58.7 late
a 95.6 43
look clearing
floor 99 41 1 5 59.1 d12
floor 100 40 1 7 59.1 d12
floor 101 39 1 9 59.1 d12
floor 102 39 1 9 59.1 d12
floor 103 39 1 9 59.1 d12
floor 104 39 1 9 59.1 d12
floor 105 39 1 9 59.1 d12
floor 106 40 1 7 59.1 d12
floor 107 41 1 5 59.1 d12
save 99 43 59.1
walk Wintertroll 101.6 46 59.1  101.6 40 59.1
exit 103.6 43 59.1
b 103 47
b 103 39
a 105 45
a 105 41
c 100 43
prop Fir_Tier_Big 106.00 43.00 61.41 0
prop Fir_Tier_Small 106.00 43.00 64.86 1
prop Fir_Tier_Top 106.00 43.00 67.39 2
prop Fir_Light 107.40 43.00 59.10 0
prop Fir_Light 105.47 44.21 59.63 0
prop Fir_Light 104.88 42.48 60.15 0
prop Fir_Light 106.38 41.92 60.68 0
prop Fir_Light 107.05 43.17 61.20 0
prop Fir_Light 106.06 43.98 61.73 0
prop Fir_Light 105.16 43.29 62.25 0
prop Fir_Light 105.39 42.16 62.78 0
prop Fir_Light 106.56 42.23 63.31 0
prop Fir_Light 106.83 43.24 63.83 0
prop Fir_Light 106.07 43.78 64.36 0
prop Fir_Light 105.38 43.32 64.88 0
prop Fir_Light 105.53 42.61 65.41 0
prop Fir_Light 106.21 42.26 65.93 0
prop Fir_Light 106.68 42.89 66.46 0
prop Fir_Light 106.34 43.50 66.99 0
prop Fir_Light 105.74 43.45 67.51 0
prop Fir_Light 105.57 42.97 68.04 0
prop Fir_Light 105.86 42.68 68.56 0
prop Fir_Light 106.16 42.80 69.09 0
prop Fir_Light 106.17 43.03 69.61 0
prop Fir_Light 106.03 43.10 70.14 0
prop Fir_Bauble_Red 107.33 43.00 59.73 0
prop Fir_Bauble_Gold 105.10 43.83 60.39 0
prop Fir_Bauble_Blue 106.10 41.89 61.04 0
prop Fir_Bauble_Red 106.61 43.80 61.70 0
prop Fir_Bauble_Gold 105.11 42.84 62.36 0
prop Fir_Bauble_Blue 106.86 42.45 63.01 0
prop Fir_Bauble_Red 105.76 43.89 63.67 0
prop Fir_Bauble_Gold 105.63 42.28 64.33 0
prop Fir_Bauble_Blue 106.66 43.24 64.99 0
prop Fir_Bauble_Red 105.45 43.23 65.64 0
prop Fir_Bauble_Gold 106.31 42.33 66.30 0
prop Fir_Bauble_Blue 106.19 43.60 66.96 0
prop Fir_Bauble_Red 105.54 42.74 67.61 0
prop Fir_Bauble_Gold 106.41 42.91 68.27 0
prop Fir_Star 106.0 43.0 72.39 2
look bare
fill
prop Mountain_Large 112.93 28.90 40.25 2
)PLAN"
R"PLAN(
prop Mountain_Large 67.00 26.57 34.99 3
prop Mountain_Large -8.24 -9.14 -22.12 1
prop Mountain_Large -10.96 13.27 -19.75 3
prop Mountain_Large 13.21 -1.07 -10.12 3
prop Mountain_Large 33.59 53.78 11.83 3
prop Mountain_Large 64.19 32.32 27.56 2
prop Mountain_Large 97.35 24.92 41.92 3
prop Mountain_Large 106.81 30.14 43.60 1
prop Mountain_Large -10.14 23.28 -17.04 0
prop Mountain_Large 85.32 32.76 37.50 2
prop Mountain_Large 74.06 27.78 23.16 2
prop Mountain_Large 30.55 10.42 -9.08 1
prop Mountain_Large 1.50 32.20 3.60 0
prop Mountain_Small -4.51 -10.90 -2.29 2
prop Mountain_Small 2.77 25.99 15.97 2
prop Mountain_Small 3.40 -7.44 2.02 3
prop Mountain_Small -8.55 -0.68 3.64 3
prop Mountain_Small 21.52 46.01 28.81 3
prop Mountain_Small 100.77 29.34 55.80 0
prop Mountain_Small 56.37 51.34 47.99 2
prop Mountain_Small 12.44 39.99 18.69 1
prop Mountain_Small 39.50 54.48 32.99 1
prop Mountain_Small 108.01 55.31 57.53 2
prop Mountain_Small 83.96 50.28 50.52 3
prop Mountain_Small 14.81 3.69 7.31 2
prop Mountain_Small -7.58 12.80 5.93 3
prop Mountain_Small 70.80 35.27 42.16 1
prop Mountain_Small 17.25 42.75 16.45 0
prop Mountain_Small 78.26 52.71 53.36 1
prop Mountain_Small 23.26 19.66 11.82 3
prop Mountain_Small -2.91 25.94 5.53 1
prop Mountain_Small 59.89 33.98 44.01 2
prop Mountain_Small 46.44 34.73 33.63 2
prop Mountain_Small 48.68 31.34 39.20 0
prop Mountain_Small 24.38 24.66 21.27 2
prop Mountain_Small 50.90 36.42 36.31 3
prop Mountain_Small 26.06 39.39 33.04 0
prop Mountain_Small 57.11 31.27 45.64 2
prop Mountain_Small 2.15 20.73 0.27 3
prop Mountain_Small 8.61 41.62 17.84 1
prop Mountain_Small 99.36 55.57 56.56 2
prop Mountain_Small 23.92 6.82 7.96 2
prop Mountain_Small 71.60 51.56 47.84 0
prop DECO_Fir_Tree 18.18 6.86 5.15 2
prop DECO_Fir_Tree 20.06 21.19 9.11 3
prop DECO_Fir_Tree_Big 70.92 47.11 42.67 3
prop DECO_Fir_Tree_Big 33.64 51.23 28.70 1
prop DECO_Fir_Tree_Big 8.70 21.02 5.44 0
prop DECO_Fir_Tree 35.62 48.75 30.08 0
prop DECO_Fir_Tree_Big 6.91 8.72 3.39 2
prop DECO_Fir_Tree_Big 114.19 48.64 53.53 2
prop DECO_Fir_Tree 48.96 35.29 34.58 1
prop DECO_Fir_Tree 66.66 47.04 44.18 0
prop DECO_Fir_Tree_Big -8.51 18.73 4.89 2
prop DECO_Fir_Tree_Big 97.60 35.26 55.23 3
prop DECO_Fir_Tree 32.88 26.00 24.72 3
prop DECO_Fir_Tree 81.99 31.55 46.25 1
prop DECO_Fir_Tree 13.93 3.52 1.95 2
prop DECO_Fir_Tree 31.33 54.59 32.08 3
prop DECO_Fir_Tree_Big 1.12 22.57 3.82 2
prop DECO_Fir_Tree 114.26 44.65 55.05 1
prop DECO_Fir_Tree_Big 1.31 -7.07 1.43 1
prop DECO_Fir_Tree 6.79 17.77 5.34 0
prop DECO_Fir_Tree 6.64 5.25 0.22 3
prop DECO_Fir_Tree_Big 89.15 38.30 56.12 1
prop DECO_Fir_Tree 111.28 33.71 53.88 1
prop DECO_Fir_Tree_Big 82.12 34.20 48.86 0
prop DECO_Fir_Tree 48.59 32.09 36.62 3
prop DECO_Fir_Tree 26.65 33.90 21.68 0
prop DECO_Fir_Tree 73.27 47.33 44.11 1
prop DECO_Fir_Tree_Big -4.47 -5.66 -1.01 2
prop DECO_Fir_Tree_Big -6.49 3.97 1.96 0
prop DECO_Fir_Tree 56.87 45.92 42.35 2
prop DECO_Fir_Tree_Big 10.15 25.69 14.68 1
prop DECO_Fir_Tree_Big 29.45 50.63 32.20 3
prop DECO_Fir_Tree_Big 54.44 48.62 44.09 3
prop DECO_Fir_Tree -5.07 8.75 4.46 2
prop DECO_Fir_Tree -2.75 -10.01 -1.73 2
prop DECO_Fir_Tree 71.29 49.77 43.08 0
prop DECO_Fir_Tree 39.99 26.58 23.88 2
prop DECO_Fir_Tree_Big 3.27 4.33 -1.41 3
prop DECO_Fir_Tree_Big 88.16 52.52 53.75 2
prop DECO_Fir_Tree 67.74 35.00 41.42 0
prop DECO_Fir_Tree_Big 24.74 13.93 5.15 0
prop DECO_Fir_Tree_Big 21.99 44.61 34.04 1
prop DECO_Fir_Tree_Big 114.62 39.03 54.30 0
prop DECO_Fir_Tree 107.79 37.71 56.09 3
prop DECO_Fir_Tree_Big 108.98 52.43 54.19 3
prop DECO_Fir_Tree 17.58 41.66 15.64 0
prop DECO_Fir_Tree_Big -9.37 3.72 1.34 1
prop DECO_Fir_Tree_Big 18.61 35.70 15.64 0
prop DECO_Fir_Tree 11.46 6.68 5.76 2
prop DECO_Fir_Tree 91.66 50.21 53.63 2
prop DECO_Fir_Tree_Big 91.68 33.70 53.65 3
prop DECO_Fir_Tree_Big 86.03 37.43 55.28 2
prop DECO_Fir_Tree 38.24 35.74 21.82 3
prop DECO_Fir_Tree_Big 84.41 34.09 46.15 2
prop DECO_Fir_Tree 65.84 50.35 41.71 1
prop DECO_Fir_Tree 25.54 39.06 34.28 2
prop DECO_Fir_Tree_Big 79.81 53.88 49.29 3
prop DECO_Fir_Tree_Big 112.37 49.82 57.08 1
prop DECO_Fir_Tree 85.32 52.07 50.37 3
prop DECO_Fir_Tree 37.23 24.14 22.82 0
prop Mountain_Large 124.37 23.99 -5.59 3
prop Mountain_Large 126.28 30.17 -13.80 0
prop Mountain_Large 122.11 38.21 -10.51 0
prop Mountain_Large 110.66 53.11 -6.56 2
prop Mountain_Large 101.50 56.65 -5.47 2
prop Mountain_Large 86.25 62.79 -8.46 3
prop Mountain_Large 71.63 65.27 -8.39 0
prop Mountain_Large 62.45 68.13 -0.21 3
prop Mountain_Large 44.89 67.44 -7.28 2
prop Mountain_Large 33.69 67.29 -9.35 1
prop Mountain_Large 15.87 63.39 -6.33 3
prop Mountain_Large 11.55 60.44 -4.96 3
prop Mountain_Large -4.52 52.88 -1.85 1
prop Mountain_Large -13.49 43.78 -8.24 1
prop Mountain_Large -21.22 37.25 -6.96 1
prop Mountain_Large -24.11 28.79 -5.88 2
prop Mountain_Large -26.06 23.50 -10.39 3
prop Mountain_Large -22.88 15.96 -1.87 2
prop Mountain_Large -13.08 7.69 -4.42 0
prop Mountain_Large -12.51 0.82 -7.62 1
prop Mountain_Large 3.69 -10.81 -11.12 2
prop Mountain_Large 19.00 -16.01 -8.95 2
prop Mountain_Large 32.26 -19.02 -7.09 0
prop Mountain_Large 45.70 -22.05 -0.06 0
prop Mountain_Large 58.59 -23.01 -12.15 3
prop Mountain_Large 71.55 -22.44 -7.69 3
prop Mountain_Large 87.78 -17.57 -9.59 0
prop Mountain_Large 99.77 -13.59 -5.15 1
prop Mountain_Large 106.01 -8.81 -4.78 0
prop Mountain_Large 113.91 0.81 -4.15 3
prop Mountain_Large 125.47 7.36 -13.50 3
prop Mountain_Large 125.06 15.14 -1.65 2
prop Mountain_Large 132.07 22.40 8.28 1
prop Mountain_Large 137.83 35.99 -4.76 0
prop Mountain_Large 130.32 45.85 9.00 3
prop Mountain_Large 117.70 58.96 8.79 2
prop Mountain_Large 107.37 64.53 -2.66 3
prop Mountain_Large 77.45 76.78 2.74 2
prop Mountain_Large 64.69 74.01 0.01 3
prop Mountain_Large 43.98 75.85 6.39 3
prop Mountain_Large 21.88 74.36 -4.56 0
prop Mountain_Large 7.61 69.39 6.82 0
prop Mountain_Large -10.57 57.74 7.35 1
prop Mountain_Large -22.19 48.57 -0.40 2
prop Mountain_Large -30.38 38.15 -0.42 2
prop Mountain_Large -31.67 21.46 9.22 0
prop Mountain_Large -28.12 12.00 -0.10 3
prop Mountain_Large -24.32 -1.07 10.15 0
prop Mountain_Large -6.40 -14.12 6.14 0
prop Mountain_Large 6.19 -24.90 -1.11 1
prop Mountain_Large 24.12 -31.63 -2.94 0
prop Mountain_Large 40.83 -32.13 -4.34 1
prop Mountain_Large 66.25 -32.85 7.83 0
prop Mountain_Large 86.90 -27.79 8.05 2
prop Mountain_Large 99.00 -21.70 -2.50 2
prop Mountain_Large 112.12 -12.80 -2.39 2
prop Mountain_Large 127.96 -4.82 6.57 0
prop Mountain_Large 134.88 9.00 -3.17 3
sign n 11.7 15.3 7.8
sign n 14.7 20.0 17.8
sign e 34.0 44.3 37.6
sign e 81.0 44.3 57.4
woods 122 16 0 -4 hills 4
)PLAN",
R"PLAN(
# 5-3, Lantern Valley: on paper lanterns over the last valley, with the lights of the houses far below.
# Turned naughty: the ravens have taken the lines, and the lanterns drift where they like.
level 603 like 203 time 1140 face 40 name Lantern Valley
open
lamps 0.1
fences 0.2
look yard
base snow
floor -1 -2 3 1 16 d9
floor -2 -1 5 1 16 d9
floor -2 0 5 1 16 d9
floor -2 1 5 1 16 d9
floor -1 2 3 1 16 d9
a -1 1
a 1 1
look bare
rise Sky_Lantern 0 3.7 16.4 18.8
rise Sky_Lantern 0 5.6 20.3 18
rise Sky_Lantern 0 7.5 19.2 21.6
line Raven_Elevator -2.5 5.6 21  2.5 5.6 21
look yard
floor -2 9.2 5 1 21.3 d9
floor -2 10.2 5 1 21.3 d9
floor -2 11.2 5 1 21.3 d9
floor -2 12.2 5 1 21.3 d9
floor -2 13.2 5 1 21.3 d9
save 0 9.2 21.3
walk Wintertroll -1 11.8 21.3  1 11.8 21.3
b -2 11.2
b 2 11.2
a 0 13.2
look bare
ride Sky_Lantern 3.7 11.2 21.5  7.7 9.9 22.1
line Raven_Elevator 5.7 13.7 24.3  5.7 8.7 24.3
garland 22.1 9.4 9.9 13.4 9.9
line Raven_Elevator 11.4 12.4 24.3  11.4 7.4 24.3
ride Sky_Lantern 15.1 9.9 22.3  19.1 11.2 22.9
line Raven_Elevator 17.1 12.4 25.1  17.1 7.4 25.1
look yard
floor 20.8 8.2 1 6 23.2 d9
floor 21.8 7.2 1 8 23.2 d9
floor 22.8 7.2 1 8 23.2 d9
floor 23.8 7.2 1 8 23.2 d9
floor 24.8 7.2 1 8 23.2 d9
floor 25.8 8.2 1 6 23.2 d9
save 20.8 11.2 23.2
walk Hedgehog 23.1 13.2 23.2  23.1 8.2 23.2
walk Yeti_Little 24.7 8.2 23.2  24.7 13.2 23.2
b 23.8 14.2
b 23.8 7.2
a 25.8 11.2
a 25.8 9.2
c 24.3 14.2
look street
base stone
road 23.4 23.3 15.2 23.3 19.2 d9
a 23.3 15.2
a 23.3 19.2
look bare
rise Sky_Lantern 23.3 20.9 23.8 26.2
rise Sky_Lantern 23.3 22.8 27.7 25.4
rise Sky_Lantern 23.3 24.7 26.6 29
rise Sky_Lantern 23.3 26.6 30.5 28.2
look yard
floor 21.3 28.3 5 1 30.2 d9
floor 21.3 29.3 5 1 30.2 d9
floor 21.3 30.3 5 1 30.2 d9
floor 21.3 31.3 5 1 30.2 d9
floor 21.3 32.3 5 1 30.2 d9
save 23.3 28.3 30.2
foe Snowman_Standing 25.3 31.3 30.2 s
walk Wintertroll 21.3 30.9 30.2  23.7 30.9 30.2
b 21.3 29.3
b 25.3 29.3
c 23.3 32.3
look bare
garland 30.2 23.3 33.3 23.3 37.3
line Raven_Elevator 20.8 35.3 32.4  25.8 35.3 32.4
hop pillar d10 22.8 39 31.1
hop pillar d10 23.8 40.7 32
look roofs
plat 32.6 23.3 42.72 4
roof house 23.3 43.97 32.6 0 bare
a 23.3 42.97
a 23.3 44.97
hop pillar d10 23.3 47.27 33.4
floor 21.3 48.39 5 1 33.8 d9
floor 21.3 49.39 5 1 33.8 d9
floor 21.3 50.39 5 1 33.8 d9
floor 21.3 51.39 5 1 33.8 d9
save 23.3 48.39 33.8
prop Kamin 22.3 51.39 33.8 0
walk Wintertroll 22.3 50.39 33.8  24.3 50.39 33.8
b 21.3 50.39
b 25.3 50.39
look bare
base snow
ride Sky_Lantern 27 50.39 34  32 49.09 35
line Raven_Elevator 29.5 52.89 37  29.5 47.89 37
hop groundS  34.33 49.09 35.8
ride Sky_Lantern 36.08 49.09 36  41.08 50.39 37
line Raven_Elevator 38.58 51.59 39  38.58 46.59 39
look yard
floor 42.78 49.39 1 3 37.3 d9
floor 43.78 47.39 1 7 37.3 d9
floor 44.78 47.39 1 7 37.3 d9
floor 45.78 47.39 1 7 37.3 d9
floor 46.78 47.39 1 7 37.3 d9
floor 47.78 49.39 1 3 37.3 d9
save 42.78 50.39 37.3
walk PolarBear 45.08 52.39 37.3  45.08 48.39 37.3
walk Wintertroll 46.68 48.39 37.3  46.68 52.39 37.3
b 45.78 53.39
b 45.78 47.39
a 47.78 51.39
a 47.78 49.39
look bare
rise Sky_Lantern 45.28 55.09 37.7 40.1
rise Sky_Lantern 45.28 56.99 41.6 39.3
rise Sky_Lantern 45.28 58.89 40.5 42.9
line Raven_Elevator 42.78 56.99 42.3  47.78 56.99 42.3
garland 42.9 45.28 60.59 45.28 63.59
look yard
floor 43.28 64.59 5 1 43.2 d9
floor 43.28 65.59 5 1 43.2 d9
floor 43.28 66.59 5 1 43.2 d9
floor 43.28 67.59 5 1 43.2 d9
floor 43.28 68.59 5 1 43.2 d9
save 45.28 64.59 43.2
foe Snowman_Standing 44.28 67.99 43.2 s
foe Snowman_Standing 46.28 67.99 43.2 s
b 43.28 66.59
b 47.28 66.59
a 45.28 68.59
look bare
jumper M 45.28 70.02 43.2
rise Sky_Lantern 45.28 72.25 48.8 51.2
rise Sky_Lantern 45.28 74.15 52.7 50.4
road 52.3 45.28 75.85 45.28 77.85 d9
a 45.28 76.85
ride Sky_Lantern 45.28 79.55 52.5  46.58 83.55 53.3
line Raven_Elevator 42.78 81.55 55.3  47.78 81.55 55.3
look yard
floor 44.58 85.25 5 1 53.6 d9
floor 44.58 86.25 5 1 53.6 d9
floor 44.58 87.25 5 1 53.6 d9
floor 44.58 88.25 5 1 53.6 d9
floor 44.58 89.25 5 1 53.6 d9
save 46.58 85.25 53.6
walk Wintertroll 45.58 87.85 53.6  47.58 87.85 53.6
look bare
rise Sky_Lantern 46.58 90.95 54 56.4
rise Sky_Lantern 46.58 92.85 57.9 55.6
rise Sky_Lantern 46.58 94.75 56.8 59.2
rise Sky_Lantern 46.58 96.65 60.7 58.4
line Raven_Elevator 44.08 94.75 59.6  49.08 94.75 59.6
look yard
floor 45.58 98.35 4 1 60.4 d9
floor 44.58 99.35 6 1 60.4 d9
floor 44.58 100.35 6 1 60.4 d9
floor 44.58 101.35 6 1 60.4 d9
floor 45.58 102.35 4 1 60.4 d9
save 46.58 98.35 60.4
walk Hedgehog 45.58 100.95 60.4  48.58 100.95 60.4
foe Snowman_Standing 49.58 101.75 60.4 s
look bare
garland 60.4 46.58 103.35 46.58 108.35
line Raven_Elevator 44.08 105.85 62.6  49.08 105.85 62.6
ride Sky_Lantern 46.58 110.05 60.6  45.28 115.05 61.4
look yard
floor 43.28 116.75 5 1 61.7 d9
floor 43.28 117.75 5 1 61.7 d9
floor 43.28 118.75 5 1 61.7 d9
floor 43.28 119.75 5 1 61.7 d9
floor 43.28 120.75 5 1 61.7 d9
save 45.28 116.75 61.7
foe Snowman_Standing 44.28 120.15 61.7 s
foe Snowman_Standing 46.28 120.15 61.7 s
look bare
rise Sky_Lantern 45.28 122.45 62.1 64.5
rise Sky_Lantern 45.28 124.35 66 63.7
look yard
floor 44.28 126.05 3 1 66.3 d9
floor 43.28 127.05 5 1 66.3 d9
floor 42.28 128.05 7 1 66.3 d9
floor 42.28 129.05 7 1 66.3 d9
floor 42.28 130.05 7 1 66.3 d9
floor 43.28 131.05 5 1 66.3 d9
floor 44.28 132.05 3 1 66.3 d9
save 45.28 126.05 66.3
walk Wintertroll 43.28 128.25 66.3  47.28 128.25 66.3
exit 45.28 130.55 66.3
b 42.28 129.05
b 48.28 129.05
a 43.28 131.05
a 47.28 131.05
c 45.28 132.05
fill
prop House_Deco_01 56.09 63.97 34.69 2
prop House_Deco_02 50.98 60.08 30.32 2
prop House_Deco_03 54.39 93.15 42.95 1
prop House_Deco_03 29.04 30.06 16.91 3
prop House_Deco_03 39.23 133.20 57.17 0
prop House_Deco_05 16.57 44.60 20.51 1
prop House_Deco_01 -7.55 16.87 11.99 1
prop House_Deco_03 29.63 40.16 18.62 1
prop House_Deco_02 16.84 52.84 24.41 3
prop House_Deco_02 55.56 72.00 29.56 2
prop House_Deco_01 5.44 3.07 4.58 1
prop House_Deco_02 14.01 25.94 19.67 1
prop House_Deco_05 37.06 45.55 24.20 0
prop House_Deco_05 9.79 -4.54 5.36 1
prop House_Deco_03 37.38 81.17 43.69 1
prop House_Deco_02 15.40 5.92 13.46 1
prop House_Deco_02 -4.34 -5.91 4.21 2
prop House_Deco_04 15.91 48.80 23.91 3
prop House_Deco_03 53.33 52.66 28.31 1
prop House_Deco_01 55.70 129.38 57.42 1
prop House_Deco_05 16.75 15.84 14.83 0
prop House_Deco_02 37.25 40.72 24.27 3
prop House_Deco_04 41.81 77.26 40.48 1
prop House_Deco_01 39.85 115.07 52.84 3
prop House_Deco_03 41.57 73.42 39.36 1
prop House_Deco_04 28.67 55.11 24.30 0
prop House_Deco_03 34.17 43.58 23.47 0
prop House_Deco_02 35.21 124.29 52.68 0
prop House_Deco_02 15.87 56.34 24.03 1
prop House_Deco_02 -4.40 5.75 9.19 1
prop House_Deco_05 56.08 50.28 27.85 2
prop House_Deco_03 34.53 133.38 55.61 0
prop House_Deco_02 33.60 26.45 17.85 1
prop House_Deco_03 31.98 37.89 22.63 0
prop DECO_Fir_Tree_Big 52.79 102.52 52.59 3
prop DECO_Fir_Tree_Big 46.87 134.41 60.07 1
prop DECO_Fir_Tree 24.16 54.18 27.33 1
prop DECO_Fir_Tree_Big 37.50 64.50 34.37 0
prop DECO_Fir_Tree 18.93 27.87 21.54 3
prop DECO_Fir_Tree 6.08 13.32 14.82 3
prop DECO_Fir_Tree_Big 14.46 29.22 22.37 2
prop DECO_Fir_Tree_Big -6.88 -1.23 9.32 0
prop DECO_Fir_Tree_Big 32.11 41.56 27.83 0
prop DECO_Fir_Tree 36.25 67.84 35.11 3
prop DECO_Fir_Tree 37.82 70.68 37.34 1
prop DECO_Fir_Tree_Big 56.44 95.24 52.95 3
prop DECO_Fir_Tree 48.28 39.54 28.39 0
prop DECO_Fir_Tree_Big 26.74 16.58 18.07 0
prop DECO_Fir_Tree_Big 51.59 107.02 54.66 3
prop DECO_Fir_Tree_Big -4.94 8.09 12.02 1
prop DECO_Fir_Tree 38.29 102.91 53.33 2
prop DECO_Fir_Tree 51.13 82.79 46.37 2
prop DECO_Fir_Tree 37.00 114.59 53.69 1
prop DECO_Fir_Tree 42.31 61.41 33.65 1
prop DECO_Fir_Tree_Big 31.89 13.54 14.16 0
prop DECO_Fir_Tree 4.14 18.00 13.88 1
prop DECO_Fir_Tree 5.64 -6.22 7.97 3
prop DECO_Fir_Tree 38.36 110.79 53.99 2
prop DECO_Fir_Tree_Big 39.71 79.00 46.96 1
prop DECO_Fir_Tree 39.64 83.72 46.15 0
prop DECO_Fir_Tree_Big 32.94 45.95 24.94 1
prop DECO_Fir_Tree 40.71 122.15 52.84 1
prop DECO_Fir_Tree_Big 52.69 110.31 55.02 1
prop DECO_Fir_Tree 49.72 94.12 47.38 1
prop DECO_Fir_Tree 18.10 7.50 15.68 1
prop DECO_Fir_Tree_Big 10.34 7.13 16.40 3
prop DECO_Fir_Tree_Big 41.59 124.45 57.25 3
prop DECO_Fir_Tree 16.47 30.30 22.06 3
prop DECO_Fir_Tree 52.96 120.14 51.82 3
prop DECO_Fir_Tree 53.69 61.18 35.01 2
prop DECO_Fir_Tree_Big 51.34 132.49 57.74 1
prop DECO_Fir_Tree 41.91 134.21 60.07 3
prop DECO_Fir_Tree_Big 36.66 62.48 37.71 2
prop DECO_Fir_Tree 7.84 3.89 13.21 2
prop DECO_Fir_Tree_Big 1.04 20.28 14.37 3
prop DECO_Fir_Tree_Big 49.96 91.34 43.88 0
prop DECO_Fir_Tree_Big 38.65 108.02 51.39 1
prop DECO_Fir_Tree 36.49 130.68 60.64 1
prop DECO_Fir_Tree_Big 37.30 123.06 53.62 2
prop DECO_Fir_Tree_Big 47.87 123.26 53.22 0
prop DECO_Fir_Tree_Big 8.00 0.50 9.89 1
prop DECO_Fir_Tree_Big 48.82 76.75 44.65 0
prop DECO_Fir_Tree 51.50 74.99 44.82 3
prop DECO_Fir_Tree 27.05 24.68 18.49 0
prop DECO_Fir_Tree_Big 50.05 55.15 30.30 2
prop DECO_Fir_Tree 29.04 0.46 16.53 2
prop DECO_Fir_Tree 26.45 40.16 24.07 0
prop DECO_Fir_Tree 49.41 115.37 53.80 0
prop DECO_Fir_Tree -7.42 6.41 14.02 1
prop DECO_Fir_Tree_Big 52.03 93.41 45.01 0
prop DECO_Fir_Tree_Big 52.73 115.42 54.86 1
prop DECO_Fir_Tree_Big 42.56 93.89 49.50 1
prop DECO_Fir_Tree 7.95 13.02 12.61 0
prop DECO_Fir_Tree 11.58 3.40 15.55 3
prop Hill_01_Large 65.54 64.13 5.70 2
prop Hill_01_Large 61.86 84.41 0.64 1
prop Hill_01_Large 59.76 98.02 7.94 2
prop Hill_01_Large 34.50 141.62 6.23 2
prop Hill_01_Large 23.57 148.77 6.37 1
prop Hill_01_Large 16.46 143.11 0.51 0
prop Hill_01_Large 6.36 134.58 8.00 3
prop Hill_01_Large -1.12 124.88 3.25 3
prop Hill_01_Large -6.14 118.03 6.49 0
prop Hill_01_Large -13.85 99.27 4.57 2
prop Hill_01_Large -16.18 79.05 0.70 0
prop Hill_01_Large -16.64 61.16 2.68 3
prop Hill_01_Large -14.05 46.47 4.63 1
prop Hill_01_Large -10.49 28.65 1.42 0
prop Hill_01_Large 13.47 -14.04 0.33 3
prop Hill_01_Large 23.61 -16.40 3.71 1
prop Hill_01_Large 33.82 -10.38 2.19 1
prop Hill_01_Large 40.96 -13.06 5.41 1
prop Hill_01_Large 48.39 -3.23 2.50 1
prop Hill_01_Large 54.13 11.43 7.01 2
prop Hill_01_Large 57.18 27.40 1.41 2
prop Hill_01_Large 64.58 47.98 5.14 2
sign e 23.3 47.6 33.4
woods 123 12 0 -3 hills 4
)PLAN",
R"PLAN(
# 5-4, Home at Last: down out of the hills, through the village on Christmas morning, and up the garden path to his own door.
# Turned naughty: they are all still up, and they line the way. Once more past everything: the bell, the train, the carousel. The garden is his alone.
level 604 like 201 time 1320 face 34 name Home at Last
open
lamps 0.08
fences 0.25
look clearing
base snow
floor -1 -2 3 1 20 d10
floor -2 -1 5 1 20 d10
floor -2 0 5 1 20 d10
floor -2 1 5 1 20 d10
floor -1 2 3 1 20 d10
a -1 1
a 1 1
look forest
log 20.6 0 3.8 0 7.8
line Raven_Elevator -2.5 5.8 23  2.5 5.8 23
hop ground  -0.4 10.4 20
hop ground  0.4 12.4 19.4
b 0.4 12.4
look clearing
floor -1 13.72 3 1 19 d10
floor -3 14.72 7 1 19 d10
floor -3 15.72 7 1 19 d10
floor -3 16.72 7 1 19 d10
floor -3 17.72 7 1 19 d10
floor -1 18.72 3 1 19 d10
save 0 13.72 19
walk Hedgehog -2 16.02 19  2 16.02 19
walk Yeti_Little 2 17.62 19  -2 17.62 19
b -3 16.72
b 3 16.72
a -1 18.72
a 1 18.72
look bare
base stone
road 18.8 4 16.22 15 16.22 d10
prop Tower_Belfry 7 16.22 18.8 1
turn Bell_X 7 16.22 26.4 clear
prop Tower_Belfry 12 16.22 18.8 1
turn Bell_X 12 16.22 26.4 clear
a 4 16.22
a 9.5 16.22
a 15 16.22
look street
floor 16 14.22 1 5 19 d10
floor 17 14.22 1 5 19 d10
floor 18 14.22 1 5 19 d10
floor 19 14.22 1 5 19 d10
floor 20 14.22 1 5 19 d10
save 16 16.22 19
walk Wintertroll 18.6 17.22 19  18.6 15.22 19
b 18 18.22
b 18 14.22
c 20 16.22
look bare
prop Tower_Viaduct 18 21 19 1
prop Tower_Viaduct 18 24 19 1
prop Tower_Viaduct 18 27 19 1
prop Tower_Viaduct 18 30 19 1
prop Tower_Viaduct 18 33 19 1
hop groundS 18 21 20.8
prop Wagon_Red 18 23.1 22.6 0
prop Wagon_Green 18 26.25 22.6 0
prop Wagon_Red 18 29.4 22.6 0
prop Wagon_Green 18 32.55 22.6 0
a 18 24.1
walk PolarBear 18 25.25 22.6  18 27.25 22.6
b 18 26.25
line Raven_Elevator 15.5 30.9 25  20.5 30.9 25
a 18 28.4
a 18 30.4
b 18 32.95
look yard
floor 16 35 6 1 19.4 d10
floor 15 36 8 1 19.4 d10
floor 15 37 8 1 19.4 d10
floor 15 38 8 1 19.4 d10
floor 15 39 8 1 19.4 d10
floor 16 40 6 1 19.4 d10
save 18 35 19.4
walk Wintertroll 16 38.7 19.4  21.4 38.7 19.4  21.4 37.3 19.4  15.6 37.3 19.4  15.6 38.7 19.4  16 38.7 19.4
walk Wintertroll 17.4 38.7 19.4  21.4 38.7 19.4  21.4 37.3 19.4  15.6 37.3 19.4  15.6 38.7 19.4  17.4 38.7 19.4
walk Wintertroll 18.8 38.7 19.4  21.4 38.7 19.4  21.4 37.3 19.4  15.6 37.3 19.4  15.6 38.7 19.4  18.8 38.7 19.4
b 15 36.5
b 22 38
a 18 40
a 20 40
look bare
on Carousel 24.9 37.5 19.8
prop Carousel_Pole 24.9 37.5 19.8 1
look yard
floor 27.8 35.5 1 5 20.1 d10
floor 28.8 35.5 1 5 20.1 d10
floor 29.8 35.5 1 5 20.1 d10
floor 30.8 35.5 1 5 20.1 d10
floor 31.8 35.5 1 5 20.1 d10
save 27.8 37.5 20.1
foe Snowman_Standing 30.8 35.5 20.1 w
walk Wintertroll 30.4 39.5 20.1  30.4 37.1 20.1
b 28.8 39.5
b 28.8 35.5
c 31.8 37.5
look roofs
plat 20.9 29.8 41.4 4
roof house 29.8 42.65 20.9 0 bare
a 29.8 41.65
a 29.8 43.65
hop pillar d10 29.3 45.95 21.9
hop pillar d10 30.3 47.65 22.9
plat 23.7 29.8 49.67 4
roof house 29.8 50.92 23.7 0 bare
line Raven_Elevator 27.3 50.92 26.5  32.3 50.92 26.5
hop pillar d10 29.8 54.22 24.4
look street
floor 28.8 55.34 4 1 24.8 d10
floor 27.8 56.34 6 1 24.8 d10
floor 27.8 57.34 6 1 24.8 d10
floor 27.8 58.34 6 1 24.8 d10
floor 28.8 59.34 4 1 24.8 d10
save 29.8 55.34 24.8
walk Hedgehog 28.8 57.94 24.8  32.8 57.94 24.8
b 27.8 57.34
b 32.8 57.34
a 29.8 59.34
look bare
garland 24.8 33.8 57.34 38.8 57.34
line Raven_Elevator 36.3 59.84 27  36.3 54.84 27
rise Bauble_Float_Red 40.55 57.59 25.1 27.2
rise Bauble_Float_Gold 42.5 57.09 28.7 26.6
garland 27.8 44.15 57.34 47.15 57.34
look street
floor 48.15 55.34 1 4 28.1 d10
floor 49.15 54.34 1 6 28.1 d10
floor 50.15 54.34 1 6 28.1 d10
floor 51.15 54.34 1 6 28.1 d10
floor 52.15 55.34 1 4 28.1 d10
save 48.15 57.34 28.1
walk Hedgehog 50.75 58.34 28.1  50.75 55.34 28.1
foe Snowman_Standing 51.55 54.34 28.1 w
look bare
ride Ice_Floe 53.85 57.34 28.3  57.85 56.14 27.7
line Raven_Elevator 55.85 59.84 30.9  55.85 54.84 30.9
hop iceL  60.45 56.14 28
base snow
floor 61.77 54.14 1 5 28.3 d5 ice
floor 62.77 52.14 1 9 28.3 d5 ice
floor 63.77 52.14 1 9 28.3 d5 ice
floor 64.77 51.14 1 11 28.3 d5 ice
floor 65.77 51.14 1 11 28.3 d5 ice
floor 66.77 51.14 1 11 28.3 d5 ice
floor 67.77 52.14 1 9 28.3 d5 ice
floor 68.77 52.14 1 9 28.3 d5 ice
floor 69.77 54.14 1 5 28.3 d5 ice
save 61.77 56.14 28.3
walk Penguin_Walk_Only 64.37 59.14 28.3  64.37 52.74 28.3  67.77 52.74 28.3  67.77 59.54 28.3  64.37 59.54 28.3  64.37 59.14 28.3
walk Penguin_Walk_Only 64.37 58.14 28.3  64.37 52.74 28.3  67.77 52.74 28.3  67.77 59.54 28.3  64.37 59.54 28.3  64.37 58.14 28.3
walk Penguin_Walk_Only 64.37 57.14 28.3  64.37 52.74 28.3  67.77 52.74 28.3  67.77 59.54 28.3  64.37 59.54 28.3  64.37 57.14 28.3
walk Penguin_Walk_Only 64.37 56.14 28.3  64.37 52.74 28.3  67.77 52.74 28.3  67.77 59.54 28.3  64.37 59.54 28.3  64.37 56.14 28.3
a 65.77 60.14
a 65.77 52.14
a 66.17 56.14
ride Ice_Floe 71.47 56.14 28.5  75.47 57.34 28.7
base stone
look yard
floor 77.17 55.34 1 5 29 d10
floor 78.17 54.34 1 7 29 d10
floor 79.17 54.34 1 7 29 d10
floor 80.17 54.34 1 7 29 d10
floor 81.17 54.34 1 7 29 d10
floor 82.17 55.34 1 5 29 d10
save 77.17 57.34 29
walk Yeti_Little 79.47 59.34 29  79.47 55.34 29
walk Wintertroll 81.07 55.34 29  81.07 59.34 29
look bare
rise Sky_Lantern 83.87 57.34 29.4 31.8
rise Sky_Lantern 85.77 57.34 33.3 31
rise Sky_Lantern 87.67 57.34 32.2 34.6
rise Sky_Lantern 89.57 57.34 36.1 33.8
line Raven_Elevator 85.77 59.84 34  85.77 54.84 34
look yard
floor 91.27 55.34 1 5 35.8 d10
floor 92.27 55.34 1 5 35.8 d10
floor 93.27 55.34 1 5 35.8 d10
floor 94.27 55.34 1 5 35.8 d10
floor 95.27 55.34 1 5 35.8 d10
save 91.27 57.34 35.8
foe Snowman_Standing 94.67 58.34 35.8 w
foe Snowman_Standing 94.67 56.34 35.8 w
look bare
look roofs
plat 36.6 97.17 57.34 4 e
roof house 98.42 57.34 36.6 1 bare
a 98.42 57.34
look bare
hop pillar d10 101.72 57.34 37.2
garland 37.2 102.84 57.34 106.84 57.34
line Raven_Elevator 104.84 59.84 39.4  104.84 54.84 39.4
look yard
floor 107.84 53.34 1 9 37.4 d10
floor 108.84 52.34 1 11 37.4 d10
floor 109.84 52.34 1 11 37.4 d10
floor 110.84 52.34 1 11 37.4 d10
floor 111.84 52.34 1 11 37.4 d10
floor 112.84 52.34 1 11 37.4 d10
floor 113.84 52.34 1 11 37.4 d10
floor 114.84 52.34 1 11 37.4 d10
floor 115.84 53.34 1 9 37.4 d10
save 107.84 57.34 37.4
walk Wintertroll 110.24 60.34 37.4  110.24 54.34 37.4
walk Hedgehog_Giant 112.24 54.34 37.4  112.24 60.34 37.4
walk PolarBear 114.24 60.34 37.4  114.24 54.34 37.4
foe Snowman_Standing 110.84 52.94 37.4 n
foe Snowman_Standing 110.84 61.74 37.4 s
b 112.84 62.34
b 112.84 52.34
b 115.84 59.34
b 115.84 55.34
a 108.84 60.34
a 108.84 54.34
a 112.84 57.34
c 110.84 52.34
prop Fir_Tier_Big 114.84 63.94 40.14 0
prop Fir_Tier_Small 114.84 63.94 43.44 1
prop Fir_Tier_Top 114.84 63.94 45.86 2
prop Fir_Light 116.22 63.94 38.00 0
prop Fir_Light 114.32 65.13 38.50 0
prop Fir_Light 113.74 63.43 39.01 0
prop Fir_Light 115.21 62.87 39.51 0
prop Fir_Light 115.88 64.11 40.01 0
prop Fir_Light 114.90 64.91 40.51 0
prop Fir_Light 114.00 64.22 41.02 0
prop Fir_Light 114.25 63.12 41.52 0
prop Fir_Light 115.38 63.19 42.02 0
prop Fir_Light 115.66 64.17 42.53 0
prop Fir_Light 114.91 64.70 43.03 0
prop Fir_Light 114.23 64.25 43.53 0
prop Fir_Light 114.38 63.56 44.03 0
prop Fir_Light 115.04 63.22 44.54 0
prop Fir_Light 115.50 63.84 45.04 0
prop Fir_Light 115.17 64.43 45.54 0
prop Fir_Light 114.59 64.38 46.05 0
prop Fir_Light 114.42 63.91 46.55 0
prop Fir_Light 114.70 63.63 47.05 0
prop Fir_Light 115.00 63.74 47.55 0
prop Fir_Light 115.02 63.97 48.06 0
prop Fir_Light 114.87 64.04 48.56 0
prop Fir_Bauble_Red 116.14 63.94 38.61 0
prop Fir_Bauble_Gold 113.95 64.75 39.24 0
prop Fir_Bauble_Blue 114.94 62.85 39.87 0
prop Fir_Bauble_Red 115.45 64.73 40.50 0
prop Fir_Bauble_Gold 113.96 63.78 41.13 0
prop Fir_Bauble_Blue 115.68 63.40 41.76 0
prop Fir_Bauble_Red 114.61 64.81 42.39 0
prop Fir_Bauble_Gold 114.47 63.24 43.01 0
prop Fir_Bauble_Blue 115.49 64.18 43.64 0
prop Fir_Bauble_Red 114.29 64.17 44.27 0
prop Fir_Bauble_Gold 115.14 63.29 44.90 0
prop Fir_Bauble_Blue 115.03 64.53 45.53 0
prop Fir_Bauble_Red 114.39 63.68 46.16 0
prop Fir_Bauble_Gold 115.24 63.85 46.79 0
prop Fir_Star 114.84000000000005 63.940000000000005 50.86 2
look bare
garland 37.4 111.84 63.34 111.84 67.34
look clearing
base snow
floor 110.84 68.34 3 1 37.7 d10
floor 109.84 69.34 5 1 37.7 d10
floor 109.84 70.34 5 1 37.7 d10
floor 109.84 71.34 5 1 37.7 d10
floor 110.84 72.34 3 1 37.7 d10
save 111.84 68.34 37.7
a 110.84 71.34
a 112.84 71.34
b 109.84 70.34
b 113.84 70.34
look yard
base stone
floor 110.84 73.34 3 1 38.4 d10
floor 110.84 74.34 3 1 39.1 d10
floor 110.84 75.34 3 1 39.8 d10
floor 110.84 76.34 3 1 40.5 d10
floor 110.84 77.34 3 1 41.2 d10
)PLAN"
R"PLAN(
a @38.4 111.84 73.34
a @39.8 111.84 75.34
a @41.2 111.84 77.34
prop Candle_Tall 110.14 73.34 35.7 1
prop Candle_Tall 110.14 75.34 37.1 1
prop Candle_Tall 110.14 77.34 38.5 0
prop Candle_Tall 113.54 73.34 35.7 0
prop Candle_Tall 113.54 75.34 37.1 1
prop Candle_Tall 113.54 77.34 38.5 0
look clearing
base snow
floor 108 79 9 1 41.5 d10
floor 107 80 11 1 41.5 d10
floor 106 81 13 1 41.5 d10
floor 106 82 13 1 41.5 d10
floor 106 83 13 1 41.5 d10
floor 106 84 13 1 41.5 d10
floor 106 85 13 1 41.5 d10
floor 106 86 13 1 41.5 d10
floor 106 87 13 1 41.5 d10
floor 106 88 13 1 41.5 d10
floor 107 89 11 1 41.5 d10
floor 108 90 9 1 41.5 d10
save 112 79.5 41.5
prop Santa_House 112.00 86.90 41.52 0
look bare
pad Toy_Drum 117.5 81.7 42.4
on Gift_Santa 116.6 84.3 47.36
on Wreath 116.2 86.8 49  115.6 88.7 50.7
a 109 80.5
a 115 80.5
a 107 84.5
a 108 88.5
b 107 87.5
b 117 88.5
b 116.2 86.8
b 116.6 84.3
c 115.6 88.7
c 110 81.5
exit 113.1 87.45 52.1
prop Fir_Tier_Big 107.40 85.10 41.20 0
prop Fir_Tier_Small 107.40 85.10 44.20 1
prop Fir_Tier_Top 107.40 85.10 46.40 2
prop Fir_Light 108.72 85.10 39.40 0
prop Fir_Light 106.90 86.24 39.86 0
prop Fir_Light 106.34 84.61 40.31 0
prop Fir_Light 107.76 84.06 40.77 0
prop Fir_Light 108.41 85.27 41.23 0
prop Fir_Light 107.46 86.05 41.69 0
prop Fir_Light 106.42 85.43 42.14 0
prop Fir_Light 106.84 84.32 42.60 0
prop Fir_Light 107.92 84.38 43.06 0
prop Fir_Light 108.18 85.32 43.51 0
prop Fir_Light 107.47 85.83 43.97 0
prop Fir_Light 106.81 85.40 44.43 0
prop Fir_Light 106.80 84.60 44.89 0
prop Fir_Light 107.59 84.42 45.34 0
prop Fir_Light 108.03 85.00 45.80 0
prop Fir_Light 107.71 85.56 46.26 0
prop Fir_Light 107.16 85.52 46.71 0
prop Fir_Light 106.99 85.08 47.17 0
prop Fir_Light 107.26 84.79 47.63 0
prop Fir_Light 107.56 84.90 48.09 0
prop Fir_Light 107.58 85.13 48.54 0
prop Fir_Light 107.44 85.21 49.00 0
prop Fir_Bauble_Red 108.65 85.10 39.99 0
prop Fir_Bauble_Gold 106.54 85.88 40.56 0
prop Fir_Bauble_Blue 107.49 84.04 41.13 0
prop Fir_Bauble_Red 107.99 85.87 41.70 0
prop Fir_Bauble_Gold 106.38 84.92 42.27 0
prop Fir_Bauble_Blue 108.20 84.59 42.84 0
prop Fir_Bauble_Red 107.18 85.92 43.41 0
prop Fir_Bauble_Gold 107.05 84.43 43.99 0
prop Fir_Bauble_Blue 108.03 85.33 44.56 0
prop Fir_Bauble_Red 106.69 85.39 45.13 0
prop Fir_Bauble_Gold 107.69 84.49 45.70 0
prop Fir_Bauble_Blue 107.58 85.66 46.27 0
prop Fir_Bauble_Red 106.97 84.85 46.84 0
prop Fir_Bauble_Gold 107.79 85.01 47.41 0
prop Fir_Star 107.4 85.1 51.40 2
prop Candle 110.4 81.1 41.5 0
prop Candle 113.6 81.1 41.5 0
fill
prop House_Deco_05 100.54 76.46 34.82 1
prop House_Deco_03 79.23 47.97 22.13 2
prop House_Deco_03 113.51 48.17 31.88 3
prop House_Deco_05 31.81 63.03 16.50 0
prop House_Deco_04 83.83 62.84 23.48 3
prop House_Deco_04 69.70 44.81 22.52 0
prop House_Deco_04 107.04 48.99 31.10 0
prop House_Deco_03 20.52 8.63 10.77 1
prop House_Deco_01 124.41 81.47 34.19 2
prop House_Deco_03 86.95 53.33 22.94 1
prop House_Deco_04 90.44 48.97 25.62 2
prop House_Deco_05 2.43 24.27 13.49 1
prop House_Deco_02 27.36 66.88 18.30 2
prop House_Deco_01 1.46 -8.86 11.07 0
prop House_Deco_02 13.92 22.34 15.64 3
prop House_Deco_02 102.30 73.07 31.34 3
prop House_Deco_03 123.73 78.15 31.06 0
prop House_Deco_04 9.72 29.53 12.65 3
prop House_Deco_02 48.47 64.66 18.98 1
prop House_Deco_03 -9.13 24.20 13.02 0
prop House_Deco_03 73.46 64.98 23.74 1
prop House_Deco_02 106.47 66.00 29.57 1
prop House_Deco_02 62.47 46.18 18.04 2
prop House_Deco_03 37.33 35.58 11.26 3
prop House_Deco_04 119.37 75.42 34.08 0
prop House_Deco_04 114.97 96.71 34.59 3
prop House_Deco_03 13.20 43.12 10.89 1
prop House_Deco_02 38.41 29.56 10.65 1
prop House_Deco_04 41.18 52.13 21.90 2
prop House_Deco_01 38.06 63.24 15.22 0
prop House_Deco_01 120.14 49.45 27.86 2
prop House_Deco_04 110.67 94.33 34.23 1
prop House_Deco_01 -7.71 -1.36 14.23 3
prop House_Deco_05 100.39 85.96 31.56 0
prop House_Deco_05 101.05 49.00 30.25 3
prop House_Deco_05 116.34 93.61 33.49 1
prop House_Deco_05 37.05 46.73 16.66 1
prop House_Deco_02 -4.94 10.10 9.33 0
prop House_Deco_04 46.13 62.23 22.61 0
prop House_Deco_04 6.32 -1.76 12.27 2
prop DECO_Fir_Tree 115.90 75.79 36.05 3
prop DECO_Fir_Tree 28.18 62.01 17.19 2
prop DECO_Fir_Tree_Big 26.56 12.36 11.43 2
prop DECO_Fir_Tree 12.13 23.62 13.75 2
prop DECO_Fir_Tree -7.10 -3.59 14.40 2
prop DECO_Fir_Tree 75.70 61.55 25.61 2
prop DECO_Fir_Tree 54.22 53.63 22.13 1
prop DECO_Fir_Tree 122.13 87.08 35.44 3
prop DECO_Fir_Tree_Big 101.94 61.73 31.80 2
prop DECO_Fir_Tree 105.34 53.27 32.34 3
prop DECO_Fir_Tree_Big 2.96 9.84 14.00 3
prop DECO_Fir_Tree 74.04 46.56 20.82 0
prop DECO_Fir_Tree 58.21 46.27 22.35 2
prop DECO_Fir_Tree_Big 23.97 64.80 16.97 2
prop DECO_Fir_Tree 7.15 37.95 14.85 1
prop DECO_Fir_Tree_Big 60.83 50.48 22.42 3
prop DECO_Fir_Tree_Big 21.54 28.58 15.76 1
prop DECO_Fir_Tree_Big 98.35 62.77 31.74 2
prop DECO_Fir_Tree_Big 122.37 49.85 34.01 3
prop DECO_Fir_Tree_Big 117.62 63.82 31.73 1
prop DECO_Fir_Tree_Big 121.25 81.11 34.64 3
prop DECO_Fir_Tree 15.57 46.98 14.06 1
prop DECO_Fir_Tree 122.25 54.36 32.74 1
prop DECO_Fir_Tree 11.16 41.41 13.60 1
prop DECO_Fir_Tree 98.74 82.25 38.43 2
prop DECO_Fir_Tree 103.23 90.22 38.13 3
prop DECO_Fir_Tree_Big 64.26 66.82 23.08 2
prop DECO_Fir_Tree_Big 101.18 80.69 37.57 3
prop DECO_Fir_Tree_Big 37.95 42.31 14.65 1
prop DECO_Fir_Tree 71.00 49.99 20.51 3
prop DECO_Fir_Tree -3.89 -3.50 16.46 0
prop DECO_Fir_Tree_Big -2.42 7.40 16.89 2
prop DECO_Fir_Tree 4.85 -8.46 15.02 1
prop DECO_Fir_Tree_Big 22.12 43.09 14.27 2
prop DECO_Fir_Tree_Big 9.49 9.10 12.48 1
prop DECO_Fir_Tree_Big 119.43 94.74 33.56 3
prop DECO_Fir_Tree_Big 54.12 64.64 21.59 0
prop DECO_Fir_Tree 36.04 43.40 15.16 1
prop DECO_Fir_Tree_Big 7.70 23.34 11.20 0
prop DECO_Fir_Tree_Big 15.97 9.11 11.09 3
prop DECO_Fir_Tree_Big 33.99 34.30 15.88 3
prop DECO_Fir_Tree -7.31 14.82 14.38 3
prop DECO_Fir_Tree_Big 41.35 63.64 17.41 3
prop DECO_Fir_Tree_Big 75.91 50.24 22.71 1
prop DECO_Fir_Tree_Big 80.23 64.62 21.50 1
prop DECO_Fir_Tree 81.72 50.73 23.42 3
prop DECO_Fir_Tree 23.13 21.89 11.50 2
prop DECO_Fir_Tree 90.07 63.67 32.28 3
prop DECO_Fir_Tree 51.86 50.15 22.47 1
prop DECO_Fir_Tree 118.92 52.69 34.00 2
prop DECO_Fir_Tree 13.93 29.73 15.31 0
prop DECO_Fir_Tree_Big 119.31 58.15 33.16 2
prop DECO_Fir_Tree_Big 26.95 27.68 14.17 1
prop DECO_Fir_Tree 7.14 13.62 11.69 2
prop DECO_Fir_Tree_Big 2.58 20.64 12.60 0
prop DECO_Fir_Tree_Big 64.08 43.91 22.04 1
prop DECO_Fir_Tree_Big 22.60 7.68 14.89 0
prop DECO_Fir_Tree 67.30 65.81 23.93 3
prop DECO_Fir_Tree -0.52 25.09 14.96 0
prop DECO_Fir_Tree -4.68 3.00 16.00 1
prop DECO_Fir_Tree_Big 33.82 50.11 17.95 1
prop DECO_Fir_Tree_Big 68.58 47.06 24.26 2
prop DECO_Fir_Tree 20.97 26.79 12.81 3
prop DECO_Fir_Tree_Big 10.90 45.16 15.46 2
prop DECO_Fir_Tree_Big 6.19 4.49 14.66 2
prop DECO_Fir_Tree 7.10 1.33 13.26 2
prop DECO_Fir_Tree 101.41 91.08 34.64 3
prop DECO_Fir_Tree_Big 30.55 65.38 21.39 0
prop DECO_Fir_Tree -7.90 -5.47 13.88 0
prop DECO_Fir_Tree 103.29 78.00 34.19 3
prop Hill_01_Large 130.98 41.50 5.29 3
prop Hill_01_Large 132.94 59.03 3.49 3
prop Hill_01_Large 122.37 67.28 5.13 2
prop Hill_01_Large 89.66 97.67 5.26 2
prop Hill_01_Large 77.04 98.85 1.62 3
prop Hill_01_Large 58.58 102.19 6.67 1
prop Hill_01_Large 44.28 101.02 4.52 3
prop Hill_01_Large 21.72 99.84 9.74 3
prop Hill_01_Large 9.85 87.68 6.09 2
prop Hill_01_Large 2.05 80.10 7.55 3
prop Hill_01_Large -10.07 72.13 8.50 0
prop Hill_01_Large -19.53 55.63 9.52 2
prop Hill_01_Large -20.32 46.55 2.09 1
prop Hill_01_Large -16.91 32.10 4.75 1
prop Hill_01_Large 15.67 -2.14 3.09 2
prop Hill_01_Large 25.06 -8.77 7.46 1
prop Hill_01_Large 43.94 -17.92 6.28 3
prop Hill_01_Large 59.70 -12.61 0.44 1
prop Hill_01_Large 76.45 -12.58 0.64 0
prop Hill_01_Large 92.22 -7.29 2.46 0
prop Hill_01_Large 106.53 -0.48 8.56 0
prop Hill_01_Large 110.91 5.48 5.47 2
prop Hill_01_Large 122.19 15.10 7.17 2
prop Hill_01_Large 131.37 32.99 3.32 2
prop Smoke 100.54 76.46 41.50 1
prop Smoke 31.81 63.03 24.80 2
prop Smoke 107.04 48.99 37.40 0
prop Smoke 86.95 53.33 32.20 1
prop Smoke 27.36 66.88 24.80 1
prop Smoke 102.30 73.07 37.70 1
prop Smoke 48.47 64.66 28.10 3
prop Smoke 106.47 66.00 37.40 1
prop Smoke 119.37 75.42 41.50 2
prop Smoke 38.41 29.56 20.10 2
prop Smoke 120.14 49.45 37.40 3
prop Smoke 100.39 85.96 41.50 0
prop Smoke 37.05 46.73 22.90 3
prop Smoke 6.32 -1.76 20.00 1
sign e 29.8 54.6 24.4
sign n 115.7 80.0 41.5
woods 124 12 0 -3 hills 4
)PLAN",
