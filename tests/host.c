/* SPDX-License-Identifier: GPL-3.0-only */
/* GR!MM changes (file names): Copyright (C) 2026 GR!MM */
/* A fake FM-1 on a computer: the app (firmware/src/arctic.c) runs unchanged on it. platform.c includes
 * this file instead of the hardware when DINGHY_HOST is set. A script presses keys over time; out come
 * the screen (PPM, at the times SHOT asks) and the sound (WAV, as the FM-1 sends it over USB). fm1_ticks() is this
 * computer's clock: the longest app_audio() goes out at the end, as a share of its 5.8 ms (the FM-1's is its own).
 *
 *   mkdir -p build/host
 *   cc -O2 -Wall -DDINGHY_HOST -Ifirmware/src -Ifirmware/gen -o build/host/arctic firmware/src/arctic.c
 *   build/host/arctic build/host/arctic        (-> build/host/arctic.wav, build/host/arctic-<ms>.ppm)
 *   build/host/arctic OUT script.txt [FPS]    (your own script; with FPS: OUT-NNNNN.ppm, a frame every 1/FPS s:
 *                                             a film of your firmware, e.g. ffmpeg -r 30 -i OUT-%05d.ppm ...)
 *
 * Change SCRIPT below to try your own app. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef APP_NAME
#define APP_NAME "DINGHY"
#endif
#ifndef APP_VER
#define APP_VER "0.0"
#endif
#define FS 44100u
#define HALF_FRAMES 256u
/* (2.2) ARCTIC_TAPS=PREFIX: each track as mixed (after its filter, at its LEVEL and PAN, before the effects) to
 * PREFIX-T1.f32 .. T4.f32, mono float32 at FS, a block at a time (silent tracks: zeros): a film's waves */
static float host_trk_b[4][HALF_FRAMES];
#define HOST_TAP(t, x, n, g) host_trk_tap(t, x, n, g)
static void host_trk_tap(uint32_t t, const int32_t *x, uint32_t n, const int32_t *g)
{
    uint32_t i;
    if (t < 4u && n <= HALF_FRAMES)
        for (i = 0; i < n; i++) host_trk_b[t][i] = (float)x[i] * (float)(g[0] + g[1]) / 65536.0f;
}

static volatile uint32_t fm1_ms;
static struct { uint32_t notes, buttons; } fm1_in;
static uint32_t host_edges, host_rel, host_tap;   /* buttons pressed, let go since the last call; tapped (up next ms) */
static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t b = host_edges;
    *released = host_rel;
    host_edges = host_rel = 0;
    return b;
}
static uint32_t fm1_input_note_edges(void) { return 0; }   /* (the script sets fm1_in.notes) */
static int32_t host_enc[7];
static int32_t fm1_enc_take(uint32_t e) { int32_t n = host_enc[e % 7u]; host_enc[e % 7u] = 0; return n; }
#define FM1_TICKS_PER_US 24u
static uint32_t fm1_ticks(void)                 /* 24 MHz, as the FM-1's TIMER4: here the computer's clock */
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)ts.tv_sec * 24000000u + (uint32_t)ts.tv_nsec / 1000u * 24u;
}
static uint32_t host_lit;                       /* (1.4) the 27 keys' lights, as last set (T probe: "lit") */
static void fm1_led_key(uint32_t id, int on)
{
    if (id >= 14u && id < 14u + 27u) host_lit = on ? host_lit | 1u << (id - 14u) : host_lit & ~(1u << (id - 14u));
}
static void fm1_led_glow(uint32_t id, int on) { (void)id; (void)on; }

/* the screen: 240 x 240 RGB565, as the ST7789 gets it (gfx.c sends the bytes swapped) */
static uint16_t fb[240 * 240];
static void lcd_sync(void) {}
static uint32_t host_dark;                      /* (SCREEN OFF: the backlight off) */
static void lcd_light(int on) { host_dark = !on; }
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    for (j = y; j < y + h && j < 240u; j++)
        for (i = x; i < x + w && i < 240u; i++)
            fb[j * 240u + i] = c;
#ifdef LCD_MIRROR
    LCD_MIRROR_FILL(x, y, w, h, c);             /* (2.1.5) as lcd.c: what is painted, to the mirror too */
#endif
}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (x + i < 240u && y + j < 240u) {
                uint16_t c = px[j * w + i];
                fb[(y + j) * 240u + x + i] = (uint16_t)(c >> 8 | c << 8);
            }
#ifdef LCD_MIRROR
    LCD_MIRROR_BLIT(x, y, w, h, px);
#endif
}
#define CV_MAX (240u * 64u)
#include "gfx.c"

static uint8_t host_store[256 + 4];             /* (valid, its size; then the bytes: as the FM-1's sector, a load of
                                                 * another size fails) */
static int settings_load(void *p, uint32_t n)
{
    if (host_store[0] != 1 || n > 256u || n != (host_store[1] | (uint32_t)host_store[2] << 8)) return -1;
    memcpy(p, host_store + 4, n);
    return 0;
}
static int settings_save(const void *p, uint32_t n)
{
    host_store[0] = 1, host_store[1] = (uint8_t)n, host_store[2] = (uint8_t)(n >> 8);
    memcpy(host_store + 4, p, n);
    printf("%6u ms  settings saved (%u B)\n", fm1_ms, n);
    return 0;
}

