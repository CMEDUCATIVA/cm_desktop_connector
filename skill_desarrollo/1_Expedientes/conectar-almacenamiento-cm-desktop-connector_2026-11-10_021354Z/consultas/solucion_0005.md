---
version: "0005"
fecha: "2026-11-10"
---
# Solución 0005 — Conectar el Almacenamiento con cm_desktop_connector

Versión del documento: 0005

**Estado:** propuesta. Solo análisis; no se ha desarrollado nada.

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
| Mover solo dentro de un proyecto | `Arbol#mover` trabaja con `nodos` del proyecto | — | — | Un MOVE entre proyectos se resuelve con copiar + papelera, o se rechaza (decisión). |
| Página `conexion` en producción, no en GitHub | Leída por SSH (informe 0002, apartado 3.5): «API del Almacenamiento para la IA» (UI-64), JSON por proyecto, sin commit | No recuperada (vacío) | — | **No es un servidor de sincronización.** Se reutilizan sus piezas: `AlmacenamientoClaveExterna` y los servicios `Vista`/`Operaciones`/`Versiones`/`Papelera`. La pasarela WebDAV sería su hermana, no una copia. |
| Acceso a esa API | `Permisos.usa_api?`: administrador, quien gobierna o rol con «Usar la API del Almacenamiento» | — | — | Un alumno no la tiene por defecto. Decisión 6: ¿mismo permiso para el escritorio o uno propio? |
| Mover y copiar en esa API van por la cola (202) | `AlmacenamientoArchivosController#mover` → `Operaciones#mover` → `Cola` | — | — | El cliente exige un `MOVE` síncrono con 201. La pasarela mueve un elemento dentro del proyecto directamente con `Arbol` (como renombrar), comprobando la matriz. |
| Cambios de producción sin commit | 40 modificados y 11 nuevos; `desplegar.sh:269` hace `checkout -- .` | — | — | **Antes de desarrollar** hay que subirlos a GitHub o se pierden en la próxima actualización. Coordinar con la sesión de UI-64. |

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
| Cargar | `G` | `GCK` | Puede crear archivos y carpetas, pero no cambiar ni borrar |
| Editar / Administrar | `GWDNV` | `GWDNVCK` | Todo |
| Carpeta del sistema | — | Sin `D N V` | Como en el navegador |

**La matriz manda:** las letras salen de `Acceso#puede_accion?` de cada acción (subir, renombrar, mover, borrar, carpeta nueva), no de una tabla fija. Si el administrador cambia la matriz, el escritorio lo sigue.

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
- **Mover entre proyectos:** copiar + llevar el original a la papelera, o 403 con mensaje (decisión 4).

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
| 2 | PUT, MKCOL, MOVE, DELETE con permisos, versiones, papelera, 412 y 507 | Subir, renombrar y borrar desde el escritorio y verlo en el explorador con quién y cuándo. Alumno con «Descargar» no puede subir. Cuota llena → 507. |
| 3 | Trozos v2 y fecha de modificación | Archivo de más de 100 MiB; reanudar tras cortar la red |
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

## 4. Decisiones del usuario

1. **Alumnos:** ¿cada alumno tiene su propio proyecto (o subproyecto de un curso), o es miembro de un proyecto común con su carpeta? Cambia qué se ve en la raíz y cómo se reparte la cuota.
2. **Nivel «Ver»:** ¿ocultar esos archivos en el escritorio (recomendado), o dar ese nivel por suficiente para descargar al sincronizar? Lo segundo cambia una regla de negocio.
3. **Zonas especiales:** ¿«Por ubicar», «Subproyectos» y los adjuntos de módulos ubicados en carpetas aparecen en el escritorio en solo lectura o se dejan fuera (recomendado al principio)?
4. **Mover entre proyectos:** ¿copiar y llevar el original a la papelera, o rechazarlo con aviso?
5. **Programa:** decidido el nombre «CM Desktop Connector», genérico para cualquier servidor. Queda: logo, si admite también servidores de Nextcloud reales y si se crean los repositorios públicos `cm-desktop-connector` y `cm-desktop-connector-releases`.
6. **Permiso del escritorio:** ¿basta con el nivel de cada carpeta (todo miembro con acceso puede sincronizar), o se exige el permiso de rol «Usar la API del Almacenamiento» de UI-64, o uno nuevo «Usar el programa de escritorio»? Si los alumnos deben sincronizar, la primera o la tercera.
7. **Cambios sin commit en producción** (UI-64 y otros, 51 ficheros): ¿quién los sube a GitHub y cuándo? Hay que hacerlo antes de cualquier actualización de producción y antes de construir la pasarela encima.
