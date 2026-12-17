---
version: "0001"
fecha: "2026-12-15"
proyecto: "CM Desktop Connector"
estado: "borrador pendiente de contraste RAG"
---

# En Qt 6, una ventana que rechaza cerrarse impide salir del programa: la ventana principal de CM Desktop Connector acepta el cierre y se esconde en la bandeja por `quitOnLastWindowClosed`

Versión del documento: 0001

## Por qué

En Qt 5, `QCoreApplication::quit()` salía del bucle de eventos sin más. En Qt 6, `quit()` cierra antes todas las ventanas de primer nivel y se cancela si alguna rechaza el cierre (ignora el `QCloseEvent`); el evento de cierre llega aunque la ventana esté oculta. Una ventana que se esconde con `event->ignore()` + `hide()` para «ir a la bandeja» deja sin efecto «Salir» del menú y de la bandeja en cuanto se ha creado una vez. Así se perdió «Salir» en CM Desktop Connector (solicitud 0007, ajuste 3r).

## Cómo se aplica

- `MainWindow` no sobrecarga `closeEvent`. Aceptar el cierre solo esconde la ventana: `Application` pone `QGuiApplication::setQuitOnLastWindowClosed(false)` y `ownCloudGui` deja `WA_DeleteOnClose` desactivado, así que `QWidget::close` la oculta y el programa sigue en la bandeja.
- Los dos «Salir» (`MainWindow::quitRequested` y `Systray::shutdown`) siguen conectados a `QCoreApplication::quit`, como en Nextcloud; `Application::slotCleanup` (en `aboutToQuit`) guarda las cuentas, descarga las carpetas y borra la ventana.
- Prueba: `testClosingHidesTheWindowAndExitQuits` en `test/testmainwindow.cpp` comprueba que `close()` devuelve true y oculta, y que «Archivo › Salir» hace terminar `QCoreApplication::exec()` con 0 (un temporizador de 3 s devuelve 1 si no sale). Con el `closeEvent` antiguo, `close()` devuelve false.

## Qué pasa si no

«Salir» esconde la ventana (parece minimizar) y el proceso sigue vivo; el «Salir» de la bandeja tampoco funciona. Si otra ventana del programa necesita rechazar el cierre (por ejemplo, para preguntar), debe aceptarlo cuando el programa está saliendo, o «Salir» volverá a fallar.

## Relacionado

- `Auditoria/seguimiento_0004.md`, ajuste 3r; `admin/cmdc/ARQUITECTURA_VENTANA_PRINCIPAL.md`, apartado inicial.
- Fuente del cambio de Qt: informe KDE 480652 (bugs.kde.org), que cita la nota de Qt 6.
