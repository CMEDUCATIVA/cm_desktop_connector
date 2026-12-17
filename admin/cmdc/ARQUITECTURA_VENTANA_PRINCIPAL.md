<!--
SPDX-FileCopyrightText: 2026 CM Educativa
SPDX-License-Identifier: GPL-2.0-or-later
-->

# Ventana principal de CM Desktop Connector (UI-87)

Este documento explica cómo está construida la ventana principal del programa: qué piezas tiene, quién crea a quién y
de dónde salen los datos que muestra. Está pensado para quien vaya a tocar ese código por primera vez.

El diseño de referencia es el prototipo **UI-87** (versión 26) de `/1_DIAGRAMA_DESARROLLO/Componentes.drawio`.

## Idea general

Todo se hace desde una sola ventana. El icono de la bandeja solo tiene dos opciones, «Abrir CM Desktop Connector» y
«Salir»; con doble clic sobre el icono se abre la ventana. La × de la ventana y «Archivo → Minimizar» (Ctrl+M) la
**ocultan**, no cierran el programa: el programa se cierra con «Archivo → Salir» o con «Salir» del icono. Ocultarla es
lo que hace Qt por sí solo al cerrar una ventana cuando `quitOnLastWindowClosed` está desactivado (`Application` lo
desactiva); la ventana no debe rechazar el cierre, porque en Qt 6 salir del programa cierra antes todas las ventanas y
se cancela si alguna se niega.

La ventana está hecha con Qt Widgets (no QML), en `src/gui/mainwindow/`. La pestaña Proyectos es propia
(`ProjectsTab`); General, Red y proxy y Avanzado reutilizan las páginas de ajustes que ya existían (`GeneralSettings`,
`NetworkSettings`, `AdvancedSettings`).

```
ownCloudGui ──posee──▶ MainWindow (QMainWindow)
                         ├─ barra de menús: Archivo · Sincronización · Ver · Opciones · Ayuda
                         ├─ panel de información
                         │    ├─ AccountPanel       cuenta, servidor, «Ir a la carpeta», «Abrir el CDE»
                         │    ├─ StatsPanel         Disco · Archivos descargados · Mis proyectos (3 × SegmentedBar)
                         │    └─ SyncControlPanel   estado, pausa, sincronizar, pausar durante…, modo ligero
                         ├─ MainTabs (QTabBar + QStackedWidget)
                         │    ├─ Proyectos   (fija)       ProjectsTab
                         │    │     ├─ buscador + filtro + Seleccionar todo · Quitar todo
                         │    │     ├─ QTreeView ◀ ProjectsFilterModel ◀ ProjectsModel ◀ ProjectSyncTracker
                         │    │     ├─ ProjectDetailPanel (proyecto elegido y sus acciones)
                         │    ├─ Actividad   (fija)       QTableView ◀ QSortFilterProxyModel ◀ FileActivityModel ◀ FileActivityTracker
                         │    ├─ General     (se cierra)  GeneralSettings
                         │    ├─ Red y proxy (se cierra)  NetworkSettings
                         │    └─ Avanzado    (se cierra)  AdvancedSettings
                         └─ barra de estado
```

## Archivos

Un tipo por archivo, como pide `AGENTS.md`.

