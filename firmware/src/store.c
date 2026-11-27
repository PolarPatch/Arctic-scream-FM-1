/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 GR!MM */
/* Arctic Scream's saves, the SLOOP way, in the six save sectors (platform.c save_flash: none in the sample area):
 *   SOUNDS (sector 0, SND_N slots of 64 B): a track's sound: its source, that source's four, ENV, LATCH, CHORD, LFO
 *   (a sound saved before the LFO: DEPTH 0), FM: its own patch (FM ALGO, FM OP; saved before: the PATCH as built);
 *   its CATEGORY
 *   and its number in it (the name: "DRONE 03"); saved before step 24 (128 slots of 32 B): made 64 of 64 B once at power-on, the first 64
 *   where they were, those past them into empty slots (snd_moved; no room: snd_lost). SND_FACTORY: the 40 factory sounds (in the image, read-only, their own
 *   names), first in PRESETS' lists; SAVE > SOUNDS lists, saves and clears the user's only
 *   the working project, saved by itself (autosave: arctic.c), in two objects, each in a pair of sectors written in
 *   turn (a cut save leaves the other copy):
 *     WORK  (sectors 1, 2): the four tracks (their source, every source's settings, ENV, LATCH, CHORD, ARP, LFO, LEVEL,
 *           the sends, PAN, the track filter's TYPE and POS), the effects, the tempo, the SCALE, the four sequences,
 *           the slot in use, the song (its chain, MODE) and the mutes and solos, the tracks' FM patches (version 7;
 *           before: the PATCH as built), MASTER and DRIVE (version 8, V2; before: MASTER open, DRIVE off)
 *   the slots A..D (each the four tracks, their sequences and step locks, their FM patches; tempo and effects are
 *   global): one copy, a stream over sectors 3, 4 and 5 (each its own header and CRC; the FM patches after the four
 *   slots, where it was zeros before step 24: zeros, the PATCH as built). Saving a slot rewrites the sectors it lives in
 *   only, each read back; a sector that fails its CRC at power-on: the slots in it empty (slot_lost: arctic.c says
 *   SLOT DATA LOST), the others and the working project as they were.
 *   At power-on the newest good copy of the working project loads: the FM-1 comes back as it was left. Version 6 (a
 *   step 4 B: its chord; the step locks); an older copy loads too (OBJ_VERS: 5, steps of 3 B, no locks; 4, before the
 *   song: an empty chain, nothing muted; 3, a track 48 B, before the LFO: LFO DEPTH 0; 2, 44 B, before ARP: ARP OFF as
 *   well), saved again as 6; the slots saved before version 6 (an object in sectors 3 / 4, two copies) load from
 *   their newest copy and are written in the stream (sector 5 first, then the older copy's, then the newer's: a cut
 *   in between leaves an old copy to load from again).
 *   undo / redo: one level, a snapshot of the tracks and sequences (and a slot, if the action changed one) taken before
 *   an action (arctic.c says which), restored on undo, the state before the undo kept for redo
 * Each record ends in its CRC-32: an erased sector, a cut save or another version is no record. A write erases a
 * sector (~50 ms of the audio stopped), then writes it a 256-byte page at a time: only while no voice sounds
 * (arctic.c). Main loop only (slot_apply_isr: the audio ISR, a recall at the bar). */

#define SND_N 64u                               /* sound slots: sector 0, 64 B each (128 of 32 B before step 24) */
#define SND_SIZE 64u
#define SND_MAGIC 0x54u                         /* "T" (32 B ones: "S") */
#define SND_MAGIC1 0x53u
#define SND_FSIZE 32u                           /* a factory sound's record (as the 32 B ones: no FM patch) */
#define SND_NAME 10u                            /* a user sound's name (the editor's): bytes 50..59, ASCII, 0-padded */
#define FM_PK 32u                               /* a track's FM patch, packed (FM_PK x NT: FM_ALL) */
#define FM_ALL (FM_PK * NT)
#define PK_ENG 7u                               /* a track's sources kept (NENG); bytes 29..31 (an eighth source's
                                                 * room till step 23): TRACK's filter and FX, 0 their defaults */
#define TRK_PK 56u                              /* a track, packed (OBJ_VERS: older versions' were shorter; Arctic
                                                 * p0larpatch: + 4, HOWL's, bytes 52..55) */
#define SEQ_PK 260u                             /* a sequence, packed: 4 + 64 steps x 4 B (the 4th: its chord) */
#define SEQ_PK5 196u                            /* (version 5 and before: 3 B a step) */
#define LOCK_PK 288u                            /* a track's step locks: 64 x the four values, 64 x 4 bits which */
#define SLOT_LEN(tn, sq, lk) (4u + NT * ((tn) + (sq) + (lk)))   /* a slot: [0] used, its tracks, sequences, locks */
#define SONG_PK 20u                             /* the song: its chain (16), MODE, the mutes and solos; (1.4, spare
                                                 * till then: 0) AIR's PING-PONG and SHIMMER */
#define FX2_PK 8u                               /* (version 8) MASTER's four, DRIVE's four */
#define EXT_PK 96u                              /* (2.0, version 9) the tracks' Biegga (4 x 4), JIEHKKI's LENGTH,
                                                 * DRIFT, RUOHCAT, SCALE's TUNING, the RUOHCAT page's SAMPLE, SHARE,
                                                 * VARY, (2.1) PICTURE; (2.2, version 10: 8 more) JAHKI's YEAR, SEASON
                                                 * (where the year is: 256 a year), DEPTH, SKY, 4 spare; (2.2, version
                                                 * 11: 32 more) the tracks' ENV 2 (LOOP, ONSET, SPREAD, DETUNE each),
                                                 * their Jiekna (its four); (2.1.6, version 12: 16 more) their DEEP
                                                 * (its four); (2.1.8, version 13: 16 more) DRIFT's
                                                 * four, 12 spare */
#define EXT_PK12 80u                            /* (version 12's) */
#define EXT_PK11 64u                            /* (version 11's) */
#define EXT_PK10 32u                            /* (version 10's) */
#define EXT_PK9 24u                             /* (version 9's) */
#define BG_SLOT (1u + NT * 4u)                  /* (2.0) a slot's Biegga: BG_MARK, then the tracks' four each, in the
                                                 * slots' stream's tail (after the FM patches: zeros before it) */
#define BG_MARK 0xB9u
#define DP_SLOT (1u + NT * 4u)                  /* (2.1.6) a slot's DEEP: DP_MARK, the tracks' four each, in the slots'
                                                 * stream after the MOTION lanes (zeros before it: the tracks' kept) */
#define DP_MARK 0xD9u
#define E2_SLOT (NT * 8u)                       /* (2.2) a slot's ENV 2 and Jiekna: the tracks' four and four each, in
                                                 * the slots' stream's tail after the Biegga (zeros before it: off) */
#define WORK_LEN(tn, sg, sq, lk, fm, fx, ex) (NT * ((tn) + (sq) + (lk)) + 16u + 4u + (sg) + (fm) + (fx) + (ex))   /* the working
                                                 * project: tracks, effects, tempo, slot, .., sequences, locks, the
                                                 * song, the FM patches, MASTER and DRIVE (an older version's sizes: sg
                                                 * 0 before the song, lk 0 before locks, fm 0 before the FM patches, fx
                                                 * 0 before V2) */
#define SLOT_PK SLOT_LEN(TRK_PK, SEQ_PK, LOCK_PK)
#define SLOT_ALL (SLOT_PK + FM_ALL)             /* a slot in RAM: SLOT_PK, its FM patches after (the stream's tail) */
#define WORK_PK WORK_LEN(TRK_PK, SONG_PK, SEQ_PK, LOCK_PK, FM_ALL, FX2_PK, EXT_PK)
#define OBJ_HDR 12u                             /* magic, the save count, type, version, length */
#define OBJ_MAGIC 0x4B504441u                   /* "ADPK" (Arctic Scream p0larpatch's own: its tracks are longer,
                                                 * so neither reads the other's saves) */
#define OBJ_VER 13u
#define SLS_VER 6u                              /* the slots' stream (its layout as version 6's) */
#define NOBJV 12u
static const uint16_t OBJ_VERS[NOBJV][8] = {{13, TRK_PK, 20, 260, 288, FM_ALL, FX2_PK, EXT_PK},
                                            {12, TRK_PK, 20, 260, 288, FM_ALL, FX2_PK, EXT_PK12},
                                            {11, TRK_PK, 20, 260, 288, FM_ALL, FX2_PK, EXT_PK11},
                                            {10, TRK_PK, 20, 260, 288, FM_ALL, FX2_PK, EXT_PK10},
                                            {9, TRK_PK, 20, 260, 288, FM_ALL, FX2_PK, EXT_PK9},
                                            {8, TRK_PK, 20, 260, 288, FM_ALL, FX2_PK, 0}, {7, TRK_PK, 20, 260, 288, FM_ALL, 0, 0},
                                            {6, 52, 20, 260, 288, 0, 0, 0}, {5, 52, 20, 196, 0, 0, 0, 0},
                                            {4, 52, 0, 196, 0, 0, 0, 0}, {3, 48, 0, 196, 0, 0, 0, 0},
                                            {2, 44, 0, 196, 0, 0, 0, 0}};   /* the versions loaded, newest first: a
                                                 * track's, the song's, a sequence's, the locks', the FM patches', MASTER
                                                 * and DRIVE's, 2.0's EXT size (13: 2.1.8, DRIFT; 12: 2.1.6, DEEP; 11: 2.2, ENV 2; 10: 2.2, JAHKI; 9: 2.0, Biegga,
                                                 * JIEHKKI, TUNING;
                                                 * 8: 1.3, the MASTER and DRIVE; 7, Arctic
                                                 * Scream 1.0 .. 1.2's: before MASTER and DRIVE; 6: before
                                                 * the FM patches; 5: before chord steps and locks; 4: before the song;
                                                 * 3: before the LFO; 2: before ARP) */
#define SLS_MAGIC 0x534C4441u                   /* "ADLS": a sector of the slots' stream */
#define SLS_P (4096u - OBJ_HDR - 4u)            /* the stream's bytes a sector */
#define SLS_N 3u                                /* its sectors: 3, 4, 5 */
enum { OBJ_WORK, OBJ_SLOTS };
enum { CAT_DRONE, CAT_PAD, CAT_BELL, CAT_ORGAN, CAT_KEYS, CAT_BASS, CAT_TEXTURE, CAT_VOICE, CAT_OTHER, NCAT };
static const char *const CAT_NAME[NCAT] = {"DRONE", "PAD", "BELL", "ORGAN", "KEYS", "BASS", "TEXTURE", "VOICE", "OTHER"};
_Static_assert(NENG <= PK_ENG + 4u, "a save keeps every source's settings (the eighth, HOWL, at bytes 52..55; the ninth, "
               "Biegga, and (2.2) the tenth, Jiekna, in WORK's EXT and the slots' tail)");
_Static_assert(SND_N * SND_SIZE <= 4096u && OBJ_HDR + WORK_PK + 4u <= 4096u && 4u * (SLOT_ALL + BG_SLOT + E2_SLOT + DP_SLOT) + MO_ALL <= SLS_N * SLS_P &&
               SAVE_NSECT >= 3u + SLS_N, "the save sectors");

/* the factory sounds: Arctic Scream p0larpatch's, records as the user's (no CRC: in the image, read-only), first in
 * each CATEGORY's list; their names beside them. Bytes: CATEGORY, its number, the source, its four, ENV (ATTACK, DECAY,
 * SUSTAIN, RELEASE), LATCH, CHORD (0x80 chord mode on, VOICING << 4 | CHORD TYPE), LFO (RATE, DEPTH, DESTINATION, SHAPE).
 * Sources: 0 VA (WAVE 0 SAW, 1 SQUARE, 2 SUPERSAW), 1 FM (PATCH 0 BELL, 1 ORGAN, 2 SOFT PAD, 3 REED), 3 VOICE, 4 WHEEL,
 * 5 PHYS (MODEL 0 MODAL, 1 STRING, 2 MEMBRANE, 3 SYMPATH), 6 PHASE, 7 HOWL, 8 BIEGGA (2.0; North Sami: the wind). LFO DESTINATION 0 PITCH, 1 VOLUME, 3 .. 6 KNOB 1 .. 4;
 * SHAPE 0 SINE, 1 TRIANGLE, 5 RANDOM, 6 DRIFT */
#define FSND(c, n, e, k0, k1, k2, k3, a, d, s, r, la, ch, lr, ld, lt, ls)                                              \
    FSNDD(c, n, e, k0, k1, k2, k3, a, d, s, r, la, ch, lr, ld, lt, ls, 0, 0, 0)
#define FSNDD(c, n, e, k0, k1, k2, k3, a, d, s, r, la, ch, lr, ld, lt, ls, bo, st, go)   /* (+ DRONE: BORGA, STOARBMA,  \
                                                 * GOHCCAT, as dr_spk packs them) */                                     \
    {SND_MAGIC1, c, n, e, k0, k1, k2, k3, a, d, s, r, (la) | (bo) << 1, ch, lr, (ld) | ((st) >> 6 & 1) << 7,         \
     (lt) | (go) << 4 | ((st) >> 5 & 1) << 7, (ls) | ((st) & 31) << 3}
