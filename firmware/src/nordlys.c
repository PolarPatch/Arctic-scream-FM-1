/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 PolarPatch
 *
 * (2.2) GUOVSAGIS (the user's name for it: the second northern lights, "nordlys 2"), SCREEN OFF's last: after a minute
 * untouched the whole screen is Ruido's caustic scope, black and nothing else, its white swapped for the four tracks'
 * colours. Included by ui.c.
 *
 * Ruido's scope (https://github.com/miguelhd/ruido, src/ui/ScopeTraceEngine.cpp, ScopeTraceRender.cpp,
 * ScopeTraceMath.h, MonoCanvas.h: GPL-3.0, Copyright (C) 2026 Miguel HD), ported to integers here, its numbers kept:
 * one time base for all four (the first sounding track's rising zeros, the one most like the last frame's of up to
 * eight, 2 frames a column under ~85 Hz, else 1, gliding over 160 ms), a slow breath along it; each track three
 * strands (slow: low-passed, as a capacitor; mid: lagging, shifted along; fast: smoothed both ways), each at its own
 * phosphor speed, all drawn a little toward the mix; two more for the mix itself (its left and right: here the
 * tracks summed two ways); each strand's light by the beam's dwell (steep: dimmer) and a Gaussian round the segment;
 * a bloom at a quarter size ([1 3 4 3 1] twice), the light tone-mapped (Reinhard, gamma 0.82), Bayer-dithered.
 * PolarPatch's: the colours (a strand's light in its track's colour, each channel tone-mapped alone; the mix's in
 * two blends), the sound from arctic.c's nl_ring (each track after its filter, every other frame), integers only.
 *
 * A frame every NL_MS: the strands, their tiles and the bloom (nl_frame); then the screen in strips of NL_R rows, each
 * strip's light summed before the last strip's blit is waited for. cv_px: the strip, its light (r, g, b), the frame's
 * scratch over it, the bloom (r, g, b). The first touch only wakes the screen (arctic.c). */
#define NL_MS 40u                               /* (25 frames a second at most) */
#define NL_W 240u
#define NL_TP 241u                              /* a strand's points (a segment each column) */
#define NL_NS 14u                               /* strands: 4 tracks x 3, the mix's 2 */
#define NL_R 4u                                 /* a strip's rows */
#define NL_TL 30u                               /* tiles of 8 columns */
#define NL_BLOOM 495u                           /* the bloom's strength, Q16 (Ruido's 990: halved, the
                                                 * glow round the strands softer, the user's wish 2026-11-30) */
#define NL_BW 60u                               /* the bloom: 60 x 60 cells of 4 x 4 */
#define NL_OLN (NL_W * NL_R)                    /* cv_px: the strip, its light (r, g, b: 0 .. 4095), */
#define NL_OSC NL_OLN                           /* the frame's scratch over that (10 x NL_TP, int16), */
#define NL_OBL (NL_OLN + 3u * NL_W * NL_R)      /* the bloom (r, g, b) */
_Static_assert(NL_OBL + 3u * NL_BW * NL_BW <= CV_MAX, "GUOVSAGIS: room in cv_px");
_Static_assert(NL_OSC + 10u * NL_TP <= NL_OBL, "GUOVSAGIS: the scratch under the bloom");
#define NL_GAIN 720                             /* a ring sample to Q12 (x / 256): a track at its usual loudness ~ 1 */
#define NL_MID (120 * 64)                       /* the screen's middle (Q6) */

static const uint8_t NL_COL[NL_NS][3] = {       /* the tracks' colours (T1 green, T2 teal, T3 violet, T4 pink); the mix's */
    {70, 255, 140}, {70, 255, 140}, {70, 255, 140}, {40, 230, 210}, {40, 230, 210}, {40, 230, 210},
    {150, 110, 255}, {150, 110, 255}, {150, 110, 255}, {255, 90, 180}, {255, 90, 180}, {255, 90, 180},
    {143, 236, 255}, {194, 209, 255}};
