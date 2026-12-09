JIANT BIO V10.8.92 as the whole instrument of a standalone Akai MPC (Live, Live II, One, One+, X, X SE, Key 37,
Key 61, Force; Gen2 Live III, One G2, Key 37 G2, XL): JIANT's screen at 2x on the touch screen with the FM-1's buttons,
encoders and keys around it, the MPC's pads, Q-Links, wheel and buttons as its panel. Free, GPL-3.0-only. Not a
plugin: it runs in place of the MPC app while you use it, and EXIT gives the MPC app back.

**Preview, not yet tried on an MPC: testers welcome** (please send `JIANT-FM/jiant-fm.log` with a report).

Needs MPC OS 3.10.1 or later with **Developer mode** on (Preferences > Enhancements > Developer Panel). Unzip
`JIANT-FM-MPC-<version>.zip` at the top of a USB drive or SD card, **save your project**, insert the drive, answer
**YES** to AUTORUN SCRIPT. Back: EXIT on the screen, or SHIFT + MAIN held 2 s. Nothing on the MPC is changed;
turning it off and on always brings it up stock. Uninstall: delete `autorun.sh` and `JIANT-FM/` from the drive.

Details, the controls per model and what is not yet verified:
[ports/mpc-live/README.md](https://github.com/juanjiant-bit/JIANT/blob/main/ports/mpc-live/README.md).
`jiant-fm.json` is the entry for the Open MPC catalog's Alt OS tab (to be submitted once a device report exists).
