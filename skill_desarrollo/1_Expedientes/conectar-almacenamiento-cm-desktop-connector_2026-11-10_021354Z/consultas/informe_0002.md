---
version: "0002"
fecha: "2026-11-10"
---
# Informe 0002 — Conectar el Almacenamiento con cm_desktop_connector

Versión del documento: 0002

**Modo:** solo análisis. No se ha modificado nada del producto ni de los servidores.

## 1. Fuentes revisadas

| Fuente | Versión | Cómo |
|---|---|---|
| Cliente `D:\cm_desktop_connector` | Nextcloud Desktop 35.0.50 («35.1.0 alpha», `VERSION.cmake:8-13`). Sin Git. `AGENTS.md` y `README.md` son los originales de Nextcloud, sin cambios propios. | Lectura del código. Inventario hecho por un agente; dos puntos clave comprobados a mano. |
| Módulo `plugins/almacenamiento` | `main` de `CMEDUCATIVA/cmproyectosbim`, commit `a6a6124` («release: 2026.11.2», 2026-11-09) | Clon de solo lectura en una carpeta temporal |
| Producción `cmproyectos.cmeducativa.es` (192.168.1.50) | `main` `a6a61248` más cambios sin commit | Peticiones GET sin sesión. El `rails runner` fue bloqueado y no se reintentó. Después, el usuario dio el acceso SSH: lectura del código (cat, git diff, git status), sin cambiar nada. |

## 2. Lo que pide el usuario

Que el cliente de escritorio (`cm_desktop_connector`) sincronice los archivos del módulo Almacenamiento del CDE, teniendo en cuenta que **cada alumno y cada proyecto tiene su propio almacenamiento**.

## 3. El servidor: qué ofrece hoy el Almacenamiento

### 3.1 Datos

- **Almacenamiento por proyecto, sin herencia:** «Cada proyecto tiene su propio almacenamiento: nada se hereda ni se comparte con el padre ni con los subproyectos» (`README.md:13`).
- **Nodos** (`almacenamiento_nodos`, modelo `Almacenamiento::Nodo`, `app/models/almacenamiento/nodo.rb`):
  - **identidad:** `project_id` + `ruta`, única entre los vivos;
  - **tipo:** `carpeta` o `archivo`;
  - **tamaño:** `tamano`; en las carpetas, la suma de su contenido, mantenida por triggers (`TamanosDeCarpetas`, migración `20261027041500`);
  - **quién y cuándo:** `updated_at`, `modificado_por`;
  - **versión vigente:** `version_actual`.
- **Contenido:** cada subida es una `VersionArchivo`, y el fichero es un **adjunto del CDE** (disco, o S3 si se configura).
- **Papelera:** borrar lleva a la papelera (`eliminado_en`, `default_scope` de lo vivo). Se purga a los 30 días.
- **`etag` actual:**
  - en un archivo, `etag = version_actual_id` (`nodo.rb`, `a_explorador`);
  - **las carpetas no tienen `etag`**.
- **Identificador:** `id` del nodo (`a_explorador` lo da como `id`).
- **Zonas especiales:** `/Por ubicar` (adjuntos de los módulos) y `/Subproyectos` (lo de los hijos, en solo lectura) (`app/services/almacenamiento/rutas.rb`). Hay además carpetas del sistema («WhatsApp»), de solo lectura.
- **Validación de rutas:** absolutas, sin `.` ni `..`, sin `\` ni caracteres de control, nombres de hasta 255, Unicode NFC (`Rutas.normalizar`).

### 3.2 Permisos

Cálculo en `app/services/almacenamiento/acceso.rb` y `README.md:302-331`:

- **Quién gobierna** (Administrar en todo):
  - el administrador del sistema;
  - quien tiene «Administrar el almacenamiento» en el proyecto;
  - quien tiene «Administrar el almacenamiento de los subproyectos» en un antecesor.
- **Los demás, solo si son miembros del proyecto:** un nivel por carpeta, heredado de la carpeta más cercana hacia arriba. Con varios (la persona y sus grupos), vale el mayor.
- **Niveles:** `sin_acceso`, Ver, Descargar, Revisar, Cargar, Editar, Administrar.
- **Matriz de acciones:** cada acción se comprueba con la matriz (`Almacenamiento::Matriz`) mediante `Acceso#puede_accion?` / `exigir!`.
- **«Ver» no descarga:** solo deja verlo en el visor. Esto choca con sincronizar, que necesita descargar el contenido.

### 3.3 Cuotas

