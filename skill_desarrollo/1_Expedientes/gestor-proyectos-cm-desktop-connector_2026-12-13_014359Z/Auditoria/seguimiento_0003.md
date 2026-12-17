---
version: "0003"
fecha: "2026-12-13"
---

# Seguimiento · UI-87, versión 3

Versión del documento: 0003. Pedido: `consultas/solicitud_0003.md`.

| Hora (UTC) | Paso | Resultado |
|---|---|---|
| 05:35 | `npm view @primer/octicons`: 19.43.0, MIT. `npm pack` en una carpeta aislada | 786 iconos; están todos los necesarios |
| 05:40 | `UI-87.plantilla.html` + sprite generado (`sprite87.py`, solo los iconos usados) → `UI-87.html` (76 697 caracteres) | `node --check` sin errores |
| 05:45 | Prueba en Chromium (Playwright): sin emojis en la página, vista Proyectos, «Ver actividad», detalle de archivo, orden por columnas, simular subida, error, reintento desde el clic derecho, filtros, búsqueda vacía, menú «Pausar», disco lleno y estados sin lista | Cero errores de JavaScript. Fallos que encontró la prueba y quedaron corregidos: «Pausar la sincronización» del menú no hacía nada, el progreso salía con decimales, la columna Nombre era estrecha, los botones del panel se salían y el icono de la barra de estado quedaba separado de su texto |
| 05:50 | `interfaz` antes de escribir | Versión 546, 55 cajas. UI-87 en (3119, 6700), movida respecto a la escritura anterior; se conserva su posición |
| 05:51 | `llenar-ui … UI-87 spec_UI-87.json --autorizado --ancho 1420 --alto 1120` | 200. **Versión 547, revisión 22301** |
| 05:52 | Comprobación (`interfaz` y `leer --xml-a`) | UI-87 en (3119, 6700), 1420×1120; spec guardada igual a la enviada; siguen 55 cajas |

No se tocó el código del programa.

## Versión 4 (2026-12-13): menos texto

Pedido: «muchas leyendas; sé puntual e intuitivo». Copia en `ejecuciones/interfaz_2026-12-13_060500Z/` (script `recorte87.py` en el scratchpad).

- Se quitaron: el párrafo de cabecera, las fichas explicativas del lateral, la nota final, la leyenda del disco, los textos de ayuda de «Disponibilidad», los títulos emergentes largos de las columnas y «Sin cambios pendientes».
- Se acortaron: el aviso («Nueva versión 35.0.50-cm.8» con «Actualizar» y «Más tarde»), las búsquedas, los paneles vacíos, las superposiciones y los mensajes de error y conflicto. Lo que explicaba la bandeja pasa a su descripción emergente.
- Chromium: cero errores. `llenar-ui --ancho 1310 --alto 880` → 200, **versión 548, revisión 22304**. UI-87 sigue en (3119, 6700); la spec guardada es igual a la enviada; siguen 55 cajas.

## Versión 5 (2026-12-13): control tipo reproductor

Pedido: quitar la redundancia del bloque «CM Desktop Connector» y poner un control como el de un reproductor. Copia en `ejecuciones/interfaz_2026-12-13_063000Z/`.

- Botón redondo Reproducir/Pausa con anillo de progreso y color de estado (`Folder::setSyncPaused`); Sincronizar ahora (`forceSyncForFolder`); Pausar durante… (30 min, 2 h, 8 h, hasta mañana: nuevo, un temporizador); Modo ligero (límites de subida y bajada que ya existen). Debajo: velocidades, tiempo restante y barra con «n de m» archivos (`estimatedBandwidth`, `estimatedEta`).
- Salen de la columna el logo, el nombre y la versión (la versión pasa a Ayuda › Acerca de). La barra de la columna central se traslada al reproductor.
- Atajos: Ctrl+P pausa o reanuda; F5 sincroniza.
- Chromium: cero errores. La prueba encontró y quedaron corregidos: velocidad de bajada en 0 y «Pausar durante» sin efecto.

## Versión 6 (2026-12-13): tres columnas (Cuenta · Estadísticas · Control)

Copia en `ejecuciones/interfaz_2026-12-13_065500Z/`.

