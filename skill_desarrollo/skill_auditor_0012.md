---
name: skill-auditor
description: Auditar interfaces y flujos reales exclusivamente con Playwright cuando el usuario pide expresamente ejecutar el skill auditor; no activar por desarrollo, publicación ni por una petición de editar este documento.
version: "0012"
fecha: "2026-10-15"
idioma: es
---

# Auditoría con Playwright y memoria RAG

Versión del documento: 0012

## Versionado de todos los documentos generados

Aplicar a **todo documento Markdown generado por el agente**, no solo a los skills: solicitud, análisis, consulta RAG, contexto, seguimiento, plan, solución, navegación, resultados, validación, entrega, inventario y fichas para subir. Desde su primera creación usar `<nombre>_0001.md`, frontmatter `version: "0001"` y un encabezado visible con esa versión.

Al revisar materialmente un documento, actualizar su contenido y renombrar el mismo archivo al siguiente número, sin dejar la versión anterior. Actualizar sus referencias activas. Los nombres `_0001` de los esquemas son ejemplos iniciales: al retomar el trabajo localizar el único archivo vigente `<nombre>_NNNN.md`, sin recrear `_0001` ni abrir otro expediente. Cada documento tiene su propio contador. No incrementar por cada frase durante una misma edición; hacerlo al consolidar una revisión material.

Para el mismo propósito y alcance, continuar el documento existente. Una evidencia de otro recorrido o un informe de una regla distinta es otro documento, no otra versión del anterior. Las capturas, trazas y guiones mantienen su organización por ejecución; no borrar evidencias distintas para reducir archivos. Esta regla no renombra documentos ajenos que el agente solo consulta.

## Alcance y expediente

Activar exclusivamente cuando el usuario ordene ejecutar una auditoría con este skill, por ejemplo «hazlo con skill_auditor_0010.md». La versión vigente es `skill_auditor_0012.md`; los nombres anteriores `skill_auditor_0010.md` y `skill_auditor_0011.md` se aceptan como referencia explícita a esta revisión y se informa de la versión aplicada, sin conservar una copia antigua. También se admite una petición explícita de ejecutar la versión vigente. Una mención para consultar, explicar o editar el skill, como este cambio de reglas, no activa una auditoría. Una petición genérica de comprobar una interfaz, un desarrollo o una publicación tampoco lo activa. Ningún otro skill puede activarlo por iniciativa propia.

La única modalidad de auditoría es Playwright sobre el navegador real. No ejecutar Auditoría Angular, Angular CLI/Karma como batería de auditoría, ni auditorías Rails o de otras herramientas. La inspección de código, consola y red sirve para interpretar los hallazgos de Playwright; no abre auditorías adicionales. Las comprobaciones locales necesarias de sintaxis, compilación o contratos pertenecen al desarrollo, no sustituyen la evidencia de Playwright ni autorizan este skill.

Una vez activado expresamente, auditar implica investigar, ejecutar el recorrido autorizado con Playwright y documentarlo en el expediente único. Corregir código requiere que el encargo también lo autorice. El auditor puede consultar el RAG, planificar y entregar sin cargar desarrollo. Si el plan incluye correcciones autorizadas, seleccionar el skill de desarrollo vigente mediante el procedimiento de abajo.

Si existe un expediente del problema, continuar allí. Si no existe, crear `skill_desarrollo/1_Expedientes/<nombre-indicado-o-resumen-consulta>_AAAA-MM-DD_HHMMSSZ/`, con fecha de apertura UTC. Respetar el nombre solicitado como título y convertirlo en un nombre de carpeta seguro. No abrir una carpeta de problema nueva por cada navegación, fallo, reintento o auditoría del mismo encargo.

Organizar los archivos así; crear cada uno cuando tenga contenido:

```text
<expediente>/
├── consultas/
│   ├── solicitud_0001.md
│   ├── informe_0001.md
│   ├── informe_rag_0001.md
│   └── solucion_0001.md
├── Auditoria/
│   ├── plan_0001.md
│   ├── seguimiento_0001.md
│   ├── evidencias_0001.md       # rutas dentro de este expediente
│   ├── ejecuciones/
│   │   └── playwright_AAAA-MM-DD_HHMMSSZ/
│   │       ├── navegacion_0001.md
│   │       ├── resultado_0001.md
│   │       ├── scripts/         # guiones específicos del recorrido
│   │       ├── capturas/
│   │       └── diagnostico/
│   ├── entrega_0001.md
│   └── informe_para_rag_0001.md
└── para_subir_RAG/
    └── regla-del-tema_0001.md
```

