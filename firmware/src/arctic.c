/* SPDX-License-Identifier: GPL-3.0-only */
/* Arctic Scream: an FM-1 firmware, built on Dinghy (zvenson). Step 26a2: four tracks (sources:
 * VA, FM, SAMPLE over uploaded samples, VOICE, WHEEL, PHYS, PHASE), effects under FX (TAPE over the whole mix,
 * GRAIN, DELAY, SPACE), the mixer under HOME.
 * GR!MM changes Copyright (C) 2026 GR!MM; Dinghy by zvenson; the platform by Felucca / SLOOP; the DSP
 * (dsp.c), the VA engine (analog.c), the FM engine (fm.c, around msfa: fm6_core.c, Apache-2.0), the GRAIN effect's grain
 * (grain.c) and the envelope (voices.c) are Felucca's, the reverb (hall.c) Felucca's HALL; the delay (tape.c), its wear
 * (wear.c), the TAPE effect (tapefx.c) and the SAMPLE source (sampler.c) are Arctic Scream's, the delay's design after X0X's
 * TAPE (see LICENSING.md).
 *
 * Dinghy: the smallest FM-1 firmware to build your own on. This is the file to change. Everything below it
 * (platform.c) is done: updates, the USB rescue, USB-MIDI, USB audio, keys, knobs, LEDs, the screen, settings.
 *
 *   tracks     T1..T4, each its source (see EDIT), its notes, ENV, LATCH, LEVEL, PAN, and three sends: DLY, REV,
 *              GRAIN; ALGORITHM selects one; 6 voices shared by all
 *   keys       play the selected track: LATCH OFF (as at first), a note while its key is held; LATCH ON, a key starts
 *              its note, the same key again stops it; up to 6 notes in all (a 7th drops the oldest, wherever it is:
 *              its voice fades out in ~10 ms); the selected track's notes light their keys and go out over USB-MIDI
 *   buttons    the control map: a tap opens the button's first page, again the next (round); the header says
 *              "BUTTON > PAGE" (and the track, FREEZE). Buttons with a hold function (SEL GLO HOME SAVE ARP SEQ FX)
 *              change page when let go. Pages not built yet show their knobs' names and NOT BUILT YET.
 *   EDIT       SOUND (KNOB 1..4: the source's four: VA: WAVE saw / square / supersaw, DETUNE, CUTOFF, RESONANCE;
 *              FM: PATCH, BRIGHT, DECAY, DETUNE; SAMPLE: SLOT, START, LENGTH, REVERSE; VOICE: VOWEL, SHIFT, BUZZ,
 *              BREATH; WHEEL: DRAWBARS, PERC, CLICK, DRIVE; PHYS: MODEL, STRUCTURE, DAMP, BOW; PHASE: WAVE, WAVE2,
 *              DCW, DETUNE) -> SOURCE (SOURCE: its notes go over, faded, each source's settings kept; LATCH: OFF /
 *              ON, ON -> OFF releases the track's notes); an FM track: SOUND -> FM ALGO (ALGO: the 32 algorithms,
 *              FEEDBACK, OP 1..6, FINE: the operator's) -> FM OP (that operator's RATIO 0.5 .. 31, LEVEL, ATTACK,
 *              DECAY) -> SOURCE: the track's own patch (fm.c), PATCH loading a built-in one into it (undoable)
 *   ENV        ENV: ATTACK (~1 ms .. ~10 s), DECAY (~10 ms .. ~10 s), SUSTAIN, RELEASE (~10 ms .. ~20 s), the track's
 *              (kept across sources; a source's own envelope runs inside it)
 *   LFO        LFO (the track's: RATE ~60 s a cycle .. ~20 Hz, free-running; DEPTH 0..100 %, 0 off; DESTINATION PITCH
 *              (+-1 octave), VOLUME, PAN, the source's four knobs by their names, REV SEND, GRAIN SEND: moved around the
 *              knob, the knob not; SHAPE SINE, TRIANGLE, SAW UP, SAW DOWN, SQUARE, RANDOM, DRIFT, (2.2) CHAOS) (lfo.c) -> DRONE
              (Arctic Scream p0larpatch, after Jangada's: BORGA 0..100 %, four slow random walks on the sound and each
              voice's detune and breath; STOARBMA 0..100 %, the tension; GOHCCAT OFF, 1..32 bars, its rise on the
              tempo; LATCH as SOURCE's; the sound's, saved with it) (drone.c)
 *   SEL        SCALE (ROOT C .. B, SCALE: OFF and 13 scales; the project's, for all tracks: the keys, MIDI in and what
 *              they record snap to its nearest note, GRID's NOTE steps through it) -> CHORD (the track's CHORD TYPE: SCALE
 *              (the scale's triad on the note: in key), MIN .. CLUSTER; VOICING: CLOSE, OPEN, SPREAD, +OCT, DROP); held:
 *              the track's chord mode on / off, as SEL is let go (no page change; a knob turned meanwhile: not): a key (a
 *              MIDI note, a note step) plays its chord (scale.c); a step recorded in chord mode keeps its chord (a chord
 *              step, in the accent); SEQ's pages, SEL held: the knobs lock the selected step's sound (the source's four;
 *              a mark in the grid), + OCT-: its locks cleared; SEL held + OCT+, any page: the track's LATCH
 *              on / off
 *   GLO        SONG (the chain: up to 16 steps, each a slot A..D and its REPEATS, or END; SECTION, PATTERN, REPEATS,
 *              MODE OFF / SONG / SONG LOOP; REC on it: song record, the slots switched to as they are played) (song.c);
 *              held + white keys 1..4: mute T1..T4, 5..8: solo them (on / off; lit), no page change
 *   HOME       HOME (the track's VOLUME (its LEVEL), CUTOFF and RESONANCE of its low-pass after the source and ENV
 *              (open: bypassed), FX: its three sends together 0 .. 200 %; the header: the track and its sound, a
 *              knob turned: what it changed a moment; the battery beside the tempo; the slabs: T1 .. T4, their
 *              LEVEL) ->
 *              MIXER 1 (the track's LEVEL, DLY SEND, REV SEND, GRAIN SEND) -> MIXER 2 (PAN);
 *              held: SYSTEM (COLOUR: ICE, AURORA, VIOLET, PLASMA, the accent everywhere, or MONO, black and white; MIDI CHANNEL: "1-4" (T1 .. T4 on
 *              channels 1..4) .. "13-16", ALL > SEL (any channel plays the selected track), for MIDI in and out; TUNE
 *              -50 .. +50 cents, every source; SCREEN OFF: NEVER, 1, 5, 15, 30 MIN untouched, the screen dark, all else
 *              running, the first touch only wakes it), HOME again: SYSTEM 2 (MIDI LEARN: LEARN, a knob turned on any
 *              page, then a CC: linked, 32 at most; CLEAR ALL + OCT+; OCT- cancels; SEQ MIDI OUT: the steps' and the
 *              arps' notes out on their tracks' channels too; SAMPLES: RESTORE + OCT+ writes the four factory
 *              samples over the slots, OCT- keeps them; none built in: CLEAR, the slots emptied), HOME again:
 *              SYSTEM 3 (LATCH: FROM SOUND, a sound loaded brings its own LATCH, as before; ALWAYS OFF, a
 *              sound loaded sets the track's LATCH OFF; at the load only: EDIT's LATCH, SEL + OCT+ as ever;
 *              Arctic Scream p0larpatch: USB LEVEL, -12 .. +24 dB in 6 dB steps, the computer's recording over USB,
 *              a limiter after it); the FM-1's settings, not the project's
 *   SAVE       SOUNDS (64 slots: a track's source, its four, ENV, LATCH (FM: its own patch); SLOT, CATEGORY, TYPE (the list by source),
 *              ACTION; playing: SAVE / CLEAR wait for the stop) -> PROJECTS (the slots A..D: the four tracks' sounds,
 *              sequences and the mixer; SLOT, ACTION LOAD / SAVE / ERASE / NEW); OCT+ does the ACTION, OCT- backs out;
 *              held + white keys 1..4 (from F3): recall A..D (playing: at the next bar), 5..8: save into A..D (used:
 *              again within 3 s to overwrite); the header shows the slots in use (store.c)
 *   autosave   the work (all of it: tracks, mixer, FX, tempo, sequences, slots) saves itself when stopped and untouched
 *              2.5 s, at most every 20 s, only if changed, never while playing; while a voice sounds (a release, a
 *              latched note: SAVES WHEN SILENT) it waits, at most 30 s at rest (1.4.1: a drone never falls silent,
 *              and a power-off lost the work); a slot saved or erased, a SOUNDS SAVE / CLEAR, at once (playing: at
 *              the stop), the flash's ~50 ms gap in the sound asked for; at power-on it comes back as left. (Arctic Scream
 *              rc11) A computer recording the USB audio: the hands at rest a minute first (a save stops the key scan,
 *              the LEDs and the stream for ~50 ms). A watchdog restart says WATCHDOG RESET at boot, a supply that
 *              sagged LOW VOLTAGE RESET (a fault: platform.c's red crash screen, its PC)
 *   ARP        ARP (the track's: MODE UP, DOWN, UP-DOWN, RANDOM, AS PLAYED, CHORD; RATE 1/1 .. 1/32, 1/4T .. 1/16T of
 *              the tempo; OCTAVES 1..4; GATE 10..100 %); held: the track's arp on / off (no page change): its keys and
 *              MIDI notes (their chords) arpeggiated, on the sequencer's clock while it plays (arp.c)
 *   SEQ        GRID (the track's 64 steps; KNOB: the selected step's NOTE (all down: OFF), CHANCE, RATCHET,
 *              LENGTH) -> PATTERN SETTINGS (STEPS 1..64, DIVISION 1/4 .. 1/32 and triplets, SWING, PLAY MODE); the
 *              sequencer: seq.c; held + white keys F3 .. F4: CLEAR, RANDOM, SHIFT LEFT, SHIFT RIGHT, COPY, PASTE, DOUBLE,
 *              MUTATE (the selected track's pattern; undoable; no page change; the eight keys lit); REC held
 *              ~1 s: the selected track's pattern cleared as CLEAR does, REC as before the press
 *   FX         TAPE -> GRAIN -> DELAY -> SPACE:
 *              TAPE:  WOW, SATURATION, TONE, HISS, over the whole mix (all 0: bypassed)
 *              GRAIN: SIZE (10 .. 390 ms), DENSITY (1 .. 98 a second), SCATTER, MIX (return); FX held + the lowest
 *                     white key (F3): FREEZE on or off
 *              DELAY: TIME (20 .. 2600 ms), FEEDBACK (0 .. 110 %), WEAR (darker, more wobbly repeats), MIX (return)
 *              SPACE: SIZE (the decay, 0.4 .. ~32 s, then INF), DAMP, MIX (return), PRE-DELAY (0 .. 250 ms)
 *              held ~0.3 s: PERFORM (let go: back where it was); held + G3 .. F4, while held: REV THROW, ECHO THROW,
 *              TAPE STOP, REVERSE, FILTER DOWN, FILTER UP, STUTTER (the tricks' keys glow, lit while on; perform.c)
 *   sound      each track -> LEVEL, PAN -> out; its GRAIN send -> GRAIN -> out and SPACE; its DLY send -> DELAY -> out and
 *              SPACE; its REV send -> SPACE -> out; then all of it through TAPE, the FX layer's tricks, then MASTER
 *   PLAY       start / stop all four tracks' sequences together
 *   REC        record on / off: stopped, step record (a key writes its note into the selected step, the cursor on);
 *              playing, live record (a key's note lands on the nearest step of the track); REC off: the keys play
 *   SELECT     SEQ's pages: the cursor (the selected step); SEQ held: the track's STEPS (no page change); HOME: the
 *              tempo, 20 .. 300 BPM
 *   PRESETS    SEQ's pages: the tempo (as HOME's SELECT); elsewhere the sounds of the track's category (the 40 factory
 *              sounds first, by name, then the saved ones; past the end the next category), loaded into the track as
 *              it turns
 *   knobs      accelerated: a slow turn a step a detent, a fast one bigger steps (a fast sweep: ~one turn)
 *   OCT- OCT+  the octave (kept in flash; SAVE's pages: back, confirm; MIDI LEARN: cancel, CLEAR ALL); EDIT held: undo, redo (one level: a
 *              recording, a step's edit or clear, STEPS, ERASE, NEW, a sound loaded, SOURCE); both held: CPU PEAK to 0
 *   MASTER     the volume (platform.c)
 *   USB-MIDI   note-on / note-off on a track's channel (SYSTEM's MIDI CHANNEL; ALL > SEL: the selected track), as its
 *              keys (LATCH ON: a note-on toggles); a CC: MIDI LEARN's link; out: the keys' notes, SEQ MIDI OUT's
 *   screen     ui.c, after the concept designs (docs/ui-concept): the boot screen (3 s: the eye opens, the drips run),
 *              HOME's picture moving with the music (the candles, the stars, the eye), then on every page the header
 *              (the button, the page and the track, the page's number or FREEZE), the page's picture and four slabs,
 *              one a knob; SYSTEM 2's last row: CPU NOW, app_audio()'s average over the last ~0.5 s, and PEAK, its
 *              longest block since the reset (the first 2 s after boot left out), as shares of its 5.8 ms; OCT- and
 *              OCT+ show the octave in the header a moment
 *   samples    come in over USB (tools/fm1_sample_upload.py, samples.c), only while nothing sounds
 *   editor     an editor reads and writes the sounds, slots A..D and settings over USB SysEx (editor.c,
 *              docs/EDITOR_PROTOCOL.md), writing only while stopped and silent
 *
 * Rules of the road (the chip has no FPU and no libgcc): integers only, no float, no 64-bit division.
 * tests/host.c runs this file on a computer (the screen as a PNG, the sound as a WAV), web/fm1_web.c in a browser.
 * What platform.c offers: docs/API.md. The chip's rules: docs/RULES.md. */
#define APP_NAME "ARCTIC SCREAM p0larpatch"     /* the app, the rescue and the crash screen say this */
static void app_idle(void);
#define LCD_IDLE app_idle                       /* (2.0) lcd.c: while the screen's DMA runs, MIDI in (after Dinghy) */
#include <stdint.h>
static void mr_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px);
static void mr_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c);
#define LCD_MIRROR 1                            /* (2.1.5) SCREEN MIRROR (mirror.c): what lcd.c paints, to it too */
#define LCD_MIRROR_BLIT mr_blit
#define LCD_MIRROR_FILL mr_fill
#define SXQ 256u                                /* (2.1.5) usb.c's SysEx queue: the mirror's rows go out quickly */
#include "platform.c"
#define ANN_NAME "Arctic Scream " APP_VER       /* (1.5) the screen reader (reader.c): its HELLO answer, */
#define ANN_MAX 160u                            /* its longest SAY (platform.c's SysEx queue, 64 packets, holds it) */
#include "ann_words.h"                          /* (tools/gen_words.py from firmware/words.tsv: the words file's link) */
#include "announce.c"                           /* (fm1-base's, MPL-2.0: fm1-reader's tools/sync_announce.sh) */
#define PO_NAME "Arctic Scream " APP_VER        /* (1.5.2) PANEL OUT: the panel, for an app (docs/PANEL_OUT.md) */
#include "panel_out.c"
#if !defined ARCTIC_WEB && !defined DINGHY_HOST && !defined FM1_PLATFORM_FILE
#define MR_PUMP_MS 150u                         /* (2.2.1) the mirror's rows wait for USB room, 150 ms a pass at most,
                                                 * MIDI in meanwhile (app_idle), rather than dropped and repaired: a busy
                                                 * screen no longer flashes and lags on FM-1 Live (the FM-1's clock
                                                 * runs on in its interrupt; a host's would not) */
#define MR_NOW() fm1_ms
#define MR_IDLE() app_idle()
#endif
#define MR_REMOTE 1                             /* (2.2.1) Big Knobs, the remote panel, Key Lights (mirror.c) */
static void mr_lights(uint32_t *lb, uint32_t *lk, uint32_t *gb, uint32_t *gk);
#include "mirror.c"                             /* (2.1.5) SCREEN MIRROR: the screen big in an app (the Big Screen protocol) */
static uint32_t led_l[4];                       /* (2.2.1) the lights as set: lit buttons, keys; glowing buttons, keys */
static void led_bit(uint32_t *a, uint32_t id, int on)
{
    uint32_t *w = id < 14u ? &a[0] : &a[1], b = 1u << (id < 14u ? id : id - 14u);
    if (id < 41u) *w = on ? *w | b : *w & ~b;
}
static void led_set(uint32_t id, int on) { fm1_led_key(id, on), led_bit(led_l, id, on); }
static void led_glow(uint32_t id, int on) { fm1_led_glow(id, on), led_bit(led_l + 2, id, on); }
static void mr_lights(uint32_t *lb, uint32_t *lk, uint32_t *gb, uint32_t *gk)   /* (Key Lights: glowing, not lit) */
{
    *lb = led_l[0], *lk = led_l[1], *gb = led_l[2] & ~led_l[0], *gk = led_l[3] & ~led_l[1];
}
#ifdef FM1_LIVE_IN
/* (Arctic Scream VIBE) sound in, on a host that has it (VIBE FM; never on the FM-1): the platform hands over this
 * render's input, n frames, mono, Q15 at the engine's 44.1 kHz (live_take: through whatever the platform does to it
 * first), and says where it goes: live_ex, the tracks (bit t) whose Holvut strings hear it in place of their sample
 * (EXCITE the amount); live_g, its levels into the mix and the DLY, REV and GRAIN buses (Q15, live_mix) */
static const int16_t *li_cur;                   /* audio: this render's input (0: none) */
static uint32_t li_n;
#endif
#include "dsp.c"
#include "wear.c"
#include "samples.c"
/* (2.2) the second core (hal/fm1_cpu1.h, felucca-bsp's): SPACE, the reverb, runs there, a block behind: as a block
 * begins, the second core renders the last block's REV bus into rv_c1 while this one renders the voices, the mix,
 * GRAIN and DELAY; at SPACE's place this one waits for it and adds it in. 5.8 ms more on the reverb, never heard; no
 * job outstanding outside the audio interrupt (the main loop's flash writes never meet one). A failure: it is held,
 * and SPACE runs here as before (c1_ok 0). Off the FM-1: here, at once */
#if !defined DINGHY_HOST && !defined ARCTIC_WEB && !defined FM1_PLATFORM_FILE
#define C1_ON() fm1_cpu1_on
#define C1_GAVE() fm1_cpu1_gave_up            /* (why it is off: FM1_CPU1_*) */
#define C1_RUN(f, a) fm1_cpu1_run(f, a)
#define C1_WAIT() fm1_cpu1_wait()
#else                                           /* (host: tests/host.c's c1_sim, ARCTIC_CPU2=1; the browser, VIBE: none) */
#ifndef DINGHY_HOST
static const uint32_t c1_sim = 0;
#endif
static void (*c1_fn)(uint32_t);
static uint32_t c1_arg;
#define C1_ON() c1_sim
#define C1_GAVE() 0u
static int C1_RUN(void (*f)(uint32_t), uint32_t a) { c1_fn = f, c1_arg = a; return 1; }
static uint32_t vc_core;                        /* (1 while the second core's job runs: voices.c VC_CORE) */
static int C1_WAIT(void) { if (c1_fn) vc_core = 1, c1_fn(c1_arg), c1_fn = 0, vc_core = 0; return 0; }
#endif
#include "voices.c"
#include "touch.c"                              /* (2.1.4) TOUCH: velocity and pressure from the keys */
#include "grain.c"
#ifdef DINGHY_HOST
static uint32_t lv_rvk, lv_dlk, lv_pre;         /* (host: tests/level_test.py: SPACE's lines, DELAY's line past their soft
                                                 * knee; SPACE's pre-delay clipped, in samples) */
#define LV_COUNT(c, x, k) ((c) += (x) > (k) || (x) < -(k))
#else
#define LV_COUNT(c, x, k) ((void)0)
#endif
#include "hall.c"
#include "tape.c"
#include "tapefx.c"
#include "scale.c"
#include "drone.c"                              /* (Arctic Scream p0larpatch: DRONE, the sound living on its own) */
#include "chaos.c"                              /* (Arctic Scream p0larpatch: HOME's WARP and MORPH) */
#include "lfo.c"

/* ---- the sound (runs in the audio ISR: keep it short, no flash, no screen): the voices, the mix, the effects, timed.
 * The time is the block's wall time in fm1_ticks: on the FM-1 the 10 kHz timer ISR (key scan, USB audio) outranks the
 * audio ISR and lands inside it, ~58 times a block, so NOW never reads 0 there */
#define BUDGET_TICKS 139320u                    /* 256 frames at 44.1 kHz: 5805 us, in fm1_ticks (24 a us) */
#define NOW_BLOCKS 86u                          /* NOW: the average over 86 blocks, ~0.5 s */
#define PEAK_AFTER_MS 2000u                     /* PEAK leaves out the first 2 s (boot: cold caches, USB coming up) */
static volatile uint32_t cpu_now, cpu_peak;     /* audio: ticks a block, the last ~0.5 s's average; the longest since the reset */
static uint32_t ck_e, ck_j;                     /* audio: this block's time (rt_now), its control block (clock.c) */
static volatile uint32_t cpu_reset;             /* main loop: + 1 sets PEAK back to 0 */
enum { CS_VOICES, CS_MIX, CS_GRAIN, CS_DELAY, CS_SPACE, CS_TAPE, CS_PERFORM, CS_MASTER, CS_DRIVE, CS_SCAN, CS_N };
static volatile uint32_t cpu_stage[CS_N];       /* audio: NOW split (the editor's 24 CPU): each stage's ticks
                                                 * a block over NOW's blocks, the key scan's (SCAN: the timer ISR inside
                                                 * the audio ISR) taken out of them and counted on its own */
static uint32_t cpu_over;                       /* audio: blocks in a row over the budget (the overload guard) */
static int32_t tbuf[NT][VB], dbus[VB], rbus[VB], gbus[VB];   /* the tracks (mono); the DLY, REV and GRAIN buses */
#include "tide.c"                               /* (2.1.4) TIDE: the whole sound ebbing now and then; GUARD */
#include "drift.c"                              /* (2.1.8) DRIFT: the mix moving by itself (MIXER 3) */
#include "master.c"                             /* MASTER (a filter on the whole sound), DRIVE (and a limiter) */
static volatile uint32_t trk_mute, trk_solo;    /* main loop: GLO held + white keys 1..4, 5..8 (bit t: track t) */
enum { PF_REV, PF_ECHO, PF_TAPE, PF_BACK, PF_FDOWN, PF_FUP, PF_STUT, PF_SWELL, NPF };   /* the FX layer's tricks: G3 ..
                                                 * F4; (2.2) SWELL the ninth white key */
/* (2.2, after HADAL-1's swell, Polystellarflow's: written anew) SWELL: held (FX + the ninth white key, or the mod wheel,
 * CC 1, by hand), the whole sound rises over ~4 s: the tracks a little louder, more into SPACE, their filters opening;
 * let go, it falls back over ~1.5 s. The audio ISR's sw_e follows */
static int32_t sw_e;                            /* audio: the swell now (Q15) */
static volatile int32_t sw_cc;                  /* main loop: the mod wheel (0 .. 127) */
static volatile uint32_t pf_held;               /* main loop: bit PF_: its key held (FX held + it; perform.c) */
static void perform_render(int32_t *out, uint32_t n);
static volatile uint32_t trk_quiet;             /* audio: the tracks silent (muted, or another soloed: mute_watch) */
static volatile uint32_t mod_pk[NT];            /* audio: (1.5.2) each track's peak, for MOD OUT (mod_out) */
static volatile uint32_t vis_pk[NT], vis_lr[2]; /* audio: each track's peak (before LEVEL), the output's left and right,
                                                 * the highest since the main loop last took them (HOME's moving
                                                 * picture, ui.c; every 16th frame looked at) */
#ifdef APP_DRAW_APART
static volatile uint32_t vis_lv[NT];            /* (APP_DRAW_APART) audio: each track's peak, falling slowly (~0.2 s): what
                                                 * a port draws from its other flow reads it, never takes it */
#endif
/* HOME's waves (ui.c): each track's sound as it plays (after its filter, before LEVEL), SC_N points a point every sc_dec
 * frames from a rising zero (so a steady wave stands still; none in SC_WAIT frames: from where it is). The main loop
 * sets sc_dec from the track's lowest note (about two cycles across) and SC_WANT; the audio fills it and says SC_READY */
#define SC_N 104u
#define SC_WAIT 4096u
enum { SC_WANT, SC_ARMED, SC_FILL, SC_READY };
static volatile int16_t sc_buf[NT][SC_N];
static volatile uint32_t sc_dec[NT] = {4, 4, 4, 4}, sc_st[NT];
static uint32_t sc_i[NT], sc_k[NT];
static int32_t sc_prev[NT];
static void sc_take(uint32_t t, const int32_t *x, uint32_t n)
{
    uint32_t i, st = sc_st[t], d = sc_dec[t] ? sc_dec[t] : 1u;
    if (st == SC_READY) return;
    if (st == SC_WANT) st = SC_ARMED, sc_k[t] = 0;
    for (i = 0; i < n; i++) {
        int32_t s = x[i];
        if (st == SC_ARMED) {
            int go = (sc_prev[t] < 0 && s >= 0) || ++sc_k[t] > SC_WAIT;
            sc_prev[t] = s;
            if (!go) continue;
            st = SC_FILL, sc_i[t] = sc_k[t] = 0;
        }
        if (sc_k[t]++ % d) continue;
        sc_buf[t][sc_i[t]] = (int16_t)clamp(s >> 2, -32767, 32767);
        if (++sc_i[t] == SC_N) {
            st = SC_READY;
            break;
        }
    }
    sc_st[t] = st;
}

/* (2.2) GUOVSAGIS's scope (nordlys.c): while it shows, each track's sound (as HOME's wave: after its filter, before
 * LEVEL; a track not heard, or at LEVEL 0: silence) into a ring, every other frame (22.05 kHz): Ruido's history */
#define NL_RN 1024u                             /* (a power of 2: 46 ms) */
static int16_t nl_ring[NT][NL_RN] __attribute__((section(".pool")));
static volatile uint32_t nl_rw, nl_live;        /* (the write count; blocks it still runs, the main loop renews it) */
static uint32_t nl_got;
static void nl_take(uint32_t t, const int32_t *x, uint32_t n)
{
    uint32_t i, w = nl_rw;
    if (!nl_live) return;
    for (i = 0; i + 1u < n; i += 2u, w++) nl_ring[t][w & (NL_RN - 1u)] = (int16_t)clamp((x[i] + x[i + 1u]) >> 3, -32767, 32767);
    nl_got |= 1u << t;
}
static void nl_block(uint32_t n)                /* (after the tracks: the silent ones' silence; on) */
{
    uint32_t t, i, w = nl_rw;
    if (!nl_live) return;
    for (t = 0; t < NT; t++)
        if (!(nl_got >> t & 1u))
            for (i = 0; i < n / 2u; i++) nl_ring[t][(w + i) & (NL_RN - 1u)] = 0;
    nl_got = 0, nl_rw = w + n / 2u, nl_live--;
}

/* a x b >> 15 for a track's sum (its voices, a chord: past 16 bits, up to ~2^20), b Q15: exact, no 32-bit overflow
 * (mulq15's a * b wraps there: a crackle) */
static inline int32_t mulq15w(int32_t a, int32_t b)
{
    return (a >> 15) * b + (int32_t)(((uint32_t)a & 0x7FFFu) * (uint32_t)b >> 15);
}
static int32_t mix_gs[NT];                      /* audio: (2.2) each track's side gain (SPREAD), the last block's */
static int32_t mix_g[NT][5];                    /* audio: each track's gains (L, R, DLY, REV, GRAIN) as the last block
                                                 * ended: this block's ramps start there */
static void mix_add(int32_t *o, uint32_t st, const int32_t *x, int32_t g0, int32_t g1, uint32_t n)   /* o[i st] +=
                                                 * x[i] times the gain, from g0 to g1 over the block (no zipper) */
{
    uint32_t i;
    int32_t g, dg;
    if (g0 == g1) {
        if (g1)
            for (i = 0; i < n; i++) o[i * st] += mulq15w(x[i], g1);
        return;
    }
    g = g0 << 8, dg = ((g1 - g0) << 8) / (int32_t)n;   /* (8 bits more: small steps) */
    for (i = 0; i < n; i++) {
        g += dg;
        o[i * st] += mulq15w(x[i], g >> 8);
    }
}
/* the track filter (TRACK: CUTOFF, RESONANCE; the LFO's TRK CUTOFF): a low-pass after the track's voices and ENV, before
 * LEVEL, PAN and the sends. dsp.c's SVF (as VA's) at a quarter of the track's scale (a chord's sum: up to ~2^20), the
 * cutoff gliding to where it is turned (~6 ms) with its coefficients every CTL frames, RESONANCE up to a Q of ~2.5, a
 * soft knee after it: no zipper, nothing running away. Open (CUTOFF at the top, the LFO not moving it): bypassed.
 * MIXER 2's TYPE: LP (as V1.0, the same code), HP (open, bypassed: CUTOFF at the bottom), BP (never open), the
 * same SVF's outputs (dsp.c tsvf_any); POS: PRE (as V1.0: the sends hear it filtered) or POST (mix_tracks: the sends
 * hear the track before it, only its dry sound filtered) */
enum { PC_CARD, PC_SKY, PC_OFF, NPC };          /* (2.1) SYSTEM 3's PICTURE: a sound's picture on HOME a moment while
                                                 * PRESETS turns, or always as HOME's sky, or never (pictures.c) */
static volatile int32_t pc_mode;                /* .. the project's (store.c's EXT: 2.0's, CARD) */
static const char *const PC_NAME[NPC] = {"CARD", "SKY", "OFF"};
#define JK_NLEN 10                              /* (2.0, jiehkki.c: JIEHKKI's LENGTHs; its knobs (store.c saves them); */
static volatile int32_t jk_len, jk_drift, jk_ruo, jk_go;
#define JK_ALWAYS 2                             /* (.. 2.2: START's ALWAYS, saved; a project loaded says it;) */
static void jk_always(uint32_t on);
#define YR_NS 8                                 /* (2.2, year.c: JAHKI's seasons; YEAR's lengths; its knobs, store.c */
#define YR_NLEN 7                               /* saves them and where the year is: 1 HOUR, DALVI, 0 %, OFF;) */
static volatile int32_t yr_len = 3, yr_season, yr_depth, yr_sky;
static void yr_at(uint32_t pos8);
static uint32_t yr_pos8(void);
static void yr_keep(void);
static int yr_on(void);                         /* (2.2) JAHKI in use: DEPTH up or SKY on (year.c) */
#define RU_NSMP 6                               /* (.. the RUOHCAT page's SAMPLE: OFF, SLOT 1 .. 4, ALL; its knobs;) */
static volatile int32_t ru_smp, ru_share, ru_vary;
static volatile int32_t jk_cut[NT];             /* .. a track filter's move, << 8; */
static int32_t jk_trk(uint32_t t);              /* .. a track's gain, ramped; */
static void jk_out(int32_t *out, uint32_t n);   /* .. the output's; */
static void ru_render(int32_t *out, int32_t *rev, uint32_t n);   /* .. RUOHCAT's sounds) */
/* (2.2.1) HOME's DISTANCE, after FM1 Dark's (cindulasai, GPL-3.0: the idea, written anew): a track pushed back into the
 * room, one knob. Its dry sound down (to 45 % at the top), more of it into SPACE (+ 64 at the top) and DELAY (+ 32), and
 * its track filter darker (LP: up to 24 steps down; HP: thinner, half that up), as sound far off loses its top: the sends
 * and the filter on d squared, so the first half of the knob is subtle. At 0 nothing changes */
static int32_t dist_sq(uint32_t t) { int32_t d = clamp(trk[t].dist, 0, 127); return d * d; }   /* 0 .. 16129 */
static int32_t dist_cut(uint32_t t)
{
    int32_t c = dist_sq(t) * (24 << 8) / 16129;
    uint32_t ty = (uint32_t)clamp(trk[t].ftype, 0, NFTYPE - 1);
    return ty == FT_LP ? -c : ty == FT_HP ? c / 2 : 0;
}
static int32_t tf_cs[NT] = {127 << 8, 127 << 8, 127 << 8, 127 << 8}, tf_ic[NT][2];   /* audio: the cutoff now (<< 8),
                                                 * the states */
static uint8_t tf_on[NT];
static int32_t tf_tgt(uint32_t t)               /* the track filter's cutoff to glide to (<< 8): CUTOFF, its LFO, DRONE's
                                                 * (drone.c), WARP's (chaos.c), JIEHKKI's (jiehkki.c) */
{
    return clamp((lfo_move(t, LD_CUT, clamp(trk[t].cut, 0, 127), 127) << 8) + dr_cut[t] + ch_cut[t] + jk_cut[t] + df_cut_of(t) + dist_cut(t) + (sw_e * 3 >> 4),
                 0, 127 << 8);                  /* (2.2: SWELL, up to 24 steps open) */
}
static int32_t tf_px[NT];                       /* audio: POS's share of the sends taken before the filter, 0 (PRE) ..
                                                 * TF_PX1 (POST): a switch crosses over in 8 blocks (~46 ms), no click */
#define TF_PX1 256
static int tf_open(uint32_t t)                   /* the track filter bypassed now (its cutoff where its TYPE opens) */
{
    int32_t tgt = tf_tgt(t), cs = tf_cs[t];
    uint32_t ty = (uint32_t)clamp(trk[t].ftype, 0, NFTYPE - 1);
    return ty == FT_LP ? tgt >= 127 << 8 && cs >= (127 << 8) - 64 : ty == FT_HP && tgt <= 0 && cs <= 64;
}
static int32_t tf_is[NT][2];                    /* audio: (2.2) the side signal's filter state (SPREAD: sbuf) */
static int32_t tf_pass(int32_t *x, uint32_t n, int32_t cs, int32_t tgt, int32_t r, uint32_t ty, int32_t *ic)   /* the
                                                 * filter over x from cutoff cs on; returns where cs is */
{
    int32_t ic1 = ic[0], ic2 = ic[1];
    uint32_t i, j;
    tsvf_t c;
    if (ty == FT_LP) {
        for (i = 0; i < n; i += CTL) {
            cs += (tgt - cs) >> 3;
            tsvf_coef(&c, cs, r);
            for (j = i; j < i + CTL && j < n; j++) x[j] = soft_knee(tsvf_lp(&c, x[j] >> 2, &ic1, &ic2), 100000) << 2;
        }
    } else {                                    /* (HP, BP) */
        int32_t k = 8192 - r * 7600 / 127;      /* (tsvf_coef's damping) */
        for (i = 0; i < n; i += CTL) {
            cs += (tgt - cs) >> 3;
            tsvf_coef_k(&c, cs, k);
            for (j = i; j < i + CTL && j < n; j++)
                x[j] = soft_knee(tsvf_any(&c, k, ty, x[j] >> 2, &ic1, &ic2), 100000) << 2;
        }
    }
    ic[0] = ic1, ic[1] = ic2;
    return cs;
}
static void trk_filter(uint32_t t, int32_t *x, uint32_t n)   /* (2.2: and the track's side signal, SPREAD's, the same) */
{
    int32_t tgt = tf_tgt(t), cs = tf_cs[t];
    int32_t r = clamp(trk[t].res + dr_res[t] + ch_res[t], 0, 127) * 7 / 8;   /* (DRONE's on both: drone.c; WARP's) */
    uint32_t ty = (uint32_t)clamp(trk[t].ftype, 0, NFTYPE - 1);
    if (tf_open(t)) {                           /* (open: as it is) */
        tf_cs[t] = ty == FT_LP ? 127 << 8 : 0, tf_on[t] = 0;
        return;
    }
    if (!tf_on[t]) tf_on[t] = 1, tf_ic[t][0] = 0, tf_ic[t][1] = ty == FT_LP ? x[0] >> 2 : 0, tf_is[t][0] = tf_is[t][1] = 0;   /* (from
                                                 * bypassed: no step) */
    if (sb_used >> t & 1u) tf_pass(sbuf[t], n, cs, tgt, r, ty, tf_is[t]);
    else tf_is[t][0] = tf_is[t][1] = 0;
    tf_cs[t] = tf_pass(x, n, cs, tgt, r, ty, tf_ic[t]);
}
static void trk_peak(uint32_t t, const int32_t *x, uint32_t n)   /* its peak, roughly: HOME's candle */
{
    uint32_t pk = 0, a, k;
    for (k = 0; k < n; k += 16u)
        if ((a = (uint32_t)(x[k] < 0 ? -x[k] : x[k])) > pk) pk = a;
    if (pk > vis_pk[t]) vis_pk[t] = pk;
    if (pk > mod_pk[t]) mod_pk[t] = pk;
#ifdef APP_DRAW_APART
    vis_lv[t] = pk > vis_lv[t] ? pk : vis_lv[t] - (vis_lv[t] >> 5);
#endif         /* (1.5.2: MOD OUT's, taken by its own clock) */
}
static int32_t fx_send(uint32_t t, int32_t s)   /* a send (0..127) times FX (0..200 %): x 258 its Q15 gain, to ~2x */
{
    return s * 258 * clamp(trk[t].fx, 0, 200) / 100;
}
#ifndef HOST_TAP                                /* (tests/host.c: each track to a file, ARCTIC_TAPS) */
#define HOST_TAP(t, x, n, g) ((void)0)
#endif
static void mix_tracks(int32_t *out, uint32_t used, uint32_t n)   /* the sounding tracks into out and the buses (LEVEL,
                                                 * PAN and the sends as the LFO moves them, lfo.c; the sends times
                                                 * TRACK's FX) */
{
    uint32_t t, k;
    df_seen |= used & ~trk_quiet;               /* (2.1.8: DRIFT's: the tracks heard) */
    for (t = 0; t < NT; t++) {
        int32_t *x = tbuf[t];
        int32_t jg = jk_trk(t), dg = df_trk(t);   /* (2.0: JIEHKKI's presence, jiehkki.c; 2.1.8: DRIFT's, drift.c) */
        if (dg < 32767) jg = mulq15(jg, dg);    /* (DRIFT off: as before, exactly) */
        int32_t lv = (trk_quiet >> t & 1u) ? 0 : mulq15(lfo_move(t, LD_VOLUME, clamp(trk[t].level, 0, 127), 127) * 258, jg);   /* (a
                                                 * silent track: all its gains down, ramped) */
        if (sw_e) lv = clamp(lv + mulq15(lv, sw_e) / 3, 0, 32767);   /* (2.2: SWELL, up to +2.5 dB) */
        int32_t pan = clamp(lfo_move(t, LD_PAN, clamp(trk[t].pan, 0, 127), 127) + df_pan[t], 0, 127), g[5];   /* (2.1.8: DRIFT's walk) */
        g[0] = mulq15(lv, pan <= 64 ? 32767 : (127 - pan) * 520);   /* PAN: the far side down, the near one full */
        g[1] = mulq15(lv, pan >= 64 ? 32767 : pan * 512);
        if (trk[t].spread > 0) {                /* (2.2: SPREAD: the middle down as the side comes up, so a voice at a
                                                 * side is no louder than one in the middle was: x 1 - 0.42 SPREAD) */
            int32_t m = 32767 - clamp(trk[t].spread, 0, 100) * 138;
            g[0] = mulq15(g[0], m), g[1] = mulq15(g[1], m);
        }
        if (trk[t].dist > 0) {                  /* (2.2.1: DISTANCE: the dry down, to 45 % at the top) */
            int32_t m = 32767 - clamp(trk[t].dist, 0, 127) * 142;
            g[0] = mulq15(g[0], m), g[1] = mulq15(g[1], m);
        }
        g[2] = mulq15(lv, pf_held >> PF_ECHO & 1u ? 127 * 258 : fx_send(t, clamp(trk[t].dly + dist_sq(t) * 32 / 16129, 0, 127)));   /* the sends:
                                                 * after LEVEL (ECHO THROW, REV THROW held: full) */
        g[3] = mulq15(lv, pf_held >> PF_REV & 1u ? 127 * 258 : fx_send(t, lfo_move(t, LD_REV, clamp(trk[t].rev + dr_rev[t] + df_rev[t] + dist_sq(t) * 64 / 16129 + (sw_e >> 9), 0, 127), 127)));   /* (2.2: SWELL, up to + 64) */
        g[4] = mulq15(lv, fx_send(t, lfo_move(t, LD_GRAIN, clamp(trk[t].grn, 0, 127), 127)));
        int32_t px0 = tf_px[t], pw = trk[t].fpos ? TF_PX1 : 0;
        int32_t px1 = !(used >> t & 1u) ? pw : px0 < pw ? (px0 + 32 < pw ? px0 + 32 : pw) : (px0 - 32 > pw ? px0 - 32 : pw);
        tf_px[t] = px1;                         /* (POS; silent: at once) */
        if ((used >> t & 1u) && (px0 | px1) && !tf_open(t)) {   /* (POST, or crossing over: the sends' share
                                                 * before the filter, the rest after it) */
            int32_t *bus[3] = {dbus, rbus, gbus};
            if (px0 == TF_PX1 && px1 == TF_PX1) {
                for (k = 0; k < 3u; k++) mix_add(bus[k], 1u, x, mix_g[t][2u + k], g[2u + k], n);
                trk_filter(t, x, n);
            } else {
                for (k = 0; k < 3u; k++)
                    mix_add(bus[k], 1u, x, (mix_g[t][2u + k] * px0) >> 8, (g[2u + k] * px1) >> 8, n);
                trk_filter(t, x, n);
                for (k = 0; k < 3u; k++)
                    mix_add(bus[k], 1u, x, (mix_g[t][2u + k] * (TF_PX1 - px0)) >> 8, (g[2u + k] * (TF_PX1 - px1)) >> 8, n);
            }
            trk_peak(t, x, n), ch_level(t, x, n);   /* (and WARP's and MORPH's level, chaos.c) */
            sc_take(t, x, n);                   /* (HOME's wave) */
            if (lv) nl_take(t, x, n);           /* (2.2: GUOVSAGIS's) */
            HOST_TAP(t, x, n, g);
            mix_add(out, 2u, x, mix_g[t][0], g[0], n);
            mix_add(out + 1, 2u, x, mix_g[t][1], g[1], n);
        } else {
            if (used >> t & 1u) trk_filter(t, x, n);
            else tf_on[t] = 0;                  /* (silent: from bypassed when it sounds again) */
            if (used >> t & 1u) {
                trk_peak(t, x, n), ch_level(t, x, n);
                sc_take(t, x, n);               /* (HOME's wave) */
                if (lv) nl_take(t, x, n);       /* (2.2: GUOVSAGIS's) */
                HOST_TAP(t, x, n, g);
                mix_add(out, 2u, x, mix_g[t][0], g[0], n);
                mix_add(out + 1, 2u, x, mix_g[t][1], g[1], n);
                mix_add(dbus, 1u, x, mix_g[t][2], g[2], n);
                mix_add(rbus, 1u, x, mix_g[t][3], g[3], n);
                mix_add(gbus, 1u, x, mix_g[t][4], g[4], n);
            }
        }
        if (sb_used >> t & 1u) {                /* (2.2: SPREAD's side: L + it, R - it, at the track's level) */
            int32_t gs = lv * 19 / 32;          /* (a voice at one side: about as loud as in the middle, never louder) */
            uint32_t i;
            mix_add(out, 2u, sbuf[t], mix_gs[t], gs, n);
            for (i = 0; i < n; i++) sbuf[t][i] = -sbuf[t][i];   /* (R: minus it; mulq15w takes no negative gain) */
            mix_add(out + 1, 2u, sbuf[t], mix_gs[t], gs, n);
            mix_gs[t] = gs;
        } else mix_gs[t] = 0;
        for (k = 0; k < 5u; k++) mix_g[t][k] = g[k];
    }
    nl_block(n);
}

#ifdef FM1_LIVE_IN
static void live_mix(int32_t *out, uint32_t n)  /* audio: the input into the mix and the DLY, REV and GRAIN buses, at the
                                                 * platform's levels (live_g), each ramped over the block */
{
    static int32_t x[VB], gm[4];
    int32_t *bus[3] = {dbus, rbus, gbus};
    uint32_t i, k;
    if (!li_cur) {                              /* (no input: the levels back to 0, so it comes in ramped) */
        gm[0] = gm[1] = gm[2] = gm[3] = 0;
        return;
    }
    for (i = 0; i < n; i++) x[i] = li_cur[i];
    mix_add(out, 2u, x, gm[0], live_g[0], n);
    mix_add(out + 1, 2u, x, gm[0], live_g[0], n);
    for (k = 0; k < 3u; k++) mix_add(bus[k], 1u, x, gm[1u + k], live_g[1u + k], n);
    for (k = 0; k < 4u; k++) gm[k] = live_g[k];
}
#endif

/* the output: 6 dB of headroom after every effect (the mix at half: six loud voices, four tracks fit), MASTER
 * (2.0: the knob's turn to the power 1.5: half way ~9 dB under the top, 3/4 ~4 dB; V2's was the knob squared and
 * halved up to 3/4, half way 18 dB under; at the top, as ever, the level before V2), then a limiter: a
 * peak past OUT_LIM (just under full scale) at once, let go over ~90 ms: nothing reaches the clip.
 * (Arctic Scream p0larpatch) A computer recording over USB gets the mix as at MASTER's top, through a limiter of its
 * own: the knob sets the speaker and the headphones, not the recording (at a quarter it was ~30 dB down); SYSTEM 3's
 * USB LEVEL moves it -12 .. +24 dB (USB_G, Q12: 4092 at 0 dB, MASTER's top) */
#define USB_L0 2u                               /* USB LEVEL 0 dB (MASTER's top) */
#define USB_LMAX 6u
#define USB_KMAX 13u                            /* (2.2, after SHRUB's USB LEVEL, written anew) USB LEVEL's knob: 7 .. 13
                                                 * the same levels, SPK OFF: the speaker and the jack quiet while a
                                                 * computer takes the sound over USB (heard there, not twice) */
#define usb_lv(v) ((uint32_t)(v) > USB_LMAX ? (uint32_t)(v) - USB_LMAX - 1u : (uint32_t)(v))   /* (its level, 0 .. 6) */
static const int32_t USB_G[USB_LMAX + 1u] = {1027, 2051, 4092, 8165, 16291, 32505, 64856};
static volatile uint8_t usb_lvl = USB_L0;       /* set.usb, for the audio (sys_sync) */
static int32_t spk_g = 4096;                    /* (2.2) the speaker's and the jack's gain (Q12), ramped: SPK OFF */
/* (2.1.1) a flash step (an erase ~50 ms) stops the interrupts: the DMA plays its two halves over and over, a buzz in
 * a drone (a rating heard it: "the audio glitches periodically", the autosave 30 s after a touch). Before it the
 * sound fades out (~6 ms) and both halves are made silent; after it, in again (~45 ms): a short breath, no buzz.
 * hush_n: saves going on (they nest); hush_z: silent frames rendered since */
static volatile uint32_t hush_n, hush_z;
static int32_t hush_g = 4096;
/* (2.2.0, after GR!MM 3.0) the output's level after the whole chain (MASTER, the limiter), before the hush: when a sample
 * last reached -60 dBFS (OUTQ of the Q15 output); the saves wait for it quiet 1 s (save_gate) */
#define OUTQ 33
static volatile uint32_t out_loud_t = 0xFFFE0000u;   /* audio: fm1_ms then (at power-on: long ago) */
static volatile uint8_t spk_mode, help_on = 1;  /* (2.2) SYSTEM 4: SOUND (0 AUTO, 1 HEADPHONES, 2 SPEAKER); HELP (ui.c) */
/* (2.1.4) SOUND AUTO: the jack says (fm1_jack.h, after ZENITH-1's): the speaker's curve with nothing plugged in, the
 * whole range with headphones (and before the jack is read, and in the browser) */
#define SPK_ON() (spk_mode == 2u || (!spk_mode && fm1_jack == 0))
/* (2.2, after HADAL-1's SOUND MODE, Polystellarflow's: written anew) SOUND SPEAKER: the speaker and the jack (never the
 * USB) through a curve for the FM-1's little speaker: the lows it cannot play taken away (a one-pole high-pass, ~110
 * Hz: they only rattle it and eat the headroom), the low mids lifted a little (~200 .. 450 Hz, about +3 dB: a drone
 * still deep). Shifts only; faded in and out over ~50 ms */
static int32_t sm_hp[2], sm_x[2], sm_a[2], sm_b[2], sm_g;
static inline int32_t spk_eq(int32_t x, uint32_t c)
{
    int32_t s = sm_hp[c] + x - sm_x[c], y;
    sm_x[c] = x, sm_hp[c] = s - (s >> 6);       /* (high-pass: x (1 - 2^-6) a sample, ~110 Hz) */
    sm_a[c] += (x - sm_a[c]) >> 5, sm_b[c] += (x - sm_b[c]) >> 4;   /* (~220 Hz, ~450 Hz: the band between) */
    y = sm_hp[c] + ((sm_b[c] - sm_a[c]) >> 1);
    return x + (((y - x) * sm_g) >> 12);        /* (sm_g: 0 .. 4096, the curve's share) */
}
#define OUT_LIM 32440                           /* (-0.09 dBFS) */
static int32_t out_env;                         /* audio: the limiter's peak (its gain: OUT_LIM / it) */
static uint32_t isqrt32(uint32_t v)             /* floor(sqrt(v)) */
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    for (; b; b >>= 2)
        if (v >= r + b) v -= r + b, r = (r >> 1) + b; else r >>= 1;
    return r;
}
static int32_t out_gain(void)                   /* MASTER: Q12, the knob's turn^1.5 (fm1_master: its square) */
{
    uint32_t k = isqrt32((uint32_t)clamp(mr_master(fm1_master()), 0, 4092) << 12);   /* (the turn, Q12) */
    return (int32_t)(k * isqrt32(k << 12) >> 12);
}
static int32_t usb_env;                         /* audio: the USB recording's limiter peak */
/* (1.4) the side limiter: the FM-1's headphone amplifier, loaded by headphones, crackles when left and right swing far
 * apart at a high level (a wide reverb, PING-PONG), found and measured by ECHOFIELD (Philip Bos, MIT: docs/HARDWARE_TESTS
 * there; the approach, not its code). The side, (L - R) / 2, held under ~-17 dBFS (the peak at once, let go over ~90
 * ms), the middle untouched: a mono sound never changes, a wide one only near MASTER's top. Not the USB recording */
