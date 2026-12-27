# Motores como módulos (diseño, V10.9.67+)

Objetivo (Juan, 2026-12-25): que los motores se carguen desde JIANT Studio como un sample pack. El firmware es un marco fijo
y cada motor es un dato que se graba en la flash. Hay que llegar de a poco y **sin gastar más CPU que hoy**, porque un
proyecto grande ya la tiene al límite.

## Qué cuesta la CPU hoy (lo que manda el diseño)

`tests/cpu_lines_test.py` modela el bloque del FM-1 a partir de las **líneas de 32 bytes de la flash** que lee el sonido.
Cada línea que no está en la caché cuesta unos 1,25 µs, y la caché de 32 KiB la comparten los dos núcleos y la UI. Las
instrucciones pesan mucho menos. El render de cada motor **ya corre desde la flash (XIP)**. En RAM están solo
`voice_block`, la matriz, el filtro de la parte, los buses y los efectos (`tools/build.py HOT_FNS`).

Conclusión: un motor que corre desde otra zona de la misma flash cuesta lo mismo que hoy, si se cumplen dos cosas:

1. **Que no haya ninguna indirección nueva en el camino caliente.** El render se llama por `ENGINES[e]->render`, igual
   que ahora. Las funciones del firmware que el módulo usa (filtros, tablas, `lofi_float`...) se llaman **directo**: el
   módulo se enlaza contra el `.elf` de esa misma compilación (`ld --just-symbols`) y no hay tabla de saltos.
2. **Que el código del módulo quede junto.** Puede ganar CPU: hoy el código de un motor está repartido por el layout. En
   un módulo queda contiguo, toca menos líneas distintas y se pisa menos con los demás.

Cada paso se mide con el modelo de líneas en el host y con CPU TEST en el FM-1 antes de seguir. Si un paso gasta más,
no avanza.

## Formato de un módulo

```
offset 0   magic "JENG", abi (u16), engine number (u8), slot (u8)
           build_id (u32: el commit de la compilación del firmware a la que pertenece)
           size, crc32 de todo lo que sigue
           engine_t (el mismo struct de core.h, con punteros absolutos al propio módulo)
           código y constantes del motor (.text/.rodata del eng_X.c, nada de .data ni .bss)
```

- **Enlazado a dirección fija**: cada lugar `k` de la zona de módulos tiene una dirección XIP conocida. CI enlaza cada
  motor para cada lugar, así que no hay que reubicar nada en el arranque ni pagar costo por correr el código desde ahí.
- **Atado a la compilación**: el `build_id` tiene que coincidir con el del firmware instalado. CI vuelve a armar todos
  los módulos en cada beta y en cada versión pública, porque las direcciones de las funciones del firmware cambian.
- **RAM**: el módulo no trae RAM propia. El estado por voz va en la `union` de voz que ya existe (su tamaño es el
  máximo). Los motores con tablas en el pool (WAVE, FM6...) quedan para el final, cuando el firmware reserve el pool
  por lugar.

## En el firmware

- **Zona de módulos**: N lugares (empezar con 1 de 16 KiB, apuntar a 4) sacados de la memoria de proyectos y samples
  (`FL_DATA_*`). Hay que decidir con Juan cuánto lugar de samples se resigna.
- **Arranque**: se recorre cada lugar y se valida magic, abi, build_id y crc. Si sale bien, `ENGINES[n] = &modulo->eng`;
  si no, `ENG_GONE`, cuyos sonidos suenan con `ENGI_FALLBACK`, como en V10.9.66.
- **Grabar**: Studio escribe el lugar por USB con el mismo camino que los samples (borrado por sector, escritura, CRC),
  con la música parada. Al terminar se reinicia el motor, no el FM-1.

## Etapas

0. **Medir** (sin tocar el FM-1). Con el modelo de líneas, sacar cuántas líneas distintas toca cada motor por bloque y
   cuántas tocaría su código si estuviera contiguo. Así sabemos qué motores ganan y cuáles pierden.
1. **Un módulo, PHASE** (2,2 KB, sin tablas propias). Se arma en CI y se graba a mano por la consola de Studio. Comparar
   CPU TEST contra la beta con PHASE adentro.
2. **Studio › MOTORES** pasa de "compilar mi firmware" a "lugares": arrastrás un motor a un lugar y se graba en segundos.
3. **Ir sacando motores de la base** de a uno, medidos. El marco queda con ANALOG y DRUM-X, y el resto en módulos.
4. **Pool por lugar** para WAVE y FM6, y motores nuevos y más pesados que no entran hoy.

La compilación a pedido de V10.9.66 sigue funcionando mientras tanto.

## Pendiente: el idioma de la pantalla (pedido de usuarios, 2026-12-26)

Que al armar el firmware en Studio se pueda elegir el idioma de los textos del FM-1 (castellano además de inglés), como
hoy se eligen los motores. Lo pidió un usuario de México en YouTube y hay mucha gente de habla hispana usando JIANT.

- **Un idioma por compilación**: la flash no tiene lugar para los dos. El armador compila con `FELUCCA_LANG=es` y los
  textos salen de una tabla por idioma (los nombres de parámetros, menús, avisos y la ayuda de pantalla).
- **Anchos**: muchos nombres entran justo en sus columnas de 240×240. Cada texto en castellano lleva su ancho máximo y
  un test que lo mide con la fuente del firmware (como ui_test con los nombres de DRUM-R y ELÉCTRICA).
- **Qué no se traduce**: nombres de motores y de sonidos (DRUM-R, ELÉCTRICA, presets) y lo que ya es un nombre propio.
- **Primer paso**: juntar todos los textos visibles del firmware en un solo archivo y medir cuántos bytes ocupa la tabla.

### Paso 1 hecho (2026-12-26): `tools/lang/collect.py` → `tools/lang/strings_en.tsv`

- **Frases** (avisos, menús, ayudas: lo que hay que traducir): ~535 textos distintos, **~7,3 KB**.
- **Etiquetas cortas** (DECAY, LFO, POLY, CUTOFF...): ~1400 textos, ~9,2 KB. En castellano se usan igual: quedan en
  inglés salvo las que sean palabras comunes (STOP, SAVE, YES/NO...), a elegir a mano.
- **Nombres** (sonidos, presets, motores): ~520, no se traducen.
- Un firmware en castellano cambia la tabla de frases por la suya: el castellano sale ~20–30 % más largo, así que
  suma **~1,5–2,5 KB** de flash. Entra sacando un motor chico, o con lo que libere el editor de firmware.
- La clasificación es automática (por archivo y forma del texto): falta revisarla a mano antes de traducir.
