# FUNC — composición por ecuaciones (BYTE v0.11)

Seleccionar **MATH → FUNC SONG** o **FUNC BEAT** con PRESET y pulsar **PLAY**. Una función produce la pieza completa; STOP libera su voz. El patrón del secuenciador no reinicia la función en cada paso. El tempo controla el reloj musical y ROOT transpone la composición.

En las páginas del motor:
- **RUN: PLAY** (por defecto) arranca la fórmula con PLAY, en una voz por pista, al reloj del transporte. Las teclas y los pasos del secuenciador (hasta 64, con su RATE, grabables) le cambian la altura; cada nota la vuelve a golpear sin cortar la fórmula. Parado, una tecla la hace sonar como en TRIG.
- **RUN: TRIG** cada nota del teclado o del secuenciador hace sonar la fórmula a su altura y con su gate. Con PLAY corriendo, el reloj es el del transporte (la fórmula sigue donde va la canción); parado, arranca desde la nota.
- **RUN: PLAY** sigue PLAY/STOP y usa una voz de transporte por pista (era SONG). El teclado no duplica la pieza; usar ROOT para transponerla.
- **RUN: FREE** corre siempre, sin teclas ni transporte, con su propio reloj, en la tónica (ROOT).
- **Motor FORM (BYTE 0.17)**: plastilina sonora, **un solo sonido** que se transforma con todos los moduladores. Un dron (SHAPE, FM, FOLD, FEEDBK; PALET SOFT o PD) y los parámetros a los que cada modulador solo **suma**: PITCH, FM, FOLD, NOISE (ensucia la fase del propio dron), SHAPE, LEVEL, RATIO (FEEDBK desde los golpes). Nada reemplaza nada: donde se cruzan, se mezclan. Se arranca simple (01 DRONE: el dron solo) y se agregan capas.
  - **FORM**: RUN (TRIG / PLAY / FREE), FREQ (un ciclo cada 4 BAR … 1/128 enganchado al transporte, o −24 … +36 semitonos), RATE (el paso de los euclideanos), SEED.
  - **DRONE**: SHAPE, FM, FOLD, FEEDBK (la salida realimentada en su propia fase: de suave a áspero). **DRONE 2**: PALET.
  - **MOD**: KNOB 1 elige el modulador (1–4); DEST, SHAPE y EUCLID son los suyos. **MOD AMT**: AMOUNT, DECAY y RATE (FORM o 1/1 … 1/32: su propio paso) del mismo. SHAPE sale de cinco tablas: TABLES (SINE, S&H, DRIFT, SPRING…), HITS (KICK, SNARE, HAT… : el mismo sonido llevado un instante a otra octava, forma y ruido), GESTURES (RAMP, TRI, GATE, ENV, RISER, STUTTER, UP, DOWN, REST), NOTES (ARP, acordes arpegiados a 1/64, +OCT, +5TH, GLIDE) y FM (ratios). EUCLID "--": solo el teclado.
  - **Teclado (RUN PLAY / FREE)**: las blancas F3…C5 son gestos de la página (OCT −2…+2: TABLES, HITS, GESTURES, NOTES, FM) hacia el MOD elegido, mientras se mantienen; velocity = cuánto, aftertouch suma. Negras: F#3 G#3 A#3 C#4 = MOD 1–4 (tocada corta: lo elige; mantenida: las blancas van a ese), D#4 LATCH, F#4 ×2, G#4 ÷2, A#4 INV. C#5…G5: la ROOT (grados de la escala).
- **FORM: GROWL / HALFTIME / ACID / REESE / HOUSE / STRUM / JUST / PLUCK / NIBBLE / BITS** (las diez primeras recetas de FORM 4, de las referencias de Juan; en todas D es la semilla y el patrón de acción es eu()). Las dos primeras: GROWL, dos formantes por sincronismo con wobble trapezoidal (A la vocal, B el wobble de 1/4 a 1/16, C el drive, D la semilla); HALFTIME, wobble de velocidad cambiante con ring y el sub dentro de la saturación, bombo y caja a medio tiempo (A la profundidad, B el ring, C el drive, D la semilla). Su patrón de acción es `eu(paso, semilla)`: cada 4 compases dos ritmos euclideanos elegidos al azar de una tabla y combinados (O, Y, XOR o uno por compás); las notas, de una tabla fundida por la semilla y la sección.
- **FORM: SONG / BEAT / CUSTOM** permite explorar las dos composiciones y regresar al código propio. Cambiar FORM o preset no borra el texto CUSTOM.
- **OCT+** abre el editor; OCT+ aplica, OCT− cancela. Editar una plantilla y aplicarla la convierte en CUSTOM. El emulador tiene además editor de texto y selector SONG/NOTE debajo del instrumento.
- **Guardar el proyecto** conserva código, controles y secciones. El formato corto de sonidos USER no contiene el programa y muestra un aviso para guardar el proyecto.

