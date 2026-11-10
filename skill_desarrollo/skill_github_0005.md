---
name: skill-github
description: Preparar y ejecutar subidas a GitHub y publicaciones para clientes de CMPROYECTOS-BIM, consultando el RAG, contrastando scripts y verificando el resultado remoto dentro del alcance autorizado.
version: "0005"
fecha: "2026-10-07"
idioma: es
---

# GitHub y publicación para clientes

Versión del documento: 0005

## Alcance

Aplicar cuando el usuario encargue entregar los cambios a GitHub mediante este skill. Por preferencia explícita del usuario, el flujo habitual es completo: **revisar y probar → commit → subir main → etiquetar → publicar GitHub Release → verificar el resultado remoto**. «Sube todo a GitHub» al invocar este procedimiento incluye esas fases; no detenerse tras el push ni pedir confirmación adicional para etapas ya comprendidas en el encargo.

Ante «sube los cambios», «sube todo» o una orden general de subida, incluir todos los cambios pendientes del repositorio: modificaciones, archivos nuevos y eliminaciones, también de encargos anteriores. No limitar la subida al último encargo ni dejar cambios de IA u otros módulos fuera por iniciativa propia. Solo reducir el alcance cuando el usuario lo indique expresamente. Por instrucción expresa del usuario, «todo» incluye también archivos marcados como privados o excluidos por .gitignore; no omitirlos únicamente por esa clasificación. Enumerar y revisar los archivos ignorados y añadir las rutas autorizadas de forma explícita con git add -f. Autorización expresa del usuario para CMEDUCATIVA/cmproyectosbim: «todo» incluye contraseñas, tokens, claves privadas, cookies, estados de autenticación y archivos de accesos, incluso ignorados. Esta autorización se limita a ese repositorio privado; verificar su identidad y visibilidad privada mediante GitHub antes de subir ese contenido. No extenderla a repositorios públicos, otros destinos, notas de Release, RAG ni mensajes. Si no se puede verificar la visibilidad privada, dejar pendiente la subida de credenciales y explicar el motivo. Informar cualquier archivo pendiente y el motivo concreto.

Respetar cualquier límite explícito: «solo subir», «sin etiqueta», «no publicar» o «solo preparar» reduce el alcance. Crear, revisar o modificar el texto de este skill no inicia por sí mismo el flujo de publicación. Una consulta RAG tampoco concede permisos adicionales. El despliegue o reinicio en servidores requiere un encargo que lo incluya: publicar una versión no instala nada en clientes.

Este skill tiene acceso RAG propio y no depende de cargar el de desarrollo. Cuando falten correcciones o comprobaciones locales necesarias, localizar el único skill_desarrollo_NNNN.md vigente, verificar frontmatter y registrar su versión antes de aplicar su procedimiento dentro del alcance autorizado. No invocar al auditor por iniciativa de publicación ni exigir Auditoría Angular. La auditoría solo se ejecuta con Playwright cuando el usuario ordena expresamente usar el skill auditor; conservar y revisar los resultados existentes, declarando lo pendiente sin activar otra auditoría. Mantener el expediente y evitar invocaciones recursivas.

## Expediente y documentos

Continuar el expediente del problema. Solo si no existe, crear `skill_desarrollo/1_Expedientes/<nombre-indicado-o-consulta>_AAAA-MM-DD_HHMMSSZ/`, con consultas, Auditoria y para_subir_RAG. Revisar solicitud, análisis, contexto RAG, solución, auditoría y entrega vigentes antes de planificar la publicación.

Registrar el alcance y destino en `consultas/publicacion_0001.md`: repositorio, rama, commits incluidos, versión propuesta si corresponde, pruebas y límites, método de autenticación sin valores secretos, comandos previstos y comprobación remota. Registrar el resultado en ese documento y actualizar la entrega e inventario existentes, sin crear informes equivalentes.

Todo Markdown generado lleva sufijo de versión, frontmatter y versión visible bajo el título. Mantener un solo archivo por documento: actualizar y renombrar al incrementar versión y actualizar las referencias activas. No conservar copias numeradas. Excepción explícita: el archivo privado solicitado `0_Referencias/acceso.md` conserva su nombre fijo y actualiza su versión interna.