static uint8_t mq[64][3];
static uint32_t mq_w, mq_r;
static int midi_get(uint8_t *st, uint8_t *d1, uint8_t *d2)
{
    if (mq_r == mq_w) return 0;
    *st = mq[mq_r % 64u][0]; *d1 = mq[mq_r % 64u][1]; *d2 = mq[mq_r % 64u][2];
    mq_r++;
    return 1;
}
#ifdef ARCTIC_STRESS
static void stress_midi_out(uint32_t st, uint32_t d1);   /* (tests/stress_check.c: what is on out there) */
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2) { (void)d2; stress_midi_out(st, d1); }
#else
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2) { printf("%6u ms  MIDI out %02X %u %u\n", fm1_ms, st, d1, d2); }
#endif
static uint32_t midi_room(void) { return 64u; }
#ifdef ARCTIC_STRESS                             /* (the stress test: a battery going round its levels, 4 s a step) */
static int32_t batt_raw(void) { return 500 + (int32_t)((fm1_ms / 4000u * 13u) % 110u); }
static int usb_powered(void) { return (fm1_ms / 60000u) % 3u == 2u; }
#else                                           /* (no battery here: no icon) */
static int32_t batt_raw(void) { return -1; }
static int usb_powered(void) { return 0; }
#endif

/* Arctic Scream: the sample area (platform.c's, 288 KiB), here RAM, erased as a new FM-1's: at boot the firmware writes its four
 * factory samples in (samples.c), as on the device; no USB, so no SysEx (no uploads) */
#define SAMPLE_AREA_LEN 0x48000u
static uint8_t fake_flash[SAMPLE_AREA_LEN];
static const uint8_t *sample_flash(void) { return fake_flash; }
static int sample_flash_erase(uint32_t off)
{
    uint32_t i;
    if ((off & 0xFFFu) || off >= SAMPLE_AREA_LEN) return -8;
    for (i = 0; i < 4096u; i++) fake_flash[off + i] = 0xFF;
    return 0;
}
static int sample_flash_write(uint32_t off, const void *p, uint32_t n)   /* NOR: a write only clears bits */
{
    const uint8_t *s = p;
    uint32_t i;
    if (off >= SAMPLE_AREA_LEN || n > SAMPLE_AREA_LEN - off) return -8;
    for (i = 0; i < n; i++) fake_flash[off + i] &= s[i];
    return 0;
}
/* Arctic Scream: the save sectors (store.c), here RAM, erased at the start: nothing saved */
#define SAVE_NSECT 6u
static uint8_t fake_save[SAVE_NSECT][4096];
static const uint8_t *save_flash(uint32_t i)
{
    static int init;
    if (!init) { memset(fake_save, 0xFF, sizeof fake_save); init = 1; }
    return i < SAVE_NSECT ? fake_save[i] : 0;
}
static int save_flash_erase(uint32_t i)
{
    if (i >= SAVE_NSECT) return -8;
    (void)save_flash(0);
    memset(fake_save[i], 0xFF, 4096u);
    printf("%6u ms  flash sector %u erased (a save)\n", fm1_ms, i);   /* (tests/rc11_test.py: when) */
    return 0;
}
static uint32_t usb_drops(void) { return 0u; }   /* (no USB audio here) */
static uint32_t stk_main(void) { return 0u; }   /* (1.5.2: the stacks are measured on the FM-1 only) */
static uint32_t stk_irq(void) { return 0u; }
#define STK_MAIN_SZ 0u
#define STK_IRQ_SZ 0u
static uint32_t host_rec_from = 1, host_rec_to;   /* (ARCTIC_USB_REC=FROM,TO: a computer reads the USB audio from FROM to TO ms) */
static int usb_recording(void) { return fm1_ms >= host_rec_from && fm1_ms < host_rec_to; }
static uint32_t host_vsteps[2];                 /* (2.2: voices.c, ARCTIC_CPU2: the voices' control steps rendered on
                                                 * this core, on the second: said at the end) */
static uint32_t c1_sim;                         /* (2.2: ARCTIC_CPU2=1: arctic.c's SPACE as on the second core, a block
                                                 * behind) */
static uint32_t cpu_hot_force;                  /* (2.2: ARCTIC_CPU_HOT=1: arctic.c's CPU guard as if the blocks ran hot) */
static uint32_t host_feed;                      /* (2.2: ARCTIC_USB_FEED=1: the computer takes the sound while it records) */
static int32_t host_usb_pk;                     /* (the USB sound's peak since the last probe: "usbpk MS PEAK") */
static int usb_feeding(void) { return host_feed && usb_recording(); }   /* (no USB audio ring here: its peak only) */
static void usb_feed(const int32_t *x, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < 2u * n; i++)
        if ((x[i] < 0 ? -x[i] : x[i]) > host_usb_pk) host_usb_pk = x[i] < 0 ? -x[i] : x[i];
}
static void compat_exit(void);                  /* (tests/compat.c) */
static int save_flash_write(uint32_t i, uint32_t off, const void *p, uint32_t n)   /* NOR: a write only clears bits */
{
    const uint8_t *s = p;
    uint32_t k;
    if (i >= SAVE_NSECT || off >= 4096u || n > 4096u - off) return -8;
    (void)save_flash(0);
    for (k = 0; k < n; k++) fake_save[i][off + k] &= s[k];
    return 0;
}
#ifdef ARCTIC_STRESS                             /* (the stress test: a frame put in host_sx as from USB; the replies) */
static uint8_t host_sx[640];
static uint32_t host_sx_n, host_sx_ready;
static void stress_sysex_out(const uint8_t *p, uint32_t n);
static int sysex_get(const uint8_t **p, uint32_t *n)
{
    if (!host_sx_ready || !host_sx_n || host_sx[0] != 0x7Du) return 0;
    *p = host_sx, *n = host_sx_n;
    return 1;
}
static void sysex_done(void) { host_sx_ready = 0; }
static int sysex_send(const uint8_t *p, uint32_t n) { stress_sysex_out(p, n); return 0; }
#else                                           /* (a script's "sysex": a frame as from the editor, e.g. a sound) */
static const uint8_t *host_sx;
static uint32_t host_sx_n;
static int sysex_get(const uint8_t **p, uint32_t *n)
{
    if (!host_sx_n) return 0;
    *p = host_sx, *n = host_sx_n;
    return 1;
}
static void sysex_done(void) { host_sx_n = 0; }
static int sysex_send(const uint8_t *p, uint32_t n) { (void)p; (void)n; return 0; }
#endif
/* (Arctic Scream 1.5) the screen reader's frames (announce.c): a SAY printed ("said: ..."), and with ARCTIC_SAID_LOG
 * appended to that file as "MSG<tab>text" ("WARN" with ANN_KEEP), for fm1-reader's tools/audit.mjs */
