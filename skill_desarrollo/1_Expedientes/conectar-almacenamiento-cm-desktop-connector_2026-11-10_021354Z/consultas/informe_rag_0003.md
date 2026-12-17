---
version: "0003"
fecha: "2026-12-16"
---
# Informe RAG 0003 — Conectar el Almacenamiento con cm_desktop_connector

Versión del documento: 0003

## Consulta

- **Fecha:** 2026-11-10, hacia las 02:20 UTC.
- **Memoria:**
  - `GET /estado` → 200;
  - `engine.workspace` = `op_cmproyectos`, la memoria esperada.
- **Ruta:** `POST /buscar`, modo `mix`. Las cinco respuestas dieron 201, con unos 106 000–112 000 caracteres de contexto cada una.
- **Credencial:** el token de la sección RAG de `acceso.md`, pasado solo al proceso. No aparece en este expediente.

| # | Consulta |
|---|---|
| 1 | Almacenamiento por proyecto, cuotas por miembro y alumno, permisos por carpeta y acceso externo con token |
| 2 | Sincronizar archivos del almacenamiento con un cliente de escritorio Nextcloud WebDAV |
| 3 | Integración del CDE con Nextcloud: almacenamiento externo, enlaces y adjuntos |
| 4 | API para programas externos con token personal APITokens draw.io diagramas |
| 5 | Alumnos, docentes y proyectos por alumno en CMEDUCATIVA |

Del contexto se filtraron las entidades y relaciones relacionadas con almacenamiento, Nextcloud, WebDAV, cuotas, tokens, alumnos y papelera.

## Conocimiento recuperado que afecta a la propuesta

| Concepto o relación recuperada | Qué dice (extracto) | Uso en la propuesta |
|---|---|---|
| Almacenamiento | Módulo `plugins/almacenamiento`, el sistema de archivos del CDE: nodos, vínculos y ubicaciones de archivos, carpetas y adjuntos. | Confirma que es la fuente de verdad que tiene que ver el cliente. |
| Token Personal | Credencial nativa del núcleo. Se crea con `APITokens::CreateService`. El valor se muestra una sola vez y se revoca en `/my/access_token`. Generar otra no revoca las anteriores. | Credencial del cliente de escritorio. Revocable por el usuario. |
| HTTP Basic → Token de API | «El esquema HTTP Basic apikey:TOKEN utiliza el token de API como contraseña». Usado por la API v3, BCF, la subida nativa de documentos y la API de diagramas. | Mecanismo ya probado en el proyecto. El cliente de Nextcloud envía Basic: encaja. |
| X-OpenProject-API-Key | Cabecera alternativa con la clave de API. | No la usa el cliente de Nextcloud; se puede ignorar. |
| Token de API → `current_api_key_user` | El núcleo busca al usuario por el token cuando se cumplen sus condiciones de autenticación. | Hay que comprobar en código que funciona en rutas WebDAV, que no son `format: json`. Ver el informe local. |
| Página API de Diagramas | `almacenamiento/diagramas/api`: pestañas API, Swagger y ReDoc, dirección, token y «Copiar para la IA». Solo para quien tiene «Administrar el almacenamiento». | Precedente de página «conexión». La del cliente de escritorio no puede exigir Administrar: los alumnos no lo tienen. |
| Administrar el Almacenamiento | Gobierno del almacenamiento y nivel Administrar en todo; acceso a la API del submenú de draw.io. | Solo gobierna; los alumnos tendrán su nivel por carpeta. |
| Permisos de Carpeta | Niveles por usuario o grupo de Miembros. | Se traducen a los permisos WebDAV (`oc:permissions`). |
| Almacenamiento → Papelera | Lo borrado ocupa disco y cuenta en la cuota. | Un borrado desde el escritorio va a la papelera, como en el navegador. |
| AlmacenamientoChannel → Sincronización del Diagrama | Los avisos del canal no dicen qué cambió; los clientes agrupan 300 ms y vuelven a leer. | Precedente de aviso sin datos. Un cliente de escritorio puede usar el sondeo por `etag` o un canal de avisos. |
| Nextcloud → OpenProject; CDE → Nextcloud | El CDE ya integra un Nextcloud externo: compartidos OCS, enlaces de paquetes, «Carpeta sincronizada del proyecto» para IFC, `NextcloudMirrorJob` con WebDAV PUT. | Es otra vía distinta del Almacenamiento: allí los archivos viven en Nextcloud. La alternativa C de la solución parte de aquí. |
| Elementos no contabilizados | El cálculo de disco excluye, entre otros, las copias en Nextcloud. | Si se sincronizara contra un Nextcloud, esas copias no contarían en la cuota del CDE. |
| Proyecto Raíz | Encabeza un árbol y centraliza la configuración heredada. | La cuota del Almacenamiento la fija la raíz y la comparten hijos y nietos (confirmado en código, `Cuota`). |

## Vacíos: no recuperado con estas consultas