#define SIDE_LIM 4630
static int32_t side_env;                        /* audio: the side's peak */
static inline void side_lim(int32_t *l, int32_t *r, int32_t *env)
{
    int32_t m = (*l + *r) >> 1, sd = (*l - *r) >> 1, a = sd < 0 ? -sd : sd, e = *env;
    e = a > e - (e >> 12) ? a : e - (e >> 12);
    if (e > SIDE_LIM) {
        sd = (int32_t)(((int64_t)sd * (int32_t)(((uint32_t)SIDE_LIM << 15) / (uint32_t)e)) >> 15);
        *l = m + sd, *r = m - sd;
    }
    *env = e;
}
static inline void out_lim(int32_t *l, int32_t *r, int32_t *env)
{
    int32_t a = *l < 0 ? -*l : *l, b = *r < 0 ? -*r : *r, e = *env;
    a = a > b ? a : b;
    e = a > e - (e >> 12) ? a : e - (e >> 12);  /* (let go, never under this sample) */
    if (e > OUT_LIM) {
        int32_t k = (int32_t)(((uint32_t)OUT_LIM << 15) / (uint32_t)e);   /* (Q15) */
        *l = (int32_t)(((int64_t)*l * k) >> 15), *r = (int32_t)(((int64_t)*r * k) >> 15);
    }
    *env = e;
}
static int32_t out_g0 = -1;                     /* (2.1.6) the last block's MASTER gain: a new one glides in over a block */
static void out_stage(int32_t *out, uint32_t n)
{
    int32_t g1 = out_gain(), g = out_g0 < 0 ? g1 : out_g0, gq = g << 8, gd = n ? ((g1 - g) << 8) / (int32_t)n : 0, env = out_env, ue = usb_env, ug = USB_G[usb_lvl <= USB_KMAX ? usb_lv(usb_lvl) : USB_L0], u[64];
    int32_t se = side_env, sg = spk_g, st, hg = hush_g, ht = hush_n ? 0 : 4096;
    uint32_t i, rec = (uint32_t)usb_feeding(), spk = SPK_ON(), loud = 0;
    st = rec && usb_lvl > USB_LMAX && usb_lvl <= USB_KMAX ? 0 : 4096;   /* (2.2: SPK OFF while the computer takes it) */
    for (i = 0; i < n; i++) {
        int32_t x = clamp(out[2u * i], -500000, 500000), y = clamp(out[2u * i + 1u], -500000, 500000);
        int32_t l, r;
        gq += gd, g = gq >> 8;                  /* (the SMK-37's K1 turns MASTER in detents: no steps heard) */
        l = (x * g) >> 12, r = (y * g) >> 12;
        side_lim(&l, &r, &se);
        if (sm_g != (spk ? 4096 : 0)) sm_g += spk ? 2 : -2;   /* (2.2: SOUND SPEAKER, ~50 ms) */
        if (sm_g) l = spk_eq(l, 0), r = spk_eq(r, 1);
        out_lim(&l, &r, &env);
        if ((l < 0 ? -l : l) >= OUTQ || (r < 0 ? -r : r) >= OUTQ) loud = 1;   /* (2.2.0: before the hush: a muted output
                                                 * is not quiet) */
        if (hg != ht) hg = ht ? (hg + 2 > 4096 ? 4096 : hg + 2) : (hg - 16 < 0 ? 0 : hg - 16);   /* (a save: hushed) */
        if (hg < 4096) l = (l * hg) >> 12, r = (r * hg) >> 12;
        if (rec) {                              /* (the USB recording: MASTER at its top, USB LEVEL's gain) */
            int32_t ul = (int32_t)(((int64_t)x * ug) >> 12), ur = (int32_t)(((int64_t)y * ug) >> 12);
            if (hg < 4096) ul = (int32_t)(((int64_t)ul * hg) >> 12), ur = (int32_t)(((int64_t)ur * hg) >> 12);
            out_lim(&ul, &ur, &ue);
            u[2u * (i & 31u)] = ul, u[2u * (i & 31u) + 1u] = ur;
            if ((i & 31u) == 31u || i + 1u == n)
                usb_feed(u, (i & 31u) + 1u);
        }
        if (sg != st) sg += sg < st ? 4 : -4;   /* (~23 ms: no click) */
        if (sg < 4096) l = (l * sg) >> 12, r = (r * sg) >> 12;
        out[2u * i] = l, out[2u * i + 1u] = r;
    }
    spk_g = sg;
    hush_g = hg;
    hush_z = hg ? 0u : hush_z + n;
    if (loud) out_loud_t = fm1_ms;
    out_g0 = g1;
    out_env = env;
    usb_env = ue;
    side_env = se;
}

static void hd_say(const char *m);
static void hush(int on)                        /* (2.1.1) around a flash step: on, the sound faded out and both
                                                 * halves silent first (40 ms at most); off, it comes back */
{
    if (!on) { if (hush_n) hush_n--; return; }
    if (hush_n++) return;
    if (fm1_ms - out_loud_t >= 40u) return;    /* (2.2.0: silent: nothing to fade, no wait) */
    hd_say("SAVING");
#if !defined DINGHY_HOST && !defined ARCTIC_WEB && !defined FM1_PLATFORM_FILE   /* (the FM-1's: its interrupt renders meanwhile) */
    {
        uint32_t t0 = fm1_ms;
        hush_z = 0;
        while (hush_z < 2u * HALF_FRAMES + 64u && fm1_ms - t0 < 40u)
            fm1_wdt_feed();
    }
#endif
}

static int32_t rb_c1[VB], rv_c1[2u * VB];       /* the last block's REV bus; its reverb (the second core's) */
static uint32_t c1_n, c1_go;                    /* its frames (0: none yet); a job handed over this block */
static void c1_space(uint32_t n)                /* (the second core) */
{
    uint32_t i;
    for (i = 0; i < 2u * n; i++) rv_c1[i] = 0;
    hall_render(rb_c1, rv_c1, n);
}

static void app_audio(int32_t *out, uint32_t n)
{
    static uint32_t sum, cnt, reset_seen, cs_sum[CS_N];
    uint32_t t0 = fm1_ticks(), dt, used, i, tp = t0, s0 = isr_in_audio, sp = s0, t, s;
    ck_e = rt_now(), ck_j = 0;                  /* (the MIDI clock: this block's time, clock.c) */
#define CS_MARK(k) (t = fm1_ticks(), s = isr_in_audio, cs_sum[k] += t - tp - (s - sp), tp = t, sp = s)
    if (n > VB) n = VB;
#ifdef FM1_LIVE_IN
    li_cur = live_take(n), li_n = n;            /* (sound in: before the voices, Holvut's strings may hear it) */
#endif
    {                                           /* (2.2) SWELL: up ~4 s, down ~1.5 s */
        int32_t w = pf_held >> PF_SWELL & 1u ? 32767 : 0, c = clamp(sw_cc, 0, 127) * 258;
        w = c > w ? c : w;
        sw_e = w > sw_e ? (sw_e + 48 < w ? sw_e + 48 : w) : (sw_e - 128 > w ? sw_e - 128 : w);
    }
    used = voices_render(tbuf, n);              /* (2.2: a share of them on the second core) */
    CS_MARK(CS_VOICES);
    c1_go = C1_ON() && c1_n == n && C1_RUN(c1_space, n);   /* (2.2: the last block's SPACE on the second core, while
                                                 * this one mixes, GRAIN and DELAY) */
    for (i = 0; i < n; i++)
        dbus[i] = rbus[i] = gbus[i] = 0;
    mix_tracks(out, used, n);
    ru_render(out, rbus, n);                    /* (2.0) RUOHCAT: the ice around the drone (jiehkki.c) */
#ifdef FM1_LIVE_IN
    live_mix(out, n);                           /* (sound in: into the mix and the effects' buses) */
#endif
    CS_MARK(CS_MIX);
    master_filter(out, n, MP_PRE);              /* MASTER, PRE FX: the tracks' dry mix */
    CS_MARK(CS_MASTER);
    for (i = 0, hw_bloom_on = 0; i < NT; i++)   /* (1.4) HOWL's BLOOM: the dry mix kept, so what the effects add is known */
        if (trk[i].eng == ENG_HOWL && trk[i].hw_x[HX_BLOOM] > 0) hw_bloom_on = 1;
    if (hw_bloom_on && n <= HW_RN)
        for (i = 0; i < n; i++) hw_ret[i] = (out[2u * i] + out[2u * i + 1u]) >> 1;
    grain_render(gbus, out, rbus, n);           /* GRAIN: the GRAIN bus in; the cloud out, and into the REV bus */
    CS_MARK(CS_GRAIN);
    tape_render(dbus, out, rbus, n);            /* DELAY: the DLY bus in; the echoes out, and into the REV bus */
    CS_MARK(CS_DELAY);
    if (C1_ON() || c1_go) {                     /* (2.2) SPACE on the second core, a block behind */
        if (c1_go && C1_WAIT()) c1_space(c1_n);   /* (given up just now: done here, this once) */
        if (c1_n == n) for (i = 0; i < 2u * n; i++) out[i] += rv_c1[i];
        for (i = 0; i < n; i++) rb_c1[i] = rbus[i];
        c1_n = n;
    } else {
        if (c1_n) c1_n = 0;                     /* (gone: from now on here) */
        hall_render(rbus, out, n);              /* SPACE: the REV bus in, the reverb out */
    }
    CS_MARK(CS_SPACE);
    if (hw_bloom_on && n <= HW_RN)              /* (.. and now only what they added: the next render's BLOOM) */
        for (i = 0; i < n; i++) hw_ret[i] = ((out[2u * i] + out[2u * i + 1u]) >> 1) - hw_ret[i];
    master_filter(out, n, MP_POST);             /* MASTER, POST REVERB */
    CS_MARK(CS_MASTER);
    drive_render(out, n);                       /* DRIVE and its limiter, */
    CS_MARK(CS_DRIVE);
    tapefx_render(out, n);                      /* TAPE: all of it, */
    CS_MARK(CS_TAPE);
    perform_render(out, n);                     /* then the FX layer's tricks, the last stage before MASTER */
    CS_MARK(CS_PERFORM);
    master_filter(out, n, MP_END);              /* MASTER, END: the very last */
    CS_MARK(CS_MASTER);
    jk_out(out, n);                             /* (2.0) JIEHKKI: the piece's rise and fall (jiehkki.c) */
    td_block(out, n);                           /* (2.1.4) TIDE and GUARD (tide.c) */
    out_stage(out, n);                          /* the headroom, the MASTER knob, the limiter */
    CS_MARK(CS_MASTER);
#undef CS_MARK
    for (i = 0; i < 2u * n; i += 32u) {         /* (the output's peaks, left and right, roughly: HOME's eye) */
        uint32_t l = (uint32_t)(out[i] < 0 ? -out[i] : out[i]), r = (uint32_t)(out[i + 1u] < 0 ? -out[i + 1u] : out[i + 1u]);
        if (l > vis_lr[0]) vis_lr[0] = l;
        if (r > vis_lr[1]) vis_lr[1] = r;
    }
    dt = fm1_ticks() - t0;
    sum += dt;
    cs_sum[CS_SCAN] += isr_in_audio - s0;
    if (++cnt == NOW_BLOCKS) {
        cpu_now = sum / NOW_BLOCKS;
        for (i = 0; i < CS_N; i++)
            cpu_stage[i] = cs_sum[i] / NOW_BLOCKS, cs_sum[i] = 0;
        sum = cnt = 0;
    }
    if (reset_seen != cpu_reset) {
        reset_seen = cpu_reset;
        cpu_peak = 0;
    }
    if (fm1_ms >= PEAK_AFTER_MS && dt > cpu_peak)
        cpu_peak = dt;
    cpu_over = dt > BUDGET_TICKS ? cpu_over + 1u : 0u;   /* (ctl_hook: 8 in a row, a voice out) */
}
/* ---- the notes: up to NV on in all, the oldest first, each with its track, its voice and where it came from (the keys or
 * MIDI, or the sequencer). They live in the audio ISR, a control block at a time (ctl_hook), so the sequencer starts and
 * stops its notes on time: the main loop asks through nq (a key, a MIDI note, LATCH, a new source, PLAY / STOP), and the
 * keys' USB-MIDI echoes come back through ec. LATCH ON: a key (a MIDI note-on) starts its note, the same key again
 * stops it; LATCH OFF: a note sounds while its key is held. The track's chord mode ON: a note is its chord's notes
 * (scale.c), each a voice. Every voice keeps where it came from (lat_id: the physical key, the incoming MIDI note, the
 * step's note): its key let go (struck again, LATCH ON) releases exactly those voices, whatever the octave, SCALE or
 * chord are by then; struck again while on, they start over (never a second set on top) */
enum { SRC_KEY, SRC_SEQ, SRC_ARP, SRC_GEN };     /* (SRC_ARP: arp.c's notes, no chord of their own; SRC_GEN: V2's
                                                 * GENERATE, gen.c) */
#define KEY_ID(k) (k)                           /* lat_id of a physical key (0 = F3 .. 26), */
#define MIDI_ID(n) (32u + (n))                  /* of a MIDI note in (its number as it came: 32 .. 159); SEQ: the note */
static uint8_t lat_oct[NV];                     /* audio: (1.4) a key's note: the octave it was played in (set.oct + 3;
                                                 * 0: not a key's), so its key's light follows OCT- / OCT+ */
static uint32_t nq_oct;                         /* audio: the ask being handled: its octave (as lat_oct) */
static uint8_t lat_note[NV], lat_root[NV], lat_id[NV], lat_trk[NV], lat_voice[NV], lat_src[NV];   /* audio (the
                                                 * main loop reads them to light keys); lat_root: the note before the
                                                 * chord (its USB-MIDI echo) */
static volatile uint32_t nlat;
static uint32_t sel;                            /* main loop: the selected track (ALGORITHM) */
static uint16_t key_held[27];                   /* main loop, LATCH OFF: the track (<< 8, + 0x8000) a key holds */
static uint8_t midi_held[128];                  /* .. the tracks a MIDI note holds (bit t); bit 4 + t: on t it
                                                 * came again before its off (a DAW's loop): its next off is the earlier
                                                 * one's, passed over */
static uint16_t echo_on[128];                   /* main loop: the notes on out there over USB-MIDI (bit: the channel),
                                                 * sent and not yet off */

enum { NQ_ON, NQ_OFF, NQ_TOGGLE, NQ_RELEASE, NQ_RESTART, NQ_PLAY, NQ_STOP, NQ_SONG, NQ_SHON, NQ_SHOFF };   /* (PLAY,
                                                 * SONG: the slot in use as the note; SONG: song record starts (id 1)
                                                 * or ends (0); 2.1.4: SHON, SHOFF, a ONE-SHOT's note, shot.c) */
#define NQ_LEN 64u
#define NQ_ECHO 0x80u                           /* (with a command: echo it over USB-MIDI) */
static volatile uint32_t nq[NQ_LEN];            /* an ask in one word (one store: never seen half-written): the
                                                 * command, the track << 8, (1.4) a key's octave << 10 (lat_oct), the
                                                 * note << 16, its origin (lat_id) << 24 */
#define EC_LEN 128u
#define EC_SEQ 0x80u                            /* (with an echo's note: a step's, an arp's note: SEQ MIDI OUT) */
static volatile uint8_t ec[EC_LEN][2];          /* an echo: its status (0x90, 0x80) + the track; its note (+ EC_SEQ) */
static volatile uint32_t nq_w, nq_r, ec_w, ec_r; /* nq: the main loop writes, the ISR reads; ec (the echoes): the
                                                 * other way round. (Not mo_w / mo_r: usb.c's MIDI-out ring has those
                                                 * names, one file on the FM-1: they were one variable) */
