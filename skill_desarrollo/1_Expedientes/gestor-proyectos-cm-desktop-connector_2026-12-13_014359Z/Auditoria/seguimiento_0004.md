---
version: "0004"
fecha: "2026-12-13"
---

# Seguimiento · Ventana principal en el programa (UI-87 v26), entrega 1

Versión del documento: 0004. Pedidos: `consultas/solicitud_0004.md` y `consultas/solicitud_0005.md`. Plan: `consultas/solucion_0003.md`.

| Hora (UTC) | Paso | Resultado |
|---|---|---|
| — | Código nuevo en `src/gui/mainwindow/` (ventana, pestañas, tres paneles, barra segmentada, modelo de actividad, utilidades, medidas) e iconos Octicons en `resources.qrc` | Escrito |
| — | Señal `ProjectsSettings::summaryChanged` para las barras de proyectos | Añadida |
| — | `ownCloudGui::slotShowMainWindow`; doble clic en el icono abre la ventana (o el asistente sin cuentas); el clic simple ya no hace nada | Integrado |
| — | Menú del icono con dos opciones: «Abrir CM Desktop Connector» (por defecto) y «Salir»; sin cuentas, «Añadir cuenta» y «Salir» | Integrado |
| — | Al terminar el asistente se abre la ventana principal (`Systray::openMainWindow`) | Integrado |
| — | Prueba `test/testmainwindow.cpp` (`nextcloud_add_test(MainWindow)`) | Escrita |
| — | Comentarios `//:` para traductores en las cadenas con marcadores; 79 traducciones al español con `admin/cmdc/traducir_ventana_principal.py` (el script no duplica si se repite) | Hecho; `client_es.ts` sigue siendo XML válido |
| — | `clang-format` 20.1.7 de Craft sobre los archivos nuevos. El `.clang-format` del proyecto tiene `EnumTrailingComma`, que esta versión no conoce: se usó una copia sin esa clave. No se pasó a los archivos existentes para no reformatear líneas ajenas | Hecho |
| — | `clang-tidy` de Craft con `-p` sobre la compilación de Craft, en los 8 `.cpp` nuevos | 1 aviso (`static_cast` a `QHelpEvent`), corregido; ahora 0. No se ejecutó sobre los archivos existentes ni sobre la prueba (no está en esa base de compilación) |
| 04:02–04:15 | `compilar_rapido.ps1`, primera pasada (536 pasos, CMake se reconfiguró) | Sin errores; programa instalado y abierto. `CfApiShellExtensions.dll` y `cmdesktopconnector_csync.dll` estaban en uso y no se copiaron |
| 04:16–04:31 | Segunda pasada con los cambios hechos durante la primera | Sin errores; instalado |
| — | `projectssettings.cpp/.h` y `synccontrolpanel.h` habían quedado con finales CRLF; se devolvieron a LF (el repositorio usa LF) | `git diff --check` limpio |
| 04:31–04:44 | Tercera pasada (corrección de `clang-tidy`) | Sin errores; instalado y abierto. Las mismas dos DLL en uso sin copiar |
| — | Compilación aparte en `F:\cmdc-craft\build-pruebas` con `BUILD_TESTING=ON` (dentro del entorno de Craft con `craft --run`; `craftenv.ps1` falla en Windows PowerShell 5.1) y `ctest -R MainWindowTest` | **11 passed, 0 failed** (9 casos más init y cleanup) |
| — | `client_es.qm` instalado contiene «Pausar durante», «Archivos descargados» y «Red y proxy» | Traducciones en el programa |

## Pendiente en esta entrega

- Comprobación visual de la ventana instalada (doble clic en el icono): la hace el usuario.
- Texto de ayuda del icono de la bandeja del prototipo («Doble clic: abrir · Clic derecho: menú»): no implementado.
- Sin commit ni subida: no se pidieron.

## Entrega 2 (2026-12-13): pestaña Proyectos como en el prototipo

Pedido: «verifica el cuerpo, no se parece la tabla; investiga», después «hazlo». Decisiones tomadas sin respuesta expresa: «Modificado» es el último cambio en este equipo (el CDE no da la fecha); «Al abrir / Siempre» se sustituye por «Quitar descarga del PC» en el detalle (`PinState::OnlineOnly`), como en el prototipo.

| Hora (UTC) | Paso | Resultado |
|---|---|---|
| — | Nuevos `ProjectsTab`, `ProjectsModel`, `ProjectsFilterModel`, `ProjectSyncTracker`, `ProjectDetailPanel`, `SyncedBarDelegate`; `timeText` y `scanFolders` pasan a `MainWindowUtils`; 6 iconos Octicons más | Escrito |
| — | `ProjectsSettings` borrado: `SettingsDialog` usa `ProjectsTab`, `AccountSettings` usa `MainWindowUtils`, «Gestionar proyectos» abre la pestaña de la ventana principal; quitados `showProjects`/`setInitialProjects` sin uso | Hecho |
| — | 46 traducciones nuevas; `client_es.ts` válido | Hecho |
| — | `MainWindowTest` en `build-pruebas` (7 casos nuevos de Proyectos) | **18 passed, 0 failed** |
| 14:00–14:15 | `compilar_rapido.ps1` | Sin errores; instalado y abierto; `client_es.qm` instalado con los textos nuevos. Las dos DLL en uso, sin copiar |
| — | `clang-tidy` sobre los 9 `.cpp` nuevos o tocados de `mainwindow/` | 0 avisos |

Pendiente: la comprobación visual (la hace el usuario); «Ver en el CDE» abre `/proyectos` del CDE, no la página del proyecto (no hay ruta verificada).

## Entrega 2b (2026-12-13): qué se crea en Windows, botón «Sincronizar», menús con ✓

Pedido: «se crean todas las carpetas de los proyectos; solo deben crearse las elegidas»; «todo debe estar deseleccionado, el usuario elige»; «sincronizar esta carpeta» por proyecto; «en los menús solo un check»; «quita Deshacer y Guardar; Seleccionar todo y Quitar todo junto al desplegable». Comprobado antes: `C:\Users\Administrador\CMDesktopConnector` tenía 101 carpetas de proyecto con 5 elegidos.

| Hora (UTC) | Paso | Resultado |
|---|---|---|
| — | Exclusión de los no elegidos en la lista negra de la carpeta (`ProjectsModel::excludedFolders`, `ProjectsTab::applyExclusions`, mismo procedimiento que `FolderStatusModel::slotApplySelectiveSync`) | Escrito |
| — | Primera vez: el asistente pausa la carpeta y marca `cmdc_first_choice_pending` en su diario; la lista sale sin marcar y se excluye todo hasta el primer «Sincronizar» | Escrito |
| — | «Guardar» → «Sincronizar» (aplica y lanza la sincronización al momento), sin «Deshacer»; Seleccionar todo, Quitar todo y Sincronizar junto al desplegable; detalle con «Sincronizar esta carpeta» / «Sincronizar ahora» y «Dejar de sincronizar» | Escrito |
| — | Menús de la ventana: hoja de estilo `QMenu::indicator` (solo ✓ si está activo) | Escrito |
| — | 12 traducciones nuevas, 7 entradas sin uso quitadas de `client_es.ts` | XML válido |
| — | `MainWindowTest` (casos nuevos: elección vacía, carpetas excluidas) | 100 % correcto; 1 min 55 s |
| 14:46–14:48 | `compilar_ninja.ps1` | Sin errores; 40 pasos; instalado y abierto en 1 min 53 s |
| — | `clang-tidy` en los 4 `.cpp` tocados de `mainwindow/` | 0 avisos. No se pasó a `accountwizardcontroller.cpp` (de upstream, una línea) |

Pendiente: comprobación visual; panel derecho de Actividad con «Sincronizar este archivo» (siguiente paso).

### Entrega 2c: todo desmarcado, banners y un solo botón de sincronizar

| Hora (UTC) | Paso | Resultado |
|---|---|---|
| — | Primera vez = «este equipo nunca aplicó una elección» (`cmdc_choice_applied` en el diario); `ProjectsModel::startFromScratch` deja todo sin marcar y sin elección guardada; la pausa del asistente pasa a `cmdc_held_until_choice` | Escrito |
| — | Quitado «Sincronizar» de la fila de arriba; el ⟳ del panel de control, F5 y el menú emiten `syncRequested`: con elección pendiente la aplican (`ProjectsTab::applyChoice`), si no sincronizan | Escrito |
| — | Detalle: Abrir carpeta, Ver en el CDE, Actividad, Sincronizar…, Dejar de sincronizar, Quitar descarga | Escrito |
| — | Banner en todos los estados (`SyncedBarDelegate`), colores con contraste AA con el blanco | Escrito |
| — | 8 traducciones nuevas, 7 entradas sin uso quitadas | XML válido |
| — | `MainWindowTest` (textos del banner en cada estado, elección desde cero) | 100 % correcto |
| 15:5x | `compilar_ninja.ps1` | Sin errores; instalado y abierto |
| — | `clang-tidy` en los 6 `.cpp` tocados | 0 avisos |

Sin prueba automática: la clave del diario y el botón del panel de control (necesitan una carpeta y una cuenta reales). Pendiente: comprobación visual.

### Entrega 2d: carga de la lista de proyectos

Motivo: `GET cmdc/proyectos` tardó 69 s (15:56:20 → 15:57:29) frente a 2,4 s a las 15:38; la pestaña se quedó en «Cargando…».

| Hora (UTC) | Paso | Resultado |
|---|---|---|
| — | Segundos de espera en el mensaje; corte a los 120 s con «Reintentar»; última lista guardada en la configuración y mostrada al abrir; marcas conservadas (`restoreChoice`) | Escrito |
| — | Paginación de 20 en 20 descartada en el cliente (exclusión, buscador y «Seleccionar todo» necesitan la lista completa) | Explicado al usuario |
| — | 7 traducciones nuevas, 1 sin uso quitada | XML válido |
| — | `MainWindowTest` (copia local: ida y vuelta, archivo roto, carpeta inexistente; marcas conservadas) | 100 % correcto |
| 16:07 | `compilar_ninja.ps1` | Sin errores; instalado y abierto |
| — | `clang-tidy` en `projectstab`, `projectsmodel`, `mainwindowutils` | 0 avisos |

Sin prueba automática: el contador y el corte de la pestaña (necesitan una cuenta real).

### Incidencia: el programa se cerraba al abrir la ventana principal (16:12)

| Hora (UTC) | Paso | Resultado |
|---|---|---|
| 16:12 | Visor de eventos: `cmdesktopconnector.exe`, excepción 0xc0000374 (corrupción del montón) en `ntdll.dll`, dos veces | Reproducido a las 16:17 al pulsar el icono de la bandeja; volcado obtenido |
| — | Causa: `mainwindow.cpp.obj` (15:52) más viejo que `projectstab.h` (16:03); `ninja -t deps` → `#deps 0`. El `msvc_deps_prefix` de `rules.ninja` estaba en cp850 y cl lo emite en UTF-8, así que Ninja no registraba encabezados y la ventana creaba `ProjectsTab` con el tamaño antiguo | Confirmado |
| 16:19–16:34 | `compilar_ninja.ps1` corrige el prefijo y borra `.ninja_deps`; recompilación completa (369 objetos) | Sin errores; `mainwindow.cpp.obj` con 605 dependencias |
| 16:35 | Ventana principal abierta desde el menú de la bandeja | No se cierra; 913 proyectos sin marcar, banner «No sincroniza», aviso de primera vez; lista guardada en `cmdc_proyectos_0.json` |

### Entrega 2e: carpetas que seguían apareciendo y lista de 20 en 20

Diagnóstico: las 101 carpetas de `C:\Users\Administrador\CMDesktopConnector` estaban todas en la lista de exclusión. Seguían porque (1) `Account::listRemoteFolder` (relleno bajo demanda de cfapi al abrir el Explorador) no miraba la exclusión y (2) la carpeta estaba en pausa, así que ninguna sincronización las quitaba (`processBlacklisted`).

