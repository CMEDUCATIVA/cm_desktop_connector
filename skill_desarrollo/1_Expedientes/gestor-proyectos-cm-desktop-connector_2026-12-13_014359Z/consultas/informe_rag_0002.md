---
version: "0002"
fecha: "2026-12-13"
---

# Informe RAG · Gestor de proyectos de CM Desktop Connector

Versión del documento: 0002

- **API:** `https://cmproyectos.cmeducativa.es/api/v3/projects/422/memoria_rag`. Autenticación HTTP Basic con el token de «RAG de desarrollo» de `acceso.md`. El token no se copia aquí.
- **`GET /estado` (2026-12-13):** 200, `engine.workspace = op_cmproyectos` (la memoria esperada).

## Consultas

| # | Fecha | Consulta (`POST /buscar`, `mode: "mix"`) | Resultado |
|---|---|---|---|
| 1 | fase de diseño | «CM Desktop Connector ventana principal gestor de proyectos sincronización, menú y panel de estado» | `context` vacío |
| 2 | fase de diseño | «icono de la bandeja clic izquierdo abre la ventana del programa; ajustes y actualización del cliente de escritorio» | `context` vacío |
| 3 | desarrollo | «Arquitectura del cliente de escritorio CM Desktop Connector: ventana principal, bandeja del sistema, ajustes y asistente de cuenta» | 201, `context` vacío |
| 4 | desarrollo | «Reglas para compilar y empaquetar CM Desktop Connector con Craft y el instalador NSIS en Windows» | 201, `context` vacío |
| 5 | desarrollo | «Pasarela de escritorio cmdc/proyectos: elección de proyectos, archivos virtuales y disponibilidad siempre o al abrir» | 201, `context` vacío |
| 6 | desarrollo | «Errores conocidos en la sincronización de CM Desktop Connector con el CDE y su corrección» | 201, `context` vacío |

## Lectura

- Con estas consultas no se recuperó nada; eso no demuestra que la memoria no lo tenga. El cliente de escritorio parece no estar documentado todavía en la memoria del proyecto 422.
- No se usó `/recordar` ni `/preguntar`, y no se subió ni borró nada.
- **Consecuencia para el plan:** las decisiones se apoyan en el código local, en el prototipo aprobado UI-87 y en las reglas generales del skill de componentes (estados vacío, carga y error; teclado; componentes locales). Al cerrar cada entrega se preparan fichas en `para_subir_RAG/` para que el usuario las suba.
