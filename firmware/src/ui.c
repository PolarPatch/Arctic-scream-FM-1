/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 GR!MM */
/* Arctic Scream's screens, after the concept designs (docs/ui-concept, the .dc.html files, drawn there at 2x: here every size and place
 * halved). Plain pixels, five greys and one accent, the pixfont (Press Start 2P at its 8 px grid, SIL OFL 1.1:
 * firmware/gen/arctic_pixfont.h, tools/gen_pixfont.py) at 8 px and, for values and big numbers, 16 px.
 *   the frame, every page: the header (the top 24 px: an accent block with the button, a dark bar with the page and the
 *   track on the left and the page's number or a state on the right); the picture (24 .. 164: that page's pixel art,
 *   on a grid of 54 x 30 cells of 4 px from (12, 40), a caption line at y 31); four slabs (165 .. 236), one a knob:
 *   its label, 8 segments (light: filled), its value (16 px up to 3 characters, else 8 px)
 *   pages not built yet: the frame, their slabs named with empty bars and "---", NOT BUILT YET in the picture
 *   moving: the boot screen and HOME's picture, a frame every UI_ANIM_MS, only what moved drawn (ui_boot_frame,
 *   ui_home_frame; the audio ISR leaves its peaks in vis_pk, vis_lr and its waves in sc_buf)
 * Drawn in regions (the header, the picture, each slab) into the canvas, a strip at a time (gfx.c: 240 x 64), and only
 * when what they show changes; the picture at most every UI_PIC_MS while a knob turns. Main loop only. */

#include "arctic_pixfont.h"

#define UI_K RGB(0x06, 0x04, 0x10)              /* the palette, arctic night (after PolarPatch BlueWatch's cyberpunk theme):
                                                 * black (the background), */
#define UI_D0 RGB(0x16, 0x22, 0x2e)             /* dark */
#define UI_M0 RGB(0x45, 0x60, 0x6e)             /* mid */
#define UI_L0 RGB(0x7f, 0xa8, 0xb8)             /* light */
#define UI_W RGB(0xea, 0xf6, 0xfa)              /* white */
static uint32_t ui_force;                       /* (2.0: everything drawn again: back from GUOVSSAHAS; 2.2.1: 2, only
                                                 * for the screen mirror: what clears the screen goes to it alone, the
                                                 * panel keeps its pixels, so it does not flash) */
static uint16_t ui_d = UI_D0, ui_m = UI_M0, ui_l = UI_L0;   /* dark, mid, light as the page is drawn: tinted on ENV,
                                                 * LFO, EDIT and SEQ (ui_tint) */
#define UI_D ui_d
#define UI_M ui_m
#define UI_L ui_l
static const uint16_t UI_ACCENTS[4] = {RGB(0x22, 0xd3, 0xee), RGB(0x3f, 0xb9, 0x50), RGB(0xa7, 0x8b, 0xfa),
                                       RGB(0xff, 0x1a, 0x8c)};   /* ice (the default), aurora, violet, plasma (SYSTEM;
                                                 * BlueWatch's cyan, green, violet, magenta);
                                                 * also the four tracks' colours on HOME and the boot screen */
static uint16_t ui_acc = RGB(0x22, 0xd3, 0xee); /* the accent (as the page is drawn) */
static uint16_t ui_acc_user = RGB(0x22, 0xd3, 0xee);   /* .. COLOUR's (SYSTEM) */
static uint16_t ui_hd = RGB(0x22, 0xd3, 0xee);  /* the header's block */
/* BlueWatch's colours (its cyberpunk accents, its charts' colours), and only them */
#define BW_CYAN RGB(0x22, 0xd3, 0xee)
#define BW_MAGENTA RGB(0xff, 0x1a, 0x8c)
#define BW_AMBER RGB(0xff, 0xcb, 0x47)
#define BW_VIOLET RGB(0xa7, 0x8b, 0xfa)
#define BW_GREEN RGB(0x3f, 0xb9, 0x50)
#define BW_BLUE RGB(0x4f, 0x8c, 0xff)
#define BW_PERIWINKLE RGB(0x7c, 0x8c, 0xf8)
#define BW_TEAL RGB(0x3f, 0xb9, 0xa5)
#define BW_GOLD RGB(0xd9, 0xa4, 0x41)
#define BW_LAVENDER RGB(0xb0, 0x83, 0xc9)
#define BW_ROSE RGB(0xe0, 0x70, 0x7a)
#define BW_PINK RGB(0xf4, 0x72, 0xb6)
#define BW_SKY RGB(0x4f, 0xb3, 0xe8)
/* each knob its colour, on every page: its slab's bars and value, and what it moves in the picture */
static const uint16_t UI_KC[4] = {BW_PERIWINKLE, BW_TEAL, BW_AMBER, BW_PINK};
#define UI_PIC_MS 40u                           /* the picture redrawn at most this often */
#define UI_BAT_W 16                             /* the header's battery (and its tip) */
#define UI_BOOT_MS 5600u                        /* the boot screen this long */
#define UI_ANIM_MS 55u                          /* a frame of the moving pictures (the boot screen, HOME): ~18 a second */
#define PX0 12                                  /* the picture grid: 54 x 30 cells of 4 px from (PX0, PY0) */
#define PY0 40

/* ---- drawing in screen coordinates into a strip of a region */
static int32_t ui_ox;                           /* the region's left edge (cv_oy: its strip's top) */
static uint32_t ui_k;                           /* (the slab being drawn) */
static void ui_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { cv_rect(x - ui_ox, y, w, h, c); }
static void ui_cell(int32_t x, int32_t y, uint16_t c) { ui_rect(PX0 + x * 4, PY0 + y * 4, 4, 4, c); }
static int32_t ui_text(int32_t x, int32_t y, const char *s, int32_t sc, uint16_t c)   /* pixfont x sc; the end */
{
    for (; *s; s++, x += 8 * sc) {
        uint32_t ch = (uint8_t)*s, r, b;
        const uint8_t *g = PIXFONT[(ch >= 32u && ch < 127u ? ch : '?') - 32u];
        for (r = 0; r < 8u; r++)
            for (b = 0; b < 8u; b++)
                if (g[r] & (0x80u >> b))
                    ui_rect(x + (int32_t)b * sc, y + (int32_t)r * sc, sc, sc, c);
    }
    return x;
}
static int32_t ui_text_n(int32_t x, int32_t y, const char *s, int32_t adv, uint16_t c)   /* pixfont, adv px a letter */
{
    char one[2] = {0, 0};
    for (; *s; s++, x += adv) one[0] = *s, ui_text(x, y, one, 1, c);
    return x;
}
static int32_t ui_len(const char *s) { int32_t n = 0; while (s[n]) n++; return n; }
static void ui_region(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t bg, void (*f)(void))
{
    int32_t rows = (int32_t)(CV_MAX / (uint32_t)w), y0, hh;
    for (y0 = y; y0 < y + h; y0 += rows) {
        hh = y + h - y0 < rows ? y + h - y0 : rows;
        cv_begin((uint32_t)w, (uint32_t)hh, bg);
        ui_ox = x;
        cv_oy = -y0;
        if (f) f();
        cv_oy = 0;
        cv_blit((uint32_t)x, (uint32_t)y0);
    }
}
static uint32_t ui_rnd_s;                       /* the concepts' random: (s 9301 + 49297) mod 233280 */
static uint32_t ui_rnd(uint32_t n) { ui_rnd_s = (ui_rnd_s * 9301u + 49297u) % 233280u; return ui_rnd_s * n / 233280u; }
static char *ui_note(char *s, uint32_t n)       /* a MIDI note's name: "C4", "C#4" (60 = C4) */
{
    static const char NN[12][3] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    int32_t o = (int32_t)(n / 12u) - 1;
    s = put_s(s, NN[n % 12u]);
    if (o < 0) return put_u(put_s(s, "-"), (uint32_t)-o);
    return put_u(s, (uint32_t)o);
}
static char *ui_3(char *s, uint32_t v) { s[0] = (char)('0' + v / 100u % 10u), s[1] = (char)('0' + v / 10u % 10u), s[2] = (char)('0' + v % 10u), s[3] = 0; return s + 3; }
static uint32_t ui_pc(int32_t v) { return ((uint32_t)clamp(v, 0, 127) * 100u + 63u) / 127u; }

/* a source's short name (the HOME slabs: "T2 FM") */
static const char *const SRC_CODE[NENG] = {"VA", "FM", "SA", "VO", "WH", "PH", "PD", "HW", "BI", "JI", "DP"};

/* ---- the header */
static char ui_hb[12], ui_hl[24], ui_hr[12];    /* the button, the left, the right */
static int32_t ui_bat;                          /* the battery as the header shows it (beside the tempo): bat_lvl x 2 +
                                                 * its blink (lowest: on, off), -1 none */
static void ui_head_text(void)
{
    const page_t *P = &PAGES[page];
    uint32_t p, n = 0, i = 0;
    char *e = ui_hl;
    put_s(ui_hb, BTN_NAME[P->btn]);
    *e = 0;
    if (!same(P->name, BTN_NAME[P->btn]))
        e = put_s(e, page == PG_PATTERN ? "PATTERN A" : P->name);
    if (page == PG_HOME) {                      /* HOME: the track and its sound ("T1 POLAR NIGHT": the one PRESETS or
                                                 * SOUNDS loaded or the editor named, its source still the sound's;
                                                 * else its source), cut to fit beside the tempo and the battery */
        e = put_s(put_u(put_s(e, "T"), sel + 1u), " ");
        if (trk_sname(sel, e) == e) put_s(e, ENGINES[sel_eng()]->name);
    } else if (P->own) {                        /* the track and its source: "T1 VA" */
        if (e != ui_hl) e = put_s(e, " ");
        e = put_s(put_u(put_s(e, "T"), sel + 1u), " ");
        put_s(e, ENGINES[sel_eng()]->name);
        if (ui_len(ui_hl) > 20 - ui_len(ui_hb))   /* (2.1.6: a name of two words too long here, "Luovos boazu": its
                                                 * first, "Luovos") */
            for (char *c = e; *c; c++)
                if (*c == ' ') { *c = 0; break; }
        if (trk[sel].chord || trk[sel].arp) {   /* chord mode, ARP on: CHORD, ARP after the track (no room: in the
                                                 * source's place, shorter if need be) */
            const char *tg = trk[sel].chord && trk[sel].arp ? "CHORD ARP" : trk[sel].chord ? "CHORD" : "ARP";
            int32_t room = 20 - ui_len(ui_hb);  /* (characters before the right side's) */
            if (ui_len(ui_hl) + 1 + ui_len(tg) <= room) put_s(put_s(ui_hl + ui_len(ui_hl), " "), tg);
            else put_s(e, (int32_t)(e - ui_hl) + ui_len(tg) <= room || !trk[sel].chord || !trk[sel].arp ? tg : "CH+ARP");
        }
    }
    if (P->btn == BTN_SEL)                      /* (Scale: the chord mode, the track on the right) */
        put_s(ui_hl, page == PG_CHORD ? (trk[sel].chord ? "CHORD ON" : "CHORD OFF") : trk[sel].chord ? "SCALE CHORD" : "SCALE");
    for (p = 0; p < NPAGE; p++)                 /* its number in the button's round: "1/2" */
        if (PAGES[p].btn == P->btn && pg_on(p)) {
            n++;
            if (pg_on(page) && pg_key(p) <= pg_key(page)) i++;
        }
    if (save_held) {                            /* SAVE held: the slots, "SLOTS A B - D" (- empty) */
        char *q = put_s(ui_hl, "SLOTS");
        for (p = 0; p < 4u; p++) *q++ = ' ', *q++ = slot_used(p) ? (char)('A' + p) : '-';
        *q = 0;
    }
    if (sv_wait && fm1_ms - sv_said < SV_SAY_MS)   /* (a save waits: a voice sounds, a latched note; said ~2 s) */
        put_s(ui_hl, "SAVES WHEN SILENT");
    if (fm1_ms < hd_until) put_s(ui_hl, hd_msg);   /* (a moment: SAVED, LOADED, a sound's name) */
    if (learn_st) put_s(ui_hl, learn_st == 1u ? "TURN A KNOB" : "MOVE A CC");   /* (MIDI LEARN, till it ends) */
    if (as_err) put_s(ui_hl, "SAVE ERROR: RETRYING");

    if (page == PG_SOUNDS) put_u(put_s(ui_hr, "T"), sel + 1u);   /* (Save: the track) */
    else if (page == PG_PROJECTS) ui_hr[0] = (char)('A' + (slot_cur & 3)), ui_hr[1] = 0;   /* (the slot in use) */
    else if (ge_freeze && P->btn == BTN_FX) put_s(ui_hr, "FREEZE");
    else if (page == PG_GRID) put_s(put_u(ui_hr, (uint32_t)seq_steps(&seq[sel])), " ST");   /* (Seq: the steps) */
    else if (page == PG_HOME) tempo_text(ui_hr, "> ");   /* (Main: the tempo; a MIDI clock's: "EXT 120.4") */
    else if (P->btn == BTN_SEL) put_u(put_s(ui_hr, "T"), sel + 1u);
    else if (page == PG_ARP) put_s(ui_hr, trk[sel].latch ? "LATCH" : "");   /* (Arp: LATCH, if on) */
    else if (page == PG_SYSTEM || page == PG_SYS2 || page == PG_SYS3 || page == PG_SYS4) put_s(ui_hr, "V" APP_VER);   /* (System: the
                                                 * version) */
    else if (page == PG_FMALGO || page == PG_FMOP) put_u(put_s(ui_hr, "OP "), (uint32_t)clamp(fm_op, 0, 5) + 1u);   /* (EditFM:
                                                 * the operator) */
    else if (page == PG_SONG) put_u(put_s(put_u(ui_hr, (uint32_t)song_cur() + 1u), "/"), song_length());   /* (Song: the
                                                 * step, the chain's length) */
    else if (!i) put_s(ui_hr, "HOLD");
    else put_u(put_s(put_u(ui_hr, i), "/"), n);
    ui_bat = page == PG_HOME && bat_lvl >= 0 ? bat_lvl * 2 + (bat_lvl == 0 && (fm1_ms / 500u & 1u)) : -1;   /* (the
                                                 * battery: where the tempo shows) */
    if (song_mode != SM_OFF) {                  /* a song MODE: SONG, SONG LOOP on every page (the left cut short to
                                                 * fit) */
        int32_t room = (232 - 8 * (int32_t)ui_len(SONG_MODE_NAME[song_mode]) - 8 - 21 - 8 * ui_len(ui_hb)) / 8;
        put_s(ui_hr, SONG_MODE_NAME[clamp(song_mode, 0, NSONGMODE - 1)]);
        if (room >= 0 && ui_len(ui_hl) > room) ui_hl[room] = 0;
        ui_bat = -1;                            /* (no tempo: no battery) */
    }
    {                                           /* the left fits beside the right (the battery, the tempo); a message
                                                 * that does not: the right side gives way while it shows; then cut */
        int32_t x0 = 3 + 10 + 8 * ui_len(ui_hb) + 3 + 5, rw = 8 * ui_len(ui_hr) + (ui_bat >= 0 ? UI_BAT_W + 4 : 0), room;
        int msg = fm1_ms < hd_until || (sv_wait && fm1_ms - sv_said < SV_SAY_MS) || as_err || learn_st || save_held;
        room = (232 - (rw ? rw + 8 : 0) - x0) / 8;
        if (msg && ui_len(ui_hl) > room) ui_hr[0] = 0, ui_bat = -1, room = (232 - x0) / 8;
        if (room >= 0 && ui_len(ui_hl) > room) ui_hl[room] = 0;
    }
}
static void ui_bat_draw(int32_t x, int32_t y)   /* the battery, 16 x 8: an outline, 4 bars (the lowest one, in the
                                                 * accent, blinks), or a bolt (USB power) */
{
    static const char *const BOLT[6] = {"..##", ".##.", "####", ".##.", "##..", "#..."};
    int32_t l = ui_bat / 2, i, j;
    ui_rect(x, y, 14, 8, UI_M), ui_rect(x + 1, y + 1, 12, 6, UI_K), ui_rect(x + 14, y + 2, 2, 4, UI_M);
    if (l == 4) {
        for (j = 0; j < 6; j++)
            for (i = 0; i < 4; i++)
                if (BOLT[j][i] == '#') ui_rect(x + 5 + i, y + 1 + j, 1, 1, UI_L);
        return;
    }
    for (i = 0; i <= l; i++)                    /* (level 0 .. 3: 1 .. 4 bars) */
        if (l || !(ui_bat & 1)) ui_rect(x + 2 + 3 * i, y + 2, 2, 4, l ? UI_L : ui_acc);
}
static void ui_head_draw(void)
{
    int32_t bw = 10 + 8 * ui_len(ui_hb), bx = 3 + bw + 3;
    ui_rect(3, 3, bw, 18, ui_hd);
    ui_text(8, 8, ui_hb, 1, UI_K);
    ui_rect(bx, 3, 237 - bx, 18, UI_D0);
    ui_text(bx + 5, 8, ui_hl, 1, UI_L0);
    ui_text(232 - 8 * ui_len(ui_hr), 8, ui_hr, 1, UI_M0);
    if (ui_bat >= 0) ui_bat_draw(232 - 8 * ui_len(ui_hr) - (ui_len(ui_hr) ? 4 : 0) - UI_BAT_W, 8);
}