static int ann_wire_send(const uint8_t *p, uint32_t n)
{
    static FILE *log;
    static int opened;
    if (n < 7u) return 0;
    if (p[4] == 16u) {
        printf("%6u ms  said%s: %.*s\n", fm1_ms, p[5] & 2u ? " (keep)" : "", (int)(n - 7u), (const char *)p + 6);
        if (!opened) opened = 1, log = getenv("ARCTIC_SAID_LOG") ? fopen(getenv("ARCTIC_SAID_LOG"), "a") : 0;
        if (log) fprintf(log, "%s\t%.*s\n", p[5] & 2u ? "WARN" : "MSG", (int)(n - 7u), (const char *)p + 6), fflush(log);
    } else if (p[4] == 1u)
        printf("%6u ms  reader HELLO: %.*s\n", fm1_ms, (int)(n - 7u), (const char *)p + 6);
    return 0;
}
/* (1.5.2) PANEL OUT's frames (panel_out.c): printed as "panel: cmd args.." (tests/panel_out_test.py) */
static int po_wire_send(const uint8_t *p, uint32_t n)
{
    uint32_t i;
    if (n < 6u) return 0;
    printf("%6u ms  panel:", fm1_ms);
    for (i = 4; i + 1u < n; i++) printf(" %u", p[i]);
    printf("\n");
    return 0;
}

/* (2.1.5) SCREEN MIRROR's frames (mirror.c), read as an app would: the rows painted into mr_fb, the names printed
 * ("mirror name: .."); ARCTIC_MR_RATE: at most so many messages a millisecond (a slow USB: rows dropped, everything
 * asked for again); at the end "mirror: .." with how many pixels differ from the screen (tests/mirror_test.py) */
static uint16_t mr_fb[240 * 240];
static void mr_tick(uint32_t now);                 /* (mirror.c's: at the end, what waits sent first) */
static int mr_stale(uint32_t y);                   /* (mirror.c's: a row not yet as the screen has it) */
static uint32_t mr_msgs, mr_bytes, mr_bad, mr_rate_t, mr_rate_n, mr_last_ms, mr_flush;
static int mr_wire_send(const uint8_t *p, uint32_t n)
{
    static int rate = -1;
    uint32_t y, x, i;
    if (rate < 0) rate = getenv("ARCTIC_MR_RATE") ? atoi(getenv("ARCTIC_MR_RATE")) : 0;
    if (rate && !mr_flush) {
        if (mr_rate_t != fm1_ms) mr_rate_t = fm1_ms, mr_rate_n = 0;
        if (mr_rate_n >= (uint32_t)rate) return -1;
        mr_rate_n++;
    }
    if (n < 6u || p[0] != 0xF0u || p[1] != 0x7Du || p[2] != 'F' || p[3] != 'S' || p[n - 1u] != 0xF7u || n > 70u) {
        mr_bad++;
        return 0;
    }
    for (i = 1; i + 1u < n; i++)
        if (p[i] & 0x80u) mr_bad++;
    if (p[4] == 2u) {
        printf("%6u ms  mirror name: %.*s\n", fm1_ms, (int)(n - 6u), (const char *)p + 5);
        return 0;
    }
    if (p[4] == 5u) {                           /* (2.2.1) Key Lights: 18 bytes, 7-bit; printed when they change */
        static uint32_t last = 0xFFFFFFFFu;
        uint32_t lk = p[5] | (uint32_t)p[6] << 7 | (uint32_t)p[7] << 14 | (uint32_t)p[8] << 21, lb = p[9] | (uint32_t)p[10] << 7;
        if (n != 18u) { mr_bad++; return 0; }
        for (i = 5; i < 17u; i++) if (p[i] & 0x80u) mr_bad++;
        if ((lk ^ lb << 27) != last) last = lk ^ lb << 27, printf("%6u ms  mirror lights: keys %07x buttons %04x\n", fm1_ms, lk, lb);
        return 0;
    }
    if (p[4] != 1u || n < 14u || (n - 10u) % 4u) {
        mr_bad++;
        return 0;
    }
    y = p[5] | (uint32_t)p[6] << 7, x = p[7] | (uint32_t)p[8] << 7;
    for (i = 9; i + 4u <= n - 1u; i += 4u) {
        uint32_t k = p[i], c = p[i + 1u] | (uint32_t)p[i + 2u] << 7 | (uint32_t)p[i + 3u] << 14;
        if (!k || y >= 240u || x + k > 240u || c > 0xFFFFu) {
            mr_bad++;
            return 0;
        }
        while (k--) mr_fb[y * 240u + x++] = (uint16_t)c;
    }
    mr_msgs++, mr_bytes += n, mr_last_ms = fm1_ms;
    return 0;
}

