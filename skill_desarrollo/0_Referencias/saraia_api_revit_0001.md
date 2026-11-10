---
version: "0001"
---

# API de SaraIA en Revit (acceso privado)

Versión del documento: 0001

> **Privado.** Este archivo contiene el token de la API de control de SaraIA, que permite **ejecutar código dentro de Revit**. Está en `skill_desarrollo/`, excluida de Git (`.gitignore`). No lo copies a expedientes, informes, RAG, commits ni mensajes. Si se filtra, regenera el token en `%AppData%\Bibim\control_api.json` y actualiza este archivo.

## Acceso

| Revit | URL base | SaraIA |
|---|---|---|
| 2026 | `http://127.0.0.1:8757` | 1.2.0 (commit `0fe934f`), en `C:\Program Files\SaraIA Revit6\` |
| 2027 | `http://127.0.0.1:8758` | 1.2.0 con puerto por versión (commit `14260f8`), en `C:\Program Files\SaraIA Revit7\` |

- **Token** (el mismo para las dos versiones, porque comparten `%AppData%\Bibim\control_api.json`):
  `e8cc98f418ec469fad5ea5d333587c83`
- **Autenticación:** cabecera `Authorization: Bearer <token>`. En los GET también vale `?token=<token>`.
- **Comprobado el 2026-10-30:** las dos responden a la vez (`/status`: 2026 en el 8757 y 2027 en el 8758), con Cmcoordinator cargado en cada una.
- **Solo escucha en 127.0.0.1** (loopback), así que no es accesible desde la red.
- **Apagar la API:** `"enabled": false` en `control_api.json` y reiniciar Revit. En el mismo archivo se cambia el puerto (`port`; por versión, `ports`: {"2027": 8758}) o se regenera el token.

## Puntos de entrada

| Método | Ruta | Para qué |
|---|---|---|
| GET | `/status` | Documento y vista activos (úsalo siempre primero) |
| GET | `/context?tag=@levels` (`@view`, `@selection`, `@phases`, `@worksets`, `@family:<categoría>`, `@parameters:<categoría>`) | Datos reales del modelo como texto |
| POST | `/execute` | Compila y ejecuta C# dentro de Revit: `{"code": "...", "mode": "dryrun"\|"commit", "capture": true, "captureWidth": 1600}` |
| GET | `/view/image?width=1600` | PNG de la vista activa |
| POST | `/undo` | `{"count": N}`: deshace N pasos |

## Cómo usarla bien (comprobado el 2026-10-30)
1. **Antes de nada:** `GET /status`.
2. **Probar sin tocar el modelo:** `POST /execute` con `mode: "dryrun"` y `capture: true`. Revisa la imagen y aplica con `mode: "commit"` solo si está bien.
3. **Trabajos cortos:** cada llamada por debajo de 2,5 s. Si la respuesta avisa en `warnings` de que Revit quedó retenido, parte el trabajo en etapas.
4. **Detalles de la API de Revit que fallaron:**
   - en `NewFootPrintRoof`, el `ModelCurveArray` de salida tiene que ir creado de antes (`new ModelCurveArray()`);
   - en Revit en español, `@family:Walls` no encuentra nada: lista los tipos con `/execute`.
5. **Saltos de línea en cadenas de C#:** usa `Environment.NewLine`, no `"
"`, dentro del JSON.
6. **Un error sin trazas:** envuelve el código en `try { … } catch (Exception ex) { return ex.ToString(); }` para ver la línea exacta.

Ver también `0_Referencias/recordatorio_revit_0002.md` (instalación de SaraIA y de Cmcoordinator por versión de Revit).