- Cuenta: selector (nombre), servidor debajo, «Ir a la carpeta» y «Abrir el CDE».
- Estadísticas (formas según la skill dataviz): cifra principal «158,0 GB libres» + barra segmentada del disco C: (CM Desktop Connector · Otros · Libre) con leyenda; dos medidores con figura: proyectos en mi carpeta (7 / 913) y descargado en el equipo (MB / MB). Sin gráficos circulares. Un solo tono azul; rojo solo para «Poco espacio», con icono y texto.
- Control, centrado: estado (único en la ventana), botones cuadrados (Pausa/Reanudar relleno con el color del estado; Sincronizar, Pausar durante…, Modo ligero), barra de progreso solo al transferir y una línea que cambia: «Última sinc.», velocidades y tiempo restante, «Se reanuda a las…», «n archivos con error · Ver».
- Barra de estado: solo el contexto del cuerpo («8 proyectos visibles · 1 seleccionado»).
- Chromium: cero errores. `llenar-ui --ancho 1310 --alto 900` (resultado arriba en la ejecución).

## Versión 7 (2026-12-13): disco claro y sin leyendas

Copia en `ejecuciones/interfaz_2026-12-13_072000Z/`.

- Una sola barra (usado frente a total, azul de Windows; roja con menos del 10 % libre), «158 GB libres de 477 GB» y una frase: «CM Desktop Connector ocupa 163 MB · 7 de 913 proyectos». Cifras redondeadas; el valor exacto, al pasar el ratón.
- Fuera: barra en tres partes, leyenda, los dos medidores y la cifra grande.
- Poco espacio: «Queda poco espacio» con «Liberar espacio» (abre los proyectos descargados).
- «No cabe»: al elegir «Siempre en este equipo» (Detalles o clic derecho) se compara lo que falta descargar con el espacio libre; si no cabe, no se aplica y se avisa en el panel.
- Chromium: cero errores; probado normal, lleno, «No cabe» (310 MB con 250 MB libres), un proyecto que sí cabe y «Liberar espacio».

## Versión 8 (2026-12-13): tres medidores

Copia en `ejecuciones/interfaz_2026-12-13_074000Z/`. Lista de medidores alineados (nombre · barra · cifra):

- Disco C: barra con la parte de CM Desktop Connector (azul oscuro, mínimo 4 px para que se vea), otros programas (azul claro; rojo con poco espacio) y libre; «158 GB libres de 477 GB».
- CM Desktop Connector (mismo azul oscuro, que une ambas barras sin leyenda): descargado en el equipo frente al tamaño de mis proyectos en el CDE; «163 MB de 738 MB en el equipo».
- Mis proyectos: barra por estado (al día, sincronizando, con error, en pausa) con iconos y cuentas; «7 de 913 · ✓ 7».
- Chromium: cero errores en normal, sincronizando con error, pausa, disco lleno y carga.

## Versión 9 (2026-12-13): estadísticas en tres secciones

Copia en `ejecuciones/interfaz_2026-12-13_075500Z/`. Cada sección: título, barra, lectura principal y una línea de cómo leerla.

- Disco C: · barra (CM, otros, libre) · «158 GB libres de 477 GB» · «■ CM 163 MB ■ otros» (con poco espacio: «Queda poco espacio · Liberar»).
- En este equipo · barra · «163 MB de 738 MB» · «22 % de tus proyectos descargado».
- Mis proyectos · barra por estado · «7 de 913» · «■ 3 al día ■ 2 sinc. ■ 2 error».
- Columnas: 205 px · resto · 268 px. Chromium: cero errores.

## Versión 10 (2026-12-13): secciones en filas

Copia en `ejecuciones/interfaz_2026-12-13_081000Z/`. Las tres secciones se apilan en filas dentro de la columna central; cada una: título a la izquierda y lectura a la derecha, la barra debajo y una línea de cómo leerla. Columnas: 230 px · resto · 290 px. Chromium: cero errores. Caja 1310×940.

## Versión 11 (2026-12-13): tipografía igualada

