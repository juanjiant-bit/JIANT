**JIANT BIO V10.8.92 for the Akai MPC Sample: preview.** The FM-1's latest public firmware, V10.8.92 "JIANT BIO"
(JIANT FM until now), as the MPC Sample's whole instrument, with the sample engines only a bigger CPU can run. Free and
GPL-3.0. **Not yet tried on an MPC Sample: testers welcome.**

| File | What it is |
| --- | --- |
| `JIANT-FM-MPC-Sample-V10.8.92-mpc3.zip` | JIANT BIO for the **Akai MPC Sample**, started from the microSD card (README inside). |

**Fixed in V10.8.92-mpc3:** the pads played every note at the same velocity (100), however hard they were hit. Now
each hit plays at its own velocity, on every track and engine (chords, arp, recording and MIDI OUT too), through a curve
made for the MPC's pads: a soft hit is clearly softer, a light-medium one already reaches high values.

**New in V10.8.92-mpc3:** **SHIFT + pads 13..16** pick the pads' sensitivity: **OFF** (every hit 100), **SOFT** (the
most sensitive), **NORMAL** (the default), **HARD**. It is the FM-1's MENU > CONTROL > **VELOCITY** (hold HOME for the
MENU; **VEL MIN** there sets the softest hit's floor), kept on the card with the settings, and shown at the left of the
screen. A held pad lights as bright as it was hit.

**Fixed in V10.8.92-mpc2:** the fader (KNOB 4) and K1..K3 moved their parameter by the wrong amount (too far when moved
fast, a short list at once, a wide value not to its end). Now they are absolute: bottom the minimum, top the maximum,
proportional between, on every page; after a page change the parameter waits until the fader passes its value (no jumps).

**New since the previous MPC preview (V10.8.48-mpc1):** the firmware up to V10.8.92, **JIANT BIO**.

- **JIANT BIO**: the new name, and a new start, **Mitosis**: a cell born in the middle of the screen splits in two and
  writes "jiant" and "bio". The engines' beings now **wander** across their picture while they sound.
- **WAVE**, a new wavetable engine: JIANT BYTE's 16 waves as tables, A / B MIX, POS, WARP, DETUNE, SUB, and six tables of
  your own (U1..U6) from JIANT Studio.
- **MATH**: formulas of your own (**USER**), **TIME** (KEY / LOCK / TEMPO), **WAVE SYNC**, and **BYTE MORPH** between two
  formulas (ALGO B).
- **SEQ EDIT at your fingertips**: KNOB 4 moves the selection at once (NUDGE, ROTATE, SHIFT, TRANSP, OCTAVE, STRETCH),
  one UNDO a turn; STRETCH, SQUEEZE, REPEAT, DUP, GENERATE and RANDOM; RAMP as a modulation source.
- **LIFE** grows up: extreme at 100, a slow memory and a ring that mutates every 4 bars; **LIFE FX** plays the sends
  (dub throws, tail cuts, space that opens up, send sequences that stretch).
- **GLO > PADS** (the keys as pads: PLAY, MUTE, RESET), **GLO > ENV** (one GLOBAL ENVELOPE for every track),
  **FX > OTT** (a two-band compressor on each track), **FX > GATE**, the **DJ FILTER** on FX + KNOB 1, **REPEAT** on the
  beat, **SAVE LOOP** into one part of a project.
- **GENE** from JIANT BYTE's generator (song plans, grich, OTT on the electronic genres) and **RADIO ONDA**: the scope
  as an orbit around the knob, coloured by the loudest track; HOME > **VISUAL**, the screen saver.
- **DRONE CLAY**'s keys play notes and record its strikes; a new **ROOM** reverb; a quieter, cleaner mix (no bitcrushed
  tails at any MASTER level).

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
Projects of V10.8.48-mpc1 open here with their GRAIN tracks as GRAIN.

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

**JIANT BIO V10.8.92 para la Akai MPC Sample: preview.** El último firmware público de la FM-1, V10.8.92 "JIANT BIO"
(hasta ahora JIANT FM), como el instrumento entero de la MPC Sample, con los motores de samples que solo un CPU más
grande puede correr. Gratis, GPL-3.0. **Todavía no se probó en una MPC Sample: buscamos testers.**

**Arreglado en V10.8.92-mpc3:** los pads tocaban todas las notas con la misma velocity (100), sin importar la fuerza
del golpe. Ahora cada golpe suena con su propia velocity, en todos los tracks y motores (acordes, arp, grabación y MIDI
OUT también), con una curva hecha para los pads de la MPC: un golpe suave suena claramente más suave, uno medio-liviano
ya llega a valores altos.