| Hora (UTC) | Paso | Resultado |
|---|---|---|
| — | `Account::listRemoteFolder` se salta lo excluido (`findPathInSelectiveSyncList`, lista ordenada); 5 casos nuevos en `AccountTest::testAccount_listRemoteFolder` | Sin la corrección AccountTest falla; con ella pasa |
| — | `resumeIfNothingChosen`: antes de la primera elección se reanuda la carpeta tras excluirlo todo; aplicar una elección reanuda siempre; se quita `cmdc_held_until_choice` | Escrito |
| — | Paginación de 20 en 20 (`canFetchMore`/`fetchMore`), raíces ordenadas por nombre; recuento y filtro sobre la lista completa; todo al buscar, filtrar u ordenar | `MainWindowTest::testListGrowsAPageAtATime` correcta |
| 16:48–16:50 | `compilar_ninja.ps1` | Sin errores; copiados `.exe` y `cmdesktopconnectorsync.dll` |
| 16:51 | Observación con capturas | Carpeta del disco con 0 carpetas de proyectos; estado «Al día»; la lista crece al bajar (D… → M…) |
| — | `clang-tidy` en `projectstab`, `projectsmodel`, `projectsfiltermodel` y las líneas tocadas de `account.cpp` | 0 avisos |

No se aplicó `clang-format` a `account.cpp` ni a `testaccount.cpp` (archivos de upstream: formatearlos entero cambiaría líneas ajenas).

### Entrega 2f: columna «N.º» con numeración de esquema

| Hora (UTC) | Paso | Resultado |
|---|---|---|
| — | Columna `Number` antes de Nombre; números por orden de nombre (hijos ordenados por nombre); orden natural por posición; `setTreePosition(Name)`; detalle «número · nombre» | Escrito |
| — | La prueba detectó que `parent()` y `allRowsChanged()` daban índices padre de la columna Nombre (ya no la 0): corregido a la columna 0 | `MainWindowTest` y `AccountTest` correctas |
| — | 2 traducciones nuevas («N.º», «%1 · %2») | XML válido |
| 17:03–17:04 | `compilar_ninja.ps1` | Sin errores; instalado |
| 17:06 | Captura: 1…21 en la lista; al desplegar 3 salen 3.1…3.11; detalle «3 · 1-CMEDUCATIVA» | Correcto |
| — | `clang-tidy` en `projectstab`, `projectsmodel`, `projectdetailpanel` | 0 avisos |

### Entrega 2g: carpetas con el mismo nombre y aplicar al marcar

Diagnóstico: `ARQUITECTURA/` y `ESTRUCTURA/` estaban en la lista de exclusión aunque los proyectos 761 y 762 estaban elegidos: otros proyectos no elegidos se llaman igual y `excludedFolders` comparaba «ARQUITECTURA» con «ARQUITECTURA/». Los hijos salen en la raíz porque el CDE da `carpeta` plana a cada proyecto (pendiente de decidir en el CDE).

| Hora (UTC) | Paso | Resultado |
|---|---|---|
| — | `excludedFolders` compara con «nombre/»; caso de dos «ARQUITECTURA» en la prueba | Escrito (no se ejecutó la prueba sin el arreglo) |
| — | Aplicar al marcar: `choiceEdited`, `applyChoiceDelay` 1,5 s, envíos de uno en uno, marcas conservadas durante el envío, «Reintentar»; ⟳ sin elección pendiente sincroniza (ya no envía una elección vacía la primera vez) | `testOnlyChecksCountAsEditingTheChoice` correcta |
| — | Traducciones: 5 nuevas, 4 sin uso quitadas | XML válido |
| 17:20–17:22 | `compilar_ninja.ps1` | Sin errores; instalado |
| 17:24 | Disco | Aparecen ARQUITECTURA y ESTRUCTURA; ya no están excluidas |
| — | `clang-tidy` en `projectstab` y `projectsmodel` | 0 avisos |

No comprobado en pantalla: marcar un proyecto y ver que se aplica solo (cambiaría la elección guardada en el CDE para todos los equipos; lo prueba el usuario).

### Entrega 3a: Actividad, solo archivos

Diagnóstico (captura del programa): la pestaña mostraba 23 filas «Sincronizado ARQUITECTURA», «Sincronizado -I.E. SANTA ROSA-»… repetidas y sin proyecto. Leía la lista de actividad de Nextcloud (la de la bandeja), que apunta las carpetas en cada pasada y descarta lo que llega del CDE; con archivos bajo demanda, los archivos ni pasan por ella.

| Hora | Paso | Resultado |
|---|---|---|
| — | `FileActivity`, `FileActivityModel`, `FileActivityTracker`; `ProjectsModel::projectForPath`; señal `Vfs::fileHydrated` en `VfsCfApi`; se quita `ActivityTableModel` | 8 pruebas nuevas en MainWindowTest |
| — | `timeText` en hora local: «Última sinc.» mostraba la hora UTC (23:10 a las 18:10) | `testTimeTextShowsLocalTime` |
| — | Traducciones: 17 de Actividad, «%n archivo(s)» y «libres de» del disco (faltaba) | XML válido |
| 18:02 | `compilar_ninja.ps1` | Compila, pero el programa no arranca (C0000139): `cmdesktopconnector_csync.dll`, en uso por el Explorador, no se copió y no tiene la señal nueva |
| 18:08 | El script renombra la DLL en uso y copia la nueva | Arranca |
| 18:10 | Leer «S102 - Main Level.dwg» (descarga al abrirlo) | Fila: icono con flecha, «3.1 · 1-CMEDUCATIVA › 1-1-CMEDUCATIVA…», «100 %», 34 KB, «hoy 18:10» |
| 18:15 | Reabrir el programa | La fila sigue (historial); «Última sinc.: hoy 18:15» |
| — | MainWindowTest (32) y AccountTest; clang-tidy | Correctas; 0 avisos |

Sin prueba automática: la emisión de `Vfs::fileHydrated` en `VfsCfApi` (la prueba de upstream de descarga al abrir está desactivada con `QEXPECT_FAIL … Abort`); comprobada en el programa. `testTimeTextShowsLocalTime` no se ejecutó sin el arreglo.

### Entrega 3b: contenido del proyecto en la segunda pestaña

Pedido: en Proyectos, solo proyectos y subproyectos; al seleccionar uno, la segunda pestaña muestra sus carpetas y archivos y toma su nombre; carpetas internas azules, marca de estado sobre el icono; «Actividad» pasa a pestaña que se cierra (Ctrl+H).

| Hora | Paso | Resultado |
|---|---|---|
| — | `ProjectFilesModel`, `ProjectFilesTab`; `MainTabs::setTitle`; `withBadge` y `fileTypeIcon` en las utilidades; «Ver contenido» en el detalle | 6 pruebas nuevas en MainWindowTest |
| 18:5x | El programa se cerraba al llegar el listado (0xc0000005 y 0xc0000409) | Volcado leído con `dbghelp`: `folderHref` declarado con `auto` era un `QStringBuilder` con temporales ya destruidos; corregido con `QString(…)` |
| 19:02 | «1 · "I.E. SANTA ROSA"» | Pestaña con su nombre y carpeta amarilla; «Este proyecto no tiene archivos» (la carpeta está vacía de verdad) |
| 19:05 | «1-CMEDUCATIVA» (590 MB, no marcado) | Error 404: el CDE no da `carpeta` para él (solo 5 de 913 proyectos la tienen) y el nombre deducido no existe |
| — | El 404 de la raíz se trata como proyecto sin carpeta: lista vacía y aviso propio | `testProjectFilesWithoutFolderAreEmptyNotFailed` |
| 19:08 | `compilar_ninja.ps1` y pantalla | «Este proyecto aún no tiene carpeta en el CDE, así que no tiene archivos.» |
| — | MainWindowTest y AccountTest; clang-format; clang-tidy; `git diff --check` | Correctas; 0 avisos; sin espacios sobrantes |

No comprobado en pantalla: un proyecto con archivos (ninguna carpeta del CDE con proyecto tiene archivos ahora; subirlos cambiaría los datos del usuario), abrir una subcarpeta, y los estados ⟳ ✕ ⚠ con datos reales. Sin prueba automática: el 404 a nivel de pestaña (necesitaría una cuenta y una red simuladas); sí lo está el modelo vacío.

### Entrega 3c: porcentaje en los banners hasta terminar

Pedido: «en las barras de sincronizado no aparece el porcentaje; debe aparecer hasta terminar o su conclusión».

Causa: el banner solo pasaba a «Sincronizando %» cuando faltaban bytes de contenido por transferir. Con archivos bajo demanda, crear carpetas y marcadores no transfiere bytes, así que el proyecto saltaba a «Sincronizado» sin porcentaje. Además, el porcentaje solo avanzaba al terminar cada archivo y se calculaba sobre el tamaño total del proyecto en el CDE.

| Hora | Paso | Resultado |
|---|---|---|
| — | `Transfer` lleva lo de la pasada: `runBytes`, `movingBytes`, `itemsLeft`, `runItems`. `ProjectSyncTracker` cuenta también carpetas y marcadores como elementos y sigue `transmissionProgress` | `testTrackerCountsPerProject` ampliada |
| — | Porcentaje de la pasada: por bytes (con lo ya transferido del archivo en curso) o, sin contenido, por elementos; «Sincronizando» mientras quede alguno; al terminar, «Sincronizado 100 %» | `testStateAndProgress` ampliada |
| 19:27 | `compilar_ninja.ps1` y pantalla | «Sincronizado 100 %» en SANTA ROSA |
| — | MainWindowTest y AccountTest; clang-format; clang-tidy; `git diff --check` | Correctas; 0 avisos |

No comprobado en pantalla: una sincronización en curso con el porcentaje subiendo (haría falta cambiar archivos o la elección del usuario).

### Entrega 3d: barra de carga al marcar y la lista que no se pliega

Pedido: «cuando al selector se le quita o se pone en los proyectos no muestra la barra cargando… y además no se mantiene, se minimiza al cambio».

Causas:
1. Mientras se esperaba el plazo de 1,5 s y la respuesta del CDE, el banner decía «Se añadirá» o «Se quitará», sin moverse. Al aplicarse, el proyecto pasaba a «Sincronizado 100 %» antes de que la sincronización hubiera empezado. Un proyecto quitado pasaba a «No sincroniza» mientras su carpeta aún se estaba quitando.
2. La respuesta del CDE a la elección volvía a montar la lista entera (`beginResetModel`): se plegaban los subproyectos, se perdía la selección y se volvía a la primera página.

| Hora | Paso | Resultado |
|---|---|---|
| — | `setProjects` actualiza en su sitio cuando el árbol es el mismo; solo reinicia la lista si cambia. Señal `projectsChanged` para Actividad y para la pestaña del contenido | `testSameTreeKeepsTheRows`; `testListGrowsAPageAtATime` ajustada |
| — | «Añadiendo…» y «Quitando…» con una banda que cruza el banner (`BusyRole`, repintado cada `busyStripeFrame`); después de aplicar, «Sincronizando %» o «Quitando %» (estado nuevo `Removing`) hasta que termina bien la pasada (`ProjectSyncTracker::runEnded`) | `testAppliedChoiceShowsProgressUntilTheRunEnds`; `testTrackerCountsPerProject` ampliada |
| 19:42 | `compilar_ninja.ps1` | Arranca; lista correcta |
| — | MainWindowTest y AccountTest; clang-format; clang-tidy; `git diff --check` | Correctas; 0 avisos |

No comprobado en pantalla: marcar o desmarcar (cambia la elección del usuario en el CDE para todos sus equipos; lo prueba el usuario). Tampoco el movimiento de la banda, que solo se ve con algo en curso.

### Incidencia 3e: proyecto sincronizado que el gestor no muestra (23:39)

Captura del usuario: «1.3.6.- TikTok / Reels / Shorts de cmproyectos» está en el PC con `chat.md` (solo en la nube), pero la pestaña del contenido dice «Este proyecto aún no tiene carpeta en el CDE».

Diagnóstico (copia del diario y de la caché, solo lectura): el CDE solo pone la carpeta de un proyecto en los archivos de la cuenta mientras está marcado. Los no marcados no traen `carpeta` y su consulta WebDAV da 404. El usuario abrió la pestaña antes de marcarlo, y la pestaña se quedó con ese 404: no volvía a consultar al cambiar la elección.

| Hora | Paso | Resultado |
|---|---|---|
| — | `relistIfStale`: vuelve a consultar cuando llega la lista de proyectos (si falló o cambió la carpeta) y al terminar una pasada (si falló y está marcado); la regla, en la función pura `needsRelisting` | `testProjectFilesAreListedAgainWhenTheChoiceChanges` |
| — | Avisos: sin marcar, «Este proyecto no está en tu carpeta del CDE: márcalo…»; marcado y sin carpeta todavía, «El CDE aún está preparando la carpeta…» | Traducciones; XML válido |
| 23:45 | `compilar_ninja.ps1`; pruebas; clang-tidy | Correctas; 0 avisos |