static const uint8_t SND_FACTORY[][SND_FSIZE] = {
    /* PADS */
    FSND(CAT_PAD, 1, ENG_VA, 2, 70, 62, 20, 105, 100, 110, 100, 1, 0x11, 30, 15, 5, 0),     /* POLAR NIGHT */
    FSND(CAT_PAD, 2, ENG_VA, 0, 25, 50, 10, 95, 90, 115, 95, 1, 0x13, 35, 10, 5, 6),        /* SNOW VEIL */
    FSND(CAT_PAD, 3, ENG_FM, 2, 90, 100, 60, 100, 90, 110, 105, 1, 0x27, 70, 15, 4, 1),     /* GLACIER PAD */
    FSND(CAT_PAD, 4, ENG_PHASE, 5, 0, 60, 8, 110, 100, 120, 100, 1, 0x06, 40, 10, 5, 0),    /* MIDNIGHT SUN */
    FSND(CAT_PAD, 5, ENG_VA, 0, 45, 60, 25, 90, 90, 110, 95, 1, 0x04, 35, 1, 0, 6),         /* LICHEN */
    FSND(CAT_PAD, 6, ENG_FM, 2, 40, 64, 30, 95, 90, 115, 100, 1, 0x11, 40, 0, 0, 0),        /* SNOWDRIFT */
    /* DRONES */
    FSND(CAT_DRONE, 1, ENG_VA, 0, 15, 50, 0, 100, 90, 120, 105, 1, 0x05, 20, 8, 1, 0),      /* PERMAFROST */
    FSND(CAT_DRONE, 2, ENG_VA, 1, 5, 52, 30, 100, 90, 120, 110, 1, 0x05, 25, 30, 5, 0),     /* DEEP FJORD */
    FSND(CAT_DRONE, 3, ENG_PHYS, 0, 100, 120, 60, 90, 90, 90, 100, 1, 0x05, 70, 20, 6, 5),  /* CRACKING ICE */
    FSND(CAT_DRONE, 4, ENG_WHEEL, 0, 0, 10, 0, 70, 40, 60, 90, 1, 0x05, 15, 0, 1, 0),       /* ARCTIC HUM */
    FSND(CAT_DRONE, 5, ENG_VOICE, 96, 6, 100, 90, 90, 90, 115, 100, 1, 0x05, 115, 30, 1, 5), /* SOLAR WIND */
    FSND(CAT_DRONE, 6, ENG_FM, 1, 50, 64, 12, 95, 90, 120, 100, 1, 0x05, 40, 0, 0, 0),      /* UNDER THE ICE */
    /* BELLS & METAL */
    /* (2.0: FROST CHIME and STARLIGHT gone, room for RIDDU and POLAR STILL) */
    FSND(CAT_BELL, 1, ENG_FM, 0, 64, 90, 10, 0, 120, 0, 110, 0, 0x00, 40, 0, 0, 0),         /* ICE BELL */
    FSND(CAT_BELL, 2, ENG_PHYS, 0, 110, 115, 0, 0, 90, 127, 110, 0, 0x00, 40, 0, 0, 0),     /* ICEBERG GONG */
    FSND(CAT_BELL, 3, ENG_FM, 0, 85, 30, 20, 80, 100, 70, 95, 0, 0x00, 40, 0, 0, 0),        /* CRYSTAL HARP */
    FSND(CAT_BELL, 4, ENG_PHYS, 0, 70, 110, 45, 85, 90, 90, 100, 0, 0x00, 40, 0, 0, 0),     /* BOWED ICICLE */
    /* CHOIRS & VOICES */
    FSND(CAT_VOICE, 1, ENG_VOICE, 0, 14, 30, 40, 85, 90, 90, 95, 0, 0x12, 100, 1, 0, 0),    /* AURORA CHOIR */
    FSND(CAT_VOICE, 2, ENG_VOICE, 120, 4, 90, 45, 75, 80, 65, 90, 0, 0x05, 40, 0, 0, 0),    /* TUNDRA VOICES */
    FSND(CAT_VOICE, 3, ENG_VOICE, 20, 14, 20, 110, 80, 90, 115, 95, 0, 0x13, 35, 10, 3, 6), /* BLIZZARD BREATH */
    FSND(CAT_VOICE, 4, ENG_VOICE, 64, 10, 45, 30, 90, 95, 65, 100, 0, 0x01, 25, 100, 3, 0), /* NORTHERN CALL */
    FSND(CAT_VOICE, 5, ENG_FM, 2, 70, 64, 40, 85, 90, 115, 95, 0, 0x12, 95, 1, 0, 0),       /* EMPTY HORIZON */
    /* STRINGS & BRASS */
    FSND(CAT_OTHER, 1, ENG_PHYS, 1, 64, 110, 70, 100, 100, 65, 95, 0, 0x00, 40, 0, 0, 0),   /* TUNDRA STRINGS */
    FSND(CAT_OTHER, 2, ENG_VA, 0, 20, 70, 15, 65, 85, 105, 75, 0, 0x00, 100, 1, 0, 0),      /* ICEBREAKER */
    FSND(CAT_OTHER, 3, ENG_FM, 3, 85, 64, 15, 75, 90, 115, 85, 0, 0x00, 40, 0, 0, 0),       /* FOG HORN */
    FSND(CAT_OTHER, 4, ENG_PHYS, 1, 50, 115, 60, 85, 95, 70, 95, 1, 0x00, 95, 1, 0, 0),     /* SVALBARD CELLO */
    FSND(CAT_OTHER, 5, ENG_VA, 2, 40, 75, 5, 90, 90, 115, 95, 0, 0x00, 70, 1, 0, 0),        /* NORTH STRINGS */
    /* KEYS (2.0: SIGNAL FLARE alone; ICE ORGAN, BASE CAMP, the other keys, leads and plucks gone: a drone machine) */
    FSND(CAT_KEYS, 1, ENG_VA, 1, 6, 55, 10, 40, 90, 110, 75, 0, 0x00, 40, 0, 0, 0),         /* SIGNAL FLARE */
    /* TEXTURES */
    FSND(CAT_TEXTURE, 1, ENG_VOICE, 96, 12, 0, 127, 100, 90, 120, 105, 1, 0x00, 30, 90, 4, 0), /* WIND OVER ICE */
    /* (2.0) Biegga, the wind: LATCH ON, a gentle wind, gusting a little, its TONE drifting on the LFO, a breeze
     * rising over 4 bars; RIDDU (North Sami: a gale), the storm: hard gusts, the howl and the snow up, HOWL drifting */
    FSNDD(CAT_TEXTURE, 2, ENG_BIEGGA, 60, 60, 50, 20, 100, 90, 127, 105, 1, 0x00, 20, 15, 5, 6, 35, 8, 3),   /* BIEGGA */
    FSNDD(CAT_TEXTURE, 3, ENG_BIEGGA, 120, 95, 85, 60, 90, 90, 127, 100, 1, 0x00, 30, 30, 4, 6, 60, 40, 3),  /* RIDDU */
    /* HOWLS (Arctic Scream p0larpatch: the HOWL source, after Audrey II, together at the end of DRONE; LATCH ON, slow in and out; the LFO on BODY, DAMP,
     * FEEDBACK or TRK CUTOFF, wandering) */
    FSNDD(CAT_DRONE, 7, ENG_HOWL, 92, 70, 50, 40, 90, 90, 127, 110, 1, 0x00, 30, 25, 4, 6, 60, 0, 4),  /* POLAR HOWL */
    FSNDD(CAT_DRONE, 8, ENG_HOWL, 100, 95, 62, 85, 70, 90, 127, 105, 1, 0x00, 45, 35, 4, 5, 70, 0, 4), /* WENDIGO */
    FSNDD(CAT_DRONE, 9, ENG_HOWL, 112, 40, 35, 60, 60, 90, 120, 100, 1, 0x00, 20, 20, 5, 0, 50, 0, 4), /* FROZEN SCREAM */
    FSNDD(CAT_DRONE, 10, ENG_HOWL, 88, 106, 95, 20, 110, 90, 127, 115, 1, 0x00, 25, 40, 9, 6, 75, 0, 4), /* WHITEOUT */
    FSNDD(CAT_DRONE, 11, ENG_HOWL, 104, 8, 30, 105, 40, 90, 110, 90, 1, 0x00, 60, 30, 4, 4, 55, 0, 4),  /* DEAD SIGNAL */
    /* (2.0) POLAR STILL: WHITEOUT's calm sister: the loop awake and steady, hardly drifting (the LFO slow and
     * shallow, BORGA low), slow in and slower out; for a long JIEHKKI piece where little happens */
    FSNDD(CAT_DRONE, 14, ENG_HOWL, 92, 100, 95, 20, 115, 90, 127, 120, 1, 0x00, 10, 12, 9, 6, 25, 0, 5),  /* POLAR STILL */
    /* III: three Holvut voices in a CLUSTER chord (SPREAD), their semitone rubbing, dark (DAMP), BODY drifting on the LFO,
     * waking over 8 bars; a horrorscape for a held key around C4 */
    FSNDD(CAT_DRONE, 13, ENG_HOWL, 95, 62, 88, 55, 100, 90, 127, 115, 1, 0xAA, 14, 30, 4, 6, 65, 35, 4), /* III */
    FSNDD(CAT_DRONE, 12, ENG_HOWL, 96, 55, 75, 70, 95, 90, 51, 110, 1, 0x00, 35, 30, 3, 6, 65, 0, 4),  /* ICE WRAITH */
    /* (2.1.6) DEEP's: from below, calm, drawn out (after the dark drones of Caravel's DRONE, measured: most of it under
     * 320 Hz, a slow swell): SARVVIS (North Sami: a reindeer bull) two octaves under, warm (2.1.6: COUPLE down, 110 -> 25: smooth, a drone), its level swelling on
     * a slow LFO; GODDI (the wild reindeer) the rub (a minor second over two octaves under), COUPLE drifting; LUOVOS (loose,
     * roaming free) an octave under and a fifth over, purer, TONE slowly opening and closing (sanit.oahpa.no) */
    FSNDD(CAT_DRONE, 15, ENG_DEEP, 85, 25, 60, 58, 112, 90, 127, 118, 1, 0x00, 8, 18, 1, 0, 40, 0, 0),   /* SARVVIS */
    FSNDD(CAT_DRONE, 16, ENG_DEEP, 127, 40, 95, 50, 104, 90, 127, 122, 1, 0x00, 6, 30, 4, 6, 50, 10, 0),  /* GODDI */
    FSNDD(CAT_DRONE, 17, ENG_DEEP, 42, 15, 60, 72, 108, 90, 127, 115, 1, 0x00, 7, 25, 6, 0, 30, 0, 0),   /* LUOVOS */
    /* (2.1.6) MANDALORIA: the user's own HOWL sound (MANDALORIA.arcticsound), a factory sound now: the loop awake on
     * its own once a key wakes it, KNOB 2 wandering on the LFO */
    FSNDD(CAT_DRONE, 18, ENG_HOWL, 96, 63, 68, 78, 56, 31, 61, 48, 1, 0x00, 35, 31, 4, 4, 0, 0, 0),     /* MANDALORIA */
    /* (2.2) EALLU (North Sami: a reindeer herd): Luovos boazu at CELL SUB, LATCH on: the first key the anchor, an octave
     * under it; every key after it wakes one of the herd at its note (again: it goes), COUPLE making the rough ones rub,
     * TONE slowly opening and closing, a long RELEASE for the ones let go */
    FSNDD(CAT_DRONE, 19, ENG_DEEP, 138, 40, 70, 88, 100, 90, 127, 118, 1, 0x00, 7, 25, 6, 0, 30, 0, 0),  /* EALLU */
};
static const char *const SND_FNAME[] = {
    "POLAR NIGHT", "SNOW VEIL", "GLACIER PAD", "MIDNIGHT SUN", "LICHEN", "SNOWDRIFT", "PERMAFROST", "DEEP FJORD",
    "CRACKING ICE", "ARCTIC HUM", "SOLAR WIND", "UNDER THE ICE", "ICE BELL", "ICEBERG GONG",
    "CRYSTAL HARP", "BOWED ICICLE", "AURORA CHOIR", "TUNDRA VOICES", "BLIZZARD BREATH", "NORTHERN CALL",
    "EMPTY HORIZON", "TUNDRA STRINGS", "ICEBREAKER", "FOG HORN", "SVALBARD CELLO", "NORTH STRINGS", "SIGNAL FLARE",
    "WIND OVER ICE", "BIEGGA", "RIDDU", "POLAR HOWL", "WENDIGO", "FROZEN SCREAM", "WHITEOUT", "DEAD SIGNAL", "POLAR STILL", "III", "ICE WRAITH",
    "SARVVIS", "GODDI", "LUOVOS", "MANDALORIA", "EALLU",
};   /* (16 characters at most: the header beside HOME's tempo) */
#define SND_NFACT (sizeof SND_FACTORY / sizeof SND_FACTORY[0])
#define SND_DEFAULT (SND_NFACT - 6u)            /* the four tracks' sound at first power-on and at NEW: ICE WRAITH (2.1.6:
                                                 * DEEP's three and MANDALORIA after it) */
