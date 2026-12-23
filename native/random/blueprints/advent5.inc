// The Advent calendar, Snowbound Castle: one idea behind each door. Every level can be walked to its exit, and all its presents found, with the
// original run and double jump. Made with a drawing program: the numbers are cells of 3 m.
// Door 17
R"PLAN(
level 601 like 401 time 840 face 0 name Broken Drawbridge
open
lamps 0.1
fences 0.05
base stone
look yard
floor -1 -2 3 4 14 d11
a -1 0  1 0
b 0 -2
look bare
rise Rising_Plank 0 3.3 13.2 15.4
rise Rising_Plank 0 5.5 16 13.6
rise Rising_Plank 0 7.7 13.8 16.2
row a 0 3.3 16  0 5.5 16.4 2
a 0 7.7
look yard
floor -2 9 5 3 15 d12
save 0 9.6
a -2 10  2 10
b -2 11  2 9
floor 0 12 1 1 15 d12
floor -4 13 9 1 15.6 d12
floor -4 14 9 1 15.6 d12
floor -4 15 9 1 15.6 d12
floor -4 16 3 1 15.6 d12
floor 2 16 3 1 15.6 d12
floor -4 17 9 1 15.6 d12
floor -4 18 9 1 15.6 d12
floor -4 19 9 1 15.6 d12
floor -4 20 9 1 15.6 d12
floor -1 16 3 1 17.4 d14
wall w -4 13 8 15.6
wall e 4 13 4 15.6
walk Wintertroll -2.6 14.4 15.6  -2.6 19 15.6
walk Wintertroll 2.8 18.8 15.6  -.6 18.8 15.6
walk Yeti_Little 3 14 15.6  3 16.6 15.6
floor -4 21 2 2 18 d15
foe Snowman_Standing -3.6 21.6 18 s
a -3 13  -4 16  -1 18  2 14  4 16  -1 20  2 20
b -1 16  1 16  -4 20
c 0 16
c -4 22
sign e 4.2 19.4 15.6
floor 5 18 4 2 17 d14
save 5.4 18.4
wall n 5 19 4 17
wall s 5 18 4 17
look bare
rise Rising_Plank 10.1 18.6 16 18.6
rise Rising_Plank 12.3 18.6 19 16.4
line Raven_Elevator 11.2 15.4 21  11.2 21.8 21
row a 6 18.5 17  8 18.5 17 2
a 10.1 18.6
b 12.3 18.6
look yard
floor 14 17 4 4 18 d15
save 14.4 17.4
wall s 14 17 4 18
wall e 17 17 4 18
walk Wintertroll 16.4 18 18  16.4 20 18
a 14 17  17 17
b 17 20
sign n 15.4 20.4 18
look bare
ride Rising_Plank 15 22 18.4  15 25 19.4
rise Rising_Plank 17.2 26 18.6 21
rise Rising_Plank 15.4 27.8 21.6 19.4
row a 15 22.4 19.4  15 24.6 20.2 2
a 17.2 26
b 15.4 27.8
line Raven_Elevator 12 24 23  18.6 24 23
look yard
floor 9 29 11 1 21 d17
floor 9 30 11 1 21 d17
floor 9 31 11 1 21 d17
floor 9 32 11 1 21 d17
floor 9 33 4 1 21 d17
floor 16 33 4 1 21 d17
floor 9 34 4 1 21 d17
floor 16 34 4 1 21 d17
floor 9 35 4 1 21 d17
floor 16 35 4 1 21 d17
floor 9 36 11 1 21 d17
floor 9 37 11 1 21 d17
floor 9 38 11 1 21 d17
floor 9 39 11 1 21 d17
prop Castle_Keep 14.00 34.00 30.40 0
save 16.6 29.4
wall e 19 29 11 21
wall s 9 29 5 21
wall n 9 39 11 21
walk Wintertroll_Auto_Big 11.4 32 21  11.4 36.6 21
walk Wintertroll 18 32 21  18 36.4 21
walk Wintertroll 13 38 21  16.6 38 21
walk Yeti_Short 13.6 30.6 21  10.4 30.6 21
foe Snowman_Standing 18.6 38.6 21 w
a 12 29  10 29  19 30  19 34  19 37  16 37  12 37  10 38  9 35  9 32
b 9 29  9 39  19 39
c 9 37
look bare
hop snowS 15.23 31.69 23.70
a 15.23 31.69
hop snowS 13.10 31.54 24.80
a 13.10 31.54
rise Rising_Plank 11.57 33.02 25.30 26.80
b 11.57 33.02
hop snowS 11.65 35.15 27.00
a 11.65 35.15
save 11.65 35.15
hop snowS 13.28 36.52 28.10
a 13.28 36.52
rise Rising_Plank 15.39 36.22 28.60 30.10
b 15.39 36.22
hop snowS 16.58 34.45 30.30
a 16.58 34.45
c 14.6 34
line Raven_Elevator 9.8 36.8 28  18.2 36.8 28
rise Rising_Plank 10.6 34 30 32.4
rise Rising_Plank 8.4 34 33 30.4
rise Rising_Plank 6.2 34 30.8 33.2
row a 10.6 34 32.2  6.2 34 33.4 3
sign w 12.9 33.2 31
look yard
floor 1 32 4 5 32.4 d28
wall s 1 32 4 32.4
save 3.6 34
a 4 32  4 36
b 1 36
c 1 32
sign n 2.8 36.2 32.4
look bare
rise Rising_Plank 2.5 38.4 31.4 34
rise Rising_Plank 2.5 40.6 34.6 32
line Raven_Elevator -.6 39.5 37  5.6 39.5 37
a 2.5 38.4
b 2.5 40.6
look yard
floor 0 42 7 7 34.2 d30
wall w 0 42 7 34.2
wall e 6 42 7 34.2
walk Wintertroll_Auto_Big 1.4 45 34.2  5 45 34.2
walk Wintertroll 5 47 34.2  1.4 47 34.2
foe Snowman_Standing 5.6 48.4 34.2 s
prop Snow_Fort 3.4 43.6 34.2 0
a 0 44  6 44  0 47  6 47
b 0 42  6 42
sign n 1.6 48.4 34.2
floor 1 49 3 1 35.4 d31
floor 1 50 3 3 36.4 d32
exit 2 51 37.4
c 3 52
life 1 52
side
hop snowS -6.4 17.4 17
c -6.4 17.4
endside
side
hop snowS 19.4 21.6 19.4
c 19.4 21.6
endside
dash
hop snowS 9 22.4 18.4
life 9 22.4
endside
fill
prop Castle_Tower -4.10 10.80 19.50 3
prop Castle_Tower 4.10 10.80 19.50 2
prop Castle_Tower -1.40 39.40 38.00 2
prop Castle_Tower 6.60 39.40 38.00 2
prop Castle_Keep -7.80 10.80 20.20 1
prop Castle_Tower -7.80 24.60 21.50 2
prop Castle_Keep 3.40 24.60 20.20 0
prop Castle_Tower 3.40 29.00 21.50 0
prop Castle_Wall -7.80 13.12 19.00 1
prop Castle_Wall -7.80 16.18 19.00 1
prop Castle_Wall -7.80 19.23 19.00 1
prop Castle_Wall -7.80 22.28 19.00 1
prop Castle_Wall -5.40 24.60 19.00 0
prop Castle_Wall -2.20 24.60 19.00 0
prop Castle_Wall 1.00 24.60 19.00 0
prop Castle_Wall 3.40 26.80 19.00 1
prop Castle_Tower 7.80 10.80 21.20 1
prop Castle_Keep 20.60 10.80 22.50 3
prop Castle_Tower 20.60 25.60 21.20 3
prop Castle_Keep 23.40 28.60 22.50 2
prop Castle_Tower 23.40 42.60 21.20 2
prop Castle_Keep 9.40 42.60 22.50 3
prop Castle_Wall 10.00 10.80 20.00 0
prop Castle_Wall 12.80 10.80 20.00 0
prop Castle_Wall 15.60 10.80 20.00 0
prop Castle_Wall 18.40 10.80 20.00 0
prop Castle_Wall 20.60 13.25 20.00 1
prop Castle_Wall 20.60 16.55 20.00 1
prop Castle_Wall 20.60 19.85 20.00 1
prop Castle_Wall 20.60 23.15 20.00 1
prop Castle_Wall 22.00 27.10 20.00 1
prop Castle_Wall 23.40 30.95 20.00 1
prop Castle_Wall 23.40 34.05 20.00 1
prop Castle_Wall 23.40 37.15 20.00 1
prop Castle_Wall 23.40 40.25 20.00 1
prop Castle_Wall 21.05 42.60 20.00 0
prop Castle_Wall 17.95 42.60 20.00 0
prop Castle_Wall 14.85 42.60 20.00 0
prop Castle_Wall 11.75 42.60 20.00 0
prop House_Deco_02 -12.02 25.48 7.30 1
prop House_Deco_02 31.20 24.23 5.39 2
prop House_Deco_03 -11.79 43.23 20.13 0
prop House_Deco_01 -17.08 20.45 4.10 3
prop House_Deco_03 12.10 -3.19 0.71 2
prop House_Deco_03 -10.10 -5.60 1.13 2
prop House_Deco_05 -13.60 2.44 -0.21 2
prop House_Deco_03 16.92 4.44 5.34 1
prop House_Deco_02 31.49 27.88 6.88 3
prop House_Deco_05 13.56 51.22 21.42 2
prop House_Deco_05 23.78 8.63 6.22 0
prop House_Deco_01 7.55 -11.18 2.68 3
prop House_Deco_01 -18.26 15.20 6.39 0
prop House_Deco_03 11.23 4.54 2.53 3
prop House_Deco_02 -7.61 54.94 22.46 2
prop House_Deco_04 -15.91 8.17 4.16 2
prop House_Deco_04 -11.39 -1.83 2.67 2
prop House_Deco_03 27.44 48.38 7.73 1
prop House_Deco_05 17.50 47.93 10.94 0
prop House_Deco_02 29.52 38.13 7.46 1
prop House_Deco_04 -9.93 -11.21 3.51 0
prop House_Deco_01 -8.47 5.45 4.82 2
prop Mountain_Large 21.65 5.78 19.07 3
prop Mountain_Large -15.33 12.78 19.17 2
prop Mountain_Large 12.60 -8.30 14.29 0
prop Mountain_Large 23.63 52.70 26.54 3
prop Mountain_Large 28.52 13.44 23.55 3
prop Mountain_Large -13.98 38.95 33.27 1
prop Mountain_Large -15.86 0.76 15.76 1
prop Mountain_Large 5.09 -10.22 12.32 1
prop Mountain_Large 16.99 57.86 37.61 2
prop Mountain_Large 28.29 33.96 25.62 2
prop Mountain_Small -13.47 22.54 11.53 0
prop Mountain_Small -10.34 41.15 33.15 1
prop Mountain_Small 28.15 33.05 20.60 2
prop Mountain_Small -15.77 12.10 16.97 1
prop Mountain_Small 29.33 20.18 18.44 1
prop Mountain_Small 27.70 16.14 13.33 1
prop Mountain_Small -5.57 -9.36 8.52 3
prop Mountain_Small -6.05 31.48 30.10 1
prop Mountain_Small 25.66 12.45 17.21 2
prop Mountain_Small -8.51 -2.83 14.50 1
prop Mountain_Small -9.45 2.78 10.31 2
prop Mountain_Small 9.82 53.90 33.03 2
prop DECO_Fir_Tree_Big -4.99 50.31 31.33 3
prop DECO_Fir_Tree_Big 27.45 36.41 16.68 2
prop DECO_Fir_Tree_Big 24.73 22.95 14.49 1
prop DECO_Fir_Tree -13.68 18.87 13.02 0
)PLAN",
R"PLAN(
prop DECO_Fir_Tree -5.17 -5.30 11.77 0
prop DECO_Fir_Tree_Big -6.72 -8.26 11.85 2
prop DECO_Fir_Tree_Big -2.99 -5.88 8.34 1
prop DECO_Fir_Tree_Big 5.06 4.69 13.94 3
prop DECO_Fir_Tree_Big -6.38 52.27 33.51 2
prop DECO_Fir_Tree -2.22 -10.22 10.79 0
prop DECO_Fir_Tree -1.65 50.82 30.74 1
prop DECO_Fir_Tree_Big -4.38 47.14 31.31 3
prop DECO_Fir_Tree -4.28 32.48 26.77 0
prop DECO_Fir_Tree_Big -3.31 29.91 26.50 2
prop DECO_Fir_Tree_Big 7.95 -6.95 10.59 3
prop DECO_Fir_Tree -4.21 54.26 32.38 1
prop DECO_Fir_Tree 6.90 24.67 14.75 1
prop DECO_Fir_Tree 2.50 -10.10 8.79 0
prop DECO_Fir_Tree 5.65 6.64 12.12 1
prop DECO_Fir_Tree 4.29 -2.20 10.83 0
prop DECO_Fir_Tree -11.11 15.64 13.49 0
prop DECO_Fir_Tree_Big 0.38 -6.74 9.51 0
prop DECO_Fir_Tree_Big -2.91 45.09 30.56 1
prop DECO_Fir_Tree_Big 25.05 17.45 16.15 0
prop DECO_Fir_Tree 23.07 46.67 18.67 0
prop DECO_Fir_Tree_Big -6.73 30.11 27.84 2
prop DECO_Fir_Tree_Big -4.74 -2.78 11.41 1
prop DECO_Fir_Tree 6.27 54.59 33.63 0
prop DECO_Fir_Tree_Big -2.72 4.24 7.50 1
prop DECO_Fir_Tree -6.87 46.92 30.09 1
prop DECO_Fir_Tree_Big 0.58 56.75 33.26 3
prop DECO_Fir_Tree 11.85 46.50 31.25 1
prop DECO_Fir_Tree_Big -3.89 2.57 8.37 3
prop DECO_Fir_Tree_Big 8.37 6.96 10.58 2
prop DECO_Fir_Tree -3.46 36.52 27.53 1
prop DECO_Fir_Tree 7.90 3.07 10.42 0
prop DECO_Fir_Tree 27.19 40.01 18.67 1
prop DECO_Fir_Tree_Big -13.35 21.07 13.00 0
prop DECO_Fir_Tree_Big 12.19 25.99 14.55 3
prop DECO_Fir_Tree_Big 5.31 -7.24 9.14 3
prop DECO_Fir_Tree 7.07 5.10 9.85 0
prop DECO_Fir_Tree -4.79 9.05 12.50 1
prop DECO_Fir_Tree -5.68 39.96 28.36 0
prop DECO_Fir_Tree 3.48 5.92 12.01 3
prop DECO_Fir_Tree_Big 7.57 57.60 32.63 2
prop DECO_Fir_Tree 6.72 -2.40 11.57 3
prop DECO_Fir_Tree -5.27 45.17 30.14 3
prop DECO_Fir_Tree -4.80 57.03 32.96 3
prop DECO_Fir_Tree -8.35 44.84 28.60 2
prop DECO_Fir_Tree 6.20 39.16 16.27 3
prop DECO_Fir_Tree 10.13 49.57 30.77 2
prop DECO_Fir_Tree_Big -8.02 40.34 31.07 3
prop DECO_Fir_Tree -7.91 35.68 27.04 3
prop DECO_Fir_Tree_Big -5.65 5.37 10.84 3
prop DECO_Fir_Tree_Big -0.20 39.15 25.80 1
prop DECO_Fir_Tree -8.39 42.70 31.65 3
prop DECO_Fir_Tree 2.90 -7.26 11.37 0
prop DECO_Fir_Tree -10.85 8.20 11.43 2
prop DECO_Fir_Tree -12.29 10.08 12.63 2
prop DECO_Fir_Tree_Big 24.46 14.69 15.74 3
prop DECO_Fir_Tree -2.43 40.72 28.55 0
prop DECO_Fir_Tree 26.81 30.52 18.20 3
prop DECO_Fir_Tree -4.40 6.96 10.54 0
prop DECO_Fir_Tree_Big -9.50 28.20 14.45 2
prop DECO_Fir_Tree -13.49 13.73 14.37 0
prop DECO_Fir_Tree 9.87 -1.29 11.13 3
prop DECO_Fir_Tree_Big -3.20 52.20 33.99 2
prop DECO_Fir_Tree -8.57 -3.09 10.56 3
prop DECO_Fir_Tree_Big 7.54 14.53 14.37 0
prop DECO_Fir_Tree 12.23 22.03 13.67 1
prop DECO_Fir_Tree_Big 15.63 45.81 16.51 0
prop DECO_Fir_Tree_Big -0.23 28.62 27.78 3
prop DECO_Fir_Tree_Big -4.21 0.46 10.71 3
prop DECO_Fir_Tree_Big 5.78 2.45 9.55 3
prop DECO_Fir_Tree_Big 4.85 56.97 31.19 3
prop DECO_Fir_Tree -7.64 2.40 9.54 2
prop DECO_Fir_Tree -1.33 -8.24 10.42 2
prop DECO_Fir_Tree_Big 27.93 22.33 13.85 3
prop DECO_Fir_Tree -13.33 16.74 13.07 3
prop DECO_Fir_Tree_Big -2.20 57.23 31.55 3
prop DECO_Fir_Tree -3.39 38.74 31.07 2
prop DECO_Fir_Tree -11.39 12.61 13.75 2
prop DECO_Fir_Tree_Big 10.19 56.07 33.60 3
prop DECO_Fir_Tree_Big -7.55 49.34 30.76 2
prop DECO_Fir_Tree -7.44 32.40 28.63 2
prop DECO_Fir_Tree_Big 6.67 51.33 31.73 3
prop DECO_Fir_Tree 26.91 19.56 14.92 0
prop DECO_Fir_Tree -11.82 22.88 13.34 0
prop DECO_Fir_Tree_Big -8.64 -0.43 9.26 1
prop DECO_Fir_Tree_Big 8.15 0.84 11.15 0
prop DECO_Fir_Tree_Big 9.70 46.22 31.47 3
prop DECO_Fir_Tree_Big 6.54 -5.44 8.87 3
prop DECO_Fir_Tree 27.67 28.34 16.20 3
prop DECO_Fir_Tree 3.72 55.14 34.33 0
prop DECO_Fir_Tree_Big 6.82 27.12 15.42 2
prop DECO_Fir_Tree -5.47 35.67 27.89 3
prop DECO_Fir_Tree 24.00 20.51 14.79 0
prop DECO_Fir_Tree_Big 14.25 47.53 31.30 3
prop DECO_Fir_Tree_Big 21.13 47.27 15.70 1
prop DECO_Fir_Tree 9.80 2.24 10.92 3
prop DECO_Fir_Tree_Big -3.04 42.80 30.51 2
prop DECO_Fir_Tree_Big 11.25 53.85 28.78 1
prop DECO_Fir_Tree 24.05 12.54 15.20 3
prop DECO_Fir_Tree_Big 9.56 14.44 11.92 1
prop DECO_Fir_Tree_Big 9.12 53.23 30.32 3
prop DECO_Fir_Tree_Big 2.76 3.24 8.67 2
prop DECO_Fir_Tree -4.50 -8.30 10.93 0
prop DECO_Fir_Tree_Big -1.26 53.72 33.35 0
prop DECO_Fir_Tree -2.88 34.10 29.31 1
prop DECO_Fir_Tree -5.76 42.30 28.67 2
prop Mountain_Large 52.31 20.32 17.71 2
prop Mountain_Large 51.87 28.64 13.78 2
prop Mountain_Large 48.93 37.92 12.80 0
prop Mountain_Large 44.74 46.61 12.29 2
prop Mountain_Large 41.18 53.46 19.98 2
prop Mountain_Large 34.34 60.59 12.61 3
prop Mountain_Large 26.24 62.53 16.78 1
prop Mountain_Large 20.28 67.12 9.53 1
prop Mountain_Large 14.99 69.89 9.24 1
prop Mountain_Large 3.96 70.25 11.28 1
prop Mountain_Large -3.34 67.87 15.62 1
prop Mountain_Large -10.79 64.66 14.04 0
prop Mountain_Large -15.53 58.60 18.53 1
prop Mountain_Large -21.53 55.71 12.18 2
prop Mountain_Large -26.82 46.20 10.08 2
prop Mountain_Large -28.33 38.97 10.11 2
prop Mountain_Large -32.92 32.47 8.83 0
prop Mountain_Large -33.90 23.74 12.49 0
prop Mountain_Large -34.69 14.10 12.48 0
prop Mountain_Large -29.87 4.26 10.64 3
prop Mountain_Large -26.68 -2.97 9.85 3
prop Mountain_Large -21.12 -9.27 14.27 0
prop Mountain_Large -18.76 -14.71 10.64 3
prop Mountain_Large -8.65 -21.21 17.38 1
prop Mountain_Large -2.01 -22.02 18.29 0
prop Mountain_Large 3.27 -25.59 17.96 2
prop Mountain_Large 13.41 -25.82 19.54 2
prop Mountain_Large 19.47 -23.92 11.45 1
prop Mountain_Large 29.52 -21.40 11.00 3
prop Mountain_Large 35.57 -14.05 17.16 3
prop Mountain_Large 37.83 -9.05 12.58 1
prop Mountain_Large 43.37 -4.52 15.67 0
prop Mountain_Large 49.75 6.93 9.30 1
prop Mountain_Large 50.35 15.63 17.48 0
prop Mountain_Large 62.10 22.40 26.35 1
prop Mountain_Large 60.00 37.93 18.72 1
prop Mountain_Large 55.11 50.81 23.30 2
prop Mountain_Large 50.93 58.13 31.12 0
prop Mountain_Large 38.89 71.15 18.47 3
prop Mountain_Large 26.49 77.28 30.37 2
prop Mountain_Large 16.98 77.83 27.12 1
prop Mountain_Large 0.99 80.52 18.19 2
prop Mountain_Large -12.50 72.96 17.45 3
prop Mountain_Large -19.01 70.20 21.71 1
prop Mountain_Large -30.22 60.79 28.10 2
prop Mountain_Large -36.80 51.64 27.08 1
prop Mountain_Large -39.65 38.69 29.27 2
prop Mountain_Large -41.36 23.92 22.34 3
prop Mountain_Large -40.49 9.84 19.81 1
prop Mountain_Large -36.68 -6.81 21.63 3
prop Mountain_Large -32.28 -15.09 16.86 2
prop Mountain_Large -22.99 -26.45 31.14 0
prop Mountain_Large -9.11 -30.92 26.52 3
prop Mountain_Large 1.39 -35.39 24.30 3
prop Mountain_Large 14.91 -37.32 18.40 3
prop Mountain_Large 23.99 -33.44 16.77 2
prop Mountain_Large 37.24 -24.66 18.82 0
prop Mountain_Large 46.99 -16.43 26.03 1
prop Mountain_Large 51.52 -5.89 27.02 1
prop Mountain_Large 59.54 7.93 25.82 2
woods 27 0 0 0
)PLAN",
// Door 18
R"PLAN(
level 602 like 401 time 840 face 0 name Raven Gallery
open
lamps 0.1
fences 0
base stone
look yard
floor -1 -2 3 4 18 d15
wall s -1 -2 3 18
a -1 0  1 0
b 1 -2
look bare
road 18 0 2 0 9 d15
row a 0 3 18  0 9 18 5
line Raven_Elevator -3 5 20.6  3 5 20.6
line Raven_Elevator 3 7.6 20.6  -3 7.6 20.6
prop Castle_Keep 0.00 12.20 19.20 0
save 0 12.2 19.2
b .6 12.8
sign e 1.2 13.4 20
road 19.6 3 12 8 12 8 16 12 16 d17
a 3 12  5 12  7 12  8 14  8 16  10 16
b 8 12  12 16
trap A 14 16 19.8
line Raven_Elevator 5.4 9.6 22  5.4 14.6 22
line Raven_Elevator 10.4 13.6 22  10.4 18.6 22
look yard
floor 16 13 8 8 20.4 d17
save 16.6 15.6
wall e 23 13 8 20.4
wall s 16 13 8 20.4
walk Wintertroll 18.6 14.4 20.4  22 14.4 20.4
walk Wintertroll 22.4 19 20.4  19 19 20.4
walk Yeti_Little 20 16.6 20.4  22.4 16.6 20.4
floor 21 21 3 2 22.6 d19
foe Snowman_Standing 22.4 21.6 22.6 s
a 17 13  20 13  23 15  23 18  20 18  17 20  18 17
b 23 13  21 22
c 23 22
prop Snow_Fort 19 15.8 20.4 0
prop Snow_Fort 20.6 18.4 20.4 1
sign n 17 20.4 20.4
sign n 20.7 21.4 22.6
look bare
hop pillar d18 17 23.2 20.8
a 17 23.2
hop pillar d18 17.4 25.4 21.3
a 17.4 25.4
hop pillar d18 16.6 27.6 21.8
b 16.6 27.6
hop pillar d18 17.2 29.8 22.3
a 17.2 29.8
line Raven_Elevator 13.6 24.3 23.6  20.6 24.3 23.6
line Raven_Elevator 20.6 28.7 24.6  13.6 28.7 24.6
road 22.6 17 32 17 34 13 34 13 38 9 38 d20
save 17 32
sign n 18.2 25.4 21.8
a 17 33  15 34  13 35  13 37  11 38
b 13 34  9 38
sign w 17.4 34.3 22.6
sign w 13.4 38.3 22.6
line Raven_Elevator 15 31.4 25  15 36.6 25
line Raven_Elevator 10.4 36 25  15.6 36 25
line Raven_Elevator 11 35.4 25  11 40.6 25
prop Castle_Keep 6.20 38.00 23.60 0
save 6.2 38 23.6
b 6.2 38.6
look bare
prop Castle_Tower 1.40 36.40 33.00 0
hop snowS 3.80 35.53 24.40
a 3.80 35.53
hop snowS 2.67 34.19 25.55
b 2.67 34.19
hop pillar d20 0.96 33.89 26.70
a 0.96 33.89
hop snowS -0.55 34.76 27.85
a -0.55 34.76
hop snowS -1.15 36.40 29.00
b -1.15 36.40
save -1.15 36.40
hop pillar d20 -0.55 38.04 30.15
a -0.55 38.04
hop snowS 0.96 38.91 31.30
a 0.96 38.91
hop snowS 2.67 38.61 32.45
b 2.67 38.61
line Raven_Elevator -2.6 33 29  5.4 33 29
line Raven_Elevator 5.4 40 32  -2.6 40 32
look yard
floor -4 41 9 7 33.4 d29
save 1.6 41.6
wall n -4 47 9 33.4
wall w -4 41 7 33.4
walk Wintertroll_Auto_Big 0 44.6 33.4  -2.6 44.6 33.4
walk Yeti_Short 2.4 46 33.4  -1 46 33.4
walk Yeti_Little -2 42 33.4  -.4 42 33.4
prop Snow_Fort 1.2 43.6 33.4 0
a 3 43  4 46  1 47  -3 47  -4 44  -2 43
b -4 47  -4 41
c 4 41
sign e 4.4 45.4 33.4
look bare
trap A 6.2 45 33.8
hop pillar d28 8.2 45 34.6
a 8.2 45
look yard
floor 10 43 4 5 35.4 d31
exit 12 45 36.4
a 10 47
b 13 43
c 13 47
life 13 45
side
hop snowS -3.6 14.6 20
c -3.6 14.6
endside
side
hop snowS 20.2 30.4 22.8
c 20.2 30.4
endside
dash
hop snowS 9.4 32 24
life 9.4 32
endside
fill
line Raven_Elevator 7.2 41.6 37  7.2 48 37
prop Castle_Keep -4.00 -1.00 21.70 1
prop Castle_Tower -4.00 8.80 23.00 0
prop Castle_Keep -4.00 16.60 21.70 3
prop Castle_Tower 4.20 16.60 23.00 2
prop Castle_Keep 4.20 20.00 21.70 1
prop Castle_Tower 13.00 20.00 23.00 1
prop Castle_Keep 13.00 31.00 21.70 3
prop Castle_Wall -4.00 1.17 20.50 1
prop Castle_Wall -4.00 3.90 20.50 1
prop Castle_Wall -4.00 6.63 20.50 1
prop Castle_Wall -4.00 11.15 20.50 1
prop Castle_Wall -1.55 16.60 20.50 0
prop Castle_Wall 1.75 16.60 20.50 0
prop Castle_Wall 4.20 18.30 20.50 1
prop Castle_Wall 6.80 20.00 20.50 0
prop Castle_Wall 10.40 20.00 20.50 0
prop Castle_Wall 13.00 22.37 20.50 1
prop Castle_Wall 13.00 25.50 20.50 1
prop Castle_Wall 13.00 28.63 20.50 1
prop Castle_Tower 4.00 7.60 22.70 3
prop Castle_Keep 12.00 8.60 24.00 1
prop Castle_Tower 26.40 8.60 22.70 3
prop Castle_Keep 26.40 24.60 24.00 2
prop Castle_Tower 21.00 24.60 22.70 3
prop Castle_Keep 21.00 37.40 24.00 2
prop Castle_Tower 16.60 37.40 22.70 1
prop Castle_Keep 16.60 41.60 24.00 2
prop Castle_Wall 6.40 7.90 21.50 0
prop Castle_Wall 9.60 8.30 21.50 0
prop Castle_Wall 14.40 8.60 21.50 0
prop Castle_Wall 17.60 8.60 21.50 0
prop Castle_Wall 20.80 8.60 21.50 0
prop Castle_Wall 24.00 8.60 21.50 0
prop Castle_Wall 26.40 10.84 21.50 1
prop Castle_Wall 26.40 13.72 21.50 1
prop Castle_Wall 26.40 16.60 21.50 1
prop Castle_Wall 26.40 19.48 21.50 1
prop Castle_Wall 26.40 22.36 21.50 1
prop Castle_Wall 23.70 24.60 21.50 0
prop Castle_Wall 21.00 26.80 21.50 1
prop Castle_Wall 21.00 32.40 21.50 1
prop Castle_Wall 21.00 35.20 21.50 1
prop Castle_Wall 18.80 37.40 21.50 0
prop Castle_Wall 16.60 39.50 21.50 1
prop Castle_Wall 14.40 41.60 21.50 0
prop Castle_Wall 11.60 41.60 21.50 0
prop Castle_Tower -7.00 38.00 36.20 0
prop Castle_Keep -7.00 50.40 37.50 2
prop Castle_Tower 16.60 50.40 36.20 1
prop Castle_Wall -7.00 40.15 35.00 1
prop Castle_Wall -7.00 42.85 35.00 1
prop Castle_Wall -7.00 45.55 35.00 1
prop Castle_Wall -7.00 48.25 35.00 1
prop Castle_Wall -4.63 50.40 35.00 0
prop Castle_Wall -1.49 50.40 35.00 0
prop Castle_Wall 1.66 50.40 35.00 0
prop Castle_Wall 4.80 50.40 35.00 0
prop Castle_Wall 7.94 50.40 35.00 0
prop Castle_Wall 11.09 50.40 35.00 0
prop Castle_Wall 14.23 50.40 35.00 0
prop House_Deco_02 -13.11 23.33 5.39 3
prop House_Deco_04 -10.38 3.31 4.57 1
prop House_Deco_02 4.42 23.55 9.09 2
prop House_Deco_02 12.69 -5.44 7.26 3
prop House_Deco_02 -15.27 35.97 20.68 3
prop House_Deco_04 21.36 53.43 23.01 1
prop House_Deco_01 34.75 20.11 6.91 3
prop House_Deco_05 24.33 36.26 10.67 3
prop House_Deco_02 27.53 4.65 6.13 2
prop House_Deco_05 -16.49 49.22 18.75 1
prop House_Deco_03 21.92 46.94 24.75 0
prop House_Deco_04 -10.26 -1.91 4.62 0
prop House_Deco_04 30.11 7.25 6.25 0
prop House_Deco_03 -6.86 -6.39 5.66 1
prop House_Deco_05 25.56 41.47 11.50 3
prop House_Deco_04 11.78 55.12 21.53 2
prop Mountain_Large 7.15 -12.39 18.82 1
prop Mountain_Large 20.04 1.90 25.73 2
prop Mountain_Large 37.19 25.92 26.45 1
prop Mountain_Large -10.70 21.40 21.00 3
prop Mountain_Large -16.65 40.03 35.51 1
prop Mountain_Large -13.50 15.50 20.97 2
prop Mountain_Large 35.29 15.09 26.12 0
prop Mountain_Large 17.57 57.23 40.24 0
prop Mountain_Large -5.46 61.40 35.58 0
prop Mountain_Large 30.03 1.81 21.69 1
prop Mountain_Large -11.67 9.70 21.58 2
prop Mountain_Large 2.56 59.72 33.35 3
prop Mountain_Small 21.23 42.04 35.99 0
prop Mountain_Small 32.66 13.81 14.49 3
prop Mountain_Small 21.20 49.34 31.49 1
prop Mountain_Small 23.74 45.05 35.69 0
prop Mountain_Small 2.95 27.38 22.61 1
prop Mountain_Small -8.92 55.94 31.45 3
prop Mountain_Small 4.49 -10.72 13.65 1
prop Mountain_Small -13.75 49.54 25.45 0
prop Mountain_Small -6.16 -10.82 14.40 3
prop Mountain_Small 31.86 25.50 17.63 2
prop Mountain_Small 12.85 2.45 19.02 1
prop Mountain_Small 17.59 4.83 12.45 1
prop Mountain_Small -10.61 15.53 16.96 1
prop Mountain_Small -8.83 22.33 17.16 1
prop DECO_Fir_Tree_Big 1.28 29.58 21.83 0
prop DECO_Fir_Tree 31.10 16.60 14.74 2
prop DECO_Fir_Tree_Big 5.17 0.25 14.51 3
prop DECO_Fir_Tree_Big 29.79 22.02 18.28 3
prop DECO_Fir_Tree_Big -10.85 39.38 29.23 2
prop DECO_Fir_Tree_Big 26.86 33.72 17.95 0
prop DECO_Fir_Tree_Big -4.66 -8.68 14.67 1
prop DECO_Fir_Tree_Big -10.86 50.62 28.34 0
)PLAN",
R"PLAN(
prop DECO_Fir_Tree_Big -3.85 -5.33 12.61 2
prop DECO_Fir_Tree 7.14 -6.08 15.26 3
prop DECO_Fir_Tree 24.22 38.88 16.87 0
prop DECO_Fir_Tree 11.03 12.22 16.45 3
prop DECO_Fir_Tree_Big 24.01 4.71 15.59 0
prop DECO_Fir_Tree 31.03 12.57 17.89 3
prop DECO_Fir_Tree_Big 7.97 0.43 14.50 0
prop DECO_Fir_Tree_Big 9.79 24.23 14.95 2
prop DECO_Fir_Tree -2.33 20.04 15.92 0
prop DECO_Fir_Tree_Big 7.69 54.08 31.84 1
prop DECO_Fir_Tree_Big 19.78 44.65 33.34 0
prop DECO_Fir_Tree -3.64 29.87 23.14 1
prop DECO_Fir_Tree 2.71 -6.42 15.56 3
prop DECO_Fir_Tree_Big -2.64 33.21 22.79 2
prop DECO_Fir_Tree_Big 6.46 34.29 21.34 0
prop DECO_Fir_Tree_Big 15.69 46.26 32.80 0
prop DECO_Fir_Tree_Big -8.40 34.54 25.76 0
prop DECO_Fir_Tree_Big -0.26 30.94 23.45 2
prop DECO_Fir_Tree -8.14 7.02 12.79 3
prop DECO_Fir_Tree_Big 6.91 41.31 28.31 2
prop DECO_Fir_Tree_Big 5.66 -9.60 12.50 2
prop DECO_Fir_Tree 0.14 54.01 27.85 3
prop DECO_Fir_Tree 8.93 -3.51 13.68 2
prop DECO_Fir_Tree -3.59 21.78 16.62 2
prop DECO_Fir_Tree 18.77 53.89 31.45 3
prop DECO_Fir_Tree -1.09 -4.71 12.20 1
prop DECO_Fir_Tree 4.57 54.02 27.75 3
prop DECO_Fir_Tree_Big -7.82 54.73 28.28 2
prop DECO_Fir_Tree -1.28 -10.60 15.31 3
prop DECO_Fir_Tree -7.17 31.35 22.64 1
prop DECO_Fir_Tree 9.55 4.60 14.52 3
prop DECO_Fir_Tree 5.89 55.64 27.66 1
prop DECO_Fir_Tree_Big -5.71 34.65 24.15 0
prop DECO_Fir_Tree_Big -11.51 12.07 14.97 3
prop DECO_Fir_Tree -6.53 20.31 14.94 0
prop DECO_Fir_Tree_Big -11.67 14.07 17.27 2
prop DECO_Fir_Tree -10.46 36.43 28.82 2
prop DECO_Fir_Tree_Big -5.78 22.39 16.81 0
prop DECO_Fir_Tree_Big 25.08 31.76 17.85 0
prop DECO_Fir_Tree 5.24 -7.12 14.23 0
prop DECO_Fir_Tree_Big 28.04 29.63 17.74 3
prop DECO_Fir_Tree -7.69 -3.88 13.33 2
prop DECO_Fir_Tree_Big 12.65 5.36 15.47 0
prop DECO_Fir_Tree_Big -8.23 18.59 14.91 0
prop DECO_Fir_Tree 14.01 53.86 33.10 0
prop DECO_Fir_Tree 17.00 5.14 16.02 1
prop DECO_Fir_Tree_Big 3.27 -8.58 13.06 2
prop DECO_Fir_Tree_Big 0.25 26.14 23.86 2
prop DECO_Fir_Tree_Big 31.52 24.81 19.65 2
prop DECO_Fir_Tree -7.20 14.05 15.04 3
prop DECO_Fir_Tree_Big 6.77 29.38 21.99 0
prop DECO_Fir_Tree_Big -10.28 19.52 14.31 2
prop DECO_Fir_Tree 9.47 55.93 30.91 3
prop DECO_Fir_Tree -3.85 26.45 22.65 2
prop DECO_Fir_Tree 29.60 17.97 15.46 1
prop DECO_Fir_Tree 4.04 31.56 20.11 2
prop DECO_Fir_Tree 9.16 28.68 20.54 1
prop DECO_Fir_Tree 0.55 -9.49 13.35 2
prop DECO_Fir_Tree_Big 4.80 27.98 19.51 2
prop DECO_Fir_Tree_Big 24.35 28.53 16.94 2
prop DECO_Fir_Tree -10.35 17.04 17.83 0
prop DECO_Fir_Tree_Big 9.71 34.98 19.61 3
prop DECO_Fir_Tree_Big 20.03 51.03 31.80 0
prop DECO_Fir_Tree 0.75 20.61 16.20 0
prop DECO_Fir_Tree -1.54 28.58 23.48 0
prop DECO_Fir_Tree_Big 5.33 -3.38 13.39 2
prop DECO_Fir_Tree -7.33 -0.98 13.45 1
prop DECO_Fir_Tree -9.30 10.16 17.87 2
prop DECO_Fir_Tree_Big 3.19 4.07 12.13 1
prop DECO_Fir_Tree -3.27 54.81 27.80 1
prop DECO_Fir_Tree_Big 17.74 45.18 29.75 2
prop DECO_Fir_Tree -8.31 1.05 15.49 2
prop DECO_Fir_Tree 3.20 25.65 24.53 3
prop DECO_Fir_Tree_Big -11.48 42.25 31.19 0
prop DECO_Fir_Tree 15.81 55.17 31.80 1
prop DECO_Fir_Tree_Big -9.43 52.96 27.91 0
prop DECO_Fir_Tree -10.84 46.03 30.03 0
prop DECO_Fir_Tree -9.36 14.49 15.35 2
prop DECO_Fir_Tree 2.32 53.65 29.13 0
prop DECO_Fir_Tree_Big -1.02 55.63 28.68 1
prop DECO_Fir_Tree -7.41 4.65 12.55 1
prop DECO_Fir_Tree 31.25 19.86 17.92 3
prop DECO_Fir_Tree -1.38 -8.02 12.33 2
prop DECO_Fir_Tree_Big 6.57 26.44 18.73 2
prop DECO_Fir_Tree -12.77 40.06 28.84 0
prop DECO_Fir_Tree 19.84 5.22 16.01 2
prop DECO_Fir_Tree -7.70 29.30 25.22 0
prop DECO_Fir_Tree_Big 24.52 33.76 18.50 0
prop DECO_Fir_Tree -8.04 16.48 17.32 0
prop DECO_Fir_Tree 1.97 -4.46 15.05 1
prop DECO_Fir_Tree 22.26 41.11 17.43 3
prop DECO_Fir_Tree_Big 2.12 55.72 27.83 1
prop DECO_Fir_Tree 18.30 47.41 32.01 3
prop DECO_Fir_Tree_Big -12.12 37.69 28.87 1
prop DECO_Fir_Tree_Big -12.69 47.08 28.01 2
prop DECO_Fir_Tree 21.91 4.39 18.17 0
prop DECO_Fir_Tree_Big 9.89 1.10 14.45 2
prop DECO_Fir_Tree_Big -3.55 -10.43 13.07 1
prop DECO_Fir_Tree 20.12 42.47 30.99 0
prop DECO_Fir_Tree_Big 21.97 43.77 30.62 3
prop DECO_Fir_Tree_Big -5.48 53.76 28.64 3
prop DECO_Fir_Tree_Big 29.95 10.60 15.47 2
prop Mountain_Large 55.01 24.08 13.81 2
prop Mountain_Large 51.03 35.41 17.37 3
prop Mountain_Large 50.02 41.47 11.70 2
prop Mountain_Large 46.71 51.28 21.78 2
prop Mountain_Large 40.52 60.66 20.02 0
prop Mountain_Large 36.98 64.92 16.71 0
prop Mountain_Large 32.07 69.37 17.49 0
prop Mountain_Large 23.40 70.79 10.89 2
prop Mountain_Large 14.78 73.75 13.81 1
prop Mountain_Large 7.84 77.22 11.47 3
prop Mountain_Large -2.52 72.72 14.51 2
prop Mountain_Large -10.33 68.62 20.36 3
prop Mountain_Large -17.91 62.89 10.25 1
prop Mountain_Large -21.98 59.48 11.39 1
prop Mountain_Large -25.71 48.38 21.57 2
prop Mountain_Large -31.37 41.83 13.70 2
prop Mountain_Large -30.92 31.97 16.08 0
prop Mountain_Large -33.98 26.14 14.20 2
prop Mountain_Large -34.17 16.42 19.39 3
prop Mountain_Large -31.21 8.95 18.92 1
prop Mountain_Large -27.98 0.44 10.78 2
prop Mountain_Large -22.71 -9.08 18.52 2
prop Mountain_Large -16.21 -14.79 14.30 0
prop Mountain_Large -7.38 -21.96 10.30 2
prop Mountain_Large -0.64 -24.94 17.32 1
prop Mountain_Large 4.66 -22.06 13.44 0
prop Mountain_Large 15.35 -24.63 15.87 2
prop Mountain_Large 21.27 -23.34 12.88 2
prop Mountain_Large 29.26 -21.84 10.60 2
prop Mountain_Large 35.25 -16.05 15.34 2
prop Mountain_Large 39.37 -7.52 10.02 0
prop Mountain_Large 49.07 0.05 20.87 3
prop Mountain_Large 49.25 7.75 16.50 1
prop Mountain_Large 51.77 14.65 18.08 1
prop Mountain_Large 61.06 23.40 26.72 3
prop Mountain_Large 63.74 36.98 31.98 3
prop Mountain_Large 59.65 53.33 27.08 3
prop Mountain_Large 51.94 65.43 24.96 3
prop Mountain_Large 37.26 74.09 27.34 0
prop Mountain_Large 29.66 79.33 18.99 2
prop Mountain_Large 15.55 87.49 29.30 0
prop Mountain_Large 6.06 86.62 18.27 0
prop Mountain_Large -6.27 79.97 21.93 0
prop Mountain_Large -18.68 76.52 26.34 3
prop Mountain_Large -28.60 63.38 31.14 0
prop Mountain_Large -35.37 50.84 29.99 0
prop Mountain_Large -40.88 38.96 25.65 1
prop Mountain_Large -44.04 22.59 30.68 3
prop Mountain_Large -40.48 11.00 29.33 2
prop Mountain_Large -39.36 -1.84 32.76 3
prop Mountain_Large -30.50 -15.03 21.02 2
prop Mountain_Large -17.56 -25.99 23.03 3
prop Mountain_Large -5.43 -34.36 28.26 1
prop Mountain_Large 1.47 -34.89 30.58 1
prop Mountain_Large 16.10 -34.71 30.62 2
prop Mountain_Large 26.00 -30.90 31.41 1
prop Mountain_Large 38.28 -29.13 25.31 3
prop Mountain_Large 47.33 -16.09 26.75 0
prop Mountain_Large 54.75 -0.77 33.85 2
prop Mountain_Large 64.45 10.42 25.77 1
woods 28 0 0 0
)PLAN",
// Door 19
R"PLAN(
level 603 like 402 time 840 face 0 name Great Hall
open
lamps 0.06
fences 0
base stone
look yard
floor -2 -2 5 4 14 d11
a -2 0  2 0
b 0 -2
floor -1 2 3 2 15 d12
a 1 2
floor -1 4 3 2 16 d13
a -1 4
floor -1 6 3 2 17 d14
a 1 6
floor -1 8 3 2 18 d15
a -1 8
prop Nutcracker -2.2 2.6 14 1
prop Nutcracker 2.2 2.6 14 3
prop Candle -2 -2 14 0
prop Candle 2 -2 14 0
floor 0 10 1 1 18.6 d15
floor -4 11 9 1 19 d16
floor -4 12 9 1 19 d16
floor -4 13 9 1 19 d16
floor -4 14 6 1 19 d16
floor 4 14 1 1 19 d16
floor -4 15 9 1 19 d16
floor -4 16 9 1 19 d16
floor -4 17 9 1 19 d16
floor -4 18 9 1 19 d16
floor 2 14 2 1 20.8 d18
save 0 11.4
wall w -4 11 8 19
wall e 4 11 8 19
walk Wintertroll -2.6 13.4 19  -2.6 17 19
walk Wintertroll 3 17 19  -.6 17 19
walk Yeti_Little -.6 14.6 19  1 13.4 19
a -3 11  3 12  4 15  2 18  -1 18  -4 14
b -4 18  2.5 14  -4 11
c 4 11
sign n 1.2 18.2 19
floor -1 19 3 2 20 d17
a -1 20  1 20
prop Candle -4 18.4 19 0
prop Candle 4.1 18.3 19 0
prop Gift_Deco_Red -6.2 15 20 0
prop Gift_Deco_Blue 6.2 13 20 1
look yard
floor -2 21 5 1 20.6 d17
floor -7 22 15 1 20.6 d17
floor -7 23 15 1 20.6 d17
floor -7 24 2 1 20.6 d17
floor -4 24 9 1 20.6 d17
floor 6 24 2 1 20.6 d17
floor -7 25 2 1 20.6 d17
floor -4 25 9 1 20.6 d17
floor 6 25 2 1 20.6 d17
floor -7 26 2 1 20.6 d17
floor -4 26 9 1 20.6 d17
floor 6 26 2 1 20.6 d17
floor -7 27 2 1 20.6 d17
floor -4 27 3 1 20.6 d17
floor 2 27 3 1 20.6 d17
floor 6 27 2 1 20.6 d17
floor -7 28 2 1 20.6 d17
floor -4 28 3 1 20.6 d17
floor 2 28 3 1 20.6 d17
floor 6 28 2 1 20.6 d17
floor -7 29 6 1 20.6 d17
floor 2 29 6 1 20.6 d17
floor -7 30 15 1 20.6 d17
floor -7 31 15 1 20.6 d17
floor -7 32 3 1 20.6 d17
floor -2 32 5 1 20.6 d17
floor 5 32 3 1 20.6 d17
floor -7 33 15 1 20.6 d17
floor -7 34 15 1 20.6 d17
floor -7 35 15 1 20.6 d17
clear 0 28
prop Fir_Tier_Big 0.00 28.00 21.97 0
prop Fir_Tier_Small 0.00 28.00 25.12 1
prop Fir_Tier_Top 0.00 28.00 27.43 2
prop Fir_Light 1.35 28.00 20.00 0
prop Fir_Light -0.51 29.16 20.48 0
prop Fir_Light -1.08 27.50 20.96 0
prop Fir_Light 0.37 26.95 21.44 0
prop Fir_Light 1.02 28.17 21.92 0
prop Fir_Light 0.06 28.96 22.40 0
prop Fir_Light -0.83 28.28 22.88 0
prop Fir_Light -0.57 27.20 23.36 0
prop Fir_Light 0.53 27.26 23.84 0
prop Fir_Light 0.80 28.23 24.32 0
prop Fir_Light 0.07 28.75 24.80 0
prop Fir_Light -0.60 28.31 25.28 0
prop Fir_Light -0.46 27.62 25.76 0
prop Fir_Light 0.20 27.30 26.24 0
prop Fir_Light 0.64 27.90 26.72 0
prop Fir_Light 0.32 28.47 27.20 0
prop Fir_Light -0.25 28.43 27.68 0
prop Fir_Light -0.42 27.98 28.16 0
prop Fir_Light -0.14 27.69 28.64 0
prop Fir_Light 0.16 27.80 29.12 0
prop Fir_Light 0.18 28.03 29.60 0
prop Fir_Light 0.03 28.10 30.08 0
prop Fir_Bauble_Red 1.28 28.00 20.60 0
prop Fir_Bauble_Gold -0.87 28.80 21.20 0
prop Fir_Bauble_Blue 0.09 26.92 21.80 0
prop Fir_Bauble_Red 0.60 28.78 22.40 0
prop Fir_Bauble_Gold -0.87 27.85 23.00 0
prop Fir_Bauble_Blue 0.82 27.48 23.60 0
prop Fir_Bauble_Red -0.23 28.84 24.20 0
prop Fir_Bauble_Gold -0.36 27.31 24.80 0
prop Fir_Bauble_Blue 0.64 28.23 25.40 0
prop Fir_Bauble_Red -0.73 28.30 26.00 0
prop Fir_Bauble_Gold 0.29 27.37 26.60 0
prop Fir_Bauble_Blue 0.18 28.57 27.20 0
prop Fir_Bauble_Red -0.44 27.75 27.80 0
prop Fir_Bauble_Gold 0.40 27.91 28.40 0
prop Fir_Star 0 28 32.43 2
floor -5 24 1 5 22 d18
floor 5 24 1 5 22 d18
floor -4 32 2 1 22.6 d18
floor 3 32 2 1 22.6 d18
save 0 20.3
wall w -7 22 14 20.6
wall e 7 22 14 20.6
wall s -7 22 5 20.6
wall s 3 22 5 20.6
walk Wintertroll_Auto_Big -2.6 26 20.6  -2.6 31 20.6
walk Yeti_Short 2.6 31 20.6  2.6 26 20.6
walk Wintertroll 6.4 24 20.6  6.4 30 20.6
walk Wintertroll -6.4 30 20.6  -6.4 24 20.6
walk Wintertroll -1.6 34 20.6  2 34 20.6
walk Yeti_Little 3.4 23 20.6  6 23 20.6
walk Yeti_Little -3.4 23 20.6  -6 23 20.6
walk PolarBear 6 34 20.6  6 31.6 20.6
a -3 22  -6 22  -7 26  -7 32  -5 34  -2 33  2 33  5 34  7 32  7 26  6 22  3 22  -2 30  2 27
b -5 24  -5 26  -5 28  5 24  5 26  5 28  -4 32  4 32
c -7 35  7 35
c 0 31
prop Candle -7.1 24.4 20.6 0
prop Candle -7.1 28.4 20.6 0
prop Candle -7.1 33.4 20.6 0
prop Candle 7.1 24.4 20.6 0
prop Candle 7.1 28.4 20.6 0
prop Candle 7.1 33.4 20.6 0
prop Nutcracker -3.8 22.7 20.6 0
prop Nutcracker 3.8 22.7 20.6 0
sign n -.6 35.4 20.6
sign n 6.6 32.8 20.6
floor -1 36 3 2 22 d19
save 6.6 36.4
floor 2 37 3 2 23.6 d20
floor 5 36 3 3 25.2 d22
a 3 38  5 38
b 7 38
sign s 6.4 36 25.2
look bare
on Wreath 6.4 33.8 26.4  5.2 31.6 27.4  3.4 29.9 28.4
rise Bauble_Float_Red 3.2 26.8 27.4 29.8
on Wreath 1.4 24.4 29.8  -1.6 23.6 30.4
rise Bauble_Float_Gold -4 25 29.4 31.6
on Wreath -5.2 27.8 31.8  -6.9 30.4 32.6
a 6.4 33.8  5.2 31.6  3.4 29.9  1.4 24.4  -5.2 27.8
b 3.2 26.8  -4 25  -6.9 30.4
save 1.4 24.4 29.8
sign w .7 25.1 30.4
line Raven_Elevator 7 28.4 31.4  -.8 24.8 33.4
c -1.6 23.6
look yard
floor -11 32 3 5 33.4 d30
save -9.4 33
foe Yeti_Short -10.6 36.2 33.4 s
a -9 32  -11 34
b -11 32
sign n -8.6 36.4 33.4
floor -10 37 3 3 34.4 d31
floor -9 40 9 7 35.2 d32
save -6 40.4
wall w -9 40 7 35.2
wall e -1 40 7 35.2
walk Wintertroll_Auto_Big -7 43 35.2  -3 43 35.2
walk Wintertroll -2 41.6 35.2  -2 45 35.2
walk Yeti_Short -8 45 35.2  -5 45.4 35.2
prop Snow_Fort -5 41.8 35.2 0
a -9 41  -8 43  -4 41  -1 42  -1 46  -3 46  -7 46
b -9 46  -1 40
c -9 40
sign n -4.4 46.3 35.2
floor -6 47 3 2 36.4 d33
floor -7 49 5 4 37.4 d34
exit -5 51 38.4
a -6 48  -4 48
b -7 49
c -3 52
life -7 52
side
hop snowS -6.6 9.4 20
c -6.6 9.4
endside
dash
hop snowS 10.6 30 22.4
life 10.6 30
endside
fill
prop Nutcracker -8 46.1 35.2 0
prop Nutcracker -2 46.1 35.2 0
prop Candle -7.1 49 37.4 0
prop Candle -2.9 49 37.4 0
prop Candle -8.9 43.6 35.2 0
prop Candle -1 44 35.2 0
prop Castle_Keep -7.40 18.00 26.50 0
prop Castle_Tower -11.00 18.00 25.20 0
prop Castle_Keep -11.00 28.00 26.50 1
prop Castle_Wall -7.40 13.20 24.00 1
prop Castle_Wall -7.40 15.87 24.00 1
prop Castle_Wall -9.20 18.00 24.00 0
prop Castle_Wall -11.00 20.20 24.00 1
prop Castle_Wall -11.00 23.00 24.00 1
prop Castle_Wall -11.00 25.80 24.00 1
prop Castle_Tower 7.40 8.40 25.20 3
prop Castle_Keep 7.40 18.00 26.50 2
prop Castle_Tower 11.00 18.00 25.20 2
prop Castle_Keep 11.00 40.60 26.50 1
prop Castle_Tower 2.40 40.60 25.20 2
prop Castle_Wall 7.40 10.53 24.00 1
prop Garland_Bow 7.90 10.53 23.40 1
prop Castle_Wall 7.40 13.20 24.00 1
prop Garland_Bow 7.90 13.20 23.40 1
prop Castle_Wall 7.40 15.87 24.00 1
prop Garland_Bow 7.90 15.87 23.40 1
prop Castle_Wall 9.20 18.00 24.00 0
prop Garland_Bow 9.20 17.50 23.40 0
prop Castle_Wall 11.00 20.30 24.00 1
prop Garland_Bow 11.50 20.30 23.40 1
prop Castle_Wall 11.00 23.30 24.00 1
prop Garland_Bow 11.50 23.30 23.40 1
prop Castle_Wall 11.00 26.30 24.00 1
prop Garland_Bow 11.50 26.30 23.40 1
prop Castle_Wall 11.00 32.30 24.00 1
prop Garland_Bow 11.50 32.30 23.40 1
prop Castle_Wall 11.00 35.30 24.00 1
prop Garland_Bow 11.50 35.30 23.40 1
prop Castle_Wall 11.00 38.30 24.00 1
prop Garland_Bow 11.50 38.30 23.40 1
prop Castle_Wall 8.45 40.60 24.00 0
prop Garland_Bow 8.45 40.10 23.40 0
prop Castle_Wall 4.95 40.60 24.00 0
prop Garland_Bow 4.95 40.10 23.40 0
)PLAN",
R"PLAN(
prop Castle_Tower -13.60 36.00 40.20 0
prop Castle_Keep -13.60 55.00 41.50 2
prop Castle_Tower 1.60 55.00 40.20 3
prop Castle_Keep 1.60 44.60 41.50 2
prop Castle_Wall -13.60 38.25 39.00 1
prop Garland_Bow -13.10 38.25 38.40 1
prop Castle_Wall -13.60 41.15 39.00 1
prop Garland_Bow -13.10 41.15 38.40 1
prop Castle_Wall -13.60 44.05 39.00 1
prop Garland_Bow -13.10 44.05 38.40 1
prop Castle_Wall -13.60 46.95 39.00 1
prop Garland_Bow -13.10 46.95 38.40 1
prop Castle_Wall -13.60 49.85 39.00 1
prop Garland_Bow -13.10 49.85 38.40 1
prop Castle_Wall -13.60 52.75 39.00 1
prop Garland_Bow -13.10 52.75 38.40 1
prop Castle_Wall -11.44 55.00 39.00 0
prop Garland_Bow -11.44 54.50 38.40 0
prop Castle_Wall -8.72 55.00 39.00 0
prop Garland_Bow -8.72 54.50 38.40 0
prop Castle_Wall -6.00 55.00 39.00 0
prop Garland_Bow -6.00 54.50 38.40 0
prop Castle_Wall -3.28 55.00 39.00 0
prop Garland_Bow -3.28 54.50 38.40 0
prop Castle_Wall -0.56 55.00 39.00 0
prop Garland_Bow -0.56 54.50 38.40 0
prop Castle_Wall 1.60 52.73 39.00 1
prop Garland_Bow 2.10 52.73 38.40 1
prop Castle_Wall 1.60 49.80 39.00 1
prop Garland_Bow 2.10 49.80 38.40 1
prop Castle_Wall 1.60 46.87 39.00 1
prop Garland_Bow 2.10 46.87 38.40 1
prop House_Deco_05 18.35 21.46 5.65 1
prop House_Deco_02 12.03 48.91 13.25 1
prop House_Deco_04 10.68 -11.47 1.73 0
prop House_Deco_01 -17.11 21.34 9.06 0
prop House_Deco_05 13.11 -4.30 3.67 3
prop House_Deco_01 -20.16 35.15 19.01 3
prop House_Deco_03 22.31 31.28 9.46 1
prop House_Deco_03 -12.26 12.13 9.88 1
prop House_Deco_05 11.27 44.08 13.67 2
prop House_Deco_03 -20.75 42.52 20.92 2
prop House_Deco_04 -21.08 38.74 20.76 0
prop House_Deco_01 -12.38 -5.29 2.87 1
prop House_Deco_05 -17.39 38.46 19.60 0
prop House_Deco_05 -11.59 -0.72 2.55 3
prop House_Deco_04 -17.48 27.56 19.60 3
prop House_Deco_04 -17.01 49.41 23.86 2
prop House_Deco_01 -9.61 3.98 7.55 0
prop House_Deco_04 9.82 52.20 20.99 3
prop Mountain_Large -15.96 57.49 42.64 0
prop Mountain_Large 19.26 39.51 27.37 2
prop Mountain_Large 23.58 24.63 27.24 0
prop Mountain_Large -19.55 7.96 19.63 2
prop Mountain_Large 13.87 15.11 18.65 0
prop Mountain_Large -23.84 27.96 36.67 3
prop Mountain_Large 14.30 -8.66 12.34 2
prop Mountain_Large 16.33 -1.51 17.69 2
prop Mountain_Large -9.63 61.84 39.39 3
prop Mountain_Large -9.97 -11.25 18.93 1
prop Mountain_Large 18.14 7.08 18.41 2
prop Mountain_Large -13.45 -2.82 19.42 2
prop Mountain_Small -15.30 25.91 33.89 1
prop Mountain_Small 5.45 54.86 36.03 3
prop Mountain_Small 8.34 46.96 26.07 0
prop Mountain_Small -4.83 61.18 33.63 0
prop Mountain_Small -16.51 11.20 16.20 2
prop Mountain_Small -15.55 15.36 20.79 1
prop Mountain_Small 17.43 33.24 15.27 2
prop Mountain_Small 13.02 11.93 15.16 2
prop Mountain_Small -15.72 58.43 32.55 1
prop Mountain_Small 13.94 6.64 18.10 3
prop Mountain_Small -5.73 -10.62 12.68 3
prop Mountain_Small 2.23 -12.83 12.44 1
prop Mountain_Small -19.16 47.41 34.37 1
prop Mountain_Small 11.76 -1.71 9.25 3
prop DECO_Fir_Tree -14.56 11.21 15.57 0
prop DECO_Fir_Tree_Big -10.17 -3.91 9.94 2
prop DECO_Fir_Tree -5.19 0.35 9.43 0
prop DECO_Fir_Tree_Big -3.65 -5.18 8.23 2
prop DECO_Fir_Tree -4.64 5.19 12.25 3
prop DECO_Fir_Tree 14.76 40.46 19.71 3
prop DECO_Fir_Tree 19.20 27.98 17.64 2
prop DECO_Fir_Tree 15.51 21.94 15.41 1
prop DECO_Fir_Tree 12.96 10.45 14.57 1
prop DECO_Fir_Tree_Big 3.93 5.17 13.57 0
prop DECO_Fir_Tree_Big 17.11 30.56 17.42 3
prop DECO_Fir_Tree 15.20 29.02 18.20 0
prop DECO_Fir_Tree_Big 9.17 -2.17 10.34 1
prop DECO_Fir_Tree_Big -1.70 -9.89 10.24 2
prop DECO_Fir_Tree_Big -3.99 -9.42 9.19 3
prop DECO_Fir_Tree -9.49 59.14 33.60 3
prop DECO_Fir_Tree_Big -16.83 32.36 28.81 0
prop DECO_Fir_Tree 16.71 27.55 20.23 2
prop DECO_Fir_Tree 6.92 45.64 19.74 0
prop DECO_Fir_Tree -2.10 58.98 32.95 1
prop DECO_Fir_Tree 8.87 -5.30 11.36 3
prop DECO_Fir_Tree_Big -6.54 60.38 31.83 3
prop DECO_Fir_Tree_Big 5.88 -5.52 10.70 1
prop DECO_Fir_Tree_Big 8.60 1.51 8.55 2
prop DECO_Fir_Tree 6.12 47.52 32.13 3
prop DECO_Fir_Tree 9.87 5.93 13.38 0
prop DECO_Fir_Tree_Big -7.45 -2.51 9.52 1
prop DECO_Fir_Tree -14.66 29.01 30.38 2
prop DECO_Fir_Tree_Big 5.28 55.41 32.96 3
prop DECO_Fir_Tree_Big -18.00 34.05 29.91 1
prop DECO_Fir_Tree_Big -7.57 -6.39 8.28 2
prop DECO_Fir_Tree 0.16 -4.60 10.51 1
prop DECO_Fir_Tree -12.96 4.15 14.82 3
prop DECO_Fir_Tree 7.24 3.43 9.22 1
prop DECO_Fir_Tree_Big -19.17 32.17 28.75 3
prop DECO_Fir_Tree 6.55 -3.63 10.50 1
prop DECO_Fir_Tree -16.91 44.50 29.96 3
prop DECO_Fir_Tree 8.04 43.97 19.81 3
prop DECO_Fir_Tree -3.81 7.22 14.00 2
prop DECO_Fir_Tree 2.42 -9.92 11.63 0
prop DECO_Fir_Tree_Big -8.86 -0.33 10.01 2
prop DECO_Fir_Tree_Big 11.77 12.58 14.16 3
prop DECO_Fir_Tree 4.29 -3.95 8.74 1
prop DECO_Fir_Tree -15.58 9.18 16.76 1
prop DECO_Fir_Tree_Big 5.24 -10.17 9.73 3
prop DECO_Fir_Tree_Big 18.19 32.61 19.27 2
prop DECO_Fir_Tree 3.81 -6.70 9.20 0
prop DECO_Fir_Tree -15.38 25.25 28.28 0
prop DECO_Fir_Tree_Big -6.40 -9.32 11.65 3
prop DECO_Fir_Tree -11.09 14.66 15.58 3
prop DECO_Fir_Tree 14.51 24.37 19.94 2
prop DECO_Fir_Tree_Big 10.84 10.68 15.41 2
prop DECO_Fir_Tree -0.54 -7.21 8.58 2
prop DECO_Fir_Tree 5.13 2.31 9.95 3
prop DECO_Fir_Tree_Big -6.02 6.82 17.25 1
prop DECO_Fir_Tree -16.89 41.70 29.86 1
prop DECO_Fir_Tree -14.35 6.60 17.23 0
prop DECO_Fir_Tree 17.01 34.29 16.90 0
prop DECO_Fir_Tree 15.11 19.65 14.63 3
prop DECO_Fir_Tree_Big 14.40 35.00 17.19 2
prop DECO_Fir_Tree_Big -11.32 6.70 15.22 1
prop DECO_Fir_Tree -0.28 60.41 32.73 2
prop DECO_Fir_Tree 2.91 58.37 35.04 2
prop DECO_Fir_Tree_Big -5.78 -7.34 10.83 0
prop DECO_Fir_Tree_Big 5.35 51.90 34.94 1
prop DECO_Fir_Tree_Big -14.68 20.49 15.41 3
prop DECO_Fir_Tree_Big -9.57 50.53 32.21 1
prop DECO_Fir_Tree_Big -5.02 -1.95 9.56 3
prop DECO_Fir_Tree_Big -19.56 30.02 29.85 3
prop DECO_Fir_Tree -9.99 9.25 16.56 2
prop DECO_Fir_Tree_Big -6.91 3.83 14.79 0
prop DECO_Fir_Tree_Big 4.04 7.48 13.47 1
prop DECO_Fir_Tree 16.51 24.18 18.06 2
prop DECO_Fir_Tree -8.80 6.70 14.08 0
prop DECO_Fir_Tree_Big 5.17 -1.50 9.10 2
prop DECO_Fir_Tree 10.69 0.60 9.23 3
prop DECO_Fir_Tree 6.78 -8.78 11.84 1
prop DECO_Fir_Tree -7.62 58.21 34.10 0
prop DECO_Fir_Tree -13.14 15.20 14.91 2
prop DECO_Fir_Tree_Big 0.45 58.18 31.53 3
prop DECO_Fir_Tree_Big 0.21 -10.85 9.30 2
prop DECO_Fir_Tree_Big -14.70 23.25 18.01 1
prop DECO_Fir_Tree 9.40 46.08 22.71 0
prop DECO_Fir_Tree_Big -2.77 60.89 34.74 2
prop DECO_Fir_Tree 10.69 -3.60 11.60 3
prop DECO_Fir_Tree_Big -8.20 1.74 9.57 3
prop DECO_Fir_Tree -13.38 9.57 14.95 0
prop DECO_Fir_Tree_Big -8.41 -8.24 9.32 2
prop DECO_Fir_Tree 12.35 7.81 13.17 2
prop DECO_Fir_Tree 12.82 15.00 15.19 2
prop DECO_Fir_Tree_Big -6.06 -4.80 9.58 2
prop DECO_Fir_Tree_Big -11.80 58.63 31.51 1
prop DECO_Fir_Tree -14.64 32.74 29.65 3
prop DECO_Fir_Tree_Big -4.44 2.27 8.17 1
prop DECO_Fir_Tree_Big 15.01 32.54 16.70 2
prop DECO_Fir_Tree_Big 15.98 37.44 19.90 2
prop DECO_Fir_Tree -10.07 48.40 31.72 0
prop DECO_Fir_Tree_Big 14.46 26.41 19.77 2
prop DECO_Fir_Tree_Big 7.30 -1.28 9.61 1
prop DECO_Fir_Tree_Big 8.48 -7.35 10.45 0
prop DECO_Fir_Tree 2.15 -5.45 9.32 2
)PLAN",
R"PLAN(
prop DECO_Fir_Tree_Big -4.94 59.03 32.93 3
prop DECO_Fir_Tree_Big 4.93 45.26 31.51 2
prop DECO_Fir_Tree 18.03 25.57 19.26 2
prop Mountain_Large 41.05 25.88 17.73 3
prop Mountain_Large 36.62 37.79 11.58 3
prop Mountain_Large 38.35 43.07 18.90 1
prop Mountain_Large 33.86 51.22 14.20 2
prop Mountain_Large 29.70 60.32 12.78 1
prop Mountain_Large 23.02 68.82 19.63 3
prop Mountain_Large 17.28 70.84 21.03 2
prop Mountain_Large 10.81 72.55 19.42 0
prop Mountain_Large 3.28 79.15 16.38 1
prop Mountain_Large -4.91 73.58 14.03 1
prop Mountain_Large -11.69 73.20 15.36 1
prop Mountain_Large -18.04 68.32 10.53 3
prop Mountain_Large -25.96 65.49 20.51 0
prop Mountain_Large -28.51 61.21 15.08 2
prop Mountain_Large -33.41 56.06 20.57 1
prop Mountain_Large -38.33 42.96 17.11 0
prop Mountain_Large -36.00 38.22 13.67 2
prop Mountain_Large -40.79 25.29 17.52 3
prop Mountain_Large -36.34 18.74 17.51 0
prop Mountain_Large -35.22 6.39 15.10 0
prop Mountain_Large -31.01 -1.69 14.51 2
prop Mountain_Large -29.19 -9.15 17.64 1
prop Mountain_Large -24.73 -13.53 21.66 1
prop Mountain_Large -15.72 -18.87 10.63 3
prop Mountain_Large -11.49 -22.61 10.75 1
prop Mountain_Large -4.20 -27.46 19.16 3
prop Mountain_Large 3.50 -23.20 15.75 3
prop Mountain_Large 9.24 -24.46 11.49 1
prop Mountain_Large 16.74 -20.57 19.69 1
prop Mountain_Large 22.85 -15.76 13.52 3
prop Mountain_Large 30.17 -7.49 21.01 3
prop Mountain_Large 35.05 0.54 12.41 0
prop Mountain_Large 34.81 6.13 11.93 1
prop Mountain_Large 36.63 15.26 19.66 1
prop Mountain_Large 46.10 28.85 33.01 0
prop Mountain_Large 48.69 42.87 30.67 0
prop Mountain_Large 44.56 55.49 24.32 2
prop Mountain_Large 33.04 68.98 20.17 1
prop Mountain_Large 26.50 77.68 25.60 1
prop Mountain_Large 18.39 82.13 30.24 3
prop Mountain_Large 6.61 83.56 30.51 3
prop Mountain_Large -8.05 88.75 19.37 3
prop Mountain_Large -17.31 83.69 18.46 0
prop Mountain_Large -28.20 72.82 23.95 2
prop Mountain_Large -38.53 67.23 21.78 3
prop Mountain_Large -41.72 56.13 31.51 3
prop Mountain_Large -45.44 38.29 27.22 1
prop Mountain_Large -50.20 28.47 26.48 2
prop Mountain_Large -46.64 10.32 27.08 3
prop Mountain_Large -42.61 -2.75 27.63 2
prop Mountain_Large -36.58 -13.89 22.74 3
prop Mountain_Large -28.26 -19.78 29.22 1
prop Mountain_Large -16.77 -29.03 19.28 1
prop Mountain_Large -4.37 -36.80 22.36 3
prop Mountain_Large 7.28 -31.61 22.27 3
prop Mountain_Large 18.43 -29.19 31.36 0
prop Mountain_Large 27.82 -24.39 25.72 1
prop Mountain_Large 35.16 -14.31 23.55 2
prop Mountain_Large 43.21 -2.06 26.09 1
prop Mountain_Large 48.33 13.40 18.19 0
woods 29 0 0 0
)PLAN",
// Door 20
R"PLAN(
level 604 like 403 time 840 face 0 name Snowman Siege
open
lamps 0.06
fences 0
base snow
look clearing
floor -2 -2 5 4 12 d9
a -2 0  2 0
b 0 -2
floor -4 2 9 9 12.6 d10
a -3 3  0 4  3 3  -3 6  0 7  3 6  -2 9  2 9
b -4 2  4 2  4 8  -4 10
c 0 5.4
walk Wintertroll -3 7.6 12.6  2.6 7.6 12.6
base stone
floor -6 12 3 2 15.4 d13
floor 4 12 3 2 15.4 d13
foe Snowman_Standing -4.6 12.4 15.4 s
foe Snowman_Standing 4.8 12.4 15.4 s
floor -1 11 3 2 13.4 d11
save 0 11.4
prop Snow_Fort -2 4.4 12.6 0
prop Snow_Fort 1.6 5.4 12.6 0
prop Snow_Fort -0.6 8.6 12.6 0
prop Snow_Fort 3 8.8 12.6 0
prop Snow_Fort -3.2 9.4 12.6 1
look bare
hop pillar d11 0 14.6 14.2
hop pillar d11 1.8 16.4 15
hop pillar d11 -.2 18.2 15.6
a 0 14.6  1.8 16.4
b -.2 18.2
look clearing
base snow
floor -6 20 13 10 16 d13
save 0 20.4
a -2 21  -5 22  2 22  5 22  -4 25  0 24.6  4 25  -5 28  -1 28  3 28  6 26
b -6 20  6 20  -6 26  6 29
c -6 29
walk Wintertroll -4.6 24 16  -.6 24 16
walk Yeti_Little 5 23.6 16  2 23.6 16
walk Yeti_Short 1 26.8 16  5 26.8 16
sign e 6.2 27.4 16
sign n .7 19.8 16
prop Snow_Fort -1.4 22.4 16 0
prop Snow_Fort 2.6 24.6 16 0
prop Snow_Fort -3 26.4 16 0
prop Snow_Fort 1 28.4 16 0
prop Snow_Fort 4.8 28.6 16 1
prop Snow_Fort -5 23 16 1
prop Snow_Fort 4.4 21.4 16 0
prop Castle_Keep -6.40 32.40 19.40 0
foe Snowman_Standing -6.4 31.8 19.4 s
prop Castle_Keep -1.00 32.40 19.40 0
foe Snowman_Standing -1 31.8 19.4 s
prop Castle_Keep 4.40 32.40 19.40 0
foe Snowman_Standing 4.4 31.8 19.4 s
look bare
hop pillar d14 8.4 27.4 17
hop pillar d14 10.4 28.6 18.2
hop pillar d14 10.2 31 19.4
hop pillar d14 12.4 32 20.4
line Raven_Elevator 7.4 29.8 22.6  13.4 29.8 22.6
a 8.4 27.4  10.4 28.6  12.4 32
b 10.2 31
base stone
look yard
floor 10 34 5 5 21.2 d18
save 11.4 34.4
walk Wintertroll 11 36.4 21.2  13.4 36.4 21.2
wall e 14 34 5 21.2
a 10 35  14 34  14 38
b 10 38
sign w 10.2 37.4 21.2
sign n 12.6 34 21.2
floor 0 36 9 2 22 d19
floor -10 36 8 2 22 d19
wall s 0 36 9 22
wall s -10 36 8 22
wall n 0 37 9 22
foe Snowman_Standing 2 36.6 22 e
foe Snowman_Standing -7 36.6 22 e
walk Wintertroll 4 36.6 22  7 36.6 22
look bare
rise Rising_Plank -1.5 36.5 20.6 22.8
look yard
save -2.6 36.4
row a 8 36.5 22  3 36.5 22 4
row a -3 36.5 22  -9 36.5 22 4
b 0 37  -5 37
c -10 36
sign n -9.6 37.4 22
prop Snow_Fort 5.4 36.4 22 1
prop Snow_Fort -4.6 36.4 22 1
look clearing
base snow
floor -12 42 12 1 23 d20
floor -12 43 12 1 23 d20
floor -12 44 12 1 23 d20
floor -12 45 12 1 23 d20
floor -12 46 4 1 23 d20
floor -6 46 6 1 23 d20
floor -12 47 4 1 23 d20
floor -6 47 6 1 23 d20
floor -12 48 12 1 23 d20
floor -12 49 12 1 23 d20
floor -12 50 12 1 23 d20
floor -12 51 12 1 23 d20
floor -8 46 2 2 25.2 d22
floor -10 38 1 4 22.6 d20
save -9.4 42.6
floor -14 47 2 3 25.4 d22
floor -5 52 3 2 25.4 d22
floor 0 44 2 3 25.4 d22
foe Snowman_Standing -13.4 48 25.4 e
foe Snowman_Standing -4 52.4 25.4 s
foe Snowman_Standing 0.4 45 25.4 w
foe Snowman_Standing -7 47 25.2 s
walk Wintertroll_Auto_Big -10 49.6 23 -4 49.6 23
walk Wintertroll -3 44 23 -3 48 23
walk Yeti_Little -11 45 23 -11 48 23
a -12 43 -11 50 -8 51 -6 50.6 -2 51 -1 48 -2 43 -5 43 -7 44 -5 46
b -12 51 -1 42 -8 46
c -7 46
c -13 49
sign w -11.6 50.6 23
prop Snow_Fort -8.4 44.2 23 0
prop Snow_Fort -4.4 45.4 23 1
prop Snow_Fort -9.8 48 23 1
prop Snow_Fort -5 48.4 23 0
prop Snow_Fort -3 50.2 23 0
base stone
look bare
hop pillar d21 -13.8 52 24
hop pillar d21 -15.6 53.6 25.4
hop pillar d21 -14.4 55.8 26.8
hop pillar d21 -12.2 56.8 28
line Raven_Elevator -17.4 54.8 29.6 -11.4 54.8 29.6
a -13.8 52 -15.6 53.6 -14.4 55.8
b -12.2 56.8
save -14.4 55.8
sign e -11.7 57.4 28
look yard
floor -10 55 5 5 29 d26
wall s -10 55 5 29
wall n -10 59 5 29
wall e -6 55 5 29
exit -8 57 30
a -10 55 -10 59
b -6 55
c -6 59
life -7 57
side
hop snowS -6.6 7.4 13.6
c -6.6 7.4
endside
side
hop snowS 9 23 17
c 9 23
endside
dash
hop snowS -13.6 35.6 23
life -13.6 35.6
endside
sign e -15.6 53.9 25.4
fill
prop Castle_Tower -3.00 59.60 33.00 0
prop Castle_Tower -13.40 60.60 33.00 0
prop Castle_Wall -12.40 32.40 18.40 0
prop Castle_Wall -9.40 32.40 18.40 0
prop Castle_Wall -3.70 32.40 18.40 0
prop Castle_Wall 1.70 32.40 18.40 0
prop Castle_Tower 17.60 31.00 25.20 1
prop Castle_Keep 17.60 42.00 26.50 2
prop Castle_Tower 5.20 42.00 25.20 0
prop Castle_Keep 5.20 56.60 26.50 2
prop Castle_Tower 1.00 56.60 25.20 1
prop Castle_Wall 17.60 33.37 24.00 1
prop Castle_Wall 17.60 36.50 24.00 1
prop Castle_Wall 17.60 39.63 24.00 1
prop Castle_Wall 15.45 42.00 24.00 0
prop Castle_Wall 12.75 42.00 24.00 0
prop Castle_Wall 10.05 42.00 24.00 0
prop Castle_Wall 7.35 42.00 24.00 0
prop Castle_Wall 5.20 44.42 24.00 1
prop Castle_Wall 5.20 47.67 24.00 1
prop Castle_Wall 5.20 50.93 24.00 1
prop Castle_Wall 5.20 54.18 24.00 1
prop Castle_Wall 3.10 56.60 24.00 0
prop Castle_Keep -17.00 33.00 25.20 0
prop Castle_Tower -17.00 50.00 26.50 3
prop Castle_Wall -17.00 35.34 24.00 1
prop Castle_Wall -17.00 38.42 24.00 1
prop Castle_Wall -17.00 41.50 24.00 1
prop Castle_Wall -17.00 44.58 24.00 1
prop Castle_Wall -17.00 47.66 24.00 1
prop House_Deco_04 -22.75 27.38 10.10 1
prop House_Deco_04 -24.62 30.98 8.79 0
prop House_Deco_01 -18.03 8.14 2.59 1
prop House_Deco_01 -12.31 9.31 0.48 2
prop House_Deco_05 -12.56 -0.64 -0.63 3
prop House_Deco_05 10.99 -1.95 1.97 3
prop House_Deco_01 -4.69 70.39 14.80 2
prop House_Deco_01 25.25 32.02 7.39 1
prop House_Deco_01 -10.66 -5.93 -1.74 2
prop House_Deco_01 21.40 41.78 8.96 1
prop House_Deco_04 -8.35 68.50 17.02 0
prop House_Deco_05 12.42 -6.19 -1.76 2
prop House_Deco_01 11.46 2.85 1.13 0
prop House_Deco_02 -24.68 60.32 15.20 2
prop House_Deco_04 13.42 18.49 3.20 1
prop House_Deco_05 -3.96 64.66 14.10 2
prop House_Deco_03 -16.33 -1.24 -1.66 1
prop House_Deco_05 13.63 49.96 7.97 1
prop House_Deco_02 21.00 35.04 6.65 2
prop House_Deco_01 -14.07 70.72 15.69 1
prop Mountain_Large -15.64 -5.66 16.17 0
prop Mountain_Large 21.96 50.35 26.44 1
prop Mountain_Large 18.91 13.02 17.00 1
prop Mountain_Large -14.04 2.56 16.39 0
prop Mountain_Large -0.59 72.48 28.17 0
prop Mountain_Large 18.37 1.99 14.02 2
prop Mountain_Large -4.44 67.34 34.65 1
prop Mountain_Large -26.07 47.26 26.89 2
prop Mountain_Large -15.70 12.73 17.13 0
prop Mountain_Large -5.91 -10.30 13.19 1
prop Mountain_Large 8.98 57.24 26.63 0
prop Mountain_Large -19.42 5.63 19.60 0
prop Mountain_Small -13.16 26.57 9.15 0
prop Mountain_Small -22.33 51.37 23.22 2
prop Mountain_Small -16.56 18.35 16.37 0
prop Mountain_Small 12.37 7.33 8.98 3
prop Mountain_Small 8.48 -6.81 4.90 1
prop Mountain_Small -22.87 36.72 16.55 1
prop Mountain_Small 16.34 13.00 13.26 3
prop Mountain_Small -19.31 63.12 19.22 3
prop Mountain_Small -22.73 43.45 17.76 0
prop Mountain_Small 10.79 50.13 18.57 1
prop Mountain_Small -6.01 -9.63 11.63 2
prop Mountain_Small -14.38 14.52 14.34 3
prop Mountain_Small -25.51 56.23 26.23 3
prop Mountain_Small 18.69 45.99 16.83 2
prop Mountain_Small 4.08 61.46 28.33 3
prop Mountain_Small -15.89 65.06 25.95 2
prop DECO_Fir_Tree_Big 9.49 18.64 12.57 1
prop DECO_Fir_Tree -10.28 -2.46 8.83 1
prop DECO_Fir_Tree_Big 4.12 -3.89 8.04 2
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 17.70 23.33 12.80 2
prop DECO_Fir_Tree_Big -4.21 -5.42 8.99 1
prop DECO_Fir_Tree_Big -6.09 -6.72 8.80 0
prop DECO_Fir_Tree_Big -17.51 60.43 24.40 2
prop DECO_Fir_Tree_Big -7.86 64.87 24.87 0
prop DECO_Fir_Tree_Big -20.86 30.61 17.08 2
prop DECO_Fir_Tree_Big 14.55 26.51 12.23 1
prop DECO_Fir_Tree -13.18 39.06 17.78 1
prop DECO_Fir_Tree_Big -0.11 62.52 24.46 3
prop DECO_Fir_Tree -3.22 -9.49 9.23 3
prop DECO_Fir_Tree 8.54 7.03 9.93 1
prop DECO_Fir_Tree_Big -1.96 -7.25 7.17 0
prop DECO_Fir_Tree 12.57 10.93 9.97 3
prop DECO_Fir_Tree_Big 9.68 -6.65 6.89 0
prop DECO_Fir_Tree_Big -11.90 20.50 13.07 2
prop DECO_Fir_Tree -19.00 62.34 23.58 2
prop DECO_Fir_Tree_Big -10.66 28.37 12.25 1
prop DECO_Fir_Tree_Big 11.24 13.67 12.53 1
prop DECO_Fir_Tree -4.15 17.30 13.10 2
prop DECO_Fir_Tree 2.06 -4.93 8.95 3
prop DECO_Fir_Tree -7.83 2.31 7.69 3
prop DECO_Fir_Tree_Big -14.58 7.70 10.10 3
prop DECO_Fir_Tree_Big 14.14 45.36 17.28 2
prop DECO_Fir_Tree -13.58 22.63 12.77 0
prop DECO_Fir_Tree_Big -20.79 50.24 21.74 3
prop DECO_Fir_Tree -13.50 2.41 8.29 1
prop DECO_Fir_Tree_Big 6.26 -0.94 8.22 3
prop DECO_Fir_Tree 14.67 23.91 11.23 2
prop DECO_Fir_Tree_Big -4.99 -1.80 6.96 2
prop DECO_Fir_Tree_Big -9.67 30.59 12.56 2
prop DECO_Fir_Tree_Big 19.95 28.24 15.86 2
prop DECO_Fir_Tree -14.76 61.79 25.67 1
prop DECO_Fir_Tree -13.68 66.67 23.40 2
prop DECO_Fir_Tree_Big 11.61 22.97 13.14 0
prop DECO_Fir_Tree 1.73 -9.18 7.09 3
prop DECO_Fir_Tree_Big 2.11 60.08 25.31 1
prop DECO_Fir_Tree_Big -13.08 26.47 10.03 0
prop DECO_Fir_Tree 13.74 13.25 12.78 0
prop DECO_Fir_Tree -2.84 61.69 23.30 0
prop DECO_Fir_Tree -20.37 45.13 21.06 3
prop DECO_Fir_Tree_Big -21.29 36.97 18.39 2
prop DECO_Fir_Tree 12.26 46.17 15.79 0
prop DECO_Fir_Tree -12.89 5.77 9.47 1
prop DECO_Fir_Tree_Big 13.75 15.73 9.84 3
prop DECO_Fir_Tree_Big -12.47 63.83 25.33 2
prop DECO_Fir_Tree_Big 7.51 9.72 10.02 3
prop DECO_Fir_Tree_Big -8.64 0.43 10.51 2
prop DECO_Fir_Tree_Big -21.02 47.19 20.79 1
prop DECO_Fir_Tree 8.50 0.57 7.67 2
prop DECO_Fir_Tree -12.79 31.15 19.96 3
prop DECO_Fir_Tree_Big -22.89 49.73 22.01 0
prop DECO_Fir_Tree 4.69 15.64 13.02 3
prop DECO_Fir_Tree -9.88 14.37 11.31 1
prop DECO_Fir_Tree 7.50 -5.19 9.73 2
prop DECO_Fir_Tree_Big -21.83 34.07 19.31 0
prop DECO_Fir_Tree -6.98 -2.20 9.29 2
prop DECO_Fir_Tree_Big 10.83 9.65 13.33 1
prop DECO_Fir_Tree_Big -14.80 13.89 9.40 0
prop DECO_Fir_Tree_Big -16.62 57.87 22.82 1
prop DECO_Fir_Tree_Big -15.24 28.52 18.63 0
prop DECO_Fir_Tree -11.08 2.55 9.13 3
prop DECO_Fir_Tree -13.37 60.29 23.78 0
prop DECO_Fir_Tree_Big -6.72 -9.26 7.67 1
prop DECO_Fir_Tree_Big 2.11 40.51 18.24 0
prop DECO_Fir_Tree -9.75 63.91 23.04 0
prop DECO_Fir_Tree 11.26 16.02 9.55 3
prop DECO_Fir_Tree_Big 15.46 28.44 17.10 1
prop DECO_Fir_Tree -7.03 33.17 16.71 0
prop DECO_Fir_Tree_Big 10.02 46.58 16.68 3
prop DECO_Fir_Tree_Big 11.38 7.26 11.53 3
prop DECO_Fir_Tree -0.48 32.62 17.30 0
prop DECO_Fir_Tree -0.91 -9.34 9.79 1
prop DECO_Fir_Tree_Big -13.78 18.20 10.65 1
prop DECO_Fir_Tree_Big 6.51 -7.35 9.11 1
prop DECO_Fir_Tree 9.07 2.50 8.12 2
prop DECO_Fir_Tree_Big 14.91 21.79 13.83 1
prop DECO_Fir_Tree_Big -11.45 25.16 12.93 2
prop DECO_Fir_Tree 0.72 -7.31 6.55 2
prop DECO_Fir_Tree 5.80 -9.28 9.19 1
prop DECO_Fir_Tree_Big -7.58 -5.20 9.79 3
prop DECO_Fir_Tree_Big -9.88 21.55 10.72 1
prop DECO_Fir_Tree_Big 11.82 24.97 14.75 2
prop DECO_Fir_Tree_Big -22.32 44.68 22.34 3
prop DECO_Fir_Tree_Big -7.92 62.38 23.52 1
prop DECO_Fir_Tree -6.01 0.11 7.04 0
prop DECO_Fir_Tree 5.18 32.56 16.75 1
prop DECO_Fir_Tree 9.07 -3.68 6.94 2
prop DECO_Fir_Tree -2.80 33.21 16.70 0
prop DECO_Fir_Tree -20.65 42.66 22.30 0
prop DECO_Fir_Tree -9.34 26.49 11.93 2
prop DECO_Fir_Tree -11.71 61.54 23.43 3
prop DECO_Fir_Tree 17.47 26.98 17.68 0
prop DECO_Fir_Tree_Big 9.66 4.80 6.97 1
prop DECO_Fir_Tree_Big -16.07 64.11 26.18 1
prop DECO_Fir_Tree 8.85 11.36 10.76 0
prop DECO_Fir_Tree -10.58 33.29 16.57 3
prop DECO_Fir_Tree 13.07 8.72 13.07 1
prop DECO_Fir_Tree -21.25 60.15 24.75 1
prop DECO_Fir_Tree -20.40 56.58 20.21 0
prop DECO_Fir_Tree -6.68 66.56 23.93 0
prop DECO_Fir_Tree_Big 7.51 16.22 10.02 2
prop DECO_Fir_Tree_Big -12.33 14.44 10.64 1
prop DECO_Fir_Tree 22.15 32.68 17.63 0
prop DECO_Fir_Tree -20.84 53.54 19.94 0
prop DECO_Fir_Tree 12.60 5.02 8.24 0
prop DECO_Fir_Tree_Big 8.60 48.04 21.28 3
prop DECO_Fir_Tree_Big 6.69 6.19 7.10 3
prop DECO_Fir_Tree_Big -15.48 59.81 22.03 1
prop DECO_Fir_Tree_Big 3.33 -10.44 7.96 3
prop DECO_Fir_Tree_Big 4.73 -6.27 8.70 3
prop DECO_Fir_Tree -8.59 4.20 9.65 3
prop DECO_Fir_Tree_Big -18.58 53.88 22.48 3
prop DECO_Fir_Tree_Big 11.68 0.43 7.23 0
prop DECO_Fir_Tree_Big 8.68 14.19 10.08 1
prop DECO_Fir_Tree_Big -1.83 -4.64 6.32 1
prop DECO_Fir_Tree 0.11 64.76 25.06 3
prop DECO_Fir_Tree 8.24 -1.52 9.56 1
prop DECO_Fir_Tree_Big -11.18 65.37 24.93 3
prop DECO_Fir_Tree 16.67 18.48 11.13 3
prop DECO_Fir_Tree 22.87 38.74 18.47 3
prop DECO_Fir_Tree 7.70 4.05 10.24 0
prop DECO_Fir_Tree_Big -11.85 12.49 10.60 0
prop DECO_Fir_Tree_Big 1.56 52.94 20.27 3
prop DECO_Fir_Tree_Big -23.31 54.51 21.79 3
prop DECO_Fir_Tree -9.27 7.37 11.22 0
prop DECO_Fir_Tree_Big -23.08 51.97 22.41 2
prop DECO_Fir_Tree_Big -12.16 16.65 13.24 2
prop DECO_Fir_Tree -2.79 56.74 24.83 3
prop DECO_Fir_Tree -20.77 39.94 17.51 3
prop DECO_Fir_Tree_Big -22.53 57.69 21.64 1
prop DECO_Fir_Tree_Big 3.15 33.13 18.42 2
prop DECO_Fir_Tree -3.15 59.40 26.40 3
prop DECO_Fir_Tree_Big -9.54 16.73 12.75 3
prop DECO_Fir_Tree_Big -18.62 28.48 20.96 2
prop DECO_Fir_Tree_Big -10.35 19.07 12.36 2
prop DECO_Fir_Tree -4.48 67.66 24.96 1
prop DECO_Fir_Tree 17.42 45.80 17.86 1
prop DECO_Fir_Tree_Big -9.60 10.41 12.88 0
prop DECO_Fir_Tree_Big -8.77 23.62 10.53 1
prop DECO_Fir_Tree_Big 0.01 59.99 26.67 2
prop DECO_Fir_Tree -2.12 16.20 11.31 2
prop DECO_Fir_Tree_Big -1.89 66.18 26.18 3
prop DECO_Fir_Tree_Big -14.89 20.78 11.82 0
prop DECO_Fir_Tree 14.02 29.95 14.64 0
prop DECO_Fir_Tree 1.78 50.94 19.09 3
prop DECO_Fir_Tree 7.06 2.08 9.32 2
prop DECO_Fir_Tree_Big -10.93 67.43 25.63 0
prop Mountain_Large 40.48 28.52 12.13 0
prop Mountain_Large 42.56 40.48 17.79 3
prop Mountain_Large 39.47 49.60 19.28 2
prop Mountain_Large 36.21 57.75 14.71 2
prop Mountain_Large 30.34 68.13 8.41 3
prop Mountain_Large 26.94 69.84 19.05 2
prop Mountain_Large 18.59 75.71 9.86 1
prop Mountain_Large 9.44 79.71 13.31 2
prop Mountain_Large 2.25 85.92 14.35 3
prop Mountain_Large -6.36 86.37 17.73 3
prop Mountain_Large -13.77 80.25 17.85 1
prop Mountain_Large -21.37 75.26 10.90 0
prop Mountain_Large -27.51 74.03 10.86 2
prop Mountain_Large -30.24 65.08 16.16 2
prop Mountain_Large -34.87 60.77 14.35 0
prop Mountain_Large -38.22 49.52 9.53 2
prop Mountain_Large -42.44 37.92 15.68 0
prop Mountain_Large -45.36 29.02 18.89 3
prop Mountain_Large -42.91 19.72 13.53 2
prop Mountain_Large -42.11 10.69 18.27 3
prop Mountain_Large -37.02 0.28 15.54 1
prop Mountain_Large -33.02 -7.25 10.16 0
prop Mountain_Large -28.19 -13.22 12.03 3
prop Mountain_Large -18.59 -20.38 12.67 1
prop Mountain_Large -13.07 -22.29 10.22 0
)PLAN",
R"PLAN(
prop Mountain_Large -4.76 -22.61 17.92 3
prop Mountain_Large 3.79 -27.37 14.85 0
prop Mountain_Large 10.19 -24.55 17.04 3
prop Mountain_Large 17.57 -17.94 8.45 2
prop Mountain_Large 24.40 -13.91 18.72 3
prop Mountain_Large 30.05 -5.54 19.03 2
prop Mountain_Large 34.57 2.89 12.41 3
prop Mountain_Large 36.63 8.70 14.01 0
prop Mountain_Large 40.28 21.38 11.80 0
prop Mountain_Large 48.90 32.46 24.93 0
prop Mountain_Large 51.28 42.42 27.33 0
prop Mountain_Large 44.95 59.09 29.68 3
prop Mountain_Large 40.01 69.45 21.79 3
prop Mountain_Large 29.67 79.36 21.84 3
prop Mountain_Large 18.77 91.26 23.35 2
prop Mountain_Large 2.57 95.58 19.75 0
prop Mountain_Large -5.61 96.16 31.24 2
prop Mountain_Large -17.36 87.23 24.42 0
prop Mountain_Large -30.54 79.26 31.55 3
prop Mountain_Large -36.12 73.80 22.14 2
prop Mountain_Large -46.12 58.59 27.42 0
prop Mountain_Large -55.09 42.44 28.09 3
prop Mountain_Large -52.43 33.14 30.87 2
prop Mountain_Large -53.20 15.35 23.38 1
prop Mountain_Large -43.43 -0.85 28.49 0
prop Mountain_Large -36.57 -17.24 20.59 2
prop Mountain_Large -31.05 -24.53 26.19 1
prop Mountain_Large -18.58 -29.33 24.04 3
prop Mountain_Large -6.75 -33.28 29.45 2
prop Mountain_Large 3.29 -32.11 22.98 1
prop Mountain_Large 16.37 -28.01 26.40 0
prop Mountain_Large 28.04 -24.06 27.89 3
prop Mountain_Large 39.06 -12.92 26.00 0
prop Mountain_Large 43.85 1.86 23.45 1
prop Mountain_Large 49.17 16.61 30.47 2
woods 30 0 0 0
)PLAN",