static volatile uint32_t ec_lost, mo_seq;       /* audio: an echo found ec full; main loop: SEQ MIDI OUT on (SYSTEM 2) */
static void nq_note(uint32_t c, uint32_t t, uint32_t note, uint32_t id)   /* main loop: an ask for the audio ISR;
                                                 * full (64 asks within a control block), it takes the oldest's place:
                                                 * the ISR then skips that one (ctl_hook) */
{
    uint32_t w = nq_w;
    nq[w % NQ_LEN] = (c & 0x1CFFu) | (t & 3u) << 8 | (note & 127u) << 16 | (id & 0xFFu) << 24;
    nq_w = w + 1u;
}
static void nq_put(uint32_t c, uint32_t t, uint32_t note) { nq_note(c, t, note, 0); }   /* (RELEASE, RESTART, ..) */
#define NQ_OCT(o) ((uint32_t)((o) + 3) << 10)   /* (1.4) with a key's command: the octave it is played in */
/* (2.1.7) SUSTAIN: a pedal (the SMK-37's jack, smk.c) or CC 64 in. While it is down, a note a hand lets go (a key, an
 * outer key, a MIDI note) sounds on; up, those go, a few a millisecond (sus_poll: never more than the queue takes). A
 * note played again meanwhile: the held one goes first, the new one starts (as a piano's string struck again). A
 * LATCH track's notes, the sequence's, the arp's: as ever (the pedal is the hand's) */
static uint32_t sus_down, sus_n;                /* main loop: the pedal (bit 0 the pedal, bit 1 CC 64); held notes */
static uint32_t sus_pend[NT][8], sus_echo[NT][8];   /* main loop: the notes held by it, by track and origin id */
static void hand_off(uint32_t c, uint32_t t, uint32_t id)   /* a hand's note let go: now, or once the pedal is up */
{
    uint32_t w = (id & 0xFFu) >> 5, b = 1u << (id & 31u);
    if (!sus_down || t >= NT) { nq_note(c, t, 0, id); return; }
    if (!(sus_pend[t][w] & b)) sus_n++;
    sus_pend[t][w] |= b;
    sus_echo[t][w] = c & NQ_ECHO ? sus_echo[t][w] | b : sus_echo[t][w] & ~b;
}
static void sus_go(uint32_t t, uint32_t id)     /* a held note let go now */
{
    uint32_t w = (id & 0xFFu) >> 5, b = 1u << (id & 31u);
    if (t >= NT || !(sus_pend[t][w] & b)) return;
    sus_pend[t][w] &= ~b, sus_n--;
    nq_note(NQ_OFF | (sus_echo[t][w] & b ? NQ_ECHO : 0u), t, 0, id);
}
static void sus_again(uint32_t id)              /* a note played again: its held one (any track) goes first */
{
    uint32_t t;
    if (sus_n) for (t = 0; t < NT; t++) sus_go(t, id);
}
static void sus_set(uint32_t which, uint32_t down)   /* the pedal (1) or CC 64 (2) down or up */
{
    sus_down = down ? sus_down | which : sus_down & ~which;
}
static void sus_poll(void)                      /* every main-loop pass: the pedal up, up to 8 held notes go */
{
    uint32_t t, w, k = 0;
    if (sus_down || !sus_n) return;
    for (t = 0; t < NT; t++)
        for (w = 0; w < 8u; w++)
            while (sus_pend[t][w]) {
                if (k++ == 8u) return;
                sus_go(t, w << 5 | (uint32_t)__builtin_ctz(sus_pend[t][w]));
            }
}
static void ec_put(uint32_t st, uint32_t t, uint32_t note)   /* audio: a USB-MIDI echo of track t for the main loop
                                                 * to send (on t's channel); full: said (the main loop then lets go of
                                                 * what it sent, never a note left on out there) */
{
    uint32_t w = ec_w;
    if (w - ec_r >= EC_LEN) { ec_lost = 1; return; }
    ec[w % EC_LEN][0] = (uint8_t)(st | (t & 3u)), ec[w % EC_LEN][1] = (uint8_t)note;
    ec_w = w + 1u;
}

static int voice_latched(uint32_t v)
{
    uint32_t i;
    for (i = 0; i < nlat; i++)
        if (lat_voice[i] == v) return 1;
    return 0;
}
/* SEQ MIDI OUT: a step's (an arp's) note goes out when it is put in the list and when it leaves it (STOP, a mute, the
 * 7th note, the overload guard: every way out is drop), once while the track has it on (a chord's, the arp's twice) */
static int out_twin(uint32_t i, uint32_t t, uint32_t note)   /* another (not i) step's or arp's note of t on note */
{
    uint32_t j;
    for (j = 0; j < nlat; j++)
        if (j != i && lat_src[j] != SRC_KEY && lat_trk[j] == t && lat_note[j] == note) return 1;
    return 0;
}
static void drop(uint32_t i)                    /* note i out of the list */
{
    uint32_t n = nlat - 1u;
    if (mo_seq && lat_src[i] != SRC_KEY && !out_twin(i, lat_trk[i], lat_note[i]))
        ec_put(0x80, lat_trk[i], lat_note[i] | EC_SEQ);
    for (; i < n; i++) {
        lat_note[i] = lat_note[i + 1u];
        lat_root[i] = lat_root[i + 1u];
        lat_id[i] = lat_id[i + 1u];
        lat_trk[i] = lat_trk[i + 1u];
        lat_voice[i] = lat_voice[i + 1u];
        lat_src[i] = lat_src[i + 1u];
        lat_oct[i] = lat_oct[i + 1u];
    }
    nlat = n;
}
static int note_find(uint32_t t, uint32_t id, uint32_t src)   /* the place in the list of one of the voices of origin
                                                 * id, or -1 */
{
    uint32_t i;
    for (i = 0; i < nlat; i++)
        if (lat_id[i] == id && lat_trk[i] == t && lat_src[i] == src) return (int)i;
    return -1;
}
static uint32_t drop_at(uint32_t i)             /* note i out of the list (its track forgets it): its voice */
{
    uint32_t t0 = lat_trk[i], r0 = lat_root[i], i0 = lat_id[i], s0 = lat_src[i], v = lat_voice[i];
    drop(i);
    if (s0 == SRC_KEY && note_find(t0, i0, SRC_KEY) < 0) ec_put(0x80, t0, r0);   /* (its chord's last) */
    return v;
}
static uint32_t drop_oldest(void) { return drop_at(0); }   /* the oldest note out of the list: its voice */
/* PHYS at most PHYS_MAX voices at once (six of them, with every effect, came to ~90 % of the FM-1's audio time):
 * a new PHYS note past it takes a PHYS release's voice (the quietest), or, all of them notes on (held or latched), the
 * oldest PHYS note's (it fades, as the 7th note's does) */
#define PHYS_MAX 4u
static uint32_t phys_count(void)                /* PHYS voices sounding: its notes on, its releases (a fade: going) */
{
    uint32_t i, v, n = 0;
    for (i = 0; i < nlat; i++) n += trk[lat_trk[i]].eng == ENG_PHYS;
    for (v = 0; v < NV; v++)
        if (vc[v].stage == ST_REL && vc[v].eng == ENG_PHYS && !voice_latched(v)) n++;
    return n;
}
/* a voice for a new note of track t: a track never takes another track's voice (1.0: the quietest release of any
 * track, all six on: the oldest note of any, a latched drone too). Its own release of this note, else an idle voice,
 * else its own quietest release; else none: the note not played. A track with no voice at all takes one from the track
 * holding the most (its quietest release, else its oldest note), so none is shut out. PHYS past PHYS_MAX: its own PHYS
 * release, else its oldest PHYS note; with none, from the track holding the most PHYS voices */
static uint32_t trk_voices(uint32_t t, int phys)   /* track t's voices sounding (phys: its PHYS ones): its notes on (the
                                                 * list: a voice just started is its at once, vc[] only a block on),
                                                 * its releases */
{
    uint32_t i, v, n = 0;
    for (i = 0; i < nlat; i++) n += lat_trk[i] == t && (!phys || trk[t].eng == ENG_PHYS);
    for (v = 0; v < NV; v++)
        n += !voice_latched(v) && !voice_idle(v) && vc[v].trk == t && (!phys || vc[v].eng == ENG_PHYS);
    return n;
}
static int take_from(uint32_t t, int phys, int rel, uint32_t *v)   /* track t's quietest release, else (rel 0) its oldest
                                                 * note: its voice */
{
    uint32_t w, i, best = NV;
    int32_t lv = 0x7FFFFFFF;
    for (w = 0; w < NV; w++)
        if (vc[w].stage == ST_REL && vc[w].trk == t && (!phys || vc[w].eng == ENG_PHYS) && !voice_latched(w) &&
            voice_level(w) < lv)
            lv = voice_level(w), best = w;
    if (best < NV) { *v = best; return 1; }
    for (i = 0; !rel && i < nlat; i++)
        if (lat_trk[i] == t && (!phys || trk[t].eng == ENG_PHYS)) { *v = drop_at(i); return 1; }
    return 0;
}
/* (2.2, after SHRUB's, written anew) the CPU guard: the blocks running hot (the last ~0.5 s's average over 85 % of a
 * block's time), a new note takes over the quietest release (a fade, then its attack: no click) before it adds a
 * voice; the overload guard (shed_voice) stays the last resort */
#ifdef DINGHY_HOST                              /* (host: ARCTIC_CPU_HOT=1, tests/host.c's cpu_hot_force) */
#define CPU_HOT() (cpu_hot_force || cpu_now > BUDGET_TICKS / 20u * 17u)
#else
#define CPU_HOT() (cpu_now > BUDGET_TICKS / 20u * 17u)
#endif
static volatile uint32_t cpu_took;              /* audio: notes that took a release over, hot (tests/probe.c) */
static int take_tail(uint32_t t, uint32_t *v)   /* (2.2.0, after GR!MM 3.0) the quietest release tail (a fading note) of
                                                 * any other track: its voice; none: 0. Never a note that sounds (held,
                                                 * latched, playing) */
{
    uint32_t w, best = NV;
    int32_t lv = 0x7FFFFFFF;
    for (w = 0; w < NV; w++)
        if (vc[w].stage == ST_REL && vc[w].trk != t && !voice_latched(w) && voice_level(w) < lv) lv = voice_level(w), best = w;
    if (best < NV) { *v = best; return 1; }
    return 0;
}
static int pick_voice(uint32_t t, uint32_t note, uint32_t *v, int more)   /* (2.2.0 more: a chord's 2nd and further notes:
                                                 * so the chord stays whole, they may take another track's release tail,
                                                 * never its sounding note) */
{
    uint32_t w, u, most = 0, from = NT;
    int phys = trk[t].eng == ENG_PHYS && phys_count() >= PHYS_MAX;
    if (!phys) {
        for (w = 0; w < NV; w++)                /* (its own release of this note: it again) */
            if (!voice_latched(w) && !voice_idle(w) && vc[w].note == note && vc[w].trk == t) { *v = w; return 1; }
        if (CPU_HOT()) {                        /* (2.2: hot: the quietest release, any track's, before an idle one) */
            uint32_t best = NV;
            int32_t lv = 0x7FFFFFFF;
            for (w = 0; w < NV; w++)
                if (vc[w].stage == ST_REL && !voice_latched(w) && voice_level(w) < lv) lv = voice_level(w), best = w;
            if (best < NV) { *v = best, cpu_took++; return 1; }
        }
        for (w = 0; w < NV; w++)
            if (!voice_latched(w) && voice_idle(w)) { *v = w; return 1; }
    }
    if (trk_voices(t, phys))                    /* (its own release; PHYS: else its oldest PHYS note; 2.2.0: a chord's 2nd
                                                 * and further notes (not PHYS): else the quietest release tail of another
                                                 * track; none: not played) */
        return take_from(t, phys, !phys, v) || (more && !phys && take_tail(t, v));
    for (u = 0; u < NT; u++)                    /* (none at all: from the track holding the most) */
        if (u != t && trk_voices(u, phys) > most) most = trk_voices(u, phys), from = u;
    return from < NT && take_from(from, phys, 0, v);
}
/* GENERATE on two tracks or more (heard ones): each generating track has a share of the voices the others leave
 * (the tracks not generating: their notes and releases, as ever), the first ones the odd ones over; a generated note
 * takes its own release of the note, else (the track under its share) an idle voice, else its track's own quietest
 * voice let go (the oldest note it replaces), else (2.2.1, under its share) the quietest release of a track over its
 * share: never a voice of a track within its share (none: not played); a generated chord, its share's
 * notes at most (the root first). One track generating, the keys, the sequencer, the arp: the voice rule as ever */
static volatile uint32_t gen_on;                /* (seq.c's: bit t, track t generates) */
static uint32_t gen_took, gen_short;            /* (tests/probe.c: generated notes that took another track's voice, chord
                                                 * notes within the share not played) */
static uint32_t gen_share(uint32_t t)           /* track t's share (0: not two tracks generating, the rule as ever) */
{
    uint32_t g = gen_on & ~trk_quiet & 15u, n = 0, r = 0, busy = 0, w, u;
    if (!(g >> t & 1u)) return 0;
    for (u = 0; u < NT; u++) {
        if (g >> u & 1u) n++, r += u < t;
        else busy += trk_voices(u, 0);
    }
    if (n < 2u) return 0;
    w = busy < NV ? NV - busy : 0u;
    w = w / n + (r < w % n);
    return w ? w : 1u;
}
static int gen_pick(uint32_t t, uint32_t note, uint32_t *v)   /* a generated note's voice, sharing (gen_share) */
{
    uint32_t w, best = NV;
    int32_t lv = 0x7FFFFFFF;
    for (w = 0; w < NV; w++)                    /* (its own release of this note: it again) */
        if (!voice_latched(w) && !voice_idle(w) && vc[w].note == note && vc[w].trk == t) { *v = w; return 1; }
    if (!(trk[t].eng == ENG_PHYS && phys_count() >= PHYS_MAX) && trk_voices(t, 0) < gen_share(t))
        for (w = 0; w < NV; w++)                /* (under its share: an idle one; PHYS past PHYS_MAX: not) */
            if (!voice_latched(w) && voice_idle(w)) { *v = w; return 1; }
    for (w = 0; w < NV; w++)                    /* (its own quietest let go: a release, or one just let go) */
        if (!voice_latched(w) && !voice_idle(w) && vc[w].trk == t && voice_level(w) < lv) lv = voice_level(w), best = w;
    if (best < NV) { *v = best; return 1; }
    if (trk_voices(t, 0) < gen_share(t))        /* (2.2.1: none of its own, under its share, no voice idle: the quietest
                                                 * release of a track over its share; the long tails of a drone machine
                                                 * starved a track of its share before) */
        for (w = 0; w < NV; w++) {
            uint32_t u = vc[w].trk;
            if (!voice_latched(w) && !voice_idle(w) && !vc[w].want_on && u != t && u < NT &&
                trk_voices(u, 0) > gen_share(u) && voice_level(w) < lv) lv = voice_level(w), best = w;
        }
    if (best < NV) { *v = best; return 1; }
    return 0;
}
/* (2.2) CELL (deep.c): Luovos boazu at a CELL DEPTH. The track's first note is the anchor (a voice, as any note); the
 * notes after it, while it is on, wake its voice's generators 1..3 instead of voices of their own */
static uint32_t cl_anchor(uint32_t t)           /* track t's anchor's voice, else NV */
{
    uint32_t i, v;
    if (trk[t].eng != ENG_DEEP || !dp_cell(trk[t].p[ENG_DEEP][0])) return NV;
    for (i = 0; i < nlat; i++)
        if (lat_trk[i] == t && (v = lat_voice[i]) < NV && vc[v].want_on && vc[v].want_trk == t) return v;
    return NV;
}
static uint32_t cl_off(uint32_t t, uint32_t id, uint32_t src, uint32_t *root)   /* origin id's generators let go: how
                                                 * many */
{
    uint32_t v, k, n = 0;
    for (v = 0; v < NV; v++)
        for (k = 1; k < 4u; k++)
            if ((cl_held[v] >> k & 1u) && cl_id[v][k] == id && cl_src[v][k] == src && vc[v].want_trk == t) {
                cl_send(v, k, 0, 0, 0);
                cl_held[v] &= (uint8_t)~(1u << k);
                *root = cl_root[v][k], n++;
            }
    return n;
}
static int cl_find_root(uint32_t t, uint32_t note, uint32_t *id)   /* a key's (SRC_KEY) generator by its note */
{
    uint32_t v, k;
    for (v = 0; v < NV; v++)
        for (k = 1; k < 4u; k++)
            if ((cl_held[v] >> k & 1u) && cl_src[v][k] == SRC_KEY && cl_root[v][k] == note && vc[v].want_trk == t) {
                *id = cl_id[v][k];
                return 1;
            }
    return 0;
}
static void cl_on(uint32_t v, uint32_t id, uint32_t root, uint32_t note, uint32_t src)   /* the next generator: a free
                                                 * one, else the one woken longest ago */
{
    uint32_t k = 0, j;
    for (j = 1; j <= 3u && !k; j++)
        if (!(cl_held[v] >> ((cl_next[v] + j - 1u) % 3u + 1u) & 1u)) k = (cl_next[v] + j - 1u) % 3u + 1u;
    if (!k) k = cl_next[v] % 3u + 1u;
    cl_next[v] = (uint8_t)k;
    cl_id[v][k] = (uint8_t)id, cl_src[v][k] = (uint8_t)src, cl_root[v][k] = (uint8_t)root;
    cl_held[v] |= (uint8_t)(1u << k);
    cl_send(v, k, note, gen_vel, 1);
}
static void note_off(uint32_t t, uint32_t id, uint32_t src, int echo)   /* origin id's voices released (its chord) */
{
    uint32_t r;
    if (cl_off(t, id, src, &r)) {               /* (2.2: CELL, a generator's note) */
        if (echo) ec_put(0x80, t, r);
        if (note_find(t, id, src) < 0) return;
    }
    int i = note_find(t, id, src);
    if (i < 0) return;
    if (echo) ec_put(0x80, t, lat_root[i]);     /* (the note its on was echoed with) */
    while ((i = note_find(t, id, src)) >= 0) {
        voice_release(lat_voice[i]);
        drop((uint32_t)i);
    }
}
static void note_on(uint32_t t, uint32_t id, uint32_t note, uint32_t src, int echo, int32_t ch)   /* origin id plays
                                                 * note (ch -1: the track's chord, its chord mode ON; 0: the note
                                                 * alone; a chord step's byte: that chord); sounding already: its own
                                                 * voices start over on it */
{
    uint8_t ns[CH_MAX], own[CH_MAX];
    uint32_t gs = src == SRC_GEN ? gen_share(t) : 0u;   /* (GENERATE sharing the voices) */
    uint32_t v, i, n, no = 0, on = 0;
    int j;
    if (note > 127u || t >= NT || (trk_quiet >> t & 1u)) return;   /* (a silent track: none) */
    if ((v = cl_anchor(t)) < NV && note_find(t, id, src) < 0) {   /* (2.2: CELL, the anchor on: this note wakes
                                                 * its generators, its chord's notes up to three) */
        uint32_t r;
        if (cl_off(t, id, src, &r) && echo) ec_put(0x80, t, r);   /* (struck again: its own let go first) */
        ns[0] = (uint8_t)note, n = 1;
        if (ch < 0 && trk[t].chord) n = chord_notes(t, note, ns);
        else if (ch > 0) n = chord_notes_tv(ch & 15, ch >> 4 & 7, note, ns);
        for (i = 0; i < n && i < 3u; i++) cl_on(v, id, note, ns[i], src);
        if (echo) ec_put(0x90, t, note);
        return;
    }
    while ((j = note_find(t, id, src)) >= 0) {  /* (struck again: its voices out of the list, to be used again) */
        if (echo && no == 0u) ec_put(0x80, t, lat_root[j]);
        if (no < CH_MAX) own[no++] = lat_voice[j];
        else voice_release(lat_voice[j]);
        drop((uint32_t)j);
    }
    ns[0] = (uint8_t)note, n = 1;
    if (ch < 0 && trk[t].chord) n = chord_notes(t, note, ns);
    else if (ch > 0) n = chord_notes_tv(ch & 15, ch >> 4 & 7, note, ns);
    if (src == SRC_GEN && gen_hi) {             /* (GENERATE's chord: its notes past the range folded in by octaves
                                                 * (in the SCALE still), the same twice once) */
        uint32_t k, m = 0;
        for (i = 0; i < n; i++) {
            uint32_t x = ns[i];
            while (x > gen_hi && x >= 12u) x -= 12u;
            while (x < gen_lo) x += 12u;
            for (k = 0; k < m && ns[k] != x; k++)
                ;
            if (k == m) ns[m++] = (uint8_t)x;
        }
        n = m;
    }
    if (gs && n > gs) n = gs;                   /* (GENERATE sharing: its chord within its share) */
    for (i = 0; i < n; i++) {
        if (i < no)                             /* its own voice again */
            v = own[i];
        else if (!(gs ? gen_pick(t, ns[i], &v) : pick_voice(t, ns[i], &v, i > 0u))) {   /* (no voice of its own for it: not
                                                 * played) */
            gen_short += src == SRC_GEN;
            continue;
        }
        if (src == SRC_GEN && i >= no && !voice_idle(v) && vc[v].trk != t &&
            !(vc[v].trk < NT && trk_voices(vc[v].trk, 0) > gen_share(vc[v].trk))) gen_took++;   /* (a release of a track
                                                 * over its share: its own again, not taken) */
        voice_start(v, t, ns[i]);
        if (mo_seq && src != SRC_KEY && !out_twin(NV, t, ns[i])) ec_put(0x90, t, ns[i] | EC_SEQ);
        lat_note[nlat] = ns[i];
        lat_root[nlat] = (uint8_t)note;
        lat_id[nlat] = (uint8_t)id;
        lat_trk[nlat] = (uint8_t)t;
        lat_voice[nlat] = (uint8_t)v;
        lat_src[nlat] = (uint8_t)src;
        lat_oct[nlat] = (uint8_t)(src == SRC_KEY && id < 27u ? nq_oct : 0u);
        nlat = nlat + 1u, on++;
    }
    for (; i < no; i++) voice_release(own[i]);  /* (a smaller chord now: the rest let go) */
    if (echo && on) ec_put(0x90, t, note);      /* (none played, none sent: no note-off would follow it) */
}
static uint32_t tracks_latched(void)            /* bit t: track t has notes on */
{
    uint32_t i, m = 0;
    for (i = 0; i < nlat; i++)
        m |= 1u << lat_trk[i];
    return m;
}
static int voices_silent(void)                  /* no voice sounds: no note on (latched ones too), no release */
{
    uint32_t v;
    for (v = 0; v < NV; v++)
        if (!voice_idle(v)) return 0;
    return 1;
}
#define QUIET_TAIL_MS 10000u                    /* an effect still sounding this long after the last voice: as
                                                 * quiet */
static int quiet(void)                          /* nothing sounds, not even a release or an effect's tail (main loop) */
{
    static uint32_t loud_t;                     /* when a voice last sounded */
    if (!voices_silent()) {
        loud_t = fm1_ms;
        return 0;
    }
    if (tape_idle() && hall_idle() && grain_idle()) return 1;   /* (TAPE's hiss is not a sound that waits: it stops a
                                                 * moment) */
    return fm1_ms - loud_t >= QUIET_TAIL_MS;    /* (a tail that never ends, DELAY's FEEDBACK past unity, SPACE's INF,
                                                 * a GRAIN freeze: 10 s after the last voice the saves, uploads and the
                                                 * editor's writes go on; the flash's ~50 ms stops it a moment. Before,
                                                 * they waited for ever) */
}
#define SAVE_QUIET_MS 1000u                     /* (2.2.0, after GR!MM 3.0) the output at -60 dBFS or less this long:
                                                 * the saves go on; */
#define SAVE_FORCE_MS 60000u                    /* .. or the hands at rest this long (an INF SPACE, FREEZE, a feedback
                                                 * that never ends): saved anyway, faded out around it (hush) */
static int save_gate(uint32_t hands_rest)       /* the autosave, the settings' save: no voice sounds, and the output quiet
                                                 * 1 s or the hands at rest 60 s */
{
    return voices_silent() && (fm1_ms - out_loud_t >= SAVE_QUIET_MS || hands_rest >= SAVE_FORCE_MS);
}
/* audio: the overload guard. Blocks that run over their time (6 voices of the heaviest sources, chords, all the
 * effects) leave the main loop no time: the screen stops, then the watchdog restarts the FM-1. Eight blocks in a row
 * over their time (~46 ms behind, not a block near it: the key scan's interrupt counts in a block's time, the FX
 * layer's glowing keys too, and a near one is no harm): a voice fades out in ~10 ms; then ~4 blocks' wait.
 * Which: a release first (the quietest), then the oldest note the sequencer, an arp or GENERATE played, the hands' (a
 * latched drone) last; each counted (shed_n: the header says so, the main loop) */
static volatile uint32_t shed_n;                /* audio: voices the guard let go */
static void shed_voice(void)
{
    static uint32_t hold;
    uint32_t v = NV, w, i;
    int32_t lv = 0x7FFFFFFF;
    if (hold) { hold--; return; }
    if (cpu_over < 8u) return;
    for (w = 0; w < NV; w++)                    /* (a release: the quietest) */
        if (vc[w].stage == ST_REL && !voice_latched(w) && voice_level(w) < lv) lv = voice_level(w), v = w;
    if (v == NV) {
        for (i = 0; i < nlat && lat_src[i] == SRC_KEY; i++)   /* (a note no hand plays: the oldest) */
            ;
        if (i < nlat) v = drop_at(i);
        else if (nlat) v = drop_oldest();       /* (the hands' oldest) */
        else
            for (v = 0; v < NV && (voice_idle(v) || vc[v].stage == ST_FADE); v++)
                ;
    }
    if (v < NV) voice_fade(v), shed_n++;
    hold = 4u * (VB / CTL);                     /* (ctl_hook runs a control step: 8 a block) */
}

#include "seq.c"                                /* the sequencer (its notes: note_on, note_off, SRC_SEQ) */

static void release_keys(uint32_t t)            /* audio: ARP on: the track's key notes released */
{
    uint32_t i;
    for (i = nlat; i-- > 0;)                    /* (a chord: all its notes go at once) */
        if (i < nlat && lat_trk[i] == t && lat_src[i] == SRC_KEY) note_off(t, lat_id[i], SRC_KEY, 1);
}
static void release_all(uint32_t t)             /* audio: LATCH ON -> OFF: every note of the track released, the
                                                 * keys', MIDI's, the sequencer's: none can stay on */
{
    uint32_t i;
    for (i = nlat; i-- > 0;)
        if (i < nlat && lat_trk[i] == t) note_off(t, lat_id[i], lat_src[i], lat_src[i] == SRC_KEY && lat_id[i] < 27u);
}
static int note_find_root(uint32_t t, uint32_t note)   /* a key's or MIDI note's (SRC_KEY) place in the list,
                                                 * played as note (before its chord), whichever it came from; -1 */
{
    uint32_t i;
    for (i = 0; i < nlat; i++)
        if (lat_trk[i] == t && lat_src[i] == SRC_KEY && lat_root[i] == note) return (int)i;
    return -1;
}
static void restart_track(uint32_t t)           /* audio: a new source: the track's notes go over (2.0: crossing over,
                                                 * the new one's attack on a free voice while the old fades out over
                                                 * ~1.5 s with its own source; no voice free: a fade, a new attack) */
{
    uint32_t i, f, o;
    env_c_t c;
    env_coef(&c, trk[t].env);                   /* (the new sound's ATTACK: the old one fades as long) */
    for (i = 0; i < nlat; i++)
        if (lat_trk[i] == t) {
            o = lat_voice[i];
            for (f = 0; f < NV && (f == o || !voice_idle(f)); f++)
                ;
            if (f < NV && vc[o].stage != ST_OFF && vc[o].eng != (uint32_t)trk[t].eng) {
                voice_cross(o, c.atk);
                voice_start(f, t, lat_note[i]);
                lat_voice[i] = (uint8_t)f;
            } else
                voice_start(o, t, lat_note[i]);
        }
    while (trk[t].eng == ENG_PHYS && phys_count() > PHYS_MAX) {   /* (now PHYS, past PHYS_MAX: the oldest PHYS notes go) */
        for (i = 0; i < nlat && trk[lat_trk[i]].eng != ENG_PHYS; i++)
            ;
        if (i == nlat) break;
        voice_fade(drop_at(i));
    }
}

#include "arp.c"                                /* the arpeggiator (its notes: note_on, note_off, SRC_ARP) */
#include "clock.c"                              /* the MIDI clock in and out (SYSTEM 2: CLOCK) */

/* audio: a key's (a MIDI note's) ask, on its track: ARP on, into or out of the arp's list; else its own notes */
static void key_ask(uint32_t c, uint32_t t, uint32_t id, uint32_t note, int echo)
{                                               /* (TOGGLE, LATCH ON: the note latched as this one, a key's or
                                                 * MIDI's, whichever latched it, let go; else on. Its echo off if a
                                                 * key's: that one's echo went out) */
    int32_t h;
    uint32_t cid;
    if (trk[t].arp) {
        if (c == NQ_TOGGLE && (h = arp_root(t, note)) >= 0) arp_take(t, (uint32_t)h, h < 27);
        else if (c == NQ_ON || c == NQ_TOGGLE) arp_add(t, id, note, echo);
        else if (arp_has(t, id)) arp_take(t, id, echo);
        return;
    }
    if (c == NQ_TOGGLE && (h = note_find_root(t, note)) >= 0) note_off(t, lat_id[h], SRC_KEY, lat_id[h] < 27u);
    else if (c == NQ_TOGGLE && cl_find_root(t, note, &cid)) note_off(t, cid, SRC_KEY, cid < 27u);   /* (2.2: CELL) */
    else if (c == NQ_ON || c == NQ_TOGGLE) {
        gen_vel = id < sizeof id_vel ? id_vel[id] : 0u;   /* (2.1.4: TOUCH, the key's or the MIDI note's velocity) */
        note_on(t, id, note, SRC_KEY, echo, -1);
        gen_vel = 0;
    }
    else note_off(t, id, SRC_KEY, echo);
}

/* audio: the tracks muted (or not soloed) now: their notes out (released and faded in ~10 ms), new ones not started
 * (note_on), their sound and sends down (mix_tracks); its sequence, its arp play on unheard. Back: from the next note */
static void mute_watch(void)
{
    uint32_t q = (trk_mute | ((trk_solo & 15u) ? ~trk_solo : 0u)) & 15u, n = q & ~trk_quiet, t, v, i;
    trk_quiet = q;
    for (t = 0; t < NT; t++)
        if (n >> t & 1u) {
            for (i = nlat; i-- > 0;)
                if (i < nlat && lat_trk[i] == t) note_off(t, lat_id[i], lat_src[i], lat_src[i] == SRC_KEY);
            for (v = 0; v < NV; v++)
                if (vc[v].trk == t && !voice_idle(v)) voice_fade(v);
        }
}

/* audio, a control block: the mutes, the LFOs, ARP switched, the main loop's asks, then the sequencer and the arps
 * (voices.c calls it before the voices) */
static void ctl_hook(void)
{
    mute_watch();
    drone_ctl();
    chaos_ctl();
    lfo_ctl();
    arp_watch();
    if (nq_w - nq_r > NQ_LEN) nq_r = nq_w - NQ_LEN;   /* (overrun: the oldest asks are gone) */
    while (nq_r != nq_w) {
        uint32_t r = nq_r, q = nq[r % NQ_LEN], c = q & 0xFFu, t = q >> 8 & 3u, note = q >> 16 & 127u, id = q >> 24;
        nq_oct = q >> 10 & 7u;
        int echo = (c & NQ_ECHO) != 0;
        c &= ~NQ_ECHO;
        switch (c) {
        case NQ_ON: case NQ_OFF: case NQ_TOGGLE: key_ask(c, t, id, note, echo); break;   /* (TOGGLE: LATCH ON) */
        case NQ_RELEASE:                        /* LATCH ON -> OFF: the track's notes released (its arp emptied) */
            release_all(t);
            if (trk[t].arp) arp_clear(t);
            break;
        case NQ_RESTART: restart_track(t); break;   /* a new source: the track's notes go over */
        case NQ_PLAY:                           /* (a MIDI clock, in or out: at its next pulse) */
            if (ck_ext || ck_mode == CK_OUT) ck_slot = note & 3u, ck.go = 1, ck.cont = 0;
            else seq_start(note & 3u);
            break;
        case NQ_SHON:                           /* (2.1.4) a ONE-SHOT's note: its velocity, the note alone, as
                                                 * GENERATE's notes take voices (shot.c) */
            gen_vel = id_vel[id], gen_atk = 1;  /* (the quickest attack: a gesture's notes speak at once, whatever
                                                 * the track's ATTACK) */
            note_on(t, id, note, SRC_GEN, 0, 0);
            gen_vel = gen_atk = 0;
            break;
        case NQ_SHOFF: note_off(t, id, SRC_GEN, 0); break;
        case NQ_SONG:                           /* song record, playing: from now, or ended */
            if (id) song_rec_begin(note & 3u);
            else song_stop();
            break;
        default: ck.go = ck.cont = 0, seq_stop(); break;
        }
        nq_r = r + 1u;
    }
    shed_voice();
    clk_ctl();                                  /* the sequencer's and the arps' ticks (clock.c: CLOCK) */
}