## Accesos privados

Leer únicamente la sección necesaria de [0_Referencias/acceso.md](0_Referencias/acceso.md). Mantener permisos locales 0600 y propietario apropiado. Puede permanecer ignorado localmente; la autorización explícita del apartado Alcance permite añadirlo con `git add -f` para subirlo al repositorio privado verificado. Comprobar con `git ls-files` y el índice qué archivos de acceso se incluyen, sin mostrar sus valores.

El archivo contiene accesos autorizados de esta instalación y su procedencia. No imprimirlo entero ni copiar sus valores al RAG, informes, capturas, comandos registrados o mensajes. No ejecutarlo como shell. No incrustar tokens en la URL remota. Usar la identidad SSH configurada o un mecanismo seguro de credenciales existente; si hace falta un token autorizado, pasarlo solo al proceso necesario sin registrarlo. La inclusión de claves privadas en Git se rige exclusivamente por la autorización limitada del apartado Alcance; no crear copias adicionales fuera del destino autorizado.

El RAG se consulta para procedimientos, requisitos de acceso y relaciones; no se usa como almacén de secretos ni se extraen indiscriminadamente credenciales. Verificar destino, identidad y capacidad requeridos. Valores históricos no equivalen a credenciales válidas; si falla la autenticación, no probar contraseñas alternativas. Si falta un acceso imprescindible, solicitar solo ese acceso y continuar la preparación independiente.

## Acceso y consulta RAG

API base: `https://cmproyectos.cmeducativa.es/api/v3/projects/422/memoria_rag`. Memoria esperada: `op_cmproyectos`. HTTP Basic con usuario `apikey` y token de la sección RAG del archivo privado o de configuración segura autorizada de la sesión.

Comprobar `GET /estado` y `engine.workspace` antes de consultar. Recuperar con `POST /buscar`, JSON `{"query":"Procedimiento y controles para publicar los cambios de este encargo en GitHub y distribuirlos a clientes","mode":"mix"}`. Adaptar preguntas a los cambios, sin buscar por una lista fija de nombres de documentos.

Consultar lo necesario: rama y repositorio, autenticación SSH/token, numeración, etiquetas, script de publicación, pruebas, efectos del actualizador y verificación del resultado. Examinar entidades, relaciones y fragmentos; registrar consultas y fuentes en el informe RAG vigente. Ampliar relaciones incompletas con otra consulta o `/grafo` centrado en una entidad recuperada. `/archivos` solo identifica documentos, no sustituye una consulta de conocimiento. No usar `/preguntar` por defecto ni prometer coste cero.

Aceptar HTTP de éxito incluido 201 y comprobar cuerpo y destino. Ante 401/403, informar sin tantear accesos. Reintentar fallos transitorios de forma limitada. Si falta contexto imprescindible, dejar pendiente la fase dependiente. No publicar por suposición ante una contradicción sin resolver entre RAG, encargo y scripts. Reutilizar contexto pertinente de la sesión, comprobando siempre el estado Git actual.

## Preparación local y remota

Contrastar la memoria con `bin/publicar`, los hooks y los scripts afectados, además del estado real del repositorio. Verificar la identidad del remoto sin mostrar credenciales incrustadas. Revisar rama, cambios propios y ajenos, historial y diferencias con el destino remoto. Consultar el remoto con tiempo de espera acotado; no concluir que está sincronizado usando referencias locales antiguas.

El procedimiento comprobado usa main para trabajo y etiquetas para distribución. Aplicarlo mientras el código y la configuración vigentes lo confirmen. No cambiar remotos, hooks, ramas ni permisos de acceso innecesariamente. No usar force-push ni mover etiquetas publicadas. Si hay divergencias, investigar y resolver dentro del alcance sin borrar trabajo ajeno ni forzar la sincronización.

Revisar los cambios seleccionados y su diff preparado. Usar rutas explícitas; no añadir todo el árbol a ciegas. Incluir los archivos privados o ignorados comprendidos en el encargo después de revisar su contenido. Aplicar la autorización limitada del apartado Alcance a credenciales y sesiones; no confundir una regla de ignore con falta de autorización para subir un archivo. La presencia de acceso.md en ignore no prueba que otros archivos estén libres de secretos. No descartar cambios ajenos para lograr un árbol limpio.

