# JIANT EAR — Manual de usuario

**JIANT EAR beta18 para el M-VAVE FM-1** (una versión de prueba; el paquete del instalador es el firmware de la
beta18, y el emulador de JIANT Studio corre la beta20, cuyos cambios desde la beta18 son solo dibujos de la pantalla).
El aparato se presenta como **JIANT EAR V10.8.89**: la versión de JIANT FM de la que salió.

> *English version: [MANUAL-EAR.md](MANUAL-EAR.md).*

> **Una beta.** JIANT EAR es un firmware aparte, todavía en prueba. Todo lo de este manual anda en el emulador (el
> mismo código que el firmware) y en las pruebas automáticas; grabar por USB, subir WAV y guardar en la flash todavía
> necesitan más pruebas en FM-1 reales. Hacé copia de los proyectos que quieras conservar antes de instalarlo.

JIANT EAR convierte el FM-1 en una **caja de samples**. JIANT FM hace sus sonidos con síntesis; EAR es el que escucha:
toma sus sonidos de afuera (tu voz, un disco, la calle, lo que toca otra pista), los corta en golpes y granos y los
vuelve a imprimir. Este manual nombra cada página, perilla y mensaje como los muestra el aparato.

## Contenido

1. [Qué es JIANT EAR](#1-qué-es-jiant-ear)
2. [Instalar, probar y conectar](#2-instalar-probar-y-conectar)
3. [El panel](#3-el-panel)
4. [Las secciones y sus páginas](#4-las-secciones-y-sus-páginas)
5. [Los cuatro motores](#5-los-cuatro-motores)
6. [Samples: slots y bancos](#6-samples-slots-y-bancos)
7. [REC: samplear en el aparato](#7-rec-samplear-en-el-aparato)
8. [CHOP: un loop hecho kit](#8-chop-un-loop-hecho-kit)
9. [Guardar samples y volver a fábrica](#9-guardar-samples-y-volver-a-fábrica)
10. [Samples desde la computadora: el editor y JIANT Studio](#10-samples-desde-la-computadora-el-editor-y-jiant-studio)
11. [Secuenciador, GEN y canciones](#11-secuenciador-gen-y-canciones)
12. [Efectos, modulación y la mezcla](#12-efectos-modulación-y-la-mezcla)
13. [Capacidades](#13-capacidades)
14. [Las betas](#14-las-betas)
15. [Límites y problemas](#15-límites-y-problemas)

---

## 1. Qué es JIANT EAR

- **Seis pistas**, cada una con uno de **cuatro motores** que tocan sonidos grabados: **DRUM-S** (una batería de
  samples), **SAMPLER** (un sample en las teclas), **GRAIN** (granular) y **EXT** (la entrada USB, procesada en vivo).
- **16 slots de samples** y **3 bancos de fábrica**: VIVO, DURO y GOLPE.
- **Grabar en el aparato** lo que entra por USB, lo que está sonando en el FM-1 (resample) o una pista, a tiempo con
  el compás.
- **Subir WAV** desde el editor web o JIANT Studio, por el mismo cable.
- **CHOP**: un loop cortado en sus golpes, listo para tocar como kit.
- **El secuenciador** de JIANT FM (hasta 64 pasos, EUCLID, FUGUE, automatización), **canciones**, SCENE, los efectos y
  la matriz de modulación.
- **GEN**: un dado que tira un beat entero en las seis pistas.

**Lo que no está** (es de JIANT FM): los motores de síntesis (ANALOG, FM6, MATH, WAVE …), DRUM-X, DRONE CLAY, el
generador de canciones de HOME, JAM y TAKE. **Los proyectos de JIANT FM abren**: sus secuencias, canciones, efectos y
automatización quedan, y sus pistas pasan a ser motores de EAR.

## 2. Instalar, probar y conectar

Todo vive en **JIANT Studio** (elegí **EAR** arriba) y en la página propia de EAR adentro:

- **Emulador**: el mismo código del firmware en el navegador. Tocá la pantalla para prender el sonido. Cualquier
  navegador moderno; girá el teléfono para un panel más grande. El emulador no tiene entrada de audio: ahí REC solo
  puede grabar MAIN (y pistas sueltas).
- **Instalador**: pone la beta en el FM-1 por USB, desde Chrome en Android o en una computadora (con cable OTG en el
  teléfono). Pide permiso de MIDI (SysEx): aceptalo. El iPhone no tiene Web MIDI, así que no puede instalar. Hacé
  copia antes.
- **Editor**: sonidos, pasos, mezcla y la biblioteca del FM-1 desde la computadora o el teléfono, más la pestaña
  **SAMPLES** (ver [10](#10-samples-desde-la-computadora-el-editor-y-jiant-studio)).
- **Guía**: la guía corta de uso, actualizada con cada beta.
- **Studio › Samples**: los 16 samples del aparato o del emulador de EAR: escucharlos, bajarlos como WAV, reemplazarlos,
  cortar loops en kits, guardar en la flash.

Al prender, la pluma dibuja una cóclea (una espiral) y escribe **JIANT EAR**; MENU › ABOUT también dice JIANT EAR.

## 3. El panel

Los mismos controles que en JIANT FM:

| Control | Hace |
| --- | --- |
| **ALGORITHM** | Elige la pista (T1–T6; T5 y T6 solo con GLO › SYSTEM › TRACKS 6). |
| **Botones de sección** (HOME, EDIT, ENV, LFO, FX, SEQ, SCL, ARP, GLO, SAVE) | Abren su sección; cada sección tiene su color (su "sala"). Adentro, otro toque va al grupo siguiente. |
| **SELECT** | Recorre las páginas de la sección (las pestañas de arriba de la pantalla). Se frena en los extremos. |
| **KNOB 1–4** | Las cuatro bolas de abajo de la pantalla. |
| **PRESETS** | Los sonidos de la pista. La lista recorre los cuatro motores, así que PRESETS también cambia el motor. **EDIT apretado + PRESETS**: el primer sonido del motor siguiente / anterior. En SEQ › STEP mueve el cursor de paso. |
| **OCT+ / OCT−** | La octava del teclado; en las páginas y mensajes que lo piden, **OCT+** lo hace y **OCT−** cancela o deshace. |
| **PLAY / REC** | Arrancar / parar; armar la grabación, como en JIANT FM. |
| **Las teclas** | Tocan la pista elegida: el kit de DRUM-S (los carriles de la grilla de batería), SAMPLER y GRAIN a la altura de la nota, EXT afinado a la nota. |

Las capas de JIANT FM andan como allá (manteniendo un botón): **FX** los efectos punch-in en las teclas, con **KNOB 1**
el **DJ FILTER** maestro y **KNOB 2–4** las macros M2–M4; **GLO** mutes, solos y UNDO (GLO + G4); **SAVE** las partes
de la canción en vivo; **SEQ** apretado: SEQ EDIT; **HOME** apretado: el MENU.

## 4. Las secciones y sus páginas

Lo que tiene cada sección en EAR (visto en las pantallas de la beta20). Los grupos son las pestañas; SELECT recorre
todas las páginas.

| Sección | Grupos · páginas | Perillas |
| --- | --- | --- |
| **HOME** | **TRACKS** · LIFE · MACROS — **TRACK** — **SONG** (ARRANGE, ARRANGE 2) | TRACKS: LEVEL, PAN, DELAY, SPACE (envíos) de la pista elegida. LIFE: FILTER, TIMBRE, STEREO, FX. MACROS: M1–M4 con sus destinos (de fábrica M1 CUT, M2 REV, M3 DLY, M4 DIST). TRACK: las cuatro perillas HOME del motor. ARRANGE: ROW, PART, BARS, SCENE. |
| **EDIT** | **SOUND**: las páginas del motor y **REC** — **TONE**: LEVEL · FILTER — **FOCUS** (SAMPLER, GRAIN) — **PLAY** (SAMPLER, GRAIN) | Ver [5](#5-los-cuatro-motores). LEVEL: GAIN, LEVEL, PAN. FILTER: TYPE, CUT, RES, IMAGE. FOCUS: PARAM, su valor, SRC, AMT (un slot de MOD apuntado ahí). PLAY: POLY, GLIDE, UNISON, VEL. |
| **ENV** | **AMP** | ATTACK, DECAY, SUSTAIN, RELEASE. |
| **LFO** | **LFO** · LFO 2 · LFO DEST — **MOD** — **MOD SEQ** · MOD SEQ 2 | LFO: RATE, WAVE, MODE, FADE; después PHASE; DEST: PITCH, FILTER, SHAPE, AMP. MOD: SLOT, SRC, DEST, AMT. MOD SEQ: STEP, LEVEL, LEN, SLEW; después DIV. |
| **FX** | **SENDS** · CHORUS — **DIST** — **DELAY** (tres páginas) — **SPACE** (tres páginas) — **MST** (MASTER, EQ, TAPE) | Ver [12](#12-efectos-modulación-y-la-mezcla). |
| **SEQ** | **STEP** (cuatro páginas) — **EUCLID** (dos) — **FUGUE** — **AUTO** (dos) — **GEN** | STEP: STEP, LANE (DRUM-S) / NOTE, HIT, ACC; LEN, DIV, SWING, GATE; SPAN, FIT; PITCH, CHANCE, HUMAN, REC GRID. EUCLID: DENS, STEPS, ROTATE, LANE; ACCENT, GHOST, RATCHET, VARY. FUGUE: HEAD, RATE, DIR, INTVL. AUTO: PLAY, EVENT, LOCK, CLEAR; ROW, STEP, PARAM, VALUE. GEN: STYLE, DENS, SWING, SEED. |
| **SCL** | **KEY** — **CHORD** — **PROG** — **SCENE** | KEY: ROOT, SCALE, QUANT, ALL TRK. CHORD: CHORD, VOICING, STRUM, TRANS. PROG: PROG, LENGTH, EVOLVE, SKIP. SCENE: LEADER, TRACK, ROLE, CHORD. |
| **ARP** | **ARP** · ARP 2 | MODE, RATE, OCT, GATE; SWING, PROB, HOLD, ORDER. |
| **GLO** | **MIX** — **SENDS** — **SYSTEM**: GLOBAL · SYSTEM · KEY SPLIT · KEY SPLIT 2 · GLOBAL ENVELOPE | MIX: LEVEL, PAN, MUTE, BPM (un toque de OCT+: DJ FILT). SENDS: CHORUS, DELAY, SPACE. GLOBAL: BPM, SWING, CLOCK, TUNE. SYSTEM: TRACKS, LOAD, ROUTE, CPU. KEY SPLIT: SPLIT, LOW TRK, HIGH TRK, KEY CUT; LOW OCT, HIGH OCT, MIDI CH, MIDI CUT. GLOBAL ENVELOPE: ATTACK, DECAY, SUSTAIN, RELEASE (OFF en el medio). |
| **SAVE** | **PROJECT**: PROJECTS · PART SLOTS — **SOUND**: USER · PRESETS — **TOOLS** | PROJECTS: PROJECT (1–8), LOAD, ERASE, SAVE. PART SLOTS: PART (A–D), PLAY/EDIT, ERASE, SAVE. USER: SLOT (U01 …), LOAD, ERASE, SAVE. PRESETS: NO., ENG, FAV, LIST. TOOLS: TARGET (PROJECT, TRACK, SOUND, SONG, SYSTEM), ACTION, DO (OCT+). |

**El aspecto.** Cada sección es una sala de color plano; las perillas son bolas, las pestañas píldoras. Las formas **se
mezclan donde se pisan**, como tintas: en las salas claras se multiplican (amarillo sobre celeste da verde), en las
oscuras se suman como luz; un grano suave como el del papel. Las seis pistas son seis bolas de color arriba de cada
página.

## 5. Los cuatro motores

Cada motor tiene sus páginas de **SOUND** y después **REC** (la misma en los cuatro; ver
[7](#7-rec-samplear-en-el-aparato)). Girá SELECT en EDIT para recorrerlas. Al prender, las pistas son **DRUM-S** (KIT),
**SAMPLER** (BASS), **SAMPLER**, **GRAIN** (CLOUD), **SAMPLER** y **EXT** (THRU); con TRACKS 4 (lo de fábrica) T5 y T6
duermen.

### DRUM-S — una batería de samples

Ocho sonidos en las teclas y en la grilla de batería del secuenciador (sus carriles y su mapa GM son los de JIANT FM).
El kit son los slots **1–8 (A)** o **9–16 (B)**.

| Página | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **KIT** | KIT (A 1-8, B 9-16) | TUNE | DECAY | TONE |
| **MORPH** | MORPH (hacia el otro kit) | BLEND (XFADE, LAYER, RING, VEL, SPEC) | DRIVE | FEEDBK |
| **SHAPE** | STRETCH | SHIFT | TRANS | T.SRC |
| **TEXTURE** | CONTRAST | DENS | VARIA | FILTER |
| **KIT 2** | SPREAD | CHOKE | DESTROY | TARGET (el slot que usan REC y CHOP) |
| **REC** | SRC | BARS | RATE | DO |

- **CHOKE**: el hat cerrado corta al abierto.
- **BLEND SPEC**: MORPH va de A a B banda por banda, primero los graves (al 25 % los graves ya son de B, los agudos
  todavía de A).
- **SHAPE** (deformar el kit; las cuatro perillas para todo el kit, automatizables, se guardan con el proyecto):
  - **STRETCH** −64…63: el largo del cuerpo sin cambiar su altura, x0,25 … x4 (0: como se grabó).
  - **SHIFT** −24…+24 semitonos: la altura del cuerpo sin cambiar su largo (TUNE sigue siendo el resample de siempre:
    altura y largo juntos).
  - **TRANS** −64…63: para arriba, el cuerpo se agacha debajo del transitorio y el ataque se destaca; para abajo, el
    transitorio baja (−64: el golpe entra en fade). Nunca sube el nivel por encima del sample.
  - **T.SRC** OFF, 1…16: los primeros 10 ms salen de otro slot (el click de un bombo sobre un pad, el chasquido de un
    redoblante sobre un tom), y el cuerpo propio del golpe entra en fade.
  - Los **primeros 10 ms** de cada golpe siempre suenan como se grabaron: STRETCH y SHIFT actúan solo sobre el cuerpo.
- **TEXTURE**:
  - **CONTRAST** −64…63: para arriba, las partes bajas de cada golpe bajan (más seco, con gate); para abajo, suben (la
    cola sostenida), nunca más allá del pico del golpe.
  - **DENS** (densidad) −64…63: el largo de los granos: para arriba una nube densa, para abajo borroso.
  - **VARIA** −64…63: cada golpe con su propia altura (± 1 semitono) y nivel. Para arriba cambia en cada golpe; **para
    abajo queda fijo por paso**, así cada paso del patrón tiene su variación y suena igual en cada vuelta.
  - **FILTER**: la ENV del kit sobre el filtro de la pista.
- Las páginas KIT, MORPH y SHAPE dibujan en relieve el espectro del último pad tocado (el tiempo de izquierda a
  derecha, las bandas de los graves al fondo a los agudos adelante; naranja el transitorio, el color de la sala lo
  tonal, gris el ruido).
- Perillas de HOME: TUNE, DECAY, TONE, MORPH. Entre los presets: KIT, TIGHT, MORPH, RING, VEL.

### SAMPLER — un sample en las teclas

| Página | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **SAMPLE** | SLOT (1–16) | START | LENGTH | MODE (ONE, GATE, LOOP, PING, REV, SLICE) |
| **WARP** | TUNE (±24) | FEEDBK (un comb afinado a la nota) | TONE | DESTROY |
| **SHAPE** | XFADE | STRETCH | SHIFT | CONTRAST |
| **KEYS** | KEYS (PITCH, FIXED, SLOTS) | SLICES | SPREAD | CHOKE |
| **REC** | SRC | BARS | RATE | DO |

- **MODE**: ONE toca hasta el final; GATE mientras tenés la tecla apretada; LOOP y PING repiten la región (PING de ida
  y vuelta); REV al revés; SLICE corta la región en SLICES, una por tecla.
- **XFADE** (LOOP): el final del loop se funde con su comienzo (potencia constante, hasta la mitad de la región), así
  cualquier pedazo loopea sin click.
- **SHAPE** (beta17): **STRETCH** alarga o acorta el sample sin cambiar su altura (x4 para cada lado), **SHIFT** mueve
  la altura ±24 semitonos sin cambiar el largo, **CONTRAST** para arriba baja las partes bajas (más seco, cortado), para
  abajo las sube (la cola sostenida). Los primeros 10 ms siempre suenan como se grabaron. No actúan sobre REV ni PING.
  Presets: **SLOWPAD** y **OCTKEYS**.
- **KEYS**: PITCH toca el sample a la nota; FIXED la misma altura en todas las teclas; SLOTS un slot en cada tecla.
- La página SAMPLE dibuja la onda con START y LENGTH como una banda inclinada.
- Entre los presets: KEYS, PAD, VOX, BASS, BELL, CHOP, LOFI, RESO, RESAMPLE, SLOWPAD, OCTKEYS.

### GRAIN — granular, en estéreo

| Página | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **CLOUD** | SLOT (1–16, LIVE, MST) | POS | SIZE | DENS |
| **SPRAY** | SPRAY | SPREAD (paneo por grano) | DETUNE | REVERSE |
| **OSC FB** | PLAY (CLOUD, OSC) | FORMANT | FEEDBACK | SHIMMER |
| **TRAVEL** | TRAVEL (FWD, REV, PING, RAND, FREEZE) | SPEED | REGION | WINDOW (HANN, TRI, PERC, SWELL) |
| **REC** | SRC | BARS | RATE | DO |

- 4 voces de 6 granos cada una.
- **SLOT LIVE** granula el último medio segundo de la entrada USB; **SLOT MST** (beta17) granula lo que tocan **las
  otras pistas**: un delay granular. Con LIVE, si entra audio por USB toma la entrada. El sonido propio de GRAIN no
  vuelve a entrar, salvo por **FEEDBACK**: cada eco a ese porcentaje del anterior, al 100 % los ecos se sostienen.
- **SHIMMER** sube algunos granos una octava; con FEEDBACK cada pasada sube otra, como una reverb shimmer. Probá los
  presets **ECHOES** y **HALO**.
- **PLAY OSC**: la nube como oscilador. Arranca un grano en cada período de la nota tocada, así la altura siempre es la
  de la tecla; SIZE es cuántos períodos dura un grano (1: un pulso que zumba; 2 o más: suave); **FORMANT** (±24
  semitonos) cambia el color, no la altura; POS, TRAVEL, SPEED y REGION se mueven por el sample como por una wavetable.
  Presets **OSC**, **SCANWAV**, **VOXSYN**.
- Otros presets: CLOUD, SHIMMER, FREEZE, STRETCH, SCAN, SCATTER, LIVE.

### EXT — la entrada USB, procesada

Lo que entra por USB (la computadora o el teléfono con USB IN+OUT, o una interfaz en HOST), tocado y ensuciado adentro
del FM-1.

| Página | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **INPUT** | THRU | GAIN | FREEZE | WIDTH |
| **PROCESS** | FEEDBK | TONE | DESTROY | VOICES |
| **VOICES** | SIZE | DELAY | KEYS (PITCH …) | TARGET (el slot que usan REC y CHOP) |
| **REC** | SRC | BARS | RATE | DO |

- **THRU** deja pasar la entrada (usalo para escuchar lo que vas a samplear).
- Las teclas tocan la entrada **afinada a la nota**: dos cabezales sobre el anillo en vivo. **FREEZE** congela el
  anillo.
- Entre los presets: THRU, HARMONY, OCTAVER, FREEZE, RESO, CRUSH, WIDE.

## 6. Samples: slots y bancos

- **16 slots.** 1–8 son el kit: KICK, SNARE, CLAP, CHAT, OHAT, TOM, RIM, PERC. 9–16 son sonidos para tocar: KEYS, PAD,
  LEAD, BASS, BELL, AIR, LOOP, FX. Los mismos roles están en los mismos slots en todos los bancos, así un patrón o un
  preset anda con cualquiera.
- **3 bancos de fábrica**, que se eligen en **SAVE › TOOLS › BANK** y se guardan con el proyecto:
  - **VIVO**: tocado (piano, guitarra, casio, teponaztli, MPC).
  - **DURO**: gabber, breakcore, drones, sintes.
  - **GOLPE**: un kit propio, más al frente, con saturación suave; sus slots 9–16 son los de VIVO y DURO.
  Cambiar de banco cambia enseguida los slots que tienen un sonido de fábrica; un slot que grabaste o guardaste no se
  toca.
- Lo que grabás o subís **reemplaza al slot por encima del banco de fábrica**; **RESET** trae de vuelta el de fábrica.
- Cada slot guarda su sonido en **µ-law de 8 bits** (más limpio) o **ADPCM de 4 bits** (el doble de tiempo en el mismo
  lugar), a **44,1, 22,05 u 11,025 kHz**. Menos kHz: más tiempo, más lo-fi. Los golpes de fábrica son µ-law (por el
  ataque); los sonidos tonales y largos, ADPCM.

## 7. REC: samplear en el aparato

La página **REC** de cada motor (EDIT, SELECT hasta la página con SRC, BARS, RATE, DO).

1. Conectá el FM-1 por USB. En la computadora o el teléfono elegí el FM-1 como salida de audio y poné lo que querés
   samplear. Para escucharlo antes, usá una pista con EXT en THRU.
2. **ALGORITHM**: la pista que lo va a recibir. **EDIT**, SELECT hasta **REC**.
3. Adónde va: **SAMPLER** y **GRAIN** graban en su **SLOT** (primera página); **DRUM-S** y **EXT** en su **TARGET**
   (KIT 2 / VOICES).
4. Poné las perillas:
   - **KNOB 1 SRC**: **IN** (lo que entra por USB), **MAIN** (lo que toca el FM-1: un resample, con efectos),
     **IN+MAIN**, **T1–T6** (una pista sola, con su LEVEL y PAN, sin los efectos de envío) o **THIS** (la pista que
     graba: en EXT, la entrada como la procesó EXT).
   - **KNOB 2 BARS**: de **1 BEAT** a **8 BAR**.
   - **KNOB 3 RATE**: **44K 8B, 22K 8B** (lo de fábrica), **11K 8B, 44K 4B, 22K 4B, 11K 4B**.
   - **KNOB 4 DO → REC**, y después **OCT+**. La perilla solo elige; OCT+ lo hace (el encabezado dice **OCT+: …**).
5. Con el secuenciador andando arranca en el compás siguiente (**REC AT NEXT BAR**); parado, enseguida. Cuando termina
   la pantalla dice **REC DONE** y el slot ya toca lo que grabaste.

**Mensajes**
- **CUT SHORT: TRY 4B OR 11K**: lo que pediste no entra en la memoria de grabación y se cortó; probá 4B o menos kHz.
- **NO ROOM: SAVE OR RESET**: la memoria está llena: guardá, o liberá un slot.

**Resample**: SRC MAIN graba lo que está sonando y lo vuelve a tocar en otra pista; T1–T6 saca una pista de la mezcla;
THIS en EXT graba lo que EXT le hizo a la entrada, así podés tocar un slot, procesarlo y volver a grabar encima, un
loop de desgaste.

## 8. CHOP: un loop hecho kit

1. Poné el loop en un slot: grabalo, subilo, o usá el **LOOP** de fábrica (slot 15).
2. En una pista **DRUM-S** poné **TARGET** (KIT 2) en ese slot; en SAMPLER o GRAIN, su **SLOT**.
3. En la página REC: **DO → CHOP**, y después **OCT+**.
4. EAR encuentra hasta **8 golpes** y los pone en el **otro kit**: un loop en 9–16 va a 1–8, uno en 1–8 a 9–16. Una
   pista DRUM-S pasa sola a ese KIT. Los cortes se llaman CUT1 … CUT8.
5. Tocá las teclas o armá un patrón en SEQ: cada carril es un golpe del break.

Si el loop no tiene golpes claros (una pared de ruido, un pad), CHOP lo corta en **8 partes iguales**, como la grilla de
un sampler (el LOOP de DURO hace eso; el de VIVO da sus golpes). Los cortes van a la RAM como una grabación: SAVE los
guarda.

## 9. Guardar samples y volver a fábrica

- Lo que grabás o subís vive primero en la **RAM** (unos 50 KB). Suena enseguida, pero **se pierde al apagar**.
- **DO → SAVE + OCT+** (en REC) o **Guardar en el aparato** (en el editor o en Studio) lo pasa a la **flash**
  (188 KB). El secuenciador tiene que estar parado: escribir la flash calla el audio un momento. Después la RAM queda
  libre para grabar más.
- **DO → RESET + OCT+** le devuelve al slot su sonido de fábrica. Si estaba guardado, hacé SAVE después para que el
  cambio quede.
- Un corte de luz mientras guarda deja el banco vacío, nunca roto: vuelven los sonidos de fábrica.

## 10. Samples desde la computadora: el editor y JIANT Studio

**La pestaña SAMPLES del editor**
1. Abrí el Editor en Chrome (computadora o Android), conectá el FM-1 por USB y aceptá MIDI.
2. **SAMPLES** muestra los 16 slots: nombre, largo, formato, y si cada uno es de fábrica, está en RAM o guardado.
3. Tocá un slot y elegí o soltá un archivo: WAV, AIFF, MP3 o lo que abra el navegador.
4. Elegí la frecuencia (44,1 / 22,05 / 11,025 kHz) y el formato (8 bits o 4 bits). El editor lo pasa a mono, recorta el
   silencio del comienzo, lo normaliza y muestra la onda; ▶ lo toca como lo va a tocar el FM-1.
5. **Enviar al slot**: el slot lo toca enseguida (el FM-1 dice **SAMPLE IN**). **Guardar en el aparato**: a la flash,
   queda al apagar (el secuenciador para un momento).

Un sonido más largo de lo que entra se corta con un fade, y el editor te avisa. Para llenar varios slots: subí,
guardá, subí más, guardá. La transferencia va a unos pocos KB por segundo.

**JIANT Studio › Samples** (beta16 en adelante): los dos kits del aparato (o del emulador de EAR), slot por slot. Tocá
una onda para escucharla; bajala como WAV; soltá un archivo de audio en un slot (o tocá Reemplazar) para poner el tuyo;
cortá un loop en un kit con CHOP; volvé a fábrica. Lo que subís queda en RAM, en amarillo, hasta **Guardar en la
flash**.

## 11. Secuenciador, GEN y canciones

- **SEQ**: STEP (hasta 64 pasos; PRESETS mueve el cursor), EUCLID, FUGUE, AUTO y GEN, como en
  [4](#4-las-secciones-y-sus-páginas). SEQ apretado es SEQ EDIT, como en JIANT FM.
- **GEN, el dado** (la quinta pestaña de SEQ): una tirada escribe dos compases (32 pasos) en cada pista viva: la
  batería con la plantilla del estilo, y en las pistas melódicas un **bajo** (sobre el bombo), **acordes** (tríadas;
  la pista pasa a POLY) y una **melodía** sobre el acorde, en la tonalidad de cada pista (ROOT, SCALE).
  - **KNOB 1 STYLE**: BOOM, HOUSE, TECHNO, BREAK, DUB, AFRO. **KNOB 2 DENS**: cuánto suena. **KNOB 3 SWING** (queda en
    el SWING de cada pista). **KNOB 4 SEED**.
  - Girar una perilla vuelve a tirar con el valor nuevo; la misma semilla da la misma tirada.
  - **OCT+**: otra tirada (**OCT+ ROLL**). **OCT−**: vuelve a lo que había antes de empezar a tirar (**OCT− UNDO**).
  - No tira mientras suena una canción.
- **Proyectos y canciones**: **8 proyectos** (SAVE › PROJECTS), cada uno una canción: los sonidos, los 64 pasos de
  cada pista, la automatización y hasta 16 filas. Las **partes A–D** son las cuatro páginas de 16 pasos del editor de
  pasos (ALL: el patrón entero).
  - **ARRANGE** (HOME › SONG): una fila tiene su PART, sus BARS y su SCENE. **ARRANGE 2**, para la pista elegida en una
    fila: otra PART, una **VAR** (MUTE, THIN, FILL, HALF, REV, SHIFT, OCT+, OCT−, VAR 1–4) y un **SLOT** (otro sample o
    kit para esa fila).
  - **En vivo** (capa SAVE): F3–B3 tocan las partes A–D en el compás siguiente.
- **SCENE, CHORD, PROG, ARP** y los **punch-in de la capa FX** son los de JIANT FM.

## 12. Efectos, modulación y la mezcla

| Grupo de FX | Páginas y perillas |
| --- | --- |
| **SENDS** | SENDS: DIST, DELAY, SPACE, CHORUS (los de la pista elegida). CHORUS: RATE, DEPTH, STEREO, MIX. |
| **DIST** | DIST, TYPE, TONE, NOISE. |
| **DELAY** | TIME, FEEDBK, TONE, MIX — WIDE, PITCH, SCATTER, MOD — TYPE, PING, DRIVE, RIGHT. |
| **SPACE** | TYPE, SIZE, DAMP, PRE — DIFF, RATE, FILT, WIDE — los gates: SPACE, DELAY. |
| **MST** | CLIP, PUNCH, DUCK, RELEASE — EQ: LOW, LO MID, HI MID, HIGH — TAPE, WOW. |

- **Una sola reverb, SPACE** (la ROOM de JIANT FM, con otro nombre); los proyectos que usaban SPRING, SHIMMER, RESO o
  CLOUD suenan con SPACE.
- La línea de delay es la mitad de la de JIANT FM (16.384 muestras: hasta unos 0,37 s a frecuencia completa), para
  dejar lugar a la grabación.
- **LFO, MOD, MOD SEQ, ENV, LIFE y MACROS** andan como en JIANT FM. Las rutas a CUT (la matriz, LIFE, la capa FX) van
  al FILTER de la pista en los cuatro motores.
- **GLO › SYSTEM › GLOBAL ENVELOPE**: ATTACK, DECAY, SUSTAIN y RELEASE escalan la envolvente de todas las pistas a la
  vez (OFF en el medio las deja como están).
- **USB, MIDI y MIDI Bluetooth**: como en JIANT FM (audio USB de entrada y salida, MIDI TRS, MIDI BLE).

## 13. Capacidades

| Qué | Cuánto |
| --- | --- |
| Slots | 16 (y 3 bancos de fábrica) |
| Grabación en RAM, de una vez | unos 50 KB: 1,2 s a 44 kHz 8 bits, 2,3 s a 22 kHz, 4,6 s a 11 kHz; el doble en 4 bits |
| Banco guardado (flash) | 188 KB: unos 8,7 s a 22 kHz 8 bits o 14 s en 4 bits, repartidos entre los slots |
| Toma más larga | 8 compases (si entra en la RAM) |
| Fuentes de REC | la entrada USB, la salida del FM-1 (resample), las dos, una pista, o la propia pista (THIS) |
| Pistas / pasos | 6 pistas, hasta 64 pasos |
| GRAIN | 4 voces de 6 granos, desde un slot o en vivo: LIVE (la entrada) o MST (la mezcla), el último medio segundo |
| Proyectos | 8, cada uno una canción con hasta 16 filas |
| Subida desde el editor | unos pocos KB por segundo: un sonido de 1 s tarda segundos |

## 14. Las betas

Lo que trajo cada beta, de la más nueva a la más vieja (los cambios del firmware; la web y Studio cambiaron al lado).

- **beta20**: un dibujo para cada página de FX y para las páginas de los motores.
- **beta19**: HOME como motion graphics, más contraste en las salas claras, el LFO en color.
- **beta18**: animaciones en la pantalla (confeti y glitch). El archivo de firmware del instalador es el de la beta18.
- **beta17**: **GRAIN sobre la mezcla** (SLOT MST, FEEDBACK, SHIMMER; presets ECHOES, HALO), **REC de una pista**
  (SRC T1–T6, THIS), **SHAPE en SAMPLER** (XFADE, STRETCH, SHIFT, CONTRAST; presets SLOWPAD, OCTKEYS).
- **beta16**: el gestor de **Samples** de JIANT Studio (escuchar, WAV, reemplazar, CHOP, fábrica, guardar).
- **beta15**: **CHOP**; en REC, DO elige y **OCT+** lo hace.
- **beta12–beta14**: el aspecto de sobreimpresión (tintas que se multiplican, grano suave) en HOME, FX, MIX, ENV,
  SAMPLER, LFO, STEP, PROG, PART SLOTS, GEN, GRAIN, EUCLID, FUGUE, MOD SEQ y el tempo.
- **Antes**: los cuatro motores y REC, los slots de 8 / 4 bits y el banco en flash, la canción liviana (8 canciones,
  partes, ARRANGE 2), SHAPE / TEXTURE / T.SRC / SPEC en DRUM-S, el OSC de GRAIN y el XFADE de SAMPLER, los bancos VIVO,
  DURO y GOLPE, GEN, la pestaña SAMPLES del editor, una sola reverb (SPACE), el arranque con la cóclea.

## 15. Límites y problemas

- **Una beta**: grabar por USB, subir WAV y guardar en la flash todavía necesitan pruebas en FM-1 reales.
- **El emulador no tiene entrada de audio**: ahí REC graba MAIN (y pistas sueltas), no IN.
- **El ADPCM de 4 bits es lo-fi**: los sonidos ruidosos y brillantes (hats, redoblantes, voces) quedan más limpios en
  8 bits.
- **GOLPE** se eligió por análisis; si un sonido no te convence, se puede cambiar.
- **REC o CHOP durante una subida** frenan la subida en vez de escribir en el lugar equivocado.
- **Instalar**: Chrome en una computadora o en Android, un cable de datos directo; el iPhone no puede instalar (no tiene
  Web MIDI). Hacé copia de tus proyectos antes.
- **Volver a JIANT FM**: instalá JIANT FM con su propio instalador. EAR guarda sus samples en una zona de la flash que
  JIANT FM usa para otras cosas, así que no cuentes con que sobrevivan al cambio.

GPL-3.0 · Juan Jiant · basado en Felucca (Leo Kuroshita, Hügelton Instruments).