Las instalaciones, inventarios y guiones reutilizables se conservan en `skill_desarrollo/0_Referencias/herramientas/`. Todas las ejecuciones, guiones específicos y evidencias del trabajo se conservan en su único expediente, dentro de `Auditoria/ejecuciones/`, según «Preparar herramientas y acceso a la aplicación». `Auditoria/evidencias_NNNN.md` enlaza las rutas usadas y explica qué demuestra cada una. Una ejecución agrupa un recorrido con su contexto, no un archivo por clic. Fechar las capturas en UTC con milisegundos, secuencia de paso y descripción breve (`antes`, `despues`, `menu-abierto`). Evitar sobrescrituras añadiendo secuencia si coinciden marcas de tiempo. Guardar URL sin parámetros privados, rol, viewport, navegador y revisión del código en el registro. Conservar el historial al cerrar.

## Versión única de cada documento

Mantener un solo archivo vigente de cada plan, solución, entrega, inventario, skill e informe de conocimiento. Al cambiar materialmente, actualizarlo y renombrarlo de `_0001.md` a `_0002.md`, etc., sin conservar copias numeradas. Incluir frontmatter `version: "NNNN"` y `Versión del documento: NNNN` bajo el título, coherentes con el nombre. Actualizar referencias activas; conservar decisiones en el seguimiento y el historial disponible en Git. Las capturas y recorridos distintos se conservan como evidencias, no se eliminan como versiones antiguas.

## Puerta de investigación previa al desarrollo

Antes de permitir cambios al producto, cerrar en el expediente una fase de investigación: reproducir o medir el estado inicial con Playwright cuando exista acceso, inspeccionar el recorrido y sus consumidores, consultar RAG con el acceso autorizado y contrastar el conocimiento recuperado con el código real. Registrar `consultas/informe_NNNN.md`, `consultas/informe_rag_NNNN.md` y `Auditoria/plan_NNNN.md` con hechos, límites y decisiones **antes** de invocar desarrollo. Si el RAG está inaccesible, dejar constancia del intento, reutilizar solo resultados previos vigentes y señalar lo que no se puede afirmar; no saltar la documentación previa ni presentar inferencias como memoria recuperada. Una nueva dependencia descubierta durante el cambio vuelve a esta puerta para esa dependencia y actualiza el plan antes de continuar.

## Acceso propio al RAG

Los accesos autorizados de esta instalación pueden leerse por sección en [0_Referencias/acceso.md](0_Referencias/acceso.md), archivo privado excluido de Git. No copiar sus valores al expediente ni al RAG.


| Parámetro | Valor |
|---|---|
| API base | `https://cmproyectos.cmeducativa.es/api/v3/projects/422/memoria_rag` |
| Memoria esperada | `op_cmproyectos` |
| Autenticación | HTTP Basic, usuario `apikey`; contraseña desde el acceso autorizado de la sesión, por ejemplo `BIMNEMO_API_TOKEN` |
| Recuperación | `POST /buscar`, cuerpo JSON con `query` y `mode: "mix"` |

No almacenar el token en este documento, guiones, URLs ni informes. Reutilizar el acceso autorizado disponible; si falta, solicitarlo por un mecanismo seguro sin buscar secretos indiscriminadamente. Comprobar `GET /estado` y que `engine.workspace` sea `op_cmproyectos` antes de consultar. Un destino distinto bloquea las consultas a ese destino; no cambiar de proyecto por suposición.

Ejemplo de consulta sin credenciales:

```json
{"query":"Cómo comprobar navegación, permisos y actualización del estado en el flujo que se está auditando","mode":"mix"}
```

`mix` recupera contexto de entidades, relaciones y fragmentos; no requiere descargar todos los documentos. Aceptar respuestas de éxito, incluido 201, y verificar también memoria y cuerpo. `/buscar` evita la respuesta redactada de `/preguntar`, pero puede consumir embeddings o extracción de palabras clave. No prometer coste cero.

