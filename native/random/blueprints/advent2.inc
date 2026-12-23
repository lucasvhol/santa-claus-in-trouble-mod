// The Advent calendar, Whispering Woods: one idea behind each door. Every level can be walked to its exit, and all its presents found, with the
// original run and double jump. Made with a drawing program: the numbers are cells of 3 m.
// Door 5
R"PLAN(
level 601 like 201 time 720 face 0 name Toadstool Bounce
open
lamps 0.04
fences 0.2
base grass
look clearing
floor -2 -2 5 5 12 d9
pad Toadstool 0 2 13
a -1 0  1 0
b -2 -2  2 -2
row a 0 2.3 15.6  0 3.6 18 2
floor -1 5 3 3 17 d13
save 0 5.6
a -1 7  1 7
look bare
pad Toadstool_Tall 0 9.4 17.4
pad Toadstool_Tall 1.4 12.8 19.6
pad Toadstool_Tall -.4 16.2 21.8
row a 0 9.8 20.4  1 12.2 22.4 2
row a 1.2 13.6 22.6  .2 15.4 24.6 2
row b -.4 16.6 25  -.4 18 26 2
look clearing
floor -2 20 4 3 25.4 d19
sign e 1.3 20.4 25.4
a -2 22  0 22
prop Toadstools_Small -1.6 0.6 12 2
prop Toadstools_Small 1.7 -1 12 2
prop Toadstools_Small -0.7 6.6 17 0
prop Toadstools_Small 0.7 5.3 17 3
prop Toadstools_Small -1.7 21.3 25.4 1
prop Toadstools_Small 1 22.3 25.4 0
floor 3 18 9 8 23.6 d17
save 3.4 21.4
walk Hedgehog 5.6 19.4 23.6  9 19.4 23.6
walk Hedgehog 10.4 23.6 23.6  6 23.6 23.6
walk Yeti_Little 9.6 20.6 23.6  9.6 24.4 23.6
a 4 19  6 18  9 18  11 19  11 22  10 25  8 25  5 25  3.6 23  6.8 21.4
b 3 25  11 25
pad Toadstool 5.4 21.4 24.6
pad Toadstool 8.4 24 24.6
side
hop treeS d9 6.8 26.7 28.8
c 6.8 26.7
endside
floor 12 20 2 3 22.8 d16
save 12.6 21
prop Toadstools_Small 3.6 20.4 23.6 1
prop Toadstools_Small 4.6 24.6 23.6 0
prop Toadstools_Small 10.6 18.6 23.6 2
prop Toadstools_Small 11 24 23.6 3
prop Stone_D 4.40 22.40 23.80 1
prop Stone_D 10.40 21.60 23.80 3
look bare
pad Toadstool_Tall 15.8 21.6 22.4
pad Toadstool_Tall 18.2 19.4 21.4
pad Toadstool_Tall 20.6 21.8 20.4
pad Toadstool_Tall 23 19.6 19.4
line Raven_Elevator 17 17.4 26  17 24 26
line Raven_Elevator 21.8 24 24  21.8 17.4 24
row a 16.4 21.2 26  17.8 19.8 26 3
row a 18.8 20 25  20.2 21.4 25 3
row a 21.2 21.2 24  22.6 20 24 3
b 15.8 21.6  18.2 19.4  20.6 21.8  23 19.6
look clearing
floor 25 18 3 4 18 d13
save 26 19.4
a 25 21  27 18
prop Toadstools_Small 25.4 18.4 18 0
prop Toadstools_Small 27.3 21 18 1
look bare
pad Toadstool_High 28.9 19.88 18.8
row a 28.9 19.88 21.2 28.9 19.88 22.8 2
hop snow 30.46 18.28 23.6
a 30.46 18.28
save 30.46 18.28
pad Toadstool_High 32.54 18.26 24.4
row b 32.54 18.26 26.799999999999997 32.54 18.26 28.4 2
hop snow 33.83 20.0 29.4
a 33.83 20.0
pad Toadstool_High 33.56 22.05 30.2
row b 33.56 22.05 32.6 33.56 22.05 34.2 2
hop snow 31.66 23.09 35.2
a 31.66 23.09
save 31.66 23.09
pad Toadstool_High 29.66 22.53 36
row b 29.66 22.53 38.4 29.66 22.53 40 2
hop treeB d32 31.4 20.6 41
save 31.4 20.6
sign e 32.0 19.6 41
line Raven_Elevator 28.0 17.6 33  34.8 17.6 33
pad Toadstool_Tall 34.8 19.4 37.4
pad Toadstool_Tall 38 18 32
pad Toadstool_Tall 41 16.4 26.8
row a 33.4 20 42  34.6 19.4 40.4 3
row a 36 18.8 39.8  37.6 18.2 36.4 3
row a 39.2 17.4 35  40.8 16.6 31.4 3
look clearing
floor 43 11 8 7 23.4 d17
save 44 15
walk Wintertroll 45.6 12.4 23.4  48.6 12.4 23.4
walk Hedgehog 49 15.6 23.4  46.6 15.6 23.4
walk Hedgehog 46 14 23.4  49.6 14 23.4
a 44 12  47 11.4  50 12  50 15  48 17  45 17
b 43 11  50 17
c 50 11
base snow
floor 51 13 2 3 24.4 d18
floor 53 12 4 4 25.6 d19
exit 55 13.6 26.6
c 56 12
life 56 15
a 54 15  53 12
prop Toadstools_Small 43.6 16.6 23.4 0
prop Toadstools_Small 49.6 11.6 23.4 1
prop Toadstools_Small 47.4 17.3 23.4 3
prop Stone_D 47.40 13.20 23.60 2
prop Stone_D 45.00 13.40 23.60 1
prop Toadstools_Small 56.35 13.5 25.6 3
prop Toadstools_Small 56.03 14.27 25.6 1
prop Toadstools_Small 55.23 14.68 25.6 0
prop Toadstools_Small 54.33 14.54 25.6 1
prop Toadstools_Small 53.73 13.91 25.6 3
prop Toadstools_Small 53.73 13.09 25.6 1
prop Toadstools_Small 54.33 12.46 25.6 1
prop Toadstools_Small 55.23 12.32 25.6 0
prop Toadstools_Small 56.03 12.73 25.6 0
side
hop treeS d9 -4.4 8.4 17.4
c -4.4 8.4
endside
side
hop treeS d9 20.6 17 22
life 20.6 17
endside
fill
prop Cut_Trunk -1.76 -8.61 16.99 0
prop Cut_Trunk 32.12 9.78 28.64 0
prop Cut_Trunk 7.08 12.07 21.70 2
prop Cut_Trunk 63.63 16.35 30.48 2
prop Cut_Trunk 38.65 25.50 35.11 3
prop Cut_Trunk 35.89 30.97 38.64 3
prop Cut_Trunk 52.79 6.50 25.53 0
prop Cut_Trunk 45.18 2.60 26.54 2
prop Cut_Trunk 1.01 32.29 26.86 2
prop Cut_Trunk 9.01 5.97 15.62 3
prop Cut_Trunk 15.40 31.83 22.90 3
prop Cut_Trunk 64.74 12.82 26.69 3
prop Cut_Trunk -10.48 12.52 23.14 0
prop Cut_Trunk -7.95 -1.37 12.82 2
prop Cut_Trunk 9.40 9.32 30.45 2
prop Cut_Trunk 18.15 12.81 28.01 1
prop Cut_Trunk 37.12 6.26 22.47 0
prop Cut_Trunk 13.34 33.58 25.96 3
prop Cut_Trunk 62.75 18.98 31.00 2
prop Cut_Trunk 27.69 9.61 22.81 2
prop Cut_Trunk 38.22 11.06 28.47 1
prop Cut_Trunk 6.64 1.92 18.45 2
prop Cut_Trunk -4.07 27.54 30.39 2
prop Cut_Trunk -11.76 6.19 18.58 1
prop Cut_Trunk -10.94 1.13 15.44 0
prop Cut_Trunk 60.59 16.37 33.45 3
prop Mushroom_Big_A 24.28 26.39 13.48 0
prop Mushroom_Big_A 49.76 21.85 20.27 3
prop Mushroom_Big_A -6.38 -7.24 6.12 3
prop Mushroom_Big_A 34.82 13.50 16.71 2
prop Mushroom_Big_A 40.88 3.93 15.69 1
prop Mushroom_Big_A 6.28 7.82 10.32 1
prop Mushroom_Big_A -1.77 -9.10 7.29 0
prop Mushroom_Big_A -4.89 -4.01 6.03 1
prop Mushroom_Big_A 18.41 12.21 14.18 0
prop Mushroom_Big_A -1.36 29.89 17.36 3
prop Mushroom_Big_B 39.58 6.73 18.27 2
prop Mushroom_Big_B 57.40 19.73 20.46 3
prop Mushroom_Big_B -3.40 29.28 18.65 1
prop Mushroom_Big_B 14.86 26.10 19.02 0
prop Mushroom_Big_B 41.64 22.34 18.04 1
prop Mushroom_Big_B 3.68 -8.80 7.85 0
prop Mushroom_Big_B 24.51 27.24 14.12 1
prop Mushroom_Big_B -8.49 16.32 17.45 2
prop Mushroom_Big_B -4.83 12.62 10.99 0
prop Mushroom_Big_B 6.23 34.49 21.85 0
prop Mushroom_Big_B 30.09 13.35 17.74 3
prop Mushroom_Big_B 9.51 13.65 19.36 1
prop Mushroom_Big_C -1.74 -8.64 8.28 0
prop Mushroom_Big_C 44.79 23.66 19.06 3
prop Mushroom_Big_C -0.77 26.70 18.43 3
prop Mushroom_Big_C 21.86 11.19 15.16 1
prop Mushroom_Big_C -9.44 17.70 19.99 2
prop Mushroom_Big_C 9.61 -0.34 6.19 2
prop Mushroom_Big_C 16.60 28.82 16.53 0
prop Mushroom_Big_C 36.22 9.24 19.68 1
prop Mushroom_Big_C 55.32 19.91 18.60 3
prop Mushroom_Big_C 28.06 14.06 12.27 3
prop DECO_Fir_Tree_Big 50.99 20.20 13.69 3
prop DECO_Fir_Tree_Big 37.54 7.65 17.46 2
prop DECO_Fir_Tree 10.68 30.65 14.01 1
prop DECO_Fir_Tree_Big -7.56 9.13 14.47 0
prop DECO_Fir_Tree 6.53 9.42 14.58 1
prop DECO_Fir_Tree 52.09 4.49 17.62 1
prop DECO_Fir_Tree -5.53 -3.16 9.22 2
prop DECO_Fir_Tree -8.59 -2.44 8.13 0
prop DECO_Fir_Tree_Big 2.28 30.99 17.94 0
prop DECO_Fir_Tree 41.53 20.62 15.06 0
prop DECO_Fir_Tree 21.42 26.50 13.94 3
prop DECO_Fir_Tree 2.01 -6.20 8.18 0
prop DECO_Fir_Tree -7.54 24.50 17.82 1
prop DECO_Fir_Tree 40.05 7.00 16.16 3
prop DECO_Fir_Tree 31.81 26.96 17.33 0
prop DECO_Fir_Tree 21.18 14.23 14.95 0
prop DECO_Fir_Tree_Big 57.13 19.09 14.59 3
prop DECO_Fir_Tree 60.36 6.95 16.30 3
prop DECO_Fir_Tree 8.02 32.43 14.87 1
prop DECO_Fir_Tree_Big -4.13 26.38 14.94 1
prop DECO_Fir_Tree 17.99 22.74 13.28 1
prop DECO_Fir_Tree 7.11 3.56 6.92 2
prop DECO_Fir_Tree 29.37 13.25 14.45 0
prop DECO_Fir_Tree_Big 9.90 28.32 17.11 3
prop DECO_Fir_Tree -6.06 27.28 13.21 0
prop DECO_Fir_Tree 43.26 4.10 16.19 3
prop DECO_Fir_Tree -6.01 22.66 14.68 3
prop DECO_Fir_Tree -4.35 3.16 7.73 0
prop DECO_Fir_Tree 3.58 14.82 13.01 1
prop DECO_Fir_Tree_Big 34.21 14.01 16.58 2
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 36.06 11.60 13.25 3
prop DECO_Fir_Tree_Big 0.09 -8.97 7.77 3
prop DECO_Fir_Tree_Big 50.19 4.84 15.04 3
prop DECO_Fir_Tree_Big 59.49 15.19 14.98 2
prop DECO_Fir_Tree_Big 62.82 15.36 16.36 0
prop DECO_Fir_Tree_Big 5.24 1.33 9.95 1
prop DECO_Fir_Tree 34.84 27.63 15.48 2
prop DECO_Fir_Tree 21.76 11.96 17.05 0
prop DECO_Fir_Tree 61.50 12.29 16.55 0
prop DECO_Fir_Tree_Big 23.29 14.13 13.16 2
prop DECO_Fir_Tree_Big 9.01 15.39 16.99 2
prop DECO_Fir_Tree -7.29 -5.58 9.97 2
prop DECO_Fir_Tree_Big 9.37 11.17 17.64 1
prop DECO_Fir_Tree_Big 12.00 11.76 13.55 2
prop DECO_Fir_Tree 52.04 9.58 13.30 1
prop DECO_Fir_Tree 35.54 25.19 17.76 2
prop DECO_Fir_Tree 13.90 24.84 15.45 3
prop DECO_Fir_Tree 4.57 11.54 17.44 1
prop DECO_Fir_Tree 61.20 18.73 13.39 2
prop DECO_Fir_Tree 7.42 -4.53 8.65 3
prop DECO_Fir_Tree 0.74 26.31 15.54 2
prop DECO_Fir_Tree -5.85 13.13 11.96 3
prop DECO_Fir_Tree -1.62 27.52 13.38 2
prop DECO_Fir_Tree_Big 8.50 -1.93 5.80 2
prop DECO_Fir_Tree 24.05 24.40 13.04 1
prop DECO_Fir_Tree_Big -6.51 -0.73 8.09 1
prop DECO_Fir_Tree 38.85 24.69 17.60 3
prop DECO_Fir_Tree_Big 53.25 22.40 14.62 2
prop DECO_Fir_Tree -0.59 30.05 16.11 2
prop DECO_Fir_Tree -2.76 10.98 12.60 0
prop DECO_Fir_Tree -4.53 -0.38 6.98 3
prop DECO_Fir_Tree_Big 26.34 13.17 15.25 3
prop DECO_Fir_Tree 4.51 -5.78 9.39 3
prop DECO_Fir_Tree -3.96 -5.67 8.43 2
prop DECO_Fir_Tree_Big -5.24 17.30 16.73 2
prop DECO_Fir_Tree_Big 46.47 21.17 16.18 2
prop DECO_Fir_Tree 26.32 27.36 13.04 2
prop DECO_Fir_Tree_Big 25.79 15.18 14.99 0
prop DECO_Fir_Tree 5.54 14.98 13.65 1
prop DECO_Fir_Tree 29.60 27.63 16.14 1
prop DECO_Fir_Tree 36.73 9.57 13.82 1
prop DECO_Fir_Tree 37.64 12.66 14.39 1
prop DECO_Fir_Tree 53.15 19.49 17.47 0
prop DECO_Fir_Tree -4.40 15.43 14.67 2
prop DECO_Fir_Tree 47.91 4.04 16.67 0
prop DECO_Fir_Tree 50.16 7.68 17.34 1
prop DECO_Fir_Tree_Big 62.33 10.65 17.62 0
prop DECO_Fir_Tree_Big -2.27 13.14 16.16 3
prop DECO_Fir_Tree 58.50 21.31 17.33 3
prop DECO_Fir_Tree 56.22 7.40 15.01 1
prop DECO_Fir_Tree -11.05 9.17 11.36 1
prop DECO_Fir_Tree_Big 5.64 -4.16 9.19 2
prop DECO_Fir_Tree -10.18 5.05 14.26 0
prop DECO_Fir_Tree_Big -3.59 5.13 11.07 3
prop DECO_Fir_Tree_Big -7.35 6.80 15.04 2
prop DECO_Fir_Tree 17.67 11.71 15.90 1
prop DECO_Fir_Tree 31.39 13.84 17.01 3
prop DECO_Fir_Tree 56.24 21.92 16.35 3
prop DECO_Fir_Tree_Big 17.31 16.13 15.19 2
prop DECO_Fir_Tree 6.45 -0.17 5.39 1
prop DECO_Fir_Tree 7.85 13.51 15.74 1
prop DECO_Fir_Tree_Big 43.38 5.96 15.70 1
prop DECO_Fir_Tree 39.73 10.16 13.80 2
prop DECO_Fir_Tree 11.66 13.86 17.34 3
prop DECO_Fir_Tree 54.91 18.89 17.24 1
prop DECO_Fir_Tree_Big 14.54 26.68 15.74 2
prop DECO_Fir_Tree_Big 4.40 4.21 5.38 1
prop DECO_Fir_Tree_Big 27.34 11.53 12.85 2
prop DECO_Fir_Tree 45.59 5.87 15.00 3
prop DECO_Fir_Tree 3.83 7.77 12.58 2
prop DECO_Fir_Tree_Big 39.47 12.87 14.27 2
prop DECO_Fir_Tree 5.96 30.75 13.40 1
prop DECO_Fir_Tree_Big 46.75 8.38 17.06 2
prop DECO_Fir_Tree_Big 12.56 27.64 14.62 3
prop DECO_Fir_Tree_Big 52.94 7.57 15.66 2
prop DECO_Fir_Tree_Big 28.23 25.27 14.61 1
prop DECO_Fir_Tree_Big 15.93 12.26 14.44 1
prop DECO_Fir_Tree_Big 5.40 6.69 10.81 2
prop DECO_Fir_Tree 60.67 9.44 13.51 2
prop DECO_Fir_Tree -1.61 -8.30 9.85 0
prop DECO_Fir_Tree 33.37 25.89 16.56 0
prop DECO_Fir_Tree_Big 19.37 27.94 15.11 3
prop DECO_Fir_Tree -7.35 2.83 6.35 0
prop DECO_Fir_Tree 4.70 -1.80 6.30 2
prop DECO_Fir_Tree_Big 15.28 28.34 13.12 1
prop DECO_Fir_Tree 59.29 17.70 15.90 3
prop DECO_Fir_Tree 43.30 22.70 16.90 2
prop DECO_Fir_Tree 58.48 5.69 17.36 2
prop DECO_Fir_Tree 37.73 21.96 13.28 0
prop DECO_Fir_Tree_Big 45.54 22.85 13.39 3
prop DECO_Fir_Tree -7.08 19.21 16.76 2
prop DECO_Fir_Tree 48.74 19.73 17.68 2
prop DECO_Fir_Tree_Big -5.81 10.88 11.21 3
prop DECO_Fir_Tree_Big 12.26 29.56 13.46 0
prop DECO_Fir_Tree_Big 35.17 15.94 16.84 2
prop DECO_Fir_Tree 39.66 5.14 15.58 1
prop DECO_Fir_Tree_Big 31.61 15.92 15.45 1
prop DECO_Fir_Tree 54.16 9.10 14.51 3
prop DECO_Fir_Tree_Big 5.63 -7.36 5.35 2
prop DECO_Fir_Tree 56.24 5.36 14.95 3
prop DECO_Fir_Tree_Big 14.22 11.19 18.41 3
prop DECO_Fir_Tree_Big 62.35 16.54 16.58 3
prop DECO_Fir_Tree_Big 40.13 20.94 18.86 2
prop DECO_Fir_Tree_Big -7.02 -7.78 7.62 1
prop DECO_Fir_Tree_Big 8.76 10.10 16.40 3
prop DECO_Fir_Tree_Big 59.54 14.78 18.30 1
prop DECO_Fir_Tree_Big 36.24 13.81 15.95 3
prop DECO_Fir_Tree_Big -7.01 17.35 15.50 2
prop DECO_Fir_Tree_Big 2.11 -9.72 7.94 2
prop DECO_Fir_Tree_Big 62.82 14.17 18.95 3
prop DECO_Fir_Tree_Big 45.62 7.62 16.36 2
prop DECO_Fir_Tree_Big 16.89 14.29 16.09 2
prop DECO_Fir_Tree_Big 5.95 -6.68 9.74 1
prop DECO_Fir_Tree_Big 4.55 32.71 18.45 2
prop DECO_Fir_Tree_Big 36.19 25.40 16.09 2
prop DECO_Fir_Tree_Big 46.00 24.58 15.43 0
prop DECO_Fir_Tree_Big 63.03 9.89 18.71 2
prop DECO_Fir_Tree_Big 29.18 14.77 17.84 2
prop DECO_Fir_Tree_Big 35.86 28.11 16.23 1
prop DECO_Fir_Tree_Big -6.98 -2.79 7.36 0
prop DECO_Fir_Tree_Giant 29.71 31.49 17.68 3
prop DECO_Fir_Tree_Giant 46.16 -1.87 18.28 1
prop DECO_Fir_Tree_Giant 57.71 3.82 15.72 3
prop DECO_Fir_Tree_Giant 58.59 20.25 15.98 0
prop DECO_Fir_Tree_Giant -12.75 10.93 16.27 3
prop DECO_Fir_Tree_Giant 66.42 4.72 18.38 1
prop DECO_Fir_Tree_Giant 67.97 16.50 15.57 3
prop DECO_Fir_Tree_Giant -7.84 -3.41 7.05 0
prop DECO_Fir_Tree_Giant 32.84 3.79 15.47 2
prop DECO_Fir_Tree_Giant 37.29 27.41 17.59 3
prop DECO_Fir_Tree_Giant 49.36 24.91 18.34 1
prop DECO_Fir_Tree_Giant 61.05 2.02 15.28 0
prop DECO_Fir_Tree_Giant 59.58 27.43 18.61 3
prop DECO_Fir_Tree_Giant 27.09 35.09 17.01 3
prop DECO_Fir_Tree_Giant 9.85 11.22 15.36 3
prop DECO_Fir_Tree_Giant 8.77 -5.80 9.44 0
prop DECO_Fir_Tree_Giant 9.19 -0.01 10.55 1
prop DECO_Fir_Tree_Giant 2.37 -8.01 9.90 3
prop DECO_Fir_Tree_Giant 17.11 27.74 17.90 1
prop DECO_Fir_Tree_Giant 31.88 35.35 15.29 0
prop DECO_Fir_Tree_Giant 36.27 0.07 16.95 1
prop DECO_Fir_Tree_Giant -5.67 31.86 17.54 3
prop DECO_Fir_Tree_Giant 6.88 36.45 18.37 1
prop DECO_Fir_Tree_Giant 13.33 3.71 9.92 2
prop DECO_Fir_Tree_Giant -0.99 33.03 19.50 2
prop DECO_Fir_Tree_Giant 3.13 33.04 19.05 0
prop DECO_Fir_Tree_Giant 29.54 8.95 19.79 2
prop DECO_Fir_Tree_Giant 25.09 10.54 14.73 3
prop DECO_Fir_Tree_Giant -2.74 27.66 19.36 0
prop DECO_Fir_Tree_Giant -9.85 3.30 17.04 3
prop DECO_Fir_Tree_Giant 11.58 32.84 19.51 2
prop DECO_Fir_Tree_Giant 62.58 21.77 16.00 1
prop DECO_Fir_Tree_Giant -8.71 27.77 17.78 2
prop DECO_Fir_Tree_Giant 35.97 9.03 18.73 0
prop DECO_Fir_Tree_Giant 36.90 3.51 19.23 2
prop DECO_Fir_Tree_Giant 45.53 1.94 15.46 1
prop DECO_Fir_Tree_Giant -9.12 -7.58 10.50 2
prop DECO_Fir_Tree_Giant -13.37 16.99 17.01 0
prop DECO_Fir_Tree_Giant -1.00 -11.78 9.36 3
prop DECO_Fir_Tree_Giant 26.34 27.31 16.39 2
prop DECO_Fir_Tree_Giant -12.60 29.33 16.16 1
prop DECO_Fir_Tree_Giant 54.46 0.65 19.56 2
prop DECO_Fir_Tree_Giant 32.87 11.57 17.46 3
prop DECO_Fir_Tree_Giant 48.35 28.51 16.28 1
prop DECO_Fir_Tree_Giant -5.46 -6.35 11.40 1
prop DECO_Fir_Tree_Giant 41.26 -0.29 19.94 0
prop DECO_Fir_Tree_Giant 40.83 29.13 18.90 0
prop DECO_Fir_Tree_Giant -13.90 -3.16 8.29 1
prop DECO_Fir_Tree_Giant 18.74 6.98 19.43 1
)PLAN",
R"PLAN(
prop DECO_Fir_Tree_Giant 35.15 33.94 15.49 1
prop DECO_Fir_Tree_Giant 26.14 6.01 16.17 3
prop DECO_Fir_Tree_Giant 28.20 12.51 15.71 1
prop DECO_Fir_Tree_Giant 14.83 31.79 15.80 3
prop DECO_Fir_Tree_Giant 6.12 -12.24 7.53 2
prop Hill_01_Large 79.72 14.46 7.99 1
prop Hill_01_Large 78.42 20.73 13.98 1
prop Hill_01_Large 73.79 24.38 12.27 3
prop Hill_01_Large 69.30 32.09 8.24 3
prop Hill_01_Large 66.37 35.83 6.91 2
prop Hill_01_Large 63.25 39.39 11.03 0
prop Hill_01_Large 57.73 43.97 7.06 2
prop Hill_01_Large 48.76 46.15 8.37 0
prop Hill_01_Large 40.77 49.97 6.61 3
prop Hill_01_Large 33.50 48.92 6.19 2
prop Hill_01_Large 24.70 48.63 11.04 3
prop Hill_01_Large 16.02 48.57 9.32 1
prop Hill_01_Large 8.59 47.96 8.81 1
prop Hill_01_Large -1.58 41.73 6.44 0
prop Hill_01_Large -4.50 42.70 8.01 0
prop Hill_01_Large -8.87 37.64 11.65 1
prop Hill_01_Large -15.35 30.99 9.14 0
prop Hill_01_Large -22.24 25.33 9.35 2
prop Hill_01_Large -23.82 19.12 6.87 0
prop Hill_01_Large -23.62 15.44 11.22 3
prop Hill_01_Large -20.89 7.79 8.77 3
prop Hill_01_Large -20.48 3.01 9.08 1
prop Hill_01_Large -18.28 -2.14 8.35 1
prop Hill_01_Large -12.13 -8.21 10.57 2
prop Hill_01_Large -5.78 -12.44 13.51 0
prop Hill_01_Large -0.54 -15.01 12.79 1
prop Hill_01_Large 8.58 -18.13 13.76 0
prop Hill_01_Large 15.44 -20.13 6.92 2
prop Hill_01_Large 23.66 -19.92 8.51 0
prop Hill_01_Large 30.56 -20.89 9.69 1
prop Hill_01_Large 40.06 -21.15 9.26 2
prop Hill_01_Large 50.67 -17.35 12.92 3
prop Hill_01_Large 54.52 -15.63 12.97 2
prop Hill_01_Large 63.61 -12.94 6.43 1
prop Hill_01_Large 65.11 -7.60 13.89 3
prop Hill_01_Large 73.65 -2.91 9.32 1
prop Hill_01_Large 77.15 1.90 10.85 0
prop Hill_01_Large 75.01 8.46 13.20 1
prop Hill_01_Small 71.32 14.65 5.55 3
prop Hill_01_Small 70.47 22.10 11.10 2
prop Hill_01_Small 67.12 28.92 10.75 3
prop Hill_01_Small 63.21 33.49 9.73 0
prop Hill_01_Small 53.58 42.49 6.36 2
prop Hill_01_Small 45.65 43.53 9.98 3
prop Hill_01_Small 35.23 46.06 7.20 0
prop Hill_01_Small 22.94 47.60 9.31 3
prop Hill_01_Small 10.16 42.77 7.31 3
prop Hill_01_Small 4.36 40.19 5.75 0
prop Hill_01_Small -8.10 36.07 7.54 3
prop Hill_01_Small -10.25 28.07 7.48 2
prop Hill_01_Small -13.44 23.15 7.04 2
prop Hill_01_Small -19.64 14.01 9.81 2
prop Hill_01_Small -17.83 6.88 9.22 3
prop Hill_01_Small -9.87 -0.08 8.79 0
prop Hill_01_Small 2.65 -11.67 10.92 3
prop Hill_01_Small 12.20 -15.84 5.34 0
prop Hill_01_Small 21.92 -17.12 10.71 0
prop Hill_01_Small 33.94 -19.85 5.65 1
prop Hill_01_Small 46.78 -13.01 8.99 1
prop Hill_01_Small 55.23 -11.08 6.45 0
prop Hill_01_Small 62.74 -7.04 6.90 0
prop Hill_01_Small 70.29 -2.17 7.50 0
prop Hill_01_Small 75.13 6.48 6.49 2
woods 15 0 0 0
)PLAN",
// Door 6
R"PLAN(
level 602 like 202 time 720 face 0 name Candy Cane Thicket
open
lamps 0.06
fences 0.25
base snow
look clearing
floor -1 -1 3 3 10 d9
look forest
floor -1 2 3 12 10 d9
cane A -1 5 10  0 9 10  1 9 10
cane B 0 5 10
cane B -1 12.6 10
row a 1 2 10  1 6 10 5
row a 0 7 10  -1 8 10 2
row a -1 9 10  0 11 10 4
b 1 7  -1 10
c -1 6.6
road 11 1 15 1 17 9 17 d9
save 1 15
sign e 1 17 11
cane A 4 17 11
cane B 7 17 11
a 2.4 17  5.5 17  8.6 17
look clearing
floor 10 13 9 9 11 d9
cane A 12 13 11  12 15 11  12 17 11  12 19 11
cane B 12 14 11  12 16 11  12 18 11
cane A 15.5 16 11  15.5 18 11  15.5 20 11
cane B 15.5 15 11  15.5 17 11  15.5 19 11  15.5 21 11
walk Hedgehog 13.7 15 11  13.7 19 11
walk Yeti_Little 17.4 20 11  17.4 16 11
a 10 19  10.6 21  12 21  13.6 20.6  13.6 17  13.6 14  15 13.2  17 13.4  17.6 15
b 10 13  10.8 14.4  18 21  16.8 20.6
c 10 21  18 13
look forest
road 11 19 16 24 16 d9
save 20 16
sign s 24.6 16 11
road 10.2 24 15 24 3 d9
cane up 24 12.5 10.2
cane up late 24 9 10.2
cane up 24 5.5 10.2
a 21.6 16  22.8 16  24 14.2  24 10.8  24 7.2  24 3.6
b 24 12.5  24 9  24 5.5
save 24 3
sign e 24 3.3 10.2
sign e 29 0.6 11.6
side
hop snowS 21 12.7 11.6
c 21 12.7
endside
look bare
hop treeS d8 26.6 1.6 10.8
hop treeS d8 29.0 0.2 11.6
hop treeS d8 31.6 1.0 12.4
line Raven_Elevator 27.8 -2 13  27.8 3.6 13
line Raven_Elevator 30.4 3.6 14  30.4 -2 14
a 26.6 1.6  29 0.2  31.6 1
look clearing
floor 33 0 2 2 12.6 d11
sign n 32.6 1.4 12.6
jumper M 33.6 2.7 12.6
row b 33.8 3.4 15.4  34.4 4.4 18.4 3
floor 34 5 4 3 17 d15
save 35 7
sign e 36.6 7.6 17
a 34 5
b 37 7
dash
hop snowS 27.9 4.6 10.8
life 27.9 4.6
endside
look clearing
floor 38 8 8 8 12 d10
cane A 38 12 12  38 14 12  45 8 12  45 10 12  45 12 12  42 8 12  44 8 12  40 15 12  42 15 12
cane B 38 11 12  38 13 12  38 15 12  45 9 12  45 11 12  45 13 12  43 8 12  39 15 12  41 15 12
walk Wintertroll 40.4 10.6 12  43 10.6 12
walk Wintertroll 43.2 13 12  40.6 13 12
walk Hedgehog 41.8 13.6 12  41.8 10 12
a 40 9.6  42 9.4  43.6 9.6  43.6 11.8  43.4 13.6  40 13.4  40 11.6  41.8 11.8
b 41 12.4  42.6 11
prop Stone_D 40.50 11.80 12.20 0
prop Stone_D 43.00 12.00 12.20 3
floor 44 16 2 3 12.8 d10
save 44 17
look forest
road 12.8 44 19 44 20 d10
sign w 44.4 20.4 12.8
floor 35 20 9 2 12.8 d10
cane A 42 20 12.8  36.2 21 12.8
cane B 39 21 12.8
walk Hedgehog 40.6 20.2 12.8  37.4 20.2 12.8
a 43 21  42 21.3  40.4 21  39 20  37.6 20  36.2 20
c 35 21
road 12.8 35 22 35 26 44 26 d10
sign e 35 26.4 12.8
save 35 23
cane up 37 26 12.8  41 26 12.8
cane up late 39 26 12.8  43 26 12.8
a 38 26  40 26  42 26
b 37 26  39 26  41 26  43 26
road 12.8 44 27 44 28 d10
sign n 44.4 26 12.8
look bare
save 45 29
road 12.8 45 28 45 30 d10
road 13.8 45 31 45 32 d11
road 14.8 45 33 45 35 d12
road 15.8 45 36 45 37 42 37 d13
sign w 45 36.6 15.8
road 16.8 41 37 39 37 d14
road 17.8 38 37 36 37 d15
save 38 37
sign s 36.4 37 17.8
road 18.8 36 36 36 34 d16
road 19.8 36 33 36 31 38 31 d17
road 20.8 39 31 41 31 d18
cane up 45 31.4 13.8
cane up late 45 34 14.8
cane up 42.5 37 15.8
cane up late 40 37 16.8
cane up 36 34.4 18.8
cane up late 36 32 19.8
floor 39 32 3 4 21.8 d19
exit 40 34.4 22.8
a 45 30 45 32.8 45 36 43.8 37 41.2 37 37 37 36 36 36 33 37.6 31 40 31
b 45 37 36 31 41 31
c 39 35 41 35
dash
hop snowS 41.4 28.8 15
life 41.4 28.8
endside
fill
prop Candy_Cane_Tall_Big -2.60 1.60 9.60 0
prop Candy_Cane_Tall_Big 2.60 1.60 9.60 2
prop Candy_Cane_Tall_Big -2.50 13.80 9.60 0
prop Candy_Cane_Tall_Big 2.60 13.40 9.60 2
prop Candy_Cane_Tall_Big 9.20 19.20 10.60 0
prop Candy_Cane_Tall_Big 9.20 15.20 10.60 1
prop Candy_Cane_Tall_Big 19.60 18.20 10.60 2
prop Candy_Cane_Tall_Big 22.40 2.20 9.80 0
prop Candy_Cane_Tall_Big 22.20 4.00 9.80 0
prop Candy_Cane_Tall_Big 36.70 11.60 11.00 0
prop Candy_Cane_Tall_Big 47.00 11.60 11.00 2
prop Candy_Cane_Tall_Big 42.20 17.60 11.60 0
prop Candy_Cane_Tall_Big 47.00 17.40 12.00 2
prop Candy_Cane_Tall_Big 33.40 23.40 12.00 0
prop Candy_Cane_Tall_Big 46.40 25.00 12.00 2
prop Candy_Cane_Tall_Big 37.40 33.60 18.00 0
prop Candy_Cane_Tall_Big 42.60 33.60 18.00 2
prop Candy_Cane_Tall_Big 37.60 38.60 15.00 1
prop Candy_Cane_Tall_Big 46.60 38.40 15.00 3
prop Candy_Cane_Tall 39.02 27.77 11.67 0
prop Candy_Cane_Tall 47.10 8.13 11.49 3
prop Candy_Cane_Tall 32.44 5.47 15.46 1
prop Candy_Cane_Tall 32.34 2.69 11.68 2
prop Candy_Cane_Tall 31.42 6.37 16.15 3
prop Candy_Cane_Tall 25.66 3.07 8.84 1
prop Candy_Cane_Tall 5.94 15.09 9.49 2
prop Candy_Cane_Tall 20.71 9.99 11.00 3
prop Candy_Cane_Tall 45.94 21.59 11.65 0
prop Candy_Cane_Tall 4.24 10.25 8.45 1
prop Candy_Cane_Tall 32.70 20.13 12.36 1
prop Candy_Cane_Tall -3.04 9.02 8.43 1
prop Candy_Cane_Tall 3.62 1.30 8.92 1
prop Candy_Cane_Tall 27.82 -0.71 10.81 3
prop Candy_Cane_Tall 47.14 19.85 11.38 1
prop Candy_Cane_Tall 38.69 39.85 16.20 3
prop Candy_Cane_Tall 48.15 34.73 13.45 1
prop Candy_Cane_Tall 33.18 9.72 15.77 1
prop Candy_Cane_Tall -2.70 10.26 8.57 2
prop Candy_Cane_Tall 26.59 3.92 9.83 3
prop Candy_Cane_Tall 37.35 35.67 16.21 1
prop Candy_Cane_Tall 25.93 8.75 9.15 2
prop Candy_Cane_Tall 40.28 27.69 13.85 0
prop Candy_Cane_Tall 45.94 22.62 11.98 3
prop Candy_Cane_Tall 30.63 4.15 9.63 0
prop Candy_Cane_Tall 34.43 18.46 12.31 0
prop Candy_Cane_Tall 25.94 10.84 9.54 2
prop Candy_Cane_Tall -3.69 11.92 9.01 0
prop Candy_Cane_Tall 15.38 23.25 10.04 2
prop Candy_Cane_Tall 16.79 23.34 10.23 3
prop Candy_Cane_Tall 4.84 15.65 9.91 2
prop Candy_Cane_Tall 20.81 7.66 9.26 3
prop Candy_Cane_Tall 32.65 26.38 11.40 2
prop Candy_Cane_Tall 0.58 19.89 10.11 0
prop Candy_Cane_Tall 25.96 0.28 9.47 0
prop Candy_Cane_Tall 46.84 32.57 13.32 0
prop Candy_Cane_Tall 23.12 0.05 8.63 0
prop Candy_Cane_Tall 8.75 24.01 10.57 0
prop Candy_Cane_Tall 34.55 31.75 18.73 3
prop Candy_Cane_Tall -0.05 -3.72 8.87 2
prop Candy_Cane_Tall 3.05 5.86 8.71 2
prop Candy_Cane_Tall 32.92 23.89 11.21 0
prop Candy_Cane_Tall 29.78 2.81 10.95 0
prop Candy_Cane_Tall 7.80 14.54 9.67 0
prop Candy_Cane_Tall 2.06 -2.43 9.58 2
prop Candy_Cane_Tall 32.62 34.09 18.26 3
prop Candy_Cane_Tall 42.02 23.82 11.37 2
prop Candy_Cane_Tall 4.32 18.68 9.58 0
prop Candy_Cane_Tall 34.14 38.77 16.26 1
prop Candy_Cane_Tall 26.54 16.31 9.64 0
prop Candy_Cane_Tall -1.90 15.92 10.60 0
prop Candy_Cane_Tall 41.01 22.28 11.62 2
prop Candy_Cane_Tall 38.50 23.74 11.36 2
prop Candy_Cane_Tall 46.15 26.04 11.70 3
prop Candy_Cane_Tall 7.75 13.49 10.26 1
prop Candy_Cane_Tall 17.67 9.85 10.15 1
prop Candy_Cane_Tall 38.55 16.31 11.31 0
prop Candy_Cane_Tall 47.47 6.19 10.65 3
prop Candy_Cane_Tall 45.22 4.63 10.72 1
prop Candy_Cane_Tall 42.52 4.91 11.54 1
prop Candy_Cane_Tall 7.66 11.55 10.58 1
prop Candy_Cane_Tall -3.77 13.19 8.82 0
prop Candy_Cane_Tall 43.60 23.71 11.30 3
prop Candy_Cane_Tall 36.43 9.42 10.47 3
prop Candy_Cane_Tall 33.74 27.87 11.56 3
prop Candy_Cane_Tall 19.70 20.78 10.23 2
prop Candy_Cane_Tall 46.76 11.90 10.55 0
prop Candy_Cane_Tall 35.16 28.79 19.15 1
prop Candy_Cane_Tall 47.78 15.28 10.55 1
prop Candy_Cane_Tall 33.80 25.41 12.18 2
prop DECO_Fir_Tree_Big 22.52 -2.63 9.54 1
prop DECO_Fir_Tree 24.03 -0.22 7.82 0
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 19.12 7.57 8.42 0
prop DECO_Fir_Tree 41.22 5.47 9.75 2
prop DECO_Fir_Tree 16.82 24.37 9.17 0
prop DECO_Fir_Tree 35.72 42.97 17.19 3
prop DECO_Fir_Tree_Big 32.70 14.56 10.43 1
prop DECO_Fir_Tree -0.04 21.23 9.32 2
prop DECO_Fir_Tree 9.62 9.68 9.10 2
prop DECO_Fir_Tree 36.47 2.19 10.99 0
prop DECO_Fir_Tree 27.06 10.13 9.30 3
prop DECO_Fir_Tree_Big 50.32 36.69 12.89 0
prop DECO_Fir_Tree 2.56 22.82 9.91 1
prop DECO_Fir_Tree 46.92 38.78 14.91 0
prop DECO_Fir_Tree 21.02 3.32 7.98 1
prop DECO_Fir_Tree 3.52 -1.67 7.24 2
prop DECO_Fir_Tree 48.58 41.31 14.19 2
prop DECO_Fir_Tree_Big 46.26 23.35 9.86 1
prop DECO_Fir_Tree_Big 9.76 23.76 8.78 1
prop DECO_Fir_Tree 34.63 16.81 11.70 1
prop DECO_Fir_Tree -1.58 -4.08 8.84 1
prop DECO_Fir_Tree 29.47 17.07 9.90 1
prop DECO_Fir_Tree 3.43 -3.44 9.23 1
prop DECO_Fir_Tree 21.30 6.80 9.40 2
prop DECO_Fir_Tree_Big 4.93 23.51 8.07 1
prop DECO_Fir_Tree 32.97 -4.23 9.98 3
prop DECO_Fir_Tree 7.71 24.90 8.63 3
prop DECO_Fir_Tree_Big -3.59 -4.37 8.63 2
prop DECO_Fir_Tree 8.16 8.68 8.82 3
prop DECO_Fir_Tree_Big 29.18 13.51 8.30 2
prop DECO_Fir_Tree_Big 30.83 23.24 9.97 2
prop DECO_Fir_Tree_Big 39.74 4.33 14.96 2
prop DECO_Fir_Tree 3.94 3.55 8.87 3
prop DECO_Fir_Tree 30.22 38.25 16.24 3
prop DECO_Fir_Tree -4.03 -0.21 8.73 2
prop DECO_Fir_Tree 27.40 -2.88 9.18 1
prop DECO_Fir_Tree 4.46 7.30 7.68 3
prop DECO_Fir_Tree 40.30 42.71 14.46 0
prop DECO_Fir_Tree 29.18 19.75 10.47 3
prop DECO_Fir_Tree 32.13 10.71 16.49 0
prop DECO_Fir_Tree 34.73 28.68 18.30 2
prop DECO_Fir_Tree 34.02 10.41 14.24 0
prop DECO_Fir_Tree 33.39 12.69 10.59 2
prop DECO_Fir_Tree 6.50 20.78 10.03 1
prop DECO_Fir_Tree_Big 48.57 21.07 9.82 2
prop DECO_Fir_Tree 40.56 40.80 14.35 0
prop DECO_Fir_Tree 7.92 22.69 8.77 1
prop DECO_Fir_Tree_Big 30.70 7.95 15.33 2
prop DECO_Fir_Tree_Big 25.66 19.15 9.83 0
prop DECO_Fir_Tree 37.45 42.97 15.87 3
prop DECO_Fir_Tree 34.06 40.91 15.39 1
prop DECO_Fir_Tree 31.54 -2.07 10.96 2
prop DECO_Fir_Tree 11.47 9.72 9.23 0
prop DECO_Fir_Tree 5.76 -1.07 8.35 2
prop DECO_Fir_Tree 50.04 18.00 9.95 3
prop DECO_Fir_Tree_Big -4.29 2.83 8.15 0
prop DECO_Fir_Tree_Big 47.93 14.46 9.86 1
prop DECO_Fir_Tree 47.25 6.90 9.79 3
prop DECO_Fir_Tree_Big -4.84 8.43 9.22 1
prop DECO_Fir_Tree_Big -5.30 5.53 8.86 2
prop DECO_Fir_Tree -6.92 0.15 7.60 2
prop DECO_Fir_Tree 23.24 22.56 9.38 1
prop DECO_Fir_Tree_Big 4.29 1.82 8.69 1
prop DECO_Fir_Tree_Big 21.02 23.40 9.47 3
prop DECO_Fir_Tree -2.24 17.75 10.16 3
prop DECO_Fir_Tree 47.60 30.08 9.87 3
prop DECO_Fir_Tree 31.39 -5.30 10.65 0
prop DECO_Fir_Tree_Big -3.46 6.03 7.45 2
prop DECO_Fir_Tree 47.67 2.73 10.05 2
prop DECO_Fir_Tree_Big 42.83 2.72 10.40 1
prop DECO_Fir_Tree 37.31 17.60 12.06 3
prop DECO_Fir_Tree 29.29 -4.99 10.04 2
prop DECO_Fir_Tree 35.38 12.58 10.04 1
prop DECO_Fir_Tree 44.53 40.35 13.41 3
prop DECO_Fir_Tree_Big 40.49 1.12 15.34 2
prop DECO_Fir_Tree 38.60 1.74 14.59 0
prop DECO_Fir_Tree_Big 9.89 26.25 9.86 1
prop DECO_Fir_Tree 7.26 14.11 10.02 0
prop DECO_Fir_Tree_Big 13.06 26.58 8.21 3
prop DECO_Fir_Tree 48.67 10.55 9.69 2
prop Candy_Cane_Tall_Big 4.55 7.04 7.68 1
prop Candy_Cane_Tall_Big 32.34 37.04 15.32 0
prop Candy_Cane_Tall_Big -8.43 6.08 7.28 0
prop Candy_Cane_Tall_Big 51.76 38.38 12.00 2
prop Candy_Cane_Tall_Big 30.93 20.28 10.88 2
prop Candy_Cane_Tall_Big 37.51 42.53 15.37 2
prop Candy_Cane_Tall_Big 52.07 30.03 11.11 1
prop Candy_Cane_Tall_Big 43.82 43.84 12.02 1
prop Candy_Cane_Tall_Big 47.90 26.65 9.93 0
prop Candy_Cane_Tall_Big 2.08 20.22 9.31 3
prop Candy_Cane_Tall_Big 19.58 0.74 8.18 0
prop Candy_Cane_Tall_Big 34.23 -7.91 10.19 1
prop Candy_Cane_Tall_Big 22.90 22.86 7.76 3
prop Candy_Cane_Tall_Big 12.11 28.47 9.17 2
prop Candy_Cane_Tall_Big -2.64 19.21 7.28 1
prop Candy_Cane_Tall_Big 33.34 42.85 15.62 3
prop Candy_Cane_Tall_Big 14.66 24.50 8.73 1
prop Candy_Cane_Tall_Big 44.33 4.22 8.58 0
prop Candy_Cane_Tall_Big 18.14 9.31 8.65 3
prop Candy_Cane_Tall_Big -0.87 -8.93 6.38 0
prop Candy_Cane_Tall_Big 22.38 27.31 7.58 0
prop Candy_Cane_Tall_Big 49.00 42.33 13.98 0
prop Candy_Cane_Tall_Big -4.34 14.22 7.91 0
prop Candy_Cane_Tall_Big 6.82 2.61 8.42 1
prop Candy_Cane_Tall_Big 24.10 -3.62 8.77 1
prop Candy_Cane_Tall_Big 48.96 14.70 8.24 2
prop DECO_Fir_Tree_Giant 8.25 -1.51 7.88 0
prop DECO_Fir_Tree_Giant 44.30 -4.96 9.91 1
prop DECO_Fir_Tree_Giant 10.94 29.24 9.85 2
prop DECO_Fir_Tree_Giant 27.72 21.89 8.73 3
prop DECO_Fir_Tree_Giant 33.43 -7.15 10.80 1
prop DECO_Fir_Tree_Giant 54.49 27.80 11.85 3
prop DECO_Fir_Tree_Giant 39.81 46.45 16.74 1
prop DECO_Fir_Tree_Giant 13.63 -2.49 6.89 2
prop DECO_Fir_Tree_Giant 50.53 47.59 13.23 1
prop DECO_Fir_Tree_Giant 3.14 23.98 9.09 0
prop DECO_Fir_Tree_Giant -9.84 15.08 7.63 3
prop DECO_Fir_Tree_Giant 7.68 2.41 6.70 1
prop DECO_Fir_Tree_Giant -8.13 19.15 8.84 2
prop DECO_Fir_Tree_Giant 50.73 26.08 9.72 3
prop DECO_Fir_Tree_Giant 6.15 -10.57 6.76 1
prop DECO_Fir_Tree_Giant 28.05 31.22 19.23 3
prop DECO_Fir_Tree_Giant 50.49 19.92 11.38 2
prop DECO_Fir_Tree_Giant -8.27 -6.77 9.68 1
prop DECO_Fir_Tree_Giant 46.89 45.89 14.01 3
prop DECO_Fir_Tree_Giant -6.76 -2.54 9.99 1
prop DECO_Fir_Tree_Giant 50.49 30.96 11.74 3
prop DECO_Fir_Tree_Giant -3.77 20.93 7.36 1
prop DECO_Fir_Tree_Giant 4.53 28.67 10.73 2
prop DECO_Fir_Tree_Giant 26.94 41.95 15.50 2
prop DECO_Fir_Tree_Giant 2.53 -8.92 7.44 0
prop DECO_Fir_Tree_Giant 12.93 1.69 9.86 0
prop DECO_Fir_Tree_Giant 37.60 -9.97 8.82 3
prop DECO_Fir_Tree_Giant 54.58 43.20 15.66 2
prop DECO_Fir_Tree_Giant 27.41 -11.10 9.18 3
prop DECO_Fir_Tree_Giant 52.01 15.53 9.87 0
prop DECO_Fir_Tree_Giant 30.94 41.72 14.55 0
prop DECO_Fir_Tree_Giant 53.08 22.68 10.04 3
prop DECO_Fir_Tree_Giant -7.21 5.55 7.59 0
prop DECO_Fir_Tree_Giant 50.90 5.55 11.20 2
prop DECO_Fir_Tree_Giant 22.81 -3.43 10.44 1
prop DECO_Fir_Tree_Giant 8.91 6.97 8.28 2
prop DECO_Fir_Tree_Giant 6.94 -6.11 9.52 2
prop DECO_Fir_Tree_Giant 25.22 26.25 10.26 3
prop DECO_Fir_Tree_Giant 29.36 46.05 16.98 1
prop DECO_Fir_Tree_Giant -5.87 25.77 8.74 0
prop DECO_Fir_Tree_Giant -10.26 11.51 8.24 1
prop DECO_Fir_Tree_Giant 53.48 38.77 15.07 1
prop DECO_Fir_Tree_Giant -11.93 2.91 7.85 2
prop DECO_Fir_Tree_Giant 15.38 4.09 7.81 1
prop Hill_01_Large 66.65 15.68 6.66 1
prop Hill_01_Large 63.39 24.70 2.54 0
prop Hill_01_Large 65.76 30.59 8.13 3
prop Hill_01_Large 59.05 39.90 3.00 3
prop Hill_01_Large 52.25 42.61 2.36 3
prop Hill_01_Large 48.67 49.25 6.40 2
prop Hill_01_Large 38.01 51.57 6.45 0
prop Hill_01_Large 31.19 56.82 7.93 3
prop Hill_01_Large 22.00 54.22 5.91 3
prop Hill_01_Large 11.90 56.20 4.67 2
prop Hill_01_Large 3.56 53.38 8.24 0
prop Hill_01_Large -3.26 50.54 3.02 0
prop Hill_01_Large -10.04 44.80 6.77 2
prop Hill_01_Large -15.70 36.82 3.18 0
prop Hill_01_Large -18.89 31.93 5.44 3
prop Hill_01_Large -22.08 23.81 6.70 2
prop Hill_01_Large -24.68 14.75 5.65 1
prop Hill_01_Large -20.84 7.03 5.37 3
prop Hill_01_Large -18.37 -0.42 3.48 1
prop Hill_01_Large -14.17 -5.50 5.38 2
prop Hill_01_Large -8.05 -14.23 5.12 3
prop Hill_01_Large -5.60 -16.67 3.46 2
prop Hill_01_Large 3.76 -20.46 5.37 3
)PLAN",
R"PLAN(
prop Hill_01_Large 14.06 -22.64 2.44 1
prop Hill_01_Large 23.76 -24.64 6.19 1
prop Hill_01_Large 28.35 -25.56 8.25 2
prop Hill_01_Large 40.85 -21.94 8.60 1
prop Hill_01_Large 48.00 -16.79 2.06 1
prop Hill_01_Large 54.17 -12.63 5.21 2
prop Hill_01_Large 61.20 -6.70 7.38 0
prop Hill_01_Large 65.56 1.88 6.94 1
prop Hill_01_Large 66.98 9.42 4.32 0
prop Hill_01_Small 61.63 17.28 2.97 1
prop Hill_01_Small 56.68 26.36 5.62 0
prop Hill_01_Small 37.48 45.21 6.19 3
prop Hill_01_Small 25.56 50.71 5.83 1
prop Hill_01_Small 19.15 47.69 3.52 2
prop Hill_01_Small 9.56 45.45 2.93 3
prop Hill_01_Small -1.19 39.83 3.55 3
prop Hill_01_Small -11.28 31.18 2.19 0
prop Hill_01_Small -11.57 25.39 6.18 0
prop Hill_01_Small -14.76 17.87 2.21 2
prop Hill_01_Small -13.39 7.76 4.87 1
prop Hill_01_Small -9.12 -0.21 6.29 2
prop Hill_01_Small -0.89 -8.00 4.18 2
prop Hill_01_Small 9.50 -16.75 2.71 3
prop Hill_01_Small 15.37 -16.78 4.05 2
prop Hill_01_Small 25.94 -18.02 2.50 2
prop Hill_01_Small 35.73 -15.49 6.87 1
prop Hill_01_Small 45.10 -8.80 5.32 3
prop Hill_01_Small 53.45 -1.97 4.82 2
prop Hill_01_Small 55.85 6.70 6.14 1
woods 6 0 0 0
)PLAN",
// Door 7
R"PLAN(
level 603 like 203 time 780 face 0 name Rising Trunks
open
lamps 0.05
fences 0.2
base grass
look clearing
floor -1 -1 3 4 8 d8
sign n 0.7 2 8
look bare
hop treeS d9 0 4.6 8.8
hop treeS d9 1.2 6.6 9.8
a 0 1  0 2  0 4.6  1.2 6.6
look clearing
floor 0 8 3 3 10.4 d9
rise S 1 12.5 10.2 15
floor 0 14 3 3 15 d13
save 1 15
sign e 1.4 16 15
row a 1 12.5 12  1 12.5 16 3
b 0 8  2 14
a 2 9  1 10  0 15
look bare
rise S 4.85 15 12.6 17
rise S 7.05 15 17 12.6
look clearing
base snow
floor 9 13 3 4 17 d14
row b 4.85 15 18  7.05 15 18 2
a 9 13  11 14  10 16
save 10 15
sign n 9.6 16 17
look bare
rise S 10 18.8 14.4 18.4
rise S 11.1 20.9 18.8 14.8
rise S 12.7 22.7 15 19
rise S 14.6 24.1 19.2 15.2
rise S 16.8 25 15.4 19.4
rise S 19.1 25.4 19.4 15.4
row a 10 18.8 19.0 10 18.8 15.999999999999998 2
row a 11.1 20.9 19.400000000000002 11.1 20.9 16.400000000000002 2
row a 12.7 22.7 19.6 12.7 22.7 16.6 2
row a 14.6 24.1 19.8 14.6 24.1 16.8 2
row a 16.8 25 20.0 16.8 25 17.0 2
row a 19.1 25.4 20.0 19.1 25.4 17.0 2
line Raven_Elevator 9 24.4 21.6  14 19.8 21.6
line Raven_Elevator 17.6 21.4 22  16.4 28.4 22
look clearing
floor 21 24 3 3 18.6 d15
save 22 25
b 21 26  23 26
floor 24 20 10 3 17.6 d14
floor 24 23 2 2 17.6 d14
floor 28 23 2 2 17.6 d14
floor 32 23 2 2 17.6 d14
floor 24 25 10 3 17.6 d14
rise S 26.5 23.5 17.6 21.4
rise S 30.5 23.5 21.4 17.6
walk Wintertroll 25.6 21 17.6  31 21 17.6
walk Yeti_Little 30.6 26.4 17.6  26.6 26.4 17.6
walk Hedgehog 28.5 25.4 17.6  28.5 21.8 17.6
row c 26.5 23.5 23  30.5 23.5 23 2
a 24 20  26 20  28 20  30 20  32.6 20.4  33 22  33 25  31.6 27  29 27  27 27  25 27
b 24 27  33 20
save 33 26
sign e 33 26.6 17.6
prop Stone_D 25.00 26.20 17.80 2
prop Stone_D 29.40 20.60 17.80 1
look bare
rise L 36.1 25.6 17.4 27.4
row b 36.1 25.6 20  36.1 25.6 26.4 3
look clearing
hop treeB d24 39 25.4 27.4
save 39 25.8
look bare
log 27.8 41 25 47 25
hop tree d17 49.3 24.6 28.2
sign s 49.6 24.6 28.2
log 28.6 49 22 49 16
look clearing
hop treeB d24 48.9 13.6 28.8
save 48.9 13.4
sign w 48.6 14.4 28.8
look bare
line Raven_Elevator 44 22.6 30  44 27.4 30
line Raven_Elevator 46.6 19 31  51.4 19 31
row a 41.6 25 27.8  46.4 25 27.8 4
row a 49 21.4 28.6  49 16.6 28.6 4
b 49.3 24.6
c 49.4 14.2
rise S 46.4 13 28.4 23
rise S 44.2 12.2 19.6 25
rise S 42 11.4 23.4 18
row b 46.4 13 29  42 11.4 24 2
row a 44.2 12.2 25  44.2 12.2 21 3
look clearing
floor 37 9 4 4 18.4 d15
save 39 11
a 40 9  37 9  37 12
look bare
rise S 35.32 10.97 18.00 20.60
rise S 33.97 13.21 21.75 19.15
rise S 31.42 13.80 20.30 22.90
rise S 29.22 12.37 24.05 21.45
rise S 28.72 9.80 22.60 25.20
rise S 30.22 7.66 26.35 23.75
rise S 32.81 7.25 24.90 27.50
row a 35.32 10.97 21.20 35.32 10.97 19.00 2
row b 33.97 13.21 22.35 33.97 13.21 20.15 2
row a 31.42 13.80 23.50 31.42 13.80 21.30 2
row a 29.22 12.37 24.65 29.22 12.37 22.45 2
row b 28.72 9.80 25.80 28.72 9.80 23.60 2
row a 30.22 7.66 26.95 30.22 7.66 24.75 2
row a 32.81 7.25 28.10 32.81 7.25 25.90 2
hop treeB d18 32 10.5 27.6
exit 32 10.5 28.6
dash
hop snowS 45.2 20.6 29
life 45.2 20.6
endside
side
hop treeS d9 -2.6 9.6 11.8
life -2.6 9.6
endside
side
hop treeS d14 5.6 18 17.6
c 5.6 18
endside
fill
prop Cut_Trunk 2.75 -9.19 7.65 1
prop Cut_Trunk 2.06 24.10 17.18 2
prop Cut_Trunk -7.62 2.81 7.04 2
prop Cut_Trunk 42.90 2.12 13.56 0
prop Cut_Trunk -7.95 17.25 11.69 2
prop Cut_Trunk 12.53 5.61 16.03 3
prop Cut_Trunk 7.06 25.03 21.28 2
prop Cut_Trunk -0.89 -7.44 10.53 2
prop Cut_Trunk -7.71 11.15 10.40 1
prop Cut_Trunk 31.95 0.71 27.87 3
prop Cut_Trunk 21.62 34.77 12.98 3
prop Cut_Trunk 17.05 8.07 16.15 3
prop Cut_Trunk 22.35 13.09 26.36 0
prop Cut_Trunk 45.14 2.69 16.26 0
prop Cut_Trunk 40.30 0.62 18.47 1
prop Cut_Trunk 17.25 30.99 20.80 3
prop Cut_Trunk 36.93 30.78 19.72 0
prop Cut_Trunk 11.94 30.85 14.43 3
prop Cut_Trunk -7.38 -5.10 3.06 0
prop Cut_Trunk 54.00 32.26 29.51 2
prop Cut_Trunk 28.46 32.71 20.11 2
prop Cut_Trunk 56.02 23.10 24.68 3
prop Cut_Trunk -3.80 -5.50 6.92 3
prop Cut_Trunk -2.96 20.67 17.04 0
prop Cut_Trunk 57.17 10.82 26.90 1
prop Cut_Trunk 19.66 14.87 17.89 1
prop Cut_Trunk 15.98 14.98 17.64 0
prop Cut_Trunk 44.95 31.91 24.00 2
prop Cut_Trunk 57.40 20.82 31.25 1
prop Cut_Trunk 6.43 -3.86 3.54 2
prop Cut_Trunk 54.79 26.82 30.08 2
prop Cut_Trunk 54.63 10.12 31.36 3
prop Cut_Trunk 7.99 -0.44 8.66 3
prop Cut_Trunk 37.17 -0.10 21.69 0
prop Cut_Trunk 54.57 7.81 29.19 3
prop Cut_Trunk 51.13 31.06 24.59 1
prop Cut_Trunk 27.45 -0.30 27.24 3
prop Cut_Trunk 24.53 7.42 21.77 2
prop Cut_Trunk -9.27 1.05 5.62 1
prop Cut_Trunk 38.71 2.29 17.27 3
prop Cut_Trunk -8.04 14.37 6.84 2
prop Cut_Trunk 12.39 8.30 12.48 1
prop Cut_Trunk 8.61 6.84 16.86 0
prop Cut_Trunk 22.83 5.25 23.22 2
prop Cut_Trunk 47.64 33.52 30.06 1
prop Cut_Trunk 40.68 33.40 23.24 0
prop Cut_Trunk_Big 57.75 22.15 30.56 1
prop Cut_Trunk_Big 6.35 30.27 19.99 2
prop Cut_Trunk_Big 10.68 33.01 21.78 1
prop Cut_Trunk_Big -9.69 -3.13 4.15 3
prop Cut_Trunk_Big 19.10 6.73 22.67 2
prop Cut_Trunk_Big -8.74 13.76 14.80 1
prop Cut_Trunk_Big 45.32 2.52 13.88 3
prop Cut_Trunk_Big 33.59 36.20 17.75 0
prop Cut_Trunk_Big 16.68 36.30 15.56 0
prop Cut_Trunk_Big 11.68 -3.61 3.64 3
prop Cut_Trunk_Big 15.53 6.94 18.68 1
prop Cut_Trunk_Big -5.50 -9.62 12.19 3
prop Cut_Trunk_Big 13.82 32.01 12.18 3
prop Cut_Trunk_Big -7.15 25.49 18.04 3
prop Cut_Trunk_Big 18.04 31.46 16.73 0
prop Cut_Trunk_Big 1.21 -10.48 6.94 2
prop Cut_Trunk_Big 34.12 0.68 22.73 2
prop Cut_Trunk_Big 8.93 1.65 10.32 2
prop Cut_Trunk_Big 25.57 -1.04 23.27 3
prop Cut_Trunk_Big -10.85 2.45 11.81 1
prop Cut_Trunk_Big 49.55 31.85 29.11 2
prop Cut_Trunk_Big -6.89 -4.83 6.05 3
prop Cut_Trunk_Big 44.14 35.49 28.66 0
prop Cut_Trunk_Big 42.79 -2.59 23.34 1
prop Cut_Trunk_Big -7.06 20.84 16.29 1
prop Cut_Trunk_Big 26.65 37.83 21.51 3
prop DECO_Fir_Tree_Big 44.78 30.36 13.78 1
prop DECO_Fir_Tree_Big 38.10 4.16 14.84 2
prop DECO_Fir_Tree_Big 5.44 7.80 6.93 1
prop DECO_Fir_Tree -6.85 10.75 7.76 0
prop DECO_Fir_Tree 25.31 7.16 13.20 0
prop DECO_Fir_Tree_Big -5.02 15.72 10.45 3
prop DECO_Fir_Tree_Big 5.78 21.80 11.66 0
prop DECO_Fir_Tree 36.13 22.27 13.94 2
prop DECO_Fir_Tree_Big 23.28 16.15 14.10 3
prop DECO_Fir_Tree 47.56 7.93 14.66 1
prop DECO_Fir_Tree 52.81 28.66 16.20 3
prop DECO_Fir_Tree -5.64 -2.48 5.55 0
prop DECO_Fir_Tree_Big 6.02 1.83 3.14 2
prop DECO_Fir_Tree_Big -5.84 4.29 5.62 0
prop DECO_Fir_Tree_Big 18.93 22.17 15.11 2
prop DECO_Fir_Tree -4.10 19.27 10.24 2
prop DECO_Fir_Tree_Big 53.70 11.22 14.79 1
prop DECO_Fir_Tree 6.06 -1.06 4.66 1
prop DECO_Fir_Tree 42.41 19.76 15.61 2
prop DECO_Fir_Tree_Big 1.24 -5.55 5.41 2
prop DECO_Fir_Tree_Big 19.54 18.14 12.60 1
prop DECO_Fir_Tree 38.10 22.54 13.49 1
prop DECO_Fir_Tree_Big 16.61 28.71 12.91 0
prop DECO_Fir_Tree_Big 23.56 31.10 12.40 1
prop DECO_Fir_Tree_Big 30.04 4.18 13.23 0
prop DECO_Fir_Tree_Big 21.25 29.95 15.77 1
prop DECO_Fir_Tree_Big 50.33 29.33 15.32 3
prop DECO_Fir_Tree_Big 46.05 16.73 16.67 1
prop DECO_Fir_Tree -4.53 12.45 8.70 3
prop DECO_Fir_Tree_Big 10.26 26.85 12.34 0
prop DECO_Fir_Tree_Big 7.83 20.82 9.80 0
prop DECO_Fir_Tree_Big 10.07 10.00 11.45 3
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 6.52 9.66 12.65 2
prop DECO_Fir_Tree_Big 53.64 18.03 15.90 2
prop DECO_Fir_Tree_Big 27.70 16.24 13.66 1
prop DECO_Fir_Tree_Big 16.03 16.27 12.86 0
prop DECO_Fir_Tree_Big 40.68 6.32 14.14 1
prop DECO_Fir_Tree_Big 14.99 11.95 14.67 0
prop DECO_Fir_Tree 41.35 22.21 13.06 0
prop DECO_Fir_Tree -3.23 -3.91 2.92 1
prop DECO_Fir_Tree 39.99 15.10 13.04 2
prop DECO_Fir_Tree_Big 53.43 13.61 16.94 1
prop DECO_Fir_Tree_Big 14.95 19.31 12.98 0
prop DECO_Fir_Tree 53.82 26.16 16.82 3
prop DECO_Fir_Tree 24.50 14.04 15.88 0
prop DECO_Fir_Tree -2.52 18.08 10.01 0
prop DECO_Fir_Tree_Big 12.14 10.39 11.08 3
prop DECO_Fir_Tree 35.39 31.32 12.06 0
prop DECO_Fir_Tree_Big 53.52 20.77 13.33 0
prop DECO_Fir_Tree_Big 43.62 27.62 13.96 2
prop DECO_Fir_Tree_Big 24.96 10.87 16.26 1
prop DECO_Fir_Tree_Big 27.84 3.50 14.52 3
prop DECO_Fir_Tree_Big 0.23 21.29 10.59 0
prop DECO_Fir_Tree 26.44 14.53 16.88 1
prop DECO_Fir_Tree_Big 28.50 30.10 13.38 1
prop DECO_Fir_Tree 42.35 7.11 12.57 2
prop DECO_Fir_Tree_Big 37.29 17.79 14.36 0
prop DECO_Fir_Tree 40.18 29.46 16.07 0
prop DECO_Fir_Tree_Big 49.71 8.34 15.58 1
prop DECO_Fir_Tree -6.38 2.32 4.92 0
prop DECO_Fir_Tree_Big 17.56 20.08 11.68 1
prop DECO_Fir_Tree 35.73 16.46 16.00 1
prop DECO_Fir_Tree_Big 13.91 9.05 14.19 1
prop DECO_Fir_Tree_Big 37.99 19.53 13.76 1
prop DECO_Fir_Tree 50.77 27.57 15.69 2
prop DECO_Fir_Tree_Big 37.61 14.82 14.72 0
prop DECO_Fir_Tree_Big 33.51 2.63 14.72 3
prop DECO_Fir_Tree 53.49 15.70 14.47 1
prop DECO_Fir_Tree_Big 12.63 28.76 14.28 0
prop DECO_Fir_Tree_Big 26.93 5.99 15.04 0
prop DECO_Fir_Tree_Big 42.73 4.56 14.53 2
prop DECO_Fir_Tree_Big 35.55 5.62 14.80 2
prop DECO_Fir_Tree_Big 42.68 16.87 13.25 0
prop DECO_Fir_Tree -1.82 -6.01 2.93 2
prop DECO_Fir_Tree_Big 32.92 4.53 14.04 3
prop DECO_Fir_Tree 37.12 29.35 13.95 3
prop DECO_Fir_Tree_Big 4.05 -2.62 2.96 2
prop DECO_Fir_Tree_Big -3.60 2.95 3.99 0
prop DECO_Fir_Tree_Big 21.53 18.35 13.71 2
prop DECO_Fir_Tree_Big 3.41 20.30 14.54 2
prop DECO_Fir_Tree_Giant 3.26 -6.04 2.44 2
prop DECO_Fir_Tree_Giant 50.54 36.07 13.79 0
prop DECO_Fir_Tree_Giant 11.11 6.26 11.82 3
prop DECO_Fir_Tree_Giant -4.40 -5.38 6.49 0
prop DECO_Fir_Tree_Giant 26.76 2.93 15.03 2
prop DECO_Fir_Tree_Giant 26.61 -0.69 16.78 2
prop DECO_Fir_Tree_Giant 48.52 0.16 15.06 0
prop DECO_Fir_Tree_Giant -0.08 26.22 15.95 2
prop DECO_Fir_Tree_Giant 20.17 15.41 14.64 0
prop DECO_Fir_Tree_Giant 20.52 6.56 14.72 2
prop DECO_Fir_Tree_Giant 33.38 0.38 17.57 1
prop DECO_Fir_Tree_Giant 61.77 25.87 16.77 1
prop DECO_Fir_Tree_Giant 56.30 28.39 18.85 3
prop DECO_Fir_Tree_Giant -0.25 -10.35 5.61 1
prop DECO_Fir_Tree_Giant -6.07 -9.06 3.48 3
prop DECO_Fir_Tree_Giant -9.71 24.14 10.73 3
prop DECO_Fir_Tree_Giant 44.34 33.24 18.16 3
prop DECO_Fir_Tree_Giant 6.46 3.53 6.47 2
prop DECO_Fir_Tree_Giant 9.75 34.54 14.19 2
prop DECO_Fir_Tree_Giant 9.79 -6.62 6.75 2
prop DECO_Fir_Tree_Giant 58.73 22.75 14.74 1
prop DECO_Fir_Tree_Giant 14.53 30.88 14.20 0
prop DECO_Fir_Tree_Giant 61.91 20.20 16.56 3
prop DECO_Fir_Tree_Giant 54.63 31.60 16.02 0
prop DECO_Fir_Tree_Giant 57.95 17.42 14.20 3
prop DECO_Fir_Tree_Giant -10.08 -1.47 3.00 3
prop DECO_Fir_Tree_Giant 8.90 -0.97 4.51 2
prop DECO_Fir_Tree_Giant 40.15 -2.90 17.51 1
prop DECO_Fir_Tree_Giant 24.73 38.07 17.04 3
prop DECO_Fir_Tree_Giant -10.91 18.44 12.52 1
prop DECO_Fir_Tree_Giant 18.40 32.88 18.14 1
prop DECO_Fir_Tree_Giant 36.29 32.86 15.78 2
prop DECO_Fir_Tree_Giant 59.58 13.35 14.25 1
prop DECO_Fir_Tree_Giant 6.61 -12.27 5.64 0
prop DECO_Fir_Tree_Giant -7.42 18.40 13.60 0
prop DECO_Fir_Tree_Giant 2.76 29.28 16.55 2
prop DECO_Fir_Tree_Giant 35.64 -2.85 15.25 2
prop DECO_Fir_Tree_Giant 47.14 30.44 14.90 2
prop DECO_Fir_Tree_Giant 51.23 5.02 15.43 3
prop DECO_Fir_Tree_Giant 7.14 25.27 16.15 1
prop DECO_Fir_Tree_Giant -4.58 24.25 14.75 1
prop DECO_Fir_Tree_Giant 16.39 4.63 16.09 1
prop DECO_Fir_Tree_Giant 33.60 36.06 15.23 3
prop DECO_Fir_Tree_Giant 44.76 0.19 15.90 2
prop Hill_01_Large 72.53 12.79 11.29 3
prop Hill_01_Large 70.16 21.61 11.24 3
prop Hill_01_Large 68.70 26.42 12.68 0
prop Hill_01_Large 60.82 34.98 13.13 3
prop Hill_01_Large 55.73 37.44 13.62 2
prop Hill_01_Large 48.72 43.77 6.37 3
prop Hill_01_Large 39.87 48.80 11.02 1
prop Hill_01_Large 29.84 48.37 13.83 0
prop Hill_01_Large 17.60 48.15 13.70 2
prop Hill_01_Large 9.32 45.63 10.60 0
prop Hill_01_Large 0.23 42.29 10.13 0
prop Hill_01_Large -6.40 39.50 8.50 0
prop Hill_01_Large -15.58 34.59 8.88 1
prop Hill_01_Large -19.52 28.38 10.97 3
prop Hill_01_Large -21.87 20.71 8.56 3
prop Hill_01_Large -20.35 13.92 9.60 3
prop Hill_01_Large -22.35 5.19 7.22 3
prop Hill_01_Large -19.44 -2.04 6.61 3
prop Hill_01_Large -15.48 -7.81 8.31 0
prop Hill_01_Large -8.66 -11.70 12.61 2
prop Hill_01_Large -0.85 -17.03 7.95 0
prop Hill_01_Large 12.12 -22.08 12.63 0
prop Hill_01_Large 21.37 -21.54 11.78 0
prop Hill_01_Large 30.04 -24.57 11.94 2
prop Hill_01_Large 37.76 -20.68 12.92 1
prop Hill_01_Large 47.19 -18.75 13.21 1
prop Hill_01_Large 54.39 -15.86 6.53 0
prop Hill_01_Large 62.95 -7.26 9.23 2
prop Hill_01_Large 67.48 -1.23 7.06 1
prop Hill_01_Large 70.54 6.15 13.19 0
prop Hill_01_Small 63.93 14.03 11.15 1
prop Hill_01_Small 62.40 21.59 11.27 0
prop Hill_01_Small 55.67 29.64 9.25 1
prop Hill_01_Small 49.08 34.63 11.22 0
prop Hill_01_Small 41.00 37.34 10.87 2
prop Hill_01_Small 30.87 42.72 8.13 0
prop Hill_01_Small 15.93 41.79 5.23 3
prop Hill_01_Small 10.77 40.57 7.38 2
prop Hill_01_Small 0.07 35.03 10.74 2
prop Hill_01_Small -10.55 27.56 5.21 1
prop Hill_01_Small -11.68 22.90 5.44 2
prop Hill_01_Small -14.50 12.09 8.58 3
prop Hill_01_Small -15.02 5.36 10.63 2
prop Hill_01_Small -0.30 -10.78 11.16 3
prop Hill_01_Small 6.38 -11.22 6.16 1
prop Hill_01_Small 15.84 -13.21 10.44 1
prop Hill_01_Small 30.54 -16.69 10.87 2
prop Hill_01_Small 42.22 -14.68 10.06 0
prop Hill_01_Small 45.96 -8.26 11.04 2
prop Hill_01_Small 56.79 -2.64 7.21 2
prop Hill_01_Small 57.51 4.53 7.49 0
woods 7 0 0 0
)PLAN",
// Door 8
R"PLAN(
level 604 like 204 time 780 face 0 name Campfire Hollow
open
lamps 0.05
fences 0.25
base grass
look clearing
floor -2 -2 5 4 24 d10
a -1 0  1 0  -2 -2
b 2 -2
look bare
log 23.4 0 3 0 7
hop tree d12 0 9.2 22.8
log 22.2 0 11 3 11
hop tree d11 5 11.6 21.6
row a 0 3.4 23.4  0 6.6 23.4 3
row a 0 11 22.2  3 11 22.2 3
a 0 9.2  5 11.6
save 0 9.2
sign e .5 9.5 22.8
line Raven_Elevator -2.6 5 26  2.6 5 26
look clearing
floor 7 8 8 8 20.6 d11
save 7.6 11.6
walk Hedgehog 9 9.6 20.6  13 9.6 20.6
walk Hedgehog 13.4 10.4 20.6  13.4 14 20.6
walk Hedgehog 12.6 14.4 20.6  9 14.4 20.6
walk Wintertroll 10 13.6 20.6  10 10.4 20.6
a 8 8  11 8  14 8  14 12  14 15  8 15  12.6 12
b 7 8  7 15  14.4 9.6
c 11 13.4
sign n 11.6 15.2 20.6
foe Campfire 11.2 11.8 20.6 s
prop Smoke 11.2 11.8 22.200000000000003 0
prop Stone_C 11.67 12.20 20.6 0
prop Stone_C 10.80 12.27 20.6 1
prop Stone_C 10.73 11.40 20.6 2
prop Stone_C 11.60 11.33 20.6 3
prop Stone_D 9.60 12.60 20.80 1
prop Stone_D 12.80 10.60 20.80 2
look forest
road 20 11 16 11 18 d11
look bare
log 19.4 11 20 11 24
hop tree d12 11.2 26.2 18.6
spin L 14 27.6 18
hop tree d12 16.8 28.8 17.4
row a 11 20 19.4  11 24 19.4 4
a 11 17  11.2 26.2  16.8 28.8
sign e 16.8 29.2 17.4
b 14 27.6
line Raven_Elevator 8.4 22 21.6  13.6 22 21.6
save 11.2 26.2
sign e 11.6 26.6 18.6
look clearing
floor 19 25 9 1 16.6 d10
floor 19 26 9 1 16.6 d10
floor 19 27 9 1 16.6 d10
floor 19 28 9 1 16.6 d10
floor 19 29 9 1 16.6 d10
floor 19 30 2 1 16.6 d10
floor 22 30 6 1 16.6 d10
floor 19 31 9 1 16.6 d10
floor 19 32 9 1 16.6 d10
floor 19 33 9 1 16.6 d10
floor 21 30 1 1 18.6 d11
save 19.4 28.8
walk Hedgehog_Giant 22 31.4 16.6  26 31.4 16.6
walk Hedgehog 21 27 16.6  24.4 27 16.6
walk Hedgehog 25.8 27 16.6  25.8 30 16.6
walk Yeti_Little 22 32.6 16.6  25 32.6 16.6
a 20 26  23 25.4  26 25.4  27 28  27 31  26 33  23 33  20 32.6  22 29.6
b 19 25  27 33  27 25
c 19 33
c 24 28.4
b 21 30
sign s 24.6 25 16.6
foe Campfire 23.6 29.4 16.6 s
prop Smoke 23.6 29.4 18.200000000000003 0
prop Stone_C 24.07 29.80 16.6 0
prop Stone_C 23.20 29.87 16.6 1
prop Stone_C 23.13 29.00 16.6 2
prop Stone_C 24.00 28.93 16.6 3
prop Stone_D 25.20 29.20 16.80 3
prop Stone_D 22.20 28.00 16.80 1
look forest
road 15.6 24 24 24 21 28 21 d10
road 14.6 29 21 31 21 31 18 d10
road 13.6 31 17 31 14 34 14 d10
save 24 23
spike stump 26 21 15.6 e
spike stump 31 19.4 14.6 s
spike stump 31 15.6 13.6 s
sign e 24 20.7 15.6
sign s 31.3 21 14.6
save 33 14
sign e 30.7 14 13.6
a 24 22  25 21  27 21  30 21  31 18  31 17  32 14
b 26 21  31 19.4  31 15.6
look bare
hop tree d11 36.4 14.2 13
log 12.4 38.6 13.6 41.6 13.6
row a 38.8 13.6 12.4  41.4 13.6 12.4 3
a 36.4 14.2
line Raven_Elevator 36.4 11.4 15.4  36.4 17 15.4
look clearing
floor 44 -8 13 1 9.6 d7
floor 44 -7 13 1 9.6 d7
floor 44 -6 13 1 9.6 d7
floor 44 -5 13 1 9.6 d7
floor 44 -4 13 1 9.6 d7
floor 44 -3 13 1 9.6 d7
floor 44 -2 3 1 9.6 d7
floor 48 -2 4 1 9.6 d7
floor 53 -2 4 1 9.6 d7
floor 44 -1 13 1 9.6 d7
floor 44 0 13 1 9.6 d7
floor 44 1 13 1 9.6 d7
floor 44 2 13 1 9.6 d7
floor 44 3 5 1 9.6 d7
floor 50 3 7 1 9.6 d7
floor 44 4 13 1 9.6 d7
floor 44 5 13 1 9.6 d7
floor 52 -2 1 1 11.8 d8
floor 47 -2 1 1 11.8 d8
floor 49 3 1 1 11.4 d8
floor 43 13 1 2 11.6 d8
floor 44 7 2 7 10.6 d8
save 44.4 12.4
sign s 45 9.4 10.6
walk Hedgehog_Giant 53 2.6 9.6 47 2.6 9.6
walk Hedgehog_Giant 46.6 -5 9.6 52.6 -5 9.6
walk Wintertroll 54 -3 9.6 54 1 9.6
walk Wintertroll 45.4 0 9.6 45.4 -4 9.6
walk Yeti_Little 51.6 4.8 9.6 48 4.8 9.6
b 52 -2 47 -2 49 3 56 5 44 -8
a 45 7 44 4 45 2 47.6 1.4 51 1 55 3 55.4 0 55.4 -4 54 -7 51 -7.4 48 -7 44.4 -5
c 56 -8
c 44 5
foe Campfire 50.0 -1.6 9.6 s
prop Smoke 50.0 -1.6 11.2 0
prop Stone_C 50.47 -1.20 9.6 0
prop Stone_C 49.60 -1.13 9.6 1
prop Stone_C 49.53 -2.00 9.6 2
prop Stone_C 50.40 -2.07 9.6 3
foe Campfire 49.3 -2.2 9.6 s
prop Smoke 49.3 -2.2 11.2 0
prop Stone_C 49.77 -1.80 9.6 0
prop Stone_C 48.90 -1.73 9.6 1
prop Stone_C 48.83 -2.60 9.6 2
prop Stone_C 49.70 -2.67 9.6 3
prop Stone_D 51.40 -3.40 9.80 1
prop Stone_D 48.00 0.40 9.80 0
prop Stone_D 54.60 -5.40 9.80 0
look bare
hop treeS d9 57 -9.8 10.6
hop treeS d10 58.8 -11.2 11.8
hop treeS d11 60.8 -10.6 13
look clearing
base snow
floor 63 -12 3 4 14.2 d11
exit 64 -10 15.2
a 57 -9.8 58.8 -11.2 60.8 -10.6
b 65 -12
c 63 -12
sign e 55.6 -8 9.6
save 56 -7
prop House_Deco_02 68.00 -10.00 12.60 1
prop Smoke 68.00 -10.00 17.00 1
dash
hop snowS 14.8 21.6 18.4
life 14.8 21.6
endside
side
hop treeS d9 3.8 16 19.6
c 3.8 16
endside
side
hop treeS d9 30.1 28.4 17.6
life 30.1 28.4
endside
fill
prop Cut_Trunk 26.40 7.91 12.64 1
prop Cut_Trunk 64.97 4.58 8.72 0
prop Cut_Trunk 27.74 38.14 13.79 2
prop Cut_Trunk 4.30 31.35 16.75 0
prop Cut_Trunk 11.14 1.54 16.58 1
prop Cut_Trunk 16.29 37.92 17.23 1
prop Cut_Trunk 3.76 28.59 19.20 0
prop Cut_Trunk 35.63 4.87 11.96 0
prop Cut_Trunk 57.08 11.32 6.93 0
prop Cut_Trunk 14.64 2.16 18.43 3
prop Cut_Trunk 37.04 -10.27 4.84 3
prop Cut_Trunk -3.36 -8.77 25.21 3
prop Cut_Trunk -6.97 -0.81 19.74 3
prop Cut_Trunk 18.49 40.13 12.80 2
prop Cut_Trunk 10.11 -2.75 20.57 2
prop Cut_Trunk -1.96 18.28 17.12 0
prop Cut_Trunk -5.60 8.34 20.45 2
prop Cut_Trunk 38.78 -0.93 10.23 2
prop Cut_Trunk 71.11 -17.64 10.00 2
prop Cut_Trunk 1.64 -10.73 21.88 2
prop Cut_Trunk 22.51 39.81 14.97 2
prop Cut_Trunk 60.27 12.85 10.13 3
prop Cut_Trunk 25.50 40.56 13.46 3
prop Cut_Trunk 63.19 2.60 8.58 2
prop Cut_Trunk 6.75 2.10 24.23 2
prop Cut_Trunk 44.34 20.95 14.11 1
prop Cut_Trunk 21.47 10.82 18.35 0
prop Cut_Trunk 38.84 8.12 9.84 3
prop Cut_Trunk 37.93 29.61 16.57 0
prop Cut_Trunk 36.68 20.28 17.51 1
prop DECO_Fir_Tree 14.95 35.83 14.36 0
prop DECO_Fir_Tree_Big 59.54 5.51 8.26 1
prop DECO_Fir_Tree 60.29 -2.35 7.68 0
prop DECO_Fir_Tree 56.00 10.60 6.45 1
prop DECO_Fir_Tree_Big 16.48 11.42 16.94 3
prop DECO_Fir_Tree 41.13 8.82 8.94 1
prop DECO_Fir_Tree_Big -8.44 -1.37 21.29 1
prop DECO_Fir_Tree 64.75 -16.77 12.67 3
prop DECO_Fir_Tree 3.04 20.20 18.38 2
prop DECO_Fir_Tree 29.65 31.69 13.71 3
prop DECO_Fir_Tree 37.21 19.01 9.58 2
prop DECO_Fir_Tree 33.14 23.50 11.78 0
prop DECO_Fir_Tree 44.29 20.05 9.72 3
prop DECO_Fir_Tree_Big -4.14 12.15 19.48 0
prop DECO_Fir_Tree_Big -3.52 7.36 21.40 3
prop DECO_Fir_Tree 36.02 22.71 10.84 1
prop DECO_Fir_Tree 42.16 19.63 8.96 0
prop DECO_Fir_Tree 43.35 -10.78 7.88 3
prop DECO_Fir_Tree_Big 17.38 2.64 18.02 2
prop DECO_Fir_Tree_Big 54.28 -14.81 8.78 2
prop DECO_Fir_Tree_Big 48.67 13.14 7.05 0
prop DECO_Fir_Tree 5.07 2.34 21.31 3
prop DECO_Fir_Tree -6.39 3.10 22.03 3
prop DECO_Fir_Tree 35.04 32.04 16.57 1
prop DECO_Fir_Tree 61.89 -0.67 7.15 1
prop DECO_Fir_Tree -4.84 -4.01 20.81 0
prop DECO_Fir_Tree 23.91 37.22 13.65 0
prop DECO_Fir_Tree 29.93 25.86 14.57 2
prop DECO_Fir_Tree 46.51 -14.35 6.33 2
prop DECO_Fir_Tree_Big 7.51 -5.51 21.11 0
prop DECO_Fir_Tree 29.31 36.83 14.25 2
prop DECO_Fir_Tree 40.90 -11.65 7.82 1
prop DECO_Fir_Tree 68.86 -6.68 12.06 3
prop DECO_Fir_Tree_Big 47.67 -12.97 8.59 3
prop DECO_Fir_Tree 10.91 32.34 14.34 2
prop DECO_Fir_Tree_Big -2.36 9.20 19.36 3
prop DECO_Fir_Tree 24.59 12.47 11.70 1
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 15.25 24.44 17.00 1
prop DECO_Fir_Tree_Big 67.46 -15.44 11.26 0
prop DECO_Fir_Tree 4.52 23.68 17.98 2
prop DECO_Fir_Tree -2.93 16.10 21.16 3
prop DECO_Fir_Tree 41.55 0.09 6.14 1
prop DECO_Fir_Tree 61.82 4.69 8.19 3
prop DECO_Fir_Tree_Big 51.79 -14.19 5.71 0
prop DECO_Fir_Tree_Big 20.59 38.18 13.57 1
prop DECO_Fir_Tree 62.24 1.95 8.59 2
prop DECO_Fir_Tree 63.70 -6.45 11.87 1
prop DECO_Fir_Tree_Big 19.68 7.64 18.66 3
prop DECO_Fir_Tree -1.03 18.12 16.55 0
prop DECO_Fir_Tree 34.69 16.92 10.46 1
prop DECO_Fir_Tree 40.70 4.18 8.07 1
prop DECO_Fir_Tree 27.82 14.84 11.79 1
prop DECO_Fir_Tree_Big 49.96 15.98 6.87 1
prop DECO_Fir_Tree_Big 5.36 -4.59 22.69 1
prop DECO_Fir_Tree 47.56 16.09 8.91 3
prop DECO_Fir_Tree 21.74 18.87 12.60 3
prop DECO_Fir_Tree 19.29 20.52 13.33 0
prop DECO_Fir_Tree_Big 31.90 34.66 12.86 0
prop DECO_Fir_Tree -2.17 -6.38 21.18 0
prop DECO_Fir_Tree 5.97 -0.30 21.72 3
prop DECO_Fir_Tree 36.12 25.43 13.62 3
prop DECO_Fir_Tree 5.69 28.29 14.67 1
prop DECO_Fir_Tree 37.58 11.38 11.07 2
prop DECO_Fir_Tree 51.82 9.01 8.43 3
prop DECO_Fir_Tree 53.69 11.40 7.78 3
prop DECO_Fir_Tree_Big -0.45 19.98 17.70 0
prop DECO_Fir_Tree 69.27 -15.29 11.66 0
prop DECO_Fir_Tree 15.87 19.19 15.09 0
prop DECO_Fir_Tree 39.15 -3.50 6.63 0
prop DECO_Fir_Tree 67.20 -5.48 10.65 3
prop DECO_Fir_Tree 12.71 34.49 14.74 3
prop DECO_Fir_Tree 17.68 18.94 15.66 3
prop DECO_Fir_Tree_Big 38.95 -9.79 5.69 0
prop DECO_Fir_Tree 50.92 13.84 6.63 3
prop DECO_Fir_Tree_Big 61.86 -3.66 12.54 3
prop DECO_Fir_Tree 38.79 17.48 10.18 2
prop DECO_Fir_Tree 27.99 10.31 12.45 2
prop DECO_Fir_Tree 32.37 37.25 13.16 1
prop DECO_Fir_Tree -6.85 0.76 21.29 3
prop DECO_Fir_Tree 30.14 38.49 12.86 0
prop DECO_Fir_Tree 38.66 5.46 8.08 1
prop DECO_Fir_Tree 48.56 -14.55 6.62 3
prop DECO_Fir_Tree 3.85 -7.22 20.13 3
prop DECO_Fir_Tree 54.29 -11.63 8.75 0
prop DECO_Fir_Tree_Big 4.97 20.75 16.26 2
prop DECO_Fir_Tree 35.24 8.08 11.69 1
prop DECO_Fir_Tree 20.84 39.98 12.61 2
prop DECO_Fir_Tree 45.30 -12.01 8.45 2
prop DECO_Fir_Tree_Big 3.56 -4.33 22.32 1
prop DECO_Fir_Tree 50.50 -11.44 8.55 3
prop DECO_Fir_Tree 37.38 -7.88 7.89 3
prop DECO_Fir_Tree -4.82 14.14 20.93 1
prop DECO_Fir_Tree_Big 6.97 22.80 16.17 0
prop DECO_Fir_Tree 9.94 29.03 16.00 1
prop DECO_Fir_Tree 71.31 -6.53 10.63 1
prop DECO_Fir_Tree_Big -0.04 -8.47 22.02 1
prop DECO_Fir_Tree -3.33 3.03 20.34 1
prop DECO_Fir_Tree_Big 40.19 16.31 9.92 2
prop DECO_Fir_Tree_Big 17.85 38.31 12.77 1
prop DECO_Fir_Tree 20.38 15.98 13.12 0
prop DECO_Fir_Tree 16.84 16.05 19.23 3
prop DECO_Fir_Tree_Big 68.09 -3.68 12.43 3
prop DECO_Fir_Tree_Big 37.96 8.14 10.95 2
prop DECO_Fir_Tree_Big 14.59 31.53 14.68 2
prop DECO_Fir_Tree 20.75 12.54 17.10 0
prop DECO_Fir_Tree 59.06 -4.67 5.63 0
prop DECO_Fir_Tree_Big 33.60 27.01 16.23 2
prop DECO_Fir_Tree 49.07 9.17 8.70 3
prop DECO_Fir_Tree_Big 59.22 -14.44 7.81 1
prop DECO_Fir_Tree 7.75 25.65 14.80 1
prop DECO_Fir_Tree 26.54 8.66 9.89 1
prop DECO_Fir_Tree 58.95 -17.65 9.07 1
prop DECO_Fir_Tree 39.69 -5.35 6.54 1
prop DECO_Fir_Tree 39.69 0.81 8.59 2
prop DECO_Fir_Tree_Big 30.79 8.26 10.23 0
prop DECO_Fir_Tree 62.13 -15.07 12.68 2
prop DECO_Fir_Tree 2.34 6.46 21.05 3
prop DECO_Fir_Tree 15.69 38.83 13.20 3
prop DECO_Fir_Tree 21.58 35.51 13.83 1
prop DECO_Fir_Tree 63.95 -3.95 11.18 3
prop DECO_Fir_Tree_Big 62.83 6.41 6.32 3
prop DECO_Fir_Tree_Big 26.44 13.05 12.52 0
prop DECO_Fir_Tree 60.31 -7.37 10.50 2
prop DECO_Fir_Tree 34.97 10.84 10.22 3
prop DECO_Fir_Tree 45.35 15.44 7.54 1
prop DECO_Fir_Tree_Big 60.96 -5.33 11.79 3
prop DECO_Fir_Tree 37.29 2.26 6.26 2
prop DECO_Fir_Tree 21.36 20.87 12.04 0
prop DECO_Fir_Tree 33.05 9.61 11.02 3
prop DECO_Fir_Tree_Big 9.86 2.30 19.23 1
prop DECO_Fir_Tree_Big 31.81 25.06 15.52 0
prop DECO_Fir_Tree_Big 58.44 7.41 7.17 2
prop DECO_Fir_Tree 58.63 1.92 5.63 1
prop DECO_Fir_Tree_Big 13.79 2.43 17.26 2
prop DECO_Fir_Tree 5.16 25.45 18.23 2
prop DECO_Fir_Tree_Big 33.55 21.02 11.81 0
prop DECO_Fir_Tree_Big 65.60 -18.44 10.99 3
prop DECO_Fir_Tree_Big 8.75 -3.71 20.16 3
prop DECO_Fir_Tree 33.01 30.13 13.89 1
prop DECO_Fir_Tree 19.27 10.38 19.50 3
prop DECO_Fir_Tree 36.57 28.12 15.90 0
prop DECO_Fir_Tree_Big 0.41 16.52 16.39 2
prop DECO_Fir_Tree 16.25 33.38 15.21 3
prop DECO_Fir_Tree 6.05 -7.00 20.93 0
prop DECO_Fir_Tree_Big 42.24 -14.59 8.32 3
prop DECO_Fir_Tree 10.98 4.17 18.73 2
prop DECO_Fir_Tree_Big -4.07 -5.82 22.55 2
prop DECO_Fir_Tree 17.39 20.75 16.35 3
prop DECO_Fir_Tree_Big 18.07 13.94 17.38 3
prop DECO_Fir_Tree_Big -8.86 0.47 21.58 0
prop DECO_Fir_Tree 61.75 -18.84 11.66 0
prop DECO_Fir_Tree 60.57 -13.13 10.93 3
prop DECO_Fir_Tree 37.82 0.22 7.27 0
prop DECO_Fir_Tree 7.03 -3.10 21.23 0
prop DECO_Fir_Tree 6.88 20.96 16.46 1
prop DECO_Fir_Tree_Big 55.59 7.52 6.25 3
prop DECO_Fir_Tree 44.47 17.60 10.27 2
prop DECO_Fir_Tree 37.14 -2.13 6.84 3
prop DECO_Fir_Tree 12.56 30.10 16.21 2
prop DECO_Fir_Tree 39.48 -1.14 7.15 3
prop DECO_Fir_Tree_Big 2.56 4.53 21.14 3
prop DECO_Fir_Tree_Big 41.70 -8.20 8.36 1
prop DECO_Fir_Tree 16.40 4.74 17.32 2
prop DECO_Fir_Tree_Big 46.15 19.16 9.93 3
prop DECO_Fir_Tree 60.45 0.89 6.88 0
prop DECO_Fir_Tree_Big 0.91 21.55 17.26 0
prop DECO_Fir_Tree_Big 27.59 37.55 15.32 1
prop DECO_Fir_Tree 0.21 -5.05 22.77 2
prop DECO_Fir_Tree_Big 39.34 9.43 8.54 1
prop DECO_Fir_Tree 37.45 21.59 12.89 1
prop DECO_Fir_Tree_Big -5.74 3.15 19.09 3
prop DECO_Fir_Tree_Big 72.97 -12.59 12.11 0
prop DECO_Fir_Tree_Big 62.49 5.01 7.82 1
prop DECO_Fir_Tree_Big 65.36 -16.68 11.10 3
prop DECO_Fir_Tree_Big 14.78 1.29 16.35 1
prop DECO_Fir_Tree_Big 60.13 10.62 5.46 0
prop DECO_Fir_Tree_Big 39.33 18.18 8.64 1
prop DECO_Fir_Tree_Big 46.19 16.40 5.85 2
prop DECO_Fir_Tree_Big 24.35 17.64 11.36 2
prop DECO_Fir_Tree_Big 5.62 -3.54 19.86 1
prop DECO_Fir_Tree_Big 18.38 19.21 16.69 2
prop DECO_Fir_Tree_Big 61.66 -0.37 7.30 1
prop DECO_Fir_Tree_Big 56.56 12.27 8.12 2
prop DECO_Fir_Tree_Big 67.65 -5.08 13.07 1
prop DECO_Fir_Tree_Big -5.47 -6.13 21.09 2
prop DECO_Fir_Tree_Big 36.60 0.42 6.10 2
prop DECO_Fir_Tree_Big 68.60 -14.76 10.79 0
prop DECO_Fir_Tree_Big 37.65 10.27 11.36 0
prop DECO_Fir_Tree_Big 69.77 -17.72 10.57 0
prop DECO_Fir_Tree_Big 24.75 39.66 14.70 3
prop DECO_Fir_Tree_Big 5.41 27.64 14.15 2
prop DECO_Fir_Tree_Big 57.84 -18.79 10.70 2
prop DECO_Fir_Tree_Big 20.44 21.02 14.22 1
prop DECO_Fir_Tree_Big 18.25 12.30 19.33 0
prop DECO_Fir_Tree_Giant 36.38 -9.19 6.60 1
prop DECO_Fir_Tree_Giant 25.89 6.39 8.83 3
prop DECO_Fir_Tree_Giant 3.91 31.33 14.98 1
prop DECO_Fir_Tree_Giant 4.21 21.59 14.75 2
prop DECO_Fir_Tree_Giant 11.26 42.07 16.25 3
prop DECO_Fir_Tree_Giant 23.36 14.99 15.46 0
prop DECO_Fir_Tree_Giant 33.03 43.20 13.27 1
prop DECO_Fir_Tree_Giant 34.20 -3.13 5.14 1
prop DECO_Fir_Tree_Giant 61.50 -3.48 9.36 2
prop DECO_Fir_Tree_Giant 56.03 15.49 7.62 1
prop DECO_Fir_Tree_Giant 6.68 -9.73 23.51 2
prop DECO_Fir_Tree_Giant 69.09 -0.80 13.57 2
prop DECO_Fir_Tree_Giant 22.77 8.12 20.48 1
prop DECO_Fir_Tree_Giant 7.79 -3.10 22.37 1
prop DECO_Fir_Tree_Giant 30.47 40.80 12.27 0
prop DECO_Fir_Tree_Giant -12.70 11.87 18.09 2
)PLAN",
R"PLAN(
prop DECO_Fir_Tree_Giant 13.30 38.29 13.43 2
prop DECO_Fir_Tree_Giant 6.82 35.75 15.62 1
prop DECO_Fir_Tree_Giant 31.82 5.74 8.66 0
prop DECO_Fir_Tree_Giant -3.57 23.18 17.14 0
prop DECO_Fir_Tree_Giant 71.57 -16.23 9.40 2
prop DECO_Fir_Tree_Giant 18.70 4.73 20.30 0
prop DECO_Fir_Tree_Giant 47.88 19.78 7.42 1
prop DECO_Fir_Tree_Giant -9.07 3.04 20.90 0
prop DECO_Fir_Tree_Giant 41.30 32.11 13.97 2
prop DECO_Fir_Tree_Giant 46.78 -14.64 5.13 1
prop DECO_Fir_Tree_Giant 61.36 10.92 8.88 0
prop DECO_Fir_Tree_Giant 23.25 41.42 13.93 2
prop DECO_Fir_Tree_Giant 32.47 37.59 13.59 0
prop DECO_Fir_Tree_Giant 35.03 -12.78 9.12 0
prop DECO_Fir_Tree_Giant 74.99 -3.15 13.56 3
prop DECO_Fir_Tree_Giant 37.56 31.90 16.29 1
prop DECO_Fir_Tree_Giant 12.38 -6.35 23.27 3
prop DECO_Fir_Tree_Giant 32.80 -9.90 9.30 0
prop DECO_Fir_Tree_Giant -12.26 -6.67 22.87 3
prop DECO_Fir_Tree_Giant -3.84 17.90 16.03 3
prop DECO_Fir_Tree_Giant 52.65 18.36 8.94 2
prop DECO_Fir_Tree_Giant -5.80 -10.14 20.33 2
prop DECO_Fir_Tree_Giant -13.41 1.18 20.74 0
prop DECO_Fir_Tree_Giant 58.95 -19.89 10.92 2
prop DECO_Fir_Tree_Giant 36.71 -18.21 6.81 1
prop DECO_Fir_Tree_Giant 37.88 21.57 10.97 2
prop DECO_Fir_Tree_Giant -14.36 -2.95 23.46 2
prop DECO_Fir_Tree_Giant 11.14 35.35 14.18 2
prop DECO_Fir_Tree_Giant 63.36 -0.12 6.49 3
prop DECO_Fir_Tree_Giant 2.03 -9.47 23.76 3
prop DECO_Fir_Tree_Giant -0.41 26.87 15.97 2
prop DECO_Fir_Tree_Giant -0.57 -13.46 22.54 2
prop DECO_Fir_Tree_Giant 35.69 1.82 7.35 3
prop DECO_Fir_Tree_Giant 3.26 -13.04 21.63 2
prop DECO_Fir_Tree_Giant 5.60 25.03 16.96 1
prop DECO_Fir_Tree_Giant 72.62 -7.48 9.48 1
prop DECO_Fir_Tree_Giant 15.12 -2.90 19.32 2
prop DECO_Fir_Tree_Giant 39.52 -15.05 6.32 0
prop DECO_Fir_Tree_Giant 67.86 -18.65 13.27 2
prop DECO_Fir_Tree_Giant 68.66 7.10 4.77 3
prop DECO_Fir_Tree_Giant 28.02 43.24 16.49 1
prop DECO_Fir_Tree_Giant -12.86 6.84 23.51 2
prop DECO_Fir_Tree_Giant 28.54 3.41 9.52 2
prop DECO_Fir_Tree_Giant 28.64 8.98 9.17 2
prop Hill_01_Large 80.81 11.52 11.50 1
prop Hill_01_Large 82.57 16.84 11.59 3
prop Hill_01_Large 82.99 23.52 10.51 3
prop Hill_01_Large 80.74 28.98 16.46 3
prop Hill_01_Large 72.34 34.43 13.19 1
prop Hill_01_Large 70.61 40.69 16.15 1
prop Hill_01_Large 63.15 42.95 17.98 2
prop Hill_01_Large 57.06 46.88 11.91 1
prop Hill_01_Large 47.62 50.41 11.05 3
prop Hill_01_Large 39.90 55.21 13.53 3
prop Hill_01_Large 29.82 55.90 15.08 3
prop Hill_01_Large 19.73 52.57 10.73 1
prop Hill_01_Large 15.05 52.32 11.01 3
prop Hill_01_Large 8.05 51.00 17.56 2
prop Hill_01_Large -1.44 45.07 10.96 3
prop Hill_01_Large -8.49 39.01 8.90 3
prop Hill_01_Large -13.18 37.89 13.70 1
prop Hill_01_Large -18.41 31.07 17.35 1
prop Hill_01_Large -19.09 24.56 13.88 2
prop Hill_01_Large -19.77 18.31 12.95 2
prop Hill_01_Large -25.29 10.03 10.75 3
prop Hill_01_Large -20.76 3.70 15.96 2
prop Hill_01_Large -17.52 -2.39 16.49 3
prop Hill_01_Large -17.66 -8.60 8.07 3
prop Hill_01_Large -13.91 -15.37 17.21 3
prop Hill_01_Large -4.79 -19.66 17.98 0
prop Hill_01_Large -3.38 -23.12 10.23 2
prop Hill_01_Large 6.30 -27.07 10.52 0
prop Hill_01_Large 14.63 -28.14 15.66 2
prop Hill_01_Large 21.01 -31.05 9.26 3
prop Hill_01_Large 31.17 -32.83 16.30 1
prop Hill_01_Large 40.87 -28.76 10.99 0
prop Hill_01_Large 46.88 -31.10 14.29 1
prop Hill_01_Large 56.08 -26.70 8.66 0
prop Hill_01_Large 60.81 -22.72 14.96 2
prop Hill_01_Large 77.23 -8.22 17.40 2
prop Hill_01_Large 82.69 -3.80 14.62 3
prop Hill_01_Large 81.98 4.91 11.39 0
prop Hill_01_Small 82.71 11.75 11.68 0
prop Hill_01_Small 76.15 21.29 9.33 2
prop Hill_01_Small 79.13 26.81 15.41 3
prop Hill_01_Small 67.59 32.61 9.05 0
prop Hill_01_Small 61.18 44.30 8.00 3
prop Hill_01_Small 54.65 48.32 13.31 2
prop Hill_01_Small 41.92 49.40 13.79 1
prop Hill_01_Small 32.78 46.90 7.77 2
prop Hill_01_Small 20.98 49.39 12.13 1
prop Hill_01_Small 10.00 48.26 7.96 2
prop Hill_01_Small -1.80 43.24 15.96 0
prop Hill_01_Small -12.26 32.88 7.14 3
prop Hill_01_Small -17.44 27.84 7.65 3
prop Hill_01_Small -19.35 18.33 11.79 1
prop Hill_01_Small -21.62 9.60 10.91 1
prop Hill_01_Small -19.70 1.21 7.23 0
prop Hill_01_Small -11.98 -5.55 12.84 3
prop Hill_01_Small -10.60 -12.34 12.34 1
prop Hill_01_Small -0.73 -21.11 12.36 2
prop Hill_01_Small 10.04 -22.21 8.33 3
prop Hill_01_Small 21.25 -28.74 11.44 1
prop Hill_01_Small 31.01 -30.79 9.35 1
prop Hill_01_Small 39.81 -25.07 8.21 1
prop Hill_01_Small 50.85 -23.67 10.42 2
prop Hill_01_Small 74.27 -5.91 9.30 3
prop Hill_01_Small 78.02 4.78 14.54 1
woods 18 0 0 0
)PLAN",