#include "perform.c"                            /* the FX layer: the tricks on the output (FX held + G3 .. F4) */
/* (2.2) MOTION, a knob's move recorded and looped (motion.c): its lanes, here for the saves (the slots' stream's tail) */
#define MO_N 4u                                 /* lanes */
#define MO_PTS 256u                             /* a lane's points, over its length */
typedef struct {
    uint8_t on, pg, k, t, x, home;              /* playing; the knob (page, knob, track, its source or step, as a MIDI
                                                 * LEARN link); its first value (0 .. 127: what the project saves) */
    uint16_t len10;                             /* its length (10 ms) */
    uint8_t v[MO_PTS];                          /* the move (0 .. 127 over the knob's range) */
} mo_lane_t;
static mo_lane_t mo[MO_N] __attribute__((section(".pool")));
#define MO_ALL (MO_N * (uint32_t)sizeof(mo_lane_t))
static uint32_t mo_dirty;                       /* the lanes changed: saved with the slots' stream */
static void mo_home(int on);                    /* (motion.c: the knobs the lanes move at their first value, for a save) */
#include "store.c"                              /* SOUNDS, the working project (autosave), slots A..D, undo (store.c) */

/* main loop: SAVE's pages and its held layer, PRESETS, undo, the header's message for a moment */
static volatile int32_t sv_slot, sv_cat, sv_type, sv_act, pj_slot, pj_act;   /* SOUNDS: SLOT, CATEGORY, TYPE (0 ALL,
                                                 * then a source + 1), ACTION; PROJECTS: SLOT (A..D), ACTION */
static const char *const SV_ACT[3] = {"LOAD", "SAVE", "CLEAR"};
static const char *const PJ_ACT[4] = {"LOAD", "SAVE", "ERASE", "NEW"};
static int32_t brw_cat[NT], brw_pos[NT] = {-1, -1, -1, -1};   /* PRESETS: a track's CATEGORY, its place in its list */
static char trk_nm[NT][16];                     /* a track's sound's name from the editor (TRACK SET), "" none; */
static int32_t trk_nm_e[NT];                    /* .. the source it is for */
static char *trk_sname(uint32_t t, char *s)     /* the name HOME shows for track t's sound (the editor's, or the one
                                                 * PRESETS or SOUNDS loaded), while its source is the sound's; "" none */
{
    const uint8_t *r = brw_pos[t] >= 0 ? cat_item((uint32_t)brw_cat[t] % NCAT, (uint32_t)brw_pos[t]) : 0;
    *s = 0;
    if (trk_nm[t][0] && trk_nm_e[t] == trk[t].eng) return put_s(s, trk_nm[t]);
    return r && r[3] == (uint32_t)trk[t].eng ? snd_rec_name(r, s) : s;
}
static void brw_forget(void)                    /* the tracks' sounds another's now (a slot, NEW): no names */
{
    uint32_t t;
    for (t = 0; t < NT; t++) brw_pos[t] = -1, trk_nm[t][0] = 0;
}
static uint32_t playing, save_held, glo_held;   /* the sequencer runs (PLAY); SAVE, GLO held (their layers on the keys) */
static uint32_t ck_seen;                        /* main loop: the MIDI clock's START / STOP seen (clock.c ck_trans) */
static uint32_t rec_on;                         /* REC (app_main's rec, for the stress test's checks) */
static uint32_t rec_hold, rec_t, rec_was;       /* REC held: since when, REC before that press */
#define REC_CLEAR_MS 1000u                      /* REC held this long: the selected track's pattern cleared */
static uint32_t sel_held;                       /* SEL held (SEQ's pages: the knobs lock the selected step, ui.c) */
/* SYSTEM, SYSTEM 2: the FM-1's own settings, not the project's: kept in the settings sector (platform.c) with the
 * octave, loaded at power-on, never touched by a project or slot load, NEW or undo; saved 2 s after a change, when
 * silent and stopped (an erase stops the sound ~50 ms) */
#define NLINK 32u                               /* MIDI LEARN: links at most */
#define MCH_ALL 13                              /* MIDI CHANNEL: 0 "1-4" (T1 on channel 1) .. 12 "13-16", 13 ALL > SEL, */
#define MCH_MAX (MCH_ALL + 16)                  /* 14 .. 29 "CH 1 > SEL" .. "CH 16 > SEL" (that channel alone, to the
                                                 * selected track; the others ignored) */
enum { LEARN_OFF, LEARN_ON, LEARN_CLEAR };
static struct {
    int8_t oct, tune;                           /* the octave; TUNE, cents */
    uint8_t col, mch, scr, out;                 /* COLOUR, MIDI CHANNEL, SCREEN OFF, SEQ MIDI OUT */
    uint8_t nlk, lk[NLINK][5];                  /* MIDI LEARN's links, the oldest first: the CC, the page, the knob, the
                                                 * track (a track's page), x (SOUND: the source; GRID: the step; SONG:
                                                 * the section) */
    uint8_t ver;                                /* SET_VER (steps 20..24 saved without it: their links moved, sys_load) */
    uint8_t clk;                                /* (SET_VER 2) CLOCK: CK_INT .. CK_TRS; V1.0's settings: INT */
    uint8_t latch;                              /* (SET_VER 3) SYSTEM 3's LATCH: 0 FROM SOUND (before: so), 1
                                                 * ALWAYS OFF */
    uint8_t usb;                                /* (Arctic Scream p0larpatch, SET_VER 4) SYSTEM 3's USB LEVEL: 0 .. 6,
                                                 * -12 .. +24 dB; USB_L0 (0 dB) before; (2.2) 7 .. 13 the same, SPK
                                                 * OFF (USB_KMAX) */
    uint8_t mod;                                /* (1.5.2, SET_VER 5) SYSTEM 3's MOD OUT: 0 OFF (before), 1 ON */
    uint8_t sys4;                               /* (2.2, SET_VER 6) SYSTEM 4: bit 0 SOUND SPEAKER, bit 1 HELP OFF (0 ON),
                                                 * (2.1.4) bit 2 SOUND HEADPHONES; neither: AUTO (2.2's HEADPHONES, before);
                                                 * bits 3, 4 TOUCH (0 OFF, 1 VELOCITY, 2 VEL+PRESS) */
} set;
#define SET_VER 6u
static uint32_t set_dirty, set_t;               /* the settings changed, when */
static volatile int32_t sy_snd, sy_help;       /* (2.2) SYSTEM 4's knobs: SOUND (0 AUTO, 1 HEADPHONES, 2 SPEAKER), HELP (1 ON) */
#define SYS4_SND(s4) ((s4) & 1u ? 2 : (s4) & 4u ? 1 : 0)   /* (sys4's SOUND as the knob's) */
#define SYS4_OK(s4) (((s4) & ~0x20u) <= 0x17u && ((s4) & 5u) != 5u && (((s4) >> 3) & 3u) <= 2u)   /* (2.1.9: bit 5
                                                 * BLUETOOTH ON, net.c) */
#if BOARD_SMK37
#define TCH_OF(s) ((uint32_t)(s) < 2u ? 1u - (uint32_t)(s) : (uint32_t)(s))   /* (2.1.7) TOUCH as sys4 keeps it and back: the
                                                 * SMK-37's keys feel their velocity, so it starts at VELOCITY (0 kept
                                                 * is VELOCITY, 1 OFF) */
#else
#define TCH_OF(s) ((uint32_t)(s))
#endif
static volatile int32_t sy_touch;               /* (2.1.4) SYSTEM 4's KNOB 3: TOUCH (TCH_) */
enum { NW_OFF, NW_JOIN, NW_HOTSPOT, NNW };     /* (2.1.9) NETWORK's WIFI (net.c) */
static const char *const NW_NAME[NNW] = {"OFF", "JOIN", "HOTSPOT"};
static volatile int32_t nw_wifi, nw_link, nw_bt;   /* (2.1.9) NETWORK's knobs: WIFI, LINK, BLUETOOTH (net.c) */
static volatile int32_t sy_col, sy_mch, sy_tune, sy_scr, sy_learn, sy_out, sy_fac, sy_clk, sy_latch, sy_usb, sy_mod;   /* SYSTEM's,
                                                 * SYSTEM 2's, SYSTEM 3's knobs (sy_fac: SAMPLES, 1 RESTORE: OCT+
                                                 * writes the factory ones) */
static uint32_t fac_at;                         /* RESTORE confirmed: when it writes (the header said first), 0 none */
static uint32_t learn_st;                       /* MIDI LEARN: 0 none; 1 TURN A KNOB; 2 MOVE A CC (learn_to: the knob) */
static uint8_t learn_to[4];                     /* (the page, the knob, the track, x) */
static uint32_t scr_dark, scr_woke, t_hand;     /* SCREEN OFF: dark; a touch woke it (this pass); the hands' last touch */
#define NSCR 9
#define SCR_AUR 5u                              /* (SCREEN OFF's GUOVSSAHAS, GOVVA) */
#define SCR_PIC 6u
#define SCR_NORD 7u                             /* (2.2: GUOVSAGIS, the second northern lights: nordlys.c) */
#define SCR_PERS 8u                             /* (2.2: BARRU (North Sami: a wave), GUOVSAGIS's waves as rows to the horizon: nordlys.c) */
static const uint16_t SCR_S[NSCR] = {0, 60, 300, 900, 1800, 120, 60, 60, 60};   /* SCREEN OFF: NEVER, 1, 5, 15, 30 min (s); (2.0)
                                                 * GUOVSSAHAS: the northern lights after 2 min (ui.c ui_aurora); (2.2)
                                                 * GOVVA: the moving picture after 1 min (ui.c ui_govva) */
static uint32_t scr_aur;                        /* (2.0) the screen "dark" as GUOVSSAHAS: lit, the aurora on it (2.2: 2,
                                                 * GOVVA's picture) */
static char *link_name(char *s, const uint8_t *L);
static char hd_msg[24];                         /* (ui.c: in the header's place until hd_until) */
static int32_t bat_lvl = -1;                    /* the battery's level (batt_poll; ui.c's header) */
static uint32_t hd_until, as_err;               /* (as_err: an autosave failed, it is tried again) */
#define SAVE_REST_REC_MS 60000u                 /* the hands at rest this long before an autosave, or the
                                                 * settings' save, while a computer reads the USB audio (a flash step stops
                                                 * the key scan, the LEDs and the stream ~50 ms: the lights flickered, the
                                                 * recording had a hole); else 2.5 s, 2 s */
static uint32_t as_wait, sv_wait;               /* an autosave waits for the voices to fall silent; that, or a SOUNDS
                                                 * SAVE / CLEAR, waits (ui.c: SAVES WHEN SILENT) */
static uint32_t as_force;                       /* (1.4.1) a save asked for (a slot saved or erased): the autosave goes
                                                 * now, a voice sounding or not (a drone is never silent: the flash's
                                                 * ~50 ms gap in the sound, asked for) */
/* (2.1.1) the autosave waits for silence, however long (1.4.1 .. 2.1 went anyway under a drone after 30 s at rest: the
 * flash's stop a glitch in it, "periodically"); a slot or a sound saved by hand: at once (as_force) */
static uint32_t sv_said;                        /* when that wait began: the header says so SV_SAY_MS, then gives
                                                 * the page back (a drone: never silent); a new wait says it again */
#define SV_SAY_MS 2000u
static int32_t sv_pend = -1;                    /* SOUNDS: a SAVE or CLEAR waiting for the sequencer to stop (its ACTION) */
static uint32_t sv_pend_slot, sv_pend_cat, sv_pend_trk;
static int32_t ow_slot = -1;                    /* a used slot asked to be saved into: the same again within 3 s */
static uint32_t ow_until;
enum { UK_STEP = 1u << 24, UK_LEN = 2u << 24, UK_SRC = 3u << 24, UK_SND = 4u << 24, UK_ONE = 5u << 24,
       UK_SONG = 6u << 24 };                    /* undo keys (UK_SONG: a song record, its chain undone too) */
static uint32_t uk_n;                           /* (UK_ONE + a count: an action of its own) */
static int32_t ch_last = -1;                    /* SEL's picture: the note last played (a key, MIDI), its chord shown */

/* ---- the screen: plain text, a row per value; only what changed is drawn */
#define KEY0 41u                                /* key 0 = F2 (Arctic Scream p0larpatch: an octave down, for drones) */
#include "gen.c"                                /* GENERATE (FX held + the black keys) */
#include "year.c"                               /* (2.2) JAHKI: the year's eight seasons leaning the sound */
#include "jiehkki.c"                            /* (2.0) JIEHKKI: a piece played on its own, LENGTH long; RUOHCAT */
#define OCT_BOTH (1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP)
#define HOLD_MS 600u                            /* a button held this long: its hold function (HOME: SYSTEM) */

static uint32_t pct10(uint32_t ticks)           /* ticks a block -> tenths of a % of the budget, at most 409.5 % */
{
    if (ticks > 570000u) ticks = 570000u;       /* (ticks * 1000 stays in 32 bits) */
    ticks = (ticks * 1000u + BUDGET_TICKS / 2u) / BUDGET_TICKS;
    return ticks > 4095u ? 4095u : ticks;
}
static char *put_x10(char *s, uint32_t t)       /* tenths: "12.3" */
{
    s = put_u(s, t / 10u);
    *s++ = '.';
    *s++ = (char)('0' + t % 10u);
    *s = 0;
    return s;
}
static char *put_pc(char *s, int32_t v) { return put_s(put_u(s, ((uint32_t)clamp(v, 0, 127) * 100u + 63u) / 127u), "%"); }
static char *hx_text(char *s, uint32_t k, int32_t v, uint32_t t)   /* (1.4) LOOP's knob k ("OFF", "45%"; LOWCUT "70",
                                                 * "1.9K"); t: the track (EXCITE: "S2 45%", its sample's slot), or NT */
{
    uint32_t hz;
    v = clamp(v, 0, 127);
    if (k == HX_LCUT) {
        hz = (70u * pow2_q16(v * 920 / 127)) >> 16;
        return hz < 1000u ? put_u(s, hz) : put_s(put_x10(s, (hz + 50u) / 100u), "K");
    }
    if (!v) return put_s(s, "OFF");
    if (k == HX_EXCITE && t < NT) {
        *s++ = 'S', *s++ = (char)('1' + sp_slot(trk[t].p[ENG_SAMPLE])), *s++ = ' ';
        if (!smp[sp_slot(trk[t].p[ENG_SAMPLE])].ready) return put_s(s, "EMPTY");
    }
    return put_pc(s, v);
}
static char *put_ms(char *s, uint32_t q16)      /* a time, ms in Q16: "5 ms", "120 ms", "1.5 s", "12 s" */
{
    uint32_t ms = (q16 + 32768u) >> 16;
    if (ms < 995u) return put_s(put_u(s, ms), " ms");
    if (ms < 10000u) return put_s(put_x10(s, (ms + 50u) / 100u), " s");
    return put_s(put_u(s, (ms + 500u) / 1000u), " s");
}

/* the pages (the control map): each with its button, its knobs' names, built or not, the track's own or not. A button's
 * tap opens its first page, again the next (round); SYSTEM is HOME's, held */
enum { PG_SOUND, PG_SOURCE, PG_ENV, PG_LFO, PG_SCALE, PG_CHORD, PG_SONG, PG_HOME, PG_MIX1, PG_MIX2, PG_SYSTEM,
       PG_SYS2, PG_SOUNDS, PG_PROJECTS, PG_ARP, PG_GRID, PG_PATTERN, PG_TAPE, PG_GRAIN, PG_DELAY, PG_SPACE, PG_PERFORM,
       PG_TRACK, PG_FMALGO, PG_FMOP, PG_DRONE, PG_MASTER, PG_DRIVE, PG_SYS3, PG_LOOP, PG_AIR, PG_JIEHKKI, PG_RUOHCAT, PG_JAHKI, PG_ENV2, PG_SYS4, PG_TIDE, PG_DRIFT, PG_NET, NPAGE };   /* (the newer last: MIDI LEARN's links keep the pages' numbers they
                                                 * have; in their button's round by pg_key. TRACK: gone in step 25, its
                                                 * number kept: sys_load moves its links onto HOME) */
typedef struct {
    const char *name;
    uint8_t btn, built, own, cyc;               /* its button (BTN_); built; the track's own (the header names it); in
                                                 * the button's round */
    const char *knob[4];
} page_t;
static const page_t PAGES[NPAGE] = {
    {"SOUND", BTN_EDIT, 1, 1, 1, {"", "", "", ""}},   /* (the source's names) */
    {"SOURCE", BTN_EDIT, 1, 1, 1, {"SOURCE", "LATCH", "MORPH", ""}},
    {"ENV", BTN_ENV, 1, 1, 1, {"ATTACK", "DECAY", "SUSTAIN", "RELEASE"}},
    {"LFO", BTN_LFO, 1, 1, 1, {"RATE", "DEPTH", "DESTINATION", "SHAPE"}},
    {"SCALE", BTN_SEL, 1, 0, 1, {"ROOT", "SCALE", "SUOKNA", ""}},   /* (2.0: the tuning, scale.c; North Sami
                                                 * Šuokŋa: a tone, its sound) */
    {"CHORD", BTN_SEL, 1, 0, 1, {"CHORD TYPE", "VOICING", "", ""}},
    {"SONG", BTN_GLO, 1, 0, 1, {"SECTION", "PATTERN", "REPEATS", "MODE"}},
    {"HOME", BTN_HOME, 1, 1, 1, {"BORGA", "CUTOFF", "WARP", "DIST"}},   /* (the track's: (2.2.1) DRONE's BORGA, its
                                                 * filter, WARP (chaos.c), DISTANCE; after FM1 Dark's four, Drift, tone,
                                                 * Grit, Distance: VOLUME is MIXER 1's LEVEL, MORPH on SOURCE; its sound's
                                                 * name in the header) */
    {"MIXER 1", BTN_HOME, 1, 1, 1, {"LEVEL", "DLY SEND", "REV SEND", "GRAIN SEND"}},
    {"MIXER 2", BTN_HOME, 1, 1, 1, {"PAN", "TYPE", "POS", "RESONANCE"}},   /* (the track filter's TYPE and POS;
                                                 * its RESONANCE, HOME's before 1.3) */
    {"SYSTEM", BTN_HOME, 1, 0, 0, {"COLOUR", "MIDI CHANNEL", "TUNE", "SCREEN OFF"}},   /* (HOME held; HOME again: */
    {"SYSTEM 2", BTN_HOME, 1, 0, 0, {"MIDI LEARN", "SEQ MIDI OUT", "SAMPLES", "CLOCK"}},       /* SYSTEM 2, SYSTEM 3, and
                                                 * back) */
    {"SOUNDS", BTN_SAVE, 1, 0, 1, {"SLOT", "CATEGORY", "TYPE", "ACTION"}},
    {"PROJECTS", BTN_SAVE, 1, 0, 1, {"SLOT", "CATEGORY", "TYPE", "ACTION"}},
    {"ARP", BTN_ARP, 1, 1, 1, {"MODE", "RATE", "OCTAVES", "GATE"}},
    {"GRID", BTN_SEQ, 1, 1, 1, {"NOTE", "CHANCE", "RATCHET", "LENGTH"}},
    {"PATTERN SETTINGS", BTN_SEQ, 1, 1, 1, {"STEPS", "DIVISION", "SWING", "PLAY MODE"}},
    {"TAPE", BTN_FX, 1, 0, 1, {"WOW", "SATURATION", "TONE", "HISS"}},
    {"GRAIN", BTN_FX, 1, 0, 1, {"SIZE", "DENSITY", "SCATTER", "MIX"}},
    {"DELAY", BTN_FX, 1, 0, 1, {"TIME", "FEEDBACK", "WEAR", "MIX"}},
    {"SPACE", BTN_FX, 1, 0, 1, {"SIZE", "DAMP", "MIX", "PRE-DELAY"}},
    {"PERFORM", BTN_FX, 1, 0, 0, {"FILT", "REV", "ECHO", "PITCH"}},   /* (FX held ~0.3 s: the tricks; its slabs show
                                                 * them, its knobs do nothing) */
    {"TRACK", BTN_HOME, 0, 1, 0, {"", "", "", ""}},   /* (gone: its knobs on HOME) */
    {"FM ALGO", BTN_EDIT, 1, 1, 1, {"ALGO", "FEEDBACK", "OP", "FINE"}},   /* (an FM track's: its own patch, fm.c) */
    {"FM OP", BTN_EDIT, 1, 1, 1, {"RATIO", "LEVEL", "ATTACK", "DECAY"}},  /* (the operator OP selects) */
    {"DRONE", BTN_LFO, 1, 1, 1, {"BORGA", "STOARBMA", "GOHCCAT", "LATCH"}},   /* (Arctic Scream p0larpatch: LFO's
                                                 * second; the walks, the tension, its time (drone.c); LATCH as
                                                 * SOURCE's) */
    {"MASTER", BTN_FX, 1, 0, 1, {"CUTOFF", "RESONANCE", "TYPE", "POSITION"}},   /* (FX's 5th and 6th, master.c) */
    {"DRIVE", BTN_FX, 1, 0, 1, {"AMOUNT", "TYPE", "TONE", "MIX"}},
    {"SYSTEM 3", BTN_HOME, 1, 0, 0, {"LATCH", "USB", "MOD", "PICTURE"}},   /* (a NEW project's tracks' LATCH) */
    {"LOOP", BTN_EDIT, 1, 1, 1, {"GATE", "BLOOM", "LOWCUT", "EXCITE"}},   /* (1.4: a HOWL track's, after SOUND: its
                                                 * loop's GATE, BLOOM, LOWCUT and EXCITE, howl.c) */
    {"AIR", BTN_FX, 1, 0, 1, {"PING", "SHIMMR", "", ""}},
    {"JIEHKKI", BTN_LFO, 1, 0, 1, {"LENGTH", "DRIFT", "RUOHCAT", "START"}},   /* (2.0: LFO's third, after DRONE: a
                                                 * piece on its own, jiehkki.c; North Sami: a glacier, to creak) */
    {"RUOHCAT", BTN_LFO, 1, 0, 1, {"AMOUNT", "SAMPLE", "SHARE", "VARY"}},   /* (2.0: LFO's fourth: RUOHCAT with
                                                 * your samples among its sounds, jiehkki.c) */
    {"JAHKI", BTN_LFO, 1, 0, 1, {"YEAR", "SEASON", "DEPTH", "SKY"}},   /* (2.2: LFO's fifth: the year, year.c) */
    {"ENV 2", BTN_ENV, 1, 1, 1, {"LOOP", "ONSET", "SPREAD", "DETUNE"}},
    {"SYSTEM 4", BTN_HOME, 1, 0, 0, {"SOUND", "HELP", "TOUCH", ""}},
    {"TIDE", BTN_LFO, 1, 0, 1, {"TIDE", "DEPTH", "GUARD", "NOW"}},
    {"DRIFT", BTN_HOME, 1, 0, 1, {"AMOUNT", "PACE", "WANDER", "DISTANCE"}},
    {"NETWORK", BTN_HOME, 1, 0, 0, {"WIFI", "LINK", "BLUETOOTH", ""}},   /* (2.1.9: HOME held, after SYSTEM 4: net.c) */   /* (2.1.8: HOME's fourth, after MIXER 2:
                                                 * the mix moving by itself, drift.c) */   /* (2.1.4: LFO's sixth: the tide, GUARD, tide.c) */   /* (2.2: after SYSTEM 3: the speaker's sound, the
                                                 * help on the screen) */   /* (2.2: ENV's second: the envelope looping,
                                                 * a note's wait, the voice steps, voices.c) */   /* (1.4: FX's last, after DRIVE: DELAY's PING-PONG
                                                 * (tape.c), SPACE's SHIMMER (hall.c)) */
};
static uint32_t pg_key(uint32_t p)              /* its place in its button's round */
{
    return p == PG_FMALGO || p == PG_LOOP ? PG_SOUND * 4u + 1u : p == PG_FMOP ? PG_SOUND * 4u + 2u : p * 4u;
}
static int pg_on(uint32_t p)                    /* in its button's round now (FM ALGO, FM OP: an FM track's only; LOOP:
                                                 * a HOWL track's) */
{
    int32_t e = clamp(trk[sel].eng, 0, NENG - 1);
    return PAGES[p].cyc && (p == PG_LOOP ? e == ENG_HOWL : (p != PG_FMALGO && p != PG_FMOP) || e == ENG_FM);
}
static volatile int32_t fm_op;                  /* FM ALGO's OP: the operator FINE and FM OP's knobs edit (0 = OP1) */
static const char *const BTN_NAME[14] = {"OCT-", "OCT+", "FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP",
                                         "SEQ", "PLAY", "REC"};
#define BTN_PAGES (1u << BTN_EDIT | 1u << BTN_ENV | 1u << BTN_LFO | 1u << BTN_SEL | 1u << BTN_GLO | 1u << BTN_HOME | \
                   1u << BTN_SAVE | 1u << BTN_ARP | 1u << BTN_SEQ | 1u << BTN_FX)   /* the buttons with pages */
#define BTN_HOLDS (1u << BTN_EDIT | 1u << BTN_SEL | 1u << BTN_GLO | 1u << BTN_HOME | 1u << BTN_SAVE | 1u << BTN_ARP | 1u << BTN_SEQ | \
                   1u << BTN_FX)                /* .. with a hold function: their page changes when let go */
static uint32_t page = PG_HOME;

static uint32_t next_page(uint32_t b)           /* button b tapped: its first page, or (on one of its) the next */
{
    uint32_t p, first = NPAGE, nx = NPAGE, on = PAGES[page].btn == b && pg_on(page);
    if (b == BTN_HOME && (page == PG_SYSTEM || page == PG_SYS2 || page == PG_SYS3 || page == PG_SYS4 || page == PG_NET))
        return page == PG_SYSTEM ? PG_SYS2 : page == PG_SYS2 ? PG_SYS3 : page == PG_SYS3 ? PG_SYS4 : page == PG_SYS4 ? PG_NET : PG_SYSTEM;
    for (p = 0; p < NPAGE; p++) {
        if (PAGES[p].btn != b || !pg_on(p)) continue;
        if (first == NPAGE || pg_key(p) < pg_key(first)) first = p;
        if (on && pg_key(p) > pg_key(page) && (nx == NPAGE || pg_key(p) < pg_key(nx))) nx = p;
    }
    return nx != NPAGE ? nx : first;
}

static uint32_t sel_eng(void) { return (uint32_t)clamp(trk[sel].eng, 0, NENG - 1); }
static const engine_t *sel_engine(void) { return ENGINES[sel_eng()]; }
static volatile int32_t grid_v[4];              /* GRID's knobs: the selected step's NOTE, CHANCE, RATCHET, LENGTH as
                                                 * int32 (the step holds bytes): read in by knob_param, out by grid_put */