Para explorar una relación, usar `GET /grafo` con `label` de una entidad recuperada y límites `max_depth` y `max_nodes` acordes con la pregunta. El subgrafo puede estar limitado. `GET /archivos` sirve para identificar documentos o estados, no para reemplazar la recuperación semántica. Las consultas no autorizan `/recordar`, subidas, borrados ni fusiones.

Ante 401/403, informar del acceso rechazado sin probar credenciales alternativas. Ante un fallo transitorio, reintentar de forma limitada. Si persiste, registrar el límite y continuar solo lo que sostengan evidencia local y autorización; una decisión que dependa de información imprescindible queda pendiente. Una consulta vacía significa que no se recuperó contexto con esa pregunta, no que la memoria carezca del conocimiento.

## Recuperar el procedimiento pertinente del RAG

Antes de ejecutar, recuperar contexto con `/buscar`, modo `mix`, usando el acceso anterior. Preguntar por el problema y sus relaciones, sin listas fijas de documentos. Adaptar las consultas para cubrir lo que necesita la auditoría:

- Preparación de Playwright, navegador y dependencias para el entorno auditado.
- Acceso autorizado, sesión, permisos y ámbito del proyecto.
- Recorridos de navegación y actualización de estado implicados en el síntoma.
- Capturas, mediciones, referencias visuales y registro de evidencias.
- Dependencias compartidas, fallos de prueba conocidos y criterios de cierre.

Examinar entidades, relaciones y fragmentos de apoyo. Ampliar una relación incompleta con otra pregunta o `/grafo` centrado en una entidad recuperada. Registrar consultas, reglas aplicables y fuentes en `consultas/informe_rag_0001.md`; distinguir relaciones recuperadas de inferencias. Reutilizar resultados pertinentes de la sesión, sin repetir consultas por rutina.

No asumir que todo está en la memoria: comprobar rutas, versiones, ejecutables, permisos y accesos en el entorno real. La memoria explica procedimientos, pero una credencial o comando recuperado no concede acceso ni autorización. No copiar secretos recuperados a guiones o informes. Si una regla histórica contradice la organización o el alcance solicitado, documentar la discrepancia y aplicar la instrucción vigente del usuario.

Si falta conocimiento, consultar por conceptos relacionados y registrar el límite. Si falla el acceso RAG, aplicar el tratamiento de errores descrito en «Acceso propio al RAG». No inventar una recomendación atribuida a la memoria.

## Revisar informes y preparar el plan versionado

Antes de planificar, aplicar [contexto_previo_0001.md](0_Referencias/contexto_previo_0001.md) y contrastar la matriz del expediente: arquitectura, permisos y roles, diseño, raíz/padre/hijos/nietos, herencia, aislamiento y entorno. Si no existe, prepararla dentro de `consultas/informe_0001.md`. Convertir los aspectos pertinentes en casos del plan sin dar por comprobadas las conclusiones previas.

### Gobernanza obligatoria por árbol de proyectos

Toda auditoría debe identificar la raíz, el padre inmediato y los descendientes relevantes del proyecto observado. Cada raíz es una frontera independiente: ningún dato, resultado de búsqueda, evento, permiso o caché puede cruzar a otro proyecto principal salvo un contrato global explícito. Dentro del árbol, verificar qué dato se comparte realmente con hijos y nietos; la jerarquía no comparte por sí sola miembros, roles ni permisos. Cuando aplique, el plan incluye raíz, hijo, nieto, otro árbol y cambio de padre, además de administrador del sistema, administrador de proyecto y miembro con permisos limitados.

Antes de planificar, leer la solicitud y sus aclaraciones, `consultas/informe_0001.md`, `consultas/informe_rag_0001.md`, la solución vigente, el seguimiento, el plan y la entrega vigentes. Usar lo que exista: la primera auditoría no requiere que otro skill haya creado informes. En ese caso, escribir el análisis inicial y el contraste RAG necesarios en `consultas/`.

Distinguir hipótesis, desarrollo declarado y comportamiento realmente probado. Registrar qué informes y versiones se revisaron, qué evidencias siguen vigentes, qué falta verificar y qué contradicciones cambian el alcance. No dar por aprobado un hallazgo solo porque una entrega diga que está corregido.

Preparar `Auditoria/plan_0001.md` antes de ejecutar comprobaciones del producto o invocar desarrollo. Debe contener objetivo, alcance autorizado, informes revisados, contexto RAG, criterios observables, URL/recorrido, roles, datos de prueba, herramientas/dependencias, casos y orden de ejecución, evidencias previstas, tareas de desarrollo si las hay y condiciones de cierre o bloqueo.