- **Ningún cliente de escritorio ni sincronización** de los archivos del Almacenamiento con un programa local.
- **La página `almacenamiento/conexion`** que indicó el usuario: ni su contrato ni sus reglas.
- **El modelo de alumnos:** no se recuperó cómo se organizan alumnos y proyectos en CMEDUCATIVA (proyecto por alumno, subproyectos de un curso, o miembros de un proyecto común). La entidad «Proyecto Visitado» menciona conversaciones y carpetas de cada usuario por proyecto, pero en otro módulo.
- **Ninguna regla sobre WebDAV** servido por el propio CDE. Solo aparece WebDAV como cliente, hacia Nextcloud.

## Coincidencias y discrepancias

| Tema | Memoria | Código local (`main`, `a6a6124`) | Resultado |
|---|---|---|---|
| Autenticación externa | Token personal y Basic `apikey` | Igual (`AlmacenamientoDiagramasConexionController#token`, `instruccion`) | Coincide |
| Página de conexión | Solo la de diagramas | Solo `almacenamiento/diagramas/api`; no hay ruta `almacenamiento/conexion` | Coincide con el código de GitHub. Producción sí responde en `/almacenamiento/conexion` (302 al inicio de sesión, no 404): ver el informe local. |
| Cuota | Relacionada con el disco requerido | Por raíz, compartida en el árbol, más la personal por miembro | El código es más preciso. |

## Qué cambia en el plan gracias al RAG

- **Credencial:** se usa el token personal con Basic, ya consolidado. No se inventa otra.
- **Sin precedente que imitar:** la conexión de escritorio no tiene precedente en la memoria. La solución debe documentarse como regla nueva al cerrar el desarrollo.
- **Pendiente de verificar en código y con el usuario:**
  - el contenido real de la página `conexion` de producción;
  - el modelo de alumnos y proyectos.

## Consulta del 2026-12-16 (fase 2: escribir desde el escritorio)

- **Fecha:** 2026-12-16, hacia las 17:30 UTC.
- **Memoria:**
  - `GET /estado` → 200, `engine.workspace` = `op_cmproyectos` (BIMNEMO 1.5.13);
  - 548 documentos: 547 procesados y 1 fallido («El proveedor de IA tardó demasiado en contestar»).
- **Credencial:** el token de la sección RAG de `acceso.md`, pasado solo al proceso. No aparece en este expediente.
- **Ruta:** `POST /buscar`, modo `mix`.

| # | Consulta | Resultado |
|---|---|---|
| 1 | Pasarela del escritorio CM Desktop Connector fase 2: subir, PUT, MKCOL, MOVE, DELETE, permisos, `oc:permissions` | 201, `context` vacío |
| 2 | Permisos por carpeta, niveles, matriz, cargar, editar, descargar; escritorio; sincronizar | 201, vacío |
| 3 | Versiones de archivo, nueva versión, papelera, cuota del proyecto, 507, 413 | 201, vacío |
| 4 | Mover entre proyectos: copiar y papelera, decisión | 201, vacío |
| 5 | Conflictos de sincronización, `etag`, `If-Match`, copia de conflicto en el escritorio | 201, vacío |
| 6 | Reintento: la consulta 2 del 2026-11-10 tal cual («Sincronizar archivos del almacenamiento con un cliente de escritorio Nextcloud WebDAV»), que entonces dio unos 110 000 caracteres | 201, vacío |
| 7 | Reintento corto: «permisos de carpeta» | 201, vacío |

**Resultado:** la búsqueda no devolvió contexto con estas consultas. La memoria tiene los documentos procesados, y la misma consulta de noviembre devolvía contexto: el fallo parece de la recuperación, no de la memoria. No se puede afirmar más. Se hicieron dos reintentos y se paró ahí, como pide el método. **No se recuperó conocimiento** y no se puede afirmar que la memoria no contenga reglas sobre esto.

**Fichas candidatas por su nombre** (`GET /archivos`, solo para identificarlas; el listado no recupera su contenido):
- `matriz-de-permisos-del-almacenamiento_0001.md`
- `permisos-por-carpeta-del-almacenamiento_0001.md`
- `versiones-y-papelera-del-almacenamiento_0003.md`
- `copia-a-la-papelera-la-hace-el-sistema_0001.md`
- `inc-borrar-sin-permiso-desaparece-solo-en-local_0001.md`
- `almacenamiento-nivel-base-desde-roles-y-permisos_0004.md`

Su nombre coincide con temas de la fase 2. Eso no prueba que sean pertinentes.

**Qué cambia en el plan (versión 0003):** el usuario ordenó el 2026-12-16 «no me toques la memoria RAG». El paso RAG queda **omitido por orden del usuario**: no se repiten las consultas ni se consulta la memoria en este expediente mientras el usuario no lo pida. La solución 0007 se apoya solo en el código de producción y en el del cliente. Las consultas anteriores fueron de solo lectura (`/estado`, `/buscar`, `/archivos`); no se escribió nada en la memoria.