static seq_step_t *grid_step(void)              /* the selected step of the selected track's pattern */
{
    return &seq[sel].pat[clamp(seq[sel].cur, 0, SEQ_NPAT - 1)].st[clamp(seq[sel].cursor, 0, SEQ_N - 1)];
}
static void grid_put(void)                      /* grid_v into the step (main loop; each value in its range) */
{
    seq_step_t *st = grid_step();
    st->note = (uint8_t)clamp(grid_v[0], 0, 127), st->chance = (uint8_t)clamp(grid_v[1], 0, 100);
    st->ratchet = (uint8_t)clamp(grid_v[2], 1, 4), st->len = (uint8_t)clamp(grid_v[3], 1, SEQ_N);
}
static volatile int32_t *knob_param(uint32_t pg, uint32_t k)   /* what KNOB k + 1 turns on page pg (0: nothing) */
{
    static volatile int32_t *const FX[4][4] = {{&tf_wow, &tf_sat, &tf_tone, &tf_hiss},
                                               {&ge_size, &ge_dens, &ge_scat, &ge_mix},
                                               {&dl_time, &dl_fb, &dl_wear, &dl_mix},
                                               {&rv_size, &rv_damp, &rv_mix, &rv_pre}};
    volatile int32_t *const MIX[4] = {&trk[sel].level, &trk[sel].dly, &trk[sel].rev, &trk[sel].grn};
    switch (pg) {
    case PG_SOUND: return &trk[sel].p[sel_eng()][k];
    case PG_SOURCE: return k == 0u ? &trk[sel].eng : k == 1u ? &trk[sel].latch : k == 2u ? &trk[sel].morph : 0;
    case PG_ENV: return &trk[sel].env[k];
    case PG_ENV2: return k == 0u ? &trk[sel].e_loop : k == 1u ? &trk[sel].e_onset : k == 2u ? &trk[sel].spread :
                         &trk[sel].detune;
    case PG_SONG: return k == 0u ? &song_sect : k == 1u ? &song_pat[clamp(song_sect, 0, SONG_N - 1)] :
                         k == 2u ? &song_rep[clamp(song_sect, 0, SONG_N - 1)] : &song_mode;
    case PG_LFO: return k == 0u ? &trk[sel].lfo_rate : k == 1u ? &trk[sel].lfo_depth : k == 2u ? &trk[sel].lfo_dest :
                        &trk[sel].lfo_shape;
    case PG_DRONE: return k == 0u ? &trk[sel].dr_borga : k == 1u ? &trk[sel].dr_storm : k == 2u ? &trk[sel].dr_rise :
                          &trk[sel].latch;
    case PG_SCALE: return k == 0u ? &sc_root : k == 1u ? &sc_scale : k == 2u ? &sc_tun : 0;
    case PG_CHORD: return k == 0u ? &trk[sel].ch_type : k == 1u ? &trk[sel].ch_voice : 0;
    case PG_ARP: return k == 0u ? &trk[sel].arp_mode : k == 1u ? &trk[sel].arp_rate : k == 2u ? &trk[sel].arp_oct :
                        &trk[sel].arp_gate;
    case PG_HOME: return k == 0u ? &trk[sel].dr_borga : k == 1u ? &trk[sel].cut : k == 2u ? &trk[sel].warp : &trk[sel].dist;
    case PG_MIX1: return MIX[k];
    case PG_MIX2: return k == 0u ? &trk[sel].pan : k == 1u ? &trk[sel].ftype : k == 2u ? &trk[sel].fpos : &trk[sel].res;
    case PG_FMALGO: return k == 0u ? &trk[sel].fm_alg : k == 1u ? &trk[sel].fm_fb : k == 2u ? &fm_op :
                           &trk[sel].fmo[clamp(fm_op, 0, 5)][FO_FINE];
    case PG_FMOP: return &trk[sel].fmo[clamp(fm_op, 0, 5)][k == 0u ? FO_RATIO : k == 1u ? FO_LEVEL : k == 2u ? FO_ATK : FO_DEC];
    case PG_TAPE: case PG_GRAIN: case PG_DELAY: case PG_SPACE: return FX[pg - PG_TAPE][k];
    case PG_MASTER: return k == 0u ? &mf_cut : k == 1u ? &mf_res : k == 2u ? &mf_type : &mf_pos;
    case PG_DRIVE: return k == 0u ? &dr_amt : k == 1u ? &dr_type : k == 2u ? &dr_tone : &dr_mix;
    case PG_GRID: {                             /* the selected step of the track's pattern (its copy: grid_put) */
        seq_step_t *st = grid_step();
        grid_v[0] = st->note, grid_v[1] = st->chance, grid_v[2] = st->ratchet, grid_v[3] = st->len;
        return &grid_v[k & 3u];
    }
    case PG_PATTERN: return k == 0u ? &seq[sel].steps : k == 1u ? &seq[sel].div : k == 2u ? &seq[sel].swing : &seq[sel].mode;
    case PG_SOUNDS: return k == 0u ? &sv_slot : k == 1u ? &sv_cat : k == 2u ? &sv_type : &sv_act;
    case PG_PROJECTS: return k == 0u ? &pj_slot : k == 3u ? &pj_act : 0;   /* (CATEGORY, TYPE: "-") */
    case PG_SYSTEM: return k == 0u ? &sy_col : k == 1u ? &sy_mch : k == 2u ? &sy_tune : &sy_scr;
    case PG_SYS2: return k == 0u ? &sy_learn : k == 1u ? &sy_out : k == 2u ? &sy_fac : &sy_clk;
    case PG_SYS3: return k == 0u ? &sy_latch : k == 1u ? &sy_usb : k == 2u ? &sy_mod : &pc_mode;
    case PG_SYS4: return k == 0u ? &sy_snd : k == 1u ? &sy_help : k == 2u ? &sy_touch : 0;
    case PG_LOOP: return &trk[sel].hw_x[k & 3u];
    case PG_AIR: return k == 0u ? &dl_pp : k == 1u ? &rv_shim : 0;
    case PG_JIEHKKI: return k == 0u ? &jk_len : k == 1u ? &jk_drift : k == 2u ? &jk_ruo : &jk_go;
    case PG_RUOHCAT: return k == 0u ? &jk_ruo : k == 1u ? &ru_smp : k == 2u ? &ru_share : &ru_vary;
    case PG_JAHKI: return k == 0u ? &yr_len : k == 1u ? &yr_season : k == 2u ? &yr_depth : &yr_sky;
    case PG_TIDE: return k == 0u ? &td_mode : k == 1u ? &td_depth : k == 2u ? &td_guard : &td_now;
    case PG_DRIFT: return k == 0u ? &df_amt : k == 1u ? &df_pace : k == 2u ? &df_wand : &df_dist;
    case PG_NET: return k == 0u ? &nw_wifi : k == 1u ? &nw_link : k == 2u ? &nw_bt : 0;
    default: return 0;                          /* (not built yet: the knobs do nothing) */
    }
}
#ifdef APP_DRAW_APART
static volatile int32_t *knob_look(uint32_t pg, uint32_t k)   /* (APP_DRAW_APART) knob_param, only to read: GRID's step
                                                 * into a copy of its own, grid_v left to the sound's flow */
{
    static volatile int32_t grid_d[4];
    if (pg == PG_GRID) {
        seq_step_t *st = grid_step();
        grid_d[0] = st->note, grid_d[1] = st->chance, grid_d[2] = st->ratchet, grid_d[3] = st->len;
        return &grid_d[k & 3u];
    }
    return knob_param(pg, k);
}
#else
#define knob_look knob_param
#endif
static const char *knob_name(uint32_t pg, uint32_t k) { return pg == PG_SOUND ? sel_engine()->knob[k] : PAGES[pg].knob[k]; }
static int32_t knob_max(uint32_t pg, uint32_t k)
{
    static const int32_t GRID_MAX[4] = {127, 100, 4, SEQ_N}, PATT_MAX[4] = {SEQ_N, 7, 127, SEQ_NMODE - 1};
    return pg == PG_SOUND ? sel_engine()->max[k] : pg == PG_SOURCE ? (k == 2u ? 127 : k ? 1 : (int32_t)NENG - 1) :
           pg == PG_GRID ? GRID_MAX[k] : pg == PG_PATTERN ? PATT_MAX[k] :
           pg == PG_SOUNDS ? (k == 0u ? SND_N - 1 : k == 1u ? NCAT - 1 : k == 2u ? (int32_t)NENG : 2) :
           pg == PG_PROJECTS ? 3 : pg == PG_SCALE ? (k == 2u ? NTUNING - 1 : k ? NSCALE - 1 : 11) : pg == PG_CHORD ? (k ? NVOICING - 1 : NCHORD - 1) :
           pg == PG_ARP ? (k == 0u ? NARPMODE - 1 : k == 1u ? NARPRATE - 1 : k == 2u ? 4 : 100) :
           pg == PG_LFO ? (k == 0u ? 127 : k == 1u ? 100 : k == 2u ? NLFODEST - 1 : NLFOSHAPE - 1) :
           pg == PG_DRONE ? (k < 2u ? 100 : k == 2u ? DR_NRISE - 1 : 1) : pg == PG_HOME && k == 0u ? 100 :
           pg == PG_JIEHKKI ? (k == 0u ? JK_NLEN - 1 : k == 3u ? JK_ALWAYS : 100) : pg == PG_RUOHCAT ? (k == 1u ? RU_NSMP - 1 : 100) :
           pg == PG_JAHKI ? (k == 0u ? YR_NLEN - 1 : k == 1u ? YR_NS - 1 : k == 2u ? 100 : 1) :
           pg == PG_TIDE ? (k == 0u ? TD_NMODE - 1 : k == 3u ? 1 : 100) : pg == PG_DRIFT ? 100 : pg == PG_NET ? (k == 0u ? NNW - 1 : 1) :
           pg == PG_ENV2 ? (k == 0u ? NELOOP - 1 : 100) :
           pg == PG_SONG ? (k == 0u ? SONG_N - 1 : k == 1u ? SONG_END : k == 2u ? 16 : NSONGMODE - 1) :
           pg == PG_SYSTEM ? (k == 0u ? 4 : k == 1u ? MCH_MAX : k == 2u ? 50 : NSCR - 1) : pg == PG_SYS2 ? (k == 3u ? CK_N - 1 : k ? 1 : 2) :
           pg == PG_SYS3 ? (k == 1u ? (int32_t)USB_KMAX : k == 3u ? NPC - 1 : 1) : pg == PG_SYS4 ? (k == 1u ? 1 : 2) :
           pg == PG_FMALGO ? (k == 0u ? 31 : k == 1u ? 7 : k == 2u ? 5 : 99) :
           pg == PG_FMOP ? (k ? 99 : 31) : pg == PG_MIX2 ? (k == 1u ? NFTYPE - 1 : k == 2u ? 1 : 127) :
           pg == PG_MASTER ? (k == 2u ? NFTYPE - 1 : k == 3u ? NMPOS - 1 : 127) :
           pg == PG_DRIVE && k == 1u ? NDTYPE - 1 : 127;
}
static int32_t knob_min(uint32_t pg, uint32_t k)   /* (RATCHET, LENGTH, STEPS, OCTAVES: from 1; GATE from 10 %) */
{
    if (pg == PG_ARP && k >= 2u) return k == 2u ? 1 : 10;
    if (pg == PG_SONG && k == 2u) return 1;     /* (REPEATS from 1) */
    if (pg == PG_SYSTEM && k == 2u) return -50; /* (TUNE: -50 .. +50 cents) */
    return (pg == PG_GRID && k >= 2u) || (pg == PG_PATTERN && k == 0u);
}
static char *lfo_rate_text(char *s, int32_t v, const char *sp)   /* RATE: "20 S", "2.5 S" a cycle; "4.0 HZ" (sp: " ",
                                                 * or "" on a slab) */
{
    uint32_t q = lfo_hz_q16(v), ms = 3932160000u / q, f10 = q / 393216u;   /* (60 s x 65536 / q; 10 / 60 x q / 65536) */
    if (ms >= 9950u) return put_s(put_s(put_u(s, (ms + 500u) / 1000u), sp), "S");
    if (ms >= 995u) return put_s(put_s(put_x10(s, (ms + 50u) / 100u), sp), "S");
    return put_s(put_s(put_x10(s, f10), sp), "HZ");
}
static const char *lfo_dest_name(int32_t d)     /* DESTINATION: its name (a knob: the track's source's now) */
{
    d = clamp(d, 0, NLFODEST - 1);
    return d >= LD_K1 && d <= LD_K4 ? knob_name(PG_SOUND, (uint32_t)(d - LD_K1)) : LFO_DEST_NAME[d];
}
static const char *const COL_NAME[5] = {"ICE", "AURORA", "VIOLET", "PLASMA", "MONO"};   /* SYSTEM: COLOUR */
static const char *const SCR_NAME[NSCR] = {"NEVER", "1 MIN", "5 MIN", "15 MIN", "30 MIN", "GUOVSSAHAS",
                                                 "GOVVA", "GUOVSAGIS", "BARRU"};   /* SCREEN OFF */
static const char *const LEARN_NAME[3] = {"OFF", "LEARN", "CLEAR ALL"};   /* SYSTEM 2: MIDI LEARN */
static char *mch_text(char *s, int32_t v)       /* MIDI CHANNEL: "1-4" .. "13-16", "ALL > SEL", "CH 1 > SEL" .. */
{
    if (v > MCH_ALL) return put_s(put_u(put_s(s, "CH "), (uint32_t)(v - MCH_ALL)), " > SEL");
    if (v == MCH_ALL) return put_s(s, "ALL > SEL");
    return put_u(put_s(put_u(s, (uint32_t)v + 1u), "-"), (uint32_t)v + 4u);
}
static char *hz_text(char *s, int32_t v, int32_t ty)   /* a filter's CUTOFF (0..127): "880", "2.4K", "12K"; "OPEN"
                                                 * where its TYPE (FT_) lets everything through: LP's top, HP's bottom */
{
    uint32_t hz = CUTOFF_HZ[clamp(v, 0, 127)];
    if (ty == FT_LP ? v >= 127 : ty == FT_HP && v <= 0) return put_s(s, "OPEN");
    if (hz < 1000u) return put_u(s, hz);
    if (hz < 10000u) return put_s(put_x10(s, (hz + 50u) / 100u), "K");
    return put_s(put_u(s, (hz + 500u) / 1000u), "K");
}
static char *tone_text(char *s, int32_t v)      /* TAPE's TONE: its low-pass corner, darker as it turns: "OPEN" (0), "9.8K",
                                                 * "880", "400" */
{
    uint32_t hz = TF_TONE_HZ[clamp(v, 0, 127)];
    if (!hz || hz >= 20000u) return put_s(s, "OPEN");
    if (hz < 1000u) return put_u(s, hz);
    if (hz < 10000u) return put_s(put_x10(s, (hz + 50u) / 100u), "K");
    return put_s(put_u(s, (hz + 500u) / 1000u), "K");
}
static char *tempo_text(char *s, const char *pre)   /* the tempo: pre "120"; a MIDI clock's: "EXT 120.4", "EXT"
                                                 * (not measured yet: its first beat) */
{
    if (ck_mode == CK_LINK) return put_u(put_s(s, ck_ext ? "LINK " : pre), (uint32_t)clamp(seq_bpm, 20, 300));   /* (2.1.9) */
    if (!ck_ext) return put_u(put_s(s, pre), (uint32_t)clamp(seq_bpm, 20, 300));
    s = put_s(s, "EXT");
    return ck_bpm10 ? put_x10(put_s(s, " "), ck_bpm10) : s;
}
static char *tune_text(char *s, int32_t v)      /* TUNE: "+00", "-12" */
{
    s[0] = v < 0 ? '-' : '+', v = v < 0 ? -v : v;
    s[1] = (char)('0' + v / 10 % 10), s[2] = (char)('0' + v % 10), s[3] = 0;
    return s + 3;
}
static char *usb_db(char *s, int32_t v, const char *sp)   /* USB LEVEL: "-12DB" .. "+24DB" (sp between), (2.2) " SPK
                                                 * OFF" after it on 7 .. 13; returns s */
{
    int32_t u = clamp(v, 0, (int32_t)USB_KMAX), d = ((int32_t)usb_lv(u) - (int32_t)USB_L0) * 6;
    char *e = s;
    if (d) *e++ = d < 0 ? '-' : '+';
    e = put_s(put_s(put_u(e, (uint32_t)(d < 0 ? -d : d)), sp), "DB");
    if (u > (int32_t)USB_LMAX) put_s(e, " SPK OFF");
    return s;
}
static void knob_text(uint32_t pg, uint32_t k, char *s)   /* knob k's value on page pg, as the screen shows it */
{
    volatile int32_t *p = knob_look(pg, k);
    int32_t v = p ? *p : 0;
    uint32_t i;
    *s = 0;
    if (!PAGES[pg].built) {                     /* (its knobs named, nothing behind them yet) */
        if (PAGES[pg].knob[k][0]) put_s(s, "NOT BUILT YET");
        return;
    }
    switch (pg) {
    case PG_SOUND: sel_engine()->text(trk[sel].p[sel_eng()], k, s); return;
    case PG_SOURCE:
        if (k == 0u) put_s(s, sel_engine()->name);
        else if (k == 1u) put_s(s, v ? "ON" : "OFF");
        else if (k == 2u) put_pc(s, v);
        return;
    case PG_ENV:                                /* (as env_coef: ms, Q16) */
        v = clamp(v, 0, 127);
        if (k == 0u) put_ms(s, pow2_q16(v * 20));
        else if (k == 1u) put_ms(s, 10u * pow2_q16(v * 15));
        else if (k == 2u) put_pc(s, v);
        else put_ms(s, 10u * pow2_q16((v * 33) >> 1));
        return;
    case PG_SCALE: if (k < 2u) put_s(s, k ? SC_NAME[clamp(v, 0, NSCALE - 1)] : SC_NOTE[clamp(v, 0, 11)]); return;
    case PG_CHORD: if (k < 2u) put_s(s, k ? VC_NAME[clamp(v, 0, NVOICING - 1)] : CH_SHORT[clamp(v, 0, NCHORD - 1)]); return;
    case PG_SONG:
        if (k == 0u || k == 2u) put_u(s, (uint32_t)v + (k ? 0u : 1u));
        else if (k == 1u) put_s(s, v >= SONG_END ? "END" : v == 0 ? "A" : v == 1 ? "B" : v == 2 ? "C" : "D");
        else put_s(s, SONG_MODE_NAME[clamp(v, 0, NSONGMODE - 1)]);
        return;
    case PG_LFO:
        if (k == 0u) lfo_rate_text(s, v, " ");
        else if (k == 1u) put_s(put_u(s, (uint32_t)clamp(v, 0, 100)), " %");
        else if (k == 2u) put_s(s, lfo_dest_name(v));
        else put_s(s, LFO_SHAPE_NAME[clamp(v, 0, NLFOSHAPE - 1)]);
        return;
    case PG_DRONE:
        if (k < 2u) put_s(put_u(s, (uint32_t)clamp(v, 0, 100)), " %");
        else if (k == 2u) dr_rise_text(s, v, " ");
        else put_s(s, v ? "ON" : "OFF");
        return;
    case PG_ARP:
        if (k == 0u) put_s(s, ARP_MODE_NAME[clamp(v, 0, NARPMODE - 1)]);
        else if (k == 1u) put_s(s, ARP_RATE_NAME[clamp(v, 0, NARPRATE - 1)]);
        else put_s(put_u(s, (uint32_t)v), k == 3u ? " %" : "");
        return;
    case PG_HOME: if (k == 0u) { put_s(put_u(s, (uint32_t)clamp(v, 0, 100)), " %"); return; }   /* (BORGA) */
        put_pc(s, v); return;
    case PG_MIX1: put_pc(s, v); return;
    case PG_MIX2:
        if (k == 1u) { put_s(s, FT_NAME[clamp(v, 0, NFTYPE - 1)]); return; }
        if (k == 2u) { put_s(s, v ? "POST" : "PRE"); return; }
        if (k == 3u) { put_pc(s, v); return; }
        if (k) return;
        if (v == 64) { put_s(s, "C"); return; }
        put_u(put_s(s, v < 64 ? "L " : "R "), (uint32_t)(v < 64 ? 64 - v : v - 64));
        return;
    case PG_TAPE: if (k == 2u) tone_text(s, v); else put_pc(s, v); return;   /* (TONE: its corner, as CUTOFF) */
    case PG_LOOP: hx_text(s, k, v, sel); return;
    case PG_AIR: if (v <= 0) put_s(s, "OFF"); else put_pc(s, v); return;
    case PG_JIEHKKI:                            /* (2.0) LENGTH, DRIFT, RUOHCAT, START */
        if (k == 0u) put_s(s, JK_LEN_NAME[clamp(v, 0, JK_NLEN - 1)]);
        else if (k < 3u) put_s(put_u(s, (uint32_t)clamp(v, 0, 100)), " %");
        else put_s(s, v >= JK_ALWAYS ? "ALWAYS" : v ? "ON" : "OFF");   /* (2.2: ALWAYS) */
        return;
    case PG_SYS4:                               /* (2.2) SOUND, HELP */
        put_s(s, k == 0u ? (v == 2 ? "SPEAKER" : v ? "HEADPHONES" : "AUTO") : k == 2u ? (v == 2 ? "VEL+PRESS" : v ? "VELOCITY" : "OFF") :
              v ? "ON" : "OFF");
        return;
    case PG_SYS3:                               /* (2.1: its PICTURE; the others as the slabs say them, ui.c) */
        if (k == 3u) { put_s(s, PC_NAME[clamp(v, 0, NPC - 1)]); return; }
        if (k == 1u) { usb_db(s, v, " "); return; }
        put_s(s, k == 2u ? (v ? "ON" : "OFF") : v ? "ALWAYS OFF" : "FROM SOUND");
        return;
    case PG_ENV2:                               /* (2.2) LOOP, ONSET, SPREAD, DETUNE */
        if (k == 0u) put_s(s, EL_NAME[clamp(v, 0, NELOOP - 1)]);
        else if (k == 1u) put_ms(s, (uint32_t)clamp(v, 0, 100) * 80u << 16);
        else put_s(put_u(s, (uint32_t)clamp(v, 0, 100)), " %");
        return;
    case PG_RUOHCAT:                            /* (2.0) AMOUNT, SAMPLE, SHARE, VARY */
        if (k == 1u) put_s(s, RU_SMP_NAME[clamp(v, 0, RU_NSMP - 1)]);
        else put_s(put_u(s, (uint32_t)clamp(v, 0, 100)), " %");
        return;
    case PG_NET:                                /* (2.1.9) WIFI, LINK, BLUETOOTH */
        put_s(s, k == 0u ? NW_NAME[clamp(v, 0, NNW - 1)] : v ? "ON" : "OFF");
        return;
    case PG_DRIFT:                              /* (2.1.8) AMOUNT, PACE, WANDER, DISTANCE */
        if (k == 0u && v <= 0) put_s(s, "OFF");
        else put_s(put_u(s, (uint32_t)clamp(v, 0, 100)), " %");
        return;
    case PG_TIDE:                               /* (2.1.4) TIDE, DEPTH, GUARD, NOW */
        if (k == 0u) put_s(s, TD_NAME[clamp(v, 0, TD_NMODE - 1)]);
        else if (k == 3u) put_s(s, v ? "OUT" : "IN");
        else put_s(put_u(s, (uint32_t)clamp(v, 0, 100)), " %");
        return;
    case PG_JAHKI:                              /* (2.2) YEAR, SEASON, DEPTH, SKY */
        if (k == 0u) put_s(s, YR_LEN_NAME[clamp(v, 0, YR_NLEN - 1)]);
        else if (k == 1u) put_s(s, YR_NAME[clamp(v, 0, YR_NS - 1)]);
        else if (k == 2u) put_s(put_u(s, (uint32_t)clamp(v, 0, 100)), " %");
        else put_s(s, v ? "ON" : "OFF");
        return;
    case PG_MASTER:
        if (k == 0u) hz_text(s, v, mf_type);
        else if (k == 2u) put_s(s, FT_NAME[clamp(v, 0, NFTYPE - 1)]);
        else if (k == 3u) put_s(s, MP_NAME[clamp(v, 0, NMPOS - 1)]);
        else put_pc(s, v);
        return;
    case PG_DRIVE:
        if (k == 1u) put_s(s, DT_NAME[clamp(v, 0, NDTYPE - 1)]);
        else if (k == 2u && v >= 127) put_s(s, "OPEN");
        else put_pc(s, v);
        return;
    case PG_GRAIN:
        switch (k) {
        case 0: put_s(put_u(s, (pow2_q16(clamp(v, 0, 127) * 8) * 10u + 32768u) >> 16), " ms"); return;
        case 1: i = gr_iv(v); put_s(put_u(s, (44100u + i / 2u) / (i ? i : 1u)), " /s"); return;
        default: put_pc(s, v); return;
        }
    case PG_DELAY:
        switch (k) {
        case 0: put_s(put_u(s, DL_MS[clamp(v, 0, 127)]), " ms"); return;
        case 1: put_s(put_u(s, ((uint32_t)(v <= 100 ? v * 284 : 28400 + (v - 100) * 769) * 100u + 16384u) / 32768u), "%");
            return;                             /* the loop's gain: past 100, to 150 (tape.c) */
        case 3: put_pc(s, v); return;
        default: put_u(s, (uint32_t)v); return;
        }
    default:                                    /* SPACE */
        switch (k) {
        case 0: if (v >= RV_INF) put_s(s, "INF"); else put_s(put_x10(s, RV_RT60_X10[clamp(v, 0, 126)]), " s"); return;
        case 2: put_pc(s, v); return;
        case 3: put_s(put_u(s, ((uint32_t)v * 250u + 63u) / 127u), " ms"); return;
        default: put_u(s, (uint32_t)v); return;
        }
    }
}

static int same(const char *a, const char *b)
{
    while (*a && *a == *b) a++, b++;
    return *a == *b;
}

static int hd_warn(const char *m)              /* (1.5) a message that says something did not happen: the screen
                                                 * reader hears it whole */
{
    static const char *const W[] = {"NOT ", "NOTHING", "EMPTY", "STOP AND", "CPU FULL", "SAVE ERROR", "NO "};
    uint32_t i, j;
    for (i = 0; i < sizeof W / sizeof W[0]; i++) {
        for (j = 0; W[i][j] && m[j] == W[i][j]; j++) {}
        if (!W[i][j]) return 1;
    }
    return 0;
}
static void hd_say(const char *m)               /* the header says m a moment (cut to what hd_msg holds); (1.5) and
                                                 * the screen reader, at once */
{
    uint32_t i;
    ann_say(m, 0, ANN_NOW | (hd_warn(m) ? ANN_KEEP : 0u));
    for (i = 0; m[i] && i < sizeof hd_msg - 1u; i++) hd_msg[i] = m[i];
    hd_msg[i] = 0;
    hd_until = fm1_ms + 1500u;
}

/* GENERATE's keys, FX held: the black keys from F#2 (Arctic Scream's keys; BK's): T1 .. T4's tapped (let go, no
 * other key pressed meanwhile): on, off; D#3 MODE, F#3 OCTAVE down, G#3 up, A#3 RANGE: for the tracks' keys held, none
 * held: all four (the same for all: the first one's next) */
static const uint8_t BK[8] = {1, 3, 5, 8, 10, 13, 15, 17};
static uint8_t gen_kd, gen_ku;                  /* the tracks' keys down (FX held), used with another (bit t) */
static int32_t gen_bk(uint32_t k)               /* key k: GENERATE's key (BK's), -1 none */
{
    int32_t i;
    for (i = 0; i < 8 && BK[i] != k; i++)
        ;
    return i < 8 ? i : -1;
}
static void gen_key(uint32_t b)                 /* FX held + BK[b] (4 .. 7) pressed: MODE, OCTAVE -, +, RANGE */
{
    uint32_t m = gen_kd & 15u ? gen_kd & 15u : 15u, f, t;
    char s[24], *e = s;
    for (f = 0; !(m >> f & 1u); f++)
        ;
    if (gen_kd & 15u)                           /* (who: "T2", "T1 T3", "ALL") */
        for (t = 0; t < NT; t++) {
            if (m >> t & 1u) e = put_u(put_s(e, e == s ? "T" : " T"), t + 1u);
        }
    else e = put_s(e, "ALL");
    {                                           /* (the first one's next, for all of them) */
        uint8_t md = (uint8_t)((gen_md[f] + 1u) % NGM), rg = (uint8_t)(clamp(gen_rg[f], 1, 3) % 3 + 1);
        int8_t oc = (int8_t)clamp(gen_oc[f] + (b == 6u ? 1 : -1), -3, 3);
        for (t = 0; t < NT; t++) {
            if (!(m >> t & 1u)) continue;
            if (b == 4u) gen_md[t] = md;
            else if (b == 7u) gen_rg[t] = rg;
            else gen_oc[t] = oc;
        }
    }
    if (b == 4u) put_s(put_s(e, " "), GM_NAME[gen_md[f] % NGM]);
    else if (b == 7u) put_s(put_u(put_s(e, " RANGE "), gen_rg[f]), " OCT");
    else {
        e = put_s(e, gen_oc[f] > 0 ? " OCT +" : gen_oc[f] < 0 ? " OCT -" : " OCT ");
        put_u(e, (uint32_t)(gen_oc[f] < 0 ? -gen_oc[f] : gen_oc[f]));
    }
    gen_ku |= (uint8_t)(gen_kd & 15u);          /* (the tracks' keys held: used, not switched when let go) */
    hd_say(s);
}
static int sv_shown(uint32_t i)                 /* SOUNDS: slot i in TYPE's list (ALL: every slot; a source: its sounds) */
{
    const uint8_t *r = snd_rec(i);
    return !sv_type || (r && r[3] == (uint32_t)sv_type - 1u);
}
static void sv_step(int32_t d)                  /* SOUNDS: SLOT d places on in TYPE's list */
{
    int32_t i = clamp(sv_slot, 0, SND_N - 1), k;
    if (!sv_shown((uint32_t)i)) d = d ? d : 1;
    for (; d; d += d > 0 ? -1 : 1)
        for (k = 0; k < (int32_t)SND_N; k++) {
            i = d > 0 ? (i + 1 < (int32_t)SND_N ? i + 1 : (int32_t)SND_N - 1) : (i > 0 ? i - 1 : 0);
            if (sv_shown((uint32_t)i) || i == 0 || i == (int32_t)SND_N - 1) break;
        }
    sv_slot = i;
}
static void brw_at(uint32_t t, const uint8_t *r)   /* PRESETS: track t's place, at sound r (its CATEGORY, its list) */
{
    uint32_t k;
    brw_cat[t] = r[1], trk_nm[t][0] = 0;
    for (k = 0; cat_item(r[1], k); k++)
        if (cat_item(r[1], k) == r) { brw_pos[t] = (int32_t)k; return; }
}
static void brw_find(void)                      /* (2.1.6) after power-on or a slot: each track's place in PRESETS
                                                 * found again, its sound one of the lists' as it is (source, the four,
                                                 * ENV): its name on HOME, the next turn from there; else none (the turn
                                                 * from ICE WRAITH's place: presets_turn) */
{
    uint32_t t, c, k, j;
    const uint8_t *r;
    for (t = 0; t < NT; t++)
        for (c = 0; c < NCAT && brw_pos[t] < 0; c++)
            for (k = 0; (r = cat_item(c, k)) != 0 && brw_pos[t] < 0; k++) {
                uint32_t e = r[3] < NENG ? r[3] : 0u;
                if (e != (uint32_t)trk[t].eng) continue;
                for (j = 0; j < 4u && trk[t].p[e][j] == clamp(r[4 + j], 0, ENGINES[e]->max[j]) && trk[t].env[j] == r[8 + j]; j++)
                    ;
                if (j == 4u) brw_at(t, r);
            }
}
static const char *const PL_SND[NT] = {"SARVVIS", "GODDI", "LUOVOS", "EALLU"};
static const uint8_t PL_NOTE[NT] = {57, 64, 69, 52};   /* (A3, E4, A4, E3 on the keys: heard at 55, 82, 220,
                                                 * 165 Hz; an octave lower, SARVVIS's sub fell to 27 Hz: a rattle) */
#define PL_ID 220u                              /* the drones' origin (lat_id): PL_ID + t */
static uint8_t pl_held;                         /* (the four drones PLAY holds) */
static const uint8_t *snd_named(const char *n)  /* a factory sound by its name, or 0 */
{
    uint32_t i, j;
    for (i = 0; i < SND_NFACT; i++) {
        for (j = 0; n[j] && n[j] == SND_FNAME[i][j]; j++)
            ;
        if (!n[j] && !SND_FNAME[i][j]) return SND_FACTORY[i];
    }
    return 0;
}
static void snd_default(void)                   /* the four tracks at first power-on and NEW (2.2.1): DEEP's four drones,
                                                 * SARVVIS, GODDI, LUOVOS, EALLU on T1 .. T4, so PLAY sounds all four at
                                                 * once (one missing: SND_DEFAULT, ICE WRAITH), each name shown */
{
    uint32_t t;
    brw_forget();
    for (t = 0; t < NT; t++) {
        const uint8_t *r = snd_named(PL_SND[t]);
        if (!r) r = SND_FACTORY[SND_DEFAULT];
        snd_apply(r, t), brw_at(t, r);
    }
}
static void slot_do_save(uint32_t s)            /* the state into slot s (used: asked again first) */
{
    char m[24];
    if (slot_used(s) && !(ow_slot == (int32_t)s && fm1_ms < ow_until)) {
        ow_slot = (int32_t)s, ow_until = fm1_ms + 3000u;
        put_s(m, "AGAIN: OVERWRITE ");
        m[17] = (char)('A' + s), m[18] = 0;
        put_s(hd_msg, m), hd_until = ow_until;
        return;
    }
    ow_slot = -1;
    slot_save(s);
    as_force = 1;
    put_s(m, "SAVED "), m[6] = (char)('A' + s), m[7] = 0;
    hd_say(m);
}
static void slot_do_recall(uint32_t s)          /* slot s back: playing, at the next bar; stopped, now */
{
    char m[24];
    if (!slot_used(s)) { hd_say("EMPTY: NOT LOADED"); return; }
    if (playing) {                              /* (song record: at the pass's end, song.c) */
        seq_recall = (int32_t)s;
        char *e = put_s(m, song_rec == 2u ? "NEXT PASS: " : "NEXT BAR: ");
        e[0] = (char)('A' + s), e[1] = 0;
    } else {
        slot_recall(s);
        put_s(m, "LOADED "), m[7] = (char)('A' + s), m[8] = 0;
    }
    brw_forget();                               /* (the tracks' sounds the slot's now: no names) */
    hd_say(m);
}
static void sv_sound(uint32_t act, uint32_t i, uint32_t cat, uint32_t t)   /* SOUNDS: SAVE (1) or CLEAR (2), now */
{
    int rc = act == 1u ? snd_save(i, t, cat) : snd_clear(i);
    hd_say(rc ? "NOT DONE" : act == 1u ? "SAVED" : "CLEARED");
}
static void sv_do(void)                         /* OCT+ on a SAVE page: its ACTION */
{
    if (page == PG_SOUNDS) {
        uint32_t i = (uint32_t)clamp(sv_slot, 0, SND_N - 1);
        const uint8_t *r = snd_rec(i);
        if (sv_act == 0) {                      /* LOAD */
            if (!r) { hd_say("EMPTY: NOT LOADED"); return; }
            undo_take(UK_SND | sel, -1);
            snd_apply(r, sel);
            brw_at(sel, r);
            hd_say("LOADED");
        } else if (playing) {                   /* SAVE, CLEAR: the flash only while the sequencer stands (1.4.1: a voice
                                                 * sounding, a latched drone, no longer waits: the flash's ~50 ms gap) */
            sv_pend = sv_act, sv_pend_slot = i, sv_pend_cat = (uint32_t)clamp(sv_cat, 0, NCAT - 1), sv_pend_trk = sel;
            hd_say("SAVES ON STOP");
        } else
            sv_sound((uint32_t)sv_act, i, (uint32_t)clamp(sv_cat, 0, NCAT - 1), sel);
        return;
    }
    switch (clamp(pj_act, 0, 3)) {              /* PROJECTS */
    case 0: slot_do_recall((uint32_t)pj_slot & 3u); return;
    case 1: slot_do_save((uint32_t)pj_slot & 3u); return;
    case 2:
        if (!slot_used((uint32_t)pj_slot & 3u)) { hd_say("EMPTY: NOT ERASED"); return; }
        undo_take(UK_ONE | ++uk_n, pj_slot & 3);
        slot_erase((uint32_t)pj_slot & 3u);
        as_force = 1;
        hd_say("ERASED");
        return;
    default:
        undo_take(UK_ONE | ++uk_n, -1);
        project_new();
        snd_default();
        hd_say("NEW");
        return;
    }
}
/* PRESETS (not on SEQ's pages): the track's next / last sound in its CATEGORY (the factory's first, then the user's);
 * past the end, the next CATEGORY's */
/* (2.0) PRESETS on a sounding track, its source the same: the four knobs glide to the new sound's over PGL_MS, so a
 * drone turns into the next one instead of jumping (a new source: its notes cross over, restart_track). A knob turned
 * meanwhile is the hand's from then on */
#define PGL_MS 1500u
static int32_t pgl_from[NT][NPARAM], pgl_to[NT][NPARAM], pgl_set[NT][NPARAM];
static uint32_t pgl_t0[NT], pgl_on;               /* bit t * NPARAM + k: that knob gliding */
static void pgl_tick(uint32_t now)
{
    uint32_t t, k, u, b;
    for (t = 0; t < NT && pgl_on; t++)
        for (k = 0; k < NPARAM; k++) {
            volatile int32_t *p = &trk[t].p[clamp(trk[t].eng, 0, NENG - 1)][k];
            b = 1u << (t * NPARAM + k), u = now - pgl_t0[t];
            if (!(pgl_on & b)) continue;
            if (*p != pgl_set[t][k]) { pgl_on &= ~b; continue; }
            if (u >= PGL_MS) *p = pgl_to[t][k], pgl_on &= ~b;
            else *p = pgl_set[t][k] = pgl_from[t][k] + (pgl_to[t][k] - pgl_from[t][k]) * (int32_t)u / (int32_t)PGL_MS;
        }
}
static void pgl_load(const uint8_t *r, uint32_t t)   /* a sound into track t, PRESETS' way */
{
    int32_t e0 = trk[t].eng, was[NPARAM];
    uint32_t k, v, on = 0;
    for (k = 0; k < NPARAM; k++) was[k] = trk[t].p[clamp(e0, 0, NENG - 1)][k];
    pgl_on &= ~(((1u << NPARAM) - 1u) << (t * NPARAM));
    snd_apply(r, t);
    for (v = 0; v < NV; v++) on |= vc[v].trk == t && vc[v].stage != ST_OFF;
    if (trk[t].eng != e0 || !on) return;
    for (k = 0; k < NPARAM; k++)
        if (trk[t].p[e0][k] != was[k])
            pgl_from[t][k] = pgl_set[t][k] = was[k], pgl_to[t][k] = trk[t].p[e0][k], trk[t].p[e0][k] = was[k],
            pgl_on |= 1u << (t * NPARAM + k);
    pgl_t0[t] = fm1_ms;
}
#include "pictures.c"                           /* (2.1) a picture for every sound: HOME's card */
static void presets_turn(int32_t d)
{
    uint32_t c = (uint32_t)brw_cat[sel] % NCAT, tries;
    int32_t pos = brw_pos[sel];
    const uint8_t *r;
    char m[24];
    if (pos < 0) {                              /* (2.1.6: the track's sound not one of the lists' (a slot's, turned):
                                                 * from ICE WRAITH's place, the next DEEP's SARVVIS, not the list's top) */
        const uint8_t *a = SND_FACTORY[SND_DEFAULT];
        c = a[1];
        for (pos = 0; cat_item(c, (uint32_t)pos) && cat_item(c, (uint32_t)pos) != a; pos++)
            ;
    }
    for (; d; d += d > 0 ? -1 : 1) {
        tries = 0;
        if (d > 0) {
            for (pos++; pos >= (int32_t)cat_len(c); c = (c + 1u) % NCAT, pos = 0)
                if (++tries > NCAT) { hd_say("NO SOUNDS"); return; }
        } else {
            for (pos--; pos < 0; pos = (int32_t)cat_len(c) - 1) {
                if (++tries > NCAT) { hd_say("NO SOUNDS"); return; }
                c = (c + NCAT - 1u) % NCAT;
            }
        }
    }
    if (!(r = cat_item(c, (uint32_t)pos))) { hd_say("NO SOUNDS"); return; }
    undo_take(UK_SND | sel, -1);                /* (one undo for a whole browse) */
    pgl_load(r, sel);
    brw_cat[sel] = (int32_t)c, brw_pos[sel] = pos, trk_nm[sel][0] = 0;
    snd_rec_name(r, m);
    hd_say(m);
    pic_card(sel);                              /* (2.1) its picture on HOME a moment */
}
#include "shot.c"                               /* (2.1.4) ONE-SHOTS: GLO held + the keys it leaves free */
#include "help.c"                               /* (2.2) HELP: what a knob does, a line for a moment */
#include "ui.c"                                 /* the screens (after the concept designs) */
#include "reader.c"                             /* (1.5) the screen reader: what the screen shows, said */

