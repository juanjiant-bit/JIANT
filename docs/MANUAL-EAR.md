# JIANT EAR — User Manual

**JIANT EAR beta18 for the M-VAVE FM-1** (a test release; the installer's package is beta18's firmware, and the
emulator in JIANT Studio runs beta20, whose changes since beta18 are only in the screen's pictures). The device reports
itself as **JIANT EAR V10.8.89**: the JIANT FM version it was built from.

> *Versión en español: [MANUAL-EAR.es.md](MANUAL-EAR.es.md).*

> **A beta.** JIANT EAR is a separate firmware, still being tried. Everything here works in the emulator (the same
> code as the firmware) and in the automatic tests; recording over USB, uploading WAVs and saving to flash still need
> more testing on real FM-1 units. Back up the projects you want to keep before you install it.

JIANT EAR turns the FM-1 into a **sample box**. JIANT FM makes its sounds with synthesis; EAR is the one that
listens: it takes its sounds from outside (your voice, a record, the street, what another track plays), cuts them into
hits and grains and prints them again. This manual names every page, knob and message as the device shows them.

## Contents

1. [What JIANT EAR is](#1-what-jiant-ear-is)
2. [Install, try and connect](#2-install-try-and-connect)
3. [The panel](#3-the-panel)
4. [The sections and their pages](#4-the-sections-and-their-pages)
5. [The four engines](#5-the-four-engines)
6. [Samples: slots and banks](#6-samples-slots-and-banks)
7. [REC: sampling on the device](#7-rec-sampling-on-the-device)
8. [CHOP: a loop made a kit](#8-chop-a-loop-made-a-kit)
9. [Saving samples, and back to factory](#9-saving-samples-and-back-to-factory)
10. [Samples from the computer: the editor and JIANT Studio](#10-samples-from-the-computer-the-editor-and-jiant-studio)
11. [Sequencer, GEN and songs](#11-sequencer-gen-and-songs)
12. [Effects, modulation and the mix](#12-effects-modulation-and-the-mix)
13. [Capacities](#13-capacities)
14. [The betas](#14-the-betas)
15. [Limits and troubleshooting](#15-limits-and-troubleshooting)

---

## 1. What JIANT EAR is

- **Six tracks**, each with one of **four engines** that play recorded sounds: **DRUM-S** (a sample drum kit),
  **SAMPLER** (a sample on the keys), **GRAIN** (granular) and **EXT** (the USB input, processed live).
- **16 sample slots** and **3 factory banks**: VIVO, DURO and GOLPE.
- **Record on the device** what comes in over USB, what the FM-1 is playing (resample) or one track, in time with the
  bar.
- **Upload WAVs** from the web editor or JIANT Studio, over the same cable.
- **CHOP**: a loop cut into its hits, ready to play as a kit.
- **The sequencer** of JIANT FM (up to 64 steps, EUCLID, FUGUE, automation), **songs**, SCENE, the effects and the
  modulation matrix.
- **GEN**: a die that rolls a whole beat on the six tracks.

**What is not there** (it is JIANT FM's): the synthesis engines (ANALOG, FM6, MATH, WAVE …), DRUM-X, DRONE CLAY, the
song generator of HOME, JAM and TAKE. **JIANT FM projects open**: their sequences, songs, effects and automation stay,
and their tracks become EAR engines.

## 2. Install, try and connect

Everything lives in **JIANT Studio** (pick **EAR** at the top) and on EAR's own page inside it:

- **Emulator**: the same firmware code in the browser. Tap the screen to switch the sound on. Any modern browser; turn
  the phone sideways for a bigger panel. The emulator has no audio input: there REC can only record MAIN (and single
  tracks).
- **Installer**: puts the beta on the FM-1 over USB, from Chrome on Android or on a computer (an OTG cable on the
  phone). It asks for MIDI permission (SysEx): accept it. iPhone has no Web MIDI, so it cannot install. Back up first.
- **Editor**: sounds, steps, mix and the FM-1's library from the computer or the phone, plus the **SAMPLES** tab (see
  [10](#10-samples-from-the-computer-the-editor-and-jiant-studio)).
- **Guide**: the short user guide in Spanish, updated with each beta.
- **Studio › Samples**: the 16 samples of the device or of EAR's emulator: hear them, download them as WAV, replace
  them, chop loops into kits, save to flash.

At power-on the pen draws a cochlea (a spiral) and writes **JIANT EAR**; MENU › ABOUT says JIANT EAR too.

## 3. The panel

The same controls as on JIANT FM:

| Control | Does |
| --- | --- |
| **ALGORITHM** | Picks the track (T1–T6; T5 and T6 only with GLO › SYSTEM › TRACKS 6). |
| **Section buttons** (HOME, EDIT, ENV, LFO, FX, SEQ, SCL, ARP, GLO, SAVE) | Open their section; each section has its colour (its "room"). Inside, a press goes to the next group. |
| **SELECT** | Walks the pages of the section (the tabs at the top of the screen). It stops at the ends. |
| **KNOB 1–4** | The four balls at the bottom of the screen. |
| **PRESETS** | The track's sounds. The list runs through the four engines, so PRESETS also changes the engine. **EDIT held + PRESETS**: the first sound of the next / previous engine. On SEQ › STEP it moves the step cursor. |
| **OCT+ / OCT−** | The keyboard's octave; on pages and messages that ask, **OCT+** does it and **OCT−** cancels or undoes. |
| **PLAY / REC** | Start / stop; arm recording, as on JIANT FM. |
| **The keys** | Play the selected track: DRUM-S's kit (the drum grid's lanes), SAMPLER and GRAIN at the note's pitch, EXT tuned to the note. |

The layers of JIANT FM work as there (hold a button): **FX** the punch-in effects on the keys, with **KNOB 1** the
master **DJ FILTER** and **KNOB 2–4** the macros M2–M4; **GLO** mutes, solos and UNDO (GLO + G4); **SAVE** the
song's parts live; **SEQ** held: SEQ EDIT; **HOME** held: the MENU.

## 4. The sections and their pages

What each section holds in EAR (seen on beta20's screens). The groups are the tabs; SELECT walks every page.

| Section | Groups · pages | Knobs |
| --- | --- | --- |
| **HOME** | **TRACKS** · LIFE · MACROS — **TRACK** — **SONG** (ARRANGE, ARRANGE 2) | TRACKS: the selected track's LEVEL, PAN, DELAY, SPACE (sends). LIFE: FILTER, TIMBRE, STEREO, FX. MACROS: M1–M4 with their targets (M1 CUT, M2 REV, M3 DLY, M4 DIST by default). TRACK: the engine's four HOME knobs. ARRANGE: ROW, PART, BARS, SCENE. |
| **EDIT** | **SOUND**: the engine's pages and **REC** — **TONE**: LEVEL · FILTER — **FOCUS** (SAMPLER, GRAIN) — **PLAY** (SAMPLER, GRAIN) | See [5](#5-the-four-engines). LEVEL: GAIN, LEVEL, PAN. FILTER: TYPE, CUT, RES, IMAGE. FOCUS: PARAM, its value, SRC, AMT (a MOD slot aimed at it). PLAY: POLY, GLIDE, UNISON, VEL. |
| **ENV** | **AMP** | ATTACK, DECAY, SUSTAIN, RELEASE. |
| **LFO** | **LFO** · LFO 2 · LFO DEST — **MOD** — **MOD SEQ** · MOD SEQ 2 | LFO: RATE, WAVE, MODE, FADE; then PHASE; DEST: PITCH, FILTER, SHAPE, AMP. MOD: SLOT, SRC, DEST, AMT. MOD SEQ: STEP, LEVEL, LEN, SLEW; then DIV. |
| **FX** | **SENDS** · CHORUS — **DIST** — **DELAY** (three pages) — **SPACE** (three pages) — **MST** (MASTER, EQ, TAPE) | See [12](#12-effects-modulation-and-the-mix). |
| **SEQ** | **STEP** (four pages) — **EUCLID** (two) — **FUGUE** — **AUTO** (two) — **GEN** | STEP: STEP, LANE (DRUM-S) / NOTE, HIT, ACC; LEN, DIV, SWING, GATE; SPAN, FIT; PITCH, CHANCE, HUMAN, REC GRID. EUCLID: DENS, STEPS, ROTATE, LANE; ACCENT, GHOST, RATCHET, VARY. FUGUE: HEAD, RATE, DIR, INTVL. AUTO: PLAY, EVENT, LOCK, CLEAR; ROW, STEP, PARAM, VALUE. GEN: STYLE, DENS, SWING, SEED. |
| **SCL** | **KEY** — **CHORD** — **PROG** — **SCENE** | KEY: ROOT, SCALE, QUANT, ALL TRK. CHORD: CHORD, VOICING, STRUM, TRANS. PROG: PROG, LENGTH, EVOLVE, SKIP. SCENE: LEADER, TRACK, ROLE, CHORD. |
| **ARP** | **ARP** · ARP 2 | MODE, RATE, OCT, GATE; SWING, PROB, HOLD, ORDER. |
| **GLO** | **MIX** — **SENDS** — **SYSTEM**: GLOBAL · SYSTEM · KEY SPLIT · KEY SPLIT 2 · GLOBAL ENVELOPE | MIX: LEVEL, PAN, MUTE, BPM (a tap of OCT+: DJ FILT). SENDS: CHORUS, DELAY, SPACE. GLOBAL: BPM, SWING, CLOCK, TUNE. SYSTEM: TRACKS, LOAD, ROUTE, CPU. KEY SPLIT: SPLIT, LOW TRK, HIGH TRK, KEY CUT; LOW OCT, HIGH OCT, MIDI CH, MIDI CUT. GLOBAL ENVELOPE: ATTACK, DECAY, SUSTAIN, RELEASE (OFF in the middle). |
| **SAVE** | **PROJECT**: PROJECTS · PART SLOTS — **SOUND**: USER · PRESETS — **TOOLS** | PROJECTS: PROJECT (1–8), LOAD, ERASE, SAVE. PART SLOTS: PART (A–D), PLAY/EDIT, ERASE, SAVE. USER: SLOT (U01 …), LOAD, ERASE, SAVE. PRESETS: NO., ENG, FAV, LIST. TOOLS: TARGET (PROJECT, TRACK, SOUND, SONG, SYSTEM), ACTION, DO (OCT+). |

**The look.** Each section is a room of flat colour; the knobs are balls, the tabs pills. The shapes **mix where they
overlap**, like inks: in the light rooms they multiply (yellow over sky blue gives green), in the dark ones they add like
light; a soft grain like paper's. The six tracks are six balls of colour on top of each page.

## 5. The four engines

Every engine has its **SOUND** pages, then **REC** (the same on all four; see [7](#7-rec-sampling-on-the-device)).
Turn SELECT on EDIT to walk them. At power-on the tracks are **DRUM-S** (KIT), **SAMPLER** (BASS), **SAMPLER**,
**GRAIN** (CLOUD), **SAMPLER** and **EXT** (THRU); with TRACKS 4 (the default) T5 and T6 sleep.

### DRUM-S — a sample drum kit

Eight sounds on the keys and on the drum grid of the sequencer (its lanes and GM map are JIANT FM's). The kit is the
slots **1–8 (A)** or **9–16 (B)**.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **KIT** | KIT (A 1-8, B 9-16) | TUNE | DECAY | TONE |
| **MORPH** | MORPH (towards the other kit) | BLEND (XFADE, LAYER, RING, VEL, SPEC) | DRIVE | FEEDBK |
| **SHAPE** | STRETCH | SHIFT | TRANS | T.SRC |
| **TEXTURE** | CONTRAST | DENS | VARIA | FILTER |
| **KIT 2** | SPREAD | CHOKE | DESTROY | TARGET (the slot REC and CHOP use) |
| **REC** | SRC | BARS | RATE | DO |

- **CHOKE**: the closed hat cuts the open one.
- **BLEND SPEC**: MORPH goes from A to B band by band, the lows first (at 25 % the lows are B's, the highs still A's).
- **SHAPE** (deform the kit; all four knobs for the whole kit, automatable, saved with the project):
  - **STRETCH** −64…63: the body's length without changing its pitch, x0.25 … x4 (0: as recorded).
  - **SHIFT** −24…+24 semitones: the body's pitch without changing its length (TUNE is still the plain resample: pitch
    and length together).
  - **TRANS** −64…63: up, the body ducks under the transient so the attack stands out; down, the transient goes down
    (−64: the hit fades in). It never raises the level above the sample.
  - **T.SRC** OFF, 1…16: the first 10 ms come from another slot (a kick's click on a pad, a snare's crack on a tom),
    the hit's own body fading in.
  - The **first 10 ms** of each hit always sound as recorded: STRETCH and SHIFT act on the body only.
- **TEXTURE**:
  - **CONTRAST** −64…63: up, the quiet parts of each hit go down (drier, gated); down, they come up (the tail held),
    never past the hit's peak.
  - **DENS** (density) −64…63: the grains' length: up a dense cloud, down blurred.
  - **VARIA** −64…63: each hit its own pitch (± 1 semitone) and level. Up, it changes on every hit; **down, it is fixed
    per step**, so each step of the pattern has its variation and sounds the same on every pass.
  - **FILTER**: the kit's ENV on the track's filter.
- The KIT, MORPH and SHAPE pages draw the spectrum of the last pad played in relief (time left to right, bands from the
  lows at the back to the highs at the front; orange the transient, the room's colour what is tonal, grey the noise).
- HOME knobs: TUNE, DECAY, TONE, MORPH. Presets include KIT, TIGHT, MORPH, RING, VEL.

### SAMPLER — a sample on the keys

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **SAMPLE** | SLOT (1–16) | START | LENGTH | MODE (ONE, GATE, LOOP, PING, REV, SLICE) |
| **WARP** | TUNE (±24) | FEEDBK (a comb tuned to the note) | TONE | DESTROY |
| **SHAPE** | XFADE | STRETCH | SHIFT | CONTRAST |
| **KEYS** | KEYS (PITCH, FIXED, SLOTS) | SLICES | SPREAD | CHOKE |
| **REC** | SRC | BARS | RATE | DO |

- **MODE**: ONE plays to the end; GATE while the key is held; LOOP and PING loop the region (PING back and forth); REV
  backwards; SLICE cuts the region into SLICES, one a key.
- **XFADE** (LOOP): the loop's end melts into its start (equal power, up to half the region), so any piece loops
  without a click.
- **SHAPE** (beta17): **STRETCH** lengthens or shortens the sample without changing its pitch (x4 either way),
  **SHIFT** moves the pitch ±24 semitones without changing its length, **CONTRAST** up lowers the quiet parts (drier,
  cut), down raises them (the tail held). The first 10 ms always sound as recorded. They do not act on REV or PING.
  Presets: **SLOWPAD** and **OCTKEYS**.
- **KEYS**: PITCH plays the sample at the note; FIXED the same pitch on every key; SLOTS a slot on each key.
- The SAMPLE page draws the wave with START and LENGTH as a slanted band.
- Presets include KEYS, PAD, VOX, BASS, BELL, CHOP, LOFI, RESO, RESAMPLE, SLOWPAD, OCTKEYS.

### GRAIN — granular, in stereo

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **CLOUD** | SLOT (1–16, LIVE, MST) | POS | SIZE | DENS |
| **SPRAY** | SPRAY | SPREAD (pan per grain) | DETUNE | REVERSE |
| **OSC FB** | PLAY (CLOUD, OSC) | FORMANT | FEEDBACK | SHIMMER |
| **TRAVEL** | TRAVEL (FWD, REV, PING, RAND, FREEZE) | SPEED | REGION | WINDOW (HANN, TRI, PERC, SWELL) |
| **REC** | SRC | BARS | RATE | DO |

- 4 voices of 6 grains each.
- **SLOT LIVE** granulates the last half second of the USB input; **SLOT MST** (beta17) granulates what the **other
  tracks** play: a granular delay. With LIVE, if audio comes in over USB it takes the input. GRAIN's own sound does
  not go back in, except through **FEEDBACK**: each echo at that percentage of the one before, at 100 % the echoes hold.
- **SHIMMER** raises some grains an octave; with FEEDBACK each pass climbs another, like a shimmer reverb. Try the
  presets **ECHOES** and **HALO**.
- **PLAY OSC**: the cloud as an oscillator. A grain starts on every period of the note played, so the pitch is always
  the key's; SIZE is how many periods a grain lasts (1: a buzzing pulse; 2 or more: smooth); **FORMANT** (±24
  semitones) changes the colour, not the pitch; POS, TRAVEL, SPEED and REGION move through the sample as through a
  wavetable. Presets **OSC**, **SCANWAV**, **VOXSYN**.
- Other presets: CLOUD, SHIMMER, FREEZE, STRETCH, SCAN, SCATTER, LIVE.

### EXT — the USB input, processed

What comes in over USB (the computer or phone with USB IN+OUT, or an interface on HOST), played and dirtied inside the
FM-1.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **INPUT** | THRU | GAIN | FREEZE | WIDTH |
| **PROCESS** | FEEDBK | TONE | DESTROY | VOICES |
| **VOICES** | SIZE | DELAY | KEYS (PITCH …) | TARGET (the slot REC and CHOP use) |
| **REC** | SRC | BARS | RATE | DO |

- **THRU** lets the input through (use it to hear what you are about to sample).
- The keys play the input **tuned to the note**: two heads over the live ring. **FREEZE** holds the ring.
- Presets include THRU, HARMONY, OCTAVER, FREEZE, RESO, CRUSH, WIDE.

## 6. Samples: slots and banks

- **16 slots.** 1–8 are the kit: KICK, SNARE, CLAP, CHAT, OHAT, TOM, RIM, PERC. 9–16 are sounds to play: KEYS, PAD,
  LEAD, BASS, BELL, AIR, LOOP, FX. The same roles sit in the same slots in every bank, so a pattern or a preset works
  with any of them.
- **3 factory banks**, chosen on **SAVE › TOOLS › BANK** and saved with the project:
  - **VIVO**: played (piano, guitar, casio, teponaztli, MPC).
  - **DURO**: gabber, breakcore, drones, synths.
  - **GOLPE**: a kit of its own, more up front, with soft saturation; its slots 9–16 are VIVO's and DURO's.
  Changing bank changes at once the slots that hold a factory sound; a slot you recorded or saved is not touched.
- What you record or upload **replaces the slot over the factory bank**; **RESET** brings the factory sound back.
- Each slot keeps its sound as **8-bit µ-law** (cleaner) or **4-bit ADPCM** (twice the time in the same room), at
  **44.1, 22.05 or 11.025 kHz**. Fewer kHz: more time, more lo-fi. The factory hits are µ-law (for the attack); tonal
  and long sounds ADPCM.

## 7. REC: sampling on the device

Every engine's **REC** page (EDIT, SELECT to the page with SRC, BARS, RATE, DO).

1. Connect the FM-1 over USB. On the computer or phone pick the FM-1 as the audio output and play what you want to
   sample. To hear it first, use a track with EXT on THRU.
2. **ALGORITHM**: the track that will receive it. **EDIT**, SELECT to **REC**.
3. Where it goes: **SAMPLER** and **GRAIN** record into their **SLOT** (first page); **DRUM-S** and **EXT** into their
   **TARGET** (KIT 2 / VOICES).
4. Set the knobs:
   - **KNOB 1 SRC**: **IN** (what comes in over USB), **MAIN** (what the FM-1 plays: a resample, effects included),
     **IN+MAIN**, **T1–T6** (one track alone, with its LEVEL and PAN, without the send effects) or **THIS** (the track
     that records: on EXT, the input as EXT processed it).
   - **KNOB 2 BARS**: from **1 BEAT** to **8 BAR**.
   - **KNOB 3 RATE**: **44K 8B, 22K 8B** (the default), **11K 8B, 44K 4B, 22K 4B, 11K 4B**.
   - **KNOB 4 DO → REC**, then **OCT+**. The knob only picks; OCT+ does it (the header says **OCT+: …**).
5. With the sequencer running it starts on the next bar (**REC AT NEXT BAR**); stopped, at once. When it ends the screen
   says **REC DONE** and the slot already plays what you recorded.

**Messages**
- **CUT SHORT: TRY 4B OR 11K**: what you asked for does not fit the recording memory and was cut; try 4B or fewer kHz.
- **NO ROOM: SAVE OR RESET**: the memory is full: save, or free a slot.

**Resample**: SRC MAIN records what is playing and plays it again on another track; T1–T6 takes one track out of the
mix; THIS on EXT records what EXT did to the input, so you can play a slot, process it and record over it again, a
loop of decay.

## 8. CHOP: a loop made a kit

1. Put the loop in a slot: record it, upload it, or use the factory **LOOP** (slot 15).
2. On a **DRUM-S** track set **TARGET** (KIT 2) to that slot; on SAMPLER or GRAIN, its **SLOT**.
3. On the REC page: **DO → CHOP**, then **OCT+**.
4. EAR finds up to **8 hits** and puts them into the **other kit**: a loop in 9–16 goes to 1–8, one in 1–8 to 9–16. A
   DRUM-S track switches to that KIT by itself. The cuts are called CUT1 … CUT8.
5. Play the keys or make a pattern on SEQ: each lane is a hit of the break.

If the loop has no clear hits (a wall of noise, a pad), CHOP cuts it into **8 equal parts**, like a sampler's grid
(DURO's LOOP does this; VIVO's gives its hits). The cuts go to RAM like a recording: SAVE keeps them.

## 9. Saving samples, and back to factory

- What you record or upload lives first in **RAM** (about 50 KB). It plays at once, but **it is lost at power-off**.
- **DO → SAVE + OCT+** (on REC) or **Save to the device** (in the editor or Studio) moves it to the **flash** (188 KB).
  The sequencer must be stopped: writing the flash silences the audio for a moment. The RAM is then free to record more.
- **DO → RESET + OCT+** gives the slot back its factory sound. If it was saved, SAVE afterwards so the change stays.
- A power cut while saving leaves the bank empty, never broken: the factory sounds come back.

## 10. Samples from the computer: the editor and JIANT Studio

**The editor's SAMPLES tab**
1. Open the Editor in Chrome (computer or Android), connect the FM-1 over USB and accept MIDI.
2. **SAMPLES** shows the 16 slots: name, length, format, and whether each is factory, in RAM or saved.
3. Tap a slot and pick or drop a file: WAV, AIFF, MP3 or whatever the browser opens.
4. Choose the rate (44.1 / 22.05 / 11.025 kHz) and the format (8 bit or 4 bit). The editor makes it mono, trims the
   silence at the start, normalizes it and shows the wave; ▶ plays it as the FM-1 will.
5. **Send to the slot**: the slot plays it at once (the FM-1 says **SAMPLE IN**). **Save to the device**: into the
   flash, kept at power-off (the sequencer stops a moment).

A sound longer than what fits is cut with a fade, and the editor says so. To fill several slots: upload, save, upload
more, save. The transfer runs at a few KB a second.

**JIANT Studio › Samples** (beta16 and later): the device's (or EAR's emulator's) two kits, slot by slot. Tap a wave
to hear it; download it as WAV; drop an audio file on a slot (or tap Replace) to put yours there; CHOP a loop into a
kit; go back to factory. What you upload stays in RAM, in yellow, until **Save to flash**.

## 11. Sequencer, GEN and songs

- **SEQ**: STEP (up to 64 steps; PRESETS moves the cursor), EUCLID, FUGUE, AUTO and GEN, as in [4](#4-the-sections-and-their-pages).
  SEQ held is SEQ EDIT, as on JIANT FM.
- **GEN, the die** (SEQ's fifth tab): a roll writes two bars (32 steps) on every live track: drums from the style's
  template, then on the melodic tracks a **bass** (on the kick), **chords** (triads; the track goes POLY) and a
  **melody** over the chord, in each track's key (ROOT, SCALE).
  - **KNOB 1 STYLE**: BOOM, HOUSE, TECHNO, BREAK, DUB, AFRO. **KNOB 2 DENS**: how much plays. **KNOB 3 SWING** (it stays
    in each track's SWING). **KNOB 4 SEED**.
  - Turning a knob rolls again with the new value; the same seed gives the same roll.
  - **OCT+**: another roll (**OCT+ ROLL**). **OCT−**: back to what there was before you started rolling (**OCT− UNDO**).
  - It does not roll while a song plays.
- **Projects and songs**: **8 projects** (SAVE › PROJECTS), each a song: the sounds, every track's 64 steps, the
  automation and up to 16 rows. The **parts A–D** are the four 16-step pages of the step editor (ALL: the whole pattern).
  - **ARRANGE** (HOME › SONG): a row has its PART, its BARS and its SCENE. **ARRANGE 2**, for the selected track in a
    row: another PART, a **VAR** (MUTE, THIN, FILL, HALF, REV, SHIFT, OCT+, OCT−, VAR 1–4) and a **SLOT** (another
    sample or kit for that row).
  - **Live** (SAVE layer): F3–B3 play parts A–D on the next bar.
- **SCENE, CHORD, PROG, ARP** and the **FX layer's punch-ins** are JIANT FM's.

## 12. Effects, modulation and the mix

| FX group | Pages and knobs |
| --- | --- |
| **SENDS** | SENDS: DIST, DELAY, SPACE, CHORUS (the selected track's). CHORUS: RATE, DEPTH, STEREO, MIX. |
| **DIST** | DIST, TYPE, TONE, NOISE. |
| **DELAY** | TIME, FEEDBK, TONE, MIX — WIDE, PITCH, SCATTER, MOD — TYPE, PING, DRIVE, RIGHT. |
| **SPACE** | TYPE, SIZE, DAMP, PRE — DIFF, RATE, FILT, WIDE — the gates: SPACE, DELAY. |
| **MST** | CLIP, PUNCH, DUCK, RELEASE — EQ: LOW, LO MID, HI MID, HIGH — TAPE, WOW. |

- **One reverb, SPACE** (JIANT FM's ROOM, renamed); projects that used SPRING, SHIMMER, RESO or CLOUD play with SPACE.
- The delay line is half JIANT FM's (16,384 samples: up to about 0.37 s at full rate), to leave room for recording.
- **LFO, MOD, MOD SEQ, ENV, LIFE and MACROS** work as on JIANT FM. Routes to CUT (the matrix, LIFE, the FX layer) go
  to the track's FILTER on all four engines.
- **GLO › SYSTEM › GLOBAL ENVELOPE**: ATTACK, DECAY, SUSTAIN and RELEASE scale every track's envelope at once (OFF in
  the middle leaves them as they are).
- **USB, MIDI and Bluetooth MIDI**: as on JIANT FM (USB audio in and out, TRS MIDI, BLE MIDI).

## 13. Capacities

| What | How much |
| --- | --- |
| Slots | 16 (and 3 factory banks) |
| Recording in RAM, at a time | about 50 KB: 1.2 s at 44 kHz 8-bit, 2.3 s at 22 kHz, 4.6 s at 11 kHz; twice as long in 4-bit |
| Saved bank (flash) | 188 KB: about 8.7 s at 22 kHz 8-bit or 14 s in 4-bit, shared among the slots |
| Longest take | 8 bars (if it fits in RAM) |
| REC sources | USB input, the FM-1's output (resample), both, one track, or the track itself (THIS) |
| Tracks / steps | 6 tracks, up to 64 steps |
| GRAIN | 4 voices of 6 grains, from a slot or live: LIVE (the input) or MST (the mix), the last half second |
| Projects | 8, each a song with up to 16 rows |
| Upload from the editor | a few KB a second: a 1 s sound takes seconds |

## 14. The betas

What each beta brought, newest first (the firmware's own changes; the site and Studio changed alongside).

- **beta20**: a picture for each FX page and for the engines' pages.
- **beta19**: HOME as motion graphics, more contrast in the light rooms, the LFO in colour.
- **beta18**: animations on the screen (confetti and glitch). The installer's firmware file is beta18's.
- **beta17**: **GRAIN over the mix** (SLOT MST, FEEDBACK, SHIMMER; presets ECHOES, HALO), **REC of one track**
  (SRC T1–T6, THIS), **SHAPE on SAMPLER** (XFADE, STRETCH, SHIFT, CONTRAST; presets SLOWPAD, OCTKEYS).
- **beta16**: JIANT Studio's **Samples** manager (hear, WAV, replace, CHOP, factory, save).
- **beta15**: **CHOP**; on REC, DO picks and **OCT+** does it.
- **beta12–beta14**: the overprint look (inks that multiply, soft grain) on HOME, FX, MIX, ENV, SAMPLER, LFO, STEP,
  PROG, PART SLOTS, GEN, GRAIN, EUCLID, FUGUE, MOD SEQ and the tempo.
- **Before**: the four engines and REC, the 8-bit / 4-bit slots and the flash bank, the light song (8 songs, parts,
  ARRANGE 2), SHAPE / TEXTURE / T.SRC / SPEC on DRUM-S, GRAIN's OSC and SAMPLER's XFADE, the banks VIVO, DURO and
  GOLPE, GEN, the editor's SAMPLES tab, one reverb (SPACE), the cochlea boot.

## 15. Limits and troubleshooting

- **A beta**: recording over USB, the WAV upload and saving to flash still need testing on real FM-1 units.
- **The emulator has no audio input**: REC records MAIN (and single tracks) there, not IN.
- **4-bit ADPCM is lo-fi**: noisy, bright sounds (hats, snares, voices) are cleaner in 8-bit.
- **GOLPE** was chosen by analysis; if a sound does not convince you, it can be changed.
- **REC or CHOP during an upload** stops the upload rather than writing to the wrong place.
- **Installing**: Chrome on a computer or on Android, a direct data cable; iPhone cannot install (no Web MIDI). Back up
  your projects first.
- **Going back to JIANT FM**: install JIANT FM with its own installer. EAR keeps its saved samples in a flash area
  that JIANT FM uses for other things, so do not count on them surviving the change.

GPL-3.0 · Juan Jiant · based on Felucca (Leo Kuroshita, Hügelton Instruments).