static void app_audio(int32_t *out, uint32_t n);
static int32_t host_master = 4092;              /* the MASTER knob as the app reads it (fm1_master, Q12): all
                                                 * the way up, as the USB audio always was here; ARCTIC_MASTER: the knob
                                                 * 0 .. 1023 (squared, as platform.c) */
static int32_t fm1_master(void) { return host_master; }
static uint8_t host_tvel[27], host_tpress[27];  /* (2.1.4) the script's "touch K VEL PRESS": what key K would read with
                                                 * TOUCH on (firmware/src/touch.c); VEL 0: no reading */
static volatile int8_t fm1_jack = -1;           /* the headphone jack (SOUND AUTO): not read (the whole range, as before);
                                                 * the script's "jack 1" headphones in, "jack 0" nothing plugged */
static void app_main(void);

/* the script: at t ms, keys down (bit k = key k, 0 = F3), a button edge, a MIDI message, an encoder turned. A script
 * file (the second argument) replaces it, a line each: "T keys MASK" (hex or decimal), "T btn ID" (a tap: let go the
 * next millisecond), "T down ID" / "T up ID" (held, let go), "T midi ST D1 D2" (USB), "T trs ST D1 D2" (the TRS jack),
 * "T enc ID STEPS" (ENC_ id, + = clockwise), "T sysex HEX HEX .." (a frame after F0, as the editor sends it: without F0
 * and F7), "T end"; "T clock usb|trs BPMx10 MS" (MIDI clock pulses from T for MS ms, each at its exact time;
 * BPMx10 0: none from T), "T probe" (the clock's and the sequencer's state out: tests/probe.c) */
typedef struct { uint32_t t, keys; int btn; uint8_t st, d1, d2; int enc, steps, kind, src; uint32_t a, b;
                 const uint8_t *sx; uint32_t sxn; } host_ev_t;
enum { HK_PLAIN, HK_CLOCK, HK_PROBE, HK_JACK, HK_TOUCH };          /* (kind) */
static void host_probe(void);                   /* (tests/probe.c) */
#define CHORD1 (1u << 7 | 1u << 11 | 1u << 14)                  /* C E G (C4 .. G4 at OCTAVE +0) */
#define CHORD2 (1u << 2 | 1u << 5 | 1u << 9)                   /* G Bb D (G3 .. D4) */
#define DOWN 0x100                                              /* btn: held from now (a btn alone: a tap, 1 ms) */
#define UP 0x200                                                /* .. let go */
static const host_ev_t SCRIPT0[] = {
    /* T1: a VA chord sent to GRAIN; T2: a SAMPLE chord (slot 1: empty in a fresh Arctic Scream, so silent) sent to DELAY; TAPE over it all at
     * moderate settings; FREEZE once; then the notes let go (the frozen cloud and the tails go on) */
    {100, 0, BTN_HOME, 0, 0, 0, 0, 0},                          /* HOME: MIXER 1 (T1) */
    {110, 0, -1, 0, 0, 0, ENC_KNOB4, 100},                      /* GRAIN SEND 0 -> 100 */
    {120, 0, BTN_FX, 0, 0, 0, 0, 0},                            /* FX: TAPE */
    {130, 0, -1, 0, 0, 0, ENC_KNOB1, 40},                       /* WOW 31 % */
    {140, 0, -1, 0, 0, 0, ENC_KNOB2, 50},                       /* SATURATION 39 % */
    {150, 0, -1, 0, 0, 0, ENC_KNOB3, 60},                       /* TONE 47 % */
    {160, 0, -1, 0, 0, 0, ENC_KNOB4, 30},                       /* HISS 24 % */
    {170, 0, BTN_FX, 0, 0, 0, 0, 0},                            /* FX: GRAIN */
    {180, 0, -1, 0, 0, 0, ENC_KNOB3, 30},                       /* SCATTER 30 -> 60 */
    {500, CHORD1, -1, 0, 0, 0, 0, 0},                           /* T1: C4 E4 G4 (VA) */
    {600, 0, -1, 0, 0, 0, 0, 0},
    {700, 0, -1, 0, 0, 0, ENC_ALGORITHM, 1},                    /* ALGORITHM: T2 */
    {710, 0, BTN_EDIT, 0, 0, 0, 0, 0},                          /* EDIT: SOUND (VA) */
    {720, 0, BTN_EDIT, 0, 0, 0, 0, 0},                          /* EDIT: SOURCE */
    {730, 0, -1, 0, 0, 0, ENC_KNOB1, 2},                        /* SOURCE: VA -> SAMPLE */
    {740, 0, BTN_EDIT, 0, 0, 0, 0, 0},                          /* EDIT: SOUND (SAMPLE: SLOT 1, the whole sample) */
    {750, 0, BTN_HOME, 0, 0, 0, 0, 0},                          /* HOME */
    {760, 0, BTN_HOME, 0, 0, 0, 0, 0},                          /* HOME: MIXER 1 (T2) */
    {770, 0, -1, 0, 0, 0, ENC_KNOB2, 80},                       /* DLY SEND 0 -> 80 */
    {800, CHORD2, -1, 0, 0, 0, 0, 0},                           /* T2: G3 Bb3 D4 (SAMPLE) */
    {900, 0, -1, 0, 0, 0, 0, 0},
    {2000, 0, BTN_HOME, 0, 0, 0, 0, 0},                         /* HOME: MIXER 2 */
    {2010, 0, BTN_HOME, 0, 0, 0, 0, 0},                         /* HOME: HOME */
    {3000, 0, BTN_FX, 0, 0, 0, 0, 0},                           /* FX: TAPE */
    {4000, 0, BTN_FX, 0, 0, 0, 0, 0},                           /* FX: GRAIN */
    {5000, 0, DOWN | BTN_FX, 0, 0, 0, 0, 0},                    /* FX held .. */
    {5010, 1u, -1, 0, 0, 0, 0, 0},                              /* .. + F3: FREEZE */
    {5020, 0, -1, 0, 0, 0, 0, 0},
    {5030, 0, UP | BTN_FX, 0, 0, 0, 0, 0},                      /* (FX let go: no page change) */
    {7000, CHORD2, -1, 0, 0, 0, 0, 0},                          /* let go: T2's notes, */
    {7100, 0, -1, 0, 0, 0, 0, 0},
    {7200, 0, -1, 0, 0, 0, ENC_ALGORITHM, -1},                  /* .. T1's */
    {7300, CHORD1, -1, 0, 0, 0, 0, 0},
    {7400, 0, -1, 0, 0, 0, 0, 0},
};
static const host_ev_t *script = SCRIPT0;
static uint32_t script_n = sizeof SCRIPT0 / sizeof SCRIPT0[0], end_ms = 16000, frame_fps;
static const uint32_t SHOT[] = {2500, 3500, 6000, 15500};   /* HOME; TAPE; GRAIN, FREEZE; the notes let go */