Copia en `ejecuciones/interfaz_2026-12-13_083000Z/`. Medición en Chromium: todo era Segoe UI 12 px salvo el estado (13 px); la columna central parecía más grande por sus títulos en negrita 600. Ahora: títulos de sección como «Cuenta» (12 px, normal, gris), cifras en negrita, explicaciones a 12 px, estado a 12 px. «En este equipo» pasa a «Archivos descargados», con barra de dos partes y «■ en este equipo 163 MB ■ solo en la nube 575 MB». Leyendas completas: «CM Desktop Connector / otros programas / libre» y «al día / sincronizando / con error». Chromium: cero errores.

## Versión 12 (2026-12-13): panel del proyecto mínimo

Copia en `ejecuciones/interfaz_2026-12-13_085000Z/`. Al seleccionar un proyecto, el panel derecho muestra solo el nombre de la carpeta y cuatro opciones: Abrir carpeta, Ver en el CDE, Actividad (n) y Liberar espacio. Fuera: línea de estado, «Detalles» y «Disponibilidad» («Mantener siempre en este equipo» sigue en el clic derecho; si no cabe, lo avisa al elegirlo). Fuera los botones de expandir y contraer de la línea del buscador (siguen en el menú Ver). Chromium: cero errores.

## Versión 13 (2026-12-13): Actividad con las columnas de Proyectos

Copia en `ejecuciones/interfaz_2026-12-13_091500Z/`.

- «Liberar espacio» pasa a «Quitar descarga del PC» (color normal; al pasar el ratón: «Los archivos siguen en el CDE y se descargan de nuevo al abrirlos»), en el panel y en el clic derecho. No se usa rojo ni «Eliminar» porque no se pierden datos.
- Actividad: el chip del proyecto pasa a un desplegable «Proyecto: …» en la barra (con «Todos los proyectos»).
- Columnas: Nombre · Proyecto · Sincronizado · Tamaño · Modificado. Fuera Acción, Usuario y Estado: la acción va como flecha sobre el icono del archivo, el estado en el color de la barra (verde completado, azul en curso con %, ámbar en cola o conflicto, rojo error; «Eliminado» en gris), y usuario, acción y «Reintentar» en el panel derecho y el clic derecho.
- Chromium: cero errores. Corregido el texto «Error» invisible sobre la barra roja.

## Versión 14 (2026-12-13): panel del archivo mínimo, con el motivo exacto

Copia en `ejecuciones/interfaz_2026-12-13_093500Z/`. Al seleccionar un archivo en Actividad, el panel muestra solo su icono y nombre y cuatro opciones: Abrir, Mostrar en la carpeta, Ver en el CDE y Versiones. Fuera: línea de estado, «Detalles» e «Ir al proyecto». Solo si hay problema aparece el motivo exacto: error («No se pudo subir: el archivo está abierto en AutoCAD…» + Reintentar) o conflicto (quién cambió qué, tu versión frente a la del CDE con fecha y tamaño, y «Resolver conflicto…», que abre el diálogo de conflicto que ya tiene el cliente: `conflictdialog.ui`). Chromium: cero errores.

## Versión 15 (2026-12-13): aviso debajo de los botones

Pedido: «el conflicto debe estar abajo de todos». Copia en `ejecuciones/interfaz_2026-12-13_095000Z/`.

- Panel del archivo: primero el nombre, luego Abrir, Mostrar en la carpeta, Ver en el CDE y Versiones, y al final el aviso. En conflicto, el motivo, las dos versiones y «Resolver conflicto…».
- Por coherencia, el aviso de error («No se pudo subir» y Reintentar) también pasa abajo.
- Chromium: cero errores. `llenar-ui --ancho 1310 --alto 940` → 200, **versión 559, revisión 22339**. UI-87 sigue en (3119, 6700); la spec guardada es igual a la enviada; siguen 55 cajas.

## Versión 16 (2026-12-13): barras del medio más delgadas

Pedido: «haz más delgadas las barras del medio». Copia en `ejecuciones/interfaz_2026-12-13_101500Z/` (prueba `prueba87v16.py` en el scratchpad).

- Barras de Disco C:, Archivos descargados y Mis proyectos: de 12 px a 4 px, con los extremos redondeados y el espacio libre en un gris más claro.
- Leyenda a 11 px, con puntos redondos en lugar de cuadrados; algo más de aire entre las filas.
- Chromium: cero errores. `llenar-ui --ancho 1310 --alto 940` → 200, **versión 560, revisión 22342**. La spec guardada es igual a la enviada; siguen 55 cajas.

