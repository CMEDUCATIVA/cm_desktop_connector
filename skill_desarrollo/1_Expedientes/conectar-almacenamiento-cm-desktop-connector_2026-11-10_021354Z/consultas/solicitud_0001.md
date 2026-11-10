---
version: "0001"
fecha: "2026-11-10"
---
# Solicitud 0001 — Conectar el Almacenamiento con cm_desktop_connector

Versión del documento: 0001

## Petición del usuario (2026-11-10, 02:13 UTC)

> bien añadi cm_desktop_connector a nuestro espacio de trabajo lo que quiero es conectar nuestro modulo de almacenamiento con nuestra herramienta ten en cuenta que cada alumno cada proyectos tiene su almacenamiento como podria hacer investiga ejemplo https://cmproyectos.cmeducativa.es/projects/cmproyectos/almacenamiento
> aqui su api https://cmproyectos.cmeducativa.es/projects/cmproyectos/almacenamiento/conexion
> aun no desarrolles investiga haz expediente skill_desarrollo

## Modo autorizado

**Solo análisis.** Investigar y documentar una propuesta. No se modifica el producto, no se despliega y no se ejecuta nada en los servidores.

## Alcance

- **Cliente:** `D:\cm_desktop_connector`, el código fuente del cliente de escritorio de Nextcloud, que el usuario añadió al espacio de trabajo.
- **Servidor:** el módulo Almacenamiento de CMPROYECTOS-BIM (`plugins/almacenamiento`).
- **Condición del usuario:** cada alumno y cada proyecto tiene su propio almacenamiento.
- **Referencias del usuario:**
  - el módulo, en `/projects/cmproyectos/almacenamiento`;
  - la página de su API, en `/projects/cmproyectos/almacenamiento/conexion`.

## Criterios de terminado del análisis

1. **El cliente:** qué espera del servidor (contrato mínimo y lo opcional), con citas al código.
2. **El servidor:** qué ofrece hoy el Almacenamiento (datos, permisos, cuotas, API y autenticación), con citas al código.
3. **La memoria RAG:** consultada y registrada.
4. **Propuesta:** alternativas y una recomendada, con las decisiones que dependen del usuario.