static void read_script(const char *path)
{
    static host_ev_t ev[65536];                 /* (2.1.4: was 4096; a film's soundtrack turns its knobs in small steps) */
    static uint8_t sx[1u << 20];
    static uint32_t sx_n;
    char line[4096], what[16];                  /* (a sample upload's END: its 480 B header, pack7, in hex) */
    FILE *f = fopen(path, "r");
    uint32_t n = 0;
    if (!f) { perror(path); exit(1); }
    while (fgets(line, sizeof line, f) && n < 65536u) {
        host_ev_t e = {0, 0, -1, 0, 0, 0, 0, 0, 0, 0};
        unsigned a = 0, b = 0, c = 0;
        if (line[0] == '#' || sscanf(line, "%u %15s", &e.t, what) != 2) continue;
        if (!strcmp(what, "end")) { end_ms = e.t; continue; }
        if (!strcmp(what, "keys")) { sscanf(line, "%*u %*s %i", (int *)&e.keys); }
        else if (!strcmp(what, "btn")) { sscanf(line, "%*u %*s %d", &e.btn); }
        else if (!strcmp(what, "down")) { sscanf(line, "%*u %*s %d", &e.btn); e.btn |= 0x100; }
        else if (!strcmp(what, "up")) { sscanf(line, "%*u %*s %d", &e.btn); e.btn |= 0x200; }
        else if (!strcmp(what, "enc")) { sscanf(line, "%*u %*s %d %d", &e.enc, &e.steps); }
        else if (!strcmp(what, "sysex")) {
            char *q = strstr(line, "sysex") + 5, *end;
            unsigned long v;
            e.sx = sx + sx_n;
            while ((v = strtoul(q, &end, 16)), end != q && sx_n < sizeof sx) sx[sx_n++] = (uint8_t)v, e.sxn++, q = end;
        }
        else if (!strcmp(what, "midi") || !strcmp(what, "trs")) {
            sscanf(line, "%*u %*s %i %u %u", (int *)&a, &b, &c); e.st = (uint8_t)a; e.d1 = (uint8_t)b; e.d2 = (uint8_t)c;
            e.src = what[0] == 't';
        } else if (!strcmp(what, "clock")) {
            char s[8] = "";
            sscanf(line, "%*u %*s %7s %u %u", s, &e.a, &e.b);
            e.kind = HK_CLOCK, e.src = s[0] == 't';
        } else if (!strcmp(what, "probe")) e.kind = HK_PROBE;
        else if (!strcmp(what, "jack")) { sscanf(line, "%*u %*s %u", &e.a); e.kind = HK_JACK; }
        else if (!strcmp(what, "touch")) { sscanf(line, "%*u %*s %u %u %u", &a, &e.a, &e.b); e.d1 = (uint8_t)a; e.kind = HK_TOUCH; }
        else continue;
        ev[n++] = e;
    }
    fclose(f);
    script = ev;
    script_n = n;
}

static const char *host_out = "build/host/arctic";
static int16_t *wav;
static uint32_t wav_n;

static void write_ppm_as(const char *name)
{
    FILE *f;
    uint32_t i;
    if (!(f = fopen(name, "wb"))) { perror(name); exit(1); }
    fprintf(f, "P6 240 240 255\n");
    for (i = 0; i < 240u * 240u; i++) {
        uint16_t c = fb[i];
        fputc((c >> 11) * 255 / 31, f);
        fputc((c >> 5 & 63) * 255 / 63, f);
        fputc((c & 31) * 255 / 31, f);
    }
    fclose(f);
}
static uint32_t host_cpu_max, host_cpu_now;     /* app_audio(): the longest, the last 86 blocks' average (ticks) */
static void write_ppm(uint32_t t)
{
    char name[512];
    snprintf(name, sizeof name, "%s-%u.ppm", host_out, t);
    write_ppm_as(name);
    printf("%6u ms  screen -> %s   (app_audio() now %u.%02u us a block, %u.%03u%%, this computer)\n", t, name,
           host_cpu_now / 24u, host_cpu_now * 100u / 24u % 100u, host_cpu_now * 100u / 139320u,
           host_cpu_now * 100000u / 139320u % 1000u);
}

