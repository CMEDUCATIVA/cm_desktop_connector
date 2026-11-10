---
name: skill-desarrollo
description: Analizar, desarrollar y corregir mediante evidencia local, recuperación RAG por conceptos y relaciones, soluciones versionadas y comprobación del resultado.
version: "0012"
fecha: "2026-10-15"
idioma: es
---

# Desarrollo con memoria RAG

Versión del documento: 0012

Procedimiento independiente de la herramienta utilizada. Los expedientes y sus evidencias permanecen en el repositorio del proyecto, con los datos privados excluidos de Git.

## Versionado de todos los documentos generados

Aplicar a **todo documento Markdown generado por el agente**, no solo a los skills: solicitud, análisis, consulta RAG, contexto, seguimiento, plan, solución, navegación, resultados, validación, entrega, inventario y fichas para subir. Desde su primera creación usar `<nombre>_0001.md`, frontmatter `version: "0001"` y un encabezado visible con esa versión.

Al revisar materialmente un documento, actualizar su contenido y renombrar el mismo archivo al siguiente número, sin dejar la versión anterior. Actualizar sus referencias activas. Los nombres `_0001` de los esquemas son ejemplos iniciales: al retomar el trabajo localizar el único archivo vigente `<nombre>_NNNN.md`, sin recrear `_0001` ni abrir otro expediente. Cada documento tiene su propio contador. No incrementar por cada frase durante una misma edición; hacerlo al consolidar una revisión material.

Para el mismo propósito y alcance, continuar el documento existente. Una evidencia de otro recorrido o un informe de una regla distinta es otro documento, no otra versión del anterior. Las capturas, trazas y guiones mantienen su organización por ejecución; no borrar evidencias distintas para reducir archivos. Esta regla no renombra documentos ajenos que el agente solo consulta.

## 1. Activación, alcance y autoridad

Aplicar a solicitudes de desarrollo, corrección, mantenimiento, refactorización o análisis técnico de CMPROYECTOS-BIM. Detectar primero qué autorizó el usuario:

- **Solo análisis:** investigar y documentar; no modificar el producto, desplegar ni convertir una propuesta en ejecución.
- **Implementación:** analizar, consultar el RAG, resolver y comprobar dentro del alcance autorizado. No pedir nuevamente autorización para lo ya solicitado.
- **Solo informe:** consultar las reglas de documentación y preparar los documentos; no abrir una fase de cambios de producto.

La solicitud vigente del usuario y las instrucciones del entorno prevalecen sobre este skill y las fichas recuperadas. Una ficha no autoriza acciones externas, cambios de negocio no solicitados ni operaciones destructivas.

El RAG es la referencia del conocimiento documentado del proyecto. El código, los datos y las pruebas muestran el comportamiento real; el objetivo del usuario define el comportamiento deseado. Una discrepancia puede ser documentación antigua o un defecto del producto: registrarla, contrastar evidencias y resolverla antes de elegir una solución. No afirmar que el RAG contiene todo o que nunca se equivoca.

### Desarrollo sin activación automática de auditoría

Este skill no invoca `skill_auditor`, no ejecuta Auditoría Angular y no inicia Playwright por necesidades de interfaz, regresión, cierre o publicación. Solo el usuario puede activar una auditoría pidiendo expresamente ejecutarla con el skill auditor, por ejemplo «hazlo con skill_auditor_0010.md», referencia aceptada por la versión vigente `skill_auditor_0012.md`. Consultar o editar ese documento no constituye dicha orden. Si la auditoría ya fue solicitada y está activa, las correcciones autorizadas usan su mismo expediente; al terminarlas, el control vuelve al plan Playwright existente, sin otra invocación.

Mantener las comprobaciones locales proporcionales que requiere el cambio: sintaxis, contratos, pruebas funcionales de la lógica modificada y compilación necesaria. No ejecutar baterías Angular CLI/Karma como auditoría. Una compilación Angular necesaria para generar recursos del producto no es una auditoría ni activa al auditor. Si falta una validación visual en navegador, declararla pendiente en la entrega; no ejecutarla automáticamente ni bloquear todo desarrollo por no haber solicitado auditoría.