## SONG: armonía, melodía y secciones

Este es el programa real del preset, editable y dentro del límite de 255 caracteres:

```c
func{let bq=P%64;let r=bq*(1+int(D*3));return sat(chord(n-12+"0573"[int(bq/8)]-48,bq%8,A)*.5+note(n+"0247"[int(r)]-48,r%1,A)*.5+(bq>8&&bq<48)*(kick(bq%1)*.75+snare((bq+1)%(2-B))*.5+hat(bq*(2+int(C*3)*2)%1)*.75));}
```

El ciclo tiene 64 beats. Una tabla cambia la armonía cada ocho beats; otra da las notas de la melodía. La batería entra después del beat 8 y sale en el 48. Todo esto está escrito en la expresión: no hay una canción fija escondida en los helpers de C. A 120 BPM, el ciclo dura 32 segundos.

| Control | FUNC SONG |
| --- | --- |
| A | Voicing menor/mayor y registro de los acordes; color de la melodía |
| B | Cadencia de la caja: de una vez cada dos beats a una vez por beat, con ritmos intermedios |
| C | Hats: 2, 4, 6 u 8 subdivisiones por beat |
| D | Melodía: 1, 2, 3 o 4 pasos por beat |

## BEAT: patrones derivados de operaciones

```c
func{let bq=P%32;let st=int(bq*4);return sat(note(n-24+(st^(st>>2))%5*3,bq*4%1,A)*.8+(bq<24)*(kick(bq%(1.5+D*.5))*.8+snare((bq+1)%(2-B))*.4+hat(bq*(2+int(C*3)*2)%1)*.6));}
```

Aquí XOR, desplazamientos y restos producen las notas, sin una tabla de melodía. La percusión deja espacio en el último cuarto del ciclo. A modifica los armónicos del bajo; B, la caja; C, los hats; D mueve el periodo del bombo entre 1,5 y 2 beats. Los cuatro controles también son destinos de la matriz de modulación.

## Helpers y relojes

Cada helper devuelve audio; el programa decide cuándo sumarlo, repetirlo o silenciarlo.

| Expresión | Resultado |
| --- | --- |
| `note(midi, edad, color)` | Nota con envolvente de un beat; color 0..1 añade armónicos |
| `chord(raiz, edad, color)` | Cuatro notas, envolvente de cuatro beats; color selecciona voicing/registro |
| `kick(edad)` | Bombo con caída de tono y envolvente de medio beat |
| `snare(edad)` | Caja tonal + ruido determinista, duración 3/8 de beat |
| `hat(edad)` | Percusión de ruido, duración 1/8 de beat |
| `P` | Beats por muestra: transporte en SONG, en NOTE el transporte si corre, si no el tiempo desde la nota |
| `p` | Reloj de transporte por bloque, conservado para fórmulas anteriores |
| `t`, `T` | Muestras enteras y segundos desde que arrancó esta voz/programa |
| `w` | Fase de la nota, en vueltas |
| `n`, `v`, `freq`, `sr` | Nota MIDI, velocidad, frecuencia y sample rate interno |
| `A B C D` / `a b c d` | Controles 0..1 / enteros 0..254 |

La edad se expresa en beats. `kick(P%1)` repite un bombo cada beat; `note(60,P*4%1,A)` repite una nota cuatro veces por beat. Edad negativa o mayor que la duración devuelve silencio. Los osciladores de notas/acordes usan muestras enteras para mantener la afinación al cambiar el tempo. `P` vuelve a cero tras 32768 beats; los ciclos de los ejemplos encajan en ese recorrido.

Los helpers no consumen palabras de estado. Su presupuesto es de **ocho componentes simultáneos por programa**: chord cuenta cuatro y cada otro helper, uno. El motor incluye ese trabajo en la estimación de carga, además de las mediciones de audio del dispositivo.