| Archivo | Qué es |
|---|---|
| `mainwindow.h/.cpp` | La ventana: monta los paneles, las pestañas y los menús, y sigue a la cuenta activa. |
| `maintabs.h/.cpp` | Las pestañas del cuerpo: dos fijas (Proyectos y el contenido del proyecto) y cuatro que se abren y se cierran. |
| `accountpanel.h/.cpp` | Columna izquierda: selector de cuenta y botones «Cerrar sesión» (también en «Archivo › Cerrar sesión», sin atajo, que llama al mismo `AccountPanel::logOut`; pregunta y quita solo la cuenta seleccionada en el selector con `AccountManager::deleteAccount`; los archivos descargados se quedan; el modelo de usuarios de la bandeja de Nextcloud, `UserModel`, suelta la cuenta al recibir `accountRemoved`, porque si no la mantendría viva comprobando la conexión y pidiendo credenciales), de la carpeta y del CDE. Con un alta en curso muestra «Nueva cuenta» en vez de una cuenta; elegir una cuenta cancela el alta. |
| `signinpage.h/.cpp` | El cuerpo mientras la cuenta actual tiene la sesión cerrada o el CDE pide sus credenciales: el formulario del paso 2 del alta (contraseña, o «Abrir el navegador» con `Flow2Auth`). Las clases de credenciales de Nextcloud preguntan aquí a través de `creds/credentialsprompt.h` (ownCloudGui → MainWindow → SignInPage) en vez de abrir su cuadro. |
| `accountsetuptab.h/.cpp` | Pestaña «Nueva cuenta»: el asistente de alta dentro del cuerpo, en tres pasos. Muestra el estado de `AccountWizardController` y le pasa lo que escribe el usuario. |
| `statspanel.h/.cpp` | Columna central: las tres barras con su lectura y su leyenda. |
| `synccontrolpanel.h/.cpp` | Columna derecha: estado y botones de la sincronización, progreso y última sincronización. |
| `segmentedbar.h/.cpp` | La barra fina de colores (4 px) con un segmento por valor. |
| `projectstab.h/.cpp` | Pestaña Proyectos: monta la lista y el detalle; carga y aplica la elección en el CDE y decide qué carpetas se crean en el equipo. |
| `projectsmodel.h/.cpp` | Los proyectos en árbol, la elección que se está editando y las seis columnas. Sin red ni widgets: se prueba solo. |
| `projectsfiltermodel.h/.cpp` | Buscador y filtro (Todos, En mi carpeta, Con cambios por sincronizar, Descargados); deja ver los padres de lo que coincide. |
| `projectsynctracker.h/.cpp` | Sigue al motor de sincronización y suma, por proyecto, lo que falta subir y bajar, el avance de la pasada (bytes, con lo que ya va del archivo en curso, o elementos si solo hay carpetas y marcadores) y los errores. El banner muestra «Sincronizando 45,0 %» hasta el último elemento y luego «Sincronizado 100 %». Al marcar o desmarcar: «Añadiendo…» o «Quitando…» con una banda en movimiento; tras aplicar, «Sincronizando %» o «Quitando %» hasta que acaba bien la pasada. La respuesta del CDE con el mismo árbol se aplica en su sitio, sin reiniciar la lista. |
| `projectdetailpanel.h/.cpp` | Columna derecha de Proyectos: el proyecto seleccionado y un solo botón, «Mostrar», que abre su carpeta (solo si está en la carpeta). |
| `syncedbardelegate.h/.cpp` | Dibuja el banner de la columna «Sincronizado» con el color del estado. |
| `fileactivity.h/.cpp` | Lo último que pasó a un archivo (subida, cambio, descarga, borrado; hecho, en curso, error, conflicto) y cómo se deduce de un elemento de la sincronización y se guarda en JSON. |
| `projectfilesmodel.h/.cpp` | Carpetas y archivos de un proyecto en árbol, numerados (1, 1.1…), de 20 en 20, con su estado. Sin red: se prueba solo. |
| `projectfilestab.h/.cpp` | Segunda pestaña fija: pide al CDE (WebDAV, `LsColJob`) el contenido del proyecto seleccionado y calcula el estado de cada elemento. Al cambiar de proyecto aborta todas sus consultas (`abortListings`); si la carpeta del proyecto tarda más de `filesSlowListing`, el aviso dice que la conexión puede estar ocupada con la sincronización. |
| `filedetailpanel.h/.cpp` | Columna derecha del contenido: el archivo o carpeta seleccionado con Mostrar (en el Explorador; si aún no está en el disco, la carpeta más cercana que sí está), Ver en el CDE y Versiones. |
| `fileactivitymodel.h/.cpp` | Pestaña Actividad reciente (Ctrl+H): una fila por archivo, con Nombre · Proyecto · Sincronizado · Tamaño · Modificado. Sin red: se prueba solo. |
| `fileactivitytracker.h/.cpp` | Llena Actividad desde el motor de sincronización y desde las descargas al abrir un archivo, y guarda el historial de cada cuenta. |
| `mainwindowutils.h/.cpp` | Utilidades comunes: iconos Octicons teñidos, tamaños («1,5 GB»), fechas («hoy 15:42») y lo que ocupa cada carpeta en el disco (en segundo plano). |
| `mainwindowmetrics.h` | Todas las medidas, colores y tiempos de la ventana, con nombre (sin números sueltos). |
| `icons/*.svg` | Iconos Octicons (licencia MIT, ver `ICONOS_LICENCIA.md`), servidos como `:/cmdc/octicons/…`. |

