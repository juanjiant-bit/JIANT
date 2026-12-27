**JIANT FM V10.9.71 for the Akai MPC Sample: preview.** The FM-1's latest firmware, JIANT FM V10.9.71, as the MPC Sample's whole instrument, with the sample engines only a bigger CPU can run. Free and
GPL-3.0. **Not yet tried on an MPC Sample: testers welcome.**

| File | What it is |
| --- | --- |
| `JIANT-FM-MPC-Sample-V10.9.71-mpc1.zip` | JIANT FM for the **Akai MPC Sample**, started from the microSD card (README inside). |

**New since the previous MPC preview (V10.9.69-mpc1):** the firmware up to **V10.9.71**: STEP takes notes up to the
pattern's LEN (it was 16), and EDIT held + PRESETS keeps EDIT's layer open.

**Since V10.9.07-mpc1:** the firmware up to **V10.9.69**.

- **MUTANT**, a new engine in ADD's place: a growling voice of formants, a downsampler and drives, with its own CHAIN
  (three OTTs, an EQ, a clipper) and a second wave (MORE: B MODE AMT).
- **DRUM-X** punchier (REF kicks with a sub, the 808's clap, harder snares) and **WHEEL**'s additive spectra.
- **The visual pages**: the four parameters on top, the one turning grows in its place, the drum and the engines'
  pictures bigger.
- **ARRANGE**: REC records the parts played as stretches, PRESETS moves through the song; **change project while
  playing** without cutting the tails.
- **MENU > SYSTEM > GENERATIVE ON/OFF** (only manual programming when OFF); **GLO > MIDI OUT** a channel per track;
  **PANIC** cuts the reverb's, delay's and chorus's tails too.
- A project loaded now keeps its reverb's PRE (it went to 0 when its reverb type differed from the one playing).

**Still here from V10.9.07-mpc1:** the firmware up to **V10.9.07**.

- **A euclidean and harmonic ARP**: the ARP page is **MODE, HITS, STEPS, OCT** (1–4, UP, DN or CTR), the MOD page
  **RATE, GATE, DEST, AMT**; OCT+ held gives **ROT, SRC, E2, SWING**. New modes **HARM, INV, STACK2, SPIRAL, SKIP,
  MIRROR, BOUNCE, STAIR, CHAOS, TRIAD, SHUFFL**; each hit can move TIMB, DEC, PAN, CUT, VEL, GATE, RATCH or OCT. A
  double tap on ARP is **LATCH**. Old songs sound the same.
- **A chord identifier**: three keys or more held, the chord is named in the header (root, quality and extensions,
  slash chords too).
- **USER KITS**: a DRUM track saved on SAVE > USER keeps its whole DRUM-X kit (the 8 sounds, MODE, LAYER, SEND, TONE,
  GLUE, GAIN, MATH ...), listed after the factory kits and at the end of PRESETS.
- **ANIMAL > DOG**, a fifth mode: barks from small yaps to big woofs, GROWL, RASP, and with HOWL a held note glides
  into a howl (or a whine); factory presets **DOG** and **HOWL**. PRESETS now says the preset's name when it loads one.
- **GEN rewritten**: a new groove, an ostinato or pedal bass, minor and modal harmonies.
- **A new look**: round shapes everywhere, option knobs in a flat colour per state (OFF dark, ON violet, each option
  its own), the knobs' cards back at the top with larger numbers and names, coloured dots that drift like microscopic
  beings behind the pages, the engines' creatures (snails, FM bugs, ANALOG's being) more alive and floating, no floor
  line under them.
- **SCL > SCENE is gone** (to come back redesigned): SCL is KEY → CHORD → HARMONY; a project saved with SCENE loads and
  plays without it.

**Still in this preview, from V10.8.92-mpc2 / mpc3:** the pads play at the velocity they are hit with (a curve made
for the MPC's pads), **SHIFT + pads 13..16** pick their sensitivity (**OFF**, **SOFT**, **NORMAL**, **HARD**: the
FM-1's MENU > CONTROL > VELOCITY, kept on the card); the fader (KNOB 4) and K1..K3 are absolute (bottom the minimum,
top the maximum, waiting for the fader to pass the value after a page change).

**Only on the MPC Sample's bigger CPU** (not on the FM-1):