## Funciones propias y memoria

El lenguaje mantiene las expresiones de BYTE, tablas de caracteres, comparaciones, ternarias, operaciones de bits y llamadas como sin/tri/sqr/saw, ph, lp, hp y rnd. `sin()` usa vueltas. Los nombres de builtins y controles están reservados; por ejemplo, usar `bq` en lugar de declarar `b`.

```c
func{state q;fn tone(z)=sin(z)+q*.4*sin(z*2);q=q+(A-q)*.002;return tone(w);}
```

`let` crea una variable local por muestra. `state` comienza en cero, continúa entre muestras y se reinicia en una nota nueva o al aplicar código. Los helpers `fn` tienen un argumento, lo evalúan una sola vez y pueden llamar a helpers anteriores. `ph(rate)` mantiene un reloj de fase de alta precisión; es preferible a sumar incrementos diminutos a un estado Q16.16.

También se pueden superponer varias llamadas a una función propia, dentro del presupuesto de instrucciones:

```c
func{fn partial(z)=sin(w*z)*.1;return partial(1)+partial(3)+partial(5)+partial(7)+partial(9);}
```

## La librería (v1.1b12)

37 llamadas para diseñar sonido dentro de FUNC (no en MATH), en punto fijo (27 + las 6 de B2: `y tw fb lg lz ca`, que corren a la
velocidad completa salvo `lg lz`). Un programa que usa alguna de las 27 corre a 22 kHz,
por bloques: sus llamadas saben la frecuencia de muestreo. Las que tienen estado (`rf rh rb sl ds ks dl`) guardan hasta
16 palabras por voz en la línea COMB de la parte; con FILTER en COMB o METAL quedan mudas. Un programa de la librería no
puede usar `state` (usá `sl`, `ds` o los filtros). Sus nombres están reservados: `let ev=...` ya no compila.

| Familia | Llamadas |
|---|---|
| OSC (sin estado; la fase sale del `t` de la voz) | `nw(n)` fase de la nota MIDI `n` (en vueltas), `sw(n)` sierra polyBLEP, `pl(n,d)` pulso de ancho `d`, `ss(n,d)` supersaw de 7 (±`d` semitonos) en una voz, `hm(n,k)` `k` armónicos, `fm(n,r,i)` FM de 2 operadores, `fo(x,g)` wavefold, `cr(x,k)` bitcrush de `k` niveles |
| ENV (edades en beats) | `ev(a,r,c)` = (1 − min(a·r,1))^c, `du(a,r,c)` = min(a·r,1)^c (ataque, sidechain), `pe(a,r,c)` fase de un pitch-env (bombo, tom) |
| SEQ | `ag(m,r)` edad desde el último paso encendido de la máscara hex `m` (16 pasos, 32 si pasa de 0xFFFF; `r` pasos por beat), `hx(m,i)` bit `i`, `sq("..",r)` / `sx("..",i)` nota base 36 de la cadena (0-9 a-z; otro carácter: silencio) por reloj o por índice, leída del texto de la parte; `cd(k,j)` tono `j` del acorde `k`; `hz(n)` Hz |
| FILT (estado por voz) | `rf` `rh` `rb` `(x,hz,q)` dos polos resonante LP / HP / BP (saturado por dentro), `sl(x,r)` slew, `ds(x,hz)` sample & hold |
| SAT | `th(x)` tanh, `at(x)` atan · 2/π |
| SPACE (la línea de la parte) | `ks(x,n,g)` Karplus-Strong, `dl(x,ms,g)` comb corto (≤ 34 ms); una de las dos por parte |
| SMP | `wt(k,x,m)` la tabla `k` de DRUM-W, fase `x`, `m` entre sus cuatro cuadros |
| FEEDBACK (B2) | `y` la salida anterior de la voz: `sin(w+y*2)` realimenta la fase, `rf(x,900+y*4000,.9)` el corte; con `y` el programa corre muestra a muestra · `tw(r)` un `t` propio de la voz que avanza `r` por muestra (INT; `tw(1+y)` tiempo realimentado) |
| BITS (B2) | `fb(x,b)` `x` como float32 con sólo `b` bits de mantisa (0..23; 0: octavas): el ida y vuelta float→bits→float, en punto fijo el mismo resultado · `ca(r,x)` autómata celular elemental regla `r`: la celda `x&31` (0/1), una generación nueva cada 32 `x` (`ca(30,int(P*4))` ritmo, `ca(90,t>>5)` onda) |
| CHAOS (B2) | `lg(r)` mapa logístico `x·r·(1−x)` por muestra (0..1; caos de 3.57 a 4) · `lz(s,a,b,c)` Lorenz por muestra (`s` velocidad, `a` σ, `b` ρ, `c` β un número del texto; da x/20): `lz(1,10,28,2.667)` |
| DUCK | `dk(a)` devuelve `a` y, cada vez que la edad `a` vuelve a empezar (un golpe nuevo), dispara el **DUCK** de MASTER como el bombo de DRUM; su parte no se duckea (`x*dk(1)`: sólo eso). Bombo con ducking: `let z=dk(ag(0x8888,4));` y MASTER > DUCK / REL |
| SWARM | Con MENU > SYSTEM > BLUETOOTH en **AIR** (el escáner): `bt()` la cercanía 0..1 del dispositivo más cercano (o del celular conectado en ON: PROX), `bt(i)` la del dispositivo `i` (0..3: cada uno guarda su lugar mientras se lo oye, 3 s), `bn()` cuántos hay (INT), `bh(i)` un número propio 0..1 de cada uno (para su timbre o su escala). Suavizados muestra a muestra; sin Bluetooth o sin nadie, 0. Ej.: `rf(saw(w),300+bt()*4000,.7)` (el corte por cercanía), `nw(48+sx("02479",bn()+P))` (una escala que camina con la gente), `sin(w*(1+int(bh(0)*4)))*bt(0)` (cada dispositivo su timbre). En MATH BYTE/FLOAT no (su máquina corre en la RAM, sin lugar): ahí la matriz con PROX a A..D. En el emulador: ENJAMBRE BT (SIMULADO) en la librería, tres dispositivos que se acercan y se alejan y un deslizador para la mano |

