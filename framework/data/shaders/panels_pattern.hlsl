// The four patterns of the weapon as their tiles show them, in the colour and on the ground the user chose.
// p0, p1: the colour and its second end, p2: the ground, p3: x which one, zw direction of the gradient
// tables: corners of the shards and points of the veins in thousandths of the tile, where each of them begins, how bright a vein is
static const float2 corners[208] = {
    float2(199, 83), float2(226, 38), float2(273, 59), float2(216, 122), float2(235, 47), float2(271, 22), float2(314, 52), float2(307, 117), float2(259, 75), float2(214, 93), float2(316, 83), float2(296, 126), float2(235, 128),
    float2(247, 124), float2(302, 162), float2(374, 144), float2(286, 214), float2(93, 183), float2(155, 199), float2(214, 167), float2(203, 239), float2(147, 225), float2(144, 223), float2(194, 235), float2(183, 286), float2(110, 271),
    float2(492, 20), float2(575, 13), float2(631, 86), float2(571, 58), float2(575, 59), float2(629, 84), float2(681, 27), float2(721, 16), float2(751, 110), float2(665, 59), float2(435, 216), float2(458, 167), float2(532, 214),
    float2(467, 273), float2(449, 255), float2(550, 223), float2(539, 305), float2(496, 323), float2(478, 350), float2(491, 289), float2(557, 235), float2(661, 203), float2(642, 298), float2(674, 397), float2(571, 327), float2(737, 266),
    float2(845, 271), float2(913, 235), float2(898, 345), float2(800, 331), float2(764, 343), float2(848, 340), float2(909, 395), float2(836, 451), float2(744, 433), float2(746, 395), float2(810, 322), float2(841, 440), float2(719, 496),
    float2(782, 361), float2(884, 367), float2(828, 447), float2(757, 496), float2(566, 433), float2(683, 420), float2(713, 460), float2(652, 485), float2(620, 532), float2(597, 467), float2(686, 383), float2(748, 386), float2(701, 471),
    float2(672, 395), float2(907, 212), float2(940, 147), float2(1006, 135), float2(1006, 221), float2(916, 334), float2(1006, 307), float2(1006, 403), float2(954, 397), float2(893, 480), float2(1006, 469), float2(952, 559), float2(907, 541),
    float2(875, 622), float2(952, 550), float2(1006, 575), float2(1006, 620), float2(952, 485), float2(956, 539), float2(1006, 512), float2(135, 442), float2(147, 390), float2(244, 377), float2(226, 438), float2(253, 487), float2(216, 449),
    float2(345, 422), float2(372, 372), float2(424, 415), float2(377, 442), float2(90, 541), float2(164, 530), float2(212, 568), float2(203, 631), float2(88, 620), float2(138, 518), float2(296, 494), float2(221, 559), float2(257, 661),
    float2(201, 640), float2(212, 570), float2(243, 541), float2(298, 494), float2(327, 544), float2(261, 595), float2(225, 631), float2(345, 622), float2(368, 584), float2(422, 586), float2(424, 643), float2(386, 620), float2(13, 694),
    float2(81, 668), float2(72, 742), float2(16, 737), float2(270, 823), float2(352, 814), float2(347, 854), float2(305, 877), float2(13, 891), float2(110, 852), float2(93, 918), float2(90, 1006), float2(63, 916), float2(108, 864),
    float2(235, 940), float2(162, 967), float2(117, 1006), float2(88, 979), float2(27, 979), float2(93, 974), float2(101, 898), float2(507, 721), float2(625, 715), float2(620, 774), float2(539, 748), float2(532, 710), float2(577, 730),
    float2(503, 837), float2(485, 791), float2(429, 841), float2(496, 780), float2(622, 828), float2(503, 810), float2(422, 837), float2(586, 864), float2(456, 909), float2(447, 900), float2(586, 864), float2(622, 889), float2(602, 999),
    float2(530, 999), float2(575, 810), float2(631, 721), float2(620, 864), float2(683, 658), float2(746, 721), float2(810, 748), float2(685, 810), float2(645, 765), float2(762, 837), float2(805, 889), float2(846, 900), float2(773, 952),
    float2(722, 927), float2(742, 864), float2(800, 739), float2(954, 748), float2(999, 800), float2(916, 821), float2(846, 900), float2(836, 810), float2(898, 703), float2(949, 751), float2(848, 774), float2(967, 667), float2(1015, 685),
    float2(997, 748), float2(952, 748), float2(913, 889), float2(1015, 979), float2(934, 934), float2(864, 1006), float2(900, 952), float2(503, 782), float2(620, 764), float2(575, 863), float2(809, 755), float2(988, 773), float2(898, 782)};
