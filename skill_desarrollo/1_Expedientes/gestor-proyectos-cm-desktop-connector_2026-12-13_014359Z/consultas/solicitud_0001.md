---
version: "0001"
fecha: "2026-12-13"
---

# Solicitud · Gestor de proyectos de CM Desktop Connector (UI-87)

Versión del documento: 0001

## Petición del usuario (2026-12-12, hora local)

> «Este diseño no me convence, no parece un administrador. Hagámoslo como un software de Windows: arriba su Archivo, Opciones y demás; luego un cuerpo para verificar o información; y luego el cuerpo donde vamos a tener todo el árbol para poder gestionar. Aún tiene la clásica allí como un panel de gestión. Incluso cuando abro desde el icono no se abre: se abre el árbol y allí debo seleccionar Ajustes, y no debe pasar eso. Debe estar un gestor/panel. Te dejo un ejemplo que ayuda mucho, incluso en la actualización. Investiga y dame una sugerencia en UI-87.»

Adjuntos: captura de la página actual «Configuración de CM Desktop Connector → Proyectos» y captura de WizTree 4.31 como referencia.

## Modo autorizado

- **Prototipo** en la caja **UI-87** de `/1_DIAGRAMA_DESARROLLO/Componentes.drawio`. UI-87 es una CajaVacia creada por el usuario. Que pida la sugerencia «en UI-87» cuenta como autorización para llenar esa caja (skill_componente, apartado 1, excepción CajaVacia).
- **No** se autoriza desarrollo en el código del programa.

## Criterios de terminado

1. UI-87 muestra una propuesta interactiva con: menú de Windows, panel de información (estado, cuenta, carpeta, tamaños), árbol de gestión con columnas y un aviso de actualización.
2. Comparación «Hoy (medido)» frente a «Propuesta».
3. Los cinco estados (vacío, carga, error, deshabilitado y sin permisos), además de los de sincronización.
4. El comportamiento del icono de la bandeja queda definido: el clic izquierdo abre el gestor.
5. La versión del diagrama sube y `interfaz` lista UI-87 con su nueva medida.