## Cómo se abre

1. `ownCloudGui::slotTrayClicked` atiende el icono de la bandeja. Solo actúa con **doble clic**: si no hay cuentas abre
   el alta de cuenta (en la ventana); si las hay, llama a `ownCloudGui::slotShowMainWindow()`.
2. El menú del icono (`Systray::setupContextMenu`) tiene «Abrir CM Desktop Connector», que emite
   `Systray::openMainWindow`, y «Salir». Sin cuentas, la primera opción es «Añadir cuenta».
3. Al terminar el asistente de alta, `Application::slotownCloudWizardDone` emite `Systray::openMainWindow`.
4. `slotShowMainWindow()` crea la ventana la primera vez, la guarda en `QPointer<MainWindow> _mainWindow` y conecta sus
   peticiones: `addAccountRequested` → alta de cuenta, `showLogRequested` → registro, `quitRequested` → salir. Después
   llama a `MainWindow::showAndRaise()`.

## Alta de cuenta

Todas las entradas del alta pasan por `ownCloudGui::slotNewAccountWizard()`: «Archivo › Añadir cuenta…», «+ Añadir
cuenta…» del selector, el menú y el doble clic del icono sin cuentas, el arranque sin cuentas y la baja de la última
cuenta. Los enlaces de inicio de sesión (`urischemehandler.cpp`) usan `slotNewAccountWizardForLoginFlow(url)`.

1. `OwncloudSetupWizard::runInPage()` crea el asistente **sin ventana propia** y devuelve su `AccountWizardController`.
   Si ya hay uno abierto, devuelve el mismo: pedir el alta otra vez la muestra como estaba. Al terminar, el asistente
   avisa a `Application::slotownCloudWizardDone` como antes y se borra con su controlador.
2. `MainWindow::showAccountSetup(controller)` pone en el cuerpo la pestaña única «Nueva cuenta» (`AccountSetupTab`) en
   lugar de las demás. Mientras se ve, quedan desactivados los botones de la cuenta, las estadísticas, los controles de
   sincronización y los menús Sincronización, Ver y Opciones (quedan «Añadir cuenta…», «Salir» y Ayuda).
3. Pasos (pie: «Paso N de 3 · …», «Atrás» y el botón del paso):
   - **Servidor:** dirección del CDE; «Opciones avanzadas (proxy, certificado)» despliega el proxy (sistema, ninguno o a
     mano) y el certificado de cliente. Si falla la conexión segura, un aviso ofrece conectar sin TLS o con certificado.
   - **Iniciar sesión:** el navegador se abre solo; «Abrir el navegador» lo vuelve a abrir y «Copiar el enlace» sirve si
     no se abrió. Si el servidor pide usuario y contraseña, se piden aquí.
   - **Carpeta y opciones:** carpeta (Elegir…), Iniciar con Windows, panel del Explorador y las dos preguntas antes de
     sincronizar. «Terminar» crea la cuenta. Una carpeta que ya tiene archivos vale (el asistente de Nextcloud 35 la
     rechazaba): el controlador lo expone como estado (`localSyncFolderHasContent`) y la pestaña lo dice con un aviso,
     no con un error. El motor funde la carpeta con el CDE en la primera pasada de cada proyecto marcado: lo igual se da
     por sincronizado sin transferir, lo que solo está en un lado se copia al otro, y un archivo cambiado en los dos
     sitios se queda con el del CDE y convierte el de aquí en copia de conflicto. Lo que esté en la carpeta de un
     proyecto no marcado se conserva sin subir ni borrar.
4. Con cuentas, la × de la pestaña cancela el alta, y elegir una cuenta en el selector también: mientras dura el alta
   el selector dice «Nueva cuenta», y nunca queda un alta a medias que parezca una cuenta. La sincronización se
   detiene mientras dura el alta y la reanuda Nextcloud al terminarla, como con su propio asistente.