Un cambio material de alcance, estrategia o casos actualiza y renombra el mismo plan a `plan_0002.md`, después `plan_0003.md`, etc. Solo queda el plan vigente, sin copias anteriores. Una corrección editorial del borrador no genera versión. Registrar el plan activo en el seguimiento; el número de plan es independiente del de solución y entrega. Continuar siempre dentro del mismo expediente.

## Seleccionar e invocar el skill de desarrollo

Después de preparar el plan, resolver la versión de desarrollo cuando el plan requiera su intervención:

1. Buscar archivos `skill_desarrollo_NNNN.md` directamente en la carpeta donde está este auditor. Si el usuario fijó una versión, usar esa. Debe existir un solo archivo vigente por skill. Si no se fijó versión, usar ese archivo. Si aparecen varias copias, identificar la vigente mediante metadatos y seguimiento antes de ejecutar; no elegirla a ciegas por fecha o número. No fijar en el procedimiento un número concreto de versión.
2. Leer el frontmatter y el procedimiento completo seleccionado. Verificar que nombre, propósito y versión correspondan al archivo; no ejecutar un borrador marcado como tal. Si hay inconsistencia o falta la versión solicitada, documentarla y continuar únicamente la auditoría independiente, sin elegir otra versión a escondidas.
3. Registrar ruta, versión y, si está disponible, revisión Git o hash del archivo en el plan. Registrar la versión usada durante el ciclo. Si el archivo cambia de versión a mitad del trabajo, revisar su contenido y actualizar y renombrar el plan antes de continuar con ella; no cambiar silenciosamente ni crear copias privadas del skill anterior.
4. Aplicar las instrucciones del skill elegido al trabajo de desarrollo autorizado: pasar expediente existente, plan activo, informes revisados, hallazgos y evidencias, criterios de aceptación y restricciones. Invocar significa leer y seguir el procedimiento; no presupone instalación, un comando especial ni lanzar otro agente.
5. Desarrollo trabaja en el mismo expediente y produce la solución numerada pertinente. El auditor recibe los cambios y evidencias y ejecuta las comprobaciones previstas. Si solo se autorizó análisis, aplicar únicamente ese modo del skill de desarrollo; no convertir la invocación en permiso para modificar el producto.

Una auditoría que solo requiere comprobaciones puede ejecutar su plan sin invocar desarrollo. Si falta el skill necesario, registrar bloqueada la fase de desarrollo y continuar las comprobaciones independientes. Evitar invocaciones recursivas: durante este ciclo el auditor ya está activo; desarrollo no solicita ni activa auditoría. Tras una corrección autorizada, este auditor retoma únicamente el plan Playwright ya pedido expresamente por el usuario, sin crear otra cadena de skills.

## Preparar herramientas y acceso a la aplicación

Antes de preparar o instalar una herramienta, leer [el catálogo de rutas existentes](0_Referencias/herramientas/rutas_0007.md) y su inventario. Comprobar que el paquete, ejecutable y versión indicados existen realmente; reutilizarlos sin volver a descargarlos. Si una ruta quedó obsoleta, localizar la instalación disponible y actualizar el catálogo/inventario. Instalar solo si no existe una instalación utilizable o el encargo exige otra versión. Las versiones distintas y los binarios de navegador completo/headless no son duplicados por sí mismos.


Localizar el paquete Playwright y su navegador instalado; realizar todos los recorridos de auditoría con Playwright. Verificar su disponibilidad con una comprobación mínima. Usar rutas y versiones reales del entorno; no instalar ni actualizar dependencias por rutina. Si falta alguna, definir la necesidad y proceder dentro del alcance autorizado, documentando el cambio. No fijar una ruta de Chromium porque aparezca en una ficha antigua.

Centralizar únicamente herramientas compartidas en `skill_desarrollo/0_Referencias/herramientas/`. Para cada herramienta crear o reutilizar `<nombre-herramienta>_AAAA-MM-DD_HHMMSSZ`, con fecha de primera preparación, `inventario_NNNN.md`, `instalacion/` y `scripts/` reutilizables. No crear expedientes ni carpetas `auditorias/` dentro de la herramienta.

