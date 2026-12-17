---
version: "0004"
fecha: "2026-12-16"
---
# Informe 0004 — Conectar el Almacenamiento con cm_desktop_connector

Versión del documento: 0004

**Modo:** solo análisis. No se ha modificado nada del producto ni de los servidores.

**Versión 0003 (2026-12-16):** la fase 1 (solo bajada) está en producción. Se añade el apartado 7: el estado real de la pasarela y lo que hay que tocar para la fase 2 (escribir desde el escritorio). Los apartados 1 a 6 son los de la versión 0002 y describen el punto de partida del 2026-11-10.

## 1. Fuentes revisadas

| Fuente | Versión | Cómo |
|---|---|---|
| Cliente `D:\cm_desktop_connector` | Nextcloud Desktop 35.0.50 («35.1.0 alpha», `VERSION.cmake:8-13`). Sin Git. `AGENTS.md` y `README.md` son los originales de Nextcloud, sin cambios propios. | Lectura del código. Inventario hecho por un agente; dos puntos clave comprobados a mano. |
| Módulo `plugins/almacenamiento` | `main` de `CMEDUCATIVA/cmproyectosbim`, commit `a6a6124` («release: 2026.11.2», 2026-11-09) | Clon de solo lectura en una carpeta temporal |
| Producción, de nuevo (2026-12-16) | `main` `1afcfa9e24`; la pasarela entró en el commit `0077f5a0dc` (2026-12-14); `plugins/almacenamiento` sin cambios pendientes | SSH de solo lectura (`git log`, `git status`, `cat`). Copia de 61 ficheros de la pasarela y de los servicios que usa, en una carpeta temporal de la sesión. |
| Cliente CM Desktop Connector (este repositorio) | `main` `f2e0b6a` más los ajustes sin commit | Lectura de `src/libsync`: subida, MKCOL, MOVE, DELETE, permisos y descubrimiento |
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

Detalle en la solución. Los de la fase 2, en el apartado 3.10 de `solucion_0009.md`.

- **Servidor:** controladores y servicios nuevos en `plugins/almacenamiento` (rutas propias), una migración para el `etag` de las carpetas y su trigger, y rutas.
- **Cliente:** `NEXTCLOUD.cmake`, `theme/` y el instalador. **Ningún cambio en `src/libsync`.**

**Compartido:**
- el cálculo de permisos (`Acceso`) y las escrituras (`Archivos`, `Arbol`, `Papelera`), que se reutilizan sin cambiar su contrato;
- los triggers de las carpetas, que se amplían.

## 7. Fase 2: estado comprobado el 2026-12-16

### 7.1 Lo que hace hoy la pasarela (fase 1)

| Pieza | Fichero en producción | Lo que hace |
|---|---|---|
| Controlador | `app/controllers/almacenamiento_escritorio_controller.rb` (184 líneas) | `ActionController::Base`, sin CSRF, Basic (`Escritorio::Credenciales`, caché de 5 min) y `User.execute_as`. `dav` atiende PROPFIND, GET y HEAD. `rescue_from Almacenamiento::Error` devuelve 404 o, para todo lo demás, 403 sin mensaje. |
| Ruta | `config/routes.rb:318` | `match "remote.php/dav/files/:login(/*ruta)", action: :dav, via: %i[propfind get head]`: **PUT, MKCOL, MOVE y DELETE no llegan al controlador.** |
| Capacidades | mismo controlador | `files: {bigfilechunking: false, undelete: false, versioning: false}`, `files_sharing.api_enabled: false`; sin `dav.chunking`. Cuota del usuario: -3 (sin límite). |
| Listado | `app/services/almacenamiento/escritorio/listado.rb` (118) | `LEER = "G"` en la raíz (90), el proyecto (97), las carpetas (103) y los archivos (107). Ve una carpeta con `Acceso#ve_carpeta?` y un archivo si puede `descargar` en su carpeta. Deja fuera «Por ubicar», «Subproyectos» y los adjuntos de módulos. |
| `etag` | `listado.rb` y migración `20261110050000_revisiones_del_escritorio` | Raíz: MD5 de la lista; proyecto: `p<revisión>` (`almacenamiento_escritorio`); carpeta: `c<revision>`; archivo: `f<Drawio::Revision>`. Los triggers renuevan las revisiones con cada cambio de `almacenamiento_nodos` y de `almacenamiento_permisos`. **No con los cambios de la matriz (`almacenamiento_matrices`) ni de miembros o roles.** |
| Proyectos de la raíz | `escritorio/seleccion.rb` | Una carpeta por proyecto elegido (hijas y nietas incluidas, cada una en la raíz), con su propio `Acceso`. |
| Huella | `escritorio/huella.rb` y `lib/tasks/escritorio.rake` | `rake almacenamiento:escritorio:restaurado` cambia la huella **y** renueva todas las revisiones. Cambiar la huella hace creer al cliente que el servidor volvió atrás: no sirve para otra cosa. |