static const uint8_t NL_BAY[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static const uint16_t NL_EXP[17] = {
    4096, 3848, 3615, 3396, 3190, 2997, 2815, 2645, 2484, 2334, 2192, 2060, 1935, 1818, 1707, 1604, 1507,
};
static const uint16_t NL_GAUSS[64] = {
    256, 228, 203, 181, 161, 144, 128, 114, 102, 90, 81, 72, 64, 57, 51, 45,
    40, 36, 32, 28, 25, 23, 20, 18, 16, 14, 13, 11, 10, 9, 8, 7,
    6, 6, 5, 4, 4, 4, 3, 3, 3, 2, 2, 2, 2, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
static const uint8_t NL_TONE[1024] = {
    0, 0, 2, 6, 9, 12, 15, 18, 20, 23, 25, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 51, 53, 55, 57, 58, 60, 62, 63, 65,
    66, 68, 69, 71, 72, 74, 75, 76, 78, 79, 80, 82, 83, 84, 86, 87, 88, 89, 91, 92, 93, 94, 96, 97, 98, 99, 100, 101, 102, 103, 105, 106,
    107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 124, 125, 126, 127, 128, 129, 130, 131, 132, 132, 133, 134, 135, 136,
    137, 137, 138, 139, 140, 141, 141, 142, 143, 144, 145, 145, 146, 147, 148, 148, 149, 150, 151, 151, 152, 153, 154, 154, 155, 156, 157, 157, 158, 159, 159, 160,
    161, 161, 162, 163, 163, 164, 165, 165, 166, 167, 167, 168, 169, 169, 170, 171, 171, 172, 173, 173, 174, 174, 175, 176, 176, 177, 178, 178, 179, 179, 180, 181,
    181, 182, 182, 183, 183, 184, 185, 185, 186, 186, 187, 188, 188, 189, 189, 190, 190, 191, 191, 192, 193, 193, 194, 194, 195, 195, 196, 196, 197, 197, 198, 198,
    199, 200, 200, 201, 201, 202, 202, 203, 203, 204, 204, 205, 205, 206, 206, 207, 207, 208, 208, 209, 209, 210, 210, 211, 211, 212, 212, 213, 213, 214, 214, 215,
    215, 216, 216, 217, 217, 218, 218, 218, 219, 219, 220, 220, 221, 221, 222, 222, 223, 223, 224, 224, 224, 225, 225, 226, 226, 227, 227, 228, 228, 229, 229, 229,
    230, 230, 231, 231, 232, 232, 233, 233, 233, 234, 234, 235, 235, 236, 236, 236, 237, 237, 238, 238, 239, 239, 239, 240, 240, 241, 241, 242, 242, 242, 243, 243,
    244, 244, 244, 245, 245, 246, 246, 247, 247, 247, 248, 248, 249, 249, 249, 250, 250, 251, 251, 251, 252, 252, 253, 253, 253, 254, 254, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
};
static const uint16_t NL_DW[256] = {
    4096, 4078, 4026, 3944, 3836, 3710, 3572, 3427, 3279, 3133, 2991, 2855, 2725, 2602, 2486, 2377,
    2276, 2180, 2092, 2009, 1931, 1858, 1790, 1726, 1667, 1610, 1558, 1508, 1461, 1417, 1375, 1335,
    1298, 1262, 1229, 1197, 1166, 1137, 1109, 1083, 1058, 1033, 1010, 988, 967, 947, 927, 908,
    890, 873, 856, 840, 825, 810, 795, 782, 768, 755, 742, 730, 718, 707, 696, 685,
    675, 665, 655, 645, 636, 627, 618, 610, 602, 594, 586, 578, 571, 563, 556, 549,
    543, 536, 530, 523, 517, 511, 505, 500, 494, 488, 483, 478, 473, 468, 463, 458,
    453, 449, 444, 440, 435, 431, 427, 423, 419, 415, 411, 407, 403, 400, 396, 393,
    389, 386, 382, 379, 376, 373, 370, 366, 363, 360, 358, 355, 352, 349, 346, 344,
    341, 338, 336, 333, 331, 328, 326, 323, 321, 319, 316, 314, 312, 310, 307, 305,
    303, 301, 299, 297, 295, 293, 291, 289, 287, 286, 284, 282, 280, 278, 277, 275,
    273, 271, 270, 268, 266, 265, 263, 262, 260, 259, 257, 256, 254, 253, 251, 250,
    248, 247, 246, 244, 243, 242, 240, 239, 238, 236, 235, 234, 233, 231, 230, 229,
    228, 227, 225, 224, 223, 222, 221, 220, 219, 218, 216, 215, 214, 213, 212, 211,
    210, 209, 208, 207, 206, 205, 204, 203, 202, 202, 201, 200, 199, 198, 197, 196,
    195, 194, 194, 193, 192, 191, 190, 189, 189, 188, 187, 186, 185, 185, 184, 183,
    182, 182, 181, 180, 179, 179, 178, 177, 176, 176, 175, 174, 174, 173, 172, 172,
};

static int16_t nl_sy[NL_NS][NL_TP] __attribute__((section(".pool")));   /* the strands as drawn (y, Q6) */
static int16_t nl_vt[4][NL_TP], nl_bt[2][NL_TP];   /* the tracks' trails, the mix's (Q12) */
static uint16_t nl_wq[NL_NS];                   /* each strand's light (Q8) */
static uint8_t nl_tmn[NL_NS][NL_TL], nl_tmx[NL_NS][NL_TL];   /* each tile's rows (none: 255, 0) */
static int32_t nl_vp[4], nl_bp, nl_solo, nl_str = 8192, nl_sig[48];   /* presence (Q12); the stride (frames a
                                                 * column, Q12); the last frame's 12 points of each track */
static uint32_t nl_sigok, nl_zoom = 1, nl_th, nl_ok;
/* (2.2) BARRU (North Sami: a wave; SCREEN OFF after GUOVSAGIS) the rows in perspective: after NYMA's ARCTIC SPRING (Tentacle, github.com/Tentacletunes/nyma scenes.c
 * sc_waves, GPL-3.0): 14 wave rows in perspective, from the horizon (far, low, dim, blue) to the front (near, tall,
 * bright, the track's colour); here each row is a real wave: the newest at the front, live, then frozen and sliding
 * back to the horizon as the next comes, the tracks taking turns (the sounding ones). Drawn by the same strands,
 * bloom and tone map (nl_py's points, nl_pwq, nl_pc in place of nl_sy, nl_wq, NL_COL; a row's y worked out from its
 * 61 points where it is read, not kept: 6.7 KB of RAM) */
#define NL_PK 61u                               /* a row's points (every 4th column) */
#define NL_PSTEP 260u                           /* ms a row: the front one frozen and sent back */
static uint32_t nl_persp;
static int32_t nl_pb[NL_NS], nl_pa[NL_NS];     /* the rows as drawn: each one's base (y, Q6) and height (Q12) */
static uint16_t nl_pwq[NL_NS];
static uint8_t nl_pc[NL_NS][3];
static int16_t nl_ph[NL_NS + 1u][NL_PK];        /* the rows' waves (dy from the middle, Q6), [0] the front (live) */
static uint8_t nl_pt[NL_NS + 1u];               /* .. whose (a track) */
static uint16_t nl_pl[NL_NS + 1u];              /* .. its light then (Q8) */
static uint32_t nl_pms, nl_pturn;
#define NL_DWQ(s) (nl_persp ? nl_pwq[s] : nl_wq[s])
#define NL_CC(s, c) (nl_persp ? nl_pc[s][c] : NL_COL[s][c])
static inline int32_t nl_py(uint32_t s, uint32_t x)   /* row s's y at column x (Q6), from its 61 points */
{
    uint32_t q = x >> 2, r = x & 3u;
    int32_t a = nl_ph[s][q], b = nl_ph[s][q + 1u < NL_PK ? q + 1u : q], d = a + ((b - a) * (int32_t)r >> 2);
    return clamp(nl_pb[s] + (d * nl_pa[s] >> 12), -23040, 30720);
}
#define NL_DY(s, x) (nl_persp ? nl_py(s, x) : (int32_t)nl_sy[s][x])

static int32_t nl_expneg(int32_t x)             /* e^-x, x Q8: Q12 */
{
    int32_t r = 4096, i, e;
    if (x > 2560) return 0;
    while (x >= 256) r = r * 1507 >> 12, x -= 256;
    i = x >> 4, e = NL_EXP[i] + ((NL_EXP[i + 1] - NL_EXP[i]) * (x & 15) >> 4);
    return r * e >> 12;
}
static int32_t nl_al(int32_t dt, int32_t tau) { return 4096 - nl_expneg(dt * 256 / tau); }   /* 1 - e^(-dt/tau), Q12 */
static int32_t nl_ss(int32_t x)                 /* smoothstep, Q12 */
{
    x = clamp(x, 0, 4096);
    return (x * x >> 12) * (12288 - 2 * x) >> 12;
}
static inline int32_t nl_rd(uint32_t t, uint32_t i) { return clamp(nl_ring[t][i & (NL_RN - 1u)] * NL_GAIN >> 8, -15565, 15565); }
static int32_t nl_cr(uint32_t t, uint32_t b, int32_t f)   /* Catmull-Rom between b and b + 1, f Q8 */
{
    int32_t y0 = nl_rd(t, b - 1u), y1 = nl_rd(t, b), y2 = nl_rd(t, b + 1u), y3 = nl_rd(t, b + 2u);
    int32_t a0 = (-y0 + 3 * y1 - 3 * y2 + y3) / 2, a1 = (2 * y0 - 5 * y1 + 4 * y2 - y3) / 2, a2 = (y2 - y0) / 2;
    return ((((a0 * f >> 8) + a1) * f >> 8) + a2) * f / 256 + y1;
}
static inline int32_t nl_y(int32_t s) { return clamp(NL_MID - s * 7 / 4, -23040, 30720); }   /* 120 - 112 s, Q6 */
static int32_t nl_isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) v -= r + b, r = (r >> 1) + b;
        else r >>= 1;
        b >>= 2;
    }
    return (int32_t)r;
}
static void nl_szp(int16_t *d, int32_t a, uint32_t passes)   /* forward-backward 1-pole, in place (a Q12) */
{
    uint32_t p, i;
    int32_t z;
    for (p = 0; p < passes; p++) {
        for (z = d[0], i = 1; i < NL_TP; i++) z += (a * (d[i] - z) + 2048) >> 12, d[i] = (int16_t)z;
        for (z = d[NL_TP - 1u], i = NL_TP - 1u; i > 0; i--) z += (a * (d[i - 1u] - z) + 2048) >> 12, d[i - 1u] = (int16_t)z;
    }
}
static void nl_disp(const int16_t *s, int16_t *d, int32_t a, int32_t sh)   /* 2-pole lag, shifted sh (Q8) */
{
    int32_t z1 = s[0], z2 = s[0], i;
    for (i = 0; i < (int32_t)NL_TP; i++) {
        int32_t pos = clamp(i * 256 - sh, 0, (NL_TP - 1) * 256), i0 = pos >> 8, i1 = i0 + 1 < (int32_t)NL_TP ? i0 + 1 : i0;
        int32_t x = s[i0] + ((s[i1] - s[i0]) * (pos & 255) >> 8);
        z1 += (a * (x - z1) + 2048) >> 12, z2 += (a * (z1 - z2) + 2048) >> 12;
        d[i] = (int16_t)z2;
    }
}
static void nl_phos(uint32_t s, const int16_t *tg, int32_t a, int snap)   /* the strand toward its target */
{
    uint32_t i;
    for (i = 0; i < NL_TP; i++) {
        int32_t t = tg[i], y = snap ? t : nl_sy[s][i] + ((a * (t - nl_sy[s][i]) + 2048) >> 12);
        if (y - NL_MID < 1 && NL_MID - y < 1 && t - NL_MID < 1 && NL_MID - t < 1) y = NL_MID;
        nl_sy[s][i] = (int16_t)y;
    }
}
static void nl_off(uint32_t s)                  /* a strand gone: flat, dark */
{
    uint32_t i;
    for (i = 0; i < NL_TP; i++) nl_sy[s][i] = NL_MID;
    nl_wq[s] = 0;
}
static inline uint16_t nl_q8(int32_t wq12) { return (uint16_t)clamp((wq12 * 256 + 2048) >> 12, 0, 65535); }

