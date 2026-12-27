# SAMPLER en JIANT FM (desde JIANT EAR beta128)

Pedido del dueño (2026-12-27): "la idea es sumar posibilidades dentro del firmware que antes eran imposibles y una de
ellas es sampling"; "sí, quiero grabar samples". Fuente: JIANT EAR beta128 (rama `ear/beta119`, `a5de95d`; ZIP en el
Drive del dueño), código suyo, GPL-3.0 como JIANT FM.

## Qué se trae (elegido por el dueño): SAMPLE, DRUM-S, GRAIN, y grabar

- `smp.c`: los dos formatos (mu-law 8 bits, IMA-ADPCM en bloques de 32), `srd_at` / `srd_lerp`, `smp_get`; los
  samples guardados suenan en el lugar, desde la flash (ventana XIP), sin RAM.
- `smp_rec` + `smp_bank.c`: grabar desde IN (la entrada), MST (resampleo) o una pista, a compás, a la RAM (el arena);
  SAVE lo escribe al banco de la flash (parado: el audio calla mientras borra un sector).
- `eng_sample.c`: ONE GATE LOOP PING REV SLICE SCRUB TAPE; TRIG (ratchet, round robin, VEL, CHANCE...); FEEDBK, TONE,
  DESTROY, REC.
- `eng_drums.c` (DRUM-S): el kit de 8 samples con SYNTH por sonido (sobre las voces de DRUM-X).
- `eng_grain.c`: granular sobre un slot, y LIVE (el anillo de la entrada).
- Carga desde Studio › SAMPLE PACKS (hoy van a EAR): el mismo protocolo del editor, escrito al banco.

## La RAM para grabar

La RAM de JIANT FM está llena. Como en EAR, en los firmwares con SAMPLER el delay usa la mitad de su línea (32 KB en vez
de 64 KB) y la otra mitad es el arena: ~1,5 s mu-law a 22 kHz, ~2,4 s ADPCM por toma antes de guardar. El delay llega a
0,37 s a velocidad completa, 0,74 s a la mitad, 1,49 s a un cuarto (antes el doble). Sin SAMPLER, todo igual.

## Dónde se guardan (Studio lo elige al armar el firmware, solo en los que suman SAMPLER)

| Opción | Banco | Cuánto entra | Qué se pierde |
| --- | --- | --- | --- |
| Canciones 5 y 6 | 64 KB | ~3 s mu-law a 22 kHz, ~5 s ADPCM | 2 de las 6 canciones |
| Canciones 3 a 6 | 128 KB | ~6 s, ~10 s ADPCM | 4 canciones |
| Wavetables propias | 32 KB | ~1,5 s, ~2,5 s ADPCM | las 6 tablas propias de WAVE |

Con la opción de wavetables, el dueño quiere un modo sintetizador que use pedacitos de los samples como tablas, con
modulación (en lugar de las tablas propias que se van).

## Etapas

1. `FELUCCA_SAMPLER` (extra de Studio, como DRUM-R): `smp.c` + SAMPLE con REC, el banco en las canciones 5 y 6, sin
   samples de fábrica en la imagen. Tests en la compu; tamaño y RAM en la nube.
2. Carga desde Studio (protocolo de EAR) y la elección del lugar del banco.
3. DRUM-S y GRAIN (con LIVE).
4. El modo de tablas con pedacitos de samples (si se eligen las wavetables).