static void write_wav(void)
{
    char name[512];
    FILE *f;
    uint32_t bytes = wav_n * 4u, v[] = {16, 0x00020001u, FS, FS * 4u, 0x00100004u};
    snprintf(name, sizeof name, "%s.wav", host_out);
    if (!(f = fopen(name, "wb"))) { perror(name); exit(1); }
    fwrite("RIFF", 1, 4, f); bytes += 36; fwrite(&bytes, 4, 1, f); bytes -= 36;
    fwrite("WAVEfmt ", 1, 8, f); fwrite(v, 4, 5, f);
    fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
    fwrite(wav, 4, wav_n, f);
    fclose(f);
    printf("sound  -> %s (%u frames)\n", name, wav_n);
    if (getenv("ARCTIC_SAVE_OUT")) {             /* (2.1.6: the save sectors as the run left them, for ARCTIC_SAVE_IN: a power-on) */
        FILE *f = fopen(getenv("ARCTIC_SAVE_OUT"), "wb");
        if (!f || fwrite(fake_save, 1, sizeof fake_save, f) != sizeof fake_save) perror("ARCTIC_SAVE_OUT");
        if (f) fclose(f);
    }
    printf("cpu    app_audio() at most %u us of 5805 (%u%%, this computer)\n", host_cpu_max / FM1_TICKS_PER_US,
           (host_cpu_max * 100u + 69660u) / 139320u);
}

#ifdef HOST_MATRIX
/* the stress test: the FM-1's matrix (firmware/hal/fm1_matrix.h). The script's keys and buttons are what the hands
 * hold (hm_); the matrix reads them, the encoders' contacts resting closed (KNOB1 A, KNOB3 A, ALGORITHM B: they join
 * rows 0 and 1 to columns 3, 6 and 8) and every ghost they make; the input layer's test takes the ghosts out, as on the
 * FM-1 (fm1_input.h fm1__keys): what is left is fm1_in, its edges the app's */
#include "../firmware/hal/fm1_matrix.h"
static uint32_t hm_notes, hm_buttons, hm_bad;   /* (hm_bad: a press taken that no hand made, its id + 1) */
static uint32_t fm1_ghosts;                     /* (the presses taken as ghosts) */
static int hm_down(uint32_t id, uint32_t n, uint32_t b) { return id >= 14u ? (int)(n >> (id - 14u) & 1u) : (int)(b >> id & 1u); }
static void hm_set(uint32_t id, int on)
{
    uint32_t *m = id >= 14u ? &fm1_in.notes : &fm1_in.buttons, bit = 1u << (id >= 14u ? id - 14u : id);
    *m = on ? *m | bit : *m & ~bit;
}
static void host_matrix(void)
{
    static const uint8_t ENCC[FM1_NCOL] = {0, 0, 0, 1, 0, 0, 1, 0, 2, 0, 0};
    uint8_t phys[FM1_NCOL], rd[FM1_NCOL];
    uint32_t r, c, b0 = fm1_in.buttons;
    for (c = 0; c < FM1_NCOL; c++) {
        phys[c] = ENCC[c];
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][c] >= 0 && hm_down((uint32_t)FM1_KEYMAP[r][c], hm_notes, hm_buttons)) phys[c] |= 1u << r;
    }
    for (c = 0; c < FM1_NCOL; c++) {            /* what the matrix reads: held, or a ghost */
        rd[c] = phys[c];
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][c] >= 0 && fm1_ghost(phys, r, c)) rd[c] |= 1u << r;
    }
    for (c = 0; c < FM1_NCOL; c++)              /* the input layer, column by column, as on the FM-1 */
        for (r = 1; r < 5u; r++) {
            int32_t id = FM1_KEYMAP[r][c];
            if (id < 0) continue;
            if (!(rd[c] >> r & 1u)) hm_set((uint32_t)id, 0);
            else if (!hm_down((uint32_t)id, fm1_in.notes, fm1_in.buttons)) {
                if (fm1_ghost(rd, r, c)) fm1_ghosts++;
                else {
                    hm_set((uint32_t)id, 1);
                    if (!hm_down((uint32_t)id, hm_notes, hm_buttons)) hm_bad = (uint32_t)id + 1u;
                }
            }
        }
    host_edges |= fm1_in.buttons & ~b0, host_rel |= b0 & ~fm1_in.buttons;
}
#endif

/* the MIDI clock. Time is the script's (24 a us, platform.c rt_now): pulses at their exact time (HK_CLOCK);
 * what the FM-1 sends (CLOCK INT+OUT) taken when due and counted, START and STOP shown */
static uint64_t host_frames;                    /* frames rendered: an audio block's time is its first frame's, as on the
                                                 * FM-1 (its ISR comes on the DMA), not the millisecond it is made in */
static int host_in_audio;
static uint32_t host_jit, host_jit_rng = 1u;   /* ARCTIC_ISR_JITTER (us): the audio ISR starts late by 0 .. it, as the
                                                 * FM-1's can (the timer's ISR outranks it), its time read so */
static uint32_t host_hz = FS;                   /* ARCTIC_AUDIO_HZ: the audio's true rate against the timer's 24 MHz (an
                                                 * FM-1's may not be 44100 to the hertz) */