static void nl_init(void)
{
    uint32_t s, t, i;
    for (s = 0; s < NL_NS; s++) nl_off(s);
    for (t = 0; t < NT; t++)
        for (i = 0; i < NL_RN; i++) nl_ring[t][i] = 0;
    nl_ok = 1;
}

/* a segment of strand s at column x: its rows (top .. bot - 1, none: top >= bot), its dwell (Q8, the strand's light
 * in it), dy / (1 + dy^2) (Q15) */
static void nl_seg(uint32_t s, uint32_t x, int32_t *top, int32_t *bot, uint32_t *dw, int32_t *dyi)
{
    int32_t a = NL_DY(s, x), b = NL_DY(s, x + 1u), lo = a < b ? a : b, hi = a < b ? b : a, d = b - a, ad = d < 0 ? -d : d, inv;
    inv = (ad >> 4) < 256 ? NL_DW[ad >> 4] : 10947 * 64 / ad;   /* (1 / sqrt(1 + 0.14 dy^2), Q12) */
    *dw = (uint32_t)((2376 + (1720 * inv >> 12)) * (int32_t)NL_DWQ(s) >> 12);   /* ((0.58 + 0.42 inv) x its light) */
    *top = (lo >> 6) - 3, *bot = (hi >> 6) + 4;
    if (ad > 16384) d = d < 0 ? -16384 : 16384;
    *dyi = clamp(d * 32768 / ((4096 + d * d) >> 6), -16384, 16384);
}