No comprobado en pantalla: abrir la pestaña de ese proyecto (la accesibilidad no selecciona filas anidadas; no se movió el ratón del usuario).

### Incidencia 3f: carpetas que no se despliegan en «AU cola» (23:50)

Captura del usuario: «AU cola», sin marcar, muestra A, B, C y Grande con su tamaño, pero al desplegarlas no sale nada y la flecha se queda abierta.

Diagnóstico (registro de depuración del programa, `--logdebug`): PROPFIND de `.../files/admin/AU cola` → 404. La lista se leyó mientras el proyecto estaba marcado; al desmarcarlo, el CDE quitó la carpeta de la cuenta, y las subcarpetas respondían 404. El fallo de una subcarpeta solo se apuntaba en el modelo, sin aviso. El registro se borró después de leerlo.

| Hora | Paso | Resultado |
|---|---|---|
| — | `needsRelisting` también vuelve a leer cuando el proyecto se marca o se desmarca | `testProjectFilesAreListedAgainWhenTheChoiceChanges` ampliada |
| — | Una subcarpeta que no se puede leer se queda vacía (sin flecha abierta) y el aviso dice «No se pudo abrir «B» (motivo).» | Traducción; XML válido |
| 23:55 | Pruebas, `compilar_ninja.ps1`, clang-tidy | Correctas; 0 avisos |

No comprobado en pantalla: desplegar una subcarpeta de un proyecto marcado (ninguno de los marcados tiene subcarpetas ahora).

### Entrega 3g: casillas, panel de detalle, «Sincronizado · nube» y carpetas que se abren al momento (2026-12-14)

Pedido (captura con «AU cola» marcado): los archivos tardan en aparecer al desplegar; «Solo en la nube» debería decir también sincronizado; falta el panel derecho al seleccionar un archivo, y faltan las casillas.

| Hora | Paso | Resultado |
|---|---|---|
| — | Primer intento: leer el contenido del diario de sincronización. Descartado: en este CDE las carpetas son carpetas bajo demanda (tipo 7), sus archivos no están en el diario y los identificadores son del tipo «n4837» (comprobado en una copia del diario, ya borrada) | — |
| — | Precarga: al llegar la raíz se piden sus primeras 20 carpetas (`filesPrefetchFolders`) y al desplegar una carpeta, las suyas (`prefetchChildren`); sin recorrer todo el árbol | `testProjectFilesListFoldersAhead` |
| — | Textos: archivo en la nube «Sincronizado · nube», descargado «Sincronizado · PC», en verde | `testProjectFilesShowTheStateNow` ajustada |
| — | Casillas (solo en proyectos marcados): carpeta = se sincroniza en este PC (lista de exclusión, solo este equipo); archivo = se mantiene descargado (`PinState::AlwaysLocal` / `OnlineOnly`, como el menú del Explorador). Las carpetas desmarcadas se conservan al aplicar la elección de proyectos (`ProjectsModel::withInnerExclusions`) | `testProjectFilesHaveCheckBoxesThatOnlyAsk`, `testInnerExclusionsSurviveAChoice` |
| — | `FileDetailPanel`: Abrir, Mostrar en la carpeta, Ver en el CDE (Files del CDE en su carpeta), Versiones (solo con identificador; este CDE no lo da en el listado, así que queda desactivado con explicación) | `testFileDetailPanelOffersWhatCanBeDone` |
| 00:28–00:40 | Pantalla con «AU cola» | Tamaños 3 KB / 1 KB / 0 KB / 12 MB; «A» se despliega al momento con «sub», «a1.txt», «a2.txt» en «Sincronizado · nube» y casillas sin marcar; panel de «Grande» con Abrir, Mostrar en la carpeta y Ver en el CDE |
| — | MainWindowTest y AccountTest; clang-format; clang-tidy; `git diff --check` | Correctas; 0 avisos |

No comprobado: hacer clic en las casillas (cambia lo que se descarga o se sincroniza en el equipo del usuario), «Ver en el CDE» en el navegador (la dirección `…/index.php/apps/files/?dir=…&scrollto=…` es la de Nextcloud y no se ha probado en este CDE).

### Ajuste 3h: la casilla dice si se sincroniza; el texto, solo «Sincronizado»

Pedido: los archivos sincronizados deben salir marcados y decir solo «Sincronizado».

| Hora | Paso | Resultado |
|---|---|---|
| — | La casilla de archivos y carpetas = se sincroniza en este PC. Desmarcar un archivo lo añade a la lista de exclusión («ruta/»), que el descubrimiento aplica también a archivos (`DiscoveryPhase::isInSelectiveSyncBlackList` → `processBlacklisted`: se quita del PC si no se cambió aquí). Se dejan de usar los estados anclados | `testCheckBoxSaysWhetherItSyncsHere` (`checkStateIn`) |
| — | Texto «Sincronizado» para archivos en la nube y descargados; la nube sobre el icono y la ayuda emergente siguen distinguiéndolos | `testProjectFilesShowTheStateNow` ajustada |
| 00:50 | Pantalla con «AU cola» › «A» | «a1.txt» y «a2.txt» marcados y «Sincronizado» |
| — | Pruebas; clang-format; clang-tidy; `git diff --check` | Correctas; 0 avisos |

No comprobado: desmarcar un archivo en el programa del usuario.

### Ajuste 3i: «Mostrar» en lugar de «Abrir»; «Cargando» que tardaba (2026-12-14)

Pedido: al seleccionar un archivo no debe estar «Abrir», solo «Mostrar», en lugar de «Mostrar en la carpeta», y que sirva para archivos y carpetas.

| Hora | Paso | Resultado |
|---|---|---|
| — | `FileDetailPanel`: «Mostrar», «Ver en el CDE» y «Versiones»; se quita «Abrir». «Mostrar» abre en el Explorador la carpeta existente más cercana (`MainWindowUtils::nearestExisting`), también si el elemento aún no está en el disco | `testFileDetailPanelOffersWhatCanBeDone`, `testNearestExistingFolderIsShown` |
| 00:59–01:05 | Pantalla tras instalar, con 10 proyectos marcados y sincronizándose | «65 · AU cola» quedó más de 30 s en «Cargando el contenido del proyecto…»; a las 01:05 ya mostraba A, B, C y Grande. No se tomó registro: la causa probable (la consulta espera a que la sincronización deje libre la conexión) no está comprobada |
| — | Revisión del código: `showProject` abortaba las consultas recorriendo `_jobs`, y cada consulta abortada termina en el acto y se quita de `_jobs` mientras se recorre. Con 50 consultas, el bucle antiguo abortó 40 (comprobado poniéndolo de nuevo en la prueba). Ahora se sacan primero (`abortListings`) | `testAbortedListingsAreAllAborted` (falla con el bucle antiguo: 40 de 50) |
| — | Si la carpeta del proyecto tarda más de 5 s (`filesSlowListing`), el aviso añade «El CDE aún no ha respondido: puede que la conexión esté ocupada con la sincronización en curso.» Se mantiene el tiempo límite de 5 min de `AbstractNetworkJob` | `testSlowListingSaysWhyItWaits` |
| 01:15 | Pantalla con «AU cola» | Carga al momento; carpeta «A» y «sub» con Mostrar y Ver en el CDE activos |
| — | MainWindowTest y AccountTest; clang-format; clang-tidy; `git diff --check` | Correctas; 0 avisos |

No comprobado en pantalla: «Mostrar» con un archivo seleccionado (la selección por UI Automation no llega a las filas hijas) ni el aviso de espera larga (la sincronización estaba al día).

### Ajuste 3j: porcentaje exacto en proyectos y archivos; carpetas de proyectos sincronizados en azul (2026-12-14)

Pedido: la barra no muestra un porcentaje exacto de avance, ni en proyectos ni en archivos; las carpetas de los proyectos sincronizados deben ser azules.

| Hora | Paso | Resultado |
|---|---|---|
| — | Causa en proyectos: con contenido en la pasada, el porcentaje iba solo por bytes y no contaba carpetas ni marcadores (una pasada de 9 marcadores hechos y un archivo pendiente daba 0 %). Ahora `progressOf`: cada elemento pesa sus bytes más `itemProgressBytes` (64 KiB) | `testProgressWeighsBytesAndItems` (45 % en ese caso; 70 % con medio archivo transferido) |
| — | Causa en archivos: un archivo mostraba el porcentaje de su transferencia sin decimales y una carpeta, ninguno. Ahora `ProjectSyncTracker::transferUnder(ruta)` y el mismo cálculo: «Sincronizando 40,3 %» en archivos y carpetas; «Pendiente» antes de que la pasada lo cuente | `testTrackerCountsPerProject` ampliada, `testProjectFilesShowTheStateNow` ajustada |
| — | Texto con un decimal redondeado hacia abajo (`percentText`), también en Actividad («40,4 %») | `testProgressWeighsBytesAndItems`, prueba de Actividad ajustada |
| — | Carpeta de un proyecto que sincroniza: azul, el mismo de las carpetas interiores (`ProjectsModel::folderColor`); gris si no sincroniza o se está añadiendo o quitando. También en el panel de detalle | `testSyncedProjectFoldersAreBlue` |
| 01:54 | Pantalla, buscando «AU» | «AU cola» con la carpeta azul y «Sincronizado 100 %»; los no marcados, grises |
| — | MainWindowTest y AccountTest; clang-format; clang-tidy; `git diff --check` | Correctas; 0 avisos |

No comprobado en pantalla: el porcentaje durante una sincronización (todo estaba al día y no se marcan proyectos sin permiso del usuario).

Ajuste 3j-bis (pedido: «un azul más oscuro»): `colorFolder` pasa de #54AEFF a #2B6CB0, para proyectos sincronizados y carpetas interiores; no se usa #0969DA porque es el azul de la marca ⟳ y no se distinguiría sobre la carpeta. Pruebas correctas; instalado a las 02:01. No visto en pantalla: el usuario había desmarcado «AU cola» y no se localizó otro proyecto marcado sin cambiar filtros.

### Ajuste 3k: qué se ve antes del porcentaje, y descarga al abrir con porcentaje (2026-12-14)

Pedido (capturas «Añadiendo…» sin porcentaje y archivos sin avance): investigar. Causa (por el código, sin medir): con archivos virtuales casi no hay bytes; lo que tarda es esperar al CDE y la exploración de carpetas, sin total conocido; la creación de marcadores va de 0 a 100 % en menos de un segundo; la descarga al abrir un archivo informaba solo al Explorador. El usuario pidió hacerlo todo, también en el componente de archivos virtuales.

| Hora | Paso | Resultado |
|---|---|---|
| — | A: «Añadiendo… N s» / «Quitando… N s» | `testStateAndProgress`, `testAppliedChoiceShowsProgressUntilTheRunEnds` |
| — | B: «Explorando…», «Explorando… N encontrados», «Esperando a la sincronización…»; «Pendiente» en el contenido | `testTrackerCountsWhatItExplores`, `testAppliedChoiceShowsProgressUntilTheRunEnds` |
| — | C: la pasada que termina bien queda completa (100 %) hasta la siguiente; la que falla se descarta; la barra llena se mantiene 800 ms | `testTrackerCountsPerProject` ajustada, `testTrackerCountsWhatItExplores` |
| — | D: `HydrationJob::progress` → `Vfs::hydrationProgress` → Actividad y «Descargando 37,2 %» en el contenido | `testActivityTrackerRecordsAndKeepsTheHistory` ampliada (25 %, tope 100 %, tamaño desconocido), `testProjectFilesShowTheStateNow` ampliada. Sin prueba automática del componente: la prueba de Nextcloud de abrir un archivo en línea (`testOpeningOnlineFileTriggersDownload`) se detiene antes con QEXPECT_FAIL |
| — | MainWindowTest (52), AccountTest, SyncCfApiTest (106 s); clang-tidy sin avisos; `git diff --check` | Correctas. clang-format solo en `src/gui/mainwindow` y la prueba: en los archivos de Nextcloud se respeta su formato para no reformatear líneas ajenas |
| 02:43 | Instalado | El programa abre; 1 proyecto marcado y al día |

