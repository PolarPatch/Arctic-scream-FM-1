/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 PolarPatch */
/* (2.1.6) Arctic Scream's DEEP source, on the screen "Luovos boazu" (North Sami: a free reindeer, one that roams loose,
 * not tied nor gathered into the fences with the herd; the name chosen by the user; Qvigstad's older Markasami notes give
 * a broader luovas, standard orthography in print): a drone from below, calm, drawn out, no howl. A voice is four sine generators that
 * play into each other in a ring, each drifting slowly on its own (after the idea of Caravel's DRONE, bonszaimusic's
 * GPL-3.0 FM-1 firmware, itself after the coupled oscillators of a LYRA-8; written anew, none of its code):
 *
 *   four sines (the note, and below it as DEPTH turns) -> each phase-moved by the one before it (COUPLE) -> rounded
 *   (COUPLE: sine .. a soft cubic) -> x its own slow breath -> summed -> two one-pole low-passes (TONE)
 *
 *   DEPTH    the four's tuning: 0 all at the note (a slow chorus) .. 42 an octave under and a fifth over .. 85 two
 *            octaves under .. 127 two under and a minor second over the note (the dark rub); between, they glide.
 *            A generator under ~22 Hz plays an octave up (nothing below hearing). (2.2) Past it, CELL (128 .. 137),
 *            CELL SUB (138 .. 147), CELL 2 SUBS (148 .. 157): the four become one instrument played (CELL below)
 *   COUPLE   0 four pure sines .. 127 each phase-moved up to ~0.45 of a turn by its neighbour, rounder and rougher:
 *            warmth and growl, never a howl (the move is bounded; nothing feeds back into the pitch)
 *   DRIFT    each generator's slow wander, its own rate (~24 .. ~10 s round): up to ~12 cents, and its level breathing
 *            down to half: the sound turns over by itself
 *   TONE     the two low-passes, ~190 Hz (a far rumble) .. ~6 kHz
 * (2.2) CELL (after the idea of Caravel's drone cells, bonszaimusic; written anew, none of its code): the first note is
 * the anchor, generator 0, at the note (CELL), an octave under (SUB) or two (2 SUBS); the others start silent. Every
 * other note of the track while the anchor is on (held or latched) wakes the next generator, 1, 2, 3 and round again
 * (a free one first, else the one woken longest ago: its note forgets it): tuned to that note in a glide (~20 ms),
 * struck to the note's velocity in ~15 ms, then settling to three quarters of it; let go, that one fades out over the
 * track's RELEASE while the rest sound on. The anchor let go: the whole voice releases, as any note. A silent generator
 * moves nothing (COUPLE: each one's bend scaled by its level), so the rough intervals to the anchor rub by themselves.
 * The notes' side (arctic.c note_on, the audio ISR): cl_*; the renderer's (dp_block): dr_*, from dc_* by dc_req.
 * The state in the voice: ph[0..3] the phases; ph[4..7] each one's last output (low 16 bits) and its drift's phase (high
 * 16); s[0], s[1] the low-passes. Fixed point, no tables of its own (sine_i, formant.c's). */

#define DP_LV 12000                             /* a voice's level (Q15: its four sines and their subs in a chord, under SPACE's knee) */
#define DP_MIN ((uint32_t)((22ull << 32) / FS)) /* a generator's lowest (~22 Hz) */
static const uint16_t DP_RAT[4][4] = {          /* DEPTH's four tunings, each generator's ratio to the note (Q12) */
    {4096, 4096, 4096, 4096},                   /* the note, four times (their detunes apart) */
    {2048, 4096, 4096, 6144},                   /* an octave under, the note twice, a fifth over */
    {1024, 2048, 4096, 6144},                   /* two octaves under, one, the note, a fifth over */
    {1024, 2048, 4096, 4369}};                  /* two under, one, the note, a minor second over (16 / 15) */
static const int8_t DP_DET[4] = {-5, 2, -2, 5}; /* their own detunes (tune_f units: ~2 cents) */
#define DP_CELL 128                             /* (2.2) DEPTH from here: CELL, CELL SUB, CELL 2 SUBS (10 apart) */
#define DP_MAX 157
static int32_t dp_cell(int32_t d) { return d < DP_CELL ? 0 : d >= DP_MAX - 9 ? 3 : 1 + (d - DP_CELL) / 10; }   /* 0: not;
                                                 * 1 CELL, 2 SUB, 3 2 SUBS */

