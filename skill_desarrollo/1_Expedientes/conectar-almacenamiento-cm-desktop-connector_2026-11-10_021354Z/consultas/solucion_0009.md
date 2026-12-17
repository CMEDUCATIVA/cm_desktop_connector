---
version: "0009"
fecha: "2026-12-16"
---
# Solución 0009 — Conectar el Almacenamiento con cm_desktop_connector

Versión del documento: 0009

**Estado:** fase 1 en producción desde el 2026-12-14 (commit `0077f5a0dc` del servidor). **Versión 0006 (2026-12-16):** diseño detallado de la fase 2, apartado 3.10. **Versión 0007 (2026-12-16):** respuestas del usuario: la carpeta del proyecto se puede renombrar con permiso, borrar y mover (3.10.4), sin interruptor, subida a trozos dentro de la fase 2 (3.10.4 bis) y sin consultar la memoria RAG. **Versión 0008 (2026-12-16):** el usuario pide que todo funcione como en Nextcloud: se quitan los límites de la 0007. Mover entre proyectos, mover y borrar la carpeta de un proyecto y cada guardado una versión, siempre según los permisos (3.10.4 y 3.10.4 ter). **Versión 0009 (2026-12-16):** el usuario aclara que mandan los permisos del Almacenamiento (quién gobierna, el nivel de cada carpeta y la matriz), no los del núcleo. Las acciones sobre la carpeta de un proyecto se comprueban con la matriz en su carpeta principal (3.10.7). La fase 2 todavía no se ha desarrollado.

## 1. Contraste

| Hallazgo o decisión | Evidencia local | Fuente RAG | Coincidencia | Resolución y prueba |
|---|---|---|---|---|
| El cliente solo sabe hablar WebDAV y OCS de Nextcloud | Inventario del cliente (informe, apartado 4) | Sin conocimiento previo | Vacío en la memoria | El servidor debe hablar ese idioma, o hay que reescribir el cliente (alternativas). |
| Credencial | `APITokens::CreateService`, Basic `apikey` | Token Personal; HTTP Basic → Token de API | Coincide | El token personal sirve de «contraseña de aplicación». Revocable en `/my/access_token`. |
| El núcleo no acepta la clave de API fuera de `format: json` | Comentario en `config/routes.rb:54` | `current_api_key_user` | Coincide | La pasarela valida el token por su cuenta (Basic usuario:token). |
| Almacenamiento por proyecto | `README.md:13`; `Nodo.de(project)` | Almacenamiento | Coincide | Una carpeta de primer nivel por proyecto. |
| Las carpetas no tienen `etag` | `nodo.rb`, `a_explorador` | — | — | Hace falta un `etag` de carpeta que cambie con todo lo de dentro (trigger, como el del tamaño). |
| «Ver» no descarga | `README.md:316-321` | Permisos de Carpeta | Coincide | Sincronizar exige al menos «Descargar». Decisión del usuario sobre «Ver». |
| `id` estable al mover | `arbol.rb:182-197` (`reubicar` hace `update!` del mismo nodo) | — | — | `oc:id` = id del nodo. |
| Mover solo dentro de un proyecto | `Arbol#mover` trabaja con `nodos` del proyecto | — | — | Operación nueva para mover entre proyectos conservando historial e id, como Nextcloud (decisión 4 del usuario; 3.10.4 ter) |
| Página `conexion` en producción, no en GitHub | Leída por SSH (informe 0002, apartado 3.5): «API del Almacenamiento para la IA» (UI-64), JSON por proyecto, sin commit | No recuperada (vacío) | — | **No es un servidor de sincronización.** Se reutilizan sus piezas: `AlmacenamientoClaveExterna` y los servicios `Vista`/`Operaciones`/`Versiones`/`Papelera`. La pasarela WebDAV sería su hermana, no una copia. |
| Acceso a esa API | `Permisos.usa_api?`: administrador, quien gobierna o rol con «Usar la API del Almacenamiento» | — | — | Un alumno no la tiene por defecto. Decisión 6: ¿mismo permiso para el escritorio o uno propio? |
| Mover y copiar en esa API van por la cola (202) | `AlmacenamientoArchivosController#mover` → `Operaciones#mover` → `Cola` | — | — | El cliente exige un `MOVE` síncrono con 201. La pasarela mueve un elemento dentro del proyecto directamente con `Arbol` (como renombrar), comprobando la matriz. |
| Cambios de producción sin commit | 40 modificados y 11 nuevos; `desplegar.sh:269` hace `checkout -- .` | — | — | **Antes de desarrollar** hay que subirlos a GitHub o se pierden en la próxima actualización. Coordinar con la sesión de UI-64. |
| **Fase 2 (2026-12-16):** la pasarela solo lee | `routes.rb:318` (`via: propfind get head`); `listado.rb` con `LEER = "G"` | No consultado por orden del usuario (informe RAG 0003) | — | Diseño 3.10. Confirmado en el equipo: DENY por «G» (solicitud 0014 del gestor de proyectos). |
| Escribir ya existe en el servidor | `Operaciones#subir/crear_carpeta/renombrar/mover/borrar` | Sin contexto | — | Reutilizarlas: matriz, sistema, cuota, versiones y papelera de siempre (3.10.1) |
| Letras desde la matriz, no desde una tabla | `Matriz`: `version_subir` = cargar; la tabla de la versión 0005 daba `G` a los archivos con Cargar | Sin contexto | Contradicción interna, resuelta | `permitido?` sobre las mismas comprobaciones (3.10.2); prueba con una matriz cambiada |
| El cliente solo relee las letras si cambia el `etag` | `discovery.cpp:941`; triggers sin `almacenamiento_matrices` | — | — | Tarea `renovar` y trigger en la matriz (3.10.6) |
| Archivos de más de 100 MiB van a trozos | Sin `dav.chunking`, trozos v1 (`owncloudpropagator.cpp:414-418`, `propagateuploadv1.cpp:113`); con `dav.chunking` = 1.0, trozos v2 (`propagateuploadng.cpp`) | — | — | Trozos v2 en la fase 2 (decisión 11 del usuario: los modelos BIM pasan de 100 MiB); el CDE admite hasta `limite_subida_gb` (5 GB por defecto) |
| MOVE fallido: el cliente devuelve el archivo | `propagateremotemove.cpp:203-232` | — | — | Un MOVE sin permiso no pierde nada: el archivo vuelve a su sitio con el aviso |

## 2. Alternativas

| | Alternativa | A favor | En contra | Valoración |
|---|---|---|---|---|
| **A** | **Pasarela compatible con Nextcloud dentro del Almacenamiento:** el CDE responde el subconjunto de WebDAV y OCS que espera el cliente, sobre los mismos nodos, versiones, permisos, cuota y papelera. El cliente solo cambia de marca. | Una sola fuente de verdad; permisos, cuotas, versiones y papelera de siempre; el cliente apenas se toca y se puede actualizar desde Nextcloud; archivos bajo demanda de Windows sin trabajo extra. | Hay que implementar bien el protocolo: `etag` recursivo, trozos v2, códigos de error. | **Recomendada** |
| B | Cambiar el cliente para que hable la API JSON del explorador | El servidor casi no cambia | Hay que reescribir la detección y la propagación de `libsync` (C++). Cada versión de Nextcloud choca con nuestros cambios. La API actual usa sesión y CSRF. | Descartada |
| C | Copiar el Almacenamiento a un servidor Nextcloud real y sincronizar con él | El cliente funciona tal cual | Dos fuentes de verdad; permisos por carpeta, cuotas, versiones y quién/cuándo divididos; lo de Nextcloud no cuenta en la cuota del CDE (RAG: «Elementos no contabilizados»). | Descartada |
| D | Unidad de red WebDAV de Windows o rclone | Rápido de probar | No es la herramienta del usuario: sin sincronización real ni sin conexión. Igualmente necesita WebDAV en el servidor, así que A ya lo cubre. | Solo como prueba de A |

## 3. Solución recomendada (A)

### 3.1 Cómo ve cada persona su almacenamiento