_Static_assert(SND_NFACT == sizeof SND_FNAME / sizeof SND_FNAME[0], "a name a factory sound");
static const char *snd_fname(const uint8_t *r)  /* a factory sound's name, or 0 (the user's) */
{
    uintptr_t a = (uintptr_t)r, b = (uintptr_t)SND_FACTORY[0];
    return a >= b && a < b + sizeof SND_FACTORY ? SND_FNAME[(a - b) / SND_FSIZE] : 0;
}

static uint8_t st_img[4096] __attribute__((section(".pool")));   /* a sector as it will be written */
static uint32_t st_gen;                         /* + 1 a save (the screens: what they list has changed) */
static uint8_t slots[4][SLOT_ALL] __attribute__((section(".pool")));   /* A..D, packed ([0]: used), each its FM
                                                 * patches after SLOT_PK (2.1.4: in the pool) */
static uint32_t slot_dirty, slot_lost, slot_up; /* slots to write (autosave); lost at power-on (bit: slot); slot_up:
                                                 * the old copies' newest sector + 1, an upgrade to write */
static volatile int32_t slot_cur;               /* the slot in use (the last saved or recalled) */
static uint32_t st_crc(const uint8_t *p, uint32_t n) { return ~smp_crc(0xFFFFFFFFu, p, n); }
static uint32_t st_rd32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void st_wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8), p[2] = (uint8_t)(v >> 16), p[3] = (uint8_t)(v >> 24); }
static int st_write(uint32_t s, const uint8_t *img)   /* sector s := img (4 KiB) */
{
    int rc;
    st_gen++;
    hush(1);                                    /* (2.1.1: no buzz while the flash stops everything) */
    rc = save_flash_erase(s) ? -2 : save_flash_write(s, 0, img, 4096u) ? -3 : 0;
    hush(0);
    return rc;
}

/* a track's CHORD in a byte (0: OFF, SCALE, CLOSE: as a save from before it): ON 0x80, VOICING << 4, CHORD TYPE */
static uint8_t ch_pack(uint32_t t)
{
    return (uint8_t)((trk[t].chord ? 0x80u : 0u) | (uint32_t)clamp(trk[t].ch_voice, 0, NVOICING - 1) << 4 |
                     (uint32_t)clamp(trk[t].ch_type, 0, NCHORD - 1));
}
static void ch_unpack(uint32_t t, uint32_t b)
{
    trk[t].ch_type = clamp((int32_t)(b & 15u), 0, NCHORD - 1);
    trk[t].ch_voice = clamp((int32_t)(b >> 4 & 7u), 0, NVOICING - 1);
    trk[t].chord = (int32_t)(b >> 7 & 1u);
}

/* a track's LFO in 4 bytes: RATE, DEPTH, DESTINATION, SHAPE (all 0: DEPTH 0, as a save from before it) */
static void lfo_pk(uint8_t *q, uint32_t t)
{
    q[0] = (uint8_t)clamp(trk[t].lfo_rate, 0, 127), q[1] = (uint8_t)clamp(trk[t].lfo_depth, 0, 100);
    q[2] = (uint8_t)clamp(trk[t].lfo_dest, 0, NLFODEST - 1), q[3] = (uint8_t)clamp(trk[t].lfo_shape, 0, NLFOSHAPE - 1);
}
static void lfo_uk(const uint8_t *q, uint32_t t)   /* (a sound's: DRONE in the top bits, dr_suk) */
{
    trk[t].lfo_rate = clamp(q[0] & 0x7Fu, 0, 127), trk[t].lfo_depth = clamp(q[1] & 0x7Fu, 0, 100);
    trk[t].lfo_dest = clamp(q[2] & 15u, 0, NLFODEST - 1), trk[t].lfo_shape = clamp(q[3] & 7u, 0, NLFOSHAPE - 1);
}

/* a sound's DRONE (Arctic Scream p0larpatch) in the spare top bits of its bytes 12 .. 17 (a sound from before it: all 0,
 * DRONE off): BORGA byte 12 bits 1..7 (bit 0: LATCH); GOHCCAT byte 16 bits 4..6; STOARBMA bits 0..4 in byte 17's 3..7,
 * bit 5 in byte 16's 7, bit 6 in byte 15's 7 (the LFO's DEPTH 0..100 below it) */
static void dr_spk(uint8_t *r, uint32_t t)
{
    uint32_t st = (uint32_t)clamp(trk[t].dr_storm, 0, 100);
    r[12] = (uint8_t)(r[12] | (uint32_t)clamp(trk[t].dr_borga, 0, 100) << 1);
    r[15] = (uint8_t)(r[15] | (st >> 6 & 1u) << 7);
    r[16] = (uint8_t)(r[16] | (uint32_t)clamp(trk[t].dr_rise, 0, DR_NRISE - 1) << 4 | (st >> 5 & 1u) << 7);
    r[17] = (uint8_t)(r[17] | (st & 31u) << 3);
}
static void dr_suk(const uint8_t *r, uint32_t t)
{
    trk[t].dr_borga = clamp(r[12] >> 1, 0, 100);
    trk[t].dr_storm = clamp((int32_t)(r[17] >> 3 | (r[16] >> 7) << 5 | (r[15] >> 7) << 6), 0, 100);
    trk[t].dr_rise = clamp(r[16] >> 4 & 7u, 0, DR_NRISE - 1);
}

/* a track's FM patch in FM_PK bytes: ALGO + 0x80 (0: none, the PATCH as built), FEEDBACK, a row an operator (OP1
 * first): RATIO, FINE, LEVEL, ATTACK, DECAY */
static void pk_fm(uint8_t *q, uint32_t t)
{
    uint32_t i, k;
    q[0] = (uint8_t)(0x80u | (uint32_t)clamp(trk[t].fm_alg, 0, 31)), q[1] = (uint8_t)clamp(trk[t].fm_fb, 0, 7);
    for (i = 0; i < 6u; i++)
        for (k = 0; k < 5u; k++) q[2u + i * 5u + k] = (uint8_t)clamp(trk[t].fmo[i][k], 0, k == FO_RATIO ? 31 : 99);
}
static void uk_fm(const uint8_t *q, uint32_t t) /* (q 0 or none in it: the track's PATCH as built) */
{
    uint32_t i, k;
    if (!q || !(q[0] & 0x80u)) { fm_builtin(t, trk[t].p[ENG_FM][0]); return; }
    trk[t].fm_alg = q[0] & 31u, trk[t].fm_fb = q[1] & 7u;
    for (i = 0; i < 6u; i++)
        for (k = 0; k < 5u; k++) trk[t].fmo[i][k] = clamp(q[2u + i * 5u + k], 0, k == FO_RATIO ? 31 : 99);
}

