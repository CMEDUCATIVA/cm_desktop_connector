---
version: "0001"
fecha: "2026-10-26"
---
# Inventario · Verificación y clasificación de componentes de referencia

Versión del documento: 0001

Herramienta reutilizable de `skill_componente`. Genera el **Anexo B** del skill: componentes de 16 bibliotecas externas, clasificados por tipo y con sus enlaces verificados.

| Elemento | Valor |
|---|---|
| Python | 3.14, `C:/Python314/python.exe`, solo biblioteca estándar; ejecutar con `-I` |
| Node y Playwright | Node 24.11 (`C:/Program Files/nodejs/node.exe`) y `playwright-core` 1.63.0 desde la caché npm `%LOCALAPPDATA%/npm-cache/_npx/e41f203b7505f1fb/node_modules` (`NODE_PATH`) |
| Navegador | Chrome del sistema, `C:/Program Files/Google/Chrome/Application/chrome.exe`, sin ventana |
| Datos vigentes | `datos/catalogo_componentes_0001.json`: 1326 enlaces, 84 tipos, generado el 2026-10-26 22:34 UTC. También `datos/verificadas.json`, `datos/demos*.json`, `datos/sitemaps.json` y `datos/indices.json` |

## Cadena de regeneración

Ejecutar los pasos con una carpeta de trabajo temporal `<w>`. Para conservar el último resultado de las demos, copiar antes a `<w>` los `demos*.json` de `datos/`, porque `clasificar.py` los lee de esa carpeta.

| Paso | Orden | Qué hace |
|---|---|---|
| 1 | `python -I scripts/sitemaps.py <w>/sitemaps.json` | Lee los sitemaps oficiales (12 bibliotecas) |
| 2 | `python -I scripts/indices.py <w>/indices.json` | Extrae los enlaces de los índices oficiales (Kibo, coss y Origin, Flowbite, Radix, MUI) |
| 3 | `python -I scripts/verificar.py <w>` | Verifica por HTTP (200, mismo dominio, título o h1 del componente) y genera `verificadas.json` |
| 4 | `python -I scripts/clasificar.py <w> <w>/borrador.md <w>/catalogo_componentes_NNNN.json` | Clasifica por tipo. `borrador.md` es temporal y no se conserva |
| 5 | `node scripts/demo_check.js <w>/catalogo_componentes_NNNN.json <w>/demos.json <w>/capturas` | Comprueba las demos en Chrome. Repetir con `ONLY=<lista.json>` y `DEEP=1` para las que fallen (iframes y scroll), y revisar a mano con captura |
| 6 | Repetir el paso 4 | Incorpora el resultado de las demos y de las notas (`DEMO_NOTE` en `clasificar.py`) |
| 7 | `python -I scripts/actualizar_skill.py <w>/catalogo_componentes_NNNN.json skill_desarrollo/skill_componente_NNNN.md` | Reescribe el Anexo B con su **índice de líneas**: cada tipo con sus palabras clave y el rango exacto de su tabla, comprobado por el script. También actualiza en el procedimiento la línea donde termina el índice. Si el contenido cambia, se versiona el skill |

Al terminar, se copian los JSON a `datos/` con la versión siguiente y se actualiza este inventario a `inventario_0002.md`.

**Enlaces rotos.** Un enlace que falle se marca como «✘ falla» en el Anexo B y se informa al usuario para buscar un reemplazo open source. No se elimina en silencio.

**Taxonomía.** Está en `T` de `clasificar.py`. Lo que no encaja va a «Animación y efectos». Las páginas que no son componentes se excluyen en `NOT_COMPONENT`.