- **Un mismo programa y una cuenta por persona** (usuario del CDE).
- **Raíz virtual:** `/` de su WebDAV con **una carpeta por proyecto** donde puede entrar en el Almacenamiento (`almacenamiento_entrar` y nivel en alguna carpeta). Nombre: el del proyecto; en caso de choque, con su identificador.
- **Dentro de cada proyecto:** su árbol de siempre.
  - Las carpetas del sistema van en solo lectura.
  - «Por ubicar» y «Subproyectos» quedan fuera al principio (decisión 3).
- **«Cada alumno y cada proyecto tiene su almacenamiento»:**
  - el alumno ve sus proyectos;
  - el docente que gobierna ve los de sus alumnos según sus permisos.
  - El cliente deja dos formas: sincronizar la raíz entera (todos sus proyectos) o **una conexión de carpeta por proyecto**, cada una en su carpeta local. Las dos funcionan porque cada carpeta de proyecto tiene su propio `etag`.

### 3.2 Dónde vive en el servidor

- **Bajo una subruta** para no ocupar la raíz del dominio: `https://cmproyectos.cmeducativa.es/almacenamiento/escritorio/`. El cliente pide `status.php`, `remote.php`, `ocs` e `index.php` relativos a ella. Hoy dan 404 en la raíz, pero así se evita cualquier choque futuro con el núcleo.
- **Código:** dentro de `plugins/almacenamiento`, con un controlador para OCS y estado y un controlador WebDAV que incluye `AlmacenamientoClaveExterna` (UI-64), más servicios en `app/services/almacenamiento/escritorio/`. Es la hermana WebDAV de `AlmacenamientoArchivosController`.
- **Reutilizar sin duplicar:**
  - `Acceso`/`Matriz` para cada acción;
  - `Archivos` para subir o sustituir, que crea una versión;
  - `Arbol` para crear, renombrar y mover;
  - `Papelera` para borrar;
  - `Cuota` para el 507;
  - las mismas `Actividades` (quién y cuándo).
- **El canal en vivo** sigue avisando a los navegadores.
- **Rails ya acepta los métodos WebDAV** (PROPFIND, MKCOL, MOVE, COPY…) en las rutas.

| Petición del cliente | Respuesta de la pasarela |
|---|---|
| `GET index.php/204` | 204, sin redirección |
| `GET status.php` | `{"installed":true,"maintenance":false,"version":"28.0.4.0","versionstring":"28.0.4","productname":"CMPROYECTOS"}` |
| `POST index.php/login/v2` + sondeo | Login Flow v2 (3.3) |
| `GET ocs/v1.php/cloud/user` | `id` = login del usuario, `display-name`, cuota del árbol más la personal |
| `GET ocs/v1.php/cloud/capabilities` | `dav.chunking:"1.0"`, `checksums` (3.6), `files_sharing.api_enabled:false`, sin notificaciones, actividad, push ni E2EE |
| `PROPFIND remote.php/dav/files/<login>/…` | Listado con `getetag`, `oc:id` (= id del nodo; en la raíz virtual y las carpetas de proyecto, un id propio), `oc:permissions` (3.4), tamaño, fecha, `resourcetype` y cuotas |
| `GET` (con Range) | Contenido de la versión vigente, con `ETag` |
| `PUT` | `Archivos.subir` (versión nueva; `If-Match` → 412; sin cuota → 507), con `ETag` y `OC-FileID` |
| `MKCOL` / `MOVE` / `DELETE` | `Arbol` (201, o 405 si ya existe) / `Arbol` (201) / `Papelera` (204) |
| Trozos v2 (`remote.php/dav/uploads/<login>/<id>/…`) | Trozos en disco temporal, se unen en el `MOVE .file` y se suben con `Archivos.subir` |

### 3.3 Inicio de sesión: URL, después usuario y contraseña (decisión del usuario, 2026-11-10)

**Recorrido pedido:** instalar → pedir la URL → pedir usuario y contraseña → seguir con lo demás. La configuración se irá ajustando poco a poco.

**El asistente del cliente ya tiene esos pasos** (`accountwizardcontroller.h:105-110`):

| Paso | Pantalla | Qué hace |
|---|---|---|
| `ServerStep` | `ServerPage.qml` | Pide la URL |
| `BasicAuthStep` | `BasicAuthPage.qml` | Pide usuario y contraseña |
| `SyncOptionsStep` | `SyncOptionsPage.qml` | Carpeta local, qué sincronizar y archivos bajo demanda |
| `CompletedStep` | — | Fin |

El cliente elige la pantalla de usuario y contraseña, en lugar del navegador, cuando **un `GET` a la base sin credenciales responde 401 con `WWW-Authenticate: Basic`** (`networkjobs.cpp:1197-1202,1243-1245`). La pasarela lo responde así, y el recorrido sale sin tocar el asistente.

**Problema:** en ese modo el cliente **guarda la contraseña real** en el gestor de credenciales de Windows y la envía en **cada petición**, también en la vigilancia cada 30 s (`HttpCredentialsGui`, `accountwizardcontroller.cpp:772`). No la cambia por un token: `getapppassword` no aparece en el código.

**Propuesta en dos pasos:**
1. **Primero, sin tocar el cliente:**
   - la pasarela valida usuario y contraseña del CDE con el mecanismo del núcleo, respetando su bloqueo por intentos fallidos;
   - guarda en caché unos minutos lo ya validado, para no recalcular el hash en cada petición;
   - **no vale** para cuentas con doble factor ni con inicio de sesión externo (LDAP/SSO), que tendrían que usar un token pegado como contraseña;
   - si la persona cambia su contraseña en el CDE, el programa vuelve a pedirla.
2. **Después, un cambio pequeño en el cliente** (el único fuera de la marca):
   - tras validar usuario y contraseña, el cliente pide a la pasarela un **token del equipo** (`APITokens::CreateService`, nombre «CM Desktop Connector · equipo · fecha»);
   - lo guarda en lugar de la contraseña, que no queda en el equipo;
   - cada equipo se puede revocar en `/my/access_token`;
   - el doble factor deja de ser un problema si el token se pide tras completarlo.

### 3.3 bis Alternativa: inicio de sesión por el navegador (Login Flow v2)

Queda como alternativa, por ejemplo para cuentas con doble factor o SSO.

1. El cliente pide `index.php/login/v2`. La pasarela guarda una solicitud con caducidad corta y devuelve la URL de una página del CDE: «Autorizar este equipo».
2. La persona, con su sesión del CDE, pulsa «Autorizar». Se crea un **token personal** con `APITokens::CreateService`, con un nombre del tipo «Escritorio · equipo · fecha».
3. El sondeo devuelve `server`, `loginName` (su login) y `appPassword` (el token). El valor se entrega una vez y se olvida.
4. **Autenticación sin código nuevo:** se reutiliza `AlmacenamientoClaveExterna` de la API de producción (Basic `apikey`:token).
   - El sondeo devuelve `loginName: "apikey"` y `appPassword` = el token.
   - `ocs/v1.php/cloud/user` devuelve `id: "apikey"` y el nombre real en `display-name`. El cliente exige que `id` y `loginName` coincidan.
   - El WebDAV queda en `remote.php/dav/files/apikey/`. La persona la identifica el token, no la ruta.
   - Varias cuentas en el mismo equipo no chocan: el llavero del cliente usa además la URL y su id de cuenta.
5. **Revocar:** borrar el token en `/my/access_token` desconecta ese equipo (el cliente pide entrar de nuevo).
6. **Página `conexion`** (la de UI-64, ya en producción): se le puede añadir una caja «Programa de escritorio» con la descarga, la dirección y los equipos conectados (sus tokens «Escritorio · …»). Hay que coordinarlo con la sesión que la hace.

### 3.3 ter La conexión no debe perderse al apagar, recompilar o reinstalar el servidor

**Preocupación del usuario (2026-11-10):** al apagar el servidor o rehacerlo desde cero, los tokens se perdían y había que volver a conectar todo.

