// The Advent calendar, Christmas Day: one idea behind each door. Every level can be walked to its exit, and all its presents found, with the
// original run and double jump. Made with a drawing program: the numbers are cells of 3 m.
// Door 25
R"PLAN(
level 604 like 501 time 1500 face 0 name Christmas Day
open
lamps 0.05
fences 0.3
base snow
look clearing
floor -3 -3 8 5 14 d9
a -2 1  3 1
b -2 -2  3 -2
prop Sleigh -1.6 -.6 14 3
prop Fir_Tier_Big -5.40 1.00 13.40 0
prop Fir_Tier_Small -5.40 1.00 16.40 1
prop Fir_Tier_Top -5.40 1.00 18.60 2
prop Fir_Light -4.08 1.00 11.60 0
prop Fir_Light -5.90 2.14 12.06 0
prop Fir_Light -6.46 0.51 12.51 0
prop Fir_Light -5.04 -0.04 12.97 0
prop Fir_Light -4.39 1.17 13.43 0
prop Fir_Light -5.34 1.95 13.89 0
prop Fir_Light -6.38 1.33 14.34 0
prop Fir_Light -5.96 0.22 14.80 0
prop Fir_Light -4.88 0.28 15.26 0
prop Fir_Light -4.62 1.22 15.71 0
prop Fir_Light -5.33 1.73 16.17 0
prop Fir_Light -5.99 1.30 16.63 0
prop Fir_Light -6.00 0.50 17.09 0
prop Fir_Light -5.21 0.32 17.54 0
prop Fir_Light -4.77 0.90 18.00 0
prop Fir_Light -5.09 1.46 18.46 0
prop Fir_Light -5.64 1.42 18.91 0
prop Fir_Light -5.81 0.98 19.37 0
prop Fir_Light -5.54 0.69 19.83 0
prop Fir_Light -5.24 0.80 20.29 0
prop Fir_Light -5.22 1.03 20.74 0
prop Fir_Light -5.36 1.11 21.20 0
prop Fir_Bauble_Red -4.15 1.00 12.19 0
prop Fir_Bauble_Gold -6.26 1.78 12.76 0
prop Fir_Bauble_Blue -5.31 -0.06 13.33 0
prop Fir_Bauble_Red -4.81 1.77 13.90 0
prop Fir_Bauble_Gold -6.42 0.82 14.47 0
prop Fir_Bauble_Blue -4.60 0.49 15.04 0
prop Fir_Bauble_Red -5.62 1.82 15.61 0
prop Fir_Bauble_Gold -5.75 0.33 16.19 0
prop Fir_Bauble_Blue -4.77 1.23 16.76 0
prop Fir_Bauble_Red -6.11 1.29 17.33 0
prop Fir_Bauble_Gold -5.11 0.39 17.90 0
prop Fir_Bauble_Blue -5.22 1.56 18.47 0
prop Fir_Bauble_Red -5.83 0.75 19.04 0
prop Fir_Bauble_Gold -5.01 0.91 19.61 0
prop Fir_Star -5.4 1 23.60 2
prop Fir_Tier_Big 6.60 1.00 13.40 0
prop Fir_Tier_Small 6.60 1.00 16.40 1
prop Fir_Tier_Top 6.60 1.00 18.60 2
prop Fir_Light 7.92 1.00 11.60 0
prop Fir_Light 6.10 2.14 12.06 0
prop Fir_Light 5.54 0.51 12.51 0
prop Fir_Light 6.96 -0.04 12.97 0
prop Fir_Light 7.61 1.17 13.43 0
prop Fir_Light 6.66 1.95 13.89 0
prop Fir_Light 5.62 1.33 14.34 0
prop Fir_Light 6.04 0.22 14.80 0
prop Fir_Light 7.12 0.28 15.26 0
prop Fir_Light 7.38 1.22 15.71 0
prop Fir_Light 6.67 1.73 16.17 0
prop Fir_Light 6.01 1.30 16.63 0
prop Fir_Light 6.00 0.50 17.09 0
prop Fir_Light 6.79 0.32 17.54 0
prop Fir_Light 7.23 0.90 18.00 0
prop Fir_Light 6.91 1.46 18.46 0
prop Fir_Light 6.36 1.42 18.91 0
prop Fir_Light 6.19 0.98 19.37 0
prop Fir_Light 6.46 0.69 19.83 0
prop Fir_Light 6.76 0.80 20.29 0
prop Fir_Light 6.78 1.03 20.74 0
prop Fir_Light 6.64 1.11 21.20 0
prop Fir_Bauble_Red 7.85 1.00 12.19 0
prop Fir_Bauble_Gold 5.74 1.78 12.76 0
prop Fir_Bauble_Blue 6.69 -0.06 13.33 0
prop Fir_Bauble_Red 7.19 1.77 13.90 0
prop Fir_Bauble_Gold 5.58 0.82 14.47 0
prop Fir_Bauble_Blue 7.40 0.49 15.04 0
prop Fir_Bauble_Red 6.38 1.82 15.61 0
prop Fir_Bauble_Gold 6.25 0.33 16.19 0
prop Fir_Bauble_Blue 7.23 1.23 16.76 0
prop Fir_Bauble_Red 5.89 1.29 17.33 0
prop Fir_Bauble_Gold 6.89 0.39 17.90 0
prop Fir_Bauble_Blue 6.78 1.56 18.47 0
prop Fir_Bauble_Red 6.17 0.75 19.04 0
prop Fir_Bauble_Gold 6.99 0.91 19.61 0
prop Fir_Star 6.6 1 23.60 2
look yard
base stone
floor 0 2 2 11 14 d9
row a .5 3 14  .5 11 14 5
b 0 7  1 9
sign n 1 3 14
prop Candle_Tall -1.05 3.00 11.00 0
prop Candle_Tall 2.05 3.00 11.00 0
prop Candle_Tall -1.05 5.00 11.00 0
prop Candle_Tall 2.05 5.00 11.00 0
prop Candle_Tall -1.05 7.00 11.00 0
prop Candle_Tall 2.05 7.00 11.00 0
prop Candle_Tall -1.05 9.00 11.00 0
prop Candle_Tall 2.05 9.00 11.00 0
prop Candle_Tall -1.05 11.00 11.00 0
prop Candle_Tall 2.05 11.00 11.00 0
floor 0 13 2 2 13.2 d9
garland 13.4 .5 15.5 .5 19.7
row a .5 16.4 13.4  .5 19.8 13.4 4
prop Bauble_Deco_Red -2.40 16.60 15.00 0
prop Bauble_Deco_Gold 3.40 17.40 16.00 0
prop Bauble_Deco_Blue -2.80 19.60 17.00 0
prop Bauble_Deco_Red 3.80 20.40 14.60 0
prop Bauble_Deco_Gold -4.40 18.00 13.00 0
prop Bauble_Deco_Blue 5.40 18.60 18.00 0
look clearing
base snow
floor -4 21 10 1 13.2 d9
floor -4 22 10 1 13.2 d9
floor -4 23 2 1 13.2 d9
floor 4 23 2 1 13.2 d9
floor -4 24 2 1 13.2 d9
floor 4 24 2 1 13.2 d9
floor -4 25 2 1 13.2 d9
floor 4 25 2 1 13.2 d9
floor -4 26 2 1 13.2 d9
floor 4 26 2 1 13.2 d9
floor -4 27 2 1 13.2 d9
floor 4 27 2 1 13.2 d9
floor -4 28 10 1 13.2 d9
floor -4 29 10 1 13.2 d9
floor -2 23 6 5 13 d7 ice
save .5 21.6
a -3 22  4 22  -3 28  4 28  -1 25  2 25
b -4 25  5 29
c 1 26
line Guest_Penguin -1.4 24 13.02  2.6 24 13.02
line Guest_Penguin 2.8 26.6 13.02  -1 26.6 13.02
sign e 4.6 23 13.2
prop Guest_Snowman -3.40 29.40 13.20 2
prop Fir_Tier_Big 1.00 31.60 12.74 0
prop Fir_Tier_Small 1.00 31.60 16.04 1
prop Fir_Tier_Top 1.00 31.60 18.46 2
prop Fir_Light 2.38 31.60 10.60 0
prop Fir_Light 0.48 32.79 11.10 0
prop Fir_Light -0.10 31.09 11.61 0
prop Fir_Light 1.37 30.53 12.11 0
prop Fir_Light 2.04 31.77 12.61 0
prop Fir_Light 1.06 32.57 13.11 0
prop Fir_Light 0.16 31.88 13.62 0
prop Fir_Light 0.41 30.78 14.12 0
prop Fir_Light 1.54 30.85 14.62 0
prop Fir_Light 1.82 31.83 15.13 0
prop Fir_Light 1.07 32.36 15.63 0
prop Fir_Light 0.39 31.91 16.13 0
prop Fir_Light 0.54 31.22 16.63 0
prop Fir_Light 1.20 30.88 17.14 0
prop Fir_Light 1.66 31.50 17.64 0
prop Fir_Light 1.33 32.09 18.14 0
prop Fir_Light 0.75 32.04 18.65 0
prop Fir_Light 0.58 31.57 19.15 0
prop Fir_Light 0.86 31.29 19.65 0
prop Fir_Light 1.16 31.40 20.15 0
prop Fir_Light 1.18 31.63 20.66 0
prop Fir_Light 1.03 31.70 21.16 0
prop Fir_Bauble_Red 2.30 31.60 11.21 0
prop Fir_Bauble_Gold 0.11 32.41 11.84 0
prop Fir_Bauble_Blue 1.10 30.51 12.47 0
prop Fir_Bauble_Red 1.61 32.39 13.10 0
prop Fir_Bauble_Gold 0.12 31.44 13.73 0
prop Fir_Bauble_Blue 1.84 31.06 14.36 0
prop Fir_Bauble_Red 0.77 32.47 14.99 0
prop Fir_Bauble_Gold 0.63 30.90 15.61 0
prop Fir_Bauble_Blue 1.65 31.84 16.24 0
prop Fir_Bauble_Red 0.45 31.83 16.87 0
prop Fir_Bauble_Gold 1.30 30.95 17.50 0
prop Fir_Bauble_Blue 1.19 32.19 18.13 0
prop Fir_Bauble_Red 0.55 31.34 18.76 0
prop Fir_Bauble_Gold 1.40 31.51 19.39 0
prop Fir_Star 1 31.6 23.46 2
look bare
on Toadstool 7.2 25 14
on Toadstool_Tall 9 24.4 15.2
on Toadstool 10.8 25 16.2
row a 7.2 25 14.2  7.2 25 14.8 1
row a 9 24.4 15.4  9 24.4 16 1
row a 10.8 25 16.4  10.8 25 17 1
prop Candy_Cane_Tall 7.60 22.60 11.00 0
prop Candy_Cane_Tall 9.40 27.00 12.00 1
prop Candy_Cane_Tall 11.80 22.60 13.00 2
prop Candy_Cane_Tall 12.00 27.40 13.00 3
prop Toadstool_High 8.20 26.80 16.50 0
prop Toadstool_High 10.40 22.40 16.50 0
look yard
base stone
floor 13 23 10 4 16.6 d10
save 13.6 24.6
a 14 23  16 26  18 23  20 26  22 24
b 15 26  19 23  13 26
c 21 26
line Guest_Hedgehog 15 24.4 16.6  19 24.4 16.6
sign n 21.4 25.4 16.6
sign n 18.7 26 16.6
prop Guest_Troll 17.00 26.20 16.60 2
prop Guest_Raven 22.20 23.20 16.60 0
prop Garland_Bow 16.50 22.40 20.60 0
prop Garland_Bow 19.50 22.40 20.60 0
look bare
on Toy_Block_A 20.6 28.2 17.6
on Toy_Block_B 21.8 29.6 18.8
on Toy_Block_C 20.6 31 20
row a 20.6 28.2 17.8  20.6 28.2 18.2 1
row a 21.8 29.6 19  21.8 29.6 19.4 1
row a 20.6 31 20.2  20.6 31 20.6 1
look clearing
base snow
floor 13 33 15 9 20.6 d12
floor 14 42 13 4 20.6 d12
save 20.5 33.6
a 15 34  17 36  24 36  26 34  26 38  14 38
)PLAN",
R"PLAN(
b 14 33  27 33  27 40  13 40
c 15 41  26 41
look yard
base stone
row a 20.5 35 20.6  20.5 39 20.6 4
prop Ice_Arch 20.50 32.60 20.60 0
prop Santa_House 20.50 42.60 20.62 0
look bare
on Toy_Block_A 26 37.4 23.46
on Gift_Santa 24.9 39.9 26.46
on Wreath 24.3 42.9 28.8
row a 26 37.4 23.7  26 37.4 24.2 1
row a 24.9 39.9 26.7  24.9 39.9 27.3 1
row a 24.3 42.9 29  24.3 42.9 29.6 1
exit 21.6 43.15 31.2
prop Fir_Tier_Big 16.40 40.40 20.30 0
prop Fir_Tier_Small 16.40 40.40 23.30 1
prop Fir_Tier_Top 16.40 40.40 25.50 2
prop Fir_Light 17.72 40.40 18.50 0
prop Fir_Light 15.90 41.54 18.96 0
prop Fir_Light 15.34 39.91 19.41 0
prop Fir_Light 16.76 39.36 19.87 0
prop Fir_Light 17.41 40.57 20.33 0
prop Fir_Light 16.46 41.35 20.79 0
prop Fir_Light 15.42 40.73 21.24 0
prop Fir_Light 15.84 39.62 21.70 0
prop Fir_Light 16.92 39.68 22.16 0
prop Fir_Light 17.18 40.62 22.61 0
prop Fir_Light 16.47 41.13 23.07 0
prop Fir_Light 15.81 40.70 23.53 0
prop Fir_Light 15.80 39.90 23.99 0
prop Fir_Light 16.59 39.72 24.44 0
prop Fir_Light 17.03 40.30 24.90 0
prop Fir_Light 16.71 40.86 25.36 0
prop Fir_Light 16.16 40.82 25.81 0
prop Fir_Light 15.99 40.38 26.27 0
prop Fir_Light 16.26 40.09 26.73 0
prop Fir_Light 16.56 40.20 27.19 0
prop Fir_Light 16.58 40.43 27.64 0
prop Fir_Light 16.44 40.51 28.10 0
prop Fir_Bauble_Red 17.65 40.40 19.09 0
prop Fir_Bauble_Gold 15.54 41.18 19.66 0
prop Fir_Bauble_Blue 16.49 39.34 20.23 0
prop Fir_Bauble_Red 16.99 41.17 20.80 0
prop Fir_Bauble_Gold 15.38 40.22 21.37 0
prop Fir_Bauble_Blue 17.20 39.89 21.94 0
prop Fir_Bauble_Red 16.18 41.22 22.51 0
prop Fir_Bauble_Gold 16.05 39.73 23.09 0
prop Fir_Bauble_Blue 17.03 40.63 23.66 0
prop Fir_Bauble_Red 15.69 40.69 24.23 0
prop Fir_Bauble_Gold 16.69 39.79 24.80 0
prop Fir_Bauble_Blue 16.58 40.96 25.37 0
prop Fir_Bauble_Red 15.97 40.15 25.94 0
prop Fir_Bauble_Gold 16.79 40.31 26.51 0
prop Fir_Star 16.4 40.4 30.50 2
prop Guest_Troll_Big 14.40 42.00 20.60 0
prop Guest_Troll 18.30 40.60 20.60 3
prop Guest_Yeti 22.60 40.80 20.60 1
prop Guest_Yeti_Little 23.00 39.40 20.60 1
prop Guest_Snowman_Hop 26.80 41.40 20.60 1
prop Guest_Snowman 14.40 39.20 20.60 3
prop Guest_Penguin 18.00 38.60 20.60 3
prop Guest_Penguin 18.60 37.60 20.60 3
prop Guest_Hedgehog 23.00 38.00 20.60 1
prop Guest_Troll 26.60 35.00 20.60 1
prop Guest_Yeti_Little 14.80 36.40 20.60 3
prop Guest_Snowman_Hop 16.00 37.40 20.60 3
prop Guest_Raven 22.90 42.00 20.60 0
prop Gift_Deco_Blue 26.60 43.40 24.46 1
prop Gift_Deco_Red 17.00 42.70 24.46 1
prop Candle 18.60 34.40 20.60 0
prop Candle 18.60 36.40 20.60 0
prop Candle 22.40 34.40 20.60 0
prop Candle 22.40 36.40 20.60 0
fill
prop House_Deco_04 28.24 19.42 10.98 0
prop House_Deco_05 28.59 28.12 15.60 3
prop House_Deco_02 10.31 29.74 12.00 2
prop House_Deco_04 23.26 17.57 11.85 2
prop House_Deco_01 12.55 18.57 12.00 3
prop House_Deco_02 8.97 18.75 7.75 3
prop House_Deco_05 28.68 23.15 11.19 3
prop House_Deco_04 19.88 18.71 10.64 3
prop House_Deco_05 31.10 31.54 15.60 1
prop House_Deco_02 8.38 27.41 9.49 2
prop House_Deco_02 16.77 20.06 12.20 2
prop House_Deco_02 17.45 16.19 10.74 0
prop House_Deco_05 25.03 30.33 15.60 0
prop House_Deco_01 24.71 24.97 13.42 2
prop House_Deco_05 17.18 28.65 10.72 1
prop House_Deco_01 10.76 21.45 12.00 2
prop House_Deco_03 13.97 30.30 12.00 1
prop House_Deco_05 26.39 16.55 13.44 0
prop House_Deco_02 25.41 21.77 11.20 2
prop House_Deco_03 31.40 26.92 15.60 0
prop House_Deco_02 8.08 31.76 7.37 1
prop Smoke 28.24 19.42 16.60 3
prop Smoke 23.26 17.57 16.60 2
prop Smoke 28.68 23.15 16.60 0
prop Smoke 8.38 27.41 14.00 3
prop Smoke 25.03 30.33 20.60 1
prop Smoke 10.76 21.45 16.60 2
prop Smoke 25.41 21.77 16.60 2
prop DECO_Fir_Tree 22.10 47.97 17.65 3
prop DECO_Fir_Tree -4.18 34.66 12.29 3
prop DECO_Fir_Tree 20.72 51.52 19.12 1
prop DECO_Fir_Tree_Big -8.83 -4.05 11.03 1
prop DECO_Fir_Tree 24.70 50.51 18.06 3
prop DECO_Fir_Tree_Big -1.35 -8.55 11.28 2
prop DECO_Fir_Tree 6.34 12.43 11.18 1
prop DECO_Fir_Tree 4.93 -9.32 12.04 2
prop DECO_Fir_Tree 11.17 48.95 19.86 1
prop DECO_Fir_Tree_Big 10.65 42.32 18.64 1
prop DECO_Fir_Tree 32.65 37.44 20.04 0
prop DECO_Fir_Tree -7.19 18.36 12.60 2
prop DECO_Fir_Tree -7.35 -5.38 13.32 1
prop DECO_Fir_Tree_Big -8.87 3.41 13.18 3
prop DECO_Fir_Tree -8.55 31.82 11.94 1
prop DECO_Fir_Tree -5.56 11.30 12.98 1
prop DECO_Fir_Tree 8.24 44.95 19.90 3
prop DECO_Fir_Tree_Big -3.04 16.95 12.13 0
prop DECO_Fir_Tree_Big 4.33 -6.32 12.11 1
prop DECO_Fir_Tree 6.20 18.46 10.25 1
prop DECO_Fir_Tree -3.42 31.47 10.87 2
prop DECO_Fir_Tree_Big -5.91 -8.26 12.50 1
prop DECO_Fir_Tree -8.06 24.56 12.17 0
prop DECO_Fir_Tree 27.20 49.85 19.42 3
prop DECO_Fir_Tree -2.65 12.06 12.44 0
prop DECO_Fir_Tree -5.38 -4.43 11.10 2
prop DECO_Fir_Tree_Big 8.32 3.99 11.82 3
prop DECO_Fir_Tree -5.54 31.14 12.18 3
prop DECO_Fir_Tree_Big 4.33 5.60 11.89 0
prop DECO_Fir_Tree -9.99 22.14 12.36 1
prop DECO_Fir_Tree_Big 10.03 -5.15 11.62 3
prop DECO_Fir_Tree_Big 20.83 16.28 14.29 2
prop DECO_Fir_Tree 5.33 31.58 11.83 0
prop DECO_Fir_Tree 4.11 17.60 11.28 1
prop DECO_Fir_Tree 6.04 10.18 11.36 3
prop DECO_Fir_Tree 13.11 49.23 18.66 1
prop DECO_Fir_Tree_Big 17.41 49.88 19.41 1
prop DECO_Fir_Tree -9.48 -0.31 13.23 1
prop DECO_Fir_Tree 15.86 51.84 17.64 2
prop DECO_Fir_Tree 6.20 -4.49 13.29 3
prop DECO_Fir_Tree 23.56 27.91 15.88 2
prop DECO_Fir_Tree 1.66 -7.94 13.08 1
prop DECO_Fir_Tree 32.19 34.89 18.57 0
prop DECO_Fir_Tree 31.68 40.59 18.26 1
prop DECO_Fir_Tree 21.70 20.34 15.64 0
prop DECO_Fir_Tree -6.97 8.11 11.64 1
prop DECO_Fir_Tree_Big 9.13 34.28 18.47 2
prop DECO_Fir_Tree 0.36 -9.54 13.32 0
prop DECO_Fir_Tree 3.95 9.43 12.00 0
prop DECO_Fir_Tree 32.97 44.25 19.31 0
prop DECO_Fir_Tree_Big -6.46 29.19 12.44 0
prop DECO_Fir_Tree_Big 5.69 15.32 12.01 2
prop DECO_Fir_Tree_Big 30.56 37.52 17.66 3
prop DECO_Fir_Tree_Big 22.85 51.82 19.48 1
prop DECO_Fir_Tree_Big 7.07 -7.70 12.01 2
prop DECO_Fir_Tree_Big 7.26 40.46 18.06 1
prop DECO_Fir_Tree 11.09 44.86 19.09 0
prop DECO_Fir_Tree 8.54 15.80 11.60 0
prop DECO_Fir_Tree 4.78 13.76 12.10 3
prop DECO_Fir_Tree 30.15 33.96 18.11 2
prop DECO_Fir_Tree_Big 1.65 35.63 11.55 3
prop DECO_Fir_Tree_Big 9.07 37.71 17.93 3
prop DECO_Fir_Tree_Big -2.77 -7.17 12.12 2
prop DECO_Fir_Tree_Big 28.98 48.33 19.93 1
prop DECO_Fir_Tree -5.81 13.37 12.70 1
prop DECO_Fir_Tree 15.10 47.43 19.43 3
prop DECO_Fir_Tree 6.36 7.88 11.49 3
prop DECO_Fir_Tree_Big -5.13 5.03 11.72 3
prop DECO_Fir_Tree 29.38 44.65 18.90 1
prop DECO_Fir_Tree_Big -0.69 -6.28 12.54 2
prop DECO_Fir_Tree 32.56 46.48 18.50 0
prop DECO_Fir_Tree -3.75 -5.43 11.49 3
prop DECO_Fir_Tree_Big -10.90 27.74 12.41 3
prop DECO_Fir_Tree -4.21 -8.97 13.24 1
prop DECO_Fir_Tree_Big 10.66 1.90 12.33 3
prop DECO_Fir_Tree 29.35 42.72 19.61 0
prop DECO_Fir_Tree_Big -8.47 29.95 11.68 0
prop DECO_Fir_Tree_Big -7.03 5.56 13.16 3
prop DECO_Fir_Tree 19.31 49.61 20.09 2
prop DECO_Fir_Tree 15.59 49.85 19.25 1
prop DECO_Fir_Tree 17.09 47.47 18.95 1
prop DECO_Fir_Tree 28.75 30.85 17.63 1
prop DECO_Fir_Tree -4.00 6.77 12.53 2
prop DECO_Fir_Tree_Big 9.30 49.10 19.09 3
)PLAN",
R"PLAN(
prop DECO_Fir_Tree 10.48 16.73 14.97 3
prop DECO_Fir_Tree 8.42 -3.80 12.49 2
prop DECO_Fir_Tree 33.66 41.77 19.27 2
prop DECO_Fir_Tree_Big -7.02 21.85 10.80 0
prop DECO_Fir_Tree -1.44 35.01 12.12 0
prop DECO_Fir_Tree 5.57 34.07 12.51 2
prop DECO_Fir_Tree_Big -7.04 16.56 11.33 3
prop DECO_Fir_Tree 7.50 22.18 12.11 0
prop DECO_Fir_Tree_Big -3.00 4.91 11.64 0
prop DECO_Fir_Tree 25.62 47.80 18.50 3
prop DECO_Fir_Tree -5.28 17.52 10.69 2
prop DECO_Fir_Tree 8.57 47.19 19.31 0
prop DECO_Fir_Tree -10.40 25.99 10.50 1
prop DECO_Fir_Tree -5.20 15.49 12.41 3
prop DECO_Fir_Tree 4.23 7.51 13.03 1
prop DECO_Fir_Tree 29.24 50.38 18.03 0
prop DECO_Fir_Tree 11.04 51.28 19.60 3
prop DECO_Fir_Tree 15.29 17.54 15.36 3
prop DECO_Fir_Tree 4.56 35.65 12.41 3
prop DECO_Fir_Tree_Big -8.34 -1.93 11.93 3
prop DECO_Fir_Tree -10.84 29.70 12.23 0
prop DECO_Fir_Tree_Big 30.23 46.59 18.59 2
prop DECO_Fir_Tree -7.66 34.03 10.96 1
prop DECO_Fir_Tree 33.25 32.72 18.98 1
prop DECO_Fir_Tree 3.60 15.20 12.09 0
prop DECO_Fir_Tree 6.08 38.39 18.74 2
prop DECO_Fir_Tree_Big 6.65 5.54 13.46 1
prop DECO_Fir_Tree 31.38 49.08 18.39 1
prop DECO_Fir_Tree -10.15 17.98 10.26 1
prop DECO_Fir_Tree 8.77 -6.66 13.42 0
prop DECO_Fir_Tree 32.44 29.25 18.10 3
prop DECO_Fir_Tree -8.92 16.24 11.69 3
prop DECO_Fir_Tree -3.44 8.81 11.51 1
prop DECO_Fir_Tree 12.35 46.83 17.60 2
prop DECO_Fir_Tree_Big 33.47 39.31 19.84 1
prop DECO_Fir_Tree -7.91 -7.91 11.13 0
prop DECO_Fir_Tree 9.26 -2.15 12.08 0
prop DECO_Fir_Tree -4.93 33.01 10.66 0
prop DECO_Fir_Tree -8.03 27.27 11.11 1
prop DECO_Fir_Tree 25.80 27.22 13.80 2
prop DECO_Fir_Tree_Big -2.99 15.00 12.40 2
prop DECO_Fir_Tree_Big 8.87 41.92 17.92 2
prop DECO_Fir_Tree_Big 27.56 51.78 18.57 0
prop DECO_Fir_Tree -6.15 -2.78 12.54 1
prop DECO_Fir_Tree 7.14 34.96 19.33 2
prop DECO_Fir_Tree 2.54 -6.09 12.08 3
prop DECO_Fir_Tree 6.86 42.47 19.81 1
prop DECO_Fir_Tree -9.46 1.61 11.58 0
prop DECO_Fir_Tree 7.82 13.53 11.87 0
prop DECO_Fir_Tree 27.64 25.61 14.98 0
prop DECO_Fir_Tree 29.38 39.54 18.36 3
prop DECO_Fir_Tree 12.94 51.68 19.73 2
prop DECO_Fir_Tree 27.59 46.97 18.69 3
prop DECO_Fir_Tree -8.29 20.43 12.56 3
prop DECO_Fir_Tree_Big -6.22 35.14 11.38 3
prop DECO_Fir_Tree -10.71 20.18 11.89 0
prop DECO_Fir_Tree_Big 10.34 -0.55 12.83 2
prop DECO_Fir_Tree_Big -6.41 25.88 12.36 2
prop DECO_Fir_Tree_Big 10.64 32.52 18.23 3
prop DECO_Fir_Tree 8.04 6.69 11.40 2
prop DECO_Fir_Tree 18.39 51.57 18.91 2
prop DECO_Fir_Tree 12.38 16.17 14.99 2
prop DECO_Fir_Tree 9.85 40.03 18.42 0
prop DECO_Fir_Tree 3.61 -7.98 11.52 0
prop DECO_Fir_Tree -10.84 24.12 10.49 0
prop DECO_Fir_Tree 7.79 11.21 11.38 2
prop DECO_Fir_Tree_Big 5.81 -8.06 10.51 3
prop DECO_Fir_Tree_Big -8.41 4.82 10.71 3
prop DECO_Fir_Tree_Big -9.56 30.12 11.20 1
prop DECO_Fir_Tree_Big 18.86 49.26 18.49 2
prop DECO_Fir_Tree_Big -9.50 0.92 12.73 0
prop DECO_Fir_Tree_Big -6.08 -5.14 12.13 3
prop DECO_Fir_Tree_Big 32.02 46.00 16.74 0
prop DECO_Fir_Tree_Big 13.04 50.51 17.94 1
prop DECO_Fir_Tree_Big 23.13 52.50 15.89 1
prop DECO_Fir_Tree_Big -6.85 34.56 11.26 3
prop DECO_Fir_Tree_Big -6.65 7.65 12.88 0
prop DECO_Fir_Tree_Big -10.47 22.95 10.37 0
prop DECO_Fir_Tree_Big 1.46 36.20 8.59 0
prop DECO_Fir_Tree_Big -0.53 -7.97 12.79 3
prop DECO_Fir_Tree_Big 10.35 1.47 11.89 3
prop DECO_Fir_Tree_Big 8.56 14.31 10.81 2
prop DECO_Fir_Tree_Big 4.94 5.79 12.69 1
prop DECO_Fir_Tree_Big 8.32 50.56 17.87 2
prop DECO_Fir_Tree_Big -5.48 4.57 9.55 2
prop DECO_Fir_Tree_Big 26.50 49.38 16.00 0
prop DECO_Fir_Tree_Giant -13.01 2.93 13.08 2
prop DECO_Fir_Tree_Giant -6.84 36.67 10.09 0
prop DECO_Fir_Tree_Giant -14.00 16.42 10.70 3
prop DECO_Fir_Tree_Giant -8.47 9.37 12.61 2
prop DECO_Fir_Tree_Giant -4.40 -13.12 10.92 3
prop DECO_Fir_Tree_Giant 35.48 48.35 17.39 0
prop DECO_Fir_Tree_Giant 14.06 -5.43 9.86 2
prop DECO_Fir_Tree_Giant 13.14 52.91 16.08 2
prop DECO_Fir_Tree_Giant 33.03 42.02 17.07 3
prop DECO_Fir_Tree_Giant 32.79 22.34 12.68 1
prop DECO_Fir_Tree_Giant 33.17 52.30 17.47 0
prop DECO_Fir_Tree_Giant 11.39 3.93 13.66 3
prop DECO_Fir_Tree_Giant -12.03 -5.04 10.60 2
prop DECO_Fir_Tree_Giant 9.27 48.23 17.06 3
prop DECO_Fir_Tree_Giant 5.61 -12.04 11.12 1
prop DECO_Fir_Tree_Giant 5.86 35.03 11.59 1
prop DECO_Fir_Tree_Giant 39.90 41.02 17.57 3
prop DECO_Fir_Tree_Giant 16.81 10.90 13.80 1
prop DECO_Fir_Tree_Giant -7.47 -9.34 9.18 2
prop DECO_Fir_Tree_Giant 0.34 39.82 12.98 1
prop DECO_Fir_Tree_Giant -12.95 36.82 12.29 0
prop DECO_Fir_Tree_Giant -0.61 -10.91 9.56 0
prop DECO_Fir_Tree_Giant 25.85 53.96 15.96 3
prop DECO_Fir_Tree_Giant 5.68 49.19 16.47 2
prop DECO_Fir_Tree_Giant 36.48 31.67 18.99 0
prop DECO_Fir_Tree_Giant 11.35 15.05 13.50 1
prop DECO_Fir_Tree_Giant 28.97 12.80 14.08 2
prop DECO_Fir_Tree_Giant -9.30 39.39 12.56 2
prop DECO_Fir_Tree_Giant 37.29 26.25 17.18 0
prop DECO_Fir_Tree_Giant 22.21 13.03 13.49 3
prop DECO_Fir_Tree_Giant 11.43 11.49 10.20 0
prop DECO_Fir_Tree_Giant 32.00 18.29 15.55 1
prop DECO_Fir_Tree_Giant 31.69 48.24 18.61 1
prop DECO_Fir_Tree_Giant 8.58 55.72 18.74 3
prop DECO_Fir_Tree_Giant 3.17 46.58 16.63 1
prop DECO_Fir_Tree_Giant 14.93 7.67 12.29 0
prop DECO_Fir_Tree_Giant -12.84 25.50 11.47 0
prop DECO_Fir_Tree_Giant -13.58 31.88 8.28 0
prop DECO_Fir_Tree_Giant 18.93 55.03 17.44 1
prop DECO_Fir_Tree_Giant -9.65 -2.36 13.88 3
prop DECO_Fir_Tree_Giant -2.63 37.47 12.76 3
prop DECO_Fir_Tree_Giant 11.92 -12.94 13.01 1
prop DECO_Fir_Tree_Giant 13.32 -9.44 12.64 3
prop DECO_Fir_Tree_Giant -10.07 32.71 12.40 2
prop DECO_Fir_Tree_Giant -9.63 6.06 12.36 1
prop DECO_Fir_Tree_Giant -7.51 13.06 10.48 3
prop Hill_01_Large 49.01 23.26 13.76 2
prop Hill_01_Large 49.41 29.67 12.82 1
prop Hill_01_Large 45.48 36.41 10.39 1
prop Hill_01_Large 41.90 44.25 12.47 2
prop Hill_01_Large 36.62 54.35 13.55 0
prop Hill_01_Large 36.34 56.73 9.51 1
prop Hill_01_Large 28.67 61.96 8.34 2
prop Hill_01_Large 21.99 63.49 8.86 3
prop Hill_01_Large 16.98 64.02 9.62 0
prop Hill_01_Large 10.86 64.45 11.43 0
prop Hill_01_Large 3.64 62.17 15.31 0
prop Hill_01_Large -3.32 59.35 12.38 3
prop Hill_01_Large -8.73 58.88 11.31 0
prop Hill_01_Large -13.15 51.65 13.49 1
prop Hill_01_Large -17.88 43.23 13.81 2
prop Hill_01_Large -20.90 38.82 8.13 3
prop Hill_01_Large -22.05 31.49 15.67 2
prop Hill_01_Large -20.33 20.78 14.32 0
prop Hill_01_Large -22.10 15.53 11.86 2
prop Hill_01_Large -17.71 6.87 12.28 2
prop Hill_01_Large -14.28 -4.25 9.62 0
prop Hill_01_Large -12.43 -8.03 15.86 3
prop Hill_01_Large -8.10 -12.38 14.66 1
prop Hill_01_Large -2.66 -14.77 9.05 2
prop Hill_01_Large 2.71 -18.35 14.88 1
prop Hill_01_Large 10.08 -23.05 11.63 0
prop Hill_01_Large 15.42 -23.86 15.45 3
prop Hill_01_Large 21.74 -18.97 11.85 2
prop Hill_01_Large 29.16 -17.36 15.12 3
prop Hill_01_Large 32.43 -14.51 11.14 1
prop Hill_01_Large 38.62 -9.00 8.27 2
prop Hill_01_Large 42.64 -0.91 14.14 1
prop Hill_01_Large 47.62 6.79 15.51 3
prop Hill_01_Large 48.81 13.23 9.43 3
prop Hill_01_Small 44.39 21.07 7.65 2
prop Hill_01_Small 44.07 29.94 10.76 2
prop Hill_01_Small 39.31 40.82 13.25 3
prop Hill_01_Small 33.81 48.81 9.03 3
)PLAN",
R"PLAN(
prop Hill_01_Small 27.85 56.05 12.05 1
prop Hill_01_Small 20.51 60.83 7.22 0
prop Hill_01_Small 10.41 59.03 8.56 1
prop Hill_01_Small 2.92 61.97 7.40 0
prop Hill_01_Small -6.44 54.70 8.43 1
prop Hill_01_Small -11.74 45.53 12.58 2
prop Hill_01_Small -14.53 36.04 8.75 2
prop Hill_01_Small -15.80 28.96 11.07 3
prop Hill_01_Small -17.81 16.33 7.67 0
prop Hill_01_Small -17.58 7.72 13.97 0
prop Hill_01_Small -12.72 -2.95 13.01 1
prop Hill_01_Small 2.21 -17.98 7.06 3
prop Hill_01_Small 11.90 -17.38 13.76 2
prop Hill_01_Small 18.42 -17.05 12.30 3
prop Hill_01_Small 28.05 -12.85 13.33 0
prop Hill_01_Small 34.47 -9.67 11.42 1
prop Hill_01_Small 41.45 2.77 12.04 3
prop Hill_01_Small 44.11 9.54 11.66 3
woods 41 0 0 0
)PLAN",