static void nl_pbuild(uint32_t dt)              /* PERSPECTIVE: the rows from the tracks' fast strands */
{
    static const uint8_t FAR[3] = {40, 70, 190};    /* (the horizon's colour: a deep blue) */
    uint32_t i, k, t, n = 0, ord[4];
    int32_t f, HZ = 70 * 64, YB = 214 * 64;
    for (t = 0; t < 4u; t++) if (nl_wq[t * 3u + 2u]) ord[n++] = t;
    nl_pms += dt;
    if (nl_pms >= NL_PSTEP) {                   /* the front row frozen, sent back; a new front row, the next track's */
        nl_pms -= NL_PSTEP;
        if (nl_pms > NL_PSTEP) nl_pms = 0;
        for (i = NL_NS; i > 0u; i--) {
            for (k = 0; k < NL_PK; k++) nl_ph[i][k] = nl_ph[i - 1u][k];
            nl_pt[i] = nl_pt[i - 1u], nl_pl[i] = nl_pl[i - 1u];
        }
        nl_pturn++;
    }
    if (n) {                                    /* the front: live */
        t = ord[nl_pturn % n];
        for (k = 0; k < NL_PK; k++) nl_ph[0][k] = (int16_t)(nl_sy[t * 3u + 2u][k * 4u] - NL_MID);
        nl_pt[0] = (uint8_t)t, nl_pl[0] = nl_wq[t * 3u + 2u];
    } else {
        for (k = 0; k < NL_PK; k++) nl_ph[0][k] = (int16_t)(nl_ph[0][k] * 7 / 8);
        nl_pl[0] = (uint16_t)(nl_pl[0] * 7u / 8u);
    }
    f = (int32_t)(nl_pms * 4096u / NL_PSTEP);   /* (how far this row has slid back, Q12) */
    for (i = 0; i < NL_NS; i++) {               /* row i: z 1 at the front .. 0 at the horizon */
        int32_t z = 4096 - ((int32_t)i * 4096 + f) / (int32_t)NL_NS, z2 = z * z >> 12, base, amp, lit, fade;
        const uint8_t *tc = NL_COL[nl_pt[i] * 3u];
        if (z < 0) z = 0;
        base = HZ + ((YB - HZ) * z2 >> 12);
        amp = 160 + 700 * z / 4096;             /* (Q12 of the wave: ~0.04 far .. ~0.21 near: low rows, as NYMA's) */
        fade = z < 512 ? z * 8 : 4096;          /* (born out of the horizon) */
        lit = (int32_t)nl_pl[i] * (1100 + 2996 * z / 4096) >> 12;
        nl_pwq[i] = (uint16_t)(lit * fade >> 12);
        for (k = 0; k < 3u; k++) nl_pc[i][k] = (uint8_t)(FAR[k] + ((tc[k] - FAR[k]) * z2 >> 12));
        nl_pb[i] = base, nl_pa[i] = amp;
    }
}

