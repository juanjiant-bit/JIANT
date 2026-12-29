# JIANT FM — What's new

> Every version's changes, newest first. The manual itself: [MANUAL.md](MANUAL.md).

### New in the beta V10.9.73 (since V10.9.26)

The beta V10.9.73 (the installer's beta and the site's emulator) brings everything from the betas V10.9.28 to V10.9.73.

- **SAMPLER** (V10.9.73), an engine you add in Studio › ENGINES: it records and plays 8 sample slots. EDIT 1: SLOT,
  START, LENGTH, MODE (ONE, GATE, LOOP, PING, REV, SLICE). EDIT 2: TUNE, SRC (IN: the USB audio input; MAIN: what the
  FM-1 plays; IN+MAIN), BARS (a beat to 4 bars) and DO. OCT+ does the DO: REC records into the SLOT (playing: from the
  next bar), SAVE keeps the samples (stopped), RESET empties the slot; OCT- stops a take. With SAMPLER the firmware has
  4 songs (5 and 6 keep the samples) and the delay reaches half as far.

- **DRUM-R and ELÉCTRICA** (V10.9.68), two new engines you add from JIANT Studio › SOUNDS › ENGINES › "New engines to
  add" (the everyday firmware does not have them: no room). **DRUM-R**: eight REAL voices in DRUM-X › SOUND 3 › WAVE
  (R KICK, R SNARE, R CLAP, R HATCL, R HATOP, R TOM, R RIM, R OBJECT), hits rebuilt from a recorded kit (resonances,
  attack, texture); the force changes the timbre; at the knobs' 64 they sound as recorded; DECAY picks the hi-hat's
  articulation, COLOR the snare's centre or edge and R OBJECT's material, PITCH which tom. **ELÉCTRICA**: in STRING,
  EXCITE **EBASS** and **EGTR**: a steel string, a pickup, an amp and a cabinet; BODY becomes DRIVE, TONE and STRUM (the
  chords' strum); five presets.
- **Firmware without GEN** (V10.9.72): in Studio › ENGINES, "Other parts of JIANT" › GEN leaves it out and frees
  ~27 KB. HOME's GEN pages and TRACK GEN go; the rest stays.
- **Where the new engines are** (V10.9.71): DRUM-R is DRUM-X's last preset (and its REAL voices are in SOUND 3 ›
  WAVE); ELÉCTRICA is STRING's presets E.BASS to E.GTR LEAD. Only if you added them in Studio › ENGINES.
- **Long notes and EDIT + PRESETS** (V10.9.70): on STEP, KNOB 3 (TIME) lengthens a note up to the pattern's length
  (LEN, up to 64 steps; 16 before). EDIT held + PRESETS jumps engine to engine and EDIT's card stays open.
- **ELÉCTRICA to play** (V10.9.69): on an ELÉCTRICA track **OCT-** held is a **palm mute** (the strings damped and
  darker at once; let go, they ring open again), with a note sounding or not; there it is no vibrato and no octave down
  (the octave: EDIT › LEVEL › OCTAVE). **OCT+** on a note is MENU › AUDIO › OCT BEND's bend, quicker than on the other
  engines. Both are recorded as automation.
- **PANIC** (V10.9.67): PLAY held cuts the reverb's, the delay's and the chorus's tails too.

- **Pick your engines** (V10.9.66): JIANT Studio › SOUNDS › ENGINES shows the FM-1's flash as a bar and what each
  engine takes. Leave out the engines you do not use and their room is free; Studio builds that firmware in the cloud (a
  few minutes) and installs it, or you download it. Every engine can be left out but FM6, for now. A left-out engine's
  sounds play as the first engine kept (ANALOG when it is in); without DRUM-X there are no kits and GEN builds its drums
  on another engine. With every engine the firmware is the same as V10.9.65.
- **MUTANT with definition, SUB and a second wave** (V10.9.65):
  - **Definition**: the talk lifted over the body (a presence shelf), the highs allowed up to +12 dB, sharper vowels,
    less BODY and less low end in the voice so the bass underneath stays clean.
  - **SUB** on SOUND's KNOB 4 (was ATTACK; its consonants T K CH and onsets W Y are gone): an EQ that raises the whole
    low end of the voice itself, rounded like an amp, instead of a separate sine layer. 0 is about the old sub's weight,
    −64 none, +63 the most.
  - **EDIT › MORE** (new page): **B** a second wave (OFF; WUB SAW GROWL SQR FM3:1 DROP; or ten of MATH FLOAT's formulas:
    WALK PLUCK FOLD ODD BYTE FM5:2 SWAY SUBFM DRIVE XOR, stepping on the song's 16ths), **MODE** how it meets WAVE (MIX,
    5TH, OCT, SUB an octave down, RING, FM and FM2:1 (B into WAVE's phase), SYNC (B restarted by WAVE, AMT its ratio 1–8:
    the sync sweep), XOR) and **AMT** (its share, the FM index or the sync ratio; the yoy moves it up as it moves MORPH).
    A MUTANT preset loads with B OFF.