/* ---- the sounds */
static const uint8_t *snd_ok(const uint8_t *f)
{
    return f && f[0] == SND_MAGIC && f[1] < NCAT && f[3] < NENG && st_rd32(f + 60) == st_crc(f, 60) ? f : 0;
}
static const uint8_t *snd_ok1(const uint8_t *f) /* a 32 B record (saved before step 24), or 0 */
{
    return f[0] == SND_MAGIC1 && f[1] < NCAT && f[3] < NENG && st_rd32(f + 28) == st_crc(f, 28) ? f : 0;
}
static uint32_t snd_moved, snd_lost;            /* (power-on, the upgrade: sounds past slot 64 moved down; no room) */
static void snd_upgrade(void)                   /* sector 0 as saved before step 24: as 64 records of 64 B (a sound
                                                 * at slot i < 64 stays there; one past them into the first empty one) */
{
    const uint8_t *f = save_flash(0);
    uint32_t i, j, k, any = 0;
    if (!f) return;
    for (i = 0; i < 128u; i++) any |= snd_ok1(f + i * 32u) != 0;
    if (!any) return;
    for (k = 0; k < 4096u; k++) st_img[k] = 0xFFu;
    for (i = 0; i < 128u; i++) {
        uint8_t *d;
        if (!snd_ok1(f + i * 32u)) continue;
        j = i;
        if (i >= SND_N)                         /* (past them: the first slot empty, nothing below 64 to come there) */
            for (j = 0; j < SND_N && (st_img[j * SND_SIZE] != 0xFFu || snd_ok1(f + j * 32u)); j++)
                ;
        if (j >= SND_N) { snd_lost++; continue; }
        snd_moved += i != j;
        d = st_img + j * SND_SIZE;
        for (k = 0; k < SND_SIZE; k++) d[k] = k < 18u ? f[i * 32u + k] : 0u;
        d[0] = SND_MAGIC;
        st_wr32(d + 60, st_crc(d, 60));
    }
    st_write(0, st_img);
}
static const uint8_t *snd_rec(uint32_t i)       /* slot i's record, or 0 (empty) */
{
    const uint8_t *f = save_flash(0);
    return f && i < SND_N ? snd_ok(f + i * SND_SIZE) : 0;
}
static char *snd_rec_name(const uint8_t *r, char *s)   /* "DRONE 03"; its name from the editor (bytes 50..59), if it
                                                 * has one; a factory sound's: its name */
{
    uint32_t k, n = 0;
    *s = 0;
    if (!r) return s;
    if (snd_fname(r)) return put_s(s, snd_fname(r));
    for (k = 0; k < SND_NAME; k++)              /* (the name: what the font has, else a space; to its last letter) */
        if (r[50 + k] > 32u && r[50 + k] < 127u) n = k + 1u;
    if (n) {
        for (k = 0; k < n; k++) *s++ = r[50 + k] >= 32u && r[50 + k] < 127u ? (char)r[50 + k] : ' ';
        *s = 0;
        return s;
    }
    s = put_s(put_s(s, CAT_NAME[r[1]]), " ");
    *s++ = (char)('0' + r[2] / 10u % 10u), *s++ = (char)('0' + r[2] % 10u), *s = 0;
    return s;
}
static char *snd_name(uint32_t i, char *s) { return snd_rec_name(snd_rec(i), s); }
static int snd_put(uint32_t i, const uint8_t *rec)   /* slot i := rec (0: cleared): its sector rewritten */
{
    const uint8_t *f = save_flash(0);
    uint32_t k;
    if (!f || i >= SND_N) return -1;
    for (k = 0; k < 4096u; k++) st_img[k] = f[k];
    for (k = 0; k < SND_SIZE; k++) st_img[i * SND_SIZE + k] = rec ? rec[k] : 0xFFu;
    return st_write(0, st_img);
}
static void snd_pack(uint8_t *r, uint32_t t, uint32_t cat, uint32_t num)   /* track t's sound as a record */
{
    uint32_t k, e = (uint32_t)clamp(trk[t].eng, 0, NENG - 1);
    for (k = 0; k < SND_SIZE; k++) r[k] = 0;
    r[0] = SND_MAGIC, r[1] = (uint8_t)cat, r[2] = (uint8_t)num, r[3] = (uint8_t)e;
    if (e == ENG_FM) pk_fm(r + 18, t);          /* (FM: its own patch) */
    if (e == ENG_HOWL)                          /* (1.4, HOWL: its LOOP in the FM patch's room, 0 before it: off) */
        for (k = 0; k < 4u; k++) r[18 + k] = (uint8_t)clamp(trk[t].hw_x[k], 0, 127);
    for (k = 0; k < 4u; k++) {
        r[4 + k] = (uint8_t)clamp(trk[t].p[e][k], 0, 255);
        r[8 + k] = (uint8_t)clamp(trk[t].env[k], 0, 127);
    }
    r[12] = (uint8_t)(trk[t].latch != 0);
    r[13] = ch_pack(t);
    lfo_pk(r + 14, t);
    dr_spk(r, t);                               /* (DRONE: the top bits) */
    st_wr32(r + 60, st_crc(r, 60));
}
static int snd_save(uint32_t i, uint32_t t, uint32_t cat)   /* track t's sound into slot i, in CATEGORY cat (the name
                                                 * of the sound it replaces kept) */
{
    uint8_t r[SND_SIZE];
    uint32_t k, num = 0;
    const uint8_t *was = snd_rec(i);
    for (k = 0; k < SND_N; k++) {               /* its number: one past the category's highest */
        const uint8_t *o = snd_rec(k);
        if (o && k != i && o[1] == cat && o[2] > num) num = o[2];
    }
    snd_pack(r, t, cat, num + 1u > 99u ? 99u : num + 1u);
    if (was) {
        for (k = 0; k < SND_NAME; k++) r[50 + k] = was[50 + k];
        st_wr32(r + 60, st_crc(r, 60));
    }
    return snd_put(i, r);
}
static int snd_clear(uint32_t i) { return snd_put(i, 0); }
static uint8_t snd_latch_off;                   /* SYSTEM 3's LATCH ALWAYS OFF: a sound loaded sets the track's
                                                 * LATCH OFF (arctic.c's sys_sync) */
static void snd_apply(const uint8_t *r, uint32_t t)   /* a sound record into track t (a new source: its notes go over) */
{
    uint32_t k, e = r[3] < NENG ? r[3] : 0u, la;
    for (k = 0; k < 4u; k++) {                  /* (within the knobs' ranges: a sound the editor wrote, a
                                                 * broken one, can't put a value past them, nor a filter out of control) */
        trk[t].p[e][k] = clamp(r[4 + k], 0, ENGINES[e]->max[k]);
        trk[t].env[k] = clamp(r[8 + k], 0, 127);
    }
    la = snd_latch_off ? 0u : r[12] & 1u;       /* (SYSTEM 3's ALWAYS OFF: LATCH OFF, whatever the sound's; the
                                                 * byte's rest: DRONE's) */
    if (trk[t].latch && !la) nq_put(NQ_RELEASE, t, 0);   /* (LATCH ON -> OFF: its latched notes released) */
    trk[t].latch = (int32_t)la;
    ch_unpack(t, r[13]);
    lfo_uk(r + 14, t);                          /* (saved before the LFO: zeros, DEPTH 0) */
    dr_suk(r, t);                               /* (saved before DRONE: off) */
    if (e == ENG_FM) uk_fm(snd_fname(r) ? 0 : r + 18, t);   /* (FM: its patch; a factory sound's: the PATCH as built) */
    if (e == ENG_HOWL)                          /* (1.4, HOWL: its LOOP; a factory sound's, one from before it: off) */
        for (k = 0; k < 4u; k++) trk[t].hw_x[k] = snd_fname(r) ? 0 : clamp(r[18 + k], 0, 127);
    if ((uint32_t)trk[t].eng != e) {
        trk[t].eng = (int32_t)e;
        nq_put(NQ_RESTART, t, 0);
    }
}
static int snd_load(uint32_t i, uint32_t t)
{
    const uint8_t *r = snd_rec(i);
    if (!r) return -1;
    snd_apply(r, t);
    return 0;
}
/* PRESETS' list of CATEGORY c: its factory sounds, then the user's in slot order; its k-th record (0: past the end) */
static const uint8_t *cat_item(uint32_t c, uint32_t k)
{
    uint32_t i, n = 0;
    for (i = 0; i < SND_NFACT; i++)
        if (SND_FACTORY[i][1] == c && n++ == k) return SND_FACTORY[i];
    for (i = 0; i < SND_N; i++) {
        const uint8_t *r = snd_rec(i);
        if (r && r[1] == c && n++ == k) return r;
    }
    return 0;
}
static uint32_t cat_len(uint32_t c)
{
    uint32_t n = 0;
    while (cat_item(c, n)) n++;
    return n;
}