static void set_source(int32_t e)               /* the selected track's source: its notes go over (a fade, then a new
                                                 * attack); each source keeps its own settings */
{
    e = clamp(e, 0, NENG - 1);
    if (e == ENG_WHEEL) e += e > trk[sel].eng ? 1 : -1;   /* (2.2.1: WHEEL gone: passed over) */
    if (e == trk[sel].eng)
        return;
    trk[sel].eng = e;
    nq_put(NQ_RESTART, sel, 0);
}
static void set_latch(int32_t on)               /* the selected track's LATCH; ON -> OFF releases its latched notes */
{
    on = on > 0;
    if (on == trk[sel].latch)
        return;
    if (!on)
        nq_put(NQ_RELEASE, sel, 0);
    trk[sel].latch = on;
}

/* a knob turned d detents (one main loop pass): faster, bigger steps (a slow turn: 1 a detent; a fast sweep: up to 8,
 * ~one turn for 0..127), never more than a sixteenth of its range a detent (a short range: 1). A jump of 8 or more in one
 * pass is a script's (host mode, the browser), not a hand's: as it is */
static int32_t enc_take(uint32_t e)             /* an encoder's detents (the screen dark: they only wake it) */
{
    int32_t d = fm1_enc_take(e) + mr_enc(e);   /* (2.2.1: and Big Knobs') */
    if (d) {
        static const uint8_t PO_ID[7] = {4, 5, 0, 1, 2, 3, 6};   /* (1.5.2) PANEL OUT's knob ids, by ENC_ */
        po_knob(PO_ID[e % 7u], d);
        t_hand = fm1_ms;
        if (scr_dark) scr_woke = 1, d = 0;
    }
    return d;
}
static int32_t enc_accel(uint32_t e, int32_t d, int32_t range)
{
    static uint32_t last[7];
    uint32_t dt = fm1_ms - last[e % 7u], ad = (uint32_t)(d < 0 ? -d : d), per, m;
    int32_t mx = range / 16;
    last[e % 7u] = fm1_ms;
    if (ad >= 8u || mx <= 1) return d;
    per = dt / ad;                              /* ms a detent */
    m = per >= 80u ? 1u : per >= 40u ? 2u : per >= 20u ? 4u : 8u;
    return d * (int32_t)(m < (uint32_t)mx ? m : (uint32_t)mx);
}
static void knob_step(uint32_t pg, uint32_t k, int32_t d)   /* KNOB k + 1 on page pg d steps on */
{
    volatile int32_t *p = knob_param(pg, k);
    int32_t lo = knob_min(pg, k), hi = knob_max(pg, k), old;
    if (!p) return;
    old = *p;
    if (pg == PG_SOUNDS && k == 0u) { sv_step(d); return; }   /* (SLOT: within TYPE's list) */
    if (pg == PG_GRID) undo_take(UK_STEP | sel << 8 | (uint32_t)seq[sel].cursor, -1);   /* (undo: a step's edit, */
    if (pg == PG_PATTERN && k == 0u) undo_take(UK_LEN | sel, -1);                      /* the pattern's length, */
    if (pg == PG_SOURCE && k == 0u) undo_take(UK_SRC | sel, -1);                       /* a source change, */
    if (pg == PG_SOUND && k == 0u && sel_eng() == ENG_FM) undo_take(UK_SND | sel, -1);   /* FM's PATCH: its edits) */
    if (pg == PG_SOURCE && k == 0u) set_source(*p + d);
    else if ((pg == PG_SOURCE && k == 1u) || (pg == PG_DRONE && k == 3u)) set_latch(*p + d);
    else if (pg == PG_GRID && k == 0u && sc_scale > 0) *p = sc_walk(*p, d);   /* (a SCALE: its notes only) */
    else if (pg == PG_GRID && k == 0u && !*p && d > 0) *p = 60;   /* NOTE from OFF: C4, then on from there */
    else *p = clamp(*p + d, lo, hi);
    if (pg == PG_JIEHKKI && k == 3u && (old >= JK_ALWAYS) != (*p >= JK_ALWAYS))
        as_force = 1;                           /* (2.1.1: START ALWAYS on or off, saved at once: a piece never silent) */
    if (pg == PG_GRID) grid_put();              /* (the step: its bytes) */
    if (pg == PG_SOUNDS && k == 2u) sv_step(0);   /* (a new TYPE: SLOT onto its list) */
    if (pg == PG_SOUND && k == 0u && sel_eng() == ENG_FM && *p != old) fm_builtin(sel, *p);   /* (PATCH: the built-in one
                                                 * the track's patch now, its edits gone) */
    if (pg == PG_FMALGO && k == 0u && *p != old) nq_put(NQ_RESTART, sel, 0);   /* (ALGO: its notes again, a fade) */
    if (pg == PG_GRID && k == 0u && !*p) {      /* (a step OFF: its locks and its chord gone) */
        seq_step_t *st = grid_step();
        st->lmask = 0, st->chord = 0;
    }
}
static void knob_turn(uint32_t pg, uint32_t k, int32_t d)   /* KNOB k + 1 on page pg turned d detents (accelerated) */
{
    knob_step(pg, k, enc_accel(ENC_KNOB1 + k, d, knob_max(pg, k) - knob_min(pg, k)));
}

/* ---- MIDI LEARN (SYSTEM 2, KNOB 1): LEARN, a knob turned on any page (that parameter of that track: learn_to), the
 * first CC to come in linked to it (a CC or a parameter linked already: that link replaced); a linked CC moves its
 * parameter as its knob would (0..127 over the knob's range). OCT- cancels; CLEAR ALL + OCT+: every link gone */
static void learn_end(const char *m)
{
    learn_st = 0, sy_learn = LEARN_OFF;
    hd_say(m);
}
static void learn_knob(uint32_t pg, uint32_t k) /* a knob turned while LEARN waits: the parameter (SYSTEM's, SAVE's,
                                                 * PERFORM's: none) */
{
    if (!learn_st || pg == PG_SYSTEM || pg == PG_SYS2 || pg == PG_SYS3 || pg == PG_SYS4 || PAGES[pg].btn == BTN_SAVE || pg == PG_PERFORM ||
        !knob_param(pg, k))
        return;
    if (pg == PG_HOME && k == 0u) pg = PG_DRONE; /* (2.2.1: HOME's BORGA, as DRONE's) */
    learn_to[0] = (uint8_t)pg, learn_to[1] = (uint8_t)k, learn_to[2] = (uint8_t)(PAGES[pg].own ? sel : 0u);
    learn_to[3] = (uint8_t)(pg == PG_SOUND ? sel_eng() : pg == PG_GRID ? (uint32_t)seq[sel].cursor :
                            pg == PG_SONG && (k == 1u || k == 2u) ? (uint32_t)song_sect :
                            pg == PG_FMOP || (pg == PG_FMALGO && k == 3u) ? (uint32_t)fm_op : 0u);   /* (FM: the operator) */
    learn_st = 2;
}
static char *link_name(char *s, const uint8_t *L)   /* a link's parameter: "T1 CUTOFF", "WOW", "T2 LEVEL" */
{
    uint32_t pg = L[1] % NPAGE, k = L[2] & 3u;
    if (PAGES[pg].own) s = put_s(put_u(put_s(s, "T"), (L[3] & 3u) + 1u), " ");
    return put_s(s, pg == PG_SOUND ? ENGINES[L[4] % NENG]->knob[k] : PAGES[pg].knob[k]);
}
static void learn_cc(uint32_t cc)               /* MOVE A CC: this one, linked */
{
    uint32_t i, j, n = 0;
    char *e;
    for (i = 0; i < set.nlk && i < NLINK; i++) {
        for (j = 0; j < 4u && set.lk[i][1u + j] == learn_to[j]; j++)
            ;
        if (set.lk[i][0] == cc || j == 4u) continue;   /* (the CC's old link, the parameter's: out) */
        for (j = 0; j < 5u; j++) set.lk[n][j] = set.lk[i][j];
        n++;
    }
    if (n >= NLINK) { learn_end("32 LINKS: FULL"); return; }
    set.lk[n][0] = (uint8_t)cc;
    for (j = 0; j < 4u; j++) set.lk[n][1u + j] = learn_to[j];
    set.nlk = (uint8_t)(n + 1u);
    set_dirty = 1, set_t = fm1_ms;
    learn_end("");
    e = put_s(put_u(put_s(hd_msg, "CC "), cc), " > ");   /* "CC 21 > T1 CUTOFF", 3 s */
    link_name(e, set.lk[n]);
    hd_until = fm1_ms + 3000u;
}
static void cc_apply(const uint8_t *L, uint32_t val)   /* a linked CC: its parameter, val 0..127 over its range */
{
    uint32_t pg = L[1] % NPAGE, k = L[2] & 3u, x = L[4], s = sel;
    int32_t ss = song_sect, cu, v, op;
    volatile int32_t *p;
    if (pg == PG_SOUND) {                       /* (that source's, the track's source or not) */
        int32_t mx = ENGINES[x % NENG]->max[k];
        v = ((int32_t)val * mx + 63) / 127;
        if (x % NENG == ENG_FM && k == 0u && v != trk[L[3] & 3u].p[ENG_FM][0]) fm_builtin(L[3] & 3u, v);   /* (PATCH) */
        trk[L[3] & 3u].p[x % NENG][k] = v;
        return;
    }
    sel = L[3] & 3u, cu = seq[sel].cursor, op = fm_op;   /* (the knob's track, step, section, operator, for this one
                                                 * turn) */
    if (pg == PG_FMOP || (pg == PG_FMALGO && k == 3u)) fm_op = clamp((int32_t)x, 0, 5);
    if (pg == PG_GRID) seq[sel].cursor = clamp((int32_t)x, 0, SEQ_N - 1);
    if (pg == PG_SONG && (k == 1u || k == 2u)) song_sect = clamp((int32_t)x, 0, SONG_N - 1);
    if ((p = knob_param(pg, k)) != 0) {
        v = knob_min(pg, k) + ((int32_t)val * (knob_max(pg, k) - knob_min(pg, k)) + 63) / 127;
        if (pg == PG_GRID && k == 0u) {         /* NOTE: the note (a SCALE: its nearest), 0 OFF */
            seq_step_t *st = grid_step();
            undo_take(UK_STEP | sel << 8 | (uint32_t)seq[sel].cursor, -1);
            *p = v ? (int32_t)sc_snap((uint32_t)v) : 0;
            grid_put();
            if (!*p) st->lmask = 0, st->chord = 0;
        } else
            knob_step(pg, k, v - *p);
    }
    seq[sel].cursor = cu, sel = s, fm_op = op;
    if (pg == PG_SONG && (k == 1u || k == 2u)) song_sect = ss;
}
#include "motion.c"                             /* (2.2) MOTION: a knob's move recorded and looped */
static void midi_cc(uint32_t cc, uint32_t val)  /* a CC in (any channel) */
{
    uint32_t i;
    if (cc == 1u) sw_cc = (int32_t)val;         /* (2.2: the mod wheel: SWELL by hand; a link on CC 1 as well) */
    if (learn_st == 2u) { learn_cc(cc); return; }
    for (i = 0; i < set.nlk && i < NLINK; i++)
        if (set.lk[i][0] == cc) { cc_apply(set.lk[i], val); return; }
}

/* ---- USB-MIDI out: the keys' notes (the selected track's), and with SEQ MIDI OUT the steps' and the arps', each on its
 * track's channel (MIDI CHANNEL: T1 on the first; ALL > SEL: 1-4). echo_on keeps what is on out there: a channel
 * changed, SEQ MIDI OUT off, an echo lost (ec full): all of it let go first (mo_flush), never a note left on */
static uint32_t mo_flush;
static uint32_t out_ch(uint32_t t) { return (uint32_t)(set.mch < MCH_ALL ? set.mch : 0) + (t & 3u); }
static void midi_out(void)
{
    uint32_t n, c;
    if (ec_lost) {                              /* (ec was full: what waits in it goes, all of it let go) */
        ec_lost = 0;
        ec_r = ec_w;
        mo_flush = 1;
    }
    for (n = 0; mo_flush && n < 128u; n++)
        for (c = 0; echo_on[n] && c < 16u; c++)
            if (echo_on[n] >> c & 1u) {
                if (!midi_room()) return;       /* (USB's ring full: the rest next pass) */
                midi_send(0x80u | c, n, 0);
                echo_on[n] &= (uint16_t)~(1u << c);
            }
    mo_flush = 0;
    while (ec_r != ec_w && midi_room()) {
        uint32_t st = ec[ec_r % EC_LEN][0], en = ec[ec_r % EC_LEN][1];
        n = en & 127u, c = out_ch(st & 3u);
        if ((st & 0xF0u) == 0x90u) {
            if (!(en & EC_SEQ) || mo_seq) {
                midi_send(0x90u | c, n, 100u);
                echo_on[n] |= (uint16_t)(1u << c);   /* (sounding, sent: MIDI in ignores it on c till its off) */
            }
        } else if (echo_on[n] >> c & 1u) {
            midi_send(0x80u | c, n, 0);
            echo_on[n] &= (uint16_t)~(1u << c);
        }
        ec_r = ec_r + 1u;
    }
}

/* ---- (1.5.2) MOD OUT (SYSTEM 3): the tracks' movement as CC over USB, for lights, motors, Max, an app. Every 20 ms,
 * each track on its own channel (as its notes, MIDI CHANNEL): CC 102 LEVEL, how loud it plays now (0 .. 127, ~-60 dB
 * .. full, a peak that falls 3 steps a send); CC 103 LFO, where its LFO is (64 the middle; 64 with DEPTH 0). A value
 * goes out when it has changed; with no room in USB's ring, the rest wait for the next 20 ms */
#define MOD_CC_LEVEL 102u
#define MOD_CC_LFO 103u
#define MOD_FLOOR 32u                           /* (a track's peak this low: 0; MOD_FULL: 127) */
#define MOD_FULL 131072u
static uint32_t mod_t;
static uint8_t mod_sent[NT][2], mod_lv[NT];
static uint32_t mod_log16(uint32_t x)           /* log2(x) x 16, x >= 1 */
{
    uint32_t e = 0, f;
    while (x >> (e + 1u)) e++;
    f = e >= 4u ? (x >> (e - 4u)) & 15u : (x << (4u - e)) & 15u;
    return e * 16u + f;
}
static void mod_out(void)
{
    static const uint32_t LO = 5u * 16u, SPAN = 12u * 16u;   /* (log2: MOD_FLOOR's 5, MOD_FULL's 17) */
    static uint32_t was;
    uint32_t t, k, v[2], pk;
    if (!set.mod) { was = 0; return; }
    if (!was)                                   /* (turned on: everything sent once) */
        for (was = 1, t = 0; t < NT; t++) mod_sent[t][0] = mod_sent[t][1] = 0xFFu;
    if (fm1_ms - mod_t < 20u) return;
    mod_t = fm1_ms;
    for (t = 0; t < NT; t++) {
        pk = mod_pk[t], mod_pk[t] = 0;
        k = pk <= MOD_FLOOR ? 0u : mod_log16(pk < MOD_FULL ? pk : MOD_FULL) - LO;
        k = k >= SPAN ? 127u : k * 127u / SPAN;
        mod_lv[t] = (uint8_t)(k > mod_lv[t] ? k : mod_lv[t] > 3u ? mod_lv[t] - 3u : 0u);   /* (falls, as a meter) */
        v[0] = mod_lv[t];
        v[1] = (uint32_t)clamp(64 + lfo_amt[t] * 63 / 32767, 1, 127);
        if (!trk[t].lfo_depth) v[1] = 64u;
        for (k = 0; k < 2u; k++)
            if (v[k] != mod_sent[t][k]) {
                if (!midi_room()) return;
                midi_send(0xB0u | out_ch(t), k ? MOD_CC_LFO : MOD_CC_LEVEL, v[k]);
                mod_sent[t][k] = (uint8_t)v[k];
            }
    }
}

/* ---- SYSTEM's knobs into the settings (a change: saved), and where they act: the accent, TUNE, SEQ MIDI OUT, the
 * channels (changed: the notes out there let go, MIDI's held notes released) */
static void sys_sync(void)
{
    int8_t tn = (int8_t)clamp(sy_tune, -50, 50);
    uint8_t col = (uint8_t)clamp(sy_col, 0, 4), mch = (uint8_t)clamp(sy_mch, 0, MCH_MAX), scr = (uint8_t)clamp(sy_scr, 0, NSCR - 1);
    uint8_t out = (uint8_t)clamp(sy_out, 0, 1), clk = (uint8_t)clamp(sy_clk, 0, CK_N - 1), la = (uint8_t)clamp(sy_latch, 0, 1);
    uint8_t ul = (uint8_t)clamp(sy_usb, 0, (int32_t)USB_KMAX), md = (uint8_t)clamp(sy_mod, 0, 1);
    uint8_t s4 = (uint8_t)((sy_snd == 2 ? 1u : sy_snd == 1 ? 4u : 0u) | (sy_help ? 0u : 2u) | TCH_OF(clamp(sy_touch, 0, 2)) << 3 | (nw_bt ? 0x20u : 0u));
    uint32_t n, t;
    if (mch != set.mch || (set.out && !out)) mo_flush = 1;
    if (mch != set.mch)
        for (n = 0; n < 128u; n++)
            for (t = 0; t < NT; t++)
                if (midi_held[n] >> t & 1u) {
                    nq_note(NQ_OFF, t, 0, MIDI_ID(n));
                    midi_held[n] &= (uint8_t)~(0x11u << t);
                }
    if (tn != set.tune || col != set.col || mch != set.mch || scr != set.scr || out != set.out || clk != set.clk ||
        la != set.latch || ul != set.usb || md != set.mod || s4 != set.sys4) {
        set.tune = tn, set.col = col, set.mch = mch, set.scr = scr, set.out = out, set.clk = clk, set.latch = la;
        set.usb = ul, set.mod = md, set.sys4 = s4;
        set_dirty = 1, set_t = fm1_ms;
    }
    ck_mode = set.clk, rt_usb_fast = set.clk == CK_USB;   /* (CLOCK: the audio ISR's, platform.c's) */
    ui_acc_user = UI_ACCENTS[set.col & 3u], cv_mono = set.col == 4u;   /* (MONO: ICE's accent, all of it black and white) */
    tune_f = (set.tune * 23666 + set.tune * set.tune * 7) / 10000;   /* (2^(c / 1200) - 1, x 4096) */
    mo_seq = set.out, snd_latch_off = set.latch, usb_lvl = set.usb;
    spk_mode = (uint8_t)SYS4_SND(set.sys4), help_on = !(set.sys4 & 2u);   /* (2.2: SYSTEM 4) */
    tch_mode = (uint8_t)TCH_OF((set.sys4 >> 3) & 3u);   /* (2.1.4: TOUCH; on the FM-1 the keys' readings with it) */
#ifdef FM1_TOUCH_HAL
    fm1_touch_on(tch_mode != TCH_OFF);
#endif
}
static void sys_load(void)                      /* the settings at power-on into SYSTEM's knobs (version 19's: the
                                                 * octave alone; steps 20..24's: no ver, their links to HOME's T1..T4
                                                 * LEVEL now MIXER 1's LEVEL of that track, to TRACK's knobs HOME's) */
{
    int8_t o = 0;
    uint32_t i;
    set.usb = USB_L0, set.mod = 0, set.sys4 = 0;   /* (the older ones' below: no USB LEVEL, 0 dB; no MOD OUT, OFF; no
                                                 * SYSTEM 4: HEADPHONES, HELP ON) */
    if (!settings_load(&set, sizeof set))
        ;
    else if (!settings_load(&set, sizeof set - 1u))   /* (SET_VER 5's, 2.0 and before: no SYSTEM 4) */
        set.sys4 = 0;
    else if (!settings_load(&set, sizeof set - 2u))   /* (SET_VER 4's, 1.5.1 and before: no MOD OUT) */
        set.mod = 0, set.sys4 = 0;
    else if (!settings_load(&set, sizeof set - 3u))   /* (SET_VER 3's: no USB LEVEL) */
        set.usb = USB_L0, set.mod = 0, set.sys4 = 0;
    else if (!settings_load(&set, sizeof set - 4u))   /* (V2's before SET_VER 3: no LATCH, OFF) */
        set.latch = 0, set.usb = USB_L0, set.mod = 0, set.sys4 = 0;
    else if (!settings_load(&set, sizeof set - 5u))   /* (V1.0's: no CLOCK, INT) */
        set.clk = CK_INT, set.latch = 0, set.usb = USB_L0, set.mod = 0, set.sys4 = 0;
    else if (!settings_load(&set, sizeof set - 6u))   /* (steps 20..24's: no version either) */
        set.ver = 0, set.clk = CK_INT, set.latch = 0, set.usb = USB_L0, set.mod = 0, set.sys4 = 0;
    else {
        set.oct = settings_load(&o, 1) ? 0 : o;
        set.tune = 0, set.col = set.mch = set.scr = set.out = set.nlk = 0, set.ver = 0, set.clk = CK_INT, set.latch = 0;
        set.usb = USB_L0, set.mod = 0, set.sys4 = 0;
    }
    if (set.mch > MCH_MAX) set.mch = 0;
    if (set.clk >= CK_N) set.clk = CK_INT;
    if (set.latch > 1u) set.latch = 0;
    if (set.usb > USB_KMAX) set.usb = USB_L0;   /* (2.2: 7 .. 13 SPK OFF; 2.1 and before read them as 0 dB) */
    if (set.mod > 1u) set.mod = 0;
    if (!SYS4_OK(set.sys4)) set.sys4 = 0;
    if (set.oct < -2 || set.oct > 2) set.oct = 0;
    if (set.nlk > NLINK) set.nlk = 0;
    sy_col = set.col, sy_mch = set.mch, sy_tune = set.tune, sy_scr = set.scr, sy_out = set.out, sy_clk = set.clk;
    sy_latch = set.latch, sy_usb = set.usb, sy_mod = set.mod;
    sy_snd = SYS4_SND(set.sys4), sy_help = !(set.sys4 & 2u), sy_touch = (int32_t)TCH_OF((set.sys4 >> 3) & 3u);
    nw_bt = (set.sys4 >> 5) & 1u;               /* (2.1.9: NETWORK's BLUETOOTH before sys_sync, which builds sys4 from it:
                                                 * read after it, the saved ON was lost at every start) */
    sys_sync();
    set_dirty = 0;
    if (!set.ver)                               /* (steps 20..24's; V1.0's are version 1: as they are) */
        for (i = 0; i < set.nlk; i++) {         /* (a link moved: saved again) */
            uint8_t *L = set.lk[i];
            if (L[1] == PG_HOME) L[3] = L[2] & 3u, L[1] = PG_MIX1, L[2] = 0, L[4] = 0, set_dirty = 1;
            else if (L[1] == PG_TRACK) L[1] = PG_HOME, set_dirty = 1;
        }
    set.ver = SET_VER, set_t = fm1_ms;
}
#include "net.c"                               /* (2.1.9) NETWORK: Wi-Fi, Ableton Link, Bluetooth MIDI */
/* GRAIN's or DELAY's knobs turned up while the selected track sends nothing to it (MIXER 1's GRAIN SEND, DLY SEND at 0,
 * as a track starts): its send to half, said in the header, so the page is heard at once (Arctic Scream 1.3) */
static void fx_send_on(uint32_t pg)
{
    volatile int32_t *s = pg == PG_GRAIN ? &trk[sel].grn : pg == PG_DELAY ? &trk[sel].dly : 0;
    if (!s || *s) return;
    *s = 64;
    put_s(put_s(put_u(put_s(hd_msg, "T"), sel + 1u), pg == PG_GRAIN ? " GRAIN" : " DLY"), " SEND 50%");
    hd_until = fm1_ms + 1500u;
}
/* HOME's KNOB k + 1 turned: what it changed in the header ~1.5 s ("T2 VOL 090", "T2 CUTOFF 824", "T2 CUTOFF 2.4K",
 * "T2 WARP 040", "T2 DIST 100"; then the track and its sound again): its slabs show the four tracks */
static void home_say(uint32_t k)
{
    static const char *const W[4] = {" BORGA ", " CUTOFF ", " WARP ", " DIST "};
    char *e = put_s(put_u(put_s(hd_msg, "T"), sel + 1u), W[k & 3u]);
    if (k == 1u)
        hz_text(e, trk[sel].cut, trk[sel].ftype);
    else {
        uint32_t v = (uint32_t)clamp(k == 2u ? trk[sel].warp : k == 3u ? trk[sel].dist : trk[sel].dr_borga * 127 / 100, 0, 127);
        v = (v * 100u + 63u) / 127u;
        e[0] = (char)('0' + v / 100u), e[1] = (char)('0' + v / 10u % 10u), e[2] = (char)('0' + v % 10u), e[3] = 0;
    }
    hd_until = fm1_ms + 1500u;
}
/* SEL held on SEQ's pages: KNOB k + 1 locks the source's knob k on the selected step, from its lock (none: the knob's
 * value); an OFF step takes none */
static void lock_turn(uint32_t k, int32_t d)
{
    seq_step_t *st = &seq[sel].pat[clamp(seq[sel].cur, 0, SEQ_NPAT - 1)].st[clamp(seq[sel].cursor, 0, SEQ_N - 1)];
    uint32_t e = sel_eng();
    int32_t mx = sel_engine()->max[k], v;
    if (!st->note) { hd_say("STEP OFF: NO LOCK"); return; }
    undo_take(UK_STEP | sel << 8 | (uint32_t)seq[sel].cursor, -1);
    v = st->lmask >> k & 1u ? st->lv[k] : trk[sel].p[e][k];
    st->lv[k] = (uint8_t)clamp(v + enc_accel(ENC_KNOB1 + k, d, mx), 0, mx);
    st->lmask |= (uint8_t)(1u << k);
}

/* SEQ held + the white keys F3 .. F4: the selected track's pattern. CLEAR, RANDOM (the SCALE's notes around the
 * keys' octave, some steps OFF), SHIFT LEFT / RIGHT (round within STEPS, with the locks), COPY, PASTE (steps, locks,
 * STEPS; across tracks), DOUBLE (steps 1..STEPS onto STEPS + 1 .., STEPS twice, 64 at most), MUTATE (2 or 3 steps a
 * little: a note a scale step or two on, a step on or off). Each but COPY undoable */
static uint8_t clip[SEQ_PK + LOCK_PK];          /* COPY's pattern (packed: its steps, locks, STEPS) */
static uint32_t clip_ok, tl_rng = 0x6C8E9CF5u;
static uint32_t tl_rnd(uint32_t n)
{
    tl_rng ^= tl_rng << 13, tl_rng ^= tl_rng >> 17, tl_rng ^= tl_rng << 5;
    return n ? tl_rng % n : 0u;
}
static void step_off(seq_step_t *s)
{
    s->note = 0, s->chance = 100, s->ratchet = 1, s->len = 1, s->chord = 0, s->lmask = 0;
    s->lv[0] = s->lv[1] = s->lv[2] = s->lv[3] = 0;
}
static void step_cp(seq_step_t *d, const seq_step_t *s)
{
    d->note = s->note, d->chance = s->chance, d->ratchet = s->ratchet, d->len = s->len, d->chord = s->chord;
    d->lmask = s->lmask, d->lv[0] = s->lv[0], d->lv[1] = s->lv[1], d->lv[2] = s->lv[2], d->lv[3] = s->lv[3];
}
static int32_t tl_note(uint32_t c)              /* a note near c, in the SCALE */
{
    return (int32_t)sc_snap((uint32_t)clamp((int32_t)c - 7 + (int32_t)tl_rnd(15), 1, 127));
}
static void seq_tool(uint32_t w, uint32_t base)
{
    static const char *const SAY[8] = {"CLEARED", "RANDOM", "SHIFTED LEFT", "SHIFTED RIGHT", "COPIED", "PASTED",
                                       "DOUBLED", "MUTATED"};
    seq_pat_t *P = &seq[sel].pat[clamp(seq[sel].cur, 0, SEQ_NPAT - 1)];
    int32_t n = seq_steps(&seq[sel]), i, j, m;
    uint32_t c = base + 7u;                     /* (the keys' octave: its C) */
    seq_step_t tmp;
    tl_rng ^= fm1_ms;
    if (w == 5u && !clip_ok) { hd_say("NOTHING COPIED"); return; }
    if (w == 6u && n >= (int32_t)SEQ_N) { hd_say("64 STEPS: FULL"); return; }
    if (w != 4u) undo_take(UK_ONE | ++uk_n, -1);
    switch (w) {
    case 0:                                     /* CLEAR */
        for (i = 0; i < (int32_t)SEQ_N; i++) step_off(&P->st[i]);
        break;
    case 1:                                     /* RANDOM */
        for (i = 0; i < (int32_t)SEQ_N; i++) {
            step_off(&P->st[i]);
            if (i < n && tl_rnd(100) < 70u) P->st[i].note = tl_note(c);
        }
        break;
    case 2: case 3:                             /* SHIFT LEFT, RIGHT: round within STEPS */
        if (w == 2u) {
            step_cp(&tmp, &P->st[0]);
            for (i = 0; i < n - 1; i++) step_cp(&P->st[i], &P->st[i + 1]);
            step_cp(&P->st[n - 1], &tmp);
        } else {
            step_cp(&tmp, &P->st[n - 1]);
            for (i = n - 1; i > 0; i--) step_cp(&P->st[i], &P->st[i - 1]);
            step_cp(&P->st[0], &tmp);
        }
        break;
    case 4:                                     /* COPY */
        pk_seq(clip, sel), pk_lock(clip + SEQ_PK, sel);
        clip_ok = 1;
        break;
    case 5: {                                   /* PASTE: steps, locks, STEPS (DIVISION, SWING, PLAY MODE stay) */
        int32_t dv = seq[sel].div, sw = seq[sel].swing, md = seq[sel].mode;
        uk_seq(clip, sel, SEQ_PK), uk_lock(clip + SEQ_PK, sel, LOCK_PK);
        seq[sel].div = dv, seq[sel].swing = sw, seq[sel].mode = md;
        break;
    }
    case 6:                                     /* DOUBLE */
        for (i = n; i < 2 * n && i < (int32_t)SEQ_N; i++) step_cp(&P->st[i], &P->st[i - n]);
        seq[sel].steps = 2 * n < (int32_t)SEQ_N ? 2 * n : (int32_t)SEQ_N;
        break;
    default:                                    /* MUTATE */
        for (m = 2 + (int32_t)tl_rnd(2), j = 0; j < m; j++) {
            seq_step_t *s = &P->st[tl_rnd((uint32_t)n)];
            int32_t dd = (tl_rnd(2) ? 1 : -1) * (1 + (int32_t)tl_rnd(2));
            if (s->note && tl_rnd(3)) s->note = sc_scale > 0 ? sc_walk(s->note, dd) : clamp(s->note + dd, 1, 127);
            else if (s->note) step_off(s);
            else s->note = tl_note(c);
            if (!s->note) step_off(s);
        }
        break;
    }
    hd_say(SAY[w]);
}

/* (2.0) DICE: SEQ held + the second octave's white keys (G3 .. G4): a new part for the selected track in one of eight
 * moods, the stillest first, in its SCALE around the keys' octave; the still ones slow (DIVISION 1/4, ECHO 1/8: a drone's
 * ATTACK has time to bloom), the quick ones at the track's own; STEPS and the rest as they are. One undo.
 * The idea after KRIECHSTROM's DICE (Grigorii Bezborodov, xforsa.github.io/kriechstrom, GPL-3.0), written anew for
 * drones; none of its code */