- **Change project while playing** (V10.9.64): SAVE › PROJECTS LOAD goes in on the next bar, the tails ringing on; see
  [Switching projects](MANUAL.md#switching-projects).
- **Manual only** (V10.9.63): **MENU › SYSTEM › GENERATIVE OFF** hides every automatic generator (GENERATOR, EUCLID,
  TRACK GEN, SEQ EDIT's random actions, the dice), kept after power-off; see [13](MANUAL.md#13-system-tracks-load-and-the-menu).
- **MUTANT lighter on the CPU** (V10.9.62): MUTANT costs what it did in V10.9.58 again (about 15 % less than V10.9.61) and sounds the
  same; fewer crackles with several MUTANT tracks.
- **MUTANT, ANIMAL, WHEEL deeper** (V10.9.61): MUTANT's VOWEL adds **LP** (the classic wobble, a resonant low pass the
  gesture opens) and **NOTCH** (a band cut sweeping: hollow, neuro), presets LP WOB and NEURO. ANIMAL's SIZE moves in the
  part's scale degrees (a degree every 2 steps; on CHR only octaves and fifths), never out of key; its RATE goes in time
  below 0 (4BAR .. 1/32, as the LFO's): presets TRILL 16TH and CHIRP 8TH. WHEEL's ADD (BARS past FULL) has ten spectra
  (HARM ODD WIDE BELL BAR DRUM PRIME FIFTH SUB PLATE) and in them SUB BODY TOP become **TILT** (dark .. bright), **ODD**
  (- hollow, + the octaves' sheen) and **STRCH** (the partials pulled apart: bells, metal); presets ADD SWEEP, ADD BELLS.
- **MUTANT cleaner, with more body** (V10.9.59–V10.9.60): its SAW and SQR band-limited (no more metallic aliasing up the
  keyboard); a BODY layer (the low mids driven warm under the voice) and the mids up in the body chain; DRIVE's lo-fi grit
  from 64, growing to 127, and the bitcrush from 110 (were from 8 and 64); the body chain lifts the highs +6 dB at most (was
  +18): far less fizz. CRUSH keeps its crush; for the old character, DRIVE up.
- **DRONE CLAY's keys say so** (V10.9.58): with DRONE CLAY on and its keys (RUN SONG or FREE), the first punch-in key
  (D4–F5, G#4) a track plays after power-on reads CLAY KEYS ON · OFF: SEQ>CLAY NOKEY (those keys are the track's
  punch-ins, not notes).
- **REC says where CLEAR and UNDO went** (V10.9.57): REC held now reads SONG: F3-B3 ADD · C4 UNDO · D4 CLEAR (the song's
  keys) and TRACK: SEQ+F3 CLEAR · GLO+G4 UNDO (a track's, since V10.9.47 no longer on REC).
- **The newer FM-1 screens, right colours** (V10.9.56): the screen is now set up with M-VAVE's own registers, in
  M-VAVE's order (as Jake Handy measured them; Dinghy 0.6.1). The units with the FM-1 / M-VAVE logo under the screen no
  longer look washed out or without reds, and the first FM-1s look the same. **MENU › DISPLAY › PANEL**: AUTO and A use
  it on every unit; B is the short sequence of before.
- **COMB on WAVE** (V10.9.56): WAVE's FILTER TYPE now reaches COMB and COMB− (it stayed on BP): the comb runs in a line
  of its own, so the tables are untouched (it tunes down to about 86 Hz on WAVE).
- **COMB and BP keep their level as RES rises** (V10.9.56): the COMB is as loud as the open filter at any RES (it was
  +6 dB at RES 0 and dropped with RES on sounds whose partials miss the comb: chords, noise, detuned); BP (the track's
  and ANALOG's own) no longer loses ~19 dB at the top of RES.
- **ARRANGE: PRESETS moves through the song, and the whole song below** (V10.9.55): on ARRANGE the **PRESETS** knob
  moves the cursor like a sequencer's jog: a bar a detent, turned fast a section at a time. While the song plays, each
  detent picks the next or previous section, which comes in on the next bar. Under the lanes the **timeline** shows
  the whole song in miniature (each section in its part's colour and letter, as wide as its bars, the one picked
  framed, the eight bars on screen marked below it) with the playhead as a line; while it plays the foot reads
  **BAR n/N** and the **time left** (−m:ss).
- **The REF kicks, punch and low end** (V10.9.54): KICK 1 and KICK 2 are back at their level (+2 dB) and carry a
  **sub**: a sine at the note they settle on, under the sweep, so the low end is heard on a small speaker too (KICK 1
  about +15 dB under 60 Hz). On a kick **NOISE** is now its click (0 none, 64 as before, 127 about 4×) and **COLOR**
  past 64 drives twice as hard, for a fatter kick.
- **Drum presets dry, reverb on snares and percussion** (V10.9.54): every DRUM preset's track REVERB is 0; in every
  kit only SNARE and CLAP (amount 15) and TOM, RIM and BELL (11) send to the reverb, on SOUND 4 › SEND. A new project's
  reverb **SIZE** is 40 (was 90); a saved project keeps its own.
- **DRUM-X's WAVE list in order** (V10.9.53): SOUND 3 › WAVE is now **SINE, FM, METAL, BELL**, then BYTE's REF
  voices **KICK 1, KICK 2, SNARE 1, SNARE 2, TOM**, then **ten families** of the MATH formulas, dark to bright:
  **DEEP, WOOD, WARP, PIPE, GRIT, CHOP, GLASS, ZAP, BUZZ, HISS** (the 48 were measured and grouped by how bright,
  noisy and moving they sound; each family keeps the most typical one). A sound of before with one of the 48 plays
  as its family's. RATIO and MOD AMT as before.
- **DRUM-X, one set of knobs** (V10.9.52): the REF voices (KICK 1, KICK 2, SNARE 1, SNARE 2, TOM) now answer the
  knobs exactly as every other DRUM-X voice. **PITCH** is in the same Hz as SINE's (PITCH 16 is ~65 Hz on both) and
  goes as far down as up; **PMOD 0** is no sweep; **DECAY** runs ~8 ms … 2 s like the classic voices (64 ≈ 200 ms,
  with a long release); **NOISE 0** is no noise; COLOR is their drive. Switching a pad's WAVE between a classic and a
  REF voice keeps the knobs where they are. Their level is the classic voices' (the kicks and the tom ×0.8, the snares
  half). Projects and kits of before are moved onto the new scales, so they sound as they did.
- **REF voices only in the DRUM-X kit** (V10.9.52, as JIANT BYTE does it): the other factory kits (909 CLUB, 808
  BOOM, …) and the generator are back on their voices of always; a REF voice is still one WAVE away on any pad. GEN's
  mixes are coherent again (no blown kick and snare, the rest audible), and they cost less CPU.
- **WAVE, ten curated tables** (V10.9.52): **SINE**, **SAWSQ** (saw → square), **PWM** (50 % → 6 %), **BRITE** (a saw
  with the filter opening), **ORGAN** (eight drawbar registrations), **FM** (the index 0 → 5), **VOCAL** (U O A E I),
  **FOLD** (a wavefolder), **SYNC** (hard sync 1× → 5×), **RESO** (a resonant peak sweeping). Each is one idea that
  POS moves through, band-limited and at the same loudness. BYTE's sixteen formulas are gone: a project of before
  moves to the nearest table; your U1–U6 stay (now right after RESO). NOISE RISE is now RESO RISE.
- **CPU** (V10.9.52): the classic DRUM-X voices' drive is a plain gain (its soft clip was ~2.6 % of the CPU), and the
  generator's CPU model now knows each engine's cost a voice (WEST's pads the dearest): every piece it makes stays
  within CPU TEST.
- **ANALOG ACID, fixed** (V10.9.51): the filter is now the 303's. It was held open for the whole note (the voice's
  accent and the key tracking counted twice) and whistled at a high cutoff; now its loop is solved in the sample, the
  envelope sweeps it in octaves (**ENV MOD**, **DECAY**), an accent's decay is the short one (~200 ms) and accents in a
  row climb higher (the squelch). RES at the top still sits on the edge.
- **GEN ACID HOUSE** (V10.9.51): a new genre, the 909 house beat under the 303's line (accents, slides, octaves) on
  ANALOG ACID; every acid bass of the generator (BREAKBEAT's too) now plays on ACID. 30 genres.
- **MUTANT** (V10.9.50, from JIANT BYTE's MUTANT V10): **WAVE** over six, with **FM 3:1** (a bell's growl) and
  **DROP** (FM an octave under) after SQR (a project of before keeps its wave); **PATTERN** **WOW** (open → closed),
  **YOYO** (two yoys a step), **STUTTER** (four, each cut), **RISE** (closed → open); **VOWEL** **YER WAE IHA UHI**
  (14 in all); presets WOW, YOYO, STUTTER, DROP, BELL, RISE.
- **DRUM-X's REF snares** (V10.9.49): louder and clipped, the wires (the noise) well up next to the body: about 7 dB
  louder, the tail about 10 dB.
- **ANALOG ACID** (V10.9.48): **WAVE 7 is ACID**, a TB-303-style bass voice, in place of SAW3 and PLS3. A saw
  (**SQUARE**, on FOCUS in MIX's place, turns it toward the square), a four-pole filter with the 303's thin resonance
  (FILTER's CUT and RES; RES at the top sits on the edge of oscillation), the lows cut after it, and its own envelope
  on the cutoff: **EDIT 1 is WAVE · INT · ENV MOD · DECAY**. A hard note (velocity 100 or more) is the **ACCENT**: a
  higher sweep and louder. PLAY › GLIDE is its slide, DRIVE comes after. Presets **ACID** and **303 SQUARE**. A
  project with SAW3 or PLS3 plays them as SAW; REESE, HOOVER and FAT BASS are now SAW.
- **DRUM-X** (V10.9.48): the voices that are not REF (claps, hats, rim, cowbell…) about 4 dB louder through a soft
  drive, next to the REF kicks, snares and toms (unchanged). GEN's drum track 5 lower so its mixes stay as they were.
- **Fix** (V10.9.48): GLO › PADS on a drum track no longer writes or erases steps of the drum grid (its keys are the
  pads only).
- **The song in three gestures** (V10.9.47), all with a button held and the white keys F3–B3 (parts A–D):
  - **SAVE + F3–B3** **captures** the music as it is now into part A–D (**SAVED A**). Keep editing or clearing: the
    part stays as you captured it until you capture it again. GLO + G4 undoes a capture.
  - **PLAY + F3–B3** **plays** part A–D on the next bar; stopped, PLAY starts and the part plays from the top. While
    PLAY is held the keys make no sound, and PLAY alone, while playing, stops when you let go.
  - **REC + F3–B3** **writes the song**: each tap adds one pass of that part (its longest pattern's bars) at the end
    (A A B A: two passes of A, one of B, one of A). **C4** takes the last pass away, **D4** empties the song. While REC
    is held the song fills the middle of the screen, a chip a row (**A2**: part A, 2 bars).
  - **SAVE + REC**: **ALL SAVED**, every part and the song into flash at once (stopped). **SAVE + KNOB 3** (or D5):
    PLAY plays the **PART** (what you are making now, saved or not) or the **SONG**.
  - **ARRANGE** stays the place for the fine editing: which tracks sound, variations, fills and bridges, scenes.
  - Gone: the quick chain, SAVE + C4–F4 and their OVERWRITE? question, SAVE + OCT−'s RECALL, SONG REC (SAVE + E5 and
    ARRANGE's REC), and REC's CLEAR / UNDO / Q keys (clearing is SEQ + F3 or SAVE › TOOLS, UNDO GLO + G4, the quantize
    SEQ › TRACK **REC GRID** or REC + KNOB 2).
- **CLICK and COUNT-IN** stay on MENU › AUDIO (REC and 1 BAR by default); REC + KNOB 1 changes the CLICK too.
  **COUNT-IN FREE** (V10.9.29): PLAY with a track armed records a free take, PLAY again closes the loop
  and its length sets the tempo. A project opens in **LOOP**: PLAY loops the part.
- **MUTANT** (V10.9.31 – V10.9.45), engine 13 in ADDITIVE's place: a dubstep bass generator. SOUND: **WAVE** (WUB,
  SAW, GROWL, SQR; V10.9.50: FM 3:1, DROP), **MORPH**, **DRIVE**, **SUB** (V10.9.65, was ATTACK: an EQ on the whole low end); YOY: **PATTERN** (which
  steps speak), **SPEED** (one yoy a step from the note's start), **AMOUNT**, **VOWEL** (three formants: EE EH AH OH OO,
  W, Y). A built-in **CHAIN** (three bands levelled like stacked OTTs, then a clipper) gives it body. Presets YOY, WUB,
  GROWL, RIDDIM, METAL, CRUSH, TALKER, YOI, WAH, SQUELCH, OI BOI (V10.9.50: WOW, YOYO, STUTTER, DROP, BELL, RISE). An ADDITIVE sound of before plays as ANALOG's first.
- **WHEEL**: past the 16 registrations, BARS 16–19 are additive spectra (HARM, ODD, WIDE, BELL).
- **DRUM-X** (V10.9.30 – V10.9.46): the **REF** voices (KICK 1, KICK 2, SNARE 1, SNARE 2, TOM; SOUND 3 › WAVE past F48)
  (V10.9.52: in the DRUM-X kit; any pad's WAVE), with a front and a click / crack for punch and snares with a low-mid tone under the sweep; the
  **CLAP** as the 808 makes it (claps over a reverb, a band near 1 kHz, a longer tail); **KIT 2**: **ROLL** (0–8 claps
  more) and **OTT** (the track's OTT depth); **GLUE** with much more power and clipping. BODY is gone.
- **Reverbs**: **ROOM** and **GRAIN** (V10.9.32; CLOUD renamed, MOD 0 a cloud … 127 a shimmer). SPRING, SHIMMER and RESO
  are gone: an older project's SHIMMER becomes GRAIN past the middle, SPRING and RESO become ROOM.

### New in V10.9.26 (since V10.9.25)

V10.9.62 is the current public installer and emulator version (first in the installer's list; the earlier ones under it). This manual reflects it.

### New in V10.9.25 (since V10.9.20)

The public V10.9.25; the installer and the emulator give it.

- **The visual page, smooth**: only the changed parts of the screen are sent each frame (the animations were limited to ~13 frames a second); the large numbers drawn much faster; nothing sits behind the four parameters; the preset's and the chord's name at the foot; with fewer than four parameters each stays over its knob.
- **Smooth animations under load**: the UI's SLOW step starts at 70 % CPU (was 60 %) and in SLOW the pictures run at 20 frames a second (was 10).
- **ARRANGE is a grid of parts** (bars × tracks): KNOB 1 the bar, KNOB 2 the lane (SONG, T1–T6, SCENE); on a track KNOB 3 the part (past D silent) and KNOB 4 the variation; F3–B3 paint and step on; OCT+ copies the bar before, OCT− the row's own part. Rows split and join by themselves (16 at most).
- **REC on ARRANGE** (also SAVE + E5): play F3–B3 and each part is recorded as a row, as long as it sounded.
- **OCTAVE** on EDIT › LEVEL (KNOB 4): any sound by octaves, −2 to +2.
- **Compatibility**: the JAM and TAKE pages are gone (a JAM take recorded before does not play); a row's scene is on ARRANGE's SCENE lane, KNOB 3.

### New in V10.9.20 (since V10.9.07)

The public V10.9.20; the installer and the emulator give it.

- **The visual page**: on the pages with a picture (EDIT, ENV, LFO, SCL, GLO, FX…) the four parameters sit on top, under the top line, with no boxes, each value in its thermal colour. Turning a knob, its parameter grows in its place with its number large and the others shrink, gliding to their places. The pictures (envelope, filter, reverb, X-MOD…) sit underneath, whole; the beings (HOME, DRONE CLAY, an engine's EDIT 1, a kit's SOUND, FM6's colony, the MIXER) fill the screen. The drum kit is larger, MATH's caterpillar smaller and inside the screen.
- **EUCLID modifies your sequence** instead of replacing it: ROTATE turns your steps as they are, STEPS cuts or repeats it, HITS takes hits out evenly or fills the gaps (a kit's ALL: HITS% of each lane). With every value back, your sequence (or the factory pattern) is as it was. MODES, VARY and ROLE work on that.
- **JAM REC** records a part switched for every track (F3..B3) on its bar.
- **DRONE CLAY redrawn**: at rest a sphere with a face, each modulator pulling it far out along its own axis with each hit. With **KEYS ON**, the punch-in keys (D4 OCT- to F5 RANDOM and G#4 LOOP 3) act on the CLAY track alone while held.
- **Each section's button**, pressed from another section, opens on its first page (EDIT 1, SEQ STEP, GLO MIXER…); HOME and SAVE still remember theirs.
- **REC without PLAY** records steps on every SEQ page with the piano roll, not only STEP. **COUNT-IN** of 1 bar is on by default.
- **GLO › MIDI OUT**: each track's MIDI out channel (KNOB 1 the track, KNOB 2 the channel 1–16; its own by default), saved on the device, for USB and Bluetooth (for example the drums on channel 10 of an external synth).
- **CPU TEST in JIANT Studio** over USB (Projects › CPU TEST): it sends the test song, you press PLAY, it measures 30 s and puts your music back. SAVE › TOOLS › CPU TEST is no longer on the device.
- **The emulator** in the new format (the screen on top, every control under it); the lit steps show on the keys.

### New in V10.9.07 (since V10.9.03)

The public V10.9.07; the installer and the emulator give it.

- **The cards are back** (as in V10.7.23), replacing the knob balls: at the top, under the tabs, outlined in the value's colour, the name top left, the value with its unit and the gauge. The panel and the footer are back in place.
- **Larger numbers and names in the cards**: the value in a larger bold face, the name larger where it fits; a unit with no room beside its number goes into the name (RATE·HZ).
- **Chord identifier**: playing 3 or more notes on a melodic track, the header shows the root and the chord with its extensions (44 shapes: triads, sus, sixths, sevenths, 9, 11, 13 and altered; the bass after a slash when it is not the root). The fonts have no lower case: MIN minor, MAJ major seventh, - flat, + sharp.

### New in V10.9.03 (since V10.9.02)

The public V10.9.03; the installer and the emulator give it.

- **Larger knob names**: the name under each ball is drawn in a bigger font (with its unit where it fits, else the name alone).
- **A larger MATH caterpillar.**

### New in V10.9.02 (since V10.8.99)

The public V10.9.02 gathers the betas V10.9.00 to V10.9.02; the installer and the emulator give it.

- **User drum kits**: a DRUM preset saved on SAVE › USER keeps the whole DRUM-X kit; it shows as **U01–U32** after the factory kits.
- **ANIMAL › DOG** (MODE 5): barks with the keyboard's pitch, GROWL, SIZE from a small yap to a big woof, HOWL a howl (or a whine below 0); factory presets **DOG** and **HOWL**.
- **USB HOST: MIDI and audio together** from one device (another FM-1): its MIDI plays and syncs, its audio goes into an INPUT track. Not yet tested on two real FM-1s.
- **The sound's name on screen** when PRESETS loads it, on any page.
- **Animations**: no floor line and no FM arrow (the bichos float); the snail, the FM bichos and ANALOG's being wander, breathe and rest while they sound.

### New in V10.8.99 (since V10.8.96)

The public V10.8.99 gathers the betas V10.8.97 to V10.8.99; the installer and the emulator give it.

- **V10.8.97**: **option knobs** (GENE, MENU, SCL, MOD, DRUM, FM6, LOFI…) have a flat colour per state: OFF dark, ON
  violet, each option its own colour, with black or white text that always reads.
- **V10.8.98**: a new **euclidean and harmonic ARP**: the ARP page is **MODE, HITS, STEPS, OCT** (1–4, UP, DN or CTR),
  the MOD page **RATE, GATE, DEST, AMT**, OCT+ held **ROT, SRC, E2, SWING**; modes **HARM, INV, STACK2**; each hit can
  move TIMB, DEC, PAN, CUT, VEL, GATE, RATCH or OCT; **ARP tapped twice is LATCH**. Old songs sound the same. See
  [ARP](MANUAL.md#arp).
- **V10.8.99**: eight more ARP modes, **SPIRAL, SKIP, MIRROR, BOUNCE, STAIR, CHAOS, TRIAD, SHUFFL**; **SCL › SCENE is
  removed**, to return redesigned (SCL is KEY → CHORD → HARMONY; a project saved with SCENE loads and plays without
  it).

**Before you update** (compatibility): SCENE is gone; the ARP's pages changed but a stored ARP plays as before; going
back to V10.8.96 needs nothing special. Details per version: [CHANGELOG](../CHANGELOG.md).

### New in V10.8.96 (since V10.8.82)

The public V10.8.96 gathers the betas V10.8.83 to V10.8.96; the installer and the emulator give it. Each item is
described in its chapter, marked **(V10.8.xx)**.

- **The name and the look**: **JIANT FM · BIO Synthetic System**, with the **Mitosis** boot (JIANT in capitals over
  FM); a round UI: knobs as **thermal balls** that change colour with the value, faders as **tubes**, bars as **pills**,
  no rectangles left; **coloured background dots** that move like microscopic beings; the engine creatures wander,
  **MATH's worm walks**, **DRONE CLAY** is a mass each hit stretches; **RADIO ONDA**.
- **GEN rewritten**: verse, chorus and break with their own chords and a hook lead; an **ostinato bass** or a
  **tonic pedal** under moving chords; **minor and modal** harmony coloured with sevenths, ninths and sus4.
- **SEQ EDIT** moves the sequence live as KNOB 4 turns; **one UNDO per turn**.
- **Bluetooth** advertises as **JIANT FM-1** (pair it again if you paired it as JIANT BIO).

Version by version:

- **V10.8.83–V10.8.84**: a new engine, **WAVE**: JIANT BYTE's 16 waves as wavetables, A and B with POS, WARP, MIX,
  DETUNE and SUB, 26 presets; V10.8.84 adds the user tables **U1–U6** from JIANT Studio's wavetable editor. See
  [WAVE](MANUAL.md#wave-wavetables-v10883v10884).
- **V10.8.85–V10.8.86**: **GLO › PADS**: the white keys 1–6 play each track as a pad (PLAY, MUTE, RESET; RESTART or
  RESUME; QUANT; LATCH), the black keys' hints on screen. See [PADS](MANUAL.md#pads-glo--pads-v10885).
- **V10.8.86**: **FX + KNOB 1** is the master **DJ FILTER** (CRUSH, THROW and DEPTH are gone); **FX › REPEAT** starts on
  the next beat, in phase; **SAVE LOOP** goes into one part (**LOOP A–D**, OCT+ KEEP / OCT− CLEAR); lower background
  noise; new ADD and WAVE pictures.
- **V10.8.87–V10.8.88**: tails without bit-crush: the DAC gets 24 bits and the voices' mix keeps its bits.
- **V10.8.89**: **GLO › ENV**, the **GLOBAL ENVELOPE**: ATK, DEC, SUS and REL scale every track's envelope at once. See
  [GLOBAL ENVELOPE](MANUAL.md#global-envelope-glo--env-v10889).
- **V10.8.90–V10.8.91**: **LIFE** extreme and evolving (past 80 each knob its whole range; who moves whom changes every
  4 bars) and a dynamic **LIFE FX** (throws to the reverb and the delay, tails cut at bar ends, send patterns).
- **V10.8.92**: **SEQ EDIT** moves the sequence as KNOB 4 turns (SHIFT, TRANSP, OCTAVE, NUDGE, ROTATE, STRETCH); the
  Mitosis boot; the creatures wander; RADIO ONDA.
- **V10.8.93–V10.8.95**: the round look (knobs as thermal balls, faders as tubes, bars as pills, no rectangles); **GEN
  rewritten** (verse, chorus and break with their own chords, a hook lead); the name: JIANT BIO in V10.8.92–V10.8.94,
  **JIANT FM · BIO Synthetic System** again from V10.8.95; DRONE CLAY drawn as a mass.
- **V10.8.96**: coloured background dots that move like microscopic beings; **GEN**: an ostinato bass or a tonic pedal
  under moving chords, minor and modal harmony with sevenths, ninths and sus4.

**Before you update** (compatibility): FX's old knobs CRUSH, THROW and DEPTH are gone; SAVE LOOP no longer clears B–D
unless you pick OCT− CLEAR; LIFE above 60 and LIFE FX above 0 sound different; GEN gives another song for an old seed
(saved projects do not change); renders differ in the lowest bits; Bluetooth's name was JIANT BIO in V10.8.92–V10.8.94
(pair again). Details per version: [CHANGELOG](../CHANGELOG.md).

### New in V10.8.72 (since V10.8.48)

The versions V10.8.49 to V10.8.72 in one list. Where a chapter below still describes the earlier screen, this list is right.

- **V10.8.82**: a **second code part** in flash (as JIANT BYTE has) holds the web editor's commands and GEN's
  generators: about 32 KB free in the app for what comes next; the sound is V10.8.81's, bit for bit. The web installer
  writes it with the app; if it is missing the screen says **FLASH PART MISSING** (see
  [The firmware](MANUAL.md#the-firmware)). Going back to V10.8.81 needs nothing special.
- **V10.8.81**: a new **REVERB › ROOM**, bigger, diffuse and always stereo (SIZE grows the room too); on ROOM, REVERB
  2's **MOD** knob is **DIFF** (the tail's diffusion) and **WIDE** opens further; SHIMMER and CLOUD ride it. Projects
  with ROOM, SHIMMER or CLOUD sound different; ROOM costs about 1.4 % more CPU than the old plain one. See
  [Reverb](MANUAL.md#reverb-five-models). With it (V10.8.80): **FX › EQ** draws its four bands again as bars, and DRONE CLAY
  projects saved in V10.8.21–V10.8.26 open with CLAY off.
- **V10.8.79**: **DRONE CLAY's keys**: with CLAY on (RUN SONG or FREE) a key plays its note (REC records it) and strikes
  the MOD picked on the CLAY pages; recording, the strike goes on that MOD's **line**, which plays instead of its
  EUCLID. The page shows the last key's card. The gesture banks on OCT− / OCT+ and the degree keys are gone: OCT is the
  octave again. See [DRONE CLAY](MANUAL.md#drone-clay-seq--clay-v10821).
- **V10.8.78**: **MATH › MORE**: **TIME** (V10.8.77: LOCK, the new default, keeps the formula's rhythm on every key;
  KEY as before; TEMPO follows the BPM) and, on BYTE, **ALGO B** and **MORPH** between two formulas. A step's **RAMP**
  without a lock is now the MOD matrix's source **RAMP**. Fixed: a RAMP on an empty DRUM step is kept when you lock a
  parameter there. New GEN pieces with MATH load TIME LOCK (older projects open with KEY and sound the same).
- **V10.8.76**: on a SEQ page with LEN over 16, the screen says **PRESETS: STEPS 1-16 OF 64** (the first three times
  after power-on): PRESETS moves the step cursor, the way to steps 17–64.
- **V10.8.75**: **MATH › ALGO USER**: each MATH track can play a formula of its own, written or generated in the
  editor's **MATH** tab (JIANT BYTE's formula format), heard there and sent to the track. Up to 64 bytes, read at most
  11,025 times a second, up to 4 USER voices at once; saved with the project. MATH on **B33–B48 / F33–F48** now saves
  (it gave **SAVE FORMAT ERROR 4**), and the sound no longer clicks when it stops on the crash screen, on entering
  update mode or on the restart after an update. The CPU is as in V10.8.74 unless USER plays; see
  [MATH › ALGO USER](MANUAL.md#math--algo-user-a-formula-of-your-own-v10875).
- **V10.8.74**: **FX › GATE**, REVERB's third page (after REVERB 2): **KNOB 1 REV** the reverb's gate, **KNOB 2 DLY**
  the delay's, 0–127, reached by SELECT. The OCT+ held + KNOB 4 shortcut on REVERB and DLY still works; its footer
  hint is gone. The sound and the projects are as in V10.8.73; see [Reverb](MANUAL.md#reverb-five-models).
- **V10.8.73**: OTT's **DEPTH 85–100** is an extreme zone for ultra-compressed, saturated basses (dubstep). 0–80
  sounds exactly as in V10.8.72; see [OTT](MANUAL.md#ott-fx--track-v10871).

**Sequencer**
- **SEQ EDIT** (V10.8.49–V10.8.53): hold **SEQ** on a SEQ page. It replaces SEQ TOOLS. KNOB 1 / KNOB 2 pick the steps,
  KNOB 3 the ACTION, KNOB 4 its amount, **D5** or **OCT+** does it, **F#5** is UNDO / REDO. 25 actions: STRETCH,
  SQUEEZE, REPEAT, NUDGE, ROTATE, SHIFT, REVERSE, DUP, TRANSP, OCTAVE, INVERT, STUTTER, ARP, MUTATE, GEN, RANDOM and more.
  No selection: the whole track. See [SEQ EDIT](MANUAL.md#seq-edit-seq-held-v10853).
- **Steps by the keys** (V10.8.50–V10.8.51): two or more step keys held select those steps (**SEL 5-8**); step keys
  held + **EDIT** clear them; COPY, PASTE, DUP and CLEAR say which steps (**COPY 5-8**). See
  [Copy, paste and duplicate](MANUAL.md#copy-paste-and-duplicate).

**Saving**
- **OVERWRITE A?** (V10.8.52): SAVE + C4–F4 or SAVE + OCT+ over a part with music asks first (OCT+ yes, OCT− no), once
  a part. **GLO + G4** puts the part back as it was. See [Quick store](MANUAL.md#quick-store-while-playing-save-layer).
- **A saved generator draft is a project** (V10.8.52): SAVE › PROJECTS › SAVE says **SAVED SONG n** and that project is
  the open one from then on; RESTORE LAST brings it back. ARRANGE's OCT+ says **ROW DUPLICATED**.
- **Old projects** (V10.8.51): a project from before V10.7 says **OLD PROJECT: OPEN IN STUDIO** and is never erased.
  Felucca's first settings (PER1, PER2) are no longer read (V10.8.59). See
  [Old projects and old settings](MANUAL.md#old-projects-and-old-settings-v10851-v10859).
- **JIANT Studio** (V10.8.51, V10.8.54): a project library (list, rename, copy, move, delete from the phone or the
  computer) and a converter that opens the old projects.

**Sound and the generator**
- **OTT** (V10.8.71): a two-band compressor on every track, **FX › TRACK › OTT** (DEPTH, TIME, UP/DN, X-OVER), from JIANT
  BYTE. V10.8.72: a much harder law (up to +36 dB up towards −18 dBFS, 20:1 over −22 dBFS, then a soft clip, never over
  −0.3 dBFS), DEPTH squared up to 70 and steeper above, TIME **48** by default (a V10.8.71 project's TIME opens 24
  lower). See [OTT](MANUAL.md#ott-fx--track-v10871).
- **DIST TYPE** (V10.8.72): six new types made from JIANT BYTE's formulas, **6 RING**, **7 STEPS**, **8 XOR**, **9 WOB**,
  **10 SFOLD** and **11 SAT**. SOFT … AMP keep 0–5, and old projects sound the same. See [Per track](MANUAL.md#per-track).
- **The generator** (V10.8.68–V10.8.72): JIANT BYTE's song plans (templates by genre, 2 to 5 minutes, fills), each
  section its own automation (grich), call and response and EXPLORE's cut back, the drums' punch back, NEO CLASSIC with
  no drums. No piece goes over −1 dBFS before the master (V10.8.51). V10.8.72: OTT on the electronic genres' drums and
  bass, and in one seed in two on the lead; RESOUND sets it too (see [GEN](MANUAL.md#gen--the-song-generator-home--select)).
- **MATH**: **WAVE SYNC** (V10.8.62) locks the formula's rhythm to the tempo, with the new preset **BYTE SYNC**; **LOOP**
  (V10.8.66) repeats it every 4 BAR … 1/32.
- **MOD AMOUNT** (V10.8.51): −200 … +198 %; 100 % sweeps the whole range.
- **DRUM-X** (V10.8.49): one GAIN, on LEVEL (KIT 2's KNOB 4 is gone; kits sound as before).
- **USB MIDI host** (V10.8.69): more keyboards are accepted, and the connection is tried three times.
- **RESOUND** (V10.8.54): **GLO + A4** gives every track a new sound, the song kept. See
  [RESOUND](MANUAL.md#resound-glo-held--a4-v10854).

**Screen**
- **Big titles and the knob footer** (V10.8.65): a page with no picture shows its name large; a knob turned says its page
  on the footer (**LFO RATE 1.24 HZ**). See [Big titles, the knob footer and the banners](MANUAL.md#big-titles-the-knob-footer-and-the-banners-v10853v10865).
- **OCT+ hints and banners** (V10.8.53–V10.8.54): a page with OCT+ gestures says them in its footer; RESTART, SD MUTED,
  LANE, REC GRID, PROJECT n, ALL UNMUTED, ROOT, QUANTIZE and A > B NEXT BAR are said on screen; the count-in is one line,
  **4 3 2 1**.
- **HOME › MACROS** is back (V10.8.64), ECO's third page, with **DICE MACROS** (HOME + SELECT). **LIFE**: KNOB 3 is
  **STEREO** (was PUMP), and every depth goes further above 60. See [The sections](MANUAL.md#the-sections-and-their-chains).
- **HOME › BEING › VISUAL** and **MENU › DISPLAY › SAVER** (V10.8.56–V10.8.67): pictures from FM's own graphics that
  move with the music, on the whole screen. V10.8.72: every frame is drawn, with fewer points under load (about 20
  frames a second where it drew 3 to 7). See
  [VISUAL and SAVER](MANUAL.md#visual-and-saver-v10856v10867).
- **MENU › DISPLAY › PANEL** (V10.8.63): AUTO / A / B, for the screens of the late-2026 units. See
  [PANEL](MANUAL.md#panel-the-late-2026-screens-v10863).
- **SCL › CHORD** names each degree's triad (**D-**, **E°**, **F**; V10.8.59). FX's DELAY draws its echoes as columns
  (V10.8.53). The creatures are drawn closer to their originals (V10.8.54–V10.8.55).
- **Gone for room**: ABOUT's AUDIO LOAD lines and SEQ › STEP FX's RAMP curve (V10.8.49), FX › MASTER › EQ's curve (V10.8.53; since V10.8.80 the four bands are drawn as bars).
- **Less CPU** (V10.8.60): more of the sound runs from RAM; the sound is the same bit for bit.

### New in V10.8.48 (since V10.8.21)

The versions V10.8.22 to V10.8.48 in one list. Where a chapter below still describes the earlier screen, this list is right.

- **GATE on the reverb and the delay** (V10.8.44): on **FX › REVERB** and **FX › DLY**, hold **OCT+** and turn
  **KNOB 4**: its card reads **GATE** (0–127; 0 off). The return stays open while something is sent to it and shuts a
  while after that falls silent (16: a 1/16, 64: a quarter, 127: two quarters), cutting the tail: a gated room, echoes
  that stop with the phrase. Saved with the project. See [Delay](MANUAL.md#delay) and [Reverb](MANUAL.md#reverb-five-models).
- **A LEVEL page on every engine** (V10.8.44): EDIT's first group ends with **LEVEL**: **GAIN** (0–12 dB), **LEVEL**,
  **PAN** (on a kit after KIT 2). GAIN left ANALOG's and PHASE's MORE page; OCT+ held + KNOB 4 on EDIT 1 still reaches it.
- **The ARP in time** (V10.8.45): while the transport plays an arpeggio starts on its RATE's grid and stays on it;
  recorded, each of its notes lands on its own step. See [ARP](MANUAL.md#arp).
- **The header's load is a number** (V10.8.45), 0–99, where the five bars were. **MENU › ABOUT** lost the CPU clock
  and rails lines (V10.8.45); **LAST CRASH** is still there (V10.8.46). The velocity diagnostic is gone from the
  firmware: [VELOCITY_DIAG.es.md](VELOCITY_DIAG.es.md) is for older versions.
- **The song's words** (V10.8.47): SAVE › PART SLOTS' KNOB 2 is **PLAY/EDIT** (was LOAD; while the loop plays the part
  comes in on the next bar); the SAVE layer's STORE A–D are **SAVE A–D** (the screen says **SAVED A**); PLAY's mode
  LOOP is **PART** (PART / SONG); a song's END LOOP is **REPEAT** (the footer: **40 BARS · END REPEAT**); a part box
  with no name shows its bars in the song (**12 BARS**) instead of USED, and **PLAYING** instead of NOW; the chips'
  legend reads **ARRANGE  PART+BARS**; on JAM and TAKE, SEQ is **PART** and CAMBIO is **SWITCH**.
- **GENERATOR** (V10.8.43–V10.8.48): it leaves **SCL › HARMONY** as you set it (on, the piece sits on the key's tonic
  and HARMONY moves it); sections half as long, and a section that comes back is varied; RADIO's loop changes every
  16, 8 or 4 bars by tempo, and a STOP in the piece's last bar stops; every part moves (slow free LFOs on the filter
  and the shape, the pan), real envelopes by role (no part held at full sustain but organs and drones; leads little
  sustain and a long release), chords, leads and arps with their own filter type (BP, or HP with KEY TRK 100), the
  track's GAIN making up the level; a chord part on a lead's sound without its vibrato; PHONK always the drift; JAZZ's
  hats at half. See [8](MANUAL.md#8-dice-and-undo).
- **RADIO and MOOD** (V10.8.39–V10.8.41; HOME › GENERATOR 4): **KNOB 3 RADIO** ON / OFF: when the song's last row
  ends (a loop: after 16 bars, 32 above 110 BPM; since V10.8.45 16, 8 or 4 bars) the generator makes the next piece by itself and it comes in on the
  bar line, ENTRY's way. It only goes on while a generated draft plays, not with FORM MY LOOP; press OCT+ once to
  start. **KNOB 4 MOOD**, CALM … MID … DANCE: it moves the energy and the drums (CALM: the kit lighter, gone near the
  end; DANCE: drums in every piece, the kick on the beats), with GENRE RANDOM it also leans the genres by their tempo,
  and in EXPLORE it moves the tempo. Neither is saved with the project. See [8](MANUAL.md#8-dice-and-undo).
- **GENERATOR** (V10.8.39–V10.8.42): every genre retouched (its own traits, riffs, drums and mix), the kick tuned to
  the key, the genre **FUGA** removed (29 genres), HARD BASS with a DONK bass, DREAM POP's two arrangements, IDM
  AMBIENT from 76 BPM.
- **In time** (V10.8.40): the tempo is exact and every track takes its place from the transport, so after a LEN or
  DIV change, EUCLID, a mutation or a variation of another length a track is back with the others at its next step.
  **RESYNC**: hold **SEQ** and press **PLAY** while it plays: every track from its first step on the next bar, without
  stopping (GLO + PLAY is still the RESTART at once).
- **DJ FILTER on MIXER** (V10.8.38): on GLO › MIXER a tap of **OCT+** turns KNOB 4 between **BPM** and **DJ FILT**.
- **SEQ › NOTE is back** (V10.8.38), after STEP: FOCUS, PITCH, MOVE, MICRO. **SEQ › BAR**, the **PHRASES** pattern
  loader and **GLO › SYSTEM 2** (MIDI) are gone.
- **TRANS** (V10.8.38): SCL › CHORD's KNOB 4, the track's transpose (±24 semitones).
- **GAIN on every engine** (V10.8.38): on the engine's first EDIT page, **OCT+ held + KNOB 4**: 0–12 dB (since V10.8.44 also on the LEVEL page).
- **KEY TRK NOTE in tune** (V10.8.38): on LP and HP the resonance's peak sits on the note.
- **SWARM** (V10.8.38): **WAVE** on SWARM 2's KNOB 4 (the sine, or one of eight FLOAT formulas), a tag on the picture
  that says what it hears (**ALONE**, **AIR n**, **PROX n**, **AIR OFF**), and **MODE >T1 … >T6**: SWARM's notes play
  that track's engine.
- **KEY TRK on FILTER** (V10.8.37): on EDIT › FILTER, **OCT+ held + KNOB 2** (CUT's) picks **OFF / 50 / 100 / NOTE**,
  with a tag on the curve. At 50 and 100 the cutoff follows the key (100: a semitone a semitone, around C4), on every
  type, the combs too; NOTE is 100 with the final cutoff on the semitones: MOD SEQ › CUT plays tuned resonances. A
  track's, saved with the project, OFF by default.
- **MUTATE without a page** (V10.8.37): EVERY is a tag in EUCLID's picture ("EVERY 4"); set it with **OCT+ held + KNOB
  4** on EUCLID. OCT+ alone (when let go) mutates; OCT− goes back to the anchor.
- **Factory sounds retouched** (V10.8.37): sends by role (basses dry, leads more delay than reverb, pads more reverb),
  a late vibrato on the leads, the plucked strings darker when played softly, and movement on the sounds that had none
  (the kits, ANIMAL, WEST's struck ones and basses).
- **FX › DIST, KNOB 4: NOISE** (V10.8.36; 0–127, a track's): a noise that moves the gain and the tone inside the
  distortion: grain stuck to the note, not a hiss added (silence stays silent). Not on the AMP type.
- **FX › CHORUS, KNOB 4: MIX** (V10.8.36; 0–100 %, global): at 0 the chorus as it was; towards 100 each track's dry
  sound goes down by its CHORUS send and one modulated voice is left, in the middle: MIX 100 and the send whole, a
  vibrato.
- **CLOUD reverb** (V10.8.36): it starts with the note (no longer like a late delay); half the grains read just
  behind the present and the others 1, 2 or 3 sixteenths back, by the tempo; the tail a little lower.
- **GENERATOR** (V10.8.36): the mix by genre (the lead and the arp up where they were buried, less reverb on a club's
  stabs, the kick's DUCK stronger) and EXPLORE with the lead / arp dialogue.
- **DRONE CLAY, complete** (V10.8.27–V10.8.31; see [DRONE CLAY](MANUAL.md#drone-clay-seq--clay-v10821)): each modulator has its
  own **RATE** on the bar's grid (1/64 … 4BAR, dotted, triplets and polyrhythms), the drone has **PITCH** (−24 … +36
  semitones), the hits (KICK, SNARE, HAT…) are a drum on any engine, and there are four pages: **DRONE CLAY · CLAY MOD
  · CLAY RHYTHM · CLAY TIME**. Under the scope, a thin bar a modulator shows what it adds now. A modulator at
  **AMOUNT 0** strikes nothing, and at **RATE HOLD** the drone is never struck again. **The keys play gestures** (the
  whites) and **the drone's degree** (the last seven); **RUN** has four values: SONG, FREE, SONG NOKEY, FREE NOKEY.
- **WEST › DUST** (V10.8.28): 1 to 95 is white noise going into the folder with the core (it folds and passes the gate
  with it: inside the timbre, not beside it); 96 to 127 is **METAL**, a metallic tone instead of the noise. It no
  longer crackles.
- **MUTATE is back, compact** (V10.8.35; without a page since V10.8.37): EUCLID's pattern mutates by itself every
  **EVERY** bars (OFF, 1, 2, 4, 8). On EUCLID, **OCT+** mutates and **OCT−** goes back to the anchor. See
  [MUTATE](MANUAL.md#mutate-v1016-no-page-since-v10837).
- **LIVE is back, compact** (V10.8.35): on **SEQ › STEP FX**, the **black keys 1–9** change live how the selected
  track's sequence walks: RATE x2, x3/2, x2/3, REVERSE, PING-PONG, RANDOM, THIN, GIRO − and GIRO +. See
  [Live sequences](MANUAL.md#live-sequences-the-black-keys-of-seq--step-fx-v10835).
- **EUCLID** (V10.8.35): on a melodic track **KNOB 4 is ROLE** (MELODY, CHORDS, BASS, ARP) and the MODES page is named
  **MELODY** (CONTOUR, RANGE, MOTIF, VARY). The picture is one ring of dots.
- **FILTER** (V10.8.35): the types **MS20** and **LP24** are gone (TYPE: LP, HP, BP, COMB, COMB-). A project or a user
  preset that used them opens with LP.
- **ENV › STAGE** is gone (V10.8.35): ENV's chain is ENV · ENV DEST · ENV 2. LOOP stays on ENV DEST.
- **FX › PUNCH IN** (V10.8.27, V10.8.33): the PUNCH LANE page and the lane's picture are gone; the punch-in lane itself
  stays (REC records it, the generator uses it).
- **MOD** (V10.8.22): turning a slot's SRC or DEST shows the whole route in full names ("LFO > FILTER CUTOFF"; E1–E8
  by the engine's own names), with HELP OFF too.
- **DRUM-X** (V10.8.32): the MATH formulas used as FM modulators sound clean, without steps.
- **GENERATOR** (V10.8.34): twelve more progressions, the contrast section with a progression and a register of its
  own, motifs with a signature leap, more call and response, and a dialogue between the lead and the arp.
- **JIANT Studio and the editor** (V10.8.23–V10.8.26, V10.8.33): the FM-1's screen mirror (only the rows that changed
  are sent), and the FM-1 tells which section, page and layer you are on, for Studio's live guide.

### New in V10.8.21 (since V10.7.81)

The betas V10.8.1 to V10.8.20 in one list. Where a chapter below still describes the older screen, this list wins.

- **Song mode** (HOME › ARRANGE): play the four sequences A–D of every track live (F3–B3 pick A–D on
  all tracks, OCT+ GO, OCT− STOP, CAMBIO sets when a change lands). **REC** records the take; **K4 LOCK** plays it back
  and what you play over it is marked **YOU**; with a track selected, **REC** redoes that track for one round and
  **OCT−** undoes it. **TAKE** edits the changes (K1 pick, K2 move, K3 sequence, K4 bars, OCT+ new, OCT− delete). A help
  line on JAM and TAKE says what to do next (MENU › DISPLAY › HELP OFF hides it). GLO › LIVE is gone: JAM plays the
  sequences live.
- **Step components you play** (SEQ › STEP FX): the **PRESETS knob picks the step**; the 16 white keys play components
  while held — STUTTER, STUTTER /2, /4, RATCHET x2 x3 x4 x8, ARP UP / DOWN / UP-DOWN, OCTAVE UP / DOWN, RANDOM, TRANSPOSE
  +2, CHORD, MUTE — and with **REC** they are written into the step with their value and length (into COMP, or COMP 2
  when COMP is taken). A big **banner** names the key and what it does while held (also on the FX layer's punch-ins).
- **DRONE CLAY** (SEQ › CLAY, from JIANT BYTE): a sequencer per track — a very low drone in the track's own voice (RATE
  re-strikes it with the transport, or holds it) and four modulators (shape, euclid, amount, decay, gestures) aimed at
  any of the track's parameters; note gestures (ARP, CHORD, HIT) play on the scale. On MONO / LEGATO it yields the voice
  to the steps; a TIME or PITCH punch-in restarts it from its first hit.
- **Which track you are on, always**: a bar on top reads **TRACK N / ENGINE** in the track's own colour (T1 yellow, T2
  orange, T3 red, T4 magenta, T5 violet, T6 blue); the same colours on the mixer, the beings, JAM and TAKE.
- **Macros as destinations**: LFO › MACROS — KNOB 1 picks the macro, its destinations add up (16 routes in all); in the
  MOD matrix M1–M4 are destinations, not sources.
- **Redesigned screens**: FX in the HUD look (DELAY's echoes a tunnel, REVERB cells, CHORUS L/R orbit, SLICER, MASTER,
  DIST); FX › SENDS as columns; GLO › MIXER channels; ENV as layers of the last notes; LFO as a satellite writing its
  wave; EDIT › FOCUS a horizontal heat bar with the parameter's whole name and its modulation; ARRANGE and GENERATOR a
  living score (sections as wide as their bars, one lane per track); SCL › KEY the scale's whole name, its notes and
  degrees; SCL › CHORD the chord really played (D MIN7…), its notes and intervals, the seven degrees' chords. Names are
  whole where they fit (ECOSYSTEM, GENERATOR, MIXER, MODULATION…).
- **Power-on**: the boot "Six threads" with the signature drawn smooth and the version shown; the **click at power-on**
  is gone (the output opens after the audio has started, then fades in).
- **Removed for room**: GLO › LIVE, SEQ › STRETCH, MUTATE, the sequence dice (SEQ + SELECT; the sound dice stays), GLO ›
  GLOBAL COMP, ENV › TRACKS and the one-time teaching hints. Old projects open: their settings are kept and ignored. (MUTATE and LIVE came back, compact, in V10.8.35: see above.)

### New in V10.7.81 (since V10.7.16)

The betas V10.7.17 to V10.7.80 in one list. Where a chapter below still describes the older screen, this list wins.

**Drums**
- **DRUM-X in 8 pages**: KIT (MORPH SNAP TONE DECAY), KIT 2 (NOISE BODY GLUE GAIN), SOUND (PITCH DECAY LEVEL),
  SOUND 2 (NOISE COLOR PMOD), SOUND 3 (WAVE FILTER P.ENV), SOUND 4 (SIDE SEND KEY MAP), CROSS MOD, FILTER. **BODY** is
  the shell's resonance; **GAIN** is clean, 0 to +12 dB.
- **MATH formulas**: SOUND 3's WAVE goes on past SINE FM METAL BELL and the REF voices to ten families of formulas (V10.9.53: **DEEP … HISS**; F01–F48 before), a MATH formula as the sound's FM
  modulator, played as a wavetable and drawn on screen (four moments, cold to hot). **RATIO** (¼ … 16, 24 values) on
  KNOB 4, **MOD AMT** in COLOR's place. Two kits are made of formulas, **GLITCH FM** and **MATH LAB**; EDIT + SELECT
  (DICE) gives about half the sounds a formula of their own.

**Engines**
- **MATH MORPH**: ALGO B (where CHIP was) and MORPH A → B (where BEND was) glide from one formula to another.
- Every engine like the kit: FILTER (TYPE CUT RES IMAGE), PLAY (POLY GLIDE UNISON VEL), **GAIN** 0 … +12 dB clean.
- EDIT's pages by their names, the extras on one **MORE**, now **before PLAY**; **FOCUS** drawn in heat colours.

**Harmony and sequences**
- **SCL › HARMONY**, its own tab (KEY CHORD HARMONY SCENE): PROG LENGTH EVOLVE SKIP; every melodic sequence follows the
  progression, shown as roman numerals in the key, the playing chord lit. CHORD's sets: POP JAZZ SOUL DREAM QUART.
- **EUCLID › MODES › ROLE** (MELODY CHORDS BASS ARP) writes over the harmony the other tracks play; CONTOUR RANGE
  MOTIF shape the melody.
- Step components: **RAMP** (END: BACK HOLD PING), **FILL** (where LOCK was); STUT and RATCH on the tempo grid.

**Performance**
- Hold **FX**: a map of **named cells** (the effects by name, M1–M4 on top, the mutes T1–T6 below).
- **Punch-in editor**: OCT+ on FX › PUNCH IN (or FX + OCT+). Each key: WHAT (an effect, or a parameter: M1–M4, CUT,
  PITCH, TIMBRE, VOLUME, PAN, DIST, CHORUS, DELAY, REVERB, VIBRATO), HOW (HOLD LATCH QUANT, or RAMP UP / DN, SINE,
  STUTTER, S&H), AMOUNT (−100 … +100 %) and TIME (1/16 … 8 bars); two slots, A and B. New effects: REVERSE, FREEZE,
  TAPE STOP, PITCH UP / DOWN, STRETCH. FX › PUNCH IN's knobs are the macros M1–M4.
- **LIFE** (HOME › LIFE): the tracks move each other (FILTER TIMBRE PUMP FX).
- SCENE plays on the live tracks only; its **LEADER** can be the keys or a track's notes.

**Generator (GENE)**
- Seeds are fused (A+B in the name), never the same throw twice; it waits for the bar while playing; GENE 4: KEY NEW / KEEP.
- DUBSTEP (the wobble, its rate moving; MATH basses), SHOEGAZE, METALCORE, CUMBIA villera, eight more progressions
  (neo-soul, jazz, IDM, progressive); each genre its FX STYLE; MATH, WEST and STRING more often.

**Screens and settings**
- The song's pages live in HOME › SONG: TIMELINE ARRANGE PARTS CLIPS (SAVE saves and loads).
- **MENU › DISPLAY › PRESETS**: SCROLL (the knob walks the sounds) or MENU (the list opens as you turn).
- **MENU › HELP**: a knob's meaning in the header where it is not obvious. Oscilloscopes instead of decorative bars.
- Defaults: LARGE off, CLICK on REC, COUNT-IN 1 BAR.
- **GLO held + G4: UNDO.**

The **beta V10.8.1** redesigns the song mode (each track its sequences A–D, CAMBIO, a JAM take with LOCK); it is not
in this version. See the README.

### Since V10.6c

Everything since V10.6c, the last public version, in one list; each item links to its place in the manual.

**Before you update**
- **6 songs, not 8** (V10.6p). Songs 7 and 8 no longer open: their flash is kept for a drum sample bank. Move them
  into 1–6, or save a complete backup first (the editor's **Save backup**, or the installer's backup); the backup keeps
  all eight, and a restore says which songs stayed only in the file.
- **Very old projects retired** (V10.6s): projects saved by JIANT before 1.0.3 (FUN1 to FUN6) are refused and left
  untouched, and a DIGITAL sound loads as FM6's init. Open them in an earlier version (V10.6c) and save them again there if you still need them.
- **Older projects retired** (after V10.7.13, room for GENE's FORM MY LOOP): projects and backups saved in the
  formats FUN7 to FUNB (Felucca 1.0 / 1.1 and JIANT up to 0.5) are no longer read; at power-on such a project shows
  **OLD PROJECT: NOT READ** (since V10.8.51: **OLD PROJECT: OPEN IN STUDIO**, see
  [Old projects](MANUAL.md#old-projects-and-old-settings-v10851-v10859)) and its slot is empty (the flash keeps it until you save over it). The web editor cannot
  convert them: open them in V10.7.13 or earlier and save them again there (that saves today's format). Also gone: the
  old user presets' conversions (SAMPLE PERC, TRIO, LOFI's chips, 0.3 / 0.4 values: such a preset loads as stored, a
  retired engine's playing as ANALOG), a retired engine's track in a project now gets ANALOG's first preset (not its
  nearest sound), and ADD's own creature (ADD draws the being, as the other engines did before 0.9.6).
- **Newer FM-1 units** (V10.6z): the FM-1s sold from late 2026 (logo on the front) have another flash chip. Older
  JIANT versions ran on them from RAM only (no saving, no GENE, no updates from the device); this version saves
  normally. If yours did not keep your songs, update.

**Songs**
- SAVE opens on the song: **TIMELINE**, **PARTS** and **CLIPS** (V10.6o, V10.6s), then SECTIONS. See
  [TIMELINE, PARTS and CLIPS](MANUAL.md#timeline-parts-and-clips-save--song).
- **A song keeps the sounds you change while it plays** (V10.6z8); EDIT > **RECALL** brings a track's section sound back.
- **SAVE SONG AS** copies a whole song into another project (SAVE > PROJECT).

**Drums and the generator**
- **DRUM-X**: a quality pass (V10.6q), a classic CMOS cowbell, the **EXTENDED** key map by default with real fills
  and every sound chromatic (V10.6r), ACOUST gone (V10.6o), the punchy kicks and bright hats back (V10.6z9). See
  [The keys in V10.6r: EXTENDED](MANUAL.md#the-keys-extended-v106r).
- **GENE** (HOME's generator, GEN until V10.6m) plays the owner's curated genres, CUMBIA, EBM, BAILE FUNK, PHONK, HIP
  HOP (trap, drill, pluggnb, boom bap or lofi), JAZZ at every tempo and TECHNO ROCK (rock or synth 80s) among them.
  SCL > SCENE's DRUM role can take a kit generated for the genre (**SCENE DRUM GEN**).
- The **thermal palette** everywhere: every note its own heat, the piano roll coloured by pitch class (V10.6w).

**Sequencer**
- Step component **RAMP** replaces JUMP (V10.6v): a step's parameter lock glides there over 1–32 steps or 1–16 bars.
- **REC keeps the feel** (V10.6z4): note lengths, legato as SLIDE, the velocity as played. **GATE 100 %** for new tracks.

**Playing**
- **Key velocity and aftertouch** (V10.6z7, after Charles Vestal's *Velo*): F3..C5 sensed, each key calibrated as you
  play; without VELOCITY, VEL MIN or AFTERTOUCH menu settings. See
  [Key velocity and aftertouch](MANUAL.md#key-velocity-and-aftertouch-v106z7).
- **Expression keys** (V10.6z4): a note held + OCT− a vibrato, + OCT+ a bend (MENU > AUDIO > **OCT BEND**).
- **SWARM** (EXT's Bluetooth instrument): a melody from how near you are, FAR / NEAR morph, the scale walk and
  **CHAOS** (in SELF's knob place). See [EXT › SWARM](MANUAL.md#ext--swarm-a-melody-from-how-near-you-are-v106z6).
- FAR / NEAR calibration now takes the median of 2.5 s (**HOLD STILL**) (V10.6z8).
- **VOICE** no longer clips on open vowels; WORDS has **CONS**, the consonants' length (V10.6y).

**Connections**
- **NRPN** for every automatable parameter, knob moves sent as NRPN with MIDI OUT ALL (V10.6z3): [docs/NRPN.md](NRPN.md).
- The editor protocol is a versioned contract (1.2): [web/EDITOR_PROTOCOL.md](../web/EDITOR_PROTOCOL.md).
- The second core starts only on the stock power settings (after a SAFE START: one core) (V10.6z2).
