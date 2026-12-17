---
version: "0002"
fecha: "2026-12-16"
---

# Solicitud 0010 · «Actualizando la lista desde el CDE…» sin haber elegido nada; la cuenta quitada sigue viva

Versión del documento: 0002 (la 0001 recogía el diagnóstico)

Pedido del usuario del 16/12/2026: «¿Por qué abajo, en el pie de página, aparece “Actualizando la lista desde el CDE” si ni siquiera seleccioné cuál sincronizar? Ya no sincroniza carpetas sin autorizar con la casilla, pero analiza demasiado y no debería pasar eso. Investiga y dime qué sugieres; aún no desarrolles.»

## Diagnóstico

1. **El mensaje es la lista de proyectos, no una sincronización.** `ProjectsTab::reload()` pide `cmdc/proyectos` al CDE la primera vez que se muestra la pestaña, al añadir una cuenta y al cambiar de cuenta; mientras llega muestra la última lista guardada (`cmdc_proyectos_<id>.json`) y el pie dice «Actualizando la lista desde el CDE… (N s)» (o «Cargando los proyectos…» si no hay lista guardada). Como el gestor reutiliza el id «0» para cada cuenta nueva, tras un alta siempre hay lista guardada y el mensaje es «Actualizando». La lista hace falta antes de nada: con ella se excluyen todos los proyectos y se libera la carpeta (ajustes 3t/3u). En el registro, las peticiones hechas al arrancar el programa se responden en 2 s (12:30:57, 13:01:15, 13:21:58); de las hechas justo tras un alta (12:31:52, 13:02:45, 13:25:48) el registro no muestra ni respuesta ni error (el programa no anota el éxito de esa petición).
2. **La cuenta quitada sigue viva y es lo que «analiza» y pide credenciales.** «Cerrar sesión» llama a `AccountManager::deleteAccount`, pero el modelo de usuarios de la bandeja de Nextcloud (`UserModel`, `User::_account`) conserva un puntero compartido a ese `AccountState` y solo lo suelta por su propio camino (`UserModel::removeAccount`, el de la interfaz QML que el fork ya no usa). Así que el `AccountState` quitado sigue con sus temporizadores de 32 s: a las 12:32:28 y a las 13:25:46 (40 s después de quitar la cuenta, en mitad del alta nueva) comprobó la conexión, encontró sus credenciales olvidadas («CredentialsNotReady»), pidió iniciar sesión (`login/v2`, 404 en este servidor), pasó a «Solicitando credenciales» → «Cerrar sesión» y, al no haber cuentas, el programa abrió el asistente («No configured folders yet, starting setup wizard»). También sigue haciendo PROPFIND, capacidades y notificaciones cada 32 s.
3. Lo demás que «analiza» tras un alta: la primera sincronización con todo excluido («Buscando cambios…», un segundo) y el recuento local de las carpetas de proyectos (`scanLocalUsage`), barato con la carpeta vacía.

Segundo pedido: «Haz todo» (A, B, C y D): se desarrolla (ajuste 3v del seguimiento 0004).

## Criterio de aceptación

- Una cuenta quitada con «Cerrar sesión» deja de existir: no comprueba la conexión ni pide credenciales ni abre el asistente.
- Con una lista de proyectos guardada de menos de una hora para la misma persona y servidor, la pestaña la muestra, excluye lo no elegido y libera la carpeta sin pedir nada al CDE; con una más vieja o sin lista, pide al CDE; «Reintentar» pide siempre.
- El mensaje de espera va encima de la lista, dice que es la lista de proyectos para elegir y no cuenta segundos hasta los 5 s.
- El registro anota cuándo llega la lista y cuánto tardó, y cuándo se usa la guardada.

## Sugerencias (lo que se hizo)

- **A. Soltar la cuenta al quitarla** (causa real de «Solicitando credenciales» y del asistente que se abre solo): que `deleteAccount` haga que `UserModel` retire su `User`, o que `AccountState` pare sus temporizadores al quitarla; y que el aviso de credenciales en el cuerpo ignore cuentas que ya no están en el gestor (hoy `showSignIn` las rechaza, pero entonces Nextcloud abre su ventana de reautenticación).
- **B. Que la lista no se pida si la guardada es reciente**: usar la lista guardada para excluir y liberar la carpeta al momento, y pedir al CDE solo cuando no hay lista, cuando tiene más de un tiempo (p. ej. una hora) o cuando el usuario pulsa actualizar (F5). Así tras un alta el pie no cuenta segundos.
- **C. Texto y sitio del mensaje**: decir qué es («Pidiendo al CDE la lista de proyectos para elegir…») en la cabecera de la lista y no en el pie, y mostrar el contador solo a partir de unos segundos.
- **D. Anotar en el registro** cuándo llega la lista y cuánto tardó, para saber por qué las peticiones tras un alta no aparecen respondidas.