## Versión 17 (2026-12-13): muestras de la leyenda cuadradas

Pedido: «pusiste en círculo las leyendas de los colores de las barras; ponlo cuadrado». Copia en `ejecuciones/interfaz_2026-12-13_103000Z/`.

- Las muestras de color de las tres leyendas vuelven a ser cuadradas (8 px, esquina de 1 px). Las barras siguen en 4 px.
- Chromium: cero errores. Spec guardada igual a la enviada; siguen 55 cajas (versión del diagrama en la respuesta de `llenar-ui`).

## Versión 18 (2026-12-13): menús sin iconos

Pedido: «arriba en los menús pusiste iconos; quítalos a todos». Copia en `ejecuciones/interfaz_2026-12-13_104500Z/` (prueba `prueba87v18.py` en el scratchpad).

- Archivo, Sincronización, Ver, Opciones y Ayuda: sin iconos. Se mantienen los atajos de teclado y, en Opciones, la marca ✓ de las opciones activadas (indica el estado, como en los menús de Windows).
- Chromium: cero errores; 0 iconos en los menús salvo las 2 marcas de Opciones. `llenar-ui` → 200, **versión 562, revisión 22348**. Spec guardada igual a la enviada; siguen 55 cajas.

## Versión 19 (2026-12-13): Ajustes dentro de la ventana

Pedido: «al dar clic en General deben aparecer las opciones en el cuerpo, quizá con una sub‑pestaña donde está Proyectos». Copia en `ejecuciones/interfaz_2026-12-13_110000Z/` (script `aj87.py`, prueba `prueba87v19.py` en el scratchpad).

- Opciones › General / Red y proxy / Avanzado abre la pestaña `Ajustes ×` junto a Proyectos y Actividad; la × la cierra y vuelve a Proyectos. La fila del buscador muestra las sub‑pestañas General · Red y proxy · Avanzado.
- Usa todo el ancho: sin panel derecho ni botones de abajo; la barra de estado dice «Los cambios se guardan al momento».
- Opciones tomadas del programa real (`generalsettings.ui`, `networksettings.ui`, `advancedsettings.ui`, `infosettings.ui`). General: inicio con Windows, panel del Explorador, avisos del CDE, aviso de cuota al 80 %, icono monocromo, versión y canal. Red y proxy: proxy (sin, del sistema, manual con servidor, puerto y autenticación) y límites de bajada y subida. Avanzado: carpetas nuevas de más de N MB, almacenamientos externos, papelera, intervalo de consulta, archivos ignorados y archivo de diagnóstico. Fuera: File Provider (solo macOS) y avisos de chat y llamadas (Talk).
- Menú Opciones: sin «…» y sin las dos marcas ✓, que pasan a General.
- Interruptor con texto «Activado/Desactivado» (no solo color). Se corrigió un choque de la clase `.tg` con el botón de desplegar del árbol (se llamó `.itr`).
- Chromium: cero errores en las pruebas de v14 y v19. `llenar-ui` → 200, **versión 563, revisión 22351**. Spec guardada igual a la enviada; siguen 55 cajas.

## Versión 20 (2026-12-13): una pestaña por cada ajuste

Pedido: «al dar clic en General se abre como pestaña abajo con su botón cerrar y sus opciones, pero individual; lo mismo para Red y Avanzado». Copia en `ejecuciones/interfaz_2026-12-13_112000Z/` (script `aj87b.py`, prueba `prueba87v20.py` en el scratchpad).

- Se quita la pestaña «Ajustes» con sub‑pestañas. Opciones › General, Red y proxy y Avanzado abren cada una su pestaña (engranaje, globo, herramientas) con su ×; se añaden al final en el orden en que se abren.
- Si ya está abierta, el menú la activa sin duplicarla. Al cerrar la pestaña activa se pasa a la de su izquierda; al cerrar otra, la activa no cambia. Proyectos y Actividad no se cierran.
- En estas pestañas se oculta la fila del buscador; el contenido ocupa esa altura y la ventana mantiene el mismo alto que en Proyectos. Lo cambiado se conserva al cerrar y reabrir.
- Chromium: cero errores en las pruebas de v14 y v20. `llenar-ui` → 200, **versión 564, revisión 22354**. Spec guardada igual a la enviada; siguen 55 cajas.