/* ---- the slabs: KNOB 1..4 of the page */
typedef struct { char lab[12], val[12]; uint8_t fill, acc, dim; } slab_t;
static slab_t ui_sl[4], ui_slab_shown[4];
static const char *const LONG_LAB[][2] = {
    {"RESONANCE", "RES"}, {"POSITION", "POS"}, {"AMOUNT", "AMT"}, {"DETUNE", "DTUNE"}, {"DRAWBARS", "BARS"},
    {"STRUCTURE", "STRUCT"}, {"SATURATION", "SAT"},
    {"DESTINATION", "DEST"}, {"PRE-DELAY", "PREDLY"}, {"FEEDBACK", "FDBK"}, {"CHORD TYPE", "CHORD"},
    {"MIDI CHANNEL", "MIDI"}, {"SCREEN OFF", "SCREEN"}, {"CATEGORY", "CAT"}, {"DIVISION", "DIV"},
    {"PLAY MODE", "PLAY"}, {"DLY SEND", "DLY"}, {"REV SEND", "REV"}, {"GRAIN SEND", "GRAIN"}, {"ATTACK", "ATK"},
    {"DECAY", "DEC"}, {"SUSTAIN", "SUS"}, {"RELEASE", "REL"}, {"DENSITY", "DENS"}, {"SCATTER", "SCAT"},
    {"REVERSE", "REV"}, {"SECTION", "SECT"}, {"PATTERN", "PATT"}, {"REPEATS", "REPEAT"}, {"OCTAVES", "OCTAVE"},
    {"RATCHET", "RATCH"}, {"VOICING", "VOICNG"}, {"CHANCE", "CHNC"}, {"ACTION", "DO"}, {"MIDI LEARN", "LEARN"},
    {"SEQ MIDI OUT", "SEQOUT"}, {"TRK CUTOFF", "TRKCUT"}, {"PICTURE", "PIC"},
};
static void ui_label(char *d, const char *s)    /* a knob's name on a slab (at most 6 characters: 48 px) */
{
    uint32_t i;
    for (i = 0; i < sizeof LONG_LAB / sizeof LONG_LAB[0]; i++)
        if (same(s, LONG_LAB[i][0])) { put_s(d, LONG_LAB[i][1]); return; }
    for (i = 0; i < 6u && s[i]; i++) d[i] = s[i];
    d[i] = 0;
}
static void ui_squeeze(char *d, const char *s)  /* a text value on a slab: capitals, no spaces, at most 6 characters */
{
    uint32_t n = 0;
    for (; *s && n < 6u; s++)
        if (*s != ' ') d[n++] = (char)(*s >= 'a' && *s <= 'z' ? *s - 32 : *s);
    d[n] = 0;
}
static char *ui_time(char *s, uint32_t q16)     /* ms (Q16): "5MS", "120MS", "1.5S", "12S" */
{
    uint32_t ms = (q16 + 32768u) >> 16;
    if (ms < 995u) return put_s(put_u(s, ms), "MS");
    if (ms < 9950u) {
        ms = (ms + 50u) / 100u;
        s = put_u(s, ms / 10u);
        *s++ = '.';
        *s++ = (char)('0' + ms % 10u);
        return put_s(s, "S");
    }
    return put_s(put_u(s, (ms + 500u) / 1000u), "S");
}
static void perform_slab(uint32_t k, slab_t *S)   /* PERFORM: FILT (the low-pass's cutoff; "H": the high-pass's), REV,
                                                 * ECHO (THROW on), PITCH (TAPE's semitones; BACK, STUT) */
{
    int32_t v;
    switch (k) {
    case 0:
        if (pf_hc > 0 && pf_lc >= (127 << 8)) S->val[0] = 'H', ui_3(S->val + 1, (uint32_t)(pf_hc >> 8));
        else ui_3(S->val, (uint32_t)(pf_lc >> 8));
        S->fill = (uint8_t)(((pf_hc > 0 && pf_lc >= (127 << 8) ? pf_hc : pf_lc) >> 8) * 8 / 127);
        return;
    case 1: case 2:
        v = (int32_t)(pf_held >> (k == 1u ? PF_REV : PF_ECHO) & 1u);
        put_s(S->val, v ? "ON" : "OFF"), S->fill = (uint8_t)(v * 8), S->acc = (uint8_t)v;
        return;
    default:
        if (pf_cur == PR_BACK || pf_cur == PR_STUT) { put_s(S->val, pf_cur == PR_BACK ? "BACK" : "STUT"); S->fill = 4; return; }
        v = perform_semis();
        if (v <= -99) put_s(S->val, "STOP");
        else S->val[0] = v < 0 ? '-' : '+', S->val[1] = (char)('0' + (-v) / 10 % 10), S->val[2] = (char)('0' + (-v) % 10),
             S->val[3] = 0;
        S->fill = (uint8_t)(v <= -99 ? 0 : clamp(4 + v / 12, 0, 4));
        return;
    }
}
static void lock_slab(uint32_t k, slab_t *S)    /* SEL held on SEQ's pages: the source's knob k, the selected step's
                                                 * lock (in the accent), else the knob's value */
{
    const seq_step_t *st = &seq[sel].pat[clamp(seq[sel].cur, 0, SEQ_NPAT - 1)].st[clamp(seq[sel].cursor, 0, SEQ_N - 1)];
    const engine_t *E = sel_engine();
    int32_t pv[4], j, mx = E->max[k];
    char t[32];
    for (j = 0; j < 4; j++) pv[j] = st->lmask >> j & 1u ? st->lv[j] : trk[sel].p[sel_eng()][j];
    ui_label(S->lab, E->knob[k]);
    S->fill = (uint8_t)((clamp(pv[k], 0, mx) * 8 + mx / 2) / (mx ? mx : 1));
    S->acc = (uint8_t)(st->lmask >> k & 1u);
    if (mx <= 24) { E->text(pv, k, t); ui_squeeze(S->val, t); }
    else ui_3(S->val, ui_pc(pv[k]));
}
static char *fm_ratio_text(char *s, uint32_t i)   /* operator i's ratio, RATIO (0: 0.5) times 1 + FINE / 100: "2.00",
                                                 * "14.1" */
{
    uint32_t c = (uint32_t)clamp(trk[sel].fmo[i][FO_RATIO], 0, 31), r = (c ? c * 100u : 50u) *
                 (100u + (uint32_t)clamp(trk[sel].fmo[i][FO_FINE], 0, 99)) / 100u;
    s = put_u(s, r / 100u);
    *s++ = '.';
    if (r >= 1000u) { *s++ = (char)('0' + r / 10u % 10u); *s = 0; return s; }
    *s++ = (char)('0' + r / 10u % 10u), *s++ = (char)('0' + r % 10u), *s = 0;
    return s;
}
static void ui_slab_make(uint32_t k, slab_t *S)
{
    volatile int32_t *p = knob_look(page, k);
    const char *name = knob_name(page, k);
    int32_t v = p ? *p : 0, mx = knob_max(page, k), md = (int32_t)phys_model(trk[sel].p[ENG_PHYS]);
    uint32_t eng = sel_eng();
    char t[32];
    S->acc = S->dim = 0;
    S->val[0] = 0;
    ui_label(S->lab, name[0] ? name : "-");
    if (page == PG_GRID && k == 3u) put_s(S->lab, "LEN");
    if (page == PG_DRONE) put_s(S->lab, name);  /* (the Sami names whole: up to 8, narrower, ui_slab_draw) */   /* (Seq's; SAMPLE keeps its LENGTH) */
    if (!PAGES[page].built) {                   /* (named, nothing behind it yet) */
        S->fill = 0;
        S->dim = 1;
        if (name[0]) put_s(S->val, "---");
        return;
    }
    if (page == PG_PERFORM) { perform_slab(k, S); return; }   /* (what the tricks do, no knobs) */
    if (PAGES[page].btn == BTN_SEQ && sel_held) { S->dim = 0; lock_slab(k, S); return; }   /* (the step's locks) */
    if (!p) { S->fill = 0; if (page == PG_PROJECTS) put_s(S->val, "-"); return; }   /* ("-": no knob there) */
    S->fill = (uint8_t)((clamp(v, 0, mx) * 8 + mx / 2) / (mx ? mx : 1));
    if (page == PG_GRID && k == 0u && v) S->fill = (uint8_t)(1 + (v - 1) * 7 / 126);   /* (a note: at least 1) */
    switch (page) {
    case PG_SOUND:
        if (eng == ENG_PHYS && k == 1u) put_s(S->lab, md == PM_MEMB ? "HARM" : md == PM_SYMP ? "CHORD" : "STRUCT");
        if (eng == ENG_PHYS && k == 3u) put_s(S->lab, md == PM_MEMB ? "BEND" : md == PM_SYMP ? "BUZZ" : "BOW");
        if (eng == ENG_SAMPLE && k == 0u) { put_u(S->val, (uint32_t)v + 1u); return; }   /* (the name: the caption) */
        if (eng == ENG_VA && k == 0u) { put_s(S->val, v == WAVE_SUPER ? "SUPER" : v == WAVE_SQR ? "SQR" : "SAW"); return; }
        if (eng == ENG_DEEP && k == 0u && v >= DP_CELL) {   /* (2.2: CELL's three, the caption says them whole) */
            int32_t c = dp_cell(v);
            put_s(S->val, c == 1 ? "CELL" : c == 2 ? "SUB" : "2SUB");
            return;
        }
        if (eng == ENG_PHYS && k == 0u) { put_s(S->val, md == PM_MEMB ? "MEMB" : md == PM_SYMP ? "SYMP" : N_PHYS_MODEL[md]); return; }
        if (mx <= 24 || (eng == ENG_SAMPLE && k == 2u) || (eng == ENG_VOICE && k == 0u) ||
            (eng == ENG_PHYS && k == 1u && md == PM_SYMP)) {   /* (the source's own words) */
            sel_engine()->text(trk[sel].p[eng], k, t);
            ui_squeeze(S->val, t);
            return;
        }
        ui_3(S->val, ui_pc(v));
        return;
    case PG_SOURCE:
        if (k == 2u) { ui_3(S->val, ui_pc(v)); return; }   /* (2.2.1) MORPH */
        put_s(S->val, k ? (v ? "ON" : "OFF") : ENGINES[clamp(v, 0, NENG - 1)]->name);
        for (char *c = S->val; !k && *c; c++)   /* (2.1.6: "Luovos boazu" in the knob: "Luovos") */
            if (*c == ' ') { *c = 0; break; }
        return;
    case PG_SYSTEM:                             /* COLOUR, MIDI ("ALL": ALL > SEL; "CH5>S": CH 5 > SEL), TUNE, SCREEN
                                                 * OFF ("NVR": full) */
        if (k == 0u) S->fill = (uint8_t)((v + 1) * 8 / 5), put_s(S->val, COL_NAME[clamp(v, 0, 4)]);
        else if (k == 1u) {
            if (v > MCH_ALL) put_s(put_u(put_s(S->val, "CH"), (uint32_t)(v - MCH_ALL)), ">S");
            else if (v == MCH_ALL) put_s(S->val, "ALL");
            else mch_text(S->val, v);
        }
        else if (k == 2u) S->fill = (uint8_t)((clamp(v, -50, 50) + 50) * 8 / 100), tune_text(S->val, v);
        else if (v == SCR_AUR) S->fill = 8, put_s(S->val, "GUOVS");   /* (2.0: the northern lights) */
        else if (v == SCR_PIC) S->fill = 8, put_s(S->val, "GOVVA");   /* (2.2: the moving picture) */
        else if (v == SCR_NORD) S->fill = 8, put_s(S->val, "GUOV2");   /* (2.2: GUOVSAGIS, nordlys.c) */
        else if (v == SCR_PERS) S->fill = 8, put_s(S->val, "BARRU");   /* (2.2: BARRU, nordlys.c) */
        else if (v) S->fill = (uint8_t)(2 * v), put_s(put_u(S->val, SCR_S[clamp(v, 0, NSCR - 1)] / 60u), "M");
        else S->fill = 8, put_s(S->val, "NVR");
        return;
    case PG_SYS2:                               /* MIDI LEARN, SEQ MIDI OUT, SAMPLES, CLOCK ("I+OUT": INT+OUT) */
        if (k == 3u) { put_s(S->val, v == CK_OUT ? "I+OUT" : CK_NAME[clamp(v, 0, CK_N - 1)]); return; }
        put_s(S->val, k == 2u ? (v ? SMP_FACT_N ? "RESTORE" : "CLEAR" : "KEEP") : k ? (v ? "ON" : "OFF") :
              v == LEARN_CLEAR ? "CLEAR" : LEARN_NAME[clamp(v, 0, 2)]);
        return;
    case PG_NET:                                /* (2.1.9) WIFI: OFF, JOIN, "HOTSPT"; LINK, BLUETOOTH: ON, OFF */
        put_s(S->val, k == 0u ? (v == NW_HOTSPOT ? "HOTSPT" : NW_NAME[clamp(v, 0, NNW - 1)]) : v ? "ON" : "OFF");
        return;
    case PG_SYS4:                               /* (2.2) SOUND: (2.1.4) "AUTO", "PHONES", "SPKR"; HELP: ON, OFF */
        put_s(S->val, k == 0u ? (v == 2 ? "SPKR" : v ? "PHONES" : "AUTO") : k == 2u ? (v == 2 ? "V+P" : v ? "VEL" : "OFF") :
              v ? "ON" : "OFF");
        return;
    case PG_SYS3:                               /* LATCH: FROM SOUND, ALWAYS OFF; USB LEVEL: -12DB .. +24DB;
                                                 * (1.5.2) MOD OUT: OFF, ON */
        if (k == 1u) {                      /* (2.2: SPK OFF says itself; its level on the page above) */
            if (v > (int32_t)USB_LMAX) put_s(S->val, "SPK OFF"); else usb_db(S->val, v, "");
            return;
        }
        if (k == 2u) { put_s(S->val, v ? "ON" : "OFF"); return; }
        if (k == 3u) { put_s(S->val, PC_NAME[clamp(v, 0, NPC - 1)]); return; }   /* (2.1: PICTURE) */
        put_s(S->val, v ? "OFF" : "SOUND");
        return;
    case PG_SOUNDS:
        if (k == 0u) { ui_3(S->val, (uint32_t)v + 1u); return; }
        if (k == 1u) { ui_squeeze(S->val, CAT_NAME[clamp(v, 0, NCAT - 1)]); return; }
        if (k == 2u) { put_s(S->val, v ? ENGINES[clamp(v - 1, 0, NENG - 1)]->name : "ALL"); return; }
        put_s(S->val, SV_ACT[clamp(v, 0, 2)]);
        return;
    case PG_SCALE: put_s(S->val, k == 2u ? TN_SHORT[clamp(v, 0, NTUNING - 1)] : k ? SC_SHORT[clamp(v, 0, NSCALE - 1)] :
                                     SC_NOTE[clamp(v, 0, 11)]); return;
    case PG_SONG:
        if (k == 0u || k == 2u) {               /* SECTION, REPEATS: "03" */
            v = clamp(v + (k ? 0 : 1), 1, 16);
            S->val[0] = (char)('0' + v / 10), S->val[1] = (char)('0' + v % 10), S->val[2] = 0;
        } else if (k == 1u) {                   /* PATTERN: A..D, END */
            if (v >= SONG_END) put_s(S->val, "END");
            else S->val[0] = (char)('A' + clamp(v, 0, 3)), S->val[1] = 0;
        } else
            put_s(S->val, SONG_MODE_SHORT[clamp(v, 0, NSONGMODE - 1)]);
        return;
    case PG_LFO:
        if (k == 0u) lfo_rate_text(S->val, v, "");
        else if (k == 1u) ui_3(S->val, (uint32_t)clamp(v, 0, 100));
        else if (k == 2u) ui_label(S->val, lfo_dest_name(v));
        else put_s(S->val, LFO_SHAPE_SHORT[clamp(v, 0, NLFOSHAPE - 1)]);
        return;
    case PG_JIEHKKI:                            /* (2.0) LENGTH, DRIFT %, RUOHCAT %, START */
        if (k == 0u) put_s(S->val, JK_LEN_NAME[clamp(v, 0, JK_NLEN - 1)]);
        else if (k < 3u) ui_3(S->val, (uint32_t)clamp(v, 0, 100));
        else put_s(S->val, v >= JK_ALWAYS ? "ALWAYS" : v ? "ON" : "OFF");   /* (2.2: ALWAYS) */
        return;
    case PG_DRIFT:                              /* (2.1.8) AMOUNT ("OFF"), PACE, WANDER, DISTANCE % */
        if (k == 0u && v <= 0) put_s(S->val, "OFF");
        else ui_3(S->val, (uint32_t)clamp(v, 0, 100));
        return;
    case PG_TIDE:                               /* (2.1.4) TIDE ("SOME"), DEPTH %, GUARD %, NOW */
        if (k == 0u) put_s(S->val, TD_SHORT[clamp(v, 0, TD_NMODE - 1)]);
        else if (k == 3u) put_s(S->val, v ? "OUT" : "IN");
        else ui_3(S->val, (uint32_t)clamp(v, 0, 100));
        return;
    case PG_JAHKI:                              /* (2.2) YEAR, SEASON ("G.GEAS"), DEPTH %, SKY */
        if (k == 0u) put_s(S->val, YR_LEN_NAME[clamp(v, 0, YR_NLEN - 1)]);
        else if (k == 1u) put_s(S->val, YR_SHORT[clamp(v, 0, YR_NS - 1)]);
        else if (k == 2u) ui_3(S->val, (uint32_t)clamp(v, 0, 100));
        else put_s(S->val, v ? "ON" : "OFF");
        return;
    case PG_RUOHCAT:                            /* (2.0) AMOUNT %, SAMPLE ("S1", "ALL"), SHARE %, VARY % */
        if (k == 1u) put_s(S->val, RU_SMP_SHORT[clamp(v, 0, RU_NSMP - 1)]);
        else ui_3(S->val, (uint32_t)clamp(v, 0, 100));
        return;
    case PG_DRONE:                              /* BORGA, STOARBMA %, GOHCCAT ("8BAR"), LATCH */
        if (k < 2u) ui_3(S->val, (uint32_t)clamp(v, 0, 100));
        else if (k == 2u) dr_rise_text(S->val, v, "");
        else put_s(S->val, v ? "ON" : "OFF");
        return;
    case PG_ARP:
        if (k == 0u) put_s(S->val, ARP_MODE_SHORT[clamp(v, 0, NARPMODE - 1)]);
        else if (k == 1u) put_s(S->val, ARP_RATE_NAME[clamp(v, 0, NARPRATE - 1)]);
        else if (k == 2u) put_u(S->val, (uint32_t)clamp(v, 1, 4));
        else ui_3(S->val, (uint32_t)clamp(v, 10, 100));
        return;
    case PG_CHORD: put_s(S->val, k ? VC_NAME[clamp(v, 0, NVOICING - 1)] : CH_SHORT[clamp(v, 0, NCHORD - 1)]); return;
    case PG_PROJECTS:
        if (k == 0u) { S->val[0] = (char)('A' + (v & 3)), S->val[1] = 0; return; }
        put_s(S->val, PJ_ACT[clamp(v, 0, 3)]);
        return;
    case PG_GRID:
        if (k == 0u) { if (v) ui_note(S->val, (uint32_t)v); else put_s(S->val, "OFF"); return; }
        put_u(S->val, (uint32_t)v);
        return;
    case PG_PATTERN:
        if (k == 1u) { put_s(S->val, SEQ_DIV_NAME[clamp(v, 0, 7)]); return; }
        if (k == 3u) { put_s(S->val, SEQ_MODE_SHORT[clamp(v, 0, SEQ_NMODE - 1)]); return; }
        if (k == 0u) { put_u(S->val, (uint32_t)v); return; }
        break;
    case PG_ENV2:                               /* (2.2) LOOP ("BRTHE"), ONSET ("0.8S"), SPREAD %, DETUNE % */
        if (k == 0u) put_s(S->val, v == EL_BREATHE ? "BRTHE" : EL_NAME[clamp(v, 0, NELOOP - 1)]);
        else if (k == 1u) ui_time(S->val, (uint32_t)clamp(v, 0, 100) * 80u << 16);
        else ui_3(S->val, (uint32_t)clamp(v, 0, 100));
        return;
    case PG_ENV:
        if (k == 2u) { ui_3(S->val, ui_pc(v)); return; }
        ui_time(S->val, k == 0u ? pow2_q16(v * 20) : k == 1u ? 10u * pow2_q16(v * 15) : 10u * pow2_q16((v * 33) >> 1));
        return;
    case PG_FMALGO:                             /* ALGO 01..32, FEEDBACK, OP 1..6, FINE (the operator's ratio now) */
        if (k == 0u) { S->val[0] = (char)('0' + (v + 1) / 10), S->val[1] = (char)('0' + (v + 1) % 10), S->val[2] = 0; return; }
        if (k < 3u) { put_u(S->val, (uint32_t)v + (k == 2u ? 1u : 0u)); return; }
        fm_ratio_text(S->val, (uint32_t)clamp(fm_op, 0, 5));
        return;
    case PG_AIR:                                /* (1.4) PING-PONG, SHIMMER: "OFF", "045" */
        if (!v) { put_s(S->val, "OFF"); return; }
        break;
    case PG_LOOP:                               /* (1.4) GATE, BLOOM, EXCITE: "OFF", "045"; LOWCUT: "70", "1.9K" */
        if (k == HX_LCUT || !v) hx_text(S->val, k, v, NT);
        else ui_3(S->val, ui_pc(v));
        return;
    case PG_FMOP:                               /* RATIO (with FINE), LEVEL, ATTACK, DECAY 0..99 */
        if (k == 0u) fm_ratio_text(S->val, (uint32_t)clamp(fm_op, 0, 5));
        else ui_3(S->val, (uint32_t)clamp(v, 0, 99));
        return;
    case PG_HOME:                               /* the selected track's, as the knobs (Arctic Scream p0larpatch;
                                                 * showed the four tracks' LEVELs here): VOLUME (MUTE), CUTOFF ("OPEN",
                                                 * "2.4K", "450"), WARP, DISTANCE; (2.2.1) BORGA first, VOLUME and MORPH before */
        if (k == 0u) { ui_3(S->val, (uint32_t)clamp(v, 0, 100)); return; }   /* (2.2.1: BORGA, 0 .. 100) */
        if (k == 1u) {
            uint32_t hz = CUTOFF_HZ[clamp(v, 0, 127)];
            if (v >= 127) put_s(S->val, "OPEN");
            else if (hz < 1000u) put_u(S->val, hz);
            else if (hz < 10000u) put_s(put_x10(S->val, (hz + 50u) / 100u), "K");
            else put_s(put_u(S->val, (hz + 500u) / 1000u), "K");
            return;
        }
        ui_3(S->val, ui_pc(v));
        return;
    case PG_MIX2:                               /* PAN; the track filter's TYPE, POS; RESONANCE */
        if (k == 3u) ui_3(S->val, ui_pc(v));
        else if (k == 1u) put_s(S->val, FT_NAME[clamp(v, 0, NFTYPE - 1)]);
        else if (k == 2u) put_s(S->val, v ? "POST" : "PRE");
        else if (v == 64) put_s(S->val, "C");
        else put_u(put_s(S->val, v < 64 ? "L" : "R"), (uint32_t)(v < 64 ? 64 - v : v - 64));
        return;
    case PG_MASTER:                             /* CUTOFF ("2.4K", "OPEN"), RESONANCE, TYPE, POSITION */
        if (k == 0u) { hz_text(S->val, v, mf_type); return; }
        if (k == 2u) { put_s(S->val, FT_NAME[clamp(v, 0, NFTYPE - 1)]); return; }
        if (k == 3u) { put_s(S->val, MP_SHORT[clamp(v, 0, NMPOS - 1)]); return; }
        break;
    case PG_TAPE:                               /* TONE: its low-pass corner ("OPEN", "2.4K", "400") */
        if (k == 2u) { tone_text(S->val, v); return; }
        break;
    case PG_DRIVE:                              /* AMOUNT ("OFF": 0), TYPE, TONE ("OPEN"), MIX */
        if (k == 0u && !v) { put_s(S->val, "OFF"); return; }
        if (k == 1u) { put_s(S->val, DT_NAME[clamp(v, 0, NDTYPE - 1)]); return; }
        if (k == 2u && v >= 127) { put_s(S->val, "OPEN"); return; }
        break;
    case PG_GRAIN:
        if (k == 0u) { put_s(put_u(S->val, (pow2_q16(clamp(v, 0, 127) * 8) * 10u + 32768u) >> 16), "MS"); return; }
        if (k == 1u) { uint32_t i = gr_iv(v); put_s(put_u(S->val, (44100u + i / 2u) / (i ? i : 1u)), "/S"); return; }
        break;
    case PG_DELAY:
        if (k == 0u) { ui_time(S->val, DL_MS[clamp(v, 0, 127)] << 16); return; }
        if (k == 1u) {                          /* FEEDBACK, % (to 150: tape.c) */
            int32_t f = v <= 100 ? v * 284 : 28400 + (v - 100) * 769;
            ui_3(S->val, ((uint32_t)clamp(f, 0, 49152) * 100u + 16384u) / 32768u);
            return;
        }
        break;
    case PG_SPACE:
        if (k == 0u) {
            if (v >= RV_INF) put_s(S->val, "INF");
            else { put_x10(S->val, RV_RT60_X10[clamp(v, 0, 126)]); put_s(S->val + ui_len(S->val), "S"); }
            return;
        }
        if (k == 3u) { put_s(put_u(S->val, ((uint32_t)v * 250u + 63u) / 127u), "MS"); return; }
        break;
    default: break;
    }
    ui_3(S->val, ui_pc(v));
}
static void ui_slab_draw(void)
{
    const slab_t *S = &ui_sl[ui_k];
    int32_t x = 3 + (int32_t)ui_k * 59, j, n = ui_len(S->val);
    uint16_t fc = S->acc ? ui_acc : UI_KC[ui_k];   /* (the knob's colour) */
    ui_rect(x, 165, 56, 72, UI_D0);
    ui_rect(x, 165, 56, 2, UI_KC[ui_k]);        /* (its colour along its top) */
    if (ui_len(S->lab) > 6) ui_text_n(x + 1, 171, S->lab, 7, UI_L0);   /* (8 letters: 7 px each) */
    else ui_text(x + 4, 171, S->lab, 1, UI_L0);
    for (j = 0; j < 8; j++)                     /* 8 segments: the knob's colour (the accent) filled, black empty */
        ui_rect(x + 4 + j * 6, 190, 5, 14, j < S->fill ? fc : UI_K);
    if (n <= 3) ui_text(x + 4, 214, S->val, 2, S->dim ? UI_M0 : fc);
    else if (n > 6) ui_text_n(x + 1, 222, S->val, 7, S->dim ? UI_M0 : fc);   /* (2.2: "ENDLESS", "2 HOURS": 7 px a
                                                 * letter, as the labels) */
    else ui_text(x + 4, 222, S->val, 1, S->dim ? UI_M0 : fc);
}

/* ---- the pictures */
static char ui_cap[2][28];                      /* (1.5) the caption as last drawn: the screen reader's WHERE */
static void ui_caption(const char *l, const char *r)
{
    uint32_t i;
    for (i = 0; i < 27u && l[i]; i++) ui_cap[0][i] = l[i];
    ui_cap[0][i] = 0;
    for (i = 0; r && i < 27u && r[i]; i++) ui_cap[1][i] = r[i];
    ui_cap[1][i] = 0;
    ui_text(PX0, 31, l, 1, UI_M);
    if (r) ui_text(PX0 + 216 - 8 * ui_len(r), 31, r, 1, UI_M);
}
static uint16_t ui_mix(uint16_t a, uint16_t b, uint32_t q, uint32_t n)   /* a -> b, q of n (RGB565) */
{
    uint32_t r = ((uint32_t)(a >> 11) * (n - q) + (uint32_t)(b >> 11) * q) / n;
    uint32_t g = ((a >> 5 & 63u) * (n - q) + (b >> 5 & 63u) * q) / n, bl = ((a & 31u) * (n - q) + (b & 31u) * q) / n;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
/* the palette for page pg: a page has three colours (the header's block and the picture's light; the picture's mid;
 * its dark) and an accent, BlueWatch's in combination; HOME its own (the tracks' waves, the stars: the greys, COLOUR) */
static void ui_tint(uint32_t pg)
{
    uint16_t a, b, c, x;
    switch (pg) {
    case PG_ENV: case PG_ENV2: a = BW_AMBER, b = BW_TEAL, c = BW_PERIWINKLE, x = BW_MAGENTA; break;
    case PG_LFO: a = BW_PINK, b = BW_CYAN, c = BW_AMBER, x = UI_W; break;
    case PG_DRONE: a = BW_CYAN, b = BW_VIOLET, c = BW_TEAL, x = BW_MAGENTA; break;
    case PG_JIEHKKI: case PG_RUOHCAT: case PG_JAHKI: case PG_TIDE: a = BW_SKY, b = BW_CYAN, c = BW_BLUE, x = BW_GREEN; break;
    case PG_SOUND: case PG_SOURCE: case PG_FMALGO: case PG_FMOP: case PG_LOOP: a = BW_PERIWINKLE, b = BW_TEAL, c = BW_PINK, x = BW_AMBER; break;
    case PG_GRID: case PG_PATTERN: a = BW_VIOLET, b = BW_CYAN, c = BW_PINK, x = BW_MAGENTA; break;
    case PG_SCALE: case PG_CHORD: a = BW_LAVENDER, b = BW_CYAN, c = BW_TEAL, x = BW_AMBER; break;
    case PG_ARP: a = BW_TEAL, b = BW_PINK, c = BW_AMBER, x = BW_CYAN; break;
    case PG_TAPE: case PG_GRAIN: case PG_DELAY: case PG_SPACE: case PG_PERFORM: case PG_MASTER: case PG_DRIVE: case PG_AIR:
        a = BW_VIOLET, b = BW_SKY, c = BW_GREEN, x = BW_AMBER; break;
    case PG_MIX1: case PG_MIX2: case PG_DRIFT: case PG_TRACK: a = BW_CYAN, b = BW_GREEN, c = BW_VIOLET, x = BW_MAGENTA; break;
    case PG_SONG: a = BW_GOLD, b = BW_MAGENTA, c = BW_PERIWINKLE, x = BW_CYAN; break;
    case PG_SOUNDS: case PG_PROJECTS: a = BW_BLUE, b = BW_AMBER, c = BW_TEAL, x = BW_MAGENTA; break;
    case PG_SYSTEM: case PG_SYS2: case PG_SYS3: case PG_SYS4: case PG_NET: a = BW_SKY, b = BW_PERIWINKLE, c = BW_BLUE, x = BW_CYAN; break;
    default:
        ui_d = UI_D0, ui_m = UI_M0, ui_l = UI_L0, ui_acc = ui_hd = ui_acc_user;
        return;
    }
    ui_hd = a, ui_l = a, ui_m = ui_mix(UI_K, b, 3, 4), ui_d = ui_mix(UI_K, c, 1, 5), ui_acc = x;   /* (dark: the light on it reads, 3.8:1 or more) */
}
static void ui_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c) { cv_line(x0 - ui_ox, y0, x1 - ui_ox, y1, c); }
static int ui_in(int32_t x, int32_t y, int32_t w, int32_t h)   /* does (x, y, w, h) reach into the region being drawn */
{
    return x < ui_ox + (int32_t)cv_w && x + w > ui_ox && y < -cv_oy + (int32_t)cv_h && y + h > -cv_oy;
}
static void ui_brackets(int32_t x, int32_t y, int32_t w, int32_t h, int32_t l, uint16_t c)   /* a frame's corner marks,
                                                 * top left and bottom right (BlueWatch's panels) */
{
    ui_rect(x, y, l, 2, c), ui_rect(x, y, 2, l, c);
    ui_rect(x + w - l, y + h - 2, l, 2, c), ui_rect(x + w - 2, y + h - l, 2, l, c);
}
/* a glowing polyline (Niagara Drift's scope: a dim line a pixel above and below, then the bright one) through n points
 * (x0 + i dx, y[i]) */
static void ui_glow(int32_t x0, int32_t dx, const int32_t *y, uint32_t n, uint16_t c)
{
    uint16_t d = ui_mix(UI_K, c, 1, 3);
    uint32_t i;
    for (i = 1; i < n; i++) {
        int32_t xa = x0 + (int32_t)(i - 1) * dx, xb = xa + dx;
        ui_line(xa, y[i - 1] - 1, xb, y[i] - 1, d);
        ui_line(xa, y[i - 1] + 1, xb, y[i] + 1, d);
    }
    for (i = 1; i < n; i++) ui_line(x0 + (int32_t)(i - 1) * dx, y[i - 1], x0 + (int32_t)i * dx, y[i], c);
}
static uint32_t hw_ph;                          /* their phase */
static int32_t hw_wave(uint32_t p)              /* a soft wave of p (0 .. 255): -64 .. 64, a parabola a half */
{
    int32_t q = (int32_t)(p & 127u), v = q * (128 - q) / 64;
    return p & 128u ? -v : v;
}
static void ui_glow_v(int32_t y0, int32_t dy, const int32_t *x, uint32_t n, uint16_t c)   /* ui_glow, standing */
{
    uint16_t d = ui_mix(UI_K, c, 1, 3);
    uint32_t i;
    for (i = 1; i < n; i++) {
        int32_t ya = y0 + (int32_t)(i - 1) * dy, yb = ya + dy;
        ui_line(x[i - 1] - 1, ya, x[i] - 1, yb, d);
        ui_line(x[i - 1] + 1, ya, x[i] + 1, yb, d);
    }
    for (i = 1; i < n; i++) ui_line(x[i - 1], y0 + (int32_t)(i - 1) * dy, x[i], y0 + (int32_t)i * dy, c);
}

/* ---- HOME's moving picture (Main), a frame every UI_ANIM_MS while it is shown and the screen lit, from the main loop:
 * the arctic sky over four tracks, each its wave as it sounds (arctic.c's sc_buf: a capture from a rising zero, about two
 * cycles of its lowest note), in its colour, glowing; each new capture blended into the one drawn (~0.45), so a wave
 * drifts instead of jumping; a silent track's wave sinks back to a line. Muted, LEVEL 0: grey.
 *   stars: the sky's pixels, a few at a time brighten to light and fade back; more of them the louder it is */
#define NSTAR 46u
#define HF_X 4                                  /* the field: the waves and the stars, its corner marks */
#define HF_Y 26
#define HF_W 232
#define HF_H 137
#define WV_X 24                                 /* a wave: from here, 2 px a point; its track's line at WV_Y(t) */
#define WV_Y(t) (44 + (int32_t)(t) * 32)
#define WV_HALF 24                              /* its height at the most (it reaches into the next one's: aurora); */
#define WV_KNEE 500                             /* .. half of it at this (a soft knee: a quiet one seen, a loud one
                                                 * never cut) */
static uint8_t sk_x[NSTAR], sk_y[NSTAR], sk_b[NSTAR], sk_ph[NSTAR], sk_ok;   /* a star: where, M (else D), its sparkle's
                                                 * frame (0: none) */
static int32_t wv_d[NT][SC_N];                  /* the waves as drawn */
static uint32_t an_rng = 0x2545F491u;
static uint32_t an_rnd(uint32_t n)
{
    an_rng ^= an_rng << 13, an_rng ^= an_rng >> 17, an_rng ^= an_rng << 5;
    return an_rng % n;
}
static uint16_t sk_col(uint32_t i)              /* a star's colour now: D or M; sparkling, M, L, M */
{
    uint32_t p = sk_ph[i];
    return !p ? (sk_b[i] ? UI_M : UI_D) : p >= 4u && p <= 9u ? UI_L : UI_M;
}
static void sk_init(void)                       /* the stars (the concepts' random, seed 7) */
{
    uint32_t i;
    ui_rnd_s = 7;
    for (i = 0; i < NSTAR; i++) {
        sk_x[i] = (uint8_t)(2u + ui_rnd(76)), sk_y[i] = (uint8_t)ui_rnd(44);
        sk_b[i] = ui_rnd(100) >= 65u;
    }
    sk_ok = 1;
}
static uint16_t wv_col(uint32_t t)              /* a track's colour (muted, LEVEL 0: grey) */
{
    return trk[t].level <= 0 || (trk_quiet >> t & 1u) ? UI_M : UI_ACCENTS[t];
}
static uint32_t pc_draw, pc_dim;                /* (2.1) the picture pc_row draws; dimmed (SKY) */
static int pc_want(uint32_t y) { return ui_in(HF_X, HF_Y + 1 + (int32_t)y * 2, HF_W, 2); }   /* (2.2: the strip's rows) */
static void pc_row(uint32_t y, const uint16_t *col)   /* (2.1) a row of a sound's picture (2.2: as it moves,
                                                 * pictures.c's pic_anim_rows): its runs of a colour, 2 x 2 pixels a
                                                 * cell, in HOME's field (SKY: dimmed, under the waves) */
{
    uint32_t x = 0, e;
    while (x < PIC_W) {
        for (e = x + 1u; e < PIC_W && col[e] == col[x]; e++)
            ;
        ui_rect(HF_X + (int32_t)x * 2, HF_Y + 1 + (int32_t)y * 2, (int32_t)(e - x) * 2, 2,
                pc_dim ? ui_mix(UI_K, col[x], 7, 16) : col[x]);
        x = e;
    }
}
static void pic_home_card(void)                 /* (2.1) HOME a moment after PRESETS turned: the sound's picture (after
                                                 * Demake's); (2.2) moving */
{
    pc_draw = pc_id, pc_dim = 0;
    pic_anim_rows(pc_id, pic_card_t(), pc_want, pc_row);   /* (2.2: the picture alone: its name is in the header) */
}
static void pic_home(void)                      /* Main: the stars, a wave a track */
{
    int32_t y[SC_N], x;
    uint32_t i, t;
    if (pic_card_on()) { pic_home_card(); return; }   /* (2.1) a sound's picture a moment */
    if (!sk_ok) sk_init();
    if (pc_mode == PC_SKY) {                    /* (2.1) SKY: the selected track's sound's picture, dimmed, for a sky */
        pc_draw = pic_of_track(sel), pc_dim = 1;
        pic_anim_rows(pc_draw, fm1_ms, pc_want, pc_row);   /* (2.2: moving, always) */
        pc_dim = 0;
    } else
        for (i = 0; i < NSTAR; i++) ui_rect(sk_x[i] * 3, 27 + sk_y[i] * 3, 3, 3, sk_col(i));
    ui_brackets(HF_X, HF_Y, HF_W, HF_H, 10, ui_acc);
    for (t = 0; t < NT; t++) {
        int32_t c = WV_Y(t), flat = 1;
        uint16_t col = wv_col(t);
        char lab[2] = {(char)('1' + t), 0};
        if (!ui_in(HF_X, c - WV_HALF - 2, HF_W, 2 * WV_HALF + 4)) continue;
        if (t == sel) ui_rect(8, c - 6, 2, 12, col);   /* (the selected track) */
        ui_text(12, c - 3, lab, 1, t == sel ? UI_W : UI_M);
        for (i = 0; i < SC_N; i++) {
            int32_t v = wv_d[t][i];
            if (v) flat = 0;
            y[i] = c - WV_HALF * v / ((v < 0 ? -v : v) + WV_KNEE);
        }
        if (flat)
            for (x = WV_X; x < WV_X + 2 * (int32_t)SC_N; x += 4) ui_rect(x, c, 2, 1, UI_D);
        else
            ui_glow(WV_X, 2, y, SC_N, col);
    }
}
static void ui_pic_draw(void);
static void ui_home_part(int32_t x, int32_t y, int32_t w, int32_t h) { ui_region(x, y, w, h, UI_K, ui_pic_draw); }
static const uint16_t SC_PER[12] = {5394, 5091, 4805, 4536, 4281, 4041, 3814, 3600, 3398, 3207, 3027, 2857};   /* a
                                                 * note's period in frames, its lowest octave (MIDI 0 .. 11) */
