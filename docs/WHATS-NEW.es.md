# JIANT FM — Novedades

> Los cambios de cada versión, del más nuevo al más viejo. El manual: [MANUAL.es.md](MANUAL.es.md).

### Lo nuevo en la beta V10.9.73 (desde V10.9.26)

La beta V10.9.73 (la beta del instalador y el emulador del sitio) trae todo lo de las betas V10.9.28 a V10.9.73.

- **SAMPLER** (V10.9.73), un motor que sumás desde Studio › MOTORES: graba y toca 8 lugares de samples. EDIT 1: SLOT,
  START, LENGTH, MODE (ONE, GATE, LOOP, PING, REV, SLICE). EDIT 2: TUNE, SRC (IN: la entrada de audio USB; MAIN: lo que
  suena el FM-1; IN+MAIN), BARS (un tiempo a 4 compases) y DO. OCT+ hace el DO: REC graba en el SLOT (sonando, desde el
  compás siguiente), SAVE guarda los samples (con la música parada), RESET vacía el lugar; OCT- corta una toma. Con
  SAMPLER el firmware tiene 4 canciones (la 5 y la 6 guardan los samples) y el delay llega a la mitad.

- **DRUM-R y ELÉCTRICA** (V10.9.68), dos motores nuevos que sumás desde JIANT Studio › SONIDOS › MOTORES › "Motores
  nuevos para sumar" (el firmware de siempre no los trae: no hay lugar). **DRUM-R**: ocho voces REAL en DRUM-X › SOUND 3
  › WAVE (R KICK, R SNARE, R CLAP, R HATCL, R HATOP, R TOM, R RIM, R OBJECT), golpes rearmados de una batería grabada
  (resonancias, ataque, textura); la fuerza cambia el timbre; con los knobs en 64 suenan como lo grabado; DECAY elige la
  forma del hi-hat, COLOR el centro o el borde del snare y el material de R OBJECT, PITCH cuál tom. **ELÉCTRICA**: en
  STRING, EXCITE **EBASS** y **EGTR**: cuerda de acero, pastilla, ampli y caja; BODY pasa a DRIVE, TONE y STRUM (el
  rasgueo de los acordes); cinco presets.
- **Firmware sin GEN** (V10.9.72): en Studio › MOTORES, "Otras partes de JIANT" › GEN lo saca del firmware y libera
  ~27 KB. Se van las páginas GEN de HOME y TRACK GEN; el resto queda igual.
- **Dónde están los motores nuevos** (V10.9.71): DRUM-R es el último preset de DRUM-X (y sus voces REAL están en
  SOUND 3 › WAVE); ELÉCTRICA son los presets E.BASS a E.GTR LEAD de STRING. Solo si los sumaste en Studio › MOTORES.
- **Notas largas y EDIT + PRESETS** (V10.9.70): en STEP, KNOB 3 (TIME) alarga una nota hasta el largo del patrón
  (LEN, hasta 64 pasos; antes 16). EDIT mantenido + PRESETS salta de motor en motor y la tarjeta de EDIT queda abierta.
- **ELÉCTRICA tocable** (V10.9.69): en una pista ELÉCTRICA, **OCT-** mantenido es un **palm mute** (las cuerdas se
  apagan y oscurecen al instante; al soltar suenan abiertas otra vez), con una nota sonando o no; ahí no hay vibrato ni
  octava abajo (la octava: EDIT › LEVEL › OCTAVE). **OCT+** sobre una nota es el bend de MENU › AUDIO › OCT BEND, más
  rápido que en los otros motores. Los dos se graban como automatización.
- **PANIC** (V10.9.67): PLAY mantenido corta también las colas del reverb, el delay y el chorus.

- **Elegí tus motores** (V10.9.66): JIANT Studio › SONIDOS › MOTORES muestra la memoria (flash) del FM-1 como una barra
  y lo que ocupa cada motor. Sacá los motores que no usás y su lugar queda libre; Studio arma ese firmware en la nube (unos
  minutos) y lo instala, o lo descargás. Se puede sacar cualquier motor menos FM6, por ahora. Los sonidos de un motor que
  sacaste suenan con el primer motor que queda (ANALOG, si está); sin DRUM-X no hay kits y GEN arma las baterías con otro
  motor. Con todos los motores el firmware es igual al de V10.9.65.
- **MUTANT con definición, SUB y una segunda onda** (V10.9.65):
  - **Definición**: el habla por encima del cuerpo (un shelf de presencia), los agudos pueden subir hasta +12 dB, vocales
    más marcadas, menos BODY y menos graves en la voz para que el bajo de abajo quede limpio.
  - **SUB** en la KNOB 4 de SOUND (antes ATTACK; se van sus consonantes T K CH y los arranques W Y): un EQ que sube toda la
    zona grave de la voz misma, redondeada como un ampli, en lugar de una capa de seno aparte. 0 es más o menos el peso
    del sub de antes, −64 nada, +63 lo máximo.
  - **EDIT › MORE** (página nueva): **B** una segunda onda (OFF; WUB SAW GROWL SQR FM3:1 DROP; o diez fórmulas de FLOAT de
    MATH: WALK PLUCK FOLD ODD BYTE FM5:2 SWAY SUBFM DRIVE XOR, que avanzan en las semicorcheas de la canción), **MODE**
    cómo se cruza con WAVE (MIX, 5TH, OCT, SUB una octava abajo, RING, FM y FM2:1 (B en la fase de WAVE), SYNC (B
    reiniciada por WAVE, AMT su razón 1–8: el barrido de sync), XOR) y **AMT** (su proporción, el índice de FM o la razón de
    sync; el yoy lo sube como sube MORPH). Un preset de MUTANT carga con B en OFF.
