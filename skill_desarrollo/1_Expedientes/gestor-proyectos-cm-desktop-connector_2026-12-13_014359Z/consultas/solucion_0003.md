---
version: "0003"
fecha: "2026-12-15"
---

# Solución · Gestor de proyectos de CM Desktop Connector (UI-87)

Versión del documento: 0003

La versión 0001 proponía el diseño; la 0002, la solución para desarrollarlo: la arquitectura y el orden de entrega del prototipo aprobado, UI-87 v26 (solicitud 0004). Esta versión añade el apartado 6, el cierre e inicio de sesión dentro del cuerpo (solicitud 0005); lo anterior sigue vigente.

## 1. Contraste

| Hallazgo o decisión | Evidencia local | Fuente RAG | Coincidencia o discrepancia | Resolución y prueba |
|---|---|---|---|---|
| La gestión está repartida (ventana QML, Ajustes, asistente aparte) | informe 0002, apartado 2 | No recuperado (6 consultas) | Discrepa con UI-87: una sola ventana | `MainWindow` reúne todo; se prueba abriendo cada parte desde el menú y la bandeja |
| Las páginas General, Avanzado y Red ya existen como `QWidget` | `generalsettings.h:30`, `advancedsettings.h:25`, `networksettings.h:30` | No recuperado | Coincide con UI-87 v21–v22 («tal cual están ahora») | Se reutilizan dentro de pestañas; sin duplicar opciones |
| Pausa, sincronizar ahora y estado ya existen | `systray.cpp:1051-1121`, `folderman.h:142` | No recuperado | Coincide | El panel de control llama a esas funciones |
| La lista de proyectos funciona en `ProjectsSettings` | `projectssettings.cpp` | No recuperado | Coincide; le falta exponer un resumen | Señal `summaryChanged` (aditiva) para las estadísticas |
| La bandeja tiene 7 acciones | `systray.cpp:558-602` | No recuperado | Discrepa con UI-87 v26 (dos acciones) | Se reduce a «Abrir CM Desktop Connector» y «Salir»; prueba que cuenta las acciones |
| Las pruebas no se compilan en Craft | `craftmaster.ini:39` | No recuperado | Bloquea ejecutarlas con `compilar_rapido.ps1` | Compilación de pruebas aparte con `BUILD_TESTING=ON`; si no es posible, se declara pendiente |

## 2. Arquitectura

```text
ownCloudGui ──posee──► MainWindow (QMainWindow, una por programa)
   ▲                    ├─ menú: Archivo · Sincronización · Ver · Opciones · Ayuda   (acciones con ✓)
   │                    ├─ UpdateBanner        aviso amarillo (entrega 6)
   │                    ├─ InfoPanel
   │                    │    ├─ AccountPanel      selector de cuenta, Ir a la carpeta, Abrir el CDE
   │                    │    ├─ StatsPanel        Disco C:, Archivos descargados, Mis proyectos (SegmentedBar)
   │                    │    └─ SyncControlPanel  estado, pausa, sincronizar, pausar durante, modo ligero
   │                    ├─ MainTabs           Proyectos · Actividad fijas; General · Red y proxy · Avanzado se cierran
   │                    │    ├─ ProjectsSettings  (entrega 1) → ProjectsView con modelo propio (entrega 2)
   │                    │    ├─ ActivityView      tabla sobre ActivityListModel
   │                    │    ├─ GeneralSettings / NetworkSettings / AdvancedSettings  (se reutilizan)
   │                    │    └─ AccountSetupPage  alta de cuenta en el cuerpo (entrega 4)
   │                    └─ barra de estado
Systray (bandeja) ──doble clic / «Abrir»──► ownCloudGui::slotShowMainWindow()
                 └─ menú: «Abrir CM Desktop Connector» · «Salir»
```

**Reglas de la arquitectura:**
- **Un tipo por archivo**, todos en `src/gui/mainwindow/`, como `tray/` o `wizard/`. Las medidas y los colores van en `mainwindowmetrics.h`, sin números sueltos.
- **La ventana no sabe de red ni de carpetas:** cada panel lee de las fuentes del informe 0002 (`FolderMan`, `AccountManager`, `UserModel`, `ConfigFile`, `QStorageInfo`) y llama a las funciones existentes.
- **Propiedad:** `ownCloudGui` guarda la ventana en un `QPointer` y la crea la primera vez. Cerrarla con la × la oculta; «Salir» cierra el programa.
- **Las pestañas que se cierran** se destruyen al cerrarse, y sus ajustes ya están guardados al momento, como hoy. La lógica de pestañas (abrir, cerrar, alternar, pasar a la izquierda) vive en `MainTabs` y se prueba sin el resto de la ventana.
- **Textos** con `tr()`, en inglés en el código y en español en `translations/client_es.ts`, como el resto del programa.

## 3. Entregas