**Qué hace hoy el CDE** (leído en producción por SSH):
- **Cómo guarda el token:** `Token::API` hereda de `HashedToken`. Guarda `SHA256(token + Rails.application.secret_key_base)` (`app/models/token/hashed_token.rb`, `hash_function`). No caduca (no es `ExpirableToken`).
- **Dónde está la clave:** producción es una instalación por paquete (`/usr/bin/openproject run web`). La `SECRET_KEY_BASE` está fuera del repositorio, en la configuración del paquete (`/etc/openproject`, solo para root; **no se leyó**). Un `openproject configure` en una instalación nueva genera otra.
- **Qué guarda la copia diaria del Almacenamiento:** la base de datos (`pg_dump`) y los adjuntos (`tar`), **no la `secret_key_base`** (`copias/ejecucion.rb`). El propio módulo avisa de que, si cambia, no se descifran sus secretos (`copias/secretos.rb:5-6`).

| Situación | ¿Se pierden los tokens? | Por qué |
|---|---|---|
| Apagar o reiniciar el servidor | No | Están en PostgreSQL |
| Recompilar el frontend, desplegar código, `desplegar.sh`, migraciones | No | No tocan la tabla `tokens` ni la clave |
| Reinstalar **restaurando la copia** y **con la misma `SECRET_KEY_BASE`** | No (salvo los creados después de esa copia) | El hash vuelve a coincidir |
| Reinstalar restaurando la copia **con otra `SECRET_KEY_BASE`** | **Sí, todos** | El hash ya no coincide. Probablemente lo que pasaba antes. |
| Reinstalar sin restaurar la base de datos | Sí, y también usuarios, proyectos y archivos | Es un servidor nuevo |

**Qué hace el cliente si el servidor deja de reconocerlo** (código del cliente):
- **Token no aceptado** (`CredentialsWrong`, `accountstate.cpp:431`): pausa la sincronización y pide entrar de nuevo. **No borra nada local** y conserva la configuración de carpetas.
- **Servidor que aparece vacío:** «Remove all files?», con la opción de devolver los archivos al servidor (`folder.cpp:1811-1818`, `syncengine.cpp:1168-1199`).
- **Huella de datos distinta** (`oc:data-fingerprint`): el cliente entiende que el servidor se restauró de una copia y **no machaca lo local más nuevo** (`syncengine.cpp:1055-1061`, `restoreOldFiles`).

**Propuesta:**
1. **Credencial del escritorio propia del Almacenamiento**, que no dependa de `secret_key_base`:
   - tabla `almacenamiento_equipos`: usuario, nombre del equipo, `SHA256(token)` sin clave del servidor (el token es aleatorio de 256 bits), creado, último uso y revocado;
   - así sobrevive a cualquier reinstalación que restaure la base de datos, aunque cambie la clave;
   - la página `conexion` lista los equipos y permite desconectarlos;
   - sustituye a `APITokens::CreateService` para el escritorio. La API para la IA (UI-64) sigue con el token del núcleo.
2. **Volver a entrar sin perder nada:**
   - con el cambio pequeño del cliente (apartado 3.3, paso 2), si el servidor rechaza el token, el programa pide usuario y contraseña en su ventana, pide un token nuevo y sigue;
   - no hay que reinstalar ni volver a elegir carpetas;
   - si el servidor conserva los mismos archivos (mismos `id`), tampoco se vuelve a descargar nada.
3. **Huella de datos:**
   - la pasarela publica `oc:data-fingerprint` en la raíz;
   - el procedimiento de restaurar una copia la cambia (paso nuevo en «Restaurar» del README: `rake almacenamiento:escritorio:restaurado`);
   - así ningún equipo sube versiones viejas encima de las nuevas ni pierde cambios locales.
4. **Al reinstalar el CDE** (afecta a todo el CDE, no solo al escritorio):
   - **guardar y reutilizar la `SECRET_KEY_BASE`**, en el gestor de contraseñas o en los accesos privados;
   - opcional: que la copia de seguridad del módulo la incluya cifrada con la contraseña de la copia, junto a la configuración de `/etc/openproject`;
   - sin ella, también se pierden los tokens de la API v3, BCF, la IA, Cmcoordinator y los secretos cifrados de las copias.

### 3.4 Permisos: del nivel de carpeta a las letras de Nextcloud

| Nivel en la carpeta | Archivo | Carpeta | Efecto en el escritorio |
|---|---|---|---|
| sin acceso | (no aparece) | Solo como paso hacia dentro, sin archivos | Igual que en el navegador |
| Ver | **Decisión 2** | — | «Ver» no deja descargar: no se puede sincronizar su contenido |
| Descargar / Revisar | `G` | `G` | Solo lectura: el cliente impide subir, renombrar o borrar |
| Cargar | `GW` | `GCK` | Puede crear archivos y carpetas y subir versiones nuevas (con la matriz por defecto, `version_subir` = cargar). No puede renombrar, mover ni borrar. |
| Editar / Administrar | `GWDNV` | `GWDNVCK` | Todo |
| Carpeta del sistema | — | Sin `D N V` | Como en el navegador |

**La matriz manda:** las letras salen de las mismas comprobaciones que hacen las operaciones (subir, versión nueva, renombrar, mover, borrar, carpeta nueva), no de una tabla fija. Si el administrador cambia la matriz, el escritorio lo sigue. La tabla de arriba solo vale con la matriz por defecto. En la versión 0005, la fila «Cargar» daba `G` a los archivos; era un error frente a la matriz (`version_subir` = cargar) y se corrige aquí. El detalle está en el apartado 3.10.2.

### 3.5 Detección de cambios: `etag` de carpeta

- **Migración:** columna `revision` (bigint) en `almacenamiento_nodos`.
- **Trigger:** en cada alta, cambio, borrado o movimiento de un nodo, incrementa la `revision` de todas sus carpetas antecesoras y la del almacenamiento del proyecto. Es la misma técnica que `tamano`, con `almacenamiento_prefijos`.
- **Revisión de comprobación:** `RevisarTamanosJob` se puede ampliar para revisarla.
- **`etag` de cada cosa:**

  | Elemento | `etag` |
  |---|---|
  | Archivo | `version_actual_id` + `updated_at` |
  | Carpeta | su `revision` |
  | Carpeta de proyecto | la revisión de su raíz |
  | Raíz virtual | combinación de las de sus proyectos y de la lista de proyectos visibles |

- **Cambios de permisos o de pertenencia:** si cambian los permisos de una carpeta o se entra o sale de un proyecto, también deben cambiar los `etag` afectados, para que el cliente lo vea.
- **Primera versión:** sondeo cada 30 s. Más adelante, aviso inmediato: un websocket compatible con `notify_push` alimentado por `AlmacenamientoChannel`.

### 3.6 Detalles de protocolo

- **Fecha de modificación:**
  - la que envía el cliente (`X-OC-Mtime`) se guarda en la versión, en una columna nueva, y se devuelve como `getlastmodified`;
  - se responde `X-OC-MTime: accepted`;
  - sin ella, cada descarga tendría la fecha del servidor.
- **Checksum:**
  - anunciar el algoritmo que ya calcula el núcleo en los adjuntos (`digest`), si el cliente lo admite;
  - si no, calcular SHA1 al subir y guardarlo en la versión;
  - pendiente de confirmar el algoritmo del núcleo.