static void nl_frame(uint32_t dt, int snap)     /* the strands, their tiles, the bloom: this frame's */
{
    int16_t *SC = (int16_t *)cv_px + NL_OSC, *LL = SC + 4u * NL_TP, *LR = SC + 5u * NL_TP, *TL = SC + 6u * NL_TP,
            *TR = SC + 7u * NL_TP, *A = SC + 8u * NL_TP, *B = SC + 9u * NL_TP;
    uint16_t *BL = cv_px + NL_OBL;
    int32_t an = -1, anote = 0, tgt, sr, eff = nl_str, trig_f = 0, sh, vk[4] = {0}, bpk = 0, tot = 0, rv[4], rbus, rany, i;
    uint32_t t, w = nl_rw, latest, trig, k, s, x, c, nc = 0;
    uint32_t cp[8];
    int32_t cf[8];
    static const int8_t SH0[4] = {-5, -2, 2, 5}, SH1[4] = {-5, -5, 5, 5};
    for (t = 0; t < NT && an < 0; t++) {        /* the time base: the first track sounding, its lowest note */
        uint32_t lo = 128u;
        for (i = 0; i < (int32_t)NV; i++)
            if (vc[i].stage != ST_OFF && vc[i].trk == t && vc[i].note < lo) lo = vc[i].note;
        if (lo < 128u && trk[t].level > 0 && !(trk_quiet >> t & 1u)) an = (int32_t)t, anote = (int32_t)lo;
    }
    if (an >= 0) {                              /* (2 frames a column under ~78 Hz, 1 over ~92) */
        if (nl_zoom && anote >= 42) nl_zoom = 0;
        else if (!nl_zoom && anote <= 39) nl_zoom = 1;
    }
    tgt = nl_zoom ? 8192 : 4096;
    nl_str = snap ? tgt : nl_str + (nl_al((int32_t)dt, 160) * (tgt - nl_str) >> 12);
    eff = nl_str, sr = eff >> 5;                /* (ring samples a column, Q8: the ring is every other frame) */
    latest = w - (121u + 22u);
    trig = latest;
    if (an >= 0) {                              /* the rising zeros, the latest 8 */
        int32_t per = (int32_t)(SC_PER[anote % 12] >> (anote / 12)) / 2, gap = per * 3 / 4 > 8 ? per * 3 / 4 : 8, nx = 0, back;
        for (back = 0; back < 700 && nc < 8u; back++) {
            uint32_t p = latest - (uint32_t)back;
            int32_t c0, c1;
            if (back < nx) continue;
            c0 = nl_rd((uint32_t)an, p - 2u) + nl_rd((uint32_t)an, p - 1u) + nl_rd((uint32_t)an, p) + nl_rd((uint32_t)an, p + 1u);
            c1 = nl_rd((uint32_t)an, p - 1u) + nl_rd((uint32_t)an, p) + nl_rd((uint32_t)an, p + 1u) + nl_rd((uint32_t)an, p + 2u);
            if (c0 > 0 || c1 <= 0) continue;
            cp[nc] = p - 1u, cf[nc] = -c0 * 256 / (c1 - c0), nc++, nx = back + gap;
        }
    }
    if (nc == 1u || (nc > 1u && (!nl_sigok || nl_bp < 328))) trig = cp[0], trig_f = cf[0];
    else if (nc > 1u) {                         /* (the one most like the last frame) */
        int32_t best = 0x7FFFFFFF, sc;
        uint32_t bc = 0;
        for (c = 0; c < nc; c++) {
            int32_t err = 0;
            for (k = 0; k < 12u; k++) {
                int32_t rel = cf[c] + ((int32_t)(10u + k * 20u) - 120) * sr;
                uint32_t b0 = cp[c] + (uint32_t)(rel >> 8);
                for (t = 0; t < 4u; t++) {
                    int32_t a0 = nl_rd(t, b0), sv = a0 + ((nl_rd(t, b0 + 1u) - a0) * (rel & 255) >> 8), e = sv - nl_sig[k * 4u + t];
                    err += e < 0 ? -e : e;
                }
            }
            sc = err / 48 + 33 * (int32_t)c;
            if (sc < best) best = sc, bc = c;
        }
        trig = cp[bc], trig_f = cf[bc];
    }
    if (an >= 0) nl_th += dt * 279172u;         /* (the breath: 0.065 turns a second) */
    sh = 133 * (sine_i(nl_th) + sine_i(2u * nl_th + 816043786u) * 45 / 100) >> 15;   /* (0.52 x .., frames Q8) */
    sh = clamp(trig_f + sh / 2, -256, 256);

    for (k = 0; k < NL_TP; k++) {               /* the four, sampled; the mix two ways */
        int32_t rel = sh + ((int32_t)k - 120) * sr, f = rel & 255, sv[4];
        uint32_t b0 = trig + (uint32_t)(rel >> 8);
        for (t = 0; t < 4u; t++) {
            sv[t] = clamp(nl_cr(t, b0, f), -15565, 15565);
            SC[t * NL_TP + k] = (int16_t)sv[t];
            if ((sv[t] < 0 ? -sv[t] : sv[t]) > vk[t]) vk[t] = sv[t] < 0 ? -sv[t] : sv[t];
        }
        LL[k] = (int16_t)clamp(((sv[0] + sv[2]) * 35 + (sv[1] + sv[3]) * 15) * 15 / 1000, -15565, 15565);
        LR[k] = (int16_t)clamp(((sv[1] + sv[3]) * 35 + (sv[0] + sv[2]) * 15) * 15 / 1000, -15565, 15565);
        i = LL[k] < 0 ? -LL[k] : LL[k], bpk = i > bpk ? i : bpk;
        i = LR[k] < 0 ? -LR[k] : LR[k], bpk = i > bpk ? i : bpk;
    }
    for (t = 0; t < 4u; t++) rv[t] = nl_ss(vk[t] * 4096 / 115), tot += rv[t];
    rbus = nl_ss(bpk * 4096 / 90), rany = nl_ss(tot / 2), rany = rbus > rany ? rbus : rany;
    if (snap) {
        for (t = 0; t < 4u; t++) nl_vp[t] = rv[t];
        nl_bp = rany, nl_solo = clamp(8192 - tot, 0, 4096);
    } else {
        for (t = 0; t < 4u; t++) nl_vp[t] += nl_al((int32_t)dt, rv[t] >= nl_vp[t] ? 65 : 210) * (rv[t] - nl_vp[t]) >> 12;
        nl_bp += nl_al((int32_t)dt, rany >= nl_bp ? 65 : 220) * (rany - nl_bp) >> 12;
        if (tot > 1434) nl_solo += nl_al((int32_t)dt, 110) * (clamp(8192 - tot, 0, 4096) - nl_solo) >> 12;
    }
    if (rany > 614) {                           /* (the last frame's points, for the next one's choice) */
        for (k = 0; k < 12u; k++)
            for (t = 0; t < 4u; t++) {
                int32_t s0 = SC[t * NL_TP + 10u + k * 20u], *r = &nl_sig[k * 4u + t];
                *r = nl_sigok ? *r + (s0 - *r) / 4 : s0;
            }
        nl_sigok = 1;
    } else if (nl_bp <= 20) nl_sigok = 0;

    {
        int32_t stop = clamp((nl_bp - rany) * 3 / 2, 0, 4096), aM = nl_al((int32_t)dt, 85 + 55 * stop / 4096),
                aS = nl_al((int32_t)dt, 135 + 55 * stop / 4096), solo = nl_solo, gain = 4588 + 983 * solo / 4096,
                sym = 901 * (4096 - solo) / 4096, g = eff * 137 / 1000, kg = g * 32768 / (32768 + g);
        int32_t st0 = sh - 120 * sr;
        uint32_t start = trig + (uint32_t)(st0 >> 8);
        for (k = 0; k < NL_TP; k++) {           /* the mix's trails */
            nl_bt[0][k] = (int16_t)(snap ? LL[k] : nl_bt[0][k] + ((aM * (LL[k] - nl_bt[0][k]) + 2048) >> 12));
            nl_bt[1][k] = (int16_t)(snap ? LR[k] : nl_bt[1][k] + ((aM * (LR[k] - nl_bt[1][k]) + 2048) >> 12));
            TL[k] = nl_bt[0][k], TR[k] = nl_bt[1][k];
        }
        for (t = 0; t < 4u; t++) {              /* each track's three */
            int16_t *V = SC + t * NL_TP;
            const int16_t *pb = t & 1u ? TR : TL, *br = t & 1u ? LR : LL;
            int32_t p = nl_vp[t], vs, aF, aM2, aS2, cap, vsym, s115, s85, dsh;
            uint32_t bs = t * 3u, st;
            if (p <= 4 && rv[t] <= 4) {
                for (k = 0; k < NL_TP; k++) nl_vt[t][k] = 0;
                nl_off(bs), nl_off(bs + 1u), nl_off(bs + 2u);
                continue;
            }
            vs = clamp((p - rv[t]) * 3 / 2, 0, 4096);
            aF = nl_al((int32_t)dt, 38 + 57 * vs / 4096), aM2 = nl_al((int32_t)dt, 85 + 55 * vs / 4096),
            aS2 = nl_al((int32_t)dt, 135 + 55 * vs / 4096);
            for (k = 0; k < NL_TP; k++) {
                int32_t cur = clamp(V[k] * gain >> 12, -15565, 15565), tv = snap ? cur : nl_vt[t][k] + ((aM2 * (cur - nl_vt[t][k]) + 2048) >> 12);
                V[k] = (int16_t)cur, nl_vt[t][k] = (int16_t)tv, A[k] = (int16_t)tv;
            }
            cap = nl_rd(t, start - (uint32_t)((40 * eff / 4096 + 1) / 2)) * gain >> 12;
            cap = cap * 35 / 100;
            for (st = 40u; st >= 1u; st--) {    /* (the capacitor warmed on the 40 points before) */
                int32_t xw = nl_rd(t, start - (uint32_t)(((int32_t)st * eff / 4096 + 1) / 2)) * gain >> 12, vc0 = (xw - cap) * kg >> 15;
                int32_t yc = vc0 + cap;
                cap = yc + vc0;
            }
            vsym = sym * rv[t] >> 12;
            for (k = 0; k < NL_TP; k++) {       /* slow: the capacitor's */
                int32_t vc0 = (V[k] - cap) * kg >> 15, yc = vc0 + cap, cpl;
                cap = yc + vc0;
                cpl = ((4096 - vsym) * (yc * 132 / 100) + vsym * pb[k]) >> 12;
                B[k] = (int16_t)nl_y(cpl * 76 / 100);
            }
            nl_phos(bs, B, aS2, snap);
            nl_wq[bs] = nl_q8((1393 + 655 * solo / 4096) * p >> 12);
            s115 = vsym * 115 / 100, s85 = vsym * 85 / 100;
            for (k = 0; k < NL_TP; k++) A[k] = (int16_t)(((4096 - s115) * A[k] + s115 * pb[k]) >> 12);
            dsh = SH0[t] * 256 + (SH1[t] - SH0[t]) * 256 * solo / 4096;
            nl_disp(A, B, 1229, dsh);           /* mid: lagging, shifted */
            for (k = 0; k < NL_TP; k++) B[k] = (int16_t)nl_y(B[k] * 92 / 100);
            nl_phos(bs + 1u, B, aM2, snap);
            nl_wq[bs + 1u] = nl_q8((1516 + 778 * solo / 4096) * p >> 12);
            for (k = 0; k < NL_TP; k++) B[k] = (int16_t)(((4096 - s85) * V[k] + s85 * br[k]) >> 12);
            nl_szp(B, 1475, 2u);                /* fast: smoothed both ways */
            for (k = 0; k < NL_TP; k++) B[k] = (int16_t)nl_y(B[k] * 104 / 100);
            nl_phos(bs + 2u, B, aF, snap);
            nl_wq[bs + 2u] = nl_q8((1843 + 1106 * solo / 4096) * p >> 12);
        }
        for (k = 0; k < NL_TP; k++) B[k] = LL[k];   /* the mix: left, a line in the middle when all is still */
        nl_szp(B, 983, 2u);
        for (k = 0; k < NL_TP; k++) B[k] = (int16_t)nl_y(B[k] * (2294 - 492 * solo / 4096) >> 12);
        nl_phos(12u, B, aS, snap);
        nl_wq[12] = nl_q8(1792 - 154 * nl_bp / 4096);
        {
            int32_t rib = nl_ss((solo - 1843) * 4096 / 1843);
            for (k = 0; k < NL_TP; k++) B[k] = (int16_t)(LR[k] + (rib * (TL[k] - LR[k]) >> 12));
        }
        nl_szp(B, 1147, 2u);                    /* right */
        for (k = 0; k < NL_TP; k++) B[k] = (int16_t)nl_y(B[k] * (3359 - 819 * solo / 4096) >> 12);
        nl_phos(13u, B, aM, snap);
        nl_wq[13] = nl_q8(1884 * nl_bp >> 12);
    }

    if (nl_persp) nl_pbuild(dt);
    for (i = 0; i < (int32_t)(3u * NL_BW * NL_BW); i++) BL[i] = 0;   /* the tiles; the light into the bloom */
    for (s = 0; s < NL_NS; s++) {
        uint32_t cq[3];
        for (c = 0; c < 3u; c++) cq[c] = NL_CC(s, c) + (NL_CC(s, c) >> 7u);
        for (k = 0; k < NL_TL; k++) nl_tmn[s][k] = 255u, nl_tmx[s][k] = 0;
        if (!NL_DWQ(s)) continue;
        for (x = 0; x < NL_W; x++) {
            int32_t top, bot, dyi, ya = NL_DY(s, x), yb = NL_DY(s, x + 1u), lo = ya < yb ? ya : yb, hi = ya < yb ? yb : ya, b0, b1, d;
            uint32_t dw, e, n, by;
            nl_seg(s, x, &top, &bot, &dw, &dyi);
            if (bot > 0 && top < 240) {
                top = top < 0 ? 0 : top, bot = (bot > 240 ? 240 : bot) - 1;
                if ((uint32_t)top < nl_tmn[s][x >> 3]) nl_tmn[s][x >> 3] = (uint8_t)top;
                if ((uint32_t)bot > nl_tmx[s][x >> 3]) nl_tmx[s][x >> 3] = (uint8_t)bot;
            }
            b0 = lo >> 8, b1 = hi >> 8;
            if (b1 < 0 || b0 >= (int32_t)NL_BW) continue;
            d = yb - ya, d = d < 0 ? -d : d;
            d = d > 262 ? 269 : clamp(nl_isqrt((uint32_t)(4096 + d * d)), 64, 269);   /* (its length, Q6: 1 .. 4.2) */
            e = dw * (uint32_t)d * 147u >> 11;  /* (1174.4 x dwell x length, Q4) */
            n = (uint32_t)(b1 - b0 + 1);
            e /= n;
            for (by = (uint32_t)(b0 < 0 ? 0 : b0); by <= (uint32_t)(b1 >= (int32_t)NL_BW ? NL_BW - 1 : b1); by++)
                for (c = 0; c < 3u; c++) {
                    uint16_t *cell = BL + c * NL_BW * NL_BW + by * NL_BW + (x >> 2);
                    uint32_t q = *cell + (e * cq[c] >> 8);
                    *cell = (uint16_t)(q > 65535u ? 65535u : q);
                }
        }
    }
    for (c = 0; c < 3u; c++) {                  /* the bloom: [1 3 4 3 1] / 12 across and down, twice */
        uint16_t *g = BL + c * NL_BW * NL_BW, tmp[NL_BW];
        uint32_t p, a, b;
        for (p = 0; p < 2u; p++) {
            for (a = 0; a < NL_BW; a++) {
                uint16_t *r = g + a * NL_BW;
                for (b = 0; b < NL_BW; b++) {
                    uint32_t sm = r[b >= 2u ? b - 2u : 0] + 3u * r[b >= 1u ? b - 1u : 0] + 4u * r[b] +
                                  3u * r[b + 1u < NL_BW ? b + 1u : NL_BW - 1u] + r[b + 2u < NL_BW ? b + 2u : NL_BW - 1u];
                    tmp[b] = (uint16_t)((sm + 6u) / 12u);
                }
                for (b = 0; b < NL_BW; b++) r[b] = tmp[b];
            }
            for (b = 0; b < NL_BW; b++) {
                for (a = 0; a < NL_BW; a++) {
                    uint32_t sm = g[(a >= 2u ? a - 2u : 0) * NL_BW + b] + 3u * g[(a >= 1u ? a - 1u : 0) * NL_BW + b] +
                                  4u * g[a * NL_BW + b] + 3u * g[(a + 1u < NL_BW ? a + 1u : NL_BW - 1u) * NL_BW + b] +
                                  g[(a + 2u < NL_BW ? a + 2u : NL_BW - 1u) * NL_BW + b];
                    if (!p) tmp[a] = (uint16_t)((sm + 6u) / 12u);
                    else sm = (sm * NL_BLOOM + 32768u) >> 16, tmp[a] = (uint16_t)(sm > 65535u ? 65535u : sm);
                }
                for (a = 0; a < NL_BW; a++) g[a * NL_BW + b] = tmp[a];
            }
        }
    }
}