No comprobado en pantalla: ninguno de los cuatro textos nuevos (hace falta marcar un proyecto o abrir un archivo en el equipo del usuario).

### UI-87 v27: la maqueta vuelve a reflejar el programa (2026-12-14)

Pedido: «partamos de cero primero actualiza nuestro UI-87». Carpeta: `Auditoria/ejecuciones/interfaz_2026-12-14_075644Z/` (plantilla, `UI-87.html`, `spec_UI-87.json`, capturas p1–p8).

| Hora | Paso | Resultado |
|---|---|---|
| — | Pestañas: Proyectos, «N.º · nombre» (contenido del proyecto), Actividad reciente cerrable (Ctrl+H), ajustes cerrables | Como el programa |
| — | Proyectos: columna N.º; «Seleccionar todo» y «Quitar todo» en la barra; sin Guardar/Deshacer ni pie de cambios: la elección se aplica sola (1,5 s), «Aplicando la elección… (N s)» y «N proyectos en tu carpeta: sincronizando.»; sin menú contextual | Como el programa |
| — | Pancartas: «Añadiendo… N s», «Quitando… N s», «Esperando a la sincronización…», «Explorando… N encontrados», «Sincronizando x,x %», «Quitando…», «Quitando x,x %», «Sincronizado 100 %», «No sincroniza», «En pausa», «Con errores»; carpetas azules #2B6CB0 | Simuladas por fases al marcar o desmarcar |
| — | Panel del proyecto: Abrir carpeta, Ver en el CDE, Ver contenido, Sincronizar ahora / Sincronizar esta carpeta, Dejar de sincronizar, Quitar descarga del PC | Como el programa |
| — | Contenido: árbol con casillas (parcial y deshabilitadas bajo carpetas excluidas), «Sincronizado», «No sincroniza», «Pendiente», «Sincronizando x,x %», «Descargando x,x %»; panel Mostrar, Ver en el CDE, Versiones; simulación «Abrir un archivo en el Explorador» | Como el programa |
| — | Actividad reciente: tabla Nombre, Proyecto, Sincronizado, Tamaño, Modificado, sin buscador ni panel; pancartas «100 %», «x,x %», «Error», «Conflicto», «Eliminado» | Como el programa |
| — | Menús, alta de cuenta («Añadir cuenta…») y reproductor («Buscando cambios…», «%1/s · quedan %2», «N archivos con errores · Mostrar») | Como las traducciones |
| — | Prueba playwright (`prueba87v27.py`) | 0 errores de JavaScript; capturas revisadas |
| 08:08Z | `llenar-ui … UI-87 --autorizado --ancho 1310 --alto 940` (antes: versión 570, revisión 22374, sin cambios ajenos) | Versión 571, revisión 22466. UI-87 en (3119, 6700), 1310×940; el HTML guardado es el enviado; las otras cajas, iguales que antes |

Nota en la maqueta: los archivos son virtuales (a petición), así que «Sincronizado» no significa descargado. Pendiente de decidir: cómo descargar de verdad en el equipo (opciones 1, 2 y 3 propuestas).

### Ajuste 3l: el alta de cuenta, dentro del cuerpo de la ventana (2026-12-14)

Pedido (captura: «Añadir cuenta» abría la ventana «Iniciar sesión con CM Desktop Connector»): «debería ser igual que el prototipo dentro del cuerpo; investiga y luego desarrolla». Causa: todas las entradas del alta llamaban a `OwncloudSetupWizard::runWizard`, que abre la ventana QML de Nextcloud. Su `AccountWizardController` no depende de esa ventana, así que la pestaña nueva lo usa directamente.

| Hora | Paso | Resultado |
|---|---|---|
| — | `OwncloudSetupWizard::runInPage()`; `ownCloudGui::slotNewAccountWizard()` y `slotNewAccountWizardForLoginFlow()` muestran la pestaña; `application.cpp` (baja de la última cuenta) y `urischemehandler.cpp` pasan por ahí | Sin ventana QML |
| — | `AccountSetupTab`: Servidor (proxy y certificado en «Opciones avanzadas»), Iniciar sesión (o usuario y contraseña), Carpeta y opciones; pie «Paso N de 3 · …», Atrás y el botón del paso | `testAccountSetupStepsFollowTheWizard`, `testAccountSetupSetsTheProxyAndCanBeCancelled` |
| — | Selector: «Nueva cuenta (sin terminar)»; volver a una cuenta deja el alta pendiente; al terminar, se selecciona la cuenta nueva | `testAccountSelectorListsTheUnfinishedAccount`, `testAccountSelectorGoesBackToAnAccountAndKeepsTheWizard` |
| — | La sincronización solo se detiene mientras se ve la pestaña del alta | Visto en pantalla: al volver a la cuenta, «Al día» |
| — | 59 traducciones nuevas; icono Octicons `person` | `client_es.qm`: 1669 traducciones, 0 sin terminar |
| — | MainWindowTest (56) y AccountTest; clang-tidy sin avisos en `accountsetuptab`, `accountpanel`, `mainwindow`, `projectsynctracker` y en las líneas tocadas de `owncloudsetupwizard`, `owncloudgui` y `urischemehandler`; `git diff --check` | Correctas |
| 03:37 | Instalado. En pantalla: la pestaña «Nueva cuenta» en el cuerpo, con el paso 1 en español; el selector con «Nueva cuenta (sin terminar)»; volver a la cuenta y retomar el alta | Como la maqueta |

No comprobado en pantalla: los pasos 2 y 3, el proxy, el certificado y el aviso de conexión segura (habría que iniciar sesión y crear una cuenta en el equipo del usuario). Sin prueba automática: `OwncloudSetupWizard::runInPage` (usa `FolderMan`, que no existe en MainWindowTest).

Corregido de paso: aviso C4804 en `projectsynctracker.cpp` (`QSet::remove` devuelve `bool`). Los archivos de Nextcloud tocados con Python habían quedado con CRLF; vueltos a LF.

### Ajuste 3m: «Cerrar sesión» en el panel de cuenta (2026-12-15)

El usuario pidió un botón «Cerrar sesión» encima de «Ir a la carpeta». Hace lo mismo que el «Cerrar sesión» de los ajustes de cuenta de Nextcloud: la cuenta se queda, se olvidan sus credenciales y sus carpetas dejan de sincronizar. Bajo el selector se lee «servidor · Sesión cerrada» y el botón pasa a «Iniciar sesión», que vuelve a pedir las credenciales. Sin cuenta (o con el alta pendiente a la vista) está desactivado.

| Hora | Qué | Comprobación |
|---|---|---|
| — | `AccountPanel`: botón `_session`, `toggleSession()` y `refreshSession()` (conectado a `AccountState::stateChanged` de la cuenta actual); iconos Octicons `sign-out` y `sign-in` | `testAccountPanelLogsOutAndInAgain` (cuenta falsa puesta en Conectada con `slotConnectionValidatorResult`) |
| — | 3 traducciones nuevas (Cerrar sesión, Iniciar sesión, Sesión cerrada) | Script de traducción: 3 añadidas |
| — | MainWindowTest (57) y AccountTest; clang-tidy sin avisos en `accountpanel`; `git diff --check` | Correctas |
| 09:06 | Instalado con `compilar_ninja.ps1` (sin instalador, por orden del usuario). En pantalla: «Cerrar sesión» encima de «Ir a la carpeta», en español | No pulsado: cerraría la sesión del usuario |

No está en la maqueta UI-87: habría que añadirlo si se quiere mantener la maqueta al día. De paso: con la cuenta desconectada (sin red), Nextcloud lleva el cierre de sesión a «pidiendo credenciales» en vez de «sesión cerrada» (`AccountState::setState`); el botón sigue a ese estado tal cual.

### Ajuste 3n: diagnóstico de «Cerrar sesión» y del inicio de sesión externo (2026-12-15, solicitud 0005)

El usuario pulsó «Cerrar sesión» y vio que el cuerpo seguía igual (913 proyectos, «Al día») y que «Iniciar sesión» iba a un cuadro aparte. Diagnóstico, sin tocar código:

- El botón sí cerraba la sesión (como Nextcloud: la cuenta se queda sin credenciales), pero solo el panel de cuenta escuchaba el estado de la cuenta; el resto de la ventana no.
- «Iniciar sesión» seguía el camino de Nextcloud: `HttpCredentialsGui::askFromUser` abre un `QInputDialog` y `WebFlowCredentials::askFromUser` una ventana de navegador. Con usuario y contraseña, Nextcloud vuelve a detectar el tipo de autenticación y, si el CDE anuncia el inicio por navegador, no muestra nada («Bad http auth type»).

Propuesta B (elegida por el usuario): conservar la cuenta y mostrar el inicio de sesión en el cuerpo, con el formulario del paso 2 del alta; costura en las clases de credenciales. Propuesta A (descartada): quitar la cuenta al cerrar sesión. Detalle en `consultas/solucion_0003.md`, apartado 6.

### Ajuste 3o: inicio de sesión dentro del cuerpo (2026-12-15)

| Hora | Qué | Comprobación |
|---|---|---|
| — | `CredentialsPrompt` (`src/gui/creds/credentialsprompt.h/.cpp`); `HttpCredentialsGui` y `WebFlowCredentials` preguntan a la costura antes de sus cuadros y reciben la respuesta con `setPasswordFromUser` / `setCredentialsFromUser` / `giveUpAsking`; `ownCloudGui` la implementa (crea la ventana si hace falta) | `testCredentialsAskThePromptBeforeTheirDialog` |
| — | `SignInPage` en el cuerpo; `MainWindow::refreshBody()` escucha `stateChanged`; panel derecho «Sesión cerrada»; barra de estado «Sesión cerrada en <host>»; «Iniciar sesión» del panel enfoca la página | `testSignInPageTakesThePasswordInTheBody`, `testAccountPanelLogsOutAndInAgain` |
| — | Ayudantes del alta movidos a `MainWindowUtils` (`mutedLabel`, `errorLabel`, `showError`, `setTextIfIdle`, `pageHeading`) para no duplicarlos | MainWindowTest |
| 09:36 | MainWindowTest 60/60, AccountTest, clang-tidy sin avisos; instalado 09:40 | — |
| 09:40 | En pantalla: la ventana se abrió sola con la página, pero en modo navegador y atascada en «Conectando con el CDE…»; al rato, «Sesión cerrada» | Registro `logs/20261215_0940_nextcloud.log.0` |

Lo que enseñó el registro:

1. El CDE (Nextcloud 28.0.4) no tiene el inicio por navegador: `index.php/login/v2` responde 404, y `Flow2Auth` calla ante un 404 (lo toma por «aún no autenticado»). El alta usa usuario y contraseña por eso.
2. Nextcloud convierte toda cuenta `http` en `webflow` al cargarla (`accountmanager.cpp`, «Migrate to webflow»), así que la petición de credenciales llega siempre por `WebFlowCredentials`, aunque la cuenta se creara con contraseña.
3. Al pasar por «desconectado» (camino normal de `signIn()`), el cuerpo volvía a las pestañas un instante, «Proyectos» pedía la lista, el CDE respondía 401 y la comprobación de borrado remoto de Nextcloud cerraba la sesión otra vez (`slotHandleRemoteWipeCheck` → `signOutByUi`).
4. Una vez cerrada la sesión por esa vía, `checkConnectivity()` no hace nada hasta `signIn()`.

Correcciones:

| Hora | Qué | Comprobación |
|---|---|---|
| — | La página decide el formulario como el alta, con `DetermineAuthTypeJob`: contraseña (y la entrega a `WebFlowCredentials` con el usuario de la cuenta) o navegador; el navegador solo se abre al pulsar «Abrir el navegador» | `testWebFlowRequestTakesThePasswordWhenTheCdeAsksForOne`, `testSignInPageRunsTheBrowserFlowAndShowsItsError` |
| — | La página, una vez mostrada, se queda hasta que la cuenta está conectada (no vuelve a las pestañas en «desconectado») | Visto en el registro de 09:51: sin petición de proyectos ni cierre por 401 |
| — | Tras entregar la contraseña con la sesión cerrada, se llama a `signIn()` | `testSignInPageTakesThePasswordInTheBody` |
| — | El botón del panel dice «Iniciar sesión» también mientras el CDE pide credenciales | `testAccountPanelLogsOutAndInAgain` |
| 09:49 | MainWindowTest 61/61, AccountTest, clang-tidy sin avisos, `git diff --check` | Correctas |
| 09:51 | Instalado. En pantalla: la ventana se abre sola con «Vuelve a iniciar sesión», usuario «admin» y el campo de contraseña; «Sesión cerrada» en el panel derecho y en la barra de estado; sin cuadros aparte | `sesion4.png` (scratchpad) |
| 09:58 | Instalado el retoque del panel. En pantalla: el botón del panel dice «Iniciar sesión» junto a la página de contraseña; el resto igual que a las 09:51 | `sesion5.png` (scratchpad) |

