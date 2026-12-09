# JIANT FM on the standalone MPCs: research (2026-12-09)

How a free, native JIANT FM can run on the Akai MPC Live / Live II / One / One+ / X / X SE / Key 37 / Key 61 / Force
(Gen1, RK3288, 32-bit ARM userland) and the Gen2 MPCs (Live III, One G2, Key 37 G2, XL; RK3588,
aarch64), installable from the community Open MPC catalog, without a jailbreak, paid tools or changes to the system.
Everything below was read from public sources (links at each point); **nothing here was tried on an MPC by us**.
Facts marked *(device)* were measured on hardware by the project cited; *(offline)* were read from firmware images
or source; *(assumed)* are ours.

## Sources

| Project | What it gave | Licence |
| --- | --- | --- |
| [open-mpc/mpc-vst-plugins](https://github.com/open-mpc/mpc-vst-plugins) | the catalog spec ([docs/CATALOG_SPEC.md](https://github.com/open-mpc/mpc-vst-plugins/blob/main/docs/CATALOG_SPEC.md)), addins ([docs/ADDINS.md](https://github.com/open-mpc/mpc-vst-plugins/blob/main/docs/ADDINS.md)), the alt OS entry ([catalog/alt_os.json](https://github.com/open-mpc/mpc-vst-plugins/blob/main/catalog/alt_os.json), [tools/alt_os_check.py](https://github.com/open-mpc/mpc-vst-plugins/blob/main/tools/alt_os_check.py)), a condensed MPC OS reference ([docs/MPC_OS_REFERENCE.md](https://github.com/open-mpc/mpc-vst-plugins/blob/main/docs/MPC_OS_REFERENCE.md)), Gen2 ([docs/GEN2.md](https://github.com/open-mpc/mpc-vst-plugins/blob/main/docs/GEN2.md)), MPC's modes ([docs/MPC_MODES.md](https://github.com/open-mpc/mpc-vst-plugins/blob/main/docs/MPC_MODES.md)) and three thousand lines of dated device notes ([docs/NOTES.md](https://github.com/open-mpc/mpc-vst-plugins/blob/main/docs/NOTES.md)) | MIT |
| [open-mpc/plugin-manager](https://github.com/open-mpc/plugin-manager) | the Plugin Manager App: the "tile in MENU" ([modeslot/README.md](https://github.com/open-mpc/plugin-manager/blob/main/modeslot/README.md)) | MIT |
| [TheKikGen/KikGen_MPC_Force_Plugin_Manager](https://github.com/TheKikGen/KikGen_MPC_Force_Plugin_Manager) | a full-screen C++17 program already running on these devices with MPC stopped: fbdev/DRM, evdev touch, rawmidi, its autorun scripts | none stated (only facts used) |
| [TheKikGen/MPC-LiveXplore](https://github.com/TheKikGen/MPC-LiveXplore) | the surface's MIDI map (`pic/MPC LIve Controller - Midi mapping.png`, `MPC/midi controller/mpc-live-sysex`), the internal USB devices (`MPC/Midi-Devices.txt`), the ALSA cards (`conf/souncards-alsa-hierarchy`) | none stated (only facts used) |
| [TheKikGen/MPCLiveXplore-libs](https://github.com/TheKikGen/MPCLiveXplore-libs) | `src/tkgl_midimapper.h/.c`: every MPC and Force button number, the pads' notes, the Q-Links, the models' SysEx ids and product codes, the pad colour SysEx | CC0 |
| [TheKikGen/MPC-LiveXplore-bootstrap](https://github.com/TheKikGen/MPC-LiveXplore-bootstrap) | the older (MPC OS 2.x / 3.9) autorun and module scheme | (read only) |

## How MPC OS runs, and who owns what

- **Process model** *(device, MPC_OS_REFERENCE)*: `acvs.service` -> `az01-launch-MPC` -> `/usr/bin/MPC`, as root. MPC
  holds the DRM card (`/dev/dri/card0`, or `card1`: the number moves), the internal audio PCM **exclusively**
  (`hw:CARD=Audio,DEV=0` on Gen1: USB `09e8:2047`, S32_LE, 6 out, 2 in, 44.1 kHz, period 128, buffer 384), the
  surface's rawmidi ports and the touch screen. "The engine can't run headless or next to another compositor that
  owns the display (stopping MPC stops audio)." So a second program cannot share the screen or the audio with a
  running MPC: **an instrument of its own needs the MPC app stopped while it runs.**
- **Screen** *(device, NOTES 2026-10-01, 2026-10-05, 2026-11-12)*: MPC draws through DRM/KMS on the CPU (no GPU), an
  800 x 1280 XRGB8888 linear scanout on a portrait panel (DSI-1), turned to landscape: upright = the scanout rotated
  270 degrees, the same on an MPC One, a Key 37 and a Live III (Live III: "mode 800x1280, portrait=1"). `/dev/fb0`
  exists but stays black (MPC does not use it). The whole UI is 1280 x 800 on every model (Live, One, Key: 7"; X:
  10.1", still 1280 x 800 *(assumed from Akai's specs)*; the Force 7" 1280 x 800). Whoever opens the DRM card first
  becomes its master: MPC must be stopped first (and an addin must drop master).
- **Touch** *(device, MPC_OS_REFERENCE; KikGen)*: ILI2117 on `/dev/input/event0` (Gen1), multi-touch evdev; KikGen's
  manager maps it with a rotation setting (0/90/180/270), so the coordinate frame must be configurable.
- **Surface (pads, buttons, knobs)** *(device, KikGen; libs CC0)*: an internal USB MIDI device ("MPC Live Controller"
  `09e8:003b`, "MPC X Controller" `:003a`, "MPC One MIDI" `:0046`, "MPC Live II" `:0047`, "Akai Pro Force" `:0040`) with
  two rawmidi subdevices, **Public** and **Private**; MPC talks to the surface on Private (`hw:1,0,1` on a Force,
  `hw:0,0,1` on a Live III whose single USB card also carries the audio and the DIN-A/B ports). Messages (Private):
  - buttons: notes on channel 1, `90 nn 7F` / `90 nn 00` (MAIN 0x34, MENU 0x7B, SHIFT 0x31, PLAY 0x52, STOP 0x51,
    REC 0x49, OVERDUB 0x50, PLAY START 0x53, UNDO 0x43, COPY 0x7A, TAP 0x35, + 0x36, - 0x37, NOTE REPEAT 0x0B,
    FULL LEVEL 0x27, 16 LEVEL 0x28, ERASE 0x09, Q-LINK 0x00, PAD BANK A..D 0x23..0x26, BROWSE 0x32, PROG EDIT 0x02,
    SAMPLE EDIT 0x06, STEP SEQ 0x29 ...; the Force has its own numbers: NAVIGATE 0, MENU 2, EDIT 37, SAVE 36, ...);
  - pads: notes on channel 10, `99 nn vv`, `89 nn 00`, aftertouch `A9`; MPC pads 1..16 are notes 25 24 2A 52 / 28 26 2E
    2C / 30 2F 2D 2B / 31 37 33 35 (hex, pad 1 bottom left); the Force's 8 x 8 matrix is notes 0x36.. (row 0 at the top);
  - Q-Links and the data wheel: relative controllers on channel 1, `B0 cc 01..3F` up, `7F..40` down (Q-Link n
    cc 0x10 + n - 1, wheel cc 0x64); Q-Link touch notes 0x54..; wheel push note 0x6F;
  - lights: a button's LED is `B0 nn v` (MPC writes it only on change; seen 0 off, 1 dim, 2/3 bright and colours);
    a pad's colour `F0 47 7F <id> 65 00 04 <pad> <r> <g> <b> F7` (r, g, b 0..127; ids 3A X, 3B Live, 40 Force, 46 One,
    47 Live II, 4B Key 61, 52 XL / X SE, 56 One+). The surface also answers an identity request (`F0 7E 00 06 01 F7`).
  - KikGen's manager runs with MPC stopped and reads the surface without any initialisation: so the surface works
    for another program *(device, KikGen 1.2.23)*. Whether the LEDs need MPC's init sequence first is not known.
  - The CV outputs (Live III, X) are also driven over Private (`BF 00 hi BF 01 lo`); JIANT sends none.
- **Model** *(offline)*: `/sys/firmware/devicetree/base/inmusic,product-code`: ACV8 Live, ACVB Live II, ACVA One, ACVA2
  One+, ACV5 X, ACV5S X SE, ACVM Key 61, ACVR Key 37, ADA2 Force; Gen2 ACVG Live III, ACVC XL, ACVA3 One G2, ACVR2 Key 37 G2.
- **System** *(device/offline)*: Yocto "az0x", kernel 6.18 PREEMPT_RT, BusyBox; **glibc 2.39 on MPC OS 3.10.1, Gen1 and
  Gen2** (the catalog's toolchains build against 2.36 for margin); root filesystem read-only (Gen2: dm-verity), `/data`
  writable; removable drives mounted `noexec` (so programs are copied to RAM, `/run` or `/tmp`, before they run:
  KikGen's `PLG_MAN_DIR` scheme); no python, no aplay; `systemd-run`, `systemctl`, `md5sum`, `logger` present.
- **Gen2** *(device, GEN2.md, EMULATOR_PORTS.md)*: RK3588 (A55 + A76), 64-bit only (no 32-bit libraries), MPC's audio
  threads SCHED_RR 20 on cores 4..7. Same display (800 x 1280 portrait DRM), the surface's ports on MPC's own card 0
  (`Public`, `Private`, `DIN-A`, `DIN-B`). The PCM's name on Gen2 is not recorded: the app tries `hw:CARD=Audio`,
  then the card that carries the Private port, then `default`.

## Ways to start a program on stock MPC OS 3.10.1+

| Route | Root | Gives | Verdict |
| --- | --- | --- | --- |
| **Developer mode** (Preferences > Enhancements > Developer Panel, MPC OS 3.10.1's own switch) | yes | SSH as root (empty password) *(device, Live III, NOTES 2026-10-31)*, and an **unsigned `autorun.sh` at the root of a FAT32 drive runs as root after a YES** on MPC OS's "AUTORUN SCRIPT" question, as a transient `autorun-sh.service` *(device, Live III 3.10.1.12, NOTES 2026-11-24)*; nothing persists on the system | **chosen** |
| Open MPC **addin** (catalog `kind: addin`) | via the installer | a `.so` in MPC's `LD_PRELOAD`, inside MPC's process: MPC keeps the PCM, the screen and the surface | not for an instrument: no audio of its own without being a VST plugin (out of scope here: the plugins are sold separately) |
| Open MPC **Plugin Manager App** ("tile in MENU", `pm-app`, open-mpc/plugin-manager `modeslot`) | via the installer | an addin that patches MPC's binary (only the exact 3.10.1 builds) to turn the unused mode id 0x2090 into a MENU tile named "Plugin Manager"; its live page host shows a PNG an outside program writes (`/run/openmpc-page/frame.png`) and passes touches over a socket, while MPC keeps running and keeps the audio and the pads (which still drive MPC's Main mode) | no: no audio, no pads, the slot is the Plugin Manager's, a binary patch per build. A JIANT page there would be a remote screen for a plugin, not an instrument |
| Old autorun stick (`autorun/autorun.json` + salted `autorun.check`) | yes | MPC OS 3.9.1 and earlier | removed in 3.10.0 *(offline, GEN2.md)* |
| Modified update images (MockbaMod, Hakai, SSH images) | yes | anything | a firmware mod: avoided |

`catalog/alt_os.json` is the catalog's type for exactly this kind of program: "standalone apps that take the stock
MPC app's place ... from its card or drive", with a way back to stock, no root filesystem writes, booting without
the media giving the stock device, pinned stock firmware hashes, and a device report covering first boot, normal
use, return to stock and uninstall before it is listed. The catalog does not install alt OS entries: its card links
the release zip. So the catalog type is **alt_os** (`device: "mpc"`), not addin.

## The chosen path

1. The user turns **Developer mode** on (a stock setting; free; reversible) and unzips the release on a USB drive or
   SD card: `autorun.sh` at the root, `JIANT-FM/` beside it.
2. On inserting it, MPC OS asks AUTORUN SCRIPT: **YES** runs `autorun.sh` as root, which starts
   `JIANT-FM/jiant-fm.sh` in a unit of its own (`systemd-run --unit=jiant-fm`, so it outlives the autorun's unit).
   Over SSH the same script starts it (`sh /media/<drive>/JIANT-FM/jiant-fm.sh`).
3. The launcher copies the right build (`uname -m`: armv7 or aarch64) to `/run/jiant-fm` (the drive is noexec), runs
   its `--version` (a build that cannot start never stops MPC), logs the stock `/usr/bin/MPC` md5, **stops
   `acvs`**, runs JIANT, and on any exit (EXIT on the screen, SHIFT + MAIN held, a crash, `systemctl stop jiant-fm`)
   **starts `acvs` again** (a shell `trap`). A power cycle always comes back stock: nothing outside the drive and
   `/run` is written.
4. JIANT takes the DRM card (a dumb buffer on the connected panel, turned 90 degrees), the touch (evdev), the PCM
   (ALSA, `libasound.so.2` opened at run time) and the surface's Private port (rawmidi, in and out for the lights);
   other rawmidi inputs (DIN, USB keyboards) are MIDI in.

The one real cost: the MPC app is stopped while JIANT runs, so an unsaved MPC project is lost (the README says to
save first; MPC's own `systemctl stop` is the same as KikGen's manager does).

## Builds

`zig cc` (pip `ziglang` 0.17) cross-compiles both from any Linux, linking against glibc **2.36** stubs (the device
has 2.39) and its own libc++ statically: the binaries need only `libc.so.6` and `libm.so.6` (`GLIBC_2.34` at most).
armv7 is built for Cortex-A7 (ARMv7-A, NEON-VFPv4: runs on the Gen1 A17 and the Force's A53); aarch64 for Cortex-A55.
No libdrm or ALSA headers are needed (the kernel's DRM uapi; ALSA's few functions declared and loaded with `dlopen`).

## Not known (to be checked on hardware)

- whether the panel is turned 90 or 270 degrees for the picture to be upright (rotate= in `jiant-fm.conf`), and the
  touch's frame (touch_rotate=);
- whether the surface lights answer without MPC's init SysEx, and whether a pad's index in the colour SysEx is its
  number - 1 (as assumed);
- the Key 37 / Key 61 keyboard: which port and channel it arrives on (Public is opened with `midi_public=1`);
- the Gen2 PCM's name and format, the Gen2 surface ids (Live II's assumed), whether Developer mode's autorun also
  runs from an SD card or only a USB drive's root (NOTES: tried on a USB stick only);
- the Gen1 MPC OS 3.10.1 `/usr/bin/MPC` md5 for the catalog's `stock_firmware` (the launcher logs it);
- the Force: whether MPC OS 3.10.1's Developer mode exists there (its 3.10.1 shipped later than the MPCs').