/* (2.2) CELL, the notes' side (the audio ISR's note handling): which note holds generator k (1..3) of voice v */
static uint8_t cl_id[NV][4], cl_src[NV][4], cl_root[NV][4], cl_held[NV], cl_next[NV];   /* (cl_held: bit k;
                                                 * cl_root: the note before its chord, its echo) */
static volatile uint8_t dc_note[NV][4], dc_vel[NV][4], dc_on[NV][4];    /* .. asked of the renderer, */
static volatile uint32_t dc_req[NV][4];         /* .. + 1 after (it acts on the last) */
static void cl_send(uint32_t v, uint32_t k, uint32_t note, uint32_t vel, int on)
{
    if (on) dc_note[v][k] = (uint8_t)note, dc_vel[v][k] = (uint8_t)vel;
    dc_on[v][k] = (uint8_t)(on != 0);
    dc_req[v][k]++;
}
static void cl_forget(uint32_t v)               /* voice v starts anew or is let go: its generators' notes let go */
{
    uint32_t k;
    for (k = 1; k < 4u; k++)
        if (cl_held[v] >> k & 1u) cl_send(v, k, 0, 0, 0);
    cl_held[v] = 0, cl_next[v] = 0;
}
/* .. the renderer's: each generator's level (Q15), the level it was struck to, its increment (gliding), its note */
static int32_t dr_lv[NV][4], dr_pk[NV][4];
static uint32_t dr_inc[NV][4], dr_seen[NV][4];
static uint8_t dr_note[NV][4], dr_st[NV][4];    /* (dr_st: 0 silent or fading, 1 struck, 2 settling) */
static int32_t dr_gw[NV][4], dr_yw[NV][4], dr_qw[NV];   /* (the last block's gains: each block glides from them, sample
                                                 * by sample, no steps heard) */

static void dp_begin(voice_t *v)
{
    uint32_t k, w = (uint32_t)(v - vc);
    for (k = 0; k < 4u; k++) {
        dr_lv[w][k] = dr_pk[w][k] = 0, dr_inc[w][k] = 0, dr_st[w][k] = 0, dr_gw[w][k] = dr_yw[w][k] = 0;
        dr_qw[w] = 0;
        v->ph[k] = k * 0x3C6EF372u;             /* (apart from the start: no click of four in phase) */
        v->ph[4u + k] = (k * 0x4000u + 0x1000u) << 16;   /* (their drifts a quarter apart, outputs 0) */
        v->s[k] = 0;
    }
}

static int32_t dp_tri(uint32_t ph16)            /* a triangle, -32768 .. 32767, a turn over 65536 */
{
    int32_t x = (int32_t)(ph16 & 0xFFFFu);
    return x < 32768 ? x * 2 - 32768 : 98303 - x * 2;
}

/* (2.2) CELL: generator k of voice v (w), a control step: what the notes asked, its level, its pitch (an increment) */
static uint32_t dp_cellf(voice_t *v, uint32_t w, uint32_t k)
{
    int32_t lv = dr_lv[w][k], pk;
    uint32_t q = dc_req[w][k], f;
    if (q != dr_seen[w][k]) {                   /* (the last asked: a note struck, or let go) */
        dr_seen[w][k] = q;
        if (dc_on[w][k]) {
            dr_note[w][k] = dc_note[w][k], dr_st[w][k] = 1;
            dr_pk[w][k] = dc_vel[w][k] ? dc_vel[w][k] * 128 : 32767;   /* (gen_vel's: 0 full, else x / 256) */
            if (!lv) dr_inc[w][k] = 0;          /* (from silence: at its pitch at once, no glide) */
        } else if (dr_st[w][k]) dr_st[w][k] = 0;
    }
    pk = dr_pk[w][k];
    if (dr_st[w][k] == 1) {                     /* (struck: up in ~15 ms) */
        lv += (pk - lv) >> 3;
        if (lv >= pk - (pk >> 5)) dr_st[w][k] = 2;
    } else if (dr_st[w][k] == 2) {              /* (settling to three quarters, over ~1 s) */
        lv += ((pk - (pk >> 2)) - lv) >> 10;
    } else if (lv) {                            /* (let go: out over the track's RELEASE) */
        int32_t d = (int32_t)(((uint32_t)lv * env_c[v->trk % NT].rel) >> 16);
        lv -= d > 0 ? d : 1;
        if (lv < 8) lv = 0;
    }
    dr_lv[w][k] = lv;
    f = vinc((int32_t)dr_note[w][k] * 16 + lfo_p16[v->trk % NT]);
    if (f > 0x60000000u) f = 0x60000000u;
    if (!dr_inc[w][k]) dr_inc[w][k] = f;
    else dr_inc[w][k] += (uint32_t)(((int32_t)(f - dr_inc[w][k])) / 24);   /* (the glide: ~20 ms) */
    return dr_inc[w][k];
}

