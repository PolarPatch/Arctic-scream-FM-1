<p align="center"><img src="docs/manual/banner.png" alt="Arctic Scream p0larpatch: the manual" width="100%"></p>

# Arctic Scream p0larpatch: the manual

**Version 2.0, for the M-VAVE FM-1.** Every picture here is the FM-1's own screen, taken from the firmware itself
(`tools/make_screens.py`).

> **Try it as you read:** the [demo](https://polarpatch.github.io/Arctic-scream-FM-1/) runs the same code in your
> browser. Every button and combo is also on one page in the
> [cheat sheet](https://polarpatch.github.io/Arctic-scream-FM-1/cheatsheet.html), and every page with its screen in the
> [visual manual](https://polarpatch.github.io/Arctic-scream-FM-1/manual.html) ([PDF](docs/manual/arctic-scream-manual.pdf)).

| | |
|---|---|
| [01 · The basics](#01--the-basics) | [07 · Sequencer](#07--sequencer-seq-play-rec) |
| [02 · HOME](#02--home) | [08 · Slots, sounds and songs](#08--slots-sounds-and-songs-save-glo) |
| [03 · Sources: EDIT](#03--sources-edit) | [09 · Destroy: FX](#09--destroy-fx) |
| [04 · DRONE and JIEHKKI](#04--drone-a-sound-that-lives-on-its-own) | [10 · Perform: hold FX](#10--perform-hold-fx) |
| [05 · ENV and LFO](#05--env-and-lfo) | [11 · System: hold HOME](#11--system-hold-home) |
| [06 · Scales, chords, arpeggiator](#06--scales-chords-and-the-arpeggiator-sel-arp) | [12 · Factory sounds](#12--factory-sounds) · [13 · Combos](#13--combos-at-a-glance) · [14 · Editor and demo](#14--the-editor-and-the-demo) |

---

## 01 · The basics

<img src="docs/manual/screens/boot.png" alt="The boot screen: ARCTIC SCREAM, glitched as on the banner" width="300" align="right">

Arctic Scream has **four tracks, T1–T4**. Each track plays its own sound, has its own sequence and goes through the
shared effects. **Six voices** are shared by all four. When the FM-1 is working hard (new in 2.1), a new note takes over
the quietest note that is already fading out instead of adding one more, so heavy sounds play a little fewer notes
rather than stutter. If it is still too much, a note is let go and the header says `CPU FULL: NOTE DROPPED`.

The four tracks start on DEEP's four drones (new in 2.2.1): **SARVVIS, GODDI, LUOVOS and EALLU** on T1 to T4. Press
**PLAY** and all four sound at once; or press a low key and let it drone. (ICE WRAITH, the howling start of older
versions, is one turn of PRESETS back from SARVVIS.)

| Control | What it does |
|---|---|
| **ALGORITHM** | Picks the track (T1–T4). Every page shows that track. |
| **PRESETS** | Loads the next or previous sound into the track. On the sequencer pages: the tempo. |
| **SELECT** | On HOME: the tempo. On the sequencer: the cursor. |
| **KNOB 1–4** | The four values along the bottom of the screen, on every page. |
| **MASTER** | Volume. Since 2.0 it is louder through its range (half way about 9 dB under the top, where it was 18) and the output is 3 dB stronger. |
| **OCT− / OCT+** | Octave down and up. In save menus: back and confirm. |
| **Keys** | Play the track. The first white key is **F2**: everything sits an octave down, for drones. |

- **Pages:** tap a button for its first page, again for the next. The header shows where you are, e.g. `FX > DELAY`.
  Many buttons do more when **held** while you press a key or turn a knob (see [13 · Combos](#13--combos-at-a-glance)).
- **Knobs speed up:** turn slowly for fine steps, fast to sweep.
- **LATCH ON:** a key starts its note, the same key again stops it. **Hold SEL + OCT+** switches the selected track's
  LATCH on or off from any page (off lets go of all its latched notes). The keys of latched and arpeggiated notes stay
  lit, and their lights follow OCT− and OCT+.
- **Saving is automatic.** When the sequencer is stopped and everything is silent, your work saves itself, and it comes
  back at power-on as you left it. A latched drone never goes silent: the header says `SAVES WHEN SILENT`, and it saves
  when you let it fall quiet (since 2.1.1; before, it saved anyway after 30 seconds, with a glitch in the sound).
  Since 2.2.0 it also waits for the effects' tails: the output must be quiet (below −60 dB) for a second, or your hands
  at rest for a minute (an endless reverb or FREEZE). A save that has to happen while something sounds fades the sound
  out and back in around it, and the header says `SAVING`. To
  keep a change under a drone that you will switch off, save a slot. Turning JIEHKKI's START to or from ALWAYS saves
  at once.
- **Saves you ask for happen at once** (since 1.5): a slot saved with SAVE + keys 5–8 or on PROJECTS, a sound saved on
  SOUNDS. If something is sounding it fades out for a moment and back in. While the sequencer plays they wait for STOP.
- **Undo:** hold **EDIT** and press **OCT−**; **OCT+** redoes.

<br clear="right">

---

## 02 · HOME

<img src="docs/manual/screens/home.png" alt="HOME: T1's wave glowing, ICE WRAITH, 120 BPM" width="360" align="right">

Each track's wave glows on HOME as it plays, under a starry sky. The header shows the track, its sound and the tempo.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| BORGA | CUTOFF | WARP | DIST (DISTANCE) |

- **BORGA (on HOME from 2.2.1):** the same knob as on DRONE (LFO twice): four slow random walks move the filter, the source's shape, its most natural knob and the reverb's distance, so a held sound lives by itself and never repeats. At 0 nothing moves. The track's volume is MIXER 1's LEVEL.
- **CUTOFF:** the track filter at the end of the track, for every source (its RESONANCE is on MIXER 2).
- **WARP:** eight layers that come in one after another as you turn it, so the sound grows smoothly from still to wild: the voices drift apart like a choir; the filter breathes open; the source's knobs wander; the source is pushed the way DRONE's storm pushes it; a slow vibrato; more resonance and wider sweeps; the voices pull far apart and wander faster; at the top a tape's flutter and a sagging pitch. Nothing jumps and nothing goes silent.
- **DISTANCE (new in 2.2.1):** pushes the track back into the room. Its direct sound goes down (to 45 % at the top), more of it goes into SPACE and DELAY, and its filter grows darker, as a sound far off loses its top. The first half of the knob is subtle, the second half moves it far away. At 0 nothing changes. Saved with the project. (After FM1 Dark's Distance.)
- **MORPH** has moved to the SOURCE page (EDIT), KNOB 3.
- While WARP or MORPH is up, the track's level is held where it was, so neither makes it suddenly louder or quieter; both sit on top of the knobs (the knobs themselves never move) and are saved with the project.

**A picture for every sound (new in 2.1).** Turn PRESETS and HOME shows the sound's picture for a moment (2.1: the
picture alone, the name is in the header). Each of the 28 factory sounds has a picture of its own: the aurora
for POLAR NIGHT, a fjord for DEEP FJORD, a glacier for GLACIER PAD, painted houses under the mountain for SVALBARD CELLO, three standing stones for III, and so on. Your own
sounds show their category's. With **PICTURE** on SYSTEM 3 set to `SKY`, the selected
track's picture stays on HOME as its sky, dimmed under the waves; `OFF` shows none.

**The pictures move (new in 2.1).** The card and the sky are not still: the aurora's curtains breathe and sway, snow
drifts down, stars twinkle over the dark, water ripples and glitters under the moon and the midnight sun, the hut's
window flickers, the station's light blinks, the lighthouse's beam turns, a figure fades into the snowstorm and back,
icicles drip, bubbles rise under the ice. No video is stored: the FM-1 moves the picture itself, a little at a time.

Press **HOME** again for the mixers. MIXER 1 draws each track as a curtain of standing ribbons, MIXER 2 as a ribbon
across the stereo field.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|
| MIXER 1 | LEVEL | DLY SEND | REV SEND | GRAIN SEND |
| MIXER 2 | PAN | TYPE | POS | RESONANCE |

- **TYPE** (MIXER 2): the track filter is a low-pass (`LP`), high-pass (`HP`) or band-pass (`BP`). `LP` open (CUTOFF at the top) or `HP` open (CUTOFF at the bottom) means no filtering. A band-pass is gentle at RESONANCE 0 and narrows as you turn it up.
- **POS** (MIXER 2): `PRE`: the effect sends hear the filtered sound (as before 1.3). `POST`: only the track's dry sound is filtered; GRAIN, DELAY and SPACE hear it unfiltered (a dark track with a bright reverb, say).

### DRIFT: the mix moving by itself (new in 2.1.9)

Press **HOME** a fourth time for **DRIFT**: an ambient mixer that slowly rearranges the tracks while they play, so a
drone never settles. Every so often it deals a new mix: one sounding track near full, the others somewhere under it,
and now and then one left almost alone with the others far off. The levels always glide there over several seconds,
never in a step. The page draws the four tracks where they are in the stereo field now, each as tall and bright as its
level. (After TheGrizard's After Images and its DRIFT; written anew for Arctic Scream.)

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|
| DRIFT | AMOUNT | PACE | WANDER | DISTANCE |

- **AMOUNT:** how far the levels wander. `OFF` (0, the start): the mix stays exactly as you set it. At 100 % a track can
  sink to about -16 dB, or -26 dB while another plays almost alone.
- **PACE:** how often a new mix comes, from about every 2 minutes (0 %) to about every 15 seconds (100 %).
- **WANDER:** how far each track walks round the stereo field from its PAN, a new place every 5 to 15 seconds.
- **DISTANCE:** a track fading goes into the distance, not only quieter: more of it into SPACE (up to +64 on its REV
  SEND) and its track filter darker (`LP`; `HP`: thinner).
- T1 is the ground: it never fades below about -4 dB and walks only half as far.
- Only tracks you can hear take the top of the mix. One track sounding alone stays full.
- With a JIEHKKI piece playing, its own moves in the mix and DRIFT's add up.
- Turn AMOUNT back to `OFF` and everything glides back to as set within half a minute.
- DRIFT's four knobs are saved with the project.

<br clear="right">
<p align="center"><img src="docs/manual/screens/mixer.png" alt="MIXER 1" width="300"></p>

---

## 03 · Sources: EDIT

**EDIT** opens the track's **SOUND** page (the source's four knobs), then **SOURCE**. An FM track has two more pages
(FM ALGO, FM OP), and a Holvut track one: **LOOP**, between SOUND and SOURCE.

| SOUND: Holvut | SOURCE |
|---|---|
| <img src="docs/manual/screens/holvut.png" alt="Holvut's SOUND page: the loop howling" width="320"> | <img src="docs/manual/screens/source.png" alt="The SOURCE page" width="320"> |

**SOURCE:** KNOB 1 picks the source, KNOB 2 sets LATCH, KNOB 3 is **MORPH** (on HOME before 2.2.1): one knob through all four of the source's knobs at once (on PHYS: STRUCTURE, DAMP and BOW; the stepped ones, such as MODEL, stay as set), on a path of its own for each track and source, always the same, with a slow wandering around it that grows as you turn it up. At 0 the sound is as set.

| Source | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 | What it is |
|---|---|---|---|---|---|
| **Holvut** | FEEDBACK | BODY | DAMP | DRIVE | A feedback loop that howls by itself |
| **VA** | WAVE | DETUNE | CUTOFF | RESONANCE | Virtual analog: saw, square, supersaw |
| **FM** | PATCH | BRIGHT | DECAY | DETUNE | Six operators, 32 algorithms, its own patch |
| **SAMPLE** | SLOT | START | LENGTH | REVERSE | Your own WAVs in four slots, played as a loop |
| **VOICE** | VOWEL | SHIFT | BUZZ | BREATH | A singing formant voice |
| **PHYS** | MODEL | STRUCTURE | DAMP | BOW | Bowed and struck strings, bars, plates, membranes |
| **PHASE** | WAVE | WAVE2 | DCW | DETUNE | Phase distortion |
| **Biegga** | GUST | HOWL | TONE | SNOW | The wind: noise singing at the note (new in 2.0) |
| **Jiekna** | STRIKE | RING | HOLLOW | BRITTLE | Ice that sings when struck or bowed: a loop tuned to the note (new in 2.1) |
| **Luovos boazu** | DEPTH | COUPLE | DRIFT | TONE | A deep, calm drone from below: four sines playing into each other (new in 2.1.6); past DARK RUB, CELL: the keys wake them one by one (new in 2.2.0) |

### Holvut, the feedback voice

*Holvut* is North Sami for "to howl". A string and a resonant body sit inside a loop with saturation, filters and
diffusion. Nothing is struck.

- **Below the threshold the loop sleeps.** Past it, at about two thirds of FEEDBACK, it wakes, grows out of silence
  and howls by itself. The screen says `THE LOOP: ASLEEP` or `HOWLING`.
- **Each key sends a burst into the loop**, so a note played near the threshold sets it off.
- **FEEDBACK** wakes it, **BODY** bends it, **DAMP** turns the scream into a growl, **DRIVE** tears it.
- **BODY** runs from ~1 to ~92 ms. Past 100 it goes faster, to slow, beating howls, and past 115 to slow pulses.
- **Overblow:** turn **FEEDBACK** all the way up (its last steps, 120–127) and the howl leaps up the note's overtones
  and screams higher.
- **Pressure:** play from a MIDI keyboard with aftertouch and press harder: the note feeds back more, then overblows.
  Ease off and it falls back.
- Its four aurora ribbons move with the knobs.
- **III** is a horrorscape: three Holvut voices in a CLUSTER chord, a semitone rubbing in it, dark and slowly waking.
  Hold a key around C4. Turn **DAMP** down to let it scream, **BODY** to bend it, **FEEDBACK** to wake or calm it.
  Step by step: [how to play III](docs/iii/iii_en.md).

### Holvut's LOOP page (new in 1.4)

<img src="docs/manual/screens/loop.png" alt="Holvut's LOOP page: GATE, BLOOM and LOWCUT turned up" width="300" align="right">

Press **EDIT** again on a Holvut track: **SOUND → LOOP → SOURCE**. Four knobs on the loop itself; all four at `OFF` (0)
sound as before 1.4. They are saved with the sound and the project.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| GATE | BLOOM | LOWCUT (~70 Hz – ~1.9 kHz) | EXCITE |

- **GATE:** when you let go of the key, the loop stops feeding itself. All the way up it dies into its own tail; in
  between it fades but lingers. At `OFF` the howl goes on through the release as before.
- **BLOOM:** what GRAIN, DELAY and SPACE add to the mix goes back into the loop: an FX loop inside the feedback. Turn up
  a track's sends and the scream grows inside its own echoes and reverb.
- **LOWCUT:** a high-pass inside the loop. The howl thins and climbs; with DAMP it leaves a band that screams.
- **EXCITE:** the track's sample (SAMPLE's SLOT, START and LENGTH, looped) is fed into the string, so your own sound
  wakes and colours the howl. The slab shows the slot, `S2 45%`, or `EMPTY` when that slot has no sample. Set it on
  the SAMPLE source first, then switch the track back to Holvut.
- Each knob is a ribbon on the screen: GATE's tail fades out, BLOOM's echoes appear around it, LOWCUT takes the slow
  swell out of its ribbon, EXCITE throws sparks along it.

<br clear="right">

### Biegga, the wind (new in 2.0)

<img src="docs/manual/screens/biegga.png" alt="Biegga's SOUND page: the wind's streaks, its whistle and the snow" width="300" align="right">

*Biegga* is North Sami for "wind" (and the same word in Lule Sami). Noise is shaped into wind over the tundra: two
narrow bands at the note and its octave sing like wind in a gap, a broad rush blows under them, and gusts swell and
drop the whole sound. The note sets the howl's pitch, so a chord of Biegga is a chord the wind sings.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| GUST | HOWL | TONE (~150 Hz – ~10 kHz) | SNOW |

- **GUST:** how hard and how often it gusts. At 0 a steady wind; all the way up, gusts every second or so, from a lull
  to full, and the howl bends up as they blow.
- **HOWL:** the howl's share and how narrow it sings: a breath of rush at 0, a whistle at the top.
- **TONE:** the rush, from a far storm to snow hissing past.
- **SNOW:** grains of snow ticking on the ice.
- It costs about as much as VA, half of Holvut. DRONE's BORGA moves GUST, HOWL and TONE.
- The factory sound **BIEGGA** (TEXTURE) holds its note, gusts, and its storm rises over 4 bars.

<br clear="right">

### Jiekna, the singing ice (new in 2.1)

<img src="docs/manual/screens/jiekna.png" alt="Jiekna's SOUND page: a standing wave on the ice, a strike's spark, the bow" width="300" align="right">

*Jiekŋa* is North Sami for "ice" (on the screen without its ŋ: JIEKNA). A short burst of noise, or a soft bow of it, is
played into a loop tuned to the note, and the loop rings: ice that sings when it is struck or bowed, glass rubbed at
the rim, a stone skimming the frozen lake, a frozen string.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| STRIKE (BOWED .. STRUCK) | RING | HOLLOW (STRING .. PIPE) | BRITTLE |

- **STRIKE:** at the bottom a bow, soft noise all along the note; at the top a strike, a burst at its start that is
  gone in a few milliseconds; between them both.
- **RING:** how long it sings: a knock at 0, seconds in the middle, and at the top (`ENDLESS`) it sings on by itself,
  an endless drone of ice, held in so it never clips.
- **HOLLOW:** the lower half a string, every harmonic; the upper half a pipe, the loop turned over, only the odd
  harmonics: the hollow tone of ice over water. Within each half, darker to brighter.
- **BRITTLE:** pulls its overtones apart, from a clean string to glass, a bell, a bar of metal.
- It is about as light as Biegga. DRONE's BORGA moves STRIKE, RING and BRITTLE. ENV 2's LOOP on a bowed Jiekna makes it
  swell and fade like breath on glass.
- The idea, a burst played into a loop tuned to the note, comes from Romain Guy's Adrift; written anew for the ice.

### Luovos boazu, the drone from below (new in 2.1.6)

<img src="docs/manual/screens/luovos.png" alt="Luovos boazu's SOUND page: four waves, the deepest lowest, bending into each other" width="300" align="right">

*Luovos boazu* is North Sami for a free reindeer: one that roams loose, not tied, not gathered into the fences with the
herd. Where Holvut howls and screams, Luovos boazu goes deep and stays calm: four sine generators, at the note and
below it, each pulled a little by the one beside it, each drifting and breathing on its own, so the sound slowly turns
over by itself.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| DEPTH | COUPLE (PURE ..) | DRIFT | TONE |

- **DEPTH:** how far down it reaches. `UNISON` all four at the note (a slow chorus); `SUB, FIFTH` an octave under and
  a fifth over; `TWO SUBS` two octaves under; `DARK RUB` two octaves under and a minor second over the note, the dark
  friction of a cluster. Between them the generators glide. Past DARK RUB: CELL (below). Nothing goes below ~22 Hz: a generator that would, plays an
  octave up.
- **COUPLE:** at `PURE` four clean sines; turned up, each generator bends the next one's phase, and the sound grows
  warmer and rougher, a growl from below. It never runs away into a howl: the bend is bounded.
- **DRIFT:** each generator wanders slowly in pitch (up to ~12 cents) and breathes in level, each at its own pace
  (10 to 25 s round).
- **TONE:** two gentle low-passes, from a far rumble (~190 Hz) to open (~6 kHz).
- Three factory sounds (DRONE, after ICE WRAITH): **SARVVIS** (a reindeer bull: two octaves under, warm, a slow swell), **GODDI**
  (the wild reindeer: the dark rub, COUPLE drifting) and **LUOVOS** (loose, roaming free: an octave under and a fifth over,
  purer, its TONE opening and closing). The names are North Sami (sanit.oahpa.no). Hold one low note, LATCH on, and leave it.
- **CELL (new in 2.2.0):** turn DEPTH past DARK RUB for `CELL`, `CELL SUB` and `CELL 2 SUBS`. Now the four
  generators are one instrument you play:
  - The first key is the **anchor**: one generator at the note (`CELL`), an octave under it (`CELL SUB`) or two
    (`CELL 2 SUBS`). The other three are silent.
  - Every key after it, while the anchor is held or latched, **wakes the next generator** at its own note: it glides
    there, swells up as hard as you struck the key, then settles a little. A fourth key takes over the one woken
    longest ago.
  - Let a key go and only its generator fades away, over the track's RELEASE; the rest sound on. Let the anchor go and
    all of it goes.
  - COUPLE bends each generator by the one before it, as loud as that one sounds, so the rough intervals to the anchor
    (a minor second, a tritone) rub and growl by themselves, and the fifths and octaves stay clean.
  - With LATCH on: tap the anchor, then tap keys to wake and silence the herd above it.
  - The screen shows the anchor's wave and each woken generator at its note, as bright as it sounds.
  - A new factory sound, **EALLU** (North Sami: a reindeer herd): CELL SUB with LATCH on.
- DRONE's BORGA moves COUPLE, DRIFT and TONE; DEPTH stays where you set it.
- The idea, coupled oscillators that pull on each other and drift apart, comes from the DRONE engine in bonszaimusic's
  [Caravel](https://github.com/bonszaimusic/caravel) firmware (itself after the LYRA-8), and CELL from its drone cells;
  written anew, none of its code.

<br clear="right">

### The other sources

<img src="docs/manual/screens/va.png" alt="VA's SOUND page: the saw wave" width="300" align="right">

- **SAMPLE:** the four slots are yours: load WAVs from the [editor](#14--the-editor-and-the-demo). An empty slot is
  silent. No samples are built in, and samples already on your FM-1 stay.
- **PHYS:** STRUCTURE and BOW change meaning with the model; the screen shows the current name.

<br clear="right">

**FM tracks:** EDIT steps **SOUND → FM ALGO → FM OP → SOURCE**. The screen draws how the six operators are wired:
carriers (the ones you hear) outlined, modulators filled, the selected one lit.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|
| FM ALGO | ALGO (1–32) | FEEDBACK | OP (1–6) | FINE |
| FM OP | RATIO | LEVEL | ATTACK | DECAY |

| FM ALGO | FM OP |
|---|---|
| <img src="docs/manual/screens/fm-algo.png" alt="FM ALGO" width="320"> | <img src="docs/manual/screens/fm-op.png" alt="FM OP" width="320"> |

---

## 04 · DRONE: a sound that lives on its own

<img src="docs/manual/screens/drone.png" alt="DRONE: BORGA 100 %, the storm rising over 32 bars" width="360" align="right">

**Press LFO twice.** DRONE makes a held sound move by itself, slowly, and never the same way twice. The knobs have
North Sami names.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| **BORGA** (snowdrift) | **STOARBMA** (storm) | **GOHCCÁT** (to wake) | LATCH |

- **BORGA, 0–100 %:** four slow random walks move the filter, the source's shape, its most natural knob (on Holvut:
  FEEDBACK, around the threshold) and the reverb's distance. Each voice drifts a few cents and breathes, so a held
  chord sounds like a choir.
- **STOARBMA, 0–100 %:** the tension. It opens the filter, raises resonance and drive, spreads the voices and makes the
  walks deeper and faster.
- **GOHCCÁT, OFF or 1–32 bars:** how long the storm takes to rise, in tempo. A drone woken from silence starts calm
  and builds.
- **At 0 % nothing is added.** The settings are saved with the sound. The seven Holvut presets start with BORGA on.
- The screen draws the four walks as aurora ribbons and the storm as a bar with its target.

<br clear="right">

### JIEHKKI: a piece that plays itself (new in 2.0)

<img src="docs/manual/screens/jiehkki.png" alt="JIEHKKI: a 15 minute piece playing its own notes, 14:20 left" width="360" align="right">

**Press LFO a third time.** *Jiehkki* is North Sami for "glacier". Set how long, turn START on, and the FM-1 plays a
whole piece by itself, moving as slowly as a glacier, and then dies out.

**Or just press PLAY (new in 2.2.1).** With nothing in the sequencer, PLAY holds one note on each of the four
tracks: four drones at once, each on its own track, so turn ALGORITHM and shape each one by itself. From power-on (and
after NEW) they are DEEP's four, SARVVIS, GODDI, LUOVOS and EALLU; sounds you picked yourself are kept and play all the
same. PLAY lights up while they sound; PLAY again lets them go. Nothing sits under 55 Hz. A project saved by an older
version, with one sound on all four tracks, gets DEEP's four first. With notes in a pattern, or following a clock or
Link, PLAY plays the sequencer as ever.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| LENGTH | DRIFT | **RUOHČAT** (to creak) | START |

- **LENGTH:** 5, 10, 15, 25, 30 or 60 minutes, 2, 4 or 8 hours (new in 2.1: all night, to sleep by), or ENDLESS.
- **START:** OFF, ON, or **ALWAYS** (new in 2.1): on now, and again every time the FM-1 is switched on, a new piece
  each time: Arctic Scream wakes up playing. ALWAYS is saved with the project (and stays after a piece has ended,
  ready for the next power-on); turn START to OFF to stop it.
- **START with nothing playing:** it plays its own notes, one on each track, from the SCALE: the root low on T1, its
  fifth on T2, a third and a fifth or second over them on T3 and T4 (SCALE OFF: natural minor). The tracks play the
  sounds you have on them, so pick four drones first. T1 starts at once and the others come in one after another, 5 to
  12 seconds apart. You hear it from the first seconds; it is at full level after 10 to 30 seconds.
- **START with notes playing** (held, latched, the sequencer): it takes them as they are and moves only the mix.
- **DRIFT, 0–100 %:** how much moves. Its own notes step through the scale (every few minutes at 1 %, every half minute
  at 100 %), the root goes to its fourth or fifth and home again, a track rests for a while and comes back, the
  filters open over the first minutes and close again as it dies out. In the opening (a sixth of LENGTH, four minutes
  at most) the notes move twice as often. **At 0 nothing moves**: the piece only rises and dies out. That is a
  sleep timer: play your drone, set LENGTH, DRIFT 0, START.
- **The end:** over its last fifth (one to eight minutes) everything fades out. **Its dusk (new in 2.1):** in that
  last fifth the notes move half as often, the mix stops changing, and its own tracks go one by one, the highest
  first: T4 a quarter of the way in, T3 at half, T2 at three quarters, each let go into the reverb's tail, until T1's
  low note fades alone. Then the notes are let go, the
  sequencer and GENERATE stop, the screen goes dark, and the FM-1 stays silent until you touch it (a key, a button, a
  knob or a MIDI note). The first touch only wakes it, as with SCREEN OFF.
- **MOTIF (new in 2.1):** with its own notes, a piece is born with a few notes of its own (three to five, from the
  SCALE), heard now and then high over the drone with T4's sound: the first after its opening, then every two to six
  minutes (more often with DRIFT up), each time a little changed, a note moved a step, now and then one more or one
  less. Something to recognise in a long piece. Never in its dusk.
- **START OFF** before the end: its own notes are let go and the mix is as you set it.
- **RUOHČAT, 0–100 %:** the ice around the drone: cracks, drips and a deep boom now and then, each one different, in
  the mix and the reverb. At 1 % about one a minute; at 100 % a storm of them. It plays whenever it is up, the piece
  running or not.
- **The ice answers (new in 2.1).** While RUOHČAT is up, the ice listens: a note you play (a key or MIDI, not the
  sequencer's) may come back a few seconds later from far off in the ice, an octave up, a bell of ice deep in the
  reverb. A quarter of your notes at 1 %, most of them at 100 %; one answer at a time.
- **The ice holds its breath (new in 2.1).** While RUOHČAT is up, now and then the reverb's tail is held still for 3 to
  10 seconds, as SIZE's INF holds it, the tracks playing on over it, then let go to die away as SIZE says. About every
  minute and a half at 1 %, every 20 seconds at 100 %. SIZE itself is never changed; with SIZE at INF or SPACE's MIX
  at 0 it does nothing.
- **The keys show it (new in 2.1).** While no layer is held, the keys light the piece's own notes (every track's that
  falls on the keyboard), and RUOHČAT's sounds flash across them: a crack lights a few keys side by side, a drip a high
  key, a boom the lowest three, the ice's answer the key of its note.
- The screen draws the piece as a glacier: its height is the sound, the part played lit, now a white line; under it
  each track's presence and its note. A crack flashes on the ice when RUOHČAT sounds.
- LENGTH, DRIFT and RUOHČAT are saved with the project; START only when it is ALWAYS.

<br clear="right">

### RUOHČAT with your own samples (new in 2.0)

<img src="docs/manual/screens/ruohcat.png" alt="RUOHCAT: the four sample slots as strips of ice, a sample playing" width="300" align="right">

**Press LFO a fourth time.** RUOHČAT can play your own samples among the ice's sounds: a joik heard far off over the
drone, water, wind. Load WAVs into the four sample slots with the [editor](#14--the-editor-and-the-demo) first.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| AMOUNT | SAMPLE | SHARE | VARY |

- **AMOUNT** is RUOHČAT's knob on JIEHKKI, the same setting: how often.
- **SAMPLE:** OFF, SLOT 1 to 4, or ALL (any slot that holds a sample).
- **SHARE, 0–100 %:** how many of its sounds are your samples. 100 %: only the samples.
- **VARY, 0–100 %:** at 0 a sample plays whole, from its start, as recorded. Turned up, it starts further in, plays
  shorter, and now and then a fourth, a fifth or an octave down or up.
- A sample fades in over 20 ms and out over its last 100 ms, panned, with some of it in the reverb. Two play at once
  at most.
- A slot holds 6.6 seconds (22 kHz, mono). SAMPLE, SHARE and VARY are saved with the project.
- The screen shows the four slots as strips of ice, as long as their samples; the ones SAMPLE plays are lit, and a
  white line runs along a sample while it plays.

<br clear="right">

### JAHKI: the Arctic's year (new in 2.1)

<img src="docs/manual/screens/jahki.png" alt="JAHKI: GEASSI, the midnight sun, the year as a band of eight seasons" width="360" align="right">

**Press LFO a fifth time.** *Jahki* is North Sami for "year". In the Sami year there are eight seasons, each named for
how the weather and the land behave. JAHKI lets that year turn slowly under the music, every season leaning the sound
a little: the polar night darker with a longer reverb, the midnight sun bright and open with more SHIMMER, the autumn
fog lower and duller.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| YEAR | SEASON | DEPTH | SKY |

- **YEAR:** how long a whole year takes: 8 or 24 minutes, 1, 2, 8 or 24 hours. **STILL** keeps the season where it is.
- **SEASON:** where the year is now; turn it to go there. The seasons, in order: **DALVI** winter (the polar night),
  **GIDDADALVI** spring-winter (crust and glare), **GIDDA** spring, **GIDDAGEASSI** early summer, **GEASSI** summer
  (the midnight sun), **CAKCAGEASSI** late summer, **CAKCA** autumn (rain and fog), **CAKCADALVI** early winter. (On
  the screen without their letters đ and č: *giđđa*, *čakča*.)
- **DEPTH, 0–100 %:** how far the seasons lean the sound. What leans: the tracks' filters, SPACE's SIZE (a longer or
  shorter tail than SIZE says) and SHIMMER (more or less of what you set; 0 stays 0). Between two seasons, between
  their leans. **At 0 nothing changes**: the year only turns. The knobs themselves never move.
- **SKY:** ON: the screensaver (SCREEN OFF's GOVVA or GUOVSSAHAS) shows the season's picture, as it does whenever
  DEPTH is above 0. HOME itself keeps its stars.
- The screen shows the season's picture, the year as a band of its eight seasons with a line where it is now, and
  what it leans: CUT (the filters), SPACE (SIZE's steps) and SHIM (SHIMMER, % of what you set).
- YEAR, DEPTH, SKY and the season are saved with the project. The season is saved when the project is saved anyway
  (or when you turn SEASON): the year moving on never writes the flash by itself.
- The season names are from Giellatekno's North Sami dictionaries ([satni.uit.no](https://satni.uit.no)).

<br clear="right">

### TIDE: the music ebbing, and GUARD (new in 2.1.4)

**Press LFO a sixth time.** Left to play for a long while, the whole sound can ebb now and then: down slowly, far
down, for a few minutes, and back again, a little quicker than it left. GUARD is a slow hand on the level that keeps a
swell from towering over the music around it.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| TIDE | DEPTH | GUARD | NOW |

- **TIDE:** `OFF` (the start), `RARE` (an ebb every 40 to 70 minutes), `SOMETIMES` (every 15 to 30) or `OFTEN` (every
  5 to 10). An ebb goes down at 0.15 dB a second, stays out one to three minutes, and comes back at 0.3 dB a second.
- **DEPTH, 0–100 %:** how far an ebb goes. 100 % is 36 dB down, all but silent; 70 % (the start) about 25 dB.
- **GUARD, 0–100 %:** listens to the last two seconds against the music's longer level. When a swell, a stacked chord
  or a rising howl gets more than 2 dB over it, GUARD takes the excess off at its share, slowly: in at 1 dB a second,
  out at 0.3. It only ever holds down (12 dB at most), never lifts, and a sound that stays becomes the music's level
  within about half a minute. 0 (the start) is off.
- **NOW:** `IN` or `OUT`, where the tide is. Turn it to OUT for an ebb now, to IN to bring it back now.
- The screen shows the sea with its surface at the tide's level, what the tide is doing, when the next ebb is due and
  how much GUARD is holding down.
- Both act on the whole sound (the speaker, the jack and the USB recording), effects' tails included. With TIDE OFF and
  GUARD at 0 the sound is exactly as before. TIDE, DEPTH and GUARD are saved with the project.

---

## 05 · ENV and LFO

| ENV | LFO |
|---|---|
| <img src="docs/manual/screens/env.png" alt="ENV: the envelope as a ribbon" width="320"> | <img src="docs/manual/screens/lfo.png" alt="LFO: the shape as a ribbon" width="320"> |

**ENV** (per track): how each note starts and ends. The envelope hangs as a curtain, each stage in its colour.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| ATTACK (~1 ms – 10 s) | DECAY (~10 ms – 10 s) | SUSTAIN (40 % to start) | RELEASE (~10 ms – 20 s) |

Since 2.0 the attack swells instead of ramping: a note stays faint for most of a long ATTACK and blooms at the end
(half way through it is 18 dB down, where it used to be 6), so a key flows in like a drone.

<img src="docs/manual/screens/env2.png" alt="ENV 2: LOOP BREATHE, the envelope going round, and the four voice steps across the stereo field" width="300" align="right">

**ENV 2** (new in 2.1, **press ENV again**): the envelope that goes round, a note's wait, and the notes spread out.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| LOOP (OFF, PULSE, BREATHE) | ONSET (0 – 8 s) | SPREAD (0 – 100 %) | DETUNE (0 – 100 %) |

- **LOOP:** while a note is held, the envelope goes round by itself. **PULSE** rises over ATTACK and falls over DECAY
  to almost nothing, again and again: a slow pulse, a breath of wind. **BREATHE** falls to SUSTAIN and rises again: a
  drone that breathes. ATTACK and DECAY set how slowly.
- **ONSET:** each note waits this long before it sounds. Set the four tracks to different ONSETs and one chord comes in
  track by track. A note let go while it waits still plays, as long as it was held.
- **SPREAD:** each new note takes the next of four places in the stereo field, left, right, then nearer the middle,
  round and round, so a chord opens up across the stereo field. 0: all in the middle, as before.
- **DETUNE:** each of those four places a little out of tune, up to about 24 cents, every other note up and down.
  With SPREAD, a held chord becomes a wide choir.
- The picture: the envelope over a few seconds (its wait, LOOP's turns), and under it the four places, the next one lit.
- ENV 2 is the track's and is saved with the project and the slots, not with a sound.

<br clear="right">

**LFO** (per track): slow movement. It never restarts with a note, so drones keep breathing.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| RATE (60 s a cycle – 20 Hz) | DEPTH (0 = off) | DESTINATION | SHAPE |

- **Destinations:** PITCH, VOLUME, PAN, the source's four knobs by name, REV SEND, GRAIN SEND, the track's CUTOFF.
- **Shapes:** SINE, TRIANGLE, SAW UP, SAW DOWN, SQUARE, RANDOM, DRIFT, **CHAOS** (new in 2.1).
- **CHAOS:** a strange attractor (Lorenz's), each track its own. It moves smoothly and never repeats: it circles on one
  side for a while, then flips to the other, never the same way twice. RATE sets its speed (a cycle is about one turn).
  Slow, on CUTOFF or a source's knob, it is movement for a drone that never sounds like a loop.
- **VOLUME swings around the track's VOLUME**, so a track at VOLUME 0 still sounds on the LFO's peaks. To silence a
  track, mute it (**hold GLO + keys 1–4**). A square wave on VOLUME at a fast RATE (~6 Hz) is a tremolo-picked guitar.

---

## 06 · Scales, chords and the arpeggiator: SEL, ARP

| SCALE | CHORD |
|---|---|
| <img src="docs/manual/screens/scale.png" alt="SEL > SCALE: C HORROR" width="320"> | <img src="docs/manual/screens/chord.png" alt="SEL > CHORD" width="320"> |

**SEL** opens **SCALE → CHORD**. **Hold SEL** (and let go) for chord mode on or off: one key, a whole chord.

| Page | KNOB 1 | KNOB 2 | KNOB 3 |
|---|---|---|---|
| SCALE | ROOT (C–B) | SCALE | **ŠUOKŊA** (the tuning) |
| CHORD | CHORD TYPE | VOICING | |

- **SCALE**, shared by all tracks: OFF and fourteen scales, the last of them **HORROR**: close semitones, every note
  wrong in the right way. With a scale set, keys, MIDI and recordings snap to it.
- **ŠUOKŊA** (new in 2.0; North Sami for a tone and its sound, `SUOKNA` on the screen): how the notes are tuned
  from ROOT up, for every source. `EQUAL` as ever. `JUST`: pure thirds and fifths, so a held chord stands still instead
  of beating. `PYTHAG`: pure fifths, bright and open. `HARMONIC`: the notes of the harmonic series over ROOT, with the
  7th, 11th and 13th harmonics far from the keys' notes: old, strange colours for a drone. Set ROOT to your drone's
  root. Saved with the project.
- **CHORD TYPE:** SCALE (the scale's own chord), MIN, MAJ, SUS2, SUS4, FIFTH, MIN7, MAJ7, DIM, ADD9, CLUSTER.
- **VOICING:** CLOSE, OPEN, SPREAD, +OCT, DROP. Big chords use more of the six voices. Since 2.2.0 a chord stays
  whole: when the voices run short, its extra notes may take another track's fading tail, never a note that sounds.

<img src="docs/manual/screens/arp.png" alt="ARP" width="300" align="right">

**ARP** opens the arpeggiator; **hold ARP** to switch it on or off for the track.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| MODE | RATE | OCTAVES (1–4) | GATE |

- **Modes:** UP, DOWN, UP-DOWN, RANDOM, AS PLAYED, CHORD. **Rates:** 1/1 to 1/32, and triplets.
- It plays the keys you hold. With LATCH ON it keeps going after you let go.
- It follows the sequencer's clock while it plays.

<br clear="right">

---

## 07 · Sequencer: SEQ, PLAY, REC

<img src="docs/manual/screens/seq.png" alt="SEQ > GRID: eight steps recorded, playing" width="360" align="right">

Each track has its own **64-step** pattern; all four play together on one tempo (20–300 BPM).
**SEQ** opens **GRID → PATTERN SETTINGS**, **PLAY/STOP** starts and stops, **REC** records.

**GRID**, the selected step:

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| NOTE (all the way down = OFF) | CHANCE | RATCHET (1–4) | LENGTH |

**PATTERN SETTINGS:**

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| STEPS (1–64) | DIVISION | SWING | PLAY MODE |

<br clear="right">

- **PLAY MODE:** FORWARD, BACKWARD, PINGPONG, RANDOM or **EVOLVE** (new in 2.1): forward, and each time the pattern
  begins again, now and then one of its notes moves a step or two up or down the SCALE (and now and then a step's
  CHANCE a little), written into the pattern. The loop never comes round quite the same, and wanders slowly. Pair it
  with DICE.
- **SELECT** moves the cursor; **hold SEQ + turn SELECT** sets the length. **PRESETS** sets the tempo.
- **Stopped + REC:** each key fills a step and moves on. **Playing + REC:** notes land on the nearest step.
- **Step locks:** hold **SEL** and turn a knob to lock that value to the step. **SEL + OCT−** clears them.
- **Hold REC ~1 s:** clears the selected track's pattern (undoable).
- **MOTION (new in 2.1): hold REC and turn a knob.** From that turn on, the knob's move is taken (up to two minutes)
  until you let go of REC; then it plays by itself, over and over, as long as it took: a filter opening over a minute,
  a reverb swelling, by hand, once. It runs whether the sequencer plays or not. Four lanes in all, any track's knobs;
  a new move on a knob replaces its old one. **Hold REC + OCT−** clears the selected track's moves. The moves are
  saved with the project (which keeps each knob where its move begins, so a playing move never wears the flash).
  Not on SYSTEM, SAVE, PERFORM, the sequencer's, SONG's or SOURCE's pages, nor FM's PATCH, LATCH or START.
- **Hold SEQ + a white key** (all undoable):

| key 1 | key 2 | key 3 | key 4 | key 5 | key 6 | key 7 | key 8 |
|---|---|---|---|---|---|---|---|
| CLEAR | RANDOM | SHIFT ← | SHIFT → | COPY | PASTE | DOUBLE | MUTATE |

*(The white keys are counted from the left, from F2.)*

**DICE** (new in 2.0): hold **SEQ** and press one of the next eight white keys, **G3 to G4**, for a new part on the selected
track in a mood, the stillest first. The notes stay in the track's SCALE and STEPS is kept. The still moods slow the pattern down (DIVISION 1/4,
ECHO 1/8) so a drone's long ATTACK has time to bloom; PULSE, ARP and MACHINE keep the track's DIVISION and want a sound
with a short ATTACK. Undo it with EDIT + OCT−.

| G3 | A3 | B3 | C4 | D4 | E4 | F4 | G4 |
|---|---|---|---|---|---|---|---|
| HUSH | STILL | SWELL | DRIFT | ECHO | PULSE | ARP | MACHINE |

HUSH is one or two low notes that do not always sound. STILL holds the root, with its fifth over the second half.
SWELL climbs a chord in four long notes. DRIFT scatters a few long notes. ECHO repeats a three-note figure that fades.
PULSE plays the root and fifth on every other step. ARP goes up and down a chord. MACHINE is dense, with ratchets.

**ACCIDENT** (new in 2.0): hold **EDIT** and press **E4**, **F4** or **G4**. Two or three of the selected track's settings
move at random: a little, more, or wildly. It picks from the source's four knobs (they glide there over 1.5 s), ENV,
the LFO's RATE and DEPTH, and DRONE's BORGA and STOARBMA. The header says how many moved. Not what you wanted? EDIT +
OCT− puts them back.

*(DICE and ACCIDENT follow two ideas from Grigorii Bezborodov's KRIECHSTROM firmware, written anew for drones.)*

---

## 08 · Slots, sounds and songs: SAVE, GLO

### Slots A–D

A slot holds the four tracks' sounds, sequences, locks and mix.

- **Hold SAVE + keys 1–4:** recall A–D (at the next bar while playing). **Keys 5–8:** save into A–D; press again
  within 3 seconds to overwrite.
- **SAVE → PROJECTS:** SLOT and ACTION (LOAD, SAVE, ERASE, NEW), confirmed with **OCT+**.

### Your own sounds

<img src="docs/manual/screens/save.png" alt="SAVE > SOUNDS" width="300" align="right">

**SAVE → SOUNDS:** 64 slots for your own sounds. A sound keeps its source and knobs, ENV, LFO, DRONE, LATCH, chord
and (FM) its patch.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| SLOT | CATEGORY | TYPE | ACTION: LOAD / SAVE / CLEAR |

Confirm with **OCT+**, back out with **OCT−**. Saved sounds come in PRESETS after the factory sounds of their category.
Name them in the [editor](#14--the-editor-and-the-demo) (up to 10 characters).

<br clear="right">

### Songs: GLO

<img src="docs/manual/screens/song.png" alt="GLO > SONG" width="300" align="right">

**GLO** opens **SONG**: a chain of up to 16 steps, each a slot and its repeats.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|
| SECTION | PATTERN (A–D / END) | REPEATS (1–16) | MODE |

- **MODE:** OFF (PLAY loops the slot), SONG (once), SONG LOOP.
- **Every track runs free** (since 2.2.0): a step's repeats and the next step never send a track back to step 1, so a
  short pattern, or one at a faster DIVISION, is never cut off in the middle. Each track starts again only at the end of
  its own pattern. The next step's slot comes in with every track keeping its place. A slot recalled while playing does
  the same.
- **MODE OFF while a song plays** keeps the slot playing and the chain waiting where it is. Turn MODE back to SONG and
  it goes on from there; STOP forgets it.
- **Record a song:** on SONG press **REC**, then **PLAY**, and switch slots with SAVE + keys 1–4.
- **Hold GLO + keys 1–4** mutes T1–T4, **keys 5–8** solos them.
- **ONE-SHOTS** (new in 2.1.4): hold **GLO** and press any of the other 19 keys, the five black keys among white keys
  1–8 and every key above white key 8. A short musical gesture plays once over whatever is going on, then fades by
  itself: 1 to 8 seconds. While GLO is held these keys glow, and the one playing is lit. It plays on the selected
  track with that track's own sound, in the SCALE from its ROOT (MINOR PENTATONIC when SCALE is OFF), around C4, and
  OCT moves it. On a SAMPLE track it plays your sample. Its notes speak at once, whatever the track's ATTACK, and each
  has a velocity of its own. One plays at a time: a new one takes the old one's place. From the lowest key up:
  SNOWFALL (soft high notes drifting down), STRUM (down from high, then again softer), RISE, CASCADE, ARP (up and
  down the triad at the tempo), RAINDROPS, ECHO NOTE (one note echoing in time), FIFTHS, TWINKLE, UNFOLD (the triad a
  note at a time, ringing on), GLIMMER (the triad, then higher, and higher), CALL AND REPLY, METEOR (a streak up three
  octaves), BOUNCE (a note bouncing like a ball), TRILL (slowing down), LULLABY, PEAL (bells changing their order),
  HARP and CHIMES.

<br clear="right">

Arctic Scream keeps its own saves, separate from other FM-1 firmwares.

---

## 09 · Destroy: FX

**FX** steps through **TAPE → GRAIN → DELAY → SPACE → MASTER → DRIVE → AIR**. Tracks feed GRAIN, DELAY and SPACE through their sends; TAPE
colours the whole mix at the end. Each page has its own northern lights.

| TAPE | GRAIN |
|---|---|
| <img src="docs/manual/screens/tape.png" alt="FX > TAPE" width="320"> | <img src="docs/manual/screens/grain.png" alt="FX > GRAIN" width="320"> |
| **DELAY** | **SPACE** |
| <img src="docs/manual/screens/delay.png" alt="FX > DELAY: runaway" width="320"> | <img src="docs/manual/screens/space.png" alt="FX > SPACE" width="320"> |

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|
| TAPE | WOW | SATURATION | TONE | HISS |
| GRAIN | SIZE (10–390 ms) | DENSITY | SCATTER | MIX |
| DELAY | TIME (20 ms – 2.6 s) | FEEDBACK (to 150 %) | WEAR | MIX |
| SPACE | SIZE (to ~32 s, then INF) | DAMP | MIX | PRE-DELAY |
| MASTER | CUTOFF | RESONANCE | TYPE (LP / HP / BP) | POSITION (PRE FX / POST REVERB / END) |
| DRIVE | AMOUNT | TYPE (SOFT / FUZZ / CLIP / FOLD) | TONE | MIX |
| AIR | PING (PING-PONG) | SHIMMR (SHIMMER) | | |

- **Runaway echo:** past 100 % FEEDBACK the echo grows and saturates, and burns magenta on the screen.
- GRAIN and DELAY both pour into SPACE. All four TAPE knobs at 0 switch TAPE off.
- GRAIN and DELAY only hear what the tracks send them (MIXER 1). Turn a GRAIN or DELAY knob up while the selected track sends nothing, and its send goes to 50 % (the header says so), so you hear the page at once.
- TAPE goes far: WOW to a seasick ±2 % of pitch, SATURATION to 12x drive, TONE darker as it turns up, from `OPEN` down to ~400 Hz (the screen shows its corner: `10K`, `2.4K`, `400`; the opposite way to DRIVE's TONE), HISS loud. Turned past 48, HISS says `HISS HIGH: A WALL OF NOISE` in pink under the picture (new in 2.1.4, even with HELP off): with DRIVE, GRAIN, DELAY and SPACE up it piles into a steady roar that can sound like a fault. DELAY's WEAR wobbles up to ~11 ms and drives the loop to 4x.

- **MASTER** filters everything, in stereo. **POSITION** says where: `PRE FX` filters the tracks' dry mix before the effects return (the reverb and echoes stay bright), `POST REVERB` filters the tracks and the effects together (before DRIVE and TAPE), `END` filters the very end, after TAPE and the PERFORM tricks. `LP` with CUTOFF at the top or `HP` at the bottom switches it off completely.
- **DRIVE** distorts everything after SPACE, before TAPE. **AMOUNT** is how hard (0 = off completely), **TYPE** the character: `SOFT` (warm saturation), `FUZZ` (lopsided, buzzy), `CLIP` (hard), `FOLD` (a wavefolder: the harder you drive it, the more it folds back into new overtones). All four are about equally loud at the same AMOUNT, so switching TYPE doesn't jump in volume, and turning AMOUNT all the way up makes it at most ~6 dB louder. **TONE** darkens it (`OPEN` at the top), **MIX** blends it with the clean sound. A limiter after it keeps even the loudest settings from blowing up the output.
- MASTER and DRIVE belong to the project (saved with it, like the other effects); TYPE and POS belong to each track.

### AIR (new in 1.4)

<img src="docs/manual/screens/air.png" alt="FX > AIR: PING-PONG and SHIMMER" width="300" align="right">

- **PING-PONG** (KNOB 1) throws DELAY's echoes left, right, left, wider as you turn it up. The echoes come at the same
  TIME as before; while PING-PONG is on, TIME goes up to 1.3 s. At `OFF` DELAY is as it was.
- **SHIMMER** (KNOB 2) takes SPACE's tail an octave up and sends it back into the reverb, so the sound rises as it
  fades. Long SIZE and a high SHIMMER make a slow, bright choir out of any drone.
- On the screen, DELAY's echoes fly apart as PING-PONG grows, and SHIMMER's octaves rise over SPACE's tail.
- Both are saved with the project; projects from before 1.4 load with them off.

<br clear="right">

---

## 10 · Perform: hold FX

<img src="docs/manual/screens/perform.png" alt="PERFORM" width="360" align="right">

**Hold FX** for a moment and PERFORM appears. Each trick lasts while you hold its key; the sequencer keeps running,
and you land back in time when you let go.

| key 1 | key 2 | key 3 | key 4 |
|---|---|---|---|
| FREEZE | REV THROW | ECHO THROW | TAPE STOP |
| **key 5** | **key 6** | **key 7** | **key 8** |
| REVERSE | FILTER DOWN | FILTER UP | STUTTER |

FREEZE is a toggle: tap it to hold the grain cloud, tap again to let go.

**SWELL (new in 2.1): key 9** (G3, the ninth white key). While you hold it the whole sound rises over about four
seconds: the tracks a little louder, more of them in SPACE, their filters opening. Let go and it falls back over a
second and a half. The **mod wheel (CC 1)** of a MIDI keyboard does the same by hand, as far as you turn it.

<br clear="right">

### GENERATE: hold FX + a black key

A track can play by itself: random notes of the **SCALE** (with chord mode on: random chords, the track's chord on each), on the tempo (or the MIDI clock it follows, SYSTEM 2's CLOCK), whether the sequencer plays or not. It rests now and then and varies its note lengths, so it breathes, and every note gets a volume and an attack of its own. Each track has its own **MODE**, **OCTAVE** and **RANGE**.

| Hold FX + | F#2 | G#2 | A#2 | C#3 | D#3 | F#3 | G#3 | A#3 |
|---|---|---|---|---|---|---|---|---|
| | T1 | T2 | T3 | T4 | MODE | OCTAVE − | OCTAVE + | RANGE |

- **A track's key (F#2, G#2, A#2, C#3), tapped:** GENERATE on or off for that track. It switches when you let the key go, and only if you pressed no other key while holding it.
- **D#3, F#3, G#3, A#3 with a track's key held:** that track's MODE, OCTAVE or RANGE only (its on/off stays as it is). **Alone** (no track's key held): all four tracks together, all set to the same value (the next one after T1's).
- **MODE** steps through **DRIFT → PULSE → STORM**:
  - **DRIFT:** few notes, long (2–8 beats), soft, slow attacks: ambient.
  - **PULSE:** a melody on eighths, mostly on the beat, walking the scale in small steps: steadier.
  - **STORM:** dense, short sixteenths, the volume swinging wildly.
- **OCTAVE** (−3 … +3) is the generator's own, separate from the keyboard's OCT: at 0 its notes start at C3. **RANGE** (1, 2 or 3 OCT) is how far up from there it may play: OCTAVE 0 with RANGE 2 plays C3–B4; OCTAVE −1 takes it down among the drones.
- Every note stays in the SCALE and in the range. A chord's notes that would go past the range are folded back into it by whole octaves (they stay in the scale and the chord stays the same chord, voiced closer); two notes landing on the same pitch sound once.
- The header shows what changed for a moment: `T1 GENERATE PULSE`, `T1 GENERATE OFF`, `T2 PULSE`, `T1 OCT -1`, `ALL RANGE 2 OCT`.
- **The PERFORM screen** (FX held) shows a tile for each track under the tricks: lit while it generates, its MODE, its range (`C3-B4`), and a small square that flashes each time it plays a note.
- While FX is held, the eight black keys glow and the keys of the tracks that generate are lit.
- **The pattern:** while a track generates, its own pattern is not heard; it keeps running silently underneath, so when you switch GENERATE off it comes back in time, exactly as it was. GENERATE never writes into it.
- It plays the track's own sound through its own voices, like your keys: it never takes another track's voices (a full track skips a note). Mute and solo (GLO) work on it as usual.
- **Two or more tracks generating:** they share the six voices fairly. Each generating track gets an equal share of the voices the other tracks' keys, sequence and arp leave free (with all four generating: 2, 2, 1 and 1 voices for T1–T4), and a new note replaces that track's own oldest note (its fading tail) instead of cutting another track's. With chord mode on, a track plays as many of the chord's notes as its share holds, the root first. Keys, the sequencer and the arp keep the usual voice rules.
- **On a SAMPLE track** its notes can be much longer: from the mode's shortest up to the whole sample loop (the SOUND page's LENGTH), so you hear a sample play out instead of only its start. Other sources keep the mode's note lengths.
- Nothing is saved: after power-on GENERATE is off on every track, every track DRIFT, OCTAVE 0, RANGE 2 OCT.

---

## 11 · System: hold HOME

**Hold HOME** for **SYSTEM**; press HOME again for **SYSTEM 2**, **SYSTEM 3**, **SYSTEM 4** and **NETWORK**. These
settings belong to the FM-1, not the project.

| SYSTEM | SYSTEM 2 |
|---|---|
| <img src="docs/manual/screens/system.png" alt="SYSTEM" width="320"> | <img src="docs/manual/screens/system2.png" alt="SYSTEM 2" width="320"> |

| COLOUR: MONO | SCREEN OFF: GUOVSSAHAS |
|---|---|
| <img src="docs/manual/screens/mono.png" alt="HOME in MONO" width="320"> | <img src="docs/manual/screens/aurora.png" alt="GUOVSSAHAS: the northern lights" width="320"> |

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|
| SYSTEM | COLOUR (ICE, AURORA, VIOLET, PLASMA, MONO) | MIDI CHANNEL | TUNE (±50 cents) | SCREEN OFF |
| SYSTEM 2 | MIDI LEARN | SEQ MIDI OUT | SAMPLES | CLOCK (INT, I+OUT, USB, TRS) |
| SYSTEM 3 | LATCH (FROM SOUND, ALWAYS OFF) | USB LEVEL (−12 to +24 dB, and each with SPK OFF) | MOD OUT (OFF, ON) | PICTURE (CARD, SKY, OFF) |
| SYSTEM 4 (new in 2.1) | SOUND (AUTO, HEADPHONES, SPEAKER) | HELP (ON, OFF) | TOUCH (OFF, VELOCITY, VEL+PRESS) | |
| NETWORK (new in 2.1.9) | WIFI (OFF, JOIN, HOTSPOT) | LINK (OFF, ON) | BLUETOOTH (OFF, ON) | |

- **COLOUR:** pick the one that matches your FM-1. **MONO** (new in 2.0) turns the whole screen black and white, the
  greys as a fine pattern of dots, as on an old one-bit screen. The header stays clean so the sound's name reads.
- **MIDI CHANNEL:** `1-4` puts T1–T4 on channels 1–4 (or higher, up to `13-16`); `ALL > SEL` sends everything to the
  selected track; `CH 1 > SEL` … `CH 16 > SEL` sends only that channel to the selected track and ignores the others.
- **SCREEN OFF:** the screen goes dark after the chosen time; the music goes on. The first touch only wakes it.
  **GUOVSSAHAS** (new in 2.0; North Sami for the northern lights): after two minutes untouched the screen becomes a
  night sky where three curtains of aurora fold and ripple, their hems burning green, rays shimmering up into violet,
  the whole sky slowly breathing (after pixelfx's Aurora, by Patch). The first touch brings the page back.
  **GOVVA** (new in 2.1; North Sami for a picture): after one minute untouched the whole screen is the moving
  picture, large and with nothing over it: the selected track's sound's, or the season's while JAHKI is on (DEPTH up
  or SKY on; then GUOVSSAHAS too shows the seasons instead of the aurora). Much
  lighter for the FM-1 than GUOVSSAHAS while it plays. When the picture changes (a new season), the old one melts into
  the new over three seconds, cell by cell. The first touch, any knob or button, brings the page back.
  **GUOVSAGIS** (new in 2.2.0; on the knob `GUOV2`): the four tracks' waves as thin, glowing strands on an empty black
  screen, each track in its own aurora colour (green, teal, violet, pink), the mix as a pale line through them. Steep
  parts of a wave burn dimmer, slow parts brighter, as on an old oscilloscope (after Ruido's scope, by Miguel HD). The
  first touch brings the page back.
  **BÁRRU** (new in 2.2.1; North Sami for a wave; on the knob `BARRU`): the sound as rows of waves in perspective, as
  far as the horizon. The row at the front is the sound now; a few times a second it freezes and slides back, smaller,
  dimmer and bluer the further it goes, so the last few seconds lie there as a landscape. With several tracks
  sounding, the rows take turns, each in its track's colour (after NYMA's ARCTIC SPRING, by Tentacle). The first
  touch brings the page back.
- **MIDI LEARN:** set LEARN, turn a knob on the FM-1, then move one on your controller. Up to 32 links.
- **SEQ MIDI OUT:** sends the sequencer's and the arpeggiator's notes out over USB, and (new in 2.1) JIEHKKI's own
  notes, each track's on its channel, so another synth, a DAW or a MIDI-to-CV box can follow the piece.
- **SAMPLES:** CLEAR and **OCT+** empties all four sample slots (stop and let the sound die out first).
- **CLOCK:** `INT`, the FM-1's own tempo. `I+OUT`, the same, and its MIDI clock out over USB (START, STOP and 24 pulses a
  beat) for a DAW or another instrument to follow. `USB` or `TRS`: the FM-1 follows a MIDI clock from there: START plays
  from step 1, CONTINUE from where STOP left it, STOP stops; HOME shows `EXT` and the tempo. Without pulses for half a
  second it goes on at its own tempo.
- **LATCH** (SYSTEM 3): `FROM SOUND`, a sound you load brings the LATCH it was saved with (the seven Holvut sounds latch).
  `ALWAYS OFF`, a sound you load sets the track's LATCH off; EDIT's LATCH and **SEL + OCT+** still switch it.
- **USB LEVEL** (SYSTEM 3, new in 1.4): how loud a computer records the FM-1, in 6 dB steps from −12 to +24 dB. `0 DB` is
  the volume knob all the way up; higher steps make quiet drones louder in the recording, and a limiter keeps them from
  clipping. The volume knob itself only sets the speaker and the headphones.
  **SPK OFF (new in 2.1):** turn past `+24 DB` for the same seven levels with `SPK OFF`: while a computer takes the sound
  over USB, the speaker and the headphone jack go quiet, so you hear it once, from the computer. When the computer
  stops, the speaker comes back. The knob's slab says `SPK OFF`; the row above it, the level.
- **MOD OUT** (SYSTEM 3, new in 1.5.2): sends how each track moves out over USB as MIDI CC, 50 times a second, on the
  track's own channel (as its notes, MIDI CHANNEL): **CC 102** is how loud the track plays now (0 silent, 127 full) and
  **CC 103** is where its LFO is (64 the middle). Use it to drive lights, motors, a Max patch or another synth's filter
  from the FM-1. OFF by default, so a DAW gets nothing it did not ask for. (New in 2.1) **CC 104** on T1's channel says
  JAHKI's season as it turns: DALVI 0, GIDDADALVI 16, … CAKCADALVI 112.
- **PICTURE** (SYSTEM 3, new in 2.1): `CARD`, a sound's picture on HOME a moment while PRESETS turns; `SKY`, the
  selected track's picture as HOME's sky, dimmed under the waves; `OFF`. Saved with the project.
- **SYSTEM 4** (new in 2.1: **HOME once more** after SYSTEM 3):
  - **SOUND:** `SPEAKER` is a curve for the FM-1's little speaker: the deepest lows it cannot play taken away (they
    only make it rattle and eat the loudness), the low mids lifted a little so a drone still sounds deep. `HEADPHONES`
    is the whole range. `AUTO` (new in 2.1.4, the start) lets the headphone jack decide: the speaker's curve with
    nothing plugged in, the whole range as soon as headphones or a cable go in. The page shows which one AUTO picked.
    It shapes the speaker and the headphone jack, never the USB sound.
  - **HELP:** `ON` (the start) shows a short line under the picture for a moment when you turn a knob, saying what it
    does ("EACH NOTE WAITS THIS LONG"). `OFF` for none.
  - **TOUCH** (new in 2.1.4): the FM-1's own keys can tell how hard they are played, with no change to the hardware.
    Each key has a carbon pill under its rubber whose resistance falls as it is pressed, and Arctic Scream reads it.
    `OFF` (the start): every note at one level, as before. `VELOCITY`: a key played harder is louder, about 24 dB
    from the softest to the firmest; a MIDI note's velocity counts too. `VEL+PRESS`: as VELOCITY, and pressing a held
    key harder deepens the track's LFO, up to twice its DEPTH (set some DEPTH first), and is HOWL's pressure, as MIDI
    pressure is. Pressure works on the 20 lower keys, F3 to D5; the top seven, C#5 to G5, give velocity only. The page
    shows the last key played, its velocity and its pressure. A held key's column of LEDs glows a little less while
    TOUCH is on. The way of reading the keys follows Charles Vestal's measurements on an FM-1 (fm1-base).
- **The guide (new in 2.1):** the very first time Arctic Scream starts, three short pages show the first steps. Any key
  or button turns the page; after the third it is gone.
- **The screen, big (new in 2.1.5):** Arctic Scream sends its screen to an app that asks for it, row by row, as it is
  drawn: the Big Screen protocol of Patrick F. Kellogg's FM-1 Mirror. Open [FM-1 Mirror](https://github.com/pfkellogg/fm1-mirror)
  (Mac, Windows, Linux) or FM-1 Mirror + Spyglass (Android) with the FM-1 on USB and the screen appears, big and sharp,
  with the track and its sound's source over it. Nothing is sent until an app asks, and it stops 3 seconds after the
  app goes, so a DAW on the same port never sees it. On a busy screen (the aurora, GOVVA, the moving pictures) the app
  shows fewer frames than the FM-1 draws; everything still ends up exactly as on the FM-1. New in 2.2.1: the FM-1's own
  screen no longer flashes while it is mirrored, and the FM-1 waits a moment for the USB rather than dropping rows, so
  the app lags less. With [FM-1 Big Screen](https://github.com/pfkellogg/fm1-mirror) (1.3.23 or newer), **Big Knobs**
  turns the FM-1's knobs and sets MASTER from the app (until you move the real MASTER), the app's buttons and keys press
  the FM-1's as a finger would, and **Key Lights** shows its lit and glowing keys and buttons big. Everything the app
  holds down is let go when it stops asking.
- **For app makers:** since 1.5.2 Arctic Scream also answers **PANEL OUT**, an open protocol that tells an app which buttons
  and keys are down and how the knobs turn, so it can draw the FM-1 as you play. It is silent until an app asks. See
  [docs/PANEL_OUT.md](docs/PANEL_OUT.md).
- SYSTEM 2 shows the processor load, NOW and PEAK, and over it **USB REC DROPS**: gaps in the sound sent to a computer
  over USB (stopping or pausing your DAW adds to it too). OCT− + OCT+ together sets both to 0.

### MIDI in

USB, or the 3.5 mm TRS jack with a TRS-to-DIN MIDI adapter (type A). Notes on MIDI CHANNEL's channels play the tracks as
their keys do, a CC its MIDI LEARN link, and the MIDI clock is followed when CLOCK says so. A DAW's ALL NOTES OFF lets
go of the notes MIDI holds (a latched note stays). Aftertouch pushes a Holvut track's FEEDBACK (see Holvut).

**SUSTAIN** (new in 2.1.7): a sustain pedal's CC 64 holds the notes you let go, keys and MIDI notes alike, until the
pedal comes up. A note played again while it is down starts afresh instead of doubling. A latched track, the sequence
and the arp are not touched. ALL NOTES OFF lets go of what the pedal holds too.

### NETWORK: Wi-Fi, Ableton Link and Bluetooth MIDI (new in 2.1.9)

The FM-1 has a radio inside, and Arctic Scream now uses it. **Hold HOME** and press HOME four more times for
**NETWORK**. Its lines say what the radio is doing.

- **WIFI**
  - **HOTSPOT:** the FM-1 is the network. Its name (`FM1-` and four digits) and password are on the page. Join it from
    your phone or laptop: no router needed, on stage or out in the woods.
  - **JOIN:** the FM-1 joins your own Wi-Fi. Give it the network once from a computer, over USB:
    `python3 tools/arctic_wifi.py join "NETWORK" "PASSWORD"`. The FM-1 keeps only the WPA2 key made from the password,
    never the password itself, and joins again at every start. `arctic_wifi.py forget` forgets every network kept.
  - **OFF:** the radio's Wi-Fi sleeps.
- **MIDI over Wi-Fi:** with an address (HOTSPOT or JOIN), the FM-1 looks for a network MIDI session (RTP-MIDI, Apple's
  "Network Session") and connects to the first it finds. On an iPhone: turn on the app's network session (in Ableton
  Note: Settings, Link & MIDI, Input, **Network Session 1**). What the FM-1 sends over USB-MIDI goes there too: the
  keys' notes, and with SEQ MIDI OUT the sequence's and the arp's. What the app sends comes in as MIDI in does. The page
  says **NET MIDI ON** when it is connected.
- **LINK (Ableton Link):** ON sets CLOCK to LINK (SYSTEM 2 shows it too). The FM-1 joins the Link session on the
  network: the tempo, the beat and PLAY / STOP are shared with Ableton Live, Note and every Link app.
  - The tempo knobs set the session's tempo, and another peer's comes here.
  - PLAY starts on the session's next bar (alone: the next beat). STOP from anyone stops everyone.
  - The sequencer and the arps play on the session's beat. The page shows the number of peers and the tempo.
- **BLUETOOTH:** Bluetooth MIDI, as **Arctic Scream XXXX** (this FM-1's own four digits). Connect from the app's own
  Bluetooth MIDI list (Ableton Note: Connect to Bluetooth; GarageBand: Settings, Advanced, Bluetooth MIDI Devices). Notes
  and CCs in, as from USB; the FM-1's MIDI out goes there too.
- **MIDI THRU:** notes that come in over USB or the TRS jack go on over Wi-Fi and Bluetooth MIDI too, so a computer
  playing the FM-1 plays the phone's app through it as well. Never back to USB.
- The radio stays asleep until one of the three is turned on; an FM-1 that never uses it plays as before. It starts a
  few seconds after power-on when it was left on, and the sound pauses for about a second while it calibrates.
- From a computer: `python3 tools/arctic_wifi.py status` prints the page's lines; `hotspot "PASSWORD"` sets the
  hotspot's own password (8 to 63 characters; `hotspot ""` makes a new random one).
- iOS sometimes keeps saying "Connected" after a Bluetooth link has dropped: tap the FM-1 in the app's Bluetooth list
  to disconnect, and again to connect. Ableton Note plays incoming MIDI while an instrument's screen is open (tap a
  clip slot in a Synth track).
- Security: on a shared network, anyone in range could send the FM-1 faked network packets (a Link tempo, a stop).
  Use HOTSPOT with its own password, or your own home network, when it matters.

The Wi-Fi, Bluetooth and Link stacks are Henri David's (Optimist), as Charles Vestal's fm1-base carries them
(`firmware/radio/README.md`, LICENSING.md).

### Good to know

- **CPU FULL: NOTE DROPPED** in the header: the FM-1 had more to play than it can; it let go of a fading or a generated
  note first, your held and latched notes last.
- **WATCHDOG RESET** or **LOW VOLTAGE RESET** in the header after a start: why it restarted (the power dipped, or
  it stood still).
- A delay that feeds back for ever, SPACE on INF or a frozen GRAIN never fall silent: saves, sample uploads and the
  editor's writes go ahead 10 s after the last note anyway.
- **Headphones on wide, loud sound** (a big reverb, PING-PONG): the FM-1's headphone amplifier used to crackle. Since 1.4
  a limiter holds the difference between left and right in check near the top of MASTER; a mono sound never changes,
  and the USB recording is not touched.
- While a computer records the FM-1 over USB, it saves only after you have left it alone for a minute (a save stops
  the sound ~50 ms), and at once when the recording stops.
- **Newer FM-1s** (sold since autumn 2026) carry another flash chip, the UC25HQ80. Since 1.5.1 Arctic Scream saves and
  updates on it as on the first one. With 1.5 or older on such a unit the saves were gone after power-off and updates
  were refused: put 1.5.1 on once through the chip's download mode (the Firmware Hub's Rescue page, `#chip`).

### USB audio

Over USB the FM-1 is also an audio input for your computer, phone or tablet, and shows up there as **Arctic Scream**
(its MIDI port too): class compliant, so no driver,
16-bit stereo at 44.1 or 48 kHz (the computer picks). Choose the FM-1 as the input in your DAW and record. It is the
stereo mix with all its effects, not each track apart; to record the tracks one by one, solo each in turn (**hold GLO +
keys 5–8**) and record a pass per track. The computer gets the level SYSTEM 3's **USB LEVEL** sets (`0 DB`: the volume
knob all the way up; a limiter keeps it from clipping): the knob sets the speaker and the headphones, not the recording.
Since 1.3.1 it shows up on macOS 10.14 to 15 too.

---

## 12 · Factory sounds

38 sounds with arctic names. Turn **PRESETS** to step through them by category, then your own.

Turning PRESETS while a drone is sounding blends the two sounds (new in 2.0). If the new sound uses another source, the
old notes fade out while the new ones rise with their own ATTACK, over 1.5–6 s. If the source is the same, its four
knobs glide to the new values over 1.5 s. Turning a knob during the glide stops it for that knob. With all six voices
busy, the change is quick as before.

**Back to where you were:** a whole browse with PRESETS is one undo. Listen your way through the sounds, and if none
was better, hold **EDIT** and press **OCT−**: the track's sound from before you started turning comes back, all of it.

| Category | Sounds |
|---|---|
| DRONE | Permafrost, Deep Fjord, Cracking Ice, Solar Wind, Under the Ice |
| DRONE · Holvut | Polar Howl, Wendigo, Frozen Scream, Whiteout, Dead Signal, **Polar Still** (calm, little happens), III, **Ice Wraith**, Mandaloria |
| DRONE · Luovos boazu | Sarvvis, Goddi, Luovos, **Eallu** (a herd: each key wakes one more) |
| PAD | Polar Night, Glacier Pad, Midnight Sun |
| BELL | Iceberg Gong, Bowed Icicle (both ring long) |
| VOICE | Aurora Choir |
| OTHER | Svalbard Cello |
| TEXTURE | Wind over Ice, **Biegga** (a gentle wind), **Riddu** (a gale) |

The eight Holvut sounds hold their notes (LATCH) and start with DRONE on.

---

## 13 · Combos at a glance

| Hold | + | Does |
|---|---|---|
| EDIT | OCT− / OCT+ | Undo / redo |
| FX | white keys 1–8 | PERFORM: FREEZE … STUTTER |
| FX | black keys | GENERATE: T1–T4 on / off, MODE, OCTAVE, RANGE |
| FX | G3 (key 9) | SWELL, held (2.1) |
| SEL | (alone, let go) | Chord mode on / off |
| SEL | a knob (sequencer pages) | Lock that value to the step |
| SEL | OCT− (sequencer pages) | Clear the step's locks |
| SEL | OCT+ | The track's LATCH on / off |
| SEQ | white keys 1–8 | Sequencer tools |
| SEQ | turn SELECT | Pattern length |
| REC | turn a knob | MOTION: its move recorded, then looped (2.1) |
| REC | OCT− | The track's MOTION cleared (2.1) |
| SAVE | white keys 1–4 / 5–8 | Recall / save slots A–D |
| GLO | white keys 1–4 / 5–8 | Mute / solo T1–T4 |
| ARP | (alone) | Arpeggiator on / off |
| REC | (alone, ~1 s) | Clear the track's pattern |
| HOME | (alone) | SYSTEM |
| — | OCT− + OCT+ | Reset CPU PEAK and USB REC DROPS |

---

## 14 · The editor and the demo

### The editor

**[polarpatch.github.io/Arctic-scream-FM-1/editor.html](https://polarpatch.github.io/Arctic-scream-FM-1/editor.html)**,
in Chrome or Edge on a computer. Connect the FM-1 over USB, press **CONNECT** and allow MIDI. Without an FM-1 the page
runs the firmware itself.

- **Sound:** every setting of the four tracks, live, with the instrument's screen and keys beside it. Undo and redo,
  compare, A/B and morph, randomize.
- **Sequencer:** a step grid, a piano roll or a typed list; MIDI files in and out.
- **Library:** the factory sounds and your 64 slots: load, name, store, import and export.
- **Samples:** WAVs into the four slots. **Backup:** everything in one file, the samples too, and restore.
  **Projects:** each slot A–D saved to a file of its own and loaded back, on a computer or an Android phone.
- **Settings:** MIDI CHANNEL, CLOCK and SYSTEM 3's LATCH, read and written.

The FM-1 only writes to its memory while the sequencer is stopped and nothing sounds. If the editor asks you to stop
the sequencer while nothing plays, a latched note is still howling: set LATCH OFF, let it die out, then store.

### The demo

**[polarpatch.github.io/Arctic-scream-FM-1](https://polarpatch.github.io/Arctic-scream-FM-1/)**: the FM-1's panel in
your browser, running the same firmware, with five demos (A1–A5) to start from. Press **SWITCH ON**, then play with the
mouse or the computer keyboard.

| Key | Does |
|---|---|
| `Z X C V B N M , . /` | The white keys from F2 |
| `S D F H J L ; '` | The black keys |
| `Q W E R T Y U I O` | B3 to G4 |
| `1 2 3 4 5 6` | FX, SCL (SEL), ENV, LFO, EDIT, GLO |
| `7 8 9 0 - =` | HOME, SAVE, ARP, SEQ, PLAY, REC |
| `[` `]` | OCT−, OCT+ |
| `↑` `↓` | SELECT |
| `←` `→` | ALGORITHM (the track) |

Hold a button's key and press others for combos. With the mouse, right-click or Shift-click a button to keep it held.
Drag or scroll a knob to turn it.

### The screen reader (new in 1.5)

Arctic Scream says what its screen shows, for blind and low-vision players. Connect the FM-1 over USB, open the
**[FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/)** in Chrome or Edge and press **Connect**. The page
speaks with its own voice, or hands the words to your own screen reader (VoiceOver, NVDA, JAWS, TalkBack).

- **A new page** says its name, the track and its source, its place in its button's round and its four knobs:
  "loop, track 1 Holvut, page 2 of 3. gate off, bloom 45 percent, low cut 70 hertz, excite off".
- **A knob turned** says its name and value, once it settles: "feedback minus 4 decibels".
- **Lists** say the row and its place: on SAVE, "slot 5 drone 01, Holvut, 5 of 64"; on SEQ's grid, the step.
- **Messages** in the header are said at once: a sound's name from PRESETS, SAVED, LATCH ON. Warnings ("empty: not
  loaded", "C P U full: note dropped") are heard whole.
- **PLAY, STOP and REC** are said as they happen.
- The page's **Read the whole screen** button says everything on it, the picture's caption and the tempo too.

The FM-1 says nothing until the page asks, so a DAW on the same USB port never sees a byte of it. How each word on the
screen is said ("FDBK": feedback, "T1": track 1) lives in a small file on this project's site, not in the FM-1's
memory. The reader is made by Charles Vestal for many FM-1 firmwares.

---

**Stuck?** The Rescue page on the [FM-1 Firmware Hub](https://thefirmwarehub.com/) brings an FM-1 back.
Arctic Scream p0larpatch is free and open source (GPL-3.0); see the [README](README.md) for the credits.
