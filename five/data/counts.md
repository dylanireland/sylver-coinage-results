# Counts for the P positions that contain 5

This file is the output of `python3 tables.py`. ../README.md explains the words and the grades.

## The certificate for {5,181,184}

13,853 positions, one per line, and 1,469,323 replies, one for every move x >= 2 from
every position.

| file | bytes | SHA-256 |
|---|---|---|
| certificate_5_181_184.txt.gz | 981,134 | 2e221731ba2b008431d8fc48f533d9c92f798589856885dc953abb31548cfa55 |
| the same file, unpacked | 4,964,855 | 0ddc48b7862e9823a9851a234ab09736662202676689ab11a14936c060deac49 |
| positions_5_181_184.txt | 231,521 | a69c5f783f510dbc100f3ac656874f881c32516d901b7ebe2fb74f3f2f595a39 |

## Boxes

The box K holds all positions that contain 5 and have least sums up to 5K + 4. The columns I, II
and III count the P positions {5,a,b} of each shape in the box, with a, b > 5. That leaves out
{2,3} and {4,5,11}; no other P position {5,a,b} has a number below 5.

| K | least sums up to | positions | P positions | I | II | III | checksum | programs that agree |
|---|---|---|---|---|---|---|---|---|
| 80 | 404 | 7,506,862 | 106,605 | 40 | 75 | 13 | ff6ba15e869c06e3 | rule5, solve5, table5 |
| 160 | 804 | 115,744,409 | 833,702 | 86 | 171 | 20 | 1126b251ee58a5d3 | rule5, solve5, table5 |
| 320 | 1604 | 1,817,728,782 | 6,712,402 | 163 | 373 | 27 | c2bfdd652d7e915d | rule5, solve5, table5 |
| 420 | 2104 | 5,370,254,050 | 15,095,012 | 203 | 509 | 39 | 5b596fb4aaef5ada | rule5, solve5, table5 |
| 640 | 3204 | 28,813,142,969 | 52,975,296 | 289 | 777 | 47 | 84af153c1239d7ed | rule5, table5 |

What a box can show. A pair that is found in a box is a P position, whatever the size of the box.
The box holds all positions of shape I with 2b <= 5K + 4, all of shape II with 2a <= 5K + 4 and
a + b <= 5K + 4, and all of shape III with 3a <= 5K + 4 and b <= 5K + 4. Shape II has b < 3a and
shape III has b < 4a. So for these two shapes the lists are complete for every a with
4a <= 5K + 4: a <= 526 for K = 420, a <= 801 for K = 640.

## Shape I (least sums a, 2a, b, 2b): number of pairs a < b by the difference b - a

| b - a | b <= 202 | b <= 402 | b <= 802 | b <= 1052 | b <= 1602 | first pair |
|---|---|---|---|---|---|---|
| 1 | 22 | 36 | 52 | 54 | 71 | (7,8) |
| 2 | 17 | 17 | 17 | 18 | 33 | (39,41) |
| 3 | 1 | 28 | 58 | 76 | 106 | (181,184) |
| 4 | 0 | 0 | 24 | 37 | 56 | (528,532) |
| 6 | 0 | 4 | 4 | 4 | 4 | (292,298) |
| 8 | 0 | 1 | 7 | 10 | 13 | (286,294) |
| 9 | 0 | 0 | 1 | 4 | 6 | (628,637) |
| all | 40 | 86 | 163 | 203 | 289 |  |
| programs | 3 | 3 | 3 | 3 | 2 | |

The last row counts the programs that solved a box holding all pairs of the column.

## Shape II (least sums a, 2a, b, a + b): the ratio b/a by ranges of a

| a | pairs | mean b/a | least b/a | greatest b/a | mean b - a | pairs with b > a |
|---|---|---|---|---|---|---|
| 6-100 | 29 | 0.9752 | 0.7778 | 1.1250 | -1.52 | 12 |
| 101-200 | 45 | 0.9792 | 0.8797 | 1.0496 | -3.47 | 15 |
| 201-300 | 49 | 0.9794 | 0.9098 | 1.0617 | -5.18 | 10 |
| 301-400 | 47 | 0.9772 | 0.9109 | 1.0357 | -8.21 | 9 |
| 401-500 | 47 | 0.9725 | 0.9049 | 1.0450 | -12.53 | 8 |
| 501-600 | 54 | 0.9719 | 0.9112 | 1.0077 | -15.50 | 1 |
| 601-700 | 48 | 0.9725 | 0.9499 | 1.0031 | -17.94 | 1 |
| 701-800 | 53 | 0.9719 | 0.9474 | 0.9962 | -20.96 | 0 |
| 801-900 | 58 | 0.9725 | 0.9357 | 0.9988 | -23.22 | 0 |
| 901-1000 | 47 | 0.9726 | 0.9455 | 0.9915 | -26.04 | 0 |
| 1001-1100 | 53 | 0.9719 | 0.9464 | 0.9990 | -29.42 | 0 |
| 1101-1200 | 49 | 0.9707 | 0.9401 | 0.9885 | -33.76 | 0 |
| 1201-1300 | 52 | 0.9699 | 0.9319 | 0.9853 | -37.60 | 0 |
| 1301-1400 | 50 | 0.9668 | 0.9326 | 0.9935 | -44.92 | 0 |
| 1401-1500 | 47 | 0.9650 | 0.9446 | 0.9865 | -50.85 | 0 |
| 1501-1600 | 49 | 0.9669 | 0.9431 | 0.9880 | -51.31 | 0 |

For a <= 801 this is complete. For larger a it covers the pairs with a + b <= 3204. The pairs with
a <= 1052 are also in the box K = 420. Programs: 3 (rule5, solve5, table5) for these,
2 (rule5, table5) for the others.

## Shape III (least sums a, 2a, 3a, b): all 47 pairs (a,b) in the box K = 640

(6,19) (9,31) (12,33) (13,37) (21,69) (24,71) (32,103) (34,101)
(36,109) (67,218) (82,268) (102,328) (113,357) (136,444) (142,478) (143,472)
(166,539) (169,551) (183,617) (246,794) (247,813) (266,864) (374,1231) (393,1277)
(403,1317) (442,1458) (448,1462) (499,1636) (502,1628) (513,1667) (541,1789) (549,1811)
(562,1838) (567,1863) (592,1928) (596,1954) (621,2054) (622,2038) (632,2078) (713,2347)
(714,2321) (843,2752) (899,2946) (931,3039) (939,3076) (948,3097) (961,3139)

For a <= 801 this is complete. The first 39 pairs are also in the box K = 420. Programs:
3 (rule5, solve5, table5) for these, 2 (rule5, table5) for the others.
