---
version: "0002"
fecha: "2026-12-13"
---

# Informe · Gestor de proyectos de CM Desktop Connector

Versión del documento: 0002

La versión 0001 analizaba el diseño (lookbook, WizTree, contrato visual). Esta versión añade el análisis para **desarrollar** el prototipo aprobado, UI-87 v26 (solicitud 0004). Código analizado: `D:\cm_desktop_connector`, rama `main`, commit `f2e0b6a`.

## 1. Solicitud, modo y criterios de terminado

- **Modo:** implementación. Compilación e instalación solo en este equipo. Sin subir a GitHub ni publicar.
- **Terminado** cuando el programa instalado:
  1. abre con doble clic en el icono una ventana única con el menú, el panel de información (Cuenta, estadísticas y control), las pestañas y la barra de estado de UI-87;
  2. tiene en la bandeja solo «Abrir CM Desktop Connector» y «Salir»;
  3. abre General, Red y proxy y Avanzado como pestañas que se cierran, con ✓ en el menú;
  4. cumple el resto de UI-87: árbol de proyectos con columnas y panel de detalle, actividad en tabla, alta de cuenta en el cuerpo, aviso de actualización y varias cuentas en el selector.
- Se entrega **por partes** (apartado 7 de la solución). Cada parte se compila, se instala y se prueba.

## 2. Recorrido actual (hechos, con referencias)

| Paso | Hoy | Referencia |
|---|---|---|
| Clic izquierdo en el icono | Abre la ventana emergente QML (`showTrayPopup`). Sin cuenta, abre el asistente. | `owncloudgui.cpp:250-280`, `tray/trayactivationpolicy.h:23` |
| Doble clic | Abre la carpeta local de la cuenta actual. | `owncloudgui.cpp:253-254` |
| Clic derecho | Menú con 7 acciones: Abrir, Gestionar proyectos, Pausar, Reanudar, Ajustes, Ayuda, Salir. | `Systray::setupContextMenu`, `systray.cpp:558-602` |
| «Ventana principal» | `ActivitiesWindow.qml`: acciones grandes, pausar y sincronizar. | `activity/qml/ActivitiesWindow.qml`, `systray.cpp:295` |
| Proyectos | Página «Proyectos» del `SettingsDialog`: árbol, lista y guardado con `cmdc/proyectos`, fijado con `setPinState`. | `projectssettings.cpp` (771 líneas), `settingsdialog.cpp:187` |
| General / Avanzado | Páginas del `SettingsDialog`. Se construyen solo con un padre. | `generalsettings.h:30`, `advancedsettings.h:25` |
| Red | `NetworkSettings(account, parent)`, una por cuenta. | `networksettings.h:30`, `accountsettings.cpp:1388` |
| Alta de cuenta | Ventana QML aparte (`AccountWizardWindow`) con su controlador. | `wizard/accountwizardcontroller.h:46`, `owncloudsetupwizard.cpp:66` |
| Fin del asistente | Abre Ajustes › Proyectos. | `application.cpp` (`slotownCloudWizardDone`) |
| Actualizador | Desactivado (`BUILD_UPDATER OFF`). | `NEXTCLOUD.cmake:111` |

## 3. Fuentes de verdad

- **Proyectos y elección:** el CDE (`GET/POST <cuenta>/cmdc/proyectos`). El cliente no guarda la elección.
- **Estado de sincronización:** `FolderMan::trayOverallStatus` y `Folder::syncResult()`. Progreso: `ProgressDispatcher::progressInfo` con `ProgressInfo::totalProgress()` (`estimatedBandwidth`, `estimatedEta`).
- **Pausa:** `Folder::setSyncPaused`. Sincronizar ahora: `FolderMan::forceSyncForFolder`, que ya usan `Systray::pauseAllFolders/resumeAllFolders/syncNow` (`systray.cpp:1051-1121`).
- **Límites de velocidad («Modo ligero»):** `ConfigFile::setUseDownloadLimit/setDownloadLimit` y los de subida (`configfile.h:153-162`). Es configuración global del equipo.
- **Disco:** `QStorageInfo` de la unidad de la carpeta de sincronización.
- **Cuentas:** `AccountManager::accounts()` y sus señales `accountAdded` y `accountRemoved`.
- **Actividad:** `UserModel::currentUser()->getActivityModel()` (`ActivityListModel`, con sus roles en `activitylistmodel.h:45-77`).

## 4. Consumidores e impacto

- **`Systray::setupContextMenu`** también se ejecuta al añadir o quitar una cuenta. Al reducirlo a dos acciones se pierden Pausar, Reanudar, Ajustes y Ayuda en la bandeja; pasan al menú de la ventana (decisión de UI-87).
- **`ownCloudGui::slotTrayClicked`**: los demás usos de `showTrayPopup` (notificaciones, `slotOpenMainDialog`) no cambian en la primera entrega.
- **`SettingsDialog`** sigue existiendo (página de la cuenta, información). La ventana principal reutiliza sus páginas; no se borra.
- **`ProjectsSettings`** no tiene señales: para alimentar las estadísticas hace falta emitir un resumen (cambio aditivo).

## 5. Pruebas

- La compilación de Craft tiene `BUILD_TESTING=OFF` (`craftmaster.ini:39`: `nextcloud-client.buildTests = False`). Las pruebas del repositorio usan `nextcloud_add_test` (`test/nextcloud_add_test.cmake:47-97`) y QtTest. Para ejecutarlas hay que activar `BUILD_TESTING` en una compilación aparte.
- Lo que se puede probar de forma aislada: la gestión de pestañas (abrir, cerrar, alternar, pasar a la de la izquierda), el menú de la bandeja (dos acciones) y la barra segmentada (proporciones).

## 6. Archivos que se prevé tocar

Nuevos, en `src/gui/mainwindow/`: la ventana, el panel de información, las pestañas, la barra segmentada y la tabla de actividad. Modificados: `owncloudgui.cpp/.h`, `systray.cpp`, `application.cpp`, `projectssettings.cpp/.h` (señal de resumen), `src/gui/CMakeLists.txt`, `translations/client_es.ts` y `test/` (prueba nueva).

## 7. Contrato visual

El de UI-87 v26 (seguimiento 0003):
- Fuente del sistema (Segoe UI 9 pt) en toda la ventana.
- Barras de 4 px: azul CM `#1f4e79`, otros `#79a8d6`, libre `#ececec`; estados verde `#2da44e`, azul `#3e8ef7` y rojo `#cf222e`, siempre con texto.
- Leyendas con muestras cuadradas de 8 px.
- Botones de control cuadrados de 34 px; el de pausa, de 44 px, relleno del color del estado.
- Interruptores con «Activado» o «Desactivado».
- En Qt se usan los controles nativos (`QMenuBar`, `QTabBar`, `QTreeView`, `QStatusBar`) y Octicons como recursos SVG.