static const char *const DICE_NAME[8] = {"HUSH", "STILL", "SWELL", "DRIFT", "ECHO", "PULSE", "ARP", "MACHINE"};
static void dice(uint32_t w, uint32_t base)
{
    seq_pat_t *P = &seq[sel].pat[clamp(seq[sel].cur, 0, SEQ_NPAT - 1)];
    int32_t n = seq_steps(&seq[sel]), i, j, k, c = (int32_t)base + 7, lo = c - 12;   /* (the keys' C; an octave down) */
    static const int8_t TRIAD[4] = {0, 4, 7, 12};
    char m[24];
    tl_rng ^= fm1_ms;
    undo_take(UK_ONE | ++uk_n, -1);
    for (i = 0; i < (int32_t)SEQ_N; i++) step_off(&P->st[i]);
#define DSTEP(i_, nt, ch, rt, ln) (P->st[i_].note = (uint8_t)sc_snap((uint32_t)clamp(nt, 1, 127)), P->st[i_].chance = (uint8_t)(ch), \
                                   P->st[i_].ratchet = (uint8_t)(rt), P->st[i_].len = (uint8_t)clamp(ln, 1, (int32_t)SEQ_N))
    switch (w & 7u) {
    case 0:                                     /* HUSH: one or two low notes, long, not always there */
        DSTEP(0, lo, 70 + (int32_t)tl_rnd(30), 1, n);
        if (n >= 8 && tl_rnd(2)) DSTEP(n / 2, lo + 7, 50, 1, n / 2);
        break;
    case 1:                                     /* STILL: the root held through, its fifth over the second half */
        DSTEP(0, lo, 100, 1, n);
        if (n >= 4) DSTEP(n / 2, lo + 7, 100, 1, n - n / 2);
        break;
    case 2:                                     /* SWELL: four long notes climbing a chord */
        for (k = 0; k < 4 && k * n / 4 < n; k++) DSTEP(k * n / 4, lo + TRIAD[k], 100, 1, n / 4 > 0 ? n / 4 : 1);
        break;
    case 3:                                     /* DRIFT: a few notes anywhere, long, near the root */
        for (k = 0, j = 3 + (int32_t)tl_rnd(3); k < j; k++) {
            i = (int32_t)tl_rnd((uint32_t)n);
            DSTEP(i, c - 5 + (int32_t)tl_rnd(12), 70 + (int32_t)tl_rnd(31), 1, 2 + (int32_t)tl_rnd((uint32_t)(n / 2 > 1 ? n / 2 : 1)));
        }
        break;
    case 4: {                                   /* ECHO: a figure of three, fading as it comes back */
        int32_t f[3] = {tl_note((uint32_t)c), tl_note((uint32_t)c), tl_note((uint32_t)c + 7u)}, rep = n / 4 > 0 ? n / 4 : 1;
        for (i = 0; i < n; i++)
            if (i % rep < 3) DSTEP(i, f[i % rep], 100 - (i / rep) * 22 > 20 ? 100 - (i / rep) * 22 : 20, 1, 2);
        break;
    }
    case 5:                                     /* PULSE: every other step, the root and its fifth */
        for (i = 0; i < n; i += 2) DSTEP(i, lo + (i % 8 == 4 ? 7 : 0), 90, 1, 1);
        break;
    case 6:                                     /* ARP: up and down a chord in the SCALE, a step each */
        for (i = 0; i < n; i++) {
            k = i % 6;
            DSTEP(i, c + TRIAD[k < 4 ? k : 6 - k], 100, 1, 1);
        }
        break;
    default:                                    /* MACHINE: dense, ratchets, never the same */
        for (i = 0; i < n; i++)
            if (tl_rnd(100) < 80u) DSTEP(i, tl_note((uint32_t)c), 60 + (int32_t)tl_rnd(41), 1 + (int32_t)tl_rnd(4), 1);
        break;
    }
#undef DSTEP
    if ((w & 7u) < 5u) seq[sel].div = (w & 7u) == 4u ? 2 : 0;   /* (1/4; ECHO 1/8: SEQ_DIV_T) */
    put_s(put_s(m, "DICE "), DICE_NAME[w & 7u]);
    hd_say(m);
}

/* (2.1.6) DEMO: PLAY (no song MODE) on a track whose sequence is empty and whose sound is one of the factory sounds below:
 * that sound's own little part written into it (32 steps of 1/4, a few long notes from the keys' C, in its SCALE), so a
 * sound shows itself at a press; a part DEMO wrote, untouched, goes over for the new sound's (PRESETS, PLAY, PRESETS,
 * PLAY: one after another); a track with notes of its own as it is. One undo for all four; the header names them.
 * A part: its sound's name, then up to five notes (step, semitones from the keys' C, length in steps; len 0: the end) */
typedef struct { const char *name; uint8_t say; int8_t n[8][4]; uint8_t mv[2][3]; } dmo_t;   /* (say 0: no DEMO in
                                                 * the header; mv: up to two knobs it turns while it plays, MOTION's
                                                 * way: the source's knob + 1 (0: none), (unused), to (0 .. 127): from where the sound has it, there and back) */
static int32_t dm_c[NT];                        /* the keys' C a track's DEMO part was written at */
static uint32_t dm_lanes;                       /* (bit i: MOTION lane i a DEMO's, gone at STOP) */
#define DC(t, v) (0x80 | (VC_##v) << 4 | (CH_##t))   /* a chord step's byte (seq.c's chord) */
static const dmo_t DMO_TAB[] = {
    /* (2.1.6) the deep ones an octave over the keys' C (their subs under it: heard on the speaker too), each turning
     * its own knob over the 32 steps (out and back): */
    {"SARVVIS", 1, {{0, 12, 8, DC(MIN, OPEN)}, {8, 8, 8, DC(MAJ, OPEN)}, {16, 15, 8, DC(MAJ, OPEN)},
                    {24, 10, 8, DC(SUS2, OPEN)}}, {{4, 36, 100}}},   /* the bull: four slow chords, TONE breathing open */
    {"GODDI", 1, {{0, 0, 10, 0}, {8, 3, 8, 0}, {14, 2, 6, 0}, {18, 0, 8, 0}, {24, -2, 6, 0}, {28, -5, 6, 0}},
                 {{2, 10, 90}}},                 /* the wild one: a low dark line, its rub under it, COUPLE growling up */
    {"LUOVOS", 1, {{0, 12, 8, 0}, {4, 19, 8, 0}, {8, 24, 6, 0}, {12, 22, 6, 0}, {16, 15, 8, 0}, {20, 19, 8, 0},
                   {24, 17, 6, 0}, {28, 14, 4, 0}}, {{1, 0, 127}, {4, 50, 110}}},   /* loose: wandering, DEPTH all the
                                                 * way round (UNISON .. DARK RUB) and TONE with it */
    {"POLAR HOWL", 1, {{0, 0, 24, 0}}, {{0}}},   /* a note to wake it, then its own */
    {"BIEGGA", 0, {{0, -12, 32, 0}}, {{0}}},     /* the wind held, rising on its own (no DEMO said: the wind's own name) */
    {"MANDALORIA", 1, {{0, 0, 20, 0}}, {{0}}},   /* a note to wake its loop */
};
#undef DC
static void dmo_lanes_off(void)                /* (STOP, another DMO_TAB) the DEMO's knob moves gone, the knobs where they
                                                 * began */
{
    uint32_t i;
    volatile int32_t *p;
    for (i = 0; i < MO_N; i++)
        if (dm_lanes >> i & 1u) {
            int32_t v = mo_val(&mo[i], mo[i].home, &p);
            if (p) *p = v;
            mo[i].on = 0, mo_dirty = 1;
        }
    dm_lanes = 0;
}
static void dmo_lanes(uint32_t t, const dmo_t *D)   /* D's knob moves on track t, a loop as long as its 32 steps */
{
    uint32_t j, i, l, len = 32u * 60000u / (uint32_t)clamp(seq_bpm, 20, 300);
    for (j = 0; j < 2u && D->mv[j][0]; j++) {
        mo_lane_t *L;
        for (l = 0; l < MO_N && mo[l].on; l++)  /* (a free lane; none: the DEMO turns no knob) */
            ;
        if (l == MO_N) return;
        L = &mo[l];
        int32_t from;
        L->pg = PG_SOUND, L->k = (uint8_t)(D->mv[j][0] - 1u), L->t = (uint8_t)t, L->x = (uint8_t)trk[t].eng;
        from = (int32_t)mo_get(L);              /* (from the knob where the sound has it: there again at STOP, and
                                                 * what a save keeps) */
        for (i = 0; i < MO_PTS; i++) {          /* (out to mv's and back: a raised cosine) */
            int32_t f = sine_i((i << 24) - 0x40000000u);   /* (-1 .. 1 Q15, -1 at the start) */
            L->v[i] = (uint8_t)clamp(from + ((D->mv[j][2] - from) * (f + 32768) >> 16), 0, 127);
        }
        L->home = L->v[0], L->len10 = (uint16_t)(len / 10u), L->on = 1;
        mo_t[l] = fm1_ms, mo_dirty = 1, dm_lanes |= 1u << l;
    }
}
static const dmo_t *dmo_of(uint32_t t)        /* track t's sound's part, or 0 (not a factory sound with one) */
{
    const uint8_t *r = brw_pos[t] >= 0 ? cat_item((uint32_t)brw_cat[t] % NCAT, (uint32_t)brw_pos[t]) : 0;
    const char *nm = r && r[3] == (uint32_t)trk[t].eng ? snd_fname(r) : 0;
    uint32_t i, j;
    if (!nm || trk_nm[t][0]) return 0;
    for (i = 0; i < sizeof DMO_TAB / sizeof DMO_TAB[0]; i++) {
        for (j = 0; nm[j] && nm[j] == DMO_TAB[i].name[j]; j++)
            ;
        if (!nm[j] && !DMO_TAB[i].name[j]) return &DMO_TAB[i];
    }
    return 0;
}
static void dmo_put(seq_pat_t *P, const dmo_t *D, int32_t c)   /* D's part into P (P cleared first) */
{
    uint32_t i;
    for (i = 0; i < SEQ_N; i++) step_off(&P->st[i]);
    for (i = 0; i < 8u && D->n[i][2]; i++) {
        seq_step_t *s = &P->st[(uint32_t)D->n[i][0] % SEQ_N];
        s->note = (uint8_t)sc_snap((uint32_t)clamp(c + D->n[i][1], 1, 127));
        s->chance = 100, s->ratchet = 1, s->len = (uint8_t)D->n[i][2], s->chord = (uint8_t)D->n[i][3];
    }
}
static int dmo_left(uint32_t t, const seq_pat_t *P)   /* P is empty, or still a part DEMO wrote (as it wrote it:
                                                 * another sound's part goes over for this one's) */
{
    static seq_pat_t q;
    uint32_t i, j;
    for (i = 0; i < SEQ_N && !P->st[i].note; i++)
        ;
    if (i == SEQ_N) return 1;
    for (j = 0; j < sizeof DMO_TAB / sizeof DMO_TAB[0]; j++) {
        dmo_put(&q, &DMO_TAB[j], dm_c[t]);
        for (i = 0; i < SEQ_N && P->st[i].note == q.st[i].note && (!q.st[i].note || (P->st[i].len == q.st[i].len &&
                    P->st[i].chance == 100 && P->st[i].ratchet == 1 && !P->st[i].lmask && P->st[i].chord == q.st[i].chord)); i++)
            ;
        if (i == SEQ_N) return 1;
    }
    return 0;
}
static void dmo_play(uint32_t base)                 /* main loop, PLAY pressed to start: the selected track's DEMO (the
                                                 * others' untouched DEMO parts cleared: one sound shown at a time) */
{
    uint32_t t;
    int32_t c = (int32_t)base + 7;              /* (the keys' C) */
    const dmo_t *D = dmo_of(sel);
    char m[24];
    if (song_mode != SM_OFF) return;
    if (!D || !dmo_left(sel, &seq[sel].pat[clamp(seq[sel].cur, 0, SEQ_NPAT - 1)])) return;   /* (notes of its own) */
    undo_take(UK_ONE | ++uk_n, -1);
    dmo_lanes_off();
    for (t = 0; t < NT; t++) {
        seq_pat_t *P = &seq[t].pat[clamp(seq[t].cur, 0, SEQ_NPAT - 1)];
        uint32_t i;
        if (t == sel) {
            dmo_put(P, D, c);
            dm_c[t] = c;
            seq[t].steps = 32, seq[t].div = 0;  /* (32 quarter notes: 16 s at 120) */
            dmo_lanes(t, D);
        } else if (dmo_left(t, P))             /* (an empty one stays empty; another DEMO's part goes) */
            for (i = 0; i < SEQ_N; i++) step_off(&P->st[i]);
    }
    if (D->say) put_s(put_s(m, "DEMO "), D->name), hd_say(m);
}

/* (2.2.1, after FM1 Dark's PLAY, which plays at once) PLAY on the tracks as at power-on (one sound four times, none
 * named: ICE WRAITH, or a project saved by an older version) with nothing to sequence (no song, the patterns empty,
 * CLOCK INT): DEEP's four drones, one a track, SARVVIS, GODDI, LUOVOS, EALLU on T1 .. T4, each holding a note of its
 * own (A and E, nothing under 55 Hz): four drones at once, each its own track to turn on its own.
 * PLAY again lets them go; with the four as PLAY put them, PLAY holds them again. The LED lit while they sound.
 * (Two first tries, four other sounds and JIEHKKI's piece, then one track's DEMO, were too heavy or too thin) */
static int pl_sounds(void)                      /* 1: the tracks hold PL_SND (put there now, or as PLAY put them) */
{
    uint32_t t, j, e = (uint32_t)trk[0].eng;
    for (t = 0; t < NT; t++) {                  /* (as PLAY put them: their places in PRESETS) */
        const uint8_t *r = brw_pos[t] >= 0 ? cat_item((uint32_t)brw_cat[t] % NCAT, (uint32_t)brw_pos[t]) : 0;
        if (!r || r != snd_named(PL_SND[t]) || trk_nm[t][0]) break;
    }
    if (t == NT) return 1;
    for (t = 0; t < NT; t++) {                  /* (as at power-on: one sound four times) */
        if (trk_nm[t][0] || (uint32_t)trk[t].eng != e) return 0;
        for (j = 0; j < 4u; j++)
            if (trk[t].p[e][j] != trk[0].p[e][j] || trk[t].env[j] != trk[0].env[j]) return 0;
    }
    for (t = 0; t < NT; t++) {
        const uint8_t *r = snd_named(PL_SND[t]);
        if (!r) return 0;
        snd_apply(r, t), brw_at(t, r);
    }
    return 1;
}
static int pl_jk(void)                          /* main loop, PLAY pressed: 1 if it held or let go the four drones */
{
    uint32_t t;
    if (pl_held) {
        for (t = 0; t < NT; t++) nq_note(NQ_OFF, t, PL_NOTE[t], PL_ID + t);
        pl_held = 0;
        hd_say("DRONES LET GO");
        return 1;
    }
    if (playing || song_mode != SM_OFF || jk_go || ck_mode != CK_INT || ck_ext) return 0;
    for (t = 0; t < NT; t++)                    /* (notes of your own: PLAY as ever; a DEMO's part: as empty) */
        if (!dmo_left(t, &seq[t].pat[clamp(seq[t].cur, 0, SEQ_NPAT - 1)])) return 0;
    pl_sounds();                                /* (as at power-on in an older project: the four put there first; sounds
                                                 * of your own are kept, and each holds its note all the same) */
    for (t = 0; t < NT; t++) nq_note(NQ_ON, t, PL_NOTE[t], PL_ID + t);
    pl_held = 1;
    hd_say("FOUR DRONES T1-T4");
    return 1;
}

/* (2.0) ACCIDENT: EDIT held + E4, F4 or G4: two or three of the selected track's settings moved at random, a little,
 * more, or wildly (its source's four knobs, gliding there as PRESETS does; ENV; the LFO's RATE and DEPTH; DRONE's BORGA
 * and STOARBMA), the header saying how many; EDIT + OCT- undoes it. The idea after KRIECHSTROM's HAPPY ACCIDENT (Grigorii
 * Bezborodov, GPL-3.0), written anew; none of its code */
static void accident(uint32_t lvl)
{
    static const int32_t SPAN[3] = {12, 25, 45};   /* (of a 0 .. 127 range, either way) */
    int32_t e = clamp(trk[sel].eng, 0, NENG - 1), cnt = lvl ? 3 : 2, d, i, v, mx;
    uint32_t used = 0, k;
    tl_rng ^= fm1_ms;
    undo_take(UK_ONE | ++uk_n, -1);
    for (i = 0; i < cnt; i++) {
        do k = tl_rnd(12); while (used >> k & 1u);
        used |= 1u << k;
        d = (int32_t)tl_rnd((uint32_t)(2 * SPAN[lvl % 3u] + 1)) - SPAN[lvl % 3u];
        if (k < NPARAM) {                       /* (the source's knob: a glide there, ~1.5 s) */
            mx = ENGINES[e]->max[k];
            v = clamp(trk[sel].p[e][k] + d * mx / 127 + (d < 0 ? -1 : 1), 0, mx);
            pgl_from[sel][k] = pgl_set[sel][k] = trk[sel].p[e][k], pgl_to[sel][k] = v;
            pgl_on |= 1u << (sel * NPARAM + k), pgl_t0[sel] = fm1_ms;
            continue;
        }
        k -= NPARAM;
        if (k < 4u) trk[sel].env[k] = clamp(trk[sel].env[k] + d, 0, 127);
        else if (k == 4u) trk[sel].lfo_rate = clamp(trk[sel].lfo_rate + d, 0, 127);
        else if (k == 5u) trk[sel].lfo_depth = clamp(trk[sel].lfo_depth + d * 100 / 127, 0, 100);
        else if (k == 6u) trk[sel].dr_borga = clamp(trk[sel].dr_borga + d * 100 / 127, 0, 100);
        else trk[sel].dr_storm = clamp(trk[sel].dr_storm + d * 100 / 127, 0, 100);
    }
    hd_say(cnt == 3 ? "ACCIDENT x3" : "ACCIDENT x2");
}

/* the battery (HOME's header, beside the tempo): the divider's raw reading once a second, smoothed (~8 s), its level by
 * the stock firmware's thresholds (531, 561, 591 on ADC ch3, as Felucca has them; no calibration to volts) with a
 * little hysteresis: 0..3 (1..4 bars; 0, the lowest: its bar blinks); 4 a USB host powers it (a bolt: there is no
 * charger line, a charger alone is not seen); -1 no reading (host mode, the browser: no icon): bat_lvl */
static void batt_poll(void)
{
    static const int32_t TH[3] = {531, 561, 591};
    static uint32_t t;
    static int32_t s, lv = -1;                  /* (the reading x 16, smoothed; the level) */
    int32_t b;
    if (t && fm1_ms - t < 1000u) return;
    t = fm1_ms ? fm1_ms : 1u;
    if ((b = batt_raw()) > 0) {
        s = s ? s + (b * 16 - s) / 8 : b * 16;
        b = s / 16;
        if (lv < 0) for (lv = 0; lv < 3 && b >= TH[lv]; lv++);
        while (lv < 3 && b >= TH[lv] + 3) lv++;
        while (lv > 0 && b < TH[lv - 1] - 3) lv--;
    }
    bat_lvl = usb_powered() ? 4 : lv;
}

#include "editor.c"                             /* the editor's mailbox: sounds, slots, settings over SysEx */
#ifdef ARCTIC_STRESS
#include "../../tests/stress_check.c"             /* (tests/stress.sh: the stress test's checks, host mode) */
#endif
#ifdef DINGHY_HOST
#include "../../tests/compat.c"                   /* (host mode: saves across versions, tests/run_host.sh) */
#include "../../tests/probe.c"                    /* (host mode: "T probe", the MIDI clock's test) */
#endif
/* MIDI in (2.0: a function of its own, so it also runs while the screen's DMA goes out: app_idle, LCD_IDLE in lcd.c,
 * after Dinghy's; idle_ok only around ui_update, never inside itself) */
static uint32_t idle_ok, midi_touch;
static void midi_in(void)
{
    uint8_t st, d1, d2;
    uint32_t n;
    int wired;
    while ((wired = midi_get(&st, &d1, &d2)) != 0 || nw_midi_in(&st, &d1, &d2)) {   /* MIDI in (USB, the TRS jack; 2.1.9 Bluetooth): a note on MIDI CHANNEL's T1 .. T4
                                             * channels plays that track as its keys (ALL > SEL: any channel, the
                                             * selected track; CH n > SEL: channel n alone, the selected track); a
                                             * CC: its link (MIDI LEARN) */
        uint32_t ty = st & 0xF0u, c = st & 15u, on = ty == 0x90u && d2, off = ty == 0x80u || (ty == 0x90u && !d2), t, m;
        uint32_t again;
        midi_touch = 1;                     /* (app_main: t_touch) */
        if (wired) nw_thru(st, d1, d2);     /* (2.1.9: USB's and the jack's notes on to Wi-Fi and Bluetooth MIDI too) */
        d1 &= 0x7Fu;
        if (set.mch > MCH_ALL && c != (uint32_t)(set.mch - MCH_ALL - 1)) continue;   /* (CH n > SEL: another
                                             * channel's, nothing; its CCs too) */
        if (ty == 0xB0u) {
            if (d1 == 120u || d1 == 123u)   /* ALL SOUND OFF, ALL NOTES OFF (a DAW's stop): the notes MIDI
                                             * holds on that channel's track (ALL > SEL, CH n > SEL: all four) let
                                             * go; a latched note stays */
                for (n = 0; n < 128u; n++)
                    for (m = 0; m < NT; m++)
                        if ((midi_held[n] >> m & 1u) && (set.mch >= MCH_ALL || c - set.mch == m)) {
                            nq_note(NQ_OFF, m, 0, MIDI_ID(n));
                            midi_held[n] &= (uint8_t)~(0x11u << m);
                        }
            if (d1 == 64u) sus_set(2u, d2 >= 64u);   /* (2.1.7: SUSTAIN, CC 64) */
            if (d1 == 120u || d1 == 123u) sus_set(2u, 0);   /* (.. and what it held goes too) */
            midi_cc(d1, d2 & 0x7Fu);
            continue;
        }
        if (ty == 0xD0u || ty == 0xA0u) {   /* pressure (channel, poly: the last key's): the track's Holvut */
            t = set.mch >= MCH_ALL ? sel : c - set.mch;
            if (t < NT) hw_press[t] = (uint8_t)(ty == 0xD0u ? d1 : d2 & 0x7Fu);
            continue;
        }
        if (!(on || off) || (echo_on[d1] >> c & 1u)) continue;   /* (our own notes come back: a computer's MIDI
                                             * thru; never played again) */
        if (set.mch >= MCH_ALL) t = sel;
        else if (c - set.mch < NT) t = c - set.mch;
        else continue;                      /* (not one of the tracks' channels) */
        n = sc_snap(d1);                    /* (a SCALE: its nearest note) */
        if (on && t == sel) ch_last = (int32_t)n;
        if (off && (midi_held[d1] >> (4u + t) & 1u)) {   /* the off of a note that came again before it (a DAW's
                                             * loop: the earlier one's off, late): passed over, the note goes on */
            midi_held[d1] &= (uint8_t)~(0x10u << t);
            continue;
        }
        again = on && !trk[t].latch && (midi_held[d1] >> t & 1u);   /* (a note-on again before its off) */
        if (again && trk[t].arp) {          /* (the arp has it: kept as it is, no new start) */
            midi_held[d1] |= (uint8_t)(0x10u << t);
            continue;
        }
        for (m = 0; m < NT; m++)            /* LATCH OFF: the voices it started released (a note-on again without
                                             * its off: those first); ALL > SEL: whichever track it went to */
            if ((midi_held[d1] >> m & 1u) && (m == t || set.mch >= MCH_ALL)) {
                hand_off(NQ_OFF, m, MIDI_ID(d1));   /* (2.1.7: SUSTAIN holds it) */
                midi_held[d1] &= (uint8_t)~(0x11u << m);
            }
        if (on) ru_heard(n);                    /* (2.1: the ice may answer it) */
        if (on) id_vel[MIDI_ID(d1)] = tch_gain(d2 & 0x7Fu);   /* (2.1.4: TOUCH on, its velocity) */
        if (on && trk[t].latch)
            nq_note(NQ_TOGGLE, t, n, MIDI_ID(d1));
        else if (on) {
            sus_again(MIDI_ID(d1));
            nq_note(NQ_ON, t, n, MIDI_ID(d1));
            midi_held[d1] |= (uint8_t)(1u << t);
            if (again) midi_held[d1] |= (uint8_t)(0x10u << t);
        }
    }
}
static void app_idle(void)
{
    if (!idle_ok) return;
    idle_ok = 0;                                /* (not inside itself) */
    midi_in();
    mr_send();                                  /* (2.1.5) the mirror's rows out meanwhile too */
    idle_ok = 1;
}

/* the main loop's state, kept between app_step's calls (app_main's locals once; static, so a host that cannot run a
 * loop that never returns, as VIBE FM, calls app_start once and app_step every millisecond) */
static uint32_t prev, b_down, b_used, t_down[14], rec, back_page = PG_HOME, pf_keys, pf_back = PG_HOME, t_touch, as_last,
                as_next, learn_was, fac_was;
static const uint8_t WK[8] = {0, 2, 4, 6, 7, 9, 11, 12};   /* the white keys from F3: 1..4 recall A..D, 5..8 save them */
static const uint8_t WK2[8] = {14, 16, 18, 19, 21, 23, 24, 26};   /* (2.0) the next eight, G3 .. G4: DICE's moods; the
                                                 * last three, E4 .. G4, ACCIDENT's (EDIT held) */
static int8_t oct_before;                       /* the octave before the last OCT press (undone if it was a reset) */

static void app_start(void)                     /* once, at power-on: the saves, the settings, the boot screen */
{
    uint32_t k;
    ima_init();                                 /* (samples.c: the decoder's tables, before samples_poll checks a slot) */
    seq_init();
    store_boot();                               /* the working project and the slots, as the FM-1 was left */
#ifdef DINGHY_HOST
    if (store_fresh && getenv("ARCTIC_PLAIN")) store_fresh = 0;   /* (host tests: Arctic Scream's plain VA tracks, not ICE WRAITH) */
#endif
    if (store_fresh) snd_default();             /* (nothing saved: ICE WRAITH) */
    else brw_find();                            /* (2.1.6: the tracks' places in PRESETS, as they were) */
#if !defined DINGHY_HOST && !defined ARCTIC_WEB && !defined FM1_PLATFORM_FILE
    if (store_fresh) gd_page = 1;               /* (2.2: the guide, the very first start) */
#endif
#ifdef DINGHY_HOST
    if (getenv("ARCTIC_GUIDE")) gd_page = 1;     /* (host: the guide, for its screens and its test) */
#endif
    pj_slot = slot_cur;
    sys_load();                                 /* (the settings: the octave, SYSTEM's; the accent before the boot
                                                 * screen) */
#ifdef DINGHY_HOST
    if (getenv("ARCTIC_SCR")) set.scr = (uint8_t)atoi(getenv("ARCTIC_SCR")), sy_scr = set.scr;   /* (host: SCREEN OFF, for its films) */
#endif
    nw_boot();                                  /* (2.1.9: the radio again, if it was left on) */

    ui_boot();                                  /* (the boot screen, UI_BOOT_MS: ui_update moves it) */
    if (SMP_FACT_N && (k = smp_erased()) != 0u) {   /* the factory samples into the slots that hold nothing (samples.c),
                                                 * said on the boot screen while they go in (~1 s a slot) */
        uint32_t s;
        bt_note = "INSTALLING SAMPLES";
        ui_boot();
        for (s = 0; s < SMP_SLOTS; s++)
            if (k >> s & 1u) smp_factory(s);
        bt_note = 0;
        ui_boot();
    }
    if (slot_lost) {                            /* a slots' sector bad at power-on (store.c): those slots empty, said */
        char *q = put_s(hd_msg, "SLOT DATA LOST:");
        for (k = 0; k < 4u; k++)
            if (slot_lost >> k & 1u) {
                if (slot_lost != 15u) *q++ = ' ';
                *q++ = (char)('A' + k), *q = 0;
            }
        hd_until = 15000u;
    }
    if (snd_moved || snd_lost) {                /* the sounds made 64 (store.c): those past 64 moved down, or lost */
        char *q = put_s(put_u(put_s(hd_msg, "SOUNDS: "), snd_moved), " MOVED");
        if (snd_lost) put_s(put_u(put_s(q, ", "), snd_lost), " LOST");
        hd_until = 15000u;
    }
#if !defined DINGHY_HOST && !defined ARCTIC_WEB && !defined FM1_PLATFORM_FILE
    if (hl_boot.kind == 1u) {                   /* the watchdog restarted it (the main loop stood 8 s; a fault shows
                                                 * the red crash screen instead): said for ~15 s (not when only
                                                 * the chip's flag is left from an earlier one: platform.c hl_boot) */
        put_s(hd_msg, "WATCHDOG RESET");
        hd_until = 15000u;
    } else if (hl_boot.kind == 2u) {            /* the supply sagged below what the chip runs on (VDDIO, VCM, 1.2 V
                                                 * low): it restarted itself, not a power-on */
        put_s(hd_msg, "LOW VOLTAGE RESET");
        hd_until = 15000u;
    }
#endif
}

#ifdef APP_DRAW_APART                           /* (a port that draws the screen in a flow of its own, beside the sound:
                                                 * Arctic Scream VIBE) app_step leaves the drawing to app_draw, and asks
                                                 * for "everything again" by a count (one writer each side) */
static volatile uint32_t ui_force_n;
#endif
static void mr_redraw(void)                     /* (2.1.5) the mirror: everything drawn again */
{
#ifdef APP_DRAW_APART
    ui_force_n++;
#else
    if (!ui_force) ui_force = 2;                /* (2.2.1: 2, the mirror's alone: the panel not cleared, ui.c) */
#endif
}


