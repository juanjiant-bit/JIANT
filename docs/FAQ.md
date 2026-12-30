# JIANT FM — Frequently asked questions

**For JIANT FM V10.9.78 (beta) on the M-VAVE FM-1.** These are the questions testers actually asked, with the answer
that works today. Your version: **MENU › SYSTEM › ABOUT**. Names in **bold** are what the device shows.

> *Versión en español: [FAQ.es.md](FAQ.es.md).* · New here? [Your first 10 minutes](FIRST-10-MINUTES.md) ·
> [Cheat sheet](cheatsheet-controls.pdf) · [Manual](MANUAL.md) · [What's new](WHATS-NEW.md)

**Contents:** [Install and connect](#install-and-connect) · [Sound and tracks](#sound-and-tracks) ·
[Playing live](#playing-live) · [Recording, undo and songs](#recording-undo-and-songs) ·
[CPU, freezes and crashes](#cpu-freezes-and-crashes) · [Custom firmware and extras](#custom-firmware-and-extras) ·
[USB, MIDI and other gear](#usb-midi-and-other-gear) · [Reporting a problem](#reporting-a-problem)

---

## Install and connect

**What do I need to install JIANT?**
A computer with Chrome or Edge, and a USB **data** cable plugged straight into the FM-1 (no hub). Close any other MIDI
program first. Open JIANT Studio, connect, and install. **Back up your projects before updating.**

**JIANT Studio doesn't find my FM-1 on my phone.**
On Android, use **Chrome** (not Samsung Internet or Firefox) with a USB-C OTG adapter, and allow MIDI when Chrome
asks. An iPhone can't: Safari has no Web MIDI, so use a computer. If Studio still says it can't find the FM-1, it
lists in **[brackets]** the MIDI ports the browser sees: send a screenshot of that message.

**The install stopped half way.**
Don't switch the FM-1 off. Unplug it, plug it in again and press the same button. If the screen stays black, the
installer can write **WL80UBOOT** again. If it fails, press **COPY REPORT** and paste the report in your message.

**I came from another custom firmware.**
Go back to the official V15 first, then install JIANT.

## Sound and tracks

**Where is the drum mixer?**
On a DRUM-X track: **EDIT**, then **SELECT** to **LEVELS** (KICK, SNARE, CLAP, HH CL) and **LEVELS 2** (HH OP, TOM,
RIM, BELL). Back since V10.9.77.

**Can KNOB 4 on GLO › MIXER be the tempo instead of the DJ filter?**
Yes: on **GLO › MIXER**, **OCT+** switches KNOB 4 between **BPM** and **DJ FILTER**. Since V10.9.77 the choice is kept
after a power-off.

**The preset LIST jumps between tracks.**
Since V10.9.77 each track remembers its own **LIST** in PRESETS.

**With QUANT OFF, CHORD changes the note I press.**
Since V10.9.77 the note you press stays, and the rest of the chord is built in the scale.

**T5 and T6 are silent.**
You are on four tracks: **GLO › SYSTEM › TRACKS 6**.

**The knobs move M1–M4 on every page.**
The macros are latched: press **LFO** to let them go.

**SELECT doesn't change the tempo.**
The tempo is **GLO + SELECT** (hold GLO, turn SELECT).

**Where are MUTANT, DRONE CLAY, DRUM-R, ELÉCTRICA, SAMPLER?**
They are extras: build a firmware with them in **JIANT Studio › ENGINES** (see
[Custom firmware and extras](#custom-firmware-and-extras)). A sound made with an engine your firmware doesn't have
plays as another (MUTANT as ANALOG's first).

## Playing live

**Hold FX: some keys are dimmed and do nothing.**
Those are the audio punch-ins (REPEAT, REVERSE, FREEZE, TAPE STOP, PITCH, STRETCH), the **PERFORM FX** extra since
V10.9.77. Everything else works in every firmware: the note effects (D4–F5, such as **B4 STUT 1/8**), **G#4 LOOP 3**,
the mutes on the black keys, **KNOB 1** the DJ filter and **KNOB 2–4** the macros.

**I can't hold FX, a key and a knob at once.**
Hold **FX** until its map appears and let go without touching anything: **[FX] LOCKED**. Or turn on **MENU ›
SYSTEM › FX LATCH**: a key turns its effect on, the next press off, and **FX + OCT−** turns everything off.

**A note won't stop.**
Stopped, hold **PLAY** for about a second: **PANIC: ALL NOTES OFF** (the reverb, delay and chorus tails too).

## Recording, undo and songs

**Holding REC fires UNDO by accident.**
Turn it off: **MENU › SYSTEM › REC UNDO OFF**. UNDO is always on **GLO + G4** (press again: redo).

**How do I erase a track's sequence now?**
**SEQ + F3** (CLEAR). The REC layer's keys are the song's: **C4** takes the last pass away, **D4** empties the song.

**How do I make a song?**
**SAVE + F3–B3** captures parts A–D, **PLAY + F3–B3** plays one on the next bar, **REC + F3–B3** adds passes to the
song, **SAVE + D5** switches PLAY between **THE PART** and **THE SONG**. Step by step:
[Your first 10 minutes](FIRST-10-MINUTES.md#minute-810--a-song-saved).

**Did my music get saved?**
Parts and the song go to memory by themselves a couple of seconds after you stop; **SAVE + REC** (stopped) saves
everything at once (**ALL SAVED**). **Stop before you power off.** What the generator makes is a **draft**: keep it with
**SAVE + REC** and save it as a project.

**Can I save to a pendrive?**
Not yet. USB storage through a powered hub is in progress (backups first).

## CPU, freezes and crashes

**The FM-1 froze, or crackles, with many tracks.**
Some engines are heavy: ELÉCTRICA, WAVE, DRUM-R, MUTANT. **JIANT Studio › ENGINES** shows each one's CPU. Try **LOAD
LITE** or **ECO**, fewer voices (MONO, fewer FM6), or fewer heavy tracks at once. **ABOUT › LATE / SHED** tells you if
it is running out. DRUM-R froze the FM-1 before V10.9.76: update.

**An error screen with a two-letter code (MA, IL, DZ, ST, PC, WR, MM, BU, WD).**
Update to the latest beta first: many are already fixed (MA-01 was reported on V10.8.82). If it happens again, take a
photo, note what you were playing and the version, and report it.

## Custom firmware and extras

**Where do I build my own firmware?**
**JIANT Studio › ENGINES**: tick the engines and extras you want, build it in the cloud and install it from there.
Leaving engines out frees room and CPU (GEN alone is ~27 KB).

**My custom firmware doesn't connect: Studio stays on "Looking for the FM-1…".**
Install the normal beta and check it connects. Then build again with fewer extras. If it still fails, tell us which
engines and extras you picked, whether the FM-1 starts, and your device and browser.

**Can the FM-1 record samples?**
Yes, with the **SAMPLER** extra (since V10.9.73): engine 4 records eight slots from the input or the main mix and
plays them. It uses half of the delay's memory, so the delay is shorter in that firmware.

## USB, MIDI and other gear

**Can I play it from a USB MIDI keyboard without a computer?**
Yes: USB HOST reads MIDI keyboards and controllers through a **powered hub**.

**Can it work with a mixer or controller like the SMC, without a PC?**
Through USB HOST and a powered hub it reads USB-MIDI controllers. The SMC itself hasn't been tested yet: if you try
it, tell us what happens.

**It drifts against another device's clock.**
Since V10.9.74 the FM-1 follows **Song Position Pointer**, so it lines up again when the master sends it every few
bars.

## Reporting a problem

Tell us, in one message: the version (**MENU › SYSTEM › ABOUT**), what you did, what you expected and what happened,
and a photo or video if you can. For an install problem, add the **COPY REPORT** text. For a crash, the two-letter code.
