---
version: "0001"
fecha: "2026-10-26"
---
# API de diagramas del CDE (draw.io e Interactiva/GenUI)

Versión del documento: 0001

**Procedencia.** Documentación entregada por el usuario el 2026-10-26 y comprobada ese mismo día con `scripts/diagramas.py`. El token **no** está aquí: se guarda en la sección «API de diagramas» de [acceso.md](../../acceso.md), que es privado y está excluido de Git.

- **Proyecto:** 1-CMEDUCATIVA.
- **Base:** `https://cmproyectos.cmeducativa.es/projects/cmeducativa/almacenamiento/diagramas`.
- **Autenticación:** HTTP Basic con usuario `apikey` y el token como contraseña, o la cabecera `X-OpenProject-API-Key`. Formato JSON.
- **Diagrama de componentes (lookbook fuera del core):** `/1_DIAGRAMA_DESARROLLO/Componentes.drawio`.
  - Se abre en la vista web `https://cmproyectos.cmeducativa.es/projects/cmeducativa/almacenamiento/diagrama?ruta=%2F1_DIAGRAMA_DESARROLLO%2FComponentes.drawio`.

## Endpoints

| Método | Ruta | Uso | ¿Escribe? |
|---|---|---|---|
| GET | `/diagramas` | Listar los diagramas visibles | No |
| GET | `/diagramas/buscar?texto=` | Buscar por nombre (`texto`, mínimo 2 caracteres); con `contenido=true`, también por el texto de las formas | No |
| GET | `/diagramas/leer?ruta=` | XML, versión y revisión | No |
| POST | `/diagramas/crear` | Crear un diagrama | Sí |
| POST | `/diagramas/guardar` | Guardar XML con `{ruta, xml, revision}`. Crea una versión nueva. Si responde 409, releer y reaplicar | Sí |
| POST | `/diagramas/renombrar`, `/mover`, `/duplicar` | Organizar diagramas | Sí |
| POST | `/diagramas/borrar` | Mandar a la papelera (restaurable). **Solo si el usuario lo pide** | Sí, destructivo |
| GET | `/diagramas/versiones?ruta=` | Historial de versiones | No |
| POST | `/diagramas/versiones/restaurar` | Volver a una versión (crea una nueva) | Sí |
| GET | `/diagramas/carpeta` | Subcarpetas y diagramas | No |
| GET | `/diagramas/formato` | Guía del XML de draw.io | No |
| GET | `/diagramas/interfaz?ruta=` | Cajas Interactiva del diagrama: id (UI-1…), título y posición | No |
| POST | `/diagramas/interfaz` | Crear, cambiar o borrar una caja Interactiva (JSON del catálogo). Crea una versión nueva | Sí |
| GET | `/diagramas/interfaz/catalogo` | Catálogo de componentes de la Interfaz y guía. Copia versionada en [interfaz_catalogo_0001.json](interfaz_catalogo_0001.json) | No |

## Formato draw.io (resumen)

- **Estructura:** `<mxfile>` con una `<diagram name>` por página, y dentro `<mxGraphModel><root>`. Siempre lleva las celdas base `<mxCell id="0"/>` y `<mxCell id="1" parent="0"/>`.
- **Formas:** `vertex="1"` con `<mxGeometry x y width height as="geometry"/>`.
- **Conectores:** `edge="1"` con `source` y `target`.
- **Identificadores:** únicos por página; se dejan al menos 40 px entre formas.
- **Para modificar:** leer el diagrama, conservar los ids que ya existen y guardar con la revisión leída.
- **Cajas Interactiva:** **no** se escriben en el XML; se usa `POST interfaz`.

## Cajas Interactiva (GenUI)

**Spec.** Es JSON en formato json-render:

```json
{ "root": "clave", "elements": { "clave": { "type": "…", "props": {}, "children": [], "visible": {}, "on": {} } }, "state": {} }
```

**Componentes del catálogo (versión 1):**

| Componente | Para qué sirve |
|---|---|
| Tarjeta | Contenedor con título y subtítulo |
| Pila | Organiza los hijos en vertical u horizontal, con un espacio entre ellos |
| Texto | Texto con estilo título, normal o suave |
| Boton | Botón primario, secundario o de peligro, con el evento `press` |
| Tabla | Tabla definida por `columnas` y `filas` |
| Campo | Campo de texto, número, email o fecha; se enlaza con `$bindState` |
| Selector | Lista de opciones; se enlaza con `$bindState` |
| GraficoBarras | Gráfico de barras con evento `select` |
| GraficoPastel | Gráfico de pastel o anillo con evento `select` |
| Rotulo | Texto animado |
| CajaVacia | Caja sin contenido todavía |
| Iframe | Página https dentro de un sandbox |
| Html | HTML, CSS y JS libres, ejecutados aislados (en el lienzo se ven fijos) |

**Acciones:** `setState`, `pushState`, `removeState` y `alternar`.

**Valores dinámicos:** `$state`, `$template`, `$cond` y `$bindState`. Condiciones de `visible`: `eq`, `neq`, `gt`, `gte`, `lt`, `lte`, `not`, lista (y) y `$or`.

**Llamada:** `POST interfaz` con `{ ruta, spec, id?, pagina?, x?, y?, ancho?, alto?, revision? }`.

- Sin `id`, crea la siguiente caja UI-n.
- Con el `id` de una caja que ya existe, **la sustituye**.
- `nuevo_id` cambia el identificador.
- `{ruta, id, borrar: true}` la borra.

Cada llamada genera una versión del diagrama.

**El usuario** puede crear una CajaVacia (UI-n) con el botón «Interactiva» y pedir que se llene: se sustituye su spec con `POST interfaz` y su `id`.

## Reglas de uso del método

- **Lectura:** libre.
- **Crear cajas nuevas:** permitido cuando lo pide el encargo.
- **Sustituir una caja existente:** solo con autorización expresa del usuario para esa caja. `diagramas.py llenar-ui` exige `--autorizado`.
- **Borrar** una caja o un diagrama, **restaurar** versiones, **mover** o **renombrar**: solo si el usuario lo pide.
- **Registro:** cada escritura se anota en el expediente con la ruta, la caja (UI-n) y la versión y revisión resultantes.