## Versión 21 (2026-12-13): General tal cual el programa

Pedido (con captura de la página General actual): «el General tiene estas opciones … tal cual están ahora». Copia en `ejecuciones/interfaz_2026-12-13_113500Z/`.

- Pestaña General con las seis opciones del programa, con sus textos y en su orden, en dos grupos sin título como en la captura: «Ejecutar al iniciar el sistema», «Usar iconos monocromáticos» | «Mostrar Notificaciones del Servidor», «Mostrar las notificaciones de Chat», «Mostrar notificaciones de llamadas», «Mostrar Notificaciones sobre Advertencias de Cuota». Todas activadas, como en la captura.
- «Mostrar las carpetas en el panel del Explorador» vuelve a Avanzado (sección «Explorador de Windows»). Se quita el bloque Actualizaciones de General.
- Chromium: cero errores en las pruebas de v14 y v20. `llenar-ui` → 200, **versión 565, revisión 22357**. Spec guardada igual a la enviada; siguen 55 cajas.

## Versión 22 (2026-12-13): Avanzado tal cual el programa

Pedido (con captura de la página Avanzado actual): «de avanzado es este». Copia en `ejecuciones/interfaz_2026-12-13_115000Z/`.

- Pestaña Avanzado con las opciones del programa, sus textos, su orden y sus tres grupos: (1) confirmación para carpetas nuevas mayores a 500 MB, notificar si las carpetas superan el límite, deshabilitar automáticamente la sincronización (apagada y deshabilitada mientras «Notificar» está apagado), intervalo de consulta de 30 segundos con el enlace «Client Push»; (2) almacenamiento externo, papelera (desactivada) y panel de navegación del Explorador; (3) «Avanzado» con «Editar archivos ignorados» y «Crear archivo de depuración».
- El interruptor admite estado deshabilitado (gris).
- Chromium: cero errores en las pruebas de v14 y v20 y en la de Avanzado. `llenar-ui` → 200, **versión 566, revisión 22360**. Spec guardada igual a la enviada; siguen 55 cajas.

## Versión 23 (2026-12-13): marcas ✓ en los menús, de un clic

Pedido: «en los menús, cuando está seleccionado debe aparecer un check y si no, desaparecer; con seleccionar una vez debe aparecer o desaparecer». Copia en `ejecuciones/interfaz_2026-12-13_120500Z/` (prueba `prueba87v23.py` en el scratchpad).

- Opciones: General, Red y proxy y Avanzado llevan ✓ cuando su pestaña está abierta. Un clic la abre (aparece la ✓); otro clic la cierra (desaparece), con la misma regla que la ×.
- Ver: ✓ en la pestaña activa (Proyectos o Actividad) y en el filtro elegido; un clic cambia la marca.
- Sincronización: «Pausar la sincronización» (Ctrl+P) lleva ✓ mientras está en pausa; un clic pausa y otro reanuda. Antes el texto cambiaba a «Reanudar…».
- Chromium: cero errores en `prueba87v23.py` y `prueba87v14.py`. `prueba87v20.py` se detiene en el paso que esperaba que volver a pulsar General solo activara la pestaña: ahora la cierra, que es lo pedido. `llenar-ui` → 200, **versión 567, revisión 22363**. Spec guardada igual a la enviada; siguen 55 cajas.

## Versión 24 (2026-12-13): alta de cuenta dentro del panel

Pedido: «al configurar una cuenta nueva debe aparecer en el cuerpo; si es nueva, todo bloqueado; si es otra cuenta, igual, como un administrador nuevo; un solo panel». Copia en `ejecuciones/interfaz_2026-12-13_122000Z/` (script `alta87.py`, prueba `prueba87v24.py` en el scratchpad). Pasos tomados del asistente real (`src/gui/wizard/qml`): Servidor, Iniciar sesión en el navegador, Carpeta y opciones.