**Dos velocidades (B2).** El compilador decide solo: un programa que lee los bits de `t` (lee `t` y usa `& | ^ << >> ~`)
o que usa `y tw fb ca` corre a la velocidad completa (44.1 kHz, cada `t`, nada a medias); el resto de los programas con
la librería, a 22 kHz como antes. Con `y`, muestra a muestra (cuesta más CPU). Ejemplos: `func{return sin(w+y*3);}`
(FM de sí mismo), `func{return rf(saw(w),fix(t>>4^t>>7&255)*40+60,.95);}` (bits en el corte), `func{return
ks((fix(t*(t>>5|t>>8)&255)/128-1)*((t&8191)<64),40,.995);}` (cuerda golpeada por ruido de bits),
`func{return lz(1,10,28,2.667)*ev(ag(0x8888,4),2,1);}` (caos con envolvente), `func{return fix(ca(30,int(P*4)))*kick(P%1);}`
(ritmo de autómata).

```c
func{let z=ag(0x8888,4);return at(sin(39.5*z+670*pe(z,4.83,12))*ev(z,4.83,.5)*1.44)*1.3;}
```

Un bombo: `ag` da la edad desde cada negra, `pe` la caída de tono, `ev` el volumen, `at` lo satura.

## Alcance

Esta es una versión nativa y acotada para componer dentro de BYTE, ejecutada por la misma VM en hardware y WASM. Usa Q16.16, no un intérprete JavaScript. Las referencias JavaScript/Bytebeat sirven para traducir ideas; no se importan sus arrays, closures, buffers de delay ni programas completos sin adaptación. FUNC devuelve una señal mono que pasa por PAN y los efectos/buses existentes del instrumento.

Límites: 255 caracteres ASCII por pista, 32 bytes de tablas, seis locales, dos palabras de estado (compartidas entre state/ph/lp/hp; la librería, 16 más por voz), dos definiciones de helpers, cuatro niveles de llamadas, 64 instrucciones y profundidad acotada. Sin bucles libres, recursión ni asignación dinámica. Compilación fuera del callback; un error conserva el programa anterior. LIFE analiza copias del estado y no adelanta la voz real.

[Ejemplos de audio v0.11](https://juanjiant-bit.github.io/JIANT-BYTE/audio/v011/)