- **Conflictos:** `If-Match` distinto → 412. El cliente guarda una «copia en conflicto» local. ONLYOFFICE y draw.io siguen creando versiones y el escritorio las baja.
- **Nombres:** las reglas de `Rutas` (sin `\`, sin caracteres de control, 255) se anuncian en `dav.invalidFilenameRegex` / `forbidden_filename*`, para que el cliente avise antes de subir.
- **Tamaño máximo:** el de los adjuntos del CDE. Se anuncia en `files.chunked_upload.max_size` y se rechaza con 413.
- **Mover entre proyectos:** se mueve de verdad, con su historial y su id (decisión 4 del usuario, 2026-12-16; 3.10.4 ter).

### 3.7 CM Desktop Connector: un cliente para cualquier servidor como el nuestro

**Decisión del usuario (2026-11-10):** reutilizar el cliente, rebautizarlo «CM Desktop Connector» y que sirva para **cualquier servidor como el nuestro** (cualquier instalación de CMPROYECTOS-BIM con el Almacenamiento), no solo para cmproyectos.cmeducativa.es. Por eso **no se fija la dirección del servidor**.

**a) Un cliente genérico, la pasarela en cada servidor**
- La pasarela WebDAV/OCS va en `plugins/almacenamiento`. Toda instalación que actualice el CDE la tiene; el cliente no sabe nada de ningún servidor concreto.
- **La persona escribe solo `https://su-servidor`:**
  - el CDE responde `/status.php` con una **redirección 301** a `/almacenamiento/escritorio/status.php`;
  - el cliente adopta esa dirección como base (`networkjobs.cpp:650-656`, comprobado);
  - así no hace falta tocar el cliente ni ocupar la raíz del dominio con nada más que esa redirección;
  - `index.php/204`, `remote.php`, `ocs` e `index.php/login/v2` cuelgan de la base nueva.
- **Alta con un clic desde el CDE:** la página `conexion` ofrece «Abrir en CM Desktop Connector» con el esquema propio `cmdc://login/server:https://su-servidor`. El cliente ya trae esa función con `nc://` (`urischemehandler.cpp:142-178`); solo cambia el nombre del esquema.
- **Servidores de Nextcloud reales:** el cliente seguiría funcionando con ellos. Decisión: permitirlo (no molesta) o rechazarlo si en `capabilities` no aparece una clave propia, por ejemplo `cmproyectos.almacenamiento`.

**b) Qué se cambia en el cliente**

| Dónde | Qué | Por qué |
|---|---|---|
| `NEXTCLOUD.cmake` (o un `CMDC.cmake` que lo sustituya) | `APPLICATION_NAME` «CM Desktop Connector», `SHORTNAME`/`EXECUTABLE` `cmdesktopconnector`, `DOMAIN`, `VENDOR` CMEDUCATIVA, `REV_DOMAIN` `es.cmeducativa.desktopconnector`, `VIRTUALFILE_SUFFIX`, colores | Nombre visible y carpetas de configuración propias: convive con un Nextcloud instalado |
| `NEXTCLOUD.cmake` | `APPLICATION_SERVER_URL` vacío o una lista JSON de servidores conocidos (selector, `theme.cpp:522-532`); `ENFORCE` sin efecto | Sirve para cualquier servidor |
| `NEXTCLOUD.cmake` y `CMakeLists.txt:35-50` | **GUID nuevos:** menú contextual, 5 superposiciones, `WIN_MSI_UPGRADE_CODE`, los tres de CfAPI; esquema `cmdc` en lugar de `nc` | Que Windows no los confunda con los de Nextcloud |
| `NEXTCLOUD.cmake` | `WITH_PROVIDERS OFF` | Quita «Regístrate en un proveedor de Nextcloud» |
| `APPLICATION_UPDATE_URL` / `BUILD_UPDATER` | Nuestro aviso de versiones, o desactivado al principio | No ofrecer versiones de Nextcloud |
| `APPLICATION_HELP_URL`, `theme.cpp:498,657`, `nextcloudtheme.cpp:30`, `accountwizardcontroller.cpp:1020` | Ayuda, «crear cuenta» y «cómo instalar un servidor»: nuestras páginas, o se ocultan | Hoy llevan a nextcloud.com |
| `legalnotice.cpp:47` | **Conservar** el copyright de Nextcloud GmbH (y ownCloud) y **añadir** el nuestro | La GPL obliga a mantener los avisos de copyright |
| `theme/` (`colored`, `white`, `black`, iconos de Windows, imagen del asistente) y `admin/win/msi`/`nsi` | Logos e instalador con nuestra marca | La marca «Nextcloud» y su logo no se pueden usar en un producto ajeno |
| `src/libsync` (protocolo) | **Nada** | Los espacios de nombres `nextcloud.org/ns` y `owncloud.org/ns` son el protocolo y se quedan |

Hoy solo tres textos visibles llevan «Nextcloud» escrito a mano: el aviso legal, «Nextcloud Talk» y «Nextcloud Assistant». Los dos últimos solo salen si el servidor anuncia esas funciones, y el nuestro no lo hará. Todo lo demás sale de `APPLICATION_NAME`.

**c) Cómo mantenerlo**
- **Repositorio público `CMEDUCATIVA/cm-desktop-connector`**, como fork de `nextcloud/desktop`. Así se cumple la GPL publicando el código, y se pueden traer sus versiones nuevas con `git merge`.
- **Cambios mínimos y localizados** (tabla anterior): cada versión de Nextcloud se integra casi sin conflictos.
- **Versión:** la de Nextcloud más un sufijo propio, por ejemplo `35.0.50-cm.1`. Así se sabe de qué versión de Nextcloud parte.
- **Compilación de Windows en GitHub Actions** con el flujo que ya trae (`.github/workflows/windows-build-and-test.yml`, KDE Craft, Qt 6.11.2, MSVC 2022), sin montar Craft en este equipo.
- **Instalador** en `CMEDUCATIVA/cm-desktop-connector-releases`, como los de Cmcoordinator y SaraIA.
- **Plataformas:** primero Windows; macOS y Linux después, con sus flujos (`macos-*.yml`, `linux-appimage.yml`).

**d) Licencia y marca**
- **GPL-2.0-or-later:** código público, avisos de copyright conservados, la licencia incluida en el instalador.
- **Marca:** no usar el nombre ni el logo de Nextcloud en el producto. Decir «basado en Nextcloud Desktop» como hecho debería ser aceptable, pero conviene revisar las normas de marca de Nextcloud antes de publicar. **No se han consultado en este análisis.**

### 3.8 Fases propuestas

| Fase | Contenido | Prueba |
|---|---|---|
| 1 | Estado, OCS, Basic con token pegado a mano, PROPFIND, GET y `etag` recursivo. **Solo descarga.** | `nextcloudcmd` (sin interfaz) contra el CDE de pruebas: baja el árbol de un proyecto; un cambio en el navegador llega en ≤ 30 s. |
| 2 | PUT, MKCOL, MOVE, DELETE con permisos, versiones, papelera, 412 y 507, y subida a trozos v2. Diseño en el apartado 3.10. | Subir, renombrar y borrar desde el escritorio y verlo en el explorador con quién y cuándo. Alumno con «Descargar» no puede subir. Cuota llena → 507. |
| 3 | Fecha de modificación (`X-OC-Mtime`) y suma de comprobación | La fecha del equipo se conserva al subir y al bajar |
| 4 | Login Flow v2, página `conexion` y revocación | Alta desde el programa; revocar en `/my/access_token` corta el acceso |
| 5 | CM Desktop Connector: marca, GUID, esquema `cmdc`, compilación en GitHub Actions e instalador | Instalarlo junto a un Nextcloud oficial sin conflicto; conectar escribiendo solo `https://servidor` (redirección de `status.php`); alta con `cmdc://` desde la página `conexion` |
| 6 | Aviso inmediato (opcional) | Un cambio llega sin esperar 30 s |

**Pruebas transversales:**
- raíz, hijo, nieto y otro árbol independiente, según la gobernanza por árbol;
- alumno, docente que gobierna y administrador, con cuentas reales de cada alcance;
- todo en DEV antes que en producción.

### 3.9 Clasificación, efectos e impacto

- **Clasificación:** cambio **aditivo** en el servidor (rutas y servicios nuevos), con un efecto compartido, el trigger de `revision` en `almacenamiento_nodos`.
- **Lo que no cambia:** la API del explorador y la lógica de permisos.
- **Seguridad:**
  - el token da acceso a todo lo que su usuario puede ver;
  - nombre por equipo y revocación;
  - nunca se registra en logs;
  - límite de intentos fallidos de Basic.
- **Revertir:** quitar las rutas (el cliente deja de conectar) y la migración (columna y trigger), sin pérdida de datos. Lo subido desde el escritorio son versiones normales.

### 3.10 Diseño detallado de la fase 2: escribir desde el escritorio