Usar el expediente existente del desarrollo o de la auditoría desde el inicio hasta el cierre. Cada recorrido guarda sus resultados en `<expediente>/Auditoria/ejecuciones/playwright_AAAA-MM-DD_HHMMSSZ/`, con `navegacion_NNNN.md`, `resultado_NNNN.md`, `scripts/` específicos, `capturas/` y `diagnostico/`. La fecha identifica una ejecución interna, no otro expediente. Cada recorrido Playwright queda en `Auditoria/ejecuciones/` del mismo trabajo; no abrir ejecuciones de Auditoría Angular, Rails u otras modalidades. `Auditoria/evidencias_NNNN.md` usa enlaces relativos a esas ejecuciones. Registrar desde el inicio las rutas de salida de consola, red, capturas y trazas.

Al retomar un trabajo con ejecuciones antiguas bajo la herramienta, trasladar las correspondientes a ese expediente a su `Auditoria/ejecuciones/`, actualizar sus enlaces y guiones, y verificar las exclusiones privadas en destino antes de retirar la carpeta de origen. No duplicar las evidencias ni trasladar trabajos ajenos por compartir herramienta.

Cuando la herramienta permita elegir destino, instalar sus binarios o caché en `instalacion/`. Si ya está administrada por el sistema, un gestor de paquetes o una caché externa, no copiar grandes binarios: registrar en el inventario su versión, ruta absoluta, tamaño y fecha de comprobación. `/tmp` se limita a archivos transitorios; antes del cierre trasladar a la ejecución todo artefacto necesario para reproducir o demostrar el resultado. Si una captura prevista no se generó, declararlo como limitación y no sustituirla por una afirmación basada solo en el DOM.

Derivar la URL del encargo, la configuración o el código cuando sea inequívoca. Si falta información imprescindible, pedir solo ese dato mientras se avanza en lo independiente. Utilizar credenciales autorizadas de la sesión o configuración segura, sin imprimirlas, guardarlas en código ni probar alternativas ante un rechazo de autenticación. Confirmar la identidad y el acceso a la pantalla mediante evidencia observable; una respuesta HTTP 200 de login no demuestra una sesión válida.

Preparar el almacenamiento privado antes de capturar: excluir de Git `instalacion/`, cachés, estados de sesión y evidencias privadas mediante reglas específicas para las instalaciones compartidas y para `<expediente>/Auditoria/ejecuciones/`, comprobadas con `git check-ignore` antes de guardar o trasladar evidencias. No excluir los informes versionados ni guiones sin datos privados. Conservar localmente las capturas y trazas necesarias; los informes versionados solo incluyen rutas y referencias sin datos privados. No registrar contraseñas, cookies, cabeceras de autenticación ni cuerpos de peticiones sensibles. Evitar capturar credenciales visibles; recortar o sanear evidencias destinadas a compartirse.

## Navegar, medir y registrar

Llegar a la pantalla por el recorrido real del usuario. Capturar el estado inicial y, si el fallo es visual, la zona concreta. Registrar los pasos, el resultado esperado y el observado en `navegacion.md`; usar selectores por identidad o nombre accesible, evitando posiciones frágiles. Esperar cambios observables del estado en vez de pausas arbitrarias.

Seleccionar según el caso las pruebas de recarga, enlace interno, salida y retorno, cambio de módulo, atrás y adelante. Comprobar las acciones afectadas, persistencia al reabrir y estados de carga, vacío, error o falta de permisos. Para un fallo en tiempo real, medir la actualización sin recarga y, si aplica, entre sesiones; inspeccionar el transporte real antes de afirmar que usa ActionCable, Turbo o sondeo.

Para aspectos visuales, comparar antes y después bajo viewport, tema y estado equivalentes. Medir estilos computados y geometría con el navegador, y contrastar con CSS, marcado, JavaScript, catálogo o referencia pertinente recuperada y verificada. Registrar familia tipográfica o herencia, tamaño, peso, estilo y altura de línea; colores y tokens con sus respaldos; ancho, alto, mínimos, máximos, relleno, separación, borde, radio, sombra y capa; alineación, posición, desbordamiento y respuesta a distintos anchos; iconos y nombres accesibles; y transiciones o animaciones con duración, curva, disparador y reducción de movimiento. Comprobar los estados vacío, carga, éxito, error, deshabilitado, hover, foco y activo que apliquen, además de teclado, superposición y visibilidad de menús. Una captura por sí sola no prueba persistencia ni funcionamiento.