Fuente: `app/services/almacenamiento/cuota.rb`.

- **La cuota es del árbol:** la fija la raíz y la comparten hijos y nietos. Por defecto, el ajuste `cuota_proyecto_gb`.
- **Lo usado incluye:** los adjuntos de todos los módulos y la papelera.
- **Cuota personal por miembro en el árbol:** `CuotaMiembro`, columna «Cuota» de Miembros.
- **El servidor la hace cumplir** en cualquier subida.

### 3.4 API actual

- **La del explorador** (`/projects/:id/almacenamiento/api/…`, `AlmacenamientoDatosController`):
  - JSON con **sesión del navegador y token CSRF** (`README.md:39`);
  - errores 401, 403, 404, 409, 413 y 422;
  - no sirve tal cual a un programa de escritorio.
- **Acceso externo con token** (precedente: API de diagramas, `AlmacenamientoDiagramasConexionController`):
  - el token personal se crea con `APITokens::CreateService`;
  - se usa con HTTP Basic `apikey:TOKEN` o con la cabecera `X-OpenProject-API-Key`;
  - la página solo es para quien gobierna (`solo_quien_gobierna`);
  - **límite del núcleo:** solo acepta la clave de API cuando `params[:format] == "json"` (comentario en `config/routes.rb:54`, `api_request?`). Una ruta WebDAV tendría que validar el token por su cuenta.
- **Tiempo real:** `AlmacenamientoChannel` (ActionCable, por proyecto) avisa de cambios sin decir cuáles.

### 3.5 La página `almacenamiento/conexion`: la «API del Almacenamiento para la IA» (UI-64), solo en producción

**Dónde está:**
- En GitHub no existe: no está en `main`, ni en ninguna rama, ni en ningún commit.
- Está en producción (192.168.1.50, `/opt/openproject`, rama `main` en `a6a61248`) **sin commit**. Se leyó por SSH en solo lectura, con el acceso que dio el usuario.
- Ficheros modificados el 2026-11-10 hacia las 01:36:
  - nuevos: `almacenamiento_conexion_controller.rb`, `almacenamiento_archivos_controller.rb`, `concerns/almacenamiento_clave_externa.rb`, `services/almacenamiento/llamadas.rb`, `views/almacenamiento_conexion/`, `api_ia.js/css` y `api_ia.*.yml`;
  - modificados: `routes.rb` (+42), `permisos.rb`, `operaciones.rb`, `menu.rb`, `_menu.html.erb` y `engine.rb`.

**Qué hace:**
- **Página «API»** (`/projects/:id/almacenamiento/conexion`, en el submenú bajo «Archivos eliminados»):
  - la dirección base y un generador de token personal (`APITokens::CreateService`);
  - «Copiar para la IA», con las llamadas de `Almacenamiento::Llamadas`;
  - la documentación va en `/api/docs` del núcleo, sección «Almacenamiento (CDE)».
- **Llamadas** en `/projects/:id/almacenamiento/archivos/…` (`AlmacenamientoArchivosController`):

  | Grupo | Llamadas |
  |---|---|
  | Leer | `listar`, `estado` (con `revision`), `buscar`, `descargar` (cabecera `X-Almacenamiento-Revision`), `pdf`, `uso` |
  | Crear y editar | `carpetas`, `subir` (multipart, `conflicto` replace/keep-both, 413 sin cuota), `nuevo`, `PUT contenido` (texto, con `revision`; 409 si cambió), `copia_office` |
  | Cambiar | `conflictos`, `PATCH elemento`, `mover` / `copiar` (**por la cola, 202 con tarea**), `DELETE elementos` (a la papelera) |
  | Versiones, papelera y vínculos | `versiones`, `versiones/restaurar`, `actividades`, `papelera`, `papelera/restaurar`, `vinculos`, `vincular`, `desvincular` |
  | Tareas | `tareas`, `tareas/:id/cancelar` |

  **Fuera de la API** (solo en pantalla): eliminar del todo, vaciar la papelera, eliminar versiones y cambiar permisos.
- **Autenticación** (`AlmacenamientoClaveExterna`):
  - cabecera `X-OpenProject-API-Key` o Basic con **usuario `apikey`** y el token de contraseña;
  - con clave válida no se comprueba el CSRF;
  - la sesión del navegador también vale;
  - lo cambiado queda en la actividad con origen «api»;
  - mismo truco de `defaults: { format: "json" }` para que el núcleo acepte la clave.
