// The Advent calendar, Toy Works: one idea behind each door. Every level can be walked to its exit, and all its presents found, with the
// original run and double jump. Made with a drawing program: the numbers are cells of 3 m.
// Door 13
R"PLAN(
level 601 like 401 time 780 face 0 name Clockwork Street
open
lamps 0.12
fences 0.2
base stone
look yard
floor -1 -2 3 5 14 d10
a -1 0  1 0  -1 2  1 2
b 0 -2
look bare
cog n L R 0 6.6 7.2
hop pillar d11 0 10.6 15
row a 0 5.4 15  0 7.8 15 2
b 0 6.6
look yard
floor -1 12 3 3 15.4 d11
save 0 12.6
sign e 1.2 13 15.4
a 0 14
b 1 12
prop Nutcracker -1.2 -2.2 14 0
prop Nutcracker 1.2 -2.2 14 0
prop Nutcracker -1.2 14.3 15.4 2
floor 2 12 9 3 16 d11
floor 5 15 3 2 16 d11
walk Wintertroll 4 12.6 16  8 12.6 16
walk Wintertroll 8.6 14 16  4.6 14 16
on Toy_Block_B 6 15.6 18.85
b 6 15.6
a 3 13  5 14  7 12  9 13.4  10 13
c 7 16
cog e L L 14.6 13 9.2
row a 13.4 13 17  15.8 13 17 2
b 14.6 13
floor 18 11 4 4 17 d12
save 18.6 12.6
prop Nutcracker 10.2 11.8 16 3
prop Nutcracker 10.2 14.2 16 3
look works
base iron
walk Wintertroll 19.8 14.2 17  21.2 14.2 17
sign n 20.4 14.2 17
a 21 11
b 18 14
look bare
cog n L R 20 18.4 10.8
base stone
hop pillar d14 20 22.4 19.4
row a 20 17.2 18.6  20 19.6 18.6 2
look works
base iron
road 20.4 20 25 20 28 16 28 d13
save 20 26.2
hammer e 18 28 20.4
sign w 20.4 28.3 20.4
a 20 25  20 28  17 28
b 19 28
look bare
drum e M 12.6 28 21
line Raven_Elevator 12.6 25 24  12.6 31 24
row a 14 28 21  11.2 28 21 3
look yard
base stone
floor -1 24 10 10 20.6 d14
save 8 26.4
walk Wintertroll 6 29.6 20.6  2 29.6 20.6
walk Wintertroll 1 31.6 20.6  5 31.6 20.6
walk Yeti_Short 1.6 26 20.6  5 26 20.6
foe Snowman_Standing 0 32.4 20.6 e
walk Yeti_Little 7.4 32 20.6  7.4 29.4 20.6
on Toy_Block_A 3.4 27.8 23.45
on Toy_Block_C 6.6 30.8 23.45
on Toy_Block_B 1 29.8 23.45
pad Toy_Drum 0 25 22.5
side
hop snow d16 .4 22.6 27.4
c .4 22.6
endside
a 7 24.6  4 24.6  2.4 24.6  -1 27  -1 30  2 33  5 33  7 33  8 29
b 3.4 27.8  6.6 30.8  1 29.8
c -1 33
sign n 3.4 33.2 20.6
prop Nutcracker -1.2 24.2 20.6 1
prop Nutcracker 8.2 33.2 20.6 3
prop Nutcracker 8.2 24.2 20.6 3
look works
base iron
road 21.4 3 35 3 38 6 38 d15
stamp 3 37 21.4
save 3 35
sign e 3.4 38.3 21.4
a 3 36  5 38
look bare
drum e S 9.4 38 22
cog e L R 13.9 38 14.6
row a 8.4 38 22  10.4 38 22 2
b 13.9 38
look yard
base stone
floor 17 36 5 5 22.4 d16
save 17.4 38
walk Wintertroll 19.4 36.6 22.4  19.4 39.4 22.4
a 17 36  21 36
b 21 40
prop Nutcracker 17 40.2 22.4 2
look bare
hop snowS 22.44 38.45 23.80
a 22.44 38.45
hop snowS 23.84 37.27 25.15
a 23.84 37.27
hop snowS 25.67 37.40 26.50
a 25.67 37.40
hop snow 26.90 38.76 27.85
save 26.90 38.76
b 26.90 38.76
hop snowS 26.84 40.60 29.20
a 26.84 40.60
hop snowS 25.52 41.87 30.55
a 25.52 41.87
hop snowS 23.68 41.87 31.90
a 23.68 41.87
hop snowS 22.36 40.60 33.25
a 22.36 40.60
line Raven_Elevator 21.200000000000003 36.2 31  28.0 36.2 31
roof tower 24.6 39.6 35 0
exit 24.6 39.6 36
side
hop snowS -3.4 13.4 16.6
c -3.4 13.4
endside
side
hop snowS 9.4 9.4 17.6
c 9.4 9.4
endside
dash
hop snowS 15.8 23.4 21
life 15.8 23.4
endside
side
hop snowS 10.4 33.8 22
life 10.4 33.8
endside
fill
prop House_Deco_02 -4.71 3.83 9.41 1
prop House_Deco_03 -7.49 21.88 14.40 0
prop House_Deco_04 29.56 38.58 20.63 3
prop House_Deco_02 33.47 37.63 22.80 3
prop House_Deco_02 -0.86 16.90 8.96 3
prop House_Deco_05 12.13 5.20 11.76 2
prop House_Deco_02 5.79 -2.15 8.04 1
prop House_Deco_04 30.33 32.09 19.40 3
prop House_Deco_03 -6.91 38.37 13.25 1
prop House_Deco_03 -1.44 35.60 15.20 1
prop House_Deco_02 25.37 23.32 11.80 0
prop House_Deco_03 26.35 31.71 18.40 0
prop House_Deco_01 20.95 46.30 21.30 0
prop House_Deco_02 -3.64 37.93 15.10 1
prop House_Deco_02 2.64 7.37 9.16 1
prop House_Deco_02 2.14 43.57 15.22 0
prop House_Deco_01 30.73 44.74 21.40 3
prop House_Deco_01 19.71 32.05 14.73 0
prop House_Deco_04 -9.27 14.35 11.05 2
prop House_Deco_05 -6.46 -1.03 8.80 0
prop House_Deco_04 14.91 47.48 16.55 3
prop House_Deco_04 14.56 33.48 18.18 0
prop House_Deco_01 23.99 10.40 12.12 3
prop House_Deco_03 -2.23 20.60 13.90 1
prop House_Deco_02 15.54 5.43 12.47 0
prop House_Deco_03 16.50 20.69 13.90 3
prop House_Deco_04 -3.72 9.64 9.08 3
prop House_Deco_01 5.48 18.89 8.42 0
prop House_Deco_03 -1.48 -9.81 7.87 1
prop House_Deco_04 24.49 14.56 12.68 1
prop House_Deco_05 -8.43 10.92 12.39 1
prop House_Deco_02 -8.03 35.15 16.00 2
prop House_Deco_03 -7.16 18.66 10.69 0
prop House_Deco_05 10.59 23.10 13.33 3
prop House_Deco_01 5.69 44.71 15.80 1
prop House_Deco_03 10.94 43.96 17.83 1
prop House_Deco_02 23.01 17.54 11.11 3
prop House_Deco_05 15.34 16.86 9.16 0
prop House_Deco_01 32.76 42.23 21.40 3
prop House_Deco_03 -5.52 27.09 15.62 2
prop House_Deco_04 26.79 5.85 10.12 1
prop House_Deco_01 2.41 -8.30 6.62 0
prop House_Deco_02 -1.72 -6.00 9.53 1
prop House_Deco_03 15.62 9.14 12.68 3
prop House_Deco_05 28.40 13.76 11.04 1
prop House_Deco_04 6.16 -5.67 8.92 0
prop House_Deco_03 4.33 1.43 8.86 1
prop House_Deco_02 1.77 -4.81 9.41 2
prop House_Deco_04 -4.64 32.19 16.17 0
prop House_Deco_04 14.39 43.33 15.35 0
prop House_Deco_01 5.53 5.07 6.62 3
prop House_Deco_04 -6.11 -6.60 7.53 1
prop House_Deco_05 -0.98 39.87 14.64 0
prop House_Deco_01 19.18 7.65 10.32 3
prop House_Deco_02 27.85 9.87 10.22 2
prop House_Deco_03 -8.59 -4.40 8.99 3
prop House_Deco_01 23.38 29.65 15.42 3
prop House_Deco_05 11.65 1.87 10.89 0
prop House_Deco_02 22.03 3.60 11.99 1
prop House_Deco_02 28.00 25.92 13.91 0
prop House_Deco_01 18.72 43.21 17.00 1
prop House_Deco_05 11.74 20.05 15.00 2
prop House_Deco_02 4.55 40.77 15.05 3
prop House_Deco_01 -8.67 2.42 7.20 1
prop House_Deco_05 8.50 41.54 16.92 3
prop House_Deco_04 13.31 25.10 15.00 3
prop House_Deco_03 26.64 18.39 13.23 3
prop House_Deco_05 8.20 20.80 14.40 0
prop House_Deco_05 24.88 46.00 21.30 1
prop House_Deco_02 9.13 6.71 12.39 3
prop Smoke -4.71 3.83 13.00 1
prop Smoke -0.86 16.90 14.40 0
prop Smoke -6.91 38.37 19.60 3
prop Smoke 20.95 46.30 30.90 3
prop Smoke 30.73 44.74 28.20 3
prop Smoke 14.91 47.48 21.40 0
prop Smoke 15.54 5.43 16.00 2
prop Smoke -1.48 -9.81 13.00 2
prop Smoke -7.16 18.66 15.60 2
prop Smoke 23.01 17.54 17.50 2
prop Smoke 26.79 5.85 16.00 1
prop Smoke 28.40 13.76 16.00 0
prop Smoke -4.64 32.19 19.60 0
prop Smoke -0.98 39.87 20.40 3
prop Smoke 23.38 29.65 19.40 1
prop Smoke 18.72 43.21 21.40 2
prop Smoke 8.50 41.54 21.00 3
prop Smoke 24.88 46.00 29.55 2
prop DECO_Fir_Tree -3.96 1.11 11.51 0
prop DECO_Fir_Tree 12.43 31.00 13.70 1
prop DECO_Fir_Tree -3.70 16.19 15.33 1
prop DECO_Fir_Tree_Big 28.85 35.85 15.43 3
prop DECO_Fir_Tree 9.60 3.34 15.39 2
prop DECO_Fir_Tree 7.90 1.71 13.47 2
prop DECO_Fir_Tree -4.84 19.93 14.68 1
prop DECO_Fir_Tree -5.41 36.30 13.30 3
prop DECO_Fir_Tree 23.77 34.30 13.60 2
prop DECO_Fir_Tree -7.29 30.38 14.51 1
prop DECO_Fir_Tree 17.83 45.69 15.03 0
prop DECO_Fir_Tree 1.57 17.73 14.16 1
prop DECO_Fir_Tree 24.33 26.56 14.60 0
prop DECO_Fir_Tree 15.75 30.82 13.23 3
prop DECO_Fir_Tree -3.09 6.80 13.26 2
prop DECO_Fir_Tree 22.68 24.11 14.95 3
prop DECO_Fir_Tree_Big 30.97 36.34 14.81 1
prop DECO_Fir_Tree 28.27 44.92 14.30 0
prop DECO_Fir_Tree_Big 23.32 7.80 14.11 2
prop DECO_Fir_Tree -4.99 23.20 15.20 3
prop DECO_Fir_Tree -4.20 29.53 14.84 3
prop DECO_Fir_Tree_Big 13.84 21.33 15.30 0
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 11.75 40.89 13.59 1
prop DECO_Fir_Tree 29.62 42.59 15.46 2
prop DECO_Fir_Tree_Big 9.56 18.78 13.50 3
prop DECO_Fir_Tree 1.63 40.78 13.72 1
prop DECO_Fir_Tree_Big -7.15 24.57 14.86 1
prop DECO_Fir_Tree_Big 13.32 10.02 15.36 1
prop DECO_Fir_Tree -3.68 -4.55 13.21 0
prop DECO_Fir_Tree 25.43 7.99 13.74 1
prop DECO_Fir_Tree 13.78 7.43 15.31 3
prop DECO_Fir_Tree -6.04 6.10 13.33 1
prop DECO_Fir_Tree 17.08 32.89 14.62 1
prop DECO_Fir_Tree -2.04 42.39 14.95 2
prop DECO_Fir_Tree -5.58 16.01 15.04 1
prop DECO_Fir_Tree_Big 26.96 34.51 14.30 1
prop DECO_Fir_Tree 23.74 48.75 13.60 3
prop DECO_Fir_Tree 2.60 19.68 15.39 0
prop DECO_Fir_Tree 18.21 4.53 13.91 0
prop DECO_Fir_Tree 26.71 48.61 14.11 1
prop DECO_Fir_Tree 28.96 47.46 13.25 1
prop DECO_Fir_Tree 22.18 32.82 15.47 2
prop DECO_Fir_Tree -6.00 -3.88 13.12 1
prop DECO_Fir_Tree -5.86 11.86 15.30 3
prop DECO_Fir_Tree 7.89 -0.82 12.52 2
prop DECO_Fir_Tree -6.34 14.21 14.94 2
prop DECO_Fir_Tree 21.43 6.38 14.18 0
prop DECO_Fir_Tree_Big 26.12 28.98 15.36 2
prop DECO_Fir_Tree -3.93 -1.41 12.77 0
prop DECO_Fir_Tree 14.38 19.15 14.15 2
prop DECO_Fir_Tree_Giant -4.53 46.06 15.71 2
prop DECO_Fir_Tree_Giant 32.95 33.04 11.94 2
prop DECO_Fir_Tree_Giant 25.97 49.99 12.69 1
prop DECO_Fir_Tree_Giant -8.18 27.81 15.76 0
prop DECO_Fir_Tree_Giant 36.02 35.34 13.17 1
prop DECO_Fir_Tree_Giant -13.38 -2.50 13.66 0
prop DECO_Fir_Tree_Giant -9.46 32.55 11.30 2
prop DECO_Fir_Tree_Giant -12.92 31.78 15.65 3
prop DECO_Fir_Tree_Giant -8.67 40.33 12.60 1
prop DECO_Fir_Tree_Giant 28.71 29.14 13.37 3
prop DECO_Fir_Tree_Giant 1.19 50.87 11.15 3
prop DECO_Fir_Tree_Giant -9.61 18.79 13.49 0
prop DECO_Fir_Tree_Giant -12.33 25.32 12.08 2
prop DECO_Fir_Tree_Giant -9.21 7.87 13.21 0
prop DECO_Fir_Tree_Giant -11.89 0.59 10.77 3
prop DECO_Fir_Tree_Giant 22.59 49.48 15.28 2
prop DECO_Fir_Tree_Giant 17.91 4.44 11.06 0
prop DECO_Fir_Tree_Giant -4.22 18.99 12.75 3
prop DECO_Fir_Tree_Giant 32.22 9.42 15.90 1
prop DECO_Fir_Tree_Giant -5.18 -10.08 10.68 1
prop DECO_Fir_Tree_Giant 12.77 46.02 13.50 3
prop DECO_Fir_Tree_Giant -13.02 3.83 11.32 1
prop DECO_Fir_Tree_Giant 8.81 -8.63 11.42 1
prop DECO_Fir_Tree_Giant 14.03 -0.97 14.99 0
prop DECO_Fir_Tree_Giant 36.67 31.19 14.72 3
prop DECO_Fir_Tree_Giant -10.49 -8.28 9.21 0
prop DECO_Fir_Tree_Giant 30.46 17.15 12.64 0
prop DECO_Fir_Tree_Giant 32.43 50.56 14.50 3
prop DECO_Fir_Tree_Giant 5.97 48.51 15.23 3
prop DECO_Fir_Tree_Giant -5.75 6.17 12.85 0
prop DECO_Fir_Tree_Giant -0.48 43.76 13.72 1
prop DECO_Fir_Tree_Giant 31.77 21.06 11.92 1
prop DECO_Fir_Tree_Giant 34.46 44.49 12.42 1
prop DECO_Fir_Tree_Giant 18.40 0.40 15.47 1
prop DECO_Fir_Tree_Giant 10.83 49.56 13.71 2
prop DECO_Fir_Tree_Giant -12.37 12.47 14.92 2
prop Hill_01_Large 47.84 21.99 9.31 0
prop Hill_01_Large 46.85 29.17 6.11 2
prop Hill_01_Large 44.94 34.33 14.73 2
prop Hill_01_Large 39.13 42.65 11.48 3
prop Hill_01_Large 35.85 50.70 11.32 1
prop Hill_01_Large 29.44 55.99 8.63 2
prop Hill_01_Large 21.16 57.58 9.00 2
prop Hill_01_Large 15.13 60.60 11.42 0
prop Hill_01_Large 6.75 59.44 14.85 1
prop Hill_01_Large 1.35 56.15 13.44 0
prop Hill_01_Large -7.81 53.17 14.40 3
prop Hill_01_Large -13.54 47.58 13.07 0
prop Hill_01_Large -19.17 42.59 9.22 3
prop Hill_01_Large -21.79 36.01 11.79 3
prop Hill_01_Large -22.85 27.12 11.33 3
prop Hill_01_Large -24.53 18.62 12.07 0
prop Hill_01_Large -24.64 11.17 8.76 0
prop Hill_01_Large -23.02 5.73 14.89 1
prop Hill_01_Large -16.26 -5.00 6.73 2
prop Hill_01_Large -12.95 -8.15 11.08 1
prop Hill_01_Large -4.96 -16.76 6.87 1
prop Hill_01_Large 0.55 -16.91 6.73 1
prop Hill_01_Large 8.01 -19.62 8.44 1
prop Hill_01_Large 14.71 -19.83 8.43 1
prop Hill_01_Large 20.76 -16.07 11.92 1
prop Hill_01_Large 28.19 -15.86 6.57 2
prop Hill_01_Large 35.01 -10.25 13.93 1
prop Hill_01_Large 38.36 -5.69 7.03 3
prop Hill_01_Large 44.89 3.83 12.31 0
prop Hill_01_Large 44.12 12.37 12.35 3
prop Hill_01_Small 43.97 22.35 6.71 0
prop Hill_01_Small 41.53 30.75 11.52 2
prop Hill_01_Small 37.58 40.63 9.15 2
prop Hill_01_Small 31.98 47.37 6.20 3
prop Hill_01_Small 22.86 54.22 6.85 1
prop Hill_01_Small 13.14 54.07 12.15 1
prop Hill_01_Small 6.28 55.69 5.89 0
prop Hill_01_Small -3.58 49.86 12.22 0
prop Hill_01_Small -10.42 45.50 8.35 2
prop Hill_01_Small -16.66 37.81 12.03 1
prop Hill_01_Small -16.92 27.37 10.05 0
prop Hill_01_Small -18.36 15.00 11.15 1
prop Hill_01_Small -16.25 1.71 7.99 2
prop Hill_01_Small -13.47 -2.74 6.71 0
prop Hill_01_Small -6.51 -10.16 9.94 3
prop Hill_01_Small 3.47 -13.40 7.77 2
prop Hill_01_Small 14.75 -13.11 7.63 3
prop Hill_01_Small 22.98 -10.71 7.07 0
prop Hill_01_Small 29.09 -7.77 6.94 2
prop Hill_01_Small 34.88 0.37 11.74 1
prop Hill_01_Small 40.98 7.62 12.17 0
woods 23 0 0 0
)PLAN",
// Door 14
R"PLAN(
level 602 like 402 time 780 face 0 name Hammer Time
open
lamps 0.08
fences 0.15
base iron
look yard
base stone
floor -1 -2 3 4 12 d9
a -1 0  1 0
b 0 -2
look works
base iron
road 12 0 2 0 9 d9
hammer n 0 4 12
hammer n 0 7 12
row a 0 2.6 12  0 8.6 12 4
floor -1 10 3 3 12.6 d10
save 0 11
sign e 1.2 11.6 12.6
b -1 12
road 13.2 2 11 11 11 d10
stamp 3 11 13.2
stamp 5 11 13.2
stamp 7 11 13.2
hammer e 9.4 11 13.2
row a 2 11 13.2  8 11 13.2 4
b 10 11
look yard
base stone
floor 12 9 7 7 13.8 d11
save 12.4 12.8
walk Wintertroll 14 10 13.8  17 10 13.8
walk Wintertroll 17.6 14.4 13.8  14.4 14.4 13.8
walk Yeti_Little 15 12.2 13.8  17.4 12.2 13.8
on Toy_Block_D 14.2 12.4 16.65
a 12 9.4  15 11.2  18 9.4  18 12  17 15  13 15
b 14.2 12.4  18 15
c 12 15
sign n 15.4 15.2 13.8
look works
base iron
road 14.4 15 16 15 17 d11
buffer 15 18 14.4
road 14.4 15 19 15 19 d11
road 16.8 15 20 15 21 19 21 d13
save 15 20
row a 15 18 14.6  15 18 15.4 2
a 15 21  18 21
hammer e 17 21 16.8
buffer 20 21 16.8
road 16.8 21 21 21 21 d13
road 19.4 22 21 24 21 d14
b 21 21
sign e 16 21.4 16.8
sign n 22.6 24.8 21
sign w 3 18.4 27.2
a 22 21
b 24 21
sign n 24.2 21.3 19.4
look bare
fan 24 24.8 20
row a 23 24 20.2  25 25.6 20.2 2
line Raven_Elevator 20.6 24.8 23.2  27.4 24.8 23.2
look yard
base stone
floor 19 28 11 1 21.6 d15
floor 19 29 11 1 21.6 d15
floor 19 30 11 1 21.6 d15
floor 19 31 4 1 21.6 d15
floor 26 31 4 1 21.6 d15
floor 19 32 4 1 21.6 d15
floor 26 32 4 1 21.6 d15
floor 19 33 4 1 21.6 d15
floor 26 33 4 1 21.6 d15
floor 19 34 11 1 21.6 d15
floor 19 35 11 1 21.6 d15
floor 19 36 11 1 21.6 d15
save 24 28.6
walk Wintertroll_Auto_Big 20.4 30.4 21.6  20.4 34 21.6
walk Wintertroll 27.6 34 21.6  27.6 30.4 21.6
walk Wintertroll 22 35 21.6  26 35 21.6
walk Yeti_Short 28.4 29 21.6  28.4 32 21.6
a 21 29  27 29  29 28.6  29 33  28 35.6  26 34.4  22 34.4  19.4 36  19.4 32  22 31
b 29 36  19 28
c 19 36
c 29 28
sign w 19.2 33.6 21.6
base iron
floor 23 31 3 3 23.6 d17
b 23 32  25 32
c 24 32
look works
road 22.4 18 33 6 33 d15
save 17.4 33
hammer e 15.6 33 22.4
stamp 13 33 22.4
hammer e 11 33 22.4
stamp 9 33 22.4
stamp 7 33 22.4
row a 17 33 22.4  6 33 22.4 7
b 14 33
floor 3 32 3 3 23 d16
save 4 33
sign s 4.4 32 23
a 3 34
b 3 32
look works
road 23.6 4 31 4 30 d16
buffer 4 29 23.6
road 23.6 4 28 4 28 d16
road 26.2 4 27 4 25 d18
a 4 26
row b 4 29 23.6  4 29 24.6 2
look bare
drum n S 4 21.8 26.8
row a 4 22.8 26.8  4 20.8 26.8 2
look works
save 4 26.4
floor 3 16 3 3 27.2 d19
floor 4 19 1 1 27.2 d19
road 27.2 2 17 0 17 d19
hammer e 1.6 17 27.2
a 4 18  3 17
look yard
base stone
floor -5 15 5 5 28 d20
exit -3.6 17 29
a -1 19  -1 15
b -5 15
c -5 19
life -5 17
side
hop snowS -3.5 8.8 14
c -3.5 8.8
endside
side
hop snowS 11 17.2 16
b 11 17.2
endside
dash
hop snowS 13.4 30.2 23.6
life 13.4 30.2
endside
fill
prop House_Deco_03 19.21 42.66 15.24 2
prop House_Deco_01 0.36 28.32 16.62 2
prop House_Deco_05 3.33 4.58 2.98 1
prop House_Deco_01 -7.30 27.26 21.62 0
prop House_Deco_02 -9.36 8.88 8.58 3
prop House_Deco_01 7.69 24.02 12.80 2
prop House_Deco_05 -6.22 -4.70 2.63 1
prop House_Deco_03 -1.38 24.95 18.78 2
prop House_Deco_04 -11.17 5.72 8.86 0
prop House_Deco_04 -6.91 11.65 11.00 3
prop House_Deco_03 10.41 21.87 9.35 3
prop House_Deco_03 -5.25 2.88 2.64 1
prop House_Deco_05 25.13 10.65 5.99 1
prop House_Deco_04 11.44 37.12 15.57 1
prop House_Deco_04 33.43 24.31 15.36 3
prop House_Deco_01 37.71 25.93 13.36 0
prop House_Deco_04 32.65 37.89 14.61 2
prop House_Deco_02 2.67 42.42 17.85 2
prop House_Deco_02 35.65 35.16 13.07 3
prop House_Deco_02 -2.49 32.75 13.12 0
prop House_Deco_01 26.73 15.39 11.09 0
prop House_Deco_03 -5.76 35.48 14.98 3
prop House_Deco_01 8.82 40.37 17.06 1
prop House_Deco_01 22.77 15.81 7.79 2
prop House_Deco_02 -1.15 40.63 15.33 0
prop House_Deco_04 15.78 40.64 15.05 3
prop House_Deco_01 9.76 -3.34 3.15 1
prop House_Deco_05 -8.79 21.10 11.60 0
prop House_Deco_03 12.89 1.36 6.10 1
prop House_Deco_04 28.50 21.25 9.64 1
prop House_Deco_03 -4.31 28.99 14.73 1
prop House_Deco_04 15.50 26.74 11.99 3
prop House_Deco_04 7.70 14.88 11.00 3
prop House_Deco_05 -10.95 23.73 21.96 3
prop House_Deco_02 22.12 4.86 7.40 0
prop House_Deco_01 1.72 -6.41 2.17 0
prop House_Deco_05 36.04 29.92 15.64 0
prop House_Deco_02 17.48 3.11 3.87 0
prop House_Deco_02 -11.61 11.81 11.00 3
prop House_Deco_01 12.69 5.57 6.73 0
prop House_Deco_05 36.74 40.18 14.36 2
prop House_Deco_04 8.19 0.47 2.51 2
prop House_Deco_01 15.21 36.82 13.15 1
prop House_Deco_01 11.96 26.94 12.80 1
prop House_Deco_05 8.47 6.40 4.38 3
prop House_Deco_04 31.97 30.89 16.00 3
prop Smoke 19.21 42.66 20.60 3
prop Smoke -7.30 27.26 27.00 2
prop Smoke -6.22 -4.70 11.00 0
prop Smoke -6.91 11.65 27.00 2
prop Smoke 25.13 10.65 12.80 1
prop Smoke 37.71 25.93 20.60 0
prop Smoke 35.65 35.16 20.60 1
prop Smoke -5.76 35.48 22.00 2
prop Smoke -1.15 40.63 22.00 2
prop Smoke -8.79 21.10 27.00 0
prop Smoke -4.31 28.99 22.00 3
prop Smoke -10.95 23.73 27.00 1
prop Smoke 36.04 29.92 20.60 3
prop Smoke 12.69 5.57 12.80 0
prop Smoke 15.21 36.82 21.40 2
prop Smoke 31.97 30.89 20.60 1
prop DECO_Fir_Tree_Big 9.04 27.03 17.21 2
prop DECO_Fir_Tree 19.45 23.99 14.27 2
prop DECO_Fir_Tree -8.18 24.06 15.62 1
prop DECO_Fir_Tree -8.99 17.29 16.61 1
prop DECO_Fir_Tree_Big -2.96 22.43 17.30 3
prop DECO_Fir_Tree 27.53 40.17 17.04 2
prop DECO_Fir_Tree 25.24 18.16 15.82 2
prop DECO_Fir_Tree -7.34 1.08 10.83 1
prop DECO_Fir_Tree -7.84 15.81 15.05 3
prop DECO_Fir_Tree_Big 2.83 39.97 15.03 0
prop DECO_Fir_Tree_Big 22.80 42.64 15.21 2
prop DECO_Fir_Tree_Big 22.64 12.43 12.60 1
prop DECO_Fir_Tree_Big 32.38 40.83 16.73 2
prop DECO_Fir_Tree 29.34 41.49 17.20 1
prop DECO_Fir_Tree 33.09 27.98 16.24 0
prop DECO_Fir_Tree_Big -0.34 -7.71 11.19 2
prop DECO_Fir_Tree 21.64 40.13 15.49 3
prop DECO_Fir_Tree_Big -5.49 23.22 16.65 0
prop DECO_Fir_Tree_Big 3.60 -3.22 10.85 0
prop DECO_Fir_Tree 13.98 24.31 16.12 0
prop DECO_Fir_Tree 26.64 42.58 16.85 1
prop DECO_Fir_Tree -3.88 24.43 15.11 0
prop DECO_Fir_Tree 4.49 -0.75 10.00 2
prop DECO_Fir_Tree_Big 5.35 6.58 10.47 2
prop DECO_Fir_Tree 24.19 39.91 15.95 0
prop DECO_Fir_Tree_Big 8.14 17.57 14.36 0
prop DECO_Fir_Tree -4.13 0.69 10.45 1
prop DECO_Fir_Tree -2.11 35.53 17.02 0
prop DECO_Fir_Tree 31.85 26.18 15.54 0
prop DECO_Fir_Tree_Big 18.99 40.14 15.28 2
prop DECO_Fir_Tree 20.28 38.85 15.08 1
prop DECO_Fir_Tree_Big 6.35 3.82 10.52 0
prop DECO_Fir_Tree 27.34 23.43 17.11 1
prop DECO_Fir_Tree_Big -6.56 5.06 11.98 1
prop DECO_Fir_Tree 15.12 5.12 12.91 2
prop DECO_Fir_Tree_Big -9.60 13.50 15.51 1
prop DECO_Fir_Tree 3.26 7.58 9.25 1
prop DECO_Fir_Tree 4.15 1.33 11.28 0
prop DECO_Fir_Tree -4.46 -8.07 10.55 3
prop DECO_Fir_Tree 0.56 21.33 16.08 3
prop DECO_Fir_Tree -10.58 18.37 16.94 2
prop DECO_Fir_Tree_Big -2.89 26.88 15.88 0
prop DECO_Fir_Tree 20.16 7.01 12.92 3
prop DECO_Fir_Tree -11.28 14.50 15.07 1
prop DECO_Fir_Tree_Big 2.77 37.75 17.20 3
prop DECO_Fir_Tree -2.38 -8.81 9.31 1
prop DECO_Fir_Tree 16.91 5.59 12.78 3
prop DECO_Fir_Tree 33.08 34.47 17.34 3
prop DECO_Fir_Tree -3.59 -6.27 11.17 2
)PLAN",
R"PLAN(
prop DECO_Fir_Tree_Big 4.76 -6.93 10.65 3
prop DECO_Fir_Tree -4.41 11.55 11.99 1
prop DECO_Fir_Tree 6.80 -2.56 9.27 1
prop DECO_Fir_Tree -6.62 9.04 12.59 0
prop DECO_Fir_Tree 6.65 38.97 15.16 3
prop DECO_Fir_Tree_Big 22.16 8.60 11.77 2
prop DECO_Fir_Tree_Big 20.61 18.19 14.77 2
prop DECO_Fir_Tree 5.61 -4.73 10.15 3
prop DECO_Fir_Tree_Big -7.72 2.95 10.78 1
prop DECO_Fir_Tree_Big 8.71 37.68 15.62 1
prop DECO_Fir_Tree 7.33 27.98 16.37 2
prop DECO_Fir_Tree_Big 17.46 38.59 16.40 2
prop DECO_Fir_Tree 4.90 37.55 15.95 2
prop DECO_Fir_Tree 4.64 39.63 15.53 1
prop DECO_Fir_Tree 8.22 20.89 16.42 0
prop DECO_Fir_Tree_Big 34.94 27.65 15.81 1
prop DECO_Fir_Tree_Big -6.91 -1.64 9.17 2
prop DECO_Fir_Tree_Big -11.41 20.76 16.70 3
prop DECO_Fir_Tree 10.41 24.39 15.47 2
prop DECO_Fir_Tree_Big 14.25 3.53 11.62 3
prop DECO_Fir_Tree_Big 22.02 10.66 11.57 1
prop DECO_Fir_Tree_Giant -6.31 33.00 15.00 1
prop DECO_Fir_Tree_Giant -8.66 38.76 16.88 0
prop DECO_Fir_Tree_Giant 16.06 44.59 14.75 0
prop DECO_Fir_Tree_Giant 27.34 47.38 13.61 0
prop DECO_Fir_Tree_Giant 37.65 37.03 17.16 0
prop DECO_Fir_Tree_Giant 30.03 16.33 17.85 0
prop DECO_Fir_Tree_Giant 0.92 44.20 17.69 1
prop DECO_Fir_Tree_Giant 9.83 -7.67 9.54 2
prop DECO_Fir_Tree_Giant 29.67 11.77 14.82 1
prop DECO_Fir_Tree_Giant -11.55 26.70 16.81 0
prop DECO_Fir_Tree_Giant -10.56 18.16 17.96 0
prop DECO_Fir_Tree_Giant -6.32 25.02 17.09 1
prop DECO_Fir_Tree_Giant 19.92 -1.12 10.99 0
prop DECO_Fir_Tree_Giant 35.09 16.57 13.10 3
prop DECO_Fir_Tree_Giant 11.12 41.68 13.51 0
prop DECO_Fir_Tree_Giant 9.74 25.60 14.09 0
prop DECO_Fir_Tree_Giant -12.71 -5.04 10.76 0
prop DECO_Fir_Tree_Giant 23.58 -1.25 12.52 2
prop DECO_Fir_Tree_Giant 33.46 41.46 15.00 0
prop DECO_Fir_Tree_Giant 35.37 44.68 17.27 2
prop DECO_Fir_Tree_Giant 27.65 42.30 17.13 3
prop DECO_Fir_Tree_Giant -11.27 -8.50 8.32 1
prop DECO_Fir_Tree_Giant 36.63 22.50 16.82 2
prop DECO_Fir_Tree_Giant 15.89 -1.72 10.86 1
prop DECO_Fir_Tree_Giant 10.97 -0.22 13.18 0
prop DECO_Fir_Tree_Giant 21.92 43.88 15.34 3
prop DECO_Fir_Tree_Giant -14.47 8.06 12.97 3
prop DECO_Fir_Tree_Giant -12.78 -1.63 8.49 2
prop DECO_Fir_Tree_Giant 27.37 5.51 9.32 3
prop DECO_Fir_Tree_Giant 4.61 -9.75 7.34 2
prop DECO_Fir_Tree_Giant -2.97 44.38 15.31 3
prop DECO_Fir_Tree_Giant 6.74 44.04 16.37 2
prop DECO_Fir_Tree_Giant 1.11 -10.58 10.24 2
prop DECO_Fir_Tree_Giant -6.45 -7.29 10.68 2
prop DECO_Fir_Tree_Giant 22.96 2.43 10.26 2
prop DECO_Fir_Tree_Giant -12.72 15.34 13.99 3
prop Hill_01_Large 47.02 17.55 13.91 0
prop Hill_01_Large 45.95 26.78 7.18 0
prop Hill_01_Large 43.84 33.35 7.66 1
prop Hill_01_Large 40.69 40.00 10.05 3
prop Hill_01_Large 35.55 44.93 8.38 0
prop Hill_01_Large 28.45 50.62 11.99 2
prop Hill_01_Large 23.10 53.85 12.66 3
prop Hill_01_Large 14.50 57.86 11.62 3
prop Hill_01_Large 7.88 56.81 7.38 0
prop Hill_01_Large 1.31 52.77 13.87 2
prop Hill_01_Large -10.14 49.08 12.93 2
prop Hill_01_Large -12.84 48.05 13.62 0
prop Hill_01_Large -17.80 40.40 14.61 3
prop Hill_01_Large -21.65 33.73 8.74 0
prop Hill_01_Large -24.85 24.99 6.74 0
prop Hill_01_Large -24.65 17.15 7.22 3
prop Hill_01_Large -25.50 9.86 14.67 0
prop Hill_01_Large -24.73 3.92 13.05 2
prop Hill_01_Large -19.23 -3.43 13.02 3
prop Hill_01_Large -14.10 -7.99 14.45 1
prop Hill_01_Large -5.65 -14.46 7.51 2
prop Hill_01_Large -0.27 -19.89 11.14 1
prop Hill_01_Large 6.93 -18.97 9.56 2
prop Hill_01_Large 15.57 -18.86 9.65 0
prop Hill_01_Large 21.83 -19.00 14.78 1
prop Hill_01_Large 28.73 -15.12 13.67 3
prop Hill_01_Large 35.27 -11.03 14.00 3
prop Hill_01_Large 40.84 -4.78 7.33 0
prop Hill_01_Large 47.25 4.16 12.99 1
prop Hill_01_Large 47.51 10.63 6.33 0
prop Hill_01_Small 45.61 16.58 11.87 3
prop Hill_01_Small 43.23 27.68 8.87 0
prop Hill_01_Small 37.99 36.63 10.31 0
prop Hill_01_Small 30.86 43.95 12.83 3
prop Hill_01_Small 20.86 51.19 11.66 1
prop Hill_01_Small 11.53 50.63 9.66 0
prop Hill_01_Small 5.69 52.19 6.61 0
prop Hill_01_Small -7.15 48.53 6.56 2
prop Hill_01_Small -13.06 42.77 5.59 1
prop Hill_01_Small -18.30 35.07 9.48 1
prop Hill_01_Small -19.85 21.73 12.08 3
prop Hill_01_Small -20.48 14.68 6.22 3
prop Hill_01_Small -19.16 5.53 12.83 0
prop Hill_01_Small -10.82 -4.52 12.22 0
prop Hill_01_Small -5.27 -10.17 11.89 3
prop Hill_01_Small 2.57 -15.78 8.59 0
prop Hill_01_Small 14.01 -18.28 10.97 2
prop Hill_01_Small 20.74 -14.29 8.54 1
prop Hill_01_Small 31.68 -9.38 9.17 2
prop Hill_01_Small 37.63 0.09 11.90 2
prop Hill_01_Small 41.51 6.24 5.43 2
woods 24 0 0 0
)PLAN",
// Door 15
R"PLAN(
level 603 like 403 time 780 face 0 name Airship Ride
open
lamps 0.1
fences 0.2
base stone
look yard
floor -2 -2 5 5 18 d13
a -2 0  2 0  0 2
b -2 -2  2 -2
look bare
ride Airship 0 4.6 18.4  0 10.6 19.4
row a 0 5.6 19.6  0 9.8 20.4 3
look yard
floor -1 13 3 3 20 d14
save 0 13.6
sign e 1.2 14 20
a -1 15
b 1 15
look bare
swing e 1 5 14 20.4
hop pillar d15 9 14 21
swing e 1 13 14 21.4
row a 4 14 21.6  6 14 21.6 2
row a 12 14 22.6  14 14 22.6 2
a 9 14
line Raven_Elevator 9 10.8 24.6  9 17.2 24.6
look yard
floor 16 12 8 8 22 d15
save 16.4 14
walk Wintertroll 18 13 22  21.6 13 22
walk Wintertroll 22.4 17.6 22  18.6 17.6 22
walk Yeti_Little 20 15 22  22.4 15 22
on Toy_Block_C 18.2 16 24.85
on Toy_Block_B 21 16.2 24.85
a 17 12  20 12  23 12.4  23 16  21 19  18 19  16 18
b 18.2 16  21 16.2  23 19
c 16 19
sign n 20.4 19.2 22
look bare
ride Airship 20 21.8 22.4  20 26.6 24
hop pillar d18 20.4 29.4 25
save 20.4 29.4
sign e 20.9 29.9 25
ride Airship 22.8 30.6 25.2  28 30.6 26.4
ride Airship 28.6 33.4 27  28.6 38 28
row a 20 22.6 23.8  20 26 25 3
row a 23.6 30.6 26.6  27.4 30.6 27.6 3
row a 28.6 34 28.4  28.6 37.4 29.2 3
b 20.4 29.4
line Raven_Elevator 25.4 27.4 29  25.4 33.8 29
sign n 29.4 31.6 28
sign w 27.2 39.2 29.6
look yard
floor 25 40 8 6 28.6 d19
save 25.4 40.6
walk Wintertroll 27 42.2 28.6  31 42.2 28.6
walk Yeti_Short 31.4 44.4 28.6  27 44.4 28.6
foe Snowman_Standing 31.6 40.6 28.6 w
on Toy_Block_A 29.4 43.2 31.45
a 26 40  32 42  32 45  29 45  26 45  25 43
b 29.4 43.2  25 45
c 32 40
floor 21 41 3 3 29.6 d20
save 22 42
a 22 43
sign w 21 42.6 29.6
look bare
swing e 2 17.6 42 29.8
row a 16.6 42 31  18.6 42 31 2
hop pillar d20 13.6 42 30.4
b 13.6 42
rise Bauble_Float_Red 11.2 40.6 29.6 32
rise Bauble_Float_Gold 9 42.2 34 31
row a 11.2 40.6 32.6  9 42.2 34 2
line Raven_Elevator 10 37.8 35.4  10 45 35.4
look yard
floor 4 40 3 3 32.6 d22
save 5 41
sign s 5.4 39.8 32.6
a 4 42
b 4 40
look bare
ride Airship 5 37.2 33  5 30.8 34.4
row a 5 36.4 34.4  5 32.2 35.4 3
look yard
floor 3 25 5 4 35 d24
exit 5 26 36
a 3 28  7 28
b 7 25
c 3 25
life 7 26.4
side
hop snowS -3.4 12.6 21.4
c -3.4 12.6
endside
side
hop snowS 23.4 21.8 23
b 23.4 21.8
endside
dash
hop snowS 25 37 29.6
life 25 37
endside
side
hop snowS 13.6 38.8 31.4
c 13.6 38.8
endside
fill
prop House_Deco_03 33.25 32.97 18.57 1
prop House_Deco_04 -9.44 18.78 14.98 2
prop House_Deco_03 3.28 49.71 26.77 2
prop House_Deco_01 36.09 30.61 20.38 3
prop House_Deco_05 37.72 43.36 22.82 1
prop House_Deco_05 6.14 -7.14 10.10 2
prop House_Deco_05 6.48 21.14 19.00 2
prop House_Deco_04 30.08 25.29 16.71 0
prop House_Deco_04 12.02 19.31 16.67 1
prop House_Deco_01 22.78 4.87 16.66 0
prop House_Deco_03 5.27 10.92 12.93 3
prop House_Deco_03 -7.94 4.46 9.05 2
prop House_Deco_01 17.87 34.34 18.64 1
prop House_Deco_05 9.87 -1.45 12.22 2
prop House_Deco_05 4.65 3.41 10.77 0
prop House_Deco_03 39.75 35.75 21.25 3
prop House_Deco_04 32.46 53.16 20.95 0
prop House_Deco_04 -4.51 32.68 26.82 1
prop House_Deco_05 7.51 45.90 27.51 1
prop House_Deco_04 28.17 13.76 13.78 0
prop House_Deco_01 -3.68 38.20 25.58 3
prop House_Deco_02 -0.88 25.96 19.00 3
prop House_Deco_04 10.31 29.43 21.00 1
prop House_Deco_02 22.72 34.34 21.40 3
prop House_Deco_02 -1.95 20.59 14.26 3
prop House_Deco_05 13.09 31.48 21.40 2
prop House_Deco_03 17.04 26.73 16.13 3
prop House_Deco_01 20.74 49.47 22.08 3
prop House_Deco_05 -8.21 10.95 12.59 0
prop House_Deco_02 -7.91 -0.80 10.52 1
prop House_Deco_01 34.77 37.90 20.35 2
prop House_Deco_02 -0.24 -7.21 10.90 0
prop House_Deco_01 39.93 46.13 22.10 3
prop House_Deco_04 31.76 12.16 14.76 0
prop House_Deco_02 -9.13 -7.47 9.00 2
prop House_Deco_04 -11.72 11.66 16.23 1
prop House_Deco_01 19.96 37.67 21.40 3
prop House_Deco_05 1.95 18.20 11.51 1
prop House_Deco_04 8.84 7.50 15.98 1
prop House_Deco_05 17.81 47.12 24.20 0
prop House_Deco_04 -1.70 45.71 24.75 2
prop House_Deco_05 25.37 53.65 20.48 0
prop House_Deco_04 -3.36 5.03 10.46 1
prop House_Deco_02 16.36 30.85 17.16 3
prop House_Deco_01 -1.49 29.33 26.74 1
prop House_Deco_02 31.34 29.39 19.14 2
prop House_Deco_05 -1.45 34.74 24.45 0
prop House_Deco_03 27.07 20.48 15.28 0
prop House_Deco_02 -5.74 14.47 15.75 2
prop House_Deco_05 2.64 46.33 24.16 0
prop House_Deco_04 23.30 26.93 16.65 3
prop House_Deco_03 9.10 3.67 12.19 1
prop House_Deco_01 13.05 9.45 14.61 3
prop House_Deco_05 28.45 5.62 14.41 3
prop House_Deco_02 20.37 8.17 13.97 2
prop House_Deco_02 10.56 23.95 19.40 2
prop House_Deco_01 13.73 49.33 23.66 1
prop House_Deco_05 25.00 48.04 22.68 1
prop House_Deco_04 -3.59 -6.17 9.78 3
prop House_Deco_03 24.24 8.42 16.11 0
prop Smoke 33.25 32.97 24.00 1
prop Smoke 37.72 43.36 25.60 2
prop Smoke 12.02 19.31 19.00 3
prop Smoke 17.87 34.34 22.00 3
prop Smoke 32.46 53.16 25.60 1
prop Smoke -3.68 38.20 29.60 3
prop Smoke -1.95 20.59 17.00 2
prop Smoke -8.21 10.95 18.40 2
prop Smoke 39.93 46.13 25.60 0
prop Smoke 19.96 37.67 26.60 2
prop Smoke -1.70 45.71 29.60 0
prop Smoke -1.49 29.33 32.00 1
prop Smoke -5.74 14.47 18.40 1
prop Smoke 13.05 9.45 19.00 2
prop Smoke 13.73 49.33 27.40 0
prop Airship_Deco -9 20 30 1
prop Airship_Deco 12 24 34 0
prop Airship_Deco 36 22 36 1
prop Airship_Deco 14 33 40 2
prop Airship_Deco -6 36 42 1
prop Airship_Deco 40 44 40 0
prop DECO_Fir_Tree 10.93 37.30 19.73 1
prop DECO_Fir_Tree_Big 35.95 48.80 19.37 1
prop DECO_Fir_Tree 19.57 5.24 19.99 2
prop DECO_Fir_Tree_Big 13.24 24.74 21.04 2
prop DECO_Fir_Tree 0.77 22.52 21.41 3
prop DECO_Fir_Tree -6.23 -2.93 15.39 3
prop DECO_Fir_Tree_Big 15.81 7.66 19.94 2
prop DECO_Fir_Tree 2.88 21.05 21.39 3
prop DECO_Fir_Tree 27.33 23.06 19.24 2
prop DECO_Fir_Tree 2.77 -8.47 15.10 0
prop DECO_Fir_Tree 6.13 -3.15 16.77 0
prop DECO_Fir_Tree 26.23 16.53 19.55 2
prop DECO_Fir_Tree -3.66 25.99 19.08 3
prop DECO_Fir_Tree -7.53 8.52 19.62 1
prop DECO_Fir_Tree 12.12 21.81 20.70 2
prop DECO_Fir_Tree -7.34 -5.34 15.56 1
prop DECO_Fir_Tree -5.68 8.89 19.76 2
prop DECO_Fir_Tree -5.48 18.23 18.03 3
prop DECO_Fir_Tree 29.65 18.60 20.52 0
prop DECO_Fir_Tree 13.17 46.06 20.34 0
prop DECO_Fir_Tree -1.40 42.94 20.91 2
prop DECO_Fir_Tree 14.68 5.21 20.97 1
prop DECO_Fir_Tree 8.19 19.19 19.71 1
prop DECO_Fir_Tree 5.46 5.71 15.47 3
prop DECO_Fir_Tree_Big -7.89 16.54 20.04 1
prop DECO_Fir_Tree 14.58 35.61 21.25 2
prop DECO_Fir_Tree_Big -5.34 0.90 16.09 0
prop DECO_Fir_Tree_Big -5.55 2.91 16.23 3
prop DECO_Fir_Tree_Big 33.32 50.31 21.50 2
prop DECO_Fir_Tree_Big 25.51 6.33 21.37 3
prop DECO_Fir_Tree 29.30 51.83 19.70 1
prop DECO_Fir_Tree_Big 11.33 47.20 21.15 3
prop DECO_Fir_Tree 3.25 -5.38 17.45 3
prop DECO_Fir_Tree_Big 27.92 48.04 21.10 1
prop DECO_Fir_Tree 32.69 36.41 20.55 0
prop DECO_Fir_Tree_Big 6.82 0.36 15.20 1
prop DECO_Fir_Tree 27.48 8.32 20.06 1
prop DECO_Fir_Tree 11.10 11.64 19.41 1
prop DECO_Fir_Tree 8.17 -3.39 17.41 0
prop DECO_Fir_Tree_Big 8.58 32.11 20.68 2
prop DECO_Fir_Tree 14.42 33.56 21.25 2
prop DECO_Fir_Tree 19.34 32.38 21.42 2
prop DECO_Fir_Tree 32.40 48.31 20.98 2
prop DECO_Fir_Tree_Big 17.88 8.85 19.83 1
prop DECO_Fir_Tree 15.05 22.82 20.93 2
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 5.54 17.86 18.61 0
prop DECO_Fir_Tree_Big 5.06 7.63 15.44 3
prop DECO_Fir_Tree_Big 10.67 16.50 20.21 1
prop DECO_Fir_Tree 12.90 34.52 19.98 2
prop DECO_Fir_Tree_Big 5.05 -1.12 17.24 2
prop DECO_Fir_Tree 33.65 28.18 20.05 0
prop DECO_Fir_Tree 14.92 47.08 20.74 3
prop DECO_Fir_Tree 12.88 5.75 21.00 0
prop DECO_Fir_Tree_Big 11.45 45.19 19.45 0
prop DECO_Fir_Tree_Big 29.14 22.10 21.40 3
prop DECO_Fir_Tree 36.77 36.06 19.77 3
prop DECO_Fir_Tree 26.81 50.72 20.04 1
prop DECO_Fir_Tree 22.60 47.81 21.01 2
prop DECO_Fir_Tree 3.42 6.33 17.88 3
prop DECO_Fir_Tree 9.26 21.05 20.01 2
prop DECO_Fir_Tree -0.52 37.93 19.38 1
prop DECO_Fir_Tree_Big 17.62 36.82 20.66 2
prop DECO_Fir_Tree_Big 10.47 33.93 19.06 3
prop DECO_Fir_Tree 25.94 26.09 19.08 1
prop DECO_Fir_Tree_Big 1.79 33.60 20.09 0
prop DECO_Fir_Tree_Big 5.78 48.78 19.74 0
prop DECO_Fir_Tree 0.93 41.41 19.95 3
prop DECO_Fir_Tree 12.75 26.88 20.56 3
prop DECO_Fir_Tree -1.82 32.16 20.03 2
prop DECO_Fir_Tree -6.57 6.58 16.16 2
prop DECO_Fir_Tree_Giant 25.16 4.02 20.19 0
prop DECO_Fir_Tree_Giant 34.44 19.30 17.11 0
prop DECO_Fir_Tree_Giant -3.19 51.16 20.25 1
prop DECO_Fir_Tree_Giant 2.22 -10.09 17.76 3
prop DECO_Fir_Tree_Giant -3.96 -8.72 16.38 2
prop DECO_Fir_Tree_Giant 9.39 -9.18 13.34 3
prop DECO_Fir_Tree_Giant 37.90 39.86 20.31 0
prop DECO_Fir_Tree_Giant 19.88 2.29 17.09 1
prop DECO_Fir_Tree_Giant 8.35 0.42 14.05 1
prop DECO_Fir_Tree_Giant 30.28 21.10 21.58 1
prop DECO_Fir_Tree_Giant -6.09 35.98 20.75 1
prop DECO_Fir_Tree_Giant 6.49 54.98 18.50 1
prop DECO_Fir_Tree_Giant 18.52 51.73 17.59 1
prop DECO_Fir_Tree_Giant 6.00 48.63 18.62 2
prop DECO_Fir_Tree_Giant 37.28 54.37 19.02 0
prop DECO_Fir_Tree_Giant 32.95 14.97 19.39 1
prop DECO_Fir_Tree_Giant -14.66 2.29 13.10 1
prop DECO_Fir_Tree_Giant 28.86 17.69 18.55 2
prop DECO_Fir_Tree_Giant -8.23 21.36 15.89 2
prop DECO_Fir_Tree_Giant 35.51 50.81 18.51 1
prop DECO_Fir_Tree_Giant -5.71 -12.91 15.38 3
prop DECO_Fir_Tree_Giant -4.51 43.48 21.62 2
prop DECO_Fir_Tree_Giant -6.36 29.70 18.13 0
prop DECO_Fir_Tree_Giant 2.92 53.35 18.94 0
prop DECO_Fir_Tree_Giant -11.11 4.36 13.01 2
prop DECO_Fir_Tree_Giant 11.97 0.13 17.33 3
prop DECO_Fir_Tree_Giant 14.66 -1.96 17.04 2
prop DECO_Fir_Tree_Giant -8.03 46.72 20.27 0
prop DECO_Fir_Tree_Giant 35.97 11.64 21.36 3
prop DECO_Fir_Tree_Giant 28.64 55.11 17.22 0
prop DECO_Fir_Tree_Giant 7.30 -13.42 13.13 3
prop DECO_Fir_Tree_Giant 29.46 8.65 19.80 1
prop DECO_Fir_Tree_Giant 40.54 31.93 20.26 3
prop DECO_Fir_Tree_Giant 25.27 -0.66 19.63 2
prop DECO_Fir_Tree_Giant 0.28 50.79 17.34 3
prop DECO_Fir_Tree_Giant -4.38 21.42 16.79 0
prop DECO_Fir_Tree_Giant -14.39 -4.87 13.75 3
prop DECO_Fir_Tree_Giant 14.61 52.58 21.96 2
prop DECO_Fir_Tree_Giant 30.18 50.44 18.45 3
prop DECO_Fir_Tree_Giant -8.97 41.52 18.91 3
prop Hill_01_Large 52.18 21.57 17.82 1
prop Hill_01_Large 47.87 27.53 8.93 1
prop Hill_01_Large 46.58 36.95 15.58 3
prop Hill_01_Large 45.35 42.85 8.77 1
prop Hill_01_Large 40.52 51.12 13.94 1
prop Hill_01_Large 36.76 54.43 13.18 3
prop Hill_01_Large 30.92 56.41 16.09 0
prop Hill_01_Large 24.80 62.90 12.41 0
prop Hill_01_Large 18.66 65.58 8.14 3
prop Hill_01_Large 10.90 62.31 11.25 3
prop Hill_01_Large 5.47 65.82 13.72 1
prop Hill_01_Large -1.92 62.93 16.25 2
prop Hill_01_Large -6.21 59.48 12.47 1
prop Hill_01_Large -12.86 56.08 10.30 3
prop Hill_01_Large -15.18 50.15 11.11 1
prop Hill_01_Large -21.27 43.72 8.32 1
prop Hill_01_Large -24.31 34.69 12.02 3
prop Hill_01_Large -26.23 27.54 17.04 1
prop Hill_01_Large -25.08 19.85 13.42 3
prop Hill_01_Large -27.25 14.88 16.01 2
prop Hill_01_Large -21.80 5.43 12.11 2
prop Hill_01_Large -21.27 1.88 13.86 1
prop Hill_01_Large -18.48 -7.57 9.83 1
prop Hill_01_Large -12.14 -13.84 13.43 2
prop Hill_01_Large -5.83 -15.90 14.03 2
prop Hill_01_Large -0.47 -21.13 8.90 3
prop Hill_01_Large 5.89 -19.29 10.37 0
prop Hill_01_Large 13.02 -20.14 17.31 2
prop Hill_01_Large 19.70 -22.54 9.03 1
prop Hill_01_Large 23.62 -21.39 14.14 3
prop Hill_01_Large 30.32 -18.86 9.77 1
prop Hill_01_Large 37.17 -11.70 15.12 3
prop Hill_01_Large 40.92 -7.04 13.97 2
prop Hill_01_Large 43.54 -0.07 9.78 3
prop Hill_01_Large 46.81 4.48 8.06 2
prop Hill_01_Large 51.00 14.47 14.07 3
prop Hill_01_Small 47.62 21.15 7.55 1
prop Hill_01_Small 43.17 28.84 9.78 3
prop Hill_01_Small 39.93 40.07 11.91 0
prop Hill_01_Small 30.03 52.34 8.61 1
prop Hill_01_Small 21.02 58.64 14.14 0
prop Hill_01_Small 12.52 56.99 12.81 3
prop Hill_01_Small 5.06 60.51 10.56 1
prop Hill_01_Small -2.61 54.36 13.65 2
prop Hill_01_Small -8.23 53.75 14.51 3
prop Hill_01_Small -16.79 45.50 11.26 1
prop Hill_01_Small -18.02 34.29 13.62 3
prop Hill_01_Small -23.75 27.64 9.12 3
prop Hill_01_Small -19.39 17.61 7.31 3
prop Hill_01_Small -20.38 4.40 15.06 1
prop Hill_01_Small -14.98 -2.94 12.07 3
prop Hill_01_Small -12.30 -6.18 15.61 1
prop Hill_01_Small -2.69 -11.30 15.62 1
prop Hill_01_Small 6.04 -17.64 13.88 1
prop Hill_01_Small 14.43 -14.92 14.65 2
prop Hill_01_Small 23.14 -13.20 9.67 0
prop Hill_01_Small 28.27 -14.16 8.21 0
prop Hill_01_Small 36.18 -2.87 15.54 2
prop Hill_01_Small 42.66 3.28 10.63 1
prop Hill_01_Small 44.40 9.91 13.99 1
woods 25 0 0 0
)PLAN",
// Door 16
R"PLAN(
level 604 like 404 time 780 face 0 name Jack-in-the-Box
open
lamps 0.06
fences 0.2
base snow
look clearing
floor -2 -2 5 5 12 d9
a -2 0  2 0  0 2
b -2 -2  2 -2
look bare
on Toy_Block_B 0 4.2 13.4
on Toy_Block_C 1.6 5.8 15
on Toy_Block_D 0.2 7.6 16.4
prop Toy_Block_C 0 4.2 10.55 1
prop Toy_Block_D 0 4.2 7.70 2
prop Toy_Block_A 0 4.2 4.85 3
prop Toy_Block_B 0 4.2 2.00 0
prop Toy_Block_D 1.6 5.8 12.15 1
prop Toy_Block_A 1.6 5.8 9.30 2
prop Toy_Block_B 1.6 5.8 6.45 3
prop Toy_Block_C 1.6 5.8 3.60 0
prop Toy_Block_C 0.2 7.6 13.55 1
prop Toy_Block_D 0.2 7.6 10.70 2
prop Toy_Block_A 0.2 7.6 7.85 3
prop Toy_Block_B 0.2 7.6 5.00 0
prop Toy_Block_C 0.2 7.6 2.15 1
a 0 4.2  1.6 5.8  .2 7.6
look clearing
floor -1 9 3 2 17 d13
save 0 9.6
b -1 10
jack 0 11 17
floor -1 12 3 3 19.7 d16
row a 0 11 18.2  0 11 20 2
sign e 1.2 13 19.7
a -1 14
prop Nutcracker 1.2 14.2 19.7 2
prop Nutcracker -1.2 12 19.7 1
floor 3 11 9 8 20.8 d15
save 3.4 12.6
walk Hedgehog 5.4 12 20.8  9.4 12 20.8
walk Wintertroll 10.4 14 20.8  10.4 17 20.8
walk Wintertroll 5 17.4 20.8  8.4 17.4 20.8
on Toy_Block_C 7 14.6 23.65
pad Toy_Drum 4.6 15 22.7
side
hop snow d18 4.6 20.4 27.4
c 4.6 20.4
endside
a 4 11  7 11.6  10 11  11 13  11 18  8 16.2  6 18  3 17
b 7 14.6  11 11  3 18
c 7 14
sign e 11.2 15.6 20.8
prop Gift_Deco_Blue 12.80 17.00 22.60 1
prop Gift_Deco_Red 2.00 19.40 24.00 0
look bare
base snow
road 21.4 12 15 14 15 d15
jack 15 15 21.4
road 24.2 16 15 17 15 d18
jack 18 15 24.2
road 27 19 15 21 15 21 17 d21
save 16.6 15
save 21 15.4
row a 15 15 22.6  15 15 24.4 2
row a 18 15 25.4  18 15 27.2 2
b 13 15  20 15
sign n 21.3 16.8 27
on Toy_Block_A 21.4 19.2 28.4
on Toy_Block_B 23 21 29.8
on Toy_Block_C 21.6 22.9 31.2
on Toy_Block_D 19.6 24.2 32
prop Toy_Block_D 21.4 19.2 25.55 1
prop Toy_Block_A 21.4 19.2 22.70 2
prop Toy_Block_B 21.4 19.2 19.85 3
prop Toy_Block_C 21.4 19.2 17.00 0
prop Toy_Block_D 21.4 19.2 14.15 1
prop Toy_Block_A 21.4 19.2 11.30 2
prop Toy_Block_B 23 21 26.95 1
prop Toy_Block_C 23 21 24.10 2
prop Toy_Block_D 23 21 21.25 3
prop Toy_Block_A 23 21 18.40 0
prop Toy_Block_B 23 21 15.55 1
prop Toy_Block_C 23 21 12.70 2
prop Toy_Block_D 21.6 22.9 28.35 1
prop Toy_Block_A 21.6 22.9 25.50 2
prop Toy_Block_B 21.6 22.9 22.65 3
prop Toy_Block_C 21.6 22.9 19.80 0
prop Toy_Block_D 21.6 22.9 16.95 1
prop Toy_Block_A 21.6 22.9 14.10 2
prop Toy_Block_B 19.6 24.2 29.15 1
prop Toy_Block_C 19.6 24.2 26.30 2
prop Toy_Block_D 19.6 24.2 23.45 3
prop Toy_Block_A 19.6 24.2 20.60 0
prop Toy_Block_B 19.6 24.2 17.75 1
prop Toy_Block_C 19.6 24.2 14.90 2
prop Toy_Block_D 19.6 24.2 12.05 3
line Raven_Elevator 24.6 18 34  24.6 24 34
a 21.4 19.2  23 21  21.6 22.9  19.6 24.2
look clearing
floor 8 26 13 1 32.6 d23
floor 8 27 13 1 32.6 d23
floor 8 28 13 1 32.6 d23
floor 8 29 4 1 32.6 d23
floor 13 29 8 1 32.6 d23
floor 8 30 13 1 32.6 d23
floor 8 31 8 1 32.6 d23
floor 18 31 3 1 32.6 d23
floor 8 32 13 1 32.6 d23
floor 8 33 13 1 32.6 d23
floor 8 34 13 1 32.6 d23
floor 12 29 1 1 34.6 d25
floor 16 31 2 1 34.6 d25
save 19.4 26.6
walk Wintertroll_Auto_Big 13.6 27.6 32.6  17 27.6 32.6
walk Hedgehog_Giant 18.6 32.8 32.6  14 32.8 32.6
walk Wintertroll 10 32 32.6  10 28.4 32.6
foe Snowman_Standing 8.6 33.4 32.6 e
walk Yeti_Little 14.4 29.6 32.6  18.6 29.6 32.6
a 20 29  20 33  17 33.6  15 33.6  12 33.6  11 31  12 27  9 26.4  15 29  18 29
b 12 29  16.5 31  19 34
c 8 26
c 17 31
sign w 8.2 31 32.6
prop Nutcracker 20.2 34.2 32.6 2
prop Nutcracker 14 34.2 32.6 2
prop Nutcracker 8 29 32.6 1
look bare
pad Toy_Drum 6 30 32.6
pad Toy_Drum 3.6 31.4 34.2
pad Toy_Drum 1.2 30 35.8
row a 6 30.2 35.4  4.4 31 37.2 2
row a 3.4 31.2 37  1.8 30.4 38.6 2
b 1.2 30
line Raven_Elevator 3.6 27.8 39  3.6 34.6 39
look clearing
floor -4 28 4 4 37 d27
save -1.6 30
a -4 28
b -4 31
sign s -2 28.2 37
jack -2 27 37
floor -4 23 4 4 39.7 d30
exit -3 24.4 40.7
row a -2 27 38.2  -2 27 40 2
a -1 25
b -1 23
c -4 26
life -4 23
side
hop snowS -4.4 11.8 21.4
c -4.4 11.8
endside
dash
hop snowS 17.6 19 28
life 17.6 19
endside
side
hop snowS 23.4 14 28.8
c 23.4 14
endside
fill
prop Gift_Deco_Red 22.31 41.55 27.83 0
prop Gift_Deco_Red 22.00 8.26 22.86 2
prop Gift_Deco_Blue -6.08 19.51 32.65 0
prop Gift_Deco_Red 24.30 32.26 25.94 3
prop Gift_Deco_Red -6.89 5.04 5.77 1
prop Gift_Deco_Red 8.61 39.45 26.27 3
prop Gift_Deco_Blue 16.10 42.21 24.65 2
prop Gift_Deco_Red 23.44 26.12 23.79 1
prop Gift_Deco_Red 10.92 1.62 6.24 0
prop Gift_Deco_Blue 24.95 9.99 19.50 1
prop Gift_Deco_Red -9.21 -3.75 6.28 3
prop Gift_Deco_Blue 9.13 -6.22 7.49 0
prop Gift_Deco_Red -7.51 10.38 17.52 3
prop Gift_Deco_Blue 5.91 0.59 7.71 1
prop Gift_Deco_Blue -8.31 -7.73 2.05 3
prop Gift_Deco_Red -9.06 24.97 36.29 3
prop Gift_Deco_Red 18.70 10.53 21.26 1
prop Gift_Deco_Red -12.95 23.00 35.67 1
prop Gift_Deco_Red 28.11 16.77 21.49 3
prop Gift_Deco_Red 12.70 7.56 12.80 0
prop Gift_Deco_Blue -5.28 -6.85 6.38 0
prop Gift_Deco_Red -6.85 -1.59 4.71 1
prop Gift_Deco_Blue 14.10 21.33 22.52 2
prop Gift_Deco_Red 5.92 7.25 12.01 3
prop Gift_Deco_Red 5.18 41.89 28.43 3
prop Gift_Deco_Blue -12.04 10.41 12.46 0
prop Gift_Deco_Blue -6.29 37.51 32.63 3
prop Gift_Deco_Red -8.61 34.07 28.29 1
prop Gift_Deco_Red 4.79 -7.39 4.17 0
prop Gift_Deco_Red 30.05 12.88 20.73 2
prop Gift_Deco_Blue 3.36 36.59 24.26 0
prop Gift_Deco_Red -1.71 37.76 28.43 2
prop Gift_Deco_Blue 30.76 8.92 21.69 1
prop Gift_Deco_Red -9.09 15.87 15.90 0
prop Gift_Deco_Blue 26.06 6.38 21.63 1
prop Gift_Deco_Red 28.58 30.48 25.17 2
prop Gift_Deco_Red 18.00 6.21 11.15 2
prop Gift_Deco_Blue -2.51 -10.62 2.15 0
prop Gift_Deco_Red 30.55 24.03 22.34 1
prop Gift_Deco_Blue 9.37 22.45 22.97 2
prop Toy_Block_C -8.67 6.72 14.83 1
prop Toy_Block_B 25.55 23.49 25.15 3
prop Toy_Block_D 8.60 -2.60 6.29 1
prop Toy_Block_D -3.78 18.55 35.24 3
prop Toy_Block_B -9.20 20.97 31.84 2
prop Toy_Block_B 9.39 4.53 16.37 3
prop Toy_Block_A -8.27 2.73 5.63 1
prop Toy_Block_A 2.89 24.19 33.09 3
prop Toy_Block_B 11.56 39.00 24.04 3
prop Toy_Block_D 1.26 20.65 16.42 1
prop Toy_Block_D 2.18 -8.81 7.73 3
prop Toy_Block_C 14.93 9.75 12.81 3
prop Toy_Block_A 28.79 19.19 20.51 0
prop Toy_Block_A -10.98 29.60 27.35 2
prop Toy_Block_D 23.41 37.85 28.38 2
prop Toy_Block_D -6.38 17.02 16.64 3
prop Toy_Block_B -3.15 6.45 10.56 0
prop Toy_Block_B 5.84 4.10 3.71 1
prop Toy_Block_A -8.11 30.61 31.54 2
prop Toy_Block_A 0.94 -5.25 1.37 3
prop Toy_Block_A 3.66 27.70 27.48 3
prop Toy_Block_C 25.56 34.41 25.67 0
prop Toy_Block_A -3.09 35.55 31.60 2
prop Toy_Block_B -2.84 -6.97 3.02 0
prop Toy_Block_C -10.35 12.57 14.90 1
prop Toy_Block_C -5.47 -4.19 7.04 3
prop Toy_Block_B 15.89 37.93 24.51 3
prop Toy_Block_B 5.73 38.00 25.73 1
prop Toy_Block_A 27.03 27.12 25.27 3
prop Toy_Block_C 5.74 23.19 17.67 0
prop Nutcracker 5.28 -3.61 7.24 1
prop Nutcracker -7.22 22.57 35.91 2
prop Nutcracker 19.15 37.93 29.47 3
prop Nutcracker 27.73 9.97 25.16 1
prop Nutcracker -5.56 1.15 6.76 3
prop Nutcracker 0.52 36.74 32.01 1
prop Nutcracker 25.65 29.57 28.76 3
prop Nutcracker 26.13 19.16 24.97 1
prop Nutcracker -0.67 17.80 14.85 1
prop Nutcracker -6.09 34.28 31.44 2
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 7.85 4.07 9.43 0
prop DECO_Fir_Tree 19.93 36.63 23.21 3
prop DECO_Fir_Tree_Big -7.87 12.66 19.84 3
prop DECO_Fir_Tree 5.14 35.13 22.38 3
prop DECO_Fir_Tree -6.64 28.05 23.35 1
prop DECO_Fir_Tree -3.91 -8.15 9.83 0
prop DECO_Fir_Tree 6.33 -7.07 9.31 3
prop DECO_Fir_Tree 26.46 17.62 23.28 0
prop DECO_Fir_Tree -9.21 25.98 21.78 2
prop DECO_Fir_Tree_Big -9.49 8.29 20.36 0
prop DECO_Fir_Tree 10.87 6.66 20.00 2
prop DECO_Fir_Tree 12.02 38.64 22.81 3
prop DECO_Fir_Tree_Big -2.00 37.13 22.18 1
prop DECO_Fir_Tree 7.11 6.15 19.68 0
prop DECO_Fir_Tree -2.64 33.87 21.28 3
prop DECO_Fir_Tree -7.90 15.85 19.05 1
prop DECO_Fir_Tree_Big 20.08 11.03 22.24 0
prop DECO_Fir_Tree_Big -6.72 22.62 23.15 2
prop DECO_Fir_Tree 17.04 12.31 22.55 3
prop DECO_Fir_Tree_Big -10.88 32.25 21.83 3
prop DECO_Fir_Tree_Big 14.42 6.14 20.14 1
prop DECO_Fir_Tree -8.58 -0.14 11.34 3
prop DECO_Fir_Tree 20.88 39.91 21.13 2
prop DECO_Fir_Tree -9.05 33.79 21.09 2
prop DECO_Fir_Tree 5.63 4.00 9.99 0
prop DECO_Fir_Tree -0.51 17.65 19.72 0
prop DECO_Fir_Tree 4.86 38.89 22.29 2
prop DECO_Fir_Tree 8.30 8.18 19.01 1
prop DECO_Fir_Tree_Big 15.40 39.12 23.01 1
prop DECO_Fir_Tree 5.12 -3.10 10.13 2
prop DECO_Fir_Tree_Big -3.65 8.75 15.32 1
prop DECO_Fir_Tree 25.48 31.94 21.85 3
prop DECO_Fir_Tree -7.52 30.19 23.46 1
prop DECO_Fir_Tree_Big 2.05 33.90 21.02 3
prop DECO_Fir_Tree 3.02 38.55 22.90 2
prop DECO_Fir_Tree 29.71 21.30 23.33 2
prop DECO_Fir_Tree 16.18 7.55 18.28 2
prop DECO_Fir_Tree -5.43 1.00 9.61 0
prop DECO_Fir_Tree 13.07 7.35 17.85 1
prop DECO_Fir_Tree_Big 28.21 18.25 22.71 2
prop DECO_Fir_Tree_Big 25.90 8.35 22.85 1
prop DECO_Fir_Tree_Big 7.82 37.57 22.59 2
prop DECO_Fir_Tree 14.42 21.68 22.41 0
prop DECO_Fir_Tree 25.81 35.08 22.76 1
prop DECO_Fir_Tree 7.76 -2.74 9.53 2
prop DECO_Fir_Tree 0.96 -6.16 9.20 3
prop DECO_Fir_Tree 2.78 26.61 22.25 1
prop DECO_Fir_Tree_Big 12.00 21.33 19.58 1
prop DECO_Fir_Tree_Big -7.67 5.75 10.71 3
prop DECO_Fir_Tree_Big 12.03 36.76 23.03 3
prop DECO_Fir_Tree -5.63 18.99 23.40 3
prop DECO_Fir_Tree_Big -3.63 6.46 15.91 1
prop DECO_Fir_Tree_Big 3.03 24.28 22.77 3
prop DECO_Fir_Tree -7.44 18.42 23.03 2
prop DECO_Fir_Tree 23.44 9.41 22.01 2
prop DECO_Fir_Tree -8.23 -3.17 10.89 2
prop DECO_Fir_Tree_Big 27.75 23.83 23.09 3
prop DECO_Fir_Tree 28.29 14.53 21.85 0
prop DECO_Fir_Tree -2.28 18.24 17.87 1
prop DECO_Fir_Tree 10.97 40.54 23.27 2
prop DECO_Fir_Tree -5.88 4.10 9.59 2
prop DECO_Fir_Tree -0.91 -7.73 11.11 1
prop DECO_Fir_Tree_Big -8.23 2.86 11.10 2
prop DECO_Fir_Tree_Big 5.36 24.07 22.31 3
prop DECO_Fir_Tree_Big 7.06 40.56 21.71 1
prop DECO_Fir_Tree 23.11 27.86 22.99 2
prop DECO_Fir_Tree_Big 6.12 -0.87 11.17 2
prop DECO_Fir_Tree_Big 25.03 10.72 22.45 2
prop DECO_Fir_Tree_Big 2.44 22.19 21.84 1
prop DECO_Fir_Tree_Big 7.25 1.34 10.36 1
prop DECO_Fir_Tree_Big 19.04 21.36 21.98 1
prop DECO_Fir_Tree 18.35 9.05 21.05 0
prop DECO_Fir_Tree 26.77 26.58 21.33 1
prop DECO_Fir_Tree -9.66 10.47 19.71 0
prop DECO_Fir_Tree 4.59 25.92 22.45 1
prop DECO_Fir_Tree 23.03 39.37 22.38 0
prop DECO_Fir_Tree 23.11 36.74 23.17 2
prop DECO_Fir_Tree -3.83 4.04 9.04 1
prop DECO_Fir_Tree_Big -5.44 34.04 23.24 2
prop DECO_Fir_Tree 23.76 29.62 21.05 2
prop DECO_Fir_Tree_Big -2.59 -5.08 9.53 1
prop DECO_Fir_Tree 3.55 -6.78 10.99 2
prop DECO_Fir_Tree 16.38 37.61 21.11 3
prop DECO_Fir_Tree 18.29 38.38 23.32 3
prop DECO_Fir_Tree 21.68 37.99 22.41 2
prop DECO_Fir_Tree_Big 28.60 9.65 22.40 0
prop DECO_Fir_Tree_Big 16.01 10.13 21.03 3
prop DECO_Fir_Tree -6.51 14.06 19.96 0
prop DECO_Fir_Tree_Big -6.48 8.89 20.64 2
prop DECO_Fir_Tree 25.44 23.33 22.96 3
prop DECO_Fir_Tree_Big 4.88 40.68 22.73 0
prop DECO_Fir_Tree_Big 2.95 34.98 20.85 3
prop DECO_Fir_Tree_Big 6.37 6.89 19.11 2
prop DECO_Fir_Tree_Big 23.61 6.47 20.96 0
prop DECO_Fir_Tree_Big 6.23 -3.27 9.47 2
prop DECO_Fir_Tree_Big 27.87 9.40 21.59 1
prop DECO_Fir_Tree_Big 14.74 22.10 20.39 3
prop DECO_Fir_Tree_Big 24.67 27.42 20.80 3
prop DECO_Fir_Tree_Big 7.00 38.63 20.07 3
prop DECO_Fir_Tree_Big 8.14 -6.36 7.27 2
prop DECO_Fir_Tree_Big 5.71 4.27 10.79 2
prop DECO_Fir_Tree_Big 28.95 25.68 22.47 3
prop DECO_Fir_Tree_Big 16.13 9.27 16.68 1
prop DECO_Fir_Tree_Big -8.26 26.08 22.17 0
prop DECO_Fir_Tree_Giant -6.25 -13.58 10.24 3
prop DECO_Fir_Tree_Giant -11.40 34.93 20.60 0
prop DECO_Fir_Tree_Giant 1.16 36.60 22.31 1
prop DECO_Fir_Tree_Giant -7.09 41.68 19.32 2
prop DECO_Fir_Tree_Giant -9.44 39.00 23.59 3
prop DECO_Fir_Tree_Giant -14.45 29.93 21.80 0
prop DECO_Fir_Tree_Giant -14.26 24.69 20.70 2
prop DECO_Fir_Tree_Giant -10.40 12.01 20.58 2
prop DECO_Fir_Tree_Giant 21.98 45.65 22.41 2
prop DECO_Fir_Tree_Giant 9.60 -10.09 9.67 0
prop DECO_Fir_Tree_Giant 13.64 40.28 20.90 0
prop DECO_Fir_Tree_Giant 31.80 26.81 20.79 3
prop DECO_Fir_Tree_Giant 7.87 41.22 20.48 3
prop DECO_Fir_Tree_Giant 2.69 -9.08 10.87 2
prop DECO_Fir_Tree_Giant 33.17 22.72 19.98 1
prop DECO_Fir_Tree_Giant 24.03 8.58 22.59 0
prop DECO_Fir_Tree_Giant 27.66 34.06 23.66 2
prop DECO_Fir_Tree_Giant -14.61 -2.01 9.41 2
prop DECO_Fir_Tree_Giant -15.36 15.50 19.42 2
prop DECO_Fir_Tree_Giant 20.12 7.05 22.12 2
prop DECO_Fir_Tree_Giant 29.40 3.84 20.95 1
prop DECO_Fir_Tree_Giant 25.88 42.29 19.48 1
prop DECO_Fir_Tree_Giant 28.75 8.14 21.61 3
prop DECO_Fir_Tree_Giant 28.18 27.05 20.29 1
prop DECO_Fir_Tree_Giant -13.74 4.34 16.72 3
prop DECO_Fir_Tree_Giant -8.77 -6.50 8.99 0
prop DECO_Fir_Tree_Giant 5.97 44.25 22.36 3
prop DECO_Fir_Tree_Giant -2.82 -11.26 7.12 1
prop DECO_Fir_Tree_Giant -9.38 0.42 11.00 0
prop DECO_Fir_Tree_Giant 12.17 0.65 10.95 1
prop DECO_Fir_Tree_Giant -8.93 17.38 20.20 3
prop DECO_Fir_Tree_Giant 28.41 20.58 19.22 1
prop DECO_Fir_Tree_Giant -4.45 39.04 19.64 1
prop DECO_Fir_Tree_Giant 23.12 3.73 19.17 3
prop DECO_Fir_Tree_Giant -9.39 23.37 20.18 2
prop DECO_Fir_Tree_Giant 17.62 45.33 23.47 0
prop DECO_Fir_Tree_Giant 12.99 -3.37 8.66 1
prop DECO_Fir_Tree_Giant -4.52 -7.32 10.52 0
prop DECO_Fir_Tree_Giant 13.62 45.05 20.47 3
prop DECO_Fir_Tree_Giant 15.65 7.83 17.57 2
prop Hill_01_Large 42.17 16.98 10.97 3
prop Hill_01_Large 41.84 21.03 14.49 3
prop Hill_01_Large 38.41 31.51 16.15 2
prop Hill_01_Large 37.26 35.99 16.47 2
prop Hill_01_Large 33.26 41.96 12.64 0
prop Hill_01_Large 28.29 47.44 17.74 0
prop Hill_01_Large 23.06 50.07 16.64 0
prop Hill_01_Large 18.97 52.05 8.85 1
prop Hill_01_Large 12.38 53.02 12.75 0
prop Hill_01_Large 6.68 55.44 16.95 1
prop Hill_01_Large 0.96 50.75 8.91 1
prop Hill_01_Large -6.84 48.50 10.33 0
prop Hill_01_Large -10.82 45.64 10.71 1
prop Hill_01_Large -16.92 41.83 17.53 0
prop Hill_01_Large -19.46 35.81 8.31 2
prop Hill_01_Large -20.32 29.77 11.69 0
prop Hill_01_Large -25.21 21.85 13.39 2
prop Hill_01_Large -25.44 17.09 15.15 1
prop Hill_01_Large -22.34 9.65 8.75 0
prop Hill_01_Large -21.95 3.32 12.33 2
prop Hill_01_Large -18.60 -3.65 14.29 3
prop Hill_01_Large -15.11 -8.19 13.07 1
prop Hill_01_Large -11.46 -14.11 8.70 3
prop Hill_01_Large -6.61 -19.41 13.11 0
prop Hill_01_Large 0.23 -20.21 13.88 0
prop Hill_01_Large 5.16 -21.75 14.11 2
prop Hill_01_Large 12.90 -23.48 16.47 2
)PLAN",
R"PLAN(
prop Hill_01_Large 16.55 -19.78 16.17 1
prop Hill_01_Large 22.68 -19.62 12.09 1
prop Hill_01_Large 29.40 -14.33 9.17 0
prop Hill_01_Large 32.85 -8.90 17.52 3
prop Hill_01_Large 35.84 -5.22 17.40 0
prop Hill_01_Large 41.36 2.64 15.46 3
prop Hill_01_Large 39.89 8.09 13.68 3
prop Hill_01_Small 38.20 16.91 12.69 3
prop Hill_01_Small 37.36 23.92 15.57 1
prop Hill_01_Small 33.38 35.46 7.53 2
prop Hill_01_Small 27.85 40.57 15.94 2
prop Hill_01_Small 22.63 45.28 10.32 0
prop Hill_01_Small 16.62 50.48 15.61 0
prop Hill_01_Small 7.88 49.16 15.21 3
prop Hill_01_Small -1.55 45.11 10.41 1
prop Hill_01_Small -7.26 42.20 14.94 3
prop Hill_01_Small -13.68 39.13 11.50 2
prop Hill_01_Small -15.72 29.35 13.04 1
prop Hill_01_Small -20.11 21.93 11.41 2
prop Hill_01_Small -21.00 11.51 12.53 0
prop Hill_01_Small -16.94 4.86 8.62 2
prop Hill_01_Small -14.90 -4.95 11.08 3
prop Hill_01_Small -7.37 -13.98 9.56 3
prop Hill_01_Small -0.59 -14.15 12.39 1
prop Hill_01_Small 7.98 -18.05 13.31 2
prop Hill_01_Small 15.32 -15.80 10.83 2
prop Hill_01_Small 24.05 -13.68 14.57 2
prop Hill_01_Small 27.22 -9.24 12.03 2
prop Hill_01_Small 34.38 0.63 11.14 3
prop Hill_01_Small 34.65 4.10 10.83 2
woods 26 0 0 0
)PLAN",