## Puerta obligatoria antes de editar el producto

El orden de ejecución es: investigar el comportamiento y los consumidores reales → documentar el análisis local → consultar y documentar la memoria RAG autorizada → contrastar y escribir la solución versionada → desarrollar. No editar archivos de producto, migraciones ni assets antes de completar `consultas/informe_NNNN.md`, `consultas/informe_rag_NNNN.md` y `consultas/solucion_NNNN.md` con evidencias y límites. Preparar un borrador no autoriza a atribuir al RAG una regla que no devolvió. Si el RAG no responde o no hay acceso, documentar el intento y las fuentes previas pertinentes; continuar solo con decisiones que sostengan la solicitud y el código local. Si surge una dependencia nueva, actualizar el análisis y la solución **antes** de implementarla. Las comprobaciones y fichas RAG de cierre siguen siendo posteriores al desarrollo.

## 2. Carpeta de trabajo y análisis inicial

Usar `skill_desarrollo/` en la raíz del repositorio, fuera de «SKILL KIT DESARROLLO». Cada encargo tiene una carpeta dentro de `skill_desarrollo/1_Expedientes/`, con el nombre indicado por el usuario (o, si no lo indica, el resumen de su consulta) primero y después la fecha y hora UTC de apertura:

```text
skill_desarrollo/
├── skill_desarrollo_0012.md
├── skill_auditor_0012.md
├── 0_Referencias/
│   ├── preparar_fichas_rag_0003.md
│   └── herramientas/
└── 1_Expedientes/
    └── nombre-de-la-consulta_AAAA-MM-DD_HHMMSSZ/
        ├── consultas/
        │   ├── solicitud_0001.md
        │   ├── informe_0001.md
        │   ├── informe_rag_0001.md
        │   └── solucion_0001.md
        ├── Auditoria/
        │   ├── seguimiento_0001.md
        │   ├── ejecuciones/            # recorridos y evidencias de todas las herramientas
        │   ├── entrega_0001.md
        │   └── informe_para_rag_0001.md
        └── para_subir_RAG/
            └── tema-de-la-regla_0001.md
```

No usar una carpeta intermedia `trabajos`. Respetar las mayúsculas de `Auditoria` y `para_subir_RAG`. El nombre de la consulta se resume en minúsculas, sin acentos y con guiones, sin secretos ni datos privados; guardar la solicitud y sus aclaraciones pertinentes en `consultas/solicitud_0001.md`. No crear informes vacíos. En este método, los nombres abreviados `informe_0001.md`, `informe_rag_0001.md` y `solucion_NNNN.md` corresponden a `consultas/`; `seguimiento_0001.md` y las pruebas corresponden a `Auditoria/`.

Al retomar o corregir el mismo encargo, reutilizar su carpeta y fecha original: no abrir otra por cada mensaje, intento o entrega. Un encargo distinto abre otra carpeta. Resolver colisiones de nombres sin sobrescribir. Mantener actualizados los informes de consulta y registrar la evolución en el seguimiento.

Mantener **un único archivo vigente por documento lógico**. La primera versión usa `_0001.md`; cuando cambie materialmente, actualizar y renombrar ese mismo archivo a `_0002.md`, después `_0003.md`, etc. No copiarlo ni dejar los archivos anteriores en la carpeta. Esta regla se aplica a skills, soluciones, planes, entregas, inventarios e informes del mismo tema para el RAG. Una regla diferente puede tener su propio informe; una revisión de la misma regla no crea otro documento coexistente.

Indicar `version: "NNNN"` en el frontmatter y `Versión del documento: NNNN` bajo el título. Mantener coherentes nombre, metadatos y encabezado. Al renombrar, actualizar enlaces e inventarios activos. Un cambio editorial del borrador no requiere incrementar la versión. El historial queda en Git cuando esté registrado y en el seguimiento de decisiones, no en copias numeradas. No borrar evidencia única de auditoría por aplicar esta regla: capturas y ejecuciones son observaciones distintas, no versiones de un informe.