Base: el código de producción (informe 0004, apartado 7) y el contrato del cliente (informe 0004, apartados 7.3 y 7.6). La memoria RAG no se consulta, por orden del usuario (informe RAG 0003).

#### 3.10.1 Principio

La pasarela no decide nada por su cuenta: traduce. Cada verbo de WebDAV llama a la misma operación que usa el explorador (`Almacenamiento::Operaciones`). Así se aplican la matriz de cada proyecto, las carpetas del sistema, la cuota, las versiones, la papelera y el registro de actividad, todo igual que en el navegador. Las letras de `oc:permissions` salen de esas mismas comprobaciones, para que el cliente no intente lo que el servidor va a rechazar.

#### 3.10.2 Letras de cada elemento

Una pieza nueva, `Escritorio::Letras`, responde «¿puede?» sin lanzar errores. Para no tener dos reglas, `Operaciones` gana un método público `permitido?(ruta, accion)`. Ese método ejecuta las mismas comprobaciones que `escribible!`/`propia!` (nivel de la matriz y `del_sistema!`) y devuelve `false` si lanzan `Almacenamiento::Error`. `escribible!` sigue igual. Así la regla está en un solo sitio.

| Elemento | Letras (además de `G`) | Comprobación |
|---|---|---|
| Raíz (la lista de proyectos) | ninguna | El escritorio no crea proyectos |
| Carpeta de un proyecto | `C` si puede `subir` en `/`; `K` si puede `carpeta_nueva` en `/`; **`D`** si puede `eliminar` en `/`; **`N`** si puede `renombrar` en `/`; **`V`** si puede `mover` en `/` | Mandan los permisos del Almacenamiento (decisión del usuario del 2026-12-16; 3.10.7) |
| Carpeta | `D` `eliminar`, `N` `renombrar` y `V` `mover`, comprobados en la propia carpeta (como `escribible!`); `C` `subir` y `K` `carpeta_nueva` dentro de ella (como `propia!`) | Carpeta del sistema: sin `D N V`. Dentro de una del sistema: sin `C K`. |
| Archivo | `W` `version_subir`, `D` `eliminar`, `N` `renombrar` y `V` `mover`, comprobados en su carpeta | Dentro de una carpeta del sistema: sin `W N V`; `D` según la matriz |

- **Coste:** las comprobaciones de los archivos se guardan por pareja (carpeta, acción). Un PROPFIND de una carpeta con 500 archivos hace como mucho cinco consultas de nivel, no 2 500.
- **Paso sin nivel:** una carpeta que solo se ve «de paso» hacia otra con nivel (`Acceso#paso?`) queda con `G`.
- **Aplicación:** `Listado` deja de usar `LEER` y pide las letras a `Escritorio::Letras` al construir cada `Elemento`.

#### 3.10.3 Rutas y controlador

- `config/routes.rb:318`: `via: %i[propfind get head put mkcol move delete]`. Rails ya admite los verbos de WebDAV (PROPFIND funciona hoy).
- `AlmacenamientoEscritorioController#dav` reparte por verbo. La lógica de escribir va a un servicio nuevo, `Escritorio::Escritura` (< 250 líneas), para que el controlador siga siendo pequeño.
- **Sin interruptor** (decisión 9 del usuario): la matriz de cada proyecto ya decide quién escribe. Para volver atrás se despliega la versión anterior (3.10.10).
- `capacidades` anuncia `dav.chunking: "1.0"` y `files.chunked_upload.max_size` (el tamaño de cada trozo, por debajo del límite del proxy), para que el programa use los trozos v2 (3.10.4 bis).
- El `rescue_from` actual se queda para PROPFIND, GET y HEAD. Para escribir, `Escritura` traduce los errores según el verbo (3.10.5) y pone siempre el texto del error (el `I18n` del servicio) en `OC-ErrorString`, que el cliente enseña.
- **Aviso al navegador:** con lo que devuelve cada operación (`[resultado, carpetas]`) se llama a `Almacenamiento::Difusion.cambio`, como hace la API del explorador (`con_tarea`). Así quien tenga el explorador abierto ve el cambio al momento.

#### 3.10.4 Cada verbo

Las rutas se resuelven como en `Listado#elemento`. El primer segmento es el proyecto (`Listado#proyectos`); el resto, normalizado con `Rutas.normalizar`, es la ruta interna en su almacenamiento. Las zonas virtuales no existen (`Rutas.virtual?` → 404).

**PUT (subir o sustituir)**
1. Si la ruta es la raíz o la carpeta de un proyecto: 403.
2. Si el nombre acaba en `-chunking-<n>-<n>-<n>` (trozos v1 de un programa que no leyó `dav.chunking`): **400** con mensaje. Con la capacidad anunciada, el programa usa los trozos v2 (3.10.4 bis).
3. Si la carpeta madre no existe: 409. Si la ruta es una carpeta: 409.
4. `If-Match` presente:
   - el archivo no existe → 412;
   - el `etag` actual (`Listado`: `f<Drawio::Revision>`) es distinto → **412**, sin escribir nada. El cliente vuelve a mirar el servidor y, si los dos cambiaron, deja una copia en conflicto en el equipo.
5. Sin `If-Match` y el nombre ya existe (dos equipos a la vez): se sustituye como versión nueva. La versión del otro queda en el historial: no se pierde nada.
6. El cuerpo es `request.body` (Puma lo guarda en un fichero temporal si es grande). Si su tamaño no coincide con `Content-Length`: 400 y nada guardado.
7. Antes de escribir, `Cuota.archivo_cabe!` (máximo por archivo) → **413**. Después, `Operaciones#subir(ruta, cuerpo, "replace", agrupar: false, repetir: false)`. Con `repetir: false`, un reenvío del mismo contenido (respuesta perdida) no crea otra versión. `:quota` de `Cuota.cabe!` → **507**.
8. Respuesta: **201** si es nuevo, **204** si sustituye. Cabeceras:
   - `ETag` y `OC-ETag`, con el mismo `etag` que dará después el PROPFIND (si no, el cliente volvería a bajar el archivo);
   - `OC-FileId`, con el mismo valor que envía hoy la descarga (`oc:id`).
   No se responde `X-OC-MTime: accepted`: la fecha llega en la fase 3. El cliente solo lo anota en su registro.

**MKCOL (carpeta nueva)**
- `Operaciones#crear_carpeta(ruta)`.
- **201** con `OC-FileId`; el cliente pide después sus letras por PROPFIND.
- Ya existe: **405**. Falta la carpeta madre: **409**. Raíz o carpeta de proyecto: 405. Cuerpo no vacío: 415.

**MOVE (renombrar o mover)**
1. `Destination` es una ruta codificada (el cliente no manda la URL). Si llega una URL, se toma su ruta. Tiene que empezar por la base de la pasarela y el mismo `login`; si no, 400.
2. **La carpeta de un proyecto:**
   - **renombrarla** (el destino también está en la raíz) cambia el nombre del proyecto en el CDE si la persona puede `renombrar` en la carpeta principal del proyecto (matriz del Almacenamiento, 3.10.7). El cambio lo aplica el servicio del núcleo (`Projects::UpdateService`) después de esa comprobación. Sin permiso: 403 con mensaje y el programa le devuelve su nombre. Si el nombre nuevo coincide con otro de tus proyectos del escritorio: 409, porque el listado le añadiría el identificador y el programa vería otra carpeta. `oc:id` (`p<id>`) no cambia: los demás equipos solo la renombran, sin volver a bajar nada;
   - **moverla dentro de la carpeta de otro proyecto** lo hace subproyecto de ese otro, y **sacarla a la raíz** lo hace proyecto principal. Lo hace el mismo servicio del núcleo, con sus permisos. Detalle en 3.10.4 ter.
   - Un archivo o una carpeta normal no puede ir a la raíz: la raíz solo tiene proyectos (403 con mensaje).
3. **Otro proyecto:** se mueve de verdad, con su historial y su `oc:id` (3.10.4 ter).
4. Mismo proyecto:
   - misma carpeta madre: `Operaciones#renombrar(ruta, nombre_nuevo)`;
   - mismo nombre: `Operaciones#mover([ruta], carpeta_destino)`;
   - las dos cosas: `Operaciones#mover([ruta], carpeta_destino, {}, {ruta => nombre_nuevo})`.