static void ui_home_frame(int draw)             /* a frame of HOME's picture (draw: what changed, drawn) */
{
    uint32_t pk[NT], l = vis_lr[0], r = vis_lr[1], loud, t, i, v, moved = 0;
    for (t = 0; t < NT; t++) pk[t] = vis_pk[t], vis_pk[t] = 0;
    vis_lr[0] = vis_lr[1] = 0;
    loud = (l > r ? l : r) >> 7;                /* (0 .. 256: the output's peak, full scale) */
    loud = loud > 256u ? 256u : loud;
    if (!sk_ok) sk_init();

    for (t = 0; t < NT; t++) {                  /* the waves */
        uint32_t lo = 128u;
        for (v = 0; v < NV; v++)                /* (the track's lowest sounding note: about two of its cycles across) */
            if (vc[v].stage != ST_OFF && vc[v].trk == t && vc[v].note < lo) lo = vc[v].note;
        if (lo < 128u) sc_dec[t] = (uint32_t)clamp((int32_t)((2u * (SC_PER[lo % 12u] >> (lo / 12u)) + SC_N / 2u) / SC_N), 1, 64);
        if (sc_st[t] == SC_READY) {
            for (i = 0; i < SC_N; i++) wv_d[t][i] += (sc_buf[t][i] - wv_d[t][i]) * 29 / 64;
            sc_st[t] = SC_WANT, moved = 1;
        }
        if (!pk[t])                             /* (silent: back to a line) */
            for (i = 0; i < SC_N; i++)
                if (wv_d[t][i]) {
                    wv_d[t][i] = wv_d[t][i] * 13 / 16;
                    if (wv_d[t][i] > -16 && wv_d[t][i] < 16) wv_d[t][i] = 0;
                    moved = 1;
                }
    }

    for (i = 0; i < NSTAR; i++)                 /* the stars: the sparkling ones on; new ones (louder: more) */
        if (sk_ph[i]) {
            uint16_t c = sk_col(i);
            sk_ph[i] = sk_ph[i] >= 12u ? 0u : (uint8_t)(sk_ph[i] + 1u);
            if (draw && !moved && sk_col(i) != c) ui_home_part(sk_x[i] * 3, 27 + sk_y[i] * 3, 3, 3);
        }
    for (t = 0; t < 1u + loud / 96u; t++)
        if (an_rnd(64) < 3u + loud / 12u) {
            i = an_rnd(NSTAR);
            if (!sk_ph[i]) sk_ph[i] = 1;
        }
    if (pic_card_on() || pc_mode == PC_SKY) moved = 1;   /* (2.2) the picture moves: the field every frame */
    if (draw && moved) ui_home_part(HF_X, HF_Y, HF_W, HF_H);
}
static int32_t ui_oct;                          /* (the octave: SEL's keys) */

static int32_t va_saw(int32_t x, int32_t y, int32_t p, int32_t o)   /* EditVA's saw */
{
    int32_t ph = (x + o) % p, v = 26 - ph * 23 / p;
    return y == v || (ph == 0 && y >= 3 && y <= 26);
}
static int32_t va_sqr(int32_t x, int32_t y, int32_t p, int32_t o)
{
    int32_t ph = (x + o) % p, v = ph < p / 2 ? 4 : 25;
    return y == v || ((ph == 0 || ph == p / 2) && y >= 4 && y <= 25);
}
/* VA: the wave as ribbons of light through the source's filter (CUTOFF rounds it, RESONANCE rings after each edge),
 * its detuned copies drifting against it as DETUNE beats them (SUPERSAW: three); moving */
static void pic_va(void)
{
    static const uint8_t COL[3] = {0, 1, 3};
    const volatile int32_t *p = trk[sel].p[ENG_VA];
    int32_t w = p[0], dt = clamp(p[1], 0, 127), cut = clamp(p[2], 0, 127), res = clamp(p[3], 0, 127);
    int32_t f = 24 + cut * 190 / 127, q = 512 - res * 420 / 127, n = w == WAVE_SUPER ? 3 : 2, y[55], i, j;
    ui_caption(w == WAVE_SUPER ? "SUPERSAW X7" : w == WAVE_SQR ? "SQUARE X2" : "SAW X2", 0);
    for (j = n - 1; j >= 0; j--) {
        int32_t lp = 0, bp = 0, ph0 = j ? (int32_t)hw_ph * j * (1 + dt / 12) + j * 40 : 0;
        for (i = -55; i < 55; i++) {            /* (a cycle and a bit first: the filter settles) */
            uint32_t ph = (uint32_t)((i + 55) * 256 * 2 / 55 + ph0) & 255u;
            int32_t x = w == WAVE_SQR ? (ph & 128u ? 90 : -90) : (int32_t)ph - 128, hp;
            hp = x - lp - ((q * bp) >> 8);
            bp = clamp(bp + ((f * hp) >> 8), -400, 400);
            lp = clamp(lp + ((f * bp) >> 8), -400, 400);
            if (i >= 0) y[i] = 96 + (j - (n - 1) / 2) * 6 - clamp(lp, -170, 170) * 30 / 128;
        }
        ui_glow(PX0, 4, y, 55, j ? ui_mix(UI_K, UI_KC[COL[j]], 9, 16) : UI_KC[0]);
    }
}

/* EditFM: an algorithm's operators as wired (FM6_ALG, the core's own table): a modulator a dark block above what it
 * modulates (a line to each), a carrier an accent frame on the OUT line, the operator sel (-1: none) light / filled,
 * the feedback a hook on the operator it comes into */
static void fm_wiring(uint32_t alg, uint8_t *tg, uint32_t *car, int32_t *fbin, int32_t *fbout)
{
    uint32_t bus[3] = {0, 0, 0}, k, j;
    *car = 0, *fbin = *fbout = -1;
    for (k = 0; k < 6u; k++) {                  /* (the sixth first, as the core runs them) */
        uint32_t f = FM6_ALG[alg & 31u][k], o = 5u - k, ib = f >> 4 & 3u, ob = f & 3u;
        tg[o] = 0;
        if (ib)
            for (j = 0; j < 6u; j++)
                if (bus[ib] >> j & 1u) tg[j] |= (uint8_t)(1u << o);   /* (j modulates o) */
        if (f & FM6_FBIN) *fbin = (int32_t)o;
        if (f & FM6_FBOUT) *fbout = (int32_t)o;
        if (ob) bus[ob] = (f & FM6_OADD ? bus[ob] : 0u) | 1u << o;
        else *car |= 1u << o;
    }
}
static int32_t fm_slot;
static void fm_place(const uint8_t *tg, int32_t *x2, uint32_t o)   /* operator o and what it is the first target of:
                                                 * their columns (x2: half columns) */
{
    uint32_t j;
    int32_t lo = 999, hi = -1;
    for (j = 0; j < 6u; j++) {
        uint32_t first = 0;
        while (first < 6u && !(tg[j] >> first & 1u)) first++;
        if (first != o || x2[j] >= 0) continue;
        fm_place(tg, x2, j);
        lo = x2[j] < lo ? x2[j] : lo, hi = x2[j] > hi ? x2[j] : hi;
    }
    x2[o] = hi < 0 ? 2 * fm_slot++ : (lo + hi) / 2;
}
static void fm_algo_draw(uint32_t alg, int32_t sel_op)
{
    uint8_t tg[6];
    uint32_t car, o, j, r;
    int32_t fbin, fbout, x2[6], dep[6], w, bw, lo = 999, hi = -1;
    fm_wiring(alg, tg, &car, &fbin, &fbout);
    for (o = 0; o < 6u; o++) x2[o] = -1, dep[o] = 0;
    for (r = 0; r < 6u; r++)                    /* (a modulator a row above the highest it modulates) */
        for (o = 0; o < 6u; o++)
            for (j = 0; j < 6u; j++)
                if (tg[o] >> j & 1u && dep[j] + 1 > dep[o]) dep[o] = dep[j] + 1;
    fm_slot = 0;
    for (o = 0; o < 6u; o++)
        if (car >> o & 1u) fm_place(tg, x2, o);
    for (o = 0; o < 6u; o++) {                  /* (one over several: between them) */
        int32_t a = 999, b = -1, n = 0;
        for (j = 0; j < 6u; j++)
            if (tg[o] >> j & 1u) a = x2[j] < a ? x2[j] : a, b = x2[j] > b ? x2[j] : b, n++;
        if (n > 1) x2[o] = (a + b) / 2;
        if (x2[o] < 0) x2[o] = 2 * fm_slot++;
    }
    w = 216 / (fm_slot ? fm_slot : 1), bw = w - 6 < 28 ? w - 6 : 28;
#define FMX(o) (PX0 + w / 2 + x2[o] * w / 2)
#define FMY(o) (106 - dep[o] * 22)
    for (o = 0; o < 6u; o++)                    /* the lines: down, across, down */
        for (j = 0; j < 6u; j++)
            if (tg[o] >> j & 1u) {
                int32_t xa = FMX(o), xb = FMX(j), ym = FMY(j) - 4, xl = xa < xb ? xa : xb;
                ui_rect(xa - 1, FMY(o) + 14, 2, ym - FMY(o) - 14, UI_M);
                ui_rect(xl - 1, ym, (xa > xb ? xa - xb : xb - xa) + 2, 2, UI_M);
                ui_rect(xb - 1, ym, 2, 4, UI_M);
            }
    for (o = 0; o < 6u; o++) {
        int32_t x = FMX(o) - bw / 2, y = FMY(o), c = (int32_t)(car >> o & 1u), s = (int32_t)o == sel_op;
        char n[2] = {(char)('1' + o), 0};
        if (c) {
            lo = FMX(o) < lo ? FMX(o) : lo, hi = FMX(o) > hi ? FMX(o) : hi;
            ui_rect(FMX(o) - 1, y + 14, 2, 8, UI_KC[1]);
            ui_rect(x, y, bw, 14, s ? ui_acc : UI_KC[1]);
            if (!s) ui_rect(x + 2, y + 2, bw - 4, 10, ui_mix(UI_K, UI_KC[1], 3, 16));
        } else
            ui_rect(x, y, bw, 14, s ? ui_acc : ui_mix(UI_K, UI_KC[0], 7, 16));
        ui_text(FMX(o) - 4, y + 3, n, 1, s ? UI_K : c ? UI_KC[1] : UI_W);
        if ((int32_t)o == fbin) {               /* (the feedback: a hook on its right) */
            ui_rect(x + bw, y + 6, 4, 2, UI_M);
            ui_rect(x + bw + 2, y - 4, 2, 10, UI_M);
            ui_rect(FMX(o), y - 4, x + bw + 4 - FMX(o), 2, UI_M);
            ui_rect(FMX(o), y - 4, 2, 4, UI_M);
        }
    }
    {                                           /* OUT: a ribbon of light, moving */
        int32_t oy[55], n = (hi - lo) / 4 + 1, i;
        for (i = 0; i < n && i < 55; i++) oy[i] = 129 + hw_wave(((uint32_t)i * 16u + hw_ph * 3u) & 255u) / 32;
        ui_glow(lo, 4, oy, (uint32_t)(n < 55 ? n : 55), UI_KC[1]);
    }
    ui_text(120 - 12, 133, "OUT", 1, UI_M);
    ui_rect(PX0, 150, 7, 7, ui_mix(UI_K, UI_KC[0], 7, 16));   /* (the key) */
    ui_text(PX0 + 11, 149, "MODULATOR", 1, UI_M);
    ui_rect(PX0 + 100, 150, 7, 7, UI_KC[1]), ui_rect(PX0 + 102, 152, 3, 3, UI_K);
    ui_text(PX0 + 111, 149, "CARRIER", 1, UI_M);
#undef FMX
#undef FMY
}
static void fm_algo_caption(const char *r)
{
    char s[24];
    put_u(put_s(s, "ALGORITHM "), (uint32_t)clamp(trk[sel].fm_alg, 0, 31) + 1u);
    ui_caption(s, r);
}
static void pic_fmalgo(void)                    /* EditFM (FM ALGO): the track's algorithm, the operator OP selects */
{
    uint8_t tg[6];
    uint32_t car;
    int32_t fbin, fbout;
    char s[24], *e;
    fm_wiring((uint32_t)clamp(trk[sel].fm_alg, 0, 31), tg, &car, &fbin, &fbout);
    if (!trk[sel].fm_fb || fbin < 0) put_s(s, "NO FB");
    else {
        e = put_u(put_s(s, "FB "), (uint32_t)clamp(trk[sel].fm_fb, 0, 7));   /* ("FB 3 ON OP6", "FB 3 OP4>OP6") */
        if (fbout >= 0 && fbout != fbin) e = put_s(put_u(put_s(e, " OP"), (uint32_t)fbout + 1u), ">OP");
        else e = put_s(e, " ON OP");
        put_u(e, (uint32_t)fbin + 1u);
    }
    fm_algo_caption(s);
    fm_algo_draw((uint32_t)clamp(trk[sel].fm_alg, 0, 31), clamp(fm_op, 0, 5));
}
static void pic_fmop(void)                      /* EditFM (FM OP): the operator's envelope (ATTACK, DECAY; the rest the
                                                 * PATCH's), scaled by LEVEL, as ENV's: a ribbon, its curtain under it;
                                                 * its ratio */
{
    const uint8_t *op = FM_PATCH[clamp(trk[sel].p[ENG_FM][0], 0, FM_NPATCH - 1)] + (5u - (uint32_t)clamp(fm_op, 0, 5)) * FP_OP;
    const volatile int32_t *f = trk[sel].fmo[clamp(fm_op, 0, 5)];
    uint8_t tg[6];
    uint32_t car;
    int32_t fbin, fbout, lv = clamp(f[FO_LEVEL], 0, 99), wa = 2 + clamp(f[FO_ATK], 0, 99) * 16 / 99;
    int32_t wd = 2 + clamp(f[FO_DEC], 0, 99) * 14 / 99, wr = 2 + (99 - op[FP_R1 + 3] % 100) * 12 / 99, ws = 53 - wa - wd - wr;
    int32_t y1 = 28 - op[FP_L1] % 100 * 25 * lv / 9801, y2 = 28 - op[FP_L1 + 2] % 100 * 25 * lv / 9801;
    int32_t y4 = 28 - op[FP_L1 + 3] % 100 * 25 * lv / 9801, x, s, ev, y[55];
    uint16_t c;
    char t[24];
    fm_wiring((uint32_t)clamp(trk[sel].fm_alg, 0, 31), tg, &car, &fbin, &fbout);
    fm_ratio_text(put_s(put_u(put_s(t, "OP "), (uint32_t)clamp(fm_op, 0, 5) + 1u), " RATIO "), (uint32_t)clamp(fm_op, 0, 5));
    c = car >> clamp(fm_op, 0, 5) & 1u ? UI_KC[1] : UI_KC[0];
    ui_caption(t, car >> clamp(fm_op, 0, 5) & 1u ? "CARRIER" : "MODULATOR");
    for (x = 0; x < 55; x++) {                  /* (the level a column: 28 none, 3 full) */
        if (x <= wa) ev = 28 - (28 - y1) * x / wa;
        else if (x <= wa + wd) ev = y1 + (y2 - y1) * (x - wa) / wd;
        else if (x <= wa + wd + ws) ev = y2;
        else ev = y2 + (y4 - y2) * (x - wa - wd - ws) / wr;
        y[x] = 50 + (clamp(ev, 3, 28) - 3) * 92 / 25 + hw_wave(((uint32_t)x * 11u + hw_ph * 3u) & 255u) / 40;
    }
    for (x = 0; x < 54; x++) {                  /* the curtain */
        int32_t top = y[x] + 3, len = 146 - top, px = PX0 + x * 4 + 2, py = top;
        for (s = 4; s <= len; s += 4) {
            int32_t nx = PX0 + x * 4 + 2 + hw_wave(((uint32_t)(s * 4 + x * 19) + hw_ph * 2u) & 255u) * s / (64 * 30);
            ui_line(px, py, nx, top + s, ui_mix(UI_K, c, (uint32_t)clamp(8 - s * 8 / (len + 8), 1, 8), 16u));
            px = nx, py = top + s;
        }
    }
    ui_glow(PX0 + 2, 4, y, 55, c);
    ui_rect(PX0 + wa * 4, y[wa] - 2, 5, 5, ui_acc);
}
static void pic_fm(void)                        /* EditFM (SOUND): the track's algorithm as wired, the PATCH it is from */
{
    uint32_t pt = (uint32_t)clamp(trk[sel].p[ENG_FM][0], 0, FM_NPATCH - 1);
    fm_algo_caption(FM_PATCH_NAME[pt]);
    fm_algo_draw((uint32_t)clamp(trk[sel].fm_alg, 0, 31), -1);
}
static uint8_t smp_pk[SMP_SLOTS][54];           /* a slot's peaks, a column of the picture each (0..13) */
static const uint8_t *smp_pk_data[SMP_SLOTS];
static uint32_t smp_pk_n[SMP_SLOTS];
static void smp_peaks(uint32_t slot)            /* (decoded once a slot, when it is first shown) */
{
    const smp_slot_t *s = &smp[slot];
    uint32_t i, col = 0, per;
    int32_t pred = 0, idx = 0, pk = 0;
    if (smp_pk_data[slot] == s->data && smp_pk_n[slot] == s->n) return;
    per = s->n / 54u + 1u;
    for (i = 0; i < s->n && col < 54u; i++) {
        int32_t y = ima_dec(s->data, i, &pred, &idx);
        y = y < 0 ? -y : y;
        pk = y > pk ? y : pk;
        if ((i + 1u) % per == 0u) {
            smp_pk[slot][col++] = (uint8_t)((pk * 13 + 16383) >> 15);
            pk = 0;
        }
    }
    while (col < 54u) smp_pk[slot][col++] = (uint8_t)((pk * 13 + 16383) >> 15), pk = 0;
    smp_pk_data[slot] = s->data;
    smp_pk_n[slot] = s->n;
}
static void pic_sample(void)                    /* the slot's sample as a curtain of light, mirrored (its peaks), the
                                                 * loop (START, LENGTH) lit between its two ends, a playhead sweeping it
                                                 * (REVERSE: backwards); empty: a still, dim ribbon */
{
    const volatile int32_t *p = trk[sel].p[ENG_SAMPLE];
    uint32_t slot = sp_slot(p);
    sp_loop_t L;
    char s[32], r[12];
    int32_t x, x0, x1, y[55], fr, ph;
    put_u(put_s(s, "SLOT "), slot + 1u);
    if (!smp[slot].ready) {
        put_s(s + ui_len(s), smp[slot].state == SS_SCAN ? " / CHECKING" : " / EMPTY");
        ui_caption(s, 0);
        for (x = 0; x < 55; x++) y[x] = 96 + hw_wave(((uint32_t)x * 4u + hw_ph) & 255u) / 32;
        ui_glow(PX0, 4, y, 55, UI_D0);
        ui_text(120 - 4 * 5, 70, "EMPTY", 1, UI_M);
        ui_text(120 - 4 * 23, 120, "LOAD A WAV IN THE EDITOR", 1, UI_M);
        return;
    }
    if (smp[slot].name[0]) put_s(put_s(s + ui_len(s), " / "), smp[slot].name);
    sp_loop(p, &L);
    x = (int32_t)(L.len * 100u / 22050u);
    put_s(put_s(put_x10(r, (uint32_t)(x + 5) / 10u), " S"), L.rev ? " REV" : "");
    ui_caption(s, r);
    smp_peaks(slot);
    x0 = (int32_t)((uint64_t)L.l0 * 54u / smp[slot].n);
    x1 = (int32_t)((uint64_t)(L.l0 + L.len) * 54u / smp[slot].n);
    x1 = x1 > 53 ? 53 : x1 < x0 + 1 ? x0 + 1 : x1;
    fr = (int32_t)(L.len / 2425u) + 1;          /* (the loop's frames: ~55 ms a frame, 44.1 kHz) */
    ph = (int32_t)(hw_ph % (uint32_t)fr) * (x1 - x0) / fr;
    ph = L.rev ? x1 - ph : x0 + ph;
    for (x = 0; x < 54; x++) {                  /* the rays, up and down from the middle */
        int32_t a = 2 + smp_pk[slot][x] * 4, in = x >= x0 && x <= x1, cx = PX0 + x * 4 + 2;
        int32_t sw = hw_wave(((uint32_t)x * 9u + hw_ph * 2u) & 255u) / 32, d = x - ph < 0 ? ph - x : x - ph;
        uint16_t c = in ? ui_mix(UI_KC[1], UI_KC[0], (uint32_t)(x - x0), (uint32_t)(x1 - x0 + 1)) : UI_KC[3];
        uint32_t lit = in ? (d < 3 ? 16u - (uint32_t)d * 2u : 9u) : 4u;
        ui_line(cx, 96 - a, cx + sw, 96 + a, ui_mix(UI_K, c, lit, 16u));
        y[x] = 96 - a - 2;
    }
    y[54] = y[53];
    ui_glow(PX0 + 2, 4, y, 55, ui_mix(UI_K, UI_KC[0], 10, 16));
    ui_rect(PX0 + x0 * 4 + 1, 48, 2, 96, ui_acc);   /* the loop's ends, the playhead */
    ui_rect(PX0 + x1 * 4 + 1, 48, 2, 96, ui_acc);
    ui_rect(PX0 + ph * 4 + 1, 52, 2, 88, UI_W);
}

/* VOICE: the voice's spectrum as aurora: a ribbon over the frequencies (low on the left), rising at its three formants
 * (VOWEL: where, SHIFT: moved), its curtain hanging under it, each formant's light in its colour; BUZZ brightens it,
 * BREATH makes it shimmer; moving */
static int32_t au_log2q8(uint32_t x)            /* log2 x, Q8 (x >= 1) */
{
    int32_t n = 0;
    while (x >> (n + 1)) n++;
    return n * 256 + (int32_t)(((x << 8) >> n) - 256u);
}
static void pic_voice(void)
{
    static const uint8_t H[3] = {64, 46, 32};
    const volatile int32_t *p = trk[sel].p[ENG_VOICE];
    int32_t v = clamp(p[0], 0, 127) * 4 * 256 / 127, vi = v >> 8, fr = v & 255, sh = clamp(p[1], 0, 24) - 12;
    int32_t bz = clamp(p[2], 0, 127), br = clamp(p[3], 0, 127), at[3], y[55], who[55], x, k, s;
    char l[24], r[16], t[12];
    if (vi >= 4) vi = 3, fr = 256;
    formant_text(p, 0, t);
    put_s(put_s(l, "VOWEL "), t);
    formant_text(p, 1, t);
    put_s(put_s(r, "SHIFT "), t);
    ui_caption(l, r);
    for (k = 0; k < 3; k++) {                   /* (a formant's place: 100 Hz .. 4 kHz over 54 columns, log) */
        uint32_t f = ((uint32_t)VOWEL_F[vi][k] * (uint32_t)(256 - fr) + (uint32_t)VOWEL_F[vi + 1][k] * (uint32_t)fr) >> 8;
        at[k] = (au_log2q8(f) - au_log2q8(100u)) * 54 / 1362 + sh * 54 / 64;
    }
    for (x = 0; x < 55; x++) {
        int32_t h = 4, best = 0;
        for (k = 0; k < 3; k++) {
            int32_t d = x - at[k], g = H[k] * 16 / (16 + d * d);
            if (g > h) h = g, best = k;
        }
        h += hw_wave(((uint32_t)x * 13u + hw_ph * (2u + (uint32_t)br / 32u)) & 255u) * (2 + br / 24) / 64;
        y[x] = 140 - h, who[x] = best;
    }
    for (x = 0; x < 54; x++) {                  /* the curtain: from the ribbon down */
        int32_t top = y[x] + 3, len = 144 - top, px = PX0 + x * 4 + 2, py = top;
        for (s = 4; s <= len; s += 4) {
            int32_t nx = PX0 + x * 4 + 2 + hw_wave(((uint32_t)(s * 5 + x * 17) + hw_ph * 2u) & 255u) * s * (1 + br / 40) / (64 * 30);
            ui_line(px, py, nx, top + s, ui_mix(UI_K, UI_KC[who[x]], (uint32_t)clamp((4 + bz / 16) - s * (4 + bz / 16) / (len + 6), 1, 12), 16u));
            px = nx, py = top + s;
        }
    }
    ui_glow(PX0 + 2, 4, y, 55, ui_mix(UI_K, UI_W, 8u + (uint32_t)bz / 16u, 16u));
    for (k = 0; k < 3; k++)
        if (at[k] >= 0 && at[k] < 55) ui_rect(PX0 + at[k] * 4, y[at[k]] - 3, 5, 5, UI_KC[k]);
}

/* WHEEL: the nine drawbars as standing ribbons of light, as tall as they are pulled out, swaying (DRIVE: wilder), the
 * PERC bar's tip flashing, CLICK sparks over the tips; the subs in amber, the fundamentals' in their blue, the rest teal */
static void pic_wheel(void)
{
    static const uint8_t KIND[9] = {2, 2, 0, 1, 1, 1, 1, 1, 1};   /* (16', 5 1/3': subs; 8': the fundamental) */
    const volatile int32_t *p = trk[sel].p[ENG_WHEEL];
    uint32_t reg = (uint32_t)clamp(p[0], 0, 15), perc = (uint32_t)clamp(p[1], 0, 6), k;
    int32_t pk = perc ? (int32_t)(3u + ((perc - 1u) & 1u)) : -1, ck = clamp(p[2], 0, 127), dv = clamp(p[3], 0, 127), i;
    ui_caption(N_DRW_REG[reg], perc ? N_DRW_PERC[perc] : "PERC OFF");
    for (k = 0; k < 9u; k++) {
        int32_t lv = DRW_REG[reg][k] - '0', h, n, x[24], x0 = PX0 + 12 + (int32_t)k * 24;
        uint16_t c = KIND[k] == 2u ? BW_AMBER : KIND[k] == 0u ? UI_KC[0] : UI_KC[1];
        if (perc && k == 8u) lv = 0;            /* (PERC on: the 1' bar is off) */
        h = 6 + lv * 11, n = h / 4 + 1;
        for (i = 0; i < n && i < 24; i++) {
            int32_t sw = 1 + (n - i) * (3 + dv / 32) / n;
            x[i] = x0 + hw_wave(((uint32_t)(i * 9 + (int32_t)k * 41) + hw_ph * (2u + (uint32_t)dv / 48u)) & 255u) * sw / 64;
        }
        for (i = 0; i < n && i < 24; i++) x[i] -= 2;   /* (a beam: two ribbons side by side) */
        ui_glow_v(144 - h, 4, x, (uint32_t)(n < 24 ? n : 24), lv ? ui_mix(UI_K, c, 9, 16) : ui_mix(UI_K, c, 3, 16));
        for (i = 0; i < n && i < 24; i++) x[i] += 3;
        ui_glow_v(144 - h, 4, x, (uint32_t)(n < 24 ? n : 24), lv ? c : ui_mix(UI_K, c, 4, 16));
        if ((int32_t)k == pk)                   /* (PERC: a struck tip, fading and struck again) */
            ui_rect(x[0] - 2, 142 - h, 5, 5, ui_mix(UI_K, ui_acc, 16u - (hw_ph & 15u), 16u));
        else ui_rect(x[0] - 1, 143 - h, 3, 3, lv ? UI_W : UI_D0);
        if (lv && ck && ((hw_ph + k * 5u) % (1u + 12u - (uint32_t)ck / 12u)) == 0u)   /* (CLICK: a spark) */
            ui_rect(x[0] - 1 + (int32_t)(hw_ph % 5u) - 2, 136 - h - (int32_t)(hw_ph % 7u), 2, 2, UI_W);
    }
}

/* PHYS: the model's body, ringing: a string swinging in its modes (STRUCTURE adds the higher ones), struck and dying
 * away as DAMP lets it, or held swinging by BOW; a bar on its two cords bending; a drum head's rings running out
 * from where it is struck; SYMPATH's three strings shimmering under the string */
static void pic_phys(void)
{
    const volatile int32_t *p = trk[sel].p[ENG_PHYS];
    uint32_t md = phys_model(p);
    int32_t st = clamp(p[1], 0, 127), dmp = clamp(p[2], 0, 127), bw = clamp(p[3], 0, 127), y[55], i, j, m;
    int32_t t = (int32_t)(hw_ph & 63u), env = bw ? 48 + bw * 16 / 127 + (int32_t)(hw_ph % 3u) * bw / 64 :
                                                    64 - t * (16 + dmp) / 143;   /* (Q6: struck every 64 frames) */
    char r[16];
    phys_text(p, 3, r);
    ui_caption(N_PHYS_MODEL[md], r);
    if (env < 2) env = 2;
    if (md == PM_MEMB) {                        /* rings running out from the middle */
        for (j = 0; j < 4; j++) {
            int32_t rr = (int32_t)((hw_ph * 2u + (uint32_t)j * 16u) & 63u) + 4, px = 0, py = 0;
            uint32_t lit = (uint32_t)clamp(14 - rr * (8 + dmp / 12) / 64, 1, 14);
            for (i = 0; i <= 32; i++) {
                int32_t a = i * 8, wob = hw_wave(((uint32_t)(i * (3 + st / 32)) * 8u + hw_ph * 3u) & 255u) / 32;
                int32_t nx = 120 + hw_wave((uint32_t)(a + 64) & 255u) * (rr + wob) * 3 / (2 * 64);
                int32_t ny = 96 + hw_wave((uint32_t)a & 255u) * (rr + wob) * 3 / (4 * 64);
                if (i) ui_line(px, py, nx, ny, ui_mix(UI_K, UI_KC[j], lit, 16u));
                px = nx, py = ny;
            }
        }
        ui_rect(118, 94, 5, 5, ui_acc);
        return;
    }
    for (j = 0; j < (md == PM_MODAL ? 3 : 2); j++) {   /* a string (and its echo), or a bar's three edges */
        for (i = 0; i < 55; i++) {
            int32_t v = 0;
            for (m = 1; m <= 1 + st / 43; m++)      /* (the modes: STRUCTURE adds the higher ones) */
                v += hw_wave((uint32_t)(i * m * 128 / 54) & 255u) * hw_wave((hw_ph * (uint32_t)(3 + m * 2) + (uint32_t)(j * 9) + 64u) & 255u) / (64 * m);
            if (md == PM_MODAL) v = v * 2 / 3;  /* (a bar: stiffer, three lines thick) */
            y[i] = (md == PM_SYMP ? 78 : 96) + (md == PM_MODAL ? (j - 1) * 6 : 0) - v * 22 * env / (64 * 64);
        }
        ui_glow(PX0, 4, y, 55, j && md != PM_MODAL ? ui_mix(UI_K, UI_KC[1], 6, 16) : UI_KC[md == PM_MODAL ? 1 : 0]);
    }
    if (md == PM_MODAL) {                       /* (its cords, at the nodes) */
        ui_rect(PX0 + 12 * 4, 60, 2, 26, UI_M), ui_rect(PX0 + 42 * 4, 60, 2, 26, UI_M);
    } else {
        int32_t cy = md == PM_SYMP ? 78 : 96;
        ui_rect(PX0 - 2, cy - 8, 3, 16, UI_M), ui_rect(PX0 + 216, cy - 8, 3, 16, UI_M);
    }
    if (md == PM_SYMP)                          /* the three sympathetic strings, answering softly */
        for (j = 0; j < 3; j++) {
            for (i = 0; i < 55; i++)
                y[i] = 112 + j * 12 - hw_wave((uint32_t)(i * 128 / 54) & 255u) *
                       hw_wave((hw_ph * (uint32_t)(4 + j) + 64u) & 255u) * (env / 2 + 6) / (64 * 64 * 4);
            ui_glow(PX0 + 16, 4, y, 47, ui_mix(UI_K, UI_KC[1 + j], 9, 16));
        }
    ui_rect(PX0 + 4 + 208 * st / 127 - 2, md == PM_SYMP ? 90 : 108, 5, 5, ui_acc);   /* (where it is struck or bowed) */
}

