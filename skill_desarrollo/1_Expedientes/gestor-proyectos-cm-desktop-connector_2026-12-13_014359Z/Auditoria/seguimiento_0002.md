---
version: "0002"
fecha: "2026-12-13"
---

# Seguimiento · UI-87, versión 2

Versión del documento: 0002. Pedido: `consultas/solicitud_0002.md`.

| Hora (UTC) | Paso | Resultado |
|---|---|---|
| 05:12 | Prototipo `ejecuciones/interfaz_2026-12-13_051224Z/UI-87.html` (44 103 caracteres) | `node --check` sin errores |
| 05:15 | Prueba en Chromium (Playwright): árbol plegado, desplegar, panel de actividad, simular subida, error y reintento, recepción del CDE, «Detalles», clic derecho y «Liberar espacio», pausa, disco casi lleno y estados sin lista | Cero errores de JavaScript. Capturas en `ejecuciones/interfaz_2026-12-13_051224Z/capturas/` |
| 05:17 | Correcciones vistas en las capturas: texto del % descentrado, botones de la marca recortados, error que no contaba como pendiente, icono de error invisible, contador de transferencias con errores | Corregidas y probadas de nuevo |
| 05:17 | `interfaz` antes de escribir | Versión 545, 55 cajas; UI-87 en (3429, 6590), 1240×980 |
| 05:18 | `diagramas.py llenar-ui … UI-87 spec_UI-87.json --autorizado --ancho 1350 --alto 1190` | 200. **Versión 546, revisión 22295** |
| 05:19 | Comprobación (`interfaz` y `leer --xml-a`) | UI-87 en (3429, 6590), 1350×1190. La spec guardada (`cdeInterfaz`) es igual a la enviada. Siguen 55 cajas |

No se tocó el código del programa.