/* ---- packing: a track (52 B), a sequence (260 B), a track's step locks (288 B) */
static const uint8_t CH_PKB[7] = {29, 30, 32, 33, 34, 35, 36}, MO_PKB[7] = {38, 39, 40, 41, 42, 45, 47};
static uint8_t *pk_track(uint8_t *q, uint32_t t)
{
    uint32_t e, k;
    for (k = 0; k < TRK_PK; k++) q[k] = 0;
    q[0] = (uint8_t)clamp(trk[t].eng, 0, NENG - 1);
    for (e = 0; e < PK_ENG; e++)
        for (k = 0; k < 4u; k++) q[1 + e * 4u + k] = (uint8_t)clamp(trk[t].p[e][k], 0, 255);
    for (k = 0; k < 4u; k++) q[52 + k] = (uint8_t)clamp(trk[t].p[ENG_HOWL][k], 0, 255);   /* (HOWL) */
    for (k = 0; k < 28u; k++)                   /* (1.4: HOWL's LOOP, 7 bits each in the top bits of the sources' bytes 1
                                                 * .. 28: their values are 127 at most; saved before it: 0, off) */
        q[1 + k] = (uint8_t)(q[1 + k] | ((uint32_t)clamp(trk[t].hw_x[k / 7u], 0, 127) >> (k % 7u) & 1u) << 7);
    for (k = 0; k < 4u; k++) q[33 + k] = (uint8_t)clamp(trk[t].env[k], 0, 127);
    q[29] = (uint8_t)(127 - clamp(trk[t].cut, 0, 127)), q[30] = (uint8_t)clamp(trk[t].res, 0, 127);   /* TRACK (0, 0, 0:
                                                 * open, 0, 100 %: as a save from before it) */
    q[31] = (uint8_t)(int8_t)(clamp(trk[t].fx, 0, 200) - 100);
    q[37] = (uint8_t)((trk[t].latch != 0) | (uint32_t)clamp(trk[t].dr_storm, 0, 100) << 1);   /* (DRONE, Arctic Scream
                                                 * p0larpatch: STOARBMA over LATCH, BORGA in byte 32, GOHCCAT over
                                                 * OCTAVES in 46; saved before it: 0, off) */
    q[32] = (uint8_t)clamp(trk[t].dr_borga, 0, 100);
    q[38] = (uint8_t)clamp(trk[t].level, 0, 127), q[39] = (uint8_t)clamp(trk[t].dly, 0, 127);
    q[40] = (uint8_t)clamp(trk[t].rev, 0, 127), q[41] = (uint8_t)clamp(trk[t].grn, 0, 127);
    q[42] = (uint8_t)clamp(trk[t].pan, 0, 127);
    q[43] = ch_pack(t);
    q[44] = (uint8_t)((trk[t].arp ? 0x80u : 0u) | (uint32_t)clamp(trk[t].arp_mode, 0, NARPMODE - 1));   /* ARP */
    q[45] = (uint8_t)((uint32_t)clamp(trk[t].arp_rate, 0, NARPRATE - 1) | (uint32_t)clamp(trk[t].ftype, 0, NFTYPE - 1) << 4 |
                      (uint32_t)clamp(trk[t].fpos, 0, 1) << 6);   /* (the MIXER 2 TYPE, POS over ARP's RATE: its
                                                 * byte 32 is DRONE's here; saved before: 0, LP PRE) */
    q[46] = (uint8_t)((uint32_t)clamp(trk[t].arp_oct, 1, 4) |
                                                                                 (uint32_t)clamp(trk[t].dr_rise, 0, DR_NRISE - 1) << 4);
    q[47] = (uint8_t)clamp(trk[t].arp_gate, 10, 100);
    for (k = 0; k < 7u; k++) {                  /* (Arctic Scream 1.3: HOME's WARP and MORPH, a bit each in the top bits
                                                 * of 29, 30, 32 .. 36 and 38 .. 42, 45, 47; saved before it: 0) */
        q[CH_PKB[k]] = (uint8_t)(q[CH_PKB[k]] | ((uint32_t)clamp(trk[t].warp, 0, 127) >> k & 1u) << 7);
        q[MO_PKB[k]] = (uint8_t)(q[MO_PKB[k]] | ((uint32_t)clamp(trk[t].morph, 0, 127) >> k & 1u) << 7);
    }
    lfo_pk(q + 48, t);                          /* LFO */
    return q + TRK_PK;
}
static void trk_def(uint8_t *q, uint32_t n)     /* a track's bytes from n on (a save before ARP, before the LFO) as at
                                                 * power-on: ARP OFF (UP, 1/16, 1 octave, 50 %), LFO DEPTH 0 */
{
    static const track_t T0 = TRK_DEF;
    uint8_t d[TRK_PK];
    uint32_t k;
    d[44] = (uint8_t)T0.arp_mode, d[45] = (uint8_t)T0.arp_rate, d[46] = (uint8_t)T0.arp_oct, d[47] = (uint8_t)T0.arp_gate;
    d[48] = (uint8_t)T0.lfo_rate, d[49] = 0, d[50] = (uint8_t)T0.lfo_dest, d[51] = (uint8_t)T0.lfo_shape;
    for (k = 0; k < 4u; k++) d[52 + k] = (uint8_t)T0.p[ENG_HOWL][k];   /* (HOWL as at power-on) */
    for (k = n < 44u ? 44u : n; k < TRK_PK; k++) q[k] = d[k];
}
static void restart_track(uint32_t t);          /* (arctic.c: the audio ISR's NQ_RESTART, */
static void release_keys(uint32_t t);           /* NQ_RELEASE) */
static const uint8_t *uk_track(const uint8_t *q0, uint32_t t, int isr, uint32_t n)   /* isr: from the audio ISR (no
                                                 * asks); n: its size (an older version's: shorter) */
{
    uint8_t q[TRK_PK];
    uint32_t e, k;
    for (k = 0; k < TRK_PK && k < n; k++) q[k] = q0[k];
    trk_def(q, n);                              /* (what an older save has not: as at power-on) */
    trk[t].warp = trk[t].morph = 0;            /* (WARP, MORPH: out of the top bits, then those cleared) */
    for (k = 0; k < 7u; k++) {
        trk[t].warp |= (int32_t)(q[CH_PKB[k]] >> 7) << k, q[CH_PKB[k]] &= 127u;
        trk[t].morph |= (int32_t)(q[MO_PKB[k]] >> 7) << k, q[MO_PKB[k]] &= 127u;
    }
    for (k = 0; k < 4u; k++) trk[t].hw_x[k] = 0;   /* (1.4: HOWL's LOOP out of the top bits, then those cleared) */
    for (k = 0; k < 28u; k++) trk[t].hw_x[k / 7u] |= (int32_t)(q[1 + k] >> 7) << (k % 7u), q[1 + k] &= 127u;
    for (e = 0; e < PK_ENG; e++)                /* (every value loaded within its knob's range: a broken save
                                                 * can't put one past it) */
        for (k = 0; k < 4u; k++) trk[t].p[e][k] = clamp(q[1 + e * 4u + k], 0, ENGINES[e]->max[k]);
    for (k = 0; k < 4u; k++) trk[t].p[ENG_HOWL][k] = clamp(q[52 + k], 0, ENGINES[ENG_HOWL]->max[k]);
    for (k = 0; k < 4u; k++) trk[t].env[k] = clamp(q[33 + k], 0, 127);
    if (trk[t].latch && !(q[37] & 1u)) {               /* (LATCH ON -> OFF: its latched notes released; at the bar, now) */
        if (!isr) nq_put(NQ_RELEASE, t, 0);
        else {
            release_keys(t);
            if (trk[t].arp) arp_clear(t);
        }
    }
    trk[t].latch = q[37] & 1u;
    trk[t].dr_borga = clamp(q[32], 0, 100), trk[t].dr_storm = clamp(q[37] >> 1, 0, 100), trk[t].dr_rise = clamp(q[46] >> 4 & 7u, 0, DR_NRISE - 1);
    trk[t].level = clamp(q[38], 0, 127), trk[t].dly = clamp(q[39], 0, 127), trk[t].rev = clamp(q[40], 0, 127);
    trk[t].grn = clamp(q[41], 0, 127), trk[t].pan = clamp(q[42], 0, 127);
    trk[t].cut = 127 - clamp(q[29], 0, 127), trk[t].res = clamp(q[30], 0, 127), trk[t].fx = clamp((int8_t)q[31] + 100, 0, 200);
    trk[t].ftype = clamp(q[45] >> 4 & 3u, 0, NFTYPE - 1), trk[t].fpos = q[45] >> 6 & 1u;   /* (saved before 1.3: LP PRE) */
    ch_unpack(t, q[43]);
    trk[t].arp_mode = clamp(q[44] & 0x7Fu, 0, NARPMODE - 1), trk[t].arp_rate = clamp(q[45] & 15u, 0, NARPRATE - 1);
    trk[t].arp_oct = clamp(q[46] & 7u, 1, 4), trk[t].arp_gate = clamp(q[47], 10, 100);
    trk[t].arp = (int32_t)(q[44] >> 7 & 1u);    /* (on or off: arp.c's arp_watch starts it empty) */
    lfo_uk(q + 48, t);
    if (trk[t].eng != (int32_t)q[0] && q[0] < NENG) {
        trk[t].eng = q[0];
        if (isr) restart_track(t);
        else nq_put(NQ_RESTART, t, 0);
    }
    return q0 + n;
}
static uint8_t *pk_seq(uint8_t *q, uint32_t t)
{
    const seq_pat_t *P = &seq[t].pat[0];
    uint32_t k;
    q[0] = (uint8_t)clamp(seq[t].steps, 1, SEQ_N), q[1] = (uint8_t)clamp(seq[t].div, 0, 7);
    q[2] = (uint8_t)clamp(seq[t].swing, 0, 127), q[3] = (uint8_t)clamp(seq[t].mode, 0, SEQ_NMODE - 1);
    for (k = 0; k < SEQ_N; k++) {               /* a step: NOTE 7, CHANCE 7, RATCHET - 1 2, LENGTH - 1 6 bits; its chord */
        uint32_t v = (uint32_t)clamp(P->st[k].note, 0, 127) | (uint32_t)clamp(P->st[k].chance, 0, 100) << 7 |
                     (uint32_t)(clamp(P->st[k].ratchet, 1, 4) - 1) << 14 | (uint32_t)(clamp(P->st[k].len, 1, SEQ_N) - 1) << 16;
        q[4 + k * 4u] = (uint8_t)v, q[5 + k * 4u] = (uint8_t)(v >> 8), q[6 + k * 4u] = (uint8_t)(v >> 16);
        q[7 + k * 4u] = (uint8_t)P->st[k].chord;
    }
    return q + SEQ_PK;
}
static const uint8_t *uk_seq(const uint8_t *q, uint32_t t, uint32_t sq)   /* (sq: SEQ_PK5, steps of 3 B, no chords) */
{
    seq_pat_t *P = &seq[t].pat[0];
    uint32_t k, w = sq == SEQ_PK ? 4u : 3u;
    seq[t].steps = clamp(q[0], 1, SEQ_N), seq[t].div = clamp(q[1], 0, 7);
    seq[t].swing = clamp(q[2], 0, 127), seq[t].mode = clamp(q[3], 0, SEQ_NMODE - 1);
    for (k = 0; k < SEQ_N; k++) {
        const uint8_t *b = q + 4 + k * w;
        uint32_t v = b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16;
        P->st[k].note = (uint8_t)(v & 127u), P->st[k].chance = (uint8_t)clamp((int32_t)(v >> 7 & 127u), 0, 100);
        P->st[k].ratchet = (uint8_t)((v >> 14 & 3u) + 1u), P->st[k].len = (uint8_t)((v >> 16 & 63u) + 1u);
        P->st[k].chord = w == 4u && (b[3] & 0x80u) ? b[3] : 0;
    }
    return q + sq;
}
static uint8_t *pk_lock(uint8_t *q, uint32_t t) /* the step locks: a step's four values, then a nibble a step: which */
{
    const seq_pat_t *P = &seq[t].pat[0];
    uint32_t k, j;
    for (k = 0; k < SEQ_N; k++)
        for (j = 0; j < 4u; j++) q[k * 4u + j] = P->st[k].lv[j];
    for (k = 0; k < SEQ_N / 2u; k++)
        q[SEQ_N * 4u + k] = (uint8_t)((P->st[2u * k].lmask & 15u) | (P->st[2u * k + 1u].lmask & 15u) << 4);
    return q + LOCK_PK;
}
static const uint8_t *uk_lock(const uint8_t *q, uint32_t t, uint32_t lk)   /* (lk 0: saved before locks, none) */
{
    seq_pat_t *P = &seq[t].pat[0];
    uint32_t k, j;
    for (k = 0; k < SEQ_N; k++) {
        for (j = 0; j < 4u; j++) P->st[k].lv[j] = lk ? q[k * 4u + j] : 0;
        P->st[k].lmask = lk ? (uint8_t)(q[SEQ_N * 4u + k / 2u] >> (k & 1u ? 4 : 0) & 15u) : 0;
    }
    return q + lk;
}

/* ---- the working project: tracks, effects, tempo, the slot in use, sequences (WORK_PK) */
static volatile int32_t *const PK_FX[16] = {&tf_wow, &tf_sat, &tf_tone, &tf_hiss, &ge_size, &ge_dens, &ge_scat, &ge_mix,
                                            &dl_time, &dl_fb, &dl_wear, &dl_mix, &rv_size, &rv_damp, &rv_mix, &rv_pre};
