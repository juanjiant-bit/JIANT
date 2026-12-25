# JIANT Studio · relay de MOTORES (Cloudflare Worker)

El Studio es una página estática: no puede guardar claves. Este Worker es el intermediario entre la página MOTORES y GitHub Actions.
Arranca la compilación del firmware sin los motores que el usuario sacó (`.github/workflows/engine-build.yml`), informa cómo va y le
pasa el paquete `.fwsc` al navegador.

## Puesta en marcha (una vez)

1. Creá una cuenta gratis en https://dash.cloudflare.com. Con el plan gratis alcanza: son 100.000 pedidos por día.
2. Creá un token de GitHub *fine-grained* en https://github.com/settings/personal-access-tokens/new
   - Repository access: solamente `juanjiant-bit/JIANT`
   - Permissions › Repository: **Actions: Read and write**, **Contents: Read** (Metadata: Read se agrega solo)
   - Vencimiento: el que prefieras (cuando vence, repetí el paso 4)
3. En una terminal, dentro de esta carpeta:
   ```
   npm install -g wrangler
   wrangler login
   wrangler deploy
   ```
   `wrangler deploy` imprime la dirección del Worker, por ejemplo `https://jiant-studio.TU-USUARIO.workers.dev`.
4. Guardá el token como secreto del Worker. Queda en Cloudflare y nunca en el repo:
   ```
   wrangler secret put GH_TOKEN
   ```
   (lo pega en la terminal, no en un archivo)
5. Pasame la dirección del paso 3: la pongo en `STUDIO_RELAY` (web/studio/studio.js y web/index_pkg.html) y publico.

## Qué hace

| Pedido | Respuesta |
| --- | --- |
| `POST /build {"off": ["WHEEL","ANIMAL"]}` | `{key, status: ready \| building \| busy}` |
| `GET /status/<key>` | `{key, status: ready \| building \| failed \| unknown}` |
| `GET /fw/<key>` | el paquete `.fwsc` (con CORS) |
| `GET /sizes` | lo que ocupa cada motor (la release `eng-sizes*` más nueva) |

La misma combinación de motores sobre la misma beta compila una sola vez: la clave sale de la beta (`web/PREVIEW`) y de los motores sacados.
Corren como máximo 3 compilaciones a la vez (`MAX_RUNNING`).