- **Cambiar de proyecto en marcha** (V10.9.64): LOAD de SAVE › PROJECTS entra en el compás siguiente, con las colas
  sonando; ver [Cambiar de proyecto](MANUAL.es.md#cambiar-de-proyecto).
- **Solo a mano** (V10.9.63): **MENU › SYSTEM › GENERATIVE OFF** esconde todos los generadores automáticos (GENERATOR,
  EUCLID, TRACK GEN, las acciones al azar de SEQ EDIT, los dados), y se guarda al apagar; ver [13](MANUAL.es.md#13-sistema-tracks-load-y-el-menu).
- **MUTANT más liviano para la CPU** (V10.9.62): MUTANT vuelve a costar lo de V10.9.58 (cerca de un 15 % menos que V10.9.61) y suena
  igual; menos crujidos con varias pistas MUTANT.
- **MUTANT, ANIMAL y WHEEL más profundos** (V10.9.61): VOWEL de MUTANT suma **LP** (el wobble clásico, un pasabajos
  resonante que el gesto abre) y **NOTCH** (un corte de banda que barre: hueco, neuro), presets LP WOB y NEURO. SIZE de
  ANIMAL se mueve por los grados de la escala de la pista (un grado cada 2 pasos; en CHR solo octavas y quintas), nunca
  fuera de tono; su RATE va a tempo debajo de 0 (4BAR .. 1/32, como el LFO): presets TRILL 16TH y CHIRP 8TH. El ADD de
  WHEEL (BARS pasando FULL) tiene diez espectros (HARM ODD WIDE BELL BAR DRUM PRIME FIFTH SUB PLATE) y en ellos SUB BODY
  TOP pasan a **TILT** (oscuro .. brillante), **ODD** (- hueco, + el brillo de octavas) y **STRCH** (los parciales
  separados: campanas, metal); presets ADD SWEEP, ADD BELLS.
- **MUTANT más limpio y con más cuerpo** (V10.9.59–V10.9.60): SAW y SQR sin aliasing (ya no hay ruido metálico al subir
  por el teclado); una capa BODY (los medios graves saturados debajo de la voz) y los medios más arriba en la cadena de
  cuerpo; la suciedad lo-fi de DRIVE desde 64, creciendo hasta 127, y el bitcrush desde 110 (antes desde 8 y 64); la cadena
  sube los agudos +6 dB como mucho (antes +18): mucha menos chicharra. CRUSH conserva su crush; para el carácter de antes,
  DRIVE más alto.
- **Las teclas de DRONE CLAY avisan** (V10.9.58): con DRONE CLAY prendido y sus teclas (RUN SONG o FREE), la primera
  tecla de punch-in (D4–F5, G#4) que toca una pista después de prender dice CLAY KEYS ON · OFF: SEQ>CLAY NOKEY (esas
  teclas son los punch-ins de la pista, no notas).
- **REC dice dónde quedaron BORRAR y DESHACER** (V10.9.57): con REC apretado ahora se lee SONG: F3-B3 ADD · C4 UNDO ·
  D4 CLEAR (las teclas de la canción) y TRACK: SEQ+F3 CLEAR · GLO+G4 UNDO (las de la pista, que desde la V10.9.47 ya no
  están en REC).
- **Las pantallas de los FM-1 nuevos, con los colores bien** (V10.9.56): la pantalla ahora se configura con los
  registros del propio M-VAVE, en su orden (como los midió Jake Handy; Dinghy 0.6.1). Los equipos con el logo FM-1 /
  M-VAVE debajo de la pantalla ya no se ven lavados ni sin rojos, y los primeros FM-1 se ven igual. **MENU › DISPLAY ›
  PANEL**: AUTO y A la usan en todos los equipos; B es la secuencia corta de antes.
- **COMB en WAVE** (V10.9.56): el FILTER TYPE de WAVE ahora llega a COMB y COMB− (se quedaba en BP): el peine corre en
  una línea propia, así las tablas no se tocan (en WAVE afina hasta unos 86 Hz).
- **COMB y BP mantienen el volumen al subir RES** (V10.9.56): el COMB suena tan fuerte como el filtro abierto en
  cualquier RES (antes +6 dB en RES 0 y bajaba con RES en sonidos cuyos parciales no caen en el peine: acordes, ruido,
  desafinados); el BP (el del track y el propio de ANALOG) ya no pierde ~19 dB arriba de RES.
- **ARRANGE: PRESETS recorre la canción, y la canción entera abajo** (V10.9.55): en ARRANGE el knob **PRESETS** mueve
  el cursor como el jog de un secuenciador: un compás por paso, girado rápido una sección por vez. Con la canción
  sonando, cada paso elige la sección siguiente o la anterior, que entra en el próximo compás. Debajo de los carriles
  el **timeline** muestra la canción entera en miniatura (cada sección con el color y la letra de su parte, tan ancha
  como sus compases, la elegida enmarcada, los ocho compases en pantalla marcados abajo) con el cursor de
  reproducción como una línea; sonando, el pie muestra **BAR n/N** y el **tiempo que falta** (−m:ss).
- **Los kicks REF, con pegada y low end** (V10.9.54): KICK 1 y KICK 2 vuelven a su volumen (+2 dB) y suman un
  **sub**: un seno en la nota donde se asientan, debajo del barrido, para que el grave se escuche también en un
  parlante chico (KICK 1 ~+15 dB debajo de 60 Hz). En un kick **NOISE** ahora es su click (0 nada, 64 como antes,
  127 ~4×) y **COLOR** pasado 64 satura el doble, para un kick más gordo.
- **Presets de batería secos, reverb en snares y percusión** (V10.9.54): el REVERB del track de cada preset de DRUM
  es 0; en cada kit solo SNARE y CLAP (cantidad 15) y TOM, RIM y BELL (11) mandan al reverb, en SOUND 4 › SEND. El
  **SIZE** del reverb de un proyecto nuevo es 40 (antes 90); un proyecto guardado conserva el suyo.
- **La lista de WAVE de DRUM-X ordenada** (V10.9.53): SOUND 3 › WAVE ahora es **SINE, FM, METAL, BELL**, después
  las voces REF de BYTE **KICK 1, KICK 2, SNARE 1, SNARE 2, TOM**, y después **diez familias** de las fórmulas MATH,
  de oscura a brillante: **DEEP, WOOD, WARP, PIPE, GRIT, CHOP, GLASS, ZAP, BUZZ, HISS** (las 48 se midieron y se
  agruparon por qué tan brillantes, ruidosas y en movimiento suenan; cada familia se queda con la más típica). Un
  sonido de antes con una de las 48 suena como la de su familia. RATIO y MOD AMT como antes.
- **DRUM-X, un solo juego de knobs** (V10.9.52): las voces REF (KICK 1, KICK 2, SNARE 1, SNARE 2, TOM) ahora
  responden a los knobs igual que todas las voces de DRUM-X. **PITCH** está en los mismos Hz que el SINE (PITCH 16
  son ~65 Hz en los dos) y baja tanto como sube; **PMOD 0** es sin barrido; **DECAY** va de ~8 ms a 2 s como las
  clásicas (64 ≈ 200 ms, con release largo); **NOISE 0** es sin ruido; COLOR es su drive. Cambiar la WAVE de un pad
  entre una voz clásica y una REF deja los knobs donde están. Su volumen es el de las clásicas (kicks y tom ×0,8, los
  snares a la mitad). Los proyectos y kits de antes se pasan a las escalas nuevas, así que suenan como sonaban.
- **Voces REF solo en el kit DRUM-X** (V10.9.52, como lo hace JIANT BYTE): los otros kits de fábrica (909 CLUB, 808
  BOOM, …) y el generador vuelven a sus voces de siempre; una voz REF sigue a una WAVE de distancia en cualquier pad.
  Las mezclas de GEN vuelven a ser coherentes (sin kick y snare reventados, el resto se escucha) y gastan menos CPU.
- **WAVE, diez tablas curadas** (V10.9.52): **SINE**, **SAWSQ** (saw → cuadrada), **PWM** (50 % → 6 %), **BRITE**
  (un saw con el filtro abriéndose), **ORGAN** (ocho registros de drawbars), **FM** (el índice de 0 a 5), **VOCAL**
  (U O A E I), **FOLD** (wavefolder), **SYNC** (hard sync de 1× a 5×), **RESO** (un pico resonante que barre). Cada
  una es una idea que POS recorre, con banda limitada y el mismo volumen. Las dieciséis fórmulas de BYTE ya no están:
  un proyecto de antes pasa a la tabla más parecida; tus U1–U6 quedan (ahora justo después de RESO). NOISE RISE ahora
  es RESO RISE.
- **CPU** (V10.9.52): el drive de las voces clásicas de DRUM-X es una ganancia simple (su soft clip era ~2,6 % de la
  CPU), y el modelo de CPU del generador ahora conoce el costo por voz de cada motor (los pads WEST los más caros):
  cada pieza que hace queda dentro del CPU TEST.
- **ANALOG ACID, arreglado** (V10.9.51): el filtro ahora es el de la 303. Quedaba abierto toda la nota (el acento de la
  voz y el seguimiento de teclado contados dos veces) y silbaba con el corte alto; ahora su lazo se resuelve en la
  muestra, la envolvente lo barre en octavas (**ENV MOD**, **DECAY**), el acento tiene su decay corto (~200 ms) y los
  acentos seguidos suben cada vez más (el squelch). RES arriba sigue al borde.
- **GEN ACID HOUSE** (V10.9.51): un género nuevo, el beat de house con 909 bajo la línea de 303 (acentos, slides,
  octavas) en ANALOG ACID; todos los bajos acid del generador (también los de BREAKBEAT) suenan en ACID. 30 géneros.
- **MUTANT** (V10.9.50, del MUTANT V10 de JIANT BYTE): **WAVE** con seis ondas, **FM 3:1** (un growl de campana) y
  **DROP** (FM una octava abajo) después de SQR (un proyecto de antes conserva su onda); **PATTERN** **WOW** (abierto →
  cerrado), **YOYO** (dos yoys por paso), **STUTTER** (cuatro, cada uno cortado), **RISE** (cerrado → abierto);
  **VOWEL** **YER WAE IHA UHI** (14 en total); presets WOW, YOYO, STUTTER, DROP, BELL, RISE.
- **Los snares REF de DRUM-X** (V10.9.49): más fuertes y clippeados, la bordona (el ruido) bien arriba al lado del
  cuerpo: unos 7 dB más fuertes, la cola unos 10 dB.
- **ANALOG ACID** (V10.9.48): **WAVE 7 es ACID**, una voz de bajo estilo TB-303, en lugar de SAW3 y PLS3. Una
  sierra (**SQUARE**, en FOCUS en el lugar de MIX, la lleva hacia la cuadrada), un filtro de cuatro polos con la
  resonancia fina del 303 (CUT y RES de FILTER; RES arriba queda al borde de la autooscilación), los graves cortados
  después y su propia envolvente sobre el corte: **EDIT 1 es WAVE · INT · ENV MOD · DECAY**. Una nota fuerte
  (velocidad 100 o más) es el **ACCENT**: barrido más alto y más volumen. PLAY › GLIDE es su slide, DRIVE va después.
  Presets **ACID** y **303 SQUARE**. Un proyecto con SAW3 o PLS3 los toca como SAW; REESE, HOOVER y FAT BASS ahora
  son SAW.
- **DRUM-X** (V10.9.48): las voces que no son REF (claps, hats, rim, cowbell…) unos 4 dB más fuertes con un drive
  suave, al lado de los kicks, snares y toms REF (sin cambios). La pista de batería de GEN 5 más abajo para que sus
  mezclas queden como estaban.
- **Arreglo** (V10.9.48): GLO › PADS en una pista de batería ya no escribe ni borra pasos de la grilla (sus teclas
  son solo los pads).
- **La canción en tres gestos** (V10.9.47), todos con un botón mantenido y las teclas blancas F3–B3 (partes A–D):
  - **SAVE + F3–B3** **captura** la música tal como está en la parte A–D (**SAVED A**). Seguí editando o borrando: la
    parte queda como la capturaste hasta que vuelvas a capturar. GLO + G4 deshace una captura.
  - **PLAY + F3–B3** **toca** la parte A–D en el compás siguiente; parado, PLAY arranca y la parte suena desde el
    principio. Mientras PLAY está apretado las teclas no suenan, y PLAY solo, sonando, para al soltarlo.
  - **REC + F3–B3** **escribe la canción**: cada toque suma una vuelta de esa parte (los compases de su patrón más
    largo) al final (A A B A: dos vueltas de A, una de B, una de A). **C4** saca la última vuelta, **D4** vacía la
    canción. Mientras mantenés REC la canción ocupa el medio de la pantalla, un chip por fila (**A2**: parte A, 2 compases).
  - **SAVE + REC**: **ALL SAVED**, todas las partes y la canción a la flash en el momento (parado). **SAVE + KNOB 3**
    (o D5): PLAY toca la **PART** (lo que estás haciendo, guardado o no) o la **SONG**.
  - **ARRANGE** sigue siendo el lugar de la edición fina: qué pistas suenan, variaciones, fills y puentes, escenas.
  - Ya no están: la cadena rápida, SAVE + C4–F4 con su pregunta OVERWRITE?, el RECALL de SAVE + OCT−, SONG REC
    (SAVE + E5 y el REC de ARRANGE) ni las teclas CLEAR / UNDO / Q de REC (borrar es SEQ + F3 o SAVE › TOOLS, UNDO
    GLO + G4, la cuantización SEQ › TRACK **REC GRID** o REC + KNOB 2).
- **CLICK y COUNT-IN** siguen en MENU › AUDIO (REC y 1 BAR por defecto); REC + KNOB 1 también cambia el CLICK.
  **COUNT-IN FREE** (V10.9.29): PLAY con una pista armada graba una toma libre, PLAY otra vez cierra el loop y su
  largo fija el tempo. Un proyecto abre en **LOOP**: PLAY repite la parte.
- **MUTANT** (V10.9.31 – V10.9.45), motor 13 en el lugar de ADDITIVE: un generador de bajos de dubstep. SOUND:
  **WAVE** (WUB, SAW, GROWL, SQR; V10.9.50: FM 3:1, DROP), **MORPH**, **DRIVE**, **SUB** (V10.9.65, antes ATTACK: un EQ de toda la zona grave);
  YOY: **PATTERN** (qué pasos hablan), **SPEED** (un yoy por paso desde el comienzo de la nota), **AMOUNT**, **VOWEL**
  (tres formantes: EE EH AH OH OO, W, Y). Una **CHAIN** interna (tres bandas niveladas como OTT apilados, después un
  clipper) le da cuerpo. Presets YOY, WUB, GROWL, RIDDIM, METAL, CRUSH, TALKER, YOI, WAH, SQUELCH, OI BOI (V10.9.50: WOW, YOYO, STUTTER, DROP, BELL, RISE). Un sonido
  ADDITIVE de antes suena como el primero de ANALOG.
- **WHEEL**: después de los 16 registros, BARS 16–19 son espectros aditivos (HARM, ODD, WIDE, BELL).
- **DRUM-X** (V10.9.30 – V10.9.46): las voces **REF** (KICK 1, KICK 2, SNARE 1, SNARE 2, TOM; SOUND 3 › WAVE después
  de F48) (V10.9.52: en el kit DRUM-X; en cualquier pad con su WAVE), con un frente y un click / crack para la pegada y snares con un tono
  medio-grave bajo el barrido; el **CLAP** como lo hace la 808 (aplausos sobre una reverb, banda cerca de 1 kHz, cola
  más larga); **KIT 2**: **ROLL** (0–8 aplausos más) y **OTT** (la profundidad del OTT de la pista); **GLUE** con mucho
  más power y clipping. BODY ya no está.
- **Reverbs**: **ROOM** y **GRAIN** (V10.9.32; CLOUD con otro nombre, MOD 0 una nube … 127 un shimmer). SPRING,
  SHIMMER y RESO ya no están: el SHIMMER de un proyecto viejo pasa a GRAIN pasado el medio, SPRING y RESO a ROOM.

### Lo nuevo en V10.9.26 (desde V10.9.25)

V10.9.62 es la versión pública actual del instalador y el emulador (la primera de la lista del instalador; las anteriores debajo). Este manual la refleja.

### Lo nuevo en V10.9.25 (desde V10.9.20)

La V10.9.25 pública; la dan el instalador y el emulador.

- **La página visual, fluida**: cada cuadro manda solo lo que cambió de la pantalla (las animaciones estaban limitadas a unos 13 cuadros por segundo); los números grandes se dibujan mucho más rápido; no queda nada detrás de los cuatro parámetros; el nombre del preset y el del acorde van abajo de todo; con menos de cuatro parámetros, cada uno queda sobre su perilla.
- **Animaciones fluidas con carga**: el modo SLOW arranca en 70 % de CPU (antes 60 %) y en SLOW los dibujos van a 20 cuadros por segundo (antes 10).
- **ARRANGE es una grilla de partes** (compás × pista): KNOB 1 el compás, KNOB 2 el carril (SONG, T1–T6, SCENE); en una pista, KNOB 3 la parte (pasando la D, calla) y KNOB 4 la variación; F3–B3 pintan y avanzan; OCT+ copia el compás anterior y OCT− vuelve a la parte del tramo. Los tramos se parten y se unen solos (hasta 16).
- **REC en ARRANGE** (también SAVE + E5): tocás F3–B3 y cada parte queda grabada como un tramo, tan largo como sonó.
- **OCTAVE** en EDIT › LEVEL (KNOB 4): cualquier sonido por octavas, de −2 a +2.
- **Compatibilidad**: las páginas JAM y TAKE ya no están (una toma de JAM grabada antes no se reproduce); la escena de un tramo está en el carril SCENE de ARRANGE, KNOB 3.

### Lo nuevo en V10.9.20 (desde V10.9.07)

La V10.9.20 pública; la dan el instalador y el emulador.

- **La página visual**: en las páginas con dibujo (EDIT, ENV, LFO, SCL, GLO, FX…) los cuatro parámetros van arriba, bajo la barra, sin recuadros, cada valor con su color térmico. Al girar una perilla, su parámetro crece en su lugar con el número grande y los otros se achican, deslizándose a su lugar. Los dibujos (envolvente, filtro, reverb, X-MOD…) quedan debajo, enteros; los seres (HOME, DRONE CLAY, el EDIT 1 de un motor, el SOUND de un kit, la colonia de FM6, el MIXER) ocupan la pantalla. La batería es más grande y la oruga de MATH más chica y dentro de la pantalla.
- **EUCLID modifica tu secuencia** en vez de reemplazarla: ROTATE corre tus pasos tal cual, STEPS la corta o la repite, HITS saca golpes parejo o llena los huecos (en un kit, ALL: HITS% de cada carril). Volviendo cada valor, tu secuencia (o el patrón de fábrica) queda como estaba. MODES, VARY y ROLE trabajan sobre eso.
- **JAM REC** graba el cambio de parte de todas las pistas (F3..B3) en su compás.
- **DRONE CLAY rediseñado**: en reposo una esfera con cara, y cada modificador la estira por su propio eje con cada golpe. Con **KEYS ON**, las teclas de los punch-ins (D4 OCT- a F5 RANDOM y G#4 LOOP 3) actúan solo sobre la pista de CLAY mientras las mantenés.
- **El botón de cada sección**, tocado desde otra, abre en su primera página (EDIT 1, SEQ STEP, GLO MIXER…); HOME y SAVE siguen recordando la suya.
- **REC sin PLAY** graba pasos en todas las páginas de SEQ con piano roll, no solo en STEP. **COUNT-IN** de 1 compás activado por defecto.
- **GLO › MIDI OUT**: el canal de salida MIDI de cada pista (KNOB 1 la pista, KNOB 2 el canal 1–16; por defecto el suyo), guardado en el aparato, para USB y Bluetooth (por ejemplo, la batería al canal 10 de un sinte externo).
- **CPU TEST en JIANT Studio** por USB (Proyectos › CPU TEST): manda el tema del test, apretás PLAY, mide 30 s y devuelve tu música. SAVE › TOOLS › CPU TEST ya no está en el equipo.
- **El emulador** con el formato nuevo (la pantalla arriba y todos los controles abajo); los pasos encendidos se ven en las teclas.

### Lo nuevo en V10.9.07 (desde V10.9.03)

La V10.9.07 pública; la dan el instalador y el emulador.

- **Vuelven los casilleros** (como en V10.7.23), en lugar de las pelotitas: arriba, debajo de las pestañas, con el borde del color del valor, el nombre arriba a la izquierda, el valor con su unidad y la barrita. El panel y el pie vuelven a su lugar.
- **Números y nombres más grandes en los casilleros**: el valor en letra más grande y en negrita, el nombre más grande donde entra; si la unidad no entra al lado del número, pasa al nombre (RATE·HZ).
- **Identificador de acordes**: al tocar 3 o más notas en una pista melódica, la cabecera muestra la fundamental y el acorde con sus extensiones (44 formas: tríadas, sus, sextas, séptimas, 9, 11, 13 y alteradas; el bajo después de una barra si no es la fundamental). Las fuentes no tienen minúsculas: MIN menor, MAJ séptima mayor, - bemol, + sostenido.

### Lo nuevo en V10.9.03 (desde V10.9.02)

La V10.9.03 pública; la dan el instalador y el emulador.

- **Nombres de perillas más grandes**: el nombre debajo de cada bola usa una letra más grande (con su unidad donde entra, si no el nombre solo).
- **La oruga de MATH más grande.**

### Lo nuevo en V10.9.02 (desde V10.8.99)

La V10.9.02 pública reúne las betas V10.9.00 a V10.9.02; la dan el instalador y el emulador.

- **KITS de usuario**: un preset DRUM guardado en SAVE › USER guarda el kit DRUM-X entero; aparece como **U01–U32** después de los kits de fábrica.
- **ANIMAL › DOG** (MODE 5): ladra con la altura del teclado, GROWL, SIZE de perro chico a perro grande, HOWL un aullido (o un gemido bajo 0); presets de fábrica **DOG** y **HOWL**.
- **USB HOST: MIDI y audio a la vez** de un mismo dispositivo (otro FM-1): su MIDI toca y sincroniza, su audio entra en una pista INPUT. Todavía sin probar con dos FM-1 reales.
- **El nombre del sonido en pantalla** al cargarlo con PRESETS, en cualquier página.
- **Animaciones**: sin línea de piso ni flecha de FM (los bichitos flotan); el caracol, los bichitos de FM y el ser de ANALOG deambulan, respiran y descansan mientras suenan.

### Lo nuevo en V10.8.99 (desde V10.8.96)

La V10.8.99 pública junta las betas V10.8.97 a V10.8.99; la dan el instalador y el emulador.

- **V10.8.97**: las **perillas de opciones** (GENE, MENU, SCL, MOD, DRUM, FM6, LOFI…) tienen un color plano por estado:
  OFF oscuro, ON violeta, cada opción su color, con texto blanco o negro que siempre se lee.
- **V10.8.98**: un **ARP nuevo, euclídeo y armónico**: la página ARP es **MODE, HITS, STEPS, OCT** (1–4, UP, DN o CTR),
  la página MOD **RATE, GATE, DEST, AMT**, con OCT+ apretado **ROT, SRC, E2, SWING**; modos **HARM, INV, STACK2**; cada
  golpe puede mover TIMB, DEC, PAN, CUT, VEL, GATE, RATCH u OCT; **ARP tocado dos veces es LATCH**. Los temas viejos
  suenan igual. Ver [ARP](MANUAL.es.md#arp).
- **V10.8.99**: ocho modos más de ARP, **SPIRAL, SKIP, MIRROR, BOUNCE, STAIR, CHAOS, TRIAD, SHUFFL**; **SCL › SCENE ya no
  está**, vuelve rediseñada (SCL es KEY → CHORD → HARMONY; un proyecto guardado con SCENE carga y suena sin ella).

**Antes de actualizar** (compatibilidad): SCENE ya no está; las páginas del ARP cambiaron, pero un ARP guardado suena
como antes; volver a la V10.8.96 no necesita nada especial. El detalle versión por versión: [CHANGELOG](../CHANGELOG.es.md).

### Lo nuevo en V10.8.96 (desde V10.8.82)

La V10.8.96 pública junta las betas V10.8.83 a V10.8.96; la dan el instalador y el emulador. Cada cosa está explicada
en su capítulo, marcada **(V10.8.xx)**.

- **El nombre y la estética**: **JIANT FM · BIO Synthetic System**, con el arranque **Mitosis** (JIANT en mayúsculas
  sobre FM); una interfaz redonda: perillas como **pelotas térmicas** que cambian de color con el valor, faders como
  **tubos**, barras como **píldoras**, sin rectángulos; **puntitos de colores** en el fondo que se mueven como seres
  microscópicos; los seres de los motores pasean, **el gusano de MATH camina**, **DRONE CLAY** es una masa que cada
  golpe estira; **RADIO ONDA**.
- **GEN reescrito**: estrofa, estribillo y break con acordes propios y un lead con gancho; un **bajo ostinato** o un
  **pedal de tónica** bajo acordes que se mueven; armonía **menor y modal** coloreada con séptimas, novenas y sus4.
- **SEQ EDIT** mueve la secuencia en vivo al girar KNOB 4; **un UNDO por giro**.
- **Bluetooth** se anuncia como **JIANT FM-1** (volvé a emparejarlo si lo emparejaste como JIANT BIO).

Versión por versión:

- **V10.8.83–V10.8.84**: un motor nuevo, **WAVE**: las 16 ondas de JIANT BYTE como wavetables, A y B con POS, WARP, MIX,
  DETUNE y SUB, 26 presets; la V10.8.84 suma las tablas de usuario **U1–U6** desde el editor de wavetables de JIANT
  Studio. Ver [WAVE](MANUAL.es.md#wave-wavetables-v10883v10884).
- **V10.8.85–V10.8.86**: **GLO › PADS**: las teclas blancas 1–6 tocan cada pista como un pad (PLAY, MUTE, RESET;
  RESTART o RESUME; QUANT; LATCH), con la ayuda de las teclas negras en pantalla. Ver [PADS](MANUAL.es.md#pads-glo--pads-v10885).
- **V10.8.86**: **FX + KNOB 1** es el **DJ FILTER** del máster (CRUSH, THROW y DEPTH ya no están); **FX › REPEAT**
  arranca en el próximo tiempo, en fase; **SAVE LOOP** va a una sola parte (**LOOP A–D**, OCT+ KEEP / OCT− CLEAR); menos
  ruido de fondo; dibujos nuevos de ADD y WAVE.
- **V10.8.87–V10.8.88**: colas sin bitcrush: el conversor recibe 24 bits y la mezcla de las voces conserva sus bits.
- **V10.8.89**: **GLO › ENV**, la **GLOBAL ENVELOPE**: ATK, DEC, SUS y REL escalan la envolvente de todas las pistas a
  la vez. Ver [GLOBAL ENVELOPE](MANUAL.es.md#global-envelope-glo--env-v10889).
- **V10.8.90–V10.8.91**: **LIFE** extrema y evolutiva (pasando 80 cada perilla recorre todo su rango; quién mueve a
  quién cambia cada 4 compases) y un **LIFE FX** dinámico (tiros a la reverb y al delay, colas cortadas al final del
  compás, patrones de envíos).
- **V10.8.92**: **SEQ EDIT** mueve la secuencia al girar KNOB 4 (SHIFT, TRANSP, OCTAVE, NUDGE, ROTATE, STRETCH); el
  arranque Mitosis; los seres pasean; RADIO ONDA.
- **V10.8.93–V10.8.95**: la estética redonda (perillas como pelotas térmicas, faders como tubos, barras como píldoras, sin
  rectángulos); **GEN reescrito** (estrofa, estribillo y break con acordes propios, un lead con gancho); el nombre:
  JIANT BIO en las V10.8.92–V10.8.94, otra vez **JIANT FM · BIO Synthetic System** desde la V10.8.95; DRONE CLAY
  dibujado como una masa.
- **V10.8.96**: puntitos de colores en el fondo que se mueven como seres microscópicos; **GEN**: un bajo ostinato o un
  pedal de tónica bajo acordes que se mueven, armonías menores y modales con séptimas, novenas y sus4.

**Antes de actualizar** (compatibilidad): las perillas viejas de FX, CRUSH, THROW y DEPTH, ya no están; SAVE LOOP ya no
borra B–D salvo que elijas OCT− CLEAR; LIFE por encima de 60 y LIFE FX por encima de 0 suenan distinto; GEN da otro tema
con una semilla vieja (los proyectos guardados no cambian); los renders cambian en los bits más bajos; el nombre
Bluetooth fue JIANT BIO en las V10.8.92–V10.8.94 (volvé a emparejar). El detalle por versión: [CHANGELOG](../CHANGELOG.es.md).

### Lo nuevo en V10.8.72 (desde V10.8.48)

Las versiones V10.8.49 a V10.8.72 en una lista. Donde un capítulo de abajo todavía describe la pantalla anterior, vale esta lista.

- **V10.8.82**: una **segunda parte de código** en la flash (como JIANT BYTE) tiene los comandos del editor web y los
  generadores de GEN: quedan unos 32 KB libres en la app para lo que viene; el sonido es el de la V10.8.81, bit por
  bit. El instalador web la escribe junto con la app; si falta, la pantalla dice **FLASH PART MISSING** (ver
  [El firmware](MANUAL.es.md#el-firmware)). Volver a la V10.8.81 no necesita nada especial.
- **V10.8.81**: un **REVERB › ROOM** nuevo, más grande, difuso y siempre estéreo (SIZE también agranda la sala); en
  ROOM, la perilla **MOD** de REVERB 2 es **DIFF** (la difusión de la cola) y **WIDE** abre más; SHIMMER y CLOUD lo
  usan. Los proyectos con ROOM, SHIMMER o CLOUD suenan distinto; ROOM usa cerca de un 1,4 % más de CPU que el ROOM
  simple de antes. Ver [Reverb](MANUAL.es.md#reverb-cinco-modelos). Con ella (V10.8.80): **FX › EQ** vuelve a dibujar sus cuatro
  bandas como barras, y los proyectos con DRONE CLAY guardados en la V10.8.21–V10.8.26 abren con CLAY apagado.
- **V10.8.79**: **las teclas de DRONE CLAY**: con CLAY prendido (RUN SONG o FREE) una tecla toca su nota (REC la graba)
  y golpea el MOD elegido en las páginas de CLAY; grabando, el golpe va a la **línea** de ese MOD, que suena en lugar
  de su EUCLID. La página muestra la tarjeta de la última tecla. Ya no están los bancos de gestos en OCT− / OCT+ ni las
  teclas de grado: OCT vuelve a ser la octava. Ver [DRONE CLAY](MANUAL.es.md#drone-clay-seq--clay-v10821).
- **V10.8.78**: **MATH › MORE**: **TIME** (V10.8.77: LOCK, el nuevo default, deja el ritmo de la fórmula igual en todas
  las teclas; KEY como antes; TEMPO sigue el BPM) y, en BYTE, **ALGO B** y **MORPH** entre dos fórmulas. Un **RAMP** de
  paso sin lock ahora es la fuente **RAMP** de la MOD matrix. Arreglo: un RAMP en un paso vacío de DRUM se conserva al
  trabar un parámetro ahí. Las piezas nuevas de GEN con MATH cargan TIME LOCK (los proyectos de antes abren con KEY y
  suenan igual).
- **V10.8.76**: en una página SEQ con LEN mayor que 16, la pantalla dice **PRESETS: STEPS 1-16 OF 64** (las primeras
  tres veces después de prender): PRESETS mueve el cursor de pasos, la forma de llegar a los pasos 17–64.
- **V10.8.75**: **MATH › ALGO USER**: cada pista MATH puede tocar una fórmula propia, escrita o generada en la pestaña
  **MATH** del editor (el formato de fórmulas de JIANT BYTE), escuchada ahí y mandada a la pista. Hasta 64 bytes, se
  calcula a lo sumo 11.025 veces por segundo, hasta 4 voces USER a la vez; se guarda con el proyecto. MATH en
  **B33–B48 / F33–F48** ahora se guarda (daba **SAVE FORMAT ERROR 4**), y el sonido ya no hace click al cortarse en la
  pantalla de crash, al entrar en modo de actualización ni en el reinicio después de una actualización. La CPU, como en
  la V10.8.74 salvo que suene USER; ver [MATH › ALGO USER](MANUAL.es.md#math--algo-user-una-fórmula-propia-v10875).
- **V10.8.74**: **FX › GATE**, la tercera página de REVERB (después de REVERB 2): **KNOB 1 REV** el gate de la reverb,
  **KNOB 2 DLY** el del delay, 0–127, a mano con SELECT. El atajo OCT+ mantenido + KNOB 4 en REVERB y DLY sigue
  andando; su ayuda en el pie ya no está. El sonido y los proyectos, como en la V10.8.73; ver
  [Reverb](MANUAL.es.md#reverb-cinco-modelos).
- **V10.8.73**: el **DEPTH 85–100** del OTT es una zona extrema para bajos ultra comprimidos y saturados (dubstep). De
  0 a 80 suena igual que en la V10.8.72; ver [OTT](MANUAL.es.md#ott-fx--track-v10871).

**Secuenciador**
- **SEQ EDIT** (V10.8.49–V10.8.53): mantené **SEQ** en una página de SEQ. Reemplaza a SEQ TOOLS. KNOB 1 / KNOB 2
  eligen los pasos, KNOB 3 la ACTION, KNOB 4 cuánto, **D5** u **OCT+** la hace, **F#5** es UNDO / REDO. Son 25
  acciones: STRETCH, SQUEEZE, REPEAT, NUDGE, ROTATE, SHIFT, REVERSE, DUP, TRANSP, OCTAVE, INVERT, STUTTER, ARP, MUTATE,
  GEN, RANDOM y más. Sin selección: toda la pista. Ver [SEQ EDIT](MANUAL.es.md#seq-edit-seq-mantenido-v10853).
- **Pasos con las teclas** (V10.8.50–V10.8.51): dos o más teclas de paso mantenidas seleccionan esos pasos (**SEL
  5-8**); teclas de paso + **EDIT** los borran; COPY, PASTE, DUP y CLEAR dicen qué pasos (**COPY 5-8**). Ver
  [Copiar, pegar y duplicar](MANUAL.es.md#copiar-pegar-y-duplicar).

**Guardar**
- **OVERWRITE A?** (V10.8.52): SAVE + C4–F4 o SAVE + OCT+ sobre una parte con música pregunta antes (OCT+ sí, OCT− no),
  una vez por parte. **GLO + G4** devuelve la parte como estaba. Ver [Guardado rápido](MANUAL.es.md#guardado-rápido-mientras-suena-capa-save).
- **Un borrador del generador guardado es un proyecto** (V10.8.52): SAVE › PROJECTS › SAVE dice **SAVED SONG n** y ese
  proyecto queda abierto desde ahí; RESTORE LAST lo trae de vuelta. El OCT+ de ARRANGE dice **ROW DUPLICATED**.
- **Proyectos viejos** (V10.8.51): un proyecto de antes de la V10.7 dice **OLD PROJECT: OPEN IN STUDIO** y nunca se
  borra. Los primeros ajustes de Felucca (PER1, PER2) ya no se leen (V10.8.59). Ver
  [Proyectos viejos y ajustes viejos](MANUAL.es.md#proyectos-viejos-y-ajustes-viejos-v10851-v10859).
- **JIANT Studio** (V10.8.51, V10.8.54): una biblioteca de proyectos (listar, renombrar, copiar, mover y borrar desde el
  celular o la compu) y un conversor que abre los proyectos viejos.

**Sonido y generador**
- **OTT** (V10.8.71): un compresor de dos bandas en cada pista, **FX › TRACK › OTT** (DEPTH, TIME, UP/DN, X-OVER),
  tomado de JIANT BYTE. V10.8.72: una ley mucho más dura (hasta +36 dB hacia arriba, hacia −18 dBFS; 20:1 arriba de
  −22 dBFS; después un recorte suave, nunca por encima de −0,3 dBFS), DEPTH al cuadrado hasta 70 y más empinado
  arriba, TIME **48** de fábrica (el TIME de un proyecto de V10.8.71 abre 24 más abajo). Ver
  [OTT](MANUAL.es.md#ott-fx--track-v10871).
- **DIST TYPE** (V10.8.72): seis tipos nuevos hechos con las fórmulas de JIANT BYTE, **6 RING**, **7 STEPS**, **8 XOR**,
  **9 WOB**, **10 SFOLD** y **11 SAT**. SOFT … AMP siguen en 0–5, y los proyectos viejos suenan igual. Ver
  [Por pista](MANUAL.es.md#por-pista).
- **El generador** (V10.8.68–V10.8.72): los planes de tema de JIANT BYTE (plantillas por género, de 2 a 5 minutos,
  fills), cada sección con su propia automatización (grich), vuelven la pregunta y respuesta y el corte de EXPLORE,
  vuelve la pegada de la batería, NEO CLASSIC sin batería. Ninguna pieza pasa de −1 dBFS antes del master (V10.8.51).
  V10.8.72: OTT en la batería y el bajo de los géneros electrónicos, y en una semilla de cada dos en el lead; RESOUND
  también lo pone (ver [GEN](MANUAL.es.md#gen--el-generador-de-temas-home--select)).
- **MATH**: **WAVE SYNC** (V10.8.62) traba el ritmo de la fórmula al tempo, con el preset nuevo **BYTE SYNC**; **LOOP**
  (V10.8.66) lo repite cada 4 BAR … 1/32.
- **MOD AMOUNT** (V10.8.51): −200 … +198 %; 100 % recorre todo el rango.
- **DRUM-X** (V10.8.49): un solo GAIN, en LEVEL (se fue el KNOB 4 de KIT 2; los kits suenan como antes).
- **USB MIDI host** (V10.8.69): acepta más teclados y prueba la conexión tres veces.
- **RESOUND** (V10.8.54): **GLO + A4** le da un sonido nuevo a cada pista y el tema queda igual. Ver
  [RESOUND](MANUAL.es.md#resound-glo-mantenido--a4-v10854).

**Pantalla**
- **Títulos grandes y el pie de la perilla** (V10.8.65): una página sin dibujo muestra su nombre grande; una perilla
  girada dice su página en el pie (**LFO RATE 1.24 HZ**). Ver
  [Títulos grandes, el pie de la perilla y los avisos](MANUAL.es.md#títulos-grandes-el-pie-de-la-perilla-y-los-avisos-v10853v10865).
- **Ayudas de OCT+ y avisos** (V10.8.53–V10.8.54): una página con gestos de OCT+ los dice en su pie; RESTART, SD MUTED,
  LANE, REC GRID, PROJECT n, ALL UNMUTED, ROOT, QUANTIZE y A > B NEXT BAR aparecen en pantalla; la cuenta previa es una
  línea, **4 3 2 1**.
- **Vuelve HOME › MACROS** (V10.8.64), tercera página de ECO, con **DICE MACROS** (HOME + SELECT). **LIFE**: el KNOB 3
  es **STEREO** (era PUMP), y cada profundidad llega más lejos pasando 60. Ver [Las secciones](MANUAL.es.md#las-secciones-y-sus-cadenas).
- **HOME › BEING › VISUAL** y **MENU › DISPLAY › SAVER** (V10.8.56–V10.8.67): dibujos hechos con los gráficos del
  propio FM que se mueven con la música, en toda la pantalla. V10.8.72: dibuja todos los cuadros, con menos puntos
  cuando el sonido está cargado (unos 20 cuadros por segundo donde dibujaba 3 a 7). Ver
  [VISUAL y SAVER](MANUAL.es.md#visual-y-saver-v10856v10867).
- **MENU › DISPLAY › PANEL** (V10.8.63): AUTO / A / B, para las pantallas de los equipos de fines de 2026. Ver
  [PANEL](MANUAL.es.md#panel-las-pantallas-de-fines-de-2026-v10863).
- **SCL › CHORD** nombra la tríada de cada grado (**D-**, **E°**, **F**; V10.8.59). El DELAY de FX dibuja sus ecos
  como columnas (V10.8.53). Las criaturas se dibujan más parecidas a sus originales (V10.8.54–V10.8.55).
- **Se fueron por espacio**: las líneas AUDIO LOAD de ABOUT y la curva de RAMP de SEQ › STEP FX (V10.8.49), la curva
  del EQ de FX › MASTER (V10.8.53; desde la V10.8.80 las cuatro bandas se dibujan como barras).
- **Menos CPU** (V10.8.60): más partes del sonido corren desde la RAM; el sonido es el mismo, bit por bit.

### Lo nuevo en V10.8.48 (desde V10.8.21)

Las versiones V10.8.22 a V10.8.48 en una lista. Donde un capítulo de abajo todavía describe la pantalla anterior, vale esta lista.

- **GATE en la reverb y en el delay** (V10.8.44): en **FX › REVERB** y **FX › DLY**, mantené **OCT+** y girá
  **KNOB 4**: su tarjeta dice **GATE** (0–127; 0 apagado). El retorno queda abierto mientras le llega algo y se cierra
  un rato después de que eso se calla (16: una 1/16, 64: una negra, 127: dos negras), y corta la cola: una sala con
  gate, ecos que paran con la frase. Se guarda con el proyecto. Ver [Delay](MANUAL.es.md#delay) y [Reverb](MANUAL.es.md#reverb-cinco-modelos).
- **Una página LEVEL en todos los motores** (V10.8.44): el primer grupo de EDIT termina en **LEVEL**: **GAIN** (0–12
  dB), **LEVEL**, **PAN** (en un kit, después de KIT 2). GAIN se fue de la página MORE de ANALOG y de PHASE; OCT+
  mantenido + KNOB 4 en EDIT 1 lo sigue alcanzando.
- **El ARP a tiempo** (V10.8.45): mientras suena el transporte un arpegio arranca en la grilla de su RATE y se queda
  ahí; grabado, cada una de sus notas cae en su propio paso. Ver [ARP](MANUAL.es.md#arp).
- **La carga del encabezado es un número** (V10.8.45), 0–99, donde estaban las cinco barritas. **MENU › ABOUT** perdió
  las líneas del reloj y los rieles de la CPU (V10.8.45); **LAST CRASH** sigue (V10.8.46). El diagnóstico de velocidad
  salió del firmware: [VELOCITY_DIAG.es.md](VELOCITY_DIAG.es.md) es para versiones anteriores.
- **Las palabras del tema** (V10.8.47): el KNOB 2 de SAVE › PART SLOTS es **PLAY/EDIT** (era LOAD; mientras suena el
  loop la parte entra en el compás siguiente); STORE A–D de la capa SAVE son **SAVE A–D** (la pantalla dice **SAVED
  A**); el modo LOOP de PLAY es **PART** (PART / SONG); el END LOOP de un tema es **REPEAT** (el pie: **40 BARS · END
  REPEAT**); el cuadro de una parte sin nombre muestra sus compases en el tema (**12 BARS**) en vez de USED, y
  **PLAYING** en vez de NOW; la leyenda de las fichas dice **ARRANGE  PART+BARS**; en JAM y TAKE, SEQ es **PART** y
  CAMBIO es **SWITCH**.
- **GENERATOR** (V10.8.43–V10.8.48): deja **SCL › HARMONY** como lo pusiste (en ON, la pieza se apoya en la tónica de
  la tonalidad y HARMONY la mueve); secciones de la mitad de largo, y una sección que vuelve viene variada; el loop de
  RADIO cambia cada 16, 8 o 4 compases según el tempo, y un STOP en el último compás de la pieza para; cada parte se
  mueve (LFOs lentos y libres en el filtro y en la forma, el paneo), envolventes reales por rol (ninguna parte en
  sustain pleno salvo órganos y drones; los leads con poco sustain y un release largo), acordes, leads y arpegios con
  su propio tipo de filtro (BP, o HP con KEY TRK 100), el GAIN de la pista compensando el nivel; una parte de acordes
  sobre un sonido de lead sin su vibrato; PHONK siempre el drift; los hi-hats de JAZZ a la mitad. Ver
  [8](MANUAL.es.md#8-dados-y-undo).
- **RADIO y MOOD** (V10.8.39–V10.8.41; HOME › GENERATOR 4): **KNOB 3 RADIO** ON / OFF: cuando termina la última fila
  del tema (un loop: a los 16 compases, 32 por encima de 110 BPM; desde V10.8.45 16, 8 o 4 compases) el generador arma solo la pieza siguiente y entra en
  la barra de compás, a la manera de ENTRY. Solo avanza mientras suena un borrador generado, no con FORM MY LOOP;
  apretá OCT+ una vez para arrancar. **KNOB 4 MOOD**, CALM … MID … DANCE: mueve la energía y la batería (CALM: el kit
  más liviano, hasta desaparecer cerca del final; DANCE: batería en todas las piezas, el bombo en los tiempos), con
  GENRE RANDOM también inclina los géneros según su tempo, y en EXPLORE mueve el tempo. Ninguno de los dos se guarda con
  el proyecto. Ver [8](MANUAL.es.md#8-dados-y-undo).
- **GENERATOR** (V10.8.39–V10.8.42): cada género retocado (sus rasgos, riffs, batería y mezcla), el bombo afinado a
  la tonalidad, el género **FUGA** afuera (29 géneros), HARD BASS con un bajo DONK, los dos arreglos de DREAM POP, IDM
  AMBIENT desde 76 BPM.
- **A tiempo** (V10.8.40): el tempo es exacto y cada pista toma su lugar del transporte, así que después de un cambio
  de LEN o DIV, de EUCLID, de una mutación o de una variación de otro largo la pista vuelve con las demás en su paso
  siguiente. **RESYNC**: mantené **SEQ** y apretá **PLAY** mientras suena: todas las pistas desde su primer paso en el
  compás siguiente, sin parar (GLO + PLAY sigue siendo el RESTART inmediato).
- **DJ FILTER en MIXER** (V10.8.38): en GLO › MIXER un toque de **OCT+** pasa el KNOB 4 de **BPM** a **DJ FILT** y
  vuelta.
- **Volvió SEQ › NOTE** (V10.8.38), después de STEP: FOCUS, PITCH, MOVE, MICRO. **SEQ › BAR**, el cargador de
  patrones **PHRASES** y **GLO › SYSTEM 2** (MIDI) ya no están.
- **TRANS** (V10.8.38): el KNOB 4 de SCL › CHORD, la transposición de la pista (±24 semitonos).
- **GAIN en todos los motores** (V10.8.38): en la primera página EDIT del motor, **OCT+ mantenido + KNOB 4**: 0–12 dB (desde V10.8.44 también en la página LEVEL).
- **KEY TRK NOTE afinado** (V10.8.38): en LP y HP el pico de la resonancia cae en la nota.
- **SWARM** (V10.8.38): **WAVE** en el KNOB 4 de SWARM 2 (el seno, o una de ocho fórmulas FLOAT), una etiqueta en el
  dibujo que dice qué escucha (**ALONE**, **AIR n**, **PROX n**, **AIR OFF**), y **MODE >T1 … >T6**: las notas de SWARM
  tocan el motor de esa pista.
- **KEY TRK en FILTER** (V10.8.37): en EDIT › FILTER, **OCT+ mantenido + KNOB 2** (la de CUT) elige **OFF / 50 / 100 /
  NOTE**, con una etiqueta sobre la curva. En 50 y 100 el corte sigue a la tecla (100: un semitono por semitono,
  alrededor de C4), en todos los tipos, los peines también; NOTE es 100 con el corte final cuantizado a semitonos:
  MOD SEQ › CUT toca resonancias afinadas. Por pista, se guarda con el proyecto, OFF por defecto.
- **MUTATE sin página** (V10.8.37): EVERY es una etiqueta en el dibujo de EUCLID ("EVERY 4"); se cambia con **OCT+
  mantenido + KNOB 4** en EUCLID. OCT+ solo (al soltarlo) muta; OCT− vuelve al ancla.
- **Sonidos de fábrica retocados** (V10.8.37): envíos según el rol (bajos secos, leads con más delay que reverb, pads
  con más reverb), un vibrato tardío en los leads, las cuerdas punteadas más oscuras al tocar suave, y movimiento en
  los sonidos que no lo tenían (los kits, ANIMAL, los golpeados y los bajos de WEST).
- **FX › DIST, KNOB 4: NOISE** (V10.8.36; 0–127, por pista): un ruido que mueve la ganancia y el tono dentro de la
  distorsión: grano pegado a la nota, no un soplido sumado (el silencio sigue en silencio). No actúa en el tipo AMP.
- **FX › CHORUS, KNOB 4: MIX** (V10.8.36; 0–100 %, global): en 0 el chorus de siempre; hacia 100 el sonido seco de
  cada pista baja según su envío a CHORUS y queda una sola voz modulada, en el centro: con MIX 100 y el envío entero,
  un vibrato.
- **Reverb CLOUD** (V10.8.36): arranca con la nota (ya no suena como un delay atrasado); la mitad de los granos lee
  pegado al presente y los demás 1, 2 o 3 semicorcheas atrás, según el tempo; la cola, un poco más baja.
- **GENERATOR** (V10.8.36): la mezcla por género (el lead y el arpegio más arriba donde quedaban tapados, menos reverb
  en los stabs de club, el DUCK del bombo más marcado) y EXPLORE con el diálogo entre lead y arpegio.
- **DRONE CLAY, completo** (V10.8.27–V10.8.31; ver [DRONE CLAY](MANUAL.es.md#drone-clay-seq--clay-v10821)): cada modulador tiene su
  propio **RATE** sobre la grilla del compás (1/64 … 4BAR, con puntillo, tresillos y polirritmos), el drone tiene
  **PITCH** (−24 … +36 semitonos), los golpes (KICK, SNARE, HAT…) son una batería en cualquier motor, y las páginas son
  cuatro: **DRONE CLAY · CLAY MOD · CLAY RHYTHM · CLAY TIME**. Debajo del osciloscopio, una barra fina por modulador
  muestra lo que suma ahora. Un modulador con **AMOUNT 0** no golpea nada, y con **RATE HOLD** el drone nunca se vuelve
  a atacar. **Las teclas tocan gestos** (las blancas) y **el grado del drone** (las últimas siete); **RUN** tiene
  cuatro valores: SONG, FREE, SONG NOKEY, FREE NOKEY.
- **WEST › DUST** (V10.8.28): de 1 a 95 es ruido blanco que entra al plegador junto con el núcleo (se pliega y pasa
  por la compuerta con él: queda dentro del timbre, no al lado); de 96 a 127 es **METAL**, un tono metálico en vez del
  ruido. Ya no crepita.
- **MUTATE volvió, compacto** (V10.8.35; sin página desde V10.8.37): el patrón de EUCLID muta solo cada **EVERY**
  compases (OFF, 1, 2, 4, 8). En EUCLID, **OCT+** muta y **OCT−** vuelve al ancla. Ver
  [MUTATE](MANUAL.es.md#mutate-v1016-sin-página-desde-v10837).
- **LIVE volvió, compacto** (V10.8.35): en **SEQ › STEP FX**, las **teclas negras 1–9** modifican en vivo cómo camina
  la secuencia de la pista elegida: RATE x2, x3/2, x2/3, REVERSE, PING-PONG, RANDOM, THIN, GIRO − y GIRO +. Ver
  [Secuencias en vivo](MANUAL.es.md#secuencias-en-vivo-las-teclas-negras-de-seq--step-fx-v10835).
- **EUCLID** (V10.8.35): en una pista melódica la **KNOB 4 es ROLE** (MELODY, CHORDS, BASS, ARP) y la página MODES se
  llama **MELODY** (CONTOUR, RANGE, MOTIF, VARY). El dibujo es un solo anillo de puntos.
- **FILTER** (V10.8.35): los tipos **MS20** y **LP24** ya no están (TYPE: LP, HP, BP, COMB, COMB-). Un proyecto o un
  preset de usuario que los usaba abre con LP.
- **ENV › STAGE** ya no está (V10.8.35): la cadena de ENV es ENV · ENV DEST · ENV 2. LOOP sigue en ENV DEST.
- **FX › PUNCH IN** (V10.8.27, V10.8.33): se fue la página PUNCH LANE y el dibujo del carril; el carril de punch-in
  sigue existiendo (lo graba REC y lo usa el generador).
- **MOD** (V10.8.22): al girar SRC o DEST de un slot la pantalla dice la ruta entera, con nombres completos
  ("LFO > FILTER CUTOFF"; E1–E8 con el nombre que les da el motor), también con HELP OFF.
- **DRUM-X** (V10.8.32): las fórmulas MATH usadas como moduladores de FM suenan limpias, sin escalones.
- **GENERATOR** (V10.8.34): doce progresiones más, la sección de contraste con su propia progresión y su propio
  registro, motivos con un salto característico, más pregunta y respuesta, y un diálogo entre el lead y el arpegio.
- **JIANT Studio y el editor** (V10.8.23–V10.8.26, V10.8.33): el espejo de la pantalla del FM-1 (manda solo las filas
  que cambiaron), y el FM-1 avisa en qué sección, página y capa estás, para la guía en vivo de Studio.

### Lo nuevo en V10.8.21 (desde V10.7.81)

Las betas V10.8.1 a V10.8.20 en una lista. Donde un capítulo de abajo todavía describe la pantalla anterior, vale esta lista.

- **Modo canción** (HOME › ARRANGE): tocás en vivo las cuatro secuencias A–D de cada pista (F3–B3 eligen
  A–D en todas, OCT+ GO, OCT− STOP, CAMBIO dice cuándo entra el cambio). **REC** graba la toma; **K4 LOCK** la
  reproduce y lo que tocás encima queda marcado **YOU**; con una pista elegida, **REC** rehace esa pista una vuelta y
  **OCT−** la deshace. **TAKE** edita los cambios (K1 elegir, K2 mover, K3 secuencia, K4 compases, OCT+ nuevo, OCT−
  borrar). Una línea de ayuda en JAM y TAKE dice qué hacer (MENU › DISPLAY › HELP OFF la oculta). GLO › LIVE se fue: JAM
  toca las secuencias en vivo.
- **Componentes de paso que se tocan** (SEQ › STEP FX): el **knob PRESETS elige el paso**; las 16 teclas blancas tocan
  componentes mientras las mantenés — STUTTER, STUTTER /2, /4, RATCHET x2 x3 x4 x8, ARP UP / DOWN / UP-DOWN, OCTAVE UP /
  DOWN, RANDOM, TRANSPOSE +2, CHORD, MUTE — y con **REC** se escriben en el paso con su valor y su duración (en COMP, o
  en COMP 2 si COMP está ocupado). Un **cartel** grande dice qué tecla es y qué hace mientras la mantenés (también en los
  punch-ins del FX layer).
- **DRONE CLAY** (SEQ › CLAY, de JIANT BYTE): un secuenciador por pista — un drone muy grave con la voz de la pista (RATE
  lo vuelve a atacar con el transporte, o lo sostiene) y cuatro moduladores (forma, euclidiano, cantidad, caída, gestos)
  sobre cualquier parámetro de la pista; los gestos de nota (ARP, CHORD, HIT) tocan sobre la escala. En MONO / LEGATO
  cede la voz a los pasos; un punch-in de TIEMPO o PITCH lo reinicia desde su primer golpe.
- **Siempre sabés en qué pista estás**: una barra arriba dice **TRACK N / ENGINE** con el color de la pista (T1 amarillo,
  T2 naranja, T3 rojo, T4 magenta, T5 violeta, T6 azul); los mismos colores en el mixer, los seres, JAM y TAKE.
- **Macros como destinos**: LFO › MACROS — KNOB 1 elige la macro y sus destinos se suman (16 rutas en total); en la
  matriz MOD, M1–M4 son destinos, no fuentes.
- **Pantallas rediseñadas**: FX con estilo HUD (los ecos del DELAY como un túnel, REVERB en celdas, la órbita L/R del
  CHORUS, SLICER, MASTER, DIST); FX › SENDS en columnas; GLO › MIXER por canales; ENV en capas de las últimas notas; LFO
  como un satélite que escribe su onda; EDIT › FOCUS una barra térmica horizontal con el nombre completo del parámetro y
  su modulación; ARRANGE y GENERATOR como partitura viva (secciones tan anchas como sus compases, un carril por pista);
  SCL › KEY el nombre completo de la escala, sus notas y grados; SCL › CHORD el acorde que suena de verdad (D MIN7…),
  sus notas e intervalos y los acordes de los siete grados. Nombres completos donde entran (ECOSYSTEM, GENERATOR,
  MIXER, MODULATION…).
- **Encendido**: el inicio «Seis hilos» con la firma suavizada y la versión a la vista; se fue el **click al encender**
  (la salida se abre cuando el audio ya arrancó y sube de a poco).
- **Quitado para hacer lugar**: GLO › LIVE, SEQ › STRETCH, MUTATE, el dado de secuencia (SEQ + SELECT; el de sonido
  sigue), GLO › GLOBAL COMP, ENV › TRACKS y las ayudas de enseñanza de una sola vez. Los proyectos viejos abren: sus
  ajustes se conservan y se ignoran. (MUTATE y LIVE volvieron, compactos, en V10.8.35: ver arriba.)

### Lo nuevo en V10.7.81 (desde V10.7.16)

Las betas V10.7.17 a V10.7.80 en una lista. Donde un capítulo de abajo todavía describe la pantalla vieja, vale esta lista.

**Baterías**
- **DRUM-X en 8 páginas**: KIT (MORPH SNAP TONE DECAY), KIT 2 (NOISE BODY GLUE GAIN), SOUND (PITCH DECAY LEVEL),
  SOUND 2 (NOISE COLOR PMOD), SOUND 3 (WAVE FILTER P.ENV), SOUND 4 (SIDE SEND KEY MAP), CROSS MOD, FILTER. **BODY** es
  la resonancia del cuerpo; **GAIN** es limpia, de 0 a +12 dB.
- **Fórmulas MATH**: el WAVE de SOUND 3 sigue después de SINE FM METAL BELL y las voces REF con diez familias de fórmulas (V10.9.53: **DEEP … HISS**; antes F01–F48), una fórmula de MATH como
  moduladora FM del sonido, tocada como wavetable y dibujada en pantalla (cuatro momentos, de frío a caliente).
  **RATIO** (¼ … 16, 24 valores) en la KNOB 4, **MOD AMT** en lugar de COLOR. Dos kits están hechos de fórmulas,
  **GLITCH FM** y **MATH LAB**; EDIT + SELECT (DICE) le da una fórmula propia a más o menos la mitad de los sonidos.

**Motores**
- **MATH MORPH**: ALGO B (donde estaba CHIP) y MORPH A → B (donde estaba BEND) pasan de una fórmula a otra.
- Todos los motores como el kit: FILTER (TYPE CUT RES IMAGE), PLAY (POLY GLIDE UNISON VEL), **GAIN** 0 … +12 dB limpia.
- Las páginas de EDIT con sus nombres, los extras en un solo **MORE**, ahora **antes de PLAY**; **FOCUS** en colores térmicos.

**Armonía y secuencias**
- **SCL › HARMONY**, su propia pestaña (KEY CHORD HARMONY SCENE): PROG LENGTH EVOLVE SKIP; cada secuencia melódica
  sigue la progresión, mostrada en números romanos en la tonalidad, con el acorde que suena encendido. Los sets de
  CHORD: POP JAZZ SOUL DREAM QUART.
- **EUCLID › MODES › ROLE** (MELODY CHORDS BASS ARP) escribe sobre la armonía que tocan las otras pistas; CONTOUR
  RANGE MOTIF le dan forma a la melodía.
- Step components: **RAMP** (END: BACK HOLD PING), **FILL** (donde estaba LOCK); STUT y RATCH en la grilla del tempo.

**Performance**
- Mantené **FX**: un mapa de **celdas con nombre** (los efectos por su nombre, M1–M4 arriba, los mutes T1–T6 abajo).
- **Editor de punch-in**: OCT+ en FX › PUNCH IN (o FX + OCT+). Cada tecla: WHAT (un efecto, o un parámetro: M1–M4,
  CUT, PITCH, TIMBRE, VOLUME, PAN, DIST, CHORUS, DELAY, REVERB, VIBRATO), HOW (HOLD LATCH QUANT, o RAMP UP / DN, SINE,
  STUTTER, S&H), AMOUNT (−100 … +100 %) y TIME (1/16 … 8 compases); dos slots, A y B. Efectos nuevos: REVERSE,
  FREEZE, TAPE STOP, PITCH UP / DOWN, STRETCH. Las perillas de FX › PUNCH IN son los macros M1–M4.
- **LIFE** (HOME › LIFE): las pistas se mueven entre sí (FILTER TIMBRE PUMP FX).
- SCENE toca solo en las pistas vivas; su **LEADER** pueden ser las teclas o las notas de una pista.

**Generador (GENE)**
- Las semillas se fusionan (A+B en el nombre), nunca la misma tirada dos veces; mientras suena espera al compás;
  GENE 4: KEY NEW / KEEP.
- DUBSTEP (el wobble, con su rate moviéndose; bajos MATH), SHOEGAZE, METALCORE, CUMBIA villera, ocho progresiones
  más (neo-soul, jazz, IDM, progresivo); cada género su FX STYLE; MATH, WEST y STRING más seguido.

**Pantallas y ajustes**
- Las páginas de la canción viven en HOME › SONG: TIMELINE ARRANGE PARTS CLIPS (SAVE guarda y carga).
- **MENU › DISPLAY › PRESETS**: SCROLL (la perilla recorre los sonidos) o MENU (la lista se abre al girar).
- **MENU › HELP**: el significado de una perilla en el encabezado cuando no es obvio. Osciloscopios en vez de barras decorativas.
- Valores de fábrica: LARGE apagado, CLICK en REC, COUNT-IN 1 BAR.
- **GLO mantenido + G4: UNDO.**

La **beta V10.8.1** rediseña el modo canción (cada pista con sus secuencias A–D, CAMBIO, una toma JAM con LOCK); no
está en esta versión. Ver el README.

### Desde V10.6c

Todo lo que cambió desde la V10.6c, la última versión pública, en una lista; cada punto lleva a su lugar en el manual.

**Antes de actualizar**
- **6 canciones, no 8** (V10.6p). Las canciones 7 y 8 ya no se abren: esa memoria queda para un banco de samples de
  batería. Pasalas a una entre 1 y 6, o hacé antes un backup completo (**Save backup** del editor, o el backup del
  instalador); el backup guarda las ocho, y al restaurarlo te dice qué canciones quedaron solo en el archivo.
- **Proyectos muy viejos retirados** (V10.6s): los proyectos guardados por JIANT antes de la 1.0.3 (FUN1 a FUN6) se
  rechazan sin tocarlos, y un sonido DIGITAL carga como el init de FM6. Si todavía los necesitás, abrilos en una
  versión anterior (V10.6c) y guardalos de nuevo ahí.
- **Proyectos más viejos retirados** (después de V10.7.13, lugar para FORM MY LOOP de GENE): los proyectos y backups
  guardados en los formatos FUN7 a FUNB (Felucca 1.0 / 1.1 y JIANT hasta 0.5) ya no se leen; al encender, un proyecto
  así muestra **OLD PROJECT: NOT READ** (desde la V10.8.51: **OLD PROJECT: OPEN IN STUDIO**, ver
  [Proyectos viejos](MANUAL.es.md#proyectos-viejos-y-ajustes-viejos-v10851-v10859)) y su slot queda vacío (la flash lo conserva hasta que guardes encima). El editor
  web no los convierte: abrilos en V10.7.13 o anterior y guardalos de nuevo ahí (así quedan en el formato de hoy).
  También se fueron: las conversiones de presets de usuario viejos (SAMPLE PERC, TRIO, los chips de LOFI, valores de
  0.3 / 0.4: un preset así carga como estaba guardado, y si es de un motor retirado suena como ANALOG), la pista de un
  motor retirado en un proyecto ahora recibe el primer preset de ANALOG (no su sonido más parecido), y la criatura propia
  de ADD (ADD dibuja el ser, como los otros motores antes de 0.9.6).
- **FM-1 nuevos** (V10.6z): los FM-1 vendidos desde fines de 2026 (con el logo en el frente) traen otro chip de
  flash. Las versiones anteriores de JIANT andaban en esos equipos solo desde la RAM (sin guardar, sin GENE, sin
  actualizarse desde el equipo); esta versión guarda normalmente. Si el tuyo no conservaba tus canciones, actualizá.

**Canciones**
- SAVE abre en el tema: **TIMELINE**, **PARTS** y **CLIPS** (V10.6o, V10.6s), después SECTIONS. Ver
  [TIMELINE, PARTS y CLIPS](MANUAL.es.md#timeline-parts-y-clips-save--song).
- **Un tema conserva los sonidos que cambiás mientras suena** (V10.6z8); EDIT > **RECALL** trae de vuelta el sonido de
  la sección en una pista.
- **SAVE SONG AS** copia un tema entero a otro proyecto (SAVE > PROJECT).

**Batería y generador**
- **DRUM-X**: una pasada de calidad (V10.6q), un cencerro CMOS clásico, el mapa de teclas **EXTENDED** por defecto con
  redobles de verdad y cada sonido cromático (V10.6r), ACOUST ya no está (V10.6o), y volvieron la pegada de los bombos y
  los hats brillantes (V10.6z9). Ver [Las teclas: EXTENDED](MANUAL.es.md#las-teclas-extended-v106r).
- **GENE** (el generador de HOME, GEN hasta la V10.6m) toca los géneros que eligió el autor, entre ellos CUMBIA, EBM,
  BAILE FUNK, PHONK, HIP HOP (trap, drill, pluggnb, boom bap o lofi), JAZZ en cualquier tempo y TECHNO ROCK (rock o
  synth 80s). El rol DRUM de SCL > SCENE puede tomar un kit generado para el género (**SCENE DRUM GEN**).
- La **paleta térmica** en todos lados: cada nota con su calor, el piano roll coloreado por nota (V10.6w).

**Secuenciador**
- El componente **RAMP** reemplaza a JUMP (V10.6v): el lock de parámetro de un paso se desliza hasta su valor en 1–32
  pasos o 1–16 compases.
- **REC respeta cómo tocás** (V10.6z4): el largo de las notas, el legato como SLIDE, la velocidad tal cual. **GATE
  100 %** en las pistas nuevas.

**Tocar**
- **Velocidad y aftertouch en las teclas** (V10.6z7, a partir de *Velo* de Charles Vestal): F3..C5 sensibles, cada
  tecla se calibra mientras tocás; sin ajustes de menú para VELOCITY, VEL MIN ni AFTERTOUCH. Ver
  [Velocidad y aftertouch](MANUAL.es.md#velocidad-y-aftertouch-de-las-teclas-v106z7).
- **Teclas de expresión** (V10.6z4): una nota mantenida + OCT− un vibrato, + OCT+ un bend (MENU > AUDIO > **OCT BEND**).
- **SWARM** (el instrumento de Bluetooth de EXT): una melodía según qué tan cerca estás, el morph FAR / NEAR, la
  caminata por la escala y **CHAOS** (donde estaba la perilla SELF).
- La calibración FAR / NEAR ahora toma la mediana de 2,5 s (**HOLD STILL**) (V10.6z8).
- **VOICE** ya no satura con las vocales abiertas; WORDS tiene **CONS**, el largo de las consonantes (V10.6y).

**Conexiones**
- **NRPN** para todo parámetro automatizable, y las perillas salen como NRPN con MIDI OUT ALL (V10.6z3): [docs/NRPN.md](NRPN.md).
- El protocolo del editor es un contrato versionado (1.2): [web/EDITOR_PROTOCOL.md](../web/EDITOR_PROTOCOL.md).
- El segundo núcleo arranca solo con la alimentación de fábrica (después de un SAFE START: un núcleo) (V10.6z2).