5. Destino ocupado: **409**, sin `Overwrite` (no se sustituye nada al mover).
6. Respuesta: **201** exacto (el cliente no acepta 204). `oc:id` no cambia: `Arbol#reubicar` actualiza el mismo nodo.

**DELETE (a la papelera)**
- `Operaciones#borrar([ruta])` → papelera durante 30 días, restaurable desde el explorador.
- **204**. No existe: **404**, que el cliente da por bueno.
- **Carpeta de un proyecto:** **archiva el proyecto** en el CDE si la persona puede `eliminar` en su carpeta principal (matriz del Almacenamiento, 3.10.7); lo aplica el servicio de archivar del núcleo → 204. Es lo que más se parece a la papelera de Nextcloud: deja de verse para todos y se recupera desde Administración › Proyectos. Borrar un proyecto de OpenProject para siempre no tiene papelera y se lleva también sus paquetes de trabajo, por eso no se hace desde un equipo. Sin permiso: 403, y el programa vuelve a poner la carpeta. Para dejar de sincronizar un proyecto sin archivarlo está la pestaña Proyectos.
- Raíz: 403. Carpeta del sistema: 403 con su mensaje.

#### 3.10.4 bis Subida a trozos (v2)

Lo que hace el programa con un archivo de más de 100 MiB cuando el servidor anuncia `dav.chunking` = 1.0 (`propagateuploadng.cpp`):

| Paso | Petición del programa | Lo que hace la pasarela |
|---|---|---|
| Empezar | `MKCOL <base>/remote.php/dav/uploads/<login>/<id>` con `Destination` y `OC-Total-Length` (`:272-278`) | Comprueba **antes de recibir nada**: permiso de `subir` o `version_subir` en el destino (403), máximo por archivo (413) y cuota (507). Crea la carpeta temporal del envío. **201.** |
| Trozo | `PUT …/<id>/<número>` con `OC-Chunk-Offset`, `Destination` y `OC-Total-Length` (`:378-387`) | Guarda el trozo tal cual. **201.** |
| Reanudar | `PROPFIND …/<id>` (`LsColJob`, `:102`) | Lista los trozos con su `getcontentlength`. Un envío cortado sigue donde se quedó. |
| Abandonar | `DELETE …/<id>` (`:118`) | Borra la carpeta temporal. **204.** |
| Terminar | `MOVE …/<id>/.file` al destino, con `OC-Total-Length`, `X-OC-Mtime` e `If: <destino> (["etag"])` si sustituye (`:305-332`) | Une los trozos en orden; si el total no coincide: 400. Compara el `etag` del `If` (412). Después, lo mismo que un PUT: `Operaciones#subir`. **201** si es nuevo, **204** si sustituye, con `ETag` y `OC-FileID` (`:525-550`). Borra los trozos. |

- **Ruta nueva:** `remote.php/dav/uploads/:login/:id(/:trozo)`, con `via: %i[mkcol put propfind delete move]`. Solo para el propio `login`.
- **Dónde se guardan:** una carpeta temporal por persona y envío, fuera del almacenamiento: los trozos no son archivos del CDE, no cuentan en la cuota y no se ven en el explorador.
- **Limpieza:** los envíos sin terminar en 24 horas se borran (tarea diaria, como `PurgarPapeleraJob`).
- **Espacio en disco:** al empezar se comprueba también `Cuota.disco_libre` con el doble del total (trozos más archivo final).

#### 3.10.4 ter Como en Nextcloud: mover entre proyectos y proyectos dentro de proyectos

**Mover archivos y carpetas a otro proyecto.** Operación nueva `Arbol#mover_a_proyecto` (o en `Operaciones`, junto a `mover`):
- **Permisos:** los mismos que al mover dentro de un proyecto, `mover` en el origen y en el destino. También las mismas reglas de las carpetas del sistema.
- **Cuota:** si el destino es de otro árbol, se comprueba la cuota de la raíz del destino → 507.
- **Qué hace:** cambia de proyecto los nodos (`project_id`, `ruta` y `carpeta`) en una transacción. Las versiones y sus ficheros van con ellos: se conservan el historial y el `oc:id`, como en Nextcloud. Registra la actividad en los dos proyectos y avisa a los dos en tiempo real (`Difusion`).
- **Por verificar al desarrollar:**
  - los permisos por carpeta (`almacenamiento_permisos`) de lo movido: se quitan y toma los del destino;
  - los adjuntos de módulos ubicados en lo movido (`Ubicaciones`), que son del proyecto de origen: vuelven a «Por ubicar» del origen;
  - los vínculos de Autodesk de lo movido.

**Proyectos dentro de proyectos.** Para que mover una carpeta de proyecto dentro de otra funcione como en Nextcloud, **el escritorio tiene que enseñar los subproyectos dentro de la carpeta de su padre**. Hoy los enseña todos en la raíz.
- **Listado:**
  - un proyecto elegido cuyo padre también está elegido aparece dentro de la carpeta del padre, junto a sus carpetas. Si no, aparece en la raíz;
  - si su nombre coincide con una carpeta del padre, se le añade el identificador, como ya se hace entre proyectos.
  - `Listado#elemento` resuelve cada segmento mirando primero los subproyectos y después los nodos.
- **Cambio en los equipos:** el `oc:id` de cada proyecto (`p<id>`) no cambia, así que el programa **mueve** las carpetas de los subproyectos dentro de la de su padre, sin volver a descargar nada.
- **Mover la carpeta de un proyecto:**
  - dentro de la de otro proyecto → nuevo padre. Hace falta `mover` en la carpeta principal del proyecto que se mueve y `mover` en la del nuevo padre, como al mover una carpeta normal: origen y destino;
  - a la raíz → proyecto principal, con `mover` en su carpeta principal.
  - Lo aplica el servicio del núcleo (`Projects::UpdateService`) después de esas comprobaciones. Si cambia de árbol, se comprueba la cuota de la nueva raíz.
  - Al cambiar de padre cambia también quién gobierna desde arriba: quien gobernaba el padre viejo deja de gobernarlo y quien gobierna el nuevo empieza (`Permisos.gobierna?`). Los permisos por carpeta del proyecto movido no cambian.
- **Lo único que no tiene equivalente:** meter un proyecto dentro de una carpeta normal de otro proyecto. En el CDE un proyecto solo puede colgar de otro proyecto (403 con mensaje).
- **Por verificar al desarrollar:** el núcleo exige sus propios permisos en `Projects::UpdateService` y en el servicio de archivar. Como manda el Almacenamiento, la pasarela los llamará tras su propia comprobación de forma que el núcleo no los rechace por otros permisos (por ejemplo, con el usuario de sistema), y anotará en la actividad quién lo pidió. Falta ver cómo deja el núcleo el autor del cambio en el diario del proyecto.

#### 3.10.5 Errores

| `Almacenamiento::Error` | PUT | MKCOL | MOVE | DELETE |
|---|---|---|---|---|
| `:not_found` | 409 (falta la carpeta madre) | 409 | 404 | 404 |
| `:forbidden` (matriz, sistema) | 403 | 403 | 403 | 403 |
| `:conflict` | 409 | 405 | 409 | 409 |
| `:invalid_path` (nombre no válido o reservado) | 400 | 400 | 400 | 400 |
| `:quota` | 507 (cuota) o 413 (máximo por archivo) | — | — | — |
| `:not_supported` (adjuntos de módulos, proyecto dentro de una carpeta normal) | 403 | 403 | 403 | 403 |

Siempre con `OC-ErrorString`. Así el usuario lee en el programa lo mismo que leería en el navegador.

#### 3.10.6 Que los equipos vean las letras nuevas