5. Al terminar bien, la ventana selecciona la cuenta nueva y abre Proyectos, para elegir sus proyectos.

La ventana QML de Nextcloud (`AccountWizardWindow.qml`) ya no se abre desde estas entradas; `runWizard` y
`runWizardForLoginFlow` quedan para un proceso sin interfaz principal.

## De dónde salen los datos

| Lo que se ve | Fuente |
|---|---|
| Cuentas | `AccountManager` (señales `accountAdded` y `accountRemoved`). |
| Disco | `QStorageInfo` sobre la carpeta local de la cuenta; se vuelve a leer al cambiar la carpeta, el resumen de proyectos o el estado. |
| Archivos descargados y Mis proyectos | `ProjectsTab::summaryChanged(elegidos, total, bytesServidor, bytesLocales)`. |
| Lista de proyectos y elección guardada | `GET <cuenta>/cmdc/proyectos` (id, padre, nombre, identificador, carpeta, bytes, elegido); el botón de sincronizar hace `POST` con los ids. |
| En el equipo y Modificado | `MainWindowUtils::scanFolders`: recorre cada carpeta de proyecto sin contar los marcadores de archivos virtuales. «Modificado» es el último cambio **en este equipo**: el CDE no da la fecha. |
| Sincronizado y Pendiente | `ProjectSyncTracker`, con `SyncEngine::aboutToPropagate`, `itemCompleted` y `finished`. |
| Estado de sincronización | `FolderMan::trayOverallStatus` y `FolderMan::folderSyncStateChange`. |
| Progreso y velocidad | `ProgressDispatcher::progressInfo`. Se copian solo los números a una estructura `Transfer`, porque `ProgressInfo` es un `QObject` y no se puede copiar. |
| Pausar durante… | Temporizador propio; al vencer reanuda las carpetas. |
| Modo ligero | Límites de subida y bajada de `ConfigFile` y `FolderMan::setDirtyNetworkLimits()`. |
| Actividad | `FileActivityTracker`, con `SyncEngine::itemCompleted`, `transmissionProgress` y `finished`, y `Vfs::fileHydrated` y `Vfs::failureHydrating` para lo que se descarga al abrirlo. |

Mientras no hay cuenta, las estadísticas muestran «—» y los controles de sincronización están desactivados.

## Pestañas

`MainTabs` lleva la lista `_order` con la pestaña de cada posición de la barra:

- «Proyectos» y la del contenido del proyecto son fijas: no tienen botón de cerrar y `close()` no las quita. La segunda
  toma el nombre del proyecto seleccionado («3.1 · Nombre», recortado a `filesTabTitleLength`) con `setTitle()`; sin
  proyecto se llama «Archivos».
- «Actividad reciente», «General», «Red y proxy» y «Avanzado» se registran con una *factory* que crea su página cada vez que se abren; al
  cerrarse, la página se destruye con `deleteLater()`.
- `open()` sobre una pestaña ya abierta solo la selecciona; `toggle()` la abre o la cierra (son las opciones con ✓ del
  menú «Opciones»).
- Al cerrar la pestaña activa se selecciona la de su izquierda; al cerrar otra, la activa no cambia.

## Pestaña Proyectos

- Marcar un proyecto marca sus hijos y nietos; desmarcarlo los quita. Un padre con hijos mezclados sale a medio marcar.
- «Seleccionar todo» y «Quitar todo» actúan sobre lo que deja ver el buscador y el filtro; por encima de 15 proyectos
  piden confirmación.
- **Marcar aplica la elección sola**, 1,5 s después de la última marca (`applyChoiceDelay`, señal
  `ProjectsModel::choiceEdited`, que no salta al llegar una lista ni al restaurar marcas): `ProjectsTab::save` guarda
  la elección en el CDE (`POST`) y la aplica en el equipo; los marcados aparecen en la carpeta y se sincronizan, los
  desmarcados salen del equipo (siguen en el CDE). La tabla sigue usable mientras tanto: si se marca algo durante el
  envío, se conserva y se manda después (una sola petición a la vez). Si falla, «Reintentar» vuelve a enviarla. El
  botón ⟳ (y F5) aplica en el acto lo que quede pendiente; si no hay nada, sincroniza sin más.
