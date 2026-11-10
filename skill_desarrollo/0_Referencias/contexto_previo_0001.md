---
version: "0001"
---

# Contexto previo a desarrollar o auditar

Versión del documento: 0001

Leer desde cualquiera de los dos skills antes de fijar la solución o el plan de auditoría. Esta referencia es compartida; el auditor no necesita cargar el skill de desarrollo para aplicarla.

## Evaluar el contexto del encargo

Revisar cada área siguiente y registrar si aplica. Consultar el RAG por los conceptos y relaciones del caso y contrastar con código, configuración y evidencia disponible. No dar por verificada una regla solo por aparecer en un informe antiguo. Profundizar en lo afectado; no convertir un cambio documental o visual aislado en una auditoría de todo el sistema.

| Área | Qué establecer antes de actuar |
|---|---|
| Arquitectura y lógica | Recorrido acción → interfaz → estado → API/servicio → persistencia → actualización → reapertura; piezas del núcleo y del módulo, fuente de verdad, contratos y consumidores compartidos. Distinguir configuración, caché y dato persistido. |
| Permisos y roles | Separar administrador del sistema, administración del proyecto y roles de miembros. Identificar permisos de lectura y escritura, pertenencia, visibilidad y validación del servidor; comprobar módulo habilitado y estado del proyecto cuando influyan. Un botón oculto no demuestra autorización y una cuenta admin no valida los otros roles. |
| Proyectos y jerarquía | Identificar proyecto actual, padre inmediato, raíz y descendientes relevantes: hijos y nietos. Distinguir identificador estable, identificador visible y nombre. Para cada dato afectado, determinar si es propio, heredado, copiado o global, desde dónde se resuelve y qué ámbito puede cambiarlo. No asumir que jerarquía implica herencia de permisos ni que todos los módulos heredan igual. |
| Ciclo de vida y aislamiento | Si el caso depende de jerarquía o identidad, evaluar creación, cambio de padre, paso de hijo a raíz, cambio de identificador, archivado y eliminación según el alcance. Definir lo esperado dentro del árbol y en otro proyecto principal. No mover, archivar ni borrar proyectos reales solo para completar esta revisión. |
| Diseño e interacción | Identificar catálogo y componentes usados por la pantalla, tokens, iconos, traducciones, temas y tamaños pertinentes. Considerar teclado, foco, superposiciones y estados vacío, carga, error y sin permiso. Consultar referencias vigentes antes de inventar patrones visuales. |
| Dependencias y entorno | Versiones y herramientas disponibles, navegador, servicios implicados, acceso autorizado, configuración efectiva y mecanismo real de actualización (por ejemplo Turbo, ActionCable o sondeo). Distinguir lo propuesto, lo implementado y lo observado. |

Para una regla heredada, formular una pregunta concreta, por ejemplo: «¿Cómo se resuelve esta configuración en una raíz, un hijo y un nieto, quién puede modificarla y qué ocurre al mover el proyecto a otra raíz?». Recuperar entidades, relaciones y fuentes; no buscar por una lista fija de documentos.

## Dejar evidencia utilizable

Guardar en `consultas/informe_0001.md` una matriz breve:

| Área | Aplica y motivo | Comportamiento esperado | Evidencia local y fuente RAG | Verificado o pendiente | Impacto en solución/prueba |
|---|---|---|---|---|---|

Registrar las consultas y relaciones recuperadas en `consultas/informe_rag_0001.md`. Cada aspecto relevante debe quedar como comprobado o pendiente, con su límite explícito; lo no aplicable lleva una razón breve. No crear otros expedientes ni duplicar informes para esta revisión.

Desarrollo usa la matriz antes de redactar la solución activa. Auditoría la revisa antes del plan y transforma los riesgos relevantes en casos comprobables. Por ejemplo, cuando corresponda: lectura/escritura con y sin permiso, administrador frente a miembro, raíz/hijo/nieto y otro árbol sin cambios. No exigir combinaciones ajenas al encargo ni crear cuentas o datos sin autorización aplicable.

Una laguna que impida elegir correctamente la solución o ejecutar una prueba deja esa parte pendiente. Continuar con la investigación y tareas independientes; no presentar una suposición de herencia, permiso o arquitectura como hecho validado. Actualizar el contexto si aparece una nueva dependencia durante el ciclo.