static void tch_tracks(void)                    /* (2.1.4: TOUCH) the held keys' pressure, the most of them: the
                                                 * selected track's (the keys play it; LATCH too), its LFO deepened,
                                                 * HOWL's pressure */
{
    uint32_t k, t;
    uint8_t p = 0;
    tch_update(fm1_ms);
    for (k = 0; k < 27u; k++)
        if (tch_pv[k] > p) p = tch_pv[k];
    for (t = 0; t < NT; t++) key_press[t] = t == sel ? p : 0u;
}
static void app_step(void)                      /* one pass of the main loop: one millisecond (platform_poll) */
{
    uint32_t k, keys, down, up, rel, b, n, lit = 0, base = (uint32_t)(KEY0 + 12 * set.oct);
    int32_t d;
    platform_poll();
    sus_poll();                                 /* (2.1.7: SUSTAIN up, the notes it held go) */
    tch_tracks();
    shot_poll(fm1_ms);                          /* (2.1.4: ONE-SHOTS) */
    td_tick(fm1_ms);                            /* (2.1.4: TIDE) */
    nw_tick();                                  /* (2.1.9: Wi-Fi, Link, Bluetooth) */
    df_tick(fm1_ms);                            /* (2.1.8: DRIFT) */
    if ((fm1_in.notes | mr_keys()) != prev || fm1_in.buttons || mr_held()) t_touch = t_hand = fm1_ms;   /* (the autosave waits for the hands
                                             * to rest; SCREEN OFF counts from their last touch) */

    if ((d = enc_take(ENC_ALGORITHM)) != 0) {   /* ALGORITHM: the track */
        sel = (uint32_t)clamp((int32_t)sel + d, 0, NT - 1);
        t_touch = fm1_ms;
    }
    if ((d = enc_take(ENC_SELECT)) != 0) {   /* SELECT: SEQ held, the track's STEPS; on SEQ's pages the cursor
                                             * (the step); on HOME the tempo */
        t_touch = fm1_ms;
        if (b_down >> BTN_SEQ & 1u) {
            undo_take(UK_LEN | sel, -1);
            seq[sel].steps = clamp(seq[sel].steps + enc_accel(ENC_SELECT, d, SEQ_N - 1), 1, SEQ_N);
            b_used |= 1u << BTN_SEQ;            /* (let go: no page change) */
        } else if (PAGES[page].btn == BTN_SEQ)
            seq[sel].cursor = clamp(seq[sel].cursor + enc_accel(ENC_SELECT, d, SEQ_N - 1), 0, SEQ_N - 1);
        else if (page == PG_HOME && (!ck_ext || ck_mode == CK_LINK))   /* (a MIDI clock's tempo: not ours to turn; Link's
                                                 * is everyone's) */
            seq_bpm = clamp(seq_bpm + enc_accel(ENC_SELECT, d, 280), 20, 300);
    }
    if ((d = enc_take(ENC_PRESETS)) != 0) {   /* PRESETS: on SEQ's pages the tempo; elsewhere the saved sounds */
        t_touch = fm1_ms;
        if (PAGES[page].btn == BTN_SEQ) {
            if (!ck_ext || ck_mode == CK_LINK) seq_bpm = clamp(seq_bpm + enc_accel(ENC_PRESETS, d, 280), 20, 300);
        }
        else
            presets_turn(d);
    }

    b = fm1_input_edges(&rel);                  /* buttons pressed / released since the last call (bit = button id) */
    {
        uint32_t r2, b2 = mr_edges(&r2);        /* (2.2.1: the remote panel's, as a finger's) */
        b |= b2, rel |= r2;
    }
    if (b | rel) t_touch = t_hand = fm1_ms;
    if (scr_dark && b) scr_woke = 1, b = 0;     /* (the screen dark: a press only wakes it; let go as ever) */
    if (gd_take(b)) b = 0;                      /* (2.2: the guide: a press turns its page) */
    if ((b & OCT_BOTH) && ((fm1_in.buttons | mr_held()) & OCT_BOTH) == OCT_BOTH) {   /* OCT- and OCT+ held together: PEAK to 0 */
        if ((b & OCT_BOTH) != OCT_BOTH) set.oct = oct_before;           /* (the first one's octave step undone) */
        cpu_reset++;
        hd_say("CPU PEAK RESET");         /* (CPU NOW, PEAK: SYSTEM 2) */
    } else if ((b & (1u << BTN_OCT_DOWN)) && ((fm1_in.buttons | mr_held()) >> BTN_REC & 1u) && page != PG_SONG && !song_rec) {   /* (2.2)
                                             * REC held + OCT-: the selected track's MOTION lanes cleared (REC as
                                             * it was, no pattern cleared) */
        if (rec_hold) rec_hold = 0, rec = rec_was, rec_on = rec;
        mo_clear(sel);
    } else if ((b & (1u << BTN_OCT_DOWN)) && (b_down >> BTN_SEL & 1u)) {   /* SEL held + OCT-: the selected step's
                                             * locks cleared */
        seq_step_t *st = &seq[sel].pat[clamp(seq[sel].cur, 0, SEQ_NPAT - 1)].st[clamp(seq[sel].cursor, 0, SEQ_N - 1)];
        undo_take(UK_ONE | ++uk_n, -1);
        st->lmask = 0;
        b_used |= 1u << BTN_SEL;
        hd_say("LOCKS CLEARED");
    } else if ((b & (1u << BTN_OCT_UP)) && (b_down >> BTN_SEL & 1u)) {   /* SEL held + OCT+: the selected
                                             * track's LATCH on, off (off: its latched notes released) */
        set_latch(!trk[sel].latch);
        b_used |= 1u << BTN_SEL;
        hd_say(trk[sel].latch ? "LATCH ON" : "LATCH OFF");
    } else if ((b & OCT_BOTH) && (b_down >> BTN_EDIT & 1u)) {   /* EDIT held + OCT-: undo; + OCT+: redo */
        if (b & (1u << BTN_OCT_DOWN)) hd_say(undo() ? "NOTHING TO UNDO" : "UNDO");
        if (b & (1u << BTN_OCT_UP)) hd_say(redo() ? "NOTHING TO REDO" : "REDO");
        b_used |= 1u << BTN_EDIT;               /* (let go: no page change) */
    } else if ((b & (1u << BTN_OCT_DOWN)) && (learn_st || sy_learn == LEARN_CLEAR)) {   /* MIDI LEARN: OCT-
                                             * cancels (LEARN, CLEAR ALL) */
        learn_end(sy_learn == LEARN_CLEAR ? "NOT CLEARED" : "LEARN CANCELLED");
    } else if ((b & (1u << BTN_OCT_DOWN)) && page == PG_SYS2 && sy_fac) {   /* SAMPLES: OCT- keeps them */
        sy_fac = 0;
        hd_say("SAMPLES KEPT");
    } else if ((b & (1u << BTN_OCT_UP)) && page == PG_SYS2 && sy_fac) {   /* RESTORE: OCT+, when silent */
        if (playing || !quiet()) hd_say("STOP AND SILENCE FIRST");
        else {
            sy_fac = 0;
            hd_say("RESTORING SAMPLES"), hd_until = fm1_ms + 15000u;
            fac_at = fm1_ms + 120u;             /* (the header shows it first: the flash then stands the screen) */
        }
    } else if ((b & (1u << BTN_OCT_UP)) && page == PG_SYS2 && sy_learn == LEARN_CLEAR) {   /* CLEAR ALL: OCT+ */
        set.nlk = 0;
        set_dirty = 1, set_t = fm1_ms;
        learn_end("ALL LINKS CLEARED");
    } else if (PAGES[page].btn == BTN_SAVE) {   /* SAVE's menus: OCT+ confirms (the ACTION), OCT- backs out */
        if (b & (1u << BTN_OCT_UP)) sv_do();
        if (b & (1u << BTN_OCT_DOWN)) page = back_page;
    } else {
        if (b & (1u << BTN_OCT_DOWN)) { oct_before = set.oct; if (set.oct > -2) { set.oct--; set_dirty = 1; set_t = fm1_ms; } }
        if (b & (1u << BTN_OCT_UP)) { oct_before = set.oct; if (set.oct < 2) { set.oct++; set_dirty = 1; set_t = fm1_ms; } }
        if (b & OCT_BOTH) {                     /* (the octave in the header a moment: "OCTAVE +1") */
            char *e = put_s(hd_msg, "OCTAVE ");
            e[0] = set.oct < 0 ? '-' : '+', e[1] = (char)('0' + (set.oct < 0 ? -set.oct : set.oct)), e[2] = 0;
            hd_until = fm1_ms + 1500u;
        }
    }
    for (k = 0; k < 14u; k++)                   /* the pages: a button without a hold function on its press; one with,
                                             * when let go (unless its hold was used) */
        if ((b >> k & 1u) && (BTN_PAGES >> k & 1u)) {
            if (BTN_HOLDS >> k & 1u) {
                b_down |= 1u << k;
                b_used &= ~(1u << k);
                t_down[k] = fm1_ms;
            } else
                page = next_page(k);
        }
    ck_slot = (uint32_t)slot_cur & 3u;          /* (a MIDI clock's START plays the slot in use) */
    if (ck_trans != ck_seen) ck_seen = ck_trans, playing = seq_on;   /* (its START / STOP: PLAY follows) */
    if (song_end) song_end = 0, playing = 0;   /* (a SONG played out: stopped) */
    if (b & (1u << BTN_PLAY) && pl_jk()) b &= ~(1u << BTN_PLAY);   /* (2.2.1) as at power-on: four drones */
    if (b & (1u << BTN_PLAY)) {                 /* PLAY/STOP: all four tracks' sequences (a song: song.c) */
        playing ^= 1u;
        if (playing) dmo_play(base);                /* (2.1.6: an empty track with a DEMO sound: its part) */
        else dmo_lanes_off();                  /* (STOP: the DEMO's knob moves gone) */
        if (lk_play((int)playing)) playing ^= 1u;   /* (2.1.9: LINK: the session's PLAY / STOP, ours at its bar) */
        else nq_put(playing ? NQ_PLAY : NQ_STOP, 0, (uint32_t)slot_cur & 3u);
    }
    if (b & (1u << BTN_REC)) {
        if (page == PG_SONG || song_rec) {      /* the SONG page: song record armed (playing: from now), or ended */
            if (song_rec) {
                if (playing && song_rec == 2u) nq_note(NQ_SONG, 0, 0, 0);
                else song_rec = 0;
            } else {
                undo_take(UK_SONG | ++uk_n, -1);   /* (undo: the chain as it was) */
                undo_chain = 1;
                song_rec = 1;
                if (playing) nq_note(NQ_SONG, 0, (uint32_t)slot_cur & 3u, 1);
            }
        } else {                                /* REC: stopped, step record; playing, live record (held, see
                                             * below) */
            rec_hold = 1, rec_t = fm1_ms, rec_was = rec;
            rec ^= 1u;
            if (rec) undo_take(UK_ONE | ++uk_n, -1);   /* (undo: the recording pass) */
        }
    }
    if (rel >> BTN_REC & 1u) rec_hold = 0;
    if (rec_hold && fm1_ms - rec_t >= REC_CLEAR_MS) {   /* REC held ~1 s: the selected track's pattern
                                             * cleared (undoable), REC as before the press */
        rec_hold = 0, rec = rec_was;
        seq_tool(0u, base);
        put_s(put_u(put_s(hd_msg, "T"), sel + 1u), " CLEARED");
    }
    rec_on = rec;
    glo_held = b_down >> BTN_GLO & 1u;          /* GLO held: mutes, solos on the keys */
    if ((b_down >> BTN_HOME & 1u) && !(b_used >> BTN_HOME & 1u) && fm1_ms - t_down[BTN_HOME] >= HOLD_MS) {
        page = PG_SYSTEM;                       /* HOME held: SYSTEM */
        b_used |= 1u << BTN_HOME;
    }
    if ((rel >> BTN_SEL & 1u) && (b_down >> BTN_SEL & 1u) && !(b_used >> BTN_SEL & 1u) &&
        fm1_ms - t_down[BTN_SEL] >= HOLD_MS) {   /* SEL held, let go: the track's chord mode (no page change; a knob
                                             * turned, SEL + OCT- meanwhile: not) */
        trk[sel].chord = !trk[sel].chord;
        b_used |= 1u << BTN_SEL;
        hd_say(trk[sel].chord ? "CHORD ON" : "CHORD OFF");
    }
    sel_held = b_down >> BTN_SEL & 1u;
    if ((b_down >> BTN_ARP & 1u) && !(b_used >> BTN_ARP & 1u) && fm1_ms - t_down[BTN_ARP] >= HOLD_MS) {
        trk[sel].arp = !trk[sel].arp;           /* ARP held: the track's arp (let go: no page change) */
        b_used |= 1u << BTN_ARP;
        hd_say(trk[sel].arp ? "ARP ON" : "ARP OFF");
    }
    arp_rec = rec && playing ? (int32_t)sel : -1;   /* (REC, playing: the arp's notes recorded) */
    save_held = b_down >> BTN_SAVE & 1u;        /* SAVE held: its layer on the keys (slots A..D), their state shown */
    if ((b_down >> BTN_FX & 1u) && page != PG_PERFORM && fm1_ms - t_down[BTN_FX] >= 300u) {
        pf_back = page;                         /* FX held ~0.3 s: PERFORM (let go: back, no page change) */
        page = PG_PERFORM;
        b_used |= 1u << BTN_FX;
    }

    keys = tch_keys(fm1_in.notes, fm1_ms) | mr_keys();      /* bit k: key k (0 = F3 .. 26 = G5); (2.1.4: TOUCH) a key down once
                                                 * its velocity is read */
    down = keys & ~prev;
    up = prev & ~keys;
    if (scr_dark && down) scr_woke = 1, down = 0;   /* (the screen dark: a key only wakes it) */
    if (gd_take(down)) down = 0;                /* (2.2: the guide) */
    prev = keys;
    for (k = 0; k < 27u; k++) {
        if ((up >> k & 1u) && (pf_keys >> k & 1u)) {   /* a trick's key let go: the trick off */
            uint32_t w;
            for (w = 1; w < 8u && WK[w] != k; w++)
                ;
            pf_keys &= ~(1u << k);
            if (w < 8u) pf_held &= ~(1u << (w - 1u));
            else if (k == WK2[0]) pf_held &= ~(1u << PF_SWELL);   /* (2.2: SWELL let go: it falls) */
        }
        if ((up >> k & 1u) && gen_bk(k) >= 0 && gen_bk(k) < 4 && (gen_kd >> gen_bk(k) & 1u)) {   /* a
                                             * track's GENERATE key let go: on, off (unless another key came) */
            uint32_t w = (uint32_t)gen_bk(k);
            if (!(gen_ku >> w & 1u)) {
                char m[24];
                gen_on ^= 1u << w;
                put_s(put_s(put_u(put_s(m, "T"), w + 1u), " GENERATE "), gen_on >> w & 1u ? GM_NAME[gen_md[w] % NGM] : "OFF");
                hd_say(m);
            }
            gen_kd &= (uint8_t)~(1u << w), gen_ku &= (uint8_t)~(1u << w);
        }
        if (up >> k & 1u && key_held[k]) {      /* a held key let go: the voices it started released */
            hand_off(NQ_OFF | NQ_ECHO, (key_held[k] >> 8) & 3u, KEY_ID(k));   /* (2.1.7: SUSTAIN holds it) */
            key_held[k] = 0;
        }
        if (!(down >> k & 1u)) continue;
        gen_ku |= gen_kd;                       /* (a key pressed while a track's GENERATE key is held: that one
                                             * not switched when let go) */
        if (glo_held) {                         /* GLO held: white keys 1..4 mute T1..T4, 5..8 solo them (on, off) */
            uint32_t w;
            for (w = 0; w < 8u && WK[w] != k; w++)
                ;
            if (w < 4u) trk_mute ^= 1u << w;
            else if (w < 8u) trk_solo ^= 1u << (w - 4u);
            else shot_key(k);                   /* (2.1.4: the other keys, ONE-SHOTS) */
            b_used |= 1u << BTN_GLO;
            continue;
        }
        if (b_down >> BTN_SEQ & 1u) {           /* SEQ held + white keys 1..8: the sequencer's tools (no page change) */
            uint32_t w;
            for (w = 0; w < 8u && WK[w] != k; w++)
                ;
            if (w < 8u) {
                seq_tool(w, base);
                b_used |= 1u << BTN_SEQ;
                continue;
            }
            for (w = 0; w < 8u && WK2[w] != k; w++)
                ;
            if (w < 8u) {                       /* (2.0) SEQ held + G3 .. G4: DICE */
                dice(w, base);
                b_used |= 1u << BTN_SEQ;
                continue;
            }
        }
        if (b_down >> BTN_EDIT & 1u) {          /* (2.0) EDIT held + E4, F4, G4: ACCIDENT, a little, more, wildly */
            uint32_t w;
            for (w = 5; w < 8u && WK2[w] != k; w++)
                ;
            if (w < 8u) {
                accident(w - 5u);
                b_used |= 1u << BTN_EDIT;
                continue;
            }
        }
        if (save_held) {                        /* SAVE held: white keys 1..4 recall A..D, 5..8 save into them */
            uint32_t w;
            for (w = 0; w < 8u && WK[w] != k; w++)
                ;
            if (w < 4u) slot_do_recall(w);
            else if (w < 8u) slot_do_save(w - 4u);
            b_used |= 1u << BTN_SAVE;
            continue;
        }
        if ((b_down >> BTN_FX & 1u) && k != 0u) {   /* FX held + G3 .. F4: a trick, while its key is held */
            uint32_t w;
            for (w = 1; w < 8u && WK[w] != k; w++)
                ;
            if (w < 8u || k == WK2[0]) {        /* (2.2: the ninth, SWELL) */
                pf_keys |= 1u << k;
                pf_held |= 1u << (w < 8u ? w - 1u : PF_SWELL);
                b_used |= 1u << BTN_FX;
                continue;
            }
        }
        if ((b_down >> BTN_FX & 1u) && gen_bk(k) >= 0) {   /* FX held + GENERATE's keys (gen_key) */
            int32_t w = gen_bk(k);
            if (w < 4) gen_kd |= (uint8_t)(1u << w), gen_ku &= (uint8_t)~(1u << w);
            else gen_key((uint32_t)w);
            b_used |= 1u << BTN_FX;
            continue;
        }
        if ((b_down >> BTN_FX & 1u) && k == 0u) {   /* FX held + F3: FREEZE */
            ge_freeze ^= 1u;
            b_used |= 1u << BTN_FX;
            continue;
        }
        n = sc_snap(base + k);                  /* (a SCALE: its nearest note) */
        ch_last = (int32_t)n;
        if (rec && !(playing && trk[sel].arp)) {   /* REC: the note into the track's sequence (stopped: the
                                             * cursor's step, the cursor on; playing: the nearest step), heard while
                                             * held (ARP on, playing: the arp's notes instead, arp.c) */
            int32_t i = playing ? seq_nearest(sel) : seq[sel].cursor;
            if (i >= 0) seq_write(sel, i, n, trk[sel].chord ? chord_step(sel) : 0u);   /* (chord mode: a chord
                                             * step, its chord as it is now) */
            if (!playing) seq[sel].cursor = (seq[sel].cursor + 1) % clamp(seq[sel].steps, 1, SEQ_N);
        }
        ru_heard(n);                            /* (2.1: the ice may answer it) */
        if (trk[sel].latch && !rec)             /* (LATCH ON: that key's voices on, or off) */
            id_vel[KEY_ID(k)] = tch_gain(tch_v[k]), nq_note(NQ_TOGGLE | NQ_ECHO | NQ_OCT(set.oct), sel, n, KEY_ID(k));
        else {
            id_vel[KEY_ID(k)] = tch_gain(tch_v[k]);   /* (2.1.4: TOUCH, its velocity) */
            sus_again(KEY_ID(k));
            nq_note(NQ_ON | NQ_ECHO | NQ_OCT(set.oct), sel, n, KEY_ID(k));
            key_held[k] = (uint16_t)(0x8000u | sel << 8);
        }
    }
    for (k = 0; k < 14u; k++)                   /* the buttons let go: their page (unless the hold was used) */
        if ((rel >> k & 1u) && (b_down >> k & 1u)) {
            if (!(b_used >> k & 1u)) {
                if (k == BTN_SAVE && PAGES[page].btn != BTN_SAVE) back_page = page;   /* (OCT- comes back here) */
                page = next_page(k);
            }
            if (k == BTN_FX && page == PG_PERFORM) page = pf_back;   /* (PERFORM: back where it was) */
            b_down &= ~(1u << k);
        }

    for (k = 0; k < 4u; k++)                    /* KNOB 1..4: the page's four (SEL held: SEQ's pages, the step's locks;
                                             * SEL let go then: no chord mode) */
        if ((d = enc_take(ENC_KNOB1 + k)) != 0) {
            if ((b_down >> BTN_SEL & 1u) && PAGES[page].btn == BTN_SEQ) lock_turn(k, d);
            else knob_turn(page, k, d), learn_knob(page, k), help_knob(page, k);   /* (LEARN: this one's parameter;
                                             * 2.2, HELP: its line) */
            if (((fm1_in.buttons | mr_held()) >> BTN_REC & 1u) && page != PG_SONG && !song_rec) {   /* (2.2) REC held: MOTION, this knob's
                                             * move (REC's own press undone, no pattern cleared) */
                if (!mo_rec && rec_hold) rec_hold = 0, rec = rec_was, rec_on = rec;
                mo_knob(page, k);
            }
            if (page == PG_HOME) home_say(k);   /* (HOME: what it changed, in the header a moment) */
            if (d > 0) fx_send_on(page);        /* (GRAIN, DELAY turned up, the track sending nothing: its send on) */
            if (b_down >> BTN_SEL & 1u) b_used |= 1u << BTN_SEL;
            t_touch = fm1_ms;
        }

    if (sy_learn == LEARN_ON && !learn_st) learn_st = 1;   /* MIDI LEARN: LEARN turned to: TURN A KNOB; */
    if (sy_learn != LEARN_ON && learn_st) learn_st = 0;    /* turned away: no more */
    if (sy_learn == LEARN_CLEAR && (page != PG_SYS2 || !learn_was)) {   /* CLEAR ALL: OCT+ (away: back to OFF) */
        if (page != PG_SYS2) sy_learn = LEARN_OFF;
        else hd_say("OCT+: CLEAR ALL LINKS");
    }
    learn_was = sy_learn == LEARN_CLEAR;
    if (sy_fac && page != PG_SYS2) sy_fac = 0;   /* SAMPLES: away, back to KEEP; RESTORE turned to: said */
    if (sy_fac && !fac_was) hd_say(SMP_FACT_N ? "OCT+: RESTORE SAMPLES" : "OCT+: CLEAR SAMPLES");
    fac_was = sy_fac != 0;
    if (fac_at && (int32_t)(fm1_ms - fac_at) >= 0) {   /* RESTORE: the four factory samples (~5 s) */
        uint32_t s, rc = 0;
        fac_at = 0;
        for (s = 0; s < SMP_SLOTS && !rc; s++) rc = smp_factory(s);
        hd_say(SMP_FACT_N ? rc ? "RESTORE FAILED" : "SAMPLES RESTORED" : rc ? "CLEAR FAILED" : "SAMPLES CLEARED");
    }
    sys_sync();
    if ((page == PG_FMALGO || page == PG_FMOP) && sel_eng() != ENG_FM) page = PG_SOUND;   /* (not FM now: SOUND) */
    if (page == PG_LOOP && sel_eng() != ENG_HOWL) page = PG_SOUND;   /* (not HOWL now: SOUND) */

    midi_in();                                  /* MIDI in (USB, the TRS jack): notes, CCs, pressure */
    if (midi_touch) t_touch = fm1_ms, midi_touch = 0;
    midi_out();                                 /* the notes out over USB-MIDI (the echoes from the audio ISR) */
    mod_out();                                  /* (1.5.2) MOD OUT: the tracks' LEVEL and LFO as CC */

    base = (uint32_t)(KEY0 + 12 * set.oct);
    for (k = 0; k < nlat && k < NV; k++) {      /* the selected track's notes, on the keys they came from: the
                                             * physical key (never the note after SCALE or chord), a MIDI note's
                                             * number as it came, a step's note */
        uint32_t id = lat_id[k], o = lat_src[k] == SRC_SEQ ? lat_root[k] : id >= MIDI_ID(0) ? id - MIDI_ID(0) : 255u;
        if (lat_trk[k] != sel || lat_src[k] == SRC_ARP) continue;   /* (the arp's: its keys, below) */
        if (lat_src[k] == SRC_KEY && id < 27u) {   /* (1.4: on the key that plays it now: its octave's
                                             * keys moved by OCT- / OCT+ since; off the keys: none lit) */
            int32_t p = (int32_t)id + (lat_oct[k] ? 12 * ((int32_t)lat_oct[k] - 3 - set.oct) : 0);
            if (p >= 0 && p < 27) lit |= 1u << p;
        } else if (o >= base && o < base + 27u) lit |= 1u << (o - base);
    }
    for (k = 0; k < arp[sel].n && k < ARP_N; k++) {   /* ARP: the keys (MIDI notes) in its list */
        uint32_t id = arp[sel].id[k], o = id >= MIDI_ID(0) ? id - MIDI_ID(0) : 255u, ao = arp[sel].oct[k];
        int32_t p = (int32_t)id + (ao ? 12 * ((int32_t)ao - 3 - set.oct) : 0);   /* (1.4: as the notes' above) */
        if (id < 27u) { if (p >= 0 && p < 27) lit |= 1u << p; }
        else if (o >= base && o < base + 27u) lit |= 1u << (o - base);
    }
    lit |= kl_keys();                           /* (2.2) JIEHKKI's notes, RUOHCAT's flashes (a layer held: its own below) */
    if (b_down >> BTN_SEQ & 1u)                 /* (SEQ held: the tools' eight keys lit; 2.0: DICE's eight too) */
        for (k = 0; k < 8u; k++) lit |= 1u << WK[k] | 1u << WK2[k];
    if (b_down >> BTN_EDIT & 1u)                /* (2.0: EDIT held: ACCIDENT's three) */
        for (k = 5; k < 8u; k++) lit |= 1u << WK2[k];
    if (glo_held) {                             /* (GLO held: keys 1..4 lit for the tracks muted, 5..8 soloed; 2.1.4:
                                             * the ONE-SHOT playing) */
        for (lit = 0, k = 0; k < 4u; k++) lit |= (trk_mute >> k & 1u) << WK[k] | (trk_solo >> k & 1u) << WK[4u + k];
        if (sh_now >= 0) lit |= 1u << SHOT_KEY[sh_now];
    }
    if (save_held)                              /* (SAVE held: keys 1..4 lit for the slots used) */
        for (lit = 0, k = 0; k < 4u; k++) lit |= (uint32_t)slot_used(k) << WK[k];
    if (b_down >> BTN_FX & 1u) {                /* (FX held: the eight tricks' keys glow; one on: lit; V2: GENERATE's
                                             * eight black keys glow, T1 .. T4's lit while they generate) */
        for (k = 0; k < 8u; k++) lit |= (k ? pf_held >> (k - 1u) & 1u : ge_freeze & 1u) << WK[k];
        lit |= (pf_held >> PF_SWELL & 1u) << WK2[0];   /* (2.2: SWELL) */
        for (k = 0; k < 4u; k++) lit |= (gen_on >> k & 1u) << BK[k];
    }
    for (k = 0; k < 27u; k++) {
        uint32_t wk, bk;
        for (wk = 0; wk < 8u && WK[wk] != k; wk++)
            ;
        for (bk = 0; bk < 8u && BK[bk] != k; bk++)
            ;
        led_set(KEY_LED(k), lit >> k & 1u);
        led_glow(KEY_LED(k), ((wk < 8u || bk < 8u) && (b_down >> BTN_FX & 1u)) || (glo_held && wk == 8u));   /* (2.1.4:
                                             * GLO held, the ONE-SHOTS' keys glow) */
    }
    led_set(BTN_OCT_DOWN, set.oct < 0);
    led_set(BTN_OCT_UP, set.oct > 0);
    for (k = 0; k < 14u; k++)                   /* the button whose page is open */
        if (BTN_PAGES >> k & 1u) led_set(k, PAGES[page].btn == k);
    led_set(BTN_PLAY, playing || pl_held);
    led_set(BTN_REC, rec || song_rec);

    jk_tick(fm1_ms, t_touch - t_hand < 0x80000000u ? t_touch : t_hand);   /* (2.0) JIEHKKI, RUOHCAT */
    pgl_tick(fm1_ms);                           /* (2.0) PRESETS' glide */
    if (jk_sleep) jk_sleep = 0, scr_dark = 1, scr_aur = 0, lcd_light(0);   /* (its piece over: dark till a touch) */
    if (scr_woke) {                             /* SCREEN OFF: a touch woke it; no touch so long: dark (the panel keeps
                                             * its picture; nothing drawn meanwhile); GUOVSSAHAS: the aurora */
#ifdef APP_DRAW_APART
        if (scr_aur) ui_force_n++;
#else
        if (scr_aur) ui_force = 1;
#endif
        scr_woke = scr_dark = scr_aur = 0;
        lcd_light(1);
    } else if (!scr_dark && set.scr && fm1_ms - t_hand >= SCR_S[set.scr % NSCR] * 1000u) {
        scr_dark = 1;
        if (set.scr == SCR_NORD || set.scr == SCR_PERS) scr_aur = 3;   /* (2.2: NORDLYS, ui.c's ui_nordlys) */
        else if (set.scr == SCR_PIC || set.scr == SCR_AUR) scr_aur = 2;   /* (2.1.6: GUOVSSAHAS the northern lights' card,
                                                 * tundra_aurora, moving, always: ui.c's ui_govva; JAHKI's seasons on
                                                 * GOVVA only) */
        else lcd_light(0);
    }
    batt_poll();
#ifndef APP_DRAW_APART
    if (!scr_dark || scr_aur) {
        idle_ok = 1;                            /* (2.0) MIDI in while the screen's DMA runs (app_idle) */
        if (scr_aur == 3u) ui_nordlys(fm1_ms);
        else if (scr_aur == 2u) ui_govva(fm1_ms);
        else if (scr_aur) ui_aurora(fm1_ms);
        else ui_update(set.oct);
        idle_ok = 0;
    }
#endif
    if (midi_touch) t_touch = fm1_ms, midi_touch = 0;
#ifdef DINGHY_HOST
    rd_host();                                  /* (host mode: a reader listening, the words' dump) */
#endif
    speak();                                    /* (1.5) the screen reader: what changed, said */
    ann_tick(fm1_ms);
    if (po_on()) {                              /* (1.5.2) PANEL OUT: the panel as it is now, MASTER 0 .. 127 */
        uint32_t m = (uint32_t)mr_master(fm1_master()) << 8, r = 0, q;
        for (q = 1u << 20; q; q >>= 2)          /* (MASTER is squared, Q12: its square root, 0 .. 1023) */
            if (m >= r + q) m -= r + q, r = (r >> 1) + q; else r >>= 1;
        po_tick(fm1_ms, fm1_in.buttons | mr_held(), fm1_in.notes | mr_keys(), set.oct, (uint32_t)(KEY0 + 12 * set.oct), (int32_t)(r >> 3));
    }
    {                                           /* (1.5) a screen reader's SysEx (F0 7D 53 52), (1.5.2) PANEL OUT's
                                             * (F0 7D 50 4F), before the editor's */
        const uint8_t *fp;
        uint32_t fn;
        if (sysex_get(&fp, &fn) && (ann_frame(fp, fn, fm1_ms) || po_frame(fp, fn, fm1_ms) || mr_frame(fp, fn, fm1_ms) || nw_frame(fp, fn)))
            sysex_done();
    }
    mr_tick(fm1_ms);                            /* (2.1.5) SCREEN MIRROR: the rows painted, out as USB has room */
    if ((fm1_ms & 127u) == 0u) {                /* (its name of the sound: the track and its source) */
        char nm[24], *e = nm;
        *e++ = 'T', *e++ = (char)('1' + sel), *e++ = ' ';
        for (const char *s = sel_engine()->name; *s && e < nm + sizeof nm - 1; s++) *e++ = *s;
        *e = 0;
        mr_name(nm, fm1_ms);
    }
#ifdef ARCTIC_STRESS
    stress_poll();
#endif
    tapefx_poll();                              /* (TAPE: SATURATION's curve, when the knob has moved) */
    samples_poll(quiet() && !playing);          /* an upload's frame (writes only while nothing sounds, never while
                                             * the sequencer plays), the slots' checks */

    {                                           /* (a save waits for silence: since when) */
        uint32_t w = !playing && !pl_held && (as_wait || sv_pend >= 0) && !save_gate(fm1_ms - t_touch);   /* (2.2.1: the drones
                                                 * PLAY holds, as the sequencer) */
        if (w && !sv_wait) sv_said = fm1_ms;
        sv_wait = w;
    }
    if (set_dirty && save_gate(fm1_ms - t_touch) && !playing && fm1_ms - set_t > (usb_recording() ? SAVE_REST_REC_MS : 2000u)) {   /* 2 s
                                             * after the change, when silent (a computer recording from the USB
                                             * audio: a minute, SAVE_REST_REC_MS) */
        hush(1);
        settings_save(&set, sizeof set);
        hush(0);
        set_dirty = 0;
    }
    {                                           /* the overload guard let a voice go: said */
        static uint32_t shed_seen;
        if (shed_n != shed_seen) shed_seen = shed_n, hd_say("CPU FULL: NOTE DROPPED");
    }
    if (!playing && sv_pend >= 0) {             /* SOUNDS: a SAVE or CLEAR that waited for the stop */
        sv_sound((uint32_t)sv_pend, sv_pend_slot, sv_pend_cat, sv_pend_trk);
        sv_pend = -1;
    }
    mo_tick((fm1_in.buttons | mr_held()) >> BTN_REC & 1u);            /* (2.2) MOTION: a move taken, the lanes played */
    /* the autosave: the sequencer standing, the hands at rest 2.5 s, at most every 20 s, if anything changed, no voice
     * sounding (a release, a latched note: it waits, the header says so); a failed one: again in 3 s, the header
     * says so */
    if (playing) as_wait = 0;
    if (!playing && !ed_open() && fm1_ms >= as_next &&
        (as_force || (fm1_ms - t_touch >= (usb_recording() ? SAVE_REST_REC_MS : 2500u) &&
                      (!as_last || fm1_ms - as_last >= 20000u)))) {   /* (an editor's PUT open: its bytes are in
                                             * st_img; a save asked for: now) */
        uint32_t g = st_gen;
        as_next = fm1_ms + 500u;
        if (!save_gate(fm1_ms - t_touch) && !as_force)   /* (no flash while a voice sounds or the output is above
                                             * -60 dBFS, 2.2.0: it waits, if there is anything) */
            as_wait = (uint32_t)autosave_due();
        else {
            int rc;
            as_wait = 0;
            hush(1);
            rc = autosave();
            hush(0);
            if (rc) {
                as_err = 1;
                as_next = fm1_ms + 3000u;
            } else {
                as_err = 0, as_force = 0;
                if (st_gen != g) as_last = fm1_ms ? fm1_ms : 1u;
            }
        }
    }
}

#ifdef APP_DRAW_APART
static void app_draw(void)                      /* the screen as app_step draws it on the FM-1, from the port's other flow:
                                                 * it reads what the sound's flow writes, never writes it (no MIDI in
                                                 * while it draws: idle_ok stays 0) */
{
    static uint32_t force_seen;
    uint32_t aur = scr_aur;
    if (ui_force_n != force_seen) force_seen = ui_force_n, ui_force = 1;
    if (scr_dark && !aur) return;
    if (aur == 3u) ui_nordlys(fm1_ms);
    else if (aur == 2u) ui_govva(fm1_ms);
    else if (aur) ui_aurora(fm1_ms);
    else ui_update(set.oct);
}
#endif

static void app_main(void)
{
    app_start();
    for (;;)
        app_step();
}

#ifdef ARCTIC_WEB
#include "../../web/editor_web.c"                 /* (the browser build only: what the editor page asks of it) */
#endif