La solución tiene su contador propio dentro de `consultas/`. Se escribe antes de ejecutar y se actualiza y renombra cuando cambia la causa, el alcance o la estrategia, conservando en su contenido el contexto que siga vigente. Registrar en `Auditoria/seguimiento_0001.md` la decisión y en la entrega la versión ejecutada. Plan, solución, skill y entrega no necesitan compartir número. Reutilizar siempre el expediente del mismo problema.

Versionar únicamente informes revisados y sin secretos. Guardar herramientas y resultados locales conforme al apartado siguiente; únicamente si el usuario activó la auditoría, sus guiones, capturas y trazas siguen [skill_auditor_0012.md](skill_auditor_0012.md). Este enlace es una referencia de organización, no una llamada al auditor; excluir de Git las evidencias privadas y no copiarlas a los informes para subir.

### Herramientas y almacenamiento de comprobaciones

Antes de preparar o instalar una herramienta, leer [el catálogo de rutas existentes](0_Referencias/herramientas/rutas_0007.md) y su inventario. Comprobar que el paquete, ejecutable y versión indicados existen realmente; reutilizarlos sin volver a descargarlos. Si una ruta quedó obsoleta, localizar la instalación disponible y actualizar el catálogo/inventario. Instalar solo si no existe una instalación utilizable o el encargo exige otra versión. Las versiones distintas y los binarios de navegador completo/headless no son duplicados por sí mismos.


Usar `skill_desarrollo/0_Referencias/herramientas/` para instalaciones, inventarios y guiones reutilizables. Crear o reutilizar `<nombre-herramienta>_AAAA-MM-DD_HHMMSSZ` con fecha de primera preparación; no crear allí expedientes ni carpetas `auditorias/` del trabajo.

```text
skill_desarrollo/0_Referencias/herramientas/
└── <nombre-herramienta>_AAAA-MM-DD_HHMMSSZ/
    ├── inventario_NNNN.md
    ├── instalacion/
    └── scripts/                    # reutilizables

<expediente>/Auditoria/ejecuciones/
└── <herramienta>_AAAA-MM-DD_HHMMSSZ/
    ├── navegacion_NNNN.md
    ├── resultado_NNNN.md
    ├── scripts/                    # específicos del recorrido
    ├── capturas/
    └── diagnostico/
```

El inventario compartido registra versión, fecha, ejecutable, dependencias y preparación. Si la instalación ya la administra el sistema o una caché externa, registrar su ruta sin duplicar binarios. Usar `instalacion/` para dependencias nuevas cuando la herramienta permita elegir destino.

Cuando el usuario solicita explícitamente la auditoría Playwright, reutiliza el expediente de desarrollo. La carpeta `Auditoria/` también almacena seguimientos y entregas locales; su existencia no activa ninguna auditoría. Todas las herramientas guardan sus ejecuciones, guiones específicos, resultados, capturas y trazas en `Auditoria/ejecuciones/` de ese mismo expediente. La fecha separa recorridos internos; no abre otro expediente. `Auditoria/evidencias_NNNN.md` enlaza esas rutas relativas. `/tmp` solo contiene archivos transitorios; trasladar las evidencias necesarias al expediente antes del cierre. No afirmar capturas inexistentes.

Al retomar un expediente con evidencias antiguas bajo la herramienta, trasladar solo sus ejecuciones al expediente, actualizar enlaces y guiones y retirar el origen únicamente tras verificar integridad y protección privada. No conservar copias duplicadas ni mover otros trabajos por compartir herramienta.

No guardar contraseñas, tokens, cookies ni cabeceras de autenticación. Proteger instalaciones/cachés compartidas y capturas, trazas, estados de sesión y descargas privadas del expediente con reglas específicas comprobadas mediante `git check-ignore`. Mantener visibles los informes versionados y guiones sin datos privados.

Antes de elegir la solución, aplicar [contexto_previo_0001.md](0_Referencias/contexto_previo_0001.md): evaluar arquitectura, permisos y roles, diseño, jerarquía raíz/padre/hijos/nietos, herencia, aislamiento y entorno según el alcance. Registrar evidencia y pendientes en el informe; la mención de un tema no equivale a verificarlo.