**Nuevo en V10.8.92-mpc3:** **SHIFT + pads 13..16** eligen la sensibilidad de los pads: **OFF** (todos los golpes a
100), **SOFT** (la más sensible), **NORMAL** (la de fábrica), **HARD**. Es MENU > CONTROL > **VELOCITY** de la FM-1
(mantené HOME para el MENU; **VEL MIN** ahí fija el piso del golpe más suave), se guarda en la tarjeta con los ajustes y
se ve a la izquierda de la pantalla. Un pad apretado se ilumina tan fuerte como se lo golpeó.

**Arreglado en V10.8.92-mpc2:** el fader (KNOB 4) y K1..K3 movían su parámetro una cantidad equivocada (de más al moverlos
rápido, una lista corta de una, un valor amplio sin llegar al final). Ahora son absolutos: abajo el mínimo, arriba el
máximo, proporcional en el medio, en todas las páginas; al cambiar de página el parámetro espera a que el fader pase por
su valor (sin saltos).

**Nuevo desde la preview anterior para la MPC (V10.8.48-mpc1):** el firmware hasta V10.8.92, **JIANT BIO**.

- **JIANT BIO**: el nombre nuevo y un arranque nuevo, **Mitosis**: una célula nace en el centro de la pantalla, se parte
  en dos y escribe "jiant" y "bio". Los seres de los motores ahora **pasean** por su dibujo mientras suenan.
- **WAVE**, un motor nuevo de wavetables: las 16 ondas de JIANT BYTE como tablas, A / B MIX, POS, WARP, DETUNE, SUB, y
  seis tablas propias (U1..U6) desde JIANT Studio.
- **MATH**: fórmulas propias (**USER**), **TIME** (KEY / LOCK / TEMPO), **WAVE SYNC** y **BYTE MORPH** entre dos
  fórmulas (ALGO B).
- **SEQ EDIT al toque**: KNOB 4 mueve la selección en el momento (NUDGE, ROTATE, SHIFT, TRANSP, OCTAVE, STRETCH), un
  UNDO por giro; STRETCH, SQUEEZE, REPEAT, DUP, GENERATE y RANDOM; RAMP como fuente de modulación.
- **LIFE** crece: extrema en 100, con memoria lenta y un anillo que muta cada 4 compases; **LIFE FX** toca los envíos
  (tiros dub, cortes de colas, espacio que se abre, secuencias de envíos que se estiran).
- **GLO > PADS** (las teclas como pads: PLAY, MUTE, RESET), **GLO > ENV** (una ENVOLVENTE GLOBAL para todas las
  pistas), **FX > OTT** (un compresor de dos bandas en cada pista), **FX > GATE**, el **DJ FILTER** en FX + KNOB 1,
  **REPEAT** a tiempo, **SAVE LOOP** en una sola parte de un proyecto.
- **GENE** con el generador de JIANT BYTE (planes de tema, grich, OTT en los géneros electrónicos) y **RADIO ONDA**: el
  scope como una órbita alrededor de la perilla, del color de la pista que más suena; HOME > **VISUAL**, el protector
  de pantalla.
- Las teclas de **DRONE CLAY** tocan notas y graban sus golpes; un **ROOM** nuevo; una mezcla más limpia (sin colas con
  bitcrush a ningún nivel de MASTER).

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
sintetizado. Los proyectos de V10.8.48-mpc1 abren acá con sus pistas GRAIN como GRAIN.

**Instalación (tarjeta microSD):**

1. MPC Sample con el firmware 1.3.0.12 (con otro firmware JIANT no arranca y sigue la app de fábrica).
2. Hacé un backup de la tarjeta. Si arriba de todo hay una carpeta `autorun`, movela a otro lado.
3. Descomprimí y copiá la carpeta `autorun` arriba de todo en la tarjeta; no cambies nada adentro (reemplaza la de la
   preview anterior; `JIANT/flash.img` y `JIANT/Samples` quedan).
4. Si querés, poné WAVs en `JIANT/Samples`. Prendé la MPC: arranca la app de fábrica y después JIANT toma la pantalla.
5. Apretá la rueda para volver a la app de fábrica; borrá `autorun` para desinstalar (`JIANT/flash.img` guarda tu música).

**Probalo antes en el navegador:** https://juanjiant-bit.github.io/JIANT/emu/devices.html#mpc

Problemas e informes de prueba: [Issues](https://github.com/juanjiant-bit/JIANT/issues).
