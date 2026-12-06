# Árktalaš holvvas // Arctic Scream

**Dark ambient drones and feedback screams from the arctic tundra, for the M-VAVE FM-1.**

*Wind over the frozen tundra. Ice that groans under its own weight. Something out there in the polar night, howling back.*
Arctic Scream turns the FM-1 into an instrument for that: slow, cold drones that hum for minutes, and a voice that wakes on its own and screams.

[![The Arctic Scream demo: the FM-1's panel in the browser, ICE WRAITH playing](docs/screens/demo.png)](https://polarpatch.github.io/Arctic-scream-FM-1/)

<a href="https://buymeacoffee.com/p0larpatch"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy PolarPatch a coffee" height="42"></a>

Arctic Scream p0larpatch is a drone firmware for the FM-1 by PolarPatch. It has four tracks, long dark effects, a 64-step sequencer, chords, an arpeggiator and song mode, and comes with its own feedback voice, an arctic sound, a new look and its own editor.

**▶ [Watch the Arctic Scream demo on YouTube](https://youtu.be/MJ53VOVRIG8)**: Holvut, DRONE, the effects and the sequencer, played by the firmware itself.

**▶ Demo: [Arctic Scream 1.4](https://www.youtube.com/watch?v=ny85eI50NK8)**: Holvut's LOOP page and FX's AIR page.

**▶ Review: [Arctic Scream Test](https://www.youtube.com/watch?v=zt_Ej7tA8n0)** by [CCJmusic](https://www.youtube.com/@ccjmusic).

**Try it in your browser first:** the **[demo](https://polarpatch.github.io/Arctic-scream-FM-1/)** runs the same code as the instrument, so you can play it before you install it. Then open the **[editor](https://polarpatch.github.io/Arctic-scream-FM-1/editor.html)** and the **[cheat sheet](https://polarpatch.github.io/Arctic-scream-FM-1/cheatsheet.html)**.

Free and open source (GPL-3.0). Unofficial firmware, not made or endorsed by M-VAVE. **Install at your own risk.**

---

## Your first minute

1. **Press PLAY.** Four deep drones start at once, one on each track: SARVVIS, GODDI, LUOVOS and EALLU. Turn
   **ALGORITHM** to pick a track and shape that drone on its own. Press PLAY again to let them go.
2. **Hold a key, then let go.** It keeps sounding (LATCH). Feed it a fifth or an octave; a minor second for tension.
3. **Make it yours on HOME.** **BORGA** lets it drift by itself, **WARP** takes it from still to wild, **DISTANCE**
   pushes it far back into the room, **CUTOFF** darkens it. Turn **PRESETS** for another of the 28 drones.

## Four knobs on HOME

| Knob | What you hear |
|---|---|
| **BORGA** | From still to living: the sound drifts by itself, slowly, never the same way twice. |
| **CUTOFF** | From dark and muffled to open. |
| **WARP** | From still to wild: the voices drift apart, the filter breathes, at the top a tape's flutter. |
| **DISTANCE** | From close to far away: less direct sound, more SPACE and DELAY, a darker top. |

## Go deeper when you want to

| Button | Shape this |
|---|---|
| **LFO** twice: **DRONE** | BORGA lets a held sound drift by itself, STOARBMA raises a storm over it. |
| **LFO** three times: **JIEHKKI** | How long the piece plays (5 minutes to all night) and how much it moves. |
| **LFO** five times: **JAHKI** | The eight Sami seasons turning under the music. |
| **HOME** four times: **DRIFT** | The mix rearranging itself, the tracks wandering through the stereo field. |
| **EDIT** | The source's four knobs; on SOURCE, MORPH turns them all at once. |
| **FX** | TAPE, GRAIN, DELAY, SPACE, AIR: the long dark effects. |

The [manual](MANUAL.md) has every page; the [cheat sheet](https://polarpatch.github.io/Arctic-scream-FM-1/cheatsheet.html) fits on one page.

## What's new

- **Howl/Holvut, a feedback-loop sound source.** (*Holvut* is North Sami for to howl.) It is inspired by the Synthux Audrey II and written from scratch for the FM-1. A string and a resonant body sit inside a loop with saturation, filters and diffusion.
  - Below the threshold the loop sleeps. Past it, the loop wakes and grows out of silence into a howl that sustains itself.
  - Each key press sends a short burst into the loop, so a note played near the threshold sets it off.
  - **FEEDBACK** wakes it, **BODY** bends it, **DAMP** turns the scream into a growl, and **DRIVE** tears it.
  - New in 1.3: push **FEEDBACK** to its last steps and the howl **overblows**: it leaps up the note's overtones and screams higher. Play from a MIDI keyboard with **aftertouch** and pressing harder does the same: the note feeds back more, screams and climbs, and falls back when you ease off.
  - **BODY** now reaches ~92 ms, for slow pulses at the top of its range; four all-passes in the loop smear the scream like a small reverb.
- **New in 2.2.1:**
  - **BÁRRU**, a new screensaver (SYSTEM: SCREEN OFF, `BARRU`; North Sami for a wave): the sound as rows of waves
    in perspective. The newest row at the front is live, then it freezes and slides back to the horizon, turning
    from the track's colour to deep blue, so the last few seconds of sound lie there as a landscape. After NYMA's
    ARCTIC SPRING by Tentacle.
  - **Newer FM-1s' screens:** Arctic Scream now sets up the display with M-VAVE's own values, so the newer FM-1s
    (the logo under the screen, most with the UC25HQ80 flash) no longer show washed-out colours or no reds. The first
    FM-1s look as before. Found by Jake Handy (h1), written up in Dinghy.
  - **m-flasher finds it:** the FM-1 now shows on USB as **Arctic Scream FM-1**, so m-flasher and other tools
    that look for an FM-1 by name find it and can switch it to download mode.
  - **PLAY plays at once:** the four tracks now start on DEEP's four drones, SARVVIS, GODDI, LUOVOS and EALLU (at
    first power-on and after NEW). With nothing in the sequencer, PLAY holds one note on each of the four tracks, so
    four drones sound together, each on its own track to shape with ALGORITHM; PLAY again lets them go. Sounds you
    picked yourself are kept and play all the same. Nothing sits under 55 Hz, so small speakers don't rattle. With
    notes in a pattern, or a clock or Link to follow, PLAY is the sequencer as ever. (After FM1 Dark.)
  - **HOME's four knobs, after FM1 Dark's:** BORGA (the sound drifting by itself), CUTOFF, WARP and the new DISTANCE,
    which pushes the track back into the room: less direct sound, more SPACE and DELAY, a darker top. VOLUME is MIXER
    1's LEVEL; MORPH moved to EDIT's SOURCE page.
  - **WHEEL gone:** the drawbar organ had no factory sound left. A track or sound saved on it plays VA.
  - **A drone machine through and through:** 15 factory sounds of the plucked, struck and played kind are gone
    (SNOW VEIL, LICHEN, SNOWDRIFT, ARCTIC HUM, ICE BELL, CRYSTAL HARP, the strings and brass but SVALBARD CELLO,
    SIGNAL FLARE, and the voices but AURORA CHOIR). 28 are left, each one a sound that holds; their pictures went with
    them (42 KB). And with four tracks generating, a track whose share was filled by another's long release tails now
    gets its voice back.
  - **The screen, big:** no more flashing on the FM-1 and less lag in the app while the screen is mirrored. And
    [FM-1 Big Screen](https://github.com/pfkellogg/fm1-mirror)'s **Big Knobs** and **Key Lights** work: turn the
    knobs, set MASTER and press the buttons and keys from the app, and see the FM-1's lit keys and buttons big.
- **New in 2.2.0:**
  - **GUOVSAGIS**, a new screensaver (SYSTEM: SCREEN OFF, `GUOV2`): the four tracks' waves as thin glowing strands on
    a black screen, each in its own aurora colour, as on an old oscilloscope. After Ruido's scope by Miguel HD.
  - **CELL** (Luovos boazu, DEPTH past DARK RUB): the first note is the anchor, each note after it wakes one more of
    its sines. EALLU, a new factory sound, plays it.
  - **Song mode runs every track free:** a shorter pattern, or one at a faster DIVISION, is never cut off when the song
    moves on. MODE OFF while a song plays keeps its place.
  - **Chords stay whole** when the six voices run short, and **saves never pop**: they wait for the effects' tails,
    or fade the sound out and in around them (`SAVING`).
  - **Fixed:** a VA sound at a low cutoff no longer carries a DC offset (DRIVE made it crumble); BLUETOOTH ON is kept
    over a restart; a slow flash chip in a newer unit can no longer hang it. With thanks to GR!MM 3.0.
- **New in 2.1.9: Wi-Fi!** Play straight to Ableton Note on your phone.
  - **NETWORK** (hold HOME, then HOME four more times): **WIFI** OFF, JOIN (your own network) or **HOTSPOT** (the FM-1
    is the network: no router, on stage, anywhere).
  - **MIDI over Wi-Fi** (RTP-MIDI, Apple's Network Session): the FM-1's notes go to Ableton Note or any app that
    takes network MIDI, and come back in from it.
  - **Ableton Link:** tempo, beat and PLAY / STOP shared with Live, Note and every Link app.
  - **Bluetooth MIDI** too, and **MIDI THRU**: notes from USB or the jack go on over Wi-Fi and Bluetooth.
  - The radio sleeps until you turn it on. The stacks are Henri David's (Optimist), via Charles Vestal's fm1-base.
  - **DRIFT** (HOME, tapped a fourth time): the mix moves by itself. The tracks' levels wander slowly, now and then
    one is left almost alone, each walks round the stereo field, and a track fading sounds far off (more reverb,
    darker). AMOUNT, PACE, WANDER and DISTANCE; at OFF the mix stays as set. After TheGrizard's After Images.
- **New in 2.1.7:**
  - **SUSTAIN:** a sustain pedal (CC 64 from a MIDI keyboard) holds the notes you let go
    until it comes up; a note played again meanwhile starts afresh.
- **New in 2.1.6:**
  - **Luovos boazu** (North Sami: a free reindeer, roaming loose), an eleventh sound source: a deep, calm drone from
    below, no howl. Four sines at the note and under it pull on each other and drift and breathe on their own.
    **DEPTH** reaches down (UNISON, SUB + FIFTH, TWO SUBS, DARK RUB), **COUPLE** warms it from pure to a growl,
    **DRIFT** lets it wander, **TONE** opens it. Three new factory sounds: SARVVIS, GODDI, LUOVOS.
  - **The demos play themselves:** pick SARVVIS, GODDI, LUOVOS, POLAR HOWL, BIEGGA or MANDALORIA and press PLAY on
    an empty track: a short piece starts, its knobs moving on their own, to show what the sound can do. Your own
    patterns are never touched.
  - **MANDALORIA**, a new HOWL sound, and the four DEEP sounds next to each other in PRESETS, right after ICE WRAITH.
  - **GUOVSSAHAS**, the screen saver, shows the dithered northern lights over the tundra again.
  - MASTER glides from one level to the next, so turning it is smooth.
- **New in 2.1.5:**
  - **SCREEN MIRROR:** the FM-1's screen, big and sharp, on a computer, a tablet or a phone. Arctic Scream speaks the
    Big Screen protocol, so [FM-1 Mirror](https://github.com/pfkellogg/fm1-mirror) (Mac, Windows, Linux) and FM-1 Mirror
    + Spyglass (Android) show it as you play. Nothing is sent until an app asks, and it stops 3 s after the app goes.
- **New in 2.1.4:**
  - **TOUCH** (SYSTEM 4): the FM-1's own keys tell how hard they are played, with no change to the hardware.
    VELOCITY on all 27 keys, and on the lower 20 pressure: pressing a held key harder deepens the track's LFO and
    makes HOWL scream. MIDI velocity counts too. Off at the start.
  - **ONE-SHOTS:** hold GLO and press any key the mutes and solos leave free: 19 short gestures (SNOWFALL, STRUM,
    METEOR, PEAL, CHIMES …) played once on the selected track, in the scale, with its own sound or your sample.
  - **TIDE** (press LFO six times): now and then the whole sound ebbs far down for a few minutes and comes back;
    GUARD keeps a swell from towering over the music.
  - **SOUND AUTO:** the headphone jack decides between the speaker's curve and the whole range.
  - The second core now takes a share of the voices as well as SPACE, and TAPE's HISS warns when turned high.
- **New in 2.1.1:**
  - **No more glitch under a drone.** The automatic save waits for silence again, however long; before, it saved
    anyway 30 s after you last touched anything, and the flash stopped the sound for a moment. A slot or a sound you
    save by hand is still written at once, now fading out and back in instead of buzzing.
- **New in 2.1:**
  - **Jiekna** (ice), a tenth sound source: ice that sings when struck or bowed, a loop tuned to the note, from a
    knock to an endless drone, a string or a hollow pipe, clean or brittle as glass.
  - **JAHKI** (year; press LFO five times): the Arctic's year turning slowly under the music, through the Sami year's
    eight seasons, from DALVI's polar night to GEASSI's midnight sun and CAKCA's autumn fog, each leaning the filters,
    the reverb and SHIMMER a little. A year can take 8 minutes or 24 hours, or stand STILL.
  - **ENV 2** (press ENV again): LOOP (the envelope breathing or pulsing while a note is held), ONSET (each note waits
    up to 8 s: one chord comes in track by track), SPREAD and DETUNE (the notes spread across the stereo field).
  - **CHAOS**, a new LFO shape: a strange attractor, smooth and never repeating.
  - **MOTION:** hold REC and turn a knob; the move is recorded and plays by itself, over and over.
  - **SWELL** (hold FX, press G3, or the mod wheel): the whole sound rises, and falls back when you let go.
  - **JIEHKKI:** LENGTH up to 8 hours, START ALWAYS (a piece at every power-on), its dusk (the tracks going one by one),
    a MOTIF of its own coming back changed, and its notes out over MIDI.
  - **RUOHČAT:** the ice answers your notes from far off, and now and then holds its breath (the reverb's tail still).
  - **A picture for every sound**, 38 of them, moving: the aurora breathes, snow drifts, water glitters. **GOVVA**, the
    pictures as a screensaver, melting from one into the next.
  - **EVOLVE**, a new PLAY MODE: the pattern changes a little each time round.
  - **Two cores:** the reverb runs on the FM-1's second processor core, more room for the drones. A **CPU guard** lets
    heavy sounds play fewer notes rather than stutter.
  - **SYSTEM 4:** SOUND SPEAKER (a curve for the little speaker) and HELP (a knob turned says what it does); a short
    guide at the very first start. **SPK OFF** on USB LEVEL: the speaker quiet while a computer records.
  - PRESETS can be undone (EDIT + OCT−: the sound before you browsed). The keys light the piece's notes.
- **New in 2.0: the drone machine.** The names are North Sami, checked in the dictionary at sanit.oahpa.no.
  - **JIEHKKI** (glacier; press LFO three times): set a LENGTH, 5 to 60 minutes or ENDLESS, and START. With nothing playing, the FM-1 plays a whole piece by itself, a note on each track from your SCALE, rising out of silence, moving as slowly as a glacier (DRIFT), and dying out at the end. Then it stops, the screen goes dark and it stays silent until you touch it. With DRIFT at 0 it is a sleep timer for your own drone.
  - **RUOHČAT** (to creak), on the same page: the ice around the drone, cracks, drips and a deep boom now and then, from one a minute to a storm.
  - **ŠUOKŊA** (a tone and its sound; SEL, KNOB 3): pure tunings for drones. JUST, PYTHAG and HARMONIC, so a held chord stands still instead of beating, or takes on the strange colours of the harmonic series.
  - **Biegga** (wind), a ninth sound source: noise that sings at the note like wind in a gap, with GUST, HOWL, TONE and SNOW, and a factory sound of its own, BIEGGA.
  - **GUOVSSAHAS** (the northern lights): a new SCREEN OFF choice. After two minutes untouched the screen turns into a night sky with three aurora curtains folding over the stars (after pixelfx's Aurora, by Patch).
  - **COLOUR MONO**: the whole screen in black and white, its greys as fine dots, as on an old one-bit screen.
  - **DICE** (hold SEQ, press G3 to G4): a new part on the track in one of eight moods, from HUSH and STILL to ARP and MACHINE. The still moods slow the pattern so a drone's attack has time to bloom.
  - **ACCIDENT** (hold EDIT, press E4, F4 or G4): two or three of the track's settings move at random, a little, more or wildly, the knobs gliding there. EDIT + OCT− undoes it. DICE and ACCIDENT follow ideas from KRIECHSTROM, written anew.
  - **PRESETS blend.** Turning PRESETS under a sounding drone crossfades into the next sound, or glides the knobs when the source is the same, instead of jumping.
  - **ATTACK swells in.** A note stays faint for most of a long ATTACK and blooms at the end, so a new key flows into the drone.
  - **MASTER is louder** through its range (half way about 9 dB under the top, where it was 18) and the output is 3 dB stronger.
  - **38 factory sounds**, leaner and more drone: the keys, leads and plucks gave way to BIEGGA, RIDDU and POLAR STILL. SIGNAL FLARE stays.
  - **The browser player takes your own WAVs**, up to about 95 seconds each, in a SAMPLES box beside it.
  - MIDI notes and the clock come in while the screen is drawing, and the update process has tests of its own.
- **New in 1.5.2:**
  - **A screen while it updates.** Installing no longer leaves the screen black: the FM-1 shows UPDATE MODE and what it waits for, then WRITING with a bar and the per cent, and DONE or what to do if it failed.
  - **MOD OUT** (SYSTEM 3): each track's level and LFO go out over USB as MIDI CC 102 and 103, 50 times a second, to drive lights, motors, a Max patch or another synth. Off by default.
  - **PANEL OUT**, an open protocol for apps: which buttons and keys are down and how the knobs turn, so an app can draw the FM-1 as you play it. Silent until an app asks. See [docs/PANEL_OUT.md](docs/PANEL_OUT.md).
  - **The browser demo plays in tune** in browsers that run their audio at 48 kHz.
  - **More room inside.** DELAY's longest time is now 2.6 s (PING-PONG 1.3 s), which frees memory for what comes next; the steps up to 1.94 s are as before.
- **New in 1.5.1: the newer FM-1s.** FM-1s sold since autumn 2026 carry another flash chip (UC25HQ80). Arctic Scream 1.5 did not know it, so on those units it kept the saves only until power-off and refused updates. 1.5.1 saves and updates on both chips. On such a unit with 1.5 on it, install 1.5.1 through the chip's download mode (see [Install](#install)).
- **New in 1.5:**
  - **A screen reader.** Arctic Scream says what its screen shows: pages, knobs as they turn, lists and messages. Open the [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) in Chrome or Edge, connect, and it speaks with its own voice or through VoiceOver, NVDA, JAWS or TalkBack. See the [manual](MANUAL.md#the-screen-reader-new-in-15).
  - **Saves under a drone.** A latched drone never falls silent, and the FM-1 used to wait for silence before it saved. Now a slot or a sound you save is written at once, and the automatic save goes through after 30 s left alone.
  - **Projects keep their effects.** The [editor](https://polarpatch.github.io/Arctic-scream-FM-1/editor.html) saves a project with its effects and tempo, and offers to set them when it loads one.
  - **TAPE's TONE shows its corner** as CUTOFF does: `OPEN`, `10K` … `400` (it darkens as it turns up, the opposite way to DRIVE's TONE).
- **New in 1.4:**
  - **Holvut's LOOP page** (press EDIT twice on a Holvut track): **GATE** lets the howl die into its own tail when you let go of the key; **BLOOM** feeds the grain, the echoes and the reverb back into the loop, so the scream grows inside its own effects; **LOWCUT** thins the loop from ~70 Hz up to ~1.9 kHz; **EXCITE** plays the track's sample into the string, so your own sound wakes the howl.
  - **AIR**, FX's new last page: **PING-PONG** throws DELAY's echoes left, right, left; **SHIMMER** sends SPACE's tail up an octave and back into the reverb, so it rises as it fades.
  - **USB LEVEL** on SYSTEM 3: how loud a computer records the FM-1, −12 to +24 dB.
  - Quieter headphones on wide, loud sound: a limiter on the difference between left and right stops the FM-1's headphone amplifier from crackling. The middle of the sound and the USB recording are untouched.
  - The key lights of latched and arpeggiated notes follow OCT− and OCT+.
- **New in 1.3.1:** **USB audio on macOS 10.14 to 15.** Up to 1.3 those Macs saw the FM-1 but never showed its audio input (MIDI worked); the newest macOS took it. And a computer now records the FM-1 at full level whatever the volume knob says: the knob sets the speaker and the headphones, not the recording.
- **New in 1.3:**
  - **GENERATE:** hold FX and tap a black key, and that track plays by itself, always in its SCALE (in chords with chord mode on), in three moods: DRIFT, PULSE and STORM. It sits beside DRONE: one moves the sound, the other the notes.
  - **MASTER and DRIVE:** two new FX pages. MASTER is a filter on the whole mix (LP, HP or BP, before the effects, after the reverb or at the very end). DRIVE's AMOUNT tears the whole mix (SOFT, FUZZ, CLIP or FOLD), each type about as loud as the others, a limiter after it.
  - **The track filter** gets a TYPE (LP, HP, BP) and a POS (PRE or POST the effects) on MIXER 2.
  - **MIDI clock** in (USB or the TRS jack) and out (USB), **MIDI in on the TRS jack** with a TRS-to-DIN adapter, and one MIDI channel to the selected track (CH n > SEL).
  - **6 dB of headroom and a safety limiter**, so loud screams no longer clip; a drone keeps its voices when another track plays a big chord.
  - **WARP and MORPH** on HOME (RESONANCE moved to MIXER 2), and bigger FX: TAPE's wow, saturation, tone and hiss reach much further, DELAY's WEAR wobbles and drives harder, and turning GRAIN or DELAY up on a track that sends nothing turns its send on.
  - LATCH from any page (SEL + OCT+), REC held to clear a pattern, backups with your samples, cleaner USB recording (USB REC DROPS on SYSTEM 2), and saves that no longer wait for ever under a delay that feeds back for ever.
- **DRONE, a sound that lives on its own.** Press LFO twice. The knobs have North Sami names:
  - **BORGA** (snowdrift): four slow random walks move the filter, the source's shape and its own most natural knob, and the reverb's distance. Each voice drifts a few cents and breathes, so a held chord sounds like a choir. It never repeats.
  - **STOARBMA** (storm): the tension. It opens the filter, raises resonance and drive, spreads the voices and makes the walks deeper and faster.
  - **GOHCCAT** (to wake): 1 to 32 bars for the storm to rise, in tempo. A drone woken from silence starts calm and builds.
  - At 0 % the sound is exactly as set. The settings are saved with the sound, and all seven screaming presets start with BORGA on.
- **Seven screaming presets:** POLAR HOWL, WENDIGO, FROZEN SCREAM, WHITEOUT, DEAD SIGNAL, III and ICE WRAITH. All seven hold their notes (LATCH). (Since 2.2.1 the tracks start on DEEP's four drones; ICE WRAITH is one turn of PRESETS back.) III is a horrorscape: a cluster of three howling voices a semitone apart, dark and slowly waking ([how to play it](docs/iii/iii_en.md)).
- **The HORROR scale:** close semitones, so every note is wrong in the right way.
- **Runaway echo:** DELAY feedback goes up to 150 %, so the echo can grow and saturate. Delay times go up to 2.6 seconds.
- **Built for drones:**
  - The keys sit an octave down, starting at F2.
  - The track defaults are darker.
  - The knobs on HOME, EDIT and LFO all audibly change the sound from the start.
  - HOME's knobs set the selected track's VOLUME and CUTOFF, and two that twist it: **WARP** (eight layers of motion, from a still sound to a wild one, smoothly) and **MORPH** (one knob through all four of the source's knobs at once, never quite still). (2.2.1: HOME is BORGA, CUTOFF, WARP, DISTANCE.)
- **28 factory sounds**, all of them drones that hold, with arctic names, such as ICE WRAITH, POLAR STILL, EALLU, POLAR NIGHT and BIEGGA.
- **A new look:**
  - an arctic cyberpunk palette from PolarPatch's BlueWatch;
  - waveforms that glow on HOME;
  - aurora ribbons that move with Holvut's knobs and with DRONE's walks;
  - moving northern lights on the FX, LFO and mixer pages too: TAPE's four ribbons, GRAIN's torn-off grains of light, DELAY's echoes (burning magenta when they run away), SPACE's hanging curtain, the LFO's band, and the mixers' curtains and crests;
  - at power-on, ARCTIC SCREAM tears itself out of the dark in a glitch storm and settles into the banner's glitch.
- **A one-page [cheat sheet](https://polarpatch.github.io/Arctic-scream-FM-1/cheatsheet.html)** with every button, knob and combo, and a guide to summoning the screams.

## The editor

The **[editor](https://polarpatch.github.io/Arctic-scream-FM-1/editor.html)** runs in Chrome or Edge and talks to the FM-1 live over USB. It also works without an FM-1, with the firmware running inside the page.

- **Sound:** every parameter of the four tracks, live as you move it, with the instrument's screen and keys beside it.
- **Sound tools:**
  - undo and redo;
  - compare with the sound as you loaded it;
  - store an A and a B sound, then switch or morph between them;
  - randomize by any amount.
- **Sequencer:** a step grid, a piano roll or a typed step list, with tempo, play and stop, a playhead, and MIDI files in and out.
- **Library, samples and backup:** a sound library with 64 user slots, uploading WAVs into the four sample slots, and full backup and restore.

## Install

Download `arctic-scream-X.Y.fwsc` (the newest) from [Releases](../../releases). Then, with Python 3 and `pip install mido python-rtmidi`, connect the FM-1 over USB and run:

```
python3 tools/fm1_install.py arctic-scream-2.0.fwsc
```

Every release is built and signed on GitHub from the tagged source (the FM-1 Firmware Hub's [fm1-build](https://github.com/zvenson/fm1-build)); check a file with `gh attestation verify arctic-scream-2.0.fwsc --repo PolarPatch/Arctic-scream-FM-1 --signer-workflow zvenson/fm1-build/.github/workflows/build.yml`.

It installs over the FM-1's own firmware or any other FM-1 firmware. Don't unplug the FM-1 while it writes. If anything goes wrong, the **Rescue** page on the [FM-1 Firmware Hub](https://thefirmwarehub.com/) brings a stuck FM-1 back, and M-VAVE's own updater puts the original firmware back.

**A newer FM-1 with Arctic Scream 1.5 or older on it** (saves gone after power-off, `SAVE ERROR`, every update refused): the FM-1 is fine, the old version only knows the first flash chip. Don't install again and again. Put 1.5.1 on through the chip's USB download mode instead, with [m-flasher](https://github.com/jvitkauskas/m-flasher/releases) or the steps on the Firmware Hub's [Rescue page](https://thefirmwarehub.com/tools/rescue/#chip). From 1.5.1 on, updates install the normal way.

**m-flasher can't find an FM-1 with Arctic Scream on it** (before 2.2.1): its port is named "Arctic Scream", not
"FM-1". Choose that MIDI port in m-flasher by hand. If the FM-1 doesn't answer at all, switch it on while holding
**OCT−**: it starts in rescue mode and takes the download-mode request from there.

In the chip's download mode, Windows may ask to format the FM-1 as a disk. Always click **Cancel**: never format it.

## Good to know

- **Saves:** Arctic Scream keeps its own saves, separate from other FM-1 firmwares. If you come from another one, your projects and slots start empty.
- **Samples:** no samples are built in. The four slots are yours to fill from the editor, and samples already on your FM-1 stay.
- **Learn it:** [every feature in one overview](FEATURES.md), the [manual](MANUAL.md), the [visual manual](https://polarpatch.github.io/Arctic-scream-FM-1/manual.html) ([PDF](docs/manual/arctic-scream-manual.pdf)) and the [cheat sheet](https://polarpatch.github.io/Arctic-scream-FM-1/cheatsheet.html).

## Credits

- **[GR!MM](https://github.com/GRiMMBIENT/grimm)** (GPL-3.0): the firmware this is built on, and everything GR!MM itself builds on: Felucca, Dinghy, SLOOP, X0X, msfa, DaisySP, Rings and CrispyZebra. 1.3 brings in much of GR!MM V2.0: GENERATE, MASTER, DRIVE, the track filter's TYPE and POS, the MIDI clock and TRS MIDI IN, the gain staging and its fixes.
- **[Audrey II](https://github.com/Synthux-Academy/Audrey-II)** and **[Audrey Touch](https://github.com/Synthux-Academy/AudreyTouch)** by Nick Donaldson (Infrasonic Audio) and Synthux Academy (MIT): the design behind Holvut and the HORROR scale. No code is copied.
- **[Jangada](https://github.com/zednaked/jangada)** by zednaked (GPL-3.0): the idea behind the DRONE page (its EVOL, TENS and RAMP). Written from scratch; no code is copied.
- **[ECHOFIELD](https://github.com/Philip-Bos/echofield-fm1)** by Philip Bos (MIT): the ideas behind 1.4's PING-PONG, SHIMMER and the side limiter, and its measurements of the FM-1's headphone amplifier. Written again in integers; no code is copied.
- **Book of the Dead II** by DigDugDIY: the FX loop inside the feedback that became the LOOP page's BLOOM. An idea only; it is hardware.
- **[FM-1 Screen Reader](https://github.com/charlesvestal/fm1-reader)** by Charles Vestal: the reader page and its protocol; `firmware/src/announce.c` and `tools/gen_words.py` are [fm1-base](https://github.com/charlesvestal/fm1-base)'s (MPL-2.0).
- **[BlueWatch](https://github.com/PolarPatch/BlueWatch)** by PolarPatch: the colour palette.
- **[Ruido](https://github.com/miguelhd/ruido)** by Miguel HD (2.2.0): its scope, ported to integers, is GUOVSAGIS (GPL-3.0).
- **[GR!MM](https://github.com/GRiMMBIENT/grimm) 3.0** (2.2.0): the flash driver's waits, whole chords, song mode's free tracks and the quiet saves (GPL-3.0).
- **[Optimist](https://github.com/w0ts/optimist)** by Henri David and **[fm1-base](https://github.com/charlesvestal/fm1-base)** by Charles Vestal (2.1.9): the FM-1's own Wi-Fi, Bluetooth and Ableton Link stacks (GPL-3.0-only / MPL-2.0; Apache-2.0 radio tables), carried unchanged in `firmware/radio/`, and fm1-base's supply setup. MIDI over Wi-Fi is from PolarPatch's FM-1 Again.
- **Press Start 2P** font by CodeMan38 and **Terminus** font by Dimitar Zhekov (SIL Open Font License 1.1).

The PolarPatch logo belongs to PolarPatch and is not under the GPL. See [LICENSING.md](LICENSING.md) for the details.

## Support

Arctic Scream is free and always will be. If it is useful to you and you would like to say thanks, you can
[buy PolarPatch a coffee](https://buymeacoffee.com/p0larpatch).

## Building from source

See [docs/BUILDING.md](docs/BUILDING.md).

## Licence

GPL-3.0. See [LICENSE](LICENSE). Bugs and questions: open an issue on this repository.