static uint32_t rt_now(void)
{
    uint32_t j = 0;
    if (host_in_audio && host_jit)
        host_jit_rng = host_jit_rng * 1103515245u + 12345u, j = (host_jit_rng >> 8) % (host_jit * 24u);
    return (uint32_t)(host_in_audio ? host_frames * 24000000u / host_hz : (uint64_t)fm1_ms * 24000u) + j;
}
static int host_clock_log;                      /* ARCTIC_CLOCK_LOG: each pulse out, its time (ticks), a line */
static struct { uint64_t t0, k; uint32_t bpm10, end, src; } hg;   /* the pulses: from t0 (ticks), the next, the tempo */
static struct { uint32_t n, last, lo, hi; } ho;   /* pulses out: how many; the last's time; their intervals (ticks) */
static void host_clock(void)                    /* each millisecond: the pulses due in, the FM-1's out */
{
    uint64_t now = (uint64_t)fm1_ms * 24000u, t;
    while (hg.bpm10 && (t = hg.t0 + hg.k * 600000000u / hg.bpm10) <= now && t < (uint64_t)hg.end * 24000u)
        rt_in_at(0xF8u, hg.src, (uint32_t)t), hg.k++;
    while (ro_r != ro_w && (int32_t)(ro_t[ro_r % RTQ] - (uint32_t)now) <= 0) {
        uint32_t st = ro_q[ro_r % RTQ], due = ro_t[ro_r % RTQ];
        ro_r++;
        if (st != 0xF8u) { printf("%6u ms  clock out %02X\n", fm1_ms, st); continue; }
        if (host_clock_log) printf("pulse %u\n", due);
        if (ho.n) {
            uint32_t d = due - ho.last;
            if (!ho.lo || d < ho.lo) ho.lo = d;
            if (d > ho.hi) ho.hi = d;
        }
        ho.n++, ho.last = due;
    }
}