El propio controlador lo dice: «Fase 2 … llegarán en la fase 2 (expediente conectar-almacenamiento-cm-desktop-connector, solucion_0006)».

### 7.2 Lo que ya existe para escribir

Todo lo que necesita la fase 2 está en los servicios del explorador. Hace falta reutilizarlo, no reescribirlo.

| Acción | Servicio (`app/services/almacenamiento/`) | Permiso que exige | Errores que lanza |
|---|---|---|---|
| Subir o sustituir | `Operaciones#subir(ruta, fichero, conflicto, agrupar:, repetir:)` (45-51) → `Archivos#subir` | `subir` en la carpeta; `version_subir` si sustituye (`conflicto: "replace"` y el nombre existe) | `Cuota.cabe!` → `:quota`; nombre ocupado sin `conflicto` → `:conflict`; sin fichero → `:invalid_path` |
| Carpeta nueva | `Operaciones#crear_carpeta(ruta)` (23-29) → `Arbol#crear_carpeta` | `carpeta_nueva` en la carpeta madre; nombre no reservado (`Sistema.reservada?`) | existe → `:conflict` |
| Renombrar | `Operaciones#renombrar(ruta, nombre)` (166-176) → `Arbol#renombrar` | `renombrar` (en la propia carpeta si es carpeta, en la madre si es archivo) | carpeta del sistema → prohibido |
| Mover | `Operaciones#mover(rutas, destino, decisiones, nombres)` (229-262) → `Arbol#mover` | `mover` en el origen y en el destino | entre proyectos → `:not_supported` (`entre_proyectos!`) |
| Borrar | `Operaciones#borrar(rutas)` (178-201) → `Arbol#borrar` → `Papelera#mover!` | `eliminar` | carpeta del sistema → prohibido |

- `Operaciones#escribible!` (340-350) y `#del_sistema!` (354-364) son la regla completa: el nivel de la matriz más las carpetas del sistema. Hoy solo **lanzan** errores; no hay una pregunta «¿puede?» que no lance.
- Niveles en orden: `ver < descargar < revisar < cargar < editar < administrar` (`Matriz::NIVELES`). Valores por defecto de la matriz: `subir`, `carpeta_nueva`, `version_subir` y `copiar` = cargar; `renombrar`, `mover` y `eliminar` = editar. Cada proyecto puede tener su propia matriz (`Matriz.de(project)`).
- `Archivos#subir` con `repetir: false` no crea versión si el contenido es igual al vigente (línea 52). Con `agrupar: true`, una subida del mismo autor dentro de 10 minutos sustituye el fichero de la versión vigente en lugar de crear otra (línea 129).
- `Cuota`: la cuota es de la raíz del árbol (`Cuota.raiz(project) = project.root`); además hay un máximo por archivo (`archivo_cabe!`). Las dos lanzan `:quota`, que la API del explorador devuelve como 413.
- La papelera guarda 30 días (`Papelera::DIAS`, ajustable de 1 a 365).
- La API del explorador avisa al navegador en tiempo real con `Almacenamiento::Difusion.cambio(project, carpetas:)` después de cada escritura.

### 7.3 Lo que espera el cliente al escribir (comprobado en `src/libsync`)