- **Qué se crea en Windows lo decide el programa**, no la lista WebDAV del CDE: los proyectos que no están en la
  elección guardada van a la lista de exclusión de la carpeta (`SyncJournalDb::SelectiveSyncBlackList`), igual que
  «Elegir qué sincronizar» del cliente (`FolderStatusModel::slotApplySelectiveSync`). El motor no los crea y quita del
  equipo los que estaban, salvo que tengan cambios locales. Se recalcula al cargar la lista y al sincronizar
  (`ProjectsModel::excludedFolders`, `ProjectsTab::applyExclusions`).
- **Primera vez en un equipo:** mientras el diario de la carpeta no tenga `cmdc_choice_applied` = 1, la lista sale
  sin marcar y sin elección guardada (`ProjectsModel::startFromScratch`), aunque el CDE recuerde otra de otro equipo, y
  se excluyen todos los proyectos. La primera aplicación pone la clave. El asistente deja la carpeta esperando
  la lista (`ProjectsTab::holdUntilFirstChoice` → `Folder::setWaitingForProjects`; no es una pausa: `canSync` es falso
  y ni reanudar, ni F5, ni el temporizador la arrancan) hasta que llega y se excluye todo; entonces
  `ProjectsTab::resumeIfNothingChosen` la libera, porque con todo excluido una sincronización solo puede quitar del
  equipo las carpetas de sincronizaciones anteriores (las que tienen cambios locales se quedan). Aplicar una elección
  con el botón de sincronizar reanuda siempre la carpeta.
- **Archivos bajo demanda (cfapi):** al abrir una carpeta en el Explorador, Windows pide su contenido y
  `Account::listRemoteFolder` crea los marcadores. Se salta lo que está en la lista de exclusión, como el
  descubrimiento; antes creaba las carpetas de todos los proyectos aunque estuvieran excluidos. Mientras la carpeta
  espera la lista de proyectos (`SyncJournalDb::isWaitingForProjects`, el mismo estado que lee `Folder::canSync`)
  no crea nada: el Explorador ve la carpeta vacía hasta que llega la lista y se excluye lo no elegido.
- **Carga de la lista:** la última lista recibida se guarda en `cmdc_proyectos_<usuario@servidor>.json`, en la
  carpeta de configuración (`MainWindowUtils::projectsCachePath`, `saveJsonArray` / `loadJsonArray`; la clave es la
  persona en el servidor, así que una cuenta dada de alta de nuevo encuentra su lista y otra persona no). Si tiene
  menos de una hora (`projectsListMaxAge`) es la lista: se muestra, se excluye lo no elegido y la carpeta sigue sin
  pedir nada al CDE (`ProjectsTab::reload`); si es más vieja o no hay, se pide al CDE (`requestFromCde`), y «Reintentar»
  o `refreshFromCde()` la piden siempre. La petición solo sale con la cuenta conectada: Nextcloud renueva el gestor de
  red de una cuenta que aún no lo está (`AccountState::checkConnectivity`) y lo enviado por el anterior se pierde sin
  respuesta. Hasta entonces el mensaje dice «Conectando con el CDE para pedir la lista de proyectos…» o, si Nextcloud
  da un motivo, «El CDE aún no responde (Servicio no disponible)…», y la petición sale al cambiar el estado de la
  cuenta a conectada. Si aun así la respuesta desaparece (`QObject::destroyed` de la respuesta sin `finished`,
  `answerLost`), se pide otra vez sola (`projectsListRetries`, una vez) y después aparece «Reintentar» con «la conexión
  con el CDE se reinició». El mensaje va encima de la lista y dice la fase: «…esperando la respuesta del CDE…» y
  «Recibiendo la lista de proyectos del CDE: 120 KB» (progreso de la respuesta); los segundos solo se muestran a partir
  de 5 s (`waitCounterDelay`); a los 120 s (`projectsLoadLimit`) se cancela la petición y aparece «Reintentar». Las marcas hechas sobre la lista guardada se conservan al llegar la
  nueva (`ProjectsModel::restoreChoice`). La exclusión solo se recalcula con la lista recién recibida.