static void pk_work(uint8_t *q)
{
    uint32_t t, k;
    for (t = 0; t < NT; t++) q = pk_track(q, t);
    for (k = 0; k < 16u; k++) *q++ = (uint8_t)clamp(*PK_FX[k], 0, 127);
    q[0] = (uint8_t)clamp(seq_bpm, 20, 300), q[1] = (uint8_t)(clamp(seq_bpm, 20, 300) >> 8);
    q[2] = (uint8_t)(clamp(slot_cur, 0, 3) | clamp(sc_root, 0, 11) << 4);   /* (and SCALE's ROOT, */
    q[3] = (uint8_t)((sel & 3u) | (uint32_t)clamp(sc_scale, 0, NSCALE - 1) << 4);   /* the track selected, SCALE) */
    q += 4;
    for (t = 0; t < NT; t++) q = pk_seq(q, t);
    for (t = 0; t < NT; t++) q = pk_lock(q, t);
    for (k = 0; k < SONG_N; k++)                /* the song: a step a byte (its slot or END, its REPEATS - 1 << 3), */
        q[k] = (uint8_t)(clamp(song_pat[k], 0, SONG_END) | (clamp(song_rep[k], 1, 16) - 1) << 3);
    q[16] = (uint8_t)clamp(song_mode, 0, NSONGMODE - 1);   /* MODE, */
    q[17] = (uint8_t)((trk_mute & 15u) | (trk_solo & 15u) << 4);   /* the mutes and solos, */
    q[18] = (uint8_t)clamp(dl_pp, 0, 127), q[19] = (uint8_t)clamp(rv_shim, 0, 127);   /* (1.4) AIR */
    for (t = 0; t < NT; t++) pk_fm(q + SONG_PK + t * FM_PK, t);   /* the FM patches */
    q += SONG_PK + FM_ALL;                      /* MASTER, DRIVE */
    q[0] = (uint8_t)clamp(mf_cut, 0, 127), q[1] = (uint8_t)clamp(mf_res, 0, 127);
    q[2] = (uint8_t)clamp(mf_type, 0, NFTYPE - 1), q[3] = (uint8_t)clamp(mf_pos, 0, NMPOS - 1);
    q[4] = (uint8_t)clamp(dr_amt, 0, 127), q[5] = (uint8_t)clamp(dr_type, 0, NDTYPE - 1);
    q[6] = (uint8_t)clamp(dr_tone, 0, 127), q[7] = (uint8_t)clamp(dr_mix, 0, 127);
    q += FX2_PK;                                /* (2.0) EXT: Biegga, JIEHKKI, TUNING */
    for (k = 0; k < EXT_PK; k++) q[k] = 0;
    for (t = 0; t < NT; t++)
        for (k = 0; k < 4u; k++) q[t * 4u + k] = (uint8_t)clamp(trk[t].p[ENG_BIEGGA][k], 0, 127);
    q[16] = (uint8_t)(0x80 | clamp(jk_len, 0, JK_NLEN - 1)), q[17] = (uint8_t)clamp(jk_drift, 0, 100);   /* (2.1: LENGTH
                                                 * with its top bit: 2.0's had no hours, its 6 was ENDLESS) */
    q[18] = (uint8_t)clamp(jk_ruo, 0, 100), q[19] = (uint8_t)clamp(sc_tun, 0, NTUNING - 1);
    q[20] = (uint8_t)clamp(ru_smp, 0, RU_NSMP - 1), q[21] = (uint8_t)clamp(ru_share, 0, 100);
    q[22] = (uint8_t)clamp(ru_vary, 0, 100), q[23] = (uint8_t)(clamp(pc_mode, 0, NPC - 1) | (jk_go == JK_ALWAYS) << 4);   /* (2.1:
                                                 * PICTURE; 2.2, its bit 4: JIEHKKI's START ALWAYS) */
    q[24] = (uint8_t)clamp(yr_len, 0, YR_NLEN - 1), q[25] = (uint8_t)yr_pos8();   /* (2.2) JAHKI */
    q[26] = (uint8_t)clamp(yr_depth, 0, 100), q[27] = (uint8_t)(yr_sky != 0);
    q[28] = (uint8_t)(0x80 | clamp(td_mode, 0, TD_NMODE - 1)), q[29] = (uint8_t)clamp(td_depth, 0, 100);   /* (2.1.4) TIDE,
                                                 * its top bit: kept (before it the byte was 0) */
    q[30] = (uint8_t)clamp(td_guard, 0, 100);
    q[80] = (uint8_t)clamp(df_amt, 0, 100), q[81] = (uint8_t)clamp(df_pace, 0, 100);   /* (2.1.8, version 13) DRIFT */
    q[82] = (uint8_t)clamp(df_wand, 0, 100), q[83] = (uint8_t)clamp(df_dist, 0, 100);
    for (t = 0; t < NT; t++) {                  /* (2.2, version 11) ENV 2 */
        q[32 + t * 4u] = (uint8_t)clamp(trk[t].e_loop, 0, NELOOP - 1), q[33 + t * 4u] = (uint8_t)clamp(trk[t].e_onset, 0, 100);
        q[34 + t * 4u] = (uint8_t)clamp(trk[t].spread, 0, 100), q[35 + t * 4u] = (uint8_t)clamp(trk[t].detune, 0, 100);
        for (k = 0; k < 4u; k++) q[48 + t * 4u + k] = (uint8_t)clamp(trk[t].p[ENG_JIEKNA][k], 0, 127);   /* (Jiekna) */
        for (k = 0; k < 4u; k++) q[64 + t * 4u + k] = (uint8_t)clamp(trk[t].p[ENG_DEEP][k], 0, ENGINES[ENG_DEEP]->max[k]);   /* (2.1.6, version
                                                 * 12: DEEP) */
    }
}
enum { UW_GLOBALS = 1, UW_CHAIN = 2 };
static void uk_work(const uint8_t *q, uint32_t f, const uint16_t *vs)   /* (f: UW_GLOBALS, the effects, tempo, slot,
                                                 * SCALE, MODE, mutes too; UW_CHAIN, the song's chain too; vs: its
                                                 * version's row of OBJ_VERS, the sizes) */
{
    uint32_t t, k, tn = vs[1], sg = vs[2], sq = vs[3], lk = vs[4], fm = vs[5], fx = vs[6], ex = vs[7];
    int globals = (f & UW_GLOBALS) != 0;
    for (t = 0; t < NT; t++) q = uk_track(q, t, 0, tn);
    if (globals) {
        for (k = 0; k < 16u; k++) *PK_FX[k] = clamp(q[k], 0, 127);   /* (within the knobs' range) */
        seq_bpm = clamp(q[16] | q[17] << 8, 20, 300);
        slot_cur = q[18] & 3u;
        sel = q[19] & 3u;
        sc_root = clamp(q[18] >> 4, 0, 11), sc_scale = clamp(q[19] >> 4, 0, NSCALE - 1);
    }
    q += 20;
    for (t = 0; t < NT; t++) q = uk_seq(q, t, sq);
    for (t = 0; t < NT; t++) q = uk_lock(q, t, lk);
    for (t = 0; t < NT; t++) uk_fm(fm ? q + sg + t * FM_PK : 0, t);   /* (saved before them: the PATCH as built) */
    if (globals) {                              /* MASTER, DRIVE; saved before them: MASTER open, DRIVE off */
        const uint8_t *x = q + sg + fm;
        mf_cut = fx ? clamp(x[0], 0, 127) : 127, mf_res = fx ? clamp(x[1], 0, 127) : 0;
        mf_type = fx ? clamp(x[2], 0, NFTYPE - 1) : FT_LP, mf_pos = fx ? clamp(x[3], 0, NMPOS - 1) : MP_END;
        dr_amt = fx ? clamp(x[4], 0, 127) : 0, dr_type = fx ? clamp(x[5], 0, NDTYPE - 1) : DT_SOFT;
        dr_tone = fx ? clamp(x[6], 0, 127) : 127, dr_mix = fx ? clamp(x[7], 0, 127) : 127;
    }
    {                                           /* (2.0) EXT; saved before it: Biegga as at power-on, JIEHKKI's
                                                 * 15 MIN, 40 %, RUOHCAT off, TUNING EQUAL */
        static const track_t T0 = TRK_DEF;
        const uint8_t *x = q + sg + fm + fx;
        for (t = 0; t < NT; t++)
            for (k = 0; k < 4u; k++) trk[t].p[ENG_BIEGGA][k] = ex ? clamp(x[t * 4u + k], 0, 127) : T0.p[ENG_BIEGGA][k];
        for (t = 0; t < NT; t++) {              /* (2.2, version 11: ENV 2; before it: off) */
            const uint8_t *y = x + 32u + t * 4u;
            int on = ex >= 64u;
            trk[t].e_loop = on ? clamp(y[0], 0, NELOOP - 1) : 0, trk[t].e_onset = on ? clamp(y[1], 0, 100) : 0;
            trk[t].spread = on ? clamp(y[2], 0, 100) : 0, trk[t].detune = on ? clamp(y[3], 0, 100) : 0;
            for (k = 0; k < 4u; k++) trk[t].p[ENG_JIEKNA][k] = ex >= 64u ? clamp(x[48u + t * 4u + k], 0, 127) : T0.p[ENG_JIEKNA][k];
            for (k = 0; k < 4u; k++) trk[t].p[ENG_DEEP][k] = ex >= 80u ? clamp(x[64u + t * 4u + k], 0, ENGINES[ENG_DEEP]->max[k]) : T0.p[ENG_DEEP][k];
        }
        if (globals) {
            jk_len = !ex ? 2 : x[16] & 0x80u ? clamp(x[16] & 0x7F, 0, JK_NLEN - 1) : x[16] >= 6u ? JK_NLEN - 1 : x[16];   /* (ENDLESS: the last) */
            jk_drift = ex ? clamp(x[17], 0, 100) : 40;
            jk_ruo = ex ? clamp(x[18], 0, 100) : 0, sc_tun = ex ? clamp(x[19], 0, NTUNING - 1) : TN_EQUAL;
            ru_smp = ex ? clamp(x[20], 0, RU_NSMP - 1) : 0, ru_share = ex ? clamp(x[21], 0, 100) : 50;
            ru_vary = ex ? clamp(x[22], 0, 100) : 30, pc_mode = ex ? clamp(x[23] & 15, 0, NPC - 1) : PC_CARD;
            jk_always(ex && x[23] >> 4 & 1u);   /* (2.2: a project that always plays: it begins) */
            yr_len = ex >= 32u ? clamp(x[24], 0, YR_NLEN - 1) : 3, yr_at(ex >= 32u ? x[25] : 0u);   /* (2.2) JAHKI; */
            yr_depth = ex >= 32u ? clamp(x[26], 0, 100) : 0, yr_sky = ex >= 32u && x[27];   /* (before: 1 HOUR, DALVI, 0 %) */
            td_mode = ex >= 64u && x[28] & 0x80u ? clamp(x[28] & 0x7F, 0, TD_NMODE - 1) : TD_OFF;   /* (2.1.4) TIDE; */
            td_depth = ex >= 64u && x[28] & 0x80u ? clamp(x[29], 0, 100) : 70;   /* (before: OFF, 70 %, GUARD 0) */
            td_guard = ex >= 64u && x[28] & 0x80u ? clamp(x[30], 0, 100) : 0;
            df_amt = ex >= 96u ? clamp(x[80], 0, 100) : 0, df_pace = ex >= 96u ? clamp(x[81], 0, 100) : 50;   /* (2.1.8) DRIFT; */
            df_wand = ex >= 96u ? clamp(x[82], 0, 100) : 50, df_dist = ex >= 96u ? clamp(x[83], 0, 100) : 50;   /* (before: OFF, 50 %s) */
        }
    }
    if (globals && !sg) dl_pp = rv_shim = 0;    /* (saved before the song: AIR off) */
    if (!sg) return;                            /* (saved before the song: as it is) */
    if (f & UW_CHAIN)
        for (k = 0; k < SONG_N; k++) song_pat[k] = clamp(q[k] & 7u, 0, SONG_END), song_rep[k] = (q[k] >> 3 & 15u) + 1u;
    if (globals) {
        song_mode = clamp(q[16], 0, NSONGMODE - 1);
        trk_mute = q[17] & 15u, trk_solo = q[17] >> 4 & 15u;
        dl_pp = clamp(q[18], 0, 127), rv_shim = clamp(q[19], 0, 127);   /* (1.4 AIR; saved before it: 0, off) */
    }
}
static uint8_t slot_bg[4][BG_SLOT];             /* (2.0) a slot's Biegga ([0] BG_MARK: saved with it; else the
                                                 * tracks' as they are, kept on a recall) */
static void pk_slot_bg(uint32_t s)
{
    uint32_t t, k;
    slot_bg[s][0] = BG_MARK;
    for (t = 0; t < NT; t++)
        for (k = 0; k < 4u; k++) slot_bg[s][1u + t * 4u + k] = (uint8_t)clamp(trk[t].p[ENG_BIEGGA][k], 0, 127);
}
static uint8_t slot_e2[4][E2_SLOT];             /* (2.2) a slot's ENV 2 (saved before it: zeros, off) */
static void pk_slot_e2(uint32_t s)
{
    uint32_t t, k;
    for (t = 0; t < NT; t++) {
        uint8_t *b = slot_e2[s] + t * 8u;
        b[0] = (uint8_t)clamp(trk[t].e_loop, 0, NELOOP - 1), b[1] = (uint8_t)clamp(trk[t].e_onset, 0, 100);
        b[2] = (uint8_t)clamp(trk[t].spread, 0, 100), b[3] = (uint8_t)clamp(trk[t].detune, 0, 100);
        for (k = 0; k < 4u; k++) b[4u + k] = (uint8_t)clamp(trk[t].p[ENG_JIEKNA][k], 0, 127);
    }
}
static uint8_t slot_dp[4][DP_SLOT];            /* (2.1.6) a slot's DEEP ([0] DP_MARK: saved with it; else the tracks'
                                                 * as they are, kept on a recall) */
static void pk_slot_dp(uint32_t s)
{
    uint32_t t, k;
    slot_dp[s][0] = DP_MARK;
    for (t = 0; t < NT; t++)
        for (k = 0; k < 4u; k++) slot_dp[s][1u + t * 4u + k] = (uint8_t)clamp(trk[t].p[ENG_DEEP][k], 0, ENGINES[ENG_DEEP]->max[k]);
}
static void pk_slot(uint8_t *q)                 /* the four tracks, their sequences and locks into a slot (used) */
{
    uint32_t t;
    q[0] = 1, q[1] = q[2] = q[3] = 0;
    q += 4;
    for (t = 0; t < NT; t++) q = pk_track(q, t);
    for (t = 0; t < NT; t++) q = pk_seq(q, t);
    for (t = 0; t < NT; t++) q = pk_lock(q, t);
    for (t = 0; t < NT; t++) pk_fm(q + t * FM_PK, t);   /* (its FM patches: SLOT_PK on) */
}
static void uk_slot(const uint8_t *q, int isr)
{
    const uint8_t *q0 = q;
    uint32_t t;
    q += 4;
    for (t = 0; t < NT; t++) q = uk_track(q, t, isr, TRK_PK);
    for (t = 0; t < NT; t++) q = uk_seq(q, t, SEQ_PK);
    for (t = 0; t < NT; t++) q = uk_lock(q, t, LOCK_PK);
    for (t = 0; t < NT; t++) uk_fm(q + t * FM_PK, t);
    for (t = 0; t < 4u && q0 != slots[t]; t++)   /* (which slot it is: one of the four, or a copy elsewhere) */
        ;
    if (t < 4u && slot_bg[t][0] == BG_MARK) {   /* (2.0: its Biegga; 2.1: found without a pointer past slots[0]) */
        const uint8_t *b = slot_bg[t] + 1;
        uint32_t k, u;
        for (u = 0; u < NT; u++)
            for (k = 0; k < 4u; k++) trk[u].p[ENG_BIEGGA][k] = clamp(b[u * 4u + k], 0, 127);
    }
    if (t < 4u) {                               /* (2.2: its ENV 2, its Jiekna) */
        uint32_t u, k;
        for (u = 0; u < NT; u++) {
            const uint8_t *b = slot_e2[t] + u * 8u;
            trk[u].e_loop = clamp(b[0], 0, NELOOP - 1), trk[u].e_onset = clamp(b[1], 0, 100);
            trk[u].spread = clamp(b[2], 0, 100), trk[u].detune = clamp(b[3], 0, 100);
            for (k = 0; k < 4u; k++) trk[u].p[ENG_JIEKNA][k] = clamp(b[4u + k], 0, 127);
        }
    }
    if (t < 4u && slot_dp[t][0] == DP_MARK) {   /* (2.1.6: its DEEP) */
        uint32_t u, k;
        for (u = 0; u < NT; u++)
            for (k = 0; k < 4u; k++) trk[u].p[ENG_DEEP][k] = clamp(slot_dp[t][1u + u * 4u + k], 0, ENGINES[ENG_DEEP]->max[k]);
    }
}

