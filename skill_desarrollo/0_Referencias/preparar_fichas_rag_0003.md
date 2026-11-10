---
version: "0003"
---

# Preparar conocimiento para la memoria de desarrollo

Versión del documento: 0003

Leer al finalizar cada desarrollo o corrección, y también cuando el usuario solicite un informe. Preparar automáticamente los archivos locales al terminar, sin esperar confirmación. No es una autorización para subir o indexar documentos.

## Consultas antes de redactar

Consultar `/buscar` de `op_cmproyectos`, en modo `mix`, con preguntas sobre el conocimiento necesario. Por ejemplo:

- ¿Cómo se estructura una regla o un incidente para incorporarlo a esta memoria y qué evidencia debe acompañarlo?
- ¿Cuándo aporta conocimiento nuevo y cómo se reconoce una regla equivalente ya existente?
- ¿Cómo se relaciona este aprendizaje con los conceptos del sistema y qué denominaciones canónicas utiliza la memoria?
- ¿Cómo se corrige conocimiento anterior y se comprueba su recuperación sin producir duplicados?

Adaptar las preguntas al tema y a las lagunas reales; no ejecutar una lista de consultas por rutina. No fijar nombres de documentos como alcance de la búsqueda. Los nombres y referencias se registran después como procedencia de lo recuperado.

A partir de las entidades y relaciones devueltas, consultar el aprendizaje concreto y su conexión con reglas existentes. Si queda una relación por aclarar, profundizar mediante otra búsqueda o un subgrafo centrado en una entidad recuperada, como indica el método principal. Separar lo que devuelve la memoria de las relaciones propuestas por el agente.

Usar `/archivos` únicamente cuando se necesite confirmar la identidad, nombre o doc_id de un documento relacionado. No detectar duplicidad semántica solo por el nombre. Registrar consultas, fecha, relaciones, fuentes y discrepancias en `informe_rag_0001.md`.

Las convenciones siguientes proceden de la consulta del 2026-09-29 y sirven como base local; contrastarlas con el conocimiento vigente recuperado antes de preparar la entrega. Si la API no está disponible, marcar el borrador como pendiente de contraste, sin afirmar que está listo para indexar.

## Selección y estructura

Cada informe numerado lleva frontmatter `version: "NNNN"` y `Versión del documento: NNNN` bajo el título, coincidentes con su nombre. El versionado local no borra ni actualiza documentos ya indexados: cualquier acción remota sigue requiriendo autorización.

Una ficha debe aportar conocimiento reutilizable: una regla, una trampa, un límite medido o un comportamiento comprobado. No trasladar el expediente completo, un volcado de código ni un listado de commits como si fueran conocimiento. Una regla por fichero y una explicación autosuficiente.

Para una regla, conservar este orden:

```markdown
# La regla expresada en una frase

**Ámbito:** sistema, versión o contexto donde se comprobó.

**Regla.** La regla completa y concreta.

## Por qué
Motivo y evidencia que la sostienen.

## Cómo se aplica
Pasos o ejemplo mínimo que permitan aplicarla.

## Qué pasa si no
Síntoma comprobado, sin presentar riesgos hipotéticos como hechos.

## Relacionado
Conceptos con sus nombres del glosario, separados por comas.

Fuente: ruta verificable y título del apartado o símbolo del código; revisión o fecha de comprobación cuando corresponda.
```

Para un incidente, usar: título, ámbito, **Qué pasó**, **Por qué**, **Qué dejó (la regla)**, **Relacionado** y **Fuente**. Una hipótesis pendiente no se redacta como causa confirmada. Explicar siglas necesarias y distinguir convenciones del repositorio de limitaciones universales. Usar títulos comprensibles; evitar referencias sueltas como «§22» sin explicar a qué documento y apartado pertenecen.

## Contrato visual cuando la ficha afecta interfaz

Una ficha que crea, cambia o debe conservar una interfaz o interacción visible incluye un apartado `## Contrato visual`. No basta con describir la lógica ni con afirmar que el diseño no cambió. Registrar solo lo que corresponda al componente y distinguir valores fijados por la corrección de estilos heredados.

El contrato deja trazables:

- **Ámbito visual:** componente, consumidores y superficies incluidas o excluidas.
- **Tipografía:** familia o fuente heredada y dónde se define, tamaño, peso, estilo, altura de línea, recorte y tratamiento del texto.
- **Color:** tokens semánticos y respaldos comprobados, fondos, texto, bordes, iconos y colores de estados. No afirmar compatibilidad con temas no probados.
- **Geometría y alineación:** ancho, alto, mínimos y máximos, relleno, separación, borde, radio, sombra, capa, posición, centrado, desbordamiento y comportamiento adaptable.
- **Iconos:** origen canónico, tamaño, color, significado y si quedan fuera del árbol accesible.
- **Movimiento:** propiedad, duración, curva, disparador y comportamiento con reducción de movimiento. Si no se añadió animación, indicar las transiciones existentes que deben preservarse cuando sean parte perceptible del contrato.
- **Estados y accesibilidad:** vacío, carga, éxito, error, deshabilitado, hover, foco y activo que apliquen; nombre accesible, teclado, atributos ARIA y avisos dinámicos comprobados.
- **Fuentes y evidencia:** rutas y selectores de CSS, marcado y JavaScript, más viewport, tema, rol y mediciones del navegador cuando se hayan usado.