No comprobado: iniciar sesión de verdad (son las credenciales del usuario; no se teclean), el modo navegador con un CDE que lo tenga (solo en la prueba con CDE falso), y el cambio de cuenta desde una petición de otra cuenta (solo por prueba del panel). La maqueta UI-87 no tiene todavía la página «Sesión cerrada».

### Ajuste 3p: sin alta a medias en el selector (2026-12-15, solicitud 0006)

El usuario vio «Nueva cuenta (sin terminar)» junto a «Francis Vin» en el selector y lo tomó por una cuenta con sesión iniciada. La entrada era el asistente dejado a medias al cambiar de cuenta, conservado a propósito en el ajuste 3l. Se cambia el criterio: elegir una cuenta cancela el alta.

| Hora | Qué | Comprobación |
|---|---|---|
| — | `AccountPanel`: `setNewAccountShown(bool)` sustituye a `setPendingAccount(pending, shown)`; la entrada se llama «Nueva cuenta», solo existe mientras el alta se ve, y elegir una cuenta la quita. Fuera `pendingAccountRequested` e `isPendingAccountShown` | `testAccountSelectorShowsTheNewAccountWhileItIsSetUp`, `testAccountSelectorChoosingAnAccountDropsTheNewOne` |
| — | `MainWindow`: `currentAccountChanged` con alta en curso llama a `cancel()` del asistente (su `finished` termina el alta, como la ×). Fuera la pausa de sincronización propia de la ventana: la pone el asistente de Nextcloud al empezar y la quita `Application::slotownCloudWizardDone` al acabar, y ya no hay alta oculta que la dejara parada | `testAccountSetupSetsTheProxyAndCanBeCancelled` (cancelar emite `finished(Rejected)`) |
| — | Traducción «Nueva cuenta» en `OCC::AccountPanel`; quitada la entrada obsoleta «sin terminar» del `.ts`; `ARQUITECTURA_VENTANA_PRINCIPAL.md` (fila del panel y punto 4 del alta) | `traducir_ventana_principal.py`: «añadidas 1» |
| 10:10 | MainWindowTest 61/61 (dos pruebas reescritas), AccountTest, clang-tidy sin avisos en `accountpanel.cpp` y `mainwindow.cpp`, `git diff --check` | Correctas |
| 10:14 | Instalado. En pantalla, por UI Automation y sin tocar la cuenta del usuario: «Archivo › Añadir cuenta…» muestra el selector con «Nueva cuenta», «Sin cuenta» en el panel derecho y los botones en gris (`alta1.png`); elegir «Francis Vin» con el teclado cancela el alta, vuelve la página de sesión y el selector lista solo «Francis Vin» y «+ Añadir cuenta…» (`alta3.png`, lista leída por UI Automation) | Como lo pedido |

No comprobado: cancelar el alta a mitad de un paso con peticiones en curso (paso 2 o 3); la prueba del asistente cubre `cancel()` desde el paso 1. La maqueta UI-87 sigue mostrando «Nueva cuenta (sin terminar)» en el selector: pendiente de actualizar.

### Ajuste 3q: cerrar sesión quita la cuenta (2026-12-15, solicitud 0006, pedidos 3 y 4)

Con el alta a medias ya fuera, el usuario seguía viendo «Francis Vin», el servidor y los botones con la sesión cerrada. Entre ocultar el perfil (opción C) y quitar la cuenta (opción A) eligió la A: «no hay por qué guardar».

Lo comprobado antes de programar:

- Nextcloud quita una cuenta con `AccountManager::deleteAccount` + `save()` (así lo hace `User::removeAccount` de la bandeja). `FolderMan` quita las carpetas de la cuenta al recibir `accountRemoved`: borra la base de datos de sincronización y desregistra la raíz de archivos bajo demanda; los archivos del disco se quedan.
- `Application::slotAccountStateRemoved` abre el asistente cuando no queda ninguna cuenta, así que la ventana solo tiene que refrescar el cuerpo.
- Al dar de alta otra vez la misma carpeta, la exploración de Nextcloud descarta los marcadores de posición sin entrada en la base («Wiping virtual file without db entry», `discovery.cpp`) y los vuelve a crear; los archivos descargados se comparan con el CDE como archivos locales nuevos.

| Hora | Qué | Comprobación |
|---|---|---|
| — | `AccountPanel`: el botón es siempre «Cerrar sesión»: pregunta (`confirmLogOut`, virtual para las pruebas; cuadro con el nombre de la persona) y quita la cuenta con `deleteAccount` + `save`. Ya no hay variante «Iniciar sesión» ni señal `signInRequested`: volver a entrar cuando el CDE pide las credenciales ocurre en el cuerpo (`SignInPage`). Fuera el icono `sign-in.svg` | `testAccountPanelLogOutRemovesTheAccountAfterAsking` («No» conserva; «Sí» quita; con la sesión cerrada por el CDE el botón sigue siendo «Cerrar sesión») |
| — | `MainWindow`: `accountRemoved` refresca el cuerpo (sin cuenta, nada que mostrar hasta que la aplicación abre el alta) | — |
| — | Traducciones «¿Cerrar la sesión de %1?» y la consecuencia; quitada «Log in» del contexto del panel; `ARQUITECTURA_VENTANA_PRINCIPAL.md` | `traducir_ventana_principal.py`: «añadidas 2» |
| 10:33 | MainWindowTest 61/61, AccountTest, clang-tidy sin avisos, `git diff --check` | Correctas |
| 10:34 | Instalado. En pantalla, por UI Automation: «Cerrar sesión» abre el cuadro «¿Cerrar la sesión de Francis Vin? La cuenta se quita de este equipo con su selección de proyectos. Los archivos ya descargados se quedan en la carpeta.»; se respondió «No» y la cuenta sigue. Los botones salían «Yes» y «No»: el programa no carga las traducciones de Qt | Lectura de los controles del cuadro |
| — | Botones propios «Cerrar sesión» y «Cancelar» (predeterminado «Cerrar sesión»); traducción «Cancelar» | MainWindowTest 61/61; clang-tidy sin avisos; `traducir_ventana_principal.py`: «añadidas 1» |
| 10:39 | Instalado. En pantalla: el cuadro con «Cerrar sesión» y «Cancelar» (`confirmar2.png`); pulsado «Cancelar» por UI Automation y la cuenta sigue (`despues_cancelar.png`). No se ha quitado la cuenta del usuario | Capturas en el scratchpad |

No comprobado: quitar una cuenta de verdad y volver a darla de alta sobre la misma carpeta (sería la cuenta del usuario); qué hace Windows con los marcadores de posición no descargados cuando se desregistra la raíz. La maqueta UI-87 no refleja aún que «Cerrar sesión» quite la cuenta.


### Ajuste 3r: «Salir» cierra el programa (2026-12-15, solicitud 0007)

El usuario vio que «Archivo › Salir» solo escondía la ventana (lo tomó por minimizar) y que el «Salir» del icono de la bandeja tampoco cerraba el programa.

Diagnóstico (reproducido por UI Automation a las 13:3x: tras «Archivo › Salir», el proceso 18584 seguía vivo y sin ventana):

1. Los dos «Salir» llaman a `QCoreApplication::quit`, como en Nextcloud (`owncloudgui.cpp`, conexiones de `MainWindow::quitRequested` y `Systray::shutdown`).
2. En Qt 6, `quit()` cierra antes todas las ventanas de primer nivel y se cancela si alguna rechaza el cierre (en Qt 5 salía sin más). Fuente: informe KDE 480652, que cita el cambio de Qt.
3. `MainWindow::closeEvent` rechazaba siempre el cierre (`ignore()` + `hide()`) para que la × la mandara a la bandeja. Qt no distingue la × del cierre que provoca `quit()`, y el evento de cierre llega aunque la ventana esté oculta: en cuanto la ventana se había creado, ninguna salida funcionaba.
4. El rechazo no hacía falta: `Application` ya pone `quitOnLastWindowClosed` a falso, así que aceptar el cierre solo esconde la ventana (comportamiento de `QWidget::close` sin `WA_DeleteOnClose`, que `ownCloudGui` deja desactivado).

| Hora | Qué | Comprobación |
|---|---|---|
| — | Quitada la sobrecarga `closeEvent` de `MainWindow` (y el `#include <QCloseEvent>`); comentario de clase y `ARQUITECTURA_VENTANA_PRINCIPAL.md` explican por qué la ventana no debe rechazar el cierre | `testClosingHidesTheWindowAndExitQuits`: `close()` devuelve true y la ventana queda oculta; «Archivo › Salir» conectado a `quit` como en `ownCloudGui` hace terminar `QCoreApplication::exec()` con 0 (un temporizador de 3 s devuelve 1 si no sale) |
| 13:4x | Con el `closeEvent` repuesto a propósito, la prueba falla («`window.close()` returned FALSE»); con el arreglo, MainWindowTest 62/62 y AccountTest; clang-tidy sin avisos en `mainwindow.cpp`; `git diff --check` | Correctas |
| 13:50 | Instalado con `compilar_ninja.ps1`. En pantalla, por UI Automation: abrir la ventana y «Archivo › Salir» termina el proceso; se volvió a arrancar el programa (`C:\Program Files\CM Desktop Connector\bin\cmdesktopconnector.exe`, pid 13444) | Proceso terminado y arrancado de nuevo |

No comprobado: el «Salir» del icono de la bandeja en pantalla (su menú no se alcanza sin el ratón; sigue el mismo camino, `QCoreApplication::quit`, y el único estorbo era el rechazo del cierre, ya quitado). La prueba nueva ejecuta el bucle de eventos del proceso de pruebas, y en él se vuelcan avisos de trabajos de red pendientes de pruebas anteriores (borrado de tokens contra el CDE falso): son ruido, no fallos.

Añadido del mismo día («me falta el minimizar en Archivo»): el usuario echó en falta en el menú Archivo lo que «Salir» hacía antes por error.

| Hora | Qué | Comprobación |
|---|---|---|
| — | «Archivo › Minimizar» (Ctrl+M), encima de «Salir»: llama a `close()`, que oculta la ventana en la bandeja como la ×. Traducción «Minimizar» en `OCC::MainWindow`; `ARQUITECTURA_VENTANA_PRINCIPAL.md` | `testClosingHidesTheWindowAndExitQuits` ampliada: la acción «Minimize» oculta la ventana. MainWindowTest 62/62, AccountTest, clang-tidy sin avisos, `git diff --check` |
| 23:46 | Instalado. En pantalla, por UI Automation: «Archivo › Minimizar» deja la ventana no visible (`IsWindowVisible` del handle pasa de True a False) y el proceso sigue; el doble clic en la bandeja la vuelve a abrir (`minimizar3.png`) | Como lo pedido |

### Ajuste 3s: ojo para ver la contraseña (2026-12-16, solicitud 0008)

| Hora | Qué | Comprobación |
|---|---|---|
| — | `MainWindowUtils::passwordField(parent)`: un `QLineEdit` en modo contraseña con una acción al final («showPassword», icono `eye` de Octicons) que, marcada, muestra lo escrito, cambia el icono a `eye-closed` y el texto de ayuda a «Ocultar la contraseña». Usado en los cuatro campos de contraseña: CDE (paso 2 del alta), proxy, certificado y página de inicio de sesión. Iconos `eye.svg` y `eye-closed.svg` (Octicons, descargados del repositorio `primer/octicons`) registrados en `resources.qrc`; traducciones en `OCC::MainWindowUtils` | `testPasswordFieldShowsWhatIsTypedOnlyWhileTheEyeIsPressed` (modo de eco, texto de ayuda e icono en cada pulsación; tres ojos en el alta); `testSignInPageTakesThePasswordInTheBody` comprueba el ojo de la página |
| 11:3x | MainWindowTest 63/63, AccountTest, clang-tidy sin avisos en los tres archivos, `git diff --check` | Correctas |
| 11:34 | Instalado con `compilar_ninja.ps1`. Para llegar al paso 2 por UI Automation se puso la dirección del CDE con `ValuePattern`, pero el asistente no la recibe así (escucha `textEdited`) y respondió «La dirección del servidor no parece ser válida». Un intento con `SendKeys` se hizo sin comprobar antes qué ventana tenía el foco: pudo escribir la dirección y un Intro en otra ventana; se avisa al usuario. Mientras tanto el usuario llegó al paso 2 por su cuenta: la captura mostró el ojo al final del campo, pulsado, con la contraseña visible y el icono `eye-closed`. La captura se borró por contener la contraseña | Ojo visto en pantalla |