/* ---- the objects: WORK and SLOTS, each in a pair of sectors, the newer copy good */
static uint32_t obj_gen[2], obj_crc[2];         /* the newest copy's save count; the CRC of what it holds */
static const uint8_t *obj_rec(uint32_t s, uint32_t type, uint32_t len, uint32_t ver)
{
    const uint8_t *f = save_flash(s);
    if (!f || st_rd32(f) != OBJ_MAGIC || f[8] != type || f[9] != ver || (f[10] | (uint32_t)f[11] << 8) != len) return 0;
    return st_rd32(f + OBJ_HDR + len) == st_crc(f, OBJ_HDR + len) ? f : 0;
}
static const uint8_t *obj_newest(uint32_t type, uint32_t len, uint32_t ver, uint32_t *s_out)
{
    uint32_t s0 = 1u + type * 2u;
    const uint8_t *a = obj_rec(s0, type, len, ver), *b = obj_rec(s0 + 1u, type, len, ver);
    if (a && b) { if (st_rd32(b + 4) > st_rd32(a + 4)) a = 0; else b = 0; }
    if (s_out) *s_out = b ? s0 + 1u : s0;
    return a ? a : b;
}
static const uint8_t *obj_find(uint32_t type, const uint16_t **vs, uint32_t *s_out)   /* the newest version's newest
                                                 * copy (its row of OBJ_VERS: vs; SLOTS: version 5 and before only) */
{
    uint32_t v;
    for (v = type == OBJ_SLOTS ? 2u : 0u; v < NOBJV; v++) {
        const uint16_t *r = OBJ_VERS[v];
        uint32_t len = type == OBJ_WORK ? WORK_LEN(r[1], r[2], r[3], r[4], r[5], r[6], r[7]) : 4u * SLOT_LEN(r[1], r[3], r[4]);
        const uint8_t *f = obj_newest(type, len, r[0], s_out);
        if (f) { *vs = r; return f; }
    }
    return 0;
}
/* the payload in st_img (from OBJ_HDR, len bytes) saved if it is not what is saved: into the older copy's sector */
static int obj_save(uint32_t type, uint32_t len)
{
    uint32_t s, k, c = st_crc(st_img + OBJ_HDR, len), s0 = 1u + type * 2u;
    const uint16_t *vs;
    if (obj_gen[type] && c == obj_crc[type]) return 0;   /* (nothing changed) */
    s = s0;
    if (obj_find(type, &vs, &s))                /* the other sector of the pair than the newest copy's (an older */
        s = s == s0 ? s0 + 1u : s0;             /* version's: kept till then) */
    st_wr32(st_img, OBJ_MAGIC), st_wr32(st_img + 4, obj_gen[type] + 1u);
    st_img[8] = (uint8_t)type, st_img[9] = OBJ_VER, st_img[10] = (uint8_t)len, st_img[11] = (uint8_t)(len >> 8);
    st_wr32(st_img + OBJ_HDR + len, st_crc(st_img, OBJ_HDR + len));
    for (k = OBJ_HDR + len + 4u; k < 4096u; k++) st_img[k] = 0xFFu;
    if (st_write(s, st_img)) return -1;
    if (!obj_rec(s, type, len, OBJ_VER)) return -2;   /* (read back: as written) */
    obj_gen[type]++;
    obj_crc[type] = c;
    return 0;
}
/* ---- the slots' stream: slot k at bytes k x SLOT_PK on, its FM patches at 4 x SLOT_PK + k x FM_ALL on; sector i (SAVE
 * sector 3 + i) its bytes i x SLS_P on; each sector: a header (SLS_MAGIC, a count, its index, the version, SLS_P), its
 * bytes, its CRC */
static uint32_t sls_gen;
static uint8_t *sls_byte(uint32_t b)            /* the slot byte at stream byte b (0: none, zeros) */
{
    if (b < 4u * SLOT_PK) return &slots[b / SLOT_PK][b % SLOT_PK];
    b -= 4u * SLOT_PK;
    if (b < 4u * FM_ALL) return &slots[b / FM_ALL][SLOT_PK + b % FM_ALL];
    b -= 4u * FM_ALL;
    if (b < 4u * BG_SLOT) return &slot_bg[b / BG_SLOT][b % BG_SLOT];   /* (2.0: the slots' Biegga) */
    b -= 4u * BG_SLOT;
    if (b < 4u * E2_SLOT) return &slot_e2[b / E2_SLOT][b % E2_SLOT];   /* (2.2: their ENV 2) */
    b -= 4u * E2_SLOT;
    if (b < MO_ALL) return (uint8_t *)mo + b;   /* (2.2: the project's MOTION lanes, arctic.c) */
    b -= MO_ALL;
    return b < 4u * DP_SLOT ? &slot_dp[b / DP_SLOT][b % DP_SLOT] : 0;   /* (2.1.6: the slots' DEEP) */
}
#define MO_AT (4u * (SLOT_PK + FM_ALL + BG_SLOT + E2_SLOT))   /* (2.2) the lanes' place in the stream */
static uint32_t sls_mo(void) { return 1u << (MO_AT / SLS_P) | 1u << ((MO_AT + MO_ALL - 1u) / SLS_P); }   /* (their
                                                 * sectors) */
static uint32_t sls_bg(uint32_t k) { return (4u * (SLOT_PK + FM_ALL) + k * BG_SLOT) / SLS_P; }   /* (.. its sector) */
static uint32_t sls_e2(uint32_t k) { return (4u * (SLOT_PK + FM_ALL + BG_SLOT) + k * E2_SLOT) / SLS_P; }
#define DP_AT (MO_AT + MO_ALL)                  /* (2.1.6) the slots' DEEP's place in the stream */
static uint32_t sls_dp_m(uint32_t k) { return 1u << ((DP_AT + k * DP_SLOT) / SLS_P) | 1u << ((DP_AT + (k + 1u) * DP_SLOT - 1u) / SLS_P); }
static uint32_t sls_fm(uint32_t k) { return (4u * SLOT_PK + k * FM_ALL) / SLS_P; }   /* slot k's FM patches' sector */
static const uint8_t *sls_ok(uint32_t i)        /* sector i, good (its CRC), or 0 */
{
    const uint8_t *f = save_flash(3u + i);
    if (!f || st_rd32(f) != SLS_MAGIC || f[8] != i || f[9] != SLS_VER || (f[10] | (uint32_t)f[11] << 8) != SLS_P) return 0;
    return st_rd32(f + OBJ_HDR + SLS_P) == st_crc(f, OBJ_HDR + SLS_P) ? f : 0;
}
static int sls_blank(uint32_t i)                /* sector i erased (never written: no slot lost there) */
{
    const uint8_t *f = save_flash(3u + i);
    uint32_t k;
    if (!f) return 1;
    for (k = 0; k < 4096u; k++)
        if (f[k] != 0xFFu) return 0;
    return 1;
}
static uint32_t sls_of(uint32_t k)              /* slot k's sectors (bit i; not its FM patches': sls_fm) */
{
    uint32_t a = k * SLOT_PK / SLS_P, b = ((k + 1u) * SLOT_PK - 1u) / SLS_P;
    return (1u << a) | (1u << b);
}
static int sls_write(uint32_t i)                /* sector i as the slots are now, read back: 0 ok */
{
    uint32_t k;
    st_wr32(st_img, SLS_MAGIC), st_wr32(st_img + 4, ++sls_gen);
    st_img[8] = (uint8_t)i, st_img[9] = SLS_VER, st_img[10] = (uint8_t)SLS_P, st_img[11] = (uint8_t)(SLS_P >> 8);
    for (k = 0; k < SLS_P; k++) {
        const uint8_t *s = sls_byte(i * SLS_P + k);
        st_img[OBJ_HDR + k] = s ? *s : 0u;
    }
    st_wr32(st_img + OBJ_HDR + SLS_P, st_crc(st_img, OBJ_HDR + SLS_P));
    if (st_write(3u + i, st_img)) return -1;
    return sls_ok(i) ? 0 : -2;                  /* (read back: as written) */
}
static int slots_save(void)                     /* the slots changed, their sectors (an upgrade: sector 5 first, then
                                                 * the old copies' older, then their newer): 0 ok */
{
    static const uint8_t ORD[2][SLS_N] = {{2, 1, 0}, {2, 0, 1}};   /* (the old newest in sector 3 + 0, or + 1) */
    uint32_t m = 0, k, n;
    for (k = 0; k < 4u; k++)
        if (slot_dirty >> k & 1u) m |= sls_of(k) | 1u << sls_fm(k) | 1u << sls_bg(k) | 1u << sls_e2(k) | sls_dp_m(k);
    if (mo_dirty) m |= sls_mo();
    for (n = 0; n < SLS_N; n++) {
        uint32_t i = slot_up ? ORD[slot_up == 3u ? 0 : 1][n] : n;
        if ((m >> i & 1u) && sls_write(i)) return -1;
    }
    slot_dirty = 0, slot_up = 0, mo_dirty = 0;
    return 0;
}
static int autosave(void)                       /* the working project and the slots, each if it changed: 0 ok */
{
    int rc;
    mo_home(1);                                 /* (2.2: what the lanes move, as each began: never a save of its own) */
    pk_work(st_img + OBJ_HDR);
    if (!obj_gen[OBJ_WORK] || st_crc(st_img + OBJ_HDR, WORK_PK) != obj_crc[OBJ_WORK])   /* (2.2: saved anyway: where */
        yr_keep(), pk_work(st_img + OBJ_HDR);   /* the year is now with it; never a save of its own) */
    mo_home(0);
    if ((rc = obj_save(OBJ_WORK, WORK_PK)) != 0) return rc;
    return slot_dirty || mo_dirty ? slots_save() : 0;
}
static int autosave_due(void)                   /* the working project or the slots changed since saved (no flash) */
{
    int d;
    mo_home(1);
    pk_work(st_img + OBJ_HDR);
    mo_home(0);
    d = !obj_gen[OBJ_WORK] || st_crc(st_img + OBJ_HDR, WORK_PK) != obj_crc[OBJ_WORK] || slot_dirty || mo_dirty;
    return d;
}
static void slot_from(uint8_t *d, const uint8_t *q, uint32_t tn)   /* a slot saved before version 6 (its tracks tn B,
                                                 * steps of 3 B: what it has not as at power-on, no chords, no locks) */
{
    uint32_t t, k;
    for (k = 0; k < SLOT_ALL; k++) d[k] = 0;    /* (no FM patches: the PATCHes as built) */
    for (k = 0; k < 4u; k++) d[k] = q[k];
    d += 4, q += 4;
    for (t = 0; t < NT; t++, d += TRK_PK, q += tn) {
        for (k = 0; k < tn; k++) d[k] = q[k];
        trk_def(d, tn);
    }
    for (t = 0; t < NT; t++, d += SEQ_PK, q += SEQ_PK5) {
        for (k = 0; k < 4u; k++) d[k] = q[k];
        for (k = 0; k < SEQ_N; k++)
            d[4 + k * 4u] = q[4 + k * 3u], d[5 + k * 4u] = q[5 + k * 3u], d[6 + k * 4u] = q[6 + k * 3u], d[7 + k * 4u] = 0;
    }
    for (k = 0; k < NT * LOCK_PK; k++) d[k] = 0;
}
static uint32_t store_fresh;                    /* store_boot found no working project (a first power-on) */
static void store_boot(void)                    /* power-on: the newest good copy of the working project, the slots
                                                 * (an older version's: the next autosave writes them as OBJ_VER); the
                                                 * sounds made 64 B ones, if need be */
{
    uint32_t k, i, good = 0, bad = 0, s_old = 0;
    const uint16_t *vs;
    const uint8_t *w, *o;
    snd_upgrade();
    for (k = 0; k < MO_ALL; k++) ((uint8_t *)mo)[k] = 0;   /* (2.2: no lanes till the stream says; the pool not cleared) */
    for (k = 0; k < NT; k++) fm_builtin(k, trk[k].p[ENG_FM][0]);   /* (nothing saved: the PATCHes as built) */
    w = obj_find(OBJ_WORK, &vs, 0);
    if (w) {
        uk_work(w + OBJ_HDR, UW_GLOBALS | UW_CHAIN, vs);
        obj_gen[OBJ_WORK] = st_rd32(w + 4);
        obj_crc[OBJ_WORK] = vs[0] == OBJ_VER ? st_crc(w + OBJ_HDR, WORK_PK) : 0;   /* (0: saved again) */
    }
    store_fresh = !w;
    slot_dirty = slot_lost = slot_up = 0;
    for (i = 0; i < SLS_N; i++) {               /* the stream's sectors: good, or bad (not erased, not good) */
        const uint8_t *f = sls_ok(i);
        if (f) {
            good |= 1u << i;
            if (st_rd32(f + 4) > sls_gen) sls_gen = st_rd32(f + 4);
        } else if (!sls_blank(i))
            bad |= 1u << i;
    }
    if (good != (1u << SLS_N) - 1u && (o = obj_find(OBJ_SLOTS, &vs, &s_old)) != 0) {   /* saved before version 6: */
        for (k = 0; k < 4u; k++)                /* (or a cut during the upgrade: again from the old copy left) */
            slot_from(slots[k], o + OBJ_HDR + k * SLOT_LEN(vs[1], vs[3], vs[4]), vs[1]);
        slot_dirty = 15u, slot_up = s_old;      /* (written as the stream at the next autosave) */
        return;
    }
    for (k = 0; k < 4u; k++) {                  /* each slot from its sectors; one of them bad: lost, empty */
        uint32_t m = sls_of(k), b;
        slots[k][0] = 0;
        if (m & bad) {
            slot_lost |= 1u << k, slot_dirty |= 1u << k;   /* (written again, empty: the next power-on clean) */
            continue;
        }
        if ((m & good) != m) continue;          /* (never written: empty) */
        for (b = k * SLOT_PK; b < (k + 1u) * SLOT_PK; b++)
            slots[k][b - k * SLOT_PK] = save_flash(3u + b / SLS_P)[OBJ_HDR + b % SLS_P];
        for (b = 0; b < FM_ALL; b++) {           /* its FM patches (their sector not good: none, the PATCHes as built) */
            uint32_t sb = 4u * SLOT_PK + k * FM_ALL + b;
            slots[k][SLOT_PK + b] = good >> sls_fm(k) & 1u ? save_flash(3u + sb / SLS_P)[OBJ_HDR + sb % SLS_P] : 0u;
        }
        for (b = 0; b < BG_SLOT; b++) {          /* (2.0) its Biegga (saved before it: zeros, none) */
            uint32_t sb = 4u * (SLOT_PK + FM_ALL) + k * BG_SLOT + b;
            slot_bg[k][b] = good >> sls_bg(k) & 1u ? save_flash(3u + sb / SLS_P)[OBJ_HDR + sb % SLS_P] : 0u;
        }
        for (b = 0; b < E2_SLOT; b++) {          /* (2.2) its ENV 2 (saved before it: zeros, off) */
            uint32_t sb = 4u * (SLOT_PK + FM_ALL + BG_SLOT) + k * E2_SLOT + b;
            slot_e2[k][b] = good >> sls_e2(k) & 1u ? save_flash(3u + sb / SLS_P)[OBJ_HDR + sb % SLS_P] : 0u;
        }
        for (b = 0; b < DP_SLOT; b++) {          /* (2.1.6) its DEEP (saved before it: zeros, no mark: the tracks' kept) */
            uint32_t sb = DP_AT + k * DP_SLOT + b;
            slot_dp[k][b] = (good & sls_dp_m(k)) == sls_dp_m(k) ? save_flash(3u + sb / SLS_P)[OBJ_HDR + sb % SLS_P] : 0u;
        }
    }
    for (k = 0; k < MO_ALL; k++)                /* (2.2) the MOTION lanes (saved before them, a sector bad: none) */
        ((uint8_t *)mo)[k] = (good & sls_mo()) == sls_mo() ? save_flash(3u + (MO_AT + k) / SLS_P)[OBJ_HDR + (MO_AT + k) % SLS_P] : 0u;
    for (k = 0; k < MO_N; k++)
        if (mo[k].on && (mo[k].pg > 63u || mo[k].len10 < 20u)) mo[k].on = 0;   /* (a broken one: off; mo_ptr keeps the page in NPAGE) */
}