- **Quién puede** (`Permisos.usa_api?`): el administrador global, quien gobierna el almacenamiento del proyecto, o un rol con el **permiso nuevo «Usar la API del Almacenamiento»** (`almacenamiento_usar_api`). Lo de cada carpeta lo siguen decidiendo sus niveles. **Un alumno sin ese permiso de rol no puede usarla.**
- **Reutiliza los mismos servicios que el explorador:** `Vista`, `Operaciones` (con `guardar_texto` nuevo), `Busqueda`, `Versiones`, `Papelera`, `Cola` y `Vinculos`.

**Riesgo:**
- Producción tiene en total **40 ficheros modificados y 11 nuevos sin commit**.
- `deploy/native/desplegar.sh:269` ejecuta `checkout -- .`. La próxima actualización de producción los perdería si no se suben antes a GitHub.
- No se ha tocado nada: es de otra sesión y queda avisado al usuario.

**Peticiones sin sesión:**

| Ruta | Respuesta |
|---|---|
| `/projects/cmproyectos/almacenamiento/conexion` | 302 al inicio de sesión |
| `/projects/cmproyectos/almacenamiento/diagramas/api` | 302 al inicio de sesión |
| ruta inventada | 404 |

### 3.6 Rutas al estilo Nextcloud en producción

`/status.php`, `/index.php/204`, `/index.php/login/v2`, `/ocs/v1.php/cloud/capabilities` y `/remote.php/dav/files/x/` → **404**. No hay nada que choque, pero conviene montarlas bajo una subruta (ver la solución).

## 4. El cliente: qué espera del servidor

Resumen del inventario. Se marca lo **obligatorio** para una sincronización mínima.

| # | Petición | Requisito | Fuente |
|---|---|---|---|
| 1 | `GET <base>/index.php/204` | **Obligatorio** no redirigir. 204 o 404 valen. | `networkjobs.cpp:720-724`; `connectionvalidator.cpp:115-121` |
| 2 | `GET <base>/status.php` | **Obligatorio.** 200, JSON con la clave `installed`. `maintenance` para el modo mantenimiento. `version` ≥ 20, o las carpetas quedan en pausa; recomendable `"28.0.4.0"`. | `networkjobs.cpp:578-707`; `folderman.cpp:1301-1313` |
| 3 | Autenticación | **Obligatorio** uno de dos caminos (ver el cuadro siguiente). OAuth2 ya no existe. | `networkjobs.cpp:1173-1248`; `flow2auth.cpp`; `credentialsfactory.cpp:20-34` |
| 4 | `GET ocs/v1.php/cloud/user?format=json` | `ocs.meta.statuscode` 100; `data.id` es el usuario del WebDAV; también `display-name` y `quota`. | `userinfo.cpp:92-112`; `account.cpp:149-151` |
| 5 | `GET ocs/v1.php/cloud/capabilities?format=json` | Si falla, sigue con todo apagado. Conviene: `dav.chunking:"1.0"`, `checksums.supportedTypes`, `files_sharing.api_enabled:false`. | `capabilities.cpp`; `connectionvalidator.cpp:270-291` |
| 6 | `PROPFIND <base>/remote.php/dav/files/<id>/` | **Obligatorio.** Ver el contrato WebDAV abajo. | `networkjobs.cpp:335-567`; `discoveryphase.cpp:502-619` |
| 7 | Detección de cambios | **Obligatorio.** Cada 30 s, `PROPFIND Depth:0` del `getetag` de la raíz de cada carpeta sincronizada. Una subcarpeta solo se vuelve a listar si cambió su `etag`. **El `etag` de una carpeta debe cambiar cuando cambia cualquier cosa debajo, a cualquier profundidad.** | `folder.cpp:412-451` (comprobado: `:431`); `discovery.cpp:367,1173,1382,1880`; `configfile.cpp:44` |
| 8 | Escritura | **Obligatorio:** PUT, GET con Range, MKCOL, MOVE y DELETE. **Recomendado:** subida por trozos v2 en `remote.php/dav/uploads/<id>/<transferId>/`. Sin trozos v2, los archivos de más de 100 MiB usan los trozos antiguos (v1). | `propagateuploadng.cpp`; `propagateuploadv1.cpp`; `propagateremote*.cpp` |
| 9 | Opcional | Push (`notify_push`), notificaciones, actividad, compartir, E2EE y bloqueo de archivos se activan por capacidades. Sin ellas, el cliente se apaña. Ojo: con capacidades vacías sondea las notificaciones igualmente. | `account.cpp:361-375`; `notificationhandler.cpp:41-50` |