| Operación | Lo que envía | Lo que necesita en la respuesta | Si falla |
|---|---|---|---|
| PUT | `X-OC-Mtime`; `If-Match: "<etag>"` al sustituir (nunca en archivos nuevos, `propagateupload.cpp:818-823`); `OC-Total-Length` y `OC-Chunk-Size` | `ETag` u `OC-ETag` (sin él: «The server did not acknowledge the last chunk», `propagateuploadv1.cpp:288`), `OC-FileID` (el mismo valor que `oc:id`) y, si guarda la fecha, `X-OC-MTime: accepted` | 412 → vuelve a mirar el servidor (`propagateupload.cpp:694`); 507 → recuerda la cuota de esa carpeta y no reintenta hasta que cambie (`:747`); 413 → lista negra el tiempo máximo (`owncloudpropagator.cpp:153`); 403 → lista negra 1 h como máximo (`:149`) |
| Archivos grandes | **Sin `dav.chunking` ≥ 1.0, un archivo de más de 100 MiB (`syncoptions.h:50`) se sube con los trozos antiguos v1:** varios PUT a `<nombre>-chunking-<id>-<n>-<i>` (`propagateuploadv1.cpp:113`) | — | — |
| MKCOL | — | **201** exacto (`propagateremotemkdir.cpp:126`) y `OC-FileId` (`:236`); después pide por PROPFIND `oc:permissions` de la carpeta nueva (`:139`) | cualquier otro código es error |
| MOVE | `Destination:` con la ruta (no la URL) codificada (`propagateremotemove.cpp:44`); sin `Overwrite` | **201** exacto (`:235`) | **devuelve el archivo a su sitio en el equipo** y enseña el error (`:203-232`) |
| DELETE | — | 204, o 404 (lo da por bueno) (`propagateremotedelete.cpp:113`) | error |
| Mensaje de error | — | El cliente enseña la cabecera `OC-ErrorString` o el `<s:message>` del cuerpo XML (`abstractnetworkjob.cpp:355-380`) | — |

**Permisos en el cliente:**
- Basta **una** letra de escritura (`W D N V C K`) para que el cliente no ponga la carpeta en solo lectura (`remotepermissions.h:84-92`).
- Cuando una carpeta gana letras, el cliente le quita el DENY y vuelve a «lectura y escritura» (`owncloudpropagator.cpp:1568-1580`).
- El cliente solo relee las letras de un elemento cuando cambian respecto a su base de datos (`discovery.cpp:941`). Y solo entra a mirar una carpeta si cambió su `etag`.
- **Consecuencia:** al activar la fase 2 hay que renovar las revisiones de todas las carpetas. Si no, los equipos siguen con «G» y en solo lectura. No vale `restaurado`, porque también cambia la huella.

**Mover según las letras** (`discovery.cpp:2337-2368`):
- renombrar en la misma carpeta exige `N` en el elemento;
- mover a otra carpeta exige `V` en el elemento y `C` (archivo) o `K` (carpeta) en el destino.
- Si no las tiene, el cliente no manda MOVE: sube una copia nueva al destino y borra el origen (`discovery.cpp:1761-1790`).

### 7.4 Huecos que tiene que cerrar la fase 2

1. Las rutas no aceptan PUT, MKCOL, MOVE ni DELETE.
2. Las letras son fijas («G»). Además, no hay una forma de preguntar «¿puede?» sin lanzar un error.
3. El `rescue_from` devuelve 403 sin mensaje para todo. El cliente necesita 405, 409, 412, 413 y 507, y un texto en `OC-ErrorString`.
4. Archivos de más de 100 MiB: los trozos v1 no se pueden atender sin inventar un protocolo antiguo. Los trozos v2 son de la fase 3.
5. Un cambio de la matriz, o de miembros o roles, no renueva las revisiones: el escritorio no ve las letras nuevas hasta el siguiente cambio en la carpeta.
6. No hay una tarea para renovar las revisiones sin cambiar la huella.
7. Lo que se escribe desde el escritorio no avisa al navegador en tiempo real (`Difusion`).

