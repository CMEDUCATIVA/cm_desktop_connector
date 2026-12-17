---
version: "0003"
fecha: "2026-12-13"
---

# Solicitud 0003 · Iconos SVG y actividad en el cuerpo (UI-87)

Pedido del usuario sobre la versión 2:

1. Iconos SVG profesionales, no emojis («iconos de chat»), buscados según los componentes de nuestro skill.
2. La actividad no debe ir en el panel derecho: al pulsarla, debe aparecer en el cuerpo, con columnas profesionales.

## Decisiones

- **Iconos:** Octicons 19.43.0 (`@primer/octicons`, MIT, comprobado en npm), la iconografía local que fija `skill_componente_0001.md` («Primer y Octicons»). Se incrustan como `<symbol>` y se usan con `<use>`, solo los que aparecen en el código. En Qt se cargarían como recursos SVG con `QIcon`.
- **Cuerpo con dos vistas** (pestañas): «Proyectos» (árbol) y «Actividad» (tabla).
- **Columnas de la actividad:** Nombre (icono según el tipo de archivo) · Proyecto · Acción · Usuario · Tamaño · Fecha · Estado. Se ordenan pulsando la cabecera; por defecto, lo más reciente arriba. Filtros: proyecto (chip que se puede quitar), tipo (toda, en curso, subidas, descargas, errores y conflictos) y búsqueda por nombre.
- **El panel derecho** muestra el detalle de lo seleccionado: del proyecto (con «Ver actividad», que abre la vista Actividad filtrada a ese proyecto) o del archivo (Reintentar, Abrir, Mostrar en la carpeta, Ver en el CDE, Versiones).