static void platform_poll(void)                 /* one call = one millisecond */
{
    static uint32_t step, shot, owed, frame;
    static int32_t blk[2u * HALF_FRAMES];
#ifdef HOST_MATRIX
    uint32_t acc_n = fm1_in.notes, acc_b = fm1_in.buttons, e0 = host_edges, r0 = host_rel;
    fm1_in.notes = hm_notes, fm1_in.buttons = hm_buttons;   /* (the script works on the hands) */
#endif
    fm1_ms++;
    if (host_tap) {                             /* last millisecond's taps: let go */
        fm1_in.buttons &= ~host_tap;
        host_rel |= host_tap;
        host_tap = 0;
    }
    while (step < script_n && script[step].t <= fm1_ms) {
        if (script[step].sxn) {
#ifndef ARCTIC_STRESS
            host_sx = script[step].sx, host_sx_n = script[step].sxn;
#endif
        } else if (script[step].kind == HK_CLOCK) {
            hg.t0 = (uint64_t)script[step].t * 24000u, hg.k = 0, hg.bpm10 = script[step].a;
            hg.end = script[step].t + script[step].b, hg.src = (uint32_t)script[step].src;
        } else if (script[step].kind == HK_TOUCH) {
            if (script[step].d1 < 27u) host_tvel[script[step].d1] = (uint8_t)script[step].a, host_tpress[script[step].d1] = (uint8_t)script[step].b;
        } else if (script[step].kind == HK_JACK) {
            fm1_jack = (int8_t)(script[step].a != 0);
        } else if (script[step].kind == HK_PROBE) {
            host_probe();
            if (host_feed) printf("usbpk %u %d\n", fm1_ms, (int)host_usb_pk), host_usb_pk = 0;
        }
        else if (script[step].st >= 0xF8u)      /* (realtime: the clock's ring, at its time) */
            rt_in_at(script[step].st, (uint32_t)script[step].src, rt_now());
        else if (script[step].st) {
            mq[mq_w % 64u][0] = script[step].st; mq[mq_w % 64u][1] = script[step].d1; mq[mq_w % 64u][2] = script[step].d2;
            mq_w++;
        } else if (script[step].btn >= 0) {
            uint32_t m = 1u << (script[step].btn & 0xFF);
            if (script[step].btn & 0x200) {     /* up */
                fm1_in.buttons &= ~m;
                host_rel |= m;
            } else {                            /* down, or a tap */
                fm1_in.buttons |= m;
                host_edges |= m;
                if (!(script[step].btn & 0x100)) host_tap |= m;
            }
        }
        else if (script[step].steps)
            host_enc[script[step].enc % 7] += script[step].steps;
        else
            fm1_in.notes = script[step].keys;
        step++;
    }
#ifdef HOST_MATRIX
    hm_notes = fm1_in.notes, hm_buttons = fm1_in.buttons;   /* the hands; then what the matrix lets through */
    fm1_in.notes = acc_n, fm1_in.buttons = acc_b, host_edges = e0, host_rel = r0;
    host_matrix();
#endif
    host_clock();
    owed += FS;                                 /* the frames this millisecond is worth, in blocks as the ISR renders */
    while (owed >= 1000u * HALF_FRAMES) {
        uint32_t i;
        owed -= 1000u * HALF_FRAMES;
        memset(blk, 0, sizeof blk);
        {
            uint32_t t0 = fm1_ticks(), dt;
            memset(host_trk_b, 0, sizeof host_trk_b);
            host_in_audio = 1;
            app_audio(blk, HALF_FRAMES);
            {
                static FILE *tf[4];
                static int topen;
                uint32_t k;
                if (!topen) {
                    topen = 1;
                    for (k = 0; getenv("ARCTIC_TAPS") && k < 4u; k++) {
                        char nm[512];
                        snprintf(nm, sizeof nm, "%s-T%u.f32", getenv("ARCTIC_TAPS"), k + 1u);
                        tf[k] = fopen(nm, "wb");
                    }
                }
                for (k = 0; k < 4u; k++) if (tf[k]) fwrite(host_trk_b[k], 4, HALF_FRAMES, tf[k]);
            }
            host_in_audio = 0, host_frames += HALF_FRAMES;
            dt = fm1_ticks() - t0;
            static uint32_t sum, cnt;
            if (dt > host_cpu_max) host_cpu_max = dt;
            sum += dt;
            if (++cnt == 86u) { host_cpu_now = sum / 86u; sum = cnt = 0; }   /* as arctic.c's NOW: ~0.5 s */
        }
        wav = realloc(wav, (wav_n + HALF_FRAMES) * 4u);
        for (i = 0; i < 2u * HALF_FRAMES; i++) {
            int32_t v = blk[i];                 /* (USB audio: the MASTER knob in it, ARCTIC_MASTER) */
            wav[2u * wav_n + i] = (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
        }
        wav_n += HALF_FRAMES;
    }
    if (frame_fps) {                            /* a film: a frame every 1/fps s, as the screen is then */
        static uint32_t from = 1u;              /* (ARCTIC_FRAMES_FROM=ms: the film from then on, its frames from 0) */
        if (from == 1u) from = getenv("ARCTIC_FRAMES_FROM") ? (uint32_t)atoi(getenv("ARCTIC_FRAMES_FROM")) : 0u;
        if (fm1_ms >= from && (uint64_t)frame * 1000u <= (uint64_t)(fm1_ms - from) * frame_fps) {
            char name[512];
            snprintf(name, sizeof name, "%s-%05u.ppm", host_out, frame++);
            write_ppm_as(name);
        }
    } else if (shot < sizeof SHOT / sizeof SHOT[0] && fm1_ms == SHOT[shot])
        write_ppm(SHOT[shot++]);
    if (fm1_ms >= end_ms) {
        compat_exit();                          /* (tests/compat.c: saves out, the state as loaded) */
        if (ho.n)
            printf("clock  out: %u pulses, %u.%03u .. %u.%03u ms apart\n", ho.n, ho.lo / 24000u, ho.lo / 24u % 1000u,
                   ho.hi / 24000u, ho.hi / 24u % 1000u);
        if (c1_sim)
            printf("cpu2   voices: %u steps here, %u on the second core\n", host_vsteps[0], host_vsteps[1]);
        if (mr_msgs || mr_bad) {
            uint32_t d = 0, q;
            mr_flush = 1, mr_tick(fm1_ms);     /* (what waits, out at once: then the screen as the viewer has it) */
            uint32_t x0 = 240, x1 = 0, y0 = 240, y1 = 0, st = 0;
            for (q = 0; q < 240u; q++) st += mr_stale(q) != 0;
            for (q = 0; q < 240u * 240u; q++)
                if (mr_fb[q] != fb[q] && !mr_stale(q / 240u)) {
                    d++;
                    if (q % 240u < x0) x0 = q % 240u;
                    if (q % 240u > x1) x1 = q % 240u;
                    if (q / 240u < y0) y0 = q / 240u;
                    if (q / 240u > y1) y1 = q / 240u;
                }
            if (d) printf("mirror: differs within x %u .. %u, y %u .. %u\n", x0, x1, y0, y1);
            printf("mirror: %u rows waiting for a repair", st);
            for (q = 0; q < 240u; q++)          /* (which: from .. to) */
                if (mr_stale(q) && (!q || !mr_stale(q - 1u))) {
                    uint32_t e = q;
                    while (e + 1u < 240u && mr_stale(e + 1u)) e++;
                    printf(" %u..%u", q, e);
                }
            printf("\n");
            printf("mirror: %u messages, %u bytes, the last at %u ms, %u bad, %u pixels differ (the rows up to date)\n", mr_msgs, mr_bytes,
                   mr_last_ms, mr_bad, d);
        }
        write_wav();
        exit(0);
    }
}

int main(int argc, char **argv)
{
    if (argc > 1) host_out = argv[1];
    if (argc > 2) read_script(argv[2]);
    if (argc > 3) frame_fps = (uint32_t)atoi(argv[3]);
    memset(fake_flash, 0xFF, sizeof fake_flash);   /* (erased: the factory samples go in at boot) */
    host_jit = getenv("ARCTIC_ISR_JITTER") ? (uint32_t)atoi(getenv("ARCTIC_ISR_JITTER")) : 0u;
    host_clock_log = getenv("ARCTIC_CLOCK_LOG") != 0;
    if (getenv("ARCTIC_MASTER")) {
        int32_t k = atoi(getenv("ARCTIC_MASTER"));
        k = k < 0 ? 0 : k > 1023 ? 1023 : k;
        host_master = (k * k) >> 8;
    }
    if (getenv("ARCTIC_AUDIO_HZ")) host_hz = (uint32_t)atoi(getenv("ARCTIC_AUDIO_HZ"));
    if (getenv("ARCTIC_SETTINGS_IN")) {          /* (tests/clock_test.py: the settings an older Arctic Scream saved, as stored) */
        FILE *f = fopen(getenv("ARCTIC_SETTINGS_IN"), "rb");
        size_t n = f ? fread(host_store + 4, 1, 256, f) : 0;
        if (!f || !n) { perror("ARCTIC_SETTINGS_IN"); exit(1); }
        fclose(f);
        host_store[0] = 1, host_store[1] = (uint8_t)n, host_store[2] = (uint8_t)(n >> 8);
    }
    if (getenv("ARCTIC_USB_REC")) sscanf(getenv("ARCTIC_USB_REC"), "%u,%u", &host_rec_from, &host_rec_to);
    host_feed = getenv("ARCTIC_USB_FEED") != 0;
    cpu_hot_force = getenv("ARCTIC_CPU_HOT") != 0;
    c1_sim = getenv("ARCTIC_CPU2") != 0;         /* (2.2: the second core's way, a block behind) */
    if (getenv("ARCTIC_SAVE_IN")) {              /* (tests/compat.c: the save sectors an older Arctic Scream wrote) */
        FILE *f = fopen(getenv("ARCTIC_SAVE_IN"), "rb");
        (void)save_flash(0);
        if (!f || fread(fake_save, 1, sizeof fake_save, f) != sizeof fake_save) { perror("ARCTIC_SAVE_IN"); exit(1); }
        fclose(f);
    }
    app_main();
    return 0;
}
