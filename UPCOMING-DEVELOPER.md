# Upcoming: ideas chosen for after 2.1

Ideas picked out for Arctic Scream's next versions, on the FM-1 and the VIBE FM alike (one engine, both threads). Not
built yet. The longer list of what waits, and why, is in `DEVELOPER.md` ("Ideas for later", "Pictures"). As with
Demake and ZEN-1, an idea taken from another firmware is written anew, never copied, and credited in `LICENSING.md`
when it lands.

## Status (2026-11-13, branch `feature/2.2`)

Built, tested (host, stress 1..3, ARM, web, the device names in a Linux container) and documented in `MANUAL.md`:

| | Idea | Where | |
| --- | --- | --- | --- |
| 1 | The ice holds its breath | `jiehkki.c` `ih_tick`, `hall.c` `rv_hold` | built |
| 2 | A drone at power-on | JIEHKKI's START **ALWAYS** (`jk_always`; project EXT 23 bit 4) instead of a SYSTEM setting: no new settings version, and the piece is JIEHKKI's own | built |
| 3 | The keys as a display | `kl_flash`, `kl_keys` (no LIGHTS setting: it lights only what JIEHKKI and RUOHCAT do, both opt-in) | built |
| 4 | JIEHKKI's dusk | `jk_dusk` | built |
| 5 | PRESETS glides | there since 2.0 (`pgl_load`: the source's knobs glide, a new source's notes cross over). ENV's glide was tried and dropped: the engine reads ENV as a note starts, so gliding it only made a dip (drone_test caught it) | as it was |
| 6 | The year turns: JAHKI | `year.c`, LFO's fifth page; project version 10 (EXT 32 B) | built |
| 7 | SHIMMER moves with the weather | part of JAHKI (`rv_shq`) | built |
| | The factory sounds' fingerprints | `tests/sound_prints.py`, in `tests/run_host.sh` | built |
| | Pictures that move | `pictures.c` `pic_anim_rows`, `gen_pictures.py` `ANIM` | built (all 38) |
| | A picture for every factory sound (wished: no two alike) | 22 more scenes in `draw_pictures.py`; HOME keeps its stars (JAHKI's SKY only in the screensaver) | built |
| | GOVVA, the pictures as a screensaver (wished on the FM-1) | SCREEN OFF's last, `ui.c` `ui_govva`; no text over the pictures | built |
| 18 | MOTIF | JIEHKKI's own notes: 3 .. 5 of the SCALE on T4, after its opening, then every ~2 .. 6 min (DRIFT), a note moved each time (`jiehkki.c` `mf_tick`, ids 210, 211); never in its dusk | built |
| 22 | MIDI out with roles | JIEHKKI's own notes out on their tracks' channels with SEQ MIDI OUT (`jiehkki.c` `jk_mo`, kept in `echo_on`); JAHKI's season as CC 104 on T1's with MOD OUT (`year.c`) | built |
| 19 | Pictures that melt | GOVVA (and so JAHKI's seasons there): a new picture dissolves in over 3 s, a 4 x 4 ordered dither cell by cell, both moving (`ui.c` `gv_draw`, two passes while melting) | built |
| 20 | SWELL | PERFORM's ninth white key (G3) or CC 1: `sw_e` up ~4 s, down ~1.5 s; the tracks +2.5 dB, REV send + 64, the filters 24 steps open | built |
| 17, 21 | SYSTEM 4: SOUND (speaker), HELP; the guide | `arctic.c` `spk_eq` (shifts only, the speaker and jack, never USB); `help.c` (a line under the picture a knob turned, 26 characters; three guide pages at the first start, the FM-1 only; host `ARCTIC_GUIDE`); settings version 6 (173 B) | built |
| 16 | The second core | felucca-bsp's `fm1_cpu1` (MPL-2.0, as hal/ is Felucca's; the user's yes, 2026-11-14) in `firmware/hal/`; started at power-on before the audio, FALLBACK 1 (a failure: one core, never a restart); SPACE runs there a block behind (`c1_space`), no job outstanding outside the audio interrupt. Host `ARCTIC_CPU2`. On the FM-1 (beta6, 2026-11-14): SYSTEM 2 says 2C NOW; a three-note ICE WRAITH chord 22.6 % (SPACE 0.6 %: only the wait and the add; beta4 had SPACE ~8 % under load), idle 8.7 %. (2.2) A share of the voices too: `voices.c` `voices_render` makes every voice's control step ready here (levels, detune, knobs, the engine's `prep`: FM, WHEEL, HOLVUT's shared track state), deals the voices out by `ENG_COST` and the second core renders its own into `vr_tb` / `vr_sb`, added in; each core its own `vc_fine`, `vc_at`, FM6's bus (`VC_CORE`); VOICE's breath noise a voice's own. SPACE then starts after the voices. Host: the same sound, bit for bit, as all on one core (stress seeds 1, 2: about half the voice steps on the second); `ARCTIC_C1_NO_VOICES` turns the share off. Not yet run on an FM-1 | built, runs on the FM-1 (SPACE); the voices: built |
| 12 | MOTION, knob moves that loop | `motion.c`: REC held + a knob, its move (50 ms points, up to 2 min) spread over 256 and looped; four lanes; REC + OCT- clears the track's; saved in the slots' stream's tail (`MO_AT`), the project packed with each knob at its lane's first value (`mo_home`: no saves of its own) | built |
| 8 | Jiekna, the singing ice (a tenth source) | `jiekna.c`: STRIKE, RING (ENDLESS: held by a soft knee), HOLLOW (string, pipe), BRITTLE (an all-pass); its line in `vx_pool`; saved in EXT (version 11, 64 B) and `slot_e2`; DRONE moves STRIKE, RING, BRITTLE; in tune within 1 % (`drone_test.py`). No factory sound yet | built |
| 9, 13 | ENV 2: LOOP, ONSET; SPREAD, DETUNE | ENV's second page (`PG_ENV2`): `voices.c` `env_tick` (LOOP PULSE, BREATHE; ONSET, a note let go while it waits plays as held), the voice steps (`sbuf`, a side signal a track, its own filter state `tf_is`); saved in EXT (project version 11) and the slots' stream's tail (`slot_e2`), not in a sound (its record is full for FM) | built |
| 14 | The CPU guard | `arctic.c` `pick_voice`: hot (the last ~0.5 s over 85 % of a block's time), a new note takes the quietest release over before an idle voice; `shed_voice` stays the last resort; host `ARCTIC_CPU_HOT` | built |
| 11 | CHAOS | LFO SHAPE CHAOS (`lfo.c` `cz_step`: Lorenz, Q16, each track its own; saved as SHAPE 7, 2.1 reads DRIFT); DRONE's walks keep theirs (no free knob on DRONE) | built |
| 15 | USB LEVEL: SPK OFF | `arctic.c` `out_stage` (`spk_g`, ramped), USB LEVEL's knob 7 .. 13 (no new setting: 2.1 reads them as 0 dB); `drone_test.py` (host: `ARCTIC_USB_FEED`) | built |
| 10 | PRESETS: listen, then go back | there already: a browse is one undo (`undo_take(UK_SND \| sel)`), EDIT + OCT-; now in MANUAL and `drone_test.py` | as it was |

On the FM-1 (beta1): the JAHKI page at 65 % CPU, 69 % peak (the whole picture moved once per strip of the screen, and
GUOVSSAHAS lags while it plays). beta2: only the strip's rows moved, the rows with nothing moving copied as they are;
GOVVA ~11 frames a second. beta2 on the FM-1: the same 65 %: that number is the audio's alone (VOICES 44, SPACE 8),
the screen is not in it; what was playing, not the pictures. With JAHKI on, GUOVSSAHAS shows the seasons (GOVVA).

## From Arcturus S6 (noted 2026-11-13)

[Arcturus S6](https://github.com/zeptosecond-dsp/Arcturus-S6) (Zeptosecond DSP, GPL-3.0-only, on Dinghy): a
self-playing wavetable instrument, four PPG-style oscillators moved by Serge-style function generators, sample and
holds and logic gates patched into each other. Its big patch matrix is its own identity and stays out of Arctic
Scream; these three fit.

### 1. The ice holds its breath (a moment frozen)

Arcturus lets a gate freeze its reverb: the texture is caught, held, let go. For Arctic Scream: RUOHČAT (and JIEHKKI,
while it plays) now and then freeze the room for a few seconds, SPACE's tail (and GRAIN, which has FREEZE already)
held still while the tracks play on over it, then let go in a slow release. How often by RUOHČAT's amount, never
while FREEZE is held by hand. Sketch: a freeze gate in the SPACE reverb's feedback (input muted, feedback at 1, the
damping kept); a random wait of 20..90 s, a hold of 3..10 s, a fade back over 2 s. CPU: none beyond the reverb's.

### 2. A drone at power-on (SYSTEM: START)

Arcturus rolls a gentle random drone at every power-on: it sounds at once. For Arctic Scream, a setting in SYSTEM,
START: AS LEFT (today's behaviour) or DRONE: at power-on a calm GENERATE'd drone on track 1 (a DRONE or PAD sound, a
fifth or an octave, LATCH on, slow), new each time, nothing saved until touched. Fits ZEN-1's "the Arctic plays"
(`DEVELOPER.md`) as its first step. On the VIBE: the same, after the welcome card's first start.

### 3. The keys as a display

Arcturus's key LEDs follow what is on screen (an envelope travelling along the keys, a gate, an LFO's dot). Arctic
Scream lights the white keys for FREEZE and the held layers today; when nothing is held they could breathe with the
music instead: a slow glow travelling with the wind (BIEGGA's gusts), JIEHKKI's parts lighting the key of the note
they play, the ice's answers (2.1) a key that flashes when the ice replies. A setting in SYSTEM (LIGHTS: ON, OFF)
for those who play in the dark. FM-1 only (the VIBE's pads have their own colours: the same idea on the pads later).

## From PaperLagoon and DEEP FIELD (noted 2026-11-13)

[PaperLagoon](https://github.com/hacha/paperlagoon) (hacha, GPL-3.0-only, on fm1-base): environmental music that
plays itself, steered from outside. [DEEP FIELD](https://github.com/WisestWizard/deepfield) (WisestWizard,
MPL-2.0, on fm1-base): a drone machine, every key a voice that swells in and stays. Their own cores (PaperLagoon's
worlds and offerings, DEEP FIELD's thirteen models) stay theirs; these fit.

### 4. JIEHKKI's dusk (after PaperLagoon's sleep)

PaperLagoon's sleep timer ends in a dusk: its last minute sparser, quieter, a little slower, then rest. JIEHKKI now
plays up to 8 hours (2.1): music to sleep to. Its last part (the last tenth, 1..15 minutes) a dusk: fewer parts
coming in, the long ones lingering, the tempo of its changes slower, the level falling, the last voice let go into
SPACE's tail, then silence (no cut). ENDLESS has none.

### 5. PRESETS glides (after DEEP FIELD's morph)

DEEP FIELD changes preset under a held chord by crossing each voice into the new sound. Arctic Scream cuts to the new
sound today. Turning PRESETS while a track sounds (latched or held) could glide: the new sound's parameters reached
over ~1.5 s (filters, levels, effects sends; the source swapped under a short crossfade where it must), the notes kept.
The picture card (2.1) shows meanwhile. A setting (SYSTEM: PRESETS CUT / GLIDE) if a cut is wanted for playing live.

### 6. The year turns: jahkegearddu (after PaperLagoon's cycles)

PaperLagoon's music leans on hidden quantities moved by three slow cycles of unequal, wandering length (about 1, 3
and 8 minutes). For Arctic Scream the cycles are the Arctic's own: in Sámi culture the year (jahkegearddu, the year's
wheel, North Sámi) has eight seasons (gávcci jagiáiggi), each named for how weather and land behave:

| | North Sámi | | Roughly |
| --- | --- | --- | --- |
| 1 | dálvi | winter | Dec..Feb |
| 2 | giđđadálvi | spring-winter | Feb..Mar |
| 3 | giđđa | spring | Apr..May |
| 4 | giđđageassi | spring-summer | May..Jun |
| 5 | geassi | summer | Jun..Aug |
| 6 | čakčageassi | autumn-summer | Aug..Sep |
| 7 | čakča | autumn | Oct..Nov |
| 8 | čakčadálvi | autumn-winter | Nov..Dec |

(Weather is dálki, the state of snow and land siivu. Pite Sámi has the same eight: dálvve, gïjrradálvve, gïjrra,
gïjrragiesse, giesse, tjaktjagiesse, tjaktja, tjaktjadálvve. The spellings to be checked against Neahttadigisánit
or a Sámi speaker before any of them goes onto the screen.)

The idea: a slow year turning under the music (a cycle of minutes to hours, set in SYSTEM, or still), passing
through the eight seasons. Each leans the four tracks a little: dálvi dark, low, slow, SPACE long, the polar night;
giđđadálvi brighter, crust and glare, BIEGGA's wind; geassi the midnight sun, high, open, still; čakča rain, fog,
lower. Never one knob to one thing, and small enough that the sounds stay themselves. JIEHKKI can follow it (a
night's piece crossing a season or two). The season's name shown on HOME, its picture in SKY (2.1's pictures).
This is "polar night / midnight sun" from `DEVELOPER.md`, grown into the whole year.

### 7. SHIMMER moves with the weather

SHIMMER is in already (FX > AIR). With 6, the seasons lean it (geassi's light and the aurora's nights more, čakča's
fog less), and the frozen moments of 1 catch it rising.

## Development: the factory sounds' fingerprints (after DEEP FIELD)

DEEP FIELD renders every factory preset to WAV and fails if a render's hash differs from the golden file; a meant
change rewrites the file. For Arctic Scream: `tests/render_sounds.sh` plays each of the 38 factory sounds (and the
demos A1..A6) through the host build for a few seconds on a fixed note, hashes the WAVs and compares them with
`tests/golden.txt`. A change to the engine that alters a sound by accident fails the test; on the VIBE the same
engine must give the same hashes (one engine, two threads). Build this first: it guards everything above.

## Pictures that move (wished 2026-11-13)

The user, of 2.1's drawn pictures: when PRESETS turns, the card could play a short animation (~2.5 s) of its
picture instead of standing still. Not video (16 pictures x 30 frames would not fit in the FM-1's flash): the
picture stays, and a little of it moves, drawn by the firmware each frame:

- snow and drift falling and blowing across (blowing, whiteout, vidda), stars twinkling (the night ones);
- the aurora's curtains rippling (tundra_aurora), its green shifting in brightness along the curtain;
- water rippling under the horizon (fjord, under_ice's light from above), the midnight sun's glitter on the sea;
- a light that blinks or turns (lighthouse's beam, station's mast light, the hut's window flickering, the flare
  burning and its smoke drifting);
- ice dripping (icicles), the cave's figure fading in and out (ice_cave), the figures on the tundra walking (voices).

`tools/gen_pictures.py` marks each picture's moving parts (palette entries for the shimmer, a horizon row for the
water, regions for the lights), `pictures.c` animates them over the still picture. Photographs get the generic ones
(snow, stars, a slow pan). Costs to measure on the FM-1 first: redrawing the card each frame over SPI.

## From Adrift (noted 2026-11-14)

[Adrift](https://github.com/romainguy/adrift) (Romain Guy, MPL-2.0, on felucca-bsp): a 16-voice physical-modelling
synth, each note an exciter played into a key-tracked bucket-brigade delay loop that rings at the note's pitch. Its
six voice groups, its many presets of plucked and bowed instruments and its own engine stay its own; these three
fit, written anew and credited in `LICENSING.md` when they land.

### 8. A resonator of ice (a tenth source)

Adrift's heart: a short burst (a pluck, noise, a bowed swell) sent into a delay loop tuned to the note, its feedback
deciding how long it sings, its sign (inverted: a pipe's hollow, odd harmonics) and an all-pass's dispersion (bells,
metal bars) its colour. For Arctic Scream a source of the ice's own: ice that sings when it is struck or bowed, glass
bowls, a frozen string, the long tones of a lake freezing. Fits next to Holvut (feedback) and BIEGGA (noise at the
note): the drone's sources so far are made, not struck. Knobs (a sketch): STRIKE (bow .. strike: the exciter's
shape), RING (feedback, up to self-oscillation for an endless drone), HOLLOW (the loop's sign, blended), BRITTLE
(dispersion: glass to metal). CPU to measure first: a fractional delay and an all-pass a voice.

### 9. Breathing and staggered entries (an envelope that loops, a delay before it)

Adrift's exciter envelope can loop while a key is held (attack-decay, or decay-attack-decay), and each group can wait
0..2 s before it sounds (one key, a strummed chord). For Arctic Scream: ENV's LOOP (OFF, A-D, D-A-D) makes a held
drone breathe on its own, slow swells like breath or wind, at ENV's own times; and a track's ONSET (0..2 s, longer for
drones, up to ~8 s) lets the four tracks come in one after another from a single chord, as JIEHKKI's tracks do. On
the ENV page; saved with the sound.

### 10. PRESETS: listen, then keep or go back

Adrift plays a preset as you turn to it, and OCT+ keeps it, OCT- goes back to the sound you had (all of it, as it
was). Arctic Scream's PRESETS changes the sound at once (and since 2.0 glides there). An undo for it: after turning
PRESETS, the sound before is kept; EDIT + OCT- (the undo that exists, DICE's and ACCIDENT's) brings it back, all of
it. OCT- alone stays the octave. Nothing new to learn for those who never want it.

## From SHRUB (noted 2026-11-14)

[SHRUB](https://shrub.audio/) (Steve Duda, Xfer; closed source, all rights reserved): a stripped-down wavetable synth
for the FM-1, its synth names its own. Nothing taken from it but ideas, written anew; no code, names or looks. Arctic
Scream's own menus and screens stay as they are.

### 11. CHAOS: movement that never repeats

SHRUB offers two strange attractors (a Lorenz and a Rössler) as modulation sources: smooth, never-repeating wiggles,
an X and a Y each. For drones the best kind of slow movement there is. In Arctic Scream: a CHAOS shape on LFO (its
RATE the attractor's speed, its DEPTH as now), and a choice for DRONE's walks (BORGA: random walks, or CHAOS). Fixed
point, a step of the equations a tick (control rate, not per sample): little CPU.

### 12. Knob moves that loop (a motion recorder)

SHRUB's REC records a knob as it is turned and plays the move back in a loop, a lane a knob, with the lane's length.
For Arctic Scream: hold REC (or a combination of it) and turn a knob, the move kept and looped over the pattern's length
(or longer: up to 64 bars, for a filter opening over minutes), a few lanes a track. Saved with the project; cleared
from SEQ's tools. Arctic Scream's step locks stay what they are; this is the hand's own slow move, as recorded.

### 13. Notes that spread themselves (voice steps)

SHRUB gives each new note the next of up to eight steps, each with its own pan and fine tune, round and round: a
chord spreads across the stereo field, every other note a hair apart. For Arctic Scream a SPREAD on the track (OFF,
2..8 steps; pan width and detune), made for held chords and DRONE's choir. Beside BORGA's drifting voices, not instead.

### 14. A CPU guard: a new note that would not fit takes a voice over softly

SHRUB watches its CPU; when a new note would not fit, it takes over a sounding voice (no click) instead of the audio
breaking up. Heavy sounds simply play fewer notes. For Arctic Scream: measure each block's time (as SYSTEM 2's CPU
does), and over a margin, steal the quietest or oldest voice with a short fade. A safety net for the heavy layers
(SHIMMER, GRAIN, four drones with RUOHCAT).

### 15. USB LEVEL: the speaker off while a computer listens

USB LEVEL (SYSTEM 3, 1.4) sets how loud the computer hears the FM-1. SHRUB adds a choice that quiets the speaker and
the jack while USB plays, so the sound is not heard twice when monitoring through the computer. For Arctic Scream: a
SPK OFF step on USB LEVEL (or a setting beside it).

### 16. The second core: load balancing

Both Adrift and SHRUB run on both of the chip's cores; ECHOFIELD renders half its grains on the second (see
`DEVELOPER.md`, "The second core"). Arctic Scream uses one. For the big overhaul: share the load, the tracks split
across the two cores (T1, T2 here; T3, T4 there) or the effects (SPACE, SHIMMER, GRAIN) moved over, the screen and
the main loop never waiting on the audio. Its headroom pays for 8, 11 and 12. Boot the core, share the buffers safely,
measure both (SYSTEM 2's CPU per core), and keep a fallback to one core if the second fails to start.

## From HADAL-1 (noted 2026-11-14)

[HADAL-1](https://github.com/sparky480v/hadal-1) (Polystellarflow, MPL-2.0, on fm1-base, after Charles Vestal's AMB-1):
generative dark ambient that plays itself, fifteen worlds and forty pictures. Its worlds, choirs and engine stay its
own; these six fit, written anew and credited in `LICENSING.md` when they land.

### 17. SOUND MODE: SPEAKER or HEADPHONES

HADAL-1 starts tuned for the FM-1's little speaker and opens up on headphones. For Arctic Scream a setting (SYSTEM):
SPEAKER, a gentle shelf that takes away the lows the speaker cannot play (they only make it rattle and eat the
headroom) and lifts the low mids a little so a drone still feels deep; HEADPHONES, as now, the whole range. The jack
and USB never get the speaker's curve.

### 18. MOTIF: a short tune that comes back, changed

HADAL-1's motif returns now and then, a little different each time. For JIEHKKI: a few notes from the SCALE, born
with the piece, coming back over the drone on one track every few minutes, each time a note moved, a step longer,
transposed by the root's move; DRIFT how much it changes. Something in a long piece to recognise.

### 19. Pictures that melt into each other

HADAL-1's pictures melt into the next. For Arctic Scream: GOVVA's screensaver and JAHKI's seasons crossfade from one
picture to the next (a dither dissolve over a few seconds, cell by cell, cheap on the 16-colour cells) instead of
changing at once.

### 20. SWELL: hold to build, let go to collapse

HADAL-1's swell grows while a button is held and collapses when let go; the mod wheel (CC 1) does it too. For Arctic
Scream's PERFORM layer (FX held): a SWELL trick, the level, SPACE's send and the filters rising together while held,
falling back over a breath when let go; CC 1 the same by hand.

### 21. Help on the screen, and a first-start guide

HADAL-1 explains each control on screen as it is used, and shows a short guide at its first start. For Arctic Scream:
a HELP setting (SYSTEM) that puts a short line under a knob's value as it turns ("BORGA: SLOW RANDOM WALKS"); and a
few pages at the very first start (turn PRESETS, hold a key, LFO three times for JIEHKKI), any key turning them. The
screen reader says them too.

### 22. MIDI out with roles

HADAL-1 sends what it plays out over USB, each part on its own channel. For Arctic Scream: JIEHKKI's four tracks
(and the MOTIF) out on their tracks' channels while SEQ MIDI OUT is on, so another synth, a DAW or a MIDI-to-CV box
can follow the piece; the season (JAHKI) as a CC.

## Memory: the reserve (noted 2026-11-14)

beta6: flash ~200 KB free, RAM (.data + .bss) 6.7 KB, the pool 1.5 KB. The biggest buffers: DELAY's line `dl_buf` 116
KB, the voices' scratch `vx_pool` 48 KB, GRAIN's `ge_buf` 44 KB, the screen `cv_px` 30 KB, PERFORM's `pf_buf` 26 KB.
When it gets tight (the user's choice): DELAY's line at half the sample rate (22 kHz, still 2.6 s; the echoes a little
darker, above ~10 kHz gone): 58 KB of the pool back. Not now. The moving pictures cost ~6 KB of flash and ~70 B of
RAM (the pictures themselves are there as stills anyway): kept.

## From Tekstuur and fm1-base (noted 2026-11-16)

### 23. The screen mirrored to a phone or tablet (fm1-base's protocol)

The FM-1's screen is tiny. fm1-base (Charles Vestal, MPL-2.0, `../fm1-base` to read) mirrors any app's screen over
USB-MIDI (`device/mirror.c`, `mirror = true`), and its firmwares (Tekstuur, CTL-1 and more) all speak the same protocol.
Arctic Scream speaks it too, so POLAR SIGNAL's iPhone/iPad app (`../polar-signal/MIRROR-DEVELOPER.md`) shows every one
of them with one decoder: SysEx in the update framing, cmd 0x50 on/off/refresh (a keep-alive within 6 s), 0x51 run-length
RGB565 rectangles, 0x52 fills, 0x53 the panel's state and lights, 0x54 the panel played from the host. Written anew from
the protocol, credited in `LICENSING.md`. Here the screen is `cv_px` (dirty rows are known), so the rows that changed go
out from the main loop, never the audio ISR, after the notes and clock in the USB ring. Bluetooth MIDI (and the mirror
over it) waits: fm1-base's BLE stack (Henri David's, from Optimist) is a far bigger step.

### 24. EVOLVE: a point that blends the four tracks and wanders (after Tekstuur)

Tekstuur's vector point mixes its four layers (a corner one layer, the middle all) and Evolve moves it by itself. Here:
the four tracks' levels from one point that drifts slowly (DRONE-like rates, minutes), so the mix keeps finding new
blends. Not built.

## From GR!MM 3.0 (noted 2026-11-30, after 2.2.0)

GR!MM 3.0 (2026-11-30) brought fixes already ported into 2.2.0 (`LICENSING.md`: the flash driver's waits, the VA
filter's rounding, whole chords, song mode's free tracks, the quiet saves). Two more of its features are worth taking,
after 2.2.0:

### 25. DRIVE MODE: MIX / SEND

In GR!MM 3.0 DRIVE became a send effect (each track's DRIVE send in MIXER 1, the DRIVE page's MIX the return). Old
projects sound different there: a DRIVE above 0 with every send at 0 goes silent. Here it would be a choice, not a
replacement: DRIVE MODE on the DRIVE page, **MIX** (as now, the default; every old project as it was) or **SEND** (only
the tracks sent to it are driven: a drone's bass driven, the pad clean). Needs a send per track in MIXER and a spare bit
or byte in the project for the mode and the sends (no record grows if spare bits are found, as GR!MM did).

### 26. SCALE MODE: MIX / SOLO

GR!MM 3.0's SCALE MODE (SCALE page, KNOB 4): MIX as now, one ROOT and SCALE for all; SOLO each track its own ROOT and
SCALE (or none): keys, REC, MIDI in, GRID NOTE, SEQ RANDOM / MUTATE, GENERATE, chord steps follow the track's own. Less
pressing for drones (mostly one key), and it touches the save format (GR!MM keeps the own scale in spare bits of the FM
patch and the track record, MODE in a spare project bit). Read GR!MM's `scale.c` and commits 8a7f5ea, 32c6aaa first.

### 27. GUOVSAGIS as HOME (noted 2026-11-30, after 2.2.0)

A SYSTEM setting, HOME: WAVES / NORDLYS. NORDLYS: HOME is GUOVSAGIS's strands while you play, the knob row at the bottom
gone; a knob turned shows its setting over the picture (LEVEL 84, CUTOFF, WARP, MORPH and the value) for 3-5 s, then
it fades out. WAVES: HOME as now.
