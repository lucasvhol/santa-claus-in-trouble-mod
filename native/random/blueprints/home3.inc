// The Long Way Home, chapter 3, "Stormy Ridge": into the storm: the ridge with its vane, the train on the viaduct, the abbey and its bells, and at last above the clouds.
// Written by a generator that walks the way (kept with the pictures of the levels, not in this repository): the numbers are its own.
R"PLAN(
# 3-1, Howling Wind: along the ridge in the storm to the great weather vane on its hill.
# Turned naughty: the wind itself. It shoves him from the side, turns the mills and tips the boards.
level 601 like 401 time 1140 face 10 name Howling Wind
open
lamps 0.03
fences 0.12
look ridge
base snow
floor -1 -2 3 1 8 d11
floor -2 -1 5 1 8 d11
floor -2 0 5 1 8 d11
floor -2 1 5 1 8 d11
floor -1 2 3 1 8 d11
a -1 1
a 1 1
look bare
road 8 0 3 0 7 d11
push e 0 5 8 clear
a 0 3
a 0 7
look clearing
floor -1 8 4 1 8.3 d11
floor -2 9 6 1 8.3 d11
floor -2 10 6 1 8.3 d11
floor -2 11 6 1 8.3 d11
floor -1 12 4 1 8.3 d11
save 0 8 8.3
walk Yeti_Little -1 10.6 8.3  3 10.6 8.3
b -2 10
b 3 9
a 0 12
look ridge
hop ground  4.9 10.4 9.3
hop ground  7 9.6 10.3
log 10.9 9.12 10 13.12 10
line Raven_Elevator 11.12 12.5 13.3  11.12 7.5 13.3
look bare
road 11.3 14.92 10 16.92 10 d11
look clearing
floor 17.92 9 1 3 11.7 d11
floor 18.92 8 1 5 11.7 d11
floor 19.92 7 1 7 11.7 d11
floor 20.92 7 1 7 11.7 d11
floor 21.92 7 1 7 11.7 d11
floor 22.92 8 1 5 11.7 d11
floor 23.92 9 1 3 11.7 d11
save 17.92 10 11.7
walk PolarBear 20.52 12 11.7  20.52 8 11.7
walk PolarBear 22.32 8 11.7  22.32 12 11.7
b 20.92 13
b 20.92 7
a 23.32 11
a 23.32 9
look bare
road 11.9 20.92 14 20.92 21 d11
push e 20.92 15 11.9 clear
mill n 20.92 18 11.9 clear
push e 20.92 20 11.9 clear
a 20.92 16.4
a 20.92 21
b 20.92 14
look clearing
floor 19.92 22 4 1 12.2 d11
floor 19.92 23 4 1 12.2 d11
floor 19.92 24 4 1 12.2 d11
floor 19.92 25 4 1 12.2 d11
save 20.92 22 12.2
foe Snowman_Standing 22.92 24.1 12.2 s
c 19.92 24.5
look bare
trap A 20.92 26.95 12.8
trap B 20.92 28.95 13.4
trap A 20.92 30.95 14
trap B 20.92 32.95 14.6
look clearing
floor 19.92 34 3 1 15.1 d11
floor 18.92 35 5 1 15.1 d11
floor 18.92 36 5 1 15.1 d11
floor 18.92 37 5 1 15.1 d11
floor 19.92 38 3 1 15.1 d11
save 20.92 34 15.1
walk Wintertroll 19.92 36.6 15.1  21.92 36.6 15.1
b 18.92 36
b 22.92 36
a 20.92 38
look bare
jumper M 24.35 36 15.1
hop ground  26.78 36.4 21.2
hop ground  28.88 35.6 22.1
b 28.88 35.6
road 22.5 30.2 36 34.2 36 d11
push n 31.7 36 22.5 clear
a 30.2 36
a 34.2 36
ride Rising_Plank 35.8 36 22.7  38.8 36 23.9
line Raven_Elevator 37.3 38.5 25.5  37.3 33.5 25.5
look clearing
floor 40.4 33 1 6 24.2 d11
floor 41.4 32 1 8 24.2 d11
floor 42.4 32 1 8 24.2 d11
floor 43.4 32 1 8 24.2 d11
floor 44.4 32 1 8 24.2 d11
floor 45.4 33 1 6 24.2 d11
save 40.4 37 24.2
walk PolarBear 42.9 38 24.2  42.9 33 24.2
walk Yeti_Little 44.3 33 24.2  44.3 38 24.2
foe Campfire 41.5 33 24.2 w
b 43.4 39
b 43.4 32
a 45.4 36
a 41.9 35
c 45.4 34
look ridge
hop groundS  43.3 30.27 25.2
hop groundS  42.5 28.61 26.2
hop groundS  43.3 26.95 27.2
line Raven_Elevator 45 28.61 28.8  40 28.61 28.8
look bare
road 27.6 42.9 25.9 42.9 20.9 d11
mill n 42.9 24.4 27.6 clear
push e 42.9 21.9 27.6 clear
a 42.9 25.9
a 42.9 20.9
b 42.9 23.2
road 27.6 43.9 20.9 44.9 20.9 d11
look clearing
floor 45.9 18.9 1 5 27.9 d11
floor 46.9 18.9 1 5 27.9 d11
floor 47.9 18.9 1 5 27.9 d11
floor 48.9 18.9 1 5 27.9 d11
floor 49.9 18.9 1 5 27.9 d11
save 45.9 20.9 27.9
foe Snowman_Standing 49.3 21.9 27.9 w
foe Snowman_Standing 49.3 19.9 27.9 w
b 47.9 22.9
b 47.9 18.9
look bare
trap A 51.85 20.9 28.5
trap B 53.85 20.9 29.1
trap A 55.85 20.9 29.7
hop ground  57.8 20.9 30.5
look clearing
floor 59.12 19.9 1 3 30.8 d11
floor 60.12 17.9 1 7 30.8 d11
floor 61.12 17.9 1 7 30.8 d11
floor 62.12 17.9 1 7 30.8 d11
floor 63.12 17.9 1 7 30.8 d11
floor 64.12 19.9 1 3 30.8 d11
save 59.12 20.9 30.8
walk Yeti_Little 61.42 22.9 30.8  61.42 18.9 30.8
walk Hedgehog 62.82 18.9 30.8  62.82 22.9 30.8
b 62.12 23.9
b 62.12 17.9
c 64.12 20.9
look bare
road 31.1 61.62 24.9 61.62 27.9 d11
mill n 61.62 26.4 31.1 clear
a 61.62 24.9
a 61.62 27.9
ride Rising_Plank 61.62 29.5 31.3  61.62 32.5 32.5
line Raven_Elevator 59.12 31 34.1  64.12 31 34.1
hop ground  61.22 35 33.4
hop ground  62.02 37.1 34.3
b 62.02 37.1
road 34.8 61.62 38.42 61.62 44.42 d11
push e 61.62 39.42 34.8 clear
push e 61.62 41.42 34.8 clear
push e 61.62 43.42 34.8 clear
a 61.62 38.42
a 61.62 40.42
a 61.62 42.42
a 61.62 44.42
look clearing
floor 59.62 45.42 5 1 35.1 d11
floor 59.62 46.42 5 1 35.1 d11
floor 59.62 47.42 5 1 35.1 d11
floor 59.62 48.42 5 1 35.1 d11
floor 59.62 49.42 5 1 35.1 d11
save 61.6 27.9 31.1
save 61.62 45.42 35.1
walk PolarBear 60.62 48.02 35.1  62.62 48.02 35.1
look bare
road 35.4 61.62 50.42 61.62 57.42 d11
push e 61.62 51.42 35.4 clear
mill n 61.62 54.42 35.4 clear
push e 61.62 56.42 35.4 clear
a 61.62 52.82
a 61.62 57.42
hop ground  61.62 59.32 36.2
trap A 61.62 61.59 36.8
trap B 61.62 63.59 37.4
trap A 61.62 65.59 38
look clearing
floor 59.62 66.64 5 1 38.3 d11
floor 59.62 67.64 5 1 38.3 d11
floor 59.62 68.64 5 1 38.3 d11
floor 59.62 69.64 5 1 38.3 d11
floor 59.62 70.64 5 1 38.3 d11
save 61.62 66.64 38.3
foe Snowman_Standing 60.62 70.04 38.3 s
foe Snowman_Standing 62.62 70.04 38.3 s
look bare
ride Rising_Plank 61.62 72.24 38.5  61.62 75.24 39.7
line Raven_Elevator 59.12 73.74 41.3  64.12 73.74 41.3
road 39.9 61.62 76.84 61.62 78.84 d11
a 61.62 77.84
look clearing
floor 60 80 5 1 40.3 d11
floor 59 81 7 1 40.3 d11
floor 58 82 9 1 40.3 d11
floor 58 83 9 1 40.3 d11
floor 58 84 9 1 40.3 d11
floor 58 85 9 1 40.3 d11
floor 58 86 9 1 40.3 d11
floor 59 87 7 1 40.3 d11
floor 60 88 5 1 40.3 d11
save 62 80 40.3
prop Vane_Pole 62.00 84.00 40.30 0
turn Vane 62 84 49.3
walk PolarBear 59 82.8 40.3  65 82.8 40.3
walk PolarBear 65 85.4 40.3  59 85.4 40.3
exit 62 87 40.3
b 58 84
b 66 84
b 60 87
c 64 87
a 60 82
a 64 82
fill
prop DECO_Fir_Tree 54.97 65.70 34.24 3
prop DECO_Fir_Tree 59.85 13.86 29.08 0
prop DECO_Fir_Tree_Big 5.34 0.05 2.60 0
prop DECO_Fir_Tree 16.09 18.60 6.06 0
prop DECO_Fir_Tree 44.93 16.12 25.92 3
prop DECO_Fir_Tree_Big 14.37 37.64 11.13 3
prop DECO_Fir_Tree 40.28 18.15 25.92 3
prop DECO_Fir_Tree_Big 67.93 93.22 37.54 2
prop DECO_Fir_Tree_Big 49.15 36.84 19.08 3
prop DECO_Fir_Tree 37.74 44.10 20.95 3
prop DECO_Fir_Tree_Big 16.51 26.31 6.54 0
prop DECO_Fir_Tree_Big 13.03 28.10 6.21 3
prop DECO_Fir_Tree_Big -3.98 -5.99 2.04 2
prop DECO_Fir_Tree 68.34 64.59 34.30 3
prop DECO_Fir_Tree 13.31 4.76 6.11 3
prop DECO_Fir_Tree_Big 16.92 13.97 10.58 3
prop DECO_Fir_Tree_Big 12.18 21.69 9.86 0
prop DECO_Fir_Tree 19.76 1.17 6.28 2
prop DECO_Fir_Tree 69.74 86.87 36.60 2
prop DECO_Fir_Tree_Big 29.44 25.87 6.87 1
prop DECO_Fir_Tree 56.15 92.21 37.17 2
prop DECO_Fir_Tree 18.37 -0.31 8.66 2
prop DECO_Fir_Tree 29.43 28.03 8.80 0
prop DECO_Fir_Tree_Big 57.06 32.17 28.72 2
prop DECO_Fir_Tree_Big 51.13 83.10 36.10 3
prop DECO_Fir_Tree_Big 4.86 6.31 4.23 3
prop DECO_Fir_Tree 32.66 41.67 17.64 2
prop DECO_Fir_Tree 25.93 33.48 13.51 3
prop DECO_Fir_Tree_Big 52.77 34.12 21.46 2
prop DECO_Fir_Tree_Big 47.42 14.11 21.91 0
prop DECO_Fir_Tree_Big 70.52 77.03 35.62 2
prop DECO_Fir_Tree 14.53 30.84 11.35 2
prop DECO_Fir_Tree 11.27 17.83 8.12 1
prop DECO_Fir_Tree_Big 66.15 90.65 37.95 2
prop DECO_Fir_Tree 4.91 18.32 4.41 2
prop DECO_Fir_Tree 60.84 94.84 37.23 3
prop DECO_Fir_Tree -6.34 13.47 3.05 0
prop DECO_Fir_Tree_Big 47.25 27.74 24.89 3
prop DECO_Fir_Tree -6.51 1.19 6.13 2
prop DECO_Fir_Tree_Big 53.52 78.69 36.36 2
prop DECO_Fir_Tree 7.24 3.77 9.10 0
prop DECO_Fir_Tree_Big -3.48 -3.86 5.02 0
prop DECO_Fir_Tree 25.54 20.02 6.22 0
prop DECO_Fir_Tree_Big 37.23 25.24 24.03 0
prop DECO_Fir_Tree 29.64 14.38 9.12 0
prop DECO_Fir_Tree 55.88 28.53 26.82 0
prop DECO_Fir_Tree 52.89 70.93 32.52 2
prop DECO_Fir_Tree 68.67 61.45 32.47 3
prop DECO_Fir_Tree 70.01 82.44 35.73 1
prop DECO_Fir_Tree 71.57 18.49 27.73 0
prop DECO_Fir_Tree -3.73 5.60 2.62 2
prop DECO_Fir_Tree_Big 53.90 26.00 24.36 1
prop DECO_Fir_Tree_Big 65.97 32.60 30.22 3
prop DECO_Fir_Tree 67.13 15.53 28.34 3
prop DECO_Fir_Tree 58.50 53.86 29.65 1
prop DECO_Fir_Tree 43.25 18.24 25.47 1
prop DECO_Fir_Tree_Big 55.35 87.48 36.47 0
prop DECO_Fir_Tree_Big 65.04 34.60 29.70 2
prop DECO_Fir_Tree 54.95 82.95 34.62 1
prop DECO_Fir_Tree 28.38 18.57 10.36 1
prop DECO_Fir_Tree 17.25 45.27 13.88 2
prop DECO_Fir_Tree_Big 67.26 72.07 35.42 0
prop DECO_Fir_Tree 72.03 88.67 38.83 3
prop DECO_Fir_Tree 69.04 29.92 26.54 3
prop DECO_Fir_Tree_Big 26.15 24.96 10.43 2
prop DECO_Fir_Tree 6.82 13.57 7.45 3
prop DECO_Fir_Tree_Big 63.57 10.38 28.85 0
prop DECO_Fir_Tree_Big 51.68 25.04 24.71 1
prop DECO_Fir_Tree_Big 2.58 -6.12 5.84 2
prop DECO_Fir_Tree_Big 27.88 12.43 9.00 2
prop DECO_Fir_Tree_Big 68.85 14.38 26.27 2
prop DECO_Fir_Tree 64.54 52.14 29.27 2
prop DECO_Fir_Tree 51.44 90.54 39.21 0
prop DECO_Fir_Tree -8.54 14.28 5.05 1
prop DECO_Fir_Tree_Big 17.40 39.75 11.93 3
prop DECO_Fir_Tree 58.27 40.10 32.12 1
prop DECO_Fir_Tree_Big 59.00 61.17 33.28 2
prop DECO_Fir_Tree 20.88 2.97 6.39 0
prop DECO_Fir_Tree 56.37 26.39 28.77 2
prop DECO_Fir_Tree_Big 64.48 92.80 35.11 2
prop DECO_Fir_Tree_Big 29.96 39.55 21.21 3
prop DECO_Fir_Tree 38.97 23.18 23.04 2
prop DECO_Fir_Tree_Big -1.76 -8.25 6.80 1
prop DECO_Fir_Tree 53.36 88.58 37.85 2
prop DECO_Fir_Tree 56.83 36.73 29.07 0
prop DECO_Fir_Tree 70.16 43.24 30.81 1
prop DECO_Fir_Tree 9.67 13.91 6.65 3
prop DECO_Fir_Tree_Big 49.52 30.02 21.89 1
prop DECO_Fir_Tree_Big 23.41 31.49 13.07 0
prop DECO_Fir_Tree 70.73 67.82 36.15 1
prop Mountain_Small 27.63 45.29 12.03 2
prop Mountain_Small -9.32 13.95 -3.36 3
prop Mountain_Small 50.85 90.82 31.28 2
prop Mountain_Small 62.90 9.29 20.52 1
prop Mountain_Small 38.95 50.48 19.70 1
prop Mountain_Small 74.54 48.52 23.51 0
prop Mountain_Small 45.06 47.62 13.88 2
prop Mountain_Small 70.18 92.68 29.45 0
prop Mountain_Small 33.41 28.43 16.96 2
prop Mountain_Small 53.20 63.07 30.76 2
prop Mountain_Small 70.09 67.18 28.00 3
prop Mountain_Small -0.07 -8.66 1.30 0
prop Mountain_Small 46.60 10.89 18.26 1
prop Mountain_Small 9.65 3.75 5.56 1
prop Mountain_Small 51.06 46.95 28.28 2
prop Mountain_Small -4.90 17.43 2.21 2
prop Mountain_Small 50.49 85.15 36.72 0
prop Mountain_Small 7.49 36.05 12.96 0
prop Mountain_Small 69.54 24.33 19.82 0
prop Mountain_Small 56.43 95.79 34.08 0
prop Mountain_Small 11.36 22.11 9.67 3
prop Mountain_Small 56.11 53.77 32.39 1
prop Mountain_Small 73.18 27.36 27.48 0
prop Mountain_Small 51.24 34.59 15.40 2
prop Mountain_Small -10.72 8.35 5.78 2
prop Mountain_Small 19.11 0.12 4.83 0
prop Mountain_Large 82.16 41.77 14.12 2
prop Mountain_Large 80.53 53.77 9.62 1
prop Mountain_Large 82.14 67.56 12.02 0
prop Mountain_Large 74.26 78.07 9.53 1
prop Mountain_Large 56.15 99.17 8.79 1
prop Mountain_Large 46.41 102.44 2.35 0
prop Mountain_Large 37.04 107.34 8.61 3
prop Mountain_Large 27.99 105.66 12.87 3
prop Mountain_Large 16.02 106.39 11.92 0
prop Mountain_Large 2.16 95.91 12.48 1
prop Mountain_Large -2.64 87.44 15.32 3
prop Mountain_Large -8.69 80.58 10.01 1
prop Mountain_Large -18.47 67.65 3.49 2
prop Mountain_Large -20.52 52.67 7.11 0
prop Mountain_Large -17.00 43.80 14.52 2
prop Mountain_Large -17.94 29.48 12.76 2
prop Mountain_Large -17.31 19.96 6.71 0
prop Mountain_Large -11.13 5.57 12.58 0
prop Mountain_Large 7.71 -12.34 9.16 2
prop Mountain_Large 17.66 -18.22 7.68 0
prop Mountain_Large 27.12 -18.60 6.87 2
prop Mountain_Large 35.01 -21.32 5.38 3
prop Mountain_Large 48.58 -18.83 2.37 3
prop Mountain_Large 56.54 -14.86 6.06 0
prop Mountain_Large 67.42 -0.75 12.12 3
prop Mountain_Large 72.22 4.72 7.80 3
prop Mountain_Large 78.92 16.37 13.13 1
prop Mountain_Large 83.28 31.32 12.95 0
prop Hill_01_Large 78.66 44.13 4.19 0
prop Hill_01_Large 76.84 56.11 -1.59 1
prop Hill_01_Large 74.77 72.11 -0.97 0
prop Hill_01_Large 49.62 96.39 4.33 2
prop Hill_01_Large 34.93 104.27 2.68 3
prop Hill_01_Large 24.59 101.25 0.21 1
prop Hill_01_Large 13.14 95.93 3.37 3
prop Hill_01_Large 6.06 93.32 1.31 0
prop Hill_01_Large -2.64 81.85 0.61 3
prop Hill_01_Large -8.50 66.56 0.35 2
prop Hill_01_Large -11.30 59.40 1.02 1
prop Hill_01_Large -13.62 45.96 3.51 3
prop Hill_01_Large -12.11 32.16 -0.76 3
prop Hill_01_Large -10.62 17.83 1.23 0
prop Hill_01_Large 14.21 -11.71 -1.39 3
prop Hill_01_Large 28.20 -17.93 1.44 0
prop Hill_01_Large 35.80 -17.48 0.66 1
prop Hill_01_Large 47.47 -14.43 -0.23 0
prop Hill_01_Large 57.69 -6.29 5.85 2
prop Hill_01_Large 67.59 2.91 2.08 0
prop Hill_01_Large 74.72 17.29 2.26 2
prop Hill_01_Large 75.34 28.08 5.37 0
sign e 44.9 21.2 27.6
woods 101 16 0 -4 hills 4
)PLAN",
R"PLAN(
# 3-2, Snowed-In Train: from the platform on to the roofs of the train that got stuck on the viaduct, all the way to the engine.
# Turned naughty: the passengers. Polar bears race on their skis along the rails where a wagon is missing.
level 602 like 402 time 1140 face 6 name Snowed-In Train
open
lamps 0.05
fences 0.05
look clearing
base stone
floor -1 -2 3 1 14 d9
floor -2 -1 5 1 14 d9
floor -2 0 5 1 14 d9
floor -2 1 5 1 14 d9
floor -2 2 5 1 14 d9
floor -1 3 3 1 14 d9
a -1 1.5
a 1 1.5
road 14.4 0 4 0 5 d9
look bare
prop Tower_Viaduct 0 7 11.2 1
prop Tower_Viaduct 0 10 11.2 1
prop Tower_Viaduct 0 13 11.2 1
prop Tower_Viaduct 0 16 11.2 1
prop Tower_Viaduct 0 19 11.2 1
prop Tower_Viaduct 0 22 11.2 1
prop Tower_Viaduct 0 25 11.2 1
prop Tower_Viaduct 0 28 11.2 1
prop Tower_Viaduct 0 31 11.2 1
prop Tower_Viaduct 0 34 11.2 1
prop Tower_Viaduct 0 37 11.2 1
prop Tower_Viaduct 0 40 11.2 1
prop Wagon_Red 0 7.4 14.8 0
prop Wagon_Green 0 10.55 14.8 0
prop Wagon_Red 0 13.7 14.8 0
prop Wagon_Green 0 16.85 14.8 0
prop Wagon_Red 0 20 14.8 0
prop Wagon_Green 0 23.15 14.8 0
b 0 7.4
a 0 9.55
a 0 11.55
b 0 13.7
a 0 15.85
a 0 17.85
b 0 20
a 0 22.15
a 0 24.15
line Raven_Elevator -2.5 12.05 17.2  2.5 12.05 17.2
walk Wintertroll 0 12.7 14.8  0 14.7 14.8
line Raven_Elevator -2.5 18.25 17.2  2.5 18.25 17.2
b 0 20
walk PolarBear 0 19 14.8  0 21 14.8
walk PolarBear_Quick -0.3 39.6 11.2  -0.3 28 11.2
walk PolarBear_Quick 0.35 29 11.2  0.35 39.6 11.2
a 0 28
a 0 32
a 0 36
a 0 40
b 0 30
b 0 38
save 0.0 13.0 11.2
save 0 25.2 11.2
look clearing
base snow
floor -2 42 5 1 11.6 d9
floor -3 43 7 1 11.6 d9
floor -3 44 7 1 11.6 d9
floor -3 45 7 1 11.6 d9
floor -3 46 7 1 11.6 d9
floor -2 47 5 1 11.6 d9
save 0 42 11.6
walk Hedgehog -2 43.9 11.6  2 43.9 11.6
walk Hedgehog 2 45.3 11.6  -2 45.3 11.6
b -3 44.5
b 3 44.5
c 3 45.5
look bare
prop Tower_Viaduct 5 44 12 2
b 5 44
prop Tower_Viaduct 8.9 44 13.6 2
a 8.9 44
line Raven_Elevator 10.9 46.5 16.4  10.9 41.5 16.4
prop Tower_Viaduct 12.8 44 15.2 2
b 12.8 44
prop Tower_Viaduct 16.7 44 13.8 2
a 16.7 44
ride Rising_Plank 19.3 44 14  22.3 44 15.6
line Raven_Elevator 20.8 46.5 17  20.8 41.5 17
prop Tower_Viaduct 24.8 44 15.6 2
prop Tower_Viaduct 27.8 44 15.6 2
walk Hedgehog 24.8 44 15.6  27.4 44 15.6
a 23.8 44
a 28.8 44
look clearing
floor 29.8 42 1 4 16 d9
floor 30.8 41 1 6 16 d9
floor 31.8 41 1 6 16 d9
floor 32.8 41 1 6 16 d9
floor 33.8 42 1 4 16 d9
save 16.7 44.0 13.8
save 29.8 44 16
foe Snowman_Standing 32.8 41 16 w
walk Yeti_Little 32.4 45 16  32.4 42.4 16
b 31.8 46
b 33.8 43
a 33.8 44
look ridge
hop ground  31.4 47.9 17
hop ground  32.2 50 18
b 32.2 50
log 18.6 31.8 52.12 31.8 56.12
line Raven_Elevator 29.3 54.12 21  34.3 54.12 21
look clearing
floor 30.8 57.92 3 1 19 d9
floor 29.8 58.92 5 1 19 d9
floor 29.8 59.92 5 1 19 d9
floor 29.8 60.92 5 1 19 d9
floor 30.8 61.92 3 1 19 d9
save 31.8 57.92 19
walk Hedgehog 30.8 60.52 19  32.8 60.52 19
a 29.8 59.92
a 33.8 59.92
c 31.8 61.92
look bare
prop Tower_Viaduct 32 64 19 1
prop Tower_Viaduct 32 67 19 1
prop Tower_Viaduct 32 70 19 1
prop Tower_Viaduct 32 73 19 1
prop Tower_Viaduct 32 76 19 1
prop Tower_Viaduct 32 79 19 1
prop Tower_Viaduct 32 82 19 1
prop Tower_Viaduct 32 85 19 1
prop Tower_Viaduct 32 88 19 1
prop Tower_Viaduct 32 91 19 1
prop Tower_Viaduct 32 94 19 1
hop groundS 32 64 20.8
prop Wagon_Green 32 66.1 22.6 0
prop Wagon_Red 32 69.25 22.6 0
prop Wagon_Green 32 72.4 22.6 0
prop Wagon_Red 32 75.55 22.6 0
prop Wagon_Green 32 78.7 22.6 0
a 32 67.1
walk PolarBear 32 65.5 22.6  32 67.1 22.6
b 32 69.25
save 32 71.4 22.6
line Raven_Elevator 29.5 73.9 25  34.5 73.9 25
c 32 73
walk Wintertroll 32 74.55 22.6  32 76.55 22.6
a 32 77.7
a 32 79.7
line Raven_Elevator 29.5 80.1 25  34.5 80.1 25
walk PolarBear_Quick 31.7 93.8 19  31.7 83.4 19
walk PolarBear_Quick 32.35 83.8 19  32.35 93.8 19
a 32 82
a 32 86
a 32 90
a 32 94
b 32 84
b 32 92
save 32 80.9 19
look clearing
floor 30 96 5 1 19.4 d9
floor 29 97 7 1 19.4 d9
floor 29 98 7 1 19.4 d9
floor 29 99 7 1 19.4 d9
floor 30 100 5 1 19.4 d9
save 32 96 19.4
foe Campfire 30 98.6 19.4 s
walk Yeti_Little 31.5 98.6 19.4  35 98.6 19.4
b 35 97
b 29 98
a 32 100
look bare
prop Tower_Viaduct 37 98 19.8 2
b 37 98
prop Tower_Viaduct 40.9 98 21.4 2
a 40.9 98
prop Tower_Viaduct 44.8 98 23 2
b 44.8 98
line Raven_Elevator 46.8 100.5 25.8  46.8 95.5 25.8
prop Tower_Viaduct 48.7 98 21.6 2
a 48.7 98
look clearing
floor 50.7 96 1 4 21.9 d9
floor 51.7 95 1 6 21.9 d9
floor 52.7 95 1 6 21.9 d9
floor 53.7 95 1 6 21.9 d9
floor 54.7 95 1 6 21.9 d9
floor 55.7 96 1 4 21.9 d9
save 50.7 98 21.9
walk PolarBear 53 99 21.9  53 96 21.9
walk Wintertroll 54.6 96 21.9  54.6 99 21.9
look bare
prop Tower_Viaduct 58 98 21.9 2
prop Tower_Viaduct 61 98 21.9 2
prop Tower_Viaduct 64 98 21.9 2
prop Tower_Viaduct 67 98 21.9 2
hop groundS 58 98 23.7
prop Wagon_Red 60.1 98 25.5 1
prop Wagon_Green 63.25 98 25.5 1
walk Wintertroll 59.1 98 25.5  61.1 98 25.5
b 63.25 98
line Raven_Elevator 64.75 100.5 27.9  64.75 95.5 27.9
prop Engine 66.5 98 25.5 1
a 65.5 98
hop groundS 69.2 98 24.5
look clearing
floor 71 97 1 3 25.5 d9
floor 72 95 1 7 25.5 d9
floor 73 95 1 7 25.5 d9
floor 74 95 1 7 25.5 d9
floor 75 95 1 7 25.5 d9
floor 76 97 1 3 25.5 d9
save 71 98 25.5
foe Snowman_Standing 74.5 100 25.5 w
foe Snowman_Standing 74.5 96 25.5 w
exit 74.5 98 25.5
b 73.5 101
b 73.5 95
c 75.5 99
c 75.5 97
fill
prop DECO_Fir_Tree 25.07 76.33 16.71 2
prop DECO_Fir_Tree_Big -2.91 5.92 6.36 2
prop DECO_Fir_Tree 61.77 93.14 17.06 3
prop DECO_Fir_Tree_Big 24.40 95.68 14.57 2
prop DECO_Fir_Tree 27.45 62.09 13.67 3
prop DECO_Fir_Tree_Big 38.62 47.94 13.11 2
prop DECO_Fir_Tree 28.45 80.41 16.29 2
prop DECO_Fir_Tree 6.85 33.99 7.44 2
prop DECO_Fir_Tree 5.99 26.50 7.35 1
prop DECO_Fir_Tree 26.67 65.78 13.34 1
prop DECO_Fir_Tree 25.60 86.61 13.81 1
prop DECO_Fir_Tree 5.89 32.13 7.04 3
prop DECO_Fir_Tree_Big 4.71 10.11 9.80 2
prop DECO_Fir_Tree_Big 36.51 81.84 14.79 2
prop DECO_Fir_Tree_Big 45.37 101.78 20.51 0
prop DECO_Fir_Tree 24.91 69.42 21.25 2
prop DECO_Fir_Tree 48.69 101.86 20.82 0
prop DECO_Fir_Tree_Big 78.66 103.23 23.49 0
prop DECO_Fir_Tree 33.73 104.79 14.01 3
prop DECO_Fir_Tree -1.73 50.06 9.88 0
prop DECO_Fir_Tree_Big 57.86 107.25 16.93 0
prop DECO_Fir_Tree_Big 41.87 92.18 16.16 2
prop DECO_Fir_Tree 18.48 39.44 12.37 3
prop DECO_Fir_Tree_Big 43.27 95.27 19.81 1
prop DECO_Fir_Tree -3.20 20.03 7.40 2
prop DECO_Fir_Tree_Big 37.20 62.77 16.91 2
prop DECO_Fir_Tree_Big 27.37 38.48 12.29 0
prop DECO_Fir_Tree_Big 29.18 52.36 16.75 1
prop DECO_Fir_Tree_Big 36.47 102.06 15.43 0
prop DECO_Fir_Tree_Big -5.45 -2.41 8.08 1
prop DECO_Fir_Tree_Big 41.07 95.19 20.31 1
prop DECO_Fir_Tree_Big 53.55 104.91 18.48 1
prop DECO_Fir_Tree_Big 39.50 89.79 17.56 1
prop DECO_Fir_Tree_Big 17.53 36.75 8.31 0
prop DECO_Fir_Tree 59.61 91.25 18.82 1
prop DECO_Fir_Tree_Big 19.94 37.20 10.48 3
prop DECO_Fir_Tree 23.29 54.99 14.84 0
prop DECO_Fir_Tree 40.27 45.24 11.18 3
prop DECO_Fir_Tree -5.66 34.87 8.30 0
prop DECO_Fir_Tree_Big 25.59 50.89 17.47 1
prop DECO_Fir_Tree_Big 68.65 90.58 19.75 3
prop DECO_Fir_Tree 53.43 90.17 19.25 1
prop DECO_Fir_Tree -6.25 47.58 10.35 1
prop DECO_Fir_Tree_Big 4.26 5.45 9.11 2
prop DECO_Fir_Tree 41.11 58.05 14.75 3
prop DECO_Fir_Tree_Big 46.25 93.78 21.10 3
prop DECO_Fir_Tree 6.90 -5.25 12.66 2
prop DECO_Fir_Tree 75.74 87.54 19.91 0
prop DECO_Fir_Tree 56.28 105.10 17.00 3
prop DECO_Fir_Tree_Big 6.39 -0.76 8.71 3
prop DECO_Fir_Tree_Big 22.48 47.15 11.93 2
prop DECO_Fir_Tree -6.32 7.58 9.31 3
prop DECO_Fir_Tree 4.27 50.38 6.22 2
prop DECO_Fir_Tree -0.91 52.14 8.22 3
prop DECO_Fir_Tree_Big 7.95 15.27 8.25 0
prop DECO_Fir_Tree_Big 51.34 90.54 19.65 0
prop DECO_Fir_Tree_Big 22.23 50.22 9.10 3
prop DECO_Fir_Tree_Big -4.38 13.56 12.31 0
prop DECO_Fir_Tree_Big 69.56 92.90 23.00 0
prop DECO_Fir_Tree_Big 41.10 41.32 10.12 2
prop DECO_Fir_Tree_Big 41.13 105.35 16.72 2
prop DECO_Fir_Tree 14.54 40.72 10.11 0
prop DECO_Fir_Tree_Big 82.50 94.01 24.42 1
prop DECO_Fir_Tree_Big 27.46 83.46 14.48 0
prop DECO_Fir_Tree 35.31 88.49 15.20 1
prop DECO_Fir_Tree 79.23 105.34 19.55 1
prop DECO_Fir_Tree -7.31 28.69 5.49 1
prop DECO_Fir_Tree 3.05 37.50 6.75 1
prop DECO_Fir_Tree 16.41 48.80 10.72 1
prop DECO_Fir_Tree 3.01 28.92 8.03 3
prop DECO_Fir_Tree 26.75 81.58 17.59 1
prop DECO_Fir_Tree -5.57 0.39 8.37 1
prop DECO_Fir_Tree_Big 35.90 76.91 13.96 0
prop DECO_Fir_Tree_Big 78.71 99.54 20.41 2
prop DECO_Fir_Tree_Big 63.57 103.42 24.20 2
prop DECO_Fir_Tree_Big 10.56 36.29 9.38 3
prop DECO_Fir_Tree 4.85 1.54 11.89 2
prop DECO_Fir_Tree -6.37 4.20 12.40 0
prop DECO_Fir_Tree_Big 28.19 50.21 12.03 0
prop DECO_Fir_Tree_Big 35.27 85.45 15.50 1
prop DECO_Fir_Tree 35.09 54.48 15.71 0
prop DECO_Fir_Tree 59.04 103.47 19.83 0
prop DECO_Fir_Tree -3.28 22.32 13.65 3
prop DECO_Fir_Tree_Big -8.59 5.49 11.98 1
prop DECO_Fir_Tree_Big 6.93 52.16 7.29 1
prop DECO_Fir_Tree_Big 69.21 106.11 20.64 0
prop DECO_Fir_Tree 3.73 54.73 8.30 0
prop DECO_Fir_Tree 29.29 70.60 17.51 1
prop DECO_Fir_Tree_Big 39.42 64.39 16.85 1
prop DECO_Fir_Tree_Big -0.68 -6.65 12.55 0
prop Mountain_Small 77.88 85.26 21.27 1
prop Mountain_Small 74.96 89.51 21.70 0
prop Mountain_Small 18.44 60.77 13.26 1
prop Mountain_Small 22.85 53.29 12.39 1
prop Mountain_Small 19.73 97.29 10.48 2
prop Mountain_Small 50.06 85.07 15.98 2
prop Mountain_Small 27.42 33.62 6.11 2
prop Mountain_Small 8.98 25.98 3.94 3
prop Mountain_Small 61.89 88.15 10.18 3
prop Mountain_Small 38.05 109.74 16.97 1
prop Mountain_Small -9.54 34.05 5.30 3
prop Mountain_Small 22.75 36.79 9.87 3
prop Mountain_Small 62.78 108.06 11.01 3
prop Mountain_Small 0.75 -10.90 5.65 2
prop Mountain_Small -8.16 29.31 1.75 1
prop Mountain_Small 42.01 68.95 11.49 2
prop Mountain_Small -9.45 4.82 6.47 3
prop Mountain_Small 60.61 103.91 19.78 2
prop Mountain_Small 15.80 34.26 3.81 1
prop Mountain_Small 68.88 106.96 17.55 2
prop Mountain_Small 10.71 11.09 6.21 0
prop Mountain_Small 20.40 106.05 14.78 2
prop Mountain_Small 45.03 48.79 13.66 0
prop Mountain_Small 8.28 18.66 1.12 2
prop Mountain_Small 41.00 37.72 9.28 1
prop Mountain_Small 68.59 86.85 15.58 1
prop Mountain_Large 92.50 51.42 2.07 2
prop Mountain_Large 94.68 66.93 13.86 2
prop Mountain_Large 87.97 78.39 6.93 0
prop Mountain_Large 85.42 85.85 8.50 3
prop Mountain_Large 66.55 110.60 12.82 0
prop Mountain_Large 53.71 118.82 15.72 1
prop Mountain_Large 43.23 115.94 11.66 0
prop Mountain_Large 32.68 116.34 2.25 1
prop Mountain_Large 17.20 117.47 12.67 3
prop Mountain_Large 8.49 108.22 6.99 0
prop Mountain_Large -2.26 99.19 14.59 0
prop Mountain_Large -11.84 89.63 2.26 0
prop Mountain_Large -18.16 78.64 10.53 1
prop Mountain_Large -16.88 61.41 11.15 3
prop Mountain_Large -19.31 47.13 5.12 3
prop Mountain_Large -23.43 37.68 8.81 1
prop Mountain_Large -16.09 17.15 6.45 3
prop Mountain_Large 6.77 -12.41 3.43 3
prop Mountain_Large 19.81 -19.23 5.13 3
prop Mountain_Large 30.18 -17.15 12.51 2
prop Mountain_Large 43.94 -22.12 15.55 0
prop Mountain_Large 51.71 -15.16 3.11 2
prop Mountain_Large 64.78 -12.05 3.96 2
prop Mountain_Large 72.10 -1.22 12.73 1
prop Mountain_Large 84.38 6.89 13.71 3
prop Mountain_Large 88.87 19.14 5.49 2
prop Mountain_Large 90.31 33.51 4.15 2
prop Hill_01_Large 87.69 48.30 -0.66 2
prop Hill_01_Large 88.44 61.11 1.98 0
prop Hill_01_Large 83.33 78.67 -1.15 2
prop Hill_01_Large 56.73 110.70 -0.73 2
prop Hill_01_Large 44.14 110.72 -0.73 2
prop Hill_01_Large 27.47 113.36 5.29 0
prop Hill_01_Large 18.75 111.77 2.25 0
prop Hill_01_Large 5.11 100.68 2.13 2
prop Hill_01_Large -3.82 92.70 -1.29 3
prop Hill_01_Large -10.39 80.75 -0.18 2
prop Hill_01_Large -16.39 67.97 5.34 2
prop Hill_01_Large -13.45 45.93 0.46 3
prop Hill_01_Large -16.48 33.20 5.32 1
prop Hill_01_Large 15.38 -9.90 3.85 3
prop Hill_01_Large 31.03 -15.88 -0.15 2
prop Hill_01_Large 45.71 -16.70 4.22 3
prop Hill_01_Large 53.75 -13.44 5.82 3
prop Hill_01_Large 64.55 -4.47 0.64 3
prop Hill_01_Large 77.48 10.78 3.67 1
prop Hill_01_Large 82.31 17.02 5.75 2
prop Hill_01_Large 89.23 32.01 1.84 1
woods 102 16 0 -4 hills 4
)PLAN",
R"PLAN(
# 3-3, Swinging Bells: the old abbey on the ridge. Its bells hang low over the way and ring in the storm; the greatest hangs in the tower at the end.
# Turned naughty: the bells ring by themselves, and knock down whoever does not wait for them.
level 603 like 403 time 1140 face 14 name Swinging Bells
open
lamps 0.05
fences 0.05
look clearing
base stone
floor -2 -2 5 1 10 d10
floor -2 -1 5 1 10 d10
floor -2 0 5 1 10 d10
floor -2 1 5 1 10 d10
floor -2 2 5 1 10 d10
a -1 1
a 1 1
look bare
road 10 0 3 0 8 d10
prop Tower_Belfry 0 5.5 10 0
turn Bell 0 5.5 17.6 clear
a 0 3
a 0 8
look clearing
floor -2 9 5 1 10.3 d10
floor -2 10 5 1 10.3 d10
floor -2 11 5 1 10.3 d10
floor -2 12 5 1 10.3 d10
floor -2 13 5 1 10.3 d10
save 0 9 10.3
walk Wintertroll -1 11.6 10.3  1 11.6 10.3
b -2 11
b 2 11
a 0 13
look bare
hop pillar d9 3.7 11.4 11.5
hop pillar d9 5.4 10.6 12.7
line Raven_Elevator 5.4 13.1 15.3  5.4 8.1 15.3
road 13.3 6.52 11 15.52 11 d10
prop Tower_Belfry 8.52 11 13.3 1
turn Bell_X 8.52 11 20.9 clear
prop Tower_Belfry 13.52 11 13.3 1
turn Bell_X 13.52 11 20.9 clear
a 6.52 11
a 11.02 11
a 15.52 11
look clearing
floor 16.52 7 1 9 13.7 d10
floor 17.52 7 1 9 13.7 d10
floor 18.52 7 1 9 13.7 d10
floor 19.52 13 1 3 13.7 d10
floor 19.52 7 1 3 13.7 d10
floor 20.52 13 1 3 13.7 d10
floor 20.52 7 1 3 13.7 d10
floor 21.52 13 1 3 13.7 d10
floor 21.52 7 1 3 13.7 d10
floor 22.52 7 1 9 13.7 d10
floor 23.52 7 1 9 13.7 d10
floor 24.52 7 1 9 13.7 d10
save 16.52 11 13.7
prop Fir_Tier_Big 20.52 11.00 15.26 0
prop Fir_Tier_Small 20.52 11.00 17.96 1
prop Fir_Tier_Top 20.52 11.00 19.94 2
prop Fir_Light 21.79 11.00 13.80 0
prop Fir_Light 20.04 12.10 14.21 0
prop Fir_Light 19.49 10.52 14.62 0
prop Fir_Light 20.87 9.99 15.03 0
prop Fir_Light 21.51 11.16 15.45 0
prop Fir_Light 20.58 11.93 15.86 0
prop Fir_Light 19.60 11.31 16.27 0
prop Fir_Light 19.99 10.26 16.68 0
prop Fir_Light 21.01 10.32 17.09 0
prop Fir_Light 21.26 11.21 17.50 0
prop Fir_Light 20.58 11.70 17.91 0
prop Fir_Light 19.95 11.29 18.33 0
prop Fir_Light 19.96 10.53 18.74 0
prop Fir_Light 20.70 10.36 19.15 0
prop Fir_Light 21.11 10.91 19.56 0
prop Fir_Light 20.82 11.44 19.97 0
prop Fir_Light 20.29 11.40 20.38 0
prop Fir_Light 20.12 10.98 20.79 0
prop Fir_Light 20.39 10.70 21.21 0
prop Fir_Light 20.68 10.79 21.62 0
prop Fir_Light 20.71 11.04 22.03 0
prop Fir_Light 20.56 11.12 22.44 0
prop Fir_Bauble_Red 21.72 11.00 14.36 0
prop Fir_Bauble_Gold 19.70 11.76 14.87 0
prop Fir_Bauble_Blue 20.61 9.97 15.39 0
prop Fir_Bauble_Red 21.17 11.84 15.90 0
prop Fir_Bauble_Gold 19.56 10.83 16.41 0
prop Fir_Bauble_Blue 21.27 10.52 16.93 0
prop Fir_Bauble_Red 20.31 11.78 17.44 0
prop Fir_Bauble_Gold 20.18 10.36 17.96 0
prop Fir_Bauble_Blue 21.27 11.27 18.47 0
prop Fir_Bauble_Red 19.86 11.27 18.99 0
prop Fir_Bauble_Gold 20.79 10.43 19.50 0
prop Fir_Bauble_Blue 20.69 11.53 20.01 0
prop Fir_Bauble_Red 20.12 10.77 20.53 0
prop Fir_Bauble_Gold 20.89 10.92 21.04 0
prop Fir_Star 20.52 11.0 24.94 2
walk PolarBear 18.62 14 13.7  18.62 8 13.7
walk Wintertroll 23.12 14 13.7  23.12 8 13.7
b 20.52 15
b 20.52 7
b 23.52 11
a 17.52 14
a 23.52 8
c 24.52 15
look bare
jumper M 20.52 16.43 13.7
hop pillar d9 20.12 18.66 19.6
hop pillar d9 20.92 20.36 20.5
b 20.92 20.36
look clearing
floor 19.52 21.48 4 1 20.9 d10
floor 19.52 22.48 4 1 20.9 d10
floor 19.52 23.48 4 1 20.9 d10
floor 19.52 24.48 4 1 20.9 d10
save 20.52 21.48 20.9
foe Snowman_Standing 22.52 23.58 20.9 s
a 19.52 23.98
look bare
road 21.1 20.52 25.48 20.52 27.48 d10
a 20.52 26.48
trap A 20.52 29.43 21.5
hop pillar d9 20.52 31.08 21.8
trap B 20.52 33.15 22.2
hop pillar d9 20.52 34.8 22.5
trap A 20.52 36.87 22.9
hop pillar d9 20.52 38.52 23.2
road 23.6 21 40 21 45 d10
prop Tower_Belfry 21 42.5 23.6 0
turn Bell 21 42.5 31.2 clear
b 21 40
b 21 45
look clearing
floor 20 46 3 1 23.9 d10
floor 18 47 7 1 23.9 d10
floor 18 48 7 1 23.9 d10
floor 18 49 7 1 23.9 d10
floor 18 50 7 1 23.9 d10
floor 20 51 3 1 23.9 d10
save 20.5 34.8 22.5
save 21 46 23.9
walk PolarBear 19 48.5 23.9  23 48.5 23.9
walk PolarBear 23 49.9 23.9  19 49.9 23.9
b 18 49
b 24 49
a 20 51
a 22 51
look bare
hop pillar d9 25.7 48.9 24.9
hop pillar d9 27.4 48.1 25.9
road 26.5 28.52 48.5 34.52 48.5 d10
prop Tower_Belfry 31.52 48.5 26.5 1
turn Bell_X 31.52 48.5 34.1 clear
a 28.52 48.5
a 34.52 48.5
look clearing
floor 35.52 46.5 1 5 26.8 d10
floor 36.52 46.5 1 5 26.8 d10
floor 37.52 46.5 1 5 26.8 d10
floor 38.52 46.5 1 5 26.8 d10
floor 39.52 46.5 1 5 26.8 d10
save 35.52 48.5 26.8
foe Snowman_Standing 38.92 49.5 26.8 w
foe Snowman_Standing 38.92 47.5 26.8 w
b 37.52 50.5
b 37.52 46.5
look bare
ride Rising_Plank 37.52 52.1 27  37.52 55.1 28.4
line Raven_Elevator 35.02 53.6 30  40.02 53.6 30
floor 36.52 56.7 3 1 28.6 d10
floor 36.52 57.7 3 1 28.6 d10
floor 36.52 58.7 3 1 28.6 d10
a 37.52 57.7
road 28.8 37.52 59.7 37.52 72.7 d10
prop Tower_Belfry 37.52 61.5 28.8 0
turn Bell 37.52 61.5 36.4 clear
prop Tower_Belfry 37.52 66.2 28.8 0
turn Bell 37.52 66.2 36.4 clear
prop Tower_Belfry 37.52 70.9 28.8 0
turn Bell 37.52 70.9 36.4 clear
a 37.52 59.7
a 37.52 63.8
a 37.52 68.6
a 37.52 72.7
look clearing
floor 36.52 73.7 4 1 29.1 d10
floor 35.52 74.7 6 1 29.1 d10
floor 35.52 75.7 6 1 29.1 d10
floor 35.52 76.7 6 1 29.1 d10
floor 36.52 77.7 4 1 29.1 d10
save 37.5 61.7 28.8
save 37.52 73.7 29.1
walk Wintertroll 36.52 76.3 29.1  40.52 76.3 29.1
b 35.52 75.7
b 40.52 75.7
c 37.52 77.7
look bare
jumper M 34.09 75.7 29.1
hop pillar d9 31.86 75.3 35.2
hop pillar d9 30.16 76.1 36.1
line Raven_Elevator 30.16 73.6 38.7  30.16 78.6 38.7
look clearing
floor 29.04 73.7 1 5 36.5 d10
floor 28.04 73.7 1 5 36.5 d10
floor 27.04 73.7 1 5 36.5 d10
floor 26.04 73.7 1 5 36.5 d10
save 27.04 75.7 36.5
a 27.54 73.7
a 27.54 77.7
look bare
road 36.8 25 76 16 76 d10
prop Tower_Belfry 22.8 76 36.8 3
turn Bell_X 22.8 76 44.4 clear
prop Tower_Belfry 17.8 76 36.8 3
turn Bell_X 17.8 76 44.4 clear
a 25 76
a 20.3 76
a 16 76
look clearing
floor 15 75 1 4 37.1 d10
floor 14 74 1 6 37.1 d10
floor 13 74 1 6 37.1 d10
floor 12 74 1 6 37.1 d10
floor 11 74 1 6 37.1 d10
floor 10 75 1 4 37.1 d10
save 15 76 37.1
walk PolarBear 12.7 75 37.1  12.7 78 37.1
walk Wintertroll 11.1 78 37.1  11.1 75 37.1
look bare
hop pillar d9 8.3 75.6 38.1
hop pillar d9 6.6 76.4 39.1
line Raven_Elevator 6.6 73.9 41.7  6.6 78.9 41.7
road 39.5 5.48 76 0.48 76 d10
prop Tower_Belfry 2.98 76 39.5 3
turn Bell_X 2.98 76 47.1 clear
a 5.48 76
a 0.48 76
look clearing
floor -0.52 75 1 4 39.8 d10
floor -1.52 75 1 4 39.8 d10
floor -2.52 75 1 4 39.8 d10
floor -3.52 75 1 4 39.8 d10
look bare
save -3.52 76 39.8
floor -12 74 5 5 50.3 d34
hop snow  -5.92 74.35 41
rise Rising_Plank -7.67 72.27 41.3 43.5
rise Rising_Plank -10.31 71.61 45.5 43.3
hop snow  -12.83 72.63 46.1
hop snow  -14.27 74.94 47.2
hop snow  -14.08 77.65 48.3
hop snow  -12.33 79.73 49.4
a -5.92 74.35
a -14.27 74.94
a -12.33 79.73
b -12.83 72.63
b -12.33 79.73
line Raven_Elevator -16.58 77.65 51.3  -11.58 77.65 51.3
prop Tower_Belfry -10 76 50.3 0
turn Bell -10 76 57.9 clear
)PLAN"
R"PLAN(
exit -10 77.4 50.3
b -12 74
b -8 74
a -11 78
a -9 78
c -10 74
fill
prop DECO_Fir_Tree_Big 15.87 23.02 18.64 1
prop DECO_Fir_Tree 11.77 85.12 35.92 3
prop DECO_Fir_Tree 24.81 80.65 34.73 0
prop DECO_Fir_Tree 12.50 43.76 22.48 2
prop DECO_Fir_Tree_Big 14.58 27.63 16.80 3
prop DECO_Fir_Tree_Big -3.87 5.09 4.87 2
prop DECO_Fir_Tree 23.88 54.34 21.93 0
prop DECO_Fir_Tree_Big 10.46 7.04 9.65 0
prop DECO_Fir_Tree_Big -12.41 86.57 46.92 3
prop DECO_Fir_Tree -13.30 66.95 43.67 2
prop DECO_Fir_Tree_Big 30.66 2.85 8.79 3
prop DECO_Fir_Tree_Big 6.00 71.53 37.57 1
prop DECO_Fir_Tree_Big 46.57 45.58 23.59 1
prop DECO_Fir_Tree 1.66 71.17 35.54 1
prop DECO_Fir_Tree_Big 8.27 -6.36 6.58 0
prop DECO_Fir_Tree_Big 39.83 38.93 23.48 0
prop DECO_Fir_Tree_Big 16.25 18.77 8.90 3
prop DECO_Fir_Tree_Big 27.97 11.01 9.77 1
prop DECO_Fir_Tree -16.87 67.51 44.99 0
prop DECO_Fir_Tree_Big 26.15 70.80 31.18 0
prop DECO_Fir_Tree_Big 13.12 25.38 17.06 3
prop DECO_Fir_Tree 27.57 41.46 18.55 0
prop DECO_Fir_Tree 11.35 67.42 31.43 2
prop DECO_Fir_Tree 17.55 35.56 17.88 1
prop DECO_Fir_Tree -17.27 84.05 43.93 0
prop DECO_Fir_Tree 17.28 28.29 17.92 3
prop DECO_Fir_Tree_Big 19.65 80.03 32.74 1
prop DECO_Fir_Tree_Big -15.27 80.71 45.31 3
prop DECO_Fir_Tree 27.12 19.91 16.36 0
prop DECO_Fir_Tree 23.05 35.92 18.19 0
prop DECO_Fir_Tree -5.08 85.10 38.13 2
prop DECO_Fir_Tree_Big 23.15 56.67 19.74 2
prop DECO_Fir_Tree_Big 3.60 15.76 7.20 3
prop DECO_Fir_Tree_Big 8.16 14.67 11.24 1
prop DECO_Fir_Tree_Big 7.54 0.81 7.23 2
prop DECO_Fir_Tree_Big -7.11 18.52 5.96 0
prop DECO_Fir_Tree 23.71 68.32 32.00 0
prop DECO_Fir_Tree_Big -0.86 70.65 34.13 0
prop DECO_Fir_Tree 12.19 82.44 34.03 0
prop DECO_Fir_Tree_Big -4.75 -5.27 4.85 2
prop DECO_Fir_Tree_Big 21.07 4.02 8.21 2
prop DECO_Fir_Tree 31.18 19.10 9.45 0
prop DECO_Fir_Tree -9.03 2.33 7.23 1
prop DECO_Fir_Tree_Big 37.99 43.32 21.29 2
prop DECO_Fir_Tree 27.09 25.05 18.07 1
prop DECO_Fir_Tree 13.82 0.90 9.45 1
prop DECO_Fir_Tree 4.92 13.74 8.33 0
prop DECO_Fir_Tree_Big 29.22 61.08 24.49 1
prop DECO_Fir_Tree_Big 32.53 67.67 27.61 3
prop DECO_Fir_Tree_Big 15.29 41.22 22.16 1
prop DECO_Fir_Tree 23.13 27.48 17.99 3
prop DECO_Fir_Tree_Big 15.61 68.55 31.25 3
prop DECO_Fir_Tree_Big 39.87 85.68 24.13 0
prop DECO_Fir_Tree_Big 33.66 84.29 25.73 3
prop DECO_Fir_Tree 40.95 83.76 23.90 3
prop DECO_Fir_Tree_Big 43.09 53.07 24.18 1
prop DECO_Fir_Tree_Big 33.98 44.03 24.23 2
prop DECO_Fir_Tree 47.20 80.12 25.89 3
prop DECO_Fir_Tree_Big 24.24 82.75 32.97 3
prop DECO_Fir_Tree_Big 5.46 -2.92 8.66 0
prop DECO_Fir_Tree 31.67 70.45 30.75 1
prop DECO_Fir_Tree 6.88 7.25 10.68 3
prop DECO_Fir_Tree 18.89 84.72 32.22 0
prop DECO_Fir_Tree 14.31 3.83 9.84 3
prop DECO_Fir_Tree 35.18 80.06 25.31 0
prop DECO_Fir_Tree 26.87 51.42 19.74 3
prop DECO_Fir_Tree_Big 12.90 8.01 7.33 1
prop DECO_Fir_Tree_Big 30.02 26.57 16.62 3
prop DECO_Fir_Tree 14.35 86.58 35.57 3
prop DECO_Fir_Tree_Big -15.00 83.45 45.79 1
prop DECO_Fir_Tree_Big 7.61 69.43 33.91 0
prop DECO_Fir_Tree_Big 18.46 73.19 34.73 1
prop DECO_Fir_Tree 4.81 -5.02 4.28 2
prop DECO_Fir_Tree_Big 40.59 55.13 25.21 2
prop DECO_Fir_Tree -8.34 69.62 35.32 1
prop DECO_Fir_Tree_Big 28.25 66.29 33.95 3
prop DECO_Fir_Tree_Big 24.32 33.86 21.37 3
prop DECO_Fir_Tree 43.11 61.49 27.55 1
prop DECO_Fir_Tree_Big 45.04 77.69 26.30 0
prop DECO_Fir_Tree 44.66 48.69 21.38 3
prop DECO_Fir_Tree 16.96 86.20 35.11 1
prop DECO_Fir_Tree -16.55 73.00 45.32 2
prop DECO_Fir_Tree 46.81 75.31 23.58 0
prop DECO_Fir_Tree 18.09 41.35 20.34 3
prop DECO_Fir_Tree_Big 25.28 44.42 22.18 1
prop DECO_Fir_Tree 14.64 50.12 18.68 3
prop DECO_Fir_Tree_Big 12.06 20.33 12.28 0
prop DECO_Fir_Tree 21.14 0.38 12.63 3
prop DECO_Fir_Tree_Big -9.97 67.66 42.87 3
prop DECO_Fir_Tree 29.45 57.57 26.04 3
prop Mountain_Small 43.35 42.15 15.01 0
prop Mountain_Small 34.19 13.99 7.45 2
prop Mountain_Small 16.92 86.03 26.60 0
prop Mountain_Small -22.47 69.59 44.87 1
prop Mountain_Small 9.58 50.18 12.12 2
prop Mountain_Small 47.97 39.17 20.97 0
prop Mountain_Small 29.24 67.31 25.09 1
prop Mountain_Small 6.15 23.40 7.70 3
prop Mountain_Small 1.71 19.40 3.33 3
prop Mountain_Small -3.91 67.27 32.04 0
prop Mountain_Small 10.71 41.72 14.60 2
prop Mountain_Small -2.40 23.21 -0.53 0
prop Mountain_Small 4.10 65.14 35.33 0
prop Mountain_Small -3.50 -10.27 0.32 0
prop Mountain_Small -12.67 -7.37 6.22 1
prop Mountain_Small 21.22 65.85 25.65 0
prop Mountain_Small -7.94 -6.95 -1.87 1
prop Mountain_Small 48.85 55.12 15.21 0
prop Mountain_Small 45.61 68.44 21.40 1
prop Mountain_Small -10.31 7.51 -0.65 3
prop Mountain_Small 10.72 88.45 28.98 1
prop Mountain_Small 14.11 26.13 10.16 1
prop Mountain_Small 29.53 83.11 27.30 0
prop Mountain_Small 32.42 40.04 18.99 2
prop Mountain_Small 29.98 -2.24 9.42 2
prop Mountain_Small -8.76 86.69 44.33 2
prop Mountain_Large 57.99 41.59 10.60 2
prop Mountain_Large 55.78 52.94 11.97 0
prop Mountain_Large 53.63 64.43 15.63 0
prop Mountain_Large 52.81 71.03 10.08 0
prop Mountain_Large 36.80 88.78 13.77 1
prop Mountain_Large 27.05 92.59 9.59 0
prop Mountain_Large 20.28 99.43 12.84 0
prop Mountain_Large 8.22 95.60 10.91 3
prop Mountain_Large -0.60 91.79 11.51 2
prop Mountain_Large -29.18 63.30 8.44 3
prop Mountain_Large -32.92 51.14 11.47 0
prop Mountain_Large -33.32 40.62 14.32 3
prop Mountain_Large -30.26 24.21 12.08 0
prop Mountain_Large -26.67 16.86 12.30 1
prop Mountain_Large -22.92 6.99 4.36 0
prop Mountain_Large -19.66 -3.52 8.81 0
prop Mountain_Large -9.15 -10.34 11.84 2
prop Mountain_Large -0.50 -14.28 9.28 3
prop Mountain_Large 7.64 -18.34 4.72 1
prop Mountain_Large 17.20 -17.42 15.52 2
prop Mountain_Large 27.94 -14.17 9.79 3
prop Mountain_Large 38.69 -9.21 5.52 3
prop Mountain_Large 42.11 -2.68 9.84 1
prop Mountain_Large 51.31 4.34 5.51 3
prop Mountain_Large 54.56 16.01 14.11 0
prop Mountain_Large 59.61 28.56 11.14 2
prop Hill_01_Large 54.66 41.24 5.71 0
prop Hill_01_Large 54.54 52.51 5.39 2
prop Hill_01_Large 46.34 66.88 0.72 1
prop Hill_01_Large 26.42 87.31 5.99 3
prop Hill_01_Large 20.28 90.03 4.25 1
prop Hill_01_Large 8.86 92.41 1.92 0
prop Hill_01_Large 0.23 91.07 -1.14 0
prop Hill_01_Large -20.91 67.10 3.66 0
prop Hill_01_Large -25.98 55.26 3.11 1
prop Hill_01_Large -25.86 37.77 -0.14 2
prop Hill_01_Large -27.72 28.79 0.93 1
prop Hill_01_Large -23.78 11.42 0.04 1
prop Hill_01_Large -17.02 -1.40 -1.76 1
prop Hill_01_Large -11.28 -5.72 5.81 0
prop Hill_01_Large 9.99 -15.87 1.18 1
prop Hill_01_Large 17.25 -15.58 -1.97 2
prop Hill_01_Large 24.76 -10.94 1.33 1
prop Hill_01_Large 37.91 -2.34 5.00 3
prop Hill_01_Large 42.51 4.68 5.10 2
prop Hill_01_Large 50.75 15.32 0.98 2
prop Hill_01_Large 52.02 29.09 3.14 0
sign e 3.7 11.7 11.5
sign w 36.5 73.4 29.1
woods 103 16 0 -4 hills 4
)PLAN",
R"PLAN(
# 3-4, Above the Clouds: three pinnacles, each higher than the last, by airship from one to the next, until the storm lies below.
# Turned naughty: a parliament of ravens. They come in rows, and they do not move over.
level 604 like 404 time 1200 face 40 name Above the Clouds
open
lamps 0.03
fences 0.05
look ridge
base snow
floor -1 -2 3 1 6 d12
floor -2 -1 5 1 6 d12
floor -2 0 5 1 6 d12
floor -2 1 5 1 6 d12
floor -1 2 3 1 6 d12
a -1 1
a 1 1
road 6.3 0 3 0 8 d12
line Raven_Elevator 2.5 4.5 8.5  -2.5 4.5 8.5
line Raven_Elevator -2.5 7 8.5  2.5 7 8.5
a 0 5.7
a 0 8
look clearing
floor -1 9 3 1 6.6 d12
floor -2 10 5 1 6.6 d12
floor -2 11 5 1 6.6 d12
floor -2 12 5 1 6.6 d12
floor -1 13 3 1 6.6 d12
save -2 11 6.6
walk Wintertroll 1.4 10 6.6  1.4 12 6.6
b 0 9
b 0 13
look bare
floor -8 10 3 3 16.6 d36
hop ground  -4.29 12.7 7.74
hop ground  -6.33 14.13 8.88
hop ground  -8.79 13.65 10.01
hop ground  -10.15 11.56 11.15
hop ground  -9.59 9.12 12.29
hop ground  -7.45 7.83 13.42
hop ground  -5.03 8.48 14.56
hop ground  -3.82 10.67 15.7
a -4.29 12.7
a -8.79 13.65
a -9.59 9.12
a -5.03 8.48
b -6.33 14.13
b -9.59 9.12
b -3.82 10.67
save -7 11 16.6
a -7 10
a -7 12
line Raven_Elevator -12.09 9.12 15.29  -7.09 9.12 15.29
ride Airship -7 13.85 16.8  -7 18.85 19
line Raven_Elevator -9.5 16.35 20.8  -4.5 16.35 20.8
look clearing
floor -8 20.7 3 1 19.2 d12
floor -10 21.7 7 1 19.2 d12
floor -10 22.7 7 1 19.2 d12
floor -10 23.7 7 1 19.2 d12
floor -10 24.7 7 1 19.2 d12
floor -8 25.7 3 1 19.2 d12
save -7 20.7 19.2
walk PolarBear -9 23.2 19.2  -5 23.2 19.2
walk Yeti_Little -5 24.6 19.2  -9 24.6 19.2
b -10 23.7
b -4 23.7
c -7 25.7
look bare
swing e 2 0 23.2 19.5
a 0 23.2
hop ground  4.4 23.2 20.6
look ridge
road 21 5.72 23.2 13.72 23.2 d12
line Raven_Elevator 6.92 20.7 23.2  6.92 25.7 23.2
line Raven_Elevator 9.02 25.7 23.2  9.02 20.7 23.2
line Raven_Elevator 11.12 20.7 23.2  11.12 25.7 23.2
line Raven_Elevator 13.22 25.7 23.2  13.22 20.7 23.2
a 5.72 23.2
a 7.92 23.2
a 10.02 23.2
a 12.12 23.2
b 13.72 23.2
look clearing
floor 14.72 22.2 1 3 21.3 d12
floor 15.72 21.2 1 5 21.3 d12
floor 16.72 21.2 1 5 21.3 d12
floor 17.72 21.2 1 5 21.3 d12
floor 18.72 22.2 1 3 21.3 d12
save 16.72 25.2 21.3
foe Snowman_Standing 18.12 22.2 21.3 w
foe Snowman_Standing 15.72 21.2 21.3 w
b 14.72 23.2
b 18.72 23.2
look bare
floor 16 29 3 3 34.3 d36
hop ground  15.13 27.4 22.55
rise Rising_Plank 13.83 29.54 22.85 25.05
rise Rising_Plank 14.47 31.96 27.05 24.85
hop ground  16.65 33.18 27.69
hop ground  19.05 32.46 28.83
hop ground  20.19 30.24 29.97
hop ground  19.39 27.87 31.12
hop ground  17.13 26.8 32.26
hop ground  14.79 27.69 33.4
a 15.13 27.4
a 19.05 32.46
a 19.39 27.87
a 14.79 27.69
b 16.65 33.18
b 19.39 27.87
save 17 30 34.3
a 16 30
a 18 30
line Raven_Elevator 16.89 27.87 34.12  21.89 27.87 34.12
ride Airship 17 32.85 34.5  18.5 37.85 36.3
line Raven_Elevator 14.5 34.85 38.5  19.5 34.85 38.5
ride Airship 18.5 40.55 36.5  17 45.55 38.3
line Raven_Elevator 16 43.55 40.5  21 43.55 40.5
look clearing
floor 16 47.4 4 1 38.5 d12
floor 15 48.4 6 1 38.5 d12
floor 15 49.4 6 1 38.5 d12
floor 15 50.4 6 1 38.5 d12
floor 15 51.4 6 1 38.5 d12
floor 16 52.4 4 1 38.5 d12
save 17 47.4 38.5
walk PolarBear 16 50.1 38.5  19 50.1 38.5
foe Snowman_Standing 19 51.9 38.5 s
b 15 50.4
b 20 50.4
a 17 52.4
c 17 49.4
look bare
swing e 1 24 49.9 38.8
b 24 49.9
road 39.5 28 49.9 31 49.9 d12
line Raven_Elevator 29 47.4 41.7  29 52.4 41.7
line Raven_Elevator 31 52.4 41.7  31 47.4 41.7
a 28 49.9
a 30 49.9
look clearing
floor 32 48.9 1 3 39.7 d12
floor 33 48.9 1 3 39.7 d12
floor 34 48.9 1 3 39.7 d12
save 34 49.9 39.7
a 33 50.9
a 33 48.9
look bare
floor 38 49 3 3 50.2 d36
hop ground  36.29 48.3 40.9
hop ground  38.33 46.87 42.1
hop ground  40.79 47.35 43.3
hop ground  42.15 49.44 44.5
hop ground  41.59 51.88 45.7
hop ground  39.45 53.17 46.9
hop ground  37.03 52.52 48.1
hop ground  35.82 50.33 49.3
a 36.29 48.3
a 40.79 47.35
a 41.59 51.88
a 37.03 52.52
b 38.33 46.87
b 41.59 51.88
b 35.82 50.33
save 39 50 50.2
a 39 51
a 39 49
line Raven_Elevator 36.95 53.17 49.9  41.95 53.17 49.9
ride Airship 41.85 50 50.4  46.85 50 52.6
line Raven_Elevator 44.35 52.5 54.6  44.35 47.5 54.6
look clearing
floor 48.7 49 1 3 52.8 d12
floor 49.7 48 1 5 52.8 d12
floor 50.7 47 1 7 52.8 d12
floor 51.7 47 1 7 52.8 d12
floor 52.7 47 1 7 52.8 d12
floor 53.7 48 1 5 52.8 d12
floor 54.7 49 1 3 52.8 d12
save 48.7 50 52.8
walk Wintertroll 51.1 52 52.8  51.1 48 52.8
exit 53.2 50 52.8
b 51.7 53
b 51.7 47
a 53.7 52
a 53.7 48
fill
prop Mountain_Large 10.65 14.41 -3.20 1
prop Mountain_Large -18.19 8.41 -14.24 0
prop Mountain_Large 2.38 52.42 16.84 1
prop Mountain_Large 6.68 46.74 19.42 2
prop Mountain_Large 45.55 37.71 33.96 2
prop Mountain_Large 51.92 34.69 40.07 3
prop Mountain_Large 7.41 61.91 23.87 3
prop Mountain_Large 39.13 35.44 20.30 1
prop Mountain_Large -12.05 36.73 1.10 3
prop Mountain_Large 30.55 27.14 9.42 1
prop Mountain_Large -10.58 -2.66 -16.09 0
prop Mountain_Large 11.89 5.89 -8.32 0
prop Mountain_Large 28.36 36.74 18.24 0
prop Mountain_Large 15.12 -2.99 -20.45 1
prop Mountain_Small -2.10 -9.36 0.19 3
prop Mountain_Small 49.41 61.76 45.66 0
prop Mountain_Small 9.54 1.45 5.20 1
prop Mountain_Small 5.72 48.46 39.04 0
prop Mountain_Small 32.58 42.39 36.07 0
prop Mountain_Small 33.80 38.82 38.80 0
prop Mountain_Small 10.42 55.62 35.76 0
prop Mountain_Small -17.69 8.74 11.90 3
prop Mountain_Small 6.52 41.44 38.29 1
prop Mountain_Small -6.98 35.91 11.42 3
prop Mountain_Small -18.72 12.32 5.03 1
prop Mountain_Small 8.93 -7.74 2.05 1
prop Mountain_Small 34.19 61.81 47.45 3
prop Mountain_Small 10.09 35.42 21.75 3
prop Mountain_Small 5.07 28.22 20.72 2
prop Mountain_Small 3.48 17.95 21.32 2
prop Mountain_Small 26.39 17.22 19.31 2
prop Mountain_Small 48.40 36.94 50.73 3
prop Mountain_Small 8.47 58.78 35.82 0
prop Mountain_Small 28.05 41.61 34.24 0
prop Mountain_Small 61.63 48.93 52.71 3
prop Mountain_Small 11.23 8.18 -1.18 0
prop Mountain_Small 25.18 22.54 21.50 1
prop Mountain_Small 43.32 61.46 45.85 0
prop Mountain_Small 60.96 57.68 52.33 0
prop Mountain_Small 57.88 40.83 48.34 0
prop Mountain_Small 43.58 42.99 40.25 3
prop Mountain_Small 53.85 41.62 51.21 2
prop Mountain_Small 10.88 41.86 30.74 3
prop Mountain_Small -18.79 25.20 18.14 2
prop DECO_Fir_Tree_Big 37.24 55.65 44.50 2
prop DECO_Fir_Tree_Big 20.29 15.96 17.20 1
prop DECO_Fir_Tree_Big 43.45 55.29 40.28 1
prop DECO_Fir_Tree 23.48 54.01 34.89 3
prop DECO_Fir_Tree 11.53 57.79 34.78 1
prop DECO_Fir_Tree_Big -5.79 30.74 14.36 0
prop DECO_Fir_Tree_Big 13.63 45.41 33.25 1
prop DECO_Fir_Tree 8.54 53.87 32.60 2
prop DECO_Fir_Tree 50.16 39.69 49.18 0
prop DECO_Fir_Tree_Big -10.58 32.55 14.20 0
prop DECO_Fir_Tree 24.58 38.32 31.56 3
prop DECO_Fir_Tree_Big 38.38 57.89 41.47 3
prop DECO_Fir_Tree 34.63 61.04 45.84 3
prop DECO_Fir_Tree_Big -9.54 2.92 7.42 2
prop DECO_Fir_Tree 10.22 48.87 32.94 3
prop DECO_Fir_Tree_Big 1.96 30.16 15.10 3
prop DECO_Fir_Tree 6.84 -7.59 2.36 0
prop DECO_Fir_Tree_Big 46.59 60.38 50.62 1
prop DECO_Fir_Tree_Big 14.00 41.27 32.49 1
prop DECO_Fir_Tree 9.84 7.32 1.70 2
prop DECO_Fir_Tree 51.17 55.95 47.44 1
prop DECO_Fir_Tree_Big -18.47 22.11 16.72 3
prop DECO_Fir_Tree -3.09 -8.22 1.81 0
prop DECO_Fir_Tree_Big -0.92 25.96 15.92 1
prop DECO_Fir_Tree 10.14 37.46 23.80 2
prop DECO_Fir_Tree -12.75 26.19 15.76 0
prop DECO_Fir_Tree_Big -4.43 28.60 13.78 0
prop DECO_Fir_Tree -6.73 -8.06 3.40 3
prop DECO_Fir_Tree -10.56 17.12 12.81 2
prop DECO_Fir_Tree_Big -4.76 33.64 15.01 0
prop DECO_Fir_Tree_Big -2.29 -5.57 3.90 2
prop DECO_Fir_Tree -5.69 3.75 9.33 3
prop DECO_Fir_Tree_Big 15.16 18.37 15.38 3
prop DECO_Fir_Tree_Big 21.07 39.78 33.89 2
prop DECO_Fir_Tree_Big -13.13 5.76 7.87 0
prop DECO_Fir_Tree_Big 25.27 42.51 33.07 0
prop DECO_Fir_Tree 55.98 53.44 50.75 1
prop DECO_Fir_Tree_Big 8.40 12.36 1.98 2
prop DECO_Fir_Tree -14.60 13.52 8.78 2
prop DECO_Fir_Tree_Big -16.07 28.09 16.03 3
prop DECO_Fir_Tree_Big 58.48 46.63 49.41 2
prop DECO_Fir_Tree 24.73 29.70 27.57 0
prop DECO_Fir_Tree -18.22 7.24 8.78 1
prop DECO_Fir_Tree -12.10 2.14 10.69 2
prop DECO_Fir_Tree 41.47 39.73 40.84 0
prop DECO_Fir_Tree_Big 6.93 36.32 24.15 3
prop DECO_Fir_Tree 24.75 25.16 27.31 3
prop DECO_Fir_Tree -9.13 -0.80 0.84 2
prop DECO_Fir_Tree 58.06 51.63 49.22 2
prop DECO_Fir_Tree_Big 6.16 20.43 18.76 3
prop DECO_Fir_Tree_Big 17.56 15.32 15.76 3
prop DECO_Fir_Tree_Big 23.77 41.16 31.60 3
prop DECO_Fir_Tree 9.17 40.40 32.51 3
prop DECO_Fir_Tree_Big 34.76 42.51 40.05 2
prop DECO_Fir_Tree 28.81 45.07 34.04 3
prop DECO_Fir_Tree_Big 27.36 23.50 18.48 0
prop DECO_Fir_Tree_Big 33.26 44.67 36.35 2
prop DECO_Fir_Tree 12.83 15.55 16.78 1
prop DECO_Fir_Tree_Big 17.16 61.27 35.56 1
prop DECO_Fir_Tree_Big 37.49 40.94 38.57 0
prop Mountain_Large 75.43 23.49 -2.79 2
prop Mountain_Large 71.77 36.29 3.49 1
prop Mountain_Large 69.76 43.54 -7.46 1
prop Mountain_Large 69.07 52.23 -3.55 1
prop Mountain_Large 60.59 59.63 -0.07 3
prop Mountain_Large 54.15 61.58 0.31 2
prop Mountain_Large 45.81 69.26 -0.24 0
prop Mountain_Large 37.88 72.95 -8.98 1
prop Mountain_Large 25.81 75.37 -5.91 2
prop Mountain_Large 16.79 75.17 2.31 0
prop Mountain_Large 8.19 72.55 -3.01 3
prop Mountain_Large 1.16 70.54 -9.92 2
prop Mountain_Large -9.01 63.08 -0.28 3
prop Mountain_Large -17.07 57.41 -6.39 1
prop Mountain_Large -20.43 52.92 -1.72 3
prop Mountain_Large -28.94 43.45 -3.87 1
prop Mountain_Large -28.11 32.55 -9.20 3
prop Mountain_Large -28.45 24.68 -4.23 0
prop Mountain_Large -31.25 16.88 2.18 0
prop Mountain_Large -25.85 8.19 0.94 2
prop Mountain_Large -24.89 1.97 -2.79 1
prop Mountain_Large -16.39 -4.86 -8.15 3
prop Mountain_Large -9.93 -12.31 2.34 3
prop Mountain_Large -3.37 -14.56 2.05 2
prop Mountain_Large 9.30 -19.91 -2.21 0
prop Mountain_Large 17.78 -24.00 -1.39 1
prop Mountain_Large 25.36 -24.57 -5.29 3
prop Mountain_Large 36.58 -20.89 -7.02 3
prop Mountain_Large 47.09 -18.63 2.70 3
prop Mountain_Large 53.34 -9.91 0.86 0
prop Mountain_Large 61.84 -6.71 0.40 3
prop Mountain_Large 64.10 0.95 2.43 0
prop Mountain_Large 69.25 6.72 -8.83 3
prop Mountain_Large 74.06 16.83 -8.52 3
prop Mountain_Large 81.46 25.17 8.32 3
prop Mountain_Large 80.98 37.82 10.75 0
prop Mountain_Large 78.48 49.14 13.43 0
prop Mountain_Large 67.75 64.13 2.68 2
prop Mountain_Large 55.38 76.42 6.76 3
prop Mountain_Large 42.57 77.74 4.49 1
prop Mountain_Large 27.76 85.45 12.52 1
prop Mountain_Large 13.41 79.79 -1.25 3
prop Mountain_Large 0.14 77.22 5.96 1
prop Mountain_Large -11.42 73.51 11.46 0
prop Mountain_Large -21.93 67.60 9.87 0
prop Mountain_Large -32.03 51.13 5.84 1
prop Mountain_Large -34.18 42.71 11.58 3
prop Mountain_Large -37.33 24.94 10.61 2
prop Mountain_Large -35.75 8.13 3.73 3
prop Mountain_Large -33.14 1.50 7.13 0
prop Mountain_Large -22.43 -14.74 8.94 3
prop Mountain_Large -13.41 -23.08 7.22 0
prop Mountain_Large -1.38 -26.05 -1.80 0
prop Mountain_Large 14.53 -30.52 4.98 3
prop Mountain_Large 30.33 -30.35 -0.83 3
prop Mountain_Large 43.67 -26.75 9.23 3
prop Mountain_Large 58.51 -19.23 14.59 2
prop Mountain_Large 68.23 -15.17 8.10 1
prop Mountain_Large 77.52 -2.93 5.37 3
prop Mountain_Large 84.35 14.95 -1.69 0
sign e -6.0 21.0 19.2
sign n 15.4 25.2 21.3
sign n 16.7 29.0 34.3
sign e 39.0 51.3 50.2
woods 104 16 0 -4 hills 4
prop Airship_Deco 41.70 56.00 54.80 2
prop Airship_Deco 67.70 64.00 47.80 2
prop Airship_Deco 29.70 40.00 40.80 1
prop Airship_Deco 75.70 34.00 38.80 2
)PLAN",