/* PHASE: two cycles of the bent wave, smooth, WAVE the first, WAVE2 the second, the plain sine dim behind them (DCW:
 * how far from it they are bent), a light running along them; the bend's point marked */
static void pic_phase(void)
{
    const volatile int32_t *p = trk[sel].p[ENG_PHASE];
    uint32_t w1 = (uint32_t)clamp(p[0], 0, 7), w2 = (uint32_t)clamp(p[1], 0, 8), dcw;
    int32_t x, c, y[55], g[55], run = (int32_t)(hw_ph % 110u);
    pd_t b;
    char s[24], t[8], r[20], u[8];
    dcw = ((uint32_t)clamp(p[2], 0, 127) * 65535u / 127u * 56000u) >> 16;
    phase_text(p, 0, t);
    put_s(put_s(s, "WAVE "), t);
    phase_text(p, 1, u);
    put_s(put_s(r, "WAVE2 "), u);
    ui_caption(s, r);
    for (c = 0; c < 2; c++) {                   /* two cycles: WAVE, then WAVE2 (or WAVE again) */
        pd_setup(&b, c && w2 ? w2 - 1u : w1, dcw);
        for (x = 0; x < 55; x++) {
            y[x] = 96 - pd_wave(&b, (uint32_t)x * 65535u / 54u) * 44 / 32767;
            g[x] = 96 - hw_wave((uint32_t)(x * 256 / 54) & 255u) * 44 / 64;
        }
        ui_glow(PX0 + c * 108, 2, g, 55, UI_D0);
        ui_glow(PX0 + c * 108, 2, y, 55, c ? UI_KC[1] : UI_KC[0]);
        if (run / 55 == c) ui_rect(PX0 + c * 108 + (run % 55) * 2 - 2, y[run % 55] - 2, 5, 5, UI_W);
        ui_rect(PX0 + c * 108 + (int32_t)(b.x * 108u / 65535u) - 1, 142, 3, 4, ui_acc);   /* the bend's point */
    }
}

/* HOWL: the loop as a vortex (Audrey II's big knob, the circles round it): a ring for each step of FEEDBACK (awake:
 * HOWLING), as far apart as BODY is long, fading out as DAMP closes, torn by DRIVE's sparks; each in its knob's colour */
/* EditHOWL: the loop as aurora, moving (a frame every UI_ANIM_MS, ui_update): FEEDBACK wakes it (low, still lines
 * asleep; tall ribbons, faster, howling), BODY their length (short: tight waves), DAMP their light, DRIVE
 * their shape (round .. squared, torn); always four, in the knobs' colours (asleep: low, still, close) */
#define HW_RY (PY0 + 54)                        /* the ribbons' middle line */
static void pic_howl(void)
{
    static const uint8_t S[4] = {3, 5, 2, 4}, O[4] = {0, 90, 170, 40};
    const volatile int32_t *p = trk[sel].p[ENG_HOWL];
    int32_t fb = clamp(p[0], 0, 127), body = clamp(p[1], 0, 127), dmp = clamp(p[2], 0, 127), drv = clamp(p[3], 0, 127);
    int32_t n = 4, amp = 2 + fb * fb * 30 / (127 * 127), k = 12 - body * 8 / 127, sp = 1 + fb / 32;
    int32_t y[55], i, j, x;
    uint32_t lit = 16u - (uint32_t)(dmp * 10 / 127);
    char r[8];
    howl_text(p, 0, r);
    ui_caption(fb >= 82 ? "THE LOOP: HOWLING" : "THE LOOP: ASLEEP", r);
    for (j = n - 1; j >= 0; j--) {              /* (the first, FEEDBACK's colour, on top) */
        int32_t cy = HW_RY + (2 * j - (n - 1)) * (2 + fb * 5 / 127);   /* (asleep: close together) */
        for (i = 0; i < 55; i++) {
            uint32_t ph = (uint32_t)(i * k) + hw_ph * (uint32_t)(S[j] * sp) + O[j];
            int32_t v = hw_wave(ph & 255u) * 3 / 4 + hw_wave((ph / 2u + hw_ph + (uint32_t)j * 37u) & 255u) / 3;   /* (a slow ripple on it) */
            {                                   /* DRIVE: a soft knee, round .. squared */
                int32_t kn = 260 - drv * 2;
                v = v * (64 + kn) / (kn + (v < 0 ? -v : v));
            }
            if (drv > 80 && ((uint32_t)i * 7u + hw_ph * 13u + (uint32_t)j * 5u) % 37u == 0u) v = -v / 2;   /* (torn) */
            y[i] = cy + v * amp / 64;
        }
        ui_glow(PX0, 4, y, 55, ui_mix(UI_K, UI_KC[j], lit, 16u));
    }
    for (x = 0; x < 54; x += 2) ui_cell(x, 29, UI_D0);
}

/* Drone: the four walks as aurora (each in its knob colour, risen or sunk as it is now, waving as the tension and
 * BORGA let it; BORGA 0: still, dim), the tension under them (STOARBMA: the mark, the bar where it is now, rising over
 * GOHCCAT); moving (a frame every UI_ANIM_MS, ui_update) */
static void pic_drone(void)
{
    static const uint8_t S[4] = {2, 3, 1, 2}, O[4] = {0, 70, 150, 210};
    const dr_trk_t *D = &dr.t[sel];
    int32_t bo = clamp(trk[sel].dr_borga, 0, 100), st = clamp(trk[sel].dr_storm, 0, 100), tq = dr_tens15(sel);
    int32_t amp = bo ? 4 + bo * 6 / 100 + tq * 10 / 32767 : 0, sp = 1 + tq * 3 / 32767, y[55], i, j, w;
    char l[24], r[16];
    put_s(put_u(put_s(l, "BORGA "), (uint32_t)bo), "%");
    dr_rise_text(put_s(r, "> "), trk[sel].dr_rise, " ");
    ui_caption(l, trk[sel].dr_rise ? r : "NOW");
    for (j = 3; j >= 0; j--) {
        int32_t cy = 62 + j * 14 + (D->on ? D->w[j] * 7 / 32767 : 0);
        for (i = 0; i < 55; i++) {
            uint32_t ph = (uint32_t)(i * 5) + hw_ph * (uint32_t)(S[j] * sp) + O[j];
            int32_t v = hw_wave(ph & 255u) * 2 / 3 + hw_wave((ph / 3u + hw_ph + (uint32_t)j * 41u) & 255u) / 3;
            y[i] = cy + v * amp / 64;
        }
        ui_glow(PX0, 4, y, 55, bo ? UI_KC[j] : ui_mix(UI_K, UI_KC[j], 1, 3));
    }
    ui_text(PX0, 130, "STOARBMA", 1, UI_M);    /* the tension: now (filled), STOARBMA (the mark) */
    w = 146;
    ui_rect(80, 129, w, 10, UI_D0);
    ui_rect(80, 129, tq * w / 32767, 10, ui_mix(UI_KC[3], BW_MAGENTA, (uint32_t)tq >> 11, 16u));
    ui_rect(80 + st * (w - 2) / 100, 126, 2, 16, UI_W);
}

/* (2.0) Jiehkki: the piece as a glacier, its height the sound's (rising out of silence, its own notes; dying out
 * over its last fifth), the part played lit, where it is now marked; under it the four tracks, each its presence as
 * it is now and its own note; a crack of RUOHCAT flashes on the ice. ENDLESS: an even ridge, moving */
static void pic_jiehkki(void)
{
    static uint32_t hit_seen, hit_t, hit_x;
    uint32_t now = fm1_ms, e = jk.run ? now - jk.t0 : 0, L = jk.run ? jk.len : jk_len_ms(), x, t, at;
    int32_t base = 118, top, g;
    char l[28], r[12], *p;
    if (jk.run && L) {                          /* the caption: the time left, LENGTH */
        uint32_t s = (jk_left(now) + 999u) / 1000u;
        p = l;
        if (s >= 3600u) p = put_u(p, s / 3600u), *p++ = ':', *p++ = (char)('0' + s / 600u % 6u), *p++ = (char)('0' + s / 60u % 10u);
        else p = put_u(p, s / 60u);             /* (2.1: H:MM:SS from an hour on) */
        *p++ = ':', *p++ = (char)('0' + s % 60u / 10u), *p++ = (char)('0' + s % 10u);
        put_s(p, jk.own && s < 3600u ? " LEFT, ITS OWN" : " LEFT");   /* (hours: no room for ITS OWN) */
    } else if (jk.run) {
        uint32_t s = e / 1000u;
        p = put_s(put_u(put_s(l, "PLAYING "), s / 60u), ":"), *p++ = (char)('0' + s % 60u / 10u), *p++ = (char)('0' + s % 10u), *p = 0;
    } else
        put_s(l, tracks_latched() || playing ? "START: THESE NOTES" : "START: OWN NOTES");
    put_s(r, JK_LEN_NAME[clamp(jk_len, 0, JK_NLEN - 1)]);
    ui_caption(l, r);
    at = L && jk.run ? (uint32_t)((uint64_t)(e < L ? e : L) * 216u / L) : 0;
    for (x = 0; x < 216u; x += 3u) {            /* the glacier, a column every 3 px */
        uint32_t own = jk.run ? jk.own : !(tracks_latched() || playing);
        int32_t w;
        g = L ? jk_arc_at((uint32_t)((uint64_t)L * x / 216u), L, own) : 26000;
        w = hw_wave((x * 2u + hw_ph * (L ? 0u : 1u)) & 255u) / 16 + hw_wave((x * 7u + 40u) & 255u) / 24;   /* (its ice) */
        top = base - 8 - g * 54 / 32767 + w;
        ui_rect(PX0 + (int32_t)x, top, 2, base - top, x < at ? ui_mix(UI_K, ui_acc, 12, 16) : UI_D);
        ui_rect(PX0 + (int32_t)x, top, 2, 2, x < at ? UI_W : UI_L);
    }
    if (jk.run && L) ui_rect(PX0 + (int32_t)at, 50, 2, base - 48, UI_W);   /* (now) */
    if (ru_hit != hit_seen) hit_seen = ru_hit, hit_t = now, hit_x = (hit_x * 7u + 61u) % 200u;
    if (now - hit_t < 400u) {                   /* (RUOHCAT: a crack on the ice) */
        int32_t cx = PX0 + 8 + (int32_t)hit_x, cy = 66 + (int32_t)(hit_x % 23u);
        uint16_t c = ru_last == RU_DRIP ? BW_SKY : ru_last == RU_BOOM ? BW_VIOLET : UI_W;
        ui_line(cx, cy, cx + 5, cy + 7, c), ui_line(cx + 5, cy + 7, cx + 2, cy + 13, c), ui_line(cx + 2, cy + 13, cx + 8, cy + 20, c);
    }
    for (t = 0; t < NT; t++) {                  /* the tracks: presence, their own note */
        int32_t tx = PX0 + (int32_t)t * 55, gw = jk_tga[t] * 50 / 32767;
        char n[8];
        ui_text(tx, 126, (char[]){'T', (char)('1' + t), 0}, 1, UI_L);
        if (jk.run && jk.note[t]) ui_note(n, jk.note[t]), ui_text(tx + 22, 126, n, 1, UI_KC[t]);
        ui_rect(tx, 138, 50, 4, UI_D0);
        ui_rect(tx, 138, gw, 4, UI_KC[t]);
    }
}

/* (2.2) JAHKI's page: the season's picture, small and moving (a pixel a cell); under it the year as a band of its
 * eight seasons, the year's place on it; what the season leans now */
static void yr_row(uint32_t y, const uint16_t *col)
{
    uint32_t x = 0, e;
    while (x < PIC_W) {
        for (e = x + 1u; e < PIC_W && col[e] == col[x]; e++)
            ;
        ui_rect(62 + (int32_t)x, 46 + (int32_t)y, (int32_t)(e - x), 1, col[x]);
        x = e;
    }
}
static int yr_want(uint32_t y) { return ui_in(62, 46 + (int32_t)y, PIC_W, 1); }   /* (the strip's rows only) */
static void pic_jahki(void)
{
    static const uint16_t SC[YR_NS] = {RGB(0x1c, 0x2a, 0x6e), RGB(0x9c, 0xc8, 0xf0), RGB(0x3f, 0xb9, 0x50),
                                       RGB(0x7c, 0xd8, 0x6a), RGB(0xff, 0xcb, 0x47), RGB(0xd9, 0xa4, 0x41),
                                       RGB(0xb0, 0x5a, 0x3a), RGB(0x6a, 0x6e, 0x9a)};   /* (a season's colour) */
    uint32_t s = (uint32_t)clamp(yr_season, 0, YR_NS - 1), at = (uint32_t)((uint64_t)yr_ph * 216u >> 32), k;
    char l[28], r[12], *p;
    put_s(l, YR_NAME[s]);
    put_s(r, YR_LEN_NAME[clamp(yr_len, 0, YR_NLEN - 1)]);
    ui_caption(l, r);
    pic_anim_rows(yr_pic(), fm1_ms, yr_want, yr_row);
    for (k = 0; k < YR_NS; k++)                 /* the year: its seasons, the one now lit */
        ui_rect(PX0 + (int32_t)k * 27, 120, 26, 8, k == s ? SC[k] : ui_mix(UI_K, SC[k], 5, 16));
    ui_rect(PX0 + (int32_t)at, 116, 2, 16, UI_W);
    p = put_s(l, "CUT "), *p++ = yr_cut < 0 ? '-' : '+', p = put_u(p, (uint32_t)(yr_cut < 0 ? -yr_cut : yr_cut) >> 8);
    p = put_s(p, " SPACE "), *p++ = rv_lean < 0 ? '-' : '+', p = put_u(p, (uint32_t)(rv_lean < 0 ? -rv_lean : rv_lean));
    put_s(put_u(put_s(p, " SHIM "), (uint32_t)rv_shq * 100u / 16u), "%");
    ui_text(PX0, 137, yr_depth > 0 ? l : "DEPTH 0: THE YEAR ONLY TURNS", 1, UI_L);
}

/* (2.1.4) TIDE's page: the sea, its level the tide's now (down the page as it ebbs), what it is doing and when the
 * next ebb is due; GUARD's hand on the level, in dB, while it holds a swell down */
static void pic_tide(void)
{
    static const char *const ST[4] = {"THE TIDE IS IN", "THE TIDE GOES OUT", "THE TIDE IS OUT", "THE TIDE COMES BACK"};
    int32_t lv = td_lv, y = 60 + (int32_t)((-lv > TD_DB(36.0) ? TD_DB(36.0) : -lv) / (TD_DB(36.0) / 56)), gv = -td_gov_shown;
    uint32_t k;
    char l[28], r[12], *p;
    put_s(r, TD_NAME[clamp(td_mode, 0, TD_NMODE - 1)]);
    ui_caption(ST[td_st & 3u], r);
    for (k = 0; k < 6u; k++)                    /* (the sea: its surface at the tide's level, waves on it) */
        ui_rect(PX0, y + (int32_t)k * 10, 216, (int32_t)(k ? 9 : 2), k ? ui_mix(UI_K, UI_KC[0], 10 - (int32_t)k, 16) : UI_KC[0]);
    for (k = 0; k < 9u; k++)
        ui_rect(PX0 + (int32_t)((k * 27u + fm1_ms / 120u) % 216u), y - 2, 8, 2, UI_W);
    if (td_mode != TD_OFF && td_st == TS_IN) {
        uint32_t m = (td_next - fm1_ms) / 60000u + 1u;
        p = put_u(put_s(l, "THE NEXT EBB IN ABOUT "), m * TD_SPEED > 0u ? m : 1u);
        put_s(p, " MIN");
    } else {
        p = put_s(l, td_st == TS_IN ? "TIDE OFF" : "LEVEL -");
        if (td_st != TS_IN) put_s(put_u(p, (uint32_t)(-lv / TD_DB(1.0))), " DB");
    }
    ui_text(PX0, 126, l, 1, UI_L);
    p = put_s(l, "GUARD ");
    if (!td_guard) put_s(p, "OFF");
    else if (gv < TD_DB(0.5)) put_s(p, "RESTING");
    else put_s(put_u(put_s(p, "HOLDS -"), (uint32_t)(gv / TD_DB(1.0))), " DB");
    ui_text(PX0, 137, l, 1, td_guard && gv >= TD_DB(0.5) ? UI_W : UI_L);
}

/* (2.0) RUOHCAT's page: the four sample slots as strips of ice, each as long as its sample, the ones SAMPLE plays
 * lit, a sample playing a white line moving along it; RUOHCAT's crack flashing as on JIEHKKI */
static void pic_ruohcat(void)
{
    static uint32_t hit_seen, hit_t;
    uint32_t k, i, ready = 0, now = fm1_ms;
    char l[28], r[12];
    for (k = 0; k < SMP_SLOTS; k++) ready += smp[k].ready;
    if (!ready) put_s(l, "NO SAMPLES: THE EDITOR");
    else put_s(put_u(put_s(l, "SAMPLES "), ready), ready == 1u ? " SLOT" : " SLOTS");
    if (jk_ruo <= 0) put_s(r, "OFF");
    else put_s(put_u(r, (uint32_t)clamp(jk_ruo, 0, 100)), " %");
    ui_caption(l, r);
    if (ru_hit != hit_seen) hit_seen = ru_hit, hit_t = now;
    for (k = 0; k < SMP_SLOTS; k++) {
        int32_t y = 56 + (int32_t)k * 21, w = smp[k].ready ? (int32_t)((uint64_t)smp[k].n * 150u / SMP_MAX_N) : 0;
        int on = smp[k].ready && (ru_smp >= RU_NSMP - 1 || ru_smp == (int32_t)k + 1);
        uint16_t c = on ? UI_KC[k] : UI_L;
        ui_text(PX0, y, (char[]){'S', (char)('1' + k), 0}, 1, c);
        ui_text(PX0 + 20, y, smp[k].ready ? smp[k].name : "EMPTY", 1, on ? UI_W : UI_L);
        ui_rect(PX0 + 64, y + 4, 150, 6, UI_D0);
        if (w) ui_rect(PX0 + 64, y + 4, w < 2 ? 2 : w, 6, on ? ui_mix(UI_K, c, 12, 16) : UI_D);
        for (i = 0; i < RS_N; i++)              /* (a sample playing: where) */
            if (ru_sp[i].on && ru_sp[i].slot == k && smp[k].n)
                ui_rect(PX0 + 64 + (int32_t)((uint64_t)ru_sp[i].pos * 150u / SMP_MAX_N), y + 1, 2, 12, UI_W);
    }
    if (now - hit_t < 300u) ui_rect(PX0, 141, 214, 2, ru_last == RU_SMP ? UI_W : BW_SKY);   /* (RUOHCAT: a sound begun) */
}

/* (2.2) EditJiekna: the singing ice as a standing wave on a sheet of ice, its turns the harmonics (HOLLOW: the odd ones,
 * the wave turned over at the ends), drawn twice, its echoes fainter as RING lets them die (or not), BRITTLE pulling the
 * turns apart; a strike's spark at the left end, a bow's stroke across it; moving (UI_ANIM_MS) */
static void pic_jiekna(void)
{
    const volatile int32_t *p = trk[sel].p[ENG_JIEKNA];
    int32_t st = clamp(p[0], 0, 127), rg = clamp(p[1], 0, 127), ho = clamp(p[2], 0, 127), br = clamp(p[3], 0, 127);
    int32_t y[55], i, j, n = ho >= 64 ? 3 : 2, d;
    char l[16], r[16];
    put_s(l, st > 107 ? "STRIKE" : st < 20 ? "BOW" : "STRIKE + BOW");
    put_s(r, ho >= 64 ? "PIPE" : "STRING");
    ui_caption(l, r);
    ui_rect(PX0, 132, 216, 2, ui_mix(UI_K, UI_KC[2], 6u, 16u));   /* (the ice) */
    for (j = 0; j < 4; j++) {                   /* the wave, its echoes fainter by RING */
        uint32_t lv = (uint32_t)clamp(12 - j * (14 - rg / 10) / 3, 2, 12);
        for (i = 0; i < 55; i++) {
            int32_t ph = i * 256 * n / 54 + (br * i * i) / 300;   /* (BRITTLE: the turns pulled apart) */
            d = hw_wave((uint32_t)(ph + j * 9) & 255u) * hw_wave((hw_ph * (uint32_t)(4 + j)) & 255u) / 64;
            y[i] = 92 + d * (30 - j * 6) / 64;
        }
        ui_glow(PX0, 4, y, 55, ui_mix(UI_K, j ? UI_KC[1] : UI_KC[0], lv, 16u));
    }
    if (st > 20) ui_rect(PX0, 86 + (int32_t)(hw_ph % 3u) * 4, 5, 5, ui_mix(UI_K, ui_acc, (uint32_t)(st / 9), 16u));   /* (the strike) */
    if (st < 107) {                             /* (the bow) */
        int32_t bx = PX0 + 40 + hw_wave((hw_ph * 2u) & 255u) / 2;
        ui_line(bx, 60, bx + 50, 124, ui_mix(UI_K, UI_KC[3], (uint32_t)((127 - st) / 9 + 2), 16u));
    }
}

/* (2.0) EditBiegga: the wind as streaks blowing across, torn into gusts (GUST: how far they swing and how fast),
 * their colour TONE's (dark .. bright); HOWL's whistle a thin line singing through them, tighter as it narrows; SNOW's
 * grains drifting down and across; moving (a frame every UI_ANIM_MS) */
static void pic_biegga(void)
{
    const volatile int32_t *p = trk[sel].p[ENG_BIEGGA];
    int32_t g = clamp(p[0], 0, 127), h = clamp(p[1], 0, 127), tn = clamp(p[2], 0, 127), sn = clamp(p[3], 0, 127);
    int32_t y[55], i, j, k;
    char l[16], r[16];
    put_s(put_u(put_s(l, "GUST "), (uint32_t)(g * 100 / 127)), "%");
    put_s(put_u(put_s(r, "HOWL "), (uint32_t)(h * 100 / 127)), "%");
    ui_caption(l, r);
    for (j = 0; j < 6; j++) {                   /* the streaks */
        uint32_t sp = 3u + (uint32_t)j % 3u + (uint32_t)g / 24u;
        for (i = 0; i < 55; i++) {
            uint32_t ph = (uint32_t)(i * (3 + j)) + hw_ph * sp + (uint32_t)j * 37u;
            y[i] = 52 + j * 16 + hw_wave(ph & 255u) * (2 + g / 16) / 64 + hw_wave((ph / 2u + hw_ph) & 255u) / 32;
        }
        for (i = 0; i + 1 < 55; i++)            /* (torn: a gust's dash, a lull's gap) */
            if (hw_wave(((uint32_t)i * 9u + hw_ph * sp * 2u + (uint32_t)j * 70u) & 255u) > 40 - g / 2)
                ui_line(PX0 + i * 4, y[i], PX0 + i * 4 + 4, y[i + 1],
                        ui_mix(UI_K, ui_mix(UI_KC[0], UI_W, (uint32_t)tn, 127u), (uint32_t)(5 + j * 2), 16u));
    }
    if (h > 8) {                                /* the whistle */
        for (i = 0; i < 55; i++)
            y[i] = 98 + hw_wave(((uint32_t)i * (uint32_t)(4 + h / 8) + hw_ph * 6u) & 255u) * (4 + (127 - h) / 16) / 64;
        ui_glow(PX0, 4, y, 55, ui_mix(UI_K, UI_KC[1], (uint32_t)(4 + h / 10), 16u));
    }
    for (k = 0; k < sn / 4; k++) {              /* the snow */
        int32_t sx = (int32_t)(((uint32_t)k * 53u + hw_ph * (2u + (uint32_t)k % 3u)) % 216u);
        int32_t sy = 46 + (int32_t)(((uint32_t)k * 37u + hw_ph * (1u + (uint32_t)k % 2u)) % 100u);
        ui_rect(PX0 + sx, sy, 2, 2, (k & 3) ? UI_L : UI_W);
    }
}

/* (2.1.6) EditDeep: the four generators as four waves, the deepest lowest and slowest (DEPTH's tunings), each bent by the
 * one above it as COUPLE rises, breathing (DRIFT: their brightness rising and falling, each its own), their light as
 * TONE opens; moving (UI_ANIM_MS) */
static void pic_deep(void)
{
    static const uint16_t R[4][4] = {{4, 4, 4, 4}, {2, 4, 4, 6}, {1, 2, 4, 6}, {1, 2, 4, 4}};   /* (DP_RAT's, x 4) */
    const volatile int32_t *p = trk[sel].p[ENG_DEEP];
    int32_t dp = clamp(p[0], 0, 127), cp = clamp(p[1], 0, 127), dr = clamp(p[2], 0, 127), tn = clamp(p[3], 0, 127);
    int32_t y[55], i, j, si = dp * 3 / 128, cm = dp_cell(clamp(p[0], 0, DP_MAX)), an = -1;
    char l[16], r[16], t[12];
    if (cm)                                     /* (2.2: CELL, the selected track's anchor: its voice) */
        for (i = 0; i < (int32_t)NV && an < 0; i++)
            if (vc[i].stage != ST_OFF && vc[i].trk == sel && vc[i].eng == ENG_DEEP) an = i;
    dp_text(p, 0u, t);
    put_s(t[0] >= '0' && t[0] <= '9' ? put_s(l, "DEPTH ") : l, t);
    put_s(put_u(put_s(r, "COUPLE "), (uint32_t)(cp * 100 / 127)), "%");
    ui_caption(l, r);
    for (j = 0; j < 4; j++) {
        uint32_t cyc = R[si][j] + (j == 3 && si == 3);   /* (the rub: a hair faster than the note) */
        int32_t base = 132 - j * 24, amp = 6 + (3 - j) * 3 + (j == 0) * dp / 32;
        uint32_t lv = (uint32_t)clamp(6 + tn / 16 + hw_wave((hw_ph / 3u + (uint32_t)j * 64u) & 255u) * dr / 127 / 16, 3, 15);
        if (cm) {                               /* (CELL: the anchor's wave as DEPTH puts it, each woken one at its
                                                 * note above it, as bright as it sounds; a silent one dim) */
            int32_t d = an >= 0 && j ? (int32_t)dr_note[an][j] - (int32_t)vc[an].note : 0;
            cyc = j ? (uint32_t)clamp(4 + d / 3, 1, 16) : 4u >> (cm - 1);
            if (j) lv = an >= 0 ? (uint32_t)clamp((int32_t)lv * dr_lv[an][j] / 32767, 1, 15) : 1u;
        }
        for (i = 0; i < 55; i++) {
            uint32_t ph = (uint32_t)i * cyc * 256u / 27u + hw_ph * cyc;
            int32_t bend = hw_wave(((uint32_t)i * 9u + hw_ph * 3u + (uint32_t)j * 40u) & 255u) * cp / 127;   /* (COUPLE) */
            y[i] = base + hw_wave((ph + (uint32_t)bend) & 255u) * amp / 64;
        }
        ui_glow(PX0, 4, y, 55, ui_mix(UI_K, UI_KC[j], lv, 16u));
    }
}

