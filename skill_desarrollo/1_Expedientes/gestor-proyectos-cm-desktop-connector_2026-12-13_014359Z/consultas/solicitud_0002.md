---
version: "0002"
fecha: "2026-12-13"
---

# Solicitud 0002 · Mejoras al prototipo UI-87

Pedido del usuario sobre la versión 1 de UI-87 (orden expresa de mejorar el prototipo en la misma caja):

1. Ver los archivos, no solo proyectos y subproyectos: por ejemplo, ver cuándo se sube un documento. Al pulsar un proyecto, el panel lateral derecho muestra sus opciones y su **actividad**.
2. Columnas más profesionales. «% del CDE» pasa a ser **% de sincronización**: lo que ya está al día en el equipo respecto al CDE (lo que falta sincronizar).
3. Quitar las columnas «Disponible» y «Estado».
4. Sincronizar, Pausar y Reanudar junto al logo y el nombre del programa.
5. Árbol plegado al abrir; el usuario despliega a su gusto.
6. «Carpeta»: un botón «Ir a la carpeta» en vez de la ruta.
7. «Libre en el disco»: una barra de medición de la capacidad del disco (ocupado y disponible).

## Decisiones tomadas en el prototipo

- La «Sincronización» cuenta como al día un archivo virtual cuya entrada coincide con el CDE aunque no esté descargado. Así 100 % significa «no falta nada por subir ni bajar» y no se confunde con lo descargado, que tiene su propia columna («En el equipo»).
- Columnas: Nombre · Sincronización · Tamaño · En el equipo · Pendiente · Modificado.
- El estado de cada proyecto pasa a un icono sobre la carpeta (al día, sincronizando, error, pausa, fuera de mi carpeta). La disponibilidad («Al abrir» o «Siempre») pasa a la pestaña «Detalles» y al clic derecho.
- Los archivos se ven en la pestaña «Actividad» del panel derecho, no en el árbol: el árbol sigue siendo de proyectos (913) para no mezclar la elección de proyectos con la navegación de archivos, que ya hace el Explorador.
- Medidor del disco al estilo de «Este equipo» del Explorador: lo que ocupa CM Desktop Connector, el resto ocupado y lo libre; se pone rojo por debajo del 10 % libre.