Extraer los valores del código final y de mediciones equivalentes al recorrido probado; una captura sirve de evidencia visual, pero no sustituye estilos computados, geometría ni conducta. Cuando el aprendizaje es funcional y el arreglo preserva la apariencia, describir el contrato preservado y su fuente. Si la regla no tiene superficie visible, no añadir secciones vacías ni inventar requisitos; declarar «no aplica» solo si el título o el alcance podrían hacer pensar lo contrario.

Formato compacto recomendado:

```markdown
## Contrato visual
- Tipografía y texto: …
- Color y estados: …
- Geometría y alineación: …
- Iconos y movimiento: …
- Accesibilidad y adaptación: …
- Fuente visual: `ruta`, selector o símbolo; medición y contexto.
```

## Nombres, fuentes y relaciones

- Minúsculas, guiones y sin acentos; nombre que exprese la regla. Máximo 62 caracteres incluida `.md`, o el límite menor que indique la memoria de destino.
- Prefijos existentes: `arq`, `dis`, `met`, `pan`, `per`, `rag`, `cmp`, `pro`, `aud`, `rev`, `doc` y `fallo`. No inventar una familia sin necesidad.
- Por instrucción del usuario, los informes locales llevan su sufijo de versión `_0001`, `_0002`, etc., antes de `.md`; mantener estable el nombre base de la regla. Contar el sufijo dentro del límite de 62 caracteres. No añadir fecha a una regla. Los incidentes pueden usar `fallo-AAAA-MM-DD-...md` con fecha comprobada o `fallo-version-AAAA.MM.N-...md` con versión comprobada. No convertir el número de versión en una fecha supuesta.
- Usar nombres del glosario y explicar las relaciones también en el texto. La estructura ayuda a la extracción, pero no garantiza un grafo idéntico ni relaciones automáticas correctas.
- Si falta un concepto, proponer su definición y actualización del glosario en el inventario. No modificar el glosario indexado sin autorización.
- Citar rutas de código desde la raíz del repositorio. Para guías trasladadas, citar su ubicación vigente: por ejemplo, `skill_desarrollo/skill_desarrollo_0011.md`, con el título del apartado. Actualizar la ruta si el documento cambia de nombre al incrementar su versión. Las fuentes no sustituyen la explicación ni se indexan automáticamente al citarlas.

## Duplicados y sustituciones

Si ya existe la regla, preparar la corrección conservando su nombre base y incrementando su propia versión mediante actualización y renombrado del mismo archivo, sin conservar la copia anterior. Identificar el documento anterior que sustituiría; una versión local nueva no sustituye automáticamente la indexada. Si el nombre es incorrecto o excede el límite, proponer el cambio y registrar anterior → nuevo.

La memoria consultada advierte que resubir un nombre existente puede producir una copia repetida sin sustituir el documento anterior. Anotar la sustitución requerida; no ejecutarla automáticamente. Borrar el documento existente o fusionar entidades son acciones con efectos distintos de una subida y necesitan autorización que las cubra. Conservar el documento corregido y comprobar el destino exacto antes de proponer esas operaciones.

## Inventario para revisión humana

En `Auditoria/informe_para_rag_NNNN.md`, fuera de la carpeta para subir, registrar:

| Ficha | Nueva o corrección | Regla o incidente | Fuente | Conceptos y relaciones | Documento que sustituiría | Estado |
|---|---|---|---|---|---|---|

Comprobar nombres, longitud, duplicados, claridad, fuentes, ámbito, hechos frente a hipótesis, contrato visual cuando aplique y ausencia de credenciales o datos privados. Dejar solo los informes de conocimiento versionados en `para_subir_RAG/`; mantener solo un archivo vigente por regla e identificarlo en el inventario; el informe de entrega, las trazas, los inventarios y las capturas quedan fuera para no subirlos por accidente.

La subida corresponde al usuario. Si posteriormente encarga explícitamente al agente la indexación, verificar primero la operación y destino autorizados. Después comprobar estado de procesamiento, consultas representativas con referencias y, si procede, grafo y entidades repetidas. Una subida aceptada no garantiza indexación terminada; observar duplicados no autoriza fusionarlos. Registrar resultados y fallos sin afirmar validaciones que no se ejecutaron.