- **Carpetas con el mismo nombre:** el CDE solo da `carpeta` de los proyectos elegidos; para los demás se supone el
  nombre del proyecto, así que varios pueden coincidir («ARQUITECTURA»). Una carpeta de un proyecto elegido nunca se
  excluye (`excludedFolders` compara con «nombre/», también nombres iguales).
- **Jerarquía en el disco:** el CDE da a cada proyecto su carpeta en la raíz (los hijos no van dentro del padre), y la
  sincronización copia la estructura del servidor. Anidarlos requiere que la pasarela devuelva `carpeta` con la ruta
  completa (`Padre/Hijo`) y que el WebDAV la sirva así; el programa ya lo admite.
- **Columna «N.º»:** número de esquema por proyecto (1, 2, 2.1, 2.1.1…), calculado en `ProjectsModel::setProjects`
  con el orden por nombre de toda la lista (hijos también por nombre). No cambia al buscar, filtrar u ordenar por otra
  columna; ordenar por «N.º» usa la posición en el esquema (2 antes que 10). Es un número de posición: si el CDE añade
  o renombra un proyecto, los siguientes se corren. El árbol (flecha, sangría, casilla) sigue en la columna Nombre
  (`QTreeView::setTreePosition`); los índices padre son siempre de la columna 0. El detalle muestra «número · nombre».
- **De 20 en 20:** el modelo recibe la lista completa, pero la tabla muestra los proyectos de primer nivel por
  páginas (`ProjectsModel::canFetchMore` / `fetchMore`, `projectsPageSize` = 20), ordenados por nombre; `QTreeView`
  pide la siguiente al llegar abajo. La exclusión, el recuento, el filtro (`ProjectsFilterModel::matchingIds` sobre
  `ProjectsModel::allIds`) y «Seleccionar todo» usan siempre la lista completa. Buscar, filtrar u ordenar por otra
  columna muestra todo (`ProjectsModel::showAll`). La espera de la petición no cambia: depende de `cmdc/proyectos`.
- **Columna «Sincronizado»:** un banner a lo ancho en todos los estados. Relleno con texto blanco: Sincronizado (verde
  `#1a7f37`), En pausa (ámbar `#9a6700`), Con errores (rojo `#cf222e`); Sincronizando rellena en azul (`#0969da`) hasta
  el porcentaje, con el texto blanco sobre el relleno y oscuro sobre el resto. No sincroniza: blanco con texto oscuro.
  Se añadirá / Se quitará: contorno discontinuo azul o rojo. Todos los rellenos dan al menos 4,5:1 con el blanco
  (WCAG AA); el verde claro `#06b025` daba 2,9:1 y se descartó.
- **Un proyecto marcado se descarga entero** (`ProjectsTab::keepChosenOnThisPc`): en cuanto existe su carpeta (al aplicar la elección, al arrancar con la lista guardada o al terminar la pasada que la crea), se fija como «siempre disponible localmente» (`PinState::AlwaysLocal`, lo mismo que «Mantener siempre en este dispositivo» del Explorador) y se programa una pasada: el descubrimiento convierte cada marcador en una descarga y los archivos que lleguen después se descargan directamente. Se decide una vez por proyecto (clave `cmdc_kept_on_pc/<carpeta>` en el diario): después manda la persona, con «Liberar espacio local» del Explorador; la clave se borra cuando el proyecto deja el equipo, para decidir de nuevo si vuelve. Sin conexión no se pierde nada: la pasada falla y `FolderMan` la repite (10 s, luego cada 60 s, y al reconectar la cuenta).
- **Las copias de conflicto se suben al CDE** (`Capabilities::uploadConflictFiles()` devuelve siempre verdadero, salvo la variable de entorno `OWNCLOUD_UPLOAD_CONFLICT_FILES`): Nextcloud solo las subía si el servidor anunciaba la capacidad, y el CDE no lo hace; así los dos lados tienen las dos versiones y la persona decide en el CDE. Un archivo cambiado solo en el equipo se sube y el CDE guarda el anterior como versión.
- «Actividad» de un proyecto abre la pestaña Actividad filtrada por la carpeta del proyecto.

## Reglas para quien toque este código

- **Medidas y colores** solo en `mainwindowmetrics.h`.
- **Textos** con `tr()` y, si llevan marcadores (`%1`, `%n`), un comentario `//:` justo encima para los traductores. Las
  traducciones al español se añaden con `python admin/cmdc/traducir_ventana_principal.py`.
