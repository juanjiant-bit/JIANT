# User wavetables: a .wav to wavetable converter in JIANT Studio, stored on the FM-1, played by WAVE, DRUM-W and wt()

Feasibility, design and mock. Based on main 94f8ac97 (BYTE v1.2.1). Nothing is pushed.
Request (from a user, approved for evaluation by Juan): *"a .wav to wavetable converter, hosted online, that also
uploads any wavetables you create to the firmware"*.

**Short answer: this is feasible, and it is cheaper than it looks.** WAVE already plays tables: eight frames of 128
int16 points held in RAM, read bilinearly. Those frames are drawn from formulas today, but nothing in the reader cares
where they come from. A user table can fill the same frames from flash, so the audio CPU stays the same, WAVE needs no
new RAM, and nothing is compiled anywhere. The real costs are:

- **flash for the code**: about 5 KB, so the second cold-code segment has to come first;
- **one flash region** for the tables;
- **about 1 KB of pool**, if DRUM-W and `wt()` get user tables too.

Files: `design.md` (this), `mock.html`, `mock.png` (in this folder).

---

## 1. How WAVE works today

Source: `firmware/src/eng_wave.c`, `drumx_voice.c` (DRUM-W), `fvm_lib.c` (`wt()`), `fvm_bank.c`.

### 1.1 Where the tables come from

- **No table is stored.** WAVE's 16 oscillators (SINE FM2 FMR TRISY SAWSQ DRIVE RING FOLD ODD PULSE STEP BITS FORMT
  NOISE SINTR SATUR) are FVM formulas `f(w, A)`, where `w` is the phase in turns and `A` is POS (0..1)
  (`WAVE_W00_TEXT` to `WAVE_W15_TEXT`).
- Since v1.2b2 their texts are packed into the factory bank after FUNC's recipes (`FVM_WAVE0`, `tools/gen_fvm_bank.py`).
  `wave_text()` unpacks one into the main loop's buffer.
- The audio asks for a compiled program by its bank number (`fvm_want`, `FVM_ABANK`), and the **main loop compiles it**
  (`fvm_serve`). The audio never compiles.
- Oscillator A's program sits in MATH's slot (`lofi_prg`), and B's in `wave_prg_b`.

### 1.2 The frames ("waveframes"), the normal path

- **Size and format:** 8 frames × 128 points × int16 = 2 KB per part (`WF_N 128`).
- **Where they live:** in the part's COMB line (`comb_buf[NTRK][1024]` in `.pool`). WAVE borrows it while the part's
  COMB, METAL and HIVE are not using it (`wf_line_busy`). So the frames need no RAM of their own.
