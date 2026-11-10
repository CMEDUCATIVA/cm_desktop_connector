---
version: "0007"
fecha: "2026-10-26"
---

# Rutas existentes de herramientas

Versión del documento: 0007

La auditoría vigente usa exclusivamente Playwright y solo cuando el usuario pide expresamente ejecutar el skill auditor. Ruby y Rails son herramientas de desarrollo y diagnóstico, no modalidades de auditoría. Angular no se ofrece como herramienta de auditoría; los inventarios y evidencias anteriores son históricos y no autorizan su ejecución.

Instalaciones verificadas en esta máquina. Comprobar existencia y versión antes de usar; si cambian, actualizar este catálogo y el inventario. Las rutas son de esta instalación, no requisitos portables. No reinstalar por rutina ni copiar los binarios a cada expediente.

| Herramienta | Instalación existente | Inventario |
|---|---|---|
| Playwright1.61.1 | /home/vinfrancis/.npm/_npx/e41f203b7505f1fb/node_modules/playwright | [Playwright](playwright-chromium_2026-10-01_180751Z/inventario_0001.md) |
| Chromium1228 | /home/vinfrancis/.cache/ms-playwright/chromium-1228/chrome-linux64/chrome | Mismo inventario |
| Chromium headless1228 | /home/vinfrancis/.cache/ms-playwright/chromium_headless_shell-1228/chrome-headless-shell-linux64/chrome-headless-shell | Mismo inventario; binario distinto del navegador completo |
| Ruby3.4.4 | /opt/openproject/vendor/ruby-3.4.4/bin/ruby | [Rails](rails-runner_2026-10-06_061518Z/inventario_0001.md) |
| Rails8.0.2 | /opt/openproject/vendor/bundle/ruby/3.4.0/gems/railties-8.0.2/exe/rails | Mismo inventario; usar bundle del proyecto |

0_Referencias/herramientas mantiene catálogo/inventarios/scripts reutilizables. Resultados, capturas y guiones específicos van en el expediente/Auditoria/ejecuciones. Las auditorías históricas sin expediente se retiraron por solicitud de limpieza del usuario el2026-10-06; las ejecuciones vigentes permanecen en sus expedientes.

Herramienta de investigación de Sara, distinta de una auditoría de aplicación: [MCP Navegador play 0.0.83](playwright-mcp_2026-10-07_024422Z/inventario_0002.md), instalada en /usr/lib/node_modules/@playwright/mcp y gestionada por openproject-ia-playwright-mcp.service.


Herramientas Windows comprobadas para Cmcoordinator: Python3.14 C:/Python314/python.exe; runtime IFC dedicado en LocalAppData/Cmcoordinator/Runtime/Scripts/python.exe, IfcOpenShell0.9.0.post1 ([inventario](ifcopenshell-win_2026-10-16/inventario_0001.md)); ISCC6 instalado en C:/Program Files (x86)/Inno Setup 6/ISCC.exe. Se reutilizó ISCC, sin reinstalar; exportador IFC usa entorno aislado, no fuente descargada. NodoNode24.11 C:/Program Files/nodejs/node.exe y SDKdotnet10.0.203 existentes. Rutas Linux previas son histórico de otro entorno; no se usaron para esta implementación.

ERP DEV (192.168.1.62), verificado el 2026-10-19: Playwright 1.62.1 en `/home/openproject/.npm/_npx/e41f203b7505f1fb/node_modules/playwright` y Chromium 1234 en `/home/vinfrancis/.cache/ms-playwright/chromium-1234/chrome-linux64/chrome`. Se usaron para el expediente del inspector IFC. [Inventario ERP DEV](playwright-erp-dev_2026-10-19/inventario_0001.md). Las rutas Playwright/Chromium 1228 de la tabla anterior pertenecen a otro entorno y no se deben usar en ERP DEV.

Windows (esta máquina), verificado el 2026-10-26:

- **Playwright:** `playwright-core` 1.63.0 en `%LOCALAPPDATA%/npm-cache/_npx/e41f203b7505f1fb/node_modules`, que se pasa por `NODE_PATH`.
- **Navegador:** Chrome del sistema, `C:/Program Files/Google/Chrome/Application/chrome.exe`, sin ventana.
- Se usaron en los expedientes de reglas de acceso y del catálogo de componentes.

Herramientas de `skill_componente`:

| Herramienta | Uso | Inventario |
|---|---|---|
| API de diagramas (draw.io / Interactiva) | Cliente `scripts/diagramas.py`, documentación y catálogo de la Interfaz | [diagramas-api](diagramas-api_2026-10-26_224500Z/inventario_0001.md) |
| Verificación de componentes de referencia | Sitemaps, índices, HTTP, demos en Chrome y generación del Anexo B del skill | [verificar-enlaces-componentes](verificar-enlaces-componentes_2026-10-26_222636Z/inventario_0001.md) |