- **Tarea nueva** `rake almacenamiento:escritorio:renovar`: renueva las revisiones de carpetas y proyectos (la parte SQL de `restaurado`) **sin cambiar la huella**. Se ejecuta justo después de desplegar la fase 2, y también si se vuelve atrás.
- **Nombre del proyecto:** el `etag` de la raíz ya incluye el nombre de cada proyecto (`listado.rb`, `raiz`). Un proyecto renombrado desde el CDE o desde un equipo llega a todos en el siguiente sondeo.
- **Matriz:** una migración nueva añade un trigger en `almacenamiento_matrices`, como el de `almacenamiento_permisos`. Un cambio de la matriz renueva las revisiones de todas las carpetas del proyecto.
- **Miembros y roles:** se suscribe a los avisos del núcleo de cambios de miembros (por verificar el nombre del evento, informe 0003, 7.5) y renueva las revisiones de ese proyecto. Si el núcleo no da un aviso fiable, queda como límite conocido: el escritorio lo ve con el siguiente cambio en la carpeta o con `renovar`.

#### 3.10.7 Gobernanza por árbol

**Mandan los permisos del Almacenamiento** (decisión del usuario del 2026-12-16, comprobado en `acceso.rb`). La pasarela no tiene reglas propias: todo pasa por `Acceso#puede_accion?(carpeta, accion)` del proyecto de cada carpeta.

| Quién | Nivel en cada carpeta | En el escritorio |
|---|---|---|
| **Quien gobierna:** administrador del sistema; quien tiene «Administrar el almacenamiento» en el proyecto o «Administrar el almacenamiento de los subproyectos» en un antecesor (`Permisos.gobierna?`) | Administrar en todo; nada lo reduce | Todas las letras, también en la carpeta principal del proyecto |
| **Quien supervisa desde arriba** («Ver el almacenamiento de los subproyectos» en un antecesor) | Al menos Descargar en todo | Solo lectura donde no tenga más |
| **Miembro del proyecto** (él o sus grupos) | El de «Configuración de permisos» de la carpeta más cercana hacia arriba. Una subcarpeta puede subirlo, bajarlo o quitarlo (`sin_acceso`). Vale el mayor entre la persona y sus grupos. | Cada carpeta con sus letras: una con Editar y otra de solo lectura en el mismo proyecto |
| Miembro sin nivel en una carpeta | `sin_acceso` | No aparece, o aparece vacía si es el paso hacia otra con nivel (`paso?`) |
| Zona privada (`ZonasPrivadas`) | Solo lo dado dentro de la zona; no hereda ni cuenta la supervisión | Igual que en el navegador |
| Carpetas del sistema | Solo quien administra; SYSTEM, solo el administrador global | Sin crear, renombrar ni mover dentro |

- **Qué permite cada nivel lo dice la matriz de cada proyecto** (`Matriz.de(project)`), que quien gobierna cambia en Ajustes › Permisos. Si la cambia, las letras cambian (trigger nuevo, 3.10.6).
- **La carpeta del proyecto** sigue la misma regla, en su carpeta principal (`/`): renombrar, mover y borrar exigen `renombrar`, `mover` y `eliminar` en `/`. Con la matriz por defecto, eso es Editar en la carpeta principal; quien gobierna puede exigir más subiendo esas acciones en la matriz.
- **Atención:** esas tres acciones en la carpeta del proyecto cambian el proyecto para todos sus miembros (nombre, padre o archivado). Con la matriz por defecto, cualquiera con Editar en la carpeta principal podría hacerlo. Si debe ser solo quien gobierna, basta con subir esas acciones a Administrar en la matriz, o con no dar Editar en la carpeta principal.

Cada carpeta de proyecto lleva su propio `Acceso` (`Seleccion`). Por eso:
- quien gobierna una raíz o un padre tiene «administrar» en sus hijas y nietas (`Acceso#administrador?` → `Permisos.gobierna?`) y todas las letras en ellas;
- quien solo es miembro de una hija no recibe letras en el padre ni en otra rama;
- un árbol independiente no aparece.

Las pruebas lo comprueban con cuentas de cada alcance (3.10.9).

#### 3.10.8 Ficheros

Servidor (`plugins/almacenamiento`, repositorio del CDE):

| Fichero | Cambio |
|---|---|
| `config/routes.rb` | `:318`, los cuatro verbos |
| `app/controllers/almacenamiento_escritorio_controller.rb` (184) | Reparto por verbo, ruta de trozos y capacidades `dav.chunking` y `chunked_upload.max_size` (~ +40) |
| `app/services/almacenamiento/escritorio/subidas.rb` | **Nuevo** (~150): subida a trozos v2 (3.10.4 bis) |
| `app/workers/` o `lib/tasks/escritorio.rake` | Limpieza diaria de envíos sin terminar |
| `app/services/almacenamiento/escritorio/escritura.rb` | **Nuevo** (~220): PUT, MKCOL, MOVE, DELETE, `Destination`, la carpeta del proyecto (renombrar y quitar de la selección) y errores |
| `app/services/almacenamiento/escritorio/letras.rb` | **Nuevo** (~90): letras con caché por (carpeta, acción) |
| `app/services/almacenamiento/escritorio/listado.rb` (118) | Sin `LEER`; letras de `Letras` |
| `app/services/almacenamiento/operaciones.rb` | `permitido?(ruta, accion)` público, sobre `escribible!`/`propia!` |
| `db/migrate/<fecha>_revisiones_del_escritorio_por_matriz.rb` | **Nuevo**: trigger en `almacenamiento_matrices` (con `down`) |
| `lib/tasks/escritorio.rake` | Tarea `renovar` |
| `config/locales/*.yml` | Mensajes nuevos (renombrar, mover o archivar un proyecto sin permiso, nombre repetido, proyecto dentro de una carpeta normal, trozos v1) |
| `app/services/almacenamiento/arbol.rb` | `mover_a_proyecto` (3.10.4 ter) |
| `app/services/almacenamiento/escritorio/listado.rb` | Además: subproyectos dentro de la carpeta de su padre (3.10.4 ter) |
| `README.md` | «Programa de escritorio»: fase 2 |
| `spec/…` | Pruebas de 3.10.9 |

**Cliente (este repositorio):** ningún cambio obligatorio. Ya sabe subir, crear, renombrar, mover y borrar, y quita el DENY en cuanto una carpeta tiene letras. La sugerencia B de la solicitud 0014 del gestor de proyectos (avisar «Solo lectura en el CDE») es un cambio aparte.

#### 3.10.9 Pruebas

En el servidor (RSpec del plugin), antes de desplegar:
1. **Letras:**
   - Descargar y Revisar → `G`.
   - Cargar → carpeta `GCK`, archivo `GW`.
   - Editar y Administrar → carpeta `GDNVCK`, archivo `GWDNV`.
   - Carpeta del sistema sin `D N V`; dentro, sin `C K W N V`.
   - Carpeta de proyecto sin `D N V`; raíz `G`.
   - Una matriz cambiada (`version_subir` = editar) quita la `W` en Cargar: **la matriz manda**.
2. **Árbol:** quien gobierna la raíz tiene letras en la hija y en la nieta; el miembro de la hija no tiene letras en la raíz ni en una hermana; un árbol independiente no aparece.
3. **PUT:**
   - nuevo → 201 con `ETag`/`OC-FileId`, y PROPFIND da ese mismo `etag`;
   - sustituir con `If-Match` correcto → 204 y una versión más;
   - `If-Match` viejo → 412 y ninguna versión;
   - mismo contenido dos veces → ninguna versión más;
   - con «Descargar» → 403 con `OC-ErrorString`;
   - cuota llena → 507; mayor que el máximo → 413; `-chunking-` → 400;
   - cuerpo cortado → 400 y nada guardado;
   - falta la carpeta madre → 409.
4. **MKCOL:** 201 con `OC-FileId`; existe → 405; sin permiso → 403; falta la madre → 409; nombre reservado → 400.
5. **MOVE:**
   - renombrar → 201 y el mismo `oc:id`; mover → 201;
   - entre proyectos → 201, mismo `oc:id`, historial completo en el destino, cuota del destino comprobada (507 si no cabe), sin permiso en el destino → 403 y nada cambiado;
   - destino ocupado → 409; un archivo a la raíz → 403;
   - carpeta del sistema → 403;
   - `Destination` de otra cuenta → 400.