- **Propiedad de los objetos:** los paneles son hijos de la ventana; la ventana la guarda `ownCloudGui` en un `QPointer`
  y se libera al salir (`ownCloudGui::slotShutdown`).
- **Pruebas:** `test/testmainwindow.cpp` (`nextcloud_add_test(MainWindow)`) comprueba las pestañas, el reparto de la
  barra, el nombre del proyecto en la actividad, el texto de los tamaños y, de Proyectos, el árbol, la elección con
  sus hijos y la elección vacía de la primera vez, las carpetas excluidas, el estado y el porcentaje, el filtro y el recuento por proyecto del rastreador.

## Pestaña del contenido del proyecto

- **Proyectos solo muestra proyectos y subproyectos.** Al seleccionar uno, `ProjectsTab::projectSelected` hace que la
  segunda pestaña muestre sus carpetas y archivos; el doble clic en la fila además la abre.
- **De dónde sale:** `PROPFIND` de profundidad 1 (`LsColJob`) sobre la carpeta del proyecto en el CDE, con
  `resourcetype`, `getcontentlength`, `getlastmodified` y `oc:size`. Sirve aunque el proyecto no esté marcado. Cada
  carpeta se lista al abrirla. Las carpetas que son de otro proyecto (subproyectos anidados) se dejan fuera.
- **Proyecto sin carpeta:** si el CDE no da `carpeta` para el proyecto, el nombre se deduce del suyo y el CDE responde
  404. Eso no es un error: se muestra «Este proyecto aún no tiene carpeta en el CDE, así que no tiene archivos».
- **Estado de cada elemento** (`ProjectFilesTab::stateOf`): sin marcar o excluido → «No sincroniza»; después, lo que
  diga Actividad (error, conflicto, en curso); después `SyncFileStatusTracker`; después el diario (archivo virtual →
  «Solo en la nube», si no → «Sincronizado»). Se recalcula con `filesRefreshDelay` (300 ms) de margen.
- **Colores:** la carpeta del proyecto, gris (no sincroniza, o se está añadiendo o quitando) o azul (sincroniza;
  `ProjectsModel::folderColor`); las carpetas de dentro, siempre azules (`colorFolder`, el mismo azul).
- **Porcentaje exacto:** `ProjectSyncTracker::transferUnder(ruta)` da lo que la pasada en curso tiene bajo un proyecto,
  una carpeta o un archivo, y `ProjectsModel::progressOf` lo convierte en porcentaje: cada elemento pesa sus bytes más
  `itemProgressBytes` (64 KiB, lo que cuesta una petición), así que carpetas, marcadores y archivos avanzan la barra a la
  vez, y cuenta lo ya transferido del archivo en curso. El texto lleva un decimal redondeado hacia abajo
  (`percentText`): «100,0 %» solo cuando está completo. Lo usan la pestaña Proyectos, el contenido («Sincronizando
  40,3 %» en archivos y carpetas) y Actividad.
- **Antes del porcentaje:** mientras el CDE aplica la elección, «Añadiendo… 4 s» / «Quitando… 4 s» (segundos desde que la
  elección difiere de la del CDE, `ProjectsModel::choiceSeconds`). Mientras la sincronización explora las carpetas
  (`SyncEngine::started` → `ProjectSyncTracker::start`, `itemDiscovered` → `discover`), «Explorando… 12 encontrados» en
  el proyecto y «Pendiente» en lo encontrado del contenido; lo encontrado se anuncia cada `foundRefreshDelay`. Sin
  exploración todavía: «Esperando a la sincronización…». Al terminar bien, la pasada queda completa en el rastreador y
  la elección aplicada mantiene la barra llena `progressHold` (800 ms) antes de «Sincronizado 100 %».
- **Descarga al abrir un archivo (archivos virtuales):** `HydrationJob::progress` (desde `GETFileJob::downloadProgress`)
  → `Vfs::hydrationProgress` → `FileActivityTracker::hydrationProgress`: fila en curso en Actividad y «Descargando
  37,2 %» en el contenido. Cambio en `src/libsync/vfs/cfapi` y `src/common/vfs.h` (código de Nextcloud). La marca sobre el icono (`MainWindowUtils::withBadge`): ✓ verde, ⟳ azul, ✕ rojo,
  ⚠ ámbar, nube gris; sin marca si no sincroniza.
