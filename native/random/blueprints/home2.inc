// The Long Way Home, chapter 2, "Midnight Lake": over the frozen bay to the lighthouse, through the halls below the ice, up the crystal and on to the stars.
// Written by a generator that walks the way (kept with the pictures of the levels, not in this repository): the numbers are its own.
R"PLAN(
# 2-1, Lighthouse Bay: from the fishermen's jetty over the ice and the open water to the light on the far shore, the moon behind it.
# Turned naughty: the long bridge of ice sheets, where every other one turns over.
level 601 like 301 time 1080 face 58 name Lighthouse Bay
open
lamps 0.04
fences 0.15
look clearing
base snow
floor -1 -2 3 1 7 d7
floor -2 -1 5 1 7 d7
floor -2 0 5 1 7 d7
floor -2 1 5 1 7 d7
floor -1 2 3 1 7 d7
a -1 1
a 1 1
look bare
plat 6.4 0 4 6
floor -2 9.4 5 1 5.6 d5 ice
floor -4 10.4 9 1 5.6 d5 ice
floor -5 11.4 11 1 5.6 d5 ice
floor -6 12.4 13 1 5.6 d5 ice
floor -6 13.4 13 1 5.6 d5 ice
floor -6 14.4 13 1 5.6 d5 ice
floor -6 15.4 13 1 5.6 d5 ice
floor -6 16.4 13 1 5.6 d5 ice
floor -5 17.4 11 1 5.6 d5 ice
floor -4 18.4 9 1 5.6 d5 ice
floor -2 19.4 5 1 5.6 d5 ice
save 0 9.9 5.6
walk Penguin_Walk_Only -4 13.4 5.6  3 13.4 5.6
walk Penguin_Walk_Only 4 15.4 5.6  -3 15.4 5.6
walk PolarBear -3 17.4 5.6  3 17.4 5.6
a -5 14.4
a -2 15.4
a 2 12.4
a 5 13.4
a 0 18.4
b -3 11.4
b 3 11.4
b -5 16.4
b 5 16.4
c -3 18.4
prop Crystals_Small -6.8 19 5.1 2
prop Crystals_Small 6.6 10 5.1 3
prop Crystals_Small -6.9 10.4 5.1 1
look bare
ride Ice_Floe 7.7 14.4 5.8  11.7 13 5.8
line Raven_Elevator 9.7 16.9 8.4  9.7 11.9 8.4
hop iceL  14.3 13 6.1
ride Ice_Floe_Big 16.62 13 6.3  20.62 14.4 6.3
look clearing
floor 22.62 13.4 1 3 6.9 d7
floor 23.62 11.4 1 7 6.9 d7
floor 24.62 11.4 1 7 6.9 d7
floor 25.62 11.4 1 7 6.9 d7
floor 26.62 11.4 1 7 6.9 d7
floor 27.62 13.4 1 3 6.9 d7
save 22.72 14.4 6.9
walk Yeti_Little 26.52 16.4 6.9  26.52 12.4 6.9
foe Campfire 24.52 16.4 6.9 w
prop Snow_Fort 25.12 12.8 6.9 1
a 26.12 16.4
a 24.12 12.4
b 25.62 17.4
b 25.62 11.4
c 27.12 12.4
look bare
road 6.5 28.62 14.4 29.62 14.4 d5 ice
trap A 31.57 14.4 6.7
hop iceL 33.62 14.4 6.5
a 33.62 14.4
line Raven_Elevator 33.72 16.9 9.3  33.72 11.9 9.3
trap B 35.67 14.4 6.7
hop iceL 37.72 14.4 6.5
a 37.72 14.4
trap A 39.77 14.4 6.7
hop iceL 41.82 14.4 6.5
a 41.82 14.4
line Raven_Elevator 41.92 16.9 9.3  41.92 11.9 9.3
trap B 43.87 14.4 6.7
floor 44.97 11.4 1 7 6.8 d5 ice
floor 45.97 11.4 1 7 6.8 d5 ice
floor 46.97 10.4 1 9 6.8 d5 ice
floor 47.97 10.4 1 9 6.8 d5 ice
floor 48.97 10.4 1 9 6.8 d5 ice
floor 49.97 10.4 1 9 6.8 d5 ice
floor 50.97 10.4 1 9 6.8 d5 ice
floor 51.97 10.4 1 9 6.8 d5 ice
floor 52.97 10.4 1 9 6.8 d5 ice
floor 53.97 10.4 1 9 6.8 d5 ice
floor 54.97 10.4 1 9 6.8 d5 ice
floor 55.97 11.4 1 7 6.8 d5 ice
floor 56.97 11.4 1 7 6.8 d5 ice
save 45.57 14.4 6.8
walk Penguin 49.57 17.4 6.8  49.57 11.4 6.8
walk PolarBear 51.97 11.4 6.8  51.97 17.4 6.8
walk Penguin_Walk_Only 54.37 17.4 6.8  54.37 11.4 6.8
a 47.97 17.4
a 47.97 11.4
a 50.97 18.4
a 50.97 10.4
a 55.97 14.4
b 52.97 14.4
b 52.97 17.4
b 54.97 11.4
c 52.97 10.4
prop Crystals_Small 55.97 9.2 6.3 2
prop Crystals_Small 45.97 9 6.3 3
prop Crystals_Small 45.77 19.6 6.3 2
ride Ice_Floe 53.97 20.1 7  55.17 24.1 7.6
look clearing
floor 54.17 25.8 3 1 8.2 d7
floor 53.17 26.8 5 1 8.2 d7
floor 53.17 27.8 5 1 8.2 d7
floor 53.17 28.8 5 1 8.2 d7
floor 54.17 29.8 3 1 8.2 d7
save 55.17 25.8 8.2
foe Snowman_Standing 54.17 29.2 8.2 s
foe Snowman_Standing 56.17 29.2 8.2 s
b 53.17 27.8
b 57.17 27.8
a 55.17 29.8
look bare
hop iceL  59.17 28.2 9.2
hop iceL  61.37 27.4 10.2
hop iceL  63.57 28.2 11.2
line Raven_Elevator 61.37 29.9 12.8  61.37 24.9 12.8
floor 64.89 25.8 1 5 11.6 d5 ice
floor 65.89 24.8 1 7 11.6 d5 ice
floor 66.89 23.8 1 9 11.6 d5 ice
floor 67.89 23.8 1 9 11.6 d5 ice
floor 68.89 23.8 1 9 11.6 d5 ice
floor 69.89 23.8 1 9 11.6 d5 ice
floor 70.89 23.8 1 9 11.6 d5 ice
floor 71.89 24.8 1 7 11.6 d5 ice
floor 72.89 25.8 1 5 11.6 d5 ice
save 64.89 27.8 11.6
walk Penguin_Walk_Only 67.29 29.8 11.6  67.29 25.4 11.6  70.69 25.4 11.6  70.69 30.2 11.6  67.29 30.2 11.6  67.29 29.8 11.6
walk Penguin_Walk_Only 67.29 28.8 11.6  67.29 25.4 11.6  70.69 25.4 11.6  70.69 30.2 11.6  67.29 30.2 11.6  67.29 28.8 11.6
walk Penguin_Walk_Only 67.29 27.8 11.6  67.29 25.4 11.6  70.69 25.4 11.6  70.69 30.2 11.6  67.29 30.2 11.6  67.29 27.8 11.6
walk Penguin_Walk_Only 67.29 26.8 11.6  67.29 25.4 11.6  70.69 25.4 11.6  70.69 30.2 11.6  67.29 30.2 11.6  67.29 26.8 11.6
b 68.89 31.8
b 68.89 23.8
b 69.09 27.8
a 67.89 30.8
a 67.89 24.8
a 72.89 27.8
c 69.09 27
prop Crystals_Small 72.89 32.6 11.1 1
prop Crystals_Small 64.89 23 11.1 3
look bare
hop iceL 74.84 27.8 11.6
trap A 76.89 27.8 11.8
hop iceL 78.94 27.8 11.6
line Raven_Elevator 79.04 30.3 14.4  79.04 25.3 14.4
trap B 80.99 27.8 11.8
hop iceL 83.04 27.8 11.6
trap A 85.09 27.8 11.8
look clearing
floor 86.19 26.8 1 3 12.1 d7
floor 87.19 24.8 1 7 12.1 d7
floor 88.19 24.8 1 7 12.1 d7
floor 89.19 24.8 1 7 12.1 d7
floor 90.19 24.8 1 7 12.1 d7
floor 91.19 26.8 1 3 12.1 d7
save 86.19 27.8 12.1
walk PolarBear 88.49 29.8 12.1  88.49 25.8 12.1
walk Yeti_Little 90.09 25.8 12.1  90.09 29.8 12.1
prop Crystals_Small 90.69 31.8 11.6 3
look bare
ride Ice_Floe_Big 93.19 27.8 12.3  97.19 26.6 12.4
line Raven_Elevator 95.19 30.3 14.9  95.19 25.3 14.9
floor 99.19 24.6 1 5 12.7 d5 ice
floor 100.19 23.6 1 7 12.7 d5 ice
floor 101.19 22.6 1 9 12.7 d5 ice
floor 102.19 22.6 1 9 12.7 d5 ice
floor 103.19 22.6 1 9 12.7 d5 ice
floor 104.19 22.6 1 9 12.7 d5 ice
floor 105.19 23.6 1 7 12.7 d5 ice
floor 106.19 24.6 1 5 12.7 d5 ice
save 99.19 26.6 12.7
walk Penguin 101.69 23.6 12.7  101.69 29.6 12.7
walk Penguin_Walk_Only 103.19 29.6 12.7  103.19 23.6 12.7
walk Penguin 104.69 23.6 12.7  104.69 29.6 12.7
prop Crystals_Small 99.69 31.5 12.2 3
hop iceL  108.09 26.6 13.5
road 13.9 109.41 26.6 113.41 26.6 d6 ice
a 109.41 26.6
a 113.41 26.6
b 111.41 26.6
line Raven_Elevator 111.41 29.1 16.1  111.41 24.1 16.1
ride Ice_Floe 115.11 26.6 14.1  119.11 26.6 14.5
look bare
floor 123 24 3 1 15.1 d8
floor 122 25 5 1 15.1 d8
floor 121 26 7 1 15.1 d8
floor 121 27 3 1 15.1 d8
floor 125 27 3 1 15.1 d8
floor 121 28 7 1 15.1 d8
floor 122 29 5 1 15.1 d8
floor 123 30 3 1 15.1 d8
prop Tower_Light 124.00 27.00 15.40 2
save 121 27 15.1
walk PolarBear 122.8 24.6 15.1  125.4 24.6 15.1
a 124 30
a 125 24
b 127 27
rise Ice_Floe 125.27 28.98 16.8 18.8
hop snow  126.34 27.22 19.8
hop snow  125.61 25.29 21.3
hop snow  123.65 24.68 22.8
line Raven_Elevator 123.11 25.29 24.3  128.11 25.29 24.3
rise Ice_Floe 121.91 25.92 23.1 25.4
rise Ice_Floe 121.9 28.05 27.5 25.2
hop snow  123.62 29.32 28.5
hop snow  125.65 28.67 30
floor 126 25 3 3 31.2 d3
exit 127 26 31.2
b 126 25
b 128 27
a 126 27
a 128 25
a 126.34 27.22
a 125.61 25.29
a 123.65 24.68
a 123.62 29.32
a 125.65 28.67
fill
prop DECO_Fir_Tree_Big 50.85 34.42 4.31 3
prop DECO_Fir_Tree_Big 17.01 8.20 4.00 0
)PLAN"
R"PLAN(
prop DECO_Fir_Tree_Big 90.72 35.99 8.76 2
prop DECO_Fir_Tree_Big 0.76 -8.05 4.53 0
prop DECO_Fir_Tree 41.44 4.91 4.16 0
prop DECO_Fir_Tree_Big 13.08 19.09 3.24 0
prop DECO_Fir_Tree 125.17 35.18 12.26 0
prop DECO_Fir_Tree 9.61 -3.24 5.38 2
prop DECO_Fir_Tree_Big 95.37 32.86 10.21 3
prop DECO_Fir_Tree 46.59 32.80 5.07 0
prop DECO_Fir_Tree_Big 127.21 21.25 13.59 2
prop DECO_Fir_Tree_Big 31.07 17.43 5.50 2
prop DECO_Fir_Tree_Big 19.20 6.82 4.30 1
prop DECO_Fir_Tree 57.87 35.85 6.94 2
prop DECO_Fir_Tree_Big 110.97 32.65 10.04 1
prop DECO_Fir_Tree_Big 72.23 17.85 9.53 1
prop DECO_Fir_Tree_Big 113.75 21.77 10.97 0
prop DECO_Fir_Tree 24.76 5.74 5.03 0
prop DECO_Fir_Tree -0.07 -5.55 3.47 3
prop DECO_Fir_Tree_Big 7.72 25.37 4.35 2
prop DECO_Fir_Tree 123.21 38.58 13.42 1
prop DECO_Fir_Tree 39.30 18.13 3.46 3
prop DECO_Fir_Tree 101.70 34.22 11.67 1
prop DECO_Fir_Tree 73.00 36.91 9.83 0
prop DECO_Fir_Tree_Big 131.28 33.69 13.49 2
prop DECO_Fir_Tree_Big 129.07 35.21 13.81 3
prop DECO_Fir_Tree -12.90 10.29 4.39 0
prop DECO_Fir_Tree 66.55 16.47 9.59 0
prop DECO_Fir_Tree 84.75 38.37 8.65 1
prop DECO_Fir_Tree_Big 103.71 15.54 9.99 1
prop DECO_Fir_Tree_Big 5.72 -2.97 5.52 3
prop DECO_Fir_Tree 99.82 36.01 10.28 3
prop DECO_Fir_Tree_Big -5.25 5.35 1.95 0
prop DECO_Fir_Tree_Big 69.25 39.49 9.93 1
prop DECO_Fir_Tree 134.38 18.85 27.54 1
prop DECO_Fir_Tree 34.31 6.12 3.50 2
prop DECO_Fir_Tree_Big 52.62 36.03 5.50 2
prop DECO_Fir_Tree 60.16 37.35 6.68 2
prop DECO_Fir_Tree 48.75 5.33 4.24 1
prop DECO_Fir_Tree_Big 64.54 14.02 3.55 2
prop DECO_Fir_Tree_Big 57.74 2.34 3.30 1
prop DECO_Fir_Tree_Big -6.23 24.73 3.75 3
prop DECO_Fir_Tree -7.48 3.61 3.27 2
prop DECO_Fir_Tree 39.28 9.89 3.88 3
prop DECO_Fir_Tree 80.78 36.56 10.19 0
prop DECO_Fir_Tree 105.95 15.36 10.31 2
prop DECO_Fir_Tree 101.21 18.04 9.44 3
prop DECO_Fir_Tree -10.29 22.62 3.51 2
prop DECO_Fir_Tree -8.71 -2.94 4.37 2
prop DECO_Fir_Tree 68.83 17.79 8.65 2
prop DECO_Fir_Tree_Big 20.33 9.12 3.51 3
prop DECO_Fir_Tree 82.56 22.73 9.39 3
prop DECO_Fir_Tree 19.42 19.69 5.15 3
prop DECO_Fir_Tree 46.47 24.23 3.71 1
prop DECO_Fir_Tree -10.00 -0.52 4.55 3
prop DECO_Fir_Tree_Big 33.00 21.03 5.28 0
prop DECO_Fir_Tree_Big 126.56 17.62 13.84 3
prop DECO_Fir_Tree 30.41 20.92 4.48 1
prop DECO_Fir_Tree_Big 54.00 2.80 3.64 2
prop DECO_Fir_Tree 45.47 3.00 3.27 2
prop DECO_Fir_Tree_Big 7.17 -7.53 5.10 2
prop DECO_Fir_Tree -10.20 18.79 3.79 0
prop DECO_Fir_Tree_Big 118.02 35.00 12.49 3
prop DECO_Fir_Tree_Big 28.10 2.80 4.60 3
prop DECO_Fir_Tree 58.57 6.96 3.04 2
prop DECO_Fir_Tree 11.33 4.05 4.55 3
prop DECO_Fir_Tree 100.08 15.94 9.93 0
prop DECO_Fir_Tree 37.13 19.23 5.42 1
prop DECO_Fir_Tree 59.63 21.42 5.58 2
prop DECO_Fir_Tree_Big 62.79 16.70 3.20 0
prop DECO_Fir_Tree 36.47 21.97 2.78 2
prop DECO_Fir_Tree_Big 24.70 3.46 5.74 1
prop DECO_Fir_Tree 8.44 22.01 3.77 3
prop DECO_Fir_Tree 18.66 21.85 4.67 3
prop DECO_Fir_Tree 65.53 20.02 10.12 0
prop DECO_Fir_Tree_Big 64.45 11.79 4.35 1
prop DECO_Fir_Tree 34.54 9.32 2.70 1
prop DECO_Fir_Tree_Big 92.14 18.12 9.00 0
prop DECO_Fir_Tree_Big 46.25 6.39 3.94 3
prop DECO_Fir_Tree 14.19 9.49 4.17 2
prop DECO_Fir_Tree_Big 113.38 32.34 10.42 3
prop DECO_Fir_Tree_Big 110.77 23.40 11.74 2
prop DECO_Fir_Tree_Big 26.98 21.85 4.44 0
prop DECO_Fir_Tree 48.83 26.59 6.97 1
prop DECO_Fir_Tree 79.25 33.98 8.70 2
prop DECO_Fir_Tree_Big 108.12 34.59 11.42 0
prop DECO_Fir_Tree_Big 131.58 21.12 27.87 3
prop DECO_Fir_Tree -5.26 -8.63 5.86 1
prop DECO_Fir_Tree_Big 36.32 7.24 2.66 2
prop DECO_Fir_Tree_Big 104.36 18.74 8.88 2
prop Hill_01_Large 144.48 13.65 3.37 2
prop Hill_01_Large 143.91 21.85 2.03 3
prop Hill_01_Large 137.26 28.88 5.86 1
prop Hill_01_Large 131.03 35.29 3.18 3
prop Hill_01_Large 121.20 38.26 2.47 0
prop Hill_01_Large 106.15 44.05 1.77 2
prop Hill_01_Large 87.43 47.29 3.48 1
prop Hill_01_Large 73.49 45.73 1.39 3
prop Hill_01_Large 56.40 47.26 3.41 0
prop Hill_01_Large 32.43 46.77 5.90 1
prop Hill_01_Large 21.90 45.04 3.42 0
prop Hill_01_Large 3.08 39.62 1.52 2
prop Hill_01_Large -4.68 34.18 4.80 0
prop Hill_01_Large -16.75 28.63 5.45 3
prop Hill_01_Large -21.15 22.77 4.41 2
prop Hill_01_Large -17.67 13.29 5.87 2
prop Hill_01_Large -21.12 9.23 0.91 0
prop Hill_01_Large -17.89 2.40 1.40 0
prop Hill_01_Large 8.24 -10.38 1.52 1
prop Hill_01_Large 22.52 -13.59 3.27 2
prop Hill_01_Large 30.71 -15.10 4.60 3
prop Hill_01_Large 50.97 -18.61 0.57 0
prop Hill_01_Large 71.59 -17.79 3.96 0
prop Hill_01_Large 85.66 -15.70 1.18 0
prop Hill_01_Large 104.80 -11.67 1.17 0
prop Hill_01_Large 117.99 -9.87 0.07 0
prop Hill_01_Large 125.81 -5.94 2.89 3
prop Hill_01_Large 135.13 0.14 3.09 3
prop Hill_01_Large 145.92 6.71 4.91 0
prop Mountain_Large 156.03 16.57 7.12 3
prop Mountain_Large 147.39 28.28 10.13 1
prop Mountain_Large 132.22 39.72 9.00 0
prop Mountain_Large 106.17 51.92 12.83 3
prop Mountain_Large 78.51 58.45 12.86 0
prop Mountain_Large 46.95 57.35 9.25 3
prop Mountain_Large 9.44 48.80 11.39 2
prop Mountain_Large -3.11 43.92 13.74 1
prop Mountain_Large -23.02 26.85 9.85 1
prop Mountain_Large -33.64 14.33 6.23 1
prop Mountain_Large -25.15 1.88 15.42 3
prop Mountain_Large -6.29 -12.25 6.32 2
prop Mountain_Large 16.37 -20.21 10.90 1
prop Mountain_Large 51.19 -29.04 14.57 2
prop Mountain_Large 71.13 -28.12 7.17 2
prop Mountain_Large 107.03 -19.37 14.18 2
prop Mountain_Large 127.63 -10.71 9.42 1
prop Mountain_Large 144.09 -1.27 7.02 0
woods 91 24 0 -4 hills 4
prop Crystals_Small 86.62 35.36 10.85 2
prop Crystals_Small -6.34 -1.33 5.58 3
prop Crystals_Small 52.96 34.76 6.63 1
prop Crystals_Small 41.54 7.30 4.58 0
prop Crystals_Small 4.06 3.26 5.70 0
prop Crystals_Small 125.33 35.51 13.10 0
prop Crystals_Small 59.59 20.01 5.26 3
prop Crystals_Small 34.04 9.13 4.48 2
prop Crystals_Small 1.85 23.36 3.91 1
prop Crystals_Small 107.15 34.85 11.33 2
prop Crystals_Small 17.88 6.63 4.32 3
prop Crystals_Small 7.17 -3.29 5.63 3
prop Crystals_Small 30.18 11.81 5.02 3
prop Crystals_Small 28.10 5.50 5.34 0
prop Crystals_Small 73.31 37.33 10.64 0
prop Crystals_Small 131.67 23.20 30.54 2
prop Crystals -10.89 6.84 4.04 1
prop Crystals 48.50 34.71 5.89 1
prop Crystals 96.66 15.02 11.12 1
prop Crystals 72.66 18.02 8.83 0
prop Crystals 114.10 34.98 11.59 3
prop Crystals 132.80 18.59 29.07 0
prop Crystals 121.57 18.73 11.98 2
)PLAN",
R"PLAN(
# 2-2, Mushroom Hall: a hall of ice mushrooms round the oldest one. In past the hammers, once round it from cap to cap, on to it, and out over the roof of the hall.
# Turned naughty: the red toadstools between the caps throw him about.
level 602 like 302 time 1140 face 30 name Mushroom Hall
open
lamps 0.03
fences 0.0
look cave
base snow
floor -2 -2 5 1 12 d6
floor -2 -1 5 1 12 d6
floor -2 0 5 1 12 d6
floor -2 1 5 1 12 d6
floor -2 2 5 1 12 d6
a -1 1
a 1 1
look bare
prop Ice_Arch 0 2.6 12 0
tube 12.2 0 3.8 0 7.8
line Raven_Elevator -2.5 5.8 14.8  2.5 5.8 14.8
floor -2 9.6 5 1 12.4 d6
floor -2 10.6 5 1 12.4 d6
floor -2 11.6 5 1 12.4 d6
save 0 9.6 12.4
a -2 10.6
a 2 10.6
road 12.4 0 12.6 0 16.6 d6 ice
hammer n 0 13.6 12.4
a 0 15.6
look cave
floor -2 17.6 5 1 12.7 d6
floor -3 18.6 7 1 12.7 d6
floor -3 19.6 7 1 12.7 d6
floor -3 20.6 7 1 12.7 d6
floor -3 21.6 7 1 12.7 d6
floor -2 22.6 5 1 12.7 d6
save 0 17.6 12.7
walk Penguin_Walk_Only -2 19.6 12.7  2 19.6 12.7
walk PolarBear 2 21.1 12.7  -2 21.1 12.7
b 3 20.6
b -3 20.6
a 0 22.6
look bare
cap B 0 24.8 13.3
a 0 24.8
cap A 0 27.05 14.3
b 0 27.05
line Raven_Elevator -2.5 28.25 16.9  2.5 28.25 16.9
pad Toadstool_Tall 0 28.6 14.1
cap B 0 31.3 18.5
a 0 31.3
cap A 0 33.55 19.7
b 0 33.55
cap C 0 36.1 20.5
save 0 36.1 20.5
a -1 36.1
a 1 36.1
tube 20.7 2.5 36.1 5.5 36.1
line Raven_Elevator 4 38.6 23.3  4 33.6 23.3
cap B 8.5 36.1 21.3
b 8.5 36.1
pad Toadstool_Tall 10.4 36.1 21.1
cap B 13.1 36.1 25.5
a 13.1 36.1
cap C 16 36.1 26.3
save 16 36.1 26.3
b 16 37.1
b 16 35.1
cap A 16 33.55 27.1
a 16 33.55
rise Ice_Floe 16 31.8 27.5 29.9
rise Ice_Floe 16 29.9 30.7 28.5
floor 14 28.2 4 1 30.1 d6
floor 14 27.2 4 1 30.1 d6
floor 14 26.2 4 1 30.1 d6
walk Penguin_Walk_Only 17 26.8 30.1  14 26.8 30.1
c 14 27.2
pad Toadstool_Tall 16 24.7 29.9
cap C 16 21.7 32.5
save 16 21.7 32.5
a 17 21.7
a 15 21.7
cap B 13.1 21.7 33.1
b 13.1 21.7
cap A 10.85 21.7 34.1
a 10.85 21.7
cap C 8.3 21.7 34.9
save 8.3 21.7 34.9
b 8.3 20.7
b 8.3 22.7
pad Toadstool_Tall 8.3 23.9 34.7
cap D 8.3 27 39.2 d26
save 8.3 25.2 39.2
walk PolarBear 6.7 27.2 39.2  9.9 27.2 39.2
a 6.3 27
a 10.3 27
b 8.3 29
pad Toadstool_High 8.3 30.1 39
cap B 8.3 32.8 43.6
a 8.3 32.8
cap B 8.3 35.4 45
b 8.3 35.4
line Raven_Elevator 5.8 35.4 48  10.8 35.4 48
rise Ice_Floe 8.3 37.5 45.4 47.8
rise Ice_Floe 8.3 39.4 48.6 46.4
rise Ice_Floe 8.3 41.3 47.6 49.6
look cave
floor 7.3 43 3 1 49 d6
floor 6.3 44 5 1 49 d6
floor 5.3 45 7 1 49 d6
floor 5.3 46 7 1 49 d6
floor 5.3 47 7 1 49 d6
floor 6.3 48 5 1 49 d6
floor 7.3 49 3 1 49 d6
save 8.3 43 49
walk PolarBear 6.3 45.6 49  10.3 45.6 49
walk Penguin_Walk_Only 10.3 47.2 49  6.3 47.2 49
b 5.3 46
b 11.3 46
c 8.3 49
a 7.3 48
a 9.3 48
look bare
hop iceL  13.1 46 50
tube 50.2 15.22 46 19.22 46
line Raven_Elevator 17.22 48.5 52.8  17.22 43.5 52.8
pad Toadstool_High 21.52 46 50
cap C 24.52 46 54.6
save 24.52 46 54.6
a 24.52 47
a 24.52 45
cap B 27.42 46 55.4
a 27.42 46
pad Toadstool_High 29.32 46 55.2
cap A 31.67 46 59.8
b 31.67 46
cap C 34.22 46 60.8
save 34.22 46 60.8
a 34.22 47
a 34.22 45
cap B 37.12 46 61.4
a 37.12 46
cap A 39.37 46 62.4
b 39.37 46
line Raven_Elevator 40.57 48.5 65  40.57 43.5 65
pad Toadstool_Tall 40.92 46 62.2
cap B 43.62 46 66.6
a 43.62 46
tube 66.8 45.82 46 49.82 46
line Raven_Elevator 47.82 48.5 69.4  47.82 43.5 69.4
look cave
floor 51.62 45 1 3 67.1 d6
floor 52.62 43 1 7 67.1 d6
floor 53.62 43 1 7 67.1 d6
floor 54.62 43 1 7 67.1 d6
floor 55.62 43 1 7 67.1 d6
floor 56.62 45 1 3 67.1 d6
save 51.62 46 67.1
walk Penguin_Walk_Only 53.92 48 67.1  53.92 44 67.1
walk PolarBear 55.52 44 67.1  55.52 48 67.1
look bare
pad Toadstool_Tall 58.12 46 66.9
cap A 60.47 46 71.3
a 60.47 46
cap C 63.02 46 72.1
save 63.02 46 72.1
b 63.02 47
b 63.02 45
look bare
road 71.7 63.02 44.3 63.02 40.3 d6 ice
hammer n 63.02 42.3 71.7
a 63.02 44.3
a 63.02 40.3
look cave
floor 61.02 39.3 5 1 72 d6
floor 61.02 38.3 5 1 72 d6
floor 61.02 37.3 5 1 72 d6
floor 61.02 36.3 5 1 72 d6
floor 61.02 35.3 5 1 72 d6
save 63.02 39.3 72
foe Snowman_Standing 64.02 35.9 72 n
foe Snowman_Standing 62.02 35.9 72 n
b 65.02 37.3
b 61.02 37.3
look bare
pad Toadstool_High 63.02 33.8 71.8
cap D 63.02 30.7 76.4 d24
exit 63.02 29.9 76.4
b 64.62 30.7
b 61.42 30.7
c 63.02 32.1
fill
prop DECO_Fir_Tree 12.33 57.42 47.53 1
prop DECO_Fir_Tree_Big 45.47 53.46 63.14 2
prop DECO_Fir_Tree_Big 11.09 13.22 31.83 1
prop DECO_Fir_Tree_Big -1.68 40.44 18.50 0
prop DECO_Fir_Tree 68.65 50.46 68.21 3
prop DECO_Fir_Tree_Big 53.69 55.73 64.33 3
prop DECO_Fir_Tree_Big 6.45 52.43 45.20 1
prop DECO_Fir_Tree_Big 60.08 23.94 73.53 0
prop DECO_Fir_Tree 62.16 52.83 68.14 3
prop DECO_Fir_Tree 20.72 35.13 24.68 2
prop DECO_Fir_Tree 33.85 39.81 59.50 0
prop DECO_Fir_Tree_Big 56.44 29.02 75.00 3
prop DECO_Fir_Tree_Big -4.54 6.04 10.41 3
prop DECO_Fir_Tree 15.79 50.67 46.67 2
prop DECO_Fir_Tree_Big 0.42 -7.84 8.24 1
prop DECO_Fir_Tree_Big -4.04 40.44 16.61 1
prop DECO_Fir_Tree_Big 26.41 53.05 51.67 1
prop DECO_Fir_Tree 6.78 7.10 9.12 2
prop DECO_Fir_Tree_Big 10.34 -0.56 8.49 3
prop DECO_Fir_Tree 4.82 -6.19 9.13 3
prop DECO_Fir_Tree 39.57 39.17 59.45 2
prop DECO_Fir_Tree_Big 38.48 41.36 60.70 1
prop DECO_Fir_Tree 5.64 9.91 9.85 1
prop DECO_Fir_Tree -1.76 49.20 46.36 2
prop DECO_Fir_Tree_Big 1.93 47.59 45.01 0
prop DECO_Fir_Tree_Big 66.24 50.53 68.43 3
prop DECO_Fir_Tree_Big 7.57 17.35 31.00 0
prop DECO_Fir_Tree 13.39 40.21 23.96 0
prop DECO_Fir_Tree_Big 70.13 48.58 68.68 1
prop DECO_Fir_Tree_Big -6.46 20.04 9.54 1
prop DECO_Fir_Tree_Big 68.94 39.36 70.63 3
prop DECO_Fir_Tree_Big 35.97 51.52 59.13 2
prop DECO_Fir_Tree 70.73 25.62 72.73 1
prop DECO_Fir_Tree -7.86 26.66 10.38 0
prop DECO_Fir_Tree 72.59 28.34 74.05 1
prop DECO_Fir_Tree_Big 57.39 23.08 72.88 0
prop DECO_Fir_Tree_Big 29.51 49.38 52.73 0
prop DECO_Fir_Tree 4.56 5.74 10.87 2
prop DECO_Fir_Tree_Big -5.86 14.27 8.87 1
prop DECO_Fir_Tree 49.62 34.73 64.57 0
prop DECO_Fir_Tree 46.28 42.72 63.81 0
prop DECO_Fir_Tree_Big 8.88 55.58 47.64 1
prop DECO_Fir_Tree_Big -4.16 30.63 16.12 3
prop DECO_Fir_Tree_Big -9.51 11.42 8.76 2
prop DECO_Fir_Tree_Big -7.07 3.26 10.09 0
prop DECO_Fir_Tree_Big 22.49 51.82 48.68 3
prop DECO_Fir_Tree_Big 45.47 50.32 64.78 2
prop DECO_Fir_Tree -0.33 44.26 46.54 1
prop DECO_Fir_Tree_Big 7.90 2.23 9.39 2
prop DECO_Fir_Tree 67.68 22.68 75.34 0
prop DECO_Fir_Tree_Big 59.00 42.65 64.25 2
prop DECO_Fir_Tree 36.15 38.35 59.08 3
prop DECO_Fir_Tree_Big 9.70 -3.96 10.86 1
prop DECO_Fir_Tree 57.23 32.50 75.38 0
prop DECO_Fir_Tree_Big 55.20 26.25 73.04 1
prop DECO_Fir_Tree 9.25 9.23 10.22 1
prop DECO_Fir_Tree 19.23 19.45 28.70 0
prop DECO_Fir_Tree 58.88 51.21 64.51 0
prop DECO_Fir_Tree -3.45 36.27 17.10 3
prop DECO_Fir_Tree_Big 25.66 29.14 26.60 1
prop Hill_01_Large 78.03 25.53 4.36 3
prop Hill_01_Large 78.00 34.03 0.02 0
prop Hill_01_Large 77.62 39.23 1.27 0
prop Hill_01_Large 72.04 45.61 2.23 0
prop Hill_01_Large 65.33 54.13 1.06 2
prop Hill_01_Large 55.66 60.80 0.62 2
prop Hill_01_Large 49.16 62.09 3.62 3
prop Hill_01_Large 36.49 65.72 2.36 1
prop Hill_01_Large 23.70 64.80 5.33 0
prop Hill_01_Large 16.22 63.02 2.41 1
prop Hill_01_Large 8.28 61.53 2.61 2
prop Hill_01_Large -2.02 55.40 0.62 2
prop Hill_01_Large -11.08 46.33 3.60 0
prop Hill_01_Large -14.03 40.21 2.68 2
prop Hill_01_Large -19.75 30.72 1.03 0
prop Hill_01_Large -18.73 25.57 0.42 1
prop Hill_01_Large -17.48 13.13 1.61 0
prop Hill_01_Large -13.43 6.87 2.69 1
prop Hill_01_Large -10.12 1.44 0.08 0
prop Hill_01_Large 6.96 -13.99 1.31 1
prop Hill_01_Large 13.92 -16.51 3.12 3
prop Hill_01_Large 28.35 -17.91 4.94 0
prop Hill_01_Large 35.01 -16.50 2.65 0
prop Hill_01_Large 46.05 -17.62 4.96 3
prop Hill_01_Large 57.24 -13.16 1.92 2
prop Hill_01_Large 63.51 -6.98 3.39 3
prop Hill_01_Large 72.12 0.62 4.35 0
prop Hill_01_Large 76.79 6.36 1.18 0
prop Hill_01_Large 78.01 16.43 3.23 1
prop Mountain_Large 90.25 23.27 8.45 3
prop Mountain_Large 83.66 43.42 15.46 0
prop Mountain_Large 76.67 55.79 8.15 0
prop Mountain_Large 62.68 66.67 8.08 3
prop Mountain_Large 39.84 72.59 14.96 0
prop Mountain_Large 17.79 74.75 9.63 2
prop Mountain_Large 5.06 66.96 7.57 0
prop Mountain_Large -14.60 54.01 14.32 0
prop Mountain_Large -21.60 44.58 14.21 2
prop Mountain_Large -24.96 26.95 8.43 0
prop Mountain_Large -22.56 4.58 6.21 2
prop Mountain_Large -14.51 -8.87 12.80 2
prop Mountain_Large -2.46 -17.90 6.92 0
prop Mountain_Large 20.17 -28.71 12.32 0
prop Mountain_Large 45.06 -24.64 12.15 0
prop Mountain_Large 59.81 -22.81 12.97 3
prop Mountain_Large 77.05 -12.00 6.02 1
prop Mountain_Large 84.82 3.54 12.01 1
sign e 0.0 36.4 20.5
sign w 10.9 21.4 34.1
sign s 63.4 44.3 71.5
woods 92 16 0 -4 hills 4
prop Mushroom_Ice_Deco_Big 0.93 50.67 35.58 2
prop Mushroom_Ice_Deco_Big 61.02 24.16 63.82 3
prop Mushroom_Ice_Deco_Big 21.74 29.27 18.62 1
prop Mushroom_Ice_Deco_Big 64.64 50.03 58.35 0
prop Mushroom_Ice_Deco_Big 23.76 51.12 42.05 0
prop Mushroom_Ice_Deco_Big -3.01 42.98 12.13 1
prop Mushroom_Ice_Deco_Big 31.44 39.67 51.11 1
prop Mushroom_Ice_Deco_Big 20.63 39.94 13.34 1
prop Mushroom_Ice_Deco_Big 56.50 32.87 64.70 2
prop Mushroom_Ice_Deco_Big 8.02 12.62 3.21 1
prop Mushroom_Ice_Deco_Big 48.90 50.27 57.69 1
prop Mushroom_Ice_Deco_Big 68.06 45.74 61.80 2
prop Mushroom_Ice_Deco_Big 48.73 37.54 54.91 1
prop Mushroom_Ice_Deco_Big 34.94 50.69 47.86 0
prop Mushroom_Ice_Deco_Big 17.17 50.52 42.14 2
prop Mushroom_Ice_Deco_Big -4.28 33.95 7.88 2
prop Crystals_Small -7.01 25.57 8.49 3
prop Crystals_Small -7.40 11.42 7.50 3
prop Crystals_Small 22.31 35.39 18.12 1
prop Crystals_Small 47.74 41.82 59.78 1
prop Crystals_Small 32.81 43.03 53.58 3
prop Crystals_Small 58.59 24.66 72.08 0
prop Crystals_Small 23.31 27.18 22.71 1
prop Crystals_Small 15.60 40.35 18.93 0
prop Crystals_Small 22.51 19.27 25.46 1
prop Crystals_Small -3.76 5.70 6.54 0
prop Crystals_Small 6.74 13.85 4.48 0
prop Crystals_Small 0.51 50.27 43.45 0
prop Crystals_Small 42.93 41.77 59.22 3
prop Crystals_Small 41.30 49.95 54.12 3
)PLAN",
R"PLAN(
# 2-3, Crystal Tower: over the ice to a crystal as high as a tower, round and round it, and along a frozen pipe to its little brother.
# Turned naughty: candy canes, sharpened, come up out of the ice.
level 603 like 303 time 1200 face 20 name Crystal Tower
open
lamps 0.03
fences 0.0
look cave
base snow
floor -1 -2 3 1 4 d6
floor -2 -1 5 1 4 d6
floor -2 0 5 1 4 d6
floor -2 1 5 1 4 d6
floor -1 2 3 1 4 d6
a -1 1
a 1 1
look bare
road 4.2 0 3 0 9 d6 ice
cane up 0 5 4
cane up 0 8 4 late
a 0 3
a 0 6.5
a 0 9
look cave
floor -1 10 3 1 4.6 d6 ice
floor -2 11 5 1 4.6 d6 ice
floor -3 12 7 1 4.6 d6 ice
floor -3 13 7 1 4.6 d6 ice
floor -3 14 7 1 4.6 d6 ice
floor -2 15 5 1 4.6 d6 ice
floor -1 16 3 1 4.6 d6 ice
save 0 10 4.6
walk Penguin_Walk_Only -2 12 4.6  2 12 4.6
cane A -2 13.8 4.4  2 13.8 4.4
cane B -1 14.8 4.4  1 14.8 4.4
b -3 13
b 3 13
a 0 15.8
a 0 13.8
look bare
hop iceL  5 13.4 5.6
hop iceL  7.2 12.6 6.6
ride Ice_Floe 9.22 13 6.8  13.22 14.2 7.4
line Raven_Elevator 11.22 15.5 9.4  11.22 10.5 9.4
hop iceL  15.72 14.2 8.2
look cave
floor 17.04 12.2 1 5 8.6 d6
floor 18.04 12.2 1 5 8.6 d6
floor 19.04 12.2 1 5 8.6 d6
floor 20.04 12.2 1 5 8.6 d6
floor 21.04 12.2 1 5 8.6 d6
save 17.04 14.2 8.6
walk PolarBear 19.64 15.2 8.6  19.64 13.2 8.6
b 20.04 16.2
b 20.04 12.2
c 21.04 14.2
look bare
road 8.8 19.04 17.2 19.04 22.2 d6 ice
cane up 19.04 18.7 8.6
cane up 19.04 21.2 8.6 late
a 19.04 17.2
a 19.04 19.95
a 19.04 22.2
hop iceS  18.74 23.93 10
hop iceS  19.34 25.59 11.2
line Raven_Elevator 16.84 25.59 14  21.84 25.59 14
look cave
floor 17.04 26.64 6 1 11.6 d6
floor 17.04 27.64 6 1 11.6 d6
floor 17.04 28.64 6 1 11.6 d6
floor 17.04 29.64 6 1 11.6 d6
save 19.04 26.64 11.6
walk Penguin_Walk_Only 17.04 28.64 11.6  22.04 28.64 11.6
a 18.04 29.14
a 21.04 29.14
b 22.04 27.64
look bare
hop iceL  15.14 28.14 12.6
prop Crystals_Giant 10 28 24.9 0
hop iceL  13.28 27.66 13.2
hop iceL  12.67 29.94 14.4
hop iceL  10.69 31.23 15.6
line Raven_Elevator 10.17 29.94 17.4  15.17 29.94 17.4
a 13.28 27.66
a 12.67 29.94
a 10.69 31.23
floor 7 30 3 3 16.5 d2
save 8 31 16.5
b 7 32
b 9 30
hop iceL  6.72 27.66 17.7
rise Ice_Floe 7.79 25.55 18 20.3
rise Ice_Floe 10 24.7 22.4 20.1
hop iceL  12.21 25.55 23.1
hop iceL  13.28 27.66 24.3
line Raven_Elevator 9.71 25.55 26.1  14.71 25.55 26.1
a 13.28 27.66
b 12.21 25.55
floor 12 30 3 3 25.2 d2
save 13 31 25.2
a 12 30
a 14 32
hop iceL  9.31 31.23 26.5
hop iceL  7.33 29.94 27.8
b 9.31 31.23
rise Ice_Floe 6.72 27.66 28.1 30.4
rise Ice_Floe 7.79 25.55 32.5 30.2
hop iceL  10.23 24.71 33.3
hop iceL  12.53 25.88 34.6
line Raven_Elevator 10.03 25.88 37.6  15.03 25.88 37.6
a 10.23 24.71
floor 13 28 3 3 35.5 d2
save 14 29 35.5
c 15 30
b 13 28
hop iceL  10.8 31.2 36.8
hop iceL  8.25 30.8 38.1
a 10.8 31.2
b 8.25 30.8
floor 6 28 1 3 38.7 d6
floor 5 28 1 3 38.7 d6
floor 4 28 1 3 38.7 d6
tube 38.9 2.2 29 -3.8 29
line Raven_Elevator -0.8 26.5 41.5  -0.8 31.5 41.5
look cave
floor -5.6 28 1 3 39.3 d8 ice
floor -6.6 27 1 5 39.3 d8 ice
floor -7.6 26 1 7 39.3 d8 ice
floor -8.6 26 1 7 39.3 d8 ice
floor -9.6 26 1 7 39.3 d8 ice
floor -10.6 26 1 7 39.3 d8 ice
floor -11.6 26 1 7 39.3 d8 ice
floor -12.6 27 1 5 39.3 d8 ice
floor -13.6 28 1 3 39.3 d8 ice
save -5.6 29 39.3
walk PolarBear -7.6 27 39.3  -7.6 31 39.3
cane A -9.6 27 39.1  -9.6 29 39.1  -9.6 31 39.1
cane up -9.6 28 39.1  -9.6 30 39.1
walk Penguin_Walk_Only -11.6 31 39.3  -11.6 27 39.3
b -10.6 26
b -10.6 32
a -8.6 28
a -8.6 30
a -12.4 29
c -8.6 26
look bare
hop iceL  -10 34 40.3
hop iceL  -9.2 36.2 41.3
line Raven_Elevator -11.7 36.2 44.1  -6.7 36.2 44.1
road 41.5 -9.6 37.52 -9.6 44.52 d6 ice
cane up -9.6 39.02 41.3
cane up -9.6 41.52 41.3 late
cane up -9.6 43.72 41.3
a -9.6 37.52
a -9.6 40.27
a -9.6 44.52
look cave
floor -10.6 45.52 3 1 41.8 d6
floor -12.6 46.52 7 1 41.8 d6
floor -12.6 47.52 7 1 41.8 d6
floor -12.6 48.52 7 1 41.8 d6
floor -12.6 49.52 7 1 41.8 d6
floor -10.6 50.52 3 1 41.8 d6
save -9.6 45.52 41.8
walk Penguin_Walk_Only -11.6 47.82 41.8  -7.6 47.82 41.8
look bare
cane B -10.6 49.42 41.6  -8.6 49.42 41.6
rise Ice_Floe -9.6 52.22 42.2 44.6
rise Ice_Floe -9.6 54.12 45.4 43.2
road 44.8 -9.6 55.82 -9.6 59.82 d6 ice
cane up -9.6 57.32 44.6
a -9.6 55.82
a -9.6 59.32
hop iceL  -10 61.82 46
hop iceL  -9.2 64.02 47.2
line Raven_Elevator -12.5 61.82 48.8  -7.5 61.82 48.8
look cave
floor -11.6 65.34 5 1 47.6 d6
floor -11.6 66.34 5 1 47.6 d6
floor -11.6 67.34 5 1 47.6 d6
floor -11.6 68.34 5 1 47.6 d6
floor -11.6 69.34 5 1 47.6 d6
save -9.6 65.34 47.6
foe Snowman_Standing -10.6 68.74 47.6 s
foe Snowman_Standing -8.6 68.74 47.6 s
b -11.6 67.34
b -7.6 67.34
look bare
road 47.8 -9.6 70.34 -9.6 75.34 d6 ice
cane up -9.6 71.34 47.6
cane up -9.6 73.84 47.6 late
a -9.6 72.54
a -9.6 75.34
jumper M -9.6 76.77 47.8
hop iceL  -9.9 79.2 53.6
hop iceL  -9.3 81.3 54.4
b -9.3 81.3
floor -10.6 82.62 3 1 55 d6
floor -10.6 83.62 3 1 55 d6
floor -10.6 84.62 3 1 55 d6
exit -9.6 83.62 55
b -10.6 82.62
b -8.6 84.62
a -10.6 84.62
a -8.6 82.62
prop Crystals -9.60 87.22 52.00 0
prop Crystals_Small -12.60 85.12 53.50 0
prop Crystals_Small -6.60 84.82 53.50 1
fill
prop DECO_Fir_Tree_Big 1.23 21.96 2.20 2
prop DECO_Fir_Tree -19.24 32.47 37.47 3
prop DECO_Fir_Tree -18.02 70.45 45.24 3
prop DECO_Fir_Tree_Big 3.70 39.61 14.18 1
prop DECO_Fir_Tree_Big -4.04 22.44 38.05 3
prop DECO_Fir_Tree 27.15 30.82 8.76 1
prop DECO_Fir_Tree_Big -9.52 -3.39 2.10 3
prop DECO_Fir_Tree_Big -17.34 36.71 37.88 1
prop DECO_Fir_Tree -6.21 2.83 2.94 3
prop DECO_Fir_Tree 5.53 7.34 2.41 1
prop DECO_Fir_Tree -14.32 87.28 52.15 3
prop DECO_Fir_Tree -1.39 79.00 52.16 2
prop DECO_Fir_Tree_Big -10.67 12.19 3.11 1
prop DECO_Fir_Tree -11.00 9.06 2.19 2
prop DECO_Fir_Tree -5.73 79.17 52.63 2
prop DECO_Fir_Tree -3.25 70.69 43.96 1
prop DECO_Fir_Tree -8.44 9.87 2.52 3
prop DECO_Fir_Tree_Big -17.42 50.79 38.73 3
prop DECO_Fir_Tree_Big -16.38 59.22 41.86 1
prop DECO_Fir_Tree 27.71 15.36 6.89 2
prop DECO_Fir_Tree 27.21 10.69 5.08 2
prop DECO_Fir_Tree -19.44 48.05 37.98 3
prop DECO_Fir_Tree_Big 1.57 47.13 38.83 2
prop DECO_Fir_Tree 9.95 7.54 3.01 2
prop DECO_Fir_Tree_Big 11.10 16.96 2.98 2
prop DECO_Fir_Tree -20.21 68.35 46.22 2
prop DECO_Fir_Tree_Big 27.99 26.49 10.20 3
prop DECO_Fir_Tree -18.05 54.71 39.92 2
prop DECO_Fir_Tree_Big 24.26 35.40 8.96 3
prop DECO_Fir_Tree 24.27 13.22 5.33 1
prop DECO_Fir_Tree_Big 2.57 18.97 2.51 1
prop DECO_Fir_Tree 17.19 38.95 23.01 3
prop DECO_Fir_Tree -22.49 29.30 37.24 2
prop DECO_Fir_Tree_Big 2.96 36.17 15.01 1
prop DECO_Fir_Tree_Big -13.77 78.90 50.54 1
prop DECO_Fir_Tree -11.08 92.10 52.42 3
prop DECO_Fir_Tree_Big 22.02 5.09 7.29 3
prop DECO_Fir_Tree_Big 23.57 8.97 5.76 3
prop DECO_Fir_Tree_Big -7.53 18.69 2.53 2
prop DECO_Fir_Tree 4.68 20.13 0.83 2
prop DECO_Fir_Tree 28.54 17.58 7.37 2
prop DECO_Fir_Tree_Big -19.15 86.35 53.67 2
prop DECO_Fir_Tree -6.36 6.16 2.14 3
prop DECO_Fir_Tree_Big -2.61 49.33 39.52 2
prop DECO_Fir_Tree 6.83 -7.34 0.33 2
prop DECO_Fir_Tree 18.96 37.21 22.30 0
prop DECO_Fir_Tree_Big 5.61 -4.95 1.99 3
prop DECO_Fir_Tree_Big 10.11 3.45 2.48 0
prop DECO_Fir_Tree 10.03 38.69 14.09 1
prop DECO_Fir_Tree 5.05 -9.63 2.95 2
prop DECO_Fir_Tree 1.54 34.45 34.74 0
prop DECO_Fir_Tree_Big 21.59 33.46 8.67 1
prop DECO_Fir_Tree_Big -1.14 -5.84 1.50 1
prop DECO_Fir_Tree 22.78 23.36 8.21 3
prop DECO_Fir_Tree -2.97 88.85 51.96 0
prop DECO_Fir_Tree_Big -15.27 18.13 36.63 3
prop DECO_Fir_Tree -3.20 59.93 41.56 3
prop DECO_Fir_Tree_Big -19.84 64.50 46.35 2
prop DECO_Fir_Tree 6.40 -1.91 2.89 2
prop DECO_Fir_Tree_Big -5.18 57.44 41.74 2
)PLAN"
R"PLAN(
prop DECO_Fir_Tree -0.36 53.62 39.99 2
prop DECO_Fir_Tree 5.66 22.91 16.71 0
prop DECO_Fir_Tree_Big -2.32 40.02 40.35 2
prop DECO_Fir_Tree_Big -20.69 50.70 40.42 0
prop DECO_Fir_Tree 4.95 4.29 0.50 0
prop DECO_Fir_Tree_Big -15.94 81.23 51.69 0
prop DECO_Fir_Tree_Big -15.02 65.41 43.79 3
prop DECO_Fir_Tree_Big -15.86 70.93 43.80 1
prop DECO_Fir_Tree -9.42 3.71 0.01 1
prop DECO_Fir_Tree_Big 20.68 7.29 6.11 2
prop DECO_Fir_Tree -8.48 21.20 36.90 2
prop DECO_Fir_Tree_Big -10.33 16.77 1.59 2
prop DECO_Fir_Tree_Big 10.37 36.31 15.18 1
prop DECO_Fir_Tree_Big 18.99 33.79 8.85 1
prop DECO_Fir_Tree_Big -20.47 24.97 38.00 1
prop DECO_Fir_Tree -2.49 36.57 38.81 0
prop DECO_Fir_Tree -16.78 39.76 38.20 1
prop DECO_Fir_Tree_Big 10.77 -1.33 0.86 2
prop DECO_Fir_Tree_Big -16.67 90.85 51.29 0
prop DECO_Fir_Tree_Big -7.77 -0.53 2.99 3
prop DECO_Fir_Tree 13.58 18.06 4.90 2
prop DECO_Fir_Tree_Big -4.19 -9.21 1.37 3
prop DECO_Fir_Tree_Big -3.31 65.23 44.49 2
prop DECO_Fir_Tree 12.72 10.46 3.96 3
prop DECO_Fir_Tree_Big 25.35 19.78 6.33 3
prop DECO_Fir_Tree 0.87 -9.78 1.12 0
prop DECO_Fir_Tree_Big -0.60 63.47 44.86 0
prop DECO_Fir_Tree -4.03 41.74 38.17 2
prop DECO_Fir_Tree_Big 8.68 20.29 19.35 2
prop DECO_Fir_Tree_Big -16.00 56.91 40.97 3
prop DECO_Fir_Tree -16.54 78.35 52.56 3
prop DECO_Fir_Tree -14.36 73.54 44.43 3
prop DECO_Fir_Tree_Big 25.65 22.14 9.88 3
prop DECO_Fir_Tree_Big -5.72 52.65 40.46 2
prop DECO_Fir_Tree -17.55 88.73 51.26 1
prop DECO_Fir_Tree -10.40 -0.60 1.94 1
prop DECO_Fir_Tree_Big -9.11 88.56 53.58 1
prop DECO_Fir_Tree_Big -13.45 42.67 38.34 0
prop DECO_Fir_Tree -0.63 37.86 37.81 2
prop DECO_Fir_Tree -0.94 65.96 44.91 1
prop DECO_Fir_Tree_Big -0.88 70.04 44.24 2
prop DECO_Fir_Tree 17.42 8.39 7.57 3
prop DECO_Fir_Tree -1.01 72.73 45.04 1
prop DECO_Fir_Tree -19.01 73.62 46.12 0
prop DECO_Fir_Tree_Big 8.13 -3.73 1.41 1
prop DECO_Fir_Tree -3.34 -4.33 2.06 2
prop DECO_Fir_Tree -1.30 76.13 45.50 3
prop DECO_Fir_Tree_Big 13.07 21.90 21.14 2
prop DECO_Fir_Tree -21.22 45.39 37.84 3
prop DECO_Fir_Tree_Big -2.44 44.48 39.70 0
prop DECO_Fir_Tree 6.70 19.23 2.29 3
prop DECO_Fir_Tree_Big -16.97 30.04 35.60 0
prop DECO_Fir_Tree -5.99 10.50 1.05 0
prop DECO_Fir_Tree_Big -2.81 55.31 42.12 3
prop DECO_Fir_Tree 22.75 20.88 5.07 3
prop DECO_Fir_Tree -0.74 58.08 41.51 0
prop DECO_Fir_Tree_Big 8.53 1.63 2.17 1
prop DECO_Fir_Tree 14.33 40.85 22.46 2
prop DECO_Fir_Tree -5.99 74.93 46.51 0
prop DECO_Fir_Tree_Big -3.60 51.62 39.06 0
prop DECO_Fir_Tree -1.67 -9.53 0.19 1
prop DECO_Fir_Tree -0.24 42.24 39.48 0
prop DECO_Fir_Tree_Big 1.22 49.38 39.13 2
prop DECO_Fir_Tree 24.01 6.52 6.30 3
prop DECO_Fir_Tree_Big 29.71 12.11 5.08 2
prop DECO_Fir_Tree -16.85 20.95 37.10 1
prop DECO_Fir_Tree 6.91 16.04 4.46 2
prop DECO_Fir_Tree 0.74 -7.13 2.32 3
prop DECO_Fir_Tree_Big 25.29 26.61 9.51 1
prop DECO_Fir_Tree_Big -18.01 76.65 46.67 0
prop DECO_Fir_Tree 17.03 35.57 23.49 0
prop DECO_Fir_Tree 29.32 32.86 9.24 0
prop DECO_Fir_Tree_Big -18.68 59.62 43.43 3
prop DECO_Fir_Tree -3.64 75.88 45.77 1
prop DECO_Fir_Tree 28.09 36.00 10.32 0
prop DECO_Fir_Tree -0.28 83.67 51.70 1
prop DECO_Fir_Tree 26.17 5.03 6.24 2
prop DECO_Fir_Tree 14.41 6.34 6.52 3
prop DECO_Fir_Tree 7.32 36.20 13.25 0
prop DECO_Fir_Tree -0.54 25.73 35.36 1
prop DECO_Fir_Tree -6.39 87.48 53.78 1
prop DECO_Fir_Tree -0.79 20.58 3.26 1
prop DECO_Fir_Tree -4.32 85.71 53.41 3
prop DECO_Fir_Tree 12.09 4.73 5.46 0
prop DECO_Fir_Tree_Big 4.85 16.93 2.21 3
prop DECO_Fir_Tree -0.12 81.32 53.65 0
prop DECO_Fir_Tree -11.63 88.30 53.59 0
prop DECO_Fir_Tree -6.90 -7.56 0.34 0
prop DECO_Fir_Tree -8.33 7.64 3.33 1
prop DECO_Fir_Tree_Big -7.25 15.15 2.43 0
prop DECO_Fir_Tree_Big 30.37 28.90 9.24 0
prop DECO_Fir_Tree_Big 14.29 4.04 5.62 1
prop DECO_Fir_Tree_Big -13.07 39.19 37.86 2
prop DECO_Fir_Tree 7.96 5.88 3.73 1
prop DECO_Fir_Tree_Big -10.31 22.46 36.18 1
prop DECO_Fir_Tree -17.50 24.42 35.31 0
prop DECO_Fir_Tree_Big 7.73 38.52 15.49 3
prop DECO_Fir_Tree 5.28 2.00 1.91 2
prop DECO_Fir_Tree_Big -2.51 32.37 37.45 2
prop DECO_Fir_Tree_Big 2.88 -8.49 2.31 3
prop DECO_Fir_Tree -6.01 54.90 42.40 2
prop DECO_Fir_Tree_Big -16.08 48.05 39.46 1
prop Hill_01_Large 38.22 41.81 1.67 0
prop Hill_01_Large 36.75 52.13 2.53 1
prop Hill_01_Large 33.93 65.57 0.99 2
prop Hill_01_Large 32.76 72.20 2.55 3
prop Hill_01_Large 28.20 83.19 3.00 2
prop Hill_01_Large 20.20 94.87 1.57 2
prop Hill_01_Large 16.11 98.21 3.12 0
prop Hill_01_Large 7.77 101.80 0.20 2
prop Hill_01_Large -0.48 96.92 5.71 0
prop Hill_01_Large -4.56 101.88 3.45 3
prop Hill_01_Large -20.76 81.36 5.44 0
prop Hill_01_Large -23.35 75.75 5.97 0
prop Hill_01_Large -26.01 67.42 4.74 2
prop Hill_01_Large -27.70 54.72 4.62 2
prop Hill_01_Large -29.46 41.33 0.26 3
prop Hill_01_Large -28.21 26.38 1.48 3
prop Hill_01_Large -26.45 19.45 1.69 0
prop Hill_01_Large -23.34 7.05 0.17 2
prop Hill_01_Large -19.78 -2.01 3.59 3
prop Hill_01_Large -11.90 -10.49 4.53 0
prop Hill_01_Large -4.29 -17.97 1.50 3
prop Hill_01_Large 2.03 -14.60 2.55 3
prop Hill_01_Large 7.44 -19.56 5.14 0
prop Hill_01_Large 15.09 -14.19 1.58 2
prop Hill_01_Large 21.34 -6.72 5.61 0
prop Hill_01_Large 27.06 0.06 2.74 3
prop Hill_01_Large 29.42 5.32 0.86 3
prop Hill_01_Large 34.61 19.79 4.83 1
prop Hill_01_Large 38.78 27.48 4.59 2
prop Mountain_Large 47.76 46.35 10.08 1
prop Mountain_Large 47.66 60.97 15.63 1
prop Mountain_Large 35.20 87.52 13.82 1
prop Mountain_Large 22.52 104.87 8.47 2
prop Mountain_Large 9.16 109.37 10.38 3
prop Mountain_Large -6.36 107.37 10.90 1
prop Mountain_Large -17.60 99.35 10.66 0
prop Mountain_Large -28.65 87.28 13.17 2
prop Mountain_Large -34.98 67.22 12.17 3
prop Mountain_Large -39.91 43.74 12.05 0
prop Mountain_Large -37.79 22.47 9.84 1
prop Mountain_Large -25.47 -6.47 10.22 0
prop Mountain_Large -16.95 -16.44 6.94 2
prop Mountain_Large -2.97 -24.50 6.67 0
prop Mountain_Large 10.13 -23.93 10.22 2
prop Mountain_Large 22.71 -17.76 9.97 0
prop Mountain_Large 34.19 -4.53 7.15 2
prop Mountain_Large 41.70 16.94 12.92 3
sign w 17.0 26.3 11.6
woods 93 43 0 -4 hills 4
prop Crystals -6.28 89.48 50.80 2
prop Crystals 9.94 6.66 4.31 2
prop Crystals 25.25 7.89 1.55 0
prop Crystals -17.54 76.92 41.66 1
prop Crystals 19.00 37.80 22.70 3
prop Crystals 16.21 4.76 1.75 0
prop Crystals -10.70 20.02 34.42 2
prop Crystals 11.29 40.67 19.62 3
prop Crystals -10.54 2.75 0.30 1
prop Crystals 11.25 19.67 29.05 2
prop Crystals_Small -15.97 82.28 48.20 0
prop Crystals_Small -6.22 61.76 42.39 0
prop Crystals_Small -1.51 24.04 32.44 0
prop Crystals_Small 4.88 -2.82 1.29 1
prop Crystals_Small -12.49 43.07 34.66 0
prop Crystals_Small -4.96 72.64 44.81 2
prop Crystals_Small -7.13 13.50 0.36 3
prop Crystals_Small -3.73 58.58 37.87 1
prop Crystals_Small 27.31 30.72 9.39 0
prop Crystals_Small 8.56 2.03 -2.83 1
prop Crystals_Small -16.21 46.29 38.35 2
prop Crystals_Small -4.89 34.54 36.37 2
prop Crystals_Small 27.82 16.48 2.70 0
prop Crystals_Small 5.21 36.23 10.20 3
prop Crystals_Small -5.80 42.31 36.02 1
prop Crystals_Small -0.14 -7.56 1.19 3
prop Crystals_Small 4.16 7.58 -1.90 1
prop Crystals_Small -3.36 17.69 -1.33 0
prop Crystals_Small 5.38 18.45 -1.04 3
prop Crystals_Small -17.59 23.10 36.46 1
prop Crystals_Small -16.21 41.32 38.01 3
prop Crystals_Small 24.11 34.12 5.57 1
)PLAN",
R"PLAN(
# 2-4, Ladder to the Moon: up out of the last cave, lift after lift, then over the stars towards the moon.
# Turned naughty: the rungs of the ladder turn over.
level 604 like 304 time 1200 face 62 name Ladder to the Moon
open
lamps 0.05
fences 0.05
look cave
base snow
floor -1 -2 3 1 0 d6
floor -2 -1 5 1 0 d6
floor -2 0 5 1 0 d6
floor -2 1 5 1 0 d6
floor -1 2 3 1 0 d6
a -1 1
a 1 1
look bare
road 0 0 3 0 6 d6
hammer n 0 5 0
a 0 6
cap B 0 8.2 1
b 0 8.2
cap A 0 10.45 2.2
look cave
floor -1 11.5 4 1 2.8 d6
floor -2 12.5 6 1 2.8 d6
floor -2 13.5 6 1 2.8 d6
floor -2 14.5 6 1 2.8 d6
floor -1 15.5 4 1 2.8 d6
save 0 11.5 2.8
walk PolarBear -1 14.1 2.8  3 14.1 2.8
a -2 13.5
a 3 13.5
c 0 15.5
look bare
lift L 4.85 13.5 3  6.35 13.5 9
line Raven_Elevator 5.55 16 8.2  5.55 11 8.2
look ridge
floor 8.2 11.5 1 5 9 d6
floor 9.2 11.5 1 5 9 d6
floor 10.2 11.5 1 5 9 d6
floor 11.2 11.5 1 5 9 d6
save 8.2 13.5 9
walk Wintertroll 10.5 14.5 9  10.5 12.5 9
b 10.2 15.5
b 10.2 11.5
look bare
road 9 12.2 13.5 14.2 13.5 d6
hop iceL  16.2 13.9 10.1
hop iceL  18.4 13.1 11.2
line Raven_Elevator 18.4 15.6 14  18.4 10.6 14
lift S 20.32 13.5 11.4  20.32 13.5 17.6
look ridge
floor 21.92 11.5 1 5 17.6 d6
floor 22.92 10.5 1 7 17.6 d6
floor 23.92 10.5 1 7 17.6 d6
floor 24.92 10.5 1 7 17.6 d6
floor 25.92 11.5 1 5 17.6 d6
save 21.92 13.5 17.6
walk Yeti_Little 24.32 15.5 17.6  24.32 11.5 17.6
a 23.92 16.5
a 23.92 10.5
a 25.92 13.5
look bare
road 17.6 23.92 17.5 23.92 21.5 d6
mill n 23.92 19.5 17.6 clear
b 23.92 17.5
b 23.92 21.5
floor 22.92 22.5 4 1 18 d6
floor 22.92 23.5 4 1 18 d6
floor 22.92 24.5 4 1 18 d6
floor 22.92 25.5 4 1 18 d6
save 23.92 22.5 18
foe Snowman_Standing 25.92 24.6 18 s
c 22.92 25
trap A 23.92 27.45 19
trap B 23.92 29.45 20
a 23.92 29.45
trap A 23.92 31.45 21
trap B 23.92 33.45 22
a 23.92 33.45
floor 22.92 34.5 3 1 22.6 d6
floor 21.92 35.5 5 1 22.6 d6
floor 21.92 36.5 5 1 22.6 d6
floor 21.92 37.5 5 1 22.6 d6
floor 22.92 38.5 3 1 22.6 d6
save 23.92 34.5 22.6
walk Wintertroll 22.92 37.1 22.6  24.92 37.1 22.6
b 21.92 36.5
b 25.92 36.5
a 23.92 38.5
lift L 27.77 36.5 22.8  29.27 36.5 29
line Raven_Elevator 28.47 39 28.2  28.47 34 28.2
look ridge
floor 31.12 35.5 1 3 29 d6
floor 32.12 33.5 1 7 29 d6
floor 33.12 33.5 1 7 29 d6
floor 34.12 33.5 1 7 29 d6
floor 35.12 33.5 1 7 29 d6
floor 36.12 35.5 1 3 29 d6
save 31.12 36.5 29
walk PolarBear 33.62 38.5 29  33.62 34.5 29
walk PolarBear 34.92 34.5 29  34.92 38.5 29
b 34.12 39.5
b 34.12 33.5
a 35.62 37.5
a 35.62 35.5
look bare
look bare
hop iceL  38.12 36.9 30.1
hop iceL  40.32 36.1 31.2
line Raven_Elevator 40.32 38.6 34  40.32 33.6 34
road 31.2 41.64 36.5 46.64 36.5 d6
mill e 44.14 36.5 31.2 clear
b 41.64 36.5
b 46.64 36.5
look ridge
floor 47.64 34.5 1 5 31.5 d6
floor 48.64 34.5 1 5 31.5 d6
floor 49.64 34.5 1 5 31.5 d6
floor 50.64 34.5 1 5 31.5 d6
floor 51.64 34.5 1 5 31.5 d6
save 47.64 36.5 31.5
walk Wintertroll 50.24 37.5 31.5  50.24 35.5 31.5
look bare
trap A 53.59 36.5 32.5
trap B 55.59 36.5 33.5
a 55.59 36.5
trap A 57.59 36.5 34.5
trap B 59.59 36.5 35.5
a 59.59 36.5
look ridge
floor 60.64 34.5 1 5 35.8 d6
floor 61.64 34.5 1 5 35.8 d6
floor 62.64 34.5 1 5 35.8 d6
floor 63.64 34.5 1 5 35.8 d6
floor 64.64 34.5 1 5 35.8 d6
save 60.64 36.5 35.8
foe Snowman_Standing 64.04 37.5 35.8 w
foe Snowman_Standing 64.04 35.5 35.8 w
look bare
ride Star_Float 66.34 36.5 36  70.34 35.3 37
line Raven_Elevator 68.34 39 38.8  68.34 34 38.8
floor 72.04 34.3 1 3 37.3 d6
floor 73.04 34.3 1 3 37.3 d6
floor 74.04 34.3 1 3 37.3 d6
a 73.04 36.3
a 73.04 34.3
trap B 75.99 35.3 38.4
trap A 77.99 35.3 39.5
a 77.99 35.3
trap B 79.99 35.3 40.6
floor 81.04 33.3 1 4 41.1 d6
floor 82.04 33.3 1 4 41.1 d6
floor 83.04 33.3 1 4 41.1 d6
floor 84.04 33.3 1 4 41.1 d6
save 81.04 35.3 41.1
walk Wintertroll 83.14 36.3 41.1  83.14 33.3 41.1
b 82.54 33.3
c 83.54 35.3
rise Star_Float 82.54 38 41.5 43.9
rise Star_Float 82.54 39.9 44.9 42.7
rise Star_Float 82.54 41.8 43.9 46.1
floor 81.54 43.5 3 1 45.5 d6
floor 81.54 44.5 3 1 45.5 d6
floor 81.54 45.5 3 1 45.5 d6
save 82.54 44.5 45.5
a 81.54 44.5
a 83.54 44.5
hop iceL  85.44 44.5 46.5
lift S 87.36 44.5 46.7  87.36 44.5 52.9
floor 88.96 43.5 1 3 53.3 d6
floor 89.96 43.5 1 3 53.3 d6
floor 90.96 43.5 1 3 53.3 d6
a 90.96 44.5
a 88.96 44.5
trap A 92.91 44.5 54.2
trap B 94.91 44.5 55.1
a 94.91 44.5
trap A 96.91 44.5 56
trap B 98.91 44.5 56.9
a 98.91 44.5
look ridge
floor 99.96 42.5 1 4 56.9 d6
floor 100.96 41.5 1 6 56.9 d6
floor 101.96 41.5 1 6 56.9 d6
floor 102.96 41.5 1 6 56.9 d6
floor 103.96 42.5 1 4 56.9 d6
save 100.96 44.5 56.9
foe Snowman_Standing 103.36 45.5 56.9 w
foe Snowman_Standing 103.36 42.5 56.9 w
b 101.96 46.5
b 101.96 41.5
look bare
ride Star_Float 105.66 44.5 57.1  109.66 45.7 58.5
line Raven_Elevator 107.66 47 59.9  107.66 42 59.9
trap A 112.31 45.7 59.6
trap B 114.01 45.7 60.7
a 114.01 45.7
rise Star_Float 115.46 45.7 61.1 63.3
rise Star_Float 117.36 45.7 64.3 62.3
rise Star_Float 119.26 45.7 63.3 65.5
rise Star_Float 121.16 45.7 66.1 64.3
floor 122.86 44.7 1 3 65.3 d6
floor 123.86 43.7 1 5 65.3 d6
floor 124.86 42.7 1 7 65.3 d6
floor 125.86 42.7 1 7 65.3 d6
floor 126.86 42.7 1 7 65.3 d6
floor 127.86 43.7 1 5 65.3 d6
floor 128.86 44.7 1 3 65.3 d6
save 122.86 45.7 65.3
exit 126.86 45.7 65.3
b 125.86 48.7
b 125.86 42.7
c 127.86 47.7
c 127.86 43.7
a 128.86 45.7
prop Fir_Star 124.29 41.38 68.04 1
prop Fir_Star 127.73 41.50 68.46 3
prop Fir_Star 130.13 43.98 68.25 0
prop Fir_Star 130.13 47.42 68.25 3
prop Fir_Star 127.73 49.90 68.46 2
prop Fir_Star 124.29 50.02 68.04 0
fill
prop DECO_Fir_Tree 21.81 2.59 16.23 3
prop DECO_Fir_Tree -3.79 -10.15 -3.82 2
prop DECO_Fir_Tree_Big 136.14 41.83 62.51 1
prop DECO_Fir_Tree 32.93 12.02 15.45 0
prop DECO_Fir_Tree_Big 96.12 38.42 54.84 0
prop DECO_Fir_Tree 77.57 43.56 42.35 0
prop DECO_Fir_Tree_Big -4.48 21.59 -0.65 2
prop DECO_Fir_Tree 93.34 49.37 50.43 1
prop DECO_Fir_Tree 109.53 52.33 53.34 2
prop DECO_Fir_Tree_Big 14.52 34.10 20.52 1
prop DECO_Fir_Tree 128.56 54.29 62.55 2
prop DECO_Fir_Tree_Big 119.01 52.18 60.49 0
prop DECO_Fir_Tree_Big 69.46 26.83 34.98 2
prop DECO_Fir_Tree -8.87 19.96 0.37 0
prop DECO_Fir_Tree_Big 17.73 31.20 20.57 2
prop DECO_Fir_Tree 87.26 36.24 39.78 1
prop DECO_Fir_Tree_Big 19.80 5.17 15.74 0
prop DECO_Fir_Tree_Big 93.17 37.99 49.45 0
prop DECO_Fir_Tree_Big 30.52 12.28 14.03 3
prop DECO_Fir_Tree_Big 6.85 4.74 -2.23 0
prop DECO_Fir_Tree_Big 89.33 27.55 38.63 2
prop DECO_Fir_Tree_Big 42.21 41.97 27.73 2
prop DECO_Fir_Tree -7.22 -5.37 -3.81 1
prop DECO_Fir_Tree 65.71 31.43 33.85 1
prop DECO_Fir_Tree 15.96 6.06 6.13 2
prop DECO_Fir_Tree_Big 132.13 41.25 62.10 1
prop DECO_Fir_Tree 0.20 24.27 1.09 0
prop DECO_Fir_Tree 55.35 33.52 28.67 1
prop DECO_Fir_Tree 56.17 35.82 34.11 3
prop DECO_Fir_Tree 26.32 28.74 14.02 2
prop DECO_Fir_Tree 7.52 18.64 6.12 3
prop DECO_Fir_Tree_Big 114.18 37.97 58.24 0
prop DECO_Fir_Tree_Big 29.56 42.18 27.00 2
prop DECO_Fir_Tree_Big -6.24 18.26 -0.78 2
prop DECO_Fir_Tree_Big 121.61 37.85 63.89 0
prop DECO_Fir_Tree_Big 14.65 39.97 19.96 3
prop DECO_Fir_Tree_Big 67.04 43.36 34.28 3
prop DECO_Fir_Tree 85.08 27.96 39.04 3
prop DECO_Fir_Tree 36.19 24.89 25.44 3
prop DECO_Fir_Tree_Big 32.39 19.37 16.03 1
prop DECO_Fir_Tree_Big -1.55 22.14 -0.67 1
prop DECO_Fir_Tree 127.97 39.01 63.10 2
prop DECO_Fir_Tree -6.40 5.30 -2.78 3
prop DECO_Fir_Tree 134.61 51.17 63.56 3
prop DECO_Fir_Tree_Big 72.93 46.93 42.34 1
prop DECO_Fir_Tree 26.68 31.32 18.71 3
prop DECO_Fir_Tree_Big -1.14 -8.28 -1.94 2
prop DECO_Fir_Tree_Big 62.62 46.03 32.93 3
prop DECO_Fir_Tree_Big 46.26 42.66 30.37 2
prop DECO_Fir_Tree 2.48 23.56 1.61 3
prop DECO_Fir_Tree_Big 3.37 5.75 -2.88 0
prop DECO_Fir_Tree 94.43 46.04 50.44 1
prop DECO_Fir_Tree_Big 6.64 20.96 5.23 3
prop DECO_Fir_Tree 55.32 40.87 27.69 0
prop DECO_Fir_Tree 97.77 33.18 54.53 0
prop DECO_Fir_Tree_Big 88.69 39.46 50.36 2
prop DECO_Fir_Tree 13.76 5.47 6.02 1
prop DECO_Fir_Tree_Big 29.36 4.43 14.61 0
prop DECO_Fir_Tree_Big 26.78 5.69 14.84 1
prop DECO_Fir_Tree_Big 127.09 36.83 63.92 2
prop Hill_01_Large 140.59 22.57 1.20 0
prop Hill_01_Large 142.57 31.16 5.06 3
prop Hill_01_Large 136.53 38.32 3.77 0
prop Hill_01_Large 116.85 56.02 5.18 3
prop Hill_01_Large 102.24 58.90 1.65 1
prop Hill_01_Large 90.22 63.81 4.18 2
prop Hill_01_Large 69.00 67.06 5.96 3
prop Hill_01_Large 59.01 63.75 4.00 0
prop Hill_01_Large 38.23 64.63 1.19 0
prop Hill_01_Large 21.73 57.46 4.01 0
prop Hill_01_Large 11.72 53.97 3.11 1
prop Hill_01_Large 2.12 48.33 2.45 0
prop Hill_01_Large -7.62 39.20 2.72 3
prop Hill_01_Large -18.64 33.61 3.77 1
prop Hill_01_Large -16.30 21.52 5.50 1
prop Hill_01_Large -18.78 15.72 3.52 0
prop Hill_01_Large -15.20 7.84 3.89 2
prop Hill_01_Large 8.60 -7.84 0.83 0
prop Hill_01_Large 24.84 -12.69 3.98 2
prop Hill_01_Large 39.97 -15.69 0.70 1
prop Hill_01_Large 52.84 -15.77 5.57 0
prop Hill_01_Large 71.66 -19.75 1.02 1
prop Hill_01_Large 83.68 -15.43 4.48 0
prop Hill_01_Large 101.57 -15.26 1.86 1
prop Hill_01_Large 119.47 -5.39 4.76 2
prop Hill_01_Large 130.92 -1.00 3.57 2
prop Hill_01_Large 136.80 6.56 1.86 2
prop Hill_01_Large 146.66 14.21 4.11 0
prop Mountain_Large 149.44 24.66 8.52 1
prop Mountain_Large 147.22 36.65 14.40 2
prop Mountain_Large 132.98 56.76 8.82 1
prop Mountain_Large 107.88 68.53 7.41 2
prop Mountain_Large 81.89 70.32 9.34 2
prop Mountain_Large 45.68 72.06 14.69 2
prop Mountain_Large 12.68 65.77 14.42 2
prop Mountain_Large -10.04 51.33 11.62 0
prop Mountain_Large -26.77 35.94 12.75 3
prop Mountain_Large -25.22 22.11 11.57 0
prop Mountain_Large -20.40 1.91 14.86 2
prop Mountain_Large 21.50 -19.85 10.46 3
prop Mountain_Large 43.88 -25.44 7.70 0
prop Mountain_Large 76.96 -29.21 7.74 1
prop Mountain_Large 102.50 -22.53 13.85 2
prop Mountain_Large 129.91 -9.37 11.94 1
prop Mountain_Large 150.07 7.07 13.37 1
woods 94 16 0 -4 hills 4
prop Fir_Star 85.82 40.84 45.03 3
prop Fir_Star 21.29 42.45 29.59 3
prop Fir_Star 106.66 50.45 61.15 3
prop Fir_Star 114.92 52.37 65.16 2
prop Fir_Star 16.90 23.73 17.93 3
prop Fir_Star 60.29 28.55 39.22 3
prop Fir_Star 64.59 44.79 35.92 0
prop Fir_Star 76.56 28.92 37.59 2
prop Fir_Star 77.72 41.00 47.17 1
prop Fir_Star 129.05 40.25 69.55 1
prop Fir_Star 76.94 48.75 43.86 3
prop Fir_Star -5.73 -4.73 5.97 3
prop Fir_Star 20.27 4.86 25.35 3
prop Fir_Star -5.04 12.60 1.93 2
prop Fir_Star 131.48 53.63 66.83 3
prop Fir_Star 112.57 48.47 59.44 3
prop Fir_Star 77.91 37.46 44.84 1
prop Fir_Star -3.88 7.90 4.00 2
prop Fir_Star 125.94 35.95 71.48 3
prop Fir_Star 119.49 41.55 70.67 0
prop Fir_Star 87.74 31.67 49.70 0
prop Fir_Star 44.71 32.59 31.77 1
prop Fir_Star 89.69 36.15 40.76 2
prop Fir_Star 120.79 53.70 69.85 0
prop Fir_Star 19.66 32.35 25.66 1
prop Fir_Star -1.68 -6.47 -0.29 3
)PLAN",