static void nl_raster(uint32_t y0)              /* the strip's light: each strand's segments, a Gaussian round them */
{
    uint16_t *L = cv_px + NL_OLN;
    int32_t y1 = (int32_t)(y0 + NL_R);
    uint32_t i, s, k, x, c;
    for (i = 0; i < 3u * NL_W * NL_R; i++) L[i] = 0;
    for (s = 0; s < NL_NS; s++) {
        uint32_t cq[3];
        if (!NL_DWQ(s)) continue;
        for (c = 0; c < 3u; c++) cq[c] = NL_CC(s, c) + (NL_CC(s, c) >> 7u);
        for (k = 0; k < NL_TL; k++) {
            if ((int32_t)nl_tmx[s][k] < (int32_t)y0 || (int32_t)nl_tmn[s][k] >= y1) continue;
            for (x = k * 8u; x < k * 8u + 8u; x++) {
                int32_t top, bot, dyi, ya, yb, dq, sum, py;
                uint32_t dw;
                nl_seg(s, x, &top, &bot, &dw, &dyi);
                if (top < 0) top = 0;
                if (bot > 240) bot = 240;
                if (bot <= (int32_t)y0 || top >= y1 || !dw) continue;
                ya = NL_DY(s, x), yb = NL_DY(s, x + 1u), dq = yb - ya, sum = ya + yb;
                for (py = top < (int32_t)y0 ? (int32_t)y0 : top; py < (bot < y1 ? bot : y1); py++) {
                    int32_t vy = (py << 7) - sum, st = clamp(vy * dyi >> 7, -16384, 16384), ey = vy - ((dq * st + 8192) >> 14), s7, d2;
                    uint32_t add;
                    uint16_t *l;
                    if (ey <= -256 || ey >= 256) continue;
                    s7 = (st + 128) >> 8, d2 = s7 * s7 + ey * ey;
                    if (d2 >= 64717) continue;
                    add = NL_GAUSS[d2 >> 10] * dw >> 8;
                    l = L + (uint32_t)(py - (int32_t)y0) * NL_W + x;
                    for (c = 0; c < 3u; c++) {
                        uint32_t q = l[c * NL_W * NL_R] + (add * cq[c] >> 8);
                        l[c * NL_W * NL_R] = (uint16_t)(q > 4095u ? 4095u : q);
                    }
                }
            }
        }
    }
}