static const int shard[48] = {0, 4, 9, 13, 17, 22, 26, 30, 36, 40, 44, 51, 56, 61, 65, 69, 75, 79, 83, 87, 91, 95, 98, 104, 108, 113, 119, 124, 129, 133, 137, 142, 147, 150, 154, 158, 162, 165, 170, 173, 178, 184, 190, 193, 197, 202, 205, 208};
static const float2 ways[151] = {
    float2(250, 72), float2(313, 115), float2(371, 156), float2(439, 189), float2(493, 196), float2(565, 221), float2(654, 244), float2(106, 221), float2(93, 275), float2(79, 311), float2(43, 348), float2(75, 315), float2(61, 382),
    float2(43, 436), float2(192, 333), float2(162, 378), float2(106, 423), float2(94, 481), float2(88, 526), float2(120, 567), float2(138, 598), float2(138, 598), float2(169, 634), float2(178, 670), float2(178, 719), float2(183, 504),
    float2(160, 553), float2(138, 598), float2(138, 598), float2(142, 670), float2(108, 724), float2(90, 769), float2(106, 818), float2(144, 859), float2(169, 912), float2(26, 576), float2(79, 598), float2(138, 611), float2(282, 486),
    float2(256, 553), float2(227, 616), float2(232, 647), float2(286, 688), float2(340, 719), float2(394, 735), float2(430, 724), float2(457, 692), float2(434, 571), float2(430, 616), float2(457, 661), float2(464, 697), float2(464, 697),
    float2(497, 751), float2(506, 787), float2(502, 832), float2(529, 886), float2(557, 975), float2(547, 234), float2(533, 284), float2(556, 324), float2(601, 364), float2(636, 378), float2(690, 378), float2(735, 369), float2(758, 328),
    float2(767, 297), float2(493, 504), float2(529, 454), float2(556, 409), float2(583, 387), float2(636, 378), float2(636, 378), float2(708, 387), float2(771, 405), float2(821, 396), float2(834, 427), float2(830, 490), float2(812, 553),
    float2(798, 625), float2(744, 670), float2(690, 701), float2(690, 701), float2(636, 746), float2(583, 787), float2(529, 787), float2(439, 778), float2(358, 780), float2(295, 778), float2(259, 764), float2(758, 522), float2(780, 571),
    float2(798, 625), float2(816, 688), float2(848, 760), float2(848, 760), float2(825, 805), float2(798, 841), float2(785, 877), float2(753, 899), float2(713, 890), float2(825, 400), float2(870, 454), float2(911, 490), float2(933, 535),
    float2(969, 571), float2(556, 544), float2(502, 571), float2(470, 603), float2(461, 634), float2(470, 603), float2(511, 643), float2(529, 706), float2(556, 764), float2(668, 863), float2(681, 912), float2(713, 984), float2(565, 39),
    float2(636, 59), float2(699, 68), float2(771, 84), float2(641, 135), float2(677, 167), float2(726, 178), float2(475, 382), float2(421, 427), float2(403, 472), float2(398, 535), float2(717, 311), float2(672, 360), float2(636, 378),
    float2(798, 634), float2(726, 688), float2(663, 724), float2(627, 751), float2(291, 454), float2(322, 517), float2(394, 562), float2(430, 598), float2(448, 724), float2(439, 769), float2(403, 776), float2(196, 683), float2(228, 652),
    float2(102, 710), float2(48, 762), float2(879, 52), float2(942, 23), float2(636, 311), float2(592, 351), float2(214, 472), float2(232, 580)};