6. **DELETE:** 204 y el elemento en la papelera (restaurable); no existe → 404; carpeta de proyecto → archivada con `eliminar` en `/`, 403 sin él.
7. **Revisiones:** un PUT renueva la revisión de sus carpetas; un cambio de la matriz la del proyecto; `renovar` las de todos, sin cambiar la huella.
8. **Carpeta del proyecto:**
   - borrarla con `eliminar` en `/` → 204 y el proyecto archivado (recuperable); sin él → 403;
   - renombrarla con `renombrar` en `/` → 201, el proyecto cambia de nombre y su `oc:id` sigue igual; sin permiso → 403; con el nombre de otro de sus proyectos → 409;
   - moverla dentro de otra carpeta de proyecto → 201 y nuevo padre; a la raíz → proyecto principal; sin permisos → 403; dentro de una carpeta normal → 403;
   - el listado enseña la hija dentro del padre, con el mismo `oc:id`; un nombre repetido con una carpeta del padre lleva el identificador;
   - letras: `D`, `N` y `V` según `eliminar`, `renombrar` y `mover` en `/`; quien gobierna las tiene todas; una matriz con esas acciones en Administrar se las quita a quien solo tiene Editar.
10. **Permisos por persona** (cuentas reales de cada caso, en el mismo proyecto):
    - quien gobierna: todas las letras en todo;
    - quien supervisa desde arriba: solo lectura;
    - miembro con Editar en `/Planos` y Descargar en `/Contratos`: `/Planos` editable y `/Contratos` de solo lectura en el mismo equipo;
    - miembro sin acceso a `/Privado`: no le aparece; con nivel solo en `/Privado/Sub`: `/Privado` aparece vacía como paso, sin letras;
    - nivel dado a un grupo: cuenta el mayor entre la persona y sus grupos;
    - zona privada: no hereda de fuera;
    - quitar a alguien de un grupo, o cambiar su nivel en «Configuración de permisos» → sus letras cambian en el siguiente sondeo.
9. **Trozos v2:**
   - envío completo → 201 y una versión; sustituir con `If` correcto → 204; con `etag` viejo → 412 y ninguna versión;
   - sin permiso, sobre el máximo o sin cuota → 403, 413 o 507 en el MKCOL, antes de recibir trozos;
   - cortar y reanudar → el PROPFIND lista los trozos y termina bien;
   - total distinto de `OC-Total-Length` → 400 y nada guardado;
   - `DELETE` del envío y limpieza de los de más de 24 horas;
   - otra persona no puede ver ni tocar los trozos de un envío ajeno.

Con el programa real (CM Desktop Connector instalado, cuentas de prueba de cada alcance, en el entorno que diga la decisión 10):
- las carpetas pierden el DENY (`icacls`) tras `renovar`;
- crear, renombrar, mover y borrar en el equipo, y verlo en el explorador con quién y cuándo;
- editar el mismo archivo en el navegador y en el equipo → copia en conflicto en el equipo y ninguna pérdida;
- alumno con «Descargar» → sigue en solo lectura;
- mover a otro proyecto → llega con su historial; sin permiso, vuelve a su sitio con el aviso;
- al instalar la fase 2, las carpetas de los subproyectos pasan dentro de la de su padre sin descargar nada;
- archivo de más de 100 MiB (un modelo de Revit) → sube a trozos; cortar la red a mitad y ver que reanuda;
- borrar la carpeta de un proyecto → archivado y recuperable; renombrarla y moverla dentro de otro proyecto, con y sin permiso.

#### 3.10.10 Despliegue y vuelta atrás

1. **Antes:**
   - actualizar el clon local del servidor (el de `D:\CMProyectos-revit-add-in\cmproyectosbim-cde` es de octubre, `3a727a0c3`) desde `main`;
   - comprobar que producción sigue sin cambios pendientes en el plugin (el 2026-12-16 no los tenía);
   - verificar los límites de tamaño del proxy, de Puma y el `attachment_max_size` (informe 0003, 7.5).
2. **Desarrollo en una rama** con sus pruebas, y revisión.
3. **Despliegue** con el procedimiento habitual (`desplegar.sh`) y, justo después, `rake almacenamiento:escritorio:renovar`, para que los equipos lean sus permisos nuevos y quiten el solo lectura. Comprobar con el programa instalado en un equipo (lista de 3.10.9).
4. **Vuelta atrás:** desplegar la versión anterior, `rake db:migrate:down` de la migración del trigger y `renovar`. Los equipos vuelven a solo lectura. Lo ya subido se queda como versiones normales del CDE.

**Clasificación:** cambio aditivo en el servidor, con un efecto compartido (las letras del listado) y una migración pequeña reversible. Modificar producción necesita la autorización expresa del usuario para esa acción.

## 4. Decisiones del usuario

1. **Alumnos:** ¿cada alumno tiene su propio proyecto (o subproyecto de un curso), o es miembro de un proyecto común con su carpeta? Cambia qué se ve en la raíz y cómo se reparte la cuota.
2. **Nivel «Ver»:** ¿ocultar esos archivos en el escritorio (recomendado), o dar ese nivel por suficiente para descargar al sincronizar? Lo segundo cambia una regla de negocio.
3. **Zonas especiales:** ¿«Por ubicar», «Subproyectos» y los adjuntos de módulos ubicados en carpetas aparecen en el escritorio en solo lectura o se dejan fuera (recomendado al principio)?
4. **Mover entre proyectos** (decidido el 2026-12-16, «todo como Nextcloud»): se mueve de verdad, con historial e id, según los permisos (3.10.4 ter).
5. **Programa:** decidido el nombre «CM Desktop Connector», genérico para cualquier servidor. Queda: logo, si admite también servidores de Nextcloud reales y si se crean los repositorios públicos `cm-desktop-connector` y `cm-desktop-connector-releases`.
6. **Permiso del escritorio** (resuelto en la fase 1: basta poder entrar al Almacenamiento del proyecto, `Acceso#entrar?`): ¿basta con el nivel de cada carpeta (todo miembro con acceso puede sincronizar), o se exige el permiso de rol «Usar la API del Almacenamiento» de UI-64, o uno nuevo «Usar el programa de escritorio»? Si los alumnos deben sincronizar, la primera o la tercera.
7. **Cambios sin commit en producción** (resuelto: el 2026-12-16 `plugins/almacenamiento` no tiene cambios pendientes; la pasarela está en `0077f5a0dc`) (UI-64 y otros, 51 ficheros): ¿quién los sube a GitHub y cuándo? Hay que hacerlo antes de cualquier actualización de producción y antes de construir la pasarela encima.
8. **Guardados seguidos** (decidido el 2026-12-16, como Nextcloud): cada guardado es una versión nueva (`agrupar: false`). Solo no se crea versión si el contenido es idéntico (`repetir: false`). Efecto: el historial y la cuota crecen con cada guardado. Nextcloud aclara las versiones antiguas con el tiempo; el CDE no lo hace hoy.
9. **Activación** (decidido el 2026-12-16): sin interruptor; la fase 2 funciona para todos en cuanto se despliega, según la matriz de cada proyecto.
10. **Dónde probar con el programa real:** ¿en DEV (192.168.1.62, al que esta sesión no tiene acceso) o en producción con un proyecto y cuentas de prueba (alumno, docente que gobierna y administrador)? Las dos opciones necesitan la autorización del usuario.
11. **Archivos de más de 100 MiB** (decidido el 2026-12-16): subida a trozos v2 dentro de la fase 2 (3.10.4 bis).
12. **La carpeta de un proyecto** (decidido el 2026-12-16: «todo es posible como Nextcloud», según los permisos):
    - renombrarla → nombre del proyecto;
    - moverla → nuevo padre o proyecto principal; el escritorio enseña los subproyectos dentro de su padre (3.10.4 ter);
    - borrarla → archivar el proyecto, recuperable como la papelera de Nextcloud;
    - **quién puede:** lo dicen los permisos del Almacenamiento (`renombrar`, `mover` y `eliminar` en la carpeta principal, según la matriz), no los del núcleo (3.10.7).