- **Primera vez** (simulación «Sin cuenta (primera vez)»): selector «Sin cuenta» deshabilitado; Ir a la carpeta, Abrir el CDE y los botones de Control deshabilitados; estado «Sin cuenta». Disco C: sigue con su dato (es del equipo; CM Desktop Connector 0 MB); Archivos descargados y Mis proyectos en gris con «—». Una sola pestaña «Nueva cuenta» sin ×; los pasos ①─②─③ en la fila del buscador; menús en gris salvo Agregar cuenta, Salir y Ayuda.
- **Pasos:** (1) dirección del CDE ya rellenada y «Opciones avanzadas (proxy, certificado)»; (2) «Abrir el navegador», espera con barra y «Copiar el enlace», y al confirmarse pasa solo al paso 3; (3) carpeta con «Elegir…», Iniciar con Windows, panel del Explorador, carpetas de más de 500 MB y almacenamiento externo. Atrás / Continuar / Terminar.
- **Otra cuenta** (simulación «Agregar otra cuenta», Archivo › Agregar cuenta o «+ Agregar cuenta…» del selector): el panel queda igual de bloqueado, con «Nueva cuenta (sin terminar)» en el selector. Se puede volver a la cuenta anterior con el selector sin perder el alta. La pestaña sí tiene ×, que cancela y vuelve a la cuenta anterior. Al terminar, el selector pasa a la cuenta nueva (en el prototipo, «Ana Ruiz», con los mismos proyectos de ejemplo) y se carga su panel. La carpeta propuesta es CMDesktopConnector2.
- Chromium: cero errores en `prueba87v24.py`, `prueba87v23.py` y `prueba87v14.py`. `llenar-ui` → 200, **versión 568, revisión 22368**. Spec guardada igual a la enviada; siguen 55 cajas.

## Versión 25 (2026-12-13): alta centrada y botones en el pie

Pedido: «no hay necesidad de una pestaña de pasos; centra bien la información en el cuerpo; los botones deben estar abajo, en el pie, a la derecha». Copia en `ejecuciones/interfaz_2026-12-13_124000Z/` (script `alta87b.py`, prueba `prueba87v25.py` en el scratchpad).

- Se quita la fila de pasos ①─②─③. El avance va en el pie, a la izquierda: «Paso n de 3 · nombre del paso». La barra de estado dice solo «Nueva cuenta».
- Contenido en un bloque de 520 px, centrado en horizontal y en vertical. Icono de 40 px según el paso (globo, persona, carpeta), con título y explicación centrados y campos a todo el ancho del bloque.
- Botones en el pie, a la derecha: paso 1 Atrás (deshabilitado) y Continuar; paso 2 Atrás y «Abrir el navegador», que pasa a «Esperando…» en gris; paso 3 Atrás y Terminar. La × de la pestaña sigue cancelando el alta de otra cuenta.
- La ventana mantiene el mismo alto que en Proyectos (803 px). Se corrigió un choque de la clase `.tit` (barra de título de la ventana) en las etiquetas del formulario: ahora `.etq`.
- Chromium: cero errores en `prueba87v25.py`, `prueba87v23.py` y `prueba87v14.py`. `llenar-ui` → 200, **versión 569, revisión 22371**. Spec guardada igual a la enviada; siguen 55 cajas.

## Versión 26 (2026-12-13): bandeja con dos opciones y doble clic

Pedido: «en el icono de la bandeja solo debe haber 2 opciones, Abrir CM… y Salir, para no confundir; con doble clic se abre el panel completo». Copia en `ejecuciones/interfaz_2026-12-13_125500Z/` (prueba `prueba87v26.py` en el scratchpad).

- Clic derecho en el icono: solo «Abrir CM Desktop Connector» (en negrita, la acción por defecto) y «Salir», separados por una línea. Se quitaron Sincronizar ahora, Pausar e Ir a la carpeta. El menú ya no parte el texto en dos líneas.
- Doble clic: abre el panel completo (antes abría la carpeta). Un clic simple solo cierra el menú si estaba abierto, para que el doble clic no abra y cierre la ventana.
- La × de la ventana la oculta y el programa sigue en la bandeja. «Salir» cierra el programa (en el prototipo lo explica un aviso). El texto de ayuda del icono: «CM Desktop Connector · Doble clic: abrir · Clic derecho: menú».
- Chromium: cero errores en `prueba87v26.py`, `prueba87v25.py`, `prueba87v23.py` y `prueba87v14.py`. `llenar-ui` → 200, **versión 570, revisión 22374**. Spec guardada igual a la enviada; siguen 55 cajas.
