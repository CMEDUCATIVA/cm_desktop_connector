---
version: "0002"
fecha: "2026-12-15"
proyecto: "CM Desktop Connector"
estado: "borrador pendiente de contraste RAG"
---

# En CM Desktop Connector, las credenciales de una cuenta se piden en el cuerpo de la ventana principal, nunca en un cuadro aparte

Versión del documento: 0002 (la 0001 decía que «Cerrar sesión» conservaba la cuenta; el usuario decidió después que la quite)

## Por qué

El usuario quiere una sola ventana (UI-87): el alta, el cierre de sesión y el inicio de sesión ocurren en el cuerpo. Nextcloud, en cambio, pide las credenciales con un `QInputDialog` (`HttpCredentialsGui`) o con una ventana de navegador (`WebFlowCredentials`), y además convierte toda cuenta creada con contraseña en credenciales «webflow» al cargarla, por lo que la petición llega siempre por `WebFlowCredentials`.

## Cómo se aplica

- Las dos clases de credenciales preguntan primero a `CredentialsPrompt::current()` (`src/gui/creds/credentialsprompt.h`); `ownCloudGui` lo implementa, crea la ventana si hace falta y la `SignInPage` responde con `setPasswordFromUser`, `setCredentialsFromUser` o `giveUpAsking`.
- La página decide el formulario como el alta, con `DetermineAuthTypeJob`: el CDE de CMEDUCATIVA (Nextcloud 28) no tiene `login/v2` (404) y toma usuario y contraseña; la contraseña se entrega a las credenciales webflow con el usuario de la cuenta. El navegador solo se abre al pulsar «Abrir el navegador».
- Una vez mostrada, la página se queda hasta que la cuenta está conectada: `signIn()` pasa por «desconectado», y si el cuerpo volviera a las pestañas, «Proyectos» pediría la lista, el 401 activaría la comprobación de borrado remoto de Nextcloud y cerraría la sesión otra vez.
- Tras entregar la contraseña con la sesión cerrada se llama a `signIn()`: `checkConnectivity()` no hace nada mientras la cuenta está en «sesión cerrada».
- «Cerrar sesión» del panel de cuenta pregunta y quita la cuenta de este equipo (`AccountManager::deleteAccount` + `save`, como «Quitar cuenta» de Nextcloud): credenciales, selección de proyectos y configuración de la carpeta; los archivos descargados se quedan. Sin cuentas, la aplicación abre el alta en el cuerpo. No hay botón «Iniciar sesión»: volver a entrar es cosa de la página del cuerpo, cuando el CDE pide las credenciales.

## Qué pasa si no

Aparecen cuadros y ventanas de navegador ajenos a la ventana; con un CDE sin `login/v2` el inicio por navegador se queda en «Conectando…» sin error (Flow2Auth calla ante un 404); y la cuenta puede quedar cerrada otra vez en mitad del inicio de sesión por un 401 de una petición cualquiera. Si «Cerrar sesión» conservara la cuenta, el selector seguiría mostrando el perfil con la sesión cerrada, lo que el usuario tomó por una sesión iniciada.

## Contrato visual

Misma columna de 520 px, encabezado con el icono `person` de 40 px, título a 1,3× en negrita y descripción en gris (`MainWindowUtils::pageHeading`), campos de usuario (solo lectura) y contraseña, botón «Iniciar sesión» / «Abrir el navegador» a la derecha, estado y barra de actividad como en el alta, errores en `colorError`. Panel derecho en gris «Sesión cerrada» con botones desactivados; barra de estado «Sesión cerrada en <host>». El cuadro de «Cerrar sesión» lleva botones propios («Cerrar sesión» y «Cancelar»): el programa no carga las traducciones de Qt y los botones estándar saldrían en inglés. Fuente: `mainwindowmetrics.h` y `accountsetuptab.cpp`.

## Relacionado

- `Auditoria/seguimiento_0004.md`, ajustes 3m a 3q; `consultas/solucion_0003.md`, apartado 6.
- Alta de cuenta en el cuerpo (ajuste 3l).