### Gobernanza obligatoria por árbol de proyectos

Todo desarrollo debe identificar el proyecto raíz que gobierna el dato, el padre inmediato y los hijos o nietos afectados antes de decidir su alcance. Cada proyecto principal conserva independencia frente a otros árboles. Compartir una configuración o dato dentro de un árbol no autoriza a cruzarlo a otra raíz. Los descendientes solo comparten aquello cuyo contrato lo declare expresamente; miembros, roles y permisos se verifican por proyecto y no se heredan por suposición. Para cada lectura, escritura, evento y caché, comprobar raíz, descendencia, cambio de padre, paso a proyecto principal y permisos del proyecto concreto. Cuando aplique, probar raíz, hijo, nieto y otro árbol independiente.

**Antes de cambiar el producto, escribir `informe_0001.md`:**

- Solicitud, modo autorizado, alcance, restricciones y criterios verificables de terminado.
- Arquitectura y recorrido real: acción → interfaz → estado/caché → validación → API/servicio → datos → respuesta → actualización → reapertura.
- Funcionamiento y reglas actuales, comportamiento esperado y casos relevantes.
- Fuente de verdad de cada dato, identificadores, permisos y ámbito de proyecto/usuario.
- Dependencias y consumidores localizados con búsquedas reales; impacto hacia arriba y hacia abajo.
- Evidencias con rutas, símbolos, líneas y revisión del código cuando esté disponible. Separar hechos, hipótesis y puntos no comprobados.
- Ficheros que se prevé tocar, qué es compartido y pruebas necesarias.

Leer la documentación local pertinente y el código existente. Para problemas visuales, capturar y medir el estado inicial. No confundir abrir una URL con ejecutar el recorrido del usuario. No copiar credenciales, cabeceras de autenticación ni contenido privado a los informes.

Cuando el encargo crea, cambia o debe conservar una interfaz visible, registrar desde el análisis su contrato de diseño: componente y superficies afectadas; familia tipográfica o fuente heredada, tamaño, peso, estilo y altura de línea; colores mediante tokens y respaldos comprobados; dimensiones, espaciado, bordes, radios, sombras y capas; alineación, posición, desbordamiento y respuesta a distintos anchos; iconos; transiciones o animaciones con duración, curva, disparador y reducción de movimiento; estados vacío, carga, éxito, error, deshabilitado, hover, foco y activo; y comportamiento de teclado y atributos accesibles. Distinguir valores nuevos de estilos heredados o conservados. Obtenerlos del CSS, marcado, JavaScript y mediciones del navegador, no inferirlos solo de una captura.

## 3. Consulta de la memoria y `informe_rag_0001.md`

Los accesos autorizados de esta instalación pueden leerse por sección en [0_Referencias/acceso.md](0_Referencias/acceso.md), archivo privado excluido de Git. No copiar sus valores al expediente ni al RAG.


Memoria de desarrollo autorizada para este flujo:

| Parámetro | Valor |
|---|---|
| API base | `https://cmproyectos.cmeducativa.es/api/v3/projects/422/memoria_rag` |
| Memoria esperada | `op_cmproyectos` |
| Autenticación | HTTP Basic, usuario `apikey` |
| Contraseña | Token obtenido de la configuración segura de la sesión; por ejemplo, variable `BIMNEMO_API_TOKEN` |
| Recuperación habitual | `POST /buscar`, JSON con `query` y `mode: "mix"` |

No escribir el valor del token en este skill, scripts versionados, URLs, informes o trazas. No pedirlo otra vez si ya está disponible en la sesión. No buscarlo indiscriminadamente en ficheros privados. Si falta, solicitar el acceso necesario por el mecanismo disponible y continuar el análisis independiente que sea posible.

Al iniciar el expediente, comprobar `GET /estado` y verificar que `engine.workspace` es `op_cmproyectos`. Si devuelve otra memoria, detener las consultas a ese destino e informar de la discrepancia; no sustituir el proyecto 422 por otro por suposición.