### 7.5 Sin verificar todavía

- El límite de tamaño del cuerpo de una petición en el proxy delante de OpenProject y en Puma, y el `attachment_max_size` de producción. Un trozo de 100 MiB tiene que caber, o hay que rechazarlo antes.
- La firma exacta de `Almacenamiento::Difusion.cambio` y dónde está el `escribir`/`avisar` común de la API (no está en los ficheros copiados).
- Si el plugin tiene pruebas de la pasarela (`plugins/almacenamiento/spec`); no se copiaron.
- Los eventos del núcleo para cambios de miembros y roles (`OpenProject::Notifications`), para renovar revisiones.
- `Vista#resolver` con rutas propias del proyecto (no se copió `vista.rb`). Se espera que devuelva la misma ruta interna, como en el explorador.

### 7.6 Añadido en la versión 0004: la carpeta del proyecto, la selección y los trozos v2

**La carpeta del proyecto** (`listado.rb`, `de_proyecto` y `raiz`):
- su `oc:id` es `p<id del proyecto>` y no cambia con el nombre: si el proyecto cambia de nombre, el programa solo renombra la carpeta;
- su nombre es el del proyecto con los caracteres que Windows no admite cambiados por «-» (`nombre_de`), con el identificador detrás si dos proyectos de la persona se llaman igual;
- el `etag` de la raíz incluye el id, el nombre y la revisión de cada proyecto: un cambio de nombre llega en el siguiente sondeo.

**La selección de proyectos** (`escritorio/seleccion.rb`):
- `Seleccion#guardar(ids)` guarda solo los ids disponibles; una lista vacía queda guardada como vacía. Solo `restablecer` vuelve a los de por defecto;
- es la misma que usa `POST …/cmdc/proyectos` (la pestaña Proyectos del programa).

**Ajustes del plugin** (`Setting.plugin_openproject_almacenamiento`): `cuota_proyecto_gb`, `cuota_miembro_gb` (5), `limite_subida_gb` (5, el límite del proxy, que `Cuota#maximo_por_archivo` usa como máximo por archivo), `papelera_dias` y `escritorio_huella`.

**Subida a trozos v2 en el programa** (`propagateuploadng.cpp`, con `dav.chunking` ≥ 1.0 y archivos de más de 100 MiB):

| Paso | Petición |
|---|---|
| Empezar | `MKCOL <url de la cuenta>/remote.php/dav/uploads/<usuario>/<id>` con `Destination` y `OC-Total-Length` (`:34-38`, `:272-278`); espera 201 (`:292`) |
| Trozo | `PUT …/<id>/<número con ceros>` con `OC-Chunk-Offset`, `Destination` y `OC-Total-Length` (`:47`, `:378-387`) |
| Reanudar | PROPFIND de la carpeta del envío; usa el nombre y `getcontentlength` de cada trozo (`:102-136`) |
| Abandonar | `DELETE` de la carpeta del envío (`:118`, `:165`) |
| Terminar | `MOVE …/<id>/.file` al destino; el `If-Match` viaja como `If: <destino> (["etag"])` (`:305-332`); acepta 201 o 204 (`:525`), 202 si el servidor termina después (`:514`); necesita `OC-FileID` y `ETag` (`:530-552`) |

El tamaño de cada trozo lo limita `files.chunked_upload.max_size` (`capabilities.cpp:232-234`).

**El aviso de 500 MB** (`discoveryphase.cpp:89-128`, `folder.cpp:1500-1520`) es de **bajada**: cuando en el servidor aparece una carpeta nueva de más del límite, el programa pregunta antes de descargarla. Usa el tamaño de la carpeta, que la pasarela ya envía (`oc:size`, `multiestado.rb:48`). No tiene nada que ver con la subida, que no pregunta.

**Sin verificar todavía:** el nombre exacto del permiso del núcleo para cambiar el nombre de un proyecto (`edit_project`) y su servicio (`Projects::UpdateService`). No están en los ficheros copiados del plugin; se leerán en el núcleo al desarrollar.