- **Every track its own 8 voices** (48 in all), no CPU cutbacks; the load measured on the MPC's CPU, CPU on the screen.
- **SAMPLE**: one shot with experimental modes (GATE, LOOP, PING, REV, SLICE, SCRUB, TAPE), triggers (CHOKE, RATCHET,
  RANDOM, ROUND, VEL, LEGATO, CHANCE), a feedback comb, DESTROY and resampling.
- **GRAIN**: granular, with travel modes (FWD, REV, PING, RANDOM, STRETCH, FREEZE, KEY), time-stretch, feedback with
  shimmer, LIVE on the input or the master, and resampling.
- **DRUM-X's sample layer**: SMORPH from synth to sample on every sound, five blends, slots, slices or a keyed kit.
- **16 sample slots** (60 s each), recording, and the **SAMPLE BROWSER** on the SAMPLE button; WAVs from
  `JIANT/Samples` on the card.

A project made on the MPC opens on an FM-1: SAMPLE and GRAIN tracks play as ANALOG there, DRUM-X as its synth kit.
Projects of the earlier MPC previews open here with their SAMPLE and GRAIN tracks as they were.

**Install (microSD card):**

1. MPC Sample on firmware 1.3.0.12 (on another firmware JIANT does not start and the stock app keeps running).
2. Back up the card. Move away any `autorun` folder at its top.
3. Unzip and copy the `autorun` folder to the top of the card; do not change anything inside it (it replaces the
   previous preview's; `JIANT/flash.img` and `JIANT/Samples` stay).
4. Put WAVs in `JIANT/Samples` if you like. Switch the MPC on: the stock app starts, then JIANT takes over the screen.
5. Push the wheel to go back to the stock app; delete `autorun` to uninstall (`JIANT/flash.img` keeps your music).

**Try it in the browser first:** https://juanjiant-bit.github.io/JIANT/emu/devices.html#mpc

Problems and test reports: [Issues](https://github.com/juanjiant-bit/JIANT/issues). Sources: [`ports/`](https://github.com/juanjiant-bit/JIANT/tree/main/ports).

---

**JIANT FM V10.9.71 para la Akai MPC Sample: preview.** El último firmware de la FM-1, JIANT FM V10.9.71, como el instrumento entero de la MPC Sample, con los motores de samples que solo un CPU más
grande puede correr. Gratis, GPL-3.0. **Todavía no se probó en una MPC Sample: buscamos testers.**

**Nuevo desde la preview anterior para la MPC (V10.9.69-mpc1):** el firmware hasta **V10.9.71**: STEP carga notas
hasta el largo del patrón (LEN; antes hasta 16), y EDIT apretado + PRESETS deja abierta la capa de EDIT.

**Desde V10.9.07-mpc1:** el firmware hasta **V10.9.69**.

- **MUTANT**, un motor nuevo en el lugar de ADD: una voz que gruñe, con formantes, un downsampler y saturaciones, su
  propia CHAIN (tres OTT, un EQ, un clipper) y una segunda onda (MORE: B MODE AMT).
- **DRUM-X** con más golpe (bombos REF con sub, el clap de la 808, redoblantes más duros) y los espectros aditivos de
  **WHEEL**.
- **Las páginas visuales**: los cuatro parámetros arriba, el que gira crece en su lugar, la batería y los dibujos de
  los motores más grandes.
- **ARRANGE**: REC graba las partes tocadas como tramos, PRESETS recorre la canción; **cambiar de proyecto mientras
  suena** sin cortar las colas.
- **MENU > SYSTEM > GENERATIVE ON/OFF** (solo programación manual en OFF); **GLO > MIDI OUT** un canal por pista;
  **PANIC** corta también las colas de la reverb, el delay y el chorus.
- Un proyecto cargado ahora mantiene el PRE de su reverb (se iba a 0 si su tipo de reverb era otro que el que sonaba).

**Sigue de V10.9.07-mpc1:** el firmware hasta **V10.9.07**.

- **Un ARP euclídeo y armónico**: la página ARP es **MODE, HITS, STEPS, OCT** (1–4, UP, DN o CTR), la página MOD
  **RATE, GATE, DEST, AMT**; con OCT+ apretado, **ROT, SRC, E2, SWING**. Modos nuevos **HARM, INV, STACK2, SPIRAL,
  SKIP, MIRROR, BOUNCE, STAIR, CHAOS, TRIAD, SHUFFL**; cada golpe puede mover TIMB, DEC, PAN, CUT, VEL, GATE, RATCH u
  OCT. Doble toque en ARP es **LATCH**. Los temas viejos suenan igual.
- **Un identificador de acordes**: con tres teclas o más apretadas, el acorde aparece en la cabecera (fundamental,
  tipo y extensiones, también acordes con bajo).
- **USER KITS**: una pista DRUM guardada en SAVE > USER guarda su kit DRUM-X entero (los 8 sonidos, MODE, LAYER, SEND,
  TONE, GLUE, GAIN, MATH ...), en la lista después de los kits de fábrica y al final de PRESETS.
- **ANIMAL > DOG**, un quinto modo: ladridos de chiquitos a enormes, GROWL, RASP, y con HOWL una nota sostenida sube
  hasta un aullido (o un gemido); presets de fábrica **DOG** y **HOWL**. PRESETS ahora dice el nombre del preset al
  cargarlo.
- **GEN reescrito**: un groove nuevo, bajo ostinato o pedal, armonías menores y modales.
- **Un look nuevo**: formas redondas en todo, knobs de opción con un color plano por estado (OFF oscuro, ON violeta,
  cada opción el suyo), las tarjetas de los knobs otra vez arriba con números y nombres más grandes, puntitos de
  colores que se mueven como seres microscópicos detrás de las páginas, los bichos de los motores (caracoles, bichitos
  de FM, el ser de ANALOG) más vivos y flotando, sin línea de piso.
- **SCL > SCENE ya no está** (vuelve rediseñado): SCL es KEY → CHORD → HARMONY; un proyecto guardado con SCENE carga y
  suena sin él.

**Sigue en esta preview, de V10.8.92-mpc2 / mpc3:** los pads suenan con la velocity del golpe (una curva hecha para
los pads de la MPC), **SHIFT + pads 13..16** eligen su sensibilidad (**OFF**, **SOFT**, **NORMAL**, **HARD**: MENU >
CONTROL > VELOCITY de la FM-1, guardada en la tarjeta); el fader (KNOB 4) y K1..K3 son absolutos (abajo el mínimo,
arriba el máximo, esperando que el fader pase por el valor después de cambiar de página).

**Solo en el CPU más grande de la MPC Sample** (no en la FM-1):

- **Cada pista con sus 8 voces** (48 en total), sin recortes por CPU; la carga medida en el CPU de la MPC, CPU en pantalla.
- **SAMPLE**: one shot con modos experimentales (GATE, LOOP, PING, REV, SLICE, SCRUB, TAPE), disparos (CHOKE, RATCHET,
  RANDOM, ROUND, VEL, LEGATO, CHANCE), un comb con feedback, DESTROY y resampleo.
- **GRAIN**: granular, con recorridos (FWD, REV, PING, RANDOM, STRETCH, FREEZE, KEY), time-stretch, feedback con
  shimmer, LIVE sobre la entrada o el master, y resampleo.
- **La capa de samples de DRUM-X**: SMORPH de la síntesis al sample en cada sonido, cinco mezclas, slots, slices o un
  kit por teclas.
- **16 slots de samples** (60 s cada uno), grabación y el **SAMPLE BROWSER** en el botón SAMPLE; WAVs desde
  `JIANT/Samples` en la tarjeta.

Un proyecto hecho en la MPC abre en una FM-1: las pistas SAMPLE y GRAIN suenan ahí como ANALOG, DRUM-X como su kit
sintetizado. Los proyectos de las previews anteriores para la MPC abren acá con sus pistas SAMPLE y GRAIN como estaban.

**Instalación (tarjeta microSD):**

1. MPC Sample con el firmware 1.3.0.12 (con otro firmware JIANT no arranca y sigue la app de fábrica).
2. Hacé un backup de la tarjeta. Si arriba de todo hay una carpeta `autorun`, movela a otro lado.
3. Descomprimí y copiá la carpeta `autorun` arriba de todo en la tarjeta; no cambies nada adentro (reemplaza la de la
   preview anterior; `JIANT/flash.img` y `JIANT/Samples` quedan).
4. Si querés, poné WAVs en `JIANT/Samples`. Prendé la MPC: arranca la app de fábrica y después JIANT toma la pantalla.
5. Apretá la rueda para volver a la app de fábrica; borrá `autorun` para desinstalar (`JIANT/flash.img` guarda tu música).

**Probalo antes en el navegador:** https://juanjiant-bit.github.io/JIANT/emu/devices.html#mpc

Problemas e informes de prueba: [Issues](https://github.com/juanjiant-bit/JIANT/issues).