El plan debe indicar qué valores se medirán, en qué componente, viewport, tema, rol y estado. La entrega separa valores definidos por el cambio, estilos heredados que se conservaron y aspectos no comprobados. Si el trabajo no tiene superficie visible, no fabricar un contrato visual; indicarlo solo cuando evite una interpretación ambigua.

Anotar errores de consola, peticiones fallidas y medidas pertinentes sin volcar datos privados. Un error ajeno al flujo no invalida automáticamente todo el ensayo: identificar su relación con el síntoma. Separar fallo de producto, fallo de guion y limitación del entorno. No presentar una simulación o respuesta interceptada como prueba real de producción.

Cada hallazgo en `seguimiento_0001.md` contiene identificador, fecha UTC, síntoma, reproducción, esperado/observado, evidencia, impacto, causa confirmada o hipótesis, estado y versión de solución vinculada. No atribuir una causa solo por coincidencia temporal.

## Corrección y repetición

Si el usuario autorizó corregir, invocar la versión de desarrollo seleccionada y registrada en el plan: medir dependencias, registrar `consultas/solucion_NNNN.md`, modificar y comprobar. Reutilizar el expediente; una nueva estrategia actualiza y renombra la solución vigente, sin otra copia ni otra carpeta de problema. Registrar cada recorrido de comprobación con su fecha dentro de `<expediente>/Auditoria/ejecuciones/` y enlazarlo desde `Auditoria/evidencias_NNNN.md` del mismo expediente.

Volver a ejecutar el caso que fallaba y las regresiones pertinentes. Si se modifica una pieza compartida, comprobar otro consumidor o explicar el límite. No repetir toda la batería sin cambios ni riesgos nuevos. Ante fallos reiterados, revisar hipótesis, guion y entorno antes de acumular parches.

Una solicitud de auditoría no autoriza enviar mensajes a clientes ni modificar sus datos como prueba. Usar acciones de lectura o datos de prueba dentro del alcance autorizado. Reinicios, compilaciones o migraciones solo cuando sean necesarios y estén autorizados. Limpiar únicamente datos de prueba propios cuya eliminación esté autorizada; conservar las evidencias del expediente.

## Cierre

Entregar `Auditoria/entrega_NNNN.md` con hallazgos, pruebas ejecutadas, evidencias, soluciones comprobadas y límites. Una auditoría de diagnóstico puede finalizar con fallos documentados; una corrección se declara resuelta solo tras cumplir sus criterios. Lo no ejecutado queda como pendiente, no como aprobado.

El resumen final del chat se entrega después de completar la auditoría y, cuando esté autorizada, la corrección y su repetición. La tabla final incluye únicamente archivos del sistema o producto modificados: `Archivo`, `Tamaño final (líneas)`, `Líneas tocadas` y `Cambio`. Excluir los Markdown del método y del expediente —solicitud, análisis, plan, seguimiento, entrega y fichas para RAG— y no contarlos en los totales. Calcular el tamaño y el diff sobre el estado final real, señalar binarios y artefactos del sistema y cerrar con total de archivos del sistema, suma de líneas finales, inserciones y eliminaciones. Si no cambió el sistema, declarar esos totales en cero.

Preparar automáticamente el conocimiento reutilizable y su inventario conforme a [0_Referencias/preparar_fichas_rag_0003.md](0_Referencias/preparar_fichas_rag_0003.md). Mantener una regla por informe. Actualizar y renombrar la entrega y su inventario incrementando su número cuando cambien materialmente; hacer lo mismo con cada informe del mismo tema para el RAG, sin dejar copias anteriores. Un informe de un tema nuevo inicia su propio contador. Registrar cuál está vigente. Los números de plan, solución y entrega son independientes y deben vincularse explícitamente. No convertir cada captura o navegación en una ficha ni generar versiones idénticas. El usuario realiza la subida; no indexar, borrar ni fusionar por cerrar la auditoría.

Cuando la ficha trate una interfaz o interacción visible, verificar que incluya el contrato visual medido y sus fuentes de código: tipografía, colores, dimensiones, espaciado, alineación, iconos, movimiento, estados, accesibilidad y comportamiento adaptable pertinentes. Una ficha funcional que exige conservar un diseño también debe describir ese diseño; no basta con decir que no cambió.