| # | Entrega | Contenido | Prueba |
|---|---|---|---|
| 1 | Ventana y bandeja | `MainWindow` con menú y ✓, panel de información (cuenta, estadísticas, control), pestañas Proyectos (la lista actual), Actividad (tabla básica), General, Red y proxy y Avanzado; barra de estado. Bandeja con dos acciones; doble clic abre la ventana; la × la oculta; al terminar el asistente se abre la ventana. | `MainTabs` (abrir, alternar, cerrar, vecino izquierdo); menú de la bandeja con dos acciones; proporciones de `SegmentedBar`. |
| 2 | Proyectos | Modelo propio (`ProjectsModel`) extraído de `ProjectsSettings`; columnas Nombre · Sincronizado · Tamaño · En el equipo · Pendiente · Modificado; panel del proyecto (Abrir carpeta, Ver en el CDE, Actividad, Quitar descarga del PC); menú contextual. | Modelo: lista, marcado de padres e hijos, guardar, error del CDE, búsqueda. |
| 3 | Actividad | Filtros (proyecto, tipo, búsqueda); columnas Nombre · Proyecto · Sincronizado · Tamaño · Modificado; panel del archivo con el aviso de conflicto o error abajo. | Modelo de tabla y filtros. |
| 4 | Alta de cuenta en el cuerpo | Pestaña «Nueva cuenta» con los tres pasos del asistente actual; el resto bloqueado; botones en el pie. | Pasos, cancelar, bloqueo. |
| 5 | Varias cuentas | El selector cambia todo el panel de cuenta. | Cambio de cuenta y estado por cuenta. |
| 6 | Aviso de actualización | Consulta de la última versión publicada, con límite de tiempo y reintentos acotados. | Respuesta correcta, mal formada y error del servidor. |

Cada entrega: código → `clang-format` → compilación con `F:\cmdc-craft\compilar_rapido.ps1` (instala sobre el programa) → pruebas → registro en `Auditoria/seguimiento_0004.md`. Al final, instalador con `compilar.ps1`.

## 4. Clasificación y reversión

- **Comportamiento compartido:** cambian la bandeja (de 7 a 2 acciones; el clic simple ya no abre la ventana emergente) y el final del asistente. Lo decidió el usuario en UI-87 v26.
- **Aditivo:** la ventana nueva y la señal de resumen de `ProjectsSettings`.
- **Reversión:** cada entrega es un commit propio y se revierte sin perder datos: la elección de proyectos está en el CDE, y los ajustes en `cmdesktopconnector.cfg`, que no cambia de formato.

## 5. Avisos (AGENTS.md)

- El cambio toca varios subsistemas (bandeja, ajustes, asistente, actualizador). Conviene abrir una incidencia de diseño y subir **un PR por entrega**, nunca todo junto.
- Ningún PR se abre de forma automática; los commits llevan `Assisted-by`.
- Las pruebas son obligatorias. Si no se pueden ejecutar en este equipo, se dice en la entrega.

## 6. Cierre e inicio de sesión en el cuerpo (solicitud 0005, 2026-12-15)

### Contraste

| Hallazgo o decisión | Evidencia local | Fuente RAG | Coincidencia o discrepancia | Resolución y prueba |
|---|---|---|---|---|
| «Cerrar sesión» de Nextcloud conserva la cuenta, olvida las credenciales y marca la cuenta como «sesión cerrada» | `accountstate.cpp:195` (`signOutByUi`), `accountsettings.cpp:481` | Informe RAG 0002: nada recuperado sobre el cliente | Coincide con la opción B elegida por el usuario | Se mantiene; `testAccountPanelLogsOutAndInAgain` |
| Solo el panel de cuenta escuchaba el estado de la cuenta | `mainwindow.cpp` sin `stateChanged` (grep) | — | Discrepa con lo pedido: el cuerpo seguía con los proyectos y «Al día» | `MainWindow::refreshBody()` escucha `stateChanged` y cambia el cuerpo |
| «Iniciar sesión» pedía las credenciales a las clases de Nextcloud, que abren un cuadro (`QInputDialog`) o una ventana de navegador (`BrowserReAuthWindow`) | `httpcredentialsgui.cpp:33-91`, `webflowcredentials.cpp:144` | — | Discrepa: el usuario quiere el formulario del cuerpo | Costura `CredentialsPrompt`: las dos clases preguntan primero a la ventana |
| Con usuario y contraseña, Nextcloud vuelve a detectar el tipo de autenticación y, si el CDE anuncia el inicio por navegador, no muestra nada (`Bad http auth type`) | `httpcredentialsgui.cpp:36-50`, `networkjobs.cpp:1236` | — | Defecto heredado | La costura se consulta antes de esa detección: la cuenta creada con contraseña vuelve a pedir contraseña |
| El formulario del paso 2 del alta está dentro de `AccountSetupTab`, atado a `AccountWizardController` | `accountsetuptab.cpp:365-404` | — | No se puede reutilizar tal cual (el controlador crea cuentas nuevas) | `SignInPage` reproduce el formulario con los mismos ayudantes (`MainWindowUtils::pageHeading`, `mutedLabel`, `errorLabel`); sin duplicar el controlador |
| La ventana principal se crea al abrirla por primera vez | `owncloudgui.cpp:703` | — | Una petición de credenciales anterior a la ventana no tendría dónde ir | `ownCloudGui` es la costura registrada: crea y muestra la ventana al recibir la petición |

