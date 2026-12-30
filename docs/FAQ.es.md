# JIANT FM — Preguntas frecuentes

**Para JIANT FM V10.9.78 (beta) en el M-VAVE FM-1.** Son las preguntas que hicieron de verdad los testers, con la
respuesta que vale hoy. Tu versión: **MENU › SYSTEM › ABOUT**. Los nombres en **negrita** son los que muestra el
equipo.

> *English version: [FAQ.md](FAQ.md).* · ¿Recién empezás? [Tus primeros 10 minutos](FIRST-10-MINUTES.es.md) ·
> [Cheat sheet](cheatsheet-controls.pdf) · [Manual](MANUAL.es.md) · [Novedades](WHATS-NEW.es.md)

**Índice:** [Instalar y conectar](#instalar-y-conectar) · [Sonido y pistas](#sonido-y-pistas) ·
[Tocar en vivo](#tocar-en-vivo) · [Grabar, deshacer y canciones](#grabar-deshacer-y-canciones) ·
[CPU, cuelgues y errores](#cpu-cuelgues-y-errores) · [Firmware a medida y extras](#firmware-a-medida-y-extras) ·
[USB, MIDI y otros equipos](#usb-midi-y-otros-equipos) · [Reportar un problema](#reportar-un-problema)

---

## Instalar y conectar

**¿Qué necesito para instalar JIANT?**
Una compu con Chrome o Edge y un cable USB **de datos** enchufado directo al FM-1 (sin hub). Cerrá antes cualquier
otro programa MIDI. Abrí JIANT Studio, conectá e instalá. **Hacé un respaldo de tus proyectos antes de actualizar.**

**JIANT Studio no encuentra el FM-1 en el celular.**
En Android usá **Chrome** (no Samsung Internet ni Firefox) con un adaptador USB-C OTG, y permití MIDI cuando Chrome
lo pida. En iPhone no se puede: Safari no tiene Web MIDI, usá una compu. Si Studio sigue sin encontrarlo, muestra
entre **[corchetes]** los puertos MIDI que ve el navegador: mandá una captura de ese mensaje.

**La instalación se cortó a la mitad.**
No apagues el FM-1. Desenchufalo, volvé a enchufarlo y apretá el mismo botón. Si la pantalla queda negra, el
instalador puede volver a escribir **WL80UBOOT**. Si falla, apretá **COPY REPORT** y pegá el reporte en tu mensaje.

**Vengo de otro firmware a medida.**
Volvé primero al oficial V15 y después instalá JIANT.

## Sonido y pistas

**¿Dónde está el mixer de la batería?**
En una pista DRUM-X: **EDIT** y **SELECT** hasta **LEVELS** (KICK, SNARE, CLAP, HH CL) y **LEVELS 2** (HH OP, TOM,
RIM, BELL). Volvió en la V10.9.77.

**¿El KNOB 4 de GLO › MIXER puede ser el tempo en vez del filtro DJ?**
Sí: en **GLO › MIXER**, **OCT+** cambia el KNOB 4 entre **BPM** y **DJ FILTER**. Desde la V10.9.77 la elección se
recuerda al apagar.

**El LIST de presets salta entre pistas.**
Desde la V10.9.77 cada pista recuerda su propio **LIST** en PRESETS.

**Con QUANT OFF, CHORD me cambia la nota que toco.**
Desde la V10.9.77 la nota que tocás se queda, y el resto del acorde se arma en la escala.

**T5 y T6 no suenan.**
Estás en cuatro pistas: **GLO › SYSTEM › TRACKS 6**.

**Las perillas mueven M1–M4 en todas las páginas.**
Los macros quedaron enganchados: apretá **LFO** para soltarlos.

**SELECT no cambia el tempo.**
El tempo es **GLO + SELECT** (mantené GLO y girá SELECT).

**¿Dónde están MUTANT, DRONE CLAY, DRUM-R, ELÉCTRICA, SAMPLER?**
Son extras: armá un firmware con ellos en **JIANT Studio › ENGINES** (mirá
[Firmware a medida y extras](#firmware-a-medida-y-extras)). Un sonido hecho con un motor que tu firmware no tiene
suena como otro (MUTANT como el primero de ANALOG).

## Tocar en vivo

**Mantengo FX: algunas teclas se ven atenuadas y no hacen nada.**
Son los punch-ins de audio (REPEAT, REVERSE, FREEZE, TAPE STOP, PITCH, STRETCH), el extra **PERFORM FX** desde la
V10.9.77. Todo lo demás anda en cualquier firmware: los efectos de nota (D4–F5, como **B4 STUT 1/8**), **G#4 LOOP 3**,
los mutes en las teclas negras, **KNOB 1** el filtro DJ y **KNOB 2–4** los macros.

**No puedo mantener FX, una tecla y una perilla a la vez.**
Mantené **FX** hasta que aparezca su mapa y soltalo sin tocar nada: **[FX] LOCKED**. O prendé **MENU › SYSTEM › FX
LATCH**: una tecla prende su efecto, el siguiente toque lo apaga, y **FX + OCT−** apaga todo.

**Una nota no para.**
Con todo parado, mantené **PLAY** un segundo: **PANIC: ALL NOTES OFF** (también las colas del reverb, el delay y el
chorus).

## Grabar, deshacer y canciones

**Al mantener REC se dispara el UNDO sin querer.**
Apagalo: **MENU › SYSTEM › REC UNDO OFF**. El UNDO siempre está en **GLO + G4** (otra vez: rehacer).

**¿Cómo borro la secuencia de una pista ahora?**
**SEQ + F3** (CLEAR). Las teclas de la capa REC son de la canción: **C4** saca la última pasada, **D4** vacía la
canción.

**¿Cómo armo una canción?**
**SAVE + F3–B3** captura las partes A–D, **PLAY + F3–B3** toca una en el compás siguiente, **REC + F3–B3** suma
pasadas a la canción, **SAVE + D5** cambia lo que toca PLAY entre **THE PART** y **THE SONG**. Paso a paso:
[Tus primeros 10 minutos](FIRST-10-MINUTES.es.md).

**¿Se guardó mi música?**
Las partes y la canción se escriben solas un par de segundos después de parar; **SAVE + REC** (parado) guarda todo de
una (**ALL SAVED**). **Pará antes de apagar.** Lo que hace el generador es un **borrador**: quedatelo con
**SAVE + REC** y guardalo como proyecto.

**¿Puedo guardar en un pendrive?**
Todavía no. El almacenamiento USB con hub alimentado está en desarrollo (primero los respaldos).

## CPU, cuelgues y errores

**El FM-1 se colgó, o cruje, con muchas pistas.**
Algunos motores son pesados: ELÉCTRICA, WAVE, DRUM-R, MUTANT. **JIANT Studio › ENGINES** muestra la CPU de cada uno.
Probá **LOAD LITE** o **ECO**, menos voces (MONO, menos FM6) o menos pistas pesadas a la vez. **ABOUT › LATE / SHED**
te dice si se está quedando corto. DRUM-R colgaba el FM-1 antes de la V10.9.76: actualizá.

**Una pantalla de error con un código de dos letras (MA, IL, DZ, ST, PC, WR, MM, BU, WD).**
Primero actualizá a la última beta: muchos ya están arreglados (el MA-01 se reportó en la V10.8.82). Si vuelve a
pasar, sacá una foto, anotá qué estabas tocando y la versión, y reportalo.

## Firmware a medida y extras

**¿Dónde armo mi propio firmware?**
En **JIANT Studio › ENGINES**: marcá los motores y extras que querés, compilalo en la nube e instalalo desde ahí.
Sacar motores libera espacio y CPU (solo GEN son ~27 KB).

**Mi firmware a medida no conecta: Studio se queda en "Looking for the FM-1…".**
Instalá la beta normal y fijate si conecta. Después compilá de nuevo con menos extras. Si sigue fallando, contanos qué
motores y extras elegiste, si el FM-1 arranca, y tu dispositivo y navegador.

**¿El FM-1 puede grabar samples?**
Sí, con el extra **SAMPLER** (desde la V10.9.73): el motor 4 graba ocho slots desde la entrada o la mezcla y los
toca. Usa la mitad de la memoria del delay, así que en ese firmware el delay es más corto.

## USB, MIDI y otros equipos

**¿Puedo tocarlo con un teclado MIDI USB sin compu?**
Sí: el USB HOST lee teclados y controladores MIDI a través de un **hub alimentado**.

**¿Funciona con un mixer o controlador como el SMC, sin PC?**
Por USB HOST y un hub alimentado lee controladores USB-MIDI. El SMC todavía no se probó: si lo probás, contanos qué
pasa.

**Se corre contra el clock de otro equipo.**
Desde la V10.9.74 el FM-1 sigue el **Song Position Pointer**, así que se vuelve a alinear cuando el master lo manda
cada algunos compases.

## Reportar un problema

Contanos en un solo mensaje: la versión (**MENU › SYSTEM › ABOUT**), qué hiciste, qué esperabas y qué pasó, y una foto
o video si podés. Para un problema de instalación, sumá el texto de **COPY REPORT**. Para un cuelgue, el código de dos
letras.