static void nl_out(uint32_t y0)                 /* the strip: its light and the bloom over it, tone-mapped, dithered */
{
    const uint16_t *L = cv_px + NL_OLN, *BL = cv_px + NL_OBL;
    uint32_t y, x, c;
    static uint8_t lum[3][NL_W];
    for (y = 0; y < NL_R; y++) {
        int32_t py = (int32_t)(y0 + y), ny = 2 * py - 3;
        uint32_t by0 = 0, by1 = 0, wy = 0;
        if (ny > 0) {
            by0 = (uint32_t)ny >> 3, by0 = by0 >= NL_BW ? NL_BW - 1u : by0;
            by1 = by0 + 1u < NL_BW ? by0 + 1u : NL_BW - 1u, wy = (uint32_t)ny & 7u;
        }
        for (c = 0; c < 3u; c++) {
            const uint16_t *r0 = BL + c * NL_BW * NL_BW + by0 * NL_BW, *r1 = BL + c * NL_BW * NL_BW + by1 * NL_BW;
            const uint16_t *ln = L + c * NL_W * NL_R + y * NL_W;
            uint8_t *lm = lum[c];
            uint32_t vl = r0[0] * (8u - wy) + r1[0] * wy, vr, bx, e;
#define NL_EMIT(px, be) (e = ln[px] + (be), lm[px] = NL_TONE[(e > 4095u ? 4095u : e) >> 2])
            e = (vl + 32u) >> 6;
            { uint32_t b0 = e; NL_EMIT(0, b0); NL_EMIT(1, b0); }
            for (bx = 0; bx + 1u < NL_BW; bx++) {
                uint32_t p = 2u + (bx << 2);
                vr = r0[bx + 1u] * (8u - wy) + r1[bx + 1u] * wy;
                NL_EMIT(p, (vl * 7u + vr + 256u) >> 9);
                NL_EMIT(p + 1u, (vl * 5u + vr * 3u + 256u) >> 9);
                NL_EMIT(p + 2u, (vl * 3u + vr * 5u + 256u) >> 9);
                NL_EMIT(p + 3u, (vl + vr * 7u + 256u) >> 9);
                vl = vr;
            }
            e = (vl + 32u) >> 6;
            { uint32_t b1 = e; NL_EMIT(NL_W - 2u, b1); NL_EMIT(NL_W - 1u, b1); }
#undef NL_EMIT
        }
        for (x = 0; x < NL_W; x++) {
            uint32_t d = NL_BAY[((uint32_t)py & 3u) << 2 | (x & 3u)] * 16u + 8u, ch[3], m[3] = {31u, 63u, 31u};
            for (c = 0; c < 3u; c++) {
                uint32_t l = lum[c][x], n;
                if (l <= 1u) ch[c] = 0;
                else if (l >= 253u) ch[c] = m[c];
                else n = l * m[c] + d, ch[c] = (n + 1u + (n >> 8)) >> 8, ch[c] = ch[c] > m[c] ? m[c] : ch[c];
            }
            cv_px[y * NL_W + x] = swap16(ch[0] << 11 | ch[1] << 5 | ch[2]);
        }
    }
}

static void ui_nordlys(uint32_t now)
{
    static uint32_t t_last;
    uint32_t y0, dt = now - t_last;
    int snap = dt > 500u || !nl_ok;
    nl_live = 120u;                             /* (the ring on: ~0.7 s of blocks; the main loop renews it) */
    if (dt < NL_MS) return;
    t_last = now;
    if (!nl_ok) nl_init();
    nl_persp = set.scr == SCR_PERS;             /* (BARRU: the rows to the horizon) */
#ifdef DINGHY_HOST
    if (getenv("ARCTIC_NL_PERSP")) nl_persp = 1;   /* (host: BARRU's films) */
#endif
    ui_force = 0;
    lcd_sync();                                 /* (the last strip's blit may still read cv_px) */
    nl_frame(dt > 80u ? 80u : dt < 2u ? 2u : dt, snap);
    for (y0 = 0; y0 < 240u; y0 += NL_R) {
        nl_raster(y0);
        cv_oy = 0;
        cv_begin(NL_W, NL_R, 0);
        nl_out(y0);
        cv_blit(0, y0);
    }
}