**Los dos caminos de autenticación (fila 3):**
- **Login Flow v2:**
  1. `POST /index.php/login/v2` devuelve `poll.token`, `poll.endpoint` y `login`.
  2. El cliente abre `login` en el navegador.
  3. Sondea el `poll.endpoint` cada 3 s hasta recibir `server`, `loginName` y `appPassword`.
- **Basic:** un `GET <base>` que responde 401 con `WWW-Authenticate: Basic`.

En los dos casos, cada petición lleva después `Authorization: Basic usuario:contraseña`.

**Contrato WebDAV (filas 6 y 8):**
- **Listado (PROPFIND):**
  - respuesta 207 con `Content-Type: application/xml; charset=utf-8`;
  - primero la propia carpeta;
  - todos los `href` bajo la ruta pedida.
- **Cada entrada necesita** `getetag`, `oc:id` (estable aunque se mueva), `oc:permissions` (letras `GWDNVCK…`), `getcontentlength` en los archivos, `getlastmodified` (RFC 2822 GMT) y `resourcetype`. Si falta alguno, el cliente marca la entrada «no accesible» (`discovery.cpp:849`, comprobado).
- **Respuestas a las escrituras:**
  - `ETag` en PUT, GET y MOVE;
  - `OC-FileID` en PUT, MKCOL y en el MOVE final de los trozos;
  - aceptar `X-OC-Mtime` (fecha de modificación) y `OC-Checksum`;
  - responder 412 cuando `If-Match` o `If` no coincide, y 507 sin cuota.

**Otros detalles del cliente:**
- **Varias carpetas por cuenta:** sí. Cada conexión tiene su carpeta local y su ruta remota. Las rutas remotas no pueden solaparse ni ser una padre de otra (`folderwizard.cpp:536-557`).
- **Varias cuentas:** sí, salvo que se compile con `ENFORCE_SINGLE_ACCOUNT`.
- **Marca propia:**
  - nombres y GUID en `NEXTCLOUD.cmake`, iconos en `theme/`;
  - servidor fijo con `APPLICATION_SERVER_URL` + `APPLICATION_SERVER_URL_ENFORCE` (`NEXTCLOUD.cmake:82-83`, comprobado);
  - alta sin asistente: `--serverurl --userid --apppassword --remotedirpath --localdirpath --isvfsenabled`.
  - **La dirección del servidor admite subruta:** `status.php`, `remote.php`, etc. se piden relativos a ella.
- **Compilación en Windows:** Qt 6 ≥ 6.10 con KDE Craft (`craftmaster.ini`: Qt 6.11.2, MSVC 2022, NSIS). Archivos bajo demanda con CfAPI y extensiones del Explorador.
- **Licencia:** GPL-2.0-or-later (`COPYING`). Distribuir una versión modificada obliga a ofrecer su código fuente.

## 5. Hechos, hipótesis y pendientes

**Hechos (con fuente):** los apartados 3 y 4.

**Hipótesis:**
- El `id` del nodo se conserva al renombrar o mover (`Almacenamiento::Arbol`). Es lo que exige el cliente para reconocer un movimiento en el servidor. **Pendiente** de leer `Arbol#mover`.
- El `digest` de los adjuntos del núcleo podría servir de checksum. **Pendiente:** confirmar su algoritmo en el núcleo.
- ~~La página `conexion` de producción podría ser el inicio de esta misma conexión.~~ **Resuelto en la versión 0002:**
  - es una API JSON por proyecto para una IA o un script (UI-64), no un servidor de sincronización;
  - su autenticación y sus servicios se pueden reutilizar (apartado 3.5).

**Pendiente de decidir con el usuario:**
- cómo están organizados los alumnos (proyecto propio, subproyecto de un curso o miembro con carpeta);
- qué hacer con los niveles «Ver» y las zonas especiales;
- la distribución del cliente con marca propia.

## 6. Ficheros que tocaría un desarrollo

Detalle en la solución.

- **Servidor:** controladores y servicios nuevos en `plugins/almacenamiento` (rutas propias), una migración para el `etag` de las carpetas y su trigger, y rutas.
- **Cliente:** `NEXTCLOUD.cmake`, `theme/` y el instalador. **Ningún cambio en `src/libsync`.**

**Compartido:**
- el cálculo de permisos (`Acceso`) y las escrituras (`Archivos`, `Arbol`, `Papelera`), que se reutilizan sin cambiar su contrato;
- los triggers de las carpetas, que se amplían.
