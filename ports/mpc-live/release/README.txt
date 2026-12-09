JIANT FM {version} for the Akai MPC and Force
=============================================

JIANT BIO V10.8.92, the M-VAVE FM-1's open firmware, as the whole instrument
of a standalone MPC: six tracks, the FM-1's engines plus SAMPLE and GRAIN, the
sequencer, songs, the generator and the effects, JIANT's own screen twice its
size in the middle of the touch screen, the FM-1's buttons, encoders and keys
around it, and the MPC's pads, Q-Links, wheel and buttons as its panel. Free,
GPL-3.0. Not a plugin: it runs in place of the MPC app while you use it.

THIS IS A PREVIEW, NOT YET TRIED ON AN MPC: TESTERS WELCOME. JIANT changes
nothing on the MPC itself: it runs from this drive and from RAM. Leaving it,
any failure of it, or restarting the MPC brings the MPC app back.

Models: MPC Live, Live II, One, One+, X, X SE, Key 37, Key 61, Force (32-bit);
MPC Live III, One G2, Key 37 G2, XL (64-bit). Both builds are in this zip.


Requirements
------------
- MPC OS 3.10.1 or later, with Developer mode on: Preferences > Enhancements >
  Developer Panel (MPC OS's own setting; it also turns SSH on).
- A USB drive or SD card (FAT32 or exFAT) with about 40 MB free.


Install
-------
1. Unzip this file onto the top level of the drive: autorun.sh and the
   JIANT-FM folder must sit at its root. (If the drive already has an
   autorun.sh, keep only one of them.)
2. SAVE YOUR PROJECT on the MPC: JIANT stops the MPC app, and what is not
   saved is lost.
3. Insert the drive (with Developer mode on). MPC OS asks "AUTORUN SCRIPT ...
   Do you want to run it now?": YES starts JIANT FM, NO leaves the MPC as it
   is. (Or, over SSH: sh /media/<drive>/JIANT-FM/jiant-fm.sh)
The first start takes a few seconds: the MPC app closes, JIANT's screen comes.


Back to the MPC app
-------------------
- EXIT (top right of the screen), then YES; or
- hold SHIFT + MAIN for 2 seconds (Force: SHIFT + NAVIGATE).
JIANT saves its music on the drive and the MPC app starts again. If anything
goes wrong, turn the MPC off and on: it always comes back as stock.


The controls
------------
The touch screen: JIANT's screen in the middle; the FM-1's buttons on both
sides (held while touched); SELECT, ALGO, PRESET and K1..K4 (drag up or down
on a knob, a step every 14 pixels); MASTER (drag); the FM-1's 27 keys below
(F3..G5; slide a finger across them); SAMPLES (the sample browser); EXIT.

MPC (Live, One, X, Key; the X's Q-Links 5..7 are ALGO, PRESET, SELECT):
  pads 1..16        16 of the 27 keys; PAD BANK A..D picks which:
                    A F3..G#4, B A3..C5, C C#4..E5, D E4..G5
  Q-Link 1..4       K1..K4      SHIFT + Q-Link 1 / 2: ALGORITHM / PRESETS
  data wheel        SELECT      SHIFT + wheel: PRESETS
  MAIN HOME   MENU GLO   UNDO EDIT   COPY SAVE   TAP SEQ   NOTE REPEAT ARP
  FULL LEVEL FX   16 LEVEL SCL   ERASE ENV   Q-LINK LFO   - / + OCT
  PLAY, PLAY START PLAY   STOP PLAY (while playing)   REC, OVERDUB REC
  SHIFT + MENU (BROWSE)   the sample browser
Force:
  the bottom four rows of pads: all 27 keys, F3 at the bottom left
  Q-Link 1..4 K1..K4, 5 ALGORITHM, 6 PRESETS, 7 SELECT, 8 MASTER
  NAVIGATE HOME   MENU GLO   EDIT EDIT   SAVE SAVE   STEP SEQ SEQ   ARP ARP
  MIXER FX   CLIP ENV   KNOBS LFO   NOTE SCL   LOAD the sample browser
MIDI keyboards on the DIN or USB ports play JIANT too. The manual is the FM-1's:
https://github.com/juanjiant-bit/JIANT/blob/main/docs/MANUAL.md


Where things are kept
---------------------
JIANT-FM/data/flash.img   the music (JIANT's own flash: songs, projects, presets)
JIANT-FM/data/Samples     the sample slots' WAVs and slots.json
JIANT-FM/jiant-fm.log     what the last start did (send it with a report)
JIANT-FM/jiant-fm.conf    settings (screen rotation, audio device ...), normally untouched


Uninstall
---------
Delete autorun.sh and the JIANT-FM folder from the drive (keep JIANT-FM/data
if you want your music). Nothing else was changed.


Testers
-------
Please report, with jiant-fm.log: the model and MPC OS version, whether the
picture is upright and the touches land where you touch, whether the pads,
Q-Links and buttons do what the table says, the sound, and whether EXIT brings
the MPC app back. "sh JIANT-FM/jiant-fm.sh probe" over SSH writes what JIANT
finds (screen, touch, audio, MIDI) into the log without stopping anything.
Issues: https://github.com/juanjiant-bit/JIANT/issues


Source
------
{source} (commit {commit}), ports/mpc-live. GPL-3.0-only (licenses/).
The interface's face is Chakra Petch (SIL OFL 1.1).
