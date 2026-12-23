// The Advent calendar, Village Eve: one idea behind each door. Every level can be walked to its exit, and all its presents found, with the
// original run and double jump. Made with a drawing program: the numbers are cells of 3 m.
// Door 1
R"PLAN(
level 601 like 102 time 600 face 0 name Candle Lane
open
lamps 0.10
fences 0.3
base stone
clear -4 20 -4 22 -4 24 -4 26 -2 20 -2 22 -2 24 -2 26 0 20 0 22 0 24 0 26 2 20 2 22 2 24 2 26 4 20 4 22 4 24 4 26 6 20 6 22 6 24 6 26
look street
floor -2 -2 5 5 10 d6
floor 0 3 2 6 10 d6
floor 0 9 2 4 11 d7
hop stone d8 0.5 14.2 11.4
floor -1 16 4 3 12 d8
row a 0.5 2 10  0.5 8 10 4
row a 0.5 9.4 11  0.5 12 11 2
a -1.6 -1.6  1.6 -1.6  -1.6 1.6  0.5 14.2
b 1.6 1.6
save 0.5 11
sign e 1.6 17.4 12
prop Candle -0.32 4.00 10.00 1
prop Candle 1.32 4.00 10.00 0
prop Candle -0.32 6.40 10.00 2
prop Candle 1.32 6.40 10.00 0
prop Candle -0.32 10.00 11.00 3
prop Candle 1.32 10.00 11.00 3
prop Candle -2.20 -2.20 10.00 3
prop Candle 2.20 -2.20 10.00 3
prop Candle -1.30 18.30 12.00 1
garland 12 3 17 6 17
floor 7 15 3 5 12.6 d8
save 8 17
row a 3.4 17 12  5.8 17 12 3
b 7 15  7 19
look yard
floor 10 13 8 8 12.6 d8
walk Hedgehog 12 15 12.6  12 18.4 12.6
walk Hedgehog 16 18.6 12.6  16 14.6 12.6
walk Hedgehog 12.8 19.4 12.6  15.6 19.4 12.6
a 11 13.6  13 13.6  15 13.4  17 14  17 16  14 17.6  11 17  11 20
b 10 13  17 20  14 14.8
c 17 13
prop Gift_Deco_Red 14.00 16.00 16.50 0
prop Gift_Deco_Blue 10.60 18.60 16.50 0
prop Sleigh 15.40 17.20 12.60 1
prop Candle 9.80 12.80 12.60 0
prop Candle 17.30 12.80 12.60 3
prop Candle 17.30 20.30 12.60 0
look street
floor 13 21 2 2 13.6 d9
floor 13 23 2 3 14.6 d10
save 13.5 23.2
sign w 12.8 25 14.6
row a 13.5 21 13.6  13.5 24.6 14.6 3
look bare
roof house 10.7 24.6 15.5 0
roof house 8.35 24.8 16.4 1
roof house 6 24.6 17.3 0
a 10.7 24.6  8.35 24.8  6 24.6
b 8.35 24.8
look yard
floor 2 23 3 4 17.4 d12
save 4 24.6
sign n 2.4 25.4 17.4
pad Toy_Drum 3 26.2 19.3
row b 3 26.6 22.4  3 27.6 24.4 2
a 2 23  4 23  2 26
prop Candle 12.70 21.00 13.60 3
prop Candle 14.40 21.00 13.60 3
prop Candle 14.40 24.60 14.60 0
prop Candle 4.30 26.30 17.40 3
prop Candle 1.70 23.00 17.40 2
look street
floor 2 29 3 3 24.4 d18
floor 5 30 6 2 24.4 d18
sign e 4.4 31.3 24.4
floor 11 28 6 6 24.4 d18
save 5.4 30.5
row a 6.4 30.5 24.4  10 30.5 24.4 4
walk Hedgehog 7.6 30.5 24.4  10 30.5 24.4
walk Yeti_Little 12.6 32.4 24.4  15.6 32.4 24.4
walk Hedgehog 15.6 29.6 24.4  12.4 29.6 24.4
a 2 29  3 31  12 28  14 28  16 29.6  14 31  12 33  15.6 33
b 11 32  16 28
c 13 33.2
life 2 31
sign s 14.2 28 24.4
look bare
hop stone d9 14.6 26 25.4
hop stone d9 16.4 24.6 26.4
hop stone d9 18.4 23.6 27.4
look street
floor 20 23 6 2 27.4 d18
save 21 23.5
sign n 25.4 23.4 27.4
a 14.6 26  16.4 24.6  18.4 23.6
row a 21.6 23.5 27.4  24.4 23.5 27.4 3
look bare
on Wreath 25 26.6 28.2
on Wreath 24.2 28.9 29
on Wreath_Big 24.4 32.4 29.6
exit 24.4 32.4 30.6
b 25 26.6  24.2 28.9
c 24.4 33.6
prop Candle 5.00 29.70 24.40 1
prop Candle 5.00 31.30 24.40 0
prop Candle 7.40 29.70 24.40 2
prop Candle 7.40 31.30 24.40 0
prop Candle 9.80 29.70 24.40 0
prop Candle 9.80 31.30 24.40 0
prop Candle 1.70 28.70 24.40 0
prop Candle 10.70 33.30 24.40 3
prop Candle 16.30 33.30 24.40 1
prop Candle 20.60 24.30 27.40 3
prop Candle 22.60 24.30 27.40 0
prop Candle 20.60 22.70 27.40 1
prop Candle 22.60 22.70 27.40 3
prop Candle 25.30 22.70 27.40 3
prop Snow_Fort 13.40 31.00 24.40 0
prop Candle 25.11 33.11 29.60 1
prop Candle 23.69 33.11 29.60 2
prop Candle 23.69 31.69 29.60 1
prop Candle 25.11 31.69 29.60 1
dash
hop snowS 17.6 26.6 17.6
life 17.6 26.6
endside
side
hop snowS -2.6 13.6 12.4
c -2.6 13.6
endside
fill
prop Candle_Tall -2.60 6.60 4.00 0
prop Candle_Tall 3.60 9.60 5.00 0
prop Candle_Tall 5.40 14.40 6.00 0
prop Candle_Tall 18.90 16.40 7.00 0
prop Candle_Tall 11.60 22.40 8.00 0
prop Candle_Tall 16.00 28.80 19.00 0
prop Candle_Tall 27.00 35.00 24.00 0
prop Candle_Tall 27.40 30.00 24.00 0
prop Candle_Tall 21.40 35.00 24.00 0
prop Candle_Tall 18.40 27.60 21.00 0
prop Candle_Tall 28.00 24.00 22.00 0
prop Candle_Tall -0.60 28.00 18.60 0
prop Candle_Tall 8.00 33.20 19.00 0
prop House_Deco_04 21.44 38.66 20.97 0
prop House_Deco_04 17.81 6.87 5.66 3
prop House_Deco_03 7.57 0.48 3.26 0
prop House_Deco_04 22.14 17.53 6.63 0
prop House_Deco_05 9.77 7.12 4.36 3
prop House_Deco_05 0.08 -7.40 5.00 1
prop House_Deco_05 6.35 33.99 13.60 1
prop House_Deco_05 8.04 -5.25 1.65 1
prop House_Deco_05 23.53 12.31 8.59 2
prop House_Deco_03 -5.67 -7.18 5.93 1
prop House_Deco_03 29.08 24.18 16.60 3
prop House_Deco_02 -4.43 7.29 4.28 2
prop House_Deco_05 -3.14 27.22 11.00 3
prop House_Deco_02 30.02 31.09 23.02 0
prop House_Deco_01 29.72 34.90 24.07 2
prop House_Deco_05 -3.78 19.48 3.75 1
prop House_Deco_05 29.49 19.94 22.54 0
prop House_Deco_04 6.12 9.00 5.97 1
prop House_Deco_05 10.69 37.96 18.45 3
prop House_Deco_05 -2.72 34.02 16.34 1
prop House_Deco_02 -5.61 0.32 1.45 2
prop House_Deco_04 -7.40 3.74 1.06 1
prop House_Deco_01 -4.99 23.95 10.40 2
prop House_Deco_03 -1.53 30.84 15.40 1
prop House_Deco_05 3.64 36.25 16.30 1
prop House_Deco_04 4.55 4.64 5.88 0
prop House_Deco_04 -8.70 17.91 5.90 1
prop House_Deco_05 25.25 35.93 20.80 3
prop House_Deco_03 13.90 7.25 6.08 2
prop House_Deco_03 -8.97 13.67 6.15 3
prop House_Deco_05 13.28 40.75 17.22 1
prop House_Deco_04 5.38 -7.83 4.05 3
prop House_Deco_05 4.36 -4.64 2.50 2
prop House_Deco_03 19.96 35.47 16.60 0
prop House_Deco_03 26.05 18.59 11.60 1
prop House_Deco_05 16.48 36.71 13.60 2
prop House_Deco_01 3.97 12.07 6.37 0
prop House_Deco_03 -8.66 -2.03 4.41 2
prop Smoke 21.44 38.66 32.60 0
prop Smoke 22.14 17.53 15.60 3
prop Smoke 6.35 33.99 27.40 2
prop Smoke -5.67 -7.18 13.00 3
prop Smoke -3.14 27.22 20.40 3
prop Smoke -3.78 19.48 15.00 2
prop Smoke 10.69 37.96 27.40 3
prop Smoke -7.40 3.74 13.00 0
prop Smoke 3.64 36.25 27.40 0
prop Smoke 25.25 35.93 32.60 1
prop Smoke 13.28 40.75 27.40 0
prop Smoke 19.96 35.47 27.40 3
prop Smoke 3.97 12.07 14.00 2
prop DECO_Fir_Tree 26.41 28.77 13.63 2
prop DECO_Fir_Tree_Big -3.78 -3.40 7.78 1
prop DECO_Fir_Tree 18.97 18.53 11.90 1
prop DECO_Fir_Tree 6.04 37.16 13.72 1
prop DECO_Fir_Tree 31.67 22.69 13.34 3
prop DECO_Fir_Tree 14.07 10.08 9.91 3
prop DECO_Fir_Tree_Big 3.46 33.04 13.89 2
prop DECO_Fir_Tree_Big 15.73 9.37 11.09 0
prop DECO_Fir_Tree 0.75 37.76 14.03 3
prop DECO_Fir_Tree_Big -6.94 20.06 10.45 0
prop DECO_Fir_Tree -1.50 25.37 13.33 3
prop DECO_Fir_Tree 8.41 39.50 13.02 3
prop DECO_Fir_Tree_Big 18.55 37.94 15.24 2
prop DECO_Fir_Tree_Big -4.71 12.00 11.20 2
prop DECO_Fir_Tree_Big -5.13 2.88 9.28 0
prop DECO_Fir_Tree 15.81 39.29 14.44 0
prop DECO_Fir_Tree_Big 0.83 -4.69 7.73 2
prop DECO_Fir_Tree 0.01 27.25 13.64 3
prop DECO_Fir_Tree 19.92 26.46 13.16 3
prop DECO_Fir_Tree 10.48 9.87 10.84 1
prop DECO_Fir_Tree 10.76 35.03 13.74 3
prop DECO_Fir_Tree -4.11 9.79 11.85 3
prop DECO_Fir_Tree -5.18 14.71 10.12 0
prop DECO_Fir_Tree_Big -4.95 16.54 11.17 2
prop DECO_Fir_Tree_Big 22.69 35.52 14.54 1
prop DECO_Fir_Tree 20.86 20.15 14.92 2
prop DECO_Fir_Tree -2.34 8.86 8.31 2
prop DECO_Fir_Tree -6.71 6.40 8.23 2
prop DECO_Fir_Tree -6.38 -4.46 8.03 2
prop DECO_Fir_Tree_Big 21.79 31.82 13.61 2
prop DECO_Fir_Tree 27.72 37.76 13.15 1
prop DECO_Fir_Tree_Big 24.45 38.99 15.50 2
prop DECO_Fir_Tree 27.26 16.40 13.15 2
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 27.71 26.43 14.43 0
prop DECO_Fir_Tree -1.19 23.13 13.89 3
prop DECO_Fir_Tree -2.19 5.13 8.12 1
prop DECO_Fir_Tree_Big 26.53 31.06 13.15 2
prop DECO_Fir_Tree 6.74 27.38 15.28 3
prop DECO_Fir_Tree 20.63 7.84 11.80 0
prop DECO_Fir_Tree 2.92 20.67 14.89 1
prop DECO_Fir_Tree_Big 24.33 20.90 13.01 2
prop DECO_Fir_Tree_Big 4.17 -1.53 7.22 2
prop DECO_Fir_Tree_Big 17.08 22.05 13.13 3
prop DECO_Fir_Tree 3.66 8.30 9.16 1
prop DECO_Fir_Tree_Big 31.46 25.68 15.11 0
prop DECO_Fir_Tree 19.53 10.44 9.98 1
prop DECO_Fir_Tree_Big 19.26 16.02 10.22 3
prop DECO_Fir_Tree 7.28 22.92 13.12 3
prop DECO_Fir_Tree_Big -5.40 21.51 10.88 2
prop DECO_Fir_Tree_Big 22.53 10.12 10.91 0
prop DECO_Fir_Tree_Big 7.04 12.94 11.86 2
prop DECO_Fir_Tree 27.28 32.75 14.23 0
prop DECO_Fir_Tree 19.09 28.69 14.72 2
prop DECO_Fir_Tree_Big -7.86 11.12 11.56 0
prop DECO_Fir_Tree_Big -8.55 1.39 8.19 3
prop DECO_Fir_Tree 7.09 3.75 9.39 2
prop DECO_Fir_Tree_Big -5.64 -2.31 7.78 3
prop DECO_Fir_Tree_Big 19.20 33.09 14.37 3
prop DECO_Fir_Tree 19.69 12.69 11.22 0
prop DECO_Fir_Tree 30.14 27.52 14.11 3
prop DECO_Fir_Tree 8.53 10.92 11.46 2
prop DECO_Fir_Tree 19.94 31.17 13.22 0
prop DECO_Fir_Tree_Big -3.13 -6.11 7.35 3
prop DECO_Fir_Tree 17.51 10.01 10.11 2
prop DECO_Fir_Tree_Big 4.86 20.41 11.57 2
prop DECO_Fir_Tree 17.69 34.40 15.25 2
prop DECO_Fir_Tree_Big 22.69 26.68 14.79 3
prop DECO_Fir_Tree -8.07 -5.31 8.37 0
prop DECO_Fir_Tree -0.63 35.90 14.76 2
prop DECO_Fir_Tree 8.66 2.67 7.69 2
prop DECO_Fir_Tree_Giant -0.25 43.78 13.15 1
prop DECO_Fir_Tree_Giant -5.04 -9.88 7.46 3
prop DECO_Fir_Tree_Giant 8.11 37.90 13.00 2
prop DECO_Fir_Tree_Giant -10.59 19.54 10.91 0
prop DECO_Fir_Tree_Giant -3.97 31.14 13.40 1
prop DECO_Fir_Tree_Giant 32.61 18.22 13.87 1
prop DECO_Fir_Tree_Giant 26.30 11.56 10.96 2
prop DECO_Fir_Tree_Giant -4.73 37.65 11.47 1
prop DECO_Fir_Tree_Giant 8.81 -9.36 8.22 2
prop DECO_Fir_Tree_Giant 3.98 39.36 12.50 1
prop DECO_Fir_Tree_Giant 0.27 40.11 14.74 3
prop DECO_Fir_Tree_Giant 27.46 7.99 11.94 1
prop DECO_Fir_Tree_Giant 31.54 28.33 11.23 1
prop DECO_Fir_Tree_Giant 15.57 45.74 15.15 3
prop DECO_Fir_Tree_Giant -1.18 -11.42 6.72 2
prop DECO_Fir_Tree_Giant -9.76 2.68 7.35 2
prop DECO_Fir_Tree_Giant 34.08 36.84 11.74 1
prop DECO_Fir_Tree_Giant 22.52 7.40 8.90 3
prop DECO_Fir_Tree_Giant 36.64 22.09 12.99 2
prop DECO_Fir_Tree_Giant 10.87 1.64 8.43 1
prop DECO_Fir_Tree_Giant 11.78 -2.03 8.59 1
prop DECO_Fir_Tree_Giant 31.49 23.64 15.69 3
prop DECO_Fir_Tree_Giant -9.28 -5.97 8.08 3
prop DECO_Fir_Tree_Giant 24.38 40.99 11.93 0
prop DECO_Fir_Tree_Giant 29.63 14.16 12.28 3
prop DECO_Fir_Tree_Giant 14.69 -4.26 6.98 3
prop DECO_Fir_Tree_Giant 11.99 44.26 12.06 3
prop DECO_Fir_Tree_Giant 14.82 2.61 11.99 0
prop DECO_Fir_Tree_Giant 28.57 37.27 12.18 0
prop DECO_Fir_Tree_Giant 18.50 42.69 11.37 1
prop DECO_Fir_Tree_Giant -11.84 -3.68 8.71 0
prop DECO_Fir_Tree_Giant 12.59 -8.70 9.20 0
prop DECO_Fir_Tree_Giant -2.35 -7.40 9.64 1
prop DECO_Fir_Tree_Giant 20.35 3.42 8.56 1
prop Hill_01_Large 44.49 15.84 8.51 0
prop Hill_01_Large 42.75 25.48 10.04 2
prop Hill_01_Large 41.28 30.54 6.54 2
prop Hill_01_Large 39.99 39.05 5.69 1
prop Hill_01_Large 34.30 45.79 4.23 1
prop Hill_01_Large 29.30 48.90 8.82 0
prop Hill_01_Large 21.89 51.35 11.71 3
prop Hill_01_Large 16.10 52.98 8.46 0
prop Hill_01_Large 9.00 54.66 11.37 2
prop Hill_01_Large 4.13 52.81 5.16 2
prop Hill_01_Large -1.86 49.70 11.31 3
prop Hill_01_Large -9.26 44.11 11.22 3
prop Hill_01_Large -14.52 39.31 10.69 2
prop Hill_01_Large -16.50 33.44 9.47 3
prop Hill_01_Large -20.24 24.00 8.54 2
prop Hill_01_Large -18.46 18.27 5.67 0
prop Hill_01_Large -18.32 7.65 9.74 2
prop Hill_01_Large -16.74 1.90 11.43 3
prop Hill_01_Large -15.95 -3.30 6.85 2
prop Hill_01_Large -10.30 -10.86 7.02 2
prop Hill_01_Large -4.92 -12.87 9.63 0
prop Hill_01_Large 3.35 -18.19 5.89 2
prop Hill_01_Large 9.69 -19.61 10.02 1
prop Hill_01_Large 17.07 -20.92 4.79 2
prop Hill_01_Large 22.50 -17.01 7.56 2
prop Hill_01_Large 28.77 -15.02 7.11 2
prop Hill_01_Large 34.67 -11.06 8.57 2
prop Hill_01_Large 38.68 -3.56 8.46 2
prop Hill_01_Large 41.70 3.36 10.36 1
prop Hill_01_Large 42.55 8.46 8.05 2
prop Hill_01_Small 41.46 15.90 9.66 0
prop Hill_01_Small 40.72 26.29 6.60 2
prop Hill_01_Small 35.43 38.14 3.58 0
prop Hill_01_Small 31.91 40.59 9.19 3
prop Hill_01_Small 24.71 44.92 9.18 1
prop Hill_01_Small 14.72 49.57 5.06 2
prop Hill_01_Small 6.37 51.14 8.98 2
prop Hill_01_Small -0.88 47.45 4.06 0
prop Hill_01_Small -11.26 36.13 5.33 3
prop Hill_01_Small -14.62 31.30 6.15 2
prop Hill_01_Small -15.14 23.33 5.67 2
prop Hill_01_Small -13.22 10.28 9.44 0
prop Hill_01_Small -14.85 3.42 5.65 3
prop Hill_01_Small -9.89 -5.01 3.44 3
prop Hill_01_Small -1.13 -12.94 4.01 3
prop Hill_01_Small 7.00 -13.32 4.87 0
prop Hill_01_Small 14.67 -15.66 4.03 3
prop Hill_01_Small 23.22 -16.25 7.14 2
prop Hill_01_Small 30.64 -9.23 7.72 0
prop Hill_01_Small 35.02 -2.66 7.70 3
prop Hill_01_Small 41.79 8.17 8.44 2
woods 11 0 0 0
)PLAN",
// Door 2
R"PLAN(
level 602 like 103 time 660 face 0 name Snowball Yard
open
lamps 0.06
fences 0.3
base snow
look clearing
floor -1 -1 3 3 10 d8
floor -1 2 3 11 10.4 d8
base snow
floor -1 14 3 3 12.2 d10
foe Snowman_Standing 0 15.4 12.2 s
a 0 1  0 2.6  -1 4  1 6  -1 8  1 10  0 12
b -1 1  1 12
row c -1 15 12.2  1 15 12.2 2
sign e 1.4 12.4 10.4
prop Snow_Fort -0.5 4.4 10.4 0
prop Snow_Fort 0.5 6.8 10.4 0
prop Snow_Fort -0.5 9.2 10.4 0
look bare
hop snow d8 3.4 11.4 11
hop snow d8 5.4 12.2 11.6
look yard
floor 7 10 10 9 12 d9
save 7.2 12
b 3.4 11.4
a 5.4 12.2
floor 14 19 3 2 14.2 d11
floor 17 11 2 3 14.2 d11
foe Snowman_Standing 15 19.4 14.2 s
foe Snowman_Standing 17.6 12 14.2 w
walk Hedgehog 10 16.6 12  13.4 16.6 12
walk Hedgehog 13.6 11.4 12  13.6 14.6 12
a 8.6 10.6  10.6 10.6  12.4 13  10 14  8 17.6  12 17.8  15.6 17.6  15.8 14.6
b 7 18  16 10  14 20  18 13
c 16 20
row a 9.4 12.4 12  12 12.4 12 2
prop Snow_Fort 10.4 12.2 12 1
prop Snow_Fort 10.4 15.2 12 1
prop Snow_Fort 12.6 15.6 12 0
prop Snow_Fort 14.6 12.6 12 1
prop Snow_Fort 12.4 10.4 12 1
prop Snow_Fort 8.8 16.2 12 1
look clearing
floor 10 20 2 2 12.8 d10
save 11 26.6
sign n 9.6 21.2 12.8
floor 10 23 2 3 13.8 d11
floor 10 26 2 3 14.8 d12
floor 12 27 3 2 15.8 d13
floor 15 27 3 2 16.8 d14
floor 16 24 2 3 17.8 d15
floor 16 21.99 2 2 18.8 d16
foe Snowman_Standing 10.5 29.6 17 s
base snow
hop snow d14 10.5 29.6 17
sign e 9.6 28 14.8
sign s 17.4 28.4 16.8
walk Hedgehog 13 27.5 15.8  14.4 27.5 15.8
row a 10.5 23.4 13.8  10.5 25.4 13.8 2
row a 10.5 26.4 14.8  10.5 28 14.8 2
row a 12.6 27.5 15.8  14.4 27.5 15.8 2
row a 15.6 27.5 16.8  17 27.5 16.8 2
row a 16.5 24.6 17.8  16.5 22.8 18.8 3
b 11 23  12 28  17 26
floor 12 22 3 4 20.6 d18
c 12 25
b 14 25  12 22
sign w 12.4 21.8 20.6
sign w 16.2 22.8 18.8
save 7.4 24.4
prop Snow_Fort 11 24.8 13.8 0
prop Snow_Fort 12.2 27.5 15.8 1
prop Snow_Fort 16.4 25.6 17.8 0
look bare
hop snow d14 9.6 23.6 19
hop snow d13 7.4 24.4 17.6
hop snow d12 4.9 25.4 16
a 9.6 23.6  7.4 24.4  4.9 25.4
look yard
floor -6 23 9 10 15 d11
save 2 25.4
floor -8 27 2 3 17.2 d13
floor -3 33 3 2 17.2 d13
floor 3 30 2 3 17.2 d13
foe Snowman_Standing -7.4 28 17.2 e
foe Snowman_Standing -2 33.4 17.2 s
foe Snowman_Standing 3.6 31 17.2 w
walk Yeti_Little -4.6 25 15  -1 25 15
walk Hedgehog -4.6 30.6 15  -1.6 30.6 15
a -5 24  -2 23.6  0 24  1 28  -1 27  -4 27.4  -5 31.6  0 31.6
b 2 32  -6 32  -8 29  4 32
c -6 23  -1 34
sign w -5.4 22.8 15
prop Snow_Fort -0.4 26.6 15 1
prop Snow_Fort -3 26.8 15 0
prop Snow_Fort -3.4 29.4 15 1
prop Snow_Fort -0.2 29.6 15 0
prop Snow_Fort 1.4 28.4 15 0
look clearing
base snow
floor -8 23 2 2 15.6 d12
save -7.4 23.5
look bare
hop snow d13 -9.8 22 16.8
hop snow d13 -11.2 19.4 17.8
look clearing
floor -14 13 6 5 18.8 d15
save -11 16.6
foe Snowman_Standing -13.4 9.4 20.6 n
foe Snowman_Standing -9.6 4.4 22.4 n
walk Hedgehog -13 14 18.8  -9.8 14 18.8
floor -14 8 6 4 20.6 d17
floor -14 3 6 4 22.4 d18
walk Yeti_Little -12.6 10.6 20.6  -9.6 10.6 20.6
exit -12.6 4 23.4
look bare
a -13.6 16  -9.4 15.6  -11.4 10.6  -10.4 5.4  -9.6 9  -13.6 11  -9.6 6
b -14 13  -14 8  -14 6
a -8 24  -9.8 22  -11.2 19.4
c -9.4 3.2
life -13.6 13.6
prop Snow_Fort -11.8 14.4 18.8 0
prop Snow_Fort -10.2 9.8 20.6 0
prop Snow_Fort -12.2 9.4 20.6 0
prop Snow_Fort -11.4 5.2 22.4 0
prop Candy_Cane_Big -7.60 24.60 15.60 1
prop Candy_Cane_Big -7.60 22.40 15.60 3
dash
hop snowS 14.8 6.8 12.6
life 14.8 6.8
endside
side
hop snowS 3.2 6.2 11.6
c 3.2 6.2
endside
fill
prop House_Deco_03 -16.46 -4.10 16.06 2
prop House_Deco_04 7.15 -0.71 5.28 2
prop House_Deco_04 -6.93 -6.35 6.89 2
prop House_Deco_02 21.85 11.49 7.66 1
prop House_Deco_05 -4.37 -1.71 4.96 1
prop House_Deco_02 10.65 35.27 10.74 2
prop House_Deco_01 6.85 -5.75 4.63 1
prop House_Deco_01 19.43 3.26 8.76 3
prop House_Deco_03 21.41 26.93 11.00 1
prop House_Deco_05 -7.85 36.66 11.98 0
prop House_Deco_01 -5.12 17.37 9.40 2
prop House_Deco_04 15.00 31.67 10.98 1
prop House_Deco_01 -14.79 23.62 10.45 3
prop House_Deco_04 16.48 35.61 11.73 3
prop House_Deco_01 -18.19 17.67 14.60 2
prop House_Deco_02 3.87 37.24 10.46 1
prop DECO_Fir_Tree_Big -17.82 0.32 19.92 2
prop DECO_Fir_Tree_Big -20.15 10.07 19.82 0
prop DECO_Fir_Tree_Big -12.55 0.50 21.36 3
prop DECO_Fir_Tree_Big -0.56 -6.33 9.00 0
prop DECO_Fir_Tree -4.06 35.94 16.06 0
prop DECO_Fir_Tree 10.06 6.06 10.52 0
prop DECO_Fir_Tree 8.47 32.16 16.26 1
prop DECO_Fir_Tree 18.71 18.97 13.34 0
prop DECO_Fir_Tree 20.11 8.70 11.86 0
prop DECO_Fir_Tree 11.80 32.07 16.46 3
prop DECO_Fir_Tree_Big -12.04 31.43 16.36 3
prop DECO_Fir_Tree_Big 3.07 15.73 11.27 1
prop DECO_Fir_Tree 1.88 35.39 15.55 2
prop DECO_Fir_Tree -12.97 28.51 14.74 2
prop DECO_Fir_Tree_Big 5.58 33.95 14.71 0
prop DECO_Fir_Tree -5.98 0.58 20.76 2
prop DECO_Fir_Tree -3.48 6.07 8.99 3
prop DECO_Fir_Tree -7.80 -3.41 19.68 1
prop DECO_Fir_Tree 5.66 22.40 16.92 3
prop DECO_Fir_Tree 3.17 1.93 7.65 3
prop DECO_Fir_Tree -5.63 8.47 17.68 2
prop DECO_Fir_Tree 18.76 5.89 11.75 2
prop DECO_Fir_Tree -18.72 11.95 19.42 0
prop DECO_Fir_Tree -17.98 4.51 19.91 2
prop DECO_Fir_Tree -16.49 6.93 21.47 3
prop DECO_Fir_Tree 20.75 16.24 12.00 1
prop DECO_Fir_Tree_Big -1.52 38.49 15.39 1
prop DECO_Fir_Tree -16.80 2.71 20.58 2
prop DECO_Fir_Tree_Big -10.09 25.97 14.95 0
prop DECO_Fir_Tree_Big -11.50 -1.51 20.45 1
prop DECO_Fir_Tree 20.80 33.12 14.80 1
prop DECO_Fir_Tree 13.71 34.88 14.93 1
prop DECO_Fir_Tree -4.02 13.56 11.06 3
prop DECO_Fir_Tree 22.20 6.24 13.52 3
prop DECO_Fir_Tree 13.47 4.62 11.58 0
prop DECO_Fir_Tree -14.17 20.77 16.36 3
prop DECO_Fir_Tree -6.44 40.10 14.39 2
prop DECO_Fir_Tree 0.68 40.40 15.72 3
prop DECO_Fir_Tree 14.53 3.10 12.03 1
prop DECO_Fir_Tree -20.24 15.62 17.63 2
prop DECO_Fir_Tree -7.28 20.41 14.73 2
prop DECO_Fir_Tree -3.83 40.65 15.36 0
prop DECO_Fir_Tree -9.53 -2.18 20.37 2
prop DECO_Fir_Tree 24.52 9.75 11.43 0
prop DECO_Fir_Tree_Big -12.27 -3.85 20.87 2
prop DECO_Fir_Tree -9.20 33.77 14.10 2
prop DECO_Fir_Tree -3.15 20.67 12.67 2
prop DECO_Fir_Tree_Big 18.71 16.45 10.30 1
prop DECO_Fir_Tree_Big -19.33 5.81 20.70 0
prop DECO_Fir_Tree 23.51 22.50 16.86 2
prop DECO_Fir_Tree 21.17 18.68 11.88 2
prop DECO_Fir_Tree -11.42 34.61 14.50 2
prop DECO_Fir_Tree 16.54 2.74 10.56 0
prop DECO_Fir_Tree -3.30 -5.75 9.41 3
prop DECO_Fir_Tree -2.22 -7.89 8.34 3
prop DECO_Fir_Tree -5.19 2.73 20.97 1
prop DECO_Fir_Tree 23.73 16.93 13.48 1
prop DECO_Fir_Tree 7.13 37.91 15.38 0
prop DECO_Fir_Tree_Big 7.66 21.43 11.80 0
prop DECO_Fir_Tree 5.93 4.94 9.84 3
prop DECO_Fir_Tree -3.63 0.99 8.44 1
prop DECO_Fir_Tree 2.10 -6.03 9.50 0
prop DECO_Fir_Tree -8.64 0.57 20.61 2
prop DECO_Fir_Tree 22.93 8.86 12.96 1
prop DECO_Fir_Tree -5.99 12.61 16.42 2
prop DECO_Fir_Tree -19.52 7.84 17.66 2
prop DECO_Fir_Tree 22.06 29.57 14.08 1
prop DECO_Fir_Tree_Big -20.51 1.79 21.85 0
prop DECO_Fir_Tree -10.77 24.07 14.60 0
prop DECO_Fir_Tree -0.04 20.14 12.28 1
prop DECO_Fir_Tree 11.61 0.58 10.54 0
prop DECO_Fir_Tree 2.00 20.78 13.30 3
prop DECO_Fir_Tree_Big 19.95 29.56 15.55 0
prop DECO_Fir_Tree -15.93 20.18 17.93 3
prop DECO_Fir_Tree_Big -16.13 9.21 17.92 0
)PLAN",
R"PLAN(
prop DECO_Fir_Tree -16.87 12.90 16.22 1
prop DECO_Fir_Tree 1.85 18.43 10.66 2
prop DECO_Fir_Tree_Big -6.71 5.58 19.99 3
prop DECO_Fir_Tree 7.64 28.90 12.56 1
prop DECO_Fir_Tree 1.54 -4.25 8.17 3
prop DECO_Fir_Tree 21.00 22.33 17.78 3
prop DECO_Fir_Tree_Big -14.39 -1.79 21.60 3
prop DECO_Fir_Tree -5.27 10.40 18.99 2
prop DECO_Fir_Tree_Big 6.15 31.26 15.01 2
prop DECO_Fir_Tree_Big 4.97 19.50 9.18 3
prop DECO_Fir_Tree_Big 18.99 23.80 14.86 2
prop DECO_Fir_Tree -16.17 -0.71 20.14 2
prop DECO_Fir_Tree_Big 15.19 1.09 10.73 1
prop DECO_Fir_Tree 16.84 5.26 11.33 1
prop DECO_Fir_Tree 7.63 6.55 10.79 1
prop DECO_Fir_Tree 8.71 2.61 8.82 0
prop DECO_Fir_Tree -17.95 14.47 17.68 0
prop DECO_Fir_Tree_Big 5.16 8.51 10.25 0
prop DECO_Fir_Tree_Big 18.68 32.32 15.43 3
prop DECO_Fir_Tree 24.77 13.59 11.40 1
prop DECO_Fir_Tree 11.22 7.46 9.70 2
prop DECO_Fir_Tree 20.93 14.28 12.39 2
prop DECO_Fir_Tree 8.95 4.64 9.57 0
prop DECO_Fir_Tree -10.24 29.80 14.66 3
prop DECO_Fir_Tree 4.00 -4.84 8.30 2
prop DECO_Fir_Tree_Big 19.32 18.29 9.60 3
prop DECO_Fir_Tree_Big -1.54 40.20 12.58 3
prop DECO_Fir_Tree_Big -18.24 3.35 18.98 2
prop DECO_Fir_Tree_Big -4.09 38.71 13.92 1
prop DECO_Fir_Tree_Big -17.17 -0.76 20.39 2
prop DECO_Fir_Tree_Big 3.34 -4.08 5.36 2
prop DECO_Fir_Tree_Big 24.68 11.40 12.21 1
prop DECO_Fir_Tree_Big -0.53 -7.22 7.93 0
prop DECO_Fir_Tree_Big -11.10 26.06 14.04 1
prop DECO_Fir_Tree_Big -18.18 7.26 19.25 3
prop DECO_Fir_Tree_Giant -11.10 -7.96 21.12 1
prop DECO_Fir_Tree_Giant 26.52 14.30 11.68 1
prop DECO_Fir_Tree_Giant 24.58 31.79 12.32 1
prop DECO_Fir_Tree_Giant -17.25 26.90 12.99 0
prop DECO_Fir_Tree_Giant 28.20 19.08 16.75 2
prop DECO_Fir_Tree_Giant 11.42 -8.64 6.77 3
prop DECO_Fir_Tree_Giant -17.60 -7.72 21.90 1
prop DECO_Fir_Tree_Giant 1.12 -8.18 8.20 3
prop DECO_Fir_Tree_Giant 18.81 -1.64 11.31 2
prop DECO_Fir_Tree_Giant -20.52 21.94 17.96 0
prop DECO_Fir_Tree_Giant -5.94 -10.63 7.58 0
prop DECO_Fir_Tree_Giant -9.45 41.47 15.10 2
prop DECO_Fir_Tree_Giant 22.32 5.17 12.42 1
prop DECO_Fir_Tree_Giant 29.25 5.32 11.83 0
prop DECO_Fir_Tree_Giant 14.51 41.23 13.57 0
prop DECO_Fir_Tree_Giant 13.54 37.36 13.54 2
prop DECO_Fir_Tree_Giant 24.94 27.22 12.37 1
prop DECO_Fir_Tree_Giant -20.78 14.95 15.28 3
prop DECO_Fir_Tree_Giant -20.67 -2.49 20.72 3
prop DECO_Fir_Tree_Giant 25.66 22.29 16.13 2
prop DECO_Fir_Tree_Giant 22.15 18.37 11.71 1
prop DECO_Fir_Tree_Giant 20.91 34.30 16.47 3
prop DECO_Fir_Tree_Giant -9.46 -3.37 19.32 0
prop DECO_Fir_Tree_Giant 8.46 4.44 8.31 2
prop DECO_Fir_Tree_Giant 9.95 -3.75 6.62 3
prop DECO_Fir_Tree_Giant 6.41 41.09 15.41 2
prop DECO_Fir_Tree_Giant 29.52 26.33 14.07 0
prop DECO_Fir_Tree_Giant -3.37 -7.87 7.61 2
prop DECO_Fir_Tree_Giant 27.23 35.07 12.65 0
prop DECO_Fir_Tree_Giant -17.15 37.06 15.66 3
prop DECO_Fir_Tree_Giant 4.61 -7.62 9.77 1
prop DECO_Fir_Tree_Giant -3.29 40.40 15.79 3
prop DECO_Fir_Tree_Giant 29.02 8.79 13.23 3
prop DECO_Fir_Tree_Giant -19.60 33.82 16.17 0
prop DECO_Fir_Tree_Giant 15.98 0.65 8.55 3
prop DECO_Fir_Tree_Giant 2.77 40.35 14.20 1
prop DECO_Fir_Tree_Giant -21.13 27.29 11.80 2
prop DECO_Fir_Tree_Giant -14.61 31.28 14.99 0
prop DECO_Fir_Tree_Giant -20.40 9.36 16.61 2
prop DECO_Fir_Tree_Giant 25.36 3.11 9.45 1
prop DECO_Fir_Tree_Giant -21.17 1.69 21.39 3
prop DECO_Fir_Tree_Giant 19.05 39.43 16.49 3
prop Hill_01_Large 39.40 14.96 7.50 3
prop Hill_01_Large 36.82 22.34 7.07 0
prop Hill_01_Large 34.38 26.71 4.08 3
prop Hill_01_Large 31.63 33.07 7.15 3
prop Hill_01_Large 25.83 41.97 4.54 2
prop Hill_01_Large 24.56 42.70 5.35 0
prop Hill_01_Large 17.30 48.61 7.12 1
prop Hill_01_Large 11.59 50.01 8.47 2
prop Hill_01_Large 3.70 51.34 9.94 0
prop Hill_01_Large -3.52 47.67 9.18 0
prop Hill_01_Large -8.54 48.51 7.26 2
prop Hill_01_Large -14.31 45.32 5.97 2
prop Hill_01_Large -21.16 38.95 11.36 2
prop Hill_01_Large -23.32 34.79 8.43 1
prop Hill_01_Large -26.55 28.72 11.12 2
prop Hill_01_Large -30.39 22.63 11.93 3
prop Hill_01_Large -28.67 14.51 4.38 1
prop Hill_01_Large -30.98 6.82 7.57 0
prop Hill_01_Large -26.24 3.38 6.46 2
prop Hill_01_Large -24.11 -3.08 6.57 0
prop Hill_01_Large -21.36 -9.75 6.51 3
prop Hill_01_Large -14.32 -13.86 9.47 0
prop Hill_01_Large -10.06 -16.56 4.51 0
prop Hill_01_Large -1.02 -20.87 9.72 0
prop Hill_01_Large 5.11 -19.42 9.85 2
prop Hill_01_Large 9.69 -17.95 5.76 0
prop Hill_01_Large 18.43 -16.64 9.61 2
prop Hill_01_Large 22.28 -15.57 4.64 0
prop Hill_01_Large 26.66 -10.11 7.22 3
prop Hill_01_Large 30.96 -5.31 7.55 3
prop Hill_01_Large 33.42 0.87 10.37 2
prop Hill_01_Large 36.86 7.02 9.79 3
prop Hill_01_Small 35.41 13.44 9.29 3
prop Hill_01_Small 34.18 24.29 8.16 2
prop Hill_01_Small 28.39 30.76 4.10 2
prop Hill_01_Small 25.20 36.08 3.80 2
prop Hill_01_Small 17.10 44.99 8.01 2
prop Hill_01_Small 7.94 45.27 7.79 1
prop Hill_01_Small 0.62 48.22 5.04 3
prop Hill_01_Small -7.16 44.05 8.23 3
prop Hill_01_Small -15.03 39.15 6.70 0
prop Hill_01_Small -22.96 29.78 3.63 3
prop Hill_01_Small -24.45 21.82 7.73 0
prop Hill_01_Small -23.97 14.49 6.39 1
prop Hill_01_Small -26.06 5.94 9.80 0
prop Hill_01_Small -20.84 -1.78 7.33 3
prop Hill_01_Small -16.90 -9.75 8.21 2
prop Hill_01_Small -10.27 -12.26 6.73 2
prop Hill_01_Small 1.70 -17.53 3.03 3
prop Hill_01_Small 6.83 -18.03 5.86 0
prop Hill_01_Small 18.85 -11.83 3.19 3
prop Hill_01_Small 25.28 -6.94 8.32 2
prop Hill_01_Small 29.79 -1.09 4.49 0
prop Hill_01_Small 34.73 7.42 4.63 2
woods 12 0 0 0
)PLAN",
// Door 3
R"PLAN(
level 603 like 104 time 660 face 0 name Rooftop Run
open
lamps 0.12
fences 0.25
base stone
look yard
floor -1 -1 3 3 17 d12
a -1 1  1 1  0 1.2
b 1 -1
look bare
roof house 0 3.4 17.6 1
a 0 3.4
roof house 0.7 5.75 18.4 0
a 0.7 5.75
roof house -0.2 8.1 19.2 1
b -0.2 8.1
roof house 0.6 10.5 18.8 0
a 0.6 10.5
line Raven_Elevator -2.6 7.4 21.6  3 7.4 21.6
look yard
floor 0 13 3 2 18 d13
save 1 13.6
sign e 2.4 13.4 18
look bare
plat 18.6 4.4 13.4 3 e
hop pillar d13 8 14 19.4
hop pillar d13 10 13.2 20.2
hop pillar d13 12 13.8 20.8
a 0 14  4.4 13.4  6 13.4  8 14  10 13.2  12 13.8
b 5.2 13.4
look yard
floor 14 11 8 8 19 d14
save 14.4 13.6
walk Wintertroll 16.4 13 19  19.6 13 19
walk Hedgehog 19.6 16.6 19  16.4 16.6 19
walk Hedgehog 17.8 15 19  20.4 15 19
a 15 11.6  18 11.4  21 12  20.8 14  21 17  18 17.8  16 18  15 16
b 14 18  21 11  18 15
c 21 18
sign n 17.6 18.4 19
floor 17 19 2 2 19.8 d14
prop Gift_Deco_Red 17.60 14.00 22.90 1
prop Sleigh 15.60 17.20 19.00 0
prop Candle 14.00 11.00 19.00 1
prop Candle 21.30 18.30 19.00 1
save 17.5 20
look bare
roof house 17.3 22.2 20.6 1
a 17.3 22.2
roof house 17.9 24.5 21.5 0
a 17.9 24.5
roof house 17.2 26.85 22.4 1
b 17.2 26.85
line Raven_Elevator 14.8 26.2 25  20.4 26.2 25
look yard
floor 16 29 4 3 23 d17
save 17.4 29.4
sign w 16 30.2 23
a 19 29  16 31
b 19 31
c 18 31.2
look bare
roof house 13.8 30.3 22.8 0
a 13.8 30.3
roof house 11.5 30.9 22.18 1
a 11.5 30.9
roof house 9.2 30.3 21.56 0
a 9.2 30.3
roof house 6.9 30.9 20.94 1
b 6.9 30.9
roof house 4.6 30.3 20.32 0
a 4.6 30.3
roof house 2.3 30.9 19.7 1
a 2.3 30.9
roof house 0.0 30.3 19.08 0
a 0.0 30.3
roof house -2.3 30.9 18.46 1
b -2.3 30.9
save 4.6 30.3
line Raven_Elevator 8 27.6 24.8  8 33 24.8
line Raven_Elevator 1.2 33 22.6  1.2 27.6 22.6
dash
hop snowS 11.2 26.4 24.4  7.2 26 23.6
life 7.2 26
endside
look yard
floor -7 29 3 5 17.6 d13
save -5.4 30.4
sign n -6.4 33 17.6
walk Hedgehog -7 33.2 17.6  -5.2 33.2 17.6
a -7 29  -5 33
b -7 33
look bare
roof house -6.3 35.3 18.4 0
a -6.3 35.3
roof house -7 37.7 19.2 1
a -7 37.7
look yard
floor -9 40 5 4 19.6 d15
save -7 40.2
sign e -5 41.4 19.6
walk Wintertroll -8 42.4 19.6  -5.6 42.4 19.6
a -9 41  -8 43  -5 43
b -9 43
garland 19.6 -4 41.4 0 41.4
row a -3.4 41.4 19.6  -.6 41.4 19.6 3
floor 1 40 4 3 19.6 d15
save 1.6 41
sign n 3.4 42.3 19.6
a 4 40
b 2 42
line Raven_Elevator -2 38.6 22.4  -2 44.2 22.4
look bare
hop snowS 3.97 44.15 20.80
a 3.97 44.15
hop snowS 3.57 45.79 21.95
b 3.57 45.79
hop snowS 4.36 47.27 23.10
a 4.36 47.27
hop snowS 5.94 47.85 24.25
a 5.94 47.85
hop snow 7.67 47.40 25.40
a 7.67 47.40
save 7.67 47.40
hop snowS 8.24 45.70 26.55
b 8.24 45.70
hop snowS 7.78 44.09 27.70
a 7.78 44.09
hop snowS 6.35 43.19 28.85
a 6.35 43.19
hop snowS 4.69 43.49 30.00
a 4.69 43.49
line Raven_Elevator 2.3000000000000003 48.9 27  9.3 48.9 27
roof tower 5.9 45.5 31.6 0
exit 5.9 45.5 32.6
side
hop snowS 10.6 17 19.8
c 10.6 17
endside
side
hop snowS -2.8 11.6 19
b -2.8 11.6
endside
side
hop snowS 14.2 26.6 22.4
c 14.2 26.6
endside
fill
prop House_Deco_02 -16.39 43.76 12.30 1
prop House_Deco_02 21.48 21.01 9.80 1
prop House_Deco_01 12.20 45.69 17.93 0
prop House_Deco_03 -15.03 40.14 9.48 3
prop House_Deco_04 10.36 48.97 17.46 3
prop House_Deco_03 -0.19 -6.74 8.53 3
prop House_Deco_02 9.41 24.65 16.36 2
prop House_Deco_05 14.37 49.52 15.12 1
prop House_Deco_05 -12.21 32.30 8.44 2
prop House_Deco_04 -3.89 -5.00 6.73 0
prop House_Deco_05 2.65 17.16 11.41 0
prop House_Deco_01 -4.16 5.86 13.02 0
prop House_Deco_04 -12.03 24.74 6.86 2
prop House_Deco_05 24.25 14.80 10.70 3
prop House_Deco_02 26.27 22.94 10.84 2
prop House_Deco_03 3.12 7.27 10.89 0
prop House_Deco_02 -2.52 14.72 9.05 0
prop House_Deco_03 -0.77 48.79 12.91 3
prop House_Deco_03 -5.45 19.75 9.04 1
prop House_Deco_02 9.19 37.32 12.05 2
prop House_Deco_01 -6.02 2.81 8.82 0
prop House_Deco_02 14.05 5.14 8.95 0
prop House_Deco_02 -6.65 -1.38 8.35 2
prop House_Deco_01 -8.56 8.55 8.96 2
prop House_Deco_04 -3.64 26.80 11.42 1
prop House_Deco_05 17.66 38.12 12.18 2
prop House_Deco_04 6.57 3.50 6.58 0
prop House_Deco_05 13.49 24.07 14.33 0
prop House_Deco_02 -7.92 24.68 7.52 1
prop House_Deco_01 7.25 17.65 11.44 0
prop House_Deco_04 -15.48 35.90 11.02 2
prop House_Deco_01 28.45 18.01 12.36 3
prop House_Deco_02 10.14 41.60 18.60 0
prop House_Deco_03 -11.42 44.17 10.23 2
prop House_Deco_03 3.38 36.29 12.67 1
prop House_Deco_02 19.99 3.64 10.15 2
prop House_Deco_02 -5.31 47.08 9.72 1
prop House_Deco_03 11.61 33.53 16.00 1
prop House_Deco_02 -1.60 18.48 9.57 3
prop House_Deco_03 0.98 25.29 12.48 0
prop House_Deco_03 20.08 7.73 9.23 0
prop House_Deco_03 12.71 37.00 15.43 3
prop House_Deco_03 -11.34 49.71 12.89 3
prop House_Deco_01 4.05 10.68 11.72 0
prop House_Deco_02 -8.30 17.25 9.28 1
prop House_Deco_03 -2.76 22.36 8.95 3
prop House_Deco_01 4.49 -3.41 6.38 2
prop House_Deco_05 -1.19 34.69 12.06 0
prop House_Deco_03 24.37 36.34 15.17 3
prop House_Deco_04 -9.19 36.40 10.17 3
prop House_Deco_04 -14.40 29.57 11.36 2
prop House_Deco_04 26.39 7.07 12.45 1
prop House_Deco_04 20.97 33.88 16.46 2
prop House_Deco_02 -2.13 38.22 12.57 3
prop House_Deco_04 2.26 50.73 12.58 3
prop House_Deco_04 24.79 18.96 11.97 2
prop House_Deco_03 4.31 24.13 14.89 2
prop House_Deco_01 8.39 8.61 13.36 3
prop House_Deco_05 -10.27 28.82 9.98 2
prop House_Deco_05 -7.20 12.37 10.08 3
prop House_Deco_02 5.55 53.10 15.89 3
prop House_Deco_01 -3.30 9.08 9.80 0
prop House_Deco_01 23.67 3.72 11.04 0
prop House_Deco_04 22.44 24.96 14.08 1
prop House_Deco_04 28.36 12.80 8.02 1
prop House_Deco_04 25.49 32.02 12.38 2
prop House_Deco_05 8.39 -1.61 9.06 2
prop House_Deco_02 16.37 8.17 11.90 1
prop House_Deco_01 -13.87 47.19 10.82 3
prop House_Deco_05 -0.01 44.81 12.21 1
prop Smoke -16.39 43.76 18.60 3
prop Smoke -15.03 40.14 18.60 3
prop Smoke 9.41 24.65 23.40 3
prop Smoke -3.89 -5.00 16.00 2
prop Smoke -12.03 24.74 16.60 2
prop Smoke 3.12 7.27 17.40 0
prop Smoke -5.45 19.75 17.00 2
prop Smoke 14.05 5.14 18.00 3
prop Smoke -3.64 26.80 16.60 3
prop Smoke 13.49 24.07 21.40 3
prop Smoke -15.48 35.90 18.60 0
prop Smoke -11.42 44.17 18.60 3
prop Smoke -5.31 47.08 18.60 0
prop Smoke 0.98 25.29 18.08 2
prop Smoke -11.34 49.71 18.60 1
prop Smoke -2.76 22.36 16.60 1
prop Smoke 24.37 36.34 22.00 0
prop Smoke 26.39 7.07 18.00 1
prop Smoke 2.26 50.73 22.10 1
prop Smoke 8.39 8.61 19.20 2
prop Smoke 5.55 53.10 23.25 2
prop Smoke 22.44 24.96 20.50 0
prop Smoke 8.39 -1.61 16.00 2
prop Smoke -0.01 44.81 18.60 0
prop DECO_Fir_Tree 20.62 36.17 13.46 0
prop DECO_Fir_Tree 2.82 2.94 13.25 0
prop DECO_Fir_Tree_Big 4.28 33.56 12.00 3
prop DECO_Fir_Tree_Big 8.35 39.36 11.56 1
prop DECO_Fir_Tree_Big 4.37 26.96 12.72 3
prop DECO_Fir_Tree_Big 25.12 28.07 12.90 0
prop DECO_Fir_Tree 1.47 19.98 12.49 0
prop DECO_Fir_Tree_Big 14.38 21.51 13.01 3
prop DECO_Fir_Tree 14.21 41.38 13.12 0
prop DECO_Fir_Tree 9.95 21.66 13.35 3
prop DECO_Fir_Tree 23.58 12.44 13.33 1
prop DECO_Fir_Tree_Big 24.38 26.30 11.31 1
prop DECO_Fir_Tree 10.55 39.09 11.27 2
prop DECO_Fir_Tree_Big 12.18 50.64 12.67 3
prop DECO_Fir_Tree -0.26 36.69 12.02 3
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 23.63 30.56 12.71 0
prop DECO_Fir_Tree_Big 12.35 21.36 11.33 3
prop DECO_Fir_Tree_Big -7.05 45.66 11.79 2
prop DECO_Fir_Tree -6.80 10.19 12.31 3
prop DECO_Fir_Tree 24.32 9.80 11.27 2
prop DECO_Fir_Tree 17.00 5.97 11.16 3
prop DECO_Fir_Tree -3.82 1.65 11.22 0
prop DECO_Fir_Tree 6.38 0.58 11.84 2
prop DECO_Fir_Tree -13.42 27.25 11.55 0
prop DECO_Fir_Tree 5.86 5.86 12.70 2
prop DECO_Fir_Tree_Big 5.05 -5.64 11.58 2
prop DECO_Fir_Tree_Big 11.68 7.46 12.04 3
prop DECO_Fir_Tree 2.47 -5.14 12.04 2
prop DECO_Fir_Tree -4.92 23.96 12.50 2
prop DECO_Fir_Tree_Big 3.90 19.92 11.21 2
prop DECO_Fir_Tree_Big 6.26 34.94 11.37 1
prop DECO_Fir_Tree -13.12 41.51 11.17 3
prop DECO_Fir_Tree_Big 6.95 20.60 13.19 3
prop DECO_Fir_Tree 14.80 44.14 13.49 2
prop DECO_Fir_Tree -10.49 46.55 13.08 1
prop DECO_Fir_Tree -2.19 46.78 11.95 0
prop DECO_Fir_Tree_Big -10.25 34.11 13.21 3
prop DECO_Fir_Tree -3.77 -1.04 11.62 1
prop DECO_Fir_Tree_Big -3.18 3.79 12.38 1
prop DECO_Fir_Tree 26.91 14.69 11.80 3
prop DECO_Fir_Tree_Giant 9.11 56.85 13.63 2
prop DECO_Fir_Tree_Giant 24.98 29.38 10.82 3
prop DECO_Fir_Tree_Giant 18.26 5.59 13.25 1
prop DECO_Fir_Tree_Giant -17.76 29.35 12.55 3
prop DECO_Fir_Tree_Giant -6.33 -7.99 9.23 1
prop DECO_Fir_Tree_Giant -12.51 52.33 11.86 0
prop DECO_Fir_Tree_Giant 14.85 -1.58 11.10 3
prop DECO_Fir_Tree_Giant -1.14 -11.86 11.80 1
prop DECO_Fir_Tree_Giant 9.94 1.99 11.07 1
prop DECO_Fir_Tree_Giant 29.55 22.21 10.39 3
prop DECO_Fir_Tree_Giant -12.97 -5.07 9.95 2
prop DECO_Fir_Tree_Giant 3.00 -10.30 13.88 1
prop DECO_Fir_Tree_Giant -10.08 5.48 12.82 2
prop DECO_Fir_Tree_Giant 12.75 54.29 9.76 2
prop DECO_Fir_Tree_Giant -16.17 47.20 10.95 3
prop DECO_Fir_Tree_Giant -6.97 -4.32 9.46 1
prop DECO_Fir_Tree_Giant -13.81 3.11 11.89 0
prop DECO_Fir_Tree_Giant 26.92 25.46 11.62 2
prop DECO_Fir_Tree_Giant -10.15 -0.92 11.78 3
prop DECO_Fir_Tree_Giant -12.33 12.63 11.21 0
prop DECO_Fir_Tree_Giant 2.89 -6.08 9.21 3
prop DECO_Fir_Tree_Giant 21.71 39.23 11.95 0
prop DECO_Fir_Tree_Giant -10.10 55.70 9.09 0
prop DECO_Fir_Tree_Giant 18.26 -1.78 11.70 0
prop DECO_Fir_Tree_Giant 2.17 23.29 9.06 2
prop DECO_Fir_Tree_Giant 24.41 -0.37 10.06 2
prop DECO_Fir_Tree_Giant 28.60 5.25 13.89 2
prop DECO_Fir_Tree_Giant -16.76 23.82 13.01 2
prop DECO_Fir_Tree_Giant 30.59 31.18 10.55 1
prop DECO_Fir_Tree_Giant 16.66 53.69 13.22 0
prop DECO_Fir_Tree_Giant 15.94 2.64 10.71 0
prop DECO_Fir_Tree_Giant 19.04 47.36 12.54 0
prop DECO_Fir_Tree_Giant 14.88 45.01 10.19 1
prop DECO_Fir_Tree_Giant -12.95 18.02 11.16 0
prop DECO_Fir_Tree_Giant 28.57 9.22 11.23 2
prop DECO_Fir_Tree_Giant 8.46 -6.74 12.69 2
prop Hill_01_Large 42.26 21.51 8.77 2
prop Hill_01_Large 40.39 31.10 7.79 3
prop Hill_01_Large 38.05 38.97 6.09 3
prop Hill_01_Large 34.24 47.61 9.66 3
prop Hill_01_Large 30.74 50.97 13.93 3
prop Hill_01_Large 27.20 57.70 8.09 1
prop Hill_01_Large 19.15 61.79 13.49 3
prop Hill_01_Large 12.10 61.91 8.53 1
prop Hill_01_Large 6.58 66.78 12.27 2
prop Hill_01_Large -1.22 62.05 12.82 2
prop Hill_01_Large -5.38 60.85 13.69 2
prop Hill_01_Large -12.81 55.88 8.47 0
prop Hill_01_Large -17.24 53.52 13.49 3
prop Hill_01_Large -21.90 46.84 7.32 1
prop Hill_01_Large -24.93 38.97 8.97 1
prop Hill_01_Large -26.67 30.34 7.65 0
prop Hill_01_Large -29.20 24.64 8.91 2
prop Hill_01_Large -26.00 12.40 11.61 2
prop Hill_01_Large -25.32 6.25 7.16 2
prop Hill_01_Large -23.22 1.02 14.52 0
prop Hill_01_Large -17.44 -6.90 10.94 1
prop Hill_01_Large -13.08 -15.18 13.76 3
prop Hill_01_Large -7.75 -16.66 12.39 3
prop Hill_01_Large -1.08 -17.61 11.25 0
prop Hill_01_Large 6.43 -20.28 13.02 1
prop Hill_01_Large 13.94 -18.43 10.26 2
prop Hill_01_Large 18.56 -15.32 11.15 3
prop Hill_01_Large 23.96 -12.87 10.18 3
prop Hill_01_Large 31.46 -5.33 11.12 0
prop Hill_01_Large 33.62 -3.31 13.98 3
prop Hill_01_Large 38.97 4.45 11.35 2
prop Hill_01_Large 38.87 16.07 13.14 0
prop Hill_01_Small 38.30 20.50 6.26 3
prop Hill_01_Small 33.49 35.13 9.48 2
prop Hill_01_Small 31.52 42.09 11.49 3
prop Hill_01_Small 28.53 49.01 10.52 3
prop Hill_01_Small 20.19 55.58 5.79 3
prop Hill_01_Small 12.30 57.51 9.90 2
prop Hill_01_Small 1.60 57.47 5.64 3
prop Hill_01_Small -8.15 58.84 9.92 3
prop Hill_01_Small -14.35 50.24 7.84 1
prop Hill_01_Small -19.86 43.30 9.54 3
prop Hill_01_Small -23.88 33.39 5.64 2
prop Hill_01_Small -26.08 24.55 7.74 0
prop Hill_01_Small -23.52 12.03 8.12 1
prop Hill_01_Small -18.07 3.71 6.80 0
prop Hill_01_Small -11.32 -9.57 10.55 1
prop Hill_01_Small -7.15 -11.71 9.98 2
prop Hill_01_Small 2.92 -15.20 5.89 3
prop Hill_01_Small 8.91 -14.17 10.96 2
prop Hill_01_Small 20.45 -11.35 6.18 0
prop Hill_01_Small 25.87 -8.75 10.24 2
prop Hill_01_Small 32.31 4.97 12.86 0
prop Hill_01_Small 34.47 8.90 7.56 3
woods 13 0 0 0
)PLAN",
// Door 4
R"PLAN(
level 604 like 104 time 660 face 0 name Skating Pond
open
lamps 0.06
fences 0.2
base snow
look clearing
floor -1 -2 3 3 11 d7
a -1 0  1 0
b 0 -2
look bare
floor -3 2 8 1 9.8 d5 ice
floor -3 3 8 1 9.8 d5 ice
floor -5 4 10 1 9.8 d5 ice
floor -5 5 8 1 9.8 d5 ice
floor 4 5 3 1 9.8 d5 ice
floor -5 6 2 1 9.8 d5 ice
floor -2 6 9 1 9.8 d5 ice
floor -5 7 2 1 9.8 d5 ice
floor -2 7 9 1 9.8 d5 ice
floor -5 8 4 1 9.8 d5 ice
floor 2 8 5 1 9.8 d5 ice
floor -5 9 4 1 9.8 d5 ice
floor 2 9 5 1 9.8 d5 ice
floor -5 10 4 1 9.8 d5 ice
floor 2 10 1 1 9.8 d5 ice
floor 4 10 3 1 9.8 d5 ice
floor -5 11 8 1 9.8 d5 ice
floor 4 11 3 1 9.8 d5 ice
floor -3 12 10 1 9.8 d5 ice
floor -3 13 1 1 9.8 d5 ice
floor 0 13 5 1 9.8 d5 ice
floor -3 14 8 1 9.8 d5 ice
floor 0 1 1 1 10.4 d6
clear 0 9
prop Fir_Tier_Big 0.00 9.00 12.51 0
prop Fir_Tier_Small 0.00 9.00 15.96 1
prop Fir_Tier_Top 0.00 9.00 18.49 2
prop Fir_Light 1.40 9.00 10.20 0
prop Fir_Light -0.53 10.21 10.73 0
prop Fir_Light -1.12 8.48 11.25 0
prop Fir_Light 0.38 7.92 11.78 0
prop Fir_Light 1.05 9.17 12.30 0
prop Fir_Light 0.06 9.98 12.83 0
prop Fir_Light -0.84 9.29 13.35 0
prop Fir_Light -0.61 8.16 13.88 0
prop Fir_Light 0.56 8.23 14.41 0
prop Fir_Light 0.83 9.24 14.93 0
prop Fir_Light 0.07 9.78 15.46 0
prop Fir_Light -0.62 9.32 15.98 0
prop Fir_Light -0.47 8.61 16.51 0
prop Fir_Light 0.21 8.26 17.03 0
prop Fir_Light 0.68 8.89 17.56 0
prop Fir_Light 0.34 9.50 18.09 0
prop Fir_Light -0.26 9.45 18.61 0
prop Fir_Light -0.43 8.97 19.14 0
prop Fir_Light -0.14 8.68 19.66 0
prop Fir_Light 0.16 8.80 20.19 0
prop Fir_Light 0.17 9.03 20.71 0
prop Fir_Light 0.03 9.10 21.24 0
prop Fir_Bauble_Red 1.33 9.00 10.83 0
prop Fir_Bauble_Gold -0.90 9.83 11.49 0
prop Fir_Bauble_Blue 0.10 7.89 12.14 0
prop Fir_Bauble_Red 0.61 9.80 12.80 0
prop Fir_Bauble_Gold -0.89 8.84 13.46 0
prop Fir_Bauble_Blue 0.86 8.45 14.11 0
prop Fir_Bauble_Red -0.24 9.89 14.77 0
prop Fir_Bauble_Gold -0.37 8.28 15.43 0
prop Fir_Bauble_Blue 0.66 9.24 16.09 0
prop Fir_Bauble_Red -0.55 9.23 16.74 0
prop Fir_Bauble_Gold 0.31 8.33 17.40 0
prop Fir_Bauble_Blue 0.19 9.60 18.06 0
prop Fir_Bauble_Red -0.46 8.74 18.71 0
prop Fir_Bauble_Gold 0.41 8.91 19.37 0
prop Fir_Star 0 9 23.49 2
walk Penguin_Walk_Only -4 5 9.6  -4 10 9.6
walk Penguin_Walk_Only 4 12 9.6  4 7 9.6
walk Penguin_Walk_Only -2 11.8 9.6  2.4 11.8 9.6
a 0 3  -2 4  -4 6  -4 9  -4 11  -2 12  1 12  2 14  4 12.4  4 9  4 7  2 5
b -3 3  6 6  -5 10  0 14
c 6 12
c -2 10
sign e 6.2 9.6 9.8
look bare
floor 8 8 4 2 9 d5 ice
save 8.6 8.6
floor 12 9 4 2 8.2 d5 ice
floor 16 10 2 4 7.4 d5 ice
floor 17 14 2 4 6.6 d5 ice
row a 9 8.5 9  11 8.5 9 2
row a 12.6 9.5 8.2  15 9.5 8.2 3
row a 16.5 11 7.4  16.5 13 7.4 2
row a 17.5 15 6.6  17.5 17 6.6 2
b 13.6 10  17.6 14
sign n 17.4 9.7 7.4
walk Penguin_Walk_Only 17 15.4 6.4  18 15.4 6.4
look clearing
floor 16 19 4 3 7.4 d6
save 17.5 19.8
a 16 21  19 21
look bare
ride Ice_Floe 18 23.6 7.4  18 26.4 7.4
ride Ice_Floe 20.2 28 7.8  17.6 28 7.8
hop iceL 15.4 29.4 8.2
ride Ice_Floe 13 29.4 8.6  10 30.4 8.6
row b 18 24.4 8  18 25.6 8 2
row a 18 23.6 8  18 26.4 8 2
sign w 17.5 26.3 7.6
row a 20 28 8.4  17.4 28 8.4 2
row a 13 29.4 9.2  10 30.4 9.2 2
c 15.4 29.4
look bare
floor -3 25 11 1 8.4 d5 ice
floor -3 26 11 1 8.4 d5 ice
floor -3 27 7 1 8.4 d5 ice
floor 5 27 3 1 8.4 d5 ice
floor -3 28 3 1 8.4 d5 ice
floor 2 28 6 1 8.4 d5 ice
floor -3 29 3 1 8.4 d5 ice
floor 2 29 6 1 8.4 d5 ice
floor -3 30 11 1 8.4 d5 ice
floor -3 31 7 1 8.4 d5 ice
floor 6 31 2 1 8.4 d5 ice
floor -3 32 2 1 8.4 d5 ice
floor 0 32 4 1 8.4 d5 ice
floor 6 32 2 1 8.4 d5 ice
floor -3 33 2 1 8.4 d5 ice
floor 0 33 8 1 8.4 d5 ice
floor -3 34 11 1 8.4 d5 ice
floor -3 35 11 1 8.4 d5 ice
save 7 30.4
foe Penguin 2.6 33.6 8.2 s
foe Penguin -1.6 30.4 8.2 e
foe Penguin 3 26.2 8.2 n
walk Penguin_Walk_Only 5.6 34.4 8.2  1 34.4 8.2
a 6 26  6 29  6 33  3 34.6  3 30  1 26  -2 26  -2 29  -2 34  1 31
b 7 25  7 35  -3 35  2 28
c -3 25
sign w -2.4 30.8 8.4
prop Snow_Fort 3.4 30.4 8.2 1
prop Snow_Fort 1.4 32.4 8.2 0
prop Snow_Fort -.4 27 8.2 1
look clearing
base snow
floor -6 29 2 3 9.4 d7
save -5.4 30
floor -8 30 2 3 10.4 d8
floor -12 29 4 4 11.2 d8
foe Snowman_Standing -11.4 32.4 11.2 e
sign s -11.6 29 11.2
a -5 31  -8 31  -7 32  -10 31
b -9 32
c -12 32
look bare
floor -12 25 2 4 10.4 d5 ice
save -11.5 27.4
floor -14 23 4 2 9.6 d5 ice
floor -15 17 2 6 8.8 d5 ice
row a -11.5 26 10.4  -13 23.6 9.6 2
row a -14.5 21.6 8.8  -14.5 17.4 8.8 3
walk Penguin_Walk_Only -14.9 19.4 8.6  -14 19.4 8.6
ride Ice_Floe -14.4 14.9 9  -14.4 12.4 9
hop iceL -12.6 10.8 9.6
ride Ice_Floe -10.2 9.8 9.8  -10.2 7.8 9.8
sign s -12 10.6 9.6
save -12.8 11
row a -14.4 14.9 9.6  -14.4 12.4 9.6 2
row b -10.2 9.8 10.4  -10.2 7.8 10.4 2
b -12.6 10.8
look clearing
floor -13 2 4 5 10.6 d7
save -11 5.4
foe Campfire -11.6 3.4 10.6 n
exit -12.4 2.4 11.6
a -13 6  -10 4
c -10 2
life -13 4.4
prop Sleigh -10.4 2.6 10.6 3
side
hop iceS 8.4 4.4 10.2
c 8.4 4.4
endside
dash
hop snowS 21.6 12.4 8
life 21.6 12.4
endside
fill
prop House_Deco_02 -11.25 -2.64 7.41 0
prop House_Deco_01 -20.41 12.88 4.25 1
prop House_Deco_01 18.11 35.00 5.41 2
prop House_Deco_03 19.22 2.06 5.27 0
prop House_Deco_04 10.29 14.94 5.60 2
prop House_Deco_01 -8.29 -6.66 7.93 2
prop House_Deco_01 -1.84 41.05 4.54 2
prop House_Deco_03 9.36 38.49 5.52 3
prop House_Deco_03 8.34 0.26 6.48 0
prop House_Deco_01 -12.81 39.66 7.40 0
prop House_Deco_02 21.08 7.23 2.41 3
prop House_Deco_01 27.99 25.95 3.19 3
prop DECO_Fir_Tree -8.52 16.27 6.05 3
prop DECO_Fir_Tree 14.47 4.10 5.39 0
prop DECO_Fir_Tree_Big 11.04 -0.52 8.71 1
prop DECO_Fir_Tree 14.58 15.87 4.92 3
prop DECO_Fir_Tree 25.79 21.04 4.70 1
prop DECO_Fir_Tree 1.82 19.58 7.83 0
prop DECO_Fir_Tree 2.84 39.88 6.38 0
prop DECO_Fir_Tree -20.98 20.60 7.35 3
prop DECO_Fir_Tree_Big -19.25 25.26 6.09 3
prop DECO_Fir_Tree -19.03 21.50 7.37 1
prop DECO_Fir_Tree -16.05 26.89 8.80 3
prop DECO_Fir_Tree_Big 20.39 24.06 5.58 1
prop DECO_Fir_Tree_Big -5.94 14.00 7.79 1
prop DECO_Fir_Tree -14.35 35.63 9.01 0
prop DECO_Fir_Tree 8.47 17.71 7.87 0
prop DECO_Fir_Tree 24.31 29.27 5.10 3
prop DECO_Fir_Tree 15.51 6.58 7.12 3
prop DECO_Fir_Tree 27.04 12.01 6.50 2
prop DECO_Fir_Tree 1.05 21.67 5.83 3
prop DECO_Fir_Tree -17.23 2.30 9.35 1
prop DECO_Fir_Tree_Big -2.52 22.91 6.35 2
prop DECO_Fir_Tree 11.96 24.58 6.52 1
prop DECO_Fir_Tree_Big 25.83 31.17 5.90 0
prop DECO_Fir_Tree 3.65 -2.75 8.39 0
prop DECO_Fir_Tree_Big -3.82 -2.20 8.28 3
prop DECO_Fir_Tree -8.06 35.37 9.69 0
prop DECO_Fir_Tree_Big -15.08 37.53 8.21 3
prop DECO_Fir_Tree -6.16 -1.65 7.97 0
prop DECO_Fir_Tree 20.28 16.65 4.02 1
prop DECO_Fir_Tree 9.68 19.63 5.43 0
prop DECO_Fir_Tree 4.63 37.63 6.12 1
prop DECO_Fir_Tree_Big -7.80 18.45 6.88 0
prop DECO_Fir_Tree 11.30 12.16 7.27 0
prop DECO_Fir_Tree 20.54 30.27 6.21 1
prop DECO_Fir_Tree_Big -7.05 25.21 8.26 0
prop DECO_Fir_Tree -18.19 33.50 10.48 0
prop DECO_Fir_Tree 11.89 33.86 6.49 3
prop DECO_Fir_Tree -7.35 40.15 6.45 0
prop DECO_Fir_Tree_Big 9.03 25.88 6.06 2
prop DECO_Fir_Tree_Big -4.54 39.91 5.55 2
prop DECO_Fir_Tree -3.36 20.13 7.62 1
)PLAN",
R"PLAN(
prop DECO_Fir_Tree -19.05 5.81 8.38 3
prop DECO_Fir_Tree -13.52 7.83 8.61 0
prop DECO_Fir_Tree_Big 5.09 -1.13 7.76 2
prop DECO_Fir_Tree_Big -9.15 14.11 8.51 2
prop DECO_Fir_Tree_Big -15.96 8.73 7.41 2
prop DECO_Fir_Tree 5.72 20.64 6.99 3
prop DECO_Fir_Tree_Big 1.80 -4.83 8.29 1
prop DECO_Fir_Tree 15.96 23.81 6.77 0
prop DECO_Fir_Tree -4.74 0.01 7.61 0
prop DECO_Fir_Tree -9.27 38.74 8.31 1
prop DECO_Fir_Tree 16.20 32.78 7.50 0
prop DECO_Fir_Tree -14.20 29.54 10.55 0
prop DECO_Fir_Tree 4.51 18.82 7.64 0
prop DECO_Fir_Tree_Big 8.64 22.42 6.40 3
prop DECO_Fir_Tree -16.33 29.03 10.59 2
prop DECO_Fir_Tree 13.69 2.28 9.24 1
prop DECO_Fir_Tree 25.75 9.28 6.45 0
prop DECO_Fir_Tree_Big 23.52 13.86 6.61 2
prop DECO_Fir_Tree_Big -16.98 20.48 5.93 3
prop DECO_Fir_Tree 22.30 34.28 6.91 3
prop DECO_Fir_Tree 11.66 1.49 7.70 1
prop DECO_Fir_Tree -19.00 3.07 9.86 0
prop DECO_Fir_Tree_Big 23.88 31.53 5.24 3
prop DECO_Fir_Tree_Big -18.38 -0.97 8.08 0
prop DECO_Fir_Tree -16.27 33.87 9.87 1
prop DECO_Fir_Tree_Big -11.70 19.96 7.82 3
prop DECO_Fir_Tree -10.85 34.56 8.77 2
prop DECO_Fir_Tree 8.02 11.29 8.98 3
prop DECO_Fir_Tree -2.00 17.96 6.85 0
prop DECO_Fir_Tree_Big 11.43 3.56 7.86 3
prop DECO_Fir_Tree -3.16 -8.42 8.97 2
prop DECO_Fir_Tree -19.90 17.73 6.80 0
prop DECO_Fir_Tree -10.59 16.11 6.99 2
prop DECO_Fir_Tree 6.32 38.78 7.55 2
prop DECO_Fir_Tree -17.23 11.87 7.58 0
prop DECO_Fir_Tree_Big 3.99 -5.44 8.20 3
prop DECO_Fir_Tree -15.76 31.19 8.40 3
prop DECO_Fir_Tree -21.79 22.55 6.11 0
prop DECO_Fir_Tree 13.30 35.48 6.00 0
prop DECO_Fir_Tree_Big 15.61 26.84 7.15 3
prop DECO_Fir_Tree_Big 2.93 21.98 6.60 1
prop DECO_Fir_Tree -16.17 4.00 8.21 1
prop DECO_Fir_Tree 25.17 11.66 5.18 3
prop DECO_Fir_Tree -16.32 -1.92 8.92 1
prop DECO_Fir_Tree_Big 7.60 41.01 6.63 0
prop DECO_Fir_Tree_Big 18.81 31.34 6.32 2
prop DECO_Fir_Tree -5.43 37.65 7.29 0
prop DECO_Fir_Tree_Big 21.85 10.25 5.18 3
prop DECO_Fir_Tree_Big 5.47 -3.50 9.39 3
prop DECO_Fir_Tree 2.10 41.66 6.48 1
prop DECO_Fir_Tree 13.87 17.54 5.86 3
prop DECO_Fir_Tree_Big 4.23 41.56 6.58 2
prop DECO_Fir_Tree 24.69 23.22 6.07 3
prop DECO_Fir_Tree 11.84 18.65 5.70 3
prop DECO_Fir_Tree -18.44 19.29 6.16 2
prop DECO_Fir_Tree_Big 14.53 33.46 6.84 1
prop DECO_Fir_Tree_Big -6.94 7.19 7.33 1
prop DECO_Fir_Tree -2.32 -4.98 8.57 1
prop DECO_Fir_Tree -14.87 -0.41 8.66 0
prop DECO_Fir_Tree_Big -7.38 12.20 8.27 0
prop DECO_Fir_Tree_Big -1.19 -8.08 10.17 1
prop DECO_Fir_Tree -7.35 21.77 7.56 2
prop DECO_Fir_Tree 2.05 17.00 6.80 1
prop DECO_Fir_Tree -9.18 -0.23 8.20 0
prop DECO_Fir_Tree_Big 6.73 14.20 7.59 2
prop DECO_Fir_Tree -6.84 2.00 7.23 0
prop DECO_Fir_Tree_Big 23.12 19.84 5.96 3
prop DECO_Fir_Tree -4.98 16.94 7.14 3
prop DECO_Fir_Tree_Big -18.63 8.61 6.60 3
prop DECO_Fir_Tree_Big 22.21 16.23 6.17 0
prop DECO_Fir_Tree 10.44 21.66 6.27 2
prop DECO_Fir_Tree_Big -18.90 27.96 9.01 0
prop DECO_Fir_Tree 21.72 32.41 5.91 1
prop DECO_Fir_Tree 24.95 26.33 6.94 3
prop DECO_Fir_Tree_Big 25.20 6.45 6.69 1
prop DECO_Fir_Tree -0.50 -6.07 9.66 1
prop DECO_Fir_Tree -19.48 1.25 8.40 1
prop DECO_Fir_Tree 24.24 16.70 7.23 3
prop DECO_Fir_Tree 1.37 -8.35 10.27 2
prop DECO_Fir_Tree_Big -1.16 19.01 6.21 3
prop DECO_Fir_Tree_Big 5.08 18.53 5.08 0
prop DECO_Fir_Tree_Big -19.76 32.73 8.91 3
prop DECO_Fir_Tree_Big -16.86 34.59 9.15 2
prop DECO_Fir_Tree_Big 23.29 27.90 6.77 0
prop DECO_Fir_Tree_Big -3.69 -7.93 7.10 2
prop DECO_Fir_Tree_Big -15.96 6.64 5.65 2
prop DECO_Fir_Tree_Big 24.26 33.43 5.77 2
prop DECO_Fir_Tree_Big 25.55 10.88 4.05 1
prop DECO_Fir_Tree_Big -11.24 37.03 6.92 3
prop DECO_Fir_Tree_Big 12.11 40.61 3.66 1
prop DECO_Fir_Tree_Big -5.05 19.62 4.02 3
prop DECO_Fir_Tree_Big -3.78 37.94 4.96 1
prop DECO_Fir_Tree_Big -8.39 21.28 6.22 0
prop DECO_Fir_Tree_Big 16.12 32.75 3.97 3
prop DECO_Fir_Tree_Big 26.15 18.68 4.15 0
prop DECO_Fir_Tree_Giant -23.59 31.34 7.64 2
prop DECO_Fir_Tree_Giant -19.73 4.02 6.30 2
prop DECO_Fir_Tree_Giant 28.91 6.11 7.06 1
prop DECO_Fir_Tree_Giant -5.00 19.02 7.49 1
prop DECO_Fir_Tree_Giant 17.23 -3.51 8.05 0
prop DECO_Fir_Tree_Giant 32.01 19.97 5.92 3
prop DECO_Fir_Tree_Giant -8.34 -11.93 9.16 3
prop DECO_Fir_Tree_Giant 28.03 13.90 3.06 0
prop DECO_Fir_Tree_Giant -10.32 42.67 4.88 1
prop DECO_Fir_Tree_Giant 25.56 21.73 4.05 0
prop DECO_Fir_Tree_Giant -20.20 26.79 8.30 1
prop DECO_Fir_Tree_Giant -14.41 43.09 8.58 0
prop DECO_Fir_Tree_Giant 5.65 -11.71 7.57 3
prop DECO_Fir_Tree_Giant 25.63 4.49 4.68 1
prop DECO_Fir_Tree_Giant -19.42 33.71 9.92 1
prop DECO_Fir_Tree_Giant -23.92 4.58 7.28 1
prop DECO_Fir_Tree_Giant 12.99 46.10 4.92 3
prop DECO_Fir_Tree_Giant 23.36 38.30 3.27 3
prop DECO_Fir_Tree_Giant 32.32 29.17 5.08 3
prop DECO_Fir_Tree_Giant 18.20 41.15 4.60 0
prop DECO_Fir_Tree_Giant -21.00 15.72 8.77 2
prop DECO_Fir_Tree_Giant 29.15 32.07 7.13 2
prop DECO_Fir_Tree_Giant 32.57 5.91 5.13 2
prop DECO_Fir_Tree_Giant 12.17 -0.13 8.36 1
prop DECO_Fir_Tree_Giant 27.01 10.37 5.49 2
prop DECO_Fir_Tree_Giant 7.68 -7.99 6.60 1
prop DECO_Fir_Tree_Giant -3.78 -8.19 9.31 0
prop DECO_Fir_Tree_Giant 4.62 44.75 4.47 2
prop DECO_Fir_Tree_Giant 25.55 33.70 6.26 1
prop DECO_Fir_Tree_Giant 1.99 -10.92 10.07 1
prop DECO_Fir_Tree_Giant -8.02 17.22 5.86 0
prop DECO_Fir_Tree_Giant -8.17 -3.26 9.05 2
prop DECO_Fir_Tree_Giant -22.70 10.59 7.97 3
prop DECO_Fir_Tree_Giant -18.22 -6.27 10.14 0
prop DECO_Fir_Tree_Giant 8.91 46.36 4.16 0
prop DECO_Fir_Tree_Giant -22.41 -1.97 8.75 3
prop DECO_Fir_Tree_Giant -7.69 45.08 6.11 2
prop DECO_Fir_Tree_Giant 25.88 18.12 4.03 2
prop DECO_Fir_Tree_Giant 10.30 -4.05 8.88 0
prop DECO_Fir_Tree_Giant 5.91 -4.56 7.03 1
prop DECO_Fir_Tree_Giant -19.52 9.15 6.75 1
prop DECO_Fir_Tree_Giant 7.42 19.60 7.42 0
prop DECO_Fir_Tree_Giant -18.62 40.27 8.23 3
prop DECO_Fir_Tree_Giant 2.87 41.18 5.62 3
prop DECO_Fir_Tree_Giant -18.27 30.45 7.66 2
prop DECO_Fir_Tree_Giant 30.91 16.35 5.58 0
prop Hill_01_Large 41.61 16.39 11.17 0
prop Hill_01_Large 40.77 25.05 4.23 2
prop Hill_01_Large 40.98 30.73 8.29 0
prop Hill_01_Large 35.93 37.40 5.62 2
prop Hill_01_Large 31.25 44.92 4.45 0
prop Hill_01_Large 27.05 48.42 7.53 2
prop Hill_01_Large 18.46 52.38 4.07 3
prop Hill_01_Large 12.84 53.22 7.07 0
prop Hill_01_Large 8.06 54.70 7.72 1
prop Hill_01_Large -1.11 53.96 7.85 3
prop Hill_01_Large -6.53 53.14 9.11 3
prop Hill_01_Large -14.44 49.61 6.95 1
prop Hill_01_Large -17.79 50.54 5.60 0
prop Hill_01_Large -26.14 42.82 5.40 3
prop Hill_01_Large -27.13 37.23 10.57 0
prop Hill_01_Large -31.05 29.85 11.58 3
prop Hill_01_Large -33.67 25.82 9.09 2
prop Hill_01_Large -34.41 16.46 9.71 2
prop Hill_01_Large -34.84 11.55 9.46 2
prop Hill_01_Large -31.03 5.17 5.18 3
prop Hill_01_Large -29.62 -3.02 8.13 2
prop Hill_01_Large -26.64 -6.01 8.75 3
prop Hill_01_Large -18.53 -11.85 7.53 3
prop Hill_01_Large -13.99 -16.70 5.15 1
prop Hill_01_Large -7.32 -18.93 10.98 0
prop Hill_01_Large -0.57 -19.02 7.17 1
prop Hill_01_Large 6.71 -19.21 11.39 2
prop Hill_01_Large 13.22 -17.55 4.81 0
prop Hill_01_Large 21.61 -14.47 6.60 2
prop Hill_01_Large 24.58 -13.71 5.09 2
prop Hill_01_Large 31.77 -9.31 6.12 2
)PLAN",
R"PLAN(
prop Hill_01_Large 35.80 -0.90 4.76 2
prop Hill_01_Large 37.16 3.78 10.19 3
prop Hill_01_Large 38.33 11.47 7.00 3
prop Hill_01_Small 37.00 17.55 5.97 0
prop Hill_01_Small 35.32 26.43 6.43 3
prop Hill_01_Small 32.90 37.30 6.97 2
prop Hill_01_Small 27.10 39.96 9.07 3
prop Hill_01_Small 19.63 48.41 6.78 0
prop Hill_01_Small 11.00 52.93 7.32 0
prop Hill_01_Small -0.72 49.77 6.16 3
prop Hill_01_Small -8.24 48.70 6.48 0
prop Hill_01_Small -16.74 47.40 9.76 2
prop Hill_01_Small -22.72 41.11 6.67 1
prop Hill_01_Small -28.29 32.16 9.00 3
prop Hill_01_Small -28.26 24.47 3.26 1
prop Hill_01_Small -32.24 14.12 5.62 0
prop Hill_01_Small -25.87 5.77 4.16 0
prop Hill_01_Small -23.42 -5.42 4.55 2
prop Hill_01_Small -14.64 -12.36 5.10 0
prop Hill_01_Small -8.42 -14.65 9.93 3
prop Hill_01_Small 2.61 -16.61 5.23 1
prop Hill_01_Small 8.88 -14.21 3.78 1
prop Hill_01_Small 20.85 -14.18 5.73 3
prop Hill_01_Small 27.54 -4.44 7.32 3
prop Hill_01_Small 33.76 0.03 4.51 2
prop Hill_01_Small 36.00 8.67 3.96 1
woods 14 0 0 0
)PLAN",