No comprobado por mí: el ojo del proxy, del certificado y de la página de inicio de sesión en pantalla (solo por prueba). Regla para la automatización a partir de ahora: nada de `SendKeys` ni `SendInput`; solo UI Automation y mensajes a nuestra ventana, y nunca mientras el usuario está usando el programa.

### Ajuste 3t: la carpeta espera la lista de proyectos antes de su primera sincronización (2026-12-16, solicitud 0009)

Diagnóstico: `holdUntilFirstChoice` dejaba la carpeta nueva en pausa (`setSyncPaused(true)`) hasta que `reload()` recibiera la lista y `applyExclusions()` excluyera todos los proyectos. Esa pausa es la misma que quitan el botón de reanudar, «Reanudar ahora» y el temporizador de «Pausar durante…» del panel de control, y al reanudar el panel fuerza una sincronización. Con la lista aún en camino (913 proyectos, más de 54 s), la carpeta no tenía exclusiones y la sincronización de las 11:39 creó un marcador por cada carpeta del CDE. No se pudo confirmar por el registro qué reanudó la carpeta: el archivo de registro del día estaba vacío (sin volcado a disco). Segundo factor: la carpeta F:\NUBE_CDE_001 conservaba marcadores de la cuenta anterior (cerrar sesión no borra archivos).

| Hora | Qué | Comprobación |
|---|---|---|
| — | `Folder::isWaitingForProjects()` / `setWaitingForProjects(bool)`: estado propio, guardado en el diario de sincronización (`cmdc_waiting_for_projects`) y leído en el constructor; `canSync()` devuelve falso mientras espera, así que ningún camino (reanudar, F5, temporizador, planificador) sincroniza. `holdUntilFirstChoice` lo activa en vez de pausar; `resumeIfNothingChosen` y el guardado de una elección lo quitan (y siguen quitando la pausa, por las carpetas creadas con la versión anterior) | `testFolderWaitsForTheListOfProjectsBeforeItsFirstSync`: carpeta real con `FolderMan::addFolder` y cuenta falsa; tras `holdUntilFirstChoice`, `canSync()` falso aunque se pause y reanude y se fuerce la sincronización; clave en el diario; al quitar la espera, `canSync()` verdadero |
| — | `SyncControlPanel`: «Esperando la lista de proyectos del CDE» con icono de reloj; pausar, reanudar y sincronizar desactivados mientras espera (modo ligero sigue); traducción en `OCC::SyncControlPanel` | Misma prueba: texto del panel y un solo botón activo |
| 12:2x | MainWindowTest 64/64, AccountTest, clang-tidy sin avisos en `folder.cpp`, `projectstab.cpp` y `synccontrolpanel.cpp`, `git diff --check` | Correctas |
| 12:30 | Instalado. La carpeta del usuario (creada con la versión anterior, en pausa y sin elección) recibió la lista, excluyó los 913 proyectos y se reanudó: a las 12:31 el panel dice «Al día», «0 de 913», y F:\NUBE_CDE_001 queda solo con la base de datos de sincronización y `Desktop.ini` (913 carpetas retiradas) | Captura `espera1.png` (scratchpad) y listado de la carpeta |

No comprobado en pantalla: el estado «Esperando la lista de proyectos del CDE» con una carpeta nueva (haría falta un alta nueva; solo por prueba automática). Pendiente aparte: el registro del programa no se vuelca a disco hasta cerrar, lo que impide diagnosticar en caliente.

### Ajuste 3u: tampoco se crea nada bajo demanda mientras se espera la lista (2026-12-16, solicitud 0009, pedido 3)

Diagnóstico, con el registro del día (`20261216_1231_nextcloud.log.0`, que esta vez sí se volcó) y el diario de la carpeta:

- 12:30:24 arranque con la versión 3t; 12:30:25 la cuenta conecta y `termsOfServiceChanged` quita la pausa de la carpeta antigua (creada con la versión anterior, sin espera): sincronización «NOT Using Selective Sync» que crea 29 carpetas; 12:30:59 llega la lista, se excluyen los 913 proyectos y la siguiente sincronización las retira (`permanent_delete.log`).
- 12:31:17 el usuario quita la cuenta; 12:31:52 alta nueva en la misma carpeta (diario nuevo, con la espera activa). Desde ahí **no hay ninguna «Sync started»**: el estado del 3t funcionó.
- 12:31:56 «ls col job "" new file …» 29 veces y «Updating file record … ItemTypeVirtual»: es `Account::listRemoteFolder`, al que llama la población bajo demanda de CfApi (`cfApiFetchPlaceHolders`, política `CF_POPULATION_POLICY_PARTIAL`) cuando el Explorador abre la carpeta. Ese camino lista el servidor y crea los marcadores sin pasar por la sincronización ni por `Folder::canSync`; solo salta lo que ya está en el diario y lo que está en la lista negra, y mientras se espera la lista de proyectos la lista negra está vacía. De ahí las carpetas de la captura.
- 12:32:28 (aparte): la comprobación de conexión de los 32 s encontró las credenciales «no listas» y pidió iniciar sesión (webflow `login/v2`, 404 en este servidor); a las 12:32:40 la cuenta quedó en «Cerrar sesión». Entre las 12:31:53 y las 12:32:28 no hay ningún 401 ni rastro de `invalidateToken`/`forgetSensitiveData` en el registro; los dos caminos que ponen `_ready = false` en `WebFlowCredentials` no escriben nada en el registro. Causa sin identificar; queda pendiente.
- 13:00:50 (al instalar el 3u): el script de instalación cierra la ventana y, como el programa sigue en la bandeja, lo mata con `Stop-Process -Force`. El alta escribe las listas de sincronización selectiva (`setSelectiveSyncList`), que dejan una transacción abierta en el diario (`commitInternal` confirma y abre otra); todo lo escrito después, incluida la espera, solo se confirma al terminar una sincronización o al cerrar bien. En la sesión de las 12:31 no hubo ninguna sincronización (la cuenta quedó sin sesión a las 12:32:40 y así siguió), así que la espera escrita a las 12:31:52 y los registros de las carpetas creadas bajo demanda se perdieron. Al arrancar a las 13:01:00 la carpeta ya no esperaba y sincronizó «NOT Using Selective Sync» (volvió a crear las carpetas de la raíz); a las 13:01:17, con la lista recibida y todo excluido, la pasada «Using Selective Sync» las retiró (30 borrados en `20261216_1300_permanent_delete.log.0`). Lo mismo le pasaría al usuario con un apagón o un cierre forzado. Se corrige en este mismo ajuste: `setWaitingForProjects` confirma el diario al momento.

| Hora | Qué | Comprobación |
|---|---|---|
| — | El estado de espera pasa al diario: `SyncJournalDb::isWaitingForProjects()` / `setWaitingForProjects(bool)` (clave `cmdc_waiting_for_projects`, privada de `syncjournaldb.cpp`); `Folder` los usa en vez de su constante propia | `testFolderWaitsForTheListOfProjectsBeforeItsFirstSync` comprueba la espera por `journalDb()->isWaitingForProjects()` |
| — | `Account::listRemoteFolder` termina la promesa sin entradas cuando el diario está en espera («ls col job … skipped: the folder waits for the list of projects»): el Explorador ve la carpeta vacía hasta que llega la lista | `testAccount_listRemoteFolder_nothingWhileTheFolderWaitsForTheProjects`: con el diario en espera, ninguna ruta; al quitarla, «A, B, C, S» |
| 12:5x | Regresión demostrada: con el filtro desactivado a propósito (`if (false && …)`), la prueba nueva falla («39 passed, 1 failed»); con el filtro, pasa | `regresion_3u.txt` (scratchpad) |
| 12:54 | AccountTest 40/40, MainWindowTest 64/64; clang-format en las líneas tocadas; clang-tidy sin avisos en `syncjournaldb.cpp`, `folder.cpp` y `account.cpp`; `git diff --check` limpio | Correctas |
| 13:00 | Instalado (primera vez, sin el commit del diario). La cuenta del usuario había vuelto a conectar por su cuenta (credenciales del llavero); la carpeta sincronizó sin exclusiones al arrancar por la pérdida descrita arriba y la siguiente pasada dejó F:\NUBE_CDE_001 con solo el diario y `Desktop.ini` | Captura `instalado_3u.png`: «Francis Vin», «0 de 913», «Buscando cambios…» |
| — | `SyncJournalDb::setWaitingForProjects` confirma la transacción (`commit`) nada más escribir la clave, porque ninguna sincronización sigue a la espera | `testWaitingForProjectsIsCommittedAtOnce` (SyncJournalDBTest): tras escribir las listas como hace el alta, una copia de la base de datos y de su registro de escritura anticipada (lo que encontraría un arranque tras un cierre forzado; el diario usa `locking_mode=EXCLUSIVE`, así que no cabe una segunda conexión) lee 1 y luego 0 |
| 13:1x | Regresión demostrada: con el `commit` desactivado a propósito, la prueba del diario falla (la copia no tiene la clave, «16 passed, 1 failed»); con él, pasa | `regresion_journal.txt` (scratchpad) |
| 13:21 | SyncJournalDBTest 17/17, AccountTest 40/40, MainWindowTest 64/64; clang-tidy sin avisos en `syncjournaldb.cpp`; `git diff --check` limpio. Instalado por segunda vez; al arrancar, la carpeta sincronizó ya con exclusiones (la pasada de las 13:01 había confirmado el diario) y queda «Al día», «0 de 913», F:\NUBE_CDE_001 con solo el diario y `Desktop.ini` | Captura `instalado_3u_2.png` |

No comprobado en pantalla: el Explorador abriendo una carpeta nueva mientras espera la lista (haría falta un alta nueva; cubierto por la prueba de `listRemoteFolder`). Pendiente aparte: la petición de credenciales de las 12:32:28 (sin 401 ni rastro en el registro; los dos caminos de `WebFlowCredentials` que dejan las credenciales «no listas» no escriben nada en el registro).

### Ajuste 3v: la cuenta quitada se suelta; la lista guardada reciente vale; mensaje claro encima de la lista; registro (2026-12-16, solicitud 0010)

Diagnóstico en `consultas/solicitud_0010.md` (versión 0001): el pie decía «Actualizando la lista desde el CDE… (N s)» tras cada alta porque la lista se pedía siempre; y la cuenta quitada con «Cerrar sesión» seguía viva en el modelo de usuarios de la bandeja de Nextcloud (`UserModel`), comprobando la conexión cada 32 s, pidiendo credenciales (12:32:28, 13:25:46) y abriendo el asistente.