- **Al momento:** al llegar la raíz se piden sus primeras carpetas (`filesPrefetchFolders`), y al desplegar una carpeta,
  las suyas. El diario de sincronización no sirve para listar: en este CDE las carpetas son bajo demanda y sus archivos
  no se apuntan hasta abrirlas.
- **Casillas** (solo en proyectos marcados): dicen si el archivo o la carpeta se sincroniza en este PC. Desmarcar añade
  «ruta/» a la lista de exclusión (vale para archivos y carpetas), que `ProjectsModel::withInnerExclusions` conserva al
  aplicar la elección de proyectos. Un archivo en la nube dice «Sincronizado»; la nube sobre el icono lo distingue.
- **Respuestas viejas:** al cambiar de proyecto se abortan las consultas pendientes, y la respuesta que llegue para
  otra raíz se descarta.

## Pestaña Actividad reciente

Se abre con Ctrl+H desde el menú Sincronización y se cierra como las de Opciones.


- **Solo archivos, una fila por archivo.** La lista de actividad de Nextcloud (la de la bandeja) apunta cada elemento que
  termina de sincronizar, carpetas incluidas, una vez por pasada, y descarta lo que llega del CDE; con archivos bajo
  demanda los archivos de los proyectos ni siquiera pasan por ella. Por eso Actividad tiene su propio modelo:
  `FileActivity::fromSyncItem` deja fuera las carpetas, los marcadores recién creados de archivos sin descargar, lo
  ignorado y lo que solo cambia metadatos; `FileActivityModel::record` sustituye la fila del mismo archivo.
- **Qué entra:** lo que sube y cambia este equipo, lo que llega del CDE, lo que se borra, los errores y conflictos de la
  sincronización y lo que se descarga al abrirlo (`Vfs::fileHydrated`, señal nueva emitida por `VfsCfApi` al terminar
  bien una descarga bajo demanda; su tamaño es el del trabajo, porque el archivo aún puede no estar cerrado).
- **En curso:** `transmissionProgress` pone «40 %» en el banner azul; al terminar la pasada se quita lo que quedó a medias.
- **Proyecto:** `ProjectsModel::projectForPath` busca la carpeta más profunda que contiene el archivo y, entre carpetas
  con el mismo nombre, la del proyecto elegido; se muestra «número · padre › proyecto». Sirve igual con carpetas planas
  que anidadas.
- **Historial:** hasta `fileActivityLimit` (500) archivos; sobra el que cambió hace más tiempo. Se guarda por cuenta en
  `cmdc_actividad_<id>.json` de la carpeta de configuración, `activitySaveDelay` (2 s) después del último cambio y al
  cerrar; lo que está en curso no se guarda. Las horas se guardan en UTC y se muestran en hora local.
- **Banners:** la columna «Sincronizado» da los mismos roles de estado y progreso que Proyectos, así que la pinta el mismo
  `SyncedBarDelegate`: verde «100 %», azul «40 %», rojo «Error», ámbar «Conflicto» y blanco «Eliminado».

## Entregas previstas

La ventana se construye por partes. Cada parte se compila, se prueba e instala en este equipo antes de seguir.

1. Ventana, paneles, pestañas, menús y bandeja de dos opciones. Hecha.
2. Proyectos en la pestaña con su propio modelo, como en el prototipo. Hecha.
3. Actividad como en el prototipo, en tres partes:
   1. Solo archivos, una fila por archivo, proyecto con número y ruta, banners e historial guardado. Hecha.
   - Contenido del proyecto en la segunda pestaña; Actividad pasa a «Actividad reciente» (Ctrl+H). Hecha. Las casillas
     por archivo quedan para después.
   2. Buscador, filtro de proyecto y de tipo, y contadores en la pestaña.
   3. Panel de detalle: Abrir, Mostrar en la carpeta, Ver en el CDE, Versiones, Reintentar y Resolver conflicto.
4. Alta de cuenta dentro del cuerpo de la ventana, en lugar del asistente aparte. Hecha.
5. Varias cuentas.
6. Aviso de actualización.