Para una etiqueta de clientes, comprobar las pruebas locales pertinentes y revisar los resultados de auditoría existentes, si la hubo. No exigir ni activar auditoría de interfaz automáticamente; Playwright requiere la petición explícita del usuario al skill auditor. Verificar build, migraciones y lockfiles cuando el cambio los requiera, declarando lo no comprobado. No exigir un build del producto por una edición documental. Si falta validación necesaria, completarla antes de etiquetar o dejar esa fase pendiente.

## Subir y publicar

1. Para una subida autorizada, preparar los commits del alcance, revisar el contenido y ejecutar el push a la rama verificada. Comprobar después que el commit esperado está en el remoto.
2. Para publicar a clientes, resolver una versión calendario AÑO.MES.N a partir de etiquetas remotas actuales y del mes de publicación; no copiar ejemplos antiguos ni confundirla con la versión del skill. Si el usuario fijó una versión existente, explicar la colisión sin reutilizarla.
3. Leer el comportamiento vigente de `bin/publicar`. El comprobado requiere main, árbol limpio, main igual a origin/main, etiqueta nueva y cambios. Su `--dry-run` realiza fetch aunque no publique: revisar sus efectos, no describirlo como carente de toda escritura local.
4. Ejecutar `bin/publicar <version> --dry-run`, revisar el resultado y, con publicación autorizada y comprobaciones satisfechas, ejecutar `bin/publicar <version>`. El script comprobado escribe VERSION, crea commit y etiqueta anotada y sube main y etiqueta. No duplicar esos pasos manualmente.
5. Si falla a mitad, inspeccionar VERSION, commits, etiqueta local y remoto antes de reintentar. Puede haberse subido main y no la etiqueta. Reanudar únicamente lo pendiente y autorizado, sin mover ni borrar una etiqueta publicada.
6. Verificar main remoto, etiqueta y commit al que apunta, coherencia con VERSION y notas incluidas. Para una etiqueta anotada, comparar el commit resuelto, no solo el identificador del objeto etiqueta. No declarar publicada una versión por la salida local del script si la comprobación remota falla.

7. Publicar un **GitHub Release** asociado a la etiqueta verificada: título con la versión y notas que describan cambios para clientes, pruebas relevantes y limitaciones conocidas, sin credenciales ni datos privados. `bin/publicar` crea y sube la etiqueta, pero no crea el Release; completar esta fase con la herramienta autenticada disponible (por ejemplo GitHub CLI o API). Publicarlo, no dejarlo como borrador, salvo petición expresa. Comprobar que apunta a la etiqueta correcta y registrar su URL. Si ya existe el Release esperado, verificarlo antes de intentar crearlo otra vez. Si falta permiso de API, registrar esa fase pendiente; no afirmar que el flujo completo terminó ni repetir la creación de etiqueta.

El Release forma parte de la entrega completa descrita arriba. Publicar una etiqueta no instala actualizaciones en clientes. No ejecutar despliegues, reinicios ni actualizaciones en servidores por una orden de subir a GitHub. Si también se solicita desplegar, consultar su procedimiento actual y planificar ese efecto por separado.

Cuando cambie el actualizador, contrastar cómo la pantalla descubre versiones y cómo el instalador selecciona el commit. Investigar si un cambio del script entra en vigor en esa actualización o en la siguiente; no dar por hecho que publicar el archivo ejecuta su lógica en los clientes.

## Cierre

El cierre del flujo completo exige verificar commit remoto, etiqueta y GitHub Release publicado. Informar sus identificadores y enlace, comprobaciones y limitaciones. Si una fase falla, señalar exactamente cuál quedó pendiente y conservar el progreso; un push correcto no equivale a una publicación completa. Distinguir preparado, subido, publicado e instalado. Actualizar el informe de publicación y la entrega vigentes sin credenciales.

Preparar conocimiento reutilizable según [0_Referencias/preparar_fichas_rag_0003.md](0_Referencias/preparar_fichas_rag_0003.md), evitando duplicados. El usuario realiza la subida al RAG; este flujo no indexa ni modifica la memoria. Nunca incorporar acceso.md ni sus valores a la documentación para clientes o al conocimiento indexado.