| Hora | Qué | Comprobación |
|---|---|---|
| — | **A.** `UserModel` escucha `AccountManager::accountRemoved` y suelta al usuario de esa cuenta (`removeUserOfAccount`, con `deleteLater` del `User`, que tenía la última referencia al `AccountState`); `UserModel::removeAccount` (camino QML de Nextcloud) ya solo quita la cuenta y deja que la señal haga el resto | `testRemovedAccountIsLetGo`: con el modelo de usuarios en marcha, tras `deleteAccount` el modelo pierde la fila y el `AccountState` se destruye (`QPointer` nulo) |
| — | **B.** La lista guardada pasa a llamarse por persona y servidor (`cmdc_proyectos_<usuario@servidor>.json`, `projectsCachePath` limpia los caracteres no válidos). `ProjectsTab::reload()`: si la guardada tiene menos de una hora (`projectsListMaxAge`) es la lista: se excluye lo no elegido y se libera la carpeta sin pedir nada al CDE; si no, `requestFromCde()`. `refreshFromCde()` (y «Reintentar») piden siempre | `testRecentKeptListIsShownWithoutAskingTheCde`: con lista guardada reciente, cero peticiones, carpeta liberada y lista negra escrita; con lista de hace dos horas, una petición y la lista vuelve a guardarse; `refreshFromCde` pide otra vez |
| — | **C.** El mensaje va encima de la lista; dice «Pidiendo al CDE la lista de proyectos para elegir…» o «Actualizando la lista de proyectos para elegir…»; los segundos solo desde 5 s (`waitCounterDelay`) | Misma prueba: el mensaje queda por encima de la vista y, recién pedido, sin contador |
| — | **D.** Registro: «List of projects received: N projects in M ms» y «The list of projects kept is recent: shown without asking the CDE» | — (no se prueba el registro) |
| 13:5x | Regresión demostrada: con A y B desactivados a propósito, las dos pruebas fallan (el modelo de usuarios conserva la fila; la lista guardada no se muestra); con ellos, pasan | `regresion_3v.txt` (scratchpad) |
| 13:57 | MainWindowTest 66/66, AccountTest 40/40, SyncJournalDBTest 17/17; clang-format; clang-tidy sin avisos en `usermodel.cpp`, `projectstab.cpp` y `mainwindowutils.cpp`; `git diff --check` limpio. Todo en primer plano (el usuario pidió no usar tareas en segundo plano) | Correctas |
| 13:58 | Instalado. Al arrancar, sin lista con el nombre nuevo, pidió la del CDE («List of projects received: 913 projects in 1515 ms») y la guardó como `cmdc_proyectos_admin@cmproyectos.cmeducativa.es.json`; el mensaje «Marca los proyectos que quieres…» queda encima de la lista; «Al día», «0 de 913». La lista antigua `cmdc_proyectos_0.json` queda sin uso (se puede borrar) | Captura `instalado_3v.png` |

No comprobado en pantalla: quitar y volver a dar de alta la cuenta (no se toca la cuenta del usuario); cubierto por las pruebas. El siguiente arranque antes de una hora usará la lista guardada sin pedirla.

### Ajuste 3w: «Cerrar sesión» también en el menú Archivo, solo para la cuenta seleccionada (2026-12-16, pedido del usuario con captura del menú)

Diagnóstico: el menú Archivo tenía «Ir a la carpeta», «Abrir el CDE en el navegador», «Minimizar» y «Salir», pero no «Cerrar sesión», que solo estaba como botón del panel de cuenta. El usuario quiere la acción en el desplegable, encima de «Ir a la carpeta», y que cierre únicamente la cuenta seleccionada en el selector del panel. Al probarlo salieron tres fallos del cuerpo que no se habían visto: las acciones que necesitan cuenta (`_needAccount`) no se desactivaban sin ninguna cuenta; el cuerpo no se refrescaba al añadir una cuenta (solo al quitarla); y `AccountPanel::refresh` convertía un selector sin elección (índice −1) en la cuenta 0, con lo que siempre quedaba seleccionada la primera.

| Hora | Qué | Comprobación |
|---|---|---|
| — | `MainWindow`: «Archivo › Cerrar sesión» (sin atajo), encima de «Ir a la carpeta», conectado al mismo `AccountPanel::logOut` que el botón del panel: pregunta y quita solo la cuenta seleccionada en el selector. Entra en `_needAccount`, así que se desactiva sin cuenta, durante un alta y con la sesión cerrada (`account && !_setupShown && !signIn`). `accountAdded` refresca el cuerpo igual que `accountRemoved`. Traducción «Cerrar sesión» en `OCC::MainWindow` | `testFileMenuLogsOutOnlyTheSelectedAccount`: la acción existe, sin atajo, desactivada sin cuenta; con dos cuentas y la segunda seleccionada, «Cancelar» en el cuadro deja las dos; aceptar quita solo la segunda (su `AccountState` se destruye) y la primera sigue |
| — | `AccountPanel::refresh`: solo toma la cuenta del selector cuando hay una elección válida (índice ≥ 0) | Misma prueba (antes quitaba siempre la primera cuenta) |
| 14:2x | Regresión demostrada: sin la acción en el menú, la prueba falla («'logOut' returned FALSE»); con ella, pasa | `regresion_3w.txt` (scratchpad) |
| 14:29 | MainWindowTest 67/67, AccountTest 40/40, SyncJournalDBTest 17/17; clang-format; clang-tidy sin avisos en `mainwindow.cpp` y `accountpanel.cpp`; `git diff --check` limpio. Todo en primer plano | Correctas |
| 14:31 | Instalado con `compilar_ninja.ps1`. Por UI Automation, sin invocar nada: el menú Archivo desplegado tiene «Cerrar sesión» (y=161, sin atajo, activo) encima de «Ir a la carpeta» (y=185); «Salir» al final. Cerrado con Escape | `menu_archivo_ver.ps1` (scratchpad); captura `menu_archivo2.png` |

**Hallazgo al instalar (14:31:01), ajeno al cambio:** el script de instalación cerraba la ventana y, como el programa sigue en la bandeja, lo mataba con `Stop-Process -Force` y abría el nuevo un segundo después. Al arrancar, `PRAGMA quick_check` sobre el diario devolvió «disk I/O error» y Nextcloud lo dio por roto («Consistency check failed, removing broken db», `ownsql.cpp:138`): borró `F:\NUBE_CDE_001\.sync_15d34f97a96b.db` y lo creó vacío (4096 bytes), sin lista negra ni estado de espera. La sincronización siguiente fue «NOT Using Selective Sync» y creó las 29 carpetas de la raíz del CDE. A las 14:36:27, al abrir la ventana, `reload()` usó la lista guardada reciente («kept is recent: shown without asking the CDE»), escribió la lista negra y la pasada «Using Selective Sync» de las 14:36:28 retiró las carpetas: F:\NUBE_CDE_001 queda con el diario, su registro de escritura anticipada y `Desktop.ini`. Hasta que alguien abre la ventana, la carpeta queda con marcadores de más; el programa recién instalado no abre la ventana por sí solo. Arreglo aplicado en `F:\cmdc-craft\compilar_ninja.ps1`: cierra el programa con `cmdesktopconnector.exe --quit` (la opción que trae Nextcloud) y espera hasta 30 s a que salga; solo si no sale lo fuerza y espera 5 s. Queda por decidir si el producto debe protegerse también de un apagón o cierre forzado (por ejemplo, no borrar el diario a la primera o volver a poner la carpeta en espera cuando el diario se recrea).

**Investigado, sin desarrollar (pedido «me aparece este cuadro de opciones antigua… luego desaparece»):** es el cuadro de cuentas de Nextcloud (`Systray::showTrayPopup` → `showQtTrayPopup`, `trayaccountpopup_qt.cpp`), que `Systray` abre al recibir `AccountManager::accountAdded` (`src/gui/systray.cpp:167-168` en Windows y macOS; 175-176 en el resto). Sale junto a la bandeja, negro o con el menú «Agregar cuenta / Ajustes / Salir», y se esconde solo. En el fork no hace falta: al terminar el alta, `Application::slotownCloudWizardDone` ya abre la ventana principal. Sugerencia: quitar esas dos conexiones y una prueba que compruebe que un alta no abre el cuadro.

### Ajuste 3x: el cuadro de cuentas de Nextcloud ya no se abre tras un alta (2026-12-16, pedido del usuario con captura)

Diagnóstico: `Systray` conectaba `AccountManager::accountAdded` con `showTrayPopup()` (en Windows y macOS; en el resto, centrado), así que tras la primera cuenta se abría el cuadro de cuentas de Nextcloud junto a la bandeja («Agregar cuenta / Ajustes / Salir», a menudo negro) y se escondía solo. En el fork sobra: al terminar el alta ya se abre la ventana principal.

| Hora | Qué | Comprobación |
|---|---|---|
| — | `Systray::Systray()`: quitadas las dos conexiones de `accountAdded` → `showTrayPopup` (con su comentario sobre la posición en otros escritorios) | `testAddingAnAccountDoesNotOpenTheTrayPopup`: al añadir una cuenta, `isOpen()` sigue falso y no se emiten `isOpenChanged` ni `openSettings` (lo que emite `showTrayPopup` cuando no hay bandeja, como en las pruebas sin pantalla) |
| 14:43 | Regresión demostrada: con la conexión repuesta a propósito, la prueba falla (`openSettings` emitido una vez; «67 passed, 1 failed»); con el arreglo, pasa. La primera pasada con el arreglo repetía el fallo porque la copia de `systray.cpp` conservó la fecha antigua y Ninja no lo recompiló; actualizada la fecha, pasa | `regresion_3x.txt` (scratchpad) |
| 14:46 | MainWindowTest 68/68, AccountTest 40/40, SyncJournalDBTest 17/17; clang-format en las líneas tocadas; clang-tidy sin avisos en `systray.cpp`; `git diff --check` limpio. Todo en primer plano | Correctas |
| 14:48 | Instalado con `compilar_ninja.ps1` (ya con `--quit`: el programa salió en menos de 1 s). El cuadro solo aparecía tras un alta, y no se da de alta ninguna cuenta del usuario, así que en pantalla no se comprueba; cubierto por la prueba | — |

**El diario volvió a recrearse a las 14:48:52, también con `--quit`.** El mismo rastro que a las 14:31: «disk I/O error» en `PRAGMA quick_check` dos milisegundos después de abrir el diario, «Consistency check failed, removing broken db», y al recrearlo «unable to open database file» con `CANTOPEN system errno -2145452027` (0x801F0005: un error del gestor de filtros de Windows, `FACILITY_USERMODE_FILTER_MANAGER`, no del disco). La sincronización de las 14:48:54 fue «NOT Using Selective Sync» y creó las 29 carpetas; al abrir yo la ventana a las 14:50 la lista guardada reciente aplicó las exclusiones y la pasada de las 14:50:54 las retiró (F:\NUBE_CDE_001 limpia). Orden en el registro: el diario se abre en el constructor de `Folder` (14:48:52.922) **antes** de registrar y conectar la raíz de sincronización de CfApi (14:48:52.9xx y después), y el diario vive dentro de esa raíz; el filtro de archivos en la nube rechaza la lectura mientras la raíz no tiene proveedor conectado. No ocurría en los arranques de las 13:00, 13:21 y 13:58; desde las 14:31 ocurre siempre (dos de dos), sin cambio en ese código entre medias: depende del estado en que Windows deja la raíz (quizá tras las enumeraciones bajo demanda del día). Un cierre forzado no es la causa: con `--quit` pasa igual. `compilar_ninja.ps1` se queda con `--quit` (evita perder lo no confirmado del diario), pero no evita esto.

Propuesta para el producto (sin desarrollar): en `SqlDatabase::openOrCreateReadWrite`, cuando `quick_check` no se puede preparar por un error de E/S (`SQLITE_IOERR`), cerrar y devolver falso sin borrar el archivo, igual que ya hace con `SQLITE_CANTOPEN`; el siguiente `checkConnect` (la sincronización de dos segundos después ya lo abre bien) vuelve a intentarlo. Alternativa más de fondo: abrir el diario después de conectar la raíz de CfApi. Hasta entonces, cada arranque en este estado borra la lista negra y crea las carpetas de la raíz hasta que alguien abre la ventana.

### Ajuste 3y: un proyecto marcado se descarga entero en este equipo (2026-12-16, solicitud 0011, «hazlo»)

Diagnóstico en `consultas/solicitud_0011.md`: la carpeta se crea con archivos virtuales y elegir un proyecto solo lo quitaba de la lista de exclusión, así que sus archivos quedaban como marcadores (nube) hasta abrirlos. El motor de Nextcloud ya tiene la descarga por estado de fijación, la cola, los reintentos y la lista negra de errores: se usa tal cual.