### Causa y solución elegida

Causa confirmada: la ventana no observaba el estado de la cuenta y la petición de credenciales seguía el camino de Nextcloud (cuadros propios). Solución: la cuenta se conserva (como Nextcloud); el cuerpo muestra `SignInPage` mientras la cuenta actual está en «sesión cerrada» o «pidiendo credenciales»; las clases de credenciales preguntan a `CredentialsPrompt::current()` (ownCloudGui → MainWindow → SignInPage) antes de abrir nada; la respuesta vuelve por `setPasswordFromUser` / `setCredentialsFromUser` / `giveUpAsking`, y la cuenta se reconecta sola por el camino habitual (`slotCredentialsAsked` → `checkConnectivity`). Una contraseña rechazada vuelve a pedirse y la página lo dice. La misma página atiende la caducidad de sesión detectada por el CDE.

Alternativa descartada (opción A): quitar la cuenta al cerrar sesión. Más simple, pero pierde los proyectos marcados y da de baja las carpetas; el usuario eligió la B.

### Archivos

| Archivo | Cambio |
|---|---|
| `src/gui/creds/credentialsprompt.h/.cpp` | Nuevo: la costura (interfaz y puntero actual) |
| `src/gui/creds/httpcredentialsgui.h/.cpp`, `webflowcredentials.h/.cpp` | Preguntan a la costura; `setPasswordFromUser` / `setCredentialsFromUser` / `giveUpAsking` |
| `src/gui/mainwindow/signinpage.h/.cpp` | Nuevo: la página del cuerpo (contraseña o navegador con `Flow2Auth`) |
| `src/gui/mainwindow/mainwindowutils.h/.cpp` | Ayudantes compartidos con el alta: `mutedLabel`, `errorLabel`, `showError`, `setTextIfIdle`, `pageHeading` |
| `src/gui/mainwindow/accountsetuptab.h/.cpp` | Usa esos ayudantes (sin copia propia) |
| `src/gui/mainwindow/mainwindow.h/.cpp` | `refreshBody()`, `askPassword`, `askBrowserSignIn`, estado «Sesión cerrada en …» |
| `src/gui/mainwindow/accountpanel.h/.cpp` | «Iniciar sesión» pide la página (`signInRequested`); `selectAccount` |
| `src/gui/mainwindow/synccontrolpanel.h/.cpp` | `setSignedOut`: «Sesión cerrada», botones desactivados |
| `src/gui/owncloudgui.h/.cpp` | Implementa `CredentialsPrompt` y lo registra |
| `admin/cmdc/traducir_ventana_principal.py`, `translations/client_es.ts` | Cadenas nuevas |
| `test/testmainwindow.cpp` | Pruebas de la página, de la costura y del panel |

Clasificación: **comportamiento compartido** (las dos clases de credenciales de Nextcloud preguntan a la costura antes de sus cuadros; sin costura registrada se comportan como antes). Reversión: quitar el registro en `ownCloudGui` devuelve los cuadros de Nextcloud sin perder datos.

Contrato visual: la página usa la misma columna de 520 px, el mismo encabezado (icono `person` de 40 px, título 1,3×, descripción en gris) y los mismos campos que el paso 2 del alta; el botón «Iniciar sesión» / «Abrir el navegador» va a la derecha; estado y barra de actividad como en el alta; errores en rojo (`colorError`). Panel derecho en gris con «Sesión cerrada»; barra de estado «Sesión cerrada en <host>».

### Ajustes tras la primera instalación (09:40)

El registro enseñó tres cosas que la solución no preveía: el CDE no tiene `login/v2` (404, y `Flow2Auth` calla ante un 404); Nextcloud convierte toda cuenta `http` en `webflow` al cargarla, así que la petición llega por `WebFlowCredentials`; y al pasar por «desconectado» el cuerpo volvía a las pestañas, «Proyectos» pedía la lista y el 401 cerraba la sesión otra vez (comprobación de borrado remoto). Resolución: la página decide el formulario con `DetermineAuthTypeJob` como el alta y entrega la contraseña a las credenciales webflow; el navegador solo se abre al pulsar; la página se queda hasta «conectado»; tras entregar con la sesión cerrada se llama a `signIn()`. Pruebas `testWebFlowRequestTakesThePasswordWhenTheCdeAsksForOne` y `testSignInPageRunsTheBrowserFlowAndShowsItsError`.

