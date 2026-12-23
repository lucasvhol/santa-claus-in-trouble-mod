// The Long Way Home, chapter 4, "Northern Lights": the toy town by night, when nobody works and everything runs: the gate, the clockwork, the fair, the factory.
// Written by a generator that walks the way (kept with the pictures of the levels, not in this repository): the numbers are its own.
R"PLAN(
# 4-1, Nutcracker Gate: the road into the toy town, past the two old guards, over blocks and boxes to their brothers at the inner gate.
# Turned naughty: the jacks. They leap out of their boxes exactly where he wants to walk.
level 601 like 501 time 1140 face 16 name Nutcracker Gate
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
look bare
on Toy_Block_D -0.3 3.7 11.5
prop Toy_Block_C -0.30 3.70 8.65 1
prop Toy_Block_D -0.30 3.70 5.80 2
prop Toy_Block_A -0.30 3.70 2.95 3
on Toy_Block_C 0.3 5.4 13
prop Toy_Block_D 0.30 5.40 10.15 1
prop Toy_Block_A 0.30 5.40 7.30 2
prop Toy_Block_B 0.30 5.40 4.45 3
on Toy_Block_A -0.3 7.1 14.5
prop Toy_Block_A -0.30 7.10 11.65 1
prop Toy_Block_B -0.30 7.10 8.80 2
prop Toy_Block_C -0.30 7.10 5.95 3
a -0.3 3.7
a 0.3 5.4
a -0.3 7.1
look clearing
floor -1 8.2 4 1 15.1 d9
floor -2 9.2 6 1 15.1 d9
floor -2 10.2 6 1 15.1 d9
floor -2 11.2 6 1 15.1 d9
floor -1 12.2 4 1 15.1 d9
save 0 8.2 15.1
walk Wintertroll -1 10.8 15.1  3 10.8 15.1
b -2 10.2
b 3 9.2
a 0 12.2
look bare
road 15.1 4 10.2 6 10.2 d9
jack 7 10.2 15.1
road 17.8 8 10.2 10 10.2 d9
a 9 10.2
garland 17.8 11 10.2 15 10.2
line Raven_Elevator 13 12.7 20  13 7.7 20
look street
base stone
road 18 16 10.2 24 10.2 d9
prop Nutcracker_Giant 20 12.55 17.4 3
prop Nutcracker_Giant 20 7.85 17.4 3
a 17 10.2
a 20 10.2
a 23 10.2
b 18.5 10.2
b 21.5 10.2
floor 25 6.2 1 9 18.4 d9
floor 26 5.2 1 11 18.4 d9
floor 27 5.2 1 11 18.4 d9
floor 28 5.2 1 11 18.4 d9
floor 29 5.2 1 11 18.4 d9
floor 30 5.2 1 11 18.4 d9
floor 31 5.2 1 11 18.4 d9
floor 32 5.2 1 11 18.4 d9
floor 33 6.2 1 9 18.4 d9
save 9.0 10.2 17.8
save 25 10.2 18.4
prop Nutcracker 32.4 14.5 18.4 3
prop Nutcracker 32.4 5.6 18.4 3
prop Nutcracker 25.6 14.5 18.4 1
prop Nutcracker 25.6 5.6 18.4 1
walk Hedgehog_Giant 29 13.2 18.4  29 7.2 18.4
walk Wintertroll 27 13.2 18.4  27 7.2 18.4
walk Wintertroll 31.4 7.2 18.4  31.4 13.2 18.4
foe Snowman_Standing 30.2 5.8 18.4 n
b 29 15.2
b 29 5.2
b 33 12.2
b 33 8.2
a 26 13.2
a 26 7.2
a 30 10.2
c 28 15.2
look bare
base snow
road 18.4 29 16.2 29 17.2 d9
a 29 16.2
jack 29 18.2 18.4
road 21.1 29 19.2 29 20.2 d9
a 29 19.2
jack 29 21.2 21.1
road 23.8 29 22.2 29 23.2 d9
a 29 22.2
jack 29 24.2 23.8
look clearing
floor 27 25.2 5 1 26.5 d9
floor 27 26.2 5 1 26.5 d9
floor 27 27.2 5 1 26.5 d9
floor 27 28.2 5 1 26.5 d9
floor 27 29.2 5 1 26.5 d9
save 29 25.2 26.5
foe Snowman_Standing 31 28.2 26.5 s
walk Yeti_Little 27 27.8 26.5  29.4 27.8 26.5
b 27 26.2
b 31 26.2
c 29 29.2
look bare
rise Bauble_Float_Red 28.75 30.95 26.8 28.9
rise Bauble_Float_Gold 29.25 32.9 30.4 28.3
rise Bauble_Float_Blue 28.75 34.85 29.8 31.9
line Raven_Elevator 26.5 32.9 32.6  31.5 32.9 32.6
look clearing
floor 28 36.5 3 1 30.6 d9
floor 26 37.5 7 1 30.6 d9
floor 26 38.5 7 1 30.6 d9
floor 26 39.5 7 1 30.6 d9
floor 26 40.5 7 1 30.6 d9
floor 28 41.5 3 1 30.6 d9
save 29 36.5 30.6
walk Wintertroll 27 38.8 30.6  31 38.8 30.6
walk Hedgehog 31 40.4 30.6  27 40.4 30.6
b 26 39.5
b 32 39.5
a 28 41.5
a 30 41.5
look bare
on Toy_Block_A 33.7 39.3 32.1
prop Toy_Block_C 33.70 39.30 29.25 1
prop Toy_Block_D 33.70 39.30 26.40 2
prop Toy_Block_A 33.70 39.30 23.55 3
on Toy_Block_C 35.4 38.7 33.6
prop Toy_Block_D 35.40 38.70 30.75 1
prop Toy_Block_A 35.40 38.70 27.90 2
prop Toy_Block_B 35.40 38.70 25.05 3
on Toy_Block_B 37.1 39.3 35.1
prop Toy_Block_A 37.10 39.30 32.25 1
prop Toy_Block_B 37.10 39.30 29.40 2
prop Toy_Block_C 37.10 39.30 26.55 3
a 33.7 39.3
a 37.1 39.3
b 35.4 38.7
road 35.7 38.2 39 40.2 39 d9
jack 41.2 39 35.7
road 38.4 42.2 39 45.2 39 d9
a 43.2 39
a 45.2 39
garland 38.4 46.2 39 50.2 39
line Raven_Elevator 48.2 41.5 40.6  48.2 36.5 40.6
look clearing
floor 51.2 37 1 4 38.7 d9
floor 52.2 36 1 6 38.7 d9
floor 53.2 36 1 6 38.7 d9
floor 54.2 36 1 6 38.7 d9
floor 55.2 37 1 4 38.7 d9
save 51.2 39 38.7
walk PolarBear 53.8 40 38.7  53.8 36 38.7
b 53.2 41
b 52.2 36
c 55.2 39
look bare
rise Bauble_Float_Red 52.95 42.75 39 41.1
rise Bauble_Float_Gold 53.45 44.7 42.6 40.5
look clearing
floor 52.2 46.35 4 1 42 d9
floor 51.2 47.35 6 1 42 d9
floor 51.2 48.35 6 1 42 d9
floor 51.2 49.35 6 1 42 d9
floor 52.2 50.35 4 1 42 d9
save 53.2 46.35 42
walk Wintertroll 52.2 48.95 42  55.2 48.95 42
foe Snowman_Standing 55.2 49.75 42 s
look bare
road 42 53.2 51.35 53.2 53.35 d9
a 53.2 52.35
jack 53.2 54.35 42
road 44.7 53.2 55.35 53.2 57.35 d9
a 53.2 56.35
jack 53.2 58.35 44.7
look clearing
floor 52.2 59.35 4 1 47.4 d9
floor 51.2 60.35 6 1 47.4 d9
floor 51.2 61.35 6 1 47.4 d9
floor 51.2 62.35 6 1 47.4 d9
floor 51.2 63.35 6 1 47.4 d9
floor 52.2 64.35 4 1 47.4 d9
save 53.2 59.35 47.4
walk Hedgehog 52.2 61.65 47.4  55.2 61.65 47.4
walk Yeti_Little 55.2 63.25 47.4  52.2 63.25 47.4
look bare
garland 47.4 53.2 65.35 53.2 70.35
line Raven_Elevator 50.7 67.85 49.6  55.7 67.85 49.6
on Toy_Block_A 52.9 72.05 48.9
prop Toy_Block_C 52.90 72.05 46.05 1
prop Toy_Block_D 52.90 72.05 43.20 2
prop Toy_Block_A 52.90 72.05 40.35 3
on Toy_Block_D 53.5 73.75 50.4
prop Toy_Block_D 53.50 73.75 47.55 1
prop Toy_Block_A 53.50 73.75 44.70 2
prop Toy_Block_B 53.50 73.75 41.85 3
on Toy_Block_B 52.9 75.45 51.9
prop Toy_Block_A 52.90 75.45 49.05 1
prop Toy_Block_B 52.90 75.45 46.20 2
prop Toy_Block_C 52.90 75.45 43.35 3
a 52.9 72.05
a 52.9 75.45
look clearing
floor 51.2 76.55 5 1 51.6 d9
floor 50.2 77.55 7 1 51.6 d9
floor 50.2 78.55 7 1 51.6 d9
floor 50.2 79.55 7 1 51.6 d9
floor 50.2 80.55 7 1 51.6 d9
floor 51.2 81.55 5 1 51.6 d9
save 53.2 76.55 51.6
walk Hedgehog_Giant 51.2 79.05 51.6  55.2 79.05 51.6
on Toy_Block_B 50.8 81.05 54.45
on Toy_Block_D 55.8 81.05 54.45
b 50.8 81.05
b 55.8 81.05
b 50.2 78.55
a 56.2 79.05
a 53.2 78.05
look bare
pad Toy_Drum 53.2 83.05 52.2
look clearing
floor 51.2 84.15 5 1 56.6 d9
floor 51.2 85.15 5 1 56.6 d9
floor 51.2 86.15 5 1 56.6 d9
floor 51.2 87.15 5 1 56.6 d9
walk Wintertroll 52.2 87.05 56.6  54.2 87.05 56.6
a 51.2 85.65
a 55.2 85.65
look bare
pad Toy_Drum 53.2 88.65 57.2
look clearing
floor 51.2 89.75 5 1 61.6 d9
floor 51.2 90.75 5 1 61.6 d9
floor 51.2 91.75 5 1 61.6 d9
floor 51.2 92.75 5 1 61.6 d9
save 53.2 89.75 61.6
foe Snowman_Standing 55.2 92.25 61.6 s
b 51.2 91.25
b 55.2 90.25
c 52.2 92.25
look bare
road 61.8 53.2 93.75 53.2 96.75 d9
a 53.2 94.75
a 53.2 96.75
on Toy_Block_D 52.9 98.45 63.2
prop Toy_Block_C 52.90 98.45 60.35 1
prop Toy_Block_D 52.90 98.45 57.50 2
prop Toy_Block_A 52.90 98.45 54.65 3
on Toy_Block_B 53.5 100.15 64.6
prop Toy_Block_D 53.50 100.15 61.75 1
prop Toy_Block_A 53.50 100.15 58.90 2
prop Toy_Block_B 53.50 100.15 56.05 3
look street
base stone
floor 51 102 5 1 64.3 d9
floor 51 103 5 1 64.3 d9
floor 51 104 5 1 64.3 d9
floor 51 105 5 1 64.3 d9
save 53 102 64.3
foe Snowman_Standing 52 104.5 64.3 s
foe Snowman_Standing 54 104.5 64.3 s
a 51 103.5
a 55 103.5
floor 52 106 3 1 65.3 d9
floor 52 107 3 1 66.3 d9
floor 52 108 3 1 67.3 d9
floor 52 109 3 1 68.3 d9
floor 52 110 3 1 69.3 d9
)PLAN"
R"PLAN(
a @65.3 53 106
a @67.3 53 108
a @69.3 53 110
floor 51 111 5 1 69.5 d9
floor 51 112 5 1 69.5 d9
floor 51 113 5 1 69.5 d9
floor 51 114 5 1 69.5 d9
floor 51 115 5 1 69.5 d9
prop Nutcracker_Giant 48.8 113.6 68.9 2
prop Nutcracker_Giant 57.2 113.6 68.9 2
exit 53 113 69.5
b 51 113
b 55 113
a 52 115
a 54 115
c 53 115
fill
prop DECO_Fir_Tree_Big 5.78 0.95 4.50 0
prop DECO_Fir_Tree 50.15 95.63 57.50 2
prop DECO_Fir_Tree 45.67 102.84 61.95 2
prop DECO_Fir_Tree_Big 35.75 44.35 29.54 1
prop DECO_Fir_Tree 62.48 74.11 46.95 1
prop DECO_Fir_Tree 50.90 119.75 63.61 1
prop DECO_Fir_Tree_Big 34.26 2.42 16.39 1
prop DECO_Fir_Tree_Big 46.37 61.54 43.40 2
prop DECO_Fir_Tree 43.79 48.32 36.81 1
prop DECO_Fir_Tree 0.80 -6.56 5.13 0
prop DECO_Fir_Tree 60.09 76.60 47.14 1
prop DECO_Fir_Tree 44.83 31.46 35.79 2
prop DECO_Fir_Tree 61.99 32.87 35.83 2
prop DECO_Fir_Tree_Big 24.26 29.62 20.97 3
prop DECO_Fir_Tree -3.62 5.56 12.51 3
prop DECO_Fir_Tree 20.55 0.55 15.34 2
prop DECO_Fir_Tree_Big 63.25 51.77 36.29 0
prop DECO_Fir_Tree_Big 61.50 79.18 49.60 2
prop DECO_Fir_Tree 58.77 59.31 45.45 2
prop DECO_Fir_Tree 60.70 97.16 58.97 1
prop DECO_Fir_Tree_Big 57.43 68.23 44.23 1
prop DECO_Fir_Tree 60.07 88.59 59.28 2
prop DECO_Fir_Tree 35.49 16.18 13.38 0
prop DECO_Fir_Tree_Big 19.39 37.91 29.19 3
prop DECO_Fir_Tree_Big 26.31 18.22 15.85 0
prop DECO_Fir_Tree_Big 42.49 45.65 36.79 1
prop DECO_Fir_Tree -4.82 15.55 9.20 2
prop DECO_Fir_Tree_Big 46.58 91.03 57.12 3
prop DECO_Fir_Tree_Big 56.68 33.24 33.80 0
prop DECO_Fir_Tree_Big 46.24 46.50 37.35 1
prop DECO_Fir_Tree_Big 58.11 83.03 50.92 1
prop DECO_Fir_Tree_Big 42.90 81.05 50.27 3
prop DECO_Fir_Tree_Big 49.12 51.15 40.01 2
prop DECO_Fir_Tree_Big 20.95 33.10 25.77 1
prop DECO_Fir_Tree 20.06 40.30 25.10 1
prop DECO_Fir_Tree_Big 34.39 46.91 24.91 0
prop DECO_Fir_Tree_Big 47.02 54.62 37.80 0
prop DECO_Fir_Tree_Big 24.60 44.57 27.03 1
prop DECO_Fir_Tree_Big 57.65 57.33 42.39 0
prop DECO_Fir_Tree 6.27 4.68 12.71 3
prop DECO_Fir_Tree_Big 46.03 113.10 64.53 0
prop DECO_Fir_Tree 8.16 0.52 7.58 0
prop DECO_Fir_Tree_Big 14.86 3.43 15.79 2
prop DECO_Fir_Tree_Big 56.48 29.68 32.80 1
prop DECO_Fir_Tree_Big 34.10 -2.18 14.49 1
prop DECO_Fir_Tree 44.16 73.00 47.03 2
prop DECO_Fir_Tree 7.02 15.64 10.70 0
prop DECO_Fir_Tree -5.96 8.41 11.71 3
prop DECO_Fir_Tree 50.80 28.79 36.73 0
prop DECO_Fir_Tree 25.35 21.47 18.58 3
prop DECO_Fir_Tree 43.78 34.44 34.65 3
prop DECO_Fir_Tree 60.41 84.03 53.88 3
prop DECO_Fir_Tree_Big 9.13 4.39 13.14 1
prop DECO_Fir_Tree_Big 24.11 -1.54 16.25 1
prop DECO_Fir_Tree_Big 40.10 32.41 31.13 2
prop DECO_Fir_Tree 37.99 43.94 32.65 3
prop DECO_Fir_Tree_Big 40.78 14.65 16.67 3
prop DECO_Fir_Tree_Big 35.23 34.35 32.57 0
prop DECO_Fir_Tree 59.15 98.56 59.75 0
prop DECO_Fir_Tree 62.34 113.28 66.26 0
prop DECO_Fir_Tree 4.82 -0.95 8.01 2
prop DECO_Fir_Tree 59.18 37.17 36.23 2
prop DECO_Fir_Tree 63.38 57.73 44.43 3
prop DECO_Fir_Tree 35.63 4.63 17.30 1
prop DECO_Fir_Tree_Big 4.50 -8.30 5.82 2
prop DECO_Fir_Tree_Big 34.63 20.58 20.03 3
prop DECO_Fir_Tree_Big 38.75 28.67 24.29 2
prop DECO_Fir_Tree 62.21 76.76 47.45 1
prop DECO_Fir_Tree 58.53 116.18 64.15 3
prop DECO_Fir_Tree_Big 40.58 11.50 12.40 0
prop DECO_Fir_Tree 63.67 46.85 39.71 2
prop DECO_Fir_Tree_Big 63.18 87.34 50.70 3
prop DECO_Fir_Tree_Big 33.18 32.92 24.43 1
prop DECO_Fir_Tree_Big 54.02 122.78 63.96 1
prop DECO_Fir_Tree 45.72 117.68 64.48 2
prop DECO_Fir_Tree_Big 18.17 39.56 29.51 3
prop DECO_Fir_Tree_Big 60.10 51.90 36.02 0
prop DECO_Fir_Tree_Big 45.86 82.10 48.51 0
prop DECO_Fir_Tree 59.98 72.97 47.00 1
prop DECO_Fir_Tree_Big 8.62 -5.45 6.43 0
prop DECO_Fir_Tree 32.17 0.07 14.45 3
prop DECO_Fir_Tree_Big 45.63 77.37 48.38 0
prop DECO_Fir_Tree_Big 4.95 18.18 14.02 1
prop DECO_Fir_Tree 29.84 -2.70 14.89 1
prop DECO_Fir_Tree_Big 21.73 27.30 24.29 2
prop DECO_Fir_Tree_Big 60.91 62.50 42.99 2
prop DECO_Fir_Tree_Big 6.42 -5.97 6.65 0
prop DECO_Fir_Tree_Big 59.23 39.26 35.21 2
prop DECO_Fir_Tree 10.86 3.22 15.75 0
prop DECO_Fir_Tree_Big 6.75 -2.95 4.70 2
prop Hill_01_Large 70.07 53.19 2.48 2
prop Hill_01_Large 72.66 68.17 2.89 3
prop Hill_01_Large 68.70 86.45 1.39 1
prop Hill_01_Large 65.91 97.72 -1.52 1
prop Hill_01_Large 39.20 124.14 5.79 2
prop Hill_01_Large 31.09 132.44 4.82 3
prop Hill_01_Large 21.79 134.75 -1.18 2
prop Hill_01_Large 10.87 122.28 1.00 3
prop Hill_01_Large 3.99 120.44 2.80 0
prop Hill_01_Large -2.38 115.18 1.21 1
prop Hill_01_Large -11.77 99.61 5.96 2
prop Hill_01_Large -15.78 87.79 0.03 3
prop Hill_01_Large -14.72 71.39 0.90 2
prop Hill_01_Large -20.61 57.71 2.79 0
prop Hill_01_Large -16.69 43.52 -1.80 2
prop Hill_01_Large -14.26 24.94 1.37 1
prop Hill_01_Large -10.99 15.32 2.86 2
prop Hill_01_Large 12.40 -10.04 -0.15 0
prop Hill_01_Large 21.70 -20.70 3.20 1
prop Hill_01_Large 33.34 -18.50 0.51 1
prop Hill_01_Large 42.92 -11.63 0.49 3
prop Hill_01_Large 49.37 -11.29 5.90 1
prop Hill_01_Large 56.44 1.40 4.33 3
prop Hill_01_Large 63.22 16.45 4.54 2
prop Hill_01_Large 70.42 26.52 4.55 1
prop Hill_01_Large 69.94 41.65 2.37 3
prop Mountain_Large 81.76 62.72 4.00 3
prop Mountain_Large 79.18 86.77 7.77 2
prop Mountain_Large 67.82 110.20 11.70 3
prop Mountain_Large 49.00 130.27 3.37 0
prop Mountain_Large 27.89 135.17 2.63 0
prop Mountain_Large 11.02 137.50 9.88 3
prop Mountain_Large -14.13 106.80 10.69 2
prop Mountain_Large -21.96 89.33 5.30 0
prop Mountain_Large -26.89 51.52 2.69 1
prop Mountain_Large -23.38 25.05 8.12 1
prop Mountain_Large 3.40 -14.04 7.01 1
prop Mountain_Large 26.83 -31.81 5.14 0
prop Mountain_Large 46.22 -20.12 4.38 2
prop Mountain_Large 65.04 -2.76 11.19 2
prop Mountain_Large 77.23 16.45 8.84 3
prop Gift_Deco_Red 59.93 65.10 48.01 1
prop Gift_Deco_Red 48.61 32.39 39.18 2
prop Gift_Deco_Red 7.65 -1.10 8.93 0
prop Gift_Deco_Red 58.69 38.88 37.81 0
prop Gift_Deco_Red 47.67 52.76 42.62 0
prop Gift_Deco_Red 58.46 111.72 70.97 1
prop Gift_Deco_Red 52.88 118.63 70.87 3
prop Gift_Deco_Blue 38.04 35.66 35.89 1
prop Gift_Deco_Blue 50.53 31.91 39.01 2
prop Gift_Deco_Blue 44.92 44.67 37.82 1
prop Gift_Deco_Blue -6.61 7.72 13.13 3
prop Gift_Deco_Blue 37.54 43.99 33.78 3
prop Gift_Deco_Blue 45.93 62.91 47.20 1
prop Gift_Deco_Blue 46.73 50.12 41.21 1
prop Candy_Cane_Tall 39.86 42.22 36.02 0
prop Candy_Cane_Tall 57.21 56.56 48.84 0
prop Candy_Cane_Tall 19.06 17.80 16.39 1
prop Candy_Cane_Tall 35.25 1.39 18.37 2
prop Candy_Cane_Tall 46.05 101.13 63.69 1
prop Candy_Cane_Tall 56.10 119.18 70.46 2
prop Candy_Cane_Tall 46.40 76.75 51.25 2
prop Candy_Cane_Tall 12.39 5.34 17.44 1
prop Candy_Cane_Tall 45.55 87.70 56.73 2
prop Candy_Cane_Tall 57.89 98.99 65.16 3
prop Candy_Cane_Tall 43.46 34.96 39.59 1
prop Candy_Cane_Tall 23.95 43.17 31.11 1
sign e -0.3 7.4 14.5
woods 111 16 0 -4 hills 4
)PLAN",
R"PLAN(
# 4-2, Sleeping Cogwheels: through the clockwork of the old works, wheel after wheel, up to the great blades on the roof.
# Turned naughty: the clockwork was asleep. It starts as soon as somebody steps on it.
level 602 like 502 time 1140 face 12 name Sleeping Cogwheels
open
lamps 0.06
fences 0.1
look works
base iron
floor -2 -2 5 1 14 d11
floor -2 -1 5 1 14 d11
floor -2 0 5 1 14 d11
floor -2 1 5 1 14 d11
floor -2 2 5 1 14 d11
a -1 1
a 1 1
look bare
cog n L R 0 6.4 7.2
a @22.6 0 6.4
look works
floor -2 10.1 5 1 15.3 d11
floor -2 11.1 5 1 15.3 d11
floor -2 12.1 5 1 15.3 d11
floor -2 13.1 5 1 15.3 d11
floor -2 14.1 5 1 15.3 d11
save 0 10.1 15.3
walk Wintertroll -1 12.7 15.3  1 12.7 15.3
b -2 12.1
b 2 12.1
road 15.3 3 12.1 8 12.1 d11
stamp 4 12.1 15.3
stamp 6 12.1 15.3
a 3 12.1
a 5 12.1
a 8 12.1
look bare
cog e L L 12.4 12.1 8.5
line Raven_Elevator 12.4 14.6 25.3  12.4 9.6 25.3
hop pillar d13 16.3 12.1 16.7
cog e L R 20.82 12.1 9.9
a @25.3 20.82 12.1
look yard
base stone
floor 24.52 9.1 1 6 18 d11
floor 25.52 8.1 1 8 18 d11
floor 26.52 8.1 1 8 18 d11
floor 27.52 8.1 1 8 18 d11
floor 28.52 8.1 1 8 18 d11
floor 29.52 8.1 1 8 18 d11
floor 30.52 9.1 1 6 18 d11
save 12.4 12.1 16.2
save 24.52 12.1 18
walk Wintertroll 27.12 14.1 18  27.12 9.1 18
walk Hedgehog 28.72 9.1 18  28.72 14.1 18
on Toy_Block_A 29.72 14.1 20.85
b 27.52 15.1
b 27.52 8.1
a 30.52 12.1
a 30.52 10.1
c 29.72 14.1
look works
base iron
road 18 27.52 16.1 27.52 18.1 d11
buffer 27.52 19.1 18
road 18 27.52 20.1 d11
road 20.4 27.52 21.1 27.52 23.1 d11
a 27.52 22.1
look bare
fan 27.52 26.9 21
line Raven_Elevator 24.52 26.9 24  30.52 26.9 24
look works
floor 26.52 30.1 4 1 21.8 d11
floor 26.52 31.1 4 1 21.8 d11
floor 26.52 32.1 4 1 21.8 d11
floor 26.52 33.1 4 1 21.8 d11
save 27.52 30.1 21.8
foe Snowman_Standing 29.52 32.2 21.8 s
b 26.52 32.6
look bare
cog n L R 27.52 37.5 15
a @30.4 27.52 37.5
hop pillar d16 27.52 41.4 23.4
cog n L L 27.52 45.92 16.6
look yard
base stone
floor 26.52 49.62 3 1 24.5 d11
floor 24.52 50.62 7 1 24.5 d11
floor 24.52 51.62 7 1 24.5 d11
floor 24.52 52.62 7 1 24.5 d11
floor 24.52 53.62 7 1 24.5 d11
floor 26.52 54.62 3 1 24.5 d11
save 27.52 49.62 24.5
walk PolarBear 25.52 51.92 24.5  29.52 51.92 24.5
walk Wintertroll 29.52 53.52 24.5  25.52 53.52 24.5
b 24.52 52.62
b 30.52 52.62
a 26.52 54.62
a 28.52 54.62
look bare
drum e M 34.02 52.12 25
line Raven_Elevator 34.02 54.62 27.6  34.02 49.62 27.6
look works
base iron
road 25.4 37.52 52.12 41.52 52.12 d11
hammer e 39.52 52.12 25.4
a 37.52 52.12
a 41.52 52.12
buffer 42.52 52.12 25.4
road 25.4 43.52 52.12 d11
road 27.8 44.52 52.12 46.52 52.12 d11
b 45.52 52.12
look bare
cog e S R 49.42 52.12 24.4
hop pillar d18 52.02 52.12 29.4
cog e S L 55.04 52.12 26
look yard
base stone
floor 57.04 50.12 1 4 30.5 d11
floor 58.04 49.12 1 6 30.5 d11
floor 59.04 49.12 1 6 30.5 d11
floor 60.04 49.12 1 6 30.5 d11
floor 61.04 50.12 1 4 30.5 d11
save 45.5 52.1 27.8
save 57.04 52.12 30.5
foe Snowman_Standing 60.44 53.12 30.5 w
foe Snowman_Standing 60.44 50.12 30.5 w
b 59.04 54.12
b 59.04 49.12
c 61.04 52.12
look works
base iron
road 30.7 59.04 55.12 59.04 60.12 d11
stamp 59.04 56.12 30.7
stamp 59.04 58.12 30.7
a 59.04 55.12
a 59.04 57.12
a 59.04 60.12
look bare
cog n L R 59.04 64.52 23.9
a @39.3 59.04 64.52
look works
floor 58.04 68.22 4 1 32 d11
floor 57.04 69.22 6 1 32 d11
floor 57.04 70.22 6 1 32 d11
floor 57.04 71.22 6 1 32 d11
floor 58.04 72.22 4 1 32 d11
save 59.04 68.22 32
walk Wintertroll 58.04 70.82 32  61.04 70.82 32
foe Snowman_Standing 58.04 72.02 32 s
look bare
drum n M 59.04 75.72 32.5
line Raven_Elevator 56.54 75.72 35.1  61.54 75.72 35.1
look works
road 32.9 59.04 79.22 59.04 84.22 d11
hammer n 59.04 81.22 32.9
a 59.04 79.22
a 59.04 83.22
buffer 59.04 85.22 32.9
road 32.9 59.04 86.22 d11
road 35.3 59.04 87.22 59.04 89.22 d11
a 59.04 88.22
look bare
cog n L L 59.04 93.62 28.5
look works
floor 57.04 97.32 5 1 36.4 d11
floor 57.04 98.32 5 1 36.4 d11
floor 57.04 99.32 5 1 36.4 d11
floor 57.04 100.32 5 1 36.4 d11
floor 57.04 101.32 5 1 36.4 d11
save 59.0 88.2 35.3
save 59.04 97.32 36.4
foe Snowman_Standing 58.04 100.72 36.4 s
foe Snowman_Standing 60.04 100.72 36.4 s
look bare
cog n L R 59.04 105.72 29.6
a @45 59.04 105.72
look works
floor 58.04 109.42 3 1 37.7 d11
floor 58.04 110.42 3 1 37.7 d11
floor 58.04 111.42 3 1 37.7 d11
save 59.04 109.42 37.7
a 58.04 111.42
a 60.04 111.42
look bare
fan 59.04 115.22 38.3
line Raven_Elevator 56.04 115.22 41.3  62.04 115.22 41.3
look yard
base stone
floor 58.04 118.42 3 1 39.3 d11
floor 57.04 119.42 5 1 39.3 d11
floor 56.04 120.42 7 1 39.3 d11
floor 56.04 121.42 7 1 39.3 d11
floor 56.04 122.42 7 1 39.3 d11
floor 57.04 123.42 5 1 39.3 d11
floor 58.04 124.42 3 1 39.3 d11
save 59.04 118.42 39.3
walk Wintertroll 57.04 120.62 39.3  61.04 120.62 39.3
exit 59.04 122.92 39.3
b 56.04 121.42
b 62.04 121.42
a 57.04 123.42
a 61.04 123.42
c 59.04 124.42
fill
prop DECO_Fir_Tree_Big 53.05 43.20 27.48 0
prop DECO_Fir_Tree_Big -4.98 -8.39 8.50 2
prop DECO_Fir_Tree 17.04 9.57 15.24 3
prop DECO_Fir_Tree_Big 52.15 105.23 32.70 0
prop DECO_Fir_Tree_Big 63.54 83.85 29.34 3
prop DECO_Fir_Tree_Big 30.87 19.61 16.38 0
prop DECO_Fir_Tree_Big 56.15 41.64 25.82 1
prop DECO_Fir_Tree 11.48 15.55 13.18 1
prop DECO_Fir_Tree 13.13 5.78 11.79 0
prop DECO_Fir_Tree_Big 4.53 16.55 12.54 0
prop DECO_Fir_Tree_Big 4.45 20.15 13.00 3
prop DECO_Fir_Tree 2.46 -6.21 9.14 0
prop DECO_Fir_Tree_Big 64.92 75.86 30.51 1
prop DECO_Fir_Tree_Big 31.29 24.40 16.85 2
prop DECO_Fir_Tree_Big 54.25 45.65 26.32 3
prop DECO_Fir_Tree 21.50 41.53 19.35 1
prop DECO_Fir_Tree_Big -4.75 10.63 12.63 2
prop DECO_Fir_Tree -6.97 16.81 12.22 3
prop DECO_Fir_Tree 67.06 107.45 36.38 1
prop DECO_Fir_Tree_Big 60.88 44.21 24.99 1
prop DECO_Fir_Tree_Big 65.14 58.77 26.71 3
prop DECO_Fir_Tree 52.89 107.42 33.16 2
prop DECO_Fir_Tree_Big 0.39 -4.87 9.57 0
prop DECO_Fir_Tree_Big -4.80 20.17 10.88 1
prop DECO_Fir_Tree_Big 22.81 3.54 16.07 3
prop DECO_Fir_Tree 8.26 8.16 12.63 0
prop DECO_Fir_Tree_Big 14.17 19.95 10.74 1
prop DECO_Fir_Tree_Big 42.65 44.57 20.65 0
prop DECO_Fir_Tree_Big 37.02 34.97 20.57 3
prop DECO_Fir_Tree_Big 33.20 45.16 21.63 2
prop DECO_Fir_Tree_Big -2.43 -7.39 8.74 1
prop DECO_Fir_Tree_Big 66.16 97.07 34.41 1
prop DECO_Fir_Tree 49.91 72.53 30.01 2
prop DECO_Fir_Tree 24.70 59.59 19.42 3
)PLAN"
R"PLAN(
prop DECO_Fir_Tree_Big 51.05 88.00 31.34 1
prop DECO_Fir_Tree_Big 6.64 -3.28 8.89 1
prop DECO_Fir_Tree_Big 52.65 100.01 32.68 3
prop DECO_Fir_Tree 22.93 45.19 22.72 2
prop DECO_Fir_Tree_Big -7.77 -1.91 10.30 1
prop DECO_Fir_Tree_Big 7.07 0.55 9.84 1
prop DECO_Fir_Tree_Big 35.67 19.75 14.16 2
prop DECO_Fir_Tree_Big 34.33 42.56 22.47 2
prop DECO_Fir_Tree 68.80 126.50 33.69 0
prop DECO_Fir_Tree_Big 36.18 10.59 13.75 3
prop DECO_Fir_Tree_Big 54.09 96.67 30.96 2
prop DECO_Fir_Tree 37.19 15.15 14.04 1
prop DECO_Fir_Tree_Big 66.76 54.37 26.38 3
prop DECO_Fir_Tree_Big 54.26 90.23 34.06 1
prop DECO_Fir_Tree 17.02 6.03 13.85 2
prop DECO_Fir_Tree 17.00 18.62 11.62 3
prop DECO_Fir_Tree 66.80 100.93 31.12 3
prop DECO_Fir_Tree 67.80 72.72 27.67 0
prop DECO_Fir_Tree_Big 63.08 44.48 25.60 2
prop DECO_Fir_Tree_Big 38.94 57.48 20.34 0
prop DECO_Fir_Tree 49.39 67.54 28.97 0
prop DECO_Fir_Tree_Big 30.65 0.36 14.97 2
prop DECO_Fir_Tree 34.09 11.35 15.75 1
prop DECO_Fir_Tree 34.54 3.73 15.07 0
prop DECO_Fir_Tree 46.44 46.76 24.34 2
prop DECO_Fir_Tree 66.37 83.38 28.69 1
prop DECO_Fir_Tree_Big 51.74 75.53 27.16 3
prop DECO_Fir_Tree 6.22 4.67 10.62 3
prop DECO_Fir_Tree 24.58 24.23 15.87 1
prop DECO_Fir_Tree 53.82 117.06 37.34 1
prop DECO_Fir_Tree_Big 66.15 66.48 27.07 2
prop DECO_Fir_Tree_Big 54.63 47.81 28.28 2
prop DECO_Fir_Tree 5.60 -8.44 9.12 0
prop DECO_Fir_Tree 66.74 88.31 32.76 0
prop DECO_Fir_Tree 24.82 45.93 20.58 1
prop DECO_Fir_Tree 35.35 23.20 17.29 0
prop DECO_Fir_Tree_Big 64.79 81.69 30.21 0
prop DECO_Fir_Tree 33.43 15.77 14.30 1
prop DECO_Fir_Tree_Big 38.47 9.01 13.65 1
prop DECO_Fir_Tree 54.08 76.34 26.65 2
prop DECO_Fir_Tree 20.03 6.30 15.49 2
prop DECO_Fir_Tree_Big 62.01 56.88 25.13 3
prop DECO_Fir_Tree_Big 34.70 8.25 13.72 1
prop DECO_Fir_Tree -8.79 15.42 12.46 1
prop DECO_Fir_Tree_Big 8.10 20.01 13.57 0
prop DECO_Fir_Tree_Big 63.53 117.48 33.58 0
prop DECO_Fir_Tree 18.53 15.16 13.02 3
prop DECO_Fir_Tree 48.13 123.28 34.42 1
prop DECO_Fir_Tree_Big 66.67 118.40 33.89 0
prop DECO_Fir_Tree_Big 50.18 97.90 35.36 2
prop DECO_Fir_Tree_Big 21.79 37.19 21.61 1
prop DECO_Fir_Tree 51.55 54.96 22.98 1
prop DECO_Fir_Tree_Big 67.07 114.53 32.09 0
prop DECO_Fir_Tree_Big 23.64 0.34 16.51 1
prop DECO_Fir_Tree 20.41 58.03 19.43 3
prop DECO_Fir_Tree 50.42 49.27 25.58 0
prop DECO_Fir_Tree_Big 31.20 27.33 19.73 2
prop DECO_Fir_Tree 36.59 45.37 20.69 1
prop DECO_Fir_Tree_Big 11.07 18.84 12.17 0
prop DECO_Fir_Tree_Big 32.60 60.23 22.85 0
prop DECO_Fir_Tree 62.21 41.90 28.31 2
prop DECO_Fir_Tree_Big 52.18 128.55 36.15 3
prop DECO_Fir_Tree 50.73 126.78 36.62 0
prop DECO_Fir_Tree 28.68 1.64 15.42 1
prop DECO_Fir_Tree_Big 22.33 6.07 15.66 3
prop Hill_01_Large 77.24 59.89 0.88 2
prop Hill_01_Large 75.67 75.72 5.22 2
prop Hill_01_Large 77.01 91.28 -1.15 1
prop Hill_01_Large 69.32 104.25 4.34 0
prop Hill_01_Large 52.73 132.73 -1.40 2
prop Hill_01_Large 42.86 139.38 1.63 1
prop Hill_01_Large 37.72 136.55 -0.41 0
prop Hill_01_Large 24.01 143.97 3.14 0
prop Hill_01_Large 12.97 134.79 2.52 1
prop Hill_01_Large 6.18 134.70 5.12 3
prop Hill_01_Large 1.53 119.30 5.00 2
prop Hill_01_Large -8.30 104.00 -1.01 3
prop Hill_01_Large -15.67 93.61 0.83 3
prop Hill_01_Large -16.41 80.58 4.31 1
prop Hill_01_Large -15.71 63.22 0.86 1
prop Hill_01_Large -19.24 46.05 -1.70 2
prop Hill_01_Large -11.22 26.59 -0.39 0
prop Hill_01_Large 14.36 -16.38 2.48 1
prop Hill_01_Large 24.17 -16.87 -1.22 0
prop Hill_01_Large 37.05 -20.36 -1.61 1
prop Hill_01_Large 46.64 -15.77 4.56 2
prop Hill_01_Large 55.06 -6.09 0.22 3
prop Hill_01_Large 63.08 1.15 5.29 3
prop Hill_01_Large 69.37 15.43 1.66 3
prop Hill_01_Large 73.60 33.49 3.23 2
prop Hill_01_Large 79.57 46.47 1.39 3
prop Mountain_Large 87.06 63.29 4.69 0
prop Mountain_Large 84.52 96.98 4.71 3
prop Mountain_Large 69.50 129.12 10.57 3
prop Mountain_Large 47.89 145.79 10.11 3
prop Mountain_Large 28.43 149.03 9.91 3
prop Mountain_Large 2.77 140.57 8.51 1
prop Mountain_Large -12.18 119.03 2.43 3
prop Mountain_Large -25.28 95.12 7.84 2
prop Mountain_Large -23.97 63.45 4.42 2
prop Mountain_Large -22.49 35.15 7.13 0
prop Mountain_Large -12.69 3.51 6.90 2
prop Mountain_Large 11.85 -22.81 2.68 1
prop Mountain_Large 35.27 -23.38 11.18 1
prop Mountain_Large 54.78 -21.76 9.31 0
prop Mountain_Large 69.65 -8.18 5.42 0
prop Mountain_Large 87.36 33.63 5.97 2
prop Gift_Deco_Red 64.84 77.02 31.50 0
prop Gift_Deco_Red 65.49 119.76 40.04 2
prop Gift_Deco_Red 64.89 98.74 37.80 2
prop Gift_Deco_Red 64.03 86.56 34.31 3
prop Gift_Deco_Red 52.17 72.56 33.01 3
prop Gift_Deco_Red 36.21 47.64 25.43 2
prop Gift_Deco_Red -6.37 9.52 16.57 0
prop Gift_Deco_Blue 15.77 17.76 15.78 3
prop Gift_Deco_Blue 62.59 89.33 35.79 0
prop Gift_Deco_Blue 55.41 92.43 34.22 2
prop Gift_Deco_Blue 35.44 13.09 19.02 3
prop Gift_Deco_Blue 52.51 101.47 35.08 0
prop Gift_Deco_Blue 64.58 112.04 38.21 2
prop Gift_Deco_Blue 32.85 4.67 17.79 3
prop Candy_Cane_Tall 12.01 17.64 14.79 2
prop Candy_Cane_Tall 53.44 66.84 31.16 3
prop Candy_Cane_Tall 64.91 87.47 34.43 2
prop Candy_Cane_Tall 54.35 60.31 31.68 0
prop Candy_Cane_Tall 11.95 8.64 14.92 1
prop Candy_Cane_Tall 22.00 57.64 23.35 2
prop Candy_Cane_Tall 0.93 17.98 14.62 2
prop Candy_Cane_Tall -5.62 -5.43 15.09 0
prop Candy_Cane_Tall 48.92 57.49 26.69 2
prop Candy_Cane_Tall 65.16 117.79 39.37 1
prop Candy_Cane_Tall 64.72 79.33 32.73 1
prop Candy_Cane_Tall -7.80 -0.48 12.74 0
prop Candy_Cane_Tall 29.89 4.06 16.10 0
woods 112 17 0 -4 hills 4
prop Tower_Clock 59.04 127.62 40.80 2
prop Cogwheel_Vertical_Left_X -5.40 -5.47 8.41 3
prop Cogwheel_Vertical_Right 65.96 45.72 27.25 3
prop Cogwheel_Vertical_Right_X 58.42 42.76 24.73 3
prop Cogwheel_Vertical_Right 49.36 120.47 34.96 3
prop Cogwheel_Vertical_Right 52.49 60.35 27.56 2
prop Cogwheel_Vertical_Right 6.05 -7.95 5.87 1
prop Cogwheel_Vertical_Right_X 46.43 58.15 19.64 0
prop Cogwheel_Vertical_Right 51.11 97.39 33.21 0
prop Cogwheel_Vertical_Left 13.77 16.79 7.90 3
prop Cogwheel_Vertical_Left 6.74 -0.79 5.85 3
prop Cogwheel_Vertical_Right_X 35.52 58.59 19.68 0
prop Cogwheel_Vertical_Right 23.46 60.81 16.30 1
)PLAN",
R"PLAN(
# 4-3, Ferris Wheel: once round the fair that closed for the winter, with the great wheel turning in the middle of it.
# Turned naughty: the carousels turn on their own, and nobody can stop them.
level 603 like 503 time 1140 face 24 name Ferris Wheel
open
lamps 0.08
fences 0.2
look clearing
base snow
floor -1 -2 3 1 10 d9
floor -2 -1 5 1 10 d9
floor -2 0 5 1 10 d9
floor -2 1 5 1 10 d9
floor -1 2 3 1 10 d9
a -1 1
a 1 1
prop Candy_Cane_Tall -2.4 2.9 8 1
prop Candy_Cane_Tall 2.4 2.9 8 3
look bare
on Carousel 0 4.9 10.4
prop Carousel_Pole 0 4.9 10.4 0
look yard
floor -2 7.8 5 1 10.7 d9
floor -2 8.8 5 1 10.7 d9
floor -2 9.8 5 1 10.7 d9
floor -2 10.8 5 1 10.7 d9
floor -2 11.8 5 1 10.7 d9
save 0 7.8 10.7
walk Wintertroll -1 10.4 10.7  1 10.4 10.7
b -2 9.8
b 2 9.8
a 0 11.8
garland 10.7 0 12.8 0 16.8
line Raven_Elevator -2.5 14.8 12.9  2.5 14.8 12.9
on Carousel 0 19.7 11.1
prop Carousel_Pole 0 19.7 11.1 0
look yard
floor -2 22.6 5 1 11.4 d9
floor -2 23.6 5 1 11.4 d9
floor -2 24.6 5 1 11.4 d9
floor -2 25.6 5 1 11.4 d9
floor -2 26.6 5 1 11.4 d9
save 0 22.6 11.4
walk Hedgehog -1 25.2 11.4  1 25.2 11.4
look bare
look bare
on Toy_Block_A -0.3 28.3 12.9
prop Toy_Block_C -0.30 28.30 10.05 1
prop Toy_Block_D -0.30 28.30 7.20 2
prop Toy_Block_A -0.30 28.30 4.35 3
on Toy_Block_D 0.3 30 14.4
prop Toy_Block_D 0.30 30.00 11.55 1
prop Toy_Block_A 0.30 30.00 8.70 2
prop Toy_Block_B 0.30 30.00 5.85 3
a -0.3 28.3
b 0.3 30
road 14.8 0 31.1 0 34.1 d9
a 0 31.1
a 0 34.1
line Raven_Elevator -2.5 32.6 17  2.5 32.6 17
on Carousel 0 37 15.2
prop Carousel_Pole 0 37 15.2 0
look yard
floor -2 39.9 6 1 15.5 d9
floor -3 40.9 8 1 15.5 d9
floor -3 41.9 8 1 15.5 d9
floor -3 42.9 8 1 15.5 d9
floor -3 43.9 8 1 15.5 d9
floor -2 44.9 6 1 15.5 d9
save 0 39.9 15.5
walk Hedgehog -2 42.2 15.5  3 42.2 15.5
walk Yeti_Little 3 43.8 15.5  -2 43.8 15.5
b -3 42.9
b 4 42.9
a 0 44.9
a 2 44.9
c -2 44.9
look bare
rise Bauble_Float_Red 5.75 42.65 15.8 17.9
rise Bauble_Float_Gold 7.7 42.15 19.4 17.3
rise Bauble_Float_Blue 9.65 42.65 18.8 20.9
line Raven_Elevator 7.7 44.9 21.6  7.7 39.9 21.6
on Carousel 13.2 42.4 19.6
prop Carousel_Pole 13.2 42.4 19.6 1
look yard
floor 16.1 40.4 1 5 19.9 d9
floor 17.1 40.4 1 5 19.9 d9
floor 18.1 40.4 1 5 19.9 d9
floor 19.1 40.4 1 5 19.9 d9
floor 20.1 40.4 1 5 19.9 d9
save 16.1 42.4 19.9
foe Snowman_Standing 19.1 40.4 19.9 w
walk Wintertroll 18.7 44.4 19.9  18.7 42 19.9
b 17.1 44.4
b 17.1 40.4
a 20.1 42.4
look bare
garland 19.9 21.1 42.4 25.1 42.4
line Raven_Elevator 23.1 44.9 22.1  23.1 39.9 22.1
on Carousel 28 42.4 20.3
prop Carousel_Pole 28 42.4 20.3 1
look yard
floor 30.9 40.4 1 4 20.6 d9
floor 31.9 39.4 1 6 20.6 d9
floor 32.9 39.4 1 6 20.6 d9
floor 33.9 39.4 1 6 20.6 d9
floor 34.9 39.4 1 6 20.6 d9
floor 35.9 39.4 1 6 20.6 d9
floor 36.9 40.4 1 4 20.6 d9
save 30.9 43.4 20.6
walk PolarBear 33.5 43.4 20.6  33.5 39.4 20.6
walk Hedgehog 35.1 39.4 20.6  35.1 43.4 20.6
b 34.4 44.4
b 34.9 39.4
c 31.9 39.4
a 36.9 42.4
look bare
on Toy_Block_C 34.2 37.7 22.1
prop Toy_Block_C 34.20 37.70 19.25 1
prop Toy_Block_D 34.20 37.70 16.40 2
prop Toy_Block_A 34.20 37.70 13.55 3
on Toy_Block_A 33.6 36 23.6
prop Toy_Block_D 33.60 36.00 20.75 1
prop Toy_Block_A 33.60 36.00 17.90 2
prop Toy_Block_B 33.60 36.00 15.05 3
on Toy_Block_D 34.2 34.3 25.1
prop Toy_Block_A 34.20 34.30 22.25 1
prop Toy_Block_B 34.20 34.30 19.40 2
prop Toy_Block_C 34.20 34.30 16.55 3
a 34.2 37.7
b 34.2 34.3
road 25.5 33.9 33.2 33.9 31.2 d9
jack 33.9 30.2 25.5
road 28.2 33.9 29.2 33.9 27.2 d9
a 33.9 28.2
on Carousel 33.9 24.3 28.6
prop Carousel_Pole 33.9 24.3 28.6 2
look yard
floor 31.9 21.4 5 1 28.9 d9
floor 31.9 20.4 5 1 28.9 d9
floor 31.9 19.4 5 1 28.9 d9
floor 31.9 18.4 5 1 28.9 d9
floor 31.9 17.4 5 1 28.9 d9
save 33.9 21.4 28.9
foe Snowman_Standing 34.9 18 28.9 n
foe Snowman_Standing 32.9 18 28.9 n
b 35.9 19.4
b 31.9 19.4
a 33.9 17.4
look bare
rise Bauble_Float_Red 34.15 15.65 29.2 31.3
rise Bauble_Float_Gold 33.65 13.7 32.8 30.7
on Carousel 33.9 10.15 31.7
prop Carousel_Pole 33.9 10.15 31.7 2
look yard
floor 31.9 7.25 5 1 32 d9
floor 30.9 6.25 7 1 32 d9
floor 30.9 5.25 7 1 32 d9
floor 30.9 4.25 7 1 32 d9
floor 30.9 3.25 7 1 32 d9
floor 30.9 2.25 7 1 32 d9
floor 31.9 1.25 5 1 32 d9
save 33.9 7.25 32
walk PolarBear 35.9 4.85 32  31.9 4.85 32
walk Wintertroll 31.9 3.05 32  35.9 3.05 32
on Toy_Block_A 36.3 1.85 34.85
c 36.3 1.85
b 36.9 4.25
b 30.9 4.25
a 33.9 1.25
a 32.9 6.25
look bare
on Toy_Block_B 34.2 -0.45 33.5
prop Toy_Block_C 34.20 -0.45 30.65 1
prop Toy_Block_D 34.20 -0.45 27.80 2
prop Toy_Block_A 34.20 -0.45 24.95 3
on Toy_Block_A 33.6 -2.15 35
prop Toy_Block_D 33.60 -2.15 32.15 1
prop Toy_Block_A 33.60 -2.15 29.30 2
prop Toy_Block_B 33.60 -2.15 26.45 3
a 34.2 -0.45
on Carousel 33.9 -5.15 35.4
prop Carousel_Pole 33.9 -5.15 35.4 2
look yard
floor 31.9 -8.05 5 1 35.7 d9
floor 31.9 -9.05 5 1 35.7 d9
floor 31.9 -10.05 5 1 35.7 d9
floor 31.9 -11.05 5 1 35.7 d9
floor 31.9 -12.05 5 1 35.7 d9
save 33.9 -8.05 35.7
foe Snowman_Standing 34.9 -11.45 35.7 n
foe Snowman_Standing 32.9 -11.45 35.7 n
look bare
look bare
garland 35.7 33.9 -13.05 33.9 -17.05
line Raven_Elevator 36.4 -15.05 37.9  31.4 -15.05 37.9
pad Toy_Drum 33.9 -18.55 36.3
road 40.7 33.9 -19.65 33.9 -21.65 d9
a 33.9 -19.65
a 33.9 -21.65
on Carousel 33.9 -24.55 41.1
prop Carousel_Pole 33.9 -24.55 41.1 2
look yard
floor 31.9 -27.45 4 1 41.4 d9
floor 30.9 -28.45 6 1 41.4 d9
floor 30.9 -29.45 6 1 41.4 d9
floor 30.9 -30.45 6 1 41.4 d9
floor 31.9 -31.45 4 1 41.4 d9
save 33.9 -27.45 41.4
walk Wintertroll 34.9 -30.05 41.4  30.9 -30.05 41.4
b 35.9 -29.45
b 30.9 -29.45
c 33.9 -31.45
look bare
garland 41.4 29.9 -29.45 26.9 -29.45
line Raven_Elevator 28.4 -31.95 43.6  28.4 -26.95 43.6
on Carousel 24 -29.45 41.8
prop Carousel_Pole 24 -29.45 41.8 3
look yard
floor 21.1 -30.45 1 3 42.1 d9
floor 20.1 -31.45 1 5 42.1 d9
floor 19.1 -32.45 1 7 42.1 d9
floor 18.1 -32.45 1 7 42.1 d9
floor 17.1 -32.45 1 7 42.1 d9
floor 16.1 -31.45 1 5 42.1 d9
floor 15.1 -30.45 1 3 42.1 d9
save 21.1 -29.45 42.1
walk Wintertroll 18.9 -31.45 42.1  18.9 -27.45 42.1
exit 16.6 -29.45 42.1
b 18.1 -32.45
b 18.1 -26.45
a 16.1 -31.45
a 16.1 -27.45
c 15.1 -29.45
prop Ferris_Frame 17.95 8.47 24.00 0
turn Ferris_Wheel 17.95 8.47 24
fill
prop DECO_Fir_Tree_Big -9.31 4.31 8.74 0
prop DECO_Fir_Tree 38.21 -18.03 30.77 0
prop DECO_Fir_Tree 16.60 -22.57 36.23 0
prop DECO_Fir_Tree_Big 20.81 -22.02 37.00 2
prop DECO_Fir_Tree 43.22 42.12 14.72 1
)PLAN"
R"PLAN(
prop DECO_Fir_Tree -7.40 6.85 8.07 1
prop DECO_Fir_Tree_Big 42.22 -5.72 30.00 2
prop DECO_Fir_Tree 3.54 31.25 12.25 3
prop DECO_Fir_Tree -8.08 31.57 11.80 3
prop DECO_Fir_Tree_Big 39.22 34.27 23.00 2
prop DECO_Fir_Tree_Big 41.12 46.37 14.86 0
prop DECO_Fir_Tree 13.46 38.40 15.86 3
prop DECO_Fir_Tree 6.82 4.65 6.00 1
prop DECO_Fir_Tree_Big -9.37 20.28 9.32 0
prop DECO_Fir_Tree_Big 25.48 26.80 25.52 0
prop DECO_Fir_Tree_Big 9.70 28.54 6.25 2
prop DECO_Fir_Tree_Big 40.53 23.28 25.07 2
prop DECO_Fir_Tree_Big 39.81 1.10 26.22 2
prop DECO_Fir_Tree 39.54 21.13 26.61 0
prop DECO_Fir_Tree_Big 17.19 34.35 18.35 0
prop DECO_Fir_Tree 43.57 47.07 16.95 2
prop DECO_Fir_Tree_Big 28.97 29.10 23.66 3
prop DECO_Fir_Tree_Big -8.57 23.72 5.60 2
prop DECO_Fir_Tree 14.86 -38.05 38.90 2
prop DECO_Fir_Tree 42.55 23.00 27.60 0
prop DECO_Fir_Tree_Big 37.30 -33.12 36.51 3
prop DECO_Fir_Tree_Big 5.46 9.99 8.06 0
prop DECO_Fir_Tree 43.68 8.18 27.12 1
prop DECO_Fir_Tree_Big -10.18 45.36 12.95 1
prop DECO_Fir_Tree_Big -6.78 -7.20 5.23 0
prop DECO_Fir_Tree_Big -2.96 50.77 11.78 3
prop DECO_Fir_Tree -9.67 -2.62 6.09 3
prop DECO_Fir_Tree_Big 25.74 -5.95 33.47 2
prop DECO_Fir_Tree_Big -6.14 43.33 13.36 3
prop DECO_Fir_Tree_Big 27.40 -15.04 32.76 1
prop DECO_Fir_Tree 23.20 37.24 15.16 0
prop DECO_Fir_Tree 38.16 51.61 16.61 1
prop DECO_Fir_Tree_Big -7.71 -1.87 7.96 2
prop DECO_Fir_Tree -4.72 14.75 7.38 0
prop DECO_Fir_Tree 24.60 22.96 25.77 3
prop DECO_Fir_Tree 7.52 21.23 8.87 3
prop DECO_Fir_Tree 41.09 42.03 16.38 3
prop DECO_Fir_Tree_Big -6.46 9.53 8.61 1
prop DECO_Fir_Tree_Big -7.58 46.32 14.28 2
prop DECO_Fir_Tree_Big 6.46 30.12 7.21 2
prop DECO_Fir_Tree -5.76 28.98 8.85 2
prop DECO_Fir_Tree 43.16 15.53 24.90 2
prop DECO_Fir_Tree_Big -3.99 48.99 11.81 3
prop DECO_Fir_Tree 28.02 -9.49 30.81 0
prop DECO_Fir_Tree_Big 39.74 29.18 23.88 2
prop DECO_Fir_Tree_Big 34.86 -36.41 39.03 1
prop DECO_Fir_Tree 29.57 -14.39 31.24 3
prop DECO_Fir_Tree_Big 43.46 -10.36 32.44 2
prop DECO_Fir_Tree_Big 24.07 4.02 29.68 3
prop DECO_Fir_Tree 22.97 -35.00 39.67 0
prop DECO_Fir_Tree 27.34 -22.22 35.49 3
prop DECO_Fir_Tree_Big -8.21 15.72 8.50 2
prop DECO_Fir_Tree 43.65 20.52 25.81 3
prop DECO_Fir_Tree_Big 26.70 20.96 27.37 3
prop DECO_Fir_Tree_Big -6.72 40.13 12.88 0
prop DECO_Fir_Tree 29.35 -33.74 39.52 3
prop DECO_Fir_Tree 12.02 -26.02 40.37 2
prop DECO_Fir_Tree 14.17 51.52 18.48 1
prop DECO_Fir_Tree_Big 26.81 -3.61 30.94 0
prop DECO_Fir_Tree 29.78 -35.99 37.83 3
prop DECO_Fir_Tree 26.37 7.08 29.40 2
prop DECO_Fir_Tree 29.93 37.60 19.23 3
prop DECO_Fir_Tree -3.06 31.37 12.75 2
prop DECO_Fir_Tree 25.13 -0.75 27.68 3
prop DECO_Fir_Tree 7.92 10.64 6.96 3
prop DECO_Fir_Tree 29.39 -19.68 35.20 2
prop DECO_Fir_Tree_Big -8.00 11.26 5.57 1
prop DECO_Fir_Tree_Big 40.79 -34.37 35.41 2
prop DECO_Fir_Tree 29.43 50.20 14.84 3
prop DECO_Fir_Tree 31.99 47.32 16.96 2
prop DECO_Fir_Tree_Big 40.57 -1.25 26.23 0
prop DECO_Fir_Tree 32.44 -38.47 40.28 2
prop DECO_Fir_Tree 40.59 -10.81 32.81 1
prop DECO_Fir_Tree_Big 8.88 -35.30 36.28 1
prop DECO_Fir_Tree_Big 8.62 2.98 6.41 0
prop DECO_Fir_Tree 31.58 49.47 18.36 3
prop DECO_Fir_Tree 39.42 45.13 19.57 3
prop DECO_Fir_Tree_Big 11.41 -36.86 39.49 3
prop DECO_Fir_Tree 27.06 11.54 26.83 2
prop DECO_Fir_Tree -4.36 33.00 12.12 0
prop DECO_Fir_Tree 39.48 -3.90 32.83 2
prop DECO_Fir_Tree_Big -7.00 37.88 11.69 1
prop DECO_Fir_Tree_Big 39.76 9.96 29.46 3
prop DECO_Fir_Tree_Big 26.48 4.35 29.23 3
prop DECO_Fir_Tree_Big 41.80 -20.14 35.93 3
prop Hill_01_Large 53.63 6.55 -1.07 1
prop Hill_01_Large 51.51 17.99 3.68 3
prop Hill_01_Large 48.17 28.34 1.95 3
prop Hill_01_Large 47.81 37.39 -1.93 0
prop Hill_01_Large 33.28 54.55 1.27 2
prop Hill_01_Large 28.74 55.99 -1.53 1
prop Hill_01_Large 18.89 57.87 -1.49 2
prop Hill_01_Large 11.64 59.69 4.06 0
prop Hill_01_Large 4.99 55.25 4.81 2
prop Hill_01_Large -11.61 38.03 3.83 1
prop Hill_01_Large -18.18 25.30 1.17 1
prop Hill_01_Large -16.31 18.49 -0.88 1
prop Hill_01_Large -19.66 6.55 -0.08 0
prop Hill_01_Large -17.90 -5.33 5.20 0
prop Hill_01_Large -14.78 -19.57 3.96 2
prop Hill_01_Large -10.41 -26.68 1.42 1
prop Hill_01_Large -5.86 -35.12 3.37 0
prop Hill_01_Large -0.22 -45.03 1.73 0
prop Hill_01_Large 5.88 -44.32 -1.55 1
prop Hill_01_Large 11.90 -48.03 -1.38 3
prop Hill_01_Large 20.53 -48.51 0.99 2
prop Hill_01_Large 27.58 -48.53 1.39 1
prop Hill_01_Large 33.61 -44.27 -0.10 3
prop Hill_01_Large 45.88 -26.79 -1.06 3
prop Hill_01_Large 50.12 -19.58 -1.31 3
prop Hill_01_Large 51.63 -4.99 -0.54 2
prop Mountain_Large 64.50 6.44 9.98 2
prop Mountain_Large 57.69 36.46 2.36 0
prop Mountain_Large 49.11 51.46 10.23 0
prop Mountain_Large 30.79 64.79 9.24 2
prop Mountain_Large 19.42 71.08 7.34 2
prop Mountain_Large 0.93 66.70 4.19 2
prop Mountain_Large -12.03 56.10 2.71 3
prop Mountain_Large -25.64 26.81 10.89 2
prop Mountain_Large -29.55 0.43 2.05 1
prop Mountain_Large -25.91 -12.94 6.15 1
prop Mountain_Large -18.96 -35.67 2.73 3
prop Mountain_Large 4.19 -57.66 6.16 1
prop Mountain_Large 17.63 -60.95 3.89 3
prop Mountain_Large 36.95 -48.70 7.15 3
prop Mountain_Large 46.92 -41.01 11.89 0
prop Mountain_Large 60.95 -16.00 6.55 3
prop Gift_Deco_Red -6.82 35.13 13.53 2
prop Gift_Deco_Red 27.78 35.21 20.93 0
prop Gift_Deco_Red 28.04 19.28 27.62 1
prop Gift_Deco_Red 40.47 41.23 20.43 0
prop Gift_Deco_Red 7.23 -0.65 10.11 1
prop Gift_Deco_Red 39.20 48.81 20.04 2
prop Gift_Deco_Red 20.93 -23.03 41.64 0
prop Gift_Deco_Blue -4.51 17.02 11.18 1
prop Gift_Deco_Blue -6.78 2.16 8.71 0
prop Gift_Deco_Blue 15.61 -23.56 40.38 3
prop Gift_Deco_Blue 37.45 31.91 24.11 3
prop Gift_Deco_Blue 11.60 -27.23 41.15 2
prop Gift_Deco_Blue 9.70 -32.43 43.39 3
prop Gift_Deco_Blue -7.28 35.13 13.22 1
prop Candy_Cane_Tall 41.66 -30.66 39.56 2
prop Candy_Cane_Tall 26.22 0.21 30.06 2
prop Candy_Cane_Tall 27.89 27.77 28.44 3
prop Candy_Cane_Tall -4.82 -5.69 11.24 1
prop Candy_Cane_Tall 26.82 -24.10 41.47 0
prop Candy_Cane_Tall -6.08 12.45 10.55 3
prop Candy_Cane_Tall 4.02 -6.94 8.97 2
prop Candy_Cane_Tall 11.35 -32.39 43.50 2
prop Candy_Cane_Tall 17.52 35.42 20.37 1
prop Candy_Cane_Tall 17.10 -35.69 41.50 0
prop Candy_Cane_Tall 11.81 -23.79 41.90 1
prop Candy_Cane_Tall 2.33 50.84 15.66 0
woods 113 16 0 -4 hills 4
)PLAN",
R"PLAN(
# 4-4, Night Shift: along the lines of the works, storey by storey, to the great factory with its smoking chimney.
# Turned naughty: nobody is at the levers, and everything runs.
level 604 like 504 time 1200 face 8 name Night Shift
open
lamps 0.08
fences 0.08
look yard
base stone
floor -2 -2 5 1 12 d10
floor -2 -1 5 1 12 d10
floor -2 0 5 1 12 d10
floor -2 1 5 1 12 d10
floor -2 2 5 1 12 d10
a -1 1
a 1 1
look works
base iron
road 12.3 0 3 0 10 d10
hammer n 0 4.5 12.3
hammer n 0 8 12.3
a 0 3
a 0 6.2
a 0 10
look yard
base stone
floor -1 11 4 1 12.6 d10
floor -2 12 6 1 12.6 d10
floor -2 13 6 1 12.6 d10
floor -2 14 6 1 12.6 d10
floor -1 15 4 1 12.6 d10
save 0 11 12.6
walk Wintertroll -1 13.6 12.6  3 13.6 12.6
b -2 13
b 3 12
a 0 15
look works
base iron
road 12.8 4 13 7 13 d10
a 5 13
buffer 8 13 12.8
road 12.8 9 13 d10
road 15.2 10 13 11 13 d10
buffer 12 13 15.2
road 15.2 13 13 d10
road 17.6 14 13 19 13 d10
stamp 15 13 17.6
stamp 17 13 17.6
a 14 13
a 16 13
a 19 13
look yard
base stone
floor 20 10 1 7 17.9 d10
floor 21 9 1 9 17.9 d10
floor 22 9 1 9 17.9 d10
floor 23 9 1 9 17.9 d10
floor 24 9 1 9 17.9 d10
floor 25 9 1 9 17.9 d10
floor 26 10 1 7 17.9 d10
save 20 13 17.9
walk Wintertroll 22.4 16 17.9  22.4 10 17.9
walk Hedgehog_Giant 24.2 10 17.9  24.2 16 17.9
b 23 17
b 23 9
a 26 15
a 26 11
a 22 13
c 22 9
look bare
drum n M 23 20.5 18.3
line Raven_Elevator 20.5 20.5 20.9  25.5 20.5 20.9
hop pillar d14 23 24.1 18.9
drum n S 23 26.72 19.3
look works
base iron
road 19.7 23 29.22 23 34.22 d10
hammer n 23 30.72 19.7
stamp 23 33.22 19.7
a 23 29.22
a 23 32.22
a 23 34.22
look yard
base stone
floor 21 35.22 5 1 20 d10
floor 21 36.22 5 1 20 d10
floor 21 37.22 5 1 20 d10
floor 21 38.22 5 1 20 d10
floor 21 39.22 5 1 20 d10
save 23 35.22 20
foe Snowman_Standing 25 38.22 20 s
walk Wintertroll 21 37.82 20  23.4 37.82 20
b 21 36.22
b 25 36.22
a 23 39.22
look works
base iron
road 20.2 23 40.22 23 48.22 d10
stamp 23 41.22 20.2
hammer n 23 44.22 20.2
stamp 23 47.22 20.2
a 23 40.22
a 23 42.72
a 23 45.72
a 23 48.22
look bare
cog n L L 23 52.62 13.4
a @28.8 23 52.62
look yard
base stone
floor 21 56.32 5 1 21.3 d10
floor 21 57.32 5 1 21.3 d10
floor 21 58.32 5 1 21.3 d10
floor 21 59.32 5 1 21.3 d10
floor 21 60.32 5 1 21.3 d10
save 23 56.32 21.3
walk PolarBear 22 58.92 21.3  24 58.92 21.3
b 21 58.32
b 25 58.32
c 23 60.32
look works
base iron
road 21.3 23 61.32 23 62.32 d10
jack 23 63.32 21.3
road 24 23 64.32 23 65.32 d10
jack 23 66.32 24
road 26.7 23 67.32 23 68.32 d10
b 23 67.32
look bare
cog n L R 23 72.72 19.9
a @35.3 23 72.72
look yard
base stone
floor 22 76.42 3 1 27.8 d10
floor 20 77.42 7 1 27.8 d10
floor 20 78.42 7 1 27.8 d10
floor 20 79.42 7 1 27.8 d10
floor 20 80.42 7 1 27.8 d10
floor 22 81.42 3 1 27.8 d10
save 23 76.42 27.8
walk PolarBear 21 78.72 27.8  25 78.72 27.8
walk Wintertroll 25 80.32 27.8  21 80.32 27.8
b 20 79.42
b 26 79.42
c 23 81.42
look works
base iron
road 28 27 78.92 35 78.92 d10
hammer e 28.5 78.92 28
stamp 31 78.92 28
hammer e 33.5 78.92 28
a 27 78.92
a 30 78.92
a 32 78.92
a 35 78.92
look bare
drum e L 38 78.92 28.5
line Raven_Elevator 38 81.42 31.3  38 76.42 31.3
look works
floor 41 77.92 1 3 28.8 d10
floor 42 77.92 1 3 28.8 d10
floor 43 77.92 1 3 28.8 d10
save 41 78.92 28.8
a 43 79.92
a 43 77.92
look bare
fan 46.8 78.92 29.4
line Raven_Elevator 46.8 81.92 32.4  46.8 75.92 32.4
look yard
base stone
floor 50 76.92 1 4 30.4 d10
floor 51 75.92 1 6 30.4 d10
floor 52 75.92 1 6 30.4 d10
floor 53 75.92 1 6 30.4 d10
floor 54 76.92 1 4 30.4 d10
save 50 78.92 30.4
foe Snowman_Standing 53.4 79.92 30.4 w
foe Snowman_Standing 53.4 76.92 30.4 w
b 52 80.92
b 52 75.92
a 54 78.92
look works
base iron
road 30.6 52 81.92 52 86.92 d10
stamp 52 82.92 30.6
stamp 52 84.92 30.6
a 52 81.92
a 52 83.92
a 52 86.92
buffer 52 87.92 30.6
road 30.6 52 88.92 d10
road 33 52 89.92 52 90.92 d10
base stone
look yard
floor 51 91.92 4 1 33.3 d10
floor 50 92.92 6 1 33.3 d10
floor 50 93.92 6 1 33.3 d10
floor 50 94.92 6 1 33.3 d10
floor 50 95.92 6 1 33.3 d10
floor 51 96.92 4 1 33.3 d10
save 52 91.92 33.3
walk Hedgehog 51 94.22 33.3  54 94.22 33.3
walk Wintertroll 54 95.82 33.3  51 95.82 33.3
look bare
drum n M 52 100.42 33.7
line Raven_Elevator 49.5 100.42 36.3  54.5 100.42 36.3
look works
base iron
road 34.1 52 103.92 52 111.92 d10
stamp 52 104.92 34.1
hammer n 52 107.92 34.1
stamp 52 110.92 34.1
a 52 103.92
a 52 106.42
a 52 111.92
base stone
look yard
floor 50 112.92 5 1 34.4 d10
floor 50 113.92 5 1 34.4 d10
floor 50 114.92 5 1 34.4 d10
floor 50 115.92 5 1 34.4 d10
floor 50 116.92 5 1 34.4 d10
save 52 112.92 34.4
foe Snowman_Standing 51 116.32 34.4 s
foe Snowman_Standing 53 116.32 34.4 s
look bare
look works
base iron
road 34.6 52 117.92 52 119.92 d10
look yard
base stone
floor 49 121 7 1 34.9 d10
floor 48 122 9 1 34.9 d10
floor 48 123 9 1 34.9 d10
floor 48 124 9 1 34.9 d10
floor 48 125 9 1 34.9 d10
floor 48 126 9 1 34.9 d10
floor 49 127 7 1 34.9 d10
save 52 121 34.9
walk Wintertroll 49 123 34.9  55 123 34.9
walk Wintertroll 55 124.6 34.9  49 124.6 34.9
exit 52 126 34.9
b 48 124
b 56 124
a 50 126
a 54 126
c 52 127
prop Tower_Works 52 129.9 34.95 2
fill
prop DECO_Fir_Tree_Big 17.60 4.34 12.45 2
prop DECO_Fir_Tree_Big 19.78 88.99 25.49 3
prop DECO_Fir_Tree 13.66 79.85 23.94 2
prop DECO_Fir_Tree_Big 5.82 -5.46 7.46 3
prop DECO_Fir_Tree -2.37 -4.92 6.04 1
prop DECO_Fir_Tree -7.58 13.02 10.33 3
prop DECO_Fir_Tree 28.30 22.16 16.74 1
prop DECO_Fir_Tree_Big 17.71 60.89 15.82 1
prop DECO_Fir_Tree 46.09 103.33 29.42 1
prop DECO_Fir_Tree 27.60 45.09 14.91 0
prop DECO_Fir_Tree_Big 55.57 102.66 32.41 0
prop DECO_Fir_Tree 3.04 -6.44 7.20 0
prop DECO_Fir_Tree 28.71 75.78 24.20 3
prop DECO_Fir_Tree 29.70 32.65 14.90 2
prop DECO_Fir_Tree 5.20 3.17 9.97 0
prop DECO_Fir_Tree 14.29 59.58 18.28 3
prop DECO_Fir_Tree_Big 16.70 71.11 21.71 3
prop DECO_Fir_Tree 57.50 89.92 28.57 3
prop DECO_Fir_Tree -5.89 -3.39 6.35 3
prop DECO_Fir_Tree 45.05 126.96 30.26 0
prop DECO_Fir_Tree_Big 60.61 80.17 26.75 0
prop DECO_Fir_Tree_Big 9.16 8.96 10.16 1
prop DECO_Fir_Tree_Big 31.39 19.25 12.71 0
prop DECO_Fir_Tree 62.12 121.34 29.74 2
prop DECO_Fir_Tree_Big 31.15 55.88 20.06 2
prop DECO_Fir_Tree_Big 5.69 20.14 11.10 1
prop DECO_Fir_Tree 3.27 -9.74 8.31 2
prop DECO_Fir_Tree 29.66 67.25 25.55 1
prop DECO_Fir_Tree_Big 38.81 74.47 24.52 2
prop DECO_Fir_Tree 25.55 1.04 11.94 1
prop DECO_Fir_Tree_Big 49.37 134.38 30.74 3
prop DECO_Fir_Tree_Big 16.34 81.29 23.45 0
prop DECO_Fir_Tree -1.06 -9.93 8.01 1
prop DECO_Fir_Tree_Big 36.39 75.90 22.71 0
prop DECO_Fir_Tree 27.11 69.61 26.38 3
prop DECO_Fir_Tree_Big 31.99 37.40 14.91 3
prop DECO_Fir_Tree 33.47 16.46 14.37 2
prop DECO_Fir_Tree 14.08 9.69 14.56 2
prop DECO_Fir_Tree_Big 42.89 134.57 31.28 1
prop DECO_Fir_Tree_Big -1.76 -7.70 6.07 3
prop DECO_Fir_Tree_Big 16.07 75.48 26.07 3
prop DECO_Fir_Tree_Big 30.22 26.25 14.88 0
prop DECO_Fir_Tree 5.52 -1.97 6.04 1
prop DECO_Fir_Tree_Big 57.04 84.68 25.85 2
prop DECO_Fir_Tree_Big 33.82 72.50 24.24 1
prop DECO_Fir_Tree_Big 61.60 117.36 30.05 2
prop DECO_Fir_Tree_Big 25.22 86.88 23.32 0
prop DECO_Fir_Tree_Big 27.90 38.63 17.46 1
prop DECO_Fir_Tree 20.87 84.52 23.37 2
prop DECO_Fir_Tree 15.41 27.38 14.33 0
prop DECO_Fir_Tree 22.28 88.66 24.16 0
prop DECO_Fir_Tree 42.61 90.39 31.81 3
prop DECO_Fir_Tree 59.18 87.51 30.01 1
prop DECO_Fir_Tree 3.94 18.14 9.34 3
prop DECO_Fir_Tree_Big 20.44 22.34 17.23 2
prop DECO_Fir_Tree_Big 29.68 13.78 13.81 2
prop DECO_Fir_Tree 14.32 30.84 15.54 0
prop DECO_Fir_Tree_Big 31.25 64.78 17.40 3
prop DECO_Fir_Tree 47.08 112.22 29.89 2
prop DECO_Fir_Tree_Big 30.16 29.98 13.85 0
prop DECO_Fir_Tree 41.66 122.84 33.53 0
prop DECO_Fir_Tree 25.81 24.89 16.39 2
prop DECO_Fir_Tree_Big 0.14 -6.89 6.29 3
prop DECO_Fir_Tree -9.23 3.66 9.59 1
prop DECO_Fir_Tree 56.00 86.41 27.83 0
prop DECO_Fir_Tree 59.56 84.45 26.54 2
prop DECO_Fir_Tree 43.02 131.07 33.23 2
prop DECO_Fir_Tree 15.28 69.00 21.89 1
prop DECO_Fir_Tree 19.17 70.38 25.70 1
prop DECO_Fir_Tree_Big 41.30 73.30 25.66 1
prop DECO_Fir_Tree_Big 55.45 71.29 26.65 2
prop DECO_Fir_Tree 49.23 71.27 28.92 3
prop DECO_Fir_Tree 2.17 19.55 8.91 0
prop DECO_Fir_Tree 17.91 31.42 14.92 1
prop DECO_Fir_Tree_Big 20.66 4.36 16.06 2
prop DECO_Fir_Tree_Big 54.66 84.07 29.11 0
prop DECO_Fir_Tree_Big 28.67 70.98 26.54 0
prop DECO_Fir_Tree_Big 9.67 -3.13 7.57 3
prop DECO_Fir_Tree_Big 57.12 112.62 30.44 0
prop DECO_Fir_Tree 43.83 113.84 33.11 3
prop DECO_Fir_Tree 25.62 52.82 18.44 1
prop DECO_Fir_Tree 57.93 82.87 24.70 0
prop DECO_Fir_Tree 11.13 9.31 9.84 2
prop DECO_Fir_Tree 44.94 123.30 31.69 1
prop DECO_Fir_Tree 14.18 63.60 17.26 1
prop DECO_Fir_Tree 3.78 5.88 7.73 1
prop DECO_Fir_Tree 44.05 99.46 30.58 2
prop DECO_Fir_Tree 52.63 69.32 28.65 2
prop DECO_Fir_Tree_Big 30.74 43.51 18.10 1
prop DECO_Fir_Tree_Big 8.88 4.05 6.01 1
prop Hill_01_Large 73.17 67.06 2.20 3
prop Hill_01_Large 72.25 85.03 4.64 2
prop Hill_01_Large 66.78 93.41 2.89 0
prop Hill_01_Large 63.74 115.16 3.22 0
prop Hill_01_Large 41.78 146.11 2.36 1
prop Hill_01_Large 29.69 142.27 3.36 1
prop Hill_01_Large 21.24 148.10 4.96 1
prop Hill_01_Large 11.27 136.16 2.08 0
prop Hill_01_Large 2.85 128.94 4.22 1
prop Hill_01_Large -2.88 122.30 -1.32 2
prop Hill_01_Large -9.36 113.99 4.00 3
prop Hill_01_Large -15.53 101.46 5.42 3
prop Hill_01_Large -15.05 82.97 3.81 2
prop Hill_01_Large -16.96 60.45 3.55 0
prop Hill_01_Large -15.21 46.78 2.04 0
prop Hill_01_Large -12.75 32.70 1.58 3
prop Hill_01_Large 11.79 -15.72 5.60 2
prop Hill_01_Large 22.00 -13.96 4.71 0
prop Hill_01_Large 32.91 -15.18 2.69 2
prop Hill_01_Large 40.78 -17.55 4.42 2
prop Hill_01_Large 51.95 -4.13 0.23 2
prop Hill_01_Large 56.36 4.08 0.50 0
prop Hill_01_Large 60.55 13.36 4.30 1
prop Hill_01_Large 67.02 32.23 0.24 1
prop Hill_01_Large 72.42 44.34 2.25 1
prop Mountain_Large 81.96 55.02 4.06 1
prop Mountain_Large 80.33 96.69 11.65 3
prop Mountain_Large 66.67 125.29 5.00 1
prop Mountain_Large 43.12 149.90 3.58 0
prop Mountain_Large 23.74 152.26 7.77 3
prop Mountain_Large 2.31 145.52 11.22 2
prop Mountain_Large -11.00 127.95 4.91 0
prop Mountain_Large -20.55 103.20 4.35 1
prop Mountain_Large -26.53 71.07 7.51 0
prop Mountain_Large -21.59 20.98 3.24 1
prop Mountain_Large 9.03 -16.75 2.75 0
prop Mountain_Large 30.05 -24.19 4.53 0
prop Mountain_Large 49.30 -17.17 6.34 1
prop Mountain_Large 66.63 6.76 3.72 3
prop Mountain_Large 77.44 27.15 5.04 3
prop Gift_Deco_Red 43.07 130.64 35.56 0
prop Gift_Deco_Red -3.70 6.22 11.50 1
prop Gift_Deco_Red 48.21 85.67 29.81 2
prop Gift_Deco_Red -5.34 -4.78 10.43 3
prop Gift_Deco_Red -6.51 12.41 12.80 1
prop Gift_Deco_Red 46.58 109.49 35.25 0
prop Gift_Deco_Red 61.30 122.17 35.53 0
prop Gift_Deco_Blue 27.12 63.50 20.86 2
prop Gift_Deco_Blue 19.47 73.72 27.31 1
prop Gift_Deco_Blue 26.28 46.84 20.02 1
prop Gift_Deco_Blue 60.24 92.14 34.20 3
prop Gift_Deco_Blue 4.62 4.10 11.38 0
prop Gift_Deco_Blue 16.22 33.73 20.16 3
prop Gift_Deco_Blue 45.00 132.73 34.21 3
prop Candy_Cane_Tall 28.73 25.84 18.28 1
prop Candy_Cane_Tall 47.45 101.78 35.10 2
prop Candy_Cane_Tall -5.47 18.99 11.59 3
prop Candy_Cane_Tall 45.36 110.06 34.50 3
prop Candy_Cane_Tall 28.08 50.88 22.26 1
prop Candy_Cane_Tall -3.85 6.19 13.02 0
prop Candy_Cane_Tall 30.24 39.88 20.07 2
prop Candy_Cane_Tall 31.30 16.57 15.97 3
prop Candy_Cane_Tall 18.25 53.54 20.60 0
prop Candy_Cane_Tall 45.48 133.27 33.03 3
prop Candy_Cane_Tall 59.71 128.28 34.75 3
prop Candy_Cane_Tall 46.26 115.53 33.02 2
sign e 24.0 76.8 27.8
woods 114 16 0 -4 hills 4
)PLAN",
