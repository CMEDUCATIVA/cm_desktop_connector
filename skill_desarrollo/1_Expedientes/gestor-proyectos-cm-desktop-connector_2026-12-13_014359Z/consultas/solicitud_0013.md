---
version: "0002"
fecha: "2026-12-16"
---

# Solicitud 0013 · «Actualizando la lista de proyectos para elegir… (N s)» cuenta sin fin y no dice qué hace

Versión del documento: 0002 (la 0001: diagnóstico y propuesta; la 0002: «hazlo», desarrollado como ajuste 3aa)

Pedido del usuario del 16/12/2026 (captura tras dar de alta la cuenta «Francis Vin» sobre F:\NUBE_CDE_001, con «Actualizando la lista de proyectos para elegir… (40 s)», panel derecho «Esperando la lista de proyectos del CDE» y «0 de 913»): «Veo que sale "actualizando la lista de proyectos para elegir" y su tiempo, pero no aparece qué se está haciendo.»

## Diagnóstico (registro `20261216_1613_nextcloud.log.1`)

1. **La petición se perdió; no hay nada en curso.** A las 16:18:45.850 la pestaña Proyectos pidió `GET cmdc/proyectos` (X-Request-ID `f3008972…`), en cuanto apareció la cuenta nueva y antes de que la cuenta estuviera conectada. Once milisegundos después, `AccountState::checkConnectivity` (cuenta aún no conectada) llamó a `Account::resetNetworkAccessManager()` (`src/gui/accountstate.cpp:342`), que sustituye el gestor de red y borra el anterior con sus respuestas en vuelo. La respuesta de la lista murió sin emitir `finished`: el registro no tiene ni respuesta, ni error, ni «Could not load the projects». A las 16:21:00 el contador iba por 133 s.
2. **Por eso el límite de 120 s no actúa.** `ProjectsTab::showWaiting` solo corta si el trabajo aún tiene respuesta (`_loadJob->reply()`); sin ella no corta, no llama a `stopWaiting()`, y el contador sube para siempre. El plazo propio de Nextcloud (`setTransferTimeout`) vive en la respuesta, que ya no existe.
3. **Queda bloqueado:** el trabajo sigue vivo, así que `reload()` y `refreshFromCde()` salen sin hacer nada (`if (_loadJob) return;`); no aparece «Reintentar»; la carpeta sigue «Esperando la lista de proyectos del CDE» y no sincroniza. Se muestra la lista guardada (913 proyectos, de las 13:58), que tiene más de una hora y por eso se pidió de nuevo.
4. **Por qué no pasó antes:** a las 13:58 la lista se pidió con la cuenta ya conectada y llegó en 1,5 s. El fallo depende del orden: pedir la lista antes de que la cuenta termine de conectar (justo tras un alta, o al arrancar si la pestaña se adelanta a la conexión).
5. **El mensaje no dice qué pasa:** un solo texto para «pidiendo», «esperando al CDE» y «recibiendo», sin fase ni bytes.

## Sugerencias

- **A (recomendada). Pedir la lista solo con la cuenta conectada y no perder nunca la espera.**
  - Si la cuenta no está conectada, el mensaje dice «Conectando con el CDE…» y la petición sale al pasar a conectada (`AccountState::stateChanged`), no antes.
  - Si la respuesta desaparece sin terminar (el gestor de red se reinició), se trata como fallo: se repite la petición una vez y, si vuelve a pasar, se muestra «No se pudo actualizar la lista desde el CDE (conexión reiniciada); esta es la última recibida» con «Reintentar». El límite de 120 s corta también un trabajo sin respuesta.
  - El mensaje dice la fase: «Conectando con el CDE…», «Esperando la respuesta del CDE… (N s)», «Recibiendo la lista… (X KB)» (con el progreso de descarga de la respuesta).
  - Pruebas en `testmainwindow.cpp`: (1) regresión: con la petición en vuelo se reinicia el gestor de red de la cuenta → hoy el contador sigue sin fin; con el arreglo, la petición se repite y la lista llega; (2) con la cuenta desconectada no sale petición y el mensaje dice «Conectando con el CDE…»; al conectar sale una; (3) sin respuesta en 120 s, «Reintentar».
- **B. Solo lo mínimo:** que el límite de 120 s actúe también sin respuesta y salga «Reintentar». No evita la espera de 2 minutos ni explica qué pasa.

## Mientras tanto

Cerrar con «Archivo › Salir» y volver a abrir el programa vuelve a pedir la lista (la guardada tiene más de una hora). No está garantizado que no se repita: depende de si la pestaña pide la lista antes de que la cuenta conecte.

## Criterio de aceptación (si se aprueba A)

- Tras un alta, el mensaje pasa por «Conectando con el CDE…» y la lista llega sin contador infinito.
- Si la conexión se reinicia con la petición en vuelo, la lista se pide otra vez sola; si no llega, aparece «Reintentar» antes de 120 s más.
- El contador nunca pasa de 120 s.

## Desarrollado como ajuste 3aa (seguimiento 0004), 16/12/2026

- Pedido del usuario: «hazlo» (sugerencia A).
- La lista solo se pide con la cuenta conectada; mientras, «Conectando con el CDE para pedir la lista de proyectos…» o «El CDE aún no responde (<estado de Nextcloud>): la lista de proyectos se pedirá en cuanto conecte».
- Una respuesta perdida se detecta, se repite una vez y después sale «Reintentar» con «la conexión con el CDE se reinició».
- El mensaje dice la fase: esperando la respuesta, recibiendo (tamaño).
- Prueba `testListWaitsForTheConnectionAndIsAskedAgainWhenItsAnswerIsLost`; regresión demostrada. Instalado el 16/12 a las 16:47; en producción la lista se pidió 10 ms después de conectar la cuenta y llegó en 2,4 s.