static void pic_source(void)                    /* the nine sources, the track's in the accent; LATCH */
{
    int32_t i, e = (int32_t)sel_eng();
    ui_caption("SOURCE", 0);
    for (i = 0; i < (int32_t)NENG; i++) {
        int32_t y = 43 + i * 11;                /* (2.1.6: eleven of them, 11 px apart) */
        if (i == e) ui_rect(PX0, y - 2, 108, 11, UI_D);
        ui_text(PX0 + 4, y, i == e ? ">" : " ", 1, ui_acc);
        ui_text(PX0 + 16, y, ENGINES[i]->name, 1, i == e ? ui_acc : UI_M);
    }
    ui_text(140, 60, "LATCH", 1, UI_M);
    ui_rect(140, 74, 64, 24, trk[sel].latch ? ui_acc : UI_D);
    ui_text(140 + (trk[sel].latch ? 16 : 8), 78, trk[sel].latch ? "ON" : "OFF", 2, trk[sel].latch ? UI_K : UI_L);
    {                                           /* (2.2.1) MORPH, from HOME: a bar */
        int32_t m = clamp(trk[sel].morph, 0, 127);
        ui_text(140, 112, "MORPH", 1, UI_M);
        ui_rect(140, 126, 64, 6, UI_D);
        if (m) ui_rect(140, 126, 1 + m * 63 / 127, 6, ui_acc);
    }
}

static void pic_env(void)                       /* Env: the shape of the track's ATTACK, DECAY, SUSTAIN, RELEASE as a
                                                 * ribbon of aurora, each stage in its knob's colour, its light hanging
                                                 * down under it as a curtain, swaying (an aurora page: ui_anim_page) */
{
    const volatile int32_t *e = trk[sel].env;
    int32_t wa = 2 + clamp(e[0], 0, 127) * 18 / 127, wd = 2 + clamp(e[1], 0, 127) * 12 / 127;
    int32_t wr = 2 + clamp(e[3], 0, 127) * 14 / 127, ws = 53 - wa - wd - wr, ys = 28 - clamp(e[2], 0, 127) * 25 / 127;
    int32_t x, ev[55], y[55], st[55], i, j;
    for (x = 0; x <= 54; x++) {                 /* the level a column (28: 0, 3: full) */
        if (x <= wa) ev[x] = 28 - 25 * x / wa;
        else if (x <= wa + wd) ev[x] = 3 + (ys - 3) * (x - wa) / wd;
        else if (x <= wa + wd + ws) ev[x] = ys;
        else ev[x] = ys + (28 - ys) * (x - wa - wd - ws) / wr;
        if (ev[x] > 28) ev[x] = 28;
        st[x] = x < wa ? 0 : x < wa + wd ? 1 : x < wa + wd + ws ? 2 : 3;
        y[x] = 50 + (ev[x] - 3) * 96 / 25 + hw_wave(((uint32_t)x * 11u + hw_ph * 3u) & 255u) / 40;   /* (a shimmer) */
    }
    ui_text(PX0 + (wa / 2) * 4, 31, "A", 1, UI_KC[0]);   /* (each stage in its knob's colour) */
    ui_text(PX0 + (wa + wd / 2) * 4, 31, "D", 1, UI_KC[1]);
    ui_text(PX0 + (wa + wd + ws / 2) * 4, 31, "S", 1, UI_KC[2]);
    ui_text(PX0 + (wa + wd + ws + wr / 2) * 4, 31, "R", 1, UI_KC[3]);
    for (x = 0; x < 54; x++) {                  /* the curtain: a ray a column, from the ribbon down, fading */
        int32_t top = y[x] + 3, len = 146 - top, px = PX0 + x * 4 + 2, py = top, s;
        for (s = 4; s <= len; s += 4) {
            int32_t nx = PX0 + x * 4 + 2 + hw_wave(((uint32_t)(s * 4 + x * 19) + hw_ph * 2u) & 255u) * s / (64 * 30);
            ui_line(px, py, nx, top + s, ui_mix(UI_K, UI_KC[st[x]], (uint32_t)clamp(9 - s * 9 / (len + 8), 1, 9), 16u));
            px = nx, py = top + s;
        }
    }
    for (j = 0, i = 0; i <= 54; i++)            /* the ribbon: a stage at a time, in its colour */
        if (i == 54 || st[i] != st[j]) {
            uint32_t n = (uint32_t)(i - j + 1 > 55 - j ? 55 - j : i - j + 1);
            if (n > 1) ui_glow(PX0 + 2 + j * 4, 4, y + j, n, UI_KC[st[j]]);
            j = i;
        }
    ui_rect(PX0 + wa * 4, y[wa] - 2, 5, 5, ui_acc);   /* (the peak) */
}

static void pic_env2(void)                      /* (2.2) Env 2: the envelope over a few seconds as a ribbon (its
                                                 * wait first, ONSET; LOOP's turns), and under it the four voice steps,
                                                 * where each sits in the stereo field (SPREAD) and how far off its pitch
                                                 * (DETUNE), the next one lit */
{
    const volatile int32_t *e = trk[sel].env;
    int32_t lp = clamp(trk[sel].e_loop, 0, NELOOP - 1), on = clamp(trk[sel].e_onset, 0, 100);
    int32_t sp = clamp(trk[sel].spread, 0, 100), dt = clamp(trk[sel].detune, 0, 100);
    int32_t wa = 2 + clamp(e[0], 0, 127) * 10 / 127, wd = 2 + clamp(e[1], 0, 127) * 8 / 127, ys = 28 - clamp(e[2], 0, 127) * 25 / 127;
    int32_t w0 = on * 14 / 100, y[54], x, k, lo;
    char l[24];
    put_s(put_s(l, "LOOP "), EL_NAME[lp]);
    ui_caption(l, 0);
    lo = lp == EL_PULSE ? 28 : ys;              /* (where a turn goes down to) */
    for (x = 0; x < 54; x++) {                  /* the level a column (28: 0, 3: full) */
        int32_t v, c = x - w0, p = c - wa;
        if (c < 0) v = 28;                      /* (the wait) */
        else if (p <= 0) v = 28 - 25 * c / wa;  /* (the attack) */
        else if (!lp) v = p <= wd ? 3 + (ys - 3) * p / wd : ys;
        else {                                  /* (the turns: down over DECAY, up over ATTACK) */
            p %= wa + wd;
            v = p < wd ? 3 + (lo - 3) * p / wd : lo + (3 - lo) * (p - wd) / wa;
        }
        y[x] = 50 + (v - 3) * 70 / 25 + hw_wave(((uint32_t)x * 11u + hw_ph * 3u) & 255u) / 40;
    }
    if (w0 > 1) ui_text(PX0 + 2, 104, "WAIT", 1, UI_KC[1]);
    ui_glow(PX0 + 2, 4, y, 54, UI_KC[0]);
    for (k = 0; k < 4; k++) {                   /* the steps: left .. right by SPREAD, up and down by DETUNE */
        int32_t px = PX0 + 104 + VS_PAN[k] * sp / 100 * 96 / 32767, py = 126 - VS_DET[k] * dt * 6 / 100;
        uint16_t c = (uint32_t)k == (vs_next[sel] & 3u) ? ui_acc : UI_KC[2];
        ui_rect(px - 3, py - 3, 7, 7, c);
    }
    ui_rect(PX0 + 8, 126, 192, 1, UI_KC[3]);    /* (the stereo field, L .. R) */
    ui_text(PX0, 132, "L", 1, UI_M), ui_text(PX0 + 206, 132, "R", 1, UI_M);
}

static int ui_anim_page(uint32_t p)             /* the pages whose ribbons move (ui_update) */
{
    return p == PG_DRONE || p == PG_ENV || p == PG_TAPE || p == PG_GRAIN || p == PG_DELAY || p == PG_SPACE || p == PG_LFO ||
           p == PG_MIX1 || p == PG_MIX2 || p == PG_MASTER || p == PG_DRIVE || p == PG_SOUND || p == PG_FMOP || p == PG_FMALGO || p == PG_SCALE ||
           p == PG_CHORD || p == PG_PERFORM || p == PG_ARP || p == PG_LOOP || p == PG_AIR || p == PG_JIEHKKI ||
           p == PG_RUOHCAT || p == PG_JAHKI || p == PG_ENV2 || p == PG_TIDE || p == PG_DRIFT || p == PG_NET;
}

/* ---- the aurora pages (Arctic Scream p0larpatch, after the DRONE and Holvut pages): every knob a ribbon of northern
 * lights, moving (a frame every UI_ANIM_MS, ui_update; hw_ph), drawn in y 44 .. 147 (ui_anim_page's region) */
static uint16_t au_lit(uint16_t c, int32_t v, int32_t mx)   /* c lit as v of mx: a glow even at 0 */
{
    return ui_mix(UI_K, c, 4u + (uint32_t)(clamp(v, 0, mx) * 12 / (mx ? mx : 1)), 16u);
}

/* LOOP (1.4, a HOWL track's): four ribbons, a knob each: GATE lets the first die away to the right (its tail), BLOOM
 * gives the second echoes above and below it, LOWCUT takes the slow swell out of the third (only the fast ripple
 * left), EXCITE rides sparks of the sample along the fourth; all 0: four quiet ribbons */
static void pic_loop(void)
{
    static const uint8_t S[4] = {3, 2, 4, 3}, O[4] = {0, 90, 170, 40};
    const volatile int32_t *X = trk[sel].hw_x;
    int32_t gate = clamp(X[HX_GATE], 0, 127), bl = clamp(X[HX_BLOOM], 0, 127), lc = clamp(X[HX_LCUT], 0, 127);
    int32_t ex = clamp(X[HX_EXCITE], 0, 127), y[55], i, j, e;
    char r[16];
    if (ex) hx_text(r, HX_EXCITE, ex, sel);
    ui_caption("THE LOOP", ex ? r : "");
    for (j = 3; j >= 0; j--) {
        int32_t cy = 60 + j * 22, v = X[j] < 0 ? 0 : X[j] > 127 ? 127 : X[j];
        for (i = 0; i < 55; i++) {
            uint32_t ph = (uint32_t)(i * (j == 2 ? 6 + lc * 10 / 127 : 6)) + hw_ph * (uint32_t)S[j] + O[j];
            int32_t w = hw_wave(ph & 255u) * 2 / 3, a = 9;
            if (j != 2 || lc < 120) w += hw_wave((ph / 3u + hw_ph + (uint32_t)j * 37u) & 255u) * (j == 2 ? 127 - lc : 127) / 381;
            if (j == 0) a = 9 - 9 * gate * i / (127 * 54);   /* (GATE: the tail dies) */
            y[i] = cy + w * a / 64;
        }
        if (j == 1 && bl) {                     /* (BLOOM: its echoes) */
            int32_t z[55], d = 2 + bl * 6 / 127;
            for (e = -1; e <= 1; e += 2) {
                for (i = 0; i < 55; i++) z[i] = y[i] + e * d;
                ui_glow(PX0, 4, z, 55, ui_mix(UI_K, UI_KC[1], 2u + (uint32_t)bl * 4u / 127u, 16u));
            }
        }
        ui_glow(PX0, 4, y, 55, au_lit(UI_KC[j], v, 127));
        if (j == 3 && ex)                       /* (EXCITE: the sample's sparks along it) */
            for (e = 0; e < 2 + ex * 8 / 127; e++) {
                i = (int32_t)(((uint32_t)e * 23u + hw_ph * (2u + (uint32_t)e % 3u)) % 55u);
                ui_rect(PX0 + i * 4 - 1, y[i] - 1, 3, 3, UI_W);
            }
    }
}

/* MIXER 1: each track a curtain of four standing ribbons (LEVEL, DLY, REV, GRAIN in the knobs' colours), as tall as
 * they are turned, swaying more at the top; MIXER 2: each track a ribbon across the stereo field, its crest at PAN */
static void pic_mix(void)
{
    int32_t t, m, i;
    ui_caption(page == PG_MIX1 ? "LEVEL DLY REV GRAIN" : "PAN  L . . . . C . . . . R", 0);
    if (page == PG_MIX1) {
        for (t = 0; t < (int32_t)NT; t++) {
            int32_t x0 = PX0 + t * 54 + 6;
            char lab[3] = {'T', (char)('1' + t), 0};
            volatile int32_t *const V[4] = {&trk[t].level, &trk[t].dly, &trk[t].rev, &trk[t].grn};
            for (m = 0; m < 4; m++) {
                int32_t v = clamp(*V[m], 0, 127), h = 4 + v * 72 / 127, n = h / 4 + 1, x[20];
                uint16_t c = m ? UI_KC[m] : wv_col((uint32_t)t);
                for (i = 0; i < n && i < 20; i++) {   /* (from the top down: the top sways most) */
                    int32_t sw = 1 + (n - i) * 4 / n;
                    x[i] = x0 + m * 11 + hw_wave((uint32_t)(i * 9 + (int32_t)hw_ph * 2 + t * 60 + m * 37) & 255u) * sw / 64;
                }
                ui_glow_v(128 - h, 4, x, (uint32_t)(n < 20 ? n : 20), t == (int32_t)sel ? c : ui_mix(UI_K, c, 2, 3));
                ui_rect(x[0] - 1, 127 - h, 3, 3, v ? UI_W : UI_M0);   /* (its tip) */
            }
            ui_text(x0 + 10, 136, lab, 1, t == (int32_t)sel ? ui_acc : UI_M);
        }
        return;
    }
    for (i = 0; i < 26; i++) ui_rect(132, 50 + i * 4, 1, 2, UI_D0);   /* (the middle) */
    for (t = 0; t < (int32_t)NT; t++) {
        int32_t cy = 62 + t * 22, px = 40 + clamp(trk[t].pan, 0, 127) * 184 / 127, y[48], x;
        char lab[3] = {'T', (char)('1' + t), 0};
        for (i = 0; i < 48; i++) {
            int32_t d = 40 + i * 4 - px, env = d < -40 || d > 40 ? 0 : 1600 - d * d;   /* (the crest: a parabola) */
            x = hw_wave((uint32_t)(i * 7 + (int32_t)hw_ph * 3 + t * 50) & 255u);
            y[i] = cy + x * (2 + env * 9 / 1600) / 64 - env * 6 / 1600;
        }
        ui_glow(40, 4, y, 48, t == (int32_t)sel ? wv_col((uint32_t)t) : ui_mix(UI_K, wv_col((uint32_t)t), 2, 3));
        ui_rect(px - 1, cy - 12, 3, 3, UI_W);
        ui_text(PX0, cy - 4, lab, 1, t == (int32_t)sel ? ui_acc : UI_M);
    }
}

/* (2.1.8) DRIFT's page: the four tracks as MIXER 2's waves, each where DRIFT's walk has taken it now, as tall as its
 * level is now (a track gone far off: low and dim) */
static void pic_drift(void)
{
    int32_t t, i;
    ui_caption(df_amt > 0 ? "THE MIX DRIFTS" : "THE MIX AS SET", df_amt > 0 ? "ON" : "OFF");
    for (i = 0; i < 26; i++) ui_rect(132, 50 + i * 4, 1, 2, UI_D0);   /* (the middle) */
    for (t = 0; t < (int32_t)NT; t++) {
        int32_t g = df_tga[t], cy = 62 + t * 22, pan = clamp(trk[t].pan + df_pan[t], 0, 127), px = 40 + pan * 184 / 127, y[48], x;
        int32_t h = 2 + g * 9 / 32767;          /* (its crest: as high as its level) */
        uint16_t c = ui_mix(UI_K, wv_col((uint32_t)t), (uint32_t)(4 + g * 12 / 32767), 16u);
        char lab[3] = {'T', (char)('1' + t), 0};
        for (i = 0; i < 48; i++) {
            int32_t d = 40 + i * 4 - px, env = d < -40 || d > 40 ? 0 : 1600 - d * d;
            x = hw_wave((uint32_t)(i * 7 + (int32_t)hw_ph * 3 + t * 50) & 255u);
            y[i] = cy + x * (1 + env * h / 1600) / 64 - env * h * 2 / 3 / 1600;
        }
        ui_glow(40, 4, y, 48, c);
        ui_rect(px - 1, cy - 12, 3, 3, g > 16000 ? UI_W : UI_M);
        ui_text(PX0, cy - 4, lab, 1, UI_M);
    }
}

/* TAPE: four ribbons, a knob each: WOW wobbles the first, SATURATION squares the second off, TONE ripples and lights
 * the third, HISS frays the fourth; all 0: bypassed, four still dim lines */
static void pic_tape(void)
{
    static const uint8_t S[4] = {1, 2, 3, 2}, O[4] = {0, 80, 160, 30};
    int32_t on = tf_wow | tf_sat | tf_tone | tf_hiss, wow = clamp(tf_wow, 0, 127), sat = clamp(tf_sat, 0, 127);
    int32_t tone = clamp(tf_tone, 0, 127), hiss = clamp(tf_hiss, 0, 127), y[55], i, j;
    ui_caption("OVER THE WHOLE MIX", on ? "ON" : "BYPASS");
    for (j = 3; j >= 0; j--) {
        int32_t cy = 62 + j * 18, v = j == 0 ? wow : j == 1 ? sat : j == 2 ? tone : hiss;
        int32_t amp = on ? 5 + v * 14 / 127 : 1, k = j == 2 ? 3 + tone * 9 / 127 : 4;
        for (i = 0; i < 55; i++) {
            uint32_t ph = (uint32_t)(i * k) + hw_ph * (uint32_t)S[j] * (on ? 1u : 0u) + O[j];
            int32_t w = hw_wave(ph & 255u);
            if (j == 0) w = w * 2 / 3 + hw_wave((uint32_t)(i * 2 + (int32_t)hw_ph) & 255u) * wow / 254;   /* (WOW: a slow lurch) */
            if (j == 1) { int32_t kn = 260 - sat * 2; w = w * (64 + kn) / (kn + (w < 0 ? -w : w)); }   /* (SATURATION) */
            if (j == 3 && on) w += (int32_t)((uint32_t)(i * 7 + (int32_t)hw_ph * 13) % 9u) * hiss / 16 - hiss / 4;   /* (HISS) */
            y[i] = cy + w * amp / 64;
        }
        ui_glow(PX0, 4, y, 55, on ? au_lit(UI_KC[j], v, 127) : UI_D0);
    }
}

/* GRAIN: a dim ribbon (the buffer), and grains of light torn off it: as many as DENSITY, as long as SIZE, scattered up
 * and down by SCATTER, as bright as MIX, drifting by (FREEZE: they stand still) */
static void pic_grain(void)
{
    int32_t n = 6 + clamp(ge_dens, 0, 127) * 24 / 127, len = 2 + clamp(ge_size, 0, 127) * 8 / 127;
    int32_t sp = clamp(ge_scat, 0, 127) * 36 / 127, i, k, y[55];
    uint32_t ph = ge_freeze ? 0u : hw_ph;
    char r[12];
    put_s(put_u(r, (pow2_q16(clamp(ge_size, 0, 127) * 8) * 10u + 32768u) >> 16), " MS");
    ui_caption("BUFFER 1.0 S", ge_freeze ? "FREEZE" : r);
    for (k = 0; k < 55; k++) y[k] = 94 + hw_wave((uint32_t)(k * 4 + (int32_t)ph) & 255u) * 4 / 64;
    ui_glow(PX0, 4, y, 55, UI_D0);
    for (i = 0; i < n; i++) {
        int32_t gx = (int32_t)(((uint32_t)i * 53u + ph * (1u + (uint32_t)i % 3u)) % 52u), gy = 94;
        if (sp) gy += (int32_t)((uint32_t)i * 37u % (uint32_t)(2 * sp + 1)) - sp;
        for (k = 0; k < len && gx + k < 55; k++)
            y[k] = gy + hw_wave((uint32_t)(k * 24 + (int32_t)ph * 4 + i * 31) & 255u) * 3 / 64;
        if (k > 1) ui_glow(PX0 + gx * 4, 4, y, (uint32_t)k, au_lit(UI_KC[i & 3], ge_mix, 127));
    }
    if (ge_freeze) {
        ui_rect(180, 29, 56, 12, ui_acc);
        ui_text(184, 31, "FREEZE", 1, UI_K);
    }
}

/* DELAY: the sound and its echoes, a ribbon each further down and to the right (TIME), each smaller (FEEDBACK; past
 * 100 %: growing, burning magenta), more worn and wobbly (WEAR), as bright as MIX */
static void pic_delay(void)
{
    int32_t v = clamp(dl_fb, 0, 127), pc = ((v <= 100 ? v * 284 : 28400 + (v - 100) * 769) * 100 + 16384) / 32768;
    int32_t n = 1 + v * 6 / 127, gap = 10 + clamp(dl_time, 0, 127) * 22 / 127, wear = clamp(dl_wear, 0, 127);
    int32_t a = 11 << 8, i, k, y[21];
    char r[12];
    ui_time(r, DL_MS[clamp(dl_time, 0, 127)] << 16);
    ui_caption(pc > 100 ? "DELAY: RUNAWAY" : "DELAY", r);
    for (i = 0; i < n && i < 7; i++) {
        int32_t cx = 40 + i * gap, x0 = cx - 40, amp = a >> 8, cy = 58 + i * 12, m = 0;
        uint16_t c = i ? UI_KC[1 + (i - 1) % 3] : UI_KC[0];
        if (x0 > 228) break;
        for (k = 0; k < 21; k++) {
            int32_t d = k * 4 - 40, env = 1600 - d * d;
            int32_t w = hw_wave((uint32_t)(k * 12 + (int32_t)hw_ph * 3 + i * 40) & 255u);
            w += hw_wave((uint32_t)(k * 29 + (int32_t)hw_ph * 7 + i * 13) & 255u) * wear * i / (127 * 4);   /* (WEAR) */
            y[k] = cy + w * amp * env / (64 * 1600);
            if (x0 + k * 4 <= 228) m = k + 1;
        }
        if (pc > 100) c = ui_mix(c, BW_MAGENTA, (uint32_t)clamp(i * (pc - 100), 0, 64), 64u);
        if (m > 1) ui_glow(x0, 4, y, (uint32_t)m, ui_mix(UI_K, c, 3u + (uint32_t)(clamp(amp, 0, 12) * (40 + clamp(dl_mix, 0, 127)) / 167), 16u));
        a = clamp(a * pc / 100, 2 << 8, 13 << 8);
    }
}

/* SPACE: an aurora curtain: a ribbon across the top, its rays hanging down as long as SIZE (INF: to the ground),
 * fading faster the more DAMP darkens them, apart from it by PRE-DELAY, as bright as MIX; swaying */
static void pic_space(void)
{
    int32_t v = clamp(rv_size, 0, 127), dmp = clamp(rv_damp, 0, 127), pre = clamp(rv_pre, 0, 127) * 14 / 127;
    int32_t y[55], i, r, s;
    ui_caption("REVERB", 0);
    for (i = 0; i < 55; i++) y[i] = 54 + hw_wave((uint32_t)(i * 4 + (int32_t)hw_ph * 2) & 255u) * 5 / 64;
    for (r = 0; r < 27; r++) {
        int32_t rx = PX0 + 2 + r * 8, y0 = y[(r * 8 + 2) / 4] + 4 + pre;
        int32_t len = v >= RV_INF ? 144 - y0 : 6 + v * 82 / 126 + (r * 7) % 5 * 2 - 4;
        int32_t px = rx, py = y0;
        if (len > 144 - y0) len = 144 - y0;
        for (s = 4; s <= len; s += 4) {
            int32_t lit = 14 - s * 14 * (64 + dmp) / (64 * (len > 0 ? len : 1) * 2 / (v >= RV_INF ? 2 : 1) + 1);
            int32_t nx = rx + hw_wave((uint32_t)(s * 3 + (int32_t)hw_ph * 2 + r * 23) & 255u) * 3 * s / (64 * 40);
            uint16_t c = ui_mix(UI_K, UI_KC[1 + (r & 1)], (uint32_t)clamp(lit * (32 + clamp(rv_mix, 0, 127)) / 159, 1, 15), 16u);
            ui_line(px, py, nx, y0 + s, c);
            px = nx, py = y0 + s;
        }
    }
    ui_glow(PX0, 4, y, 55, UI_KC[0]);
    if (v >= RV_INF) {
        ui_rect(180, 29, 56, 12, ui_acc);
        ui_text(184, 31, "FREEZE", 1, UI_K);
    }
}
/* MASTER: an aurora curtain cut by the filter: a ribbon across the top, its rays hanging down as long as the filter lets
 * that part of the spectrum through (low on the left, high on the right), the ones at the cutoff flaring violet (RESONANCE),
 * swaying; open: every ray to the ground, "OPEN" */
static void pic_master(void)
{
    int32_t c = clamp(mf_cut, 0, 127), r = clamp(mf_res, 0, 127), ty = clamp(mf_type, 0, NFTYPE - 1);
    int32_t open = ty == FT_LP ? c >= 127 : ty == FT_HP && c <= 0, y[55], i, k, s;
    ui_caption(FT_NAME[ty], MP_NAME[clamp(mf_pos, 0, NMPOS - 1)]);
    for (i = 0; i < 55; i++) y[i] = 52 + hw_wave((uint32_t)(i * 3 + (int32_t)hw_ph * 2) & 255u) * 4 / 64;
    for (k = 0; k < 27; k++) {
        int32_t f = k * 127 / 26, d = ty == FT_HP ? c - f : f - c, pk = 0, rx = PX0 + 2 + k * 8, y0 = y[(k * 8 + 2) / 4] + 4;
        int32_t len, px = rx, py = y0;
        if (ty == FT_BP) d = d < 0 ? -d : d;
        if (!open && d > -6 && d < 6) pk = r * (6 - (d < 0 ? -d : d)) / 6;   /* (the peak: 0 .. 127) */
        len = open || d <= 0 ? 88 : 88 - d * 3;   /* (~-12 dB an octave past the cutoff) */
        len = clamp(len + pk * 4 / 127 * 4, 4, 144 - y0);
        for (s = 4; s <= len; s += 4) {
            int32_t nx = rx + hw_wave((uint32_t)(s * 3 + (int32_t)hw_ph * 2 + k * 23) & 255u) * 3 * s / (64 * 40);
            uint16_t cc = ui_mix(UI_K, pk ? ui_mix(BW_GREEN, BW_VIOLET, (uint32_t)pk, 127u) : UI_KC[1 + (k & 1)],
                                 (uint32_t)clamp(15 - s * 11 / len, 2, 15), 16u);
            ui_line(px, py, nx, y0 + s, cc);
            px = nx, py = y0 + s;
        }
    }
    ui_glow(PX0, 4, y, 55, UI_KC[0]);
    if (open) {
        ui_rect(196, 132, 40, 12, ui_acc);
        ui_text(200, 134, "OPEN", 1, UI_K);
    }
}

/* DRIVE: three ribbons of light through the drive (AMOUNT, TYPE), the clean wave dim behind the front one, turning
 * from green to violet the harder they are driven, sparks torn off where a crest is flattened; AMOUNT 0: "OFF", calm */
static void pic_drive(void)
{
    static const uint8_t K[3] = {5, 7, 9}, S[3] = {1, 2, 3};
    static const int8_t Y[3] = {-22, 22, 0};
    static const uint16_t DC[3] = {BW_TEAL, BW_LAVENDER, BW_GREEN};
    uint32_t ty = (uint32_t)clamp(dr_type, 0, NDTYPE - 1);
    int32_t a = clamp(dr_amt, 0, 127), g = drv_gain(ty, a), lv = dr_level(ty, a), yc[55], yd[55], i, j;
    char r[8];
    ui_3(r, ui_pc(a));
    ui_caption(DT_NAME[ty], a ? r : "OFF");
    for (j = 0; j < 3; j++) {
        int32_t amp = j == 2 ? 36 : 14;
        for (i = 0; i < 55; i++) {
            int32_t x = hw_wave((uint32_t)(i * K[j] + (int32_t)hw_ph * S[j] + j * 70) & 255u) * 384;   /* (Q15) */
            int32_t d = a ? clamp((dr_shape(ty, (x * g) >> 8) * lv) >> 12, -32767, 32767) : x;
            yc[i] = 96 + Y[j] - x * amp / 32768, yd[i] = 96 + Y[j] - d * amp / 32768;
            if (j == 2 && a > 8 && (x > 16000 || x < -16000) && (d < 0 ? -d : d) * 8 < (x < 0 ? -x : x) * 7 &&
                ((uint32_t)(i * 7) + hw_ph) % 4u == 0)   /* (a spark off a flattened crest) */
                ui_rect(PX0 + i * 4, yd[i] + (d > 0 ? -5 : 4) - (int32_t)((hw_ph + (uint32_t)i) % 4u) * (d > 0 ? 2 : -2),
                        2, 2, ui_mix(UI_W, BW_VIOLET, (uint32_t)a, 127u));
        }
        if (j == 2) ui_glow(PX0, 4, yc, 55, UI_D0);
        ui_glow(PX0, 4, yd, 55, ui_mix(UI_K, a ? ui_mix(DC[j], BW_VIOLET, (uint32_t)a, 127u) : DC[j],
                                     j == 2 ? 16u : 7u, 16u));
    }
}