| Hora | Qué | Comprobación |
|---|---|---|
| — | `ProjectsTab::keepChosenOnThisPc()`: para cada proyecto guardado cuya carpeta existe y no se decidió aún (clave `cmdc_kept_on_pc/<carpeta>` del diario), fija `PinState::AlwaysLocal` por el mismo camino que el menú del Explorador (`vfs().setPinState` + `schedulePathForLocalDiscovery`) y pide una pasada. Se llama al aplicar exclusiones (arranque con lista guardada, elección aplicada, lista nueva) y al terminar bien una pasada (la que crea la carpeta de un proyecto recién marcado). «Quitar la descarga de este equipo» deja la clave puesta (no se vuelve a fijar); un proyecto que entra en la lista de exclusión pierde la clave (se decide de nuevo si vuelve) | `testChosenProjectIsKeptOnThisComputer` (carpeta real con VFS de sufijo): con la lista guardada, «Obra norte» (existe) queda `AlwaysLocal` y «Planos» (no existe) espera; al terminar la pasada con «Planos» creada, queda `AlwaysLocal`; liberar «Obra norte» la deja `OnlineOnly` y así sigue tras otra pasada; con «Obra norte» fuera de la elección, su clave desaparece y la de «Planos» sigue |
| — | Lo que se le pide al motor, comprobado con él: una carpeta `AlwaysLocal` descarga sus marcadores y lo que llega después (sin marcador); con el servidor caído la pasada falla y el marcador sigue; de vuelta, descarga; `OnlineOnly` los devuelve a marcador sin tocar el CDE | `testKeptProjectDownloadsAndWaitsForTheServer` (FakeFolder con VFS de sufijo, `FakeErrorReply` 500) |
| — | Las dos barras: la descarga de un marcador (`ItemTypeVirtualFileDownload`) cuenta sus bytes para el archivo y para el proyecto; el marcador que solo se crea no pesa; el archivo llega a 100 % al terminar él y el proyecto cuando terminan todos | `testDownloadOfAPlaceholderCountsBytesForTheFileAndTheProject` (ya era así; queda comprobado) |
| 15:3x | Regresión demostrada: con `keepChosenOnThisPc` desactivado a propósito, la prueba de la pestaña falla («Compared values are not the same», 70/1); con él, pasa. Para las pruebas se compila ahora también el complemento `nextcloudsync_vfs_suffix` (`pruebas_dentro.cmd`) | `regresion_3y.txt` (scratchpad) |
| 15:33 | MainWindowTest 71/71, AccountTest 40/40, SyncJournalDBTest 17/17; clang-format en `projectstab.h/.cpp` y `testmainwindow.cpp`; clang-tidy sin avisos en `projectstab.cpp`; `git diff --check` limpio. Todo en primer plano | Correctas |
| 15:37 | Instalado con `compilar_ninja.ps1` (esta vez el diario no se recreó: el fallo de las 14:31 y 14:48 es intermitente). Al abrir la ventana (15:37:53): «The list of projects kept is recent», «Project kept on this computer, its files download: "CMEDUCATIVA CONSTRUCTORA"», pasada «Using Selective Sync» que descargó los 12 archivos; a las 15:38 la ventana dice «Archivos descargados 35 MB de 35 MB», «en este equipo 35 MB», «solo en la nube 0 KB», «Al día», «1 al día». Los 12 archivos tienen su tamaño completo y el atributo «fijado» de Windows (0x80000) | Captura `descarga1.png`; listado con atributos |

No comprobado en pantalla: las dos barras en mitad de la descarga (duró unos 15 s y la captura llegó al final; cubierto por la prueba del rastreador); marcar un proyecto nuevo en el programa (no se toca la elección del usuario; cubierto por la prueba de la pestaña: la carpeta se fija al terminar la pasada que la crea). Sin cadenas nuevas de traducción.

### Ajuste 3z: una carpeta con archivos se conserva y se funde con el CDE (2026-12-16, solicitud 0012, sugerencia A, «sí me vale A»)

Diagnóstico en `consultas/solicitud_0012.md`: el error «Por favor, elije una carpeta vacía…» es del asistente nuevo de Nextcloud 35 (`AccountWizardController`), que rechaza cualquier carpeta con entradas; el clásico ofrecía «Conservar los datos locales». El usuario llega ahí porque «Cerrar sesión» deja los archivos en el disco y vuelve a dar de alta la cuenta en la misma carpeta. El motor ya sabe fundir una carpeta con contenido: no hay código nuevo de fusión.

| Hora | Qué | Comprobación |
|---|---|---|
| — | `AccountWizardController`: la carpeta con contenido ya no es error sino estado (`localSyncFolderHasContent`, propiedad con señal); la carpeta queda válida y se puede terminar. `AccountSetupTab`: aviso en el paso de la carpeta, «Esta carpeta ya tiene archivos: se conservan y se comparan con el CDE. Lo que esté igual se da por sincronizado; lo que solo esté aquí se sube cuando marques su proyecto; un archivo cambiado en los dos sitios conserva las dos versiones», visible solo cuando la carpeta tiene contenido; el texto del paso pasa a «Los proyectos que marques se descargan en este equipo; los demás no ocupan espacio» (desde el 3y ya no era cierto el anterior) | `folderWithContentIsKeptAndSaid` (`testaccountwizardcontroller.cpp`): con una carpeta con un archivo, sin error, con contenido, válida, señal una vez; con una vacía, sin contenido, señal dos veces. `testFolderStepSaysThatTheFolderHasContent`: la pestaña real muestra el aviso, ninguna etiqueta dice «Please choose an empty…», el controlador queda sin error |
| — | `Capabilities::uploadConflictFiles()` devuelve siempre verdadero (salvo la variable de entorno `OWNCLOUD_UPLOAD_CONFLICT_FILES`): la copia de conflicto que se crea en este equipo se sube también al CDE, así los dos lados tienen las dos versiones y la persona decide en el CDE (respuesta al usuario: «incluso en la nube debe verse como versión nueva»). El CDE no anuncia la capacidad y Nextcloud dejaba la copia solo en el equipo | `testFolderWithContentIsMergedWithTheCde` (FakeFolder): archivo igual (mismo tamaño, fecha y suma) sin transferencia; solo aquí → subido; solo en el CDE → descargado; distinto en los dos sitios → se queda el del CDE, el de aquí es copia de conflicto y la copia está también en el CDE; carpeta de un proyecto no marcado → se conserva y no se sube |
| 16:0x | Regresión demostrada: con el error antiguo repuesto en el controlador fallan `folderWithContentIsKeptAndSaid` («localSyncFolderError().isEmpty() returned FALSE», 44/1) y `testFolderStepSaysThatTheFolderHasContent` («notice->isVisibleTo returned FALSE», 72/1); con `uploadConflictFiles` como en Nextcloud falla `testFolderWithContentIsMergedWithTheCde` («findConflict(remoteState…) returned FALSE»); con los arreglos, pasan. `AccountWizardControllerTest` entra en el ciclo de pruebas (`pruebas_dentro.cmd`, `qtest_wizard.cmd`) | `regresion_3z.txt` (scratchpad) |
| 16:15 | MainWindowTest 73/73, AccountWizardControllerTest 45/45, AccountTest 40/40, SyncJournalDBTest 17/17; clang-format (archivos propios enteros; de Nextcloud, solo las líneas tocadas: por un error mío se formatearon enteros `accountwizardcontroller.h/.cpp`, `capabilities.cpp` y `testaccountwizardcontroller.cpp`, y se repusieron desde HEAD con solo los añadidos); clang-tidy sin avisos en `accountwizardcontroller.cpp`, `accountsetuptab.cpp` y `capabilities.cpp`; `git diff --check` limpio. Todo en primer plano | Correctas |
| 16:13 | Instalado con `compilar_ninja.ps1` (`--quit`, salió en 1 s; copiados `cmdesktopconnector.exe`, `cmdesktopconnectorcmd.exe`, `cmdesktopconnectorsync.dll`, `client_es.qm`). El programa abre en el paso 1 del alta (sin cuenta) | Captura `alta_3z_1.png` |

No comprobado en pantalla: el paso 3 con F:\NUBE_CDE_001 (solo se llega iniciando sesión, y no se inicia la sesión del usuario ni se termina el alta por él); cubierto por la prueba de la pestaña, que instancia `AccountSetupTab` real con una carpeta que contiene «CMEDUCATIVA CONSTRUCTORA». Tampoco la fusión con el CDE real (cubierta con `FakeFolder`). Cadenas de traducción: dos nuevas en `OCC::AccountSetupTab`, la antigua («Los archivos se descargan cuando los abres…») retirada del `.ts`.

Riesgos que siguen (solicitud 0012, punto 5): una carpeta que no sea de proyectos sincronizaría lo que haya en una carpeta cuyo nombre coincida con un proyecto marcado; una carpeta que fue raíz de CfApi de otra cuenta puede conservar marcadores sin hidratar que Windows ya no lee (sugerencia B, sin desarrollar).

### Ajuste 3aa: la lista de proyectos espera a la conexión y no se queda contando sin fin (2026-12-16, solicitud 0013, sugerencia A, «hazlo»)

Diagnóstico en `consultas/solicitud_0013.md`: tras el alta, la pestaña pidió la lista (16:18:45.850) antes de que la cuenta conectara; once milisegundos después `AccountState::checkConnectivity` renovó el gestor de red de la cuenta y la respuesta murió sin `finished`. El límite de 120 s solo corta si la respuesta existe, así que el contador subió sin fin (133 s a las 16:21), sin «Reintentar» y con la carpeta esperando.

| Hora | Qué | Comprobación |
|---|---|---|
| — | `ProjectsTab::requestFromCde`: con la cuenta sin conectar no envía nada; el mensaje dice «Conectando con el CDE para pedir la lista de proyectos…» o, con un motivo de Nextcloud, «El CDE aún no responde (Servicio no disponible): la lista de proyectos se pedirá en cuanto conecte» (`connectingText`, con `AccountState::stateString`); `requestWhenConnected` (en `AccountState::stateChanged`) la pide al conectar | `testListWaitsForTheConnectionAndIsAskedAgainWhenItsAnswerIsLost`: desconectada, cero peticiones y el mensaje de conexión; «Servicio no disponible», el motivo y cero peticiones; conectada, una petición y «…esperando su respuesta…» |
| — | Respuesta perdida: `QObject::destroyed` de la respuesta antes de `finished` → `answerLost`: suelta el trabajo, la pide otra vez una vez (`projectsListRetries`) y después «No se pudo… (la conexión con el CDE se reinició)» con «Reintentar». `showListFailure` reúne los dos mensajes de fallo. `save()` desconecta también la respuesta que aborta, para que no cuente como perdida | Misma prueba: `Account::resetNetworkAccessManager()` con la petición en vuelo → segunda petición sola; otra vez → «Reintentar» sin tercera; «Reintentar» con el CDE contestando → lista cargada (tercera petición) |
| — | El mensaje dice la fase: «Actualizando la lista de proyectos para elegir: esperando la respuesta del CDE…», «Pidiendo al CDE la lista…: esperando su respuesta…», «Recibiendo la lista de proyectos del CDE: <tamaño>» (`downloadProgress`) | `testRecentKeptListIsShownWithoutAskingTheCde` con el texto nuevo. El texto de recepción no se prueba (las respuestas falsas llegan de una vez) |
| 16:3x | Regresión demostrada: sin la espera a la conexión la prueba falla («requests: 1, esperado 0»); sin la detección de la respuesta perdida falla («requests: 1, esperado 2»); con el arreglo, pasa. La respuesta colgada de las utilidades (`FakeHangingReply`) se cierra sola con error de plazo cuando la petición lleva plazo, así que la prueba usa una propia que nunca contesta (`SilentReply`) | `regresion_3aa.txt` (scratchpad) |
| 16:45 | MainWindowTest 74/74, AccountWizardControllerTest 45/45, AccountTest 40/40, SyncJournalDBTest 17/17; clang-format en `projectstab.h/.cpp`, `mainwindowmetrics.h` y `testmainwindow.cpp`; clang-tidy sin avisos en `projectstab.cpp`; `git diff --check` limpio. Todo en primer plano | Correctas |
| 16:41 | Instalado (primera versión). Al arrancar el CDE contestó 503 a `status.php` (16:41:40; desde fuera, a las 16:42, respondía 200) y la ventana dijo «Conectando con el CDE para pedir la lista de proyectos…» sin enviar nada. A las 16:42:43 la cuenta conectó, la lista se pidió 10 ms después y llegó: «List of projects received: 913 projects in 2384 ms» | Capturas `lista_3aa.png`; registro `20261216_1641_nextcloud.log.1.gz` |
| 16:47 | Instalado con el motivo en el mensaje. La lista guardada (16:42) es reciente: se mostró sin pedir nada, la carpeta salió de la espera y el panel dice «Al día» con «Marca los proyectos que quieres en este equipo…» | Captura `lista_3aa4.png` |

No comprobado en pantalla: el mensaje con el motivo («El CDE aún no responde…») y «Reintentar» tras dos respuestas perdidas; cubiertos por la prueba. Cadenas: seis nuevas en `OCC::ProjectsTab`, dos antiguas retiradas del `.ts`.
