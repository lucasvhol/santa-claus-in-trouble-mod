// The Advent calendar, Frozen Peaks: one idea behind each door. Every level can be walked to its exit, and all its presents found, with the
// original run and double jump. Made with a drawing program: the numbers are cells of 3 m.
// Door 9
R"PLAN(
level 601 like 301 time 780 face 0 name Icicle Cave
open
lamps 0.03
fences 0.1
base snow
look clearing
floor -1 -2 3 4 12 d9
a -1 0  1 0
b 0 -2
look cave
road 12 0 2 0 8 d9
drip 0 4 12
drip 0 6 12 late
row a 0 3 12  0 7.4 12 4
floor -1 9 3 2 12.8 d9
save 0 9.6
sign e 1.2 9 12.8
a -1 10
b 1 10
prop Ice_Arch 0 2.6 12 0
prop Ice_Arch 0 5.4 12 0
prop Ice_Arch 0 8 12.4 0
look bare
cap B 2.8 12.2 14
cap A 5.2 13.4 15.2
cap B 7.6 12.4 16.2
line Raven_Elevator 5.2 11 18  5.2 16 18
a 2.8 12.2  5.2 13.4  7.6 12.4
b 2.8 12.9
look cave
floor 9 9 9 9 16.6 d12
save 9.6 12.4
walk PolarBear 11.4 10.4 16.6  16 10.4 16.6
walk PolarBear 16 16.2 16.6  11.4 16.2 16.6
walk Penguin_Walk_Only 12.4 14 16.4  15.4 14 16.4
drip 11.4 13.4 16.6  15.6 12.4 16.6
drip 13.4 12 16.6 late
a 10 10  13 10  16.6 9.6  17 13  15.4 15  17 17  13 17  10 16.4
b 9 9  17 11  9 17
c 17 9
sign n 12.4 17 16.6
prop Stone_D 14.40 10.80 16.80 3
prop Stone_D 12.00 15.00 16.80 2
prop Stone_D 10.60 14.60 16.80 2
floor 13 18 2 2 17.4 d12
save 13.5 18.5
road 17.4 13 20 13 25 20 25 d12
drip 13 21.4 17.4  15 25 17.4
drip 13 23.2 17.4  17 25 17.4 late
drip 19 25 17.4
row a 13 20.4 17.4  13 24.2 17.4 4
row a 14 25 17.4  18 25 17.4 4
b 13 25
sign e 13.2 25.4 17.4
floor 21 24 3 3 18 d12
save 22 25
prop Ice_Arch 13 20.4 17.4 0
prop Ice_Arch 13 22.4 17.4 0
prop Ice_Arch 16 25 17.4 1
prop Ice_Arch 18.4 25 17.4 1
sign n 22.4 26.2 18
look bare
tube 18.4 22 27 22 32
line Raven_Elevator 19.6 29.4 20.6  24.4 29.4 20.6
row a 22 28 18.4  22 31.4 18.4 3
look cave
floor 21 33 3 3 18.8 d12
save 22 33.4
sign w 21 34.2 18.8
road 19.2 20 34 11 34 d12
stamp 18 34 19.2
drip 16 34 19.2
stamp 14 34 19.2
drip 12 34 19.2 late
row a 19 34 19.2  13 34 19.2 5
b 23 35  15 34
c 21 35
prop Ice_Arch 16.9 34 19.2 1
prop Ice_Arch 12.9 34 19.2 1
look cave
floor 1 30 10 1 19.8 d13
floor 1 31 10 1 19.8 d13
floor 1 32 10 1 19.8 d13
floor 1 33 3 1 19.8 d13
floor 5 33 6 1 19.8 d13
floor 1 34 10 1 19.8 d13
floor 1 35 10 1 19.8 d13
floor 1 36 6 1 19.8 d13
floor 8 36 3 1 19.8 d13
floor 1 37 10 1 19.8 d13
floor 1 38 10 1 19.8 d13
floor 4 33 1 1 21.8 d14
floor 7 36 1 1 21.8 d14
save 10 34
walk PolarBear_Quick 7.6 31.4 19.8  2.4 31.4 19.8
walk PolarBear 2 37.4 19.8  5.4 37.4 19.8
foe Yeti_Short 2.4 35 19.8 e
walk Penguin_Walk_Only 5.4 34.8 19.6  8 34.8 19.6
drip 5.6 32.4 19.8  8.4 37.6 19.8
drip 3 36 19.8 late
a 9 31  6 30.4  3 30.4  1 33  1.4 37  4 38  7 38  10 37.4
b 4 33  7 36  1 30
c 1 38
c 10 30
sign w 1 34.4 19.8
prop Stone_D 6.40 32.00 20.00 1
prop Stone_D 3.20 33.80 20.00 1
prop Stone_D 5.60 36.20 20.00 0
look bare
cap A -1.2 33.4 21
cap A -3.4 34.8 22.4
hop iceL -5.4 33.2 23.6
save -5.4 33.2
cap B -7.8 34.8 24.8
drip -3.4 34.8 22.4
a -1.2 33.4  -3.4 34.8  -5.4 33.2  -7.8 34.8
look cave
floor -11 36 4 4 26 d17
exit -10 38.4 27
a -11 36
b -8 39
c -11 39
life -8.4 36.4
side
cap A 17.6 20 18
c 17.6 20
endside
side
cap A -3.4 5.4 13.2
b -3.4 5.4
endside
dash
hop iceL 25.8 30.4 19.6
life 25.8 30.4
endside
fill
prop Ice_Arch -9.5 35.2 26 0
prop Mountain_Large 19.32 -1.84 15.03 3
prop Mountain_Large -11.51 2.28 18.31 0
prop Mountain_Large 27.87 40.76 24.36 3
prop Mountain_Large -19.79 33.86 30.42 1
prop Mountain_Large 9.03 -0.11 17.45 1
prop Mountain_Large 14.49 -6.39 13.36 1
prop Mountain_Large -17.78 4.20 13.73 1
prop Mountain_Large 26.91 12.14 15.35 1
prop Mountain_Large 33.25 22.47 23.85 2
prop Mountain_Large 23.99 6.43 20.32 0
prop Mountain_Large -7.53 45.84 28.79 2
prop Mountain_Large -18.41 44.37 25.52 2
prop Mountain_Large 31.11 47.17 19.95 0
prop Mountain_Large -4.61 16.85 16.58 0
prop Mountain_Large -13.63 13.20 18.06 3
prop Mountain_Large 26.39 0.17 18.81 3
prop Mountain_Large -16.40 27.06 27.35 3
prop Mountain_Large -9.79 24.49 28.15 0
prop Mountain_Large -0.91 46.90 22.57 0
prop Mountain_Large 7.76 -6.05 12.26 2
prop Mountain_Large 1.03 23.19 18.85 2
prop Mountain_Large -8.86 -11.09 14.28 0
prop Mountain_Large 32.83 13.43 17.92 0
prop Mountain_Large 2.85 -10.85 14.52 3
prop Mountain_Large 11.56 46.82 22.03 0
prop Mountain_Large 17.31 41.23 17.42 0
prop Mountain_Large 32.57 32.64 21.66 1
prop Mountain_Large -9.55 -3.46 12.14 3
prop Mountain_Large 31.69 6.45 21.80 0
prop Mountain_Large 21.84 47.74 18.85 2
prop Mountain_Large -14.43 -7.57 14.78 2
prop Mountain_Large 27.92 18.54 21.91 0
prop Mountain_Large 10.27 -11.55 15.91 0
prop Mountain_Large -8.11 10.17 18.04 0
prop Mountain_Small 2.39 20.55 16.01 3
prop Mountain_Small -7.47 -9.41 9.60 0
prop Mountain_Small 4.39 46.85 13.38 0
prop Mountain_Small -2.75 27.18 16.76 3
prop Mountain_Small 22.16 16.00 16.39 1
prop Mountain_Small 17.74 4.09 11.83 3
prop Mountain_Small -14.07 26.68 22.86 3
prop Mountain_Small -5.59 1.39 13.55 1
prop Mountain_Small 19.81 44.32 15.39 1
prop Mountain_Small 5.33 -7.37 4.77 0
prop Mountain_Small 17.60 -1.15 10.71 2
prop Mountain_Small -15.52 30.83 23.74 3
prop Mountain_Small 11.23 2.04 15.01 1
prop Mountain_Small -5.65 9.98 8.18 3
prop Mountain_Small -11.86 30.18 26.38 0
prop Mountain_Small 32.61 20.34 15.19 1
prop Mountain_Small 26.34 42.18 17.37 3
prop Mountain_Small 11.52 -2.52 5.66 2
prop Mountain_Small -11.49 -4.85 12.08 0
prop Mountain_Small -11.11 1.99 8.58 3
prop Mountain_Small -16.80 42.67 21.41 3
prop Mountain_Small 21.80 10.83 8.81 3
prop Mountain_Small 28.88 38.99 17.34 1
prop Mountain_Small -16.37 35.01 23.49 3
prop Mountain_Small -3.08 41.79 11.89 1
prop Mountain_Small -0.91 46.51 13.39 3
prop Mountain_Small -11.45 6.39 11.53 3
prop Mountain_Small 9.78 44.82 18.00 0
prop Mountain_Small -12.09 45.01 21.41 2
prop Mountain_Small 6.07 43.48 12.95 0
prop Mountain_Small 24.03 5.97 13.10 1
prop Mountain_Small -6.70 45.08 26.68 1
prop Mountain_Small 6.32 -3.16 6.82 2
prop Mountain_Small 24.45 20.22 11.87 3
prop Mountain_Small 1.10 24.15 19.28 1
prop Mountain_Small -4.05 16.84 9.82 3
prop Mountain_Small -2.71 23.14 18.67 3
prop Mountain_Small -2.31 -7.20 8.39 3
prop Mountain_Small 15.63 43.96 12.70 2
prop Mountain_Small 30.81 27.47 19.76 0
prop Mountain_Small 33.79 36.42 15.49 1
prop Mountain_Small 1.42 -10.99 7.64 3
prop Mountain_Small 14.30 38.00 16.28 1
prop Mountain_Small -9.53 24.64 18.05 3
prop Mountain_Small 17.62 29.45 12.25 3
prop Mountain_Small -10.30 13.43 12.21 1
prop DECO_Fir_Tree -12.60 41.65 20.28 0
prop DECO_Fir_Tree_Big 13.12 41.29 15.08 1
prop DECO_Fir_Tree_Big 19.14 38.66 14.63 0
prop DECO_Fir_Tree_Big 9.86 20.08 10.67 2
prop DECO_Fir_Tree -7.65 24.68 18.55 3
prop DECO_Fir_Tree_Big 16.84 0.15 11.62 1
prop DECO_Fir_Tree_Big -1.68 44.65 17.68 0
prop DECO_Fir_Tree_Big -15.11 42.56 23.41 2
prop DECO_Fir_Tree -3.31 37.90 17.20 1
prop DECO_Fir_Tree_Big 11.92 2.35 12.71 1
prop DECO_Fir_Tree 5.72 46.52 15.73 0
prop DECO_Fir_Tree_Big -13.69 28.14 21.99 3
prop DECO_Fir_Tree -11.90 3.49 9.73 1
prop DECO_Fir_Tree 0.97 22.59 17.77 2
prop DECO_Fir_Tree 0.53 20.31 10.39 1
prop DECO_Fir_Tree 2.88 -6.15 7.28 2
prop DECO_Fir_Tree 22.12 15.98 11.00 3
prop DECO_Fir_Tree_Big 1.58 42.01 17.32 0
prop DECO_Fir_Tree_Big 27.15 42.35 15.92 1
prop DECO_Fir_Tree 13.92 27.69 12.58 2
prop DECO_Fir_Tree 24.68 13.24 10.66 2
)PLAN",
R"PLAN(
prop DECO_Fir_Tree_Big -18.99 35.62 21.41 3
prop DECO_Fir_Tree_Big -3.55 23.59 17.75 2
prop DECO_Fir_Tree_Big 25.24 20.79 15.47 1
prop DECO_Fir_Tree_Big 1.30 45.02 17.65 3
prop DECO_Fir_Tree_Big -3.40 -3.70 6.01 0
prop DECO_Fir_Tree_Big -8.75 31.27 18.88 3
prop DECO_Fir_Tree_Big -7.79 -3.63 6.97 0
prop DECO_Fir_Tree_Big 26.65 40.02 15.50 0
prop DECO_Fir_Tree_Big 24.42 43.24 14.95 0
prop DECO_Fir_Tree_Big -17.26 45.07 20.50 0
prop DECO_Fir_Tree_Big 25.39 5.99 11.80 2
prop DECO_Fir_Tree 32.69 31.61 17.55 3
prop DECO_Fir_Tree 14.98 2.12 13.31 2
prop Mountain_Large 44.71 18.26 25.36 3
prop Mountain_Large 46.38 23.68 14.66 1
prop Mountain_Large 41.03 30.52 23.70 1
prop Mountain_Large 38.61 38.84 24.41 0
prop Mountain_Large 37.74 42.97 14.54 0
prop Mountain_Large 29.93 50.43 18.13 2
prop Mountain_Large 24.21 54.59 21.85 3
prop Mountain_Large 17.88 58.65 23.78 1
prop Mountain_Large 10.88 57.10 16.35 3
prop Mountain_Large 4.11 56.96 13.86 1
prop Mountain_Large -1.78 55.87 13.23 1
prop Mountain_Large -8.35 55.25 19.06 3
prop Mountain_Large -15.65 49.65 19.89 2
prop Mountain_Large -21.55 44.32 15.34 0
prop Mountain_Large -24.63 40.84 18.42 1
prop Mountain_Large -27.77 33.29 24.83 3
prop Mountain_Large -32.20 26.25 19.34 0
prop Mountain_Large -30.01 17.98 17.90 0
prop Mountain_Large -29.49 10.84 24.37 1
prop Mountain_Large -29.36 4.28 19.09 2
prop Mountain_Large -24.90 -3.84 15.61 2
prop Mountain_Large -21.86 -9.72 16.39 2
prop Mountain_Large -17.63 -13.66 22.98 1
prop Mountain_Large -11.68 -17.70 20.48 2
prop Mountain_Large -3.66 -19.70 14.91 2
prop Mountain_Large 2.93 -22.46 16.54 2
prop Mountain_Large 12.10 -23.71 24.87 0
prop Mountain_Large 18.19 -22.31 15.70 3
prop Mountain_Large 22.74 -21.61 25.08 3
prop Mountain_Large 29.28 -13.84 22.96 2
prop Mountain_Large 35.64 -11.23 22.73 3
prop Mountain_Large 41.31 -3.52 22.46 3
prop Mountain_Large 43.34 4.20 22.82 3
prop Mountain_Large 44.80 8.98 13.19 0
prop Mountain_Large 52.31 19.23 36.92 3
prop Mountain_Large 53.04 27.56 36.18 0
prop Mountain_Large 47.14 43.64 31.97 0
prop Mountain_Large 45.19 49.28 20.31 3
prop Mountain_Large 32.31 61.23 31.53 0
prop Mountain_Large 22.33 66.01 21.72 1
prop Mountain_Large 10.74 68.88 27.23 0
prop Mountain_Large 2.66 70.09 23.08 1
prop Mountain_Large -12.75 65.48 34.98 3
prop Mountain_Large -21.21 62.04 37.60 0
prop Mountain_Large -27.35 50.82 35.32 3
prop Mountain_Large -38.31 40.91 37.44 0
prop Mountain_Large -36.87 31.25 30.82 1
prop Mountain_Large -38.43 18.18 36.09 0
prop Mountain_Large -40.43 3.42 31.80 0
prop Mountain_Large -36.45 -4.37 21.77 0
prop Mountain_Large -28.56 -12.77 30.27 1
prop Mountain_Large -22.31 -24.28 34.05 1
prop Mountain_Large -9.09 -31.15 37.68 3
prop Mountain_Large 3.26 -31.58 29.72 2
prop Mountain_Large 14.67 -31.97 32.99 2
prop Mountain_Large 21.64 -33.21 27.97 2
prop Mountain_Large 33.46 -25.18 32.08 1
prop Mountain_Large 42.33 -18.11 24.84 3
prop Mountain_Large 52.34 -4.29 21.26 3
prop Mountain_Large 51.93 6.22 34.27 2
woods 19 0 0 0
)PLAN",
// Door 10
R"PLAN(
level 602 like 303 time 780 face 0 name Runaway Logs
open
lamps 0.04
fences 0.15
base snow
look clearing
floor -1 -2 3 3 14 d9
a -1 0  1 0
b 0 -2
floor 0 1 2 10 14.6 d9
floor 2 4 1 1 14.6 d9
floor -1 8 1 1 14.6 d9
walk Rolling_Log 0.5 9.6 14.6  0.5 2.4 14.6
row a .5 2 14.6  .5 10 14.6 5
b 2 4  -1 8
sign e 1.3 10.2 14.6
floor -1 11 4 3 15.6 d10
save 2 11
sign e 1.4 13 15.6
floor 3 11 11 2 16.2 d10
floor 6 13 1 1 16.2 d10
floor 10 10 1 1 16.2 d10
walk Rolling_Log 13.4 11.5 16.2  4 11.5 16.2
walk Rolling_Log 4 11.5 16.2  13.4 11.5 16.2
row a 4 11.5 16.2  13 11.5 16.2 6
b 6 13  10 10
look yard
floor 14 9 10 1 17 d11
floor 14 10 6 1 17 d11
floor 22 10 2 1 17 d11
floor 14 11 10 1 17 d11
floor 14 12 10 1 17 d11
floor 14 13 10 1 17 d11
floor 14 14 10 1 17 d11
floor 14 15 2 1 17 d11
floor 18 15 6 1 17 d11
floor 14 16 10 1 17 d11
floor 14 17 10 1 17 d11
floor 16 15 2 1 18.8 d12
floor 20 10 2 1 18.8 d12
save 14.6 17.4
walk Rolling_Log_Big 22.6 13 17  15.6 13 17
walk Wintertroll 17 10.6 17  18.6 10.6 17
walk Wintertroll 19.4 16 17  22.4 16 17
walk Yeti_Little 17.6 17.2 17  19 17.2 17
walk Wintertroll 22.6 9.6 17  22.6 11.2 17
a 15 9.4  18 9  23 9.6  23 12  21 14.6  23 17  19 17  15 17.4  14 14
b 16.5 15  20.5 10  14 9
c 23 16
sign n 20.4 17 17
floor 20 18 2 2 17.8 d11
save 20.5 18.6
prop Stone_D 17.60 14.20 17.20 0
prop Stone_D 20.40 11.60 17.20 3
look bare
hop treeS d12 21 21.6 18.8
hop tree d13 23.2 23.2 20
spin L 26.2 22 20.4
hop treeS d13 28.6 23.6 21.2
rise S 29.4 26 20.2 23.2
rise S 28.6 28.7 25.6 22.6
line Raven_Elevator 24.8 19.6 23.4  24.8 26 23.4
a 21 21.6  23.2 23.2  28.6 23.6
b 26.2 22  29.4 26
sign n 29.1 24.2 21.2
row a 29.4 26 23.4  28.6 28.7 25.8 2
look clearing
floor 24 29 4 3 25 d17
save 26 30
sign w 24.2 30.6 25
a 24 29
floor 9 29 15 3 25.6 d17
floor 20 32 1 1 25.6 d17
floor 16 28 1 1 25.6 d17
floor 12 32 1 1 25.6 d17
walk Rolling_Log_Big 10 30 25.6  23 30 25.6
walk Rolling_Log_Big 23 30 25.6  10 30 25.6
walk Rolling_Log 14 31 25.6  14 29 25.6
row a 22 29.4 25.6  15 29.4 25.6 4
row a 19 30.8 25.6  11 30.8 25.6 5
b 20 32  16 28
c 12 32
floor 6 29 3 3 26.4 d18
save 7 30
sign s 7.3 29 26.4
look bare
log 26 7 28 7 23.4
line Raven_Elevator 4.6 25.6 28.4  9.4 25.6 28.4
hop tree d17 7 21.4 26.6
log 26.2 5.1 20.8 1.4 20.8
line Raven_Elevator 3.6 18.2 28.6  3.6 23 28.6
row a 7 27.4 26  7 24.4 26 3
row a 5 20.8 26.2  2 20.8 26.2 3
b 7 21.4
sign w 6.4 21.4 26.6
look clearing
floor -6 18 7 7 27 d18
save .4 20.6
walk Hedgehog -1.6 23.6 27  -5 23.6 27
walk Hedgehog_Giant -4.8 19 27  -1.8 19 27
floor -8 20 2 3 28.4 d19
floor -12 19 4 4 29.8 d20
exit -10.6 20.6 30.8
a -2 21  -4 21  -5.6 24  -2 24  -8 21  -12 22
b -6 18
c -12 19
life -9 22
side
hop treeS d9 3.8 7.6 16
c 3.8 7.6
endside
side
hop treeS d12 17 19.8 18.6
b 17 19.8
endside
dash
hop snowS 19 25 26.4
life 19 25
endside
fill
prop House_Deco_02 -14.40 17.00 28.00 1
prop Smoke -14.40 17.00 32.00 3
prop Cut_Trunk 13.22 1.89 15.12 2
prop Cut_Trunk -10.82 28.86 24.11 3
prop Cut_Trunk 1.77 35.11 27.51 3
prop Cut_Trunk 5.55 -4.88 13.49 1
prop Cut_Trunk 27.48 38.55 26.57 0
prop Cut_Trunk -9.02 30.76 24.31 3
prop Cut_Trunk 17.66 37.27 27.55 1
prop Cut_Trunk 5.47 -7.76 12.72 2
prop Cut_Trunk 21.76 39.63 26.97 3
prop Cut_Trunk 8.45 -0.04 14.35 3
prop Cut_Trunk 31.82 8.48 18.45 3
prop Cut_Trunk -7.49 1.97 16.42 2
prop Cut_Trunk 29.93 14.26 15.54 3
prop Cut_Trunk -17.58 12.35 30.35 3
prop Cut_Trunk -14.21 12.33 32.27 0
prop Cut_Trunk 31.03 11.42 16.16 2
prop Cut_Trunk 5.72 38.79 24.18 0
prop Cut_Trunk 32.36 19.08 19.58 2
prop Cut_Trunk 16.56 1.13 17.43 2
prop Cut_Trunk 12.19 38.09 24.97 1
prop Cut_Trunk 1.20 38.50 28.27 0
prop Cut_Trunk 15.77 39.36 27.57 1
prop Cut_Trunk 21.87 0.78 17.47 0
prop Cut_Trunk -8.49 14.12 29.08 0
prop Cut_Trunk 0.07 -7.83 15.44 3
prop Cut_Trunk 7.04 35.40 28.56 3
prop Cut_Trunk -9.56 10.34 24.82 3
prop Cut_Trunk 35.32 17.69 19.70 1
prop Cut_Trunk 16.12 3.90 18.21 2
prop Cut_Trunk -15.41 26.28 30.04 0
prop Cut_Trunk 21.12 4.48 17.10 0
prop Cut_Trunk -9.62 -0.00 14.17 3
prop Cut_Trunk -8.93 7.08 14.58 0
prop Cut_Trunk -14.95 15.15 28.46 2
prop Mountain_Large -3.26 -11.72 14.16 3
prop Mountain_Large 22.53 -2.96 19.14 3
prop Mountain_Large -13.04 1.89 12.31 0
prop Mountain_Large 8.33 42.75 25.65 0
prop Mountain_Large -10.16 10.67 30.17 1
prop Mountain_Large -9.19 -7.60 16.85 0
prop Mountain_Large 15.05 39.42 25.28 2
prop Mountain_Large 33.32 40.67 25.99 3
prop Mountain_Large 9.98 -6.81 19.53 0
prop Mountain_Large 0.34 37.84 27.29 1
prop Mountain_Large -16.89 12.50 28.80 3
prop Mountain_Large 26.57 39.93 27.56 2
prop Mountain_Large -17.10 30.66 34.45 1
prop Mountain_Large -5.71 31.82 27.56 2
prop Mountain_Large 36.60 15.30 27.19 2
prop Mountain_Large 36.12 5.43 18.38 0
prop Mountain_Large -14.82 -4.97 19.38 1
prop Mountain_Large 4.31 -9.20 12.58 2
prop Mountain_Large 30.08 3.28 20.17 0
prop Mountain_Large 31.22 9.24 17.73 3
prop Mountain_Large 37.52 31.66 25.14 3
prop Mountain_Large -1.60 43.53 28.80 3
prop Mountain_Small -12.27 28.72 27.62 0
prop Mountain_Small 26.09 39.87 17.37 3
prop Mountain_Small -17.64 21.90 26.40 0
prop Mountain_Small 18.84 1.76 14.55 0
prop Mountain_Small 30.01 16.81 13.71 2
prop Mountain_Small 27.60 4.61 10.48 0
prop Mountain_Small -1.96 -7.90 13.77 3
prop Mountain_Small 34.44 16.43 17.17 3
prop Mountain_Small 8.36 1.21 14.19 0
prop Mountain_Small 22.83 36.75 19.29 1
prop Mountain_Small 2.66 -9.47 14.37 0
prop Mountain_Small 11.74 -1.63 14.82 3
prop Mountain_Small 5.55 37.84 24.53 0
prop Mountain_Small 22.82 1.83 17.18 1
prop Mountain_Small 28.95 12.81 9.05 1
prop Mountain_Small 12.59 3.68 10.53 1
prop Mountain_Small 32.93 37.76 22.79 2
prop Mountain_Small 13.44 39.23 20.09 0
prop Mountain_Small 31.72 33.61 18.52 0
prop Mountain_Small -9.92 32.63 22.66 1
prop Mountain_Small 34.20 29.55 18.85 0
prop Mountain_Small 0.85 33.02 21.17 0
prop Mountain_Small -5.67 31.40 21.89 3
prop Mountain_Small -6.50 -0.64 11.84 1
prop Mountain_Small -9.01 13.48 19.93 2
prop Mountain_Small -10.62 2.37 6.99 0
prop Mountain_Small 0.95 40.72 27.09 3
prop Mountain_Small -9.35 8.56 6.78 2
prop Mountain_Small 9.54 38.58 19.17 2
prop Mountain_Small -2.98 37.06 23.86 3
prop DECO_Fir_Tree_Big -9.90 10.72 23.54 0
prop DECO_Fir_Tree 16.75 38.54 22.27 3
prop DECO_Fir_Tree -9.21 28.72 21.43 2
prop DECO_Fir_Tree 20.40 3.89 13.26 3
prop DECO_Fir_Tree_Big 29.30 34.22 19.35 0
prop DECO_Fir_Tree -0.41 27.87 24.23 2
prop DECO_Fir_Tree_Big 22.88 6.37 13.41 3
prop DECO_Fir_Tree 17.95 35.74 21.22 1
prop DECO_Fir_Tree_Big 27.70 8.27 13.57 3
prop DECO_Fir_Tree 32.27 27.89 17.34 3
prop DECO_Fir_Tree_Big -4.38 12.18 12.16 2
prop DECO_Fir_Tree -7.67 11.30 11.38 1
prop DECO_Fir_Tree_Big 6.83 -5.07 11.63 3
prop DECO_Fir_Tree_Big 20.35 37.43 21.98 0
prop DECO_Fir_Tree 15.03 34.63 22.16 1
prop DECO_Fir_Tree_Big -17.86 27.33 24.67 3
prop DECO_Fir_Tree 31.55 15.26 12.55 0
prop DECO_Fir_Tree 28.43 10.67 11.54 2
prop DECO_Fir_Tree 11.05 39.89 22.87 2
prop DECO_Fir_Tree_Big -8.53 8.20 9.69 0
prop DECO_Fir_Tree_Big 4.23 -2.58 10.32 0
prop DECO_Fir_Tree_Big 7.11 39.29 22.39 1
)PLAN",
R"PLAN(
prop DECO_Fir_Tree_Big 17.69 6.13 11.65 2
prop DECO_Fir_Tree 33.21 33.54 23.59 0
prop DECO_Fir_Tree_Big -17.66 22.87 24.85 3
prop DECO_Fir_Tree_Big -6.43 -7.55 11.76 0
prop DECO_Fir_Tree 6.41 -1.38 8.86 0
prop DECO_Fir_Tree -2.40 32.19 24.06 0
prop DECO_Fir_Tree_Big 32.19 17.19 15.56 0
prop DECO_Fir_Tree 25.60 35.64 20.58 0
prop DECO_Fir_Tree_Big 26.82 12.55 12.92 0
prop DECO_Fir_Tree_Big -19.97 14.85 26.15 1
prop DECO_Fir_Tree_Big 12.98 37.38 21.88 0
prop DECO_Fir_Tree_Big -6.32 -3.25 10.23 3
prop DECO_Fir_Tree_Big -18.63 16.77 25.24 3
prop DECO_Fir_Tree 22.67 37.84 20.09 0
prop DECO_Fir_Tree -10.48 24.93 27.64 0
prop DECO_Fir_Tree -8.04 30.59 22.39 0
prop DECO_Fir_Tree_Big -9.72 -1.75 10.19 0
prop DECO_Fir_Tree_Big -2.18 -4.45 9.52 3
prop DECO_Fir_Tree 32.08 30.75 23.32 1
prop DECO_Fir_Tree 33.90 21.89 15.76 1
prop DECO_Fir_Tree 34.42 27.92 16.90 1
prop DECO_Fir_Tree_Big -0.29 31.19 21.86 0
prop DECO_Fir_Tree_Big -4.10 8.54 10.59 0
prop DECO_Fir_Tree 26.86 2.73 13.17 3
prop DECO_Fir_Tree_Big -9.15 -5.75 9.94 1
prop DECO_Fir_Tree -12.65 11.62 26.83 1
prop DECO_Fir_Tree -2.06 -7.38 9.19 3
prop DECO_Fir_Tree_Big 11.48 7.21 12.37 3
prop DECO_Fir_Tree_Big -8.70 3.66 11.23 2
prop DECO_Fir_Tree 8.93 38.23 22.71 1
prop DECO_Fir_Tree_Big 13.72 21.23 14.68 0
prop DECO_Fir_Tree 2.90 23.72 24.64 2
prop DECO_Fir_Tree 26.33 38.69 22.36 3
prop DECO_Fir_Tree_Big 7.50 16.09 12.88 2
prop DECO_Fir_Tree_Big 5.60 2.93 11.54 1
prop DECO_Fir_Tree_Big 0.11 -5.76 9.31 2
prop DECO_Fir_Tree_Big -12.46 14.08 23.93 0
prop DECO_Fir_Tree_Big 1.05 35.17 21.59 0
prop DECO_Fir_Tree 27.28 6.14 13.31 3
prop DECO_Fir_Tree_Big -7.09 13.49 24.71 2
prop DECO_Fir_Tree_Big -19.73 23.73 24.12 1
prop DECO_Fir_Tree 14.06 3.90 14.82 0
prop DECO_Fir_Tree 12.04 35.46 23.48 0
prop DECO_Fir_Tree_Big 8.36 -3.55 10.23 2
prop DECO_Fir_Tree_Big -15.40 22.33 26.17 0
prop DECO_Fir_Tree 21.87 0.98 12.86 1
prop DECO_Fir_Tree -1.52 -9.42 8.12 0
prop DECO_Fir_Tree -2.72 3.72 12.04 1
prop DECO_Fir_Tree 23.61 34.48 20.25 1
prop DECO_Fir_Tree 9.83 21.92 21.90 3
prop DECO_Fir_Tree_Big 31.40 37.55 20.21 1
prop DECO_Fir_Tree_Big -7.73 15.59 24.40 0
prop DECO_Fir_Tree_Big 32.00 25.53 14.78 1
prop DECO_Fir_Tree_Big 7.32 18.49 22.05 2
prop DECO_Fir_Tree 2.63 -8.80 9.68 3
prop DECO_Fir_Tree_Big -11.73 29.69 26.41 1
prop DECO_Fir_Tree_Big -1.21 34.19 22.19 2
prop DECO_Fir_Tree_Big 34.65 31.05 23.27 0
prop DECO_Fir_Tree -14.50 26.34 25.59 3
prop DECO_Fir_Tree -17.62 19.39 24.58 2
prop DECO_Fir_Tree 2.36 -6.57 10.82 1
prop DECO_Fir_Tree_Big 7.82 33.70 24.17 2
prop DECO_Fir_Tree_Big -4.91 6.44 12.08 3
prop DECO_Fir_Tree_Big 17.37 4.14 11.25 3
prop DECO_Fir_Tree 34.87 23.92 14.24 0
prop DECO_Fir_Tree 29.22 3.28 11.32 2
prop DECO_Fir_Tree_Big 4.94 18.01 23.73 0
prop DECO_Fir_Tree 28.23 19.42 17.66 0
prop Mountain_Large 51.34 17.28 12.93 3
prop Mountain_Large 48.07 24.10 19.20 0
prop Mountain_Large 44.33 30.57 16.64 2
prop Mountain_Large 40.76 38.94 11.87 1
prop Mountain_Large 38.97 41.83 14.09 3
prop Mountain_Large 31.79 49.47 12.35 0
prop Mountain_Large 24.76 50.96 12.63 0
prop Mountain_Large 20.10 52.05 22.35 0
prop Mountain_Large 13.67 54.30 20.06 0
prop Mountain_Large 7.08 55.60 16.23 2
prop Mountain_Large -3.22 51.15 20.45 1
prop Mountain_Large -7.76 51.69 15.96 1
prop Mountain_Large -15.47 46.75 16.45 3
prop Mountain_Large -20.86 40.47 15.11 2
prop Mountain_Large -22.75 36.95 12.83 1
prop Mountain_Large -30.97 28.62 20.73 0
prop Mountain_Large -28.68 21.95 10.06 1
prop Mountain_Large -32.67 15.00 18.76 1
prop Mountain_Large -28.66 7.19 16.05 3
prop Mountain_Large -29.73 0.50 14.30 0
prop Mountain_Large -24.60 -2.55 16.53 2
prop Mountain_Large -20.64 -10.73 11.66 1
prop Mountain_Large -13.68 -14.63 10.36 0
prop Mountain_Large -9.73 -19.14 18.87 2
prop Mountain_Large -3.00 -22.11 15.79 2
prop Mountain_Large 3.62 -23.27 19.00 2
prop Mountain_Large 11.69 -23.96 16.80 3
prop Mountain_Large 21.66 -20.71 23.35 3
prop Mountain_Large 26.00 -18.06 13.60 2
prop Mountain_Large 33.11 -15.60 20.07 0
prop Mountain_Large 36.49 -12.02 22.56 0
prop Mountain_Large 44.71 -3.54 12.03 2
prop Mountain_Large 46.41 1.22 20.16 1
prop Mountain_Large 47.75 9.00 14.44 2
prop Mountain_Large 61.29 16.05 26.09 3
prop Mountain_Large 57.93 27.06 19.54 1
prop Mountain_Large 53.24 40.13 29.69 2
prop Mountain_Large 46.63 48.55 22.46 2
prop Mountain_Large 38.77 53.91 21.35 2
prop Mountain_Large 27.28 59.56 27.83 3
prop Mountain_Large 15.82 66.76 26.31 1
prop Mountain_Large 1.85 67.35 35.02 3
prop Mountain_Large -10.05 60.23 30.66 2
prop Mountain_Large -22.25 56.96 31.75 1
prop Mountain_Large -28.88 45.98 23.13 0
prop Mountain_Large -34.01 38.49 26.19 1
prop Mountain_Large -40.38 26.11 31.53 2
prop Mountain_Large -42.70 13.43 30.83 0
prop Mountain_Large -38.19 4.81 27.97 1
prop Mountain_Large -36.91 -7.91 25.28 3
prop Mountain_Large -29.29 -15.52 27.85 3
prop Mountain_Large -21.07 -26.50 19.82 2
prop Mountain_Large -9.08 -29.89 20.87 1
prop Mountain_Large 0.73 -31.48 27.14 0
prop Mountain_Large 13.63 -34.05 33.27 2
prop Mountain_Large 28.84 -31.22 30.60 1
prop Mountain_Large 36.24 -24.86 24.14 0
prop Mountain_Large 45.26 -16.33 34.31 1
prop Mountain_Large 54.90 -5.82 27.87 2
prop Mountain_Large 60.36 5.80 19.84 1
woods 20 0 0 0
)PLAN",
// Door 11
R"PLAN(
level 603 like 304 time 840 face 0 name Yeti Pass
open
lamps 0.04
fences 0.12
base snow
look clearing
floor -2 -2 4 3 10 d8
a -2 0  1 0
b -2 -2
look ridge
road 11 0 1 0 4 3 4 3 7 d9
road 12.2 3 8 3 10 d10
spike dark 3 6 11 s
a 0 2  0 4  2 4  3 8
b 3 10
look clearing
floor 1 11 8 7 13.2 d11
save 3 11.6
walk Yeti_Little 3 13.8 13.2  5.8 13.8 13.2
walk Yeti_Little 7 12.4 13.2  7 15.4 13.2
walk Yeti_Little 5.4 16 13.2  2.4 16 13.2
a 1 13  4 12.4  6 11.4  8 13  8 16  5 17  2 17  4.4 14.6
b 8 11  1 17
sign e 8.2 14.6 13.2
prop Snow_Fort 4.4 12.9 13.2 1
prop Snow_Fort 6 14.6 13.2 0
look ridge
road 14.4 9 15 13 15 13 18 d12
line Raven_Elevator 11 13 17  11 17 17
road 15.6 13 19 13 22 17 22 d13
spike dark 13 20.4 15.6 s
sign e 14.6 22.4 15.6
a 9 15  11 15  13 16  13 19  14 22  16 22
b 13 15  13 22
save 13 18
look bare
hop snow d13 19.2 23 16.8
hop snow d13 21.6 22 18
a 19.2 23
b 21.6 22
look clearing
floor 23 17 8 5 18.8 d15
floor 27 22 2 1 19.9 d16
floor 23 22 4 1 21 d17
floor 29 22 2 1 21 d17
floor 23 23 8 4 21 d17
save 23.4 20
walk Yeti_Short 25 24.4 21  29 24.4 21
foe Yeti_Short 24 25.6 21 s
walk Wintertroll 25.6 18 18.8  29 18 18.8
walk Yeti_Little 29.4 20.4 18.8  26 20.4 18.8
a 24 17  27 17  30 18  30 21  27.6 22  28 25.6  26 26  23 24
b 23 17  30 26
c 23 26
sign n 29.4 26.2 21
prop Snow_Fort 27.4 19.2 18.8 0
prop Snow_Fort 26 25.2 21 1
look ridge
road 21.8 29 27 29 31 26 31 d17
spike dark 28 31 21.8 w
sign n 23.4 21.6 18.8
save 29 27.4
a 29 28  28 31
look bare
hop iceL 23.4 31.6 23
ride Ice_Floe 21 31.4 23.6  17.8 32.4 23.6
hop snow d17 14.8 32.8 24.4
line Raven_Elevator 20 28.6 26.4  20 34.6 26.4
a 23.4 31.6  14.8 32.8
row b 20.4 31.6 24.2  18.4 32.2 24.2 2
save 14.8 32.8
c 29 31
look clearing
floor 4 29 9 1 25.2 d18
floor 3 30 10 1 25.2 d18
floor 3 31 6 1 25.2 d18
floor 10 31 3 1 25.2 d18
floor 3 32 10 1 25.2 d18
floor 3 33 10 1 25.2 d18
floor 3 34 10 1 25.2 d18
floor 3 35 3 1 25.2 d18
floor 7 35 6 1 25.2 d18
floor 3 36 10 1 25.2 d18
floor 3 37 10 1 25.2 d18
floor 4 38 8 1 25.2 d18
floor 6 35 1 1 27.4 d19
floor 9 31 1 1 27.4 d19
walk Wintertroll_Auto_Big 6 32.4 25.2  9.6 34 25.2
walk Yeti_Short 11 36 25.2  8 37.4 25.2
foe Yeti_Short 5 37 25.2 e
walk Yeti_Little 4.4 31 25.2  7.4 30.2 25.2
walk Yeti_Little 11 30.4 25.2  11.4 33 25.2
a 11 33  12 30  9 29  5 29.4  3 32  4 35  5 38  8 38.4  11 38  12 35  8 33
b 6 35  9 31  3 36
c 12 29
c 8 35
sign w 3.2 33.6 25.2
prop Snow_Fort 7.6 31.6 25.2 0
prop Snow_Fort 5 33.6 25.2 1
prop Snow_Fort 9.6 35.8 25.2 0
look ridge
road 26 2 34 -2 34 -2 38 d18
floor -3 39 3 3 27.2 d19
save -2 39.6
spike dark 0 34 26 e
a 1 34  -2 35  -2 37
b -3 41
look clearing
hop snow d20 -4.8 41.6 28.4
floor -10 40 4 4 29.8 d21
exit -8.4 41.6 30.8
a -4.8 41.6
c -10 43
life -10 40
side
hop snowS 5.8 5.8 12.4
c 5.8 5.8
endside
side
hop snowS 16 18.6 16.4
b 16 18.6
endside
dash
hop snowS 24.4 28.2 23
life 24.4 28.2
endside
fill
prop Mountain_Large 37.15 16.73 20.74 1
prop Mountain_Large -10.18 19.79 14.16 1
prop Mountain_Large -11.92 -13.01 11.77 0
prop Mountain_Large -19.72 44.05 31.00 3
prop Mountain_Large -9.50 1.42 13.65 0
prop Mountain_Large -4.20 51.85 27.83 0
prop Mountain_Large 23.30 6.81 22.96 2
prop Mountain_Large -15.09 -6.88 13.67 0
prop Mountain_Large -17.33 27.54 29.57 2
prop Mountain_Large 10.57 51.03 25.04 3
prop Mountain_Large 29.42 6.07 17.72 1
prop Mountain_Large 6.26 -13.37 11.12 2
prop Mountain_Large -8.64 28.01 31.88 2
prop Mountain_Large 36.14 39.97 25.80 1
prop Mountain_Large 38.60 24.93 19.61 3
prop Mountain_Large 36.25 32.26 20.10 0
prop Mountain_Large 39.66 8.55 24.12 3
prop Mountain_Large -16.64 35.51 35.56 0
prop Mountain_Large 17.33 46.75 29.15 0
prop Mountain_Large -6.55 12.71 17.20 3
prop Mountain_Large -8.57 -5.12 13.19 0
prop Mountain_Large 8.41 -2.21 15.91 3
prop Mountain_Large 12.23 -11.61 14.19 2
prop Mountain_Large 17.00 6.09 19.27 2
prop Mountain_Large 14.67 -0.74 14.11 0
prop Mountain_Large -13.87 14.62 12.67 3
prop Mountain_Large 18.51 40.46 26.27 1
prop Mountain_Large 2.73 47.95 30.11 1
prop Mountain_Large 25.61 39.80 27.90 2
prop Mountain_Large 31.36 44.65 20.14 0
prop Mountain_Large -21.33 51.45 29.40 1
prop Mountain_Large 41.95 34.23 20.83 2
prop Mountain_Large -16.94 0.73 13.54 1
prop Mountain_Large -2.66 26.12 27.29 1
prop Mountain_Large 1.31 -9.85 12.77 0
prop Mountain_Large -11.93 51.82 28.83 1
prop Mountain_Large -14.45 7.11 10.12 0
prop Mountain_Large 8.95 44.95 26.42 2
prop Mountain_Large 34.77 2.99 18.47 2
prop Mountain_Large -4.36 -12.06 14.59 3
prop Mountain_Small -8.94 21.53 6.66 1
prop Mountain_Small -14.76 34.21 29.03 3
prop Mountain_Small -3.91 18.53 9.26 1
prop Mountain_Small 38.14 15.09 16.47 2
prop Mountain_Small 17.16 11.99 6.96 2
prop Mountain_Small -9.79 51.04 22.51 2
prop Mountain_Small 21.34 9.77 13.10 3
prop Mountain_Small 4.42 50.27 23.39 3
prop Mountain_Small -4.12 28.77 25.50 2
prop Mountain_Small 1.83 -11.44 6.19 1
prop Mountain_Small 17.47 37.31 18.11 3
prop Mountain_Small 9.17 -9.17 10.54 0
prop Mountain_Small -12.16 2.60 5.29 2
prop Mountain_Small -4.72 -11.00 5.11 2
prop Mountain_Small -1.19 48.76 24.25 0
prop Mountain_Small 24.97 41.69 22.17 0
prop Mountain_Small -2.63 22.10 8.72 1
prop Mountain_Small 39.96 25.04 17.64 0
prop Mountain_Small -19.99 36.44 28.31 1
prop Mountain_Small -6.79 7.55 8.18 0
prop Mountain_Small 28.59 6.38 11.68 3
prop Mountain_Small 16.50 44.14 21.25 3
prop Mountain_Small 5.86 -6.06 7.92 1
prop Mountain_Small 34.48 31.43 20.43 2
prop Mountain_Small 11.66 7.65 12.23 0
prop Mountain_Small 8.73 43.06 17.88 3
prop Mountain_Small 23.98 36.05 22.65 0
prop Mountain_Small -9.33 -6.25 9.82 0
prop Mountain_Small 30.14 38.67 15.09 2
prop Mountain_Small 28.54 10.10 12.34 3
prop Mountain_Small 36.41 8.57 14.30 0
prop Mountain_Small -5.85 -5.21 3.89 1
prop Mountain_Small 33.88 39.80 18.99 2
prop Mountain_Small -4.18 13.17 5.97 2
prop Mountain_Small 35.47 19.15 16.06 1
prop Mountain_Small 20.90 43.14 22.53 1
prop Mountain_Small 14.71 4.99 12.00 3
prop Mountain_Small -20.15 46.82 29.76 1
prop Mountain_Small 3.78 46.61 22.58 1
prop Mountain_Small -6.28 3.64 10.79 3
prop Mountain_Small -9.94 -2.22 2.55 1
prop Mountain_Small -14.52 48.18 29.29 2
prop Mountain_Small 40.39 20.67 13.83 0
prop Mountain_Small 8.05 48.77 22.21 2
prop Mountain_Small 12.37 44.59 18.43 0
prop Mountain_Small -0.94 -8.29 7.62 2
prop Mountain_Small -18.96 41.89 30.75 0
prop Mountain_Small 32.57 11.39 15.21 2
prop Mountain_Small -4.74 47.26 23.48 0
prop Mountain_Small -9.51 12.77 13.79 2
prop DECO_Fir_Tree 21.66 9.21 13.13 3
prop DECO_Fir_Tree_Big 17.07 26.67 10.89 2
prop DECO_Fir_Tree_Big 7.97 21.13 11.17 3
prop DECO_Fir_Tree 7.38 23.32 20.58 1
prop DECO_Fir_Tree -4.64 4.40 8.70 1
prop DECO_Fir_Tree -4.42 1.23 4.03 2
prop DECO_Fir_Tree_Big -0.14 49.87 24.54 1
prop DECO_Fir_Tree_Big -1.54 7.28 5.01 2
prop DECO_Fir_Tree_Big -5.32 -4.56 6.33 2
prop DECO_Fir_Tree 11.67 3.62 10.10 0
prop DECO_Fir_Tree 11.64 7.36 7.35 1
prop DECO_Fir_Tree_Big 21.19 11.81 15.72 0
prop DECO_Fir_Tree -3.29 14.85 8.63 0
prop DECO_Fir_Tree 19.50 26.11 12.59 1
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 6.98 -5.49 5.12 1
prop DECO_Fir_Tree 23.83 9.76 16.75 0
prop DECO_Fir_Tree -6.73 50.97 23.86 2
prop DECO_Fir_Tree -5.59 -8.82 4.74 1
prop DECO_Fir_Tree 29.37 36.56 17.28 0
prop DECO_Fir_Tree_Big 27.61 9.41 16.20 3
prop DECO_Fir_Tree_Big -7.96 32.65 21.40 2
prop DECO_Fir_Tree_Big 30.20 10.11 13.45 3
prop DECO_Fir_Tree -8.71 50.60 24.57 0
prop DECO_Fir_Tree 37.24 25.61 17.04 1
prop DECO_Fir_Tree -4.10 12.39 9.83 2
prop DECO_Fir_Tree_Big 37.05 17.63 13.88 1
prop DECO_Fir_Tree_Big -5.01 9.40 9.16 0
prop DECO_Fir_Tree -10.90 35.10 27.46 3
prop DECO_Fir_Tree -14.00 36.50 25.40 3
prop DECO_Fir_Tree -11.01 31.72 25.08 2
prop DECO_Fir_Tree_Big 8.22 1.70 9.94 0
prop DECO_Fir_Tree 34.63 19.11 16.59 1
prop DECO_Fir_Tree_Big -9.98 0.35 5.87 2
prop DECO_Fir_Tree 33.33 21.25 14.64 1
prop DECO_Fir_Tree 11.59 0.14 10.26 2
prop DECO_Fir_Tree 7.42 -0.62 7.12 2
prop DECO_Fir_Tree_Big -1.35 24.40 20.56 2
prop DECO_Fir_Tree_Big 34.98 22.77 15.33 2
prop DECO_Fir_Tree_Big -7.76 28.82 22.68 3
prop DECO_Fir_Tree_Big 14.11 2.65 6.46 3
prop Mountain_Large 52.57 17.08 17.30 3
prop Mountain_Large 50.24 26.70 29.22 0
prop Mountain_Large 49.43 35.84 21.28 0
prop Mountain_Large 46.82 42.10 25.26 0
prop Mountain_Large 41.23 48.54 20.63 2
prop Mountain_Large 35.82 54.74 25.68 1
prop Mountain_Large 31.26 56.41 21.19 0
prop Mountain_Large 20.76 63.66 25.50 3
prop Mountain_Large 13.46 62.73 21.04 0
prop Mountain_Large 6.56 63.11 20.96 2
prop Mountain_Large -3.07 62.67 25.34 1
prop Mountain_Large -8.80 59.67 16.72 2
prop Mountain_Large -14.47 56.23 21.05 3
prop Mountain_Large -21.34 48.21 16.09 0
prop Mountain_Large -26.54 41.84 15.84 2
prop Mountain_Large -28.44 36.92 23.29 0
prop Mountain_Large -33.40 24.90 29.71 0
prop Mountain_Large -34.72 20.63 14.97 3
prop Mountain_Large -33.80 11.80 15.37 2
prop Mountain_Large -28.24 2.86 24.39 3
prop Mountain_Large -27.53 -1.71 22.96 1
prop Mountain_Large -21.22 -13.02 26.35 1
prop Mountain_Large -15.02 -15.78 27.81 3
prop Mountain_Large -9.28 -22.78 22.33 3
prop Mountain_Large -2.72 -24.93 15.98 2
prop Mountain_Large 7.57 -23.33 22.46 1
prop Mountain_Large 15.88 -24.87 18.35 2
prop Mountain_Large 20.44 -24.55 17.48 0
prop Mountain_Large 28.18 -19.60 17.49 2
prop Mountain_Large 33.84 -15.29 18.53 2
prop Mountain_Large 39.79 -10.49 28.46 0
prop Mountain_Large 45.57 -4.20 25.37 3
prop Mountain_Large 51.30 3.72 25.71 1
prop Mountain_Large 52.69 12.06 27.35 0
prop Mountain_Large 60.00 16.11 31.42 3
prop Mountain_Large 63.24 33.09 37.45 3
prop Mountain_Large 60.12 43.33 26.71 0
prop Mountain_Large 49.65 53.87 27.64 2
prop Mountain_Large 43.29 62.58 38.75 2
prop Mountain_Large 27.24 69.01 24.13 0
prop Mountain_Large 17.74 71.47 35.99 2
prop Mountain_Large 1.26 70.12 39.50 0
prop Mountain_Large -7.83 72.08 40.32 0
prop Mountain_Large -23.80 63.24 36.53 3
prop Mountain_Large -32.49 52.96 30.25 0
prop Mountain_Large -35.02 44.00 34.23 1
prop Mountain_Large -44.32 32.27 40.82 2
prop Mountain_Large -39.91 19.58 35.24 1
prop Mountain_Large -42.55 7.36 33.19 0
prop Mountain_Large -38.59 -3.62 33.67 2
prop Mountain_Large -29.39 -16.43 41.76 1
prop Mountain_Large -19.05 -27.52 28.00 3
prop Mountain_Large -6.91 -29.29 25.12 1
prop Mountain_Large 3.57 -31.61 34.51 0
prop Mountain_Large 16.23 -31.84 26.48 3
prop Mountain_Large 32.44 -31.95 27.97 3
prop Mountain_Large 43.42 -24.90 41.62 0
prop Mountain_Large 52.59 -17.88 38.01 0
prop Mountain_Large 59.37 -4.61 37.11 1
prop Mountain_Large 57.97 3.51 41.52 2
woods 21 0 0 0
)PLAN",
// Door 12
R"PLAN(
level 604 like 302 time 780 face 0 name Drifting Ice
open
lamps 0.05
fences 0.1
base snow
look clearing
floor -2 -2 5 4 8 d5
a -1 1  1 1
b -2 -2  2 -2
look bare
hop iceL 0 3.6 8.4
ride Ice_Floe 0 6.2 8.6  0 9.4 8.6
hop iceL 1.6 12.2 9
sign e 1.6 12.7 9
ride Ice_Floe 4.2 13 9.2  7.2 13 9.2
a 0 3.6  1.6 12.2
row a 0 6.4 9.2  0 9.4 9.2 3
row b 4.4 13 9.8  7 13 9.8 2
look bare
floor 9 11 6 5 9.6 d6 ice
save 9.4 14
walk PolarBear 11 12 9.6  13.4 12 9.6
walk Penguin_Walk_Only 13.6 14 9.4  11.4 14 9.4
a 10 11  12 11  14 11.4  14 13  12 13.4  10 15
b 14 15  9 11
sign n 12.6 15.2 9.6
rise Ice_Floe 12 17.8 7.6 11
rise Ice_Floe 13 20.4 12.4 9
ride Ice_Floe_Big 12.6 23 11.6  9 24.6 11.6
sign w 13 21.2 12.6
row a 12 17.8 11  13 20.4 12.4 2
row a 12 23.4 12.4  10 24.4 12.4 2
line Raven_Elevator 10.4 20.4 14  15.4 20.4 14
floor 1 23 6 6 12 d8 ice
floor 1 29 6 3 13.6 d9
save 6 24.6
walk PolarBear 2.4 24.4 12  2.4 27.4 12
walk PolarBear_Quick 5.6 30.2 13.6  2 30.2 13.6
walk Penguin_Walk_Only 5 27.4 11.8  3.6 25.6 11.8
a 4 23.4  1.4 23.4  1 26  3 28  5.4 28  6 29.4  4 31  1.6 31
b 1 28  6 31
c 1 23
c 1 31
sign n 5.6 26.9 12
sign n 4.6 31.3 13.6
prop Snow_Fort 4 26.4 12 0
prop Snow_Fort 3.6 29.4 13.6 0
look bare
hop iceL 5 33.8 14.4
save 5 33.8
sign e 5.4 34.2 14.4
ride Ice_Floe 7.6 33.4 14.8  7.6 36 14.8
ride Ice_Floe 10.2 36.6 15.4  10.2 34 15.4
ride Ice_Floe 12.8 34 16  12.8 36.6 16
ride Ice_Floe 15.4 36.6 16.6  15.4 34 16.6
row a 7.6 34 15.4  7.6 35.6 15.4 2
row a 10.2 34.6 16  10.2 36.2 16 2
row a 12.8 34.6 16.6  12.8 36.2 16.6 2
row b 15.4 34.6 17.2  15.4 36.2 17.2 2
line Raven_Elevator 11.5 31.6 18.6  11.5 39 18.6
look clearing
floor 17 34 3 4 17 d11
save 18 35.4
a 17 37  19 34
b 19 37
look bare
cap A 21.4 34 18.2
cap B 24.2 33.3 19.4
rise Ice_Floe 27.4 34.2 18.4 22
cap A 29.2 31.8 22.2
sign s 29.7 31.8 22.2
cap A 28.6 29.4 23.4
ride Ice_Floe 28.4 26.8 23.8  28.4 23.6 23.8
hop iceL 28 20.8 24.4
a 21.4 34  24.4 33.2  29.2 31.8  28.6 29.4  28 20.8
row a 28.4 26 24.4  28.4 24 24.4 2
b 24.4 34  27.4 34.2
save 29.2 31.8
sign s 28.6 29.6 23.4
line Raven_Elevator 26 25 26.6  31 25 26.6
look bare
floor 24 14 7 5 25 d17 ice
save 28 18
walk PolarBear 29 15.4 25  26 15.4 25
walk PolarBear_Quick 25 17.2 25  25 14.6 25
a 29 17  30 15  27.6 14  26 16.6  24 14.4  24 18
b 30 14  30 18
c 27 18
sign s 24.4 14.2 25
prop Snow_Fort 27.4 16.4 25 1
look bare
ride Ice_Floe 25.6 11.6 25.4  25.6 8.6 25.4
hop iceL 24.4 6.2 26
rise Ice_Floe 26.6 4.6 25 28.4
save 24.4 6.2
sign e 24.7 5.7 26
row a 25.6 11.2 26  25.6 9 26 2
a 24.4 6.2
b 26.6 4.6
look clearing
floor 29 2 4 5 28.6 d20
exit 31 3 29.6
a 29 5  30 3
b 32 6
c 29 2
life 32 2.4
side
hop iceS -3 6.4 9.6
c -3 6.4
endside
side
hop iceS 20.4 39.6 18
b 20.4 39.6
endside
dash
hop iceL 25 24.8 25
life 25 24.8
endside
fill
prop Castle_Tower 35.20 4.40 30.40 0
prop Mountain_Large 24.65 -4.87 30.51 2
prop Mountain_Large -3.43 -13.89 5.01 3
prop Mountain_Large -5.22 18.87 7.45 3
prop Mountain_Large 33.06 -8.41 23.25 1
prop Mountain_Large 42.59 -6.80 27.21 1
prop Mountain_Large 17.72 48.47 12.92 1
prop Mountain_Large 14.46 -8.65 5.14 3
prop Mountain_Large 15.22 0.22 8.18 3
prop Mountain_Large -13.01 3.52 8.13 3
prop Mountain_Large -14.67 15.39 9.93 2
prop Mountain_Large 40.59 37.29 22.76 0
prop Mountain_Large -10.57 9.10 7.23 1
prop Mountain_Large 32.39 39.25 15.28 1
prop Mountain_Large 3.12 41.18 11.68 3
prop Mountain_Large 8.90 1.44 6.52 0
prop Mountain_Large 6.29 -7.71 7.17 2
prop Mountain_Large -6.50 29.42 10.50 3
prop Mountain_Large -17.51 9.06 9.36 1
prop Mountain_Large 39.77 7.28 26.59 3
prop Mountain_Large 44.24 21.45 21.55 2
prop Mountain_Large 27.79 48.74 12.68 1
prop Mountain_Large 37.01 21.56 26.66 1
prop Mountain_Large 33.75 45.33 12.55 2
prop Mountain_Large -16.69 -4.08 3.94 2
prop Mountain_Large -9.72 -10.01 9.13 0
prop Mountain_Large 35.66 28.64 21.88 2
prop Mountain_Small 22.44 -2.94 24.67 2
prop Mountain_Small 6.22 5.83 7.41 2
prop Mountain_Small 36.94 -4.92 26.57 3
prop Mountain_Small 15.63 41.40 16.53 3
prop Mountain_Small -7.02 14.05 7.06 1
prop Mountain_Small -5.99 3.53 9.50 1
prop Mountain_Small 19.74 16.65 17.37 3
prop Mountain_Small -5.43 23.78 5.94 3
prop Mountain_Small 14.10 28.39 7.05 2
prop Mountain_Small -10.52 5.67 9.17 0
prop Mountain_Small 14.78 5.68 9.76 1
prop Mountain_Small -8.65 0.60 1.26 2
prop Mountain_Small 35.62 39.71 13.60 3
prop Mountain_Small 40.28 15.12 18.90 3
prop Mountain_Small 5.84 43.63 15.58 0
prop Mountain_Small 37.63 27.61 21.13 2
prop Mountain_Small -8.38 36.34 10.07 1
prop Mountain_Small -3.70 11.76 3.65 2
prop Mountain_Small 41.62 8.72 26.97 3
prop Mountain_Small 21.91 21.79 24.75 0
prop Mountain_Small 40.76 1.31 24.69 1
prop Mountain_Small -0.87 -11.12 7.03 2
prop Mountain_Small 10.65 -4.12 7.18 3
prop Mountain_Small 40.12 -3.19 21.99 1
prop Mountain_Small -2.16 41.02 13.05 0
prop Mountain_Small 40.61 20.88 20.83 0
prop Mountain_Small 28.16 -6.39 23.68 1
prop Mountain_Small 34.72 36.13 19.86 2
prop Mountain_Small 26.55 42.67 16.69 3
prop Mountain_Small 10.50 30.01 9.70 3
prop Mountain_Small 37.91 6.18 26.07 2
prop Mountain_Small 8.48 -8.95 6.04 3
prop Mountain_Small 4.00 -7.09 5.19 2
prop Mountain_Small -4.78 35.98 5.76 0
prop Mountain_Small -6.10 -4.36 5.00 0
prop Mountain_Small 16.97 26.16 4.83 2
prop Mountain_Small 36.60 23.01 19.87 3
prop Mountain_Small 33.97 27.29 16.95 3
prop Mountain_Small 20.90 47.42 15.30 2
prop Mountain_Small -10.09 10.58 5.00 0
prop Mountain_Small 6.17 -1.98 5.47 2
prop Mountain_Small -4.71 17.27 8.91 1
prop Mountain_Small 35.20 17.78 19.98 0
prop Mountain_Small 35.38 31.58 16.39 3
prop Mountain_Small -0.24 37.25 7.19 3
prop Mountain_Small 2.12 40.20 12.22 3
prop Mountain_Small 12.25 45.43 10.02 2
prop Mountain_Small 37.21 12.81 23.19 0
prop Mountain_Small 15.18 0.75 5.14 2
prop Mountain_Small -6.84 27.40 8.99 2
prop Mountain_Small -4.40 30.29 10.29 3
prop Mountain_Small 18.52 10.57 2.94 1
prop DECO_Fir_Tree_Big 20.90 29.31 13.28 0
prop DECO_Fir_Tree 22.05 44.79 13.17 0
prop DECO_Fir_Tree 39.91 0.60 24.55 0
prop DECO_Fir_Tree 35.47 29.76 17.13 2
prop DECO_Fir_Tree_Big 14.66 7.70 5.57 0
prop DECO_Fir_Tree_Big 11.39 45.38 11.31 3
prop DECO_Fir_Tree_Big 10.12 20.86 8.90 3
prop DECO_Fir_Tree 40.09 9.32 25.25 0
prop DECO_Fir_Tree_Big 5.70 -0.19 4.96 1
prop DECO_Fir_Tree -11.10 3.95 7.54 0
prop DECO_Fir_Tree -1.89 24.36 8.14 3
prop DECO_Fir_Tree 0.94 -6.85 4.57 2
prop DECO_Fir_Tree 23.38 27.56 22.60 3
prop DECO_Fir_Tree 23.18 -1.62 24.31 3
prop DECO_Fir_Tree_Big 36.57 16.49 19.40 1
prop DECO_Fir_Tree -3.08 9.10 4.83 2
prop DECO_Fir_Tree 11.03 2.67 4.09 1
prop DECO_Fir_Tree 24.90 29.96 16.82 2
prop DECO_Fir_Tree_Big 15.87 41.88 13.72 3
prop DECO_Fir_Tree_Big 20.86 17.78 19.55 2
prop DECO_Fir_Tree_Big 34.35 -5.23 24.32 1
prop DECO_Fir_Tree 39.79 4.85 25.45 1
prop DECO_Fir_Tree 29.86 42.79 13.25 1
prop DECO_Fir_Tree 31.69 11.71 19.86 2
prop DECO_Fir_Tree_Big 1.40 -9.02 3.73 0
prop DECO_Fir_Tree_Big 32.34 38.89 15.16 0
prop DECO_Fir_Tree 14.33 3.97 6.87 0
prop DECO_Fir_Tree -9.50 -4.49 3.31 3
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 15.67 2.35 4.66 3
prop DECO_Fir_Tree 31.27 -3.52 26.12 1
prop DECO_Fir_Tree 13.93 29.77 13.65 3
prop DECO_Fir_Tree 16.70 10.25 7.15 2
prop DECO_Fir_Tree 8.17 2.46 5.36 0
prop DECO_Fir_Tree_Big -3.85 14.36 3.98 0
prop DECO_Fir_Tree 4.42 37.91 12.58 2
prop DECO_Fir_Tree_Big 27.12 38.77 13.79 3
prop DECO_Fir_Tree -8.26 3.53 4.28 3
prop DECO_Fir_Tree_Big -4.17 26.31 7.28 3
prop DECO_Fir_Tree 35.61 21.66 22.30 2
prop DECO_Fir_Tree_Big 5.58 7.24 4.18 3
prop DECO_Fir_Tree_Big 6.92 43.34 11.95 2
prop DECO_Fir_Tree 34.51 35.98 17.40 0
prop DECO_Fir_Tree 4.57 41.66 11.40 2
prop DECO_Fir_Tree 25.52 -4.13 22.68 2
prop DECO_Fir_Tree_Big -6.42 -1.14 3.14 3
prop DECO_Fir_Tree_Big 27.11 -0.61 24.32 0
prop DECO_Fir_Tree_Big -2.39 -9.39 5.21 2
prop DECO_Fir_Tree_Big 9.26 28.64 8.71 2
prop DECO_Fir_Tree 16.69 31.17 14.57 3
prop DECO_Fir_Tree_Big 3.78 9.14 4.29 1
prop DECO_Fir_Tree 37.22 0.74 24.98 1
prop DECO_Fir_Tree 36.23 10.11 23.64 1
prop DECO_Fir_Tree -5.85 23.38 6.21 1
prop DECO_Fir_Tree -5.60 3.45 3.77 1
prop DECO_Fir_Tree 32.16 21.13 19.45 0
prop DECO_Fir_Tree_Big -7.64 6.98 7.32 3
prop DECO_Fir_Tree 19.60 0.90 21.57 0
prop DECO_Fir_Tree 30.67 35.62 12.86 2
prop DECO_Fir_Tree 37.05 35.32 19.83 2
prop DECO_Fir_Tree 7.89 -3.67 2.99 3
prop DECO_Fir_Tree -4.39 17.99 9.35 3
prop DECO_Fir_Tree -6.56 20.26 7.67 1
prop DECO_Fir_Tree 20.66 14.76 21.95 0
prop DECO_Fir_Tree_Big 3.39 -4.83 5.27 2
prop DECO_Fir_Tree 15.09 18.46 6.64 2
prop DECO_Fir_Tree_Big 2.75 36.07 12.09 0
prop DECO_Fir_Tree 36.17 24.08 20.19 0
prop DECO_Fir_Tree_Big 2.46 4.50 2.54 3
prop DECO_Fir_Tree_Big 26.14 40.68 12.58 1
prop DECO_Fir_Tree_Big 0.42 14.74 4.81 3
prop DECO_Fir_Tree -3.28 32.32 9.66 3
prop DECO_Fir_Tree_Big 22.53 3.58 23.74 0
prop DECO_Fir_Tree -7.35 -5.63 5.75 0
prop DECO_Fir_Tree_Big 14.19 40.36 12.79 3
prop DECO_Fir_Tree_Big 19.79 42.64 13.80 1
prop DECO_Fir_Tree 18.99 20.46 21.22 0
prop DECO_Fir_Tree_Big 32.06 28.79 21.28 2
prop DECO_Fir_Tree_Big 31.99 23.62 20.92 1
prop DECO_Fir_Tree_Big 0.93 40.53 10.25 2
prop DECO_Fir_Tree 8.95 41.76 11.92 1
prop DECO_Fir_Tree_Big -10.08 11.13 7.31 3
prop DECO_Fir_Tree 19.56 12.19 22.29 0
prop DECO_Fir_Tree_Big 19.23 4.43 20.97 0
prop DECO_Fir_Tree_Big 22.47 42.74 14.16 1
prop DECO_Fir_Tree 12.10 27.56 6.88 0
prop DECO_Fir_Tree -7.57 9.38 6.00 0
prop DECO_Fir_Tree_Big 20.18 22.77 19.55 2
prop DECO_Fir_Tree_Big 19.73 26.10 20.89 1
prop DECO_Fir_Tree_Big 28.18 41.56 16.36 2
prop DECO_Fir_Tree_Big 16.90 43.83 12.36 2
prop DECO_Fir_Tree_Big 34.53 19.14 21.63 2
prop DECO_Fir_Tree 34.51 14.64 21.95 1
prop DECO_Fir_Tree_Big 28.93 10.06 20.75 1
prop DECO_Fir_Tree 35.70 -3.24 25.61 2
prop DECO_Fir_Tree 10.61 -0.86 5.66 1
prop DECO_Fir_Tree 33.68 -0.26 22.61 3
prop DECO_Fir_Tree_Big 25.09 38.55 12.45 3
prop DECO_Fir_Tree_Big 21.49 9.66 20.99 1
prop DECO_Fir_Tree 38.42 13.35 21.69 3
prop DECO_Fir_Tree_Big 18.84 45.73 13.07 3
prop DECO_Fir_Tree 0.35 37.21 9.50 3
prop DECO_Fir_Tree_Big 10.06 6.36 7.04 0
prop DECO_Fir_Tree -7.83 11.59 6.51 3
prop DECO_Fir_Tree_Big 7.91 -0.24 3.01 2
prop DECO_Fir_Tree -4.15 -7.36 5.02 0
prop DECO_Fir_Tree_Big 30.14 -5.35 23.04 3
prop DECO_Fir_Tree_Big 15.57 22.85 8.17 0
prop DECO_Fir_Tree_Big 6.09 18.89 6.25 2
prop DECO_Fir_Tree 27.24 44.63 14.33 1
prop DECO_Fir_Tree 30.89 40.59 13.18 3
prop DECO_Fir_Tree_Big 12.43 42.03 12.01 2
prop DECO_Fir_Tree_Big 17.15 40.27 11.90 2
prop DECO_Fir_Tree_Big 17.20 5.37 6.35 2
prop DECO_Fir_Tree_Big 8.84 18.34 5.37 2
prop DECO_Fir_Tree_Big 4.57 15.62 3.69 0
prop DECO_Fir_Tree_Big 25.45 43.16 14.70 0
prop DECO_Fir_Tree 5.11 4.60 5.14 0
prop DECO_Fir_Tree 15.06 45.54 13.33 2
prop DECO_Fir_Tree_Big 39.59 -1.93 23.84 3
prop DECO_Fir_Tree_Big 37.59 8.40 23.00 1
prop DECO_Fir_Tree 23.63 21.96 19.53 1
prop DECO_Fir_Tree_Big 31.61 -1.11 23.19 3
prop DECO_Fir_Tree 21.14 -1.93 20.84 1
prop DECO_Fir_Tree_Big 16.12 24.92 7.68 2
prop DECO_Fir_Tree -1.42 39.98 11.02 2
prop DECO_Fir_Tree_Big 36.19 37.14 16.80 2
prop DECO_Fir_Tree -3.39 37.77 8.91 1
prop DECO_Fir_Tree_Big 37.37 27.87 20.53 3
prop DECO_Fir_Tree -2.35 -4.61 5.30 0
prop DECO_Fir_Tree 24.90 2.63 19.71 1
prop DECO_Fir_Tree -10.64 7.48 4.52 2
prop DECO_Fir_Tree 10.22 31.02 10.71 2
prop DECO_Fir_Tree_Big 4.85 -8.19 4.77 2
prop DECO_Fir_Tree_Big -3.59 22.61 6.13 0
prop DECO_Fir_Tree 18.71 9.67 4.86 3
prop DECO_Fir_Tree 16.48 28.02 14.49 2
prop DECO_Fir_Tree_Big 19.85 6.99 23.88 0
prop DECO_Fir_Tree_Big 34.20 31.66 19.56 2
prop DECO_Fir_Tree_Big -3.26 20.40 8.49 0
prop DECO_Fir_Tree_Big 40.54 2.83 23.56 1
prop DECO_Fir_Tree_Big 35.29 33.98 19.10 0
prop DECO_Fir_Tree_Big -2.18 17.43 6.97 1
prop DECO_Fir_Tree_Big 1.28 16.64 4.47 0
prop DECO_Fir_Tree -3.23 30.27 11.01 3
prop DECO_Fir_Tree -5.81 33.02 8.60 3
prop DECO_Fir_Tree_Big 26.37 36.84 14.31 0
prop DECO_Fir_Tree 31.94 32.73 18.27 0
prop DECO_Fir_Tree 29.61 37.60 14.04 2
prop DECO_Fir_Tree -5.19 12.47 2.79 0
prop DECO_Fir_Tree_Big 6.60 9.20 5.30 3
prop DECO_Fir_Tree -5.68 28.53 9.42 0
prop DECO_Fir_Tree -6.48 25.47 6.74 1
prop DECO_Fir_Tree_Big 38.76 19.41 19.71 0
prop DECO_Fir_Tree 17.14 14.92 6.32 0
prop DECO_Fir_Tree_Big 37.86 22.36 19.79 3
prop DECO_Fir_Tree_Big 33.87 9.04 25.77 1
prop DECO_Fir_Tree_Big 7.04 16.73 5.70 2
prop DECO_Fir_Tree -6.26 -9.37 3.12 1
prop DECO_Fir_Tree -10.63 0.40 2.11 3
prop DECO_Fir_Tree -8.72 -7.39 3.31 2
prop DECO_Fir_Tree -1.31 34.76 10.86 3
prop DECO_Fir_Tree_Big 0.05 19.30 9.17 1
prop DECO_Fir_Tree 33.78 25.65 18.87 0
prop DECO_Fir_Tree 5.17 -3.06 5.25 0
prop DECO_Fir_Tree -5.66 -3.09 2.57 2
prop DECO_Fir_Tree_Big 29.16 -1.16 25.16 2
prop DECO_Fir_Tree_Big 8.90 44.39 9.41 3
prop DECO_Fir_Tree_Big 18.92 16.83 21.35 3
prop DECO_Fir_Tree_Big -7.70 1.50 2.77 1
prop DECO_Fir_Tree_Big 24.60 0.26 25.76 1
prop DECO_Fir_Tree 10.29 -3.47 3.56 0
prop DECO_Fir_Tree_Big 3.72 6.31 4.53 1
prop DECO_Fir_Tree_Big -1.60 13.17 4.86 2
prop DECO_Fir_Tree -5.23 15.85 3.39 1
prop DECO_Fir_Tree 27.67 -4.18 23.19 1
prop DECO_Fir_Tree 2.28 33.62 8.99 2
prop DECO_Fir_Tree_Big 18.28 29.61 13.89 3
prop DECO_Fir_Tree_Big 24.82 46.59 14.06 0
prop DECO_Fir_Tree_Big -10.54 -2.55 3.67 2
prop DECO_Fir_Tree 18.38 24.30 6.99 3
prop DECO_Fir_Tree -7.32 13.55 5.21 3
prop DECO_Fir_Tree_Big 38.97 11.13 25.04 1
prop DECO_Fir_Tree_Big 22.01 25.93 21.99 2
prop DECO_Fir_Tree_Big 7.88 38.97 11.72 2
prop DECO_Fir_Tree -3.52 34.98 9.55 3
prop DECO_Fir_Tree_Big 34.78 11.99 22.16 1
prop DECO_Fir_Tree_Big 39.65 7.12 24.34 0
prop DECO_Fir_Tree 22.52 1.16 22.95 0
prop DECO_Fir_Tree_Big -8.54 -0.35 2.72 1
prop DECO_Fir_Tree_Big 7.95 7.07 5.63 1
prop Mountain_Large 55.99 17.06 15.56 3
prop Mountain_Large 54.92 26.70 11.22 2
prop Mountain_Large 54.50 34.46 13.41 3
prop Mountain_Large 51.61 41.63 15.14 0
prop Mountain_Large 45.29 48.74 9.76 0
prop Mountain_Large 40.66 52.27 10.64 3
prop Mountain_Large 32.90 58.43 8.42 1
prop Mountain_Large 24.70 59.52 12.39 2
prop Mountain_Large 16.30 58.75 15.62 2
prop Mountain_Large 10.42 60.82 8.53 2
prop Mountain_Large -0.07 57.77 15.07 2
prop Mountain_Large -7.29 55.28 8.80 1
prop Mountain_Large -13.31 53.31 12.05 3
)PLAN",
R"PLAN(
prop Mountain_Large -17.70 48.06 17.76 1
prop Mountain_Large -19.80 42.91 16.53 2
prop Mountain_Large -28.58 32.42 13.63 2
prop Mountain_Large -27.17 24.24 10.88 1
prop Mountain_Large -31.23 18.92 10.48 0
prop Mountain_Large -29.57 8.01 11.77 3
prop Mountain_Large -27.43 1.02 14.93 1
prop Mountain_Large -22.31 -2.02 10.69 2
prop Mountain_Large -18.10 -9.39 10.67 2
prop Mountain_Large -11.76 -17.51 12.71 1
prop Mountain_Large -5.90 -21.06 8.14 1
prop Mountain_Large 4.40 -22.43 15.06 2
prop Mountain_Large 10.04 -26.82 6.82 3
prop Mountain_Large 17.97 -25.13 17.17 3
prop Mountain_Large 24.11 -21.36 7.91 3
prop Mountain_Large 34.35 -20.13 16.03 3
prop Mountain_Large 39.41 -15.39 17.16 0
prop Mountain_Large 44.39 -9.88 17.99 0
prop Mountain_Large 49.77 -5.03 16.60 2
prop Mountain_Large 55.01 2.29 9.11 0
prop Mountain_Large 55.60 11.96 8.40 0
prop Mountain_Large 69.75 16.25 22.96 0
prop Mountain_Large 64.76 28.72 27.37 2
prop Mountain_Large 61.23 39.80 16.05 0
prop Mountain_Large 51.61 52.55 16.82 1
prop Mountain_Large 44.13 63.26 17.82 1
prop Mountain_Large 31.80 70.34 28.99 0
prop Mountain_Large 21.20 72.07 16.42 0
prop Mountain_Large 6.35 72.58 28.76 2
prop Mountain_Large -7.31 64.78 25.77 1
prop Mountain_Large -13.28 61.19 20.65 3
prop Mountain_Large -26.32 52.66 20.37 2
prop Mountain_Large -32.53 45.02 15.90 3
prop Mountain_Large -36.38 33.58 23.83 0
prop Mountain_Large -40.54 16.57 14.41 0
prop Mountain_Large -34.28 2.68 16.92 2
prop Mountain_Large -34.80 -4.37 15.20 0
prop Mountain_Large -23.83 -19.43 25.14 1
prop Mountain_Large -17.28 -26.30 26.00 3
prop Mountain_Large -4.59 -30.61 21.83 0
prop Mountain_Large 10.38 -34.82 17.45 0
prop Mountain_Large 22.47 -32.87 29.86 2
prop Mountain_Large 30.15 -30.78 26.55 1
prop Mountain_Large 47.51 -26.32 25.10 2
prop Mountain_Large 52.02 -15.32 14.58 3
prop Mountain_Large 58.32 -7.83 26.17 1
prop Mountain_Large 62.84 3.22 20.31 1
woods 22 0 0 0
)PLAN",