/* AIR (1.4): above, DELAY's echoes, each a short ribbon one under the other, fading: PING-PONG throws them left and
 * right, as far apart as it is turned (off: all in the middle); below, SPACE's tail, a ribbon with its octaves rising
 * from it, each twice as fast and as bright as SHIMMER lets it (off: the ribbon alone) */
static void pic_air(void)
{
    int32_t pp = clamp(dl_pp, 0, 127), sh = clamp(rv_shim, 0, 127), y[55], i, j, o;
    ui_caption("PING-PONG", "SHIMMER");
    for (j = 0; j < 6; j++) {                   /* (the echoes) */
        int32_t cx = 120 + ((j & 1) ? 1 : -1) * (j ? pp * 78 / 127 : 0), cy = 54 + j * 8, x0 = cx - 20;
        for (i = 0; i < 11; i++) {
            int32_t d = i * 4 - 20, env = 400 - d * d;
            y[i] = cy + hw_wave((uint32_t)(i * 20 + (int32_t)hw_ph * 3 + j * 40) & 255u) * 5 * env / (64 * 400);
        }
        ui_glow(x0, 4, y, 11, ui_mix(UI_K, UI_KC[0], (uint32_t)(15 - j * 2), 16u));
    }
    for (o = 3; o >= 0; o--) {                  /* (the tail and its octaves) */
        int32_t lit = o ? sh * (4 - o) * 12 / (127 * 3) : 14;
        if (o && lit < 1) continue;
        for (i = 0; i < 55; i++)
            y[i] = 134 - o * 11 + hw_wave((uint32_t)((i * 5 << o) + (int32_t)hw_ph * (2 << o) + o * 60) & 255u) * (6 - o) / 64;
        ui_glow(PX0, 4, y, 55, ui_mix(UI_K, o ? UI_KC[1] : UI_KC[2], (uint32_t)clamp(lit + 2, 2, 16), 16u));
    }
}

static void pic_grid(void)                      /* Seq: the 64 steps of the track's pattern, 8 rows of 8 */
{
    static const char DOT[5][6] = {".XXX.", "XXXXX", "XXXXX", "XXXXX", ".XXX."}, BAR[5][6] = {".....", "XXXXX", "XXXXX",
                                                                                              "XXXXX", "....."};
    const seq_trk_t *S = &seq[sel];
    const seq_pat_t *P = &S->pat[clamp(S->cur, 0, SEQ_NPAT - 1)];
    int32_t n = seq_steps(S), cur = clamp(S->cursor, 0, SEQ_N - 1), pos = S->pos, i, j, x, y;
    uint8_t tie[SEQ_N];
    char st[12];
    for (i = 0; i < (int32_t)SEQ_N; i++) tie[i] = 0;
    for (i = 0; i < n; i++)                     /* a note longer than a step: its tie over the next ones */
        if (P->st[i].note)
            for (j = 1; j < clamp(P->st[i].len, 1, SEQ_N) && i + j < n; j++) tie[i + j] = 1;
    for (i = 0; i < (int32_t)SEQ_N; i++) {
        const seq_step_t *s = &P->st[i];
        int32_t dx = 12 + (i & 7) * 16, dy = 32 + (i >> 3) * 16, bar = !s->note && tie[i] && i < n;
        for (y = 0; y < 5; y++)
            for (x = 0; x < 5; x++) {
                uint16_t c;
                if ((bar ? BAR : DOT)[y][x] != 'X') continue;
                if (i == pos && seq_on) c = UI_W;           /* NOW */
                else if (i >= n) c = UI_D;                  /* past STEPS */
                else if (bar) c = UI_L;                     /* a tie */
                else if (!s->note) c = UI_M;                /* OFF */
                else if (s->chance < 100) c = (x + y) & 1 ? UI_L : UI_M;   /* CHANCE */
                else if (s->ratchet > 1) c = x == 2 ? UI_K : UI_L;        /* RATCHET */
                else c = s->chord ? ui_acc : UI_L;          /* NOTE (a chord step: CHORD) */
                ui_rect(dx + x * 2, dy + y * 2, 2, 2, c);
            }
        if (s->lmask && s->note && i < n) ui_rect(dx + 11, dy + 4, 2, 2, UI_W);   /* (a step with locks: a mark) */
        if (i == cur) {                         /* the cursor: a ring */
            ui_rect(dx - 2, dy - 2, 14, 1, UI_W), ui_rect(dx - 2, dy + 11, 14, 1, UI_W);
            ui_rect(dx - 2, dy - 2, 1, 14, UI_W), ui_rect(dx + 11, dy - 2, 1, 14, UI_W);
        }
    }
    ui_text(148, 32, "STEP", 1, UI_M);          /* the right panel: STEP, PLAYING, BPM, STEPS, CHORD (later), the legend */
    st[0] = (char)('0' + (cur + 1) / 10), st[1] = (char)('0' + (cur + 1) % 10), st[2] = 0;
    ui_text(148, 41, st, 2, UI_L);
    ui_text(148, 61, "PLAYING", 1, UI_M);
    if (pos >= 0 && seq_on) put_u(put_s(put_u(st, (uint32_t)pos + 1u), "/"), (uint32_t)n);
    else put_u(put_s(st, "-/"), (uint32_t)n);
    ui_text(148, 71, st, 1, UI_L);
    tempo_text(st, "BPM ");
    ui_text(148, 83, st, 1, UI_L);
    put_u(put_s(st, "STEPS "), (uint32_t)n);
    ui_text(148, 93, st, 1, UI_L);
    if (P->st[cur].note && P->st[cur].chord) {   /* the selected step's chord: a chord step's own, "CHORD Cm7" */
        chord_name_tv(P->st[cur].chord & 15, (uint32_t)P->st[cur].note, st);
        if (ui_len(st) <= 5) ui_text(196, 105, st, 1, ui_acc), ui_text(148, 105, "CHORD", 1, UI_M);
        else ui_text(148, 105, st, 1, ui_acc);
    } else if (!trk[sel].chord) ui_text(148, 105, "CHORD OFF", 1, UI_M);   /* (a note step: the track's chord mode) */
    else if (!P->st[cur].note) ui_text(148, 105, "CHORD -", 1, UI_M);
    else {
        chord_name(sel, (uint32_t)P->st[cur].note, st);
        if (ui_len(st) <= 5) ui_text(196, 105, st, 1, ui_acc), ui_text(148, 105, "CHORD", 1, UI_M);
        else ui_text(148, 105, st, 1, ui_acc);
    }
    {
        static const char *const LEG[4] = {"NOTE", "CHORD", "CHANCE", "NOW"};
        const uint16_t LC[5] = {UI_L, ui_acc, UI_M, UI_W, UI_D};
        for (i = 0; i < 5; i++) {
            ui_rect(148, 118 + i * 9, 5, 5, LC[i]);
            if (i < 4) ui_text(157, 117 + i * 9, LEG[i], 1, UI_M);
            else {
                put_u(put_s(st, "OFF >"), (uint32_t)n);
                ui_text(157, 117 + i * 9, st, 1, UI_M);
            }
        }
    }
}
static void pic_pattern(void)                   /* SeqSet: the patterns (A; B .. D: song mode, later), the settings */
{
    static const char *const ROW[4] = {"STEPS", "DIVISION", "SWING", "PLAY MODE"};
    const seq_trk_t *S = &seq[sel];
    int32_t i;
    char v[12];
    ui_caption("PATTERNS", 0);
    for (i = 0; i < 4; i++) {
        int32_t x = PX0 + i * 55;
        char nm[2] = {(char)('A' + i), 0};
        if (!i) {                               /* A: the one there is, playing or not */
            ui_rect(x, 40, 51, 32, ui_acc);
            ui_text(x + 18, 43, nm, 2, UI_K);
            if (seq_on) put_s(v, "PLAY");
            else put_s(put_u(v, (uint32_t)seq_steps(S)), "ST");
            ui_text(x + 26 - 4 * ui_len(v), 61, v, 1, UI_K);
        } else {
            ui_rect(x, 40, 51, 32, UI_D);
            ui_text(x + 18, 43, nm, 2, UI_M);
            ui_text(x + 6, 61, "EMPTY", 1, UI_M);
        }
    }
    for (i = 0; i < 4; i++) {
        int32_t y = 77 + i * 20;
        ui_rect(PX0, y, 216, 17, UI_D);
        ui_text(PX0 + 6, y + 5, ROW[i], 1, UI_L);
        if (i == 0) put_u(v, (uint32_t)seq_steps(S));
        else if (i == 1) put_s(v, SEQ_DIV_NAME[clamp(S->div, 0, 7)]);
        else if (i == 2) ui_3(v, ui_pc(S->swing));
        else put_s(v, SEQ_MODE_NAME[clamp(S->mode, 0, SEQ_NMODE - 1)]);
        ui_text(PX0 + 210 - 8 * ui_len(v), y + 5, v, 1, UI_L);
    }
}

static void pic_sel(void)                       /* Scale: the 27 keys as rays of aurora hanging from a ribbon, a key a
                                                 * ray (black keys shorter): the scale's long and lit, the rest short
                                                 * and dim, the chord's in the accent, longest; ROOT named under its
                                                 * rays; the chord of the note last played (none: ROOT's) and its name */
{
    static const uint8_t BLK[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};   /* (from C) */
    uint32_t base = KEY0 + (uint32_t)(12 * ui_oct), r, n, i, k, lit = 0;
    uint8_t ns[CH_MAX];
    char l[32], rg[12], *e;
    int32_t x, y[55], s;
    r = ch_last >= (int32_t)base && ch_last < (int32_t)base + 27 ? (uint32_t)ch_last :
        base + (uint32_t)(clamp(sc_root, 0, 11) + 12 - (int32_t)(base % 12u)) % 12u;
    n = chord_notes(sel, r, ns);
    for (i = 0; i < n; i++)
        if (ns[i] >= base && ns[i] < base + 27u) lit |= 1u << (ns[i] - base);
    e = put_s(put_s(l, SC_NOTE[clamp(sc_root, 0, 11)]), " ");
    e = put_s(e, (sc_tun > 0 ? SC_SHORT : SC_NAME)[clamp(sc_scale, 0, NSCALE - 1)]);
    if (sc_tun > 0) put_s(put_s(e, " "), TN_NAME[clamp(sc_tun, 0, NTUNING - 1)]);   /* (2.0: "C MINOR JUST") */
    ui_note(put_s(ui_note(rg, base), "-"), base + 26u);   /* (the keys' range: "F2-G4") */
    ui_caption(l, rg);
    for (i = 0; i < 55; i++) y[i] = 50 + hw_wave(((uint32_t)i * 3u + hw_ph * 2u) & 255u) * 3 / 64;
    for (k = 0; k < 27u; k++) {
        uint32_t pc = (base + k) % 12u;
        int32_t rx = PX0 + 4 + (int32_t)k * 8, in = sc_in((int32_t)(base + k)), ch = (int32_t)(lit >> k & 1u);
        int32_t y0 = y[(rx - PX0) / 4] + 3 + (BLK[pc] ? 6 : 0), len = ch ? 58 : in ? (BLK[pc] ? 40 : 50) : 10;
        int32_t px = rx, py = y0;
        uint16_t c = ch ? ui_acc : BLK[pc] ? UI_KC[1] : UI_KC[0];
        for (s = 4; s <= len; s += 4) {
            int32_t nx = rx + hw_wave(((uint32_t)(s * 3 + (int32_t)k * 23) + hw_ph * 2u) & 255u) * 3 * s / (64 * 50);
            uint16_t cc = ui_mix(UI_K, c, (uint32_t)clamp((ch ? 16 : in ? 13 : 4) - s * (ch ? 8 : 9) / (len + 4), 1, 16), 16u);
            ui_line(px, py, nx, y0 + s, cc);
            if (in || ch) ui_line(px + 1, py, nx + 1, y0 + s, ui_mix(UI_K, cc, 10, 16));
            px = nx, py = y0 + s;
        }
        if (ch) ui_rect(px - 2, py, 5, 5, ui_acc);
        if ((int32_t)pc == clamp(sc_root, 0, 11)) ui_text(rx - 4 * (int32_t)ui_len(SC_NOTE[pc]) + 1, 112, SC_NOTE[pc], 1, UI_L);
    }
    ui_glow(PX0, 4, y, 55, UI_KC[0]);
    chord_name(sel, r, l);
    x = ui_text(12, 124, l, 2, trk[sel].chord ? ui_acc : UI_M) + 8;
    if (!trk[sel].chord) put_s(l, "OFF: HOLD SEL");
    else {
        for (i = 0, k = 1; i < n; i++) k &= (uint32_t)sc_in(ns[i]);   /* (all of them in the scale: IN KEY) */
        put_s(put_s(put_u(l, n), n == 1u ? " NOTE" : " NOTES"), k && sc_scale > 0 ? " IN KEY" : "");
    }
    if (x + 8 * ui_len(l) > 228) {              /* (a long name: the short of it) */
        if (trk[sel].chord) put_s(put_u(l, n), " NOTES");
        else put_s(l, "OFF");
    }
    ui_text(x, 128, l, 1, UI_M);
    ui_rect(12, 147, 6, 6, UI_KC[0]), ui_text(22, 146, "IN SCALE", 1, UI_M);
    ui_rect(98, 147, 6, 6, ui_acc), ui_text(108, 146, "CHORD", 1, UI_M);
}

static void pic_arp(void)                       /* Arp: what it holds; its steps (13 at most) as standing ribbons of
                                                 * light, as tall as the note is high, swaying, the melody a ribbon over
                                                 * their tips, the step playing in the accent; none: a calm ribbon,
                                                 * pulsing on the arp's steps */
{
    const arp_t *A = &arp[sel];
    uint8_t p[ARP_PN];
    uint32_t oct = (uint32_t)clamp(trk[sel].arp_oct, 1, 4), n, i, k, ids = 0, un = 0, lo = 127, hi = 0, from = 0, cnt;
    int32_t now = A->last, chord = clamp(trk[sel].arp_mode, 0, NARPMODE - 1) == ARP_CHORD, gate = clamp(trk[sel].arp_gate, 10, 100);
    int32_t tip[14], x[24], j, m, sp;
    char l[48], *e;
    n = arp_pattern(sel, p, oct);
    cnt = A->n < ARP_N ? A->n : ARP_N;
    for (i = 0; i < cnt; i++) {                 /* the keys it holds (one: its name; its chord's, chord mode on), the
                                                 * notes (each once) */
        for (k = 0; k < i && A->id[k] != A->id[i]; k++)
            ;
        ids += k == i;
        for (k = 0; k < i && A->note[k] != A->note[i]; k++)
            ;
        un += k == i;
    }
    e = put_s(l, "HELD: ");
    if (!trk[sel].arp) e = put_s(e, "ARP OFF");
    else if (!ids) e = put_s(e, "-");
    else if (ids == 1u) e = trk[sel].chord ? chord_name(sel, A->root[0], e) : ui_note(e, A->root[0]);
    else e = put_s(put_u(e, un), " NOTES");
    put_s(put_u(put_s(e, " / "), oct), oct == 1u ? " OCTAVE" : " OCTAVES");
    ui_caption(l, 0);
    if (!trk[sel].arp || !n) {                  /* (nothing to play: a calm ribbon, its steps pulsing) */
        const char *msg = trk[sel].arp ? "PLAY KEYS" : "HOLD ARP: ON";
        int32_t y[55];
        for (j = 0; j < 55; j++) {
            int32_t pulse = trk[sel].arp && (j % 7) == 3 && ((hw_ph / 4u + (uint32_t)j / 7u) & 7u) == 0u ? 8 : 0;
            y[j] = 108 + hw_wave(((uint32_t)j * 5u + hw_ph * 2u) & 255u) / 16 - pulse;
        }
        ui_glow(PX0, 4, y, 55, trk[sel].arp ? UI_KC[0] : UI_D0);
        ui_text(120 - 4 * ui_len(msg), 72, msg, 1, UI_M);
        return;
    }
    if (chord) n = oct;                         /* (CHORD: a step an octave, all its notes) */
    for (i = 0; i < n; i++) {
        uint32_t v = chord ? i : p[i];
        if (v < lo) lo = v;
        if (v > hi) hi = v;
    }
    if (now >= (int32_t)n) now = -1;
    if (n > 13u && now > 6) from = (uint32_t)now - 6u < n - 13u ? (uint32_t)now - 6u : n - 13u;
    sp = 208 / (int32_t)(n - from < 13u ? n - from : 13u);   /* (the steps spread over the width) */
    for (k = 0; k < 13u && from + k < n; k++) {
        uint32_t st = from + k, v = chord ? st : p[st];
        int32_t h = 20 + (hi > lo ? (int32_t)((v - lo) * 64u / (hi - lo)) : 32), cnt2 = h / 4 + 1, x0 = PX0 + 4 + sp / 2 + (int32_t)k * sp;
        int on = (int32_t)st == now;
        uint16_t c = on ? ui_acc : chord ? UI_KC[1] : UI_KC[(v / 12u) & 3u];
        for (m = 0; m < cnt2 && m < 24; m++) {
            int32_t sw = 1 + (cnt2 - m) * 3 / cnt2;
            x[m] = x0 + hw_wave(((uint32_t)(m * 9 + (int32_t)k * 37) + hw_ph * 2u) & 255u) * sw / 64;
        }
        for (j = gate > 50 ? 2 : 1; j >= 0; j--) {   /* (a beam; GATE past half: a wider one) */
            for (m = 0; m < cnt2 && m < 24; m++) x[m] += j ? 2 * j : 0;
            ui_glow_v(140 - h, 4, x, (uint32_t)(cnt2 < 24 ? cnt2 : 24), on ? c : ui_mix(UI_K, c, j ? 6u : 10u, 16u));
            for (m = 0; m < cnt2 && m < 24; m++) x[m] -= j ? 2 * j : 0;
        }
        tip[k] = 136 - h;
        ui_rect(x[0] - 1, 139 - h, 3, 3, on ? UI_W : ui_mix(UI_K, c, 12, 16));
    }
    if (k > 1) ui_glow(PX0 + 4 + sp / 2, sp, tip, k, ui_mix(UI_K, UI_KC[0], 9, 16));   /* (the melody over the tips) */
    if (now >= (int32_t)from && now < (int32_t)(from + k)) ui_rect(PX0 + 2 + sp / 2 + (now - (int32_t)from) * sp, 142, 5, 3, ui_acc);
}

static uint32_t lfo_dot(void) { return (uint32_t)(((uint64_t)lfo_ph[sel] * 54u) >> 32); }   /* the dot's column */
static int32_t lfo_row(uint32_t sh, uint32_t x)  /* the picture's SHAPE at column x (0..53, a cycle): its row */
{
    static const int16_t R[7] = {9000, -20000, 26000, -6000, 15000, -28000, 9000};   /* (RANDOM, DRIFT: an example) */
    int32_t v;
    if (sh == LS_CHAOS) v = CZ_PIC[x];          /* (2.2: an example; the dot runs along it at RATE) */
    else if (sh == LS_RND) v = R[x / 9u];
    else if (sh == LS_DRIFT) v = lfo_shape(LS_DRIFT, (x % 9u) * 477218588u, R[x / 9u], R[x / 9u + 1u]);
    else v = lfo_shape(sh, x * 79536431u, 0, 0);   /* (2^32 / 54) */
    return 15 - v * 11 / 32767;
}
static void pic_lfo(void)                       /* Lfo: a cycle of SHAPE as a ribbon of aurora, as wide a band as
                                                 * DEPTH, the dot where the LFO is (at its rate), a cycle's time */
{
    uint32_t sh = (uint32_t)clamp(trk[sel].lfo_shape, 0, NLFOSHAPE - 1), dx = lfo_dot(), x;
    uint32_t ms = 3932160000u / lfo_hz_q16(trk[sel].lfo_rate);
    int32_t y[54], yb[54], dep = clamp(trk[sel].lfo_depth, 0, 100), b = 2 + dep * 7 / 100, k;
    uint16_t lc = dep > 0 ? UI_KC[3] : UI_M0;   /* (SHAPE's colour; DEPTH 0: dim) */
    char l[32];
    lfo_rate_text(put_s(l, ms >= 995u ? "1 CYCLE = " : ""), trk[sel].lfo_rate, " ");
    put_s(l + ui_len(l), " / FREE");
    ui_caption(l, 0);
    for (x = 0; x < 54u; x += 2u) ui_rect(PX0 + (int32_t)x * 4, PY0 + 62, 2, 1, UI_KC[2]);   /* (the middle) */
    for (x = 0; x < 54u; x++) y[x] = PY0 + lfo_row(sh, x) * 4 + 2;
    if (dep > 0)                                /* (DEPTH: the band around it, rippling) */
        for (k = -1; k <= 1; k += 2) {
            for (x = 0; x < 54u; x++)
                yb[x] = y[x] + k * b + hw_wave((x * 9u + hw_ph * 3u + (uint32_t)(k + 1) * 60u) & 255u) * 2 / 64;
            ui_glow(PX0 + 2, 4, yb, 54, ui_mix(UI_K, UI_KC[1], 6u + (uint32_t)dep * 6u / 100u, 16u));
        }
    ui_glow(PX0 + 2, 4, y, 54, lc);
    ui_rect(PX0 + (int32_t)dx * 4 - 1, y[dx] - 3, 7, 7, ui_mix(UI_K, ui_acc, 1, 3));   /* the dot */
    ui_rect(PX0 + (int32_t)dx * 4 + 1, y[dx] - 1, 3, 3, UI_W);
}

static void song_cell(int32_t c, int32_t r, const char *t, uint16_t bg, uint16_t fg)   /* Song: a cell of the grid */
{
    int32_t x = 35 + c * 39, y = 31 + r * 21;
    if (bg) ui_rect(x, y, 36, 18, bg);
    ui_text(x + 18 - 4 * ui_len(t), y + 5, t, 1, fg);
}
static void pic_song(void)                      /* Song: five of the chain's steps (the one playing in the accent), a
                                                 * lane a track (its slot's letter; no notes in it: -), the REPEATS
                                                 * (playing: left / of) */
{
    int32_t cur = song_cur(), len = (int32_t)song_length(), from = clamp(cur - 2, 0, SONG_N - 5), c, r;
    char b[8];
    for (r = 0; r < 4; r++) {
        b[0] = 'T', b[1] = (char)('1' + r), b[2] = 0;
        ui_text(10, 31 + (r + 1) * 21 + 5, b, 1, UI_M);
    }
    ui_text(10, 31 + 5 * 21 + 5, "REP", 1, UI_M);
    for (c = 0; c < 5; c++) {
        int32_t i = from + c, on = i == cur, p = song_pat[i];
        put_u(b, (uint32_t)i + 1u);
        song_cell(c, 0, b, 0, on ? ui_acc : i <= len ? UI_M : UI_D);
        if (i > len) continue;
        if (i == len) { song_cell(c, 5, "END", 0, UI_M); continue; }
        for (r = 0; r < 4; r++) {
            int has = slot_has((uint32_t)p, (uint32_t)r);
            b[0] = has ? (char)('A' + p) : '-', b[1] = 0;
            song_cell(c, r + 1, b, !has ? UI_K : on ? ui_acc : UI_D, !has ? UI_M : on ? UI_K : UI_L);
        }
        if (i == song_at && song_rec != 2u) put_u(put_s(put_u(b, song_left), "/"), (uint32_t)clamp(song_rep[i], 1, 16));
        else put_u(put_s(b, "X"), (uint32_t)clamp(song_rep[i], 1, 16));
        song_cell(c, 5, b, 0, on ? ui_acc : UI_M);
    }
}

static uint32_t gen_fl;                         /* GENERATE's tiles flashing (bit t: a note played ~0.12 s ago) */
static uint32_t gen_flash(void)                 /* main loop: the tiles' flashes now (from gen_hit, the audio's) */
{
    static uint8_t seen[NT];
    static uint32_t until[NT];
    uint32_t t, f = 0;
    for (t = 0; t < NT; t++) {
        if (gen_hit[t] != seen[t]) seen[t] = gen_hit[t], until[t] = fm1_ms + 120u;
        f |= (uint32_t)((int32_t)(until[t] - fm1_ms) > 0) << t;
    }
    return gen_fl = f;
}
/* FxLayer: the eight tricks (FX held + the white keys), each a small ribbon of light doing what it does (FREEZE
 * still, REV THROW a hanging curtain, ECHO THROW echoes running off, TAPE STOP slowing and sinking, REVERSE running
 * back, FILTER DOWN / UP closing and opening, STUTTER chopped); on: lit, in the accent's frame. GENERATE's four
 * tracks under them, a ribbon each in the track's colour moving as its MODE plays (DRIFT slow and wide, PULSE in
 * steps, STORM torn), flaring as it plays a note; off: a dim still line */
static void pf_ribbon(int32_t i, int32_t x0, int32_t cy, int on)
{
    int32_t y[12], j;
    uint32_t t = hw_ph * (on ? 3u : 1u);
    uint16_t c = UI_KC[i & 3];
    for (j = 0; j < 12; j++) {
        int32_t w = hw_wave(((uint32_t)j * 22u + t) & 255u);
        switch (i) {
        case 0: w = (j & 1 ? 1 : -1) * (j % 3 + 1) * 10; break;   /* FREEZE: ice, still */
        case 1: w = w / 3 - (j % 3 == 1 ? 40 : 0); break;          /* REV THROW */
        case 2: w = hw_wave(((uint32_t)j * 40u - t * 2u) & 255u) * (12 - j) / 12; break;   /* ECHO THROW */
        case 3: w = hw_wave(((uint32_t)(j * (12 - j)) * 6u + t / 2u) & 255u) / 2 + j * 6; break;   /* TAPE STOP */
        case 4: w = (int32_t)((uint32_t)(j * 24) - t * 2u & 127u) - 64; break;   /* REVERSE: a saw, backwards */
        case 5: w = w * (12 - j) / 12 / 2 + j * 4; break;             /* FILTER DOWN */
        case 6: w = w * j / 12 / 2 + (12 - j) * 4; break;             /* FILTER UP */
        default: w = (((uint32_t)j + t / 4u) & 2u) ? w / 2 : 0; break;   /* STUTTER */
        }
        y[j] = cy + w * 7 / 64;
    }
    ui_glow(x0, 4, y, 12, on ? ui_mix(c, UI_W, 4, 16) : ui_mix(UI_K, c, 7, 16));
}
static void pic_perform(void)
{
    static const char *const KEY[8] = {"F2", "G2", "A2", "B2", "C3", "D3", "E3", "F3"};   /* (the white keys 1-8: Arctic
                                                 * Scream's keys start at F2) */
    static const char *const NM[8] = {"FREEZE", "REVERB", "ECHO", "T.STOP", "REVRSE", "FILT-", "FILT+", "STUTTR"};
    int32_t i, j;
    for (i = 0; i < 8; i++) {
        int32_t x = 12 + (i & 3) * 55, y = 30 + (i >> 2) * 40;
        int on = i ? (int)(pf_held >> (i - 1) & 1u) : (int)(ge_freeze & 1u);
        ui_rect(x, y, 51, 36, on ? ui_acc : UI_D0);
        ui_rect(x + 1, y + 1, 49, 34, on ? ui_mix(UI_K, ui_acc, 3, 16) : UI_K);
        ui_text(x + 3, y + 3, KEY[i], 1, on ? ui_acc : UI_M);
        ui_text(x + 3, y + 12, NM[i], 1, on ? UI_W : UI_L);
        pf_ribbon(i, x + 3, y + 27, on);
    }
    for (i = 0; i < (int32_t)NT; i++) {         /* GENERATE: a tile a track (its black key's) */
        int32_t x = 12 + i * 55, y = 112, y2[12], fl = (int32_t)(gen_fl >> i & 1u), md = gen_md[i] % NGM;
        int on = (int)(gen_on >> i & 1u);
        uint16_t c = wv_col((uint32_t)i);
        char r[12];
        ui_rect(x, y, 51, 50, on ? c : UI_D0);
        ui_rect(x + 1, y + 1, 49, 48, on ? ui_mix(UI_K, c, 3, 16) : UI_K);
        put_u(put_s(r, "T"), (uint32_t)i + 1u);
        ui_text(x + 3, y + 3, r, 1, on ? c : UI_M);
        ui_text(x + 3, y + 13, on ? GM_NAME[md] : "OFF", 1, on ? UI_W : UI_M);
        for (j = 0; j < 12; j++) {
            uint32_t ph = (uint32_t)j * (md == 0 ? 10u : md == 1 ? 24u : 40u) + hw_ph * (md == 0 ? 1u : md == 1 ? 3u : 6u);
            int32_t w = hw_wave(ph & 255u);
            if (md == 1) w = w > 0 ? 40 : -20;  /* (PULSE: in steps) */
            if (md == 2 && ((ph * 7u) & 8u)) w = -w / 2;   /* (STORM: torn) */
            y2[j] = y + 29 - (on ? w * (fl ? 10 : 6) / 64 : 0);
        }
        ui_glow(x + 3, 4, y2, 12, on ? (fl ? UI_W : c) : UI_D0);
        ui_note(put_s(ui_note(r, gen_low((uint32_t)i)), "-"), gen_high((uint32_t)i));
        ui_text(x + 3, y + 40, r, 1, on ? UI_L : UI_D0);
    }
}