static void dp_block(voice_t *v, const volatile int32_t *p, int32_t *mono, int32_t amp0, int32_t amp1)
{
    uint32_t w = (uint32_t)(v - vc);
    int32_t cm = dp_cell(clamp(p[0], 0, DP_MAX)), dep = clamp(p[0], 0, 127), cpl = clamp(p[1], 0, 127), dft = clamp(p[2], 0, 127), ton = clamp(p[3], 0, 127);
    int32_t pos = dep * 3 * 256 / 127, si = pos >> 8, sf = pos & 255, dmp = amp1 - amp0, i, k;
    int32_t pm = cpl * 464, ch = cpl * 258, b = clamp(900 + ton * ton * 18 / 10, 900, 30000);
    int32_t g[4], y[4], yl[4], l0 = v->s[0], l1 = v->s[1], gq = 8192;
    uint32_t inc[4], base = vinc(VP16(v)), ph[4];
    if (si > 2) si = 2, sf = 256;
    for (k = 0; k < 4; k++) {
        uint32_t d = v->ph[4 + k] >> 16;
        int32_t r = DP_RAT[si][k] + ((DP_RAT[si + 1][k] - DP_RAT[si][k]) * sf >> 8), t, u;
        uint32_t f;
        if (cm) r = 4096 >> (cm - 1);           /* (CELL: the anchor at the note, an octave or two under) */
        f = (base >> 12) * (uint32_t)r + ((base & 4095u) * (uint32_t)r >> 12);   /* (base x r, no 64-bit
                                                 * multiply: tools/check_mul64.py) */
        if (cm && k) f = dp_cellf(v, w, (uint32_t)k);   /* (CELL: generator k's own note, gliding) */
        d = (d + 2u + (uint32_t)k) & 0xFFFFu;   /* (the drift: ~0.04 .. ~0.1 Hz, each its own) */
        t = dp_tri(d), u = dp_tri(d + 16384u);
        if (f > 0x60000000u) f = 0x60000000u;
        f += (uint32_t)((int32_t)(f >> 12) * (DP_DET[k] + t * dft / 32768 * 28 / 127));   /* (its detune, its wander:
                                                 * ~12 cents) */
        inc[k] = f;
        while (inc[k] && inc[k] < DP_MIN) inc[k] <<= 1;
        g[k] = 32767 - (((u + 32768) * dft) >> 9);   /* (its breath: down to half) */
        yl[k] = 32768;
        if (cm && k) g[k] = (g[k] * dr_lv[w][k]) >> 15, yl[k] = dr_lv[w][k];   /* (CELL: its level; silent, it
                                                 * moves nothing) */
        y[k] = (int16_t)(v->ph[4 + k] & 0xFFFFu);
        v->ph[4 + k] = d << 16;
        ph[k] = v->ph[k];
    }
    if (cm)                                     /* (CELL: the anchor alone as loud as the four of the other DEPTHs, the
                                                 * more woken the less each: 2^29 / (2 + 0.6 x their levels), Q14) */
        gq = (int32_t)(0x20000000u / (uint32_t)(65536 + (((dr_lv[w][1] + dr_lv[w][2] + dr_lv[w][3]) * 19661) >> 15)));
    if (cm) {                                   /* (CELL: the generators' gains and the mix's glide over the block) */
        int32_t gs[4], ys[4], dg[4], dy[4], qs, dq;
        for (k = 0; k < 4; k++) {
            int32_t g0 = k ? dr_gw[w][k] : g[k], y0 = k ? dr_yw[w][k] : yl[k];
            gs[k] = g0 << CTL_LOG2, dg[k] = g[k] - g0, ys[k] = y0 << CTL_LOG2, dy[k] = yl[k] - y0;
            dr_gw[w][k] = g[k], dr_yw[w][k] = yl[k];
        }
        qs = (dr_qw[w] ? dr_qw[w] : gq) << CTL_LOG2, dq = gq - (dr_qw[w] ? dr_qw[w] : gq), dr_qw[w] = gq;
        for (i = 0; i < (int32_t)CTL; i++) {
            int32_t sum = 0, x[4];
            for (k = 0; k < 4; k++) {
                int32_t a;
                ph[k] += inc[k];
                gs[k] += dg[k], ys[k] += dy[k];
                int32_t a2, a3;
                a = sine_i(ph[k] + (uint32_t)(y[(k + 3) & 3] * pm));
                a += (((3 * a - (((a * a) >> 15) * a >> 15)) / 2 - a) * ch) >> 15;
                x[k] = a;
                /* (its octave, cos 2x, and its twelfth, sin 3x, made from it: a body a small speaker can play; a
                 * pure sine as low as the keys sit is not heard on one) */
                a2 = 32767 - ((a * a) >> 14);
                a3 = 3 * a - ((((a * a) >> 15) * a) >> 13);
                a = (a * 20000 + a2 * 9000 + a3 * 5500) >> 15;
                sum += (a * (gs[k] >> CTL_LOG2)) >> 15;
            }
            for (k = 0; k < 4; k++) y[k] = (x[k] * (ys[k] >> CTL_LOG2)) >> 15;
            qs += dq;
            sum = (sum * (qs >> CTL_LOG2)) >> 14;
            l0 += ((sum - l0) * b) >> 15;
            l1 += ((l0 - l1) * b) >> 15;
            mono[i] += mulq15(mulq15(clamp(l1, -32767, 32767), amp_at(amp0, dmp, i)), DP_LV);
        }
    } else for (i = 0; i < (int32_t)CTL; i++) {
        int32_t sum = 0, x[4];
        for (k = 0; k < 4; k++) {
            int32_t a;
            ph[k] += inc[k];
            a = sine_i(ph[k] + (uint32_t)(y[(k + 3) & 3] * pm));   /* (COUPLE: moved by the one before it) */
            a += (((3 * a - (((a * a) >> 15) * a >> 15)) / 2 - a) * ch) >> 15;   /* (rounded toward 1.5 x - 0.5 x^3) */
            x[k] = a;
            sum += (a * g[k]) >> 15;
        }
        for (k = 0; k < 4; k++) y[k] = x[k];
        sum >>= 2;
        l0 += ((sum - l0) * b) >> 15;           /* TONE */
        l1 += ((l0 - l1) * b) >> 15;
        mono[i] += mulq15(mulq15(clamp(l1, -32767, 32767), amp_at(amp0, dmp, i)), DP_LV);
    }
    for (k = 0; k < 4; k++) v->ph[k] = ph[k], v->ph[4 + k] |= (uint16_t)y[k];
    v->s[0] = l0, v->s[1] = l1;
}

static void dp_text(const volatile int32_t *p, uint32_t k, char *s)
{
    static const char *const SET[4] = {"UNISON", "SUB, FIFTH", "TWO SUBS", "DARK RUB"};
    static const char *const CELL[3] = {"CELL", "CELL SUB", "CELL 2 SUBS"};
    int32_t v = clamp(p[k], 0, k ? 127 : DP_MAX);
    if (k == 0u && v >= DP_CELL) { put_s(s, CELL[dp_cell(v) - 1]); return; }
    if (k == 0u) {
        int32_t pos = v * 3 * 256 / 127, n = (pos + 128) >> 8;
        if (pos - n * 256 > -40 && pos - n * 256 < 40) { put_s(s, SET[n]); return; }
    }
    if (k == 1u && v == 0) { put_s(s, "PURE"); return; }
    put_s(put_u(s, (uint32_t)(v * 100 / 127)), "%");
}

static const engine_t DEEP_ENGINE = {"Luovos boazu", {"DEPTH", "COUPLE", "DRIFT", "TONE"}, {DP_MAX, 127, 127, 127},
                                     dp_begin, dp_block, dp_text};