static const int way[34] = {0, 7, 11, 14, 21, 25, 28, 35, 38, 47, 51, 57, 66, 71, 81, 89, 94, 100, 105, 109, 113, 116, 120, 123, 127, 130, 134, 138, 141, 143, 145, 147, 149, 151};
static const float light[33] = {.2, .36, .24, .44, .5, .42, .46, .24, .42, .6, .48, .34, .42, .42, .38, .52, .5, .2, .2, .13, .42, .2, .18, .1, .24, .32, .2, .22, .1, .15, .16, .09, .08};
// end of the tables
static const float3 dots[8] = {float3(.10, .07, .076), float3(.918, .033, .055), float3(.683, .186, .068), float3(.476, .370, .060), float3(.831, .717, .052), float3(.05, .748, .043), float3(.419, .990, .118), float3(.585, 1.02, .080)};
// the wave: two curves of Bezier for the ribbon in front and for the place from which its shadows come
static const float2 front[7] = {float2(.1832, 1.03), float2(.2371, .3114), float2(.4126, .2123), float2(.4136, .2123), float2(.5448, .2123), float2(.6361, .79), float2(.9333, .79)};
static const float2 back[7] = {float2(.0703, 1.03), float2(.1133, .38), float2(.2729, .2179), float2(.2941, .2179), float2(.4098, .2179), float2(.6224, .6746), float2(.8854, .6746)};
static const float3 shadows[3] = {float3(-.016, .204, .0411), float3(.16, .128, .0471), float3(.317, .411, .0484)};      // place on the way to the front, opacity, half width

static const float2 place[4] = {float2(-.013, -.004), float2(-.0024, 0), float2(-.0015, .0048), float2(-.0015, .0048)};         // of each picture in its tile

float seg(float2 v, float2 a, float2 b) { float2 d = b - a; return length(v - a - d * saturate(dot(v - a, d) / dot(d, d))); }
float ribbon(float2 v, float at) {                       // distance to the middle of a ribbon; at 1 is the one in front
    float2 q[7];
    int i;
    [unroll] for (i = 0; i < 7; i++) q[i] = lerp(back[i], front[i], at);
    float best = 9;
    float2 last = q[0];
    [loop] for (i = 1; i <= 28; i++) {
        int k = i > 14 ? 3 : 0;
        float t = i > 14 ? (i - 14) / 14. : i / 14., s = 1 - t;
        float2 n = s * s * s * q[k] + 3 * s * s * t * q[k + 1] + 3 * s * t * t * q[k + 2] + t * t * t * q[k + 3];
        best = min(best, seg(v, last, n));
        last = n;
    }
    return min(best, seg(v, last, float2(1.2, last.y)));
}

float4 effect(Px i) {
    int kind = int(p[3].x + .5), n, c;
    float2 v = i.uv - place[kind];
    float px = 1 / box.z, k = 0, pale = 0;               // px: one pixel in units of the tile; k: how much of the colour is seen
    if (kind == 0) {
        [loop] for (n = 0; n < 47; n++) {
            float d = 9;
            [loop] for (c = shard[n]; c < shard[n + 1]; c++) d = min(d, seg(v, corners[c] * .001, corners[c + 1 < shard[n + 1] ? c + 1 : shard[n]] * .001));
            k = max(k, saturate(.5 + (.0064 - d) / px));
        }
        k *= .9, pale = .08;
    } else if (kind == 1) {
        k = lerp(.06, .415, saturate((v.x + 1 - v.y) * .5));
        [loop] for (n = 0; n < 8; n++) k = max(k, saturate(.5 + (dots[n].z - length(v - dots[n].xy)) / px));
    } else if (kind == 2) {
        [loop] for (n = 0; n < 33; n++) {
            float d = 9;
            [loop] for (c = way[n]; c + 1 < way[n + 1]; c++) d = min(d, seg(v, ways[c] * .001, ways[c + 1] * .001));
            k = max(k, saturate(.5 + (.006 - d) / px) * light[n]);
        }
        k *= .62 + .52 * noise(v * 31), pale = .2;
    } else {
        [loop] for (n = 0; n < 3; n++) k += (1 - k) * shadows[n].y * saturate(.5 + (shadows[n].z - ribbon(v, shadows[n].x)) / px);
        k = lerp(k, 1, saturate(.5 + (.0296 - ribbon(v, 1)) / px));
        float x = clamp(v.x, .345, .89), t = (x - .3642) * 6.2832 / .0926, y = .084 - .0178 * cos(t), slope = .0178 * 6.2832 / .0926 * sin(t);
        k = max(k, saturate(.5 + (.0125 - length(float2(v.x - x, (v.y - y) / sqrt(1 + slope * slope)))) / px));
    }
    float4 color = lerp(p[0], p[1], saturate(.5 + dot(v - .5, p[3].zw)));
    return float4(lerp(p[2].rgb, lerp(color.rgb, 1, pale), k * color.a), 1);
}