- **Which frames are drawn:** `wave_block()` (the engine's `.block`, on the audio side, once per control block) works
  out a **grid** of POS values to draw.
  - `wf_span` gives how far POS can move on this part: the knob, the LFO, ENV 2, the matrix depths, WSEQ.
  - Eight frames are spread across that range, or two frames at POS 0 and 127 for the formulas that are linear in A
    (SINE SAWSQ ODD SINTR).
  - SHEPARD uses eight frames round an octave.
  - When B is mixed, oscillator A gets six frames and oscillator B gets two.
- **Drawing cost:** `wf_build` draws one step per control block, for one part per block (`fvm_warm_tok`). A step is
  32 points of one frame (one `fvm_run` of `FVM_BLK` = 32 samples) or one spectral-warp pass (128-point FFT for SMEAR
  SKEW SHEPARD DISPERSE). A full set takes about 32 blocks (≈46 ms). Meanwhile `wt_get` serves a single 128-point table
  at POS (`wt_tab`, 1.5 KB).
- **Reading:** `wave_fpart` / `wf_read` interpolate **bilinearly** per sample: two neighbouring points × two
  neighbouring frames.
  - The frame index is Q12 and ramps across the block from the last sample's POS (`wf_vpos`), so POS glides at audio
    rate.
  - FRAMES = STEP takes the nearest frame instead (PPG-style). FRAMES = SEQ takes POS from the STEP MOD lane (WSEQ).
  - Unison has up to 7 voices (CLASSIC / SHIMMER / CHORD ratios). With POS between two frames and more than four
    voices, the two frames are mixed into one row once (`wf_mix`) and that row is read.
- **The formula path (`wave_part`):** this runs whenever there are no frames: CAOS, QUANT, the white punch-ins, BITS
  and NOISE, a busy COMB line, or while A's program compiles. Each sample runs the formula.

### 1.3 DRUM-W and FUNC's `wt()`

- `dw_tab[16][4][33]` int8 is 2.1 KB of the pool. It holds all 16 WAVE formulas as **4 frames × 32 points**
  (A = 0, 1/3, 2/3, 1) plus a guard point.
- It is drawn in the **main loop** (`dw_poll_ws`): compile, then `fvm_run`, one table per call. Until a table is drawn,
  `dw_have` says to play a sine instead.
- **DRUM-W** (`dw_frame`): once per block per pad, it mixes the two frames around the pad's place into a 33-point row.
  Then it does one interpolated read per sample at half rate.
- **`wt(k, x, m)`** (`fvm_lib.c FL_WT`): reads the same `dw_tab[k & 15]` **per sample**, bilinearly.

### 1.4 What it takes to play user tables

**WAVE: fill the existing frames from flash instead of from a formula.**

- A user table is a stack of 128-point frames in flash.
- When A names a user slot, `wf_build` makes each grid frame at position `pq` by reading the two stored frames around
  `pq` and interpolating linearly. It reads straight through XIP: the plain window from 0x93000 up is unencrypted
  (`fl_plain_window_init`), as the Bluetooth segment is read.
- A step reads 32 points × 2 frames: 64 B of int8, or two 32-byte cache lines. That is lighter than today's step,
  which runs the FVM over 32 samples.
- Nothing is compiled. There is no program to wait for, so the "held silent until compiled" dip (`f->hd`) is not
  needed.
- With no formula, a user table can make each step a whole frame (128 points). The eight frames are then ready in
  8 blocks (≈12 ms) instead of 32.
- **The per-voice read path is unchanged** (`wave_fpart`/`wf_read`), so the cost per voice and per sample is exactly
  today's WAVE-with-frames cost.

| Where WAVE has no frames today | What a user table does there |
| --- | --- |
| COMB, METAL or HIVE on the part's line (`wf_line_busy`) | A **direct XIP reader**: `wf_read`'s arithmetic on int8 frames in flash. Two frames per voice are about 256 B, which stays in cache for the block. |
| CAOS, QUANT, white punch-ins | The same direct reader, with POS moved per sample as CAOS does today. QUANT bends the phase before the read (`wave_phw`), as it does now. |
| Frames still being drawn (≈12 ms) | The direct reader, instead of `wt_get`. There is no silence. |
| B = a user table | B's two frames at 6..7, as SAWSQ/SINTR do today, or the direct reader. |
| A user table that is missing or deleted | SINE (formula 0). The device shows `U3 ?`. |

**The audio never waits on flash. Every write happens with the audio stopped**, as today:

- `fl_erase4k`/`fl_write` run with IRQs off, and `FL_PARK` parks core 1.
- Before the main loop erases a slot's sector, it clears that slot's "valid" bit in a RAM mirror. Parts on that slot
  fall back to their RAM frames (which are still a valid copy), or to SINE.
- After the new table is verified and the directory committed, the main loop sets the bit again and bumps the slot's
  **generation**. The generation is part of WAVE's frame key (`wf_t.key`), so the frames are redrawn.

**XIP from the audio, compared with copying into RAM.** There is no free RAM to copy a whole table into: `.data` +
`.bss` has 228 B left (98,076 of 98,304), and the pool has 10,080 B spare with a floor of 8,192. The frames already are
the RAM copy, so the design reads flash only:

- in `wf_build` steps, once per block for one part;
- in the fallback reader.

That is the same kind of access as the audio's `.rodata` tables, which already come from XIP. There are no per-sample
XIP reads on the normal path.

**DRUM-W and `wt()`: extend `dw_tab` from 16 to 24 rows.**

- Rows 16..23 are the **user tables U1..U8**, reduced to 4 frames × 32 points × int8.
- The reduction is done **by the web converter**, which band-limits it to 15 harmonics. It is stored in the table's
  header block (132 B).
- `dw_poll` copies the 132 B from flash into the row in the main loop, the same way it draws a factory row now, and
  sets the row's `dw_have` bit.
- The audio code changes only in its bound: `& 15u` becomes `< 24u`, and the names list grows. DRUM-W's pad fields
  `ta`/`tb` are 7-bit already.
- `wt(16..23, x, m)` reads the user rows. FUNC formulas can then play user tables at no CPU cost.
- **RAM:** 8 × 132 = 1,056 B of pool. Pool spare goes from 10,080 to 9,024 B, which is still ≥ 8,192. With 4 rows
  (528 B), only U1..U4 would reach DRUM-W.

**Per-voice CPU, summarised:**

| Path | Cost |
| --- | --- |
| WAVE, normal path (frames) | +0 |
| WAVE, frame build | Less than today: an XIP copy instead of an FVM run |
| WAVE, fallback reader | About `wf_read` + up to 8 cache-line fills per voice per block when cold, ≈ 2-4 µs |
| DRUM-W and `wt()` | +0 (RAM rows) |

The main loop does all the work: transfer, directory and DRUM-W rows. Nothing is compiled, on either core.

---

## 2. Storage

### 2.1 The flash map today (BYTE v1.2.1)

| Flash | Use | Notes |
| --- | --- | --- |
| 0x004000-0x092FFF | App slot (584,336 B) | 1,928 B free on main, 88 B on the v1.3 beta |
| 0x093000-0x096FFF | Unused | The stock package's "VM" region starts here. The loader's record sweep visits it (`ldr_core.c`: a record at "4 KiB − 256", outside 0x97000-0xDFFFF). The stock firmware would format it. **Avoid.** |
| 0x097000-0x09FFFF | Projects A/B; user presets' FM6 copy A | |
| 0x0A0000-0x0C7FFF | Songs 2..6 | |
| **0x0C8000-0x0D7FFF** | **Reserved since V10.6p (formerly songs 7-8, then a drum sample bank).** Nothing writes it. | `storage.c` `_Static_assert` and `storage_test.c` fail if any object lands there. An older JIANT may have left song objects there (`song_retired`). |
| 0x0D8000-0x0D9FFF | Song index A/B | |
| **0x0DA000-0x0DBFFF** | **Free** (`storage.c:40`) | 8 KiB. BLE_FEASIBILITY.md once proposed it for the FM6 voice bank, but BYTE has no FM6. |
| 0x0DC000-0x0DFFFF | User preset banks | |
| 0x0E0000-0x0E4FFF | OTA staging, update record | Not usable |
| 0x0E5000-0x0E6FFF | Autosave A/B | |
| 0x0E7000-0x0E9FFF | FM6 bank sector, stock VM (RF trims, BT address) | Never write 0xE8000-0xE9FFF. Treat 0xE7000 as factory. |
| 0x0EA000-0x0FBFFF | Bluetooth segment (full: 73,696 / 73,728 B) | |
| 0x0FC000-0x0FFFFF | Settings, FM6 copy B, key_mac | |

The only usable free areas are the 64 KiB reserve and the 8 KiB at 0xDA000.

### 2.2 The proposed split

| Flash | Use |
| --- | --- |
| 0xC8000-0xCFFFF (32 KiB) | **Second cold-code segment** (audit S1, "30 to 40 KB realistic in a first pass"). Written by the loader like the BT segment. Outside the app's `FL_RANGE_OK`. |
| 0xD0000-0xD7FFF (32 KiB) | **User wavetables**: 8 sectors of data. |
| 0xDA000 / 0xDB000 | **Table directory**, A/B: a storage object with the usual 32-byte commit record (`OBJ_WTDIR`, `st_save`/`st_load`). |

Design notes:

- **The directory holds:** per slot (16 entries) the name (12 ASCII), the first sector and the sector count, frames,
  bits, flags, the data CRC-32, a generation, an id, and the 132 B DRUM-W rows. That is ≈ 3.2 KB, which fits
  `ST_PAYLOAD_MAX` (3,840). It also holds an erase counter for each of the 8 data sectors, for wear levelling.
- **The directory is the only truth.** Data sectors are erased before use, so old song-7/8 bytes in the region never
  matter. Putting the directory in 0xDA000 keeps all 32 KiB of the region for data.
- **Changes in the code:**
  - `FL_SAMPLES` is renamed `FL_WT`.
  - The static assert and `storage_test` check that no object lands in 0xC8000-0xCFFFF, and that only `OBJ_WTDIR`
    and the table writer touch 0xD0000-0xD7FFF and 0xDA000-0xDBFFF.
  - `FL_RANGE_OK` excludes the code half, so the app can never erase its own code. The loader's range covers only the
    code half.

**Alternatives:**

| Option | Tables | Code segment | Comment |
| --- | --- | --- | --- |
| **A. 32 + 32** (proposed) | 8 sectors | 32 KiB | Balanced. Covers the realistic first pass of S1. |
| B. 40 + 24 | 6 sectors | 40 KiB | If S1 needs more |
| C. 48 + 16 | 4 sectors | 48 KiB | Tables become a token feature |
| D. 0 + 64 | 16 sectors | none | Kills S1. Not recommended while flash is at 88 B. |
| E. Pilot: 0xDA000-0xDBFFF only | 1 table + directory, or 2 tables with a header in each sector (no A/B) | untouched | Possible **without S1 for storage**, but the code itself still needs ≈5 KB of flash |

### 2.3 Capacity

Size per table, and tables per 32 KiB / 64 KiB:

| Frames × samples × bits | Bytes | Per 32 KiB | Per 64 KiB | Notes |
| --- | ---: | ---: | ---: | --- |
| 8 × 128 × 16 | 2,048 | 16 | 32 | Exactly WAVE's RAM frames. No room to scan. |
| 16 × 128 × 8 | 2,048 | 16 | 32 | |
| **32 × 128 × 8** | **4,096** | **8** | **16** | **Proposed default: one sector per table** |
| 16 × 128 × 16 | 4,096 | 8 | 16 | Option "HQ" |
| 64 × 128 × 8 | 8,192 | 4 | 8 | Option "LONG": two sectors |
| 32 × 128 × 16 | 8,192 | 4 | 8 | |
| 32 × 256 × 8 | 8,192 | 4 | 8 | WAVE would play 256 as 128: no gain |
| 64 × 256 × 8 | 16,384 | 2 | 4 | |
| 64 × 256 × 16 | 32,768 | 1 | 2 | |
| Serum: 256 × 2048 × 16 | 1 MiB | 0 | 0 | Must be reduced by the converter |

Why 32 × 128 × 8 bits:

- **128 points** is WAVE's frame (`WF_N`) and DRUM-W's ×4. It gives 63 harmonics, the same as the factory frames.
  256 points would only pay off with a bigger RAM frame.
- **8 bits** is the PPG's depth and DRUM-W's. A table's quantisation error is **periodic**, so at a fixed POS it is
  harmonic distortion, not hiss. It sits about 41 dB under the table's RMS level: the mock's vowel table with TPDF
  dither measured −41.2 dB, and it is about −48 dB against full scale. The converter dithers it and shows the error.
- **32 frames** are enough to sweep a sound's evolution. WAVE's 8-frame RAM grid covers the span POS actually moves
  through, so at rest a frame is exact. On a full 0..127 sweep, 8 grid frames interpolate across 32 stored ones, which
  is a gentle smoothing.
- An optional later step: 16 int8 frames in the same 2 KB COMB line. This needs an int8 `wf_read`.

### 2.4 Granularity, wear, who writes

- **Granularity:** erase is 4 KiB (`fl_erase4k_ram`), and programming is by 256-byte page (`fl_prog_ram`).
- **Timing for one table:** one erase (typical 30-50 ms, maximum 400 ms, IRQs off, `audio_silence()` first: the same
  audio gap as any save today), 16 page programs (≈0.5-0.7 ms each, IRQs off per page), then one directory copy (an
  erase plus about 13 pages). In total about 120 ms typical. The transport is stopped first, as `FM6B_BEGIN` and
  `BACKUP_PUT` do.
- **Who writes:** the **main loop only**. The editor protocol handler (`ed_poll` → `ed_handle`) and the device's
  delete action write; the audio and core 1 never do. `irq_save` parks core 1 (`FL_PARK`) for every erase and page.
  Nothing written touches `.eu_keep`.
- **Wear:** NOR is rated about 100k cycles per sector.
  - Uploading a table costs one erase of one data sector. The allocator picks the free sector with the lowest erase
    count, which spreads wear over the 8 sectors.
  - The directory alternates A/B, so it takes about 100k changes per copy.
  - Even 50 uploads a day would take decades to wear out.
- **Atomicity:**
  - A new or replaced table goes into a **free** sector. The directory commit is the switch, and the old sector only
    becomes free after it. A power cut leaves the old table or the new one.
  - When all 8 sectors are used, replacing a table is done in place: the entry is invalidated first, so a power cut
    loses only that table, and the file is still in Studio.
  - Reordering only changes directory entries, so no data moves.
- **Erase without a gap (later, optional):** the Puya/XTX parts support erase suspend/resume (0x75/0x7A). This would
  remove the audio gap from **every** save, not only from tables. It is a separate project and needs a hardware test.

---

## 3. Transfer

### 3.1 What exists

- **Editor protocol** (`web/EDITOR_PROTOCOL.md`): SysEx `F0 7D 46 4C cmd ... F7`, one reply per request, 7-bit data,
  `pack7` for binary, 256 decoded bytes per piece.
  - **`FM6B_BEGIN/WRITE/END/LIST` (74-77, JIANT FM) is the template:** begin stops the transport and erases, numbered
    records follow, and end checks a CRC-32 and commits atomically.
  - Full backup (65-67, `BACKUP_LIST/GET/PUT`) uses whitelisted object ids, never addresses.
- **Command numbers in use in BYTE:**
  - 1-10, 16-43, 64-73, 78 (`ED_SCREEN`), 79 (`ED_SCREEN_DATA`), 80 (`ED_VM_READ`), 81 (`ED_VEL`), 95-99.
  - **Free:** 11-15, 44-63, 82-94, 100-127.
  - 74-77 are FM6's in JIANT FM, so do not reuse them.
- **Web side:**
  - `web/fm1backup.js`: `BackupConnection`, `bkPack`, `bkCrc`.
  - `web/emu/transfer.js` uses the same protocol against the emulator (`edServe`) or an FM-1 over Web MIDI.
  - The installer backs up before writing.
- **Emulator:**
  - `felucca_web.c` keeps a 1 MiB `nor[]` behind `storage.c`'s hooks and builds the firmware's own `editor.c`.
  - `worklet.js STORE_AREAS` persists `[0x97000, 0xE0000)` into `localStorage`. **That range already includes
    0xD0000-0xD7FFF and 0xDA000**, so the emulator keeps user tables with no change.

### 3.2 Proposed commands (protocol 1.7; INFO tag `54 01 16`: 'T', 16 slots)

| Cmd | Request | Reply |
| --- | --- | --- |
| 100 WT_LIST | none | nslot (16), nsec (8), free sectors, formats bitmask, then per slot: used, sectors, frames, bits, gen, crc u32, name string |
| 101 WT_BEGIN | slot, frames, log2 length (7), bits (8/16), bytes u32, name (12 ASCII) | rc: 0 ok, 1 arguments, 3 playback did not stop, 4 flash, 6 no free sector. Stops the transport and erases a free sector (allow 1 s). |
| 102 WT_DATA | slot, offset u32, pack7 (≤ 256 B) | slot, rc, next offset. Programmed page by page as it arrives, into the free sector. |
| 103 WT_END | slot, crc u32 (data + DRUM-W rows) | rc (2 = CRC; nothing changes). Verifies through XIP, then commits the directory. |
| 104 WT_OP | op: 0 DELETE slot; 1 RENAME slot name; 2 SWAP a b (directory only) | op, rc |
| 105 WT_GET | slot, offset u32, count | slot, rc, offset, pack7: for export and backup |

- The payload is the **`.jwt` record** (§4.5) without its file header. The device stores exactly what the web sends,
  and the web does all the DSP, including the DRUM-W rows.
- A 4 KiB table is 16 pieces of 256 B, which is under a second at full speed. Studio's queue already runs one request
  at a time.
- A transfer is stale after 10 s idle, or if the autosave or a project save takes `st_buf`. Rc 5 means "start again",
  as for FM6B.
- **Emulator:** the same commands over `edport`, answered by the same `editor.c`. Studio's converter talks to
  "FM-1 or Emulator" through the target switch it already has.
- **Backup:** phase 2 adds tables to Studio's backup file as a `wavetables` section of the felucca-backup JSON (v2),
  read with WT_LIST/WT_GET.
  - `BACKUP_LIST` is left as it is, because `fm1backup.js idsOf()` tells archive versions apart by object count.
  - The installer's pre-write backup reads the tables too.
  - Firmware updates never touch 0xD0000-0xD7FFF or 0xDA000.

---

## 4. The web converter (JIANT Studio, tab WAVETABLES)

Everything runs in the browser: Web Audio, an AudioWorklet and plain JS. There is no server, so "hosted online" just
means the static Studio site, and recorded audio never leaves the computer. The pure code (`web/emu/wt-core.js`) runs in
node for tests. The UI (`wt-ui.js`) uses the Studio skin's tokens (`data-skin="byte"`: Silkscreen, IBM Plex Mono,
VT323, accent #a77bff, 2 px borders).

### 4.1 Input

- **Load a file:** `.wav`, `.aif`, `.flac` or `.mp3` (`decodeAudioData`), mixed to mono, any rate.
- **Record:** `getUserMedia` through a worklet recorder, up to 10 s, with an input meter. Rec, stop, trim.
- **Import a table** (cheap, auto-detected):
  - Serum-style WAV: a `clm ` chunk (`<!>2048 ...`), or a length that is a multiple of 2048 with "wavetable" in the
    name. Frames of 2048 samples.
  - A plain single-cycle WAV (≤ 4,096 samples, or a `smpl` loop of one cycle): one frame.
  - `.jwt` (our own format).
  - Later, if cheap: Surge `.wt` (`vawt` header) and 256-sample frame sets.
  - Imported frames go straight to step 4.2.4, skipping detection.

### 4.2 Processing

1. **Detect the pitch and cycle:**
   - Use McLeod's NSDF (or YIN) on the selected region, 2,048-sample windows, and take the median.
   - Show f0, the note, the period in samples (fractional) and the clarity.
   - A pitch track overlay shows where the sound is periodic.
2. **Slice:**
   - **AUTO**: cycles of the detected period, kept at the fractional period so they do not drift. Each cycle starts at
     the upward zero-crossing of the fundamental, refined by cross-correlation with the previous cycle.
   - **MANUAL**: a length in samples, or "N cycles per frame" for sounds without a clear pitch.
   - A region's start and end can be dragged.
3. **Choose frames:** 8, 16, 32 or 64. Frames are taken evenly over the region, or by "spectral change": more frames
   where the spectrum moves.
4. **For each frame:**
   - resample one exact period to 128 points with a band-limited method: a windowed-sinc resample to 2,048, an FFT,
     then harmonics 1..63 kept;
   - **remove DC** (bin 0 = 0);
   - optionally **lock the phase**: rotate so harmonic 1 sits at phase 0, so frames do not cancel when interpolated.
5. **Normalise:** per table (the default, which keeps the sound's dynamics as POS moves) or per frame.
6. **Smooth between frames:** 0-100 %, a spectral moving average across neighbouring frames, which removes jitter from
   noisy recordings.
7. **Quantise:** to 8 bits with TPDF dither (or 16 bits). Show the error in dB.
8. **Make the DRUM-W rows:** 4 frames (0, 1/3, 2/3, 1) × 32 points, band-limited to 15 harmonics, int8.

### 4.3 Preview

- **Views:**
  - an overview of the waveform with the region and the cycle markers;
  - a waterfall of all frames, with POS as a cursor;
  - the frame at POS, drawn large, with its harmonic bars;
  - the DRUM-W reduction.
- **Audio, phase 1:** a JS port of `wf_read` in an AudioWorklet: the same Q12 frame index, the same bilinear int16
  arithmetic, 8 grid frames, up to 3 unison voices, SUB. Play it from the computer keyboard or the on-screen keys,
  with POS from a slider or an LFO.
- **Audio, phase 3 and later:** "PREVIEW IN EMULATOR". The table is sent to the emulator (WT_BEGIN..END, instant and
  persistent), part 1's WAVE A is set to that slot, and the emulator plays it. That is the firmware's own engine,
  bit-exact with the device.

### 4.4 Output and slots

- **Name:** 12 ASCII characters, upper case (the device's font).
- **Format:** 32 frames × 8-bit (1 slot), 64 frames × 8-bit (2 slots, "LONG") or 16 frames × 16-bit ("HQ").
- **Send to:** FM-1 or Emulator (Studio's existing switch).
- **Slots:** a list of U1..U16 that shows the name, the format, the sectors and a thumbnail, with these actions:
  - **delete**;
  - **rename**;
  - **swap / reorder**, which warns when projects use those slots (see the questions);
  - **download** as `.jwt`.
- Shows used and free sectors (for example "6 / 8").
- **Export:**
  - `.jwt`;
  - `.wav` (Serum-compatible: 2048-sample frames with a `clm ` chunk) for other synths;
  - a library of tables kept in the browser (IndexedDB).

### 4.5 The `.jwt` record (file = flash = protocol payload)

Final for phase 1 (format version 1). The draft above put the frames at 160, which overlapped the 132 B of DRUM-W rows
(32 + 132 = 164); the header is now one 256-byte flash page, with room for one gain byte per frame.

```
off  size  field
0    4     'JWT1'                       magic
4    1     version                      1
5    1     frames                       1..64 (phase 1 writes 32)
6    1     log2len                      7 (128 points)
7    1     bits                         8 or 16 (phase 1 writes 8)
8    1     flags                        b0 phase-locked, b1 normalised per frame, b2 gain per frame, b3 error-shaped
9    1     enc                          0 LINEAR, 1 MULAW (mu 7); ignored at 16 bits
10   2     reserved                     0
12   12    name                         ASCII 0x20..0x7E, upper case, space padded
24   4     crc32 (u32 LE, zlib)         of bytes 32 .. end (rows + gains + reserved + frames)
28   4     data bytes (u32 LE)          frames x 128 x bits / 8 (4,096 for 32 x 8-bit)
32   132   int8 dw[4][33]               DRUM-W / wt() rows: A = 0, 1/3, 2/3, 1; 32 points + guard; 15 harmonics
164  64    u8 gain[64]                  frame f's gain g: x (g + 1) / 256; 255 = x 1 (also when b2 is off); unused 255
228  28    reserved                     0
256  ...   frames                       frames x 128 int8 codes (or int16 LE at 16 bits)
```

- A 32 × 8-bit table is 256 + 4,096 = 4,352 B as a file. On the device the 256-byte header goes into the directory
  entry and the 4,096 B of frames fill one sector exactly. With 8 slots (decided) the directory holds 8 × 256 B = 2 KB
  of headers, well under `ST_PAYLOAD_MAX`.
- A reader refuses a wrong magic, an unknown version, frames outside 1..64, log2len ≠ 7, bits ∉ {8, 16}, enc > 1, a
  size that does not match, or a CRC mismatch.
- `web/wavetables/wt-core.js` `makeJwt` / `parseJwt` are the reference; `test_wt.mjs` checks the round trip and each
  refusal.

### 4.6 Smoothing the harshness of 8 bits: the encodings, and the device's decoder

Juan's request: "if there's a way to process the table to smooth the harshness of 8-bit, that would be key". Four
tools, all in the converter; the device only ever sees codes, a LUT and a gain.

1. **A gain per frame (block floating point).** One byte per frame (`gain[]`, 32 B for a table). A quiet frame is
   scaled up to the whole 8-bit range before it is quantised, and scaled back on decode. With the table normalised as
   a whole (the default, which keeps the sound's dynamics as POS moves), the quiet end of a decaying sound no longer
   lives in 3 or 4 bits.
2. **A companding curve (`enc` 1, MULAW).** A 256-entry decode table with mu 7: steps near zero are about 3.4 x finer
   than linear, steps at full scale about 2.4 x coarser. It helps quiet material when there is no gain per frame; with
   gains on, linear is better (see the measurements), so LINEAR is the default and MU-LAW an option.
3. **Error shaping.** A table is periodic, so its quantisation error is a fixed set of harmonics, not hiss. The encoder
   picks each frame's codes to push that error into the top harmonics, where WAVE's linear read between points and
   its filter soften it: first-order error diffusion round the cycle (twice, so the wrap settles), then a descent that
   moves single codes up or down while the weighted spectral error falls. The weights are 1 for harmonics 1..20,
   falling (raised cosine) to 0.002 at 64; DC 0.25. Deterministic, ≈10-20 ms a table in the browser.
4. **SOFTEN (0-100 %).** A gentle low-pass before quantising: 4th order, its corner from harmonic 63 (0 %) down to
   about 10 (100 %). Off by default.

Dither (TPDF, seeded) stays available, for the plain encoder; with shaping it is not used (the error is already
decorrelated from the signal by the shaping, and dither only adds to it).

**The device's decoder (phase 3), as built into the preview** (`web/wavetables/wt-device.h`, compiled by the tests):

```c
/* one stored point: a LUT and a multiply */
static inline int32_t wt_pt(const int16_t *lut, int8_t c, uint32_t g)
{
    return ((int32_t)lut[(uint8_t)(c + 128)] * (int32_t)(g + 1u)) >> 8;
}
/* one RAM frame at POS pq (Q8, 0 .. 127 << 8): the two stored frames round it, linearly, Q12 */
static void wt_user_frame(const int8_t *codes, const uint8_t *gain, const int16_t *lut, uint32_t nf, int32_t pq,
                          int16_t *out)
{
    uint32_t p = (uint32_t)(pq < 0 ? 0 : pq > (127 << 8) ? (127 << 8) : pq);
    uint32_t s = p * (nf - 1u) * 16u / 127u, i = s >> 12, j = i + 1u < nf ? i + 1u : i, k;
    int32_t fr = (int32_t)(s & 4095u);
    const int8_t *a = codes + i * WF_N, *b = codes + j * WF_N;
    for (k = 0; k < WF_N; k++) {
        int32_t x = wt_pt(lut, a[k], gain[i]), y = wt_pt(lut, b[k], gain[j]);
        out[k] = (int16_t)(x + (((y - x) * fr) >> 12));
    }
}
```

- The LUTs are two `const int16_t[256]` in `.rodata` (1 KB of flash): LINEAR `c * 256`; MULAW
  `round(32512 * ((1 + 7)^(|c|/127) - 1) / 7)` with the sign, `-128 → -32768`. Both map code 127 to 32,512.
- Cost: per point one LUT read and one multiply per stored frame, at **frame-build time only** (`wf_build`'s user
  step and the direct XIP reader's frame fetch), never per sample. The per-sample path stays `wf_read` on int16 RAM
  frames. Gain 255 makes the multiply a no-op (x 256 >> 8), so linear-without-gain tables decode bit-exactly as
  `code << 8`.
- The grid (wave_block for a user table): one frame at POS at rest; eight across the span POS moves
  (`gs = (hi - lo) / 6 + 1`, `g0` as today), each built with `wt_user_frame` at `g0 + k gs`.

**Measured** (32 frames, cycles detected, phase-locked, smooth 25 %; error energy under the table's RMS level; "h1-20"
is the error in harmonics 1..20 only, the part the ear hears as roughness on the notes WAVE plays):

| Sound | Plain 8-bit (TPDF dither) all / h1-20 | Linear, rounded | Gain per frame | **Gain + shaping (SMOOTHED, default)** | Mu-law | Mu-law + gain + shaping |
| --- | --- | --- | --- | --- | --- | --- |
| Sung AH → OH (the mock's vowel) | −40.6 / −45.7 dB | −45.4 / −50.3 | −46.2 / −51.4 | **−43.3 / −54.5** | −44.2 / −49.5 | −41.4 / −52.6 |
| Decaying pluck | −32.6 / −37.7 | −37.8 / −40.3 | −48.5 / −52.9 | **−45.2 / −56.7** | −42.6 / −46.7 | −41.7 / −53.1 |
| Saw, opening filter | −43.2 / −48.2 | −48.0 / −53.5 | −49.2 / −55.8 | **−46.1 / −57.7** | −44.7 / −49.6 | −41.9 / −53.1 |
| Sine | −45.0 / −49.9 | −49.6 / −54.8 | −49.6 / −54.8 | **−47.3 / −57.3** | −44.8 / −47.8 | −41.6 / −53.9 |

- SMOOTHED against the plain 8-bit of the mock: **8.8 to 19 dB less error in harmonics 1..20** (the pluck gains most,
  from the gains). Shaping trades a few dB of total error (moved above harmonic 32) for 3-4 dB less in the low and
  mid harmonics; the gain per frame does the rest.
- Mu-law is worth it only without gains (a quiet tail, +9 dB on the pluck); with gains, linear wins by 2-4 dB. It
  stays an option, and the decoder costs nothing extra (one LUT or the other).
- The page shows the error live (8-BIT ERROR, h1-20, and plain 8-bit for comparison), and an A/B: PLAIN 8-BIT /
  SMOOTHED / 16-BIT REF, all three played through the same JS frame reader.

### 4.7 Phase 1 as built (web only)

- `web/wavetables/`: `index.html` (the page, EN/ES), `wt-ui.js` (the page's code), `wt-core.js` (all the DSP, the
  formats and the JS copy of the frame reader; no DOM), `wt-device.h` (the decoder spec above), `test_wt.mjs` (run
  by `web/test_web.mjs`). Published as `webapp/wavetables/` by `web/make_site.py`; linked from the front page's Studio
  list and footer and from the emulator's links.
- Tables are 32 frames × 128 points × 8 bits; 8 library slots U1..U8 in the browser (IndexedDB). Send to FM-1 /
  emulator are shown disabled ("coming in the next firmware"); no protocol command is used or defined by phase 1.
- The JS reader is checked against C in the tests: `wf_read`, `wf_mix` and `wf_map` are taken from
  `firmware/src/eng_wave.c` itself and compiled, and `wt_user_frame` from `wt-device.h`; outputs match bit for bit.

## 5. Costs and plan

### 5.1 Firmware estimate

| Piece | Flash | Where | RAM |
| --- | ---: | --- | ---: |
| Protocol handler, 6 commands (reuses `pack7`, `st_crc32`, the FM6B-style state) | ≈1.4 KB | 2nd segment (main loop) | State in LOWBUF / `st_buf` (none new) |
| Directory object, allocator, page writer, verify, RAM mirror at boot | ≈0.9 KB | 2nd segment | Pool +64 B (slot mirror: offset, frames, bits, generation) |
| WAVE: A = U1..U16 (enum range and names from the directory through XIP), the user `wf_build` step, the direct XIP reader, the missing-table fallback, the key's generation | ≈1.1 KB | **Main slot**: audio path ≈0.6 KB, pinned layout (`audio_layout.txt`, possibly `FELUCCA_REPIN`) | 0 (the COMB line) |
| DRUM-W and `wt()`: rows 16..23, `dw_poll` copy, `ui_dx` names | ≈0.5 KB | Main (audio bound) and 2nd segment (UI) | Pool +1,056 B (4 rows: 528) |
| Device UI: MENU > WAVETABLES list (name, size, delete), the "RECEIVING TABLE" card, `U3 ?` | ≈0.8 KB | 2nd segment | 0 |
| Guards: GEN, randomisers and presets never pick U; project-load sanitising | ≈0.2 KB | Main | 0 |
| **Total** | **≈4.9 KB (4-6 KB)** | ≈1.5 KB main, ≈3.4 KB 2nd segment | **Pool ≈1.1 KB** (spare 10,080 → ≈8,960) |

- **Flash budget:**
  - Main has 1,928 B free, which might just take the main-slot part, but not the rest.
  - The v1.3 beta has 88 B. So **S1 (the second segment) comes first**: moving the editor protocol (`ed_handle` and
    the rest, 16.9 KB) out of the main slot frees room for everything here.
- **CPU:** WAVE per voice +0; frame building at or below today; fallback reader ≈ `wf_read`. DRUM-W and `wt()` +0.
  Measure with ABOUT's WAVE timing (`PQ_WALL`, `PQ_WRD`) on the device.
- **Tests:** extend `waveframes_test.c`, `wave_click_test.c`, `storage_test.c` (the new map), `backup_test.c`, and a
  node test of `wt-core.js` (detection, resampling, `.jwt` CRC) with vectors.

### 5.2 Phased plan

1. **Phase 1: web converter plus a JS preview (no firmware).** About 4-6 days.
   - Studio tab WAVETABLES: input, detection, slicing, frames, smoothing, quantising, the DRUM-W reduction.
   - Preview through the JS `wf_read` port.
   - A library in IndexedDB; export to `.jwt` and Serum `.wav`; import of Serum, single-cycle and `.jwt` files.
   - Useful on its own, because the exported WAVs work in other synths.
2. **Phase 2: device storage plus transfer.** Needs S1 and the 32/32 split. About 5-7 days plus a hardware test.
   - Flash map: code 0xC8000-0xCFFFF (loader range), tables 0xD0000-0xD7FFF, directory 0xDA000/0xDB000.
     `storage_test` and the static asserts updated.
   - WT_LIST..WT_GET (100-105), INFO `54 01`.
   - Studio's send, list, delete, rename and swap against the FM-1 and the emulator. The emulator persists tables via
     `STORE_AREAS` for free.
   - The installer's backup reads tables.
   - The device's MENU > WAVETABLES list.
3. **Phase 3: WAVE, DRUM-W and `wt()` play user tables.** About 4-5 days.
   - The `wf_build` user step, the XIP fallback reader, the generation in the key, A = U1..U16.
   - DRUM-W TABLE A/B = U1..U8, `wt(16..23)`.
   - Emulator preview through the real engine.
   - CPU and click checks on the device.
   - *Option:* do phase 3 **in the emulator before phase 2's device work.* `nor[]` needs no loader and no segment, so
     Studio's preview becomes the real engine early, and the device follows.

---

## 6. Questions for Juan

1. **The split:** 32 KiB code + 32 KiB tables (8 tables of 32 frames)? Or 40/24? Is the 0xDA000 directory OK?
   BLE_FEASIBILITY.md once wanted that space for an FM6 bank that BYTE no longer has.
2. **The format:** 32 × 128 × 8-bit by default, with 64-frame "LONG" and 16-bit "HQ" options? Or 16-bit only, which
   halves the count?
3. **How projects refer to a table:**
   - by slot number (simple, but replacing or swapping a slot changes what old projects play), or
   - by slot plus the table's id and CRC, with the device saying `U3 ?` when the slot no longer holds that table.
   - Should a project on another FM-1 without the table fall back to SINE?
4. **Writing:** writing stops the transport and gives a ≈50 ms audio gap per erase, the same as FM6B and saves today.
   Is that acceptable, or should Studio refuse while the device plays?
5. **DRUM-W and `wt()`:** 8 user rows (+1,056 B pool, spare ≈8,960) or 4 rows (+528 B)? Or WAVE only?
6. **Should GEN or the randomisers ever pick user tables?** The proposal: never, so a GEN project is reproducible on
   any FM-1.
7. **Backup:** add tables to Studio's backup file only (proposed), or also as `BACKUP_LIST` objects (an archive
   format change)?
8. **Device-side management:** a read-only list plus delete on the device (≈0.8 KB), or Studio only?
9. **Command numbers 100-105:** confirm JIANT FM does not use them (98 and 99 were checked in the 1.5 notes; 100+ was
   not).

## 7. Phases 2 and 3 as built (BYTE v1.3b5)

- **Storage** (`firmware/src/wt_store.c`, second code segment): 8 slots U1..U8; a table's 4,096 B of codes in an
  *allocated* sector of 0xD0000..0xD7FFF (a free one, least erased: the commit is the switch), its 256-byte .jwt header
  in the A/B directory at 0xDA000 / 0xDB000 (commit record type 65, then 8 headers, `sec[8] gen[8] ers[8]`). Every
  table's CRC checked at power-on (damaged: listed, not played). The update loader writes only 0xC8000..0xCFFFF and the
  app slot: tables survive updates (`tests/ldr_test.c`).
- **Protocol** 1.7: 101 WT_LIST, 102 WT_BEGIN, 103 WT_DATA, 104 WT_END, 105 WT_OP, 106 WT_GET (web/EDITOR_PROTOCOL.md,
  `firmware/src/editor_wt.c`); the payload the whole .jwt record. Studio: `web/fm1backup.js` wt* helpers, the
  converter's "Send to FM-1 / emulator" and its device list (GET, rename, move, delete); the emulator answers over the
  channel `jiant-wt` (`web/emu/index.html`). The full backup file gains `wavetables` (version 1 kept).
- **Playback** (`firmware/src/wt_play.c`): WAVE A = 16..23 (U1..U8); `wf_build` makes a whole RAM frame a block from the
  stored table (`wt_uframe`, = wt-core.js userFrame bit for bit, `wt_grid` = userGrid); `wt_uread` reads the flash where
  WAVE has no frames. A slot missing, damaged or not the table the project was saved with (project block 'W' 'T': the
  ids) shows `U3 ?` and plays the formula of its number (A's value % 16, as the firmware always read it). DRUM-W rows
  16..23 and `wt(16..23)` from the headers' DRUM-W rows (+1,056 B pool). GEN and SOUND DICE never pick a user table.
- **Tests**: `tests/wavetable_test.c` (directory, slots, CRC, protocol, power cuts, wear, map), `tests/wavetable_play_test.c`
  (WAVE frames, direct reader, fallback, names, dice, DRUM-W, wt(), project ids), `test_wt.mjs` (the firmware's
  wt_play.c and WAVE on the host firmware against the JS preview), `web/test_backup.mjs` (tables in backups, old
  backups), `web/emu/editor_emu_test.mjs` (round trips against the emulator's firmware).

## 8. Six slots (BYTE v1.4b3)

The owner: "Bajá las tablas a 6 como en FM". The user wavetables go from 8 slots to 6, as JIANT FM has, and the 8 KiB
this frees (0xD0000-0xD1FFF, the old data sectors 0 and 1) go to the second code segment, which grows from 32 KiB to
40 KiB (0xC8000-0xD1FFF; `app.ld` C2SEG, `hal/fm1_flash.h` FL_SEG2_HI, the loader's LDR_C2_HI, `tools/build.py` and
`tools/fm1pkg_make.py` C2_END). The room holds ALIEN's composer (`al_gen`) again and a few of GEN's cold callees.

- **Flash map**: code 0xC8000-0xD1FFF (loader range), tables 0xD2000-0xD7FFF (sectors 2..7), directory 0xDA000/0xDB000
  unchanged. The app can never erase or program 0xD0000-0xD1FFF (FL_STORE_OK leaves the whole segment out).
- **Directory format unchanged**: still 8 entries (`WT_NS`), so DRUM-W's rows, a project's 'W' 'T' ids and v1.3's
  reader all stay as they were. Only U1..U6 (`WT_NU`) hold tables, only in sectors 2..7 (`WT_S0`). WT_LIST says
  nslot 6, nsec 6 and lists 6 slots; INFO's 'T' is `54 02 06 20`. A request for U7/U8 gets rc 1.
- **The update from v1.3 (v1.3b5 .. v1.4b2)**: the package's own loader writes the 40 KiB segment, sectors 0 and 1
  included, *before* the new app ever runs. A table v1.3 kept in sector 0 or 1 is therefore already overwritten when
  the new app first powers on; moving it there is impossible, and moving it inside the loader would mean the loader
  writing the user store and the directory, which it has never been allowed to do (its window is the app slot, the
  segment and the update records). So it is dropped, not moved. At the first power-on `wt_boot` drops from the
  directory every entry that names sector 0 or 1 or that is U7/U8 (its sector 0xFF, its header zeroed, its generation
  +1) in one A/B commit; U1..U6 in sectors 2..7 stay and play byte for byte. Nothing is read from sectors 0 and 1, ever.
  A power cut during the drop leaves the old directory (the same tables play, since the scan ignores what is dropped)
  and the next power-on drops again. A directory with nothing to drop is not written. The sectors U7/U8 used become
  free for U1..U6. Studio keeps the .jwt files (its library, the backup file) to send the dropped tables again.
- **Projects**: a project naming a dropped table (U2 in sector 0) or U7/U8 shows `U2 ?` / `U7 ?` and plays the formula
  of its number, as with any missing table. WAVE A's knob and the editor stop at U6 (A 0..21); a stored 22/23 is kept
  as it is. DRUM-W TABLE A/B's knob stops at U6 the same way.
- **Downgrade to v1.3**: v1.3 reads the same 8-entry directory and finds tables only in U1..U6 and sectors 2..7; its
  loader writes its 32 KiB segment and leaves 0xD0000-0xD1FFF (v1.4b3's segment tail) as is, which v1.3 sees as free
  sectors it may erase and use. Updating again repeats the drop for whatever v1.3 put in sectors 0/1 or U7/U8.
- **Studio**: reads nslot from WT_LIST; its library stays 8 slots; a library slot past the device's nslot is not sent
  (it says so); a backup restore leaves the file's U7/U8 out and says which.
- **Tests**: `tests/wavetable_test.c` (6 slots; the v1.3 directory with tables in sectors 0/1 and U7/U8 after the
  loader's write: the drop, a power cut at each of its 11 writes, the dropped copy damaged, no write when nothing is to
  drop), `tests/ldr_test.c` (the segment to 0xD2000, 0xD2000 on untouched, a c2.bin past 40 KiB refused),
  `web/test_backup.mjs` (a 6-slot BYTE), `web/emu/editor_emu_test.mjs` (6 slots, U7/U8 refused, nothing at 0xD0000).