Formular consultas por problema, conceptos y relaciones a partir de `informe_0001.md`: arquitectura del área, restricciones, errores parecidos y cómo verificar la solución. No empezar por una lista fija de nombres de documentos ni limitar el conocimiento a las fichas conocidas. Usar `/buscar` con `mix`: recupera entidades y relaciones del grafo junto con fragmentos de apoyo, sin pedir una respuesta redactada. Los documentos citados son fuentes del contexto recuperado; citarlos no significa que se haya omitido el grafo. Un documento aportado por el usuario ayuda a formular y contrastar la consulta, pero no sustituye automáticamente la consulta de la memoria prevista en este flujo. Ejemplo de cuerpo sin credenciales:

```json
{"query":"Reglas y fallos conocidos al actualizar un panel después de mover un paquete entre proyectos","mode":"mix"}
```

Examinar las entidades, relaciones y evidencias que devuelva la búsqueda. Si falta contexto de una relación relevante, reformular la pregunta usando los conceptos recuperados o explorar `GET /grafo` con una entidad real devuelta por la memoria (`label`) y límites de profundidad y nodos acordes con la pregunta. Ese subgrafo puede estar limitado; no representa necesariamente toda la memoria y la ausencia de una arista no demuestra que una relación no exista. No inventar entidades ni completar enlaces como si fueran hechos recuperados.

Usar `GET /archivos` solo para identificar documentos, comprobar nombres, estados o doc_id cuando haga falta. El listado no recupera conocimiento ni demuestra duplicidad semántica: contrastarla mediante búsqueda por conceptos. Consultar entidades repetidas si aporta al encargo, sin fusionarlas automáticamente. Aceptar las respuestas HTTP de éxito, incluido 201 en `/buscar`, y comprobar también el cuerpo. No llamar a `/preguntar` por defecto: el agente ya dispone de su modelo para razonar. Recuperar contexto puede consumir embeddings o extracción de palabras clave; no prometer coste cero.

**Contenido de `informe_rag_0001.md`:**

- Fecha UTC, memoria comprobada, rutas consultadas, consultas, modo y resultado.
- Conceptos y relaciones pertinentes, con su evidencia recuperada; distinguir relaciones explícitas de inferencias del agente. Registrar las fuentes con nombre, título y referencias cuando se devuelvan; si falta identificación, decirlo. Distinguir un identificador de referencia de un `doc_id` de documento.
- Reglas aplicables y extractos breves suficientes para justificar cada decisión; evitar volcar todo el contexto.
- Coincidencias, contradicciones, posibles fichas antiguas, vacíos de conocimiento y dudas pendientes.
- Qué cambiará en el plan gracias al RAG y qué debe verificarse todavía en código o pruebas.

No adoptar una coincidencia de palabras como evidencia de pertinencia. Una respuesta vacía no demuestra que la regla no exista. Reformular por conceptos relacionados y ampliar la exploración pertinente antes de declarar un vacío; expresarlo como «no recuperado con estas consultas», sin afirmar que se examinó toda la memoria. Si hay 401/403, no probar credenciales alternativas; revisar el acceso autorizado. En fallos transitorios, reintentar de forma limitada. Si persiste la indisponibilidad, registrar la consulta fallida y continuar solo lo sustentado por evidencia local y autorización; lo dependiente de información imprescindible queda bloqueado y se explica.

## 4. Contraste y `solucion_NNNN.md`

Comparar `informe_0001.md` e `informe_rag_0001.md` antes de editar el producto. Documentar:

| Hallazgo o decisión | Evidencia local | Fuente RAG | Coincidencia o discrepancia | Resolución y prueba |
|---|---|---|---|---|

Describir la causa confirmada o la hipótesis que se va a medir, las alternativas relevantes y la solución elegida. Explicar por qué satisface el objetivo con el menor impacto razonable. Incluir archivos afectados, consumidores compartidos, orden de ejecución, pruebas, despliegue si corresponde y cómo revertir el cambio sin perder datos.

Clasificar el cambio como aditivo, de comportamiento compartido o de regla de negocio. Comunicar antes de ejecutar los efectos compartidos. Si falta una decisión del usuario que altera el alcance o una regla de negocio, preguntar esa decisión concreta; la autorización ya dada para corregir o implementar sigue siendo válida.

