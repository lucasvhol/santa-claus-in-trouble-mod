// The Advent calendar, Christmas Eve: one idea behind each door. Every level can be walked to its exit, and all its presents found, with the
// original run and double jump. Made with a drawing program: the numbers are cells of 3 m.
// Door 21
R"PLAN(
level 601 like 501 time 840 face 0 name Garland Climb
open
lamps 0.08
fences 0.1
base stone
look yard
floor -1 -2 3 4 12 d9
a -1 0  1 0
b 0 -2
floor 0 2 1 1 12 d9
floor 0 3 15 5 12.6 d10
save 1 3.6
walk Wintertroll 4 4.4 12.6  10 4.4 12.6
walk Wintertroll 11 6.4 12.6  5 6.4 12.6
walk Yeti_Little 13 3.6 12.6  13 6 12.6
a 1 6  4 3  6 5.4  8 3  10 7  13 4  14 7
b 0 7  14 3
c 0 4.4
sign n 13.4 7.3 12.6
prop Gift_Deco_Red 7.40 1.60 16.50 1
prop Sleigh 3.00 6.60 12.60 0
look yard
floor 13 8 2 2 13.8 d11
a 13 9
b 14 9
garland 14.4 13.5 10.4 13.5 15.8
line Raven_Elevator 10.8 13.4 17.4  16.2 13.4 17.4
row a 13.5 11.4 14.4  13.5 15.6 14.4 3
floor 13 17 2 2 15.2 d12
save 13.6 17.6
sign w 13 18.4 15.2
b 14 18
garland 15.8 12.4 17.5 3.6 17.5
line Raven_Elevator 10 15 18.8  10 20 18.8
line Raven_Elevator 6 20 18.8  6 15 18.8
row a 11.6 17.5 15.8  4.4 17.5 15.8 4
floor 1 17 2 2 16.6 d14
sign s 1 17 16.6
b 1 18
garland 17.2 1.5 16.4 1.5 10.6
line Raven_Elevator -1.2 13.4 20.2  4.2 13.4 20.2
row a 1.5 15.6 17.2  1.5 11.4 17.2 3
floor 1 8 2 2 18 d15
save 1.6 8.6
sign e 2.4 8 18
a 1 8
look bare
on Wreath 3.8 8.4 19.2  6.2 8.8 20.4
rise Bauble_Float_Red 8.6 8.6 20.4 23
on Wreath 11 8.8 23.4
rise Bauble_Float_Gold 12.6 10.8 23.2 25.8
hop snow d10 12.6 13.2 26.4
save 12.6 13.2
rise Bauble_Float_Blue 12.4 15.6 26 28.8
line Raven_Elevator 9.6 5.8 26  9.6 11 26
line Raven_Elevator 15.6 12 28.8  15.6 16.4 28.8
a 3.8 8.4  6.2 8.8  11 8.8  12.6 13.2
b 6.2 8.2
row a 8.6 8.6 23.4  8.6 8.6 24.4 1
row b 12.6 10.8 25.6  12.6 10.8 26 1
row a 12.4 15.6 29  12.4 15.6 30 1
look yard
floor 4 16 8 5 29.8 d10
save 11 17.4
sign w 10 15.7 29.8
walk Yeti_Short 5.4 17 29.8  9 17 29.8
walk Wintertroll 9.4 19.4 29.8  5.6 19.4 29.8
foe Snowman_Standing 4.4 19.8 29.8 e
prop Snow_Fort 7.6 18.4 29.8 1
a 11 17  8 20  6 16  4 18  9 16
b 4 20  11 16
c 4 16
sign s 4.6 16.2 29.8
look bare
hop snowS 5.66 14.35 31
a 5.66 14.35
on Wreath 5.36 12.44 32.2
b 5.36 12.44
hop snowS 6.49 10.76 33.4
a 6.49 10.76
rise Bauble_Float_Red 8.56 10.36 33.9 35.5
row b 8.56 10.36 35.6 8.56 10.36 36.0 1
hop snowS 10.24 11.49 35.8
a 10.24 11.49
save 10.24 11.49
on Wreath 10.66 13.47 37
b 10.66 13.47
hop snowS 9.59 15.18 38.2
a 9.59 15.18
hop snowS 7.62 15.67 39.4
a 7.62 15.67
prop Castle_Keep 8.00 13.00 40.40 0
line Raven_Elevator 4.4 9.6 36.4  11.6 9.6 36.4
exit 8 13 41.4
side
hop snowS -3.4 5.4 14.4
c -3.4 5.4
endside
side
hop snowS 16.8 17.4 16.4
c 16.8 17.4
endside
side
hop snowS -1.8 9 19.4
c -1.8 9
endside
dash
hop snowS 16.6 9.6 26.4
life 16.6 9.6
endside
side
hop snowS 13.7 20 30.4
life 13.7 20
endside
fill
prop Garland_Bow 8 11.48 17 0
prop Garland_Bow 9.52 13 17 1
prop Garland_Bow 8 14.52 17 0
prop Garland_Bow 6.48 13 17 1
prop Garland_Bow 8 11.48 22 0
prop Garland_Bow 9.52 13 22 1
prop Garland_Bow 8 14.52 22 0
prop Garland_Bow 6.48 13 22 1
prop Garland_Bow 8 11.48 27 0
prop Garland_Bow 9.52 13 27 1
prop Garland_Bow 8 14.52 27 0
prop Garland_Bow 6.48 13 27 1
prop Garland_Bow 8 11.48 32 0
prop Garland_Bow 9.52 13 32 1
prop Garland_Bow 8 14.52 32 0
prop Garland_Bow 6.48 13 32 1
prop Garland_Bow 8 11.48 37 0
prop Garland_Bow 9.52 13 37 1
prop Garland_Bow 8 14.52 37 0
prop Garland_Bow 6.48 13 37 1
prop House_Deco_02 -6.00 2.00 9.00 1
prop Fir_Tier_Big -6.00 20.00 11.40 0
prop Fir_Tier_Small -6.00 20.00 14.40 1
prop Fir_Tier_Top -6.00 20.00 16.60 2
prop Fir_Light -4.68 20.00 9.60 0
prop Fir_Light -6.50 21.14 10.06 0
prop Fir_Light -7.06 19.51 10.51 0
prop Fir_Light -5.64 18.96 10.97 0
prop Fir_Light -4.99 20.17 11.43 0
prop Fir_Light -5.94 20.95 11.89 0
prop Fir_Light -6.98 20.33 12.34 0
prop Fir_Light -6.56 19.22 12.80 0
prop Fir_Light -5.48 19.28 13.26 0
prop Fir_Light -5.22 20.22 13.71 0
prop Fir_Light -5.93 20.73 14.17 0
prop Fir_Light -6.59 20.30 14.63 0
prop Fir_Light -6.60 19.50 15.09 0
prop Fir_Light -5.81 19.32 15.54 0
prop Fir_Light -5.37 19.90 16.00 0
prop Fir_Light -5.69 20.46 16.46 0
prop Fir_Light -6.24 20.42 16.91 0
prop Fir_Light -6.41 19.98 17.37 0
prop Fir_Light -6.14 19.69 17.83 0
prop Fir_Light -5.84 19.80 18.29 0
prop Fir_Light -5.82 20.03 18.74 0
prop Fir_Light -5.96 20.11 19.20 0
prop Fir_Bauble_Red -4.75 20.00 10.19 0
prop Fir_Bauble_Gold -6.86 20.78 10.76 0
prop Fir_Bauble_Blue -5.91 18.94 11.33 0
prop Fir_Bauble_Red -5.41 20.77 11.90 0
prop Fir_Bauble_Gold -7.02 19.82 12.47 0
prop Fir_Bauble_Blue -5.20 19.49 13.04 0
prop Fir_Bauble_Red -6.22 20.82 13.61 0
prop Fir_Bauble_Gold -6.35 19.33 14.19 0
prop Fir_Bauble_Blue -5.37 20.23 14.76 0
prop Fir_Bauble_Red -6.71 20.29 15.33 0
prop Fir_Bauble_Gold -5.71 19.39 15.90 0
prop Fir_Bauble_Blue -5.82 20.56 16.47 0
prop Fir_Bauble_Red -6.43 19.75 17.04 0
prop Fir_Bauble_Gold -5.61 19.91 17.61 0
prop Fir_Star -6 20 21.60 2
prop Fir_Tier_Big 21.00 2.00 11.40 0
prop Fir_Tier_Small 21.00 2.00 14.40 1
prop Fir_Tier_Top 21.00 2.00 16.60 2
prop Fir_Light 22.32 2.00 9.60 0
prop Fir_Light 20.50 3.14 10.06 0
prop Fir_Light 19.94 1.51 10.51 0
prop Fir_Light 21.36 0.96 10.97 0
prop Fir_Light 22.01 2.17 11.43 0
prop Fir_Light 21.06 2.95 11.89 0
prop Fir_Light 20.02 2.33 12.34 0
prop Fir_Light 20.44 1.22 12.80 0
prop Fir_Light 21.52 1.28 13.26 0
prop Fir_Light 21.78 2.22 13.71 0
prop Fir_Light 21.07 2.73 14.17 0
prop Fir_Light 20.41 2.30 14.63 0
prop Fir_Light 20.40 1.50 15.09 0
prop Fir_Light 21.19 1.32 15.54 0
prop Fir_Light 21.63 1.90 16.00 0
prop Fir_Light 21.31 2.46 16.46 0
prop Fir_Light 20.76 2.42 16.91 0
prop Fir_Light 20.59 1.98 17.37 0
prop Fir_Light 20.86 1.69 17.83 0
prop Fir_Light 21.16 1.80 18.29 0
prop Fir_Light 21.18 2.03 18.74 0
prop Fir_Light 21.04 2.11 19.20 0
prop Fir_Bauble_Red 22.25 2.00 10.19 0
prop Fir_Bauble_Gold 20.14 2.78 10.76 0
prop Fir_Bauble_Blue 21.09 0.94 11.33 0
prop Fir_Bauble_Red 21.59 2.77 11.90 0
prop Fir_Bauble_Gold 19.98 1.82 12.47 0
prop Fir_Bauble_Blue 21.80 1.49 13.04 0
prop Fir_Bauble_Red 20.78 2.82 13.61 0
prop Fir_Bauble_Gold 20.65 1.33 14.19 0
prop Fir_Bauble_Blue 21.63 2.23 14.76 0
prop Fir_Bauble_Red 20.29 2.29 15.33 0
prop Fir_Bauble_Gold 21.29 1.39 15.90 0
prop Fir_Bauble_Blue 21.18 2.56 16.47 0
prop Fir_Bauble_Red 20.57 1.75 17.04 0
prop Fir_Bauble_Gold 21.39 1.91 17.61 0
prop Fir_Star 21 2 21.60 2
prop House_Deco_02 21.00 21.00 9.00 1
prop House_Deco_02 8.00 26.00 9.00 1
prop House_Deco_02 24.01 14.70 10.38 0
prop House_Deco_02 4.27 -5.88 4.99 0
prop House_Deco_03 22.08 8.78 11.60 3
prop House_Deco_01 18.08 22.33 13.40 1
prop House_Deco_05 23.75 22.85 8.60 0
prop House_Deco_05 10.62 27.90 14.20 2
prop House_Deco_03 -8.60 -4.47 6.61 2
prop House_Deco_02 -5.22 -4.55 4.31 3
prop House_Deco_02 1.49 24.27 14.80 3
prop House_Deco_04 -5.21 17.46 10.84 3
prop House_Deco_04 15.56 -5.82 8.00 0
prop House_Deco_02 7.68 -1.70 7.94 3
prop House_Deco_01 21.37 19.82 10.38 0
prop House_Deco_03 20.78 -0.30 7.98 3
prop House_Deco_05 -1.87 25.17 10.50 1
prop House_Deco_04 -5.15 25.43 9.33 3
prop House_Deco_05 -6.77 11.19 11.00 2
prop House_Deco_02 20.60 11.89 11.60 3
prop House_Deco_02 -7.30 4.78 7.83 2
prop House_Deco_04 17.78 26.11 13.40 3
prop House_Deco_04 1.12 -9.81 5.68 3
)PLAN",
R"PLAN(
prop House_Deco_01 -13.09 3.30 8.58 2
prop House_Deco_01 24.84 18.74 10.53 0
prop House_Deco_03 23.61 4.93 11.60 2
prop House_Deco_01 -2.50 21.12 9.04 0
prop House_Deco_03 -8.31 -8.50 4.69 2
prop House_Deco_03 6.13 25.02 13.40 1
prop House_Deco_04 0.84 -6.66 7.89 0
prop House_Deco_02 -10.75 -1.74 7.37 3
prop House_Deco_05 25.29 11.64 12.80 3
prop House_Deco_04 -4.66 -8.14 5.38 0
prop House_Deco_02 17.48 2.57 7.73 1
prop House_Deco_02 3.07 28.61 14.80 0
prop House_Deco_04 9.59 -4.82 7.24 2
prop House_Deco_02 4.13 -2.79 7.87 1
prop House_Deco_04 16.69 -1.09 6.00 1
prop House_Deco_03 20.29 15.59 10.90 1
prop House_Deco_01 17.32 29.24 14.20 0
prop House_Deco_01 -11.27 7.63 9.85 0
prop House_Deco_02 6.62 -9.83 6.69 2
prop House_Deco_05 -3.94 14.11 11.60 0
prop House_Deco_05 11.87 -0.48 7.55 3
prop House_Deco_03 6.12 28.33 14.80 0
prop House_Deco_04 -5.22 0.49 5.83 1
prop House_Deco_04 19.84 5.29 11.60 2
prop House_Deco_05 23.70 1.79 5.00 3
prop Smoke 24.01 14.70 14.40 3
prop Smoke 18.08 22.33 28.40 1
prop Smoke -8.60 -4.47 10.00 2
prop Smoke -5.21 17.46 14.60 2
prop Smoke 21.37 19.82 14.40 2
prop Smoke -5.15 25.43 14.60 3
prop Smoke -7.30 4.78 12.40 2
prop Smoke -13.09 3.30 12.40 3
prop Smoke -2.50 21.12 14.60 0
prop Smoke 0.84 -6.66 10.00 1
prop Smoke -4.66 -8.14 10.00 1
prop Smoke 9.59 -4.82 10.60 2
prop Smoke 20.29 15.59 14.40 0
prop Smoke 6.62 -9.83 10.00 2
prop Smoke 6.12 28.33 27.80 2
prop Smoke 23.70 1.79 10.60 1
prop DECO_Fir_Tree 12.74 24.75 18.22 0
prop DECO_Fir_Tree -4.92 -2.16 10.68 3
prop DECO_Fir_Tree_Big 13.62 -3.52 10.43 3
prop DECO_Fir_Tree -3.78 11.36 17.81 2
prop DECO_Fir_Tree -1.12 13.06 15.93 1
prop DECO_Fir_Tree 9.21 23.28 16.16 2
prop DECO_Fir_Tree -2.27 -8.62 10.36 2
prop DECO_Fir_Tree 16.22 14.53 13.03 3
prop DECO_Fir_Tree -8.43 7.84 11.95 2
prop DECO_Fir_Tree 17.37 20.00 14.84 3
prop DECO_Fir_Tree -8.97 2.03 12.33 1
prop DECO_Fir_Tree_Big 12.33 22.25 17.37 2
prop DECO_Fir_Tree 15.61 22.75 16.15 1
prop DECO_Fir_Tree 10.30 24.85 16.53 1
prop DECO_Fir_Tree -5.27 8.59 17.08 0
prop DECO_Fir_Tree_Big 22.63 16.72 13.91 1
prop DECO_Fir_Tree_Big -8.03 0.26 12.34 3
prop DECO_Fir_Tree 19.07 8.10 17.50 1
prop DECO_Fir_Tree 14.97 25.69 18.12 3
prop DECO_Fir_Tree 16.98 5.76 9.79 1
prop DECO_Fir_Tree_Big -2.87 16.82 15.10 2
prop DECO_Fir_Tree_Big 7.32 22.63 16.56 2
prop DECO_Fir_Tree_Big -2.10 -5.56 9.06 2
prop DECO_Fir_Tree_Big 0.00 21.08 15.86 3
prop DECO_Fir_Tree 3.85 22.50 17.98 2
prop DECO_Fir_Tree 16.07 12.56 11.64 3
prop DECO_Fir_Tree -2.91 2.85 12.29 0
prop DECO_Fir_Tree_Big -5.21 3.23 13.45 3
prop DECO_Fir_Tree 6.75 -4.21 9.52 1
prop DECO_Fir_Tree -7.38 -2.12 11.35 3
prop DECO_Fir_Tree -9.91 3.80 11.55 3
prop DECO_Fir_Tree_Big 20.87 23.01 14.67 1
prop DECO_Fir_Tree_Big 14.31 -0.65 11.35 0
prop DECO_Fir_Tree_Big -8.89 9.62 13.17 3
prop DECO_Fir_Tree 8.52 25.63 17.94 2
prop DECO_Fir_Tree 18.11 12.46 18.35 1
prop DECO_Fir_Tree 19.25 17.96 14.13 2
prop DECO_Fir_Tree 3.60 26.02 17.18 2
prop DECO_Fir_Tree 3.75 -0.09 10.44 2
prop DECO_Fir_Tree_Big 19.13 9.99 16.29 3
prop DECO_Fir_Tree 3.42 -8.46 9.19 2
prop DECO_Fir_Tree 22.88 11.05 17.58 2
prop DECO_Fir_Tree 11.40 -3.06 11.69 0
prop DECO_Fir_Tree -6.30 7.04 13.37 3
prop DECO_Fir_Tree_Big 13.30 26.74 16.46 2
prop DECO_Fir_Tree -6.56 14.03 17.69 3
prop DECO_Fir_Tree -1.05 15.09 16.24 0
prop DECO_Fir_Tree_Big 5.84 0.20 11.79 1
prop DECO_Fir_Tree 16.19 -3.47 10.94 1
prop DECO_Fir_Tree_Big 14.21 27.73 15.64 3
prop DECO_Fir_Tree_Big 13.02 -4.27 9.05 0
prop DECO_Fir_Tree_Big 17.76 -3.94 9.36 0
prop DECO_Fir_Tree_Big 3.88 -9.43 10.97 2
prop DECO_Fir_Tree_Big 20.99 23.12 13.82 1
prop DECO_Fir_Tree_Big 6.63 -4.53 10.77 1
prop DECO_Fir_Tree_Big -8.07 -0.62 8.59 0
prop DECO_Fir_Tree_Big -1.58 -8.54 10.69 3
prop DECO_Fir_Tree_Big -9.71 4.68 12.45 3
prop DECO_Fir_Tree_Big -6.81 14.39 15.06 3
prop DECO_Fir_Tree_Big -5.82 -2.14 9.59 3
prop DECO_Fir_Tree_Big 11.90 25.36 17.64 0
prop DECO_Fir_Tree_Big -9.33 10.10 10.75 2
prop DECO_Fir_Tree_Big -8.52 2.48 9.77 0
prop DECO_Fir_Tree_Big 18.68 13.72 15.09 3
prop DECO_Fir_Tree_Big 7.13 -7.03 7.89 2
prop DECO_Fir_Tree_Big 8.29 26.16 16.71 2
prop DECO_Fir_Tree_Giant 7.98 30.03 16.43 0
prop DECO_Fir_Tree_Giant -11.82 14.04 16.77 2
prop DECO_Fir_Tree_Giant -3.11 -10.12 7.09 2
prop DECO_Fir_Tree_Giant 11.82 -7.88 11.22 1
prop DECO_Fir_Tree_Giant 25.20 25.23 12.68 2
prop DECO_Fir_Tree_Giant -8.66 23.16 13.87 3
prop DECO_Fir_Tree_Giant 1.10 -12.42 7.32 0
prop DECO_Fir_Tree_Giant 27.04 8.79 18.49 3
prop DECO_Fir_Tree_Giant 0.69 27.25 18.60 1
prop DECO_Fir_Tree_Giant 21.10 -3.70 9.37 3
prop DECO_Fir_Tree_Giant -12.43 0.22 9.86 3
prop DECO_Fir_Tree_Giant -12.95 -6.23 7.79 1
prop DECO_Fir_Tree_Giant -2.76 29.25 17.57 2
prop DECO_Fir_Tree_Giant 28.84 21.32 11.67 3
prop DECO_Fir_Tree_Giant 13.78 29.10 16.80 2
prop DECO_Fir_Tree_Giant 11.63 -3.08 11.07 1
prop DECO_Fir_Tree_Giant -9.45 1.99 12.12 3
prop DECO_Fir_Tree_Giant -14.35 8.78 9.64 3
prop DECO_Fir_Tree_Giant -11.37 19.96 12.55 2
prop DECO_Fir_Tree_Giant -9.77 -11.11 7.50 2
prop DECO_Fir_Tree_Giant 25.96 3.53 17.80 2
prop DECO_Fir_Tree_Giant 20.63 23.81 11.90 1
prop DECO_Fir_Tree_Giant -8.96 17.24 15.88 3
prop DECO_Fir_Tree_Giant 27.84 15.28 15.70 3
prop DECO_Fir_Tree_Giant 15.08 32.75 18.69 0
prop DECO_Fir_Tree_Giant 0.69 31.56 15.67 1
prop DECO_Fir_Tree_Giant -6.56 -2.02 9.42 0
prop DECO_Fir_Tree_Giant 24.82 -1.08 11.34 3
prop DECO_Fir_Tree_Giant -9.15 9.01 11.94 3
prop DECO_Fir_Tree_Giant 16.89 -8.93 12.25 1
prop DECO_Fir_Tree_Giant 19.55 27.82 15.83 0
prop DECO_Fir_Tree_Giant 6.96 -6.07 9.01 1
prop DECO_Fir_Tree_Giant 19.53 31.30 17.76 2
prop DECO_Fir_Tree_Giant -15.66 4.56 10.43 3
prop DECO_Fir_Tree_Giant 3.93 -9.19 7.75 2
prop DECO_Fir_Tree_Giant -6.41 -12.24 9.87 3
prop DECO_Fir_Tree_Giant 11.60 32.01 16.18 1
prop DECO_Fir_Tree_Giant 6.46 -12.45 9.00 1
prop DECO_Fir_Tree_Giant 16.95 -3.83 10.15 3
prop DECO_Fir_Tree_Giant -1.89 -14.20 11.30 2
prop DECO_Fir_Tree_Giant 21.12 -7.43 10.69 2
prop DECO_Fir_Tree_Giant 4.09 32.31 15.60 3
prop Hill_01_Large 45.69 12.52 10.35 2
prop Hill_01_Large 44.68 19.67 12.41 1
prop Hill_01_Large 41.10 28.92 7.83 1
prop Hill_01_Large 40.04 33.89 11.12 2
prop Hill_01_Large 33.92 40.91 12.98 1
prop Hill_01_Large 27.67 45.37 10.24 3
prop Hill_01_Large 22.63 49.03 13.31 3
prop Hill_01_Large 18.17 51.57 8.72 3
prop Hill_01_Large 11.56 53.37 13.45 1
prop Hill_01_Large 4.51 51.57 7.50 2
prop Hill_01_Large -0.94 48.59 10.60 1
prop Hill_01_Large -9.10 49.08 9.44 2
prop Hill_01_Large -14.39 41.80 10.44 2
prop Hill_01_Large -18.99 38.21 8.54 1
prop Hill_01_Large -23.33 32.14 13.70 3
prop Hill_01_Large -25.11 28.09 9.69 0
prop Hill_01_Large -28.63 23.04 11.21 0
prop Hill_01_Large -27.25 15.27 9.87 2
prop Hill_01_Large -25.75 6.95 13.34 0
prop Hill_01_Large -24.19 0.64 6.65 3
prop Hill_01_Large -21.37 -6.01 9.62 3
prop Hill_01_Large -18.22 -12.38 8.17 3
prop Hill_01_Large -12.69 -15.11 13.24 1
prop Hill_01_Large -8.67 -19.79 11.57 3
prop Hill_01_Large -1.02 -24.92 6.91 3
prop Hill_01_Large 3.47 -24.95 12.10 0
prop Hill_01_Large 12.05 -24.42 8.43 0
)PLAN",
R"PLAN(
prop Hill_01_Large 17.88 -24.02 12.50 3
prop Hill_01_Large 23.67 -19.65 8.55 1
prop Hill_01_Large 30.03 -17.50 7.45 0
prop Hill_01_Large 32.89 -12.85 10.26 2
prop Hill_01_Large 36.61 -6.17 7.21 1
prop Hill_01_Large 43.27 0.83 10.82 2
prop Hill_01_Large 44.89 7.10 9.97 1
prop Hill_01_Small 37.82 11.59 10.96 3
prop Hill_01_Small 40.17 21.87 6.37 3
prop Hill_01_Small 35.47 34.92 9.63 2
prop Hill_01_Small 28.94 39.15 8.57 3
prop Hill_01_Small 21.69 44.04 5.66 3
prop Hill_01_Small 14.95 45.00 11.37 0
prop Hill_01_Small 5.99 45.22 6.70 3
prop Hill_01_Small -3.09 47.65 7.44 2
prop Hill_01_Small -9.05 43.23 5.23 2
prop Hill_01_Small -17.27 37.77 10.30 2
prop Hill_01_Small -22.09 29.50 8.27 3
prop Hill_01_Small -26.32 17.91 7.71 3
prop Hill_01_Small -21.23 9.05 7.66 3
prop Hill_01_Small -20.87 2.29 9.10 1
prop Hill_01_Small -15.53 -7.10 6.85 3
prop Hill_01_Small -10.70 -12.06 10.43 3
prop Hill_01_Small -4.36 -19.57 5.66 3
prop Hill_01_Small 6.09 -20.29 11.35 3
prop Hill_01_Small 15.16 -20.67 9.89 3
prop Hill_01_Small 23.97 -16.29 7.53 1
prop Hill_01_Small 29.90 -8.67 6.19 2
prop Hill_01_Small 36.70 -4.79 8.58 1
prop Hill_01_Small 38.09 4.47 8.22 2
woods 31 0 0 0
)PLAN",
// Door 22
R"PLAN(
level 602 like 502 time 840 face 0 name Bauble Drift
open
lamps 0.05
fences 0.15
base snow
look clearing
floor -2 -2 5 4 14 d9
a -2 0  2 0  -1 1
b 0 -2
look bare
rise Bauble_Float_Gold 0 3.6 13.6 15.6
row a 0 3.6 15.0 0 3.6 15.6 1
ride Bauble_Float_Blue 2.4 5 15.6  4.6 7.2 16.4
row a 2.4 5 16.0 4.6 7.2 16.8 2
rise Bauble_Float_Red 5 9.8 16 18.4
row b 5 9.8 17.8 5 9.8 18.4 1
ride Bauble_Float_Gold 4.4 12.4 18  1.8 14.4 18.8
row a 4.4 12.4 18.4 1.8 14.4 19.2 2
prop Fir_Tier_Big 0.00 9.00 11.91 0
prop Fir_Tier_Small 0.00 9.00 15.36 1
prop Fir_Tier_Top 0.00 9.00 17.89 2
prop Fir_Light 1.40 9.00 9.60 0
prop Fir_Light -0.53 10.21 10.13 0
prop Fir_Light -1.12 8.48 10.65 0
prop Fir_Light 0.38 7.92 11.18 0
prop Fir_Light 1.05 9.17 11.70 0
prop Fir_Light 0.06 9.98 12.23 0
prop Fir_Light -0.84 9.29 12.75 0
prop Fir_Light -0.61 8.16 13.28 0
prop Fir_Light 0.56 8.23 13.81 0
prop Fir_Light 0.83 9.24 14.33 0
prop Fir_Light 0.07 9.78 14.86 0
prop Fir_Light -0.62 9.32 15.38 0
prop Fir_Light -0.47 8.61 15.91 0
prop Fir_Light 0.21 8.26 16.43 0
prop Fir_Light 0.68 8.89 16.96 0
prop Fir_Light 0.34 9.50 17.49 0
prop Fir_Light -0.26 9.45 18.01 0
prop Fir_Light -0.43 8.97 18.54 0
prop Fir_Light -0.14 8.68 19.06 0
prop Fir_Light 0.16 8.80 19.59 0
prop Fir_Light 0.17 9.03 20.11 0
prop Fir_Light 0.03 9.10 20.64 0
prop Fir_Bauble_Red 1.33 9.00 10.23 0
prop Fir_Bauble_Gold -0.90 9.83 10.89 0
prop Fir_Bauble_Blue 0.10 7.89 11.54 0
prop Fir_Bauble_Red 0.61 9.80 12.20 0
prop Fir_Bauble_Gold -0.89 8.84 12.86 0
prop Fir_Bauble_Blue 0.86 8.45 13.51 0
prop Fir_Bauble_Red -0.24 9.89 14.17 0
prop Fir_Bauble_Gold -0.37 8.28 14.83 0
prop Fir_Bauble_Blue 0.66 9.24 15.49 0
prop Fir_Bauble_Red -0.55 9.23 16.14 0
prop Fir_Bauble_Gold 0.31 8.33 16.80 0
prop Fir_Bauble_Blue 0.19 9.60 17.46 0
prop Fir_Bauble_Red -0.46 8.74 18.11 0
prop Fir_Bauble_Gold 0.41 8.91 18.77 0
prop Fir_Star 0 9 22.89 2
look clearing
floor -3 15 4 4 19 d13
save -.6 15.6
walk Yeti_Little -2.4 17.9 19  0 17.9 19
a -3 15  -3 18  0 18
b -3 16
sign n -1.4 18.3 19
sign n 5.9 10.8 18.4
sign n -2.7 22.8 21
look bare
ride Bauble_Float_Blue -1.6 20.4 19.4  -1.6 23.4 20.2
row a -1.6 20.4 19.8 -1.6 23.4 20.6 2
rise Bauble_Float_Red 0.4 25.4 19.8 22.2
row a 0.4 25.4 21.6 0.4 25.4 22.2 1
ride Bauble_Float_Gold 2.8 26.6 22  6.2 26.6 22.8
row b 2.8 26.6 22.4 6.2 26.6 23.2 2
line Raven_Elevator 4.5 23.4 26  4.5 29.8 26
prop Fir_Tier_Big -6.00 24.00 14.74 0
prop Fir_Tier_Small -6.00 24.00 18.04 1
prop Fir_Tier_Top -6.00 24.00 20.46 2
prop Fir_Light -4.62 24.00 12.60 0
prop Fir_Light -6.52 25.19 13.10 0
prop Fir_Light -7.10 23.49 13.61 0
prop Fir_Light -5.63 22.93 14.11 0
prop Fir_Light -4.96 24.17 14.61 0
prop Fir_Light -5.94 24.97 15.11 0
prop Fir_Light -6.84 24.28 15.62 0
prop Fir_Light -6.59 23.18 16.12 0
prop Fir_Light -5.46 23.25 16.62 0
prop Fir_Light -5.18 24.23 17.13 0
prop Fir_Light -5.93 24.76 17.63 0
prop Fir_Light -6.61 24.31 18.13 0
prop Fir_Light -6.46 23.62 18.63 0
prop Fir_Light -5.80 23.28 19.14 0
prop Fir_Light -5.34 23.90 19.64 0
prop Fir_Light -5.67 24.49 20.14 0
prop Fir_Light -6.25 24.44 20.65 0
prop Fir_Light -6.42 23.97 21.15 0
prop Fir_Light -6.14 23.69 21.65 0
prop Fir_Light -5.84 23.80 22.15 0
prop Fir_Light -5.82 24.03 22.66 0
prop Fir_Light -5.97 24.10 23.16 0
prop Fir_Bauble_Red -4.70 24.00 13.21 0
prop Fir_Bauble_Gold -6.89 24.81 13.84 0
prop Fir_Bauble_Blue -5.90 22.91 14.47 0
prop Fir_Bauble_Red -5.39 24.79 15.10 0
prop Fir_Bauble_Gold -6.88 23.84 15.73 0
prop Fir_Bauble_Blue -5.16 23.46 16.36 0
prop Fir_Bauble_Red -6.23 24.87 16.99 0
prop Fir_Bauble_Gold -6.37 23.30 17.61 0
prop Fir_Bauble_Blue -5.35 24.24 18.24 0
prop Fir_Bauble_Red -6.55 24.23 18.87 0
prop Fir_Bauble_Gold -5.70 23.35 19.50 0
prop Fir_Bauble_Blue -5.81 24.59 20.13 0
prop Fir_Bauble_Red -6.45 23.74 20.76 0
prop Fir_Bauble_Gold -5.60 23.91 21.39 0
prop Fir_Star -6 24 25.46 2
prop Fir_Tier_Big 3.00 31.40 15.74 0
prop Fir_Tier_Small 3.00 31.40 19.04 1
prop Fir_Tier_Top 3.00 31.40 21.46 2
prop Fir_Light 4.38 31.40 13.60 0
prop Fir_Light 2.48 32.59 14.10 0
prop Fir_Light 1.90 30.89 14.61 0
prop Fir_Light 3.37 30.33 15.11 0
prop Fir_Light 4.04 31.57 15.61 0
prop Fir_Light 3.06 32.37 16.11 0
prop Fir_Light 2.16 31.68 16.62 0
prop Fir_Light 2.41 30.58 17.12 0
prop Fir_Light 3.54 30.65 17.62 0
prop Fir_Light 3.82 31.63 18.13 0
prop Fir_Light 3.07 32.16 18.63 0
prop Fir_Light 2.39 31.71 19.13 0
prop Fir_Light 2.54 31.02 19.63 0
prop Fir_Light 3.20 30.68 20.14 0
prop Fir_Light 3.66 31.30 20.64 0
prop Fir_Light 3.33 31.89 21.14 0
prop Fir_Light 2.75 31.84 21.65 0
prop Fir_Light 2.58 31.37 22.15 0
prop Fir_Light 2.86 31.09 22.65 0
prop Fir_Light 3.16 31.20 23.15 0
prop Fir_Light 3.18 31.43 23.66 0
prop Fir_Light 3.03 31.50 24.16 0
prop Fir_Bauble_Red 4.30 31.40 14.21 0
prop Fir_Bauble_Gold 2.11 32.21 14.84 0
prop Fir_Bauble_Blue 3.10 30.31 15.47 0
prop Fir_Bauble_Red 3.61 32.19 16.10 0
prop Fir_Bauble_Gold 2.12 31.24 16.73 0
prop Fir_Bauble_Blue 3.84 30.86 17.36 0
prop Fir_Bauble_Red 2.77 32.27 17.99 0
prop Fir_Bauble_Gold 2.63 30.70 18.61 0
prop Fir_Bauble_Blue 3.65 31.64 19.24 0
prop Fir_Bauble_Red 2.45 31.63 19.87 0
prop Fir_Bauble_Gold 3.30 30.75 20.50 0
prop Fir_Bauble_Blue 3.19 31.99 21.13 0
prop Fir_Bauble_Red 2.55 31.14 21.76 0
prop Fir_Bauble_Gold 3.40 31.31 22.39 0
prop Fir_Star 3 31.4 26.46 2
hop snow d14 8.6 27.4 23.4
save 8.6 27.4
b 8.6 28
look clearing
floor 11 24 10 1 23.8 d17
floor 11 25 10 1 23.8 d17
floor 11 26 10 1 23.8 d17
floor 11 27 10 1 23.8 d17
floor 11 28 4 1 23.8 d17
floor 17 28 4 1 23.8 d17
floor 11 29 10 1 23.8 d17
floor 11 30 10 1 23.8 d17
floor 11 31 10 1 23.8 d17
floor 11 32 10 1 23.8 d17
floor 15 28 2 1 25.8 d19
walk Wintertroll_Auto_Big 13 30.4 23.8  18 30.4 23.8
walk Wintertroll 18.6 26 23.8  14 26 23.8
walk Wintertroll 19.4 31.4 23.8  19.4 28 23.8
foe Snowman_Standing 20 24.6 23.8 w
walk Yeti_Little 12.6 26.4 23.8  12.6 29 23.8
prop Snow_Fort 17.6 27.4 23.8 1
a 12 25  16 24.6  19 25.4  20 28  20 32  16 32  12 32  11 29
b 15 28  16 28  20 31
c 11 24  20.4 32.4
sign s 18 24.2 23.8
look bare
rise Bauble_Float_Blue 18.2 21.4 23 25.8
row a 18.2 21.4 25.2 18.2 21.4 25.8 1
rise Bauble_Float_Red 20.4 19.6 27.4 25
row a 20.4 19.6 26.8 20.4 19.6 27.4 1
rise Bauble_Float_Gold 22.6 21 26.8 29.6
row b 22.6 21 29.0 22.6 21 29.6 1
prop Fir_Tier_Big 25.60 24.60 19.91 0
prop Fir_Tier_Small 25.60 24.60 23.36 1
prop Fir_Tier_Top 25.60 24.60 25.89 2
prop Fir_Light 27.00 24.60 17.60 0
prop Fir_Light 25.07 25.81 18.13 0
prop Fir_Light 24.48 24.08 18.65 0
prop Fir_Light 25.98 23.52 19.18 0
prop Fir_Light 26.65 24.77 19.70 0
prop Fir_Light 25.66 25.58 20.23 0
prop Fir_Light 24.76 24.89 20.75 0
prop Fir_Light 24.99 23.76 21.28 0
prop Fir_Light 26.16 23.83 21.81 0
prop Fir_Light 26.43 24.84 22.33 0
prop Fir_Light 25.67 25.38 22.86 0
prop Fir_Light 24.98 24.92 23.38 0
prop Fir_Light 25.13 24.21 23.91 0
prop Fir_Light 25.81 23.86 24.43 0
prop Fir_Light 26.28 24.49 24.96 0
prop Fir_Light 25.94 25.10 25.49 0
prop Fir_Light 25.34 25.05 26.01 0
prop Fir_Light 25.17 24.57 26.54 0
)PLAN",
R"PLAN(
prop Fir_Light 25.46 24.28 27.06 0
prop Fir_Light 25.76 24.40 27.59 0
prop Fir_Light 25.77 24.63 28.11 0
prop Fir_Light 25.63 24.70 28.64 0
prop Fir_Bauble_Red 26.93 24.60 18.23 0
prop Fir_Bauble_Gold 24.70 25.43 18.89 0
prop Fir_Bauble_Blue 25.70 23.49 19.54 0
prop Fir_Bauble_Red 26.21 25.40 20.20 0
prop Fir_Bauble_Gold 24.71 24.44 20.86 0
prop Fir_Bauble_Blue 26.46 24.05 21.51 0
prop Fir_Bauble_Red 25.36 25.49 22.17 0
prop Fir_Bauble_Gold 25.23 23.88 22.83 0
prop Fir_Bauble_Blue 26.26 24.84 23.49 0
prop Fir_Bauble_Red 25.05 24.83 24.14 0
prop Fir_Bauble_Gold 25.91 23.93 24.80 0
prop Fir_Bauble_Blue 25.79 25.20 25.46 0
prop Fir_Bauble_Red 25.14 24.34 26.11 0
prop Fir_Bauble_Gold 26.01 24.51 26.77 0
prop Fir_Star 25.6 24.6 30.89 2
line Raven_Elevator 16.8 18.4 29.6  23.6 18.4 29.6
hop snow d18 24.6 18.8 30.2
save 24.6 18.8
a 24.6 18.8
sign s 24.2 18 30.2
ride Bauble_Float_Blue 26 16 30.4  22.6 16 30.4
row a 26 16 30.8 22.6 16 30.8 2
ride Bauble_Float_Red 21.4 13.4 31  25 13.4 31
row b 21.4 13.4 31.4 25 13.4 31.4 2
ride Bauble_Float_Gold 25.6 10.8 31.6  22 10.8 31.6
row a 25.6 10.8 32.0 22 10.8 32.0 2
ride Bauble_Float_Blue 20.8 7.9 32.2  24.4 7.9 32.2
row a 20.8 7.9 32.6 24.4 7.9 32.6 2
line Raven_Elevator 19.8 14.7 34.4  27 14.7 34.4
line Raven_Elevator 27 9.6 35  19.8 9.6 35
prop Fir_Tier_Big 29.60 12.60 23.91 0
prop Fir_Tier_Small 29.60 12.60 27.36 1
prop Fir_Tier_Top 29.60 12.60 29.89 2
prop Fir_Light 31.00 12.60 21.60 0
prop Fir_Light 29.07 13.81 22.13 0
prop Fir_Light 28.48 12.08 22.65 0
prop Fir_Light 29.98 11.52 23.18 0
prop Fir_Light 30.65 12.77 23.70 0
prop Fir_Light 29.66 13.58 24.23 0
prop Fir_Light 28.76 12.89 24.75 0
prop Fir_Light 28.99 11.76 25.28 0
prop Fir_Light 30.16 11.83 25.81 0
prop Fir_Light 30.43 12.84 26.33 0
prop Fir_Light 29.67 13.38 26.86 0
prop Fir_Light 28.98 12.92 27.38 0
prop Fir_Light 29.13 12.21 27.91 0
prop Fir_Light 29.81 11.86 28.43 0
prop Fir_Light 30.28 12.49 28.96 0
prop Fir_Light 29.94 13.10 29.49 0
prop Fir_Light 29.34 13.05 30.01 0
prop Fir_Light 29.17 12.57 30.54 0
prop Fir_Light 29.46 12.28 31.06 0
prop Fir_Light 29.76 12.40 31.59 0
prop Fir_Light 29.77 12.63 32.11 0
prop Fir_Light 29.63 12.70 32.64 0
prop Fir_Bauble_Red 30.93 12.60 22.23 0
prop Fir_Bauble_Gold 28.70 13.43 22.89 0
prop Fir_Bauble_Blue 29.70 11.49 23.54 0
prop Fir_Bauble_Red 30.21 13.40 24.20 0
prop Fir_Bauble_Gold 28.71 12.44 24.86 0
prop Fir_Bauble_Blue 30.46 12.05 25.51 0
prop Fir_Bauble_Red 29.36 13.49 26.17 0
prop Fir_Bauble_Gold 29.23 11.88 26.83 0
prop Fir_Bauble_Blue 30.26 12.84 27.49 0
prop Fir_Bauble_Red 29.05 12.83 28.14 0
prop Fir_Bauble_Gold 29.91 11.93 28.80 0
prop Fir_Bauble_Blue 29.79 13.20 29.46 0
prop Fir_Bauble_Red 29.14 12.34 30.11 0
prop Fir_Bauble_Gold 30.01 12.51 30.77 0
prop Fir_Star 29.6 12.6 34.89 2
look clearing
floor 20 0 7 6 32.8 d22
save 22.6 5.4
walk Yeti_Short 21.4 3.4 32.8  25 3.4 32.8
walk Wintertroll 25.4 1.4 32.8  21.6 1.4 32.8
prop Snow_Fort 23.4 2.4 32.8 0
a 20 5  26 5  26 2  23 0  20 1
b 26 0  20 3
c 20 0
sign w 20.4 2.4 32.8
look bare
prop Fir_Tier_Big 14.60 3.40 26.34 0
prop Fir_Tier_Small 14.60 3.40 29.64 1
prop Fir_Tier_Top 14.60 3.40 32.06 2
prop Fir_Light 15.98 3.40 24.20 0
prop Fir_Light 14.08 4.59 24.70 0
prop Fir_Light 13.50 2.89 25.21 0
prop Fir_Light 14.97 2.33 25.71 0
prop Fir_Light 15.64 3.57 26.21 0
prop Fir_Light 14.66 4.37 26.71 0
prop Fir_Light 13.76 3.68 27.22 0
prop Fir_Light 14.01 2.58 27.72 0
prop Fir_Light 15.14 2.65 28.22 0
prop Fir_Light 15.42 3.63 28.73 0
prop Fir_Light 14.67 4.16 29.23 0
prop Fir_Light 13.99 3.71 29.73 0
prop Fir_Light 14.14 3.02 30.23 0
prop Fir_Light 14.80 2.68 30.74 0
prop Fir_Light 15.26 3.30 31.24 0
prop Fir_Light 14.93 3.89 31.74 0
prop Fir_Light 14.35 3.84 32.25 0
prop Fir_Light 14.18 3.37 32.75 0
prop Fir_Light 14.46 3.09 33.25 0
prop Fir_Light 14.76 3.20 33.75 0
prop Fir_Light 14.78 3.43 34.26 0
prop Fir_Light 14.63 3.50 34.76 0
prop Fir_Bauble_Red 15.90 3.40 24.81 0
prop Fir_Bauble_Gold 13.71 4.21 25.44 0
prop Fir_Bauble_Blue 14.70 2.31 26.07 0
prop Fir_Bauble_Red 15.21 4.19 26.70 0
prop Fir_Bauble_Gold 13.72 3.24 27.33 0
prop Fir_Bauble_Blue 15.44 2.86 27.96 0
prop Fir_Bauble_Red 14.37 4.27 28.59 0
prop Fir_Bauble_Gold 14.23 2.70 29.21 0
prop Fir_Bauble_Blue 15.25 3.64 29.84 0
prop Fir_Bauble_Red 14.05 3.63 30.47 0
prop Fir_Bauble_Gold 14.90 2.75 31.10 0
prop Fir_Bauble_Blue 14.79 3.99 31.73 0
prop Fir_Bauble_Red 14.15 3.14 32.36 0
prop Fir_Bauble_Gold 15.00 3.31 32.99 0
prop Fir_Star 14.6 3.4 37.06 2
rise Bauble_Float_Red 18 3.4 32.4 34.8
row a 18 3.4 34.2 18 3.4 34.8 1
hop snowS 16.96 1.55 35.8
a 16.96 1.55
rise Bauble_Float_Gold 14.81 0.41 36.1 37.7
row b 14.81 0.41 37.1 14.81 0.41 37.7 1
hop snowS 12.52 1.24 38.2
a 12.52 1.24
save 12.52 1.24
rise Bauble_Float_Blue 11.6 3.5 38.5 40.1
row b 11.6 3.5 39.5 11.6 3.5 40.1 1
hop snowS 12.67 5.7 40.6
a 12.67 5.7
line Raven_Elevator 10.4 -0.6 42  18.4 -0.6 42
line Raven_Elevator 11 7.6 43  18 7.6 43
on Wreath_Big 14.6 4.6 42
exit 14.6 4.6 43
side
hop snowS -5.4 14 19.6
c -5.4 14
endside
side
hop snowS 9.4 22.6 25
c 9.4 22.6
endside
side
hop snowS 22.8 29.6 24.6
c 22.8 29.6
endside
dash
hop snowS 28.4 20.4 31
life 28.4 20.4
endside
side
hop snowS 28.6 3.4 33.6
c 28.6 3.4
endside
side
hop snowS 17.4 -1.8 34
life 17.4 -1.8
endside
fill
prop Fir_Tier_Big -10.00 8.00 11.40 0
prop Fir_Tier_Small -10.00 8.00 14.40 1
prop Fir_Tier_Top -10.00 8.00 16.60 2
prop Fir_Light -8.68 8.00 9.60 0
prop Fir_Light -10.50 9.14 10.06 0
prop Fir_Light -11.06 7.51 10.51 0
prop Fir_Light -9.64 6.96 10.97 0
prop Fir_Light -8.99 8.17 11.43 0
prop Fir_Light -9.94 8.95 11.89 0
prop Fir_Light -10.98 8.33 12.34 0
prop Fir_Light -10.56 7.22 12.80 0
prop Fir_Light -9.48 7.28 13.26 0
prop Fir_Light -9.22 8.22 13.71 0
prop Fir_Light -9.93 8.73 14.17 0
prop Fir_Light -10.59 8.30 14.63 0
prop Fir_Light -10.60 7.50 15.09 0
prop Fir_Light -9.81 7.32 15.54 0
prop Fir_Light -9.37 7.90 16.00 0
prop Fir_Light -9.69 8.46 16.46 0
prop Fir_Light -10.24 8.42 16.91 0
prop Fir_Light -10.41 7.98 17.37 0
prop Fir_Light -10.14 7.69 17.83 0
prop Fir_Light -9.84 7.80 18.29 0
prop Fir_Light -9.82 8.03 18.74 0
prop Fir_Light -9.96 8.11 19.20 0
prop Fir_Bauble_Red -8.75 8.00 10.19 0
prop Fir_Bauble_Gold -10.86 8.78 10.76 0
prop Fir_Bauble_Blue -9.91 6.94 11.33 0
prop Fir_Bauble_Red -9.41 8.77 11.90 0
prop Fir_Bauble_Gold -11.02 7.82 12.47 0
prop Fir_Bauble_Blue -9.20 7.49 13.04 0
prop Fir_Bauble_Red -10.22 8.82 13.61 0
prop Fir_Bauble_Gold -10.35 7.33 14.19 0
prop Fir_Bauble_Blue -9.37 8.23 14.76 0
prop Fir_Bauble_Red -10.71 8.29 15.33 0
prop Fir_Bauble_Gold -9.71 7.39 15.90 0
prop Fir_Bauble_Blue -9.82 8.56 16.47 0
prop Fir_Bauble_Red -10.43 7.75 17.04 0
prop Fir_Bauble_Gold -9.61 7.91 17.61 0
prop Fir_Star -10 8 21.60 2
prop Fir_Tier_Big 8.00 18.00 13.40 0
prop Fir_Tier_Small 8.00 18.00 16.40 1
prop Fir_Tier_Top 8.00 18.00 18.60 2
prop Fir_Light 9.32 18.00 11.60 0
prop Fir_Light 7.50 19.14 12.06 0
prop Fir_Light 6.94 17.51 12.51 0
prop Fir_Light 8.36 16.96 12.97 0
prop Fir_Light 9.01 18.17 13.43 0
)PLAN",
R"PLAN(
prop Fir_Light 8.06 18.95 13.89 0
prop Fir_Light 7.02 18.33 14.34 0
prop Fir_Light 7.44 17.22 14.80 0
prop Fir_Light 8.52 17.28 15.26 0
prop Fir_Light 8.78 18.22 15.71 0
prop Fir_Light 8.07 18.73 16.17 0
prop Fir_Light 7.41 18.30 16.63 0
prop Fir_Light 7.40 17.50 17.09 0
prop Fir_Light 8.19 17.32 17.54 0
prop Fir_Light 8.63 17.90 18.00 0
prop Fir_Light 8.31 18.46 18.46 0
prop Fir_Light 7.76 18.42 18.91 0
prop Fir_Light 7.59 17.98 19.37 0
prop Fir_Light 7.86 17.69 19.83 0
prop Fir_Light 8.16 17.80 20.29 0
prop Fir_Light 8.18 18.03 20.74 0
prop Fir_Light 8.04 18.11 21.20 0
prop Fir_Bauble_Red 9.25 18.00 12.19 0
prop Fir_Bauble_Gold 7.14 18.78 12.76 0
prop Fir_Bauble_Blue 8.09 16.94 13.33 0
prop Fir_Bauble_Red 8.59 18.77 13.90 0
prop Fir_Bauble_Gold 6.98 17.82 14.47 0
prop Fir_Bauble_Blue 8.80 17.49 15.04 0
prop Fir_Bauble_Red 7.78 18.82 15.61 0
prop Fir_Bauble_Gold 7.65 17.33 16.19 0
prop Fir_Bauble_Blue 8.63 18.23 16.76 0
prop Fir_Bauble_Red 7.29 18.29 17.33 0
prop Fir_Bauble_Gold 8.29 17.39 17.90 0
prop Fir_Bauble_Blue 8.18 18.56 18.47 0
prop Fir_Bauble_Red 7.57 17.75 19.04 0
prop Fir_Bauble_Gold 8.39 17.91 19.61 0
prop Fir_Star 8 18 23.60 2
prop Fir_Tier_Big 12.00 14.00 13.40 0
prop Fir_Tier_Small 12.00 14.00 16.40 1
prop Fir_Tier_Top 12.00 14.00 18.60 2
prop Fir_Light 13.32 14.00 11.60 0
prop Fir_Light 11.50 15.14 12.06 0
prop Fir_Light 10.94 13.51 12.51 0
prop Fir_Light 12.36 12.96 12.97 0
prop Fir_Light 13.01 14.17 13.43 0
prop Fir_Light 12.06 14.95 13.89 0
prop Fir_Light 11.02 14.33 14.34 0
prop Fir_Light 11.44 13.22 14.80 0
prop Fir_Light 12.52 13.28 15.26 0
prop Fir_Light 12.78 14.22 15.71 0
prop Fir_Light 12.07 14.73 16.17 0
prop Fir_Light 11.41 14.30 16.63 0
prop Fir_Light 11.40 13.50 17.09 0
prop Fir_Light 12.19 13.32 17.54 0
prop Fir_Light 12.63 13.90 18.00 0
prop Fir_Light 12.31 14.46 18.46 0
prop Fir_Light 11.76 14.42 18.91 0
prop Fir_Light 11.59 13.98 19.37 0
prop Fir_Light 11.86 13.69 19.83 0
prop Fir_Light 12.16 13.80 20.29 0
prop Fir_Light 12.18 14.03 20.74 0
prop Fir_Light 12.04 14.11 21.20 0
prop Fir_Bauble_Red 13.25 14.00 12.19 0
prop Fir_Bauble_Gold 11.14 14.78 12.76 0
prop Fir_Bauble_Blue 12.09 12.94 13.33 0
prop Fir_Bauble_Red 12.59 14.77 13.90 0
prop Fir_Bauble_Gold 10.98 13.82 14.47 0
prop Fir_Bauble_Blue 12.80 13.49 15.04 0
prop Fir_Bauble_Red 11.78 14.82 15.61 0
prop Fir_Bauble_Gold 11.65 13.33 16.19 0
prop Fir_Bauble_Blue 12.63 14.23 16.76 0
prop Fir_Bauble_Red 11.29 14.29 17.33 0
prop Fir_Bauble_Gold 12.29 13.39 17.90 0
prop Fir_Bauble_Blue 12.18 14.56 18.47 0
prop Fir_Bauble_Red 11.57 13.75 19.04 0
prop Fir_Bauble_Gold 12.39 13.91 19.61 0
prop Fir_Star 12 14 23.60 2
prop Fir_Tier_Big 34.00 20.00 17.40 0
prop Fir_Tier_Small 34.00 20.00 20.40 1
prop Fir_Tier_Top 34.00 20.00 22.60 2
prop Fir_Light 35.32 20.00 15.60 0
prop Fir_Light 33.50 21.14 16.06 0
prop Fir_Light 32.94 19.51 16.51 0
prop Fir_Light 34.36 18.96 16.97 0
prop Fir_Light 35.01 20.17 17.43 0
prop Fir_Light 34.06 20.95 17.89 0
prop Fir_Light 33.02 20.33 18.34 0
prop Fir_Light 33.44 19.22 18.80 0
prop Fir_Light 34.52 19.28 19.26 0
prop Fir_Light 34.78 20.22 19.71 0
prop Fir_Light 34.07 20.73 20.17 0
prop Fir_Light 33.41 20.30 20.63 0
prop Fir_Light 33.40 19.50 21.09 0
prop Fir_Light 34.19 19.32 21.54 0
prop Fir_Light 34.63 19.90 22.00 0
prop Fir_Light 34.31 20.46 22.46 0
prop Fir_Light 33.76 20.42 22.91 0
prop Fir_Light 33.59 19.98 23.37 0
prop Fir_Light 33.86 19.69 23.83 0
prop Fir_Light 34.16 19.80 24.29 0
prop Fir_Light 34.18 20.03 24.74 0
prop Fir_Light 34.04 20.11 25.20 0
prop Fir_Bauble_Red 35.25 20.00 16.19 0
prop Fir_Bauble_Gold 33.14 20.78 16.76 0
prop Fir_Bauble_Blue 34.09 18.94 17.33 0
prop Fir_Bauble_Red 34.59 20.77 17.90 0
prop Fir_Bauble_Gold 32.98 19.82 18.47 0
prop Fir_Bauble_Blue 34.80 19.49 19.04 0
prop Fir_Bauble_Red 33.78 20.82 19.61 0
prop Fir_Bauble_Gold 33.65 19.33 20.19 0
prop Fir_Bauble_Blue 34.63 20.23 20.76 0
prop Fir_Bauble_Red 33.29 20.29 21.33 0
prop Fir_Bauble_Gold 34.29 19.39 21.90 0
prop Fir_Bauble_Blue 34.18 20.56 22.47 0
prop Fir_Bauble_Red 33.57 19.75 23.04 0
prop Fir_Bauble_Gold 34.39 19.91 23.61 0
prop Fir_Star 34 20 27.60 2
prop Fir_Tier_Big -9.00 34.00 12.40 0
prop Fir_Tier_Small -9.00 34.00 15.40 1
prop Fir_Tier_Top -9.00 34.00 17.60 2
prop Fir_Light -7.68 34.00 10.60 0
prop Fir_Light -9.50 35.14 11.06 0
prop Fir_Light -10.06 33.51 11.51 0
prop Fir_Light -8.64 32.96 11.97 0
prop Fir_Light -7.99 34.17 12.43 0
prop Fir_Light -8.94 34.95 12.89 0
prop Fir_Light -9.98 34.33 13.34 0
prop Fir_Light -9.56 33.22 13.80 0
prop Fir_Light -8.48 33.28 14.26 0
prop Fir_Light -8.22 34.22 14.71 0
prop Fir_Light -8.93 34.73 15.17 0
prop Fir_Light -9.59 34.30 15.63 0
prop Fir_Light -9.60 33.50 16.09 0
prop Fir_Light -8.81 33.32 16.54 0
prop Fir_Light -8.37 33.90 17.00 0
prop Fir_Light -8.69 34.46 17.46 0
prop Fir_Light -9.24 34.42 17.91 0
prop Fir_Light -9.41 33.98 18.37 0
prop Fir_Light -9.14 33.69 18.83 0
prop Fir_Light -8.84 33.80 19.29 0
prop Fir_Light -8.82 34.03 19.74 0
prop Fir_Light -8.96 34.11 20.20 0
prop Fir_Bauble_Red -7.75 34.00 11.19 0
prop Fir_Bauble_Gold -9.86 34.78 11.76 0
prop Fir_Bauble_Blue -8.91 32.94 12.33 0
prop Fir_Bauble_Red -8.41 34.77 12.90 0
prop Fir_Bauble_Gold -10.02 33.82 13.47 0
prop Fir_Bauble_Blue -8.20 33.49 14.04 0
prop Fir_Bauble_Red -9.22 34.82 14.61 0
prop Fir_Bauble_Gold -9.35 33.33 15.19 0
prop Fir_Bauble_Blue -8.37 34.23 15.76 0
prop Fir_Bauble_Red -9.71 34.29 16.33 0
prop Fir_Bauble_Gold -8.71 33.39 16.90 0
prop Fir_Bauble_Blue -8.82 34.56 17.47 0
prop Fir_Bauble_Red -9.43 33.75 18.04 0
prop Fir_Bauble_Gold -8.61 33.91 18.61 0
prop Fir_Star -9 34 22.60 2
prop Fir_Tier_Big 14.00 38.00 15.40 0
prop Fir_Tier_Small 14.00 38.00 18.40 1
prop Fir_Tier_Top 14.00 38.00 20.60 2
prop Fir_Light 15.32 38.00 13.60 0
prop Fir_Light 13.50 39.14 14.06 0
prop Fir_Light 12.94 37.51 14.51 0
prop Fir_Light 14.36 36.96 14.97 0
prop Fir_Light 15.01 38.17 15.43 0
prop Fir_Light 14.06 38.95 15.89 0
prop Fir_Light 13.02 38.33 16.34 0
prop Fir_Light 13.44 37.22 16.80 0
prop Fir_Light 14.52 37.28 17.26 0
prop Fir_Light 14.78 38.22 17.71 0
prop Fir_Light 14.07 38.73 18.17 0
prop Fir_Light 13.41 38.30 18.63 0
prop Fir_Light 13.40 37.50 19.09 0
prop Fir_Light 14.19 37.32 19.54 0
prop Fir_Light 14.63 37.90 20.00 0
prop Fir_Light 14.31 38.46 20.46 0
prop Fir_Light 13.76 38.42 20.91 0
prop Fir_Light 13.59 37.98 21.37 0
prop Fir_Light 13.86 37.69 21.83 0
prop Fir_Light 14.16 37.80 22.29 0
prop Fir_Light 14.18 38.03 22.74 0
prop Fir_Light 14.04 38.11 23.20 0
prop Fir_Bauble_Red 15.25 38.00 14.19 0
prop Fir_Bauble_Gold 13.14 38.78 14.76 0
prop Fir_Bauble_Blue 14.09 36.94 15.33 0
prop Fir_Bauble_Red 14.59 38.77 15.90 0
prop Fir_Bauble_Gold 12.98 37.82 16.47 0
prop Fir_Bauble_Blue 14.80 37.49 17.04 0
prop Fir_Bauble_Red 13.78 38.82 17.61 0
prop Fir_Bauble_Gold 13.65 37.33 18.19 0
prop Fir_Bauble_Blue 14.63 38.23 18.76 0
prop Fir_Bauble_Red 13.29 38.29 19.33 0
prop Fir_Bauble_Gold 14.29 37.39 19.90 0
prop Fir_Bauble_Blue 14.18 38.56 20.47 0
prop Fir_Bauble_Red 13.57 37.75 21.04 0
)PLAN",
R"PLAN(
prop Fir_Bauble_Gold 14.39 37.91 21.61 0
prop Fir_Star 14 38 25.60 2
prop Fir_Tier_Big 33.00 4.00 17.40 0
prop Fir_Tier_Small 33.00 4.00 20.40 1
prop Fir_Tier_Top 33.00 4.00 22.60 2
prop Fir_Light 34.32 4.00 15.60 0
prop Fir_Light 32.50 5.14 16.06 0
prop Fir_Light 31.94 3.51 16.51 0
prop Fir_Light 33.36 2.96 16.97 0
prop Fir_Light 34.01 4.17 17.43 0
prop Fir_Light 33.06 4.95 17.89 0
prop Fir_Light 32.02 4.33 18.34 0
prop Fir_Light 32.44 3.22 18.80 0
prop Fir_Light 33.52 3.28 19.26 0
prop Fir_Light 33.78 4.22 19.71 0
prop Fir_Light 33.07 4.73 20.17 0
prop Fir_Light 32.41 4.30 20.63 0
prop Fir_Light 32.40 3.50 21.09 0
prop Fir_Light 33.19 3.32 21.54 0
prop Fir_Light 33.63 3.90 22.00 0
prop Fir_Light 33.31 4.46 22.46 0
prop Fir_Light 32.76 4.42 22.91 0
prop Fir_Light 32.59 3.98 23.37 0
prop Fir_Light 32.86 3.69 23.83 0
prop Fir_Light 33.16 3.80 24.29 0
prop Fir_Light 33.18 4.03 24.74 0
prop Fir_Light 33.04 4.11 25.20 0
prop Fir_Bauble_Red 34.25 4.00 16.19 0
prop Fir_Bauble_Gold 32.14 4.78 16.76 0
prop Fir_Bauble_Blue 33.09 2.94 17.33 0
prop Fir_Bauble_Red 33.59 4.77 17.90 0
prop Fir_Bauble_Gold 31.98 3.82 18.47 0
prop Fir_Bauble_Blue 33.80 3.49 19.04 0
prop Fir_Bauble_Red 32.78 4.82 19.61 0
prop Fir_Bauble_Gold 32.65 3.33 20.19 0
prop Fir_Bauble_Blue 33.63 4.23 20.76 0
prop Fir_Bauble_Red 32.29 4.29 21.33 0
prop Fir_Bauble_Gold 33.29 3.39 21.90 0
prop Fir_Bauble_Blue 33.18 4.56 22.47 0
prop Fir_Bauble_Red 32.57 3.75 23.04 0
prop Fir_Bauble_Gold 33.39 3.91 23.61 0
prop Fir_Star 33 4 27.60 2
prop Fir_Tier_Big 6.00 2.00 11.40 0
prop Fir_Tier_Small 6.00 2.00 14.40 1
prop Fir_Tier_Top 6.00 2.00 16.60 2
prop Fir_Light 7.32 2.00 9.60 0
prop Fir_Light 5.50 3.14 10.06 0
prop Fir_Light 4.94 1.51 10.51 0
prop Fir_Light 6.36 0.96 10.97 0
prop Fir_Light 7.01 2.17 11.43 0
prop Fir_Light 6.06 2.95 11.89 0
prop Fir_Light 5.02 2.33 12.34 0
prop Fir_Light 5.44 1.22 12.80 0
prop Fir_Light 6.52 1.28 13.26 0
prop Fir_Light 6.78 2.22 13.71 0
prop Fir_Light 6.07 2.73 14.17 0
prop Fir_Light 5.41 2.30 14.63 0
prop Fir_Light 5.40 1.50 15.09 0
prop Fir_Light 6.19 1.32 15.54 0
prop Fir_Light 6.63 1.90 16.00 0
prop Fir_Light 6.31 2.46 16.46 0
prop Fir_Light 5.76 2.42 16.91 0
prop Fir_Light 5.59 1.98 17.37 0
prop Fir_Light 5.86 1.69 17.83 0
prop Fir_Light 6.16 1.80 18.29 0
prop Fir_Light 6.18 2.03 18.74 0
prop Fir_Light 6.04 2.11 19.20 0
prop Fir_Bauble_Red 7.25 2.00 10.19 0
prop Fir_Bauble_Gold 5.14 2.78 10.76 0
prop Fir_Bauble_Blue 6.09 0.94 11.33 0
prop Fir_Bauble_Red 6.59 2.77 11.90 0
prop Fir_Bauble_Gold 4.98 1.82 12.47 0
prop Fir_Bauble_Blue 6.80 1.49 13.04 0
prop Fir_Bauble_Red 5.78 2.82 13.61 0
prop Fir_Bauble_Gold 5.65 1.33 14.19 0
prop Fir_Bauble_Blue 6.63 2.23 14.76 0
prop Fir_Bauble_Red 5.29 2.29 15.33 0
prop Fir_Bauble_Gold 6.29 1.39 15.90 0
prop Fir_Bauble_Blue 6.18 2.56 16.47 0
prop Fir_Bauble_Red 5.57 1.75 17.04 0
prop Fir_Bauble_Gold 6.39 1.91 17.61 0
prop Fir_Star 6 2 21.60 2
prop Bauble_Deco_Red 33.99 -2.98 26.88 0
prop Bauble_Deco_Gold 35.93 -0.79 28.05 0
prop Bauble_Deco_Blue 16.85 36.60 25.02 0
prop Bauble_Deco_Red 32.34 25.41 24.58 0
prop Bauble_Deco_Gold 33.02 28.70 35.53 0
prop Bauble_Deco_Blue 25.49 37.73 24.61 0
prop Bauble_Deco_Red -5.17 31.26 20.81 0
prop Bauble_Deco_Gold -3.12 -7.54 13.38 0
prop Bauble_Deco_Blue -10.45 36.25 18.88 0
prop Bauble_Deco_Red 12.83 10.47 41.53 0
prop Bauble_Deco_Red -7.77 39.82 17.07 0
prop Bauble_Deco_Gold 8.72 10.14 20.15 0
prop DECO_Fir_Tree 6.64 35.69 19.20 0
prop DECO_Fir_Tree_Big 32.79 15.91 20.19 2
prop DECO_Fir_Tree 3.14 -6.91 12.96 3
prop DECO_Fir_Tree_Big 10.20 -1.54 20.64 1
prop DECO_Fir_Tree_Big 21.95 -4.53 19.28 2
prop DECO_Fir_Tree 32.78 -0.00 20.16 2
prop DECO_Fir_Tree 12.77 -2.70 20.81 2
prop DECO_Fir_Tree 23.80 35.04 19.07 3
prop DECO_Fir_Tree_Big -8.83 19.46 16.34 0
prop DECO_Fir_Tree 0.97 -7.81 12.39 1
prop DECO_Fir_Tree -8.41 3.07 12.51 3
prop DECO_Fir_Tree -3.66 4.63 12.75 2
prop DECO_Fir_Tree_Big -11.20 14.84 17.10 3
prop DECO_Fir_Tree 16.97 13.54 19.92 3
prop DECO_Fir_Tree -3.64 27.34 16.57 3
prop DECO_Fir_Tree 7.51 32.65 20.98 1
prop DECO_Fir_Tree 15.03 16.24 19.87 1
prop DECO_Fir_Tree 30.41 16.54 19.21 1
prop DECO_Fir_Tree -1.59 29.51 18.48 0
prop DECO_Fir_Tree 14.28 -4.51 19.12 3
prop DECO_Fir_Tree 6.23 -3.09 12.91 0
prop DECO_Fir_Tree 28.44 31.26 20.59 3
prop DECO_Fir_Tree -6.04 -1.30 13.11 1
prop DECO_Fir_Tree -9.82 16.83 18.50 2
prop DECO_Fir_Tree 12.46 20.80 21.44 3
prop DECO_Fir_Tree 31.23 9.05 19.46 0
prop DECO_Fir_Tree_Big -1.31 -5.50 11.27 3
prop DECO_Fir_Tree_Big 27.84 8.37 19.24 3
prop DECO_Fir_Tree_Big 16.20 8.01 21.45 2
prop DECO_Fir_Tree 27.08 29.39 19.60 3
prop DECO_Fir_Tree_Big -6.23 16.96 17.74 1
prop DECO_Fir_Tree 25.88 33.29 20.86 3
prop DECO_Fir_Tree_Big 19.87 -5.90 21.01 1
prop DECO_Fir_Tree -4.09 10.70 17.30 3
prop DECO_Fir_Tree 27.44 -3.97 20.07 2
prop DECO_Fir_Tree_Big 29.52 26.63 20.60 2
prop DECO_Fir_Tree -6.61 9.72 18.36 0
prop DECO_Fir_Tree 22.15 37.67 19.20 2
prop DECO_Fir_Tree_Big 15.40 -6.39 20.18 1
prop DECO_Fir_Tree 19.49 35.36 20.43 1
prop DECO_Fir_Tree -7.22 0.90 13.21 3
prop DECO_Fir_Tree 8.41 7.26 13.05 3
prop DECO_Fir_Tree 17.71 -7.09 20.61 0
prop DECO_Fir_Tree_Big -6.58 4.41 12.52 3
prop DECO_Fir_Tree 25.45 -6.64 19.99 3
prop DECO_Fir_Tree 4.89 22.63 20.84 3
prop DECO_Fir_Tree_Big -6.10 -5.98 12.57 1
prop DECO_Fir_Tree_Big -4.79 8.49 17.69 0
prop DECO_Fir_Tree -2.62 12.16 16.88 2
prop DECO_Fir_Tree 6.49 -5.68 13.25 3
prop DECO_Fir_Tree 11.44 -4.26 21.07 0
prop DECO_Fir_Tree 9.80 0.40 19.94 2
prop DECO_Fir_Tree 18.34 16.99 21.29 3
prop DECO_Fir_Tree_Big 29.83 -4.84 19.66 2
prop DECO_Fir_Tree_Big 15.78 17.94 20.36 0
prop DECO_Fir_Tree 19.12 11.02 21.29 0
prop DECO_Fir_Tree_Big 28.83 6.62 21.25 1
prop DECO_Fir_Tree_Big -9.48 12.80 19.05 1
prop DECO_Fir_Tree 12.75 -6.85 20.42 3
prop DECO_Fir_Tree_Big 29.99 -0.73 20.93 0
prop DECO_Fir_Tree_Big -0.59 31.71 20.03 0
prop DECO_Fir_Tree -8.51 -3.11 11.12 3
prop DECO_Fir_Tree_Big 20.50 -3.11 19.42 3
prop DECO_Fir_Tree_Big 2.22 21.91 17.77 0
prop DECO_Fir_Tree 10.93 8.69 19.88 3
prop DECO_Fir_Tree_Big 8.89 37.77 19.71 3
prop DECO_Fir_Tree 21.66 -6.55 20.65 0
prop DECO_Fir_Tree 8.76 4.75 20.57 3
prop DECO_Fir_Tree 7.97 -4.18 12.44 2
prop DECO_Fir_Tree 6.01 29.42 19.77 0
prop DECO_Fir_Tree -8.95 21.48 17.04 3
prop DECO_Fir_Tree_Big 31.08 0.94 21.34 0
prop DECO_Fir_Tree -0.11 28.34 19.08 3
prop DECO_Fir_Tree_Big 5.73 34.06 21.30 0
prop DECO_Fir_Tree_Big 29.85 -2.65 21.23 0
prop DECO_Fir_Tree_Big 18.03 8.29 20.70 3
prop DECO_Fir_Tree -7.10 20.16 17.55 0
prop DECO_Fir_Tree 2.89 19.00 17.92 3
prop DECO_Fir_Tree 6.67 14.37 16.48 0
prop DECO_Fir_Tree 12.62 18.97 20.81 3
prop DECO_Fir_Tree -11.76 12.99 17.46 2
prop DECO_Fir_Tree -5.52 6.11 12.93 1
prop DECO_Fir_Tree_Big 30.18 22.59 21.20 2
prop DECO_Fir_Tree 9.05 34.72 19.23 1
prop DECO_Fir_Tree 14.88 20.83 19.59 1
prop DECO_Fir_Tree -5.19 28.47 17.91 1
prop DECO_Fir_Tree 8.31 -0.92 19.62 2
prop DECO_Fir_Tree 1.31 -5.05 12.94 2
prop DECO_Fir_Tree 3.96 17.43 15.61 1
prop DECO_Fir_Tree 27.56 34.32 20.92 3
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 25.72 30.71 20.67 1
prop DECO_Fir_Tree 25.31 -4.68 20.14 3
prop DECO_Fir_Tree 16.91 -4.65 21.27 3
prop DECO_Fir_Tree 25.46 -2.80 19.26 2
prop DECO_Fir_Tree -5.47 0.43 12.75 2
prop DECO_Fir_Tree 21.69 34.70 21.30 2
prop DECO_Fir_Tree 23.42 32.75 19.66 3
prop DECO_Fir_Tree 4.46 20.09 17.66 0
prop DECO_Fir_Tree_Big -5.62 2.42 12.20 3
prop DECO_Fir_Tree 23.01 -2.85 21.03 1
prop DECO_Fir_Tree_Big 29.80 24.76 21.28 0
prop DECO_Fir_Tree -7.94 17.61 16.81 0
prop DECO_Fir_Tree_Big 5.39 -7.36 11.53 1
prop DECO_Fir_Tree 16.07 -8.66 19.42 0
prop DECO_Fir_Tree_Big -7.87 -1.06 12.81 0
prop DECO_Fir_Tree 18.47 38.87 21.47 0
prop DECO_Fir_Tree_Big 19.74 -8.16 20.50 3
prop DECO_Fir_Tree 17.15 11.60 20.85 3
prop DECO_Fir_Tree 23.64 -6.52 20.16 2
prop DECO_Fir_Tree -5.81 -3.38 11.70 1
prop DECO_Fir_Tree 17.32 6.60 21.33 2
prop DECO_Fir_Tree -3.58 6.49 10.71 1
prop DECO_Fir_Tree -2.46 31.52 17.20 3
prop DECO_Fir_Tree -8.73 15.07 18.36 0
prop DECO_Fir_Tree 3.72 -4.46 12.21 2
prop DECO_Fir_Tree_Big -7.76 11.89 17.64 3
prop DECO_Fir_Tree 29.15 28.90 19.34 3
prop DECO_Fir_Tree -5.12 20.31 17.65 0
prop DECO_Fir_Tree 27.82 -5.92 20.02 0
prop DECO_Fir_Tree 10.58 36.80 19.32 2
prop DECO_Fir_Tree 6.65 23.61 20.54 1
prop DECO_Fir_Tree_Big 33.96 7.48 20.47 0
prop DECO_Fir_Tree_Big -3.99 -4.76 11.81 0
prop DECO_Fir_Tree 8.56 12.75 16.13 1
prop DECO_Fir_Tree_Big 22.71 -5.02 18.65 1
prop DECO_Fir_Tree_Big -11.28 14.50 15.08 0
prop DECO_Fir_Tree_Big -7.11 -3.96 12.15 2
prop DECO_Fir_Tree_Big 6.96 36.58 19.90 0
prop DECO_Fir_Tree_Big 28.80 31.64 20.45 2
prop DECO_Fir_Tree_Big 12.59 -3.41 18.46 1
prop DECO_Fir_Tree_Big 16.15 17.89 17.70 0
prop DECO_Fir_Tree_Big 12.48 -5.81 20.03 2
prop DECO_Fir_Tree_Big 8.79 -1.29 19.47 2
prop DECO_Fir_Tree_Big 4.51 -9.46 9.63 2
prop DECO_Fir_Tree_Big 15.85 8.70 17.81 0
prop DECO_Fir_Tree_Big 25.45 -4.56 20.00 1
prop DECO_Fir_Tree_Big -4.44 7.77 11.87 1
prop DECO_Fir_Tree_Big -7.10 10.60 16.33 3
prop DECO_Fir_Tree_Big -0.71 -8.77 12.02 3
prop DECO_Fir_Tree_Big 29.23 -2.56 19.07 0
prop DECO_Fir_Tree_Big -7.09 1.51 12.69 0
prop DECO_Fir_Tree_Big 21.00 38.62 18.60 0
prop DECO_Fir_Tree_Big -9.27 20.08 15.71 0
prop DECO_Fir_Tree_Big 15.54 11.96 19.74 2
prop DECO_Fir_Tree_Giant 6.65 -11.83 11.90 3
prop DECO_Fir_Tree_Giant 23.20 -8.46 18.57 2
prop DECO_Fir_Tree_Giant 28.94 34.13 18.06 1
prop DECO_Fir_Tree_Giant 34.90 9.32 20.29 1
prop DECO_Fir_Tree_Giant -11.25 -2.68 10.49 3
prop DECO_Fir_Tree_Giant -3.55 34.66 16.80 0
prop DECO_Fir_Tree_Giant 40.84 21.28 21.45 1
prop DECO_Fir_Tree_Giant -12.13 -8.24 13.31 3
prop DECO_Fir_Tree_Giant 38.56 24.34 19.25 1
prop DECO_Fir_Tree_Giant 30.77 -4.25 20.01 3
prop DECO_Fir_Tree_Giant -7.49 1.93 10.14 1
prop DECO_Fir_Tree_Giant 1.54 -8.02 13.76 2
prop DECO_Fir_Tree_Giant 14.47 44.18 19.07 2
prop DECO_Fir_Tree_Giant 28.77 -12.69 19.01 3
prop DECO_Fir_Tree_Giant -14.77 20.46 15.22 2
prop DECO_Fir_Tree_Giant -13.23 11.00 17.60 3
prop DECO_Fir_Tree_Giant 12.26 -10.64 20.86 1
prop DECO_Fir_Tree_Giant 8.65 38.41 17.61 0
prop DECO_Fir_Tree_Giant -13.44 4.37 10.82 3
prop DECO_Fir_Tree_Giant -6.80 -10.07 11.05 3
prop DECO_Fir_Tree_Giant 13.00 -6.47 17.13 0
prop DECO_Fir_Tree_Giant 22.95 -12.70 18.42 1
prop DECO_Fir_Tree_Giant 18.89 -10.29 21.18 0
prop DECO_Fir_Tree_Giant 35.65 -6.53 21.60 2
prop DECO_Fir_Tree_Giant 37.87 -2.83 17.28 3
prop DECO_Fir_Tree_Giant 35.70 15.59 20.02 2
prop DECO_Fir_Tree_Giant 7.79 -5.08 11.70 1
prop DECO_Fir_Tree_Giant 37.37 5.80 19.22 1
prop DECO_Fir_Tree_Giant 31.22 39.29 17.38 0
prop DECO_Fir_Tree_Giant 21.45 37.22 19.27 3
prop DECO_Fir_Tree_Giant 5.98 36.20 19.91 0
prop DECO_Fir_Tree_Giant 8.72 -8.62 13.25 2
prop DECO_Fir_Tree_Giant 33.78 33.39 21.43 3
prop DECO_Fir_Tree_Giant 0.93 38.27 20.39 3
prop DECO_Fir_Tree_Giant 19.75 40.41 18.63 2
prop DECO_Fir_Tree_Giant 0.95 -12.01 10.03 0
prop DECO_Fir_Tree_Giant 16.30 41.13 19.15 2
prop DECO_Fir_Tree_Giant 39.22 1.39 19.84 2
prop DECO_Fir_Tree_Giant 18.56 -13.82 19.17 2
prop DECO_Fir_Tree_Giant 31.37 8.85 19.75 0
prop DECO_Fir_Tree_Giant -8.96 19.35 17.35 3
prop DECO_Fir_Tree_Giant -6.45 6.79 8.82 1
prop DECO_Fir_Tree_Giant 22.76 44.17 17.87 3
prop DECO_Fir_Tree_Giant 35.76 27.13 17.63 2
prop DECO_Fir_Tree_Giant 29.58 28.69 19.92 3
prop DECO_Fir_Tree_Giant 38.31 11.07 18.93 3
prop Hill_01_Large 51.27 14.94 16.49 2
prop Hill_01_Large 48.29 22.22 15.57 2
prop Hill_01_Large 46.83 30.70 15.66 3
prop Hill_01_Large 44.89 36.55 9.40 1
prop Hill_01_Large 40.80 39.75 13.13 3
prop Hill_01_Large 34.50 45.61 12.65 0
prop Hill_01_Large 30.94 49.47 12.54 2
prop Hill_01_Large 25.95 50.68 8.18 2
prop Hill_01_Large 19.94 52.51 13.17 3
prop Hill_01_Large 11.84 52.56 9.40 3
prop Hill_01_Large 5.91 55.45 17.48 2
prop Hill_01_Large 0.35 51.04 10.28 1
prop Hill_01_Large -7.16 49.27 17.28 1
prop Hill_01_Large -13.22 43.90 14.44 3
prop Hill_01_Large -16.27 40.21 12.06 3
prop Hill_01_Large -19.97 36.80 12.29 0
prop Hill_01_Large -21.63 29.30 12.04 2
prop Hill_01_Large -26.46 22.00 9.50 3
prop Hill_01_Large -25.75 16.66 12.58 2
prop Hill_01_Large -24.77 8.85 17.73 2
prop Hill_01_Large -22.96 3.50 8.85 1
prop Hill_01_Large -21.54 -1.69 17.67 2
prop Hill_01_Large -18.38 -7.94 8.95 1
prop Hill_01_Large -11.63 -15.33 10.12 2
prop Hill_01_Large -7.15 -15.80 9.86 3
prop Hill_01_Large 0.36 -19.97 17.37 0
prop Hill_01_Large 6.99 -19.94 13.57 3
prop Hill_01_Large 10.88 -22.16 10.11 3
prop Hill_01_Large 20.29 -19.90 13.85 0
prop Hill_01_Large 24.33 -19.28 8.62 2
prop Hill_01_Large 32.76 -15.62 10.43 3
prop Hill_01_Large 36.93 -15.57 12.19 0
prop Hill_01_Large 39.57 -9.35 9.32 2
prop Hill_01_Large 45.75 -2.57 14.82 3
prop Hill_01_Large 48.18 4.32 13.54 1
prop Hill_01_Large 50.47 8.45 11.49 1
prop Hill_01_Small 48.52 16.99 9.06 2
prop Hill_01_Small 44.56 25.03 13.86 3
prop Hill_01_Small 42.31 32.69 15.74 3
prop Hill_01_Small 36.21 39.25 13.85 0
prop Hill_01_Small 29.40 46.25 12.75 0
prop Hill_01_Small 22.40 50.41 14.78 0
prop Hill_01_Small 12.65 50.01 8.47 2
prop Hill_01_Small 4.42 50.75 9.32 2
prop Hill_01_Small -1.58 48.43 14.53 2
prop Hill_01_Small -10.10 43.77 7.43 3
prop Hill_01_Small -13.65 37.92 12.97 1
prop Hill_01_Small -21.07 28.35 7.86 2
prop Hill_01_Small -21.58 21.97 8.83 1
prop Hill_01_Small -22.98 13.24 10.04 1
prop Hill_01_Small -18.65 3.12 12.48 3
prop Hill_01_Small -14.92 -5.08 13.57 1
prop Hill_01_Small -7.56 -9.08 10.88 1
prop Hill_01_Small -0.44 -15.17 9.04 1
prop Hill_01_Small 4.34 -19.14 14.72 2
prop Hill_01_Small 15.25 -17.86 9.21 1
prop Hill_01_Small 21.38 -16.71 7.12 2
prop Hill_01_Small 30.91 -12.66 7.58 3
prop Hill_01_Small 37.17 -8.62 7.65 1
prop Hill_01_Small 40.69 0.94 14.79 3
prop Hill_01_Small 46.75 8.86 14.81 0
woods 32 0 0 0
)PLAN",
// Door 23
R"PLAN(
level 603 like 503 time 780 face 0 name Sleigh Run
open
lamps 0.05
fences 0.25
base snow
look clearing
floor -2 -3 5 4 60 d10
a -2 0  2 0
b -2 -3
look bare
prop Sleigh -1.4 -2 60 3
floor -1 1 3 5 59.2 d8 ice
row a 0 2 59.2  0 5 59.2 2
floor -1 6 3 5 58.2 d8 ice
row a -0.6 7 58.2  0.6 10 58.2 2
walk Penguin_Walk_Only -1 8.4 58.0  1 8.4 58.0
floor 0 11 3 5 57.2 d8 ice
row a 1 12 57.2  1 15 57.2 3
b 2 11
floor 0 17 3 4 55.6 d8 ice
row a 1 17 55.6  1 20 55.6 3
b 0 20
floor 1 21 4 4 54.8 d8 ice
save 2.4 22
sign e 2 24.3 55.0
a 1 24
floor 5 22 5 3 53.9 d8 ice
row a 5 23.4 53.9  9 22.6 53.9 2
cane A 7.4 24 53.7
floor 10 21 5 3 52.9 d8 ice
row a 10 22 52.9  14 22 52.9 2
cane A 12 21 52.7  13 23 52.7
b 14 23
floor 15 20 4 4 51.9 d8 ice
walk Penguin_Walk_Only 16 20.6 51.7  16 23 51.7
a 15 20  18 23  17 21
b 18 20
floor 16 15 3 5 50.9 d8 ice
row a 17 18.6 50.9  17 15.6 50.9 2
save 17 17.6
sign s 18.3 20.6 52.1
hop iceL 17.6 12 50.1
ride Ice_Floe 17.6 9.4 49.5  19.3 9.4 49.5
a 17.6 12
row b 18 9.4 50.1  19.2 9.4 50.1 2
floor 21 5 6 5 49.1 d8 ice
save 21.6 7.4
prop Snow_Fort 23.4 8 48.9 1
prop Snow_Fort 25.4 6.4 48.9 1
base snow
floor 27 9 2 2 51.3 d10
foe Snowman_Standing 27.4 9.4 51.3 w
a 22 9  24 6  26 8  26 5  23 5
b 21 5  27 10
c 28 9
walk Wintertroll 22.6 5.6 48.9  25.6 5.6 48.9
floor 27 5 5 3 48.1 d8 ice
row a 27 6 48.1  31 6 48.1 2
floor 32 5 3 5 47.1 d8 ice
sign n 32.6 8.6 47.3
walk Penguin_Walk_Only 32.4 6.4 46.9  34 6.4 46.9
a 33 6  33 8
save 33 9.4
b 34 5
floor 32 10 3 9 46.1 d8 ice
walk Rolling_Log 33 18 45.9  33 13 45.9
a 32 11  34 13  32 15  34 17
b 34 11
floor 32 19 3 6 45.1 d8 ice
row a 33 20 45.1  33 24 45.1 2
b 32 24
hop iceL 33 27 44.1
c 33 27
floor 31 30 4 4 43.1 d8 ice
save 32 31.6
sign w 31 31.4 43.1
a 34 33  31 33
b 34 30
floor 25 30 6 3 41.9 d8 ice
row a 30 31 41.9  26 31 41.9 2
cane B 28 30 41.7  27 32 41.7
side
hop iceS 28.6 34.6 43.5  26 35.2 43.7
c 28.6 34.6
b 26 35.2
endside
floor 20 29 5 4 40.9 d8 ice
foe Penguin 20.6 30.6 40.7 e
a 24 32  22 29  20 32
b 20 29
floor 15 29 5 3 39.9 d8 ice
row a 19 30 39.9  15 30 39.9 2
line Raven_Elevator 13.4 27 42.3  13.4 33.4 42.3
floor 8 29 5 3 38.1 d8 ice
row a 11 30 38.1  9 30 38.1 2
save 10.6 30
b 8 29
floor 5 29 3 8 37.1 d8 ice
sign n 5.4 30.4 37.3
row a 6 31 37.1  6 35 37.1 2
walk Rolling_Log 6 36 36.9  6 31.6 36.9
floor 5 37 3 6 36.1 d8 ice
row a 6 38 36.1  6 42 36.1 2
b 7 37
b 5 42
floor 4 43 4 6 35.1 d8 ice
walk Penguin_Walk_Only 4 44.4 34.9  7 44.4 34.9
a 4 44  7 46
b 7 43
save 5.6 47.8
floor 5 51 3 4 33.3 d8 ice
row a 6 51 33.3  6 54 33.3 2
look yard
base stone
floor 2 57 9 7 31.9 d8
save 6 57.6
walk Wintertroll 4 60 31.9  9 60 31.9
walk Hedgehog 9 62 31.9  4 62 31.9
a 3 58  9 58  8 63
b 2 63  10 57
c 2 57
floor 5 64 3 1 32.699999999999996 d9
floor 4 65 5 4 33.5 d10
exit 6 66.6 34.5
c 8 68
life 4 68
prop Candle 2 60 31.9 0
prop Candle 10 63.4 31.9 0
look bare
side
hop snowS -3.4 9.6 58.6
c -3.4 9.6
endside
side
hop snowS 20.4 17 52.6
c 20.4 17
endside
dash
hop snowS 37.4 17 46.8
life 37.4 17
endside
fill
prop Sleigh 8.4 58.6 31.9 0
prop Fir_Tier_Big -3.00 60.00 31.30 0
prop Fir_Tier_Small -3.00 60.00 34.30 1
prop Fir_Tier_Top -3.00 60.00 36.50 2
prop Fir_Light -1.68 60.00 29.50 0
prop Fir_Light -3.50 61.14 29.96 0
prop Fir_Light -4.06 59.51 30.41 0
prop Fir_Light -2.64 58.96 30.87 0
prop Fir_Light -1.99 60.17 31.33 0
prop Fir_Light -2.94 60.95 31.79 0
prop Fir_Light -3.98 60.33 32.24 0
prop Fir_Light -3.56 59.22 32.70 0
prop Fir_Light -2.48 59.28 33.16 0
prop Fir_Light -2.22 60.22 33.61 0
prop Fir_Light -2.93 60.73 34.07 0
prop Fir_Light -3.59 60.30 34.53 0
prop Fir_Light -3.60 59.50 34.99 0
prop Fir_Light -2.81 59.32 35.44 0
prop Fir_Light -2.37 59.90 35.90 0
prop Fir_Light -2.69 60.46 36.36 0
prop Fir_Light -3.24 60.42 36.81 0
prop Fir_Light -3.41 59.98 37.27 0
prop Fir_Light -3.14 59.69 37.73 0
prop Fir_Light -2.84 59.80 38.19 0
prop Fir_Light -2.82 60.03 38.64 0
prop Fir_Light -2.96 60.11 39.10 0
prop Fir_Bauble_Red -1.75 60.00 30.09 0
prop Fir_Bauble_Gold -3.86 60.78 30.66 0
prop Fir_Bauble_Blue -2.91 58.94 31.23 0
prop Fir_Bauble_Red -2.41 60.77 31.80 0
prop Fir_Bauble_Gold -4.02 59.82 32.37 0
prop Fir_Bauble_Blue -2.20 59.49 32.94 0
prop Fir_Bauble_Red -3.22 60.82 33.51 0
prop Fir_Bauble_Gold -3.35 59.33 34.09 0
prop Fir_Bauble_Blue -2.37 60.23 34.66 0
prop Fir_Bauble_Red -3.71 60.29 35.23 0
prop Fir_Bauble_Gold -2.71 59.39 35.80 0
prop Fir_Bauble_Blue -2.82 60.56 36.37 0
prop Fir_Bauble_Red -3.43 59.75 36.94 0
prop Fir_Bauble_Gold -2.61 59.91 37.51 0
prop Fir_Star -3 60 41.50 2
prop Fir_Tier_Big 15.60 60.00 31.30 0
prop Fir_Tier_Small 15.60 60.00 34.30 1
prop Fir_Tier_Top 15.60 60.00 36.50 2
prop Fir_Light 16.92 60.00 29.50 0
prop Fir_Light 15.10 61.14 29.96 0
prop Fir_Light 14.54 59.51 30.41 0
prop Fir_Light 15.96 58.96 30.87 0
prop Fir_Light 16.61 60.17 31.33 0
prop Fir_Light 15.66 60.95 31.79 0
prop Fir_Light 14.62 60.33 32.24 0
prop Fir_Light 15.04 59.22 32.70 0
prop Fir_Light 16.12 59.28 33.16 0
prop Fir_Light 16.38 60.22 33.61 0
prop Fir_Light 15.67 60.73 34.07 0
prop Fir_Light 15.01 60.30 34.53 0
prop Fir_Light 15.00 59.50 34.99 0
prop Fir_Light 15.79 59.32 35.44 0
prop Fir_Light 16.23 59.90 35.90 0
prop Fir_Light 15.91 60.46 36.36 0
prop Fir_Light 15.36 60.42 36.81 0
prop Fir_Light 15.19 59.98 37.27 0
prop Fir_Light 15.46 59.69 37.73 0
prop Fir_Light 15.76 59.80 38.19 0
prop Fir_Light 15.78 60.03 38.64 0
prop Fir_Light 15.64 60.11 39.10 0
prop Fir_Bauble_Red 16.85 60.00 30.09 0
prop Fir_Bauble_Gold 14.74 60.78 30.66 0
prop Fir_Bauble_Blue 15.69 58.94 31.23 0
prop Fir_Bauble_Red 16.19 60.77 31.80 0
prop Fir_Bauble_Gold 14.58 59.82 32.37 0
prop Fir_Bauble_Blue 16.40 59.49 32.94 0
prop Fir_Bauble_Red 15.38 60.82 33.51 0
prop Fir_Bauble_Gold 15.25 59.33 34.09 0
prop Fir_Bauble_Blue 16.23 60.23 34.66 0
prop Fir_Bauble_Red 14.89 60.29 35.23 0
prop Fir_Bauble_Gold 15.89 59.39 35.80 0
prop Fir_Bauble_Blue 15.78 60.56 36.37 0
prop Fir_Bauble_Red 15.17 59.75 36.94 0
prop Fir_Bauble_Gold 15.99 59.91 37.51 0
prop Fir_Star 15.6 60 41.50 2
prop House_Deco_04 -6.32 62.23 28.24 0
prop House_Deco_03 16.83 54.58 28.79 1
prop House_Deco_05 0.51 72.31 29.39 2
prop House_Deco_02 14.72 66.90 27.56 1
prop House_Deco_05 17.96 65.07 26.88 1
prop House_Deco_01 -5.27 52.79 27.04 3
prop House_Deco_05 -4.48 65.46 26.14 0
prop House_Deco_03 2.87 76.83 29.17 3
prop House_Deco_02 13.72 74.55 28.58 2
prop House_Deco_04 13.54 51.64 26.24 3
prop House_Deco_04 -0.47 48.76 29.23 1
prop House_Deco_01 16.79 48.24 30.90 1
prop House_Deco_01 10.99 70.29 28.68 0
prop House_Deco_05 8.79 72.66 28.04 0
prop House_Deco_02 -0.93 52.29 28.62 1
prop House_Deco_03 -2.15 74.19 29.30 3
prop House_Deco_04 10.33 77.40 27.56 0
prop House_Deco_04 4.57 72.03 27.72 3
prop House_Deco_03 -5.66 68.66 26.34 2
prop House_Deco_05 -1.58 56.02 26.03 0
prop House_Deco_01 -7.34 57.83 26.38 1
prop House_Deco_01 -0.59 66.04 25.98 1
prop House_Deco_03 17.12 70.18 30.18 3
prop House_Deco_05 19.88 56.79 28.55 1
prop House_Deco_03 6.17 77.83 29.97 0
prop House_Deco_03 -1.51 69.40 28.24 3
)PLAN",
R"PLAN(
prop House_Deco_05 -5.09 48.51 30.90 3
prop House_Deco_03 18.11 51.22 26.43 3
prop House_Deco_05 13.88 56.36 28.84 1
prop House_Deco_02 12.42 48.07 29.70 1
prop House_Deco_04 10.68 53.41 27.19 0
prop House_Deco_02 19.57 60.14 27.16 2
prop House_Deco_01 13.65 63.43 27.34 1
prop Smoke -6.32 62.23 33.90 2
prop Smoke 14.72 66.90 33.90 3
prop Smoke -4.48 65.46 33.90 3
prop Smoke 13.54 51.64 33.90 3
prop Smoke 10.99 70.29 35.50 0
prop Smoke -2.15 74.19 35.50 3
prop Smoke -5.66 68.66 33.90 1
prop Smoke -0.59 66.04 33.90 2
prop Smoke 6.17 77.83 35.50 0
prop Smoke 18.11 51.22 33.90 3
prop Smoke 10.68 53.41 33.90 0
prop Mountain_Large -16.58 -3.49 59.34 0
prop Mountain_Large 40.29 -7.91 43.06 1
prop Mountain_Large 9.60 -9.19 54.56 0
prop Mountain_Large 44.27 38.10 43.47 3
prop Mountain_Large 44.61 24.26 46.80 0
prop Mountain_Large -8.62 18.64 55.71 3
prop Mountain_Large -7.28 -14.74 55.72 0
prop Mountain_Large 37.50 43.88 40.91 3
prop Mountain_Large -13.17 28.40 49.49 2
prop Mountain_Large 45.26 0.52 45.29 2
prop Mountain_Large 15.61 -9.17 57.35 2
prop Mountain_Large 7.72 -15.79 52.24 1
prop Mountain_Large 47.74 17.60 40.09 2
prop Mountain_Large -6.60 28.65 55.12 0
prop Mountain_Large 23.10 43.12 42.42 1
prop Mountain_Large 47.08 31.68 39.14 1
prop Mountain_Large 22.66 -7.90 46.70 2
prop Mountain_Large -9.12 34.13 33.48 3
prop Mountain_Large 10.42 0.26 52.22 0
prop Mountain_Large -6.83 39.68 33.34 0
prop Mountain_Large 29.28 -3.78 41.76 2
prop Mountain_Large -13.02 3.08 54.63 1
prop Mountain_Large 15.71 41.91 35.55 2
prop Mountain_Large 3.19 -11.66 60.62 0
prop Mountain_Large 47.25 6.21 40.27 2
prop Mountain_Large -14.50 11.90 60.32 3
prop Mountain_Large 44.84 12.04 44.33 2
prop Mountain_Large -12.17 -9.20 59.17 2
prop Mountain_Large 51.12 12.24 45.29 3
prop Mountain_Large 51.01 23.25 43.49 1
prop Mountain_Small -3.09 41.33 33.30 3
prop Mountain_Small 39.61 23.32 41.81 0
prop Mountain_Small -5.29 -9.41 59.10 1
prop Mountain_Small 46.25 15.97 44.98 3
prop Mountain_Small 44.29 26.40 37.88 2
prop Mountain_Small 14.04 0.92 48.35 3
prop Mountain_Small 8.56 -0.45 54.79 2
prop Mountain_Small 42.49 17.20 40.71 3
prop Mountain_Small -5.30 19.03 54.87 0
prop Mountain_Small -2.05 28.55 47.89 1
prop Mountain_Small 39.50 38.00 41.63 2
prop Mountain_Small 24.10 42.62 41.56 1
prop Mountain_Small 42.79 12.77 45.81 3
prop Mountain_Small 14.20 41.58 29.71 0
prop Mountain_Small 38.46 -4.17 47.75 3
prop Mountain_Small -11.74 16.57 57.03 2
prop Mountain_Small -0.74 -10.76 60.99 2
prop Mountain_Small 39.49 27.30 35.20 0
prop Mountain_Small 18.98 0.14 49.32 2
prop Mountain_Small 42.88 35.17 41.78 3
prop Mountain_Small -6.28 24.39 51.45 0
prop Mountain_Small 9.91 11.97 43.01 2
prop Mountain_Small -6.89 44.67 29.90 3
prop Mountain_Small 42.92 4.05 46.51 2
prop Mountain_Small 19.11 43.57 43.22 1
prop Mountain_Small 39.52 42.26 40.14 1
prop Mountain_Small -10.72 1.40 52.41 1
prop Mountain_Small 30.41 40.61 36.56 2
prop Mountain_Small -9.36 10.76 56.59 1
prop Mountain_Small 34.38 -1.24 41.33 3
prop Mountain_Small 26.76 16.64 41.47 1
prop Mountain_Small 17.68 37.71 33.00 2
prop Mountain_Small -4.57 32.75 29.73 1
prop Mountain_Small -13.14 10.57 51.62 1
prop DECO_Fir_Tree_Big -5.17 18.76 50.97 3
prop DECO_Fir_Tree 10.27 41.60 33.07 2
prop DECO_Fir_Tree_Big 28.65 2.26 42.26 1
prop DECO_Fir_Tree_Big 26.20 22.18 41.74 3
prop DECO_Fir_Tree 26.27 17.70 40.98 0
prop DECO_Fir_Tree 22.87 -2.90 44.67 3
prop DECO_Fir_Tree_Big 40.23 33.57 40.70 2
prop DECO_Fir_Tree 31.19 -2.02 42.14 1
prop DECO_Fir_Tree 24.13 42.23 38.52 1
prop DECO_Fir_Tree 13.05 2.05 45.12 3
prop DECO_Fir_Tree_Big 41.14 12.96 42.70 0
prop DECO_Fir_Tree_Big -5.12 -0.11 54.25 0
prop DECO_Fir_Tree_Big 9.16 -7.39 57.52 0
prop DECO_Fir_Tree 43.97 20.97 43.49 2
prop DECO_Fir_Tree_Big 28.12 20.32 40.09 1
prop DECO_Fir_Tree_Big -0.05 27.02 51.43 1
prop DECO_Fir_Tree_Big 37.18 39.37 38.77 3
prop DECO_Fir_Tree_Big 41.90 29.35 38.53 3
prop DECO_Fir_Tree -3.93 13.15 54.44 3
prop DECO_Fir_Tree 39.06 12.47 44.17 1
prop DECO_Fir_Tree 12.77 8.66 47.38 1
prop DECO_Fir_Tree_Big 37.77 0.22 44.51 1
prop DECO_Fir_Tree 38.35 21.49 39.17 3
prop DECO_Fir_Tree_Big 17.39 4.04 43.58 0
prop DECO_Fir_Tree 21.05 41.03 38.52 1
prop DECO_Fir_Tree_Big 11.96 34.70 34.27 1
prop DECO_Fir_Tree_Big 21.99 21.89 46.06 1
prop DECO_Fir_Tree_Big 22.78 36.47 40.82 2
prop DECO_Fir_Tree_Big -2.08 26.26 50.85 2
prop DECO_Fir_Tree -9.71 -2.97 56.23 1
prop DECO_Fir_Tree -6.44 9.85 53.77 3
prop DECO_Fir_Tree -1.17 45.50 31.33 0
prop DECO_Fir_Tree_Big 39.65 -0.77 42.36 3
prop DECO_Fir_Tree 5.55 2.83 55.78 3
prop DECO_Fir_Tree -3.96 44.35 32.80 3
prop DECO_Fir_Tree 27.31 -1.73 42.15 0
prop DECO_Fir_Tree_Big 27.46 40.85 38.80 3
prop DECO_Fir_Tree_Big 11.26 10.71 45.83 3
prop DECO_Fir_Tree -8.99 -8.07 54.11 3
prop DECO_Fir_Tree_Big 19.05 -1.67 44.86 3
prop DECO_Fir_Tree 5.24 -1.91 56.38 3
prop DECO_Fir_Tree 41.01 36.49 37.18 0
prop DECO_Fir_Tree_Big 7.15 -8.94 54.38 2
prop DECO_Fir_Tree -3.15 18.73 49.75 1
prop DECO_Fir_Tree -2.25 -11.60 54.34 2
prop DECO_Fir_Tree_Big 41.09 23.62 43.04 3
prop DECO_Fir_Tree 4.64 10.49 51.72 0
prop DECO_Fir_Tree_Big -1.45 36.20 34.01 2
prop DECO_Fir_Tree 3.64 -6.40 56.47 3
prop DECO_Fir_Tree_Big 22.61 38.90 40.93 3
prop DECO_Fir_Tree_Big -3.58 33.46 32.98 1
prop DECO_Fir_Tree_Big 24.21 14.67 50.07 3
prop DECO_Fir_Tree_Big 0.72 30.08 31.15 0
prop DECO_Fir_Tree 0.54 32.45 33.64 3
prop DECO_Fir_Tree 42.10 26.13 39.88 2
prop DECO_Fir_Tree_Big 37.64 8.57 44.33 2
prop DECO_Fir_Tree_Big 16.57 1.44 45.07 1
prop DECO_Fir_Tree -4.66 23.29 51.15 1
prop DECO_Fir_Tree_Big 11.79 13.13 47.46 0
prop DECO_Fir_Tree_Big -9.56 6.37 55.84 1
prop DECO_Fir_Tree 13.27 38.17 32.71 1
prop DECO_Fir_Tree_Big 7.66 9.71 52.04 1
prop DECO_Fir_Tree 38.07 29.07 37.70 3
prop DECO_Fir_Tree_Big -0.54 41.58 31.67 0
prop DECO_Fir_Tree_Big -6.57 22.42 49.99 2
prop DECO_Fir_Tree 0.44 -8.74 54.81 3
prop DECO_Fir_Tree 39.68 19.39 41.19 3
prop DECO_Fir_Tree_Big 16.29 34.54 34.64 2
prop DECO_Fir_Tree_Big 41.48 20.30 42.27 2
prop DECO_Fir_Tree_Big 24.48 18.90 48.17 3
prop DECO_Fir_Tree_Big -4.40 27.08 50.37 0
prop DECO_Fir_Tree 20.42 13.78 48.75 2
prop DECO_Fir_Tree 14.91 5.35 46.62 1
prop DECO_Fir_Tree_Big -7.05 26.84 50.02 3
prop DECO_Fir_Tree_Big -7.11 6.47 53.83 2
prop DECO_Fir_Tree -6.18 14.51 55.32 3
prop DECO_Fir_Tree 28.46 14.65 42.03 0
prop DECO_Fir_Tree_Big 19.79 26.21 38.82 0
prop DECO_Fir_Tree_Big 4.25 7.76 53.56 0
prop DECO_Fir_Tree -7.04 19.61 51.25 3
prop DECO_Fir_Tree 33.05 -0.81 44.95 1
prop DECO_Fir_Tree_Big -4.24 42.23 31.64 3
prop DECO_Fir_Tree_Big 46.01 18.58 43.71 2
prop DECO_Fir_Tree_Big 27.23 24.82 42.88 2
prop DECO_Fir_Tree 31.95 42.78 40.71 3
prop DECO_Fir_Tree_Big 42.58 16.92 44.38 3
prop DECO_Fir_Tree_Big 9.59 45.77 29.40 0
prop DECO_Fir_Tree 36.74 3.16 45.08 0
prop DECO_Fir_Tree_Big -3.99 -9.12 54.36 1
prop DECO_Fir_Tree 19.24 34.75 34.92 3
prop DECO_Fir_Tree_Big 9.60 34.84 31.63 2
prop DECO_Fir_Tree 26.50 1.20 45.87 3
prop DECO_Fir_Tree_Big -3.82 4.29 53.80 0
prop DECO_Fir_Tree_Big -8.78 9.65 54.08 3
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 28.35 22.67 39.73 3
prop DECO_Fir_Tree_Big 7.91 1.57 57.76 3
prop DECO_Fir_Tree_Big 35.59 36.27 37.32 2
prop DECO_Fir_Tree_Big 30.46 40.63 37.65 1
prop DECO_Fir_Tree 17.93 39.89 37.45 3
prop DECO_Fir_Tree_Big -5.68 25.02 48.80 1
prop DECO_Fir_Tree_Big 12.58 5.47 46.33 1
prop DECO_Fir_Tree_Big 27.29 27.12 38.01 0
prop DECO_Fir_Tree 7.93 -2.29 55.25 0
prop DECO_Fir_Tree_Big -5.08 -6.80 55.60 0
prop DECO_Fir_Tree 12.61 40.26 32.53 2
prop DECO_Fir_Tree 1.78 39.86 32.06 3
prop DECO_Fir_Tree 45.29 13.90 42.90 1
prop DECO_Fir_Tree 7.32 19.23 48.91 1
prop DECO_Fir_Tree 8.20 7.27 54.61 3
prop DECO_Fir_Tree 17.43 26.26 35.92 2
prop DECO_Fir_Tree_Big -5.65 -4.35 55.04 0
prop DECO_Fir_Tree_Big 31.39 36.20 40.72 1
prop DECO_Fir_Tree_Big -7.81 2.82 55.33 1
prop DECO_Fir_Tree_Big 10.38 -0.54 55.41 3
prop DECO_Fir_Tree 26.61 38.14 39.90 3
prop DECO_Fir_Tree_Big 6.31 15.04 54.46 0
prop DECO_Fir_Tree_Big 11.92 43.50 30.14 3
prop DECO_Fir_Tree 36.10 -2.14 43.08 1
prop DECO_Fir_Tree_Big 5.45 12.33 54.21 1
prop DECO_Fir_Tree 15.12 45.21 29.99 1
prop Mountain_Large 66.30 16.09 41.70 0
prop Mountain_Large 64.35 23.68 48.45 2
prop Mountain_Large 62.12 28.82 41.77 0
prop Mountain_Large 56.52 38.21 35.33 1
prop Mountain_Large 54.98 42.54 36.89 0
prop Mountain_Large 46.96 47.20 38.93 3
prop Mountain_Large 38.32 51.32 47.48 3
prop Mountain_Large 30.40 54.70 50.61 3
prop Mountain_Large 20.28 56.27 35.07 1
prop Mountain_Large -6.34 51.27 41.31 1
prop Mountain_Large -14.07 47.19 45.72 0
prop Mountain_Large -17.88 42.92 43.61 2
prop Mountain_Large -27.03 37.91 53.82 0
prop Mountain_Large -27.89 30.30 49.87 0
prop Mountain_Large -29.41 23.75 42.75 0
prop Mountain_Large -32.02 15.01 36.48 1
prop Mountain_Large -35.14 8.97 49.65 3
prop Mountain_Large -29.18 -1.08 34.57 3
prop Mountain_Large -25.24 -7.30 44.50 0
prop Mountain_Large -19.08 -14.38 36.71 0
prop Mountain_Large -13.87 -19.44 38.86 1
prop Mountain_Large -6.86 -23.26 34.45 3
prop Mountain_Large 3.57 -27.93 52.18 1
prop Mountain_Large 10.42 -28.60 41.17 1
prop Mountain_Large 21.65 -27.08 49.36 3
prop Mountain_Large 31.75 -23.72 36.57 2
prop Mountain_Large 36.94 -21.20 37.83 2
prop Mountain_Large 45.19 -15.90 44.83 3
prop Mountain_Large 52.61 -15.32 35.41 0
prop Mountain_Large 56.10 -6.28 47.63 1
prop Mountain_Large 60.83 -0.04 38.55 1
prop Mountain_Large 63.08 6.42 34.10 3
prop Mountain_Large 77.99 12.96 60.01 1
prop Mountain_Large 70.93 29.23 65.13 1
prop Mountain_Large 66.08 39.69 50.88 2
prop Mountain_Large 61.35 48.21 64.32 2
prop Mountain_Large 48.79 56.30 45.24 2
prop Mountain_Large 40.40 65.07 53.64 1
prop Mountain_Large 26.38 68.66 59.55 1
prop Mountain_Large -7.42 64.73 53.42 0
prop Mountain_Large -15.35 58.35 47.51 1
prop Mountain_Large -25.82 50.42 55.49 1
prop Mountain_Large -39.73 37.09 42.66 1
prop Mountain_Large -42.42 25.86 48.79 3
prop Mountain_Large -42.72 12.27 53.87 2
prop Mountain_Large -43.49 0.66 60.69 1
prop Mountain_Large -35.29 -8.48 53.30 1
prop Mountain_Large -25.41 -19.60 65.94 0
prop Mountain_Large -15.57 -30.43 46.61 1
prop Mountain_Large -4.80 -33.10 62.71 0
prop Mountain_Large 8.02 -36.50 50.21 3
prop Mountain_Large 21.35 -33.91 49.98 0
prop Mountain_Large 36.53 -35.05 55.36 3
prop Mountain_Large 49.23 -28.88 45.51 1
prop Mountain_Large 56.19 -22.67 42.75 0
prop Mountain_Large 68.23 -9.43 47.85 2
prop Mountain_Large 74.45 4.61 60.27 2
prop DECO_Fir_Tree 13.54 40.98 33.44 3
prop DECO_Fir_Tree 9.99 44.96 32.34 1
prop DECO_Fir_Tree_Big 11.19 50.40 31.72 2
prop DECO_Fir_Tree 11.86 67.38 31.29 0
prop DECO_Fir_Tree_Big 1.59 74.46 31.82 2
prop DECO_Fir_Tree_Big 30.03 40.75 42.43 0
prop DECO_Fir_Tree 4.95 74.46 32.53 1
prop DECO_Fir_Tree 23.98 40.23 41.18 0
prop DECO_Fir_Tree 0.89 45.67 34.57 0
prop DECO_Fir_Tree -0.70 44.03 33.15 2
prop DECO_Fir_Tree -2.74 67.18 31.24 0
prop DECO_Fir_Tree_Big 13.16 42.98 32.77 3
prop DECO_Fir_Tree_Big -2.40 40.74 34.59 1
prop DECO_Fir_Tree -2.39 47.14 33.30 3
prop DECO_Fir_Tree_Big 1.16 69.74 32.98 2
prop DECO_Fir_Tree -0.87 41.88 34.50 2
prop DECO_Fir_Tree_Big 14.02 70.16 31.22 3
prop DECO_Fir_Tree 32.48 40.20 41.02 0
prop DECO_Fir_Tree 1.20 41.77 34.47 0
prop DECO_Fir_Tree 9.91 40.42 34.95 3
prop DECO_Fir_Tree_Big 27.93 40.73 40.85 0
prop DECO_Fir_Tree 13.73 45.83 34.40 1
prop DECO_Fir_Tree_Big -2.44 45.19 33.02 3
prop DECO_Fir_Tree 11.87 45.43 33.18 2
prop DECO_Fir_Tree 12.65 72.04 32.45 3
prop DECO_Fir_Tree -3.98 55.77 29.53 1
prop DECO_Fir_Tree 10.49 42.47 35.38 1
prop DECO_Fir_Tree_Big 26.33 41.84 41.91 2
prop DECO_Fir_Tree 2.31 52.38 32.19 1
prop DECO_Fir_Tree 1.21 43.78 34.04 0
prop DECO_Fir_Tree 6.53 73.53 30.64 3
prop DECO_Fir_Tree -0.75 63.19 29.05 0
prop DECO_Fir_Tree 11.72 40.51 34.26 3
prop DECO_Fir_Tree -0.54 40.02 34.58 0
prop DECO_Fir_Tree 21.33 40.16 41.70 2
prop DECO_Fir_Tree 9.70 47.08 34.15 0
prop DECO_Fir_Tree 1.37 50.44 33.92 0
prop DECO_Fir_Tree 9.31 49.66 30.78 0
prop DECO_Fir_Tree_Big 25.81 40.00 42.37 2
prop DECO_Fir_Tree 0.89 53.96 29.05 0
prop DECO_Fir_Tree_Big 5.56 74.90 31.09 2
prop DECO_Fir_Tree_Big 20.44 40.42 40.47 1
prop DECO_Fir_Tree_Big 31.05 41.29 38.99 3
prop DECO_Fir_Tree_Big -0.29 45.77 32.89 1
prop DECO_Fir_Tree_Big -2.92 42.24 33.75 0
prop DECO_Fir_Tree_Big 11.67 42.66 33.26 2
prop DECO_Fir_Tree_Big -0.03 40.56 31.10 3
prop DECO_Fir_Tree_Big 24.74 43.06 41.82 0
prop DECO_Fir_Tree_Big 13.64 40.01 34.85 0
prop DECO_Fir_Tree_Big 14.72 43.46 30.67 0
prop DECO_Fir_Tree_Big 26.08 40.99 42.44 0
prop DECO_Fir_Tree_Big 2.20 74.16 29.30 0
prop DECO_Fir_Tree_Big -3.52 54.45 27.76 1
prop DECO_Fir_Tree_Big 13.25 45.37 32.01 2
prop DECO_Fir_Tree_Giant 11.57 72.99 28.80 0
prop DECO_Fir_Tree_Giant -9.37 65.52 26.97 2
prop DECO_Fir_Tree_Giant -8.24 41.32 33.07 2
prop DECO_Fir_Tree_Giant 22.06 65.00 30.10 1
prop DECO_Fir_Tree_Giant 24.38 42.35 43.68 1
prop DECO_Fir_Tree_Giant 7.67 75.87 31.29 1
prop DECO_Fir_Tree_Giant 13.83 69.47 32.43 0
prop DECO_Fir_Tree_Giant -8.55 46.76 32.60 2
prop DECO_Fir_Tree_Giant 28.40 45.31 42.18 1
prop DECO_Fir_Tree_Giant 11.80 79.59 31.32 2
prop DECO_Fir_Tree_Giant -9.45 51.46 30.07 2
prop DECO_Fir_Tree_Giant 20.36 69.23 30.20 3
prop DECO_Fir_Tree_Giant -0.79 79.63 32.05 2
prop DECO_Fir_Tree_Giant 19.82 43.41 42.72 2
prop DECO_Fir_Tree_Giant 22.25 56.12 30.52 0
prop DECO_Fir_Tree_Giant -3.08 45.47 33.10 0
prop DECO_Fir_Tree_Giant -3.97 76.91 28.68 0
prop DECO_Fir_Tree_Giant -0.06 75.94 32.23 2
prop DECO_Fir_Tree_Giant -9.61 60.43 29.39 3
prop DECO_Fir_Tree_Giant -4.49 41.11 34.17 3
prop DECO_Fir_Tree_Giant 13.61 43.33 31.01 2
prop DECO_Fir_Tree_Giant 19.14 74.68 29.02 2
prop DECO_Fir_Tree_Giant 21.04 52.53 29.38 2
prop DECO_Fir_Tree_Giant 2.90 80.46 29.57 0
prop DECO_Fir_Tree_Giant 32.51 42.41 42.05 3
prop DECO_Fir_Tree_Giant 22.31 60.47 31.50 0
prop DECO_Fir_Tree_Giant 22.28 46.45 40.47 0
prop DECO_Fir_Tree_Giant 31.80 46.81 43.20 1
prop DECO_Fir_Tree_Giant 15.28 77.65 32.18 1
prop DECO_Fir_Tree_Giant -9.09 69.75 31.40 1
prop DECO_Fir_Tree_Giant -5.03 55.48 29.05 3
prop DECO_Fir_Tree_Giant 18.73 46.81 32.96 1
prop DECO_Fir_Tree_Giant 17.35 40.45 37.83 0
)PLAN",
R"PLAN(
prop DECO_Fir_Tree_Giant 25.62 47.85 40.78 1
prop Hill_01_Large 41.84 61.25 31.60 2
prop Hill_01_Large 40.00 72.95 24.55 2
prop Hill_01_Large 35.87 79.70 28.00 3
prop Hill_01_Large 28.04 84.47 32.61 1
prop Hill_01_Large 20.35 89.75 32.80 1
prop Hill_01_Large 8.63 93.73 31.49 0
prop Hill_01_Large -4.35 91.15 26.20 0
prop Hill_01_Large -12.87 85.63 25.97 2
prop Hill_01_Large -20.20 80.33 27.69 3
prop Hill_01_Large -27.96 71.40 24.86 3
prop Hill_01_Large -29.07 62.03 28.24 3
prop Hill_01_Large -25.48 54.31 33.13 1
prop Hill_01_Large -19.82 44.31 29.04 2
prop Hill_01_Large -14.69 40.25 33.24 1
prop Hill_01_Large 35.60 45.57 30.26 0
prop Hill_01_Large 41.62 51.29 33.25 0
prop Hill_01_Small 38.51 63.15 28.58 2
prop Hill_01_Small 35.30 71.09 24.54 2
prop Hill_01_Small 27.53 81.40 25.08 1
prop Hill_01_Small 12.74 85.78 26.04 1
prop Hill_01_Small 0.47 86.65 29.45 0
prop Hill_01_Small -11.23 82.74 27.17 3
prop Hill_01_Small -20.24 74.02 25.36 3
prop Hill_01_Small -25.88 60.03 24.25 2
prop Hill_01_Small -19.82 51.97 28.76 3
prop Hill_01_Small -13.33 40.77 31.77 0
prop Hill_01_Small 23.22 41.64 29.80 0
prop Hill_01_Small 33.48 50.47 26.22 0
woods 33 0 0 0
)PLAN",
// Door 24
R"PLAN(
level 604 like 201 time 900 face 65 name The Great Fir
open
lamps 0.08
fences 0.35
clear 4 -3 4 -1 4 1 4 3 4 5 4 7 4 9 4 11 5 -3 5 -1 5 1 5 3 5 5 5 7 5 9 5 11 6 -3 6 -1 6 1 6 3 6 5 6 7 6 9 6 11 7 -3 7 -1 7 1 7 3 7 5 7 7 7 9 7 11
clear 13 12 13 14 15 12 15 14 17 12 17 14 19 12 19 14 21 12 21 14 23 12 23 14 25 12 25 14
look clearing
base snow
floor -2 -2 5 5 16 d10
road 16 0 3 0 5 d8
road 15 0 6 0 8 d8
road 14 0 9 0 11 d8
floor -1 12 3 3 13 d8
save 0 13
sign e 1 13 13
row a 0 3 16  0 11 14 7
a -1 1  1 1  -1 -1  1 -1
look bare
floor 3 13 5 2 12 d6 ice
floor 8 14 5 2 11 d6 ice
floor 13 15 5 2 10 d6 ice
row a 3 13.5 12  7 13.5 12 4
row a 8 14.5 11  12 14.5 11 4
row a 13 15.5 10  16 15.5 10 4
walk Penguin_Walk_Only 9 14 11  9 15 11
walk Penguin_Walk_Only 14 15 10  14 16 10
save 17 15.6
look forest
hop treeS d7 19.6 16 10.3
hop tree d7 22 17.2 10.9
hop treeS d7 24.6 16.6 11.4
jumper M 22 19.6 11
cap B 22 22.4 16
c 22 22.4
life 22 22.9
hop snowS 24.6 21.4 14.6
line Raven_Elevator 23.3 15 13  23.3 18.6 13
b 19.6 16  24.6 16.6  24.6 21.4
look clearing
base grass
floor 27 14 7 6 11 d9
save 27 16
foe Campfire 30.5 16.5 11 s
walk Hedgehog 29 15 11  32 15 11
walk Yeti_Little 32 18 11  29 18 11
walk Hedgehog 32.5 15.5 11  32.5 18 11
base snow
floor 34 18 2 2 13.4 d11
foe Snowman_Standing 34.5 18.5 13.4 w
b 34 19  35 19  35 18
a 28 15  28 17  29 19  31 19  33 19
prop Stone_D 28.60 18.60 11.20 3
prop Stone_D 31.60 14.40 11.20 1
look ridge
road 11 32 13 32 11 d9
log 11 32 10 32 6
floor 31 2 5 4 10 d9
save 32 5
sign s 31.4 4.6 10
cane A 33.4 3.8 10  35 2.4 10
cane B 35 4.6 10
line Raven_Elevator 30.4 8 13  33.6 8 13
rise S 32 0 6.4 10.4
rise S 33.4 -2.3 10.2 6.2
rise S 31.8 -4.3 5.8 9.4
a 32 12  32 10  32 8  32 6  31 5  33 5
row b 32 0 11  33.4 -2.3 11 2
row a 32 0 9  31.8 -4.3 9 3
b 34 3
c 35 5
look yard
base stone
floor 28 -13 8 7 8 d8
save 31 -7
walk Wintertroll 30 -9 8  33 -9 8
walk Wintertroll 33 -11 8  30 -11 8
foe Yeti_Short 29 -12 8 e
rail s 28 -13 8 8
rail e 35 -13 7 8
a 29 -8  31 -8  35 -8  35 -10  35 -12  33 -12  31 -12  29 -10  28 -11
b 34 -13  28 -13  30 -10
c 35 -13
prop Stone_D 31.60 -10.20 8.20 1
prop Stone_D 33.60 -11.80 8.20 1
look bare
roof house 26 -10.4 9.6 0
roof house 23.63 -10.2 10.2 1
roof house 21.26 -10 10.8 0
roof house 18.89 -9.8 11.4 1
sign n 18.6 -9.8 11.4
hop snow 17.4 -7.6 11.2  17.2 -5.4 10.4
a 26 -10.4  23.63 -10.2  21.26 -10  18.89 -9.8  17.4 -7.6  17.2 -5.4
line Raven_Elevator 21.7 -12 14  21.7 -7.6 14
base stone
road 9.4 16 -3 18 -3 18 -2 d7
save 17 -3
road 8.4 18 -1 18 0 d7
look yard
floor 17 1 11 3 7.4 d7
floor 17 4 3 5 7.4 d7
floor 25 4 3 5 7.4 d7
floor 17 9 8 2 7.4 d7
floor 25 9 1 1 7.4 d7
walk Wintertroll 18 5 7.4  18 9 7.4
walk Wintertroll 26 8 7.4  26 5 7.4
walk Yeti_Little 20 10 7.4  24 10 7.4
b 19 3  25 3  19 9  27 7
c 17 10  24 10
save 24 2
look bare
hop snowS 25.56 3.50 10.10
a 25.56 3.50
hop snowS 26.31 5.42 11.15
b 26.31 5.42
hop snowS 26.10 7.46 12.20
a 26.10 7.46
hop snowS 24.97 9.18 13.25
a 24.97 9.18
hop snow 23.18 10.19 14.30
b 23.18 10.19
save 23.18 10.19
hop snowS 21.13 10.26 15.35
a 21.13 10.26
hop snowS 19.27 9.39 16.40
a 19.27 9.39
hop snowS 18.02 7.76 17.45
b 18.02 7.76
hop snow 17.66 5.74 18.50
a 17.66 5.74
hop snowS 18.26 3.78 19.55
a 18.26 3.78
hop snowS 19.69 2.31 20.60
b 19.69 2.31
hop snowS 21.64 1.66 21.65
a 21.64 1.66
line Raven_Elevator 15.4 9.6 19.6  17.4 3 19.6
roof tower 22 -0.6 21.6 0
exit 22 -0.6 22.6
side
hop snowS 3.8 10.8 12.4  6.6 10 11.8  9.4 10 11.4  10.4 11.8 11.2
b 6.6 10
c 9.4 10
endside
dash
hop snowS 23.6 12.2 11.4
life 23.6 12.2
endside
fill
prop Tree_Big 22.00 6.00 16.00 0
prop Fir_Tier_Giant 22.00 6.00 19.40 0
prop Fir_Tier_Giant 22.00 6.00 19.40 1
prop Fir_Tier_Giant 22.00 6.00 24.40 2
prop Fir_Tier_Giant 22.00 6.00 29.90 1
prop Fir_Tier_Giant 22.00 6.00 29.90 3
prop Fir_Tier_Big 22.00 6.00 35.90 0
prop Fir_Tier_Big 22.00 6.00 35.90 1
prop Fir_Tier_Big 22.00 6.00 40.40 2
prop Fir_Tier_Small 22.00 6.00 44.40 1
prop Fir_Tier_Top 22.00 6.00 47.40 0
prop Fir_Light 24.84 6.00 14.20 0
prop Fir_Light 22.78 8.68 14.45 0
prop Fir_Light 20.30 8.15 14.76 0
prop Fir_Light 19.31 6.11 15.09 0
prop Fir_Light 20.09 4.19 15.44 0
prop Fir_Light 21.87 3.43 15.81 0
prop Fir_Light 23.59 4.05 16.18 0
prop Fir_Light 24.41 5.56 16.57 0
prop Fir_Light 24.08 7.16 16.96 0
prop Fir_Light 22.88 8.15 17.36 0
prop Fir_Light 21.41 8.18 17.77 0
prop Fir_Light 20.27 7.34 18.18 0
prop Fir_Light 19.07 6.09 18.60 0
prop Fir_Light 19.62 4.40 19.03 0
prop Fir_Light 21.00 3.39 19.46 0
prop Fir_Light 22.64 3.35 19.89 0
prop Fir_Light 23.96 4.21 20.33 0
prop Fir_Light 24.55 5.61 20.77 0
prop Fir_Light 24.28 7.04 21.22 0
prop Fir_Light 23.31 8.05 21.67 0
prop Fir_Light 22.00 8.36 22.12 0
prop Fir_Light 20.78 7.93 22.58 0
prop Fir_Light 20.01 6.96 23.04 0
prop Fir_Light 19.87 5.78 23.50 0
prop Fir_Light 19.65 4.21 23.97 0
prop Fir_Light 20.94 3.32 24.44 0
prop Fir_Light 22.45 3.23 24.91 0
prop Fir_Light 23.75 3.91 25.38 0
prop Fir_Light 24.49 5.11 25.86 0
prop Fir_Light 24.53 6.47 26.34 0
prop Fir_Light 23.90 7.62 26.82 0
prop Fir_Light 22.82 8.27 27.31 0
prop Fir_Light 21.60 8.30 27.80 0
prop Fir_Light 20.58 7.75 28.29 0
prop Fir_Light 19.98 6.80 28.78 0
prop Fir_Light 19.93 5.73 29.27 0
prop Fir_Light 20.38 4.81 29.77 0
prop Fir_Light 21.19 4.25 30.27 0
prop Fir_Light 22.12 4.15 30.77 0
prop Fir_Light 22.94 4.50 31.27 0
prop Fir_Light 23.47 5.17 31.78 0
prop Fir_Light 23.60 5.96 32.28 0
prop Fir_Light 23.38 6.69 32.79 0
prop Fir_Light 22.85 7.19 33.30 0
prop Fir_Light 22.19 7.37 33.81 0
prop Fir_Light 21.56 7.22 34.32 0
prop Fir_Light 21.11 6.82 34.84 0
prop Fir_Light 20.91 6.30 35.36 0
prop Fir_Light 20.98 5.79 35.88 0
prop Fir_Light 21.26 5.40 36.40 0
prop Fir_Light 21.65 5.20 36.92 0
prop Fir_Light 22.08 4.48 37.44 0
prop Fir_Light 22.71 4.75 37.96 0
prop Fir_Light 23.12 5.25 38.49 0
prop Fir_Light 23.25 5.85 39.02 0
prop Fir_Light 23.11 6.40 39.55 0
prop Fir_Light 22.76 6.79 40.08 0
prop Fir_Light 22.30 6.96 40.61 0
prop Fir_Light 21.86 6.91 41.14 0
prop Fir_Light 21.53 6.68 41.68 0
prop Fir_Light 21.35 6.36 42.22 0
prop Fir_Light 21.03 6.06 42.75 0
prop Fir_Light 21.18 5.66 43.29 0
prop Fir_Light 21.47 5.40 43.83 0
prop Fir_Light 21.81 5.31 44.37 0
prop Fir_Light 22.11 5.38 44.92 0
prop Fir_Light 22.31 5.56 45.46 0
prop Fir_Light 22.67 5.62 46.01 0
prop Fir_Light 22.68 5.96 46.55 0
prop Fir_Light 22.55 6.22 47.10 0
prop Fir_Light 22.35 6.37 47.65 0
prop Fir_Light 22.13 6.40 48.20 0
prop Fir_Bauble_Red 24.78 6.00 14.73 0
prop Fir_Bauble_Gold 19.99 7.84 15.08 0
prop Fir_Bauble_Blue 22.23 3.35 15.48 0
prop Fir_Bauble_Red 23.58 8.05 15.92 0
prop Fir_Bauble_Gold 19.52 5.56 16.38 0
prop Fir_Bauble_Blue 24.05 4.69 16.87 0
prop Fir_Bauble_Red 21.39 8.27 17.37 0
prop Fir_Bauble_Gold 20.95 3.99 17.89 0
prop Fir_Bauble_Blue 24.82 7.02 18.42 0
prop Fir_Bauble_Red 19.31 7.11 18.97 0
prop Fir_Bauble_Gold 23.19 3.45 19.53 0
prop Fir_Bauble_Blue 22.82 8.60 20.09 0
prop Fir_Bauble_Red 19.72 4.69 20.67 0
prop Fir_Bauble_Gold 24.47 5.45 21.26 0
prop Fir_Bauble_Blue 20.60 8.00 21.86 0
)PLAN",
R"PLAN(
prop Fir_Bauble_Red 21.69 3.68 22.46 0
prop Fir_Bauble_Gold 23.72 7.44 23.07 0
prop Fir_Bauble_Blue 19.86 6.09 23.69 0
prop Fir_Bauble_Red 24.07 3.93 24.32 0
prop Fir_Bauble_Gold 21.88 8.83 24.95 0
prop Fir_Bauble_Blue 20.25 3.91 25.59 0
prop Fir_Bauble_Red 24.60 6.34 26.24 0
prop Fir_Bauble_Gold 19.94 7.44 26.89 0
prop Fir_Bauble_Blue 22.52 3.65 27.55 0
prop Fir_Bauble_Red 23.15 7.99 28.22 0
prop Fir_Bauble_Gold 19.91 5.34 28.89 0
prop Fir_Bauble_Blue 23.88 5.12 29.56 0
prop Fir_Bauble_Red 21.25 7.82 30.24 0
prop Fir_Bauble_Gold 21.36 4.26 30.93 0
prop Fir_Bauble_Blue 23.55 6.81 31.62 0
prop Fir_Bauble_Red 20.42 6.42 32.31 0
prop Fir_Bauble_Gold 22.83 4.70 33.01 0
prop Fir_Bauble_Blue 22.25 7.41 33.71 0
prop Fir_Bauble_Red 20.96 5.20 34.42 0
prop Fir_Bauble_Gold 23.19 5.90 35.13 0
prop Fir_Bauble_Blue 21.27 6.80 35.85 0
prop Fir_Bauble_Red 22.00 5.04 36.57 0
prop Fir_Bauble_Gold 23.07 7.16 37.29 0
prop Fir_Bauble_Blue 20.55 5.87 38.02 0
prop Fir_Bauble_Red 23.06 5.18 38.75 0
prop Fir_Bauble_Gold 21.79 7.20 39.49 0
prop Fir_Bauble_Blue 21.41 5.07 40.23 0
prop Fir_Star 22.00 6.00 52.40 1
prop Hill_01_Large 58.68 2.82 14.06 1
prop Hill_01_Large 55.78 13.60 8.10 3
prop Hill_01_Large 54.94 20.29 12.14 3
prop Hill_01_Large 48.18 26.74 15.62 0
prop Hill_01_Large 41.27 32.93 13.45 2
prop Hill_01_Large 36.82 36.16 8.27 1
prop Hill_01_Large 27.34 37.42 8.78 1
prop Hill_01_Large 15.46 41.27 10.13 2
prop Hill_01_Large 6.43 38.66 9.23 1
prop Hill_01_Large 0.46 37.08 14.27 3
prop Hill_01_Large -9.86 32.88 12.26 1
prop Hill_01_Large -12.71 27.29 12.34 1
prop Hill_01_Large -20.80 19.86 11.75 2
prop Hill_01_Large -21.45 13.06 11.48 1
prop Hill_01_Large -22.05 2.30 13.62 3
prop Hill_01_Large -24.08 -3.45 15.91 3
prop Hill_01_Large -19.44 -12.87 11.28 3
prop Hill_01_Large -13.38 -19.20 9.17 0
prop Hill_01_Large -7.82 -23.49 10.10 0
prop Hill_01_Large 0.15 -29.20 15.24 2
prop Hill_01_Large 7.49 -30.60 14.97 0
prop Hill_01_Large 16.55 -31.86 8.54 1
prop Hill_01_Large 27.70 -32.15 9.70 3
prop Hill_01_Large 33.79 -27.77 8.66 1
prop Hill_01_Large 44.25 -23.56 8.40 2
prop Hill_01_Large 48.58 -16.82 9.13 0
prop Hill_01_Large 54.22 -11.30 10.45 3
prop Hill_01_Large 56.45 -4.51 13.28 1
prop Hill_01_Small 49.73 3.28 6.79 2
prop Hill_01_Small 51.13 12.02 9.72 1
prop Hill_01_Small 47.38 20.34 9.63 1
prop Hill_01_Small 35.05 28.43 8.26 3
prop Hill_01_Small 27.66 32.50 11.23 0
prop Hill_01_Small 14.79 32.82 10.95 0
prop Hill_01_Small 8.06 33.52 10.49 1
prop Hill_01_Small -4.03 26.56 8.84 2
prop Hill_01_Small -10.93 20.17 9.41 1
prop Hill_01_Small -14.06 14.25 11.72 3
prop Hill_01_Small -15.30 4.78 11.55 2
prop Hill_01_Small -14.38 -7.19 6.20 1
prop Hill_01_Small -11.99 -14.50 7.81 0
prop Hill_01_Small -2.29 -19.60 10.22 1
prop Hill_01_Small 5.17 -24.81 9.12 1
prop Hill_01_Small 17.09 -26.75 6.94 3
prop Hill_01_Small 26.85 -24.08 9.48 3
prop Hill_01_Small 38.42 -18.74 8.90 0
prop Hill_01_Small 44.56 -15.59 10.60 1
prop Hill_01_Small 50.85 -3.72 8.10 0
prop DECO_Fir_Tree_Giant 46.87 4.19 14.65 1
prop DECO_Fir_Tree_Giant 43.85 8.25 13.10 2
prop DECO_Fir_Tree_Giant 47.18 12.24 13.34 2
prop DECO_Fir_Tree_Giant 43.38 14.97 14.34 1
prop DECO_Fir_Tree_Giant 40.35 22.83 11.69 0
prop DECO_Fir_Tree_Giant 36.09 24.12 14.68 3
prop DECO_Fir_Tree_Giant 33.43 26.48 11.86 2
prop DECO_Fir_Tree_Giant 29.96 27.61 11.22 1
prop DECO_Fir_Tree_Giant 25.11 31.14 14.22 0
prop DECO_Fir_Tree_Giant 22.08 30.28 15.78 1
prop DECO_Fir_Tree_Giant 17.04 28.79 11.76 1
prop DECO_Fir_Tree_Giant 12.40 28.52 14.61 1
prop DECO_Fir_Tree_Giant 8.99 28.58 13.62 2
prop DECO_Fir_Tree_Giant 4.98 27.48 12.45 1
prop DECO_Fir_Tree_Giant -0.75 24.28 11.50 3
prop DECO_Fir_Tree_Giant -1.06 22.62 11.49 1
prop DECO_Fir_Tree_Giant -7.57 21.47 14.07 3
prop DECO_Fir_Tree_Giant -9.06 16.36 15.52 2
prop DECO_Fir_Tree_Giant -9.34 14.03 15.41 2
prop DECO_Fir_Tree_Giant -13.35 11.73 12.96 1
prop DECO_Fir_Tree_Giant -14.56 7.12 11.47 3
prop DECO_Fir_Tree_Giant -13.47 4.85 13.88 3
prop DECO_Fir_Tree_Giant -8.98 0.25 14.35 2
prop DECO_Fir_Tree_Giant -8.76 -4.68 13.89 2
prop DECO_Fir_Tree_Giant -8.92 -6.19 14.77 2
prop DECO_Fir_Tree_Giant -9.47 -9.29 15.89 1
prop DECO_Fir_Tree_Giant -5.83 -14.45 15.89 3
prop DECO_Fir_Tree_Giant -3.53 -14.00 12.29 0
prop DECO_Fir_Tree_Giant 1.31 -16.40 11.58 2
prop DECO_Fir_Tree_Giant 4.36 -21.66 14.16 1
prop DECO_Fir_Tree_Giant 9.26 -19.67 11.86 2
prop DECO_Fir_Tree_Giant 13.03 -19.69 15.41 1
prop DECO_Fir_Tree_Giant 17.34 -21.22 13.57 3
prop DECO_Fir_Tree_Giant 20.56 -20.46 13.42 2
prop DECO_Fir_Tree_Giant 25.02 -22.92 15.39 3
prop DECO_Fir_Tree_Giant 28.67 -21.64 11.69 1
prop DECO_Fir_Tree_Giant 44.39 -7.64 15.37 1
prop DECO_Fir_Tree_Giant 47.29 -2.84 11.23 0
prop DECO_Fir_Tree_Giant 47.64 0.16 11.80 0
prop DECO_Fir_Tree_Big 43.88 3.58 10.62 0
prop DECO_Fir_Tree_Big 38.47 6.89 11.94 0
prop DECO_Fir_Tree_Big 38.25 12.72 12.89 3
prop DECO_Fir_Tree_Big 38.47 15.37 11.47 0
prop DECO_Fir_Tree_Big 27.60 25.54 11.05 2
prop DECO_Fir_Tree_Big 25.64 26.35 13.78 3
prop DECO_Fir_Tree_Big 21.04 27.39 10.10 2
prop DECO_Fir_Tree_Big 17.90 27.78 12.89 1
prop DECO_Fir_Tree_Big 12.22 24.23 13.19 0
prop DECO_Fir_Tree_Big 8.80 24.62 10.36 2
prop DECO_Fir_Tree_Big 4.20 21.50 10.45 0
prop DECO_Fir_Tree_Big 2.96 20.37 13.05 0
prop DECO_Fir_Tree_Big -3.11 20.02 10.43 1
prop DECO_Fir_Tree_Big -8.17 10.74 12.14 0
prop DECO_Fir_Tree_Big -6.88 7.21 10.78 2
prop DECO_Fir_Tree_Big -6.28 4.24 12.66 3
prop DECO_Fir_Tree_Big -6.26 -0.05 13.88 3
prop DECO_Fir_Tree_Big -3.69 -5.16 11.87 1
prop DECO_Fir_Tree_Big -2.69 -7.01 10.48 2
prop DECO_Fir_Tree_Big -4.05 -10.77 11.77 1
prop DECO_Fir_Tree_Big 0.31 -13.15 10.36 2
prop DECO_Fir_Tree_Big 4.05 -15.16 11.74 1
prop DECO_Fir_Tree_Big 8.52 -16.82 13.58 2
prop DECO_Fir_Tree_Big 11.53 -19.85 12.08 1
prop DECO_Fir_Tree_Big 15.93 -17.58 10.16 0
prop DECO_Fir_Tree_Big 20.43 -16.99 12.44 1
prop DECO_Fir_Tree_Big 23.85 -15.66 12.58 2
prop DECO_Fir_Tree_Big 41.04 -3.46 11.07 0
prop DECO_Fir_Tree_Big 41.00 0.10 10.95 2
prop House_Deco_01 12.50 -3.00 6.20 0
prop House_Deco_02 10.40 0.80 6.20 1
prop House_Deco_04 11.50 5.60 7.40 2
prop House_Deco_03 13.00 -7.00 6.20 1
prop House_Deco_02 26.60 -5.40 6.20 0
prop House_Deco_03 28.60 -2.80 6.20 3
prop House_Deco_02 29.60 8.60 6.20 2
prop House_Deco_03 13.60 1.80 6.20 1
prop House_Deco_03 7.00 3.00 6.20 0
prop House_Deco_01 9.00 -1.60 6.20 1
prop Smoke 12.50 -3.00 12.00 2
prop Smoke 11.50 5.60 12.00 2
prop Smoke 28.60 -2.80 12.00 0
prop Smoke 7.00 3.00 12.00 3
prop Candy_Cane_Tall 16.20 0.40 7.20 0
prop Candy_Cane_Tall 28.60 0.60 7.20 2
prop Candy_Cane_Tall 28.60 11.40 7.20 2
prop DECO_Fir_Tree 12.73 8.59 8.21 0
prop DECO_Fir_Tree 6.43 -5.08 12.36 0
prop DECO_Fir_Tree 5.36 -7.03 12.82 3
prop DECO_Fir_Tree 3.54 -5.69 12.84 3
prop DECO_Fir_Tree 21.15 -7.05 7.06 3
prop DECO_Fir_Tree 24.51 -1.71 17.71 3
prop DECO_Fir_Tree 22.83 -5.60 5.75 1
prop DECO_Fir_Tree 5.34 -1.12 12.32 1
prop DECO_Fir_Tree 28.02 10.99 7.72 1
prop DECO_Fir_Tree 10.33 -6.93 5.12 1
prop DECO_Fir_Tree 14.31 11.10 3.86 0
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 14.06 4.95 3.28 0
prop DECO_Fir_Tree 21.74 -3.21 18.37 3
prop DECO_Fir_Tree 25.36 -7.83 5.76 3
prop DECO_Fir_Tree 9.28 7.11 7.64 3
prop DECO_Fir_Tree 9.75 -4.63 5.73 0
prop DECO_Fir_Tree 3.52 8.17 9.25 1
woods 5 0 0 0
)PLAN",
