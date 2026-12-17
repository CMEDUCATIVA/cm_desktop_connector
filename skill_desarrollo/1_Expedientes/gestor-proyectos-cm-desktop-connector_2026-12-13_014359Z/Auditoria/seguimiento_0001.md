---
version: "0001"
fecha: "2026-12-13"
---

# Seguimiento · Gestor de proyectos de CM Desktop Connector (UI-87)

Versión del documento: 0001

| Hora (UTC) | Paso | Resultado |
|---|---|---|
| 01:44 | Lectura de `Componentes.drawio` (`interfaz`, `leer`) | Versión 544, revisión 22277, 55 cajas. UI-87 es una CajaVacia de 280×123 en (3529, 6650) |
| 01:45 | Investigación: UI-66, UI-68 y UI-69; código (`owncloudgui.cpp`, `projectssettings.cpp`, `NEXTCLOUD.cmake`) | Ver `consultas/informe_0001.md` |
| 01:46 | RAG: `/estado` y 2 consultas `/buscar` | Contexto vacío. Ver `consultas/informe_rag_0001.md` |
| 01:47 | Prototipo `UI-87.html` probado en Chromium (Playwright) | Cero errores de JavaScript. Capturas en `ejecuciones/interfaz_2026-12-13_014359Z/capturas/` |
| 01:49 | `diagramas.py llenar-ui … UI-87 spec_UI-87.json --autorizado --ancho 1240 --alto 980` | 200. **Versión 545, revisión 22280.** UI-87 queda en 1240×980, en la misma posición |
| 01:50 | Comprobación | `interfaz` lista UI-87 con la medida nueva. La spec guardada es igual a la enviada. Sin formas añadidas ni quitadas |

## Caja Interactiva llenada

| Ruta | Caja | Versión | Revisión | Vista web |
|---|---|---|---|---|
| `/1_DIAGRAMA_DESARROLLO/Componentes.drawio` | UI-87 (CajaVacia → Html) | 545 | 22280 | https://cmproyectos.cmeducativa.es/projects/cmeducativa/almacenamiento/diagrama?ruta=%2F1_DIAGRAMA_DESARROLLO%2FComponentes.drawio |

## Notas

- Al intentar leer `Componentes.drawio` desde la carpeta sincronizada (`C:\Users\Administrador\CMDesktopConnector\…`), Windows respondió «La operación de nube no es válida», tanto con un proceso con permisos de administrador como al fijarlo con `attrib +P` (se esperaron 90 s). La fijación se deshizo. Queda pendiente investigar si el cliente descarga los archivos al abrirlos.
- No se tocó el código del programa.