/* ---- the slots A..D */
static void slot_save(uint32_t s)
{
    pk_slot(slots[s & 3u]), pk_slot_bg(s & 3u), pk_slot_e2(s & 3u), pk_slot_dp(s & 3u);
    slot_cur = (int32_t)(s & 3u), slot_dirty |= 1u << (s & 3u);
}
static void slot_erase(uint32_t s)
{
    uint32_t k;
    slots[s & 3u][0] = 0, slot_bg[s & 3u][0] = 0, slot_dp[s & 3u][0] = 0;
    for (k = 0; k < E2_SLOT; k++) slot_e2[s & 3u][k] = 0;
    slot_dirty |= 1u << (s & 3u);
}
static int slot_used(uint32_t s) { return slots[s & 3u][0] == 1u; }
static int slot_has(uint32_t s, uint32_t t)     /* slot s used, track t's sequence in it with a note (SONG's lanes) */
{
    const uint8_t *q = slots[s & 3u] + 4u + NT * TRK_PK + (t % NT) * SEQ_PK;
    uint32_t k, n = (uint32_t)clamp(q[0], 1, SEQ_N);
    if (!slot_used(s)) return 0;
    for (k = 0; k < n; k++)
        if (q[4u + k * 4u] & 127u) return 1;
    return 0;
}
static void slot_recall(uint32_t s)             /* now (stopped) */
{
    if (!slot_used(s)) return;
    uk_slot(slots[s & 3u], 0);
    slot_cur = (int32_t)(s & 3u);
}
static void slot_apply_isr(uint32_t s)          /* the audio ISR, at the bar (seq.c): the slot in, its sequences from step 1 */
{
    uk_slot(slots[s & 3u], 1);
    slot_cur = (int32_t)(s & 3u);
}
static void project_new(void)                   /* NEW: the four tracks' power-on sounds, empty sequences */
{
    static const track_t T0 = TRK_DEF;
    uint32_t t, e, k;
    for (t = 0; t < NT; t++) {
        for (e = 0; e < NENG; e++)
            for (k = 0; k < 4u; k++) trk[t].p[e][k] = T0.p[e][k];
        for (k = 0; k < 4u; k++) trk[t].env[k] = T0.env[k];
        if (trk[t].latch) nq_put(NQ_RELEASE, t, 0);
        trk[t].latch = T0.latch;
        trk[t].chord = T0.chord, trk[t].ch_type = T0.ch_type, trk[t].ch_voice = T0.ch_voice;
        trk[t].arp = T0.arp, trk[t].arp_mode = T0.arp_mode, trk[t].arp_rate = T0.arp_rate;
        trk[t].arp_oct = T0.arp_oct, trk[t].arp_gate = T0.arp_gate;
        trk[t].lfo_rate = T0.lfo_rate, trk[t].lfo_depth = T0.lfo_depth, trk[t].lfo_dest = T0.lfo_dest;
        trk[t].lfo_shape = T0.lfo_shape;
        trk[t].dr_borga = T0.dr_borga, trk[t].dr_storm = T0.dr_storm, trk[t].dr_rise = T0.dr_rise;
        trk[t].level = T0.level, trk[t].dly = T0.dly, trk[t].rev = T0.rev, trk[t].grn = T0.grn, trk[t].pan = T0.pan;   /* (Arctic Scream
                                                 * the mix too, as at power-on: a track left at VOLUME 0, its filter
                                                 * closed, its FX 0 came out of NEW silent) */
        trk[t].cut = T0.cut, trk[t].res = T0.res, trk[t].fx = T0.fx, trk[t].ftype = T0.ftype, trk[t].fpos = T0.fpos;
        trk[t].warp = trk[t].morph = 0;
        trk[t].hw_x[0] = trk[t].hw_x[1] = trk[t].hw_x[2] = trk[t].hw_x[3] = 0;   /* (1.4: HOWL's LOOP off) */
        fm_builtin(t, T0.p[ENG_FM][0]);
        if (trk[t].eng != T0.eng) {
            trk[t].eng = T0.eng;
            nq_put(NQ_RESTART, t, 0);
        }
    }
    trk_mute = trk_solo = 0;                    /* (no track left muted or soloed) */
    seq_clear();
}

/* ---- undo / redo: one level. A snapshot: the tracks and sequences (WORK_PK, the effects and tempo not restored), and
 * a slot if the action changed one */
#define UNDO_SZ (WORK_PK + 1u + SLOT_ALL)
static uint8_t undo_b[UNDO_SZ] __attribute__((section(".pool")));   /* (both in the pool: RAM is tight; 1.5.2:
                                                 * redo too) */
static uint8_t redo_b[UNDO_SZ] __attribute__((section(".pool")));
static uint32_t undo_ok, redo_ok, undo_key;
static uint32_t undo_chain;                     /* the snapshot is a song record's (arctic.c sets it after undo_take):
                                                 * undo, redo bring the chain back too */
static void snap(uint8_t *b, int32_t slot)      /* (slot -1: none) */
{
    uint32_t i;
    pk_work(b);
    b[WORK_PK] = (uint8_t)(slot < 0 ? 0xFFu : (uint32_t)slot);
    if (slot >= 0)
        for (i = 0; i < SLOT_ALL; i++) b[WORK_PK + 1u + i] = slots[slot][i];
}
static void unsnap(const uint8_t *b)
{
    uint32_t i, s = b[WORK_PK];
    uk_work(b, undo_chain ? UW_CHAIN : 0u, OBJ_VERS[0]);   /* (the song's chain: a song record's undo only) */
    if (s < 4u) {
        for (i = 0; i < SLOT_ALL; i++) slots[s][i] = b[WORK_PK + 1u + i];
        slot_dirty |= 1u << s;
    }
}
/* before an undoable action: the state now kept (an action of the same key as the last: kept from the first) */
static void undo_take(uint32_t key, int32_t slot)
{
    if (key && key == undo_key && undo_ok) return;
    snap(undo_b, slot);
    undo_ok = 1, redo_ok = 0, undo_key = key, undo_chain = 0;
}
static int undo(void)
{
    if (!undo_ok) return -1;
    snap(redo_b, undo_b[WORK_PK] < 4u ? undo_b[WORK_PK] : -1);
    unsnap(undo_b);
    undo_ok = 0, redo_ok = 1, undo_key = 0;
    return 0;
}
static int redo(void)
{
    if (!redo_ok) return -1;
    snap(undo_b, redo_b[WORK_PK] < 4u ? redo_b[WORK_PK] : -1);
    unsnap(redo_b);
    redo_ok = 0, undo_ok = 1, undo_key = 0;
    return 0;
}