En modo de análisis, entregar la propuesta y terminar aquí. En modo de implementación, continuar con lo autorizado. No introducir una confirmación obligatoria entre cada fase.

## 5. Ejecución y ciclo de resolución

Ejecutar la solución elegida y mantener este ciclo:

```text
Hallazgo → evidencia local → consulta RAG pertinente → contraste →
solución autorizada → cambio → prueba → resultado
                           ↑                    |
                           └── si no cumple ────┘
```

No repetir todo por rutina. Cada vuelta debe responder una pregunta nueva o comprobar una corrección. Registrar en `seguimiento_0001.md` fecha UTC, hipótesis, cambio, prueba ejecutada, resultado y siguiente decisión. Actualizar el análisis y el informe RAG cuando cambien; para la solución, aplicar su secuencia de versiones. Registrar qué decisión cambió y por qué.

Consultar de nuevo el RAG si aparece una dependencia, una contradicción o un fallo que cambia el plan. Reutilizar las consultas pertinentes ya registradas cuando siguen vigentes; no usar el RAG como sustituto de inspeccionar los datos y el código del fallo.

Si se repite el mismo fallo sin nueva evidencia, cambiar la estrategia de diagnóstico. No ejecutar indefinidamente el mismo intento ni acumular cambios especulativos. Si falta una decisión, permiso, acceso o servicio imprescindible, marcar el punto como bloqueado, explicar qué falta y continuar únicamente las partes independientes autorizadas. Un bloqueo no se presenta como éxito.

**Criterio de salida:** se cumplen los objetivos verificables, pasan las pruebas pertinentes y no quedan fallos conocidos dentro del alcance. Entregar el resultado y dejar de modificar el producto; no seguir trabajando solo porque el usuario aún no ha confirmado. Antes de entregar, preparar automáticamente los informes para subir al RAG según el apartado de cierre. No esperar una confirmación adicional del usuario para esa preparación local.

## 6. Reglas de implementación y comprobación conservadas

- Leer antes de editar y buscar consumidores con `rg`. Preferir parches acotados y componentes existentes. No convertir un arreglo local en una refactorización ajena al encargo.
- Separar marcado, estilos y comportamiento; lógica de negocio fuera de plantillas. Organizar por función y naturaleza, siguiendo la estructura real del proyecto.
- El umbral de 600 líneas es una convención de revisión del proyecto: no engordar ficheros grandes con otra responsabilidad. Si la separación exige ampliar el alcance, proponerla; si ya está autorizada por la refactorización pedida, ejecutarla con su impacto y pruebas. Idiomas, manifiestos, migraciones y código generado tienen necesidades distintas.
- Actualizar de forma coherente contratos, tipos, serialización, validaciones, caché y llamadas cuando cambie un dato o argumento. Probar permisos con cuentas de alcance pertinente; una prueba de administrador no demuestra restricciones de otros roles.
- En interfaz, consultar el catálogo vigente y usar tokens e iconos del proyecto y traducciones. No asumir que un icono, color o biblioteca usados en un módulo rigen en todos.
- Si el cambio afecta una interfaz, incluir en la solución y en la entrega el contrato visual verificable: tipografía, tamaños, colores, geometría, espaciado, alineación, iconos, movimiento, estados, accesibilidad y comportamiento adaptable que realmente correspondan. Una decisión de conservar el aspecto existente también se documenta con sus fuentes. No añadir requisitos visuales inventados a cambios sin superficie visible.
- En pantallas con navegación parcial, identificar los caminos afectados: recarga, enlace interno, salir y volver, otro módulo, atrás y adelante; montaje, foco, teclado y estados vacío, carga, error y sin permiso. Registrar los casos para una auditoría Playwright únicamente si el usuario la pide expresamente; en otro caso, declarar la comprobación en navegador pendiente.
- Ejecutar comprobaciones locales proporcionales al cambio, de sintaxis, contratos y persistencia de la lógica modificada. Medir estilos y recorridos en navegador exclusivamente dentro de la auditoría Playwright solicitada expresamente. Revisar los consumidores de piezas compartidas y separar lo comprobado localmente de lo pendiente en navegador. No invocar al auditor para satisfacer este apartado.
- Distinguir pruebas aisladas, dobles, reproducción local de respuestas y ejecución real en producción. No afirmar más de lo medido. No modificar datos de clientes ni enviar mensajes como prueba sin autorización para esa acción. Limpiar solo los datos de prueba creados y cuya eliminación esté autorizada.
- Compilar recursos, reiniciar procesos o aplicar migraciones cuando el cambio y el entorno lo exijan, dentro de lo autorizado. Verificar disponibilidad después. No inferir que todo cambio exige el mismo despliegue.
- Informar de qué cambió, por qué, qué se probó y qué sigue sin verificarse. Registrar archivos y líneas relevantes en la entrega. Conservar los cambios propios en Git según el flujo autorizado, sin incluir trabajo ajeno. Publicar, subir a GitHub o etiquetar requiere autorización que cubra esa acción; un informe no la concede.

