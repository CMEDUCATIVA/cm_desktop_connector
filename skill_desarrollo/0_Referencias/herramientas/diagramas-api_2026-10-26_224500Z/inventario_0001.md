---
version: "0001"
fecha: "2026-10-26"
---
# Inventario · API de diagramas (draw.io / Interactiva)

Versión del documento: 0001

| Elemento | Valor |
|---|---|
| Servicio | API de diagramas del CDE, proyecto 1-CMEDUCATIVA (`https://cmproyectos.cmeducativa.es/projects/cmeducativa/almacenamiento/diagramas`) |
| Documentación | [api_diagramas_0001.md](api_diagramas_0001.md) |
| Catálogo de la Interfaz | [interfaz_catalogo_0001.json](interfaz_catalogo_0001.json) (catálogo versión 1: 13 componentes), descargado el 2026-10-26 |
| Cliente | [scripts/diagramas.py](scripts/diagramas.py) (Python 3.14 en `C:/Python314/python.exe`, solo biblioteca estándar) |
| Credencial | Sección «API de diagramas» de `0_Referencias/acceso.md`, pasada a la variable `DIAGRAMAS_API_TOKEN` sin imprimirla |
| Diagrama de componentes | `/1_DIAGRAMA_DESARROLLO/Componentes.drawio`: versión 2, revisión 5077, una caja `UI-1` (CajaVacia) a 2026-10-26 22:40 UTC |
| Comprobado | 2026-10-26: `listar`, `interfaz` y `catalogo` responden 200 |

Para comprobar el acceso sin escribir nada:

```text
python -I diagramas.py interfaz /1_DIAGRAMA_DESARROLLO/Componentes.drawio
```

Si el catálogo de la Interfaz cambia de versión, descargarlo de nuevo con `diagramas.py catalogo --a`, versionarlo como `interfaz_catalogo_0002.json` y actualizar este inventario a `inventario_0002.md`.