static void ui_row(int32_t i, int sel_row, const char *l, const char *r, uint16_t lc)   /* Save: a row of the list */
{
    int32_t y = 31 + i * 21;
    ui_rect(PX0, y, 216, 18, sel_row ? UI_L : UI_D);
    ui_text(PX0 + 6, y + 5, l, 1, sel_row ? UI_K : lc);
    ui_text(PX0 + 210 - 8 * ui_len(r), y + 5, r, 1, sel_row ? UI_K : UI_M);
}
static void pic_sounds(void)                    /* Save: the sound slots (TYPE's list), the selected one light */
{
    int32_t list[SND_N], n = 0, i, at = -1, from;
    for (i = 0; i < (int32_t)SND_N; i++)
        if (sv_shown((uint32_t)i)) {
            if (i == sv_slot) at = n;
            list[n++] = i;
        }
    if (!n) { ui_text(120 - 4 * 9, 96, "NO SOUNDS", 1, UI_M); return; }
    from = clamp((at < 0 ? 0 : at) - 1, 0, n > 6 ? n - 6 : 0);
    for (i = 0; i < 6 && from + i < n; i++) {
        const uint8_t *r = snd_rec((uint32_t)list[from + i]);
        char l[24], *e = ui_3(l, (uint32_t)list[from + i] + 1u);
        *e++ = ' ';
        if (r) snd_name((uint32_t)list[from + i], e); else put_s(e, "---");
        ui_row(i, from + i == at, l, r ? ENGINES[r[3]]->name : "EMPTY", r ? UI_L : UI_M);
    }
}
static void pic_projects(void)                  /* Save: the slots A..D, used or not (the one in use in the accent) */
{
    int32_t i;
    for (i = 0; i < 4; i++) {
        char l[12];
        put_s(l, "SLOT A");
        l[5] = (char)('A' + i);
        ui_row(i, i == (pj_slot & 3), l, seq_recall == i ? "NEXT BAR" : slot_used((uint32_t)i) ? "USED" : "EMPTY",
               i == slot_cur ? ui_acc : slot_used((uint32_t)i) ? UI_L : UI_M);
    }
}

/* System (halved): COLOUR's five swatches (the chosen one ringed; MONO's a checkerboard), then a row a setting; SYSTEM 2: MIDI LEARN's links,
 * the newest first */
static void sys_row(int32_t i, const char *l, const char *v)
{
    int32_t y = 74 + i * 17;
    ui_rect(PX0, y, 216, 15, UI_D);
    ui_text(PX0 + 6, y + 4, l, 1, UI_L);
    ui_text(PX0 + 210 - 8 * ui_len(v), y + 4, v, 1, UI_W);
}
static void pic_system(void)
{
    int32_t i;
    char v[24];
    ui_caption("COLOUR (MATCH YOUR FM-1)", 0);
    for (i = 0; i < 5; i++) {
        int32_t x = PX0 + 3 + i * 43, j;
        if (i == (int32_t)set.col) ui_rect(x - 4, 42, 44, 28, UI_W), ui_rect(x - 2, 44, 40, 24, UI_K);
        ui_rect(x, 46, 36, 20, i < 4 ? UI_ACCENTS[i] : UI_W);
        for (j = 0; i == 4 && j < 36; j++)      /* (the name: on the knob's slab) */
            if ((j % 9 + j / 9) & 1) ui_rect(x + j % 9 * 4, 46 + j / 9 * 5, 4, 5, UI_K);
    }
    sys_row(0, "MIDI CHANNEL", (mch_text(v, set.mch), v));
    tune_text(v, set.tune);
    sys_row(1, "TUNE", v);
    sys_row(2, "SCREEN OFF", SCR_NAME[set.scr % NSCR]);
    put_s(put_u(v, set.nlk), set.nlk == 1u ? " LINK" : " LINKS");
    sys_row(3, "MIDI LEARN", v);
    sys_row(4, "SEQ MIDI OUT", set.out ? "ON" : "OFF");
}
static void sys2_cpu(void)                      /* SYSTEM 2's last row: CPU NOW, PEAK (OCT- + OCT+: PEAK to 0) */
{
    char l[16], r[16];
    put_s(put_x10(put_s(l, C1_ON() ? "2C NOW " : C1_GAVE() ? "1C NOW " : "CPU NOW "), pct10(cpu_now)), "%");   /* (2.2: two
                                                 * cores; one, the second given up) */
    put_s(put_x10(put_s(r, "PEAK "), pct10(cpu_peak)), "%");
    ui_rect(PX0, 144, 216, 15, UI_D);
    ui_text(PX0 + 6, 148, l, 1, UI_L);
    ui_text(PX0 + 210 - 8 * ui_len(r), 148, r, 1, UI_W);
}
static uint32_t sys2_drops(void)                /* the USB recording's dropouts since PEAK was set to 0 */
{
    static uint32_t base, seen;
    if (seen != cpu_reset) seen = cpu_reset, base = usb_drops();
    return usb_drops() - base;
}
static void sys2_usb(void)                      /* the row over CPU's: USB REC DROPS (the computer recording the
                                                 * FM-1 over USB: frames repeated or dropped; OCT- + OCT+: to 0 too) */
{
    char r[12];
    put_u(r, sys2_drops());
    ui_rect(PX0, 127, 216, 15, UI_D);
    ui_text(PX0 + 6, 131, "USB REC DROPS", 1, UI_L);
    ui_text(PX0 + 210 - 8 * ui_len(r), 131, r, 1, UI_W);
}
static void pic_sys2(void)
{
    int32_t i, n = set.nlk;
    char l[8], v[24];
    put_s(put_u(v, (uint32_t)n), "/32");
    ui_caption("MIDI LEARN: LINKS", v);
    sys2_cpu();
    sys2_usb();
    if (!n) { ui_text(120 - 4 * 8, 84, "NO LINKS", 1, UI_M); return; }
    for (i = 0; i < 5 && i < n; i++) {
        int32_t y = 42 + i * 17;
        const uint8_t *L = set.lk[n - 1 - i];
        ui_rect(PX0, y, 216, 15, UI_D);
        if (i == 4 && n > 5) {                  /* (more than five: how many more) */
            put_s(put_u(put_s(v, "+"), (uint32_t)(n - 4)), " MORE");
            ui_text(PX0 + 6, y + 4, v, 1, UI_M);
            break;
        }
        put_u(put_s(l, "CC "), L[0]);
        ui_text(PX0 + 6, y + 4, l, 1, UI_L);
        link_name(v, L);
        ui_text(PX0 + 210 - 8 * ui_len(v), y + 4, v, 1, UI_W);
    }
}

static void sys3_row(int32_t y, const char *l, const char *v)
{
    ui_rect(PX0, y, 216, 15, UI_D);
    ui_text(PX0 + 6, y + 4, l, 1, UI_L);
    ui_text(PX0 + 210 - 8 * ui_len(v), y + 4, v, 1, UI_W);
}
static int nw_status(char *a, char *b, char *c, char *d);   /* (net.c) */
static void pic_net(void)                       /* (2.1.9) NETWORK: Wi-Fi, Link, Bluetooth, each its state */
{
    char a[48], b[48], c[48], d[48];
    int on = nw_status(a, b, c, d);
    ui_caption("WIFI, LINK, BLUETOOTH", 0);
    sys3_row(40, "WIFI", NW_NAME[clamp(nw_wifi, 0, NNW - 1)]);
    ui_text(PX0 + 6, 57, a, 1, UI_M);
    ui_text(PX0 + 6, 68, b, 1, UI_M);
    sys3_row(82, "LINK", nw_link ? "ON: CLOCK IS LINK" : "OFF");
    ui_text(PX0 + 6, 99, c[0] ? c : nw_link ? "" : "TEMPO AND PLAY SHARED WHEN ON", 1, UI_M);
    sys3_row(112, "BLUETOOTH", nw_bt ? "MIDI ON" : "OFF");
    ui_text(PX0 + 6, 129, on ? d : "", 1, UI_M);
}
static void pic_sys4(void)                      /* (2.2) SYSTEM 4: SOUND (the speaker's curve), HELP */
{
    ui_caption("SOUND, HELP, TOUCH", 0);
    sys3_row(40, "SOUND", spk_mode == 2u ? "SPEAKER" : spk_mode ? "HEADPHONES" : SPK_ON() ? "AUTO: SPEAKER" : "AUTO: PHONES");
    ui_text(PX0 + 6, 57, SPK_ON() ? "LOWS OFF, LOW MIDS UP" : "THE WHOLE RANGE", 1, UI_M);
    ui_text(PX0 + 6, 68, "USB AS EVER", 1, UI_M);
    sys3_row(82, "HELP", help_on ? "ON" : "OFF");
    ui_text(PX0 + 6, 99, help_on ? "A KNOB TURNED SAYS WHAT IT DOES" : "NO HELP LINES", 1, UI_M);
    sys3_row(112, "TOUCH", tch_mode == TCH_PRESS ? "VEL+PRESS" : tch_mode ? "VELOCITY" : "OFF");   /* (2.1.4) */
    if (tch_mode && tch_last_k < 27u) {         /* (the last key played: its velocity, its pressure while held) */
        char v[32], *e = put_u(put_s(v, "KEY "), tch_last_k + 1u);
        e = put_u(put_s(e, " VEL "), tch_last_v);
        if (tch_mode == TCH_PRESS && tch_last_k < TT_NA) put_u(put_s(e, " PRESS "), tch_pv[tch_last_k]);
        ui_text(PX0 + 6, 129, v, 1, UI_M);
    } else {
        ui_text(PX0 + 6, 129, tch_mode ? "PLAY A KEY" : "THE KEYS AT ONE LEVEL", 1, UI_M);
    }
#ifdef FM1_TOUCH_HAL
    if (tch_mode) {                             /* (the scan itself: on, conversions never done, the last key's raw
                                                 * readings, pulled up and driven: a test line) */
        char v[40], *e = put_s(v, fm1_tch.on ? "SCAN ON TO " : "SCAN OFF TO ");
        uint32_t k = tch_last_k < TT_NA ? tch_last_k : 0u;
        e = put_u(e, fm1_tch.timeouts > 9999u ? 9999u : fm1_tch.timeouts);
        e = put_u(put_s(e, " R "), tt_k[k].v);
        put_u(put_s(e, " D "), tt_k[k].d);
        ui_text(PX0 + 6, 141, v, 1, UI_M);
    }
#endif
}
static void pic_sys3(void)                      /* SYSTEM 3: LATCH, what it does; the combo for the track's;
                                                 * (Arctic Scream p0larpatch) USB LEVEL, the computer's recording */
{
    char v[12];
    ui_caption("LATCH, USB, MOD, PICTURE", 0);
    sys3_row(40, "LATCH", set.latch ? "ALWAYS OFF" : "FROM SOUND");
    ui_text(PX0 + 6, 57, set.latch ? "A SOUND LOADED: LATCH OFF" : "A SOUND BRINGS ITS LATCH", 1, UI_M);
    ui_text(PX0 + 6, 68, "SEL + OCT+: TRACK'S LATCH", 1, UI_M);
    sys3_row(82, "USB LEVEL", usb_db(v, set.usb, " "));
    ui_text(PX0 + 6, 99, "THE COMPUTER RECORDS AT IT", 1, UI_M);
    sys3_row(112, "MOD OUT", set.mod ? "CC 102, 103" : "OFF");   /* (1.5.2: LEVEL, LFO) */
    sys3_row(132, "PICTURE", PC_NAME[clamp(pc_mode, 0, NPC - 1)]);   /* (2.1) */
    ui_text(PX0 + 6, 149, pc_mode == PC_SKY ? "HOME'S SKY: THE SOUND'S" : pc_mode == PC_OFF ? "NO PICTURES" :
            "A MOMENT WHILE PRESETS TURNS", 1, UI_M);
}

static void pic_notbuilt(void) { ui_text(120 - 4 * 13, 96, "NOT BUILT YET", 1, UI_M); }

static void ui_pic_draw0(void)
{
    switch (page) {
    case PG_HOME: pic_home(); return;
    case PG_FMALGO: pic_fmalgo(); return;
    case PG_FMOP: pic_fmop(); return;
    case PG_LOOP: pic_loop(); return;
    case PG_SOUND:
        switch (sel_eng()) {
        case ENG_VA: pic_va(); return;
        case ENG_FM: pic_fm(); return;
        case ENG_SAMPLE: pic_sample(); return;
        case ENG_VOICE: pic_voice(); return;
        case ENG_WHEEL: pic_wheel(); return;
        case ENG_PHYS: pic_phys(); return;
        case ENG_HOWL: pic_howl(); return;
        case ENG_BIEGGA: pic_biegga(); return;
        case ENG_JIEKNA: pic_jiekna(); return;
        case ENG_DEEP: pic_deep(); return;
        default: pic_phase(); return;
        }
    case PG_SOURCE: pic_source(); return;
    case PG_ENV: pic_env(); return;
    case PG_ENV2: pic_env2(); return;
    case PG_MIX1: case PG_MIX2: pic_mix(); return;
    case PG_TAPE: pic_tape(); return;
    case PG_GRAIN: pic_grain(); return;
    case PG_DELAY: pic_delay(); return;
    case PG_SPACE: pic_space(); return;
    case PG_MASTER: pic_master(); return;
    case PG_DRIVE: pic_drive(); return;
    case PG_AIR: pic_air(); return;
    case PG_GRID: pic_grid(); return;
    case PG_PATTERN: pic_pattern(); return;
    case PG_SCALE: case PG_CHORD: pic_sel(); return;
    case PG_ARP: pic_arp(); return;
    case PG_LFO: pic_lfo(); return;
    case PG_DRONE: pic_drone(); return;
    case PG_JIEHKKI: pic_jiehkki(); return;
    case PG_RUOHCAT: pic_ruohcat(); return;
    case PG_JAHKI: pic_jahki(); return;
    case PG_TIDE: pic_tide(); return;
    case PG_DRIFT: pic_drift(); return;
    case PG_SONG: pic_song(); return;
    case PG_PERFORM: pic_perform(); return;
    case PG_SOUNDS: pic_sounds(); return;
    case PG_PROJECTS: pic_projects(); return;
    case PG_SYSTEM: pic_system(); return;
    case PG_SYS2: pic_sys2(); return;
    case PG_SYS3: pic_sys3(); return;
    case PG_SYS4: pic_sys4(); return;
    case PG_NET: pic_net(); return;
    default: pic_notbuilt(); return;
    }
}
static void pic_guide(void)                     /* (2.2) the guide at the first start (help.c) */
{
    uint32_t i, g = (gd_page - 1u) % GD_N;
    char r[8];
    put_s(put_u(put_s(r, ""), gd_page), "/3");
    ui_caption("GUIDE", r);
    for (i = 0; i < 6u; i++)
        ui_text(PX0 + 108 - 4 * ui_len(GD_TXT[g][i]), 44 + (int32_t)i * 18, GD_TXT[g][i], 1, i == 5u ? ui_acc : UI_W);
}
static void ui_pic_draw(void)                   /* the page's picture; (2.2) HELP's line over its foot */
{
    if (gd_page) { pic_guide(); return; }       /* (2.2: the guide first) */
    ui_pic_draw0();
    if (help_up() && page != PG_HOME) {
        ui_rect(PX0, 151, 216, 12, UI_D);
        ui_text(PX0 + 108 - 4 * ui_len(hl_txt), 153, hl_txt, 1, hl_warn ? BW_PINK : UI_W);
    }
}

/* what the picture shows: a hash of everything it is drawn from (a change: redrawn) */
static uint32_t ui_pic_key(void)
{
    uint32_t h = 2166136261u, k, t;
#define UI_H(v) (h = (h ^ (uint32_t)(v)) * 16777619u)
    UI_H(page), UI_H(sel), UI_H(sel_eng()), UI_H(ge_freeze), UI_H(ui_acc);
    UI_H(help_up() ? (uint32_t)(uintptr_t)hl_txt : 0u), UI_H(gd_page);   /* (2.2: HELP's line, on and off; the guide) */
    if (page == PG_HOME)                        /* (2.1: the card, on or off; SKY's picture; 2.2: JAHKI's) */
        UI_H(pic_card_on() ? pc_id + 1u : 0u), UI_H(pc_name[0]), UI_H(pc_mode == PC_SKY ? pic_of_track(sel) + 1u : 0u);
    for (k = 0; k < 4u; k++) {
        volatile int32_t *p = knob_look(page, k);
        UI_H(p ? *p : -1);
    }
    for (t = 0; t < NT; t++)
        UI_H(trk[t].level), UI_H(trk[t].dly), UI_H(trk[t].rev), UI_H(trk[t].grn), UI_H(trk[t].pan), UI_H(trk[t].eng),
            UI_H(trk[t].ftype), UI_H(trk[t].fpos);
    UI_H(trk[sel].fm_alg), UI_H(trk[sel].fm_fb), UI_H(fm_op), UI_H(trk[sel].p[ENG_FM][0]);
    UI_H(trk[sel].latch), UI_H(trk[sel].chord), UI_H(trk[sel].ch_type), UI_H(trk[sel].ch_voice), UI_H(sc_root), UI_H(sc_scale), UI_H(sc_tun);
    if (PAGES[page].btn == BTN_SEL) UI_H(ch_last), UI_H(ui_oct);
    UI_H(trk_quiet);
    if (page == PG_PERFORM) {                   /* (GENERATE's tiles too) */
        UI_H(pf_held), UI_H(ge_freeze), UI_H(gen_on), UI_H(gen_flash());
        for (t = 0; t < NT; t++) UI_H(gen_md[t]), UI_H(gen_oc[t]), UI_H(gen_rg[t]);
    }
    if (page == PG_SONG) {                      /* the chain, the step playing, the slots' notes */
        UI_H(song_at), UI_H(song_left), UI_H(song_rec), UI_H(song_ri);
        for (k = 0; k < SONG_N; k++) UI_H(song_pat[k]), UI_H(song_rep[k]);
        for (k = 0; k < 16u; k++) UI_H(slot_has(k >> 2, k & 3u));
    }
    if (page == PG_ARP) {                       /* the list, the step playing */
        UI_H(trk[sel].arp), UI_H(arp[sel].n), UI_H(arp[sel].last), UI_H(trk[sel].latch);
        for (k = 0; k < ARP_N; k++) UI_H(arp[sel].note[k]), UI_H(arp[sel].id[k]);
    }
    if (PAGES[page].btn == BTN_SAVE) {
        UI_H(sv_slot), UI_H(sv_type), UI_H(pj_slot), UI_H(slot_cur), UI_H(st_gen), UI_H(seq_recall);
        for (t = 0; t < 4u; t++) UI_H(slots[t][0]);
    }
    if (page == PG_SOUND && sel_eng() == ENG_SAMPLE) {
        k = sp_slot(trk[sel].p[ENG_SAMPLE]);
        UI_H(smp[k].state), UI_H(smp[k].ready), UI_H(smp[k].n);
    }
    if (page == PG_TAPE) UI_H(tf_wow), UI_H(tf_sat), UI_H(tf_tone), UI_H(tf_hiss);
    if (page == PG_RUOHCAT)                     /* (2.0: the slots, what plays) */
        for (k = 0; k < SMP_SLOTS; k++) UI_H(smp[k].ready), UI_H(smp[k].n), UI_H(smp[k].name[0]);
    if (page == PG_JIEHKKI)                     /* (2.0: its caption, the time a second; playing or not, its notes) */
        UI_H(jk.run), UI_H(jk.ended), UI_H(jk_left(fm1_ms) / 1000u), UI_H(jk.run ? (fm1_ms - jk.t0) / 1000u : 0u),
            UI_H(tracks_latched()), UI_H(playing);
    if (page == PG_SYSTEM || page == PG_SYS2 || page == PG_SYS3 || page == PG_SYS4) {   /* the settings, the links */
        UI_H(set.col), UI_H(set.mch), UI_H(set.tune), UI_H(set.scr), UI_H(set.out), UI_H(set.nlk), UI_H(set.latch), UI_H(set.usb);
        UI_H(set.sys4), UI_H(SPK_ON());          /* (2.1.4: AUTO's speaker or headphones, as the jack says) */
        UI_H(tch_last_k), UI_H(tch_last_v), UI_H(tch_last_k < TT_NA ? tch_pv[tch_last_k] : 0u);   /* (TOUCH's last key) */
#ifdef FM1_TOUCH_HAL
        UI_H(fm1_tch.on), UI_H(fm1_tch.timeouts), UI_H(tt_k[tch_last_k < TT_NA ? tch_last_k : 0u].v), UI_H(tt_k[tch_last_k < TT_NA ? tch_last_k : 0u].d);
#endif
        for (k = 0; k < NLINK * 5u; k++) UI_H(set.lk[k / 5u][k % 5u]);
    }
    if (PAGES[page].btn == BTN_SEQ) {           /* the pattern, its settings, the cursor, the step playing */
        const seq_trk_t *S = &seq[sel];
        const seq_pat_t *P = &S->pat[clamp(S->cur, 0, SEQ_NPAT - 1)];
        UI_H(S->steps), UI_H(S->div), UI_H(S->swing), UI_H(S->mode), UI_H(S->cursor), UI_H(seq_on), UI_H(S->pos);
        UI_H(seq_bpm);
        for (k = 0; k < SEQ_N; k++)
            UI_H(P->st[k].note), UI_H(P->st[k].chance), UI_H(P->st[k].ratchet), UI_H(P->st[k].len),
                UI_H(P->st[k].chord), UI_H(P->st[k].lmask);
    }
#undef UI_H
    return h;
}

/* ---- the screen: the boot, then the page, only what changed */
/* Boot, UI_BOOT_MS at power-on (the project loaded before): ARCTIC SCREAM as on the banner.  It comes out of the night in
 * a storm of torn pixel rows that settles into the banner's glitch (SCREAM's two top rows torn and split into ice, plasma and
 * violet, ARCTIC's through its middle, the other way), with a short burst now and then; p0larpatch fades in under it and
 * the four tracks' lines draw out.  The title drawn again a frame every UI_ANIM_MS while it moves */
#define BT_X 24                                 /* the title: 6 letters of 32 px (the font x 4) from x 24, */
#define BT_Y1 66                                /* ARCTIC's top, */
#define BT_Y2 110                               /* SCREAM's */
#define BT_PY 162                               /* p0larpatch's line */
#define BT_LY 196                               /* the lines' */
#define BT_TY (BT_Y1 - 4)                       /* the region the title is drawn again in */
#define BT_TH (BT_Y2 + 36 - BT_TY)
typedef struct { int8_t ya, yb, dx; uint8_t k; } bt_slice;   /* a word's rows ya .. yb (px), shifted dx, colour k */
static const uint16_t BT_K[] = {UI_W, RGB(0xff, 0xff, 0xff), BW_CYAN, BW_MAGENTA, BW_VIOLET, RGB(0xff, 0xe4, 0xf3),
                                RGB(0xe2, 0xf7, 0xff)};   /* white, bright white, ice, plasma, violet, rose, frost */
static const bt_slice BT_ARCTIC[] = {{16, 20, -3, 2}, {16, 20, 4, 3}, {16, 20, 2, 1}, {20, 22, -4, 4}, {20, 24, 1, 6}};
static const bt_slice BT_SCREAM[] = {{0, 4, -2, 3}, {0, 4, 4, 2}, {0, 4, 0, 1}, {6, 8, 4, 4}, {4, 8, -3, 2}, {4, 8, -2, 5}};
static uint32_t ui_boot_t, bt_k, bt_pk, bt_ln;  /* from when; the title's light (0 .. 64); p0larpatch's (0 .. 8); the lines' length */
static int8_t bt_dx[2][16];                     /* this frame's tears: each word's 2 px bands, their shift */
static uint8_t bt_gk[2][16];                    /* (and their ghosts' colour) */
static int bt_torn;                             /* (a tear this frame or the last: the title drawn again) */
static const char *bt_note;                     /* the boot screen's last line, if any ("INSTALLING SAMPLES") */
static void bt_rows(int32_t y, const char *s, int32_t ya, int32_t yb, int32_t dx, uint16_t c)   /* a word's rows ya .. yb */
{
    int32_t x = BT_X + dx, r, b, b0, t, u;
    for (; *s; s++, x += 32) {
        const uint8_t *g = PIXFONT[(uint8_t)*s - 32u];
        for (r = ya / 4; r < 8 && r * 4 < yb; r++) {
            t = r * 4 > ya ? r * 4 : ya, u = r * 4 + 4 < yb ? r * 4 + 4 : yb;
            for (b = 0; b < 8; b = b0) {        /* (a run of pixels: one rect) */
                for (b0 = b; b0 < 8 && g[r] & (0x80u >> b0); b0++) ;
                if (b0 > b) ui_rect(x + b * 4, y + t, (b0 - b) * 4, u - t, c);
                else b0++;
            }
        }
    }
}
static uint16_t bt_c(uint32_t k) { return ui_mix(UI_K, BT_K[k], bt_k, 64u); }
static void bt_word(uint32_t w, int32_t y, const char *s, const bt_slice *sl, uint32_t n)
{
    uint32_t i, b, keep = 0;
    int32_t dx;
    for (i = 0; i < n; i++) keep |= (0xFFFFu >> (16 - (sl[i].yb - sl[i].ya + 1) / 2)) << sl[i].ya / 2;
    for (b = 0; b < 16u; b++) {                 /* the word, but for the banner's torn rows: its bands, torn or not */
        if (keep >> b & 1u) continue;
        dx = bt_dx[w][b];
        if (dx) bt_rows(y, s, (int32_t)b * 2, (int32_t)b * 2 + 2, dx + (dx > 0 ? 3 : -3), bt_c(bt_gk[w][b]));
        bt_rows(y, s, (int32_t)b * 2, (int32_t)b * 2 + 2, dx, bt_c(dx ? 1u : 0u));
    }
    for (i = 0; i < n; i++)                     /* the banner's torn rows, behind first */
        bt_rows(y, s, sl[i].ya, sl[i].yb, sl[i].dx + bt_dx[w][sl[i].ya / 2], bt_c(sl[i].k));
}
static void ui_boot_draw(void)                  /* Boot: the title, p0larpatch, the lines */
{
    uint32_t t;
    if (ui_in(0, BT_TY, 240, BT_TH))
        bt_word(0, BT_Y1, "ARCTIC", BT_ARCTIC, 5), bt_word(1, BT_Y2, "SCREAM", BT_SCREAM, 6);
    if (bt_pk) ui_text(120 - 80, BT_PY, "p0larpatch", 2, ui_mix(UI_K, BW_CYAN, bt_pk, 8u));
    for (t = 0; t < NT && bt_ln; t++)           /* four lines, 44 px, growing from their middles */
        ui_rect(23 + (int32_t)t * 50 + 22 - (int32_t)bt_ln / 2, BT_LY, (int32_t)bt_ln, 2, UI_ACCENTS[t]);
    if (bt_note) ui_text(120 - 4 * ui_len(bt_note), 231, bt_note, 1, ui_acc);
}
static void bt_state(uint32_t e)                /* the boot screen at e ms: the light, the storm's tears */
{
    static const uint16_t BURST[] = {2750, 3900, 4650, 5200};   /* (short bursts once it settled, 140 ms each) */
    uint32_t g = 0, i, n, w, b, m;
    int32_t dx;
    if (e < 1700u) g = e < 300u ? 64u : 64u - (e - 300u) * 64u / 1400u;   /* the storm, dying down */
    for (i = 0; i < sizeof BURST / sizeof BURST[0]; i++)
        if (e >= BURST[i] && e < BURST[i] + 140u) g = 36u;
    bt_k = e < 250u ? 0u : e < 1100u ? (e - 250u) * 64u / 850u : 64u;
    if (g && ui_rnd(80) < g) bt_k = bt_k * (1u + ui_rnd(3)) / 4u;   /* (it flickers in the storm) */
    bt_torn = 0;
    for (w = 0; w < 2u; w++)
        for (b = 0; b < 16u; b++) bt_torn |= bt_dx[w][b], bt_dx[w][b] = 0;
    n = g ? 1u + g * 8u / 64u : ui_rnd(14) == 0;   /* (settled: a band jumps a pixel or two now and then) */
    m = g ? 3u + g * 22u / 64u : 2u;
    for (i = 0; i < n; i++) {
        w = ui_rnd(2), b = ui_rnd(16), dx = (int32_t)ui_rnd(2u * m + 1u) - (int32_t)m;
        bt_dx[w][b] = (int8_t)dx, bt_gk[w][b] = (uint8_t)(2u + ui_rnd(3));
        if (b < 15u && ui_rnd(2)) bt_dx[w][b + 1] = (int8_t)dx, bt_gk[w][b + 1] = bt_gk[w][b];
        bt_torn = 1;
    }
    bt_torn |= g != 0;
    bt_pk = e < 1300u ? 0u : e < 2100u ? (e - 1300u) * 8u / 800u : 8u;
    bt_ln = e < 2000u ? 0u : e < 2800u ? (e - 2000u) * 44u / 800u : 44u;
}
static void ui_boot(void)
{
    ui_boot_t = fm1_ms;
    bt_state(0);
    ui_region(0, 0, 240, 240, UI_K, ui_boot_draw);
}
static void ui_boot_frame(void)
{
    static uint32_t t;
    uint32_t k = bt_k, pk = bt_pk, ln = bt_ln;
    if (fm1_ms - t < UI_ANIM_MS) return;
    t = fm1_ms;
    bt_state(fm1_ms - ui_boot_t);
    if (bt_torn || bt_k != k) ui_region(0, BT_TY, 240, BT_TH, UI_K, ui_boot_draw);
    if (bt_pk != pk) ui_region(40, BT_PY, 160, 16, UI_K, ui_boot_draw);
    if (bt_ln != ln) ui_region(0, BT_LY, 240, 2, UI_K, ui_boot_draw);
}