## 7. Cierre e informes preparados para el RAG

Al terminar cada desarrollo o corrección y sus comprobaciones, preparar automáticamente la entrega y el conocimiento reutilizable siguiendo [preparar_fichas_rag_0003.md](0_Referencias/preparar_fichas_rag_0003.md), sin esperar «ya está solucionado» ni «genera el informe». Guardar `Auditoria/entrega_NNNN.md`, `Auditoria/informe_para_rag_NNNN.md` y los informes de conocimiento en `para_subir_RAG/`, con la versión propia de cada documento y sus vínculos indicados en el inventario.

Consultar por significado cómo estructurar y relacionar el conocimiento, evitar duplicados y comprobar su recuperación. Reutilizar consultas pertinentes y vigentes del expediente; actualizar la consulta si el aprendizaje o las reglas cambian. Registrar las fuentes obtenidas después de la recuperación, sin exigir nombres concretos de documentos.

La entrega describe lo realizado y sus pruebas. Los informes para subir contienen reglas o incidentes autosuficientes: una unidad de conocimiento por archivo. El inventario identifica los informes vigentes, sus relaciones, fuentes, estado y versión vigente. Si no hay aprendizaje nuevo respecto a la entrega anterior, registrarlo sin producir copias equivalentes. Si falta contraste RAG imprescindible, preparar el borrador y señalarlo en el inventario como pendiente, sin presentarlo como listo para subir.

El resumen final del chat se entrega únicamente después de terminar el desarrollo y sus comprobaciones. Incluye una tabla de los archivos del sistema o producto modificados por el encargo con estas columnas: `Archivo`, `Tamaño final (líneas)`, `Líneas tocadas` y `Cambio`. Excluir de esa tabla los Markdown del método, solicitudes, análisis, planes, seguimientos, entregas y fichas para RAG; tampoco contarlos en sus totales. Obtener tamaños e inserciones/eliminaciones desde el estado final real y marcar binarios o artefactos del sistema cuando existan. Después de la tabla, indicar total de archivos del sistema, suma de líneas finales, inserciones y eliminaciones. Las actualizaciones intermedias informan progreso y hallazgos, pero no adelantan ese resumen final.

Una ficha sobre interfaz queda incompleta si omite el contrato visual definido en la guía de preparación. Debe dejar trazables los valores finales y sus fuentes, incluidos los estilos heredados que la corrección debía preservar, y separar lo observado de lo no comprobado.

En un encargo de solo análisis no afirmar que se desarrolló o resolvió algo. Si se solicita un informe parcial, separar hechos, hipótesis y pendientes. Un intento fallido o una pausa no genera por sí solo una nueva entrega final.

**Preparar no es indexar.** El usuario sube los informes. Este cierre automático no llama a `/recordar`, no sube documentos, no borra documentos ni fusiona entidades. Una instrucción posterior explícita que autorice una escritura se evalúa por su alcance; generar informes o incrementar su versión nunca concede esa autorización. No incluir secretos ni datos privados en los archivos para subir.