static void ui_update(int32_t oct)
{
    static uint32_t shown_page = 0xFFFFFFFFu, pic_key, pic_t, stat_key, dot_shown, shown_acc, shown_mono;
    static int32_t shown_bat = -2;
    static char hb[12], hl[24], hr[12];
    uint32_t k, key, st;
    static uint32_t an_t;
    int all;
    ui_tint(page);
    all = page != shown_page || ui_acc != shown_acc || cv_mono != shown_mono || ui_force;   /* (a new COLOUR, back from
                                                 * GUOVSSAHAS: everything again) */
    if (fm1_ms - ui_boot_t < UI_BOOT_MS) {      /* (the boot screen still) */
        ui_boot_frame();
        return;
    }
    if (all) {
        if (shown_page == 0xFFFFFFFFu || cv_mono != shown_mono || ui_force == 1u)   /* (after the boot screen: all of it
                                                 * cleared once; MONO on or off: again) */
            lcd_fill(0, 0, 240, 240, cv_mono ? C_BLACK : UI_K);
        else if (ui_force)                      /* (2.2.1: the mirror's: cleared there only, as before; not the panel) */
            mr_fill(0, 0, 240, 240, cv_mono ? C_BLACK : UI_K);
        shown_page = page, shown_acc = ui_acc, shown_mono = cv_mono, ui_force = 0;
        for (k = 0; k < 4u; k++) ui_slab_shown[k].lab[0] = '\x01';
        pic_key = ~ui_pic_key();
    }
    ui_head_text();
    if (all || !same(hb, ui_hb) || !same(hl, ui_hl) || !same(hr, ui_hr) || ui_bat != shown_bat) {
        put_s(hb, ui_hb), put_s(hl, ui_hl), put_s(hr, ui_hr), shown_bat = ui_bat;
        ui_region(0, 0, 240, 24, UI_K, ui_head_draw);
    }
    ui_oct = oct;
    if (page == PG_HOME && fm1_ms - an_t >= UI_ANIM_MS) {   /* HOME: a frame of its moving picture (what moved drawn,
                                                 * unless all of it is about to be) */
        an_t = fm1_ms;
        ui_home_frame(!all);
    }
    if (((page == PG_SOUND && sel_eng() == ENG_HOWL) || ui_anim_page(page)) && fm1_ms - an_t >= UI_ANIM_MS) {   /* EditHOWL,
                                                 * the aurora pages: their ribbons move */
        an_t = fm1_ms;
        hw_ph++;
        if (!all) ui_region(0, ui_anim_page(page) ? 44 : PY0 + 8, 240, ui_anim_page(page) ? 104 : 96, UI_K, ui_pic_draw);
    }
    key = ui_pic_key();
    if (key != pic_key && (all || fm1_ms - pic_t >= UI_PIC_MS)) {
        pic_key = key;
        pic_t = fm1_ms;
        stat_key = 0xFFFFFFFFu;
        dot_shown = page == PG_LFO ? lfo_dot() : 0xFFFFFFFFu;
        ui_region(0, 24, 240, 141, UI_K, ui_pic_draw);
    }
    if (page == PG_LFO && lfo_dot() != dot_shown && 0) {   /* (now drawn with its ribbon, every frame) */   /* LFO: the dot moved: its two columns where it was, and where
                                                 * it is, drawn again */
        if (dot_shown < 54u) ui_region(PX0 + (int32_t)dot_shown * 4, PY0, 8, 120, UI_K, ui_pic_draw);
        dot_shown = lfo_dot();
        ui_region(PX0 + (int32_t)dot_shown * 4, PY0, 8, 120, UI_K, ui_pic_draw);
    }
    if (page == PG_SYS2) {                      /* SYSTEM 2's CPU row (every ~0.5 s) */
        st = pct10(cpu_now) << 16 ^ pct10(cpu_peak) ^ sys2_drops() * 2654435761u;   /* (and USB's drops) */
        if (st != stat_key) {
            stat_key = st;
            ui_region(PX0, 127, 216, 32, UI_K, ui_pic_draw);   /* (USB's row too) */
        }
    }
    for (k = 0; k < 4u; k++) {
        ui_slab_make(k, &ui_sl[k]);
        if (!same(ui_sl[k].lab, ui_slab_shown[k].lab) || !same(ui_sl[k].val, ui_slab_shown[k].val) ||
            ui_sl[k].fill != ui_slab_shown[k].fill || ui_sl[k].acc != ui_slab_shown[k].acc) {
            ui_slab_shown[k] = ui_sl[k];
            ui_k = k;
            ui_region(3 + (int32_t)k * 59, 165, 56, 72, UI_K, ui_slab_draw);
        }
    }
}

/* ---- (2.2) GOVVA (North Sami: a picture, satni.uit.no), SCREEN OFF's last (2.1.6: and GUOVSSAHAS, always the
 * northern lights' card, tundra_aurora; ui_aurora no longer shown): after a minute untouched the whole screen
 * is the picture, moving (pictures.c's pic_anim_rows): JAHKI's season's while JAHKI is on (DEPTH up or SKY on;
 * GUOVSSAHAS stays the aurora: 2.1.6), else the selected track's sound's; 2 x 2 pixels a cell, in the middle, black round it. Nothing over it, no text. A frame every UI_GOVVA_MS
 * (~11 a second: far lighter than GUOVSSAHAS, the music first); the first touch only wakes the screen (arctic.c). */
#define UI_GOVVA_MS 90u
#define GV_X ((240 - 2 * (int32_t)PIC_W) / 2)
#define GV_Y ((240 - 2 * (int32_t)PIC_H) / 2)
static uint32_t gv_id;
/* (2.2, after HADAL-1's pictures melting into each other, Polystellarflow's: written anew) another picture: the old
 * one dissolves into the new over GV_MELT_MS, cell by cell in a 4 x 4 ordered dither (each cell the new one's once
 * the way there passes its threshold), both moving meanwhile */
#define GV_MELT_MS 3000u
static const uint8_t GV_BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static uint32_t gv_old, gv_t0, gv_f, gv_mask;   /* the picture going; when it began; how far (0 .. 16); this pass's
                                                 * cells (0 all, 1 the new one's, 2 the old one's) */
static int gv_want(uint32_t y) { return ui_in(GV_X, GV_Y + (int32_t)y * 2, 2 * PIC_W, 2); }
static int gv_cell(uint32_t x, uint32_t y)      /* (this pass draws cell x, y) */
{
    uint32_t nw = GV_BAYER[(y & 3u) * 4u + (x & 3u)] < gv_f;
    return !gv_mask || (gv_mask == 1u) == nw;
}
static void gv_row(uint32_t y, const uint16_t *col)
{
    uint32_t x = 0, e;
    while (x < PIC_W) {
        if (!gv_cell(x, y)) { x++; continue; }
        for (e = x + 1u; e < PIC_W && col[e] == col[x] && gv_cell(e, y); e++)
            ;
        ui_rect(GV_X + (int32_t)x * 2, GV_Y + (int32_t)y * 2, (int32_t)(e - x) * 2, 2, col[x]);
        x = e;
    }
}
static void gv_draw(void)
{
    if (gv_f < 16u) {                           /* (melting: the old one's cells, then the new one's) */
        gv_mask = 2u, pic_anim_rows(gv_old, fm1_ms, gv_want, gv_row);
        gv_mask = 1u, pic_anim_rows(gv_id, fm1_ms, gv_want, gv_row);
        gv_mask = 0;
        return;
    }
    pic_anim_rows(gv_id, fm1_ms, gv_want, gv_row);
}
static void ui_govva(uint32_t now)
{
    static uint32_t t_last, shown;
    uint32_t id = set.scr == SCR_AUR ? pic_named("tundra_aurora") : yr_on() ? yr_pic() : pic_of_track(sel);
    if (now - t_last < UI_GOVVA_MS) return;
    if (now - t_last > 1000u || ui_force) {     /* (its first frame, or everything asked for again (2.1.5: a screen
                                                 * mirror's): the screen black once, the picture at once; 2.2.1: the
                                                 * mirror's black to it alone, the panel not blinking) */
        if (ui_force == 2u && now - t_last <= 1000u) mr_fill(0, 0, 240, 240, UI_K);
        else ui_region(0, 0, 240, 240, UI_K, 0);
        shown = 0, gv_f = 16, ui_force = 0;
    }
    else if (shown != id + 1u) gv_old = shown - 1u, gv_t0 = now, gv_f = 0;   /* (2.2: another: it melts in) */
    if (gv_f < 16u) gv_f = (now - gv_t0) * 16u / GV_MELT_MS, gv_f = gv_f > 16u ? 16u : gv_f;
    t_last = now, shown = id + 1u;
    gv_id = id;
    ui_region(GV_X, GV_Y, 2 * PIC_W, 2 * PIC_H, UI_K, gv_draw);
}

/* ---- (2.0) GUOVSSAHAS (North Sami: the northern lights, sanit.oahpa.no), SCREEN OFF's last: after two minutes
 * untouched the whole screen is pixelfx's Aurora (https://github.com/patch-gg/pixelfx, weather/aurora: MIT License,
 * Copyright (c) 2026 Patch; its banded light after Sprite Fusion's holy light, its noise after Sprite Fusion's fog,
 * https://www.spritefusion.com/pixel-art-vfx, MIT License, Copyright (c) 2026 Hugo Duprez), written anew in fixed
 * point: three curtains of light folding over a starfield, their hems burning green, rays shimmering up into violet,
 * the whole sky breathing; a 12 s loop. The FM-1 sees 240 x 240 of it (x -120 .. 120 of its 320, its sky going on above
 * its 180); what can be worked out once is in tools/gen_aurora.py's tables.
 *
 * A frame: the curtains walked once, each half pixel along them a ray of light (its column, hem, height, brightness:
 * AU_DEP); then the screen in strips of AU_R rows, each strip's light summed from the rays that reach it (I, and its
 * height up the rays: HV), blurred (a box of 11 x 11: the sums across in a ring of 11 rows, their sums down run along
 * the screen) and shaded row by row: the night sky, the stars, the curtains' bands of colour, the strands of the
 * brightest rays, then the light over it all. All of it in cv_px (CV_MAX), the strip's canvas first. Main loop; the
 * first touch only wakes the screen (arctic.c). MONO: its dots, as every screen's */
#include "nordlys.c"                             /* (2.2) NORDLYS */
#include "aurora_tables.h"
#define UI_AUR_MS 33u                           /* (a frame at most every 33 ms: pixelfx's 30 a second) */
#define AU_R 4u                                 /* a strip's rows */
#define AU_NR 64u                               /* strands at most a frame (~50 seen) */
#define AU_OI (AU_W * AU_R)                     /* cv_px: the canvas, I (AU_R + 5 rows, Q10: the blur looks 5 ahead), */
#define AU_OHV (AU_OI + AU_W * (AU_R + 5u))     /* HV (AU_R rows, I x its height up the rays), */
#define AU_OHR (AU_OHV + AU_W * AU_R)           /* the ring of I's sums across (11 rows, / 4), */
#define AU_ODP (AU_OHR + AU_W * 11u)            /* the rays (AU_DEP, 4 each) */
#define AU_ND ((CV_MAX - AU_ODP) / 4u)
_Static_assert(AU_ND >= 1700u, "GUOVSSAHAS: room in cv_px for a frame's rays (~1540 at most)");

static int32_t au_smp(uint32_t row, int32_t u)  /* the noise's row at u (cells, Q8; it wraps): Q12 */
{
    const uint8_t *f = AU_FIELD + row * 256u;
    uint32_t x = (uint32_t)(u >> 8) & 255u;
    int32_t a = f[x], b = f[(x + 1u) & 255u];
    return (a * 256 + (b - a) * (u & 255)) >> 4;
}
static int32_t au_smooth(int32_t e0, int32_t e1, int32_t s)   /* smoothstep from e0 to e1 (px) at s (Q8): Q12 */
{
    int32_t t = clamp((s - e0 * 256) * 16 / (e1 - e0), 0, 4096);
    return (t * t >> 12) * (12288 - 2 * t) >> 12;
}
static uint32_t au_mix(uint32_t a, uint32_t b, int32_t t)   /* 0xRRGGBB a -> b, t of 4096 */
{
    uint32_t o = 0, s;
    for (s = 0; s < 24u; s += 8u) {
        int32_t x = (int32_t)(a >> s & 255u), y = (int32_t)(b >> s & 255u);
        o |= (uint32_t)(x + ((y - x) * t >> 12)) << s;
    }
    return o;
}
static void au_light(uint16_t *l, uint32_t c, int32_t k)   /* light c x k (Q12) onto one pixel's r, g, b */
{
    uint32_t i, v;
    for (i = 0; i < 3u; i++) {
        v = l[i] + ((c >> (16u - 8u * i) & 255u) * (uint32_t)k >> 12);
        l[i] = (uint16_t)(v > 255u ? 255u : v);
    }
}
static void au_hsum(const uint16_t *src, uint16_t *dst, uint32_t *cs)   /* a row of I summed across (11, / 4), into */
{                                                                        /* the sums down */
    uint32_t acc = 0, x, v;
    for (x = 0; x < 5u; x++) acc += src[x];
    for (x = 0; x < AU_W; x++) {
        if (x + 5u < AU_W) acc += src[x + 5u];
        if (x >= 6u) acc -= src[x - 6u];
        v = acc >> 2;
        dst[x] = (uint16_t)(v > 65535u ? 65535u : v);
        cs[x] += dst[x];
    }
}
static void au_glow(uint16_t (*l)[3], int32_t y, int32_t gx, int32_t gy, int32_t r, uint32_t c, int32_t k)
{                                               /* row y of a glow at (gx, gy) (Q8), radius r: (1 - d)^2 x k */
    int32_t dy = y * 256 + 128 - gy, x, x0, x1;
    if (k <= 16 || dy >= r * 256 || -dy >= r * 256) return;
    x0 = (gx - r * 256) >> 8, x1 = (gx + r * 256 + 255) >> 8;
    if (x0 < 0) x0 = 0;
    if (x1 > (int32_t)AU_W - 1) x1 = (int32_t)AU_W - 1;
    for (x = x0; x <= x1; x++) {
        int32_t dx = x * 256 + 128 - gx, d = (dx * dx + dy * dy) / (r * r), kk;
        if (d >= 65536) continue;
        kk = AU_GLOW[d >> 8] * k >> 12;
        if (kk > 16) au_light(l[x], c, kk);
    }
}

static void ui_aurora(uint32_t now)
{
    static uint32_t t_last;
    uint16_t *I = cv_px + AU_OI, *HV = cv_px + AU_OHV, *HR = cv_px + AU_OHR, *DP = cv_px + AU_ODP;
    uint32_t cs[AU_W], col[AU_W], tq, y0, nd = 0, nr = 0, sp = 0, i;
    uint16_t lt[AU_W][3];
    int32_t tw[AU_NSTAR], tms, fast, slow, breath, n;
    struct { int16_t x, row, n, k; } ry[AU_NR];
    if (now - t_last < UI_AUR_MS) return;
    t_last = now;
    tms = (int32_t)(now % 12000u);
    tq = (uint32_t)tms * 357914u;               /* (t / 12 s: turns of 2^32) */
    fast = tms * 44739 >> 12;                   /* (512 t / 12 s: the noise's cells, Q8) */
    slow = fast >> 1;
    breath = 3072 + (sine_i(tq + AU_BREATH_PH) >> 5);   /* (0.75 .. 1, Q12) */
    for (i = 0; i < AU_NSTAR; i++) tw[i] = 2048 + (sine_i(AU_STAR[i].c * tq + ((uint32_t)AU_STAR[i].ph << 16)) >> 4);

    for (n = 0; n < 3; n++) {                   /* the curtains, back to front: their rays */
        const __typeof__(AU_CURT[0]) *c = &AU_CURT[n];
        int32_t s, p1 = 0, p2 = 0, lastx = -999 * 256;
        for (s = c->s0 * 256; s < c->s1 * 256; s += 128) {   /* (along it, half a pixel at a time, Q8) */
            uint32_t u = (uint32_t)s;
            int32_t x, hem, env, r1, r2, pa, k, h, xc, xi;
            x = s + ((c->fold * sine_i(u * (uint32_t)c->kflam + c->c0 * tq + c->ph0)) >> 7) +
                ((5 * sine_i(u * AU_K64 + c->c2 * tq + c->ph2)) >> 7);   /* (it folds; where it hangs, Q8) */
            if (x < (AU_X0 - 2) * 256 || x >= (AU_X0 + (int32_t)AU_W + 1) * 256) continue;
            hem = c->y * 256 + (c->slope * s >> 16) + ((c->amp * sine_i(u * (uint32_t)c->klam + c->c1 * tq + c->ph1)) >> 7) +
                  ((c->rip * sine_i(u * AU_K23 - 7u * tq - c->ph2)) >> 15);   /* (its hem, rippling, Q8) */
            env = au_smooth(c->s0, c->s0 + 60, s) * (4096 - au_smooth(c->s1 - 70, c->s1, s)) >> 12;
            r1 = clamp((au_smp((uint32_t)n, s * 5 - fast + n * 40 * 256) - 1556) * 16 / 5, 0, 4096);   /* (the rays */
            r2 = clamp((au_smp(3u + (uint32_t)n, s * 43 / 10 + fast * 7 / 10 + n * 90 * 256) - 1434) * 3, 0, 4096);
            pa = au_smp(6u + (uint32_t)n, s * 7 / 10 + slow + n * 17 * 256);   /* drifting along; a bright patch) */
            k = (c->k * env >> 12) * breath >> 12;
            k = k * (819 + r1 * 4 / 5) >> 12;
            k = k * (1229 + (pa > 1229 ? (pa - 1229) * 7 / 5 : 0)) >> 12;
            if (k < 41) continue;
            h = (c->height * 64 * (1843 + r2 * 3 / 4) >> 12) * (3072 + pa / 2) >> 12;   /* (its rays' height, Q6) */
            xc = x - AU_X0 * 256, xi = xc >> 8;
            if (p1 > 3072 && p1 >= p2 && p1 >= r1 && (x - lastx > 512 || lastx - x > 512) && k > 1024) {
                if (nr < AU_NR)                 /* (a ray peaks here: a strand of light) */
                    ry[nr].x = (int16_t)xi, ry[nr].row = (int16_t)(((hem - 256) >> 8) - AU_Y0),
                    ry[nr].n = (int16_t)((h * 9 / 10 + 32) >> 6), ry[nr].k = (int16_t)(k * 9 / 10 > 3482 ? 3482 : k * 9 / 10), nr++;
                lastx = x;
            }
            p2 = p1, p1 = r1;
            if (xi < -1 || xi >= (int32_t)AU_W || nd >= AU_ND) continue;
            DP[nd * 4u] = (uint16_t)((uint32_t)(xi + 1) | (uint32_t)(xc & 255) << 8);
            DP[nd * 4u + 1u] = (uint16_t)(int16_t)((hem - AU_Y0 * 256) >> 4);   /* (the hem on the screen, Q4) */
            DP[nd * 4u + 2u] = (uint16_t)((uint32_t)h | (uint32_t)n << 14);
            DP[nd * 4u + 3u] = (uint16_t)k;
            nd++;
        }
    }

    for (y0 = 0; y0 < AU_H; y0 += AU_R) {       /* the screen, a strip at a time */
        uint32_t ye = y0 + AU_R + 5u > AU_H ? AU_H : y0 + AU_R + 5u, y, x;
        for (i = 0; i < AU_W * (AU_R + 5u); i++) I[i] = 0;
        for (i = 0; i < AU_W * AU_R; i++) HV[i] = 0;
        for (i = 0; i < nd; i++) {              /* the rays that reach it: their light down each column */
            const uint16_t *d = DP + i * 4u;
            int32_t xi = (int32_t)(d[0] & 255u) - 1, fr = d[0] >> 8, hq = (int16_t)d[1], h = d[2] & 0x3FFF;
            int32_t top = (hq * 4 - h) >> 6, bot = (hq >> 4) + 3, hue = AU_CURT[d[2] >> 14].hue, inv, k0, k1, yi;
            if (top < (int32_t)y0) top = (int32_t)y0;
            if (bot >= (int32_t)ye) bot = (int32_t)ye - 1;
            if (top > bot || !h) continue;
            inv = 65536 * 64 / h;               /* (1 / its height, Q16) */
            k0 = d[3] * (256 - fr) >> 9, k1 = d[3] * fr >> 9;   /* (half its light, shared by the two columns) */
            for (yi = top; yi <= bot; yi++) {
                int32_t df = hq - 8 - yi * 16, v = df * inv >> 4, pr, hv, a, b;   /* (v: 0 at the hem, 1 at the top) */
                uint16_t *ir = I + (uint32_t)(yi - (int32_t)y0) * AU_W, *hr = HV + (uint32_t)(yi - (int32_t)y0) * AU_W;
                if (v >= 0) pr = AU_PROF[(v * 200 >> 16) > 200 ? 200 : v * 200 >> 16];
                else if ((pr = 1843 + df * 41) <= 0) continue;   /* (under the hem: a skirt of glow, 3 px) */
                hv = clamp((v >> 4) + hue, 0, 4096);
                a = k0 * pr >> 14, b = k1 * pr >> 14;
                if (xi >= 0) {
                    uint32_t q = ir[xi] + (uint32_t)a;
                    ir[xi] = (uint16_t)(q > 65535u ? 65535u : q);
                    if (yi < (int32_t)(y0 + AU_R)) q = hr[xi] + ((uint32_t)a * (uint32_t)hv >> 12), hr[xi] = (uint16_t)(q > 65535u ? 65535u : q);
                }
                if (xi + 1 < (int32_t)AU_W) {
                    uint32_t q = ir[xi + 1] + (uint32_t)b;
                    ir[xi + 1] = (uint16_t)(q > 65535u ? 65535u : q);
                    if (yi < (int32_t)(y0 + AU_R)) q = hr[xi + 1] + ((uint32_t)b * (uint32_t)hv >> 12), hr[xi + 1] = (uint16_t)(q > 65535u ? 65535u : q);
                }
            }
        }
        if (!y0) {                              /* (the blur: rows 0 .. 4 summed, the first 5 ahead) */
            for (x = 0; x < AU_W; x++) cs[x] = 0;
            for (y = 0; y < 5u; y++) au_hsum(I + y * AU_W, HR + y * AU_W, cs);
        }
        cv_oy = 0;
        cv_begin(AU_W, AU_R, 0);
        for (y = y0; y < y0 + AU_R; y++) {
            uint32_t yl = (y & 3u) << 2;
            uint16_t *o = cv_px + (y - y0) * AU_W;
            if (y >= 6u)                        /* (the blur's box down: a row out, a row in) */
                for (x = 0; x < AU_W; x++) cs[x] -= HR[((y - 6u) % 11u) * AU_W + x];
            if (y + 5u < AU_H) au_hsum(I + (y + 5u - y0) * AU_W, HR + ((y + 5u) % 11u) * AU_W, cs);
            for (x = 0; x < AU_W; x++) {        /* the night sky, in five dithered steps; its specks */
                uint32_t st = (y * 80u + (AU_BAY[yl | (x & 3u)] >> 8) * 239u) / 3824u;
                col[x] = AU_SKY[st > 5u ? 5u : st];
                lt[x][0] = lt[x][1] = lt[x][2] = 0;
            }
            while (sp < AU_NSPECK && AU_SPECK[sp].y < y) sp++;
            for (; sp < AU_NSPECK && AU_SPECK[sp].y == y; sp++) col[AU_SPECK[sp].x] = AU_SPECK[sp].c;
            for (i = 0; i < AU_NSTAR; i++) {    /* the stars: specks, stars with a glow, a few sparkles */
                const __typeof__(AU_STAR[0]) *s = &AU_STAR[i];
                int32_t sx = s->x >> 8, sy = s->y >> 8, dy = (int32_t)y - sy, d, nn;
                if (s->kind == 0u) {
                    int32_t a = 1434 + tw[i] / 2;
                    if (!dy && (uint32_t)sx < AU_W && (a >= 4096 || a > AU_BAY[yl | ((uint32_t)sx & 3u)])) col[sx] = s->col;
                } else if (s->kind == 1u) {
                    if (!dy && (uint32_t)sx < AU_W) col[sx] = s->col;
                    au_glow(lt, (int32_t)y, s->x + 128, s->y + 128, 3, AU_U[5], tw[i] / 4);
                } else {
                    nn = 1 + ((tw[i] * 2 + 2048) >> 12);
                    for (d = 1; d <= nn; d++) { /* (a cross, its tips paler; corners at 3) */
                        uint32_t cc = d * 5 > nn * 3 ? AU_U[4] : AU_S_SPK;
                        if (!dy) {
                            if ((uint32_t)(sx + d) < AU_W) col[sx + d] = cc;
                            if ((uint32_t)(sx - d) < AU_W) col[sx - d] = cc;
                        } else if ((dy == d || dy == -d) && (uint32_t)sx < AU_W) col[sx] = cc;
                    }
                    if (nn >= 3 && (dy == 1 || dy == -1)) {
                        if ((uint32_t)(sx + 1) < AU_W) col[sx + 1] = AU_S_SPK;
                        if ((uint32_t)(sx - 1) < AU_W) col[sx - 1] = AU_S_SPK;
                    }
                    if (!dy && (uint32_t)sx < AU_W) col[sx] = 0xFFFFFFu;
                    au_glow(lt, (int32_t)y, s->x, s->y, 4 + 2 * nn, AU_S_SPK, tw[i] * 1434 >> 12);
                }
            }
            if ((int32_t)y + AU_Y0 <= -12) {    /* the curtains: hue by height, brightness in steps; their light */
                const uint16_t *ir = I + (y - y0) * AU_W, *hr = HV + (y - y0) * AU_W;
                for (x = 0; x < AU_W; x++) {
                    int32_t raw = ir[x], bl = (int32_t)(cs[x] * 1083u >> 15), kl = bl > 15 ? (bl * 12 / 5 > 1638 ? 1638 : bl * 12 / 5) : 0;
                    uint32_t lc = AU_G[4];
                    if (raw >= 31) {
                        int32_t e = 6144 * raw / (1024 + raw * 3 / 2), hv = hr[x], th = e > 1843 ? AU_TH[yl | (x & 3u)] : 0, lv, band;
                        uint32_t c;
                        lv = e > 3523 + th ? 6 : e > 2949 + th ? 5 : e > 2294 + th ? 4 : e > 1638 + th ? 3 : e > 983 ? 2 : 1;
                        if (hv * 20 > raw * 7 && lv > 5) lv = 5;   /* (high up: never white) */
                        band = hv * 10 < raw * 3 ? 0 : hv * 2 < raw ? 1 : 2;
                        c = band == 0 ? AU_G[lv] : band == 1 ? AU_GM[lv] : AU_U[lv];
                        if (lv >= 3) {
                            int32_t a = clamp((e - 1229) * 22 / 10, 0, 4096);
                            if (lv < 5) { if (a > 16) col[x] = au_mix(col[x], c, a); }
                            else if (a >= 4096 || a > AU_BAY[yl | (x & 3u)]) col[x] = c;
                            lc = hv * 5 < raw * 2 ? AU_G[4] : AU_U[4];
                        } else lc = band == 0 ? AU_G[4] : band == 2 ? AU_U[4] : AU_GM[4];
                        kl += e * (lv >= 3 ? 1147 : 2949) >> 12;
                    }
                    if (kl > 16) au_light(lt[x], lc, kl);
                }
            }
            for (i = 0; i < nr; i++) {          /* the strands: up from the hem, fading into violet */
                int32_t j = ry[i].row - (int32_t)y, nn = ry[i].n, xx = ry[i].x, a;
                if ((uint32_t)xx >= AU_W) continue;
                if (!j) col[xx] = AU_G[6];
                else if (j >= 1 && j < nn && (a = ry[i].k * AU_POW13[(nn - j) * 64 / nn] >> 12) > 16)
                    col[xx] = au_mix(col[xx], j * 100 < nn * 35 ? AU_G[5] : j * 10 < nn * 6 ? AU_STRAND_M : AU_U[5], a);
            }
            for (x = 0; x < AU_W; x++) {        /* the colour, the light added */
                uint32_t r = (col[x] >> 16 & 255u) + lt[x][0], g = (col[x] >> 8 & 255u) + lt[x][1], b = (col[x] & 255u) + lt[x][2];
                o[x] = swap16(RGB(r > 255u ? 255u : r, g > 255u ? 255u : g, b > 255u ? 255u : b));
            }
        }
        cv_blit(0, y0);
    }
}
