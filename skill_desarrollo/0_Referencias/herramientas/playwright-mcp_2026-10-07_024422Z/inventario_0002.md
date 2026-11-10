---
version: "0002"
fecha: "2026-10-07"
---

# MCP Navegador play: instalación del servidor

Versión del documento: 0002

Instalación administrada por systemd y el instalador root endurecido /usr/local/sbin/openproject-ia-playwright, originado en deploy/native/instalar-playwright.sh. La aplicación solo escribe la solicitud; el vigilante .path dispara instalación.

- @playwright/mcp 0.0.83: /usr/lib/node_modules/@playwright/mcp.
- Ejecutable: /usr/bin/playwright-mcp.
- Node del sistema:20.20.2; el Node propio de la aplicación permanece22.17.0.
- Chromium del paquete: revisión1247, navegador y headless-shell en /var/lib/openproject-ia-playwright/browsers; no duplicar estos binarios en expedientes.
- Servicio:openproject-ia-playwright-mcp.service; loopback127.0.0.1:8931/mcp, usuario openproject, headless y --isolated.
- Estado global:/var/lib/openproject-ia-playwright/estado.json.
- Instalación compartida; activación por raíz/agente en CapabilitySetting, id playwright.

La instalación de auditoría Playwright1.61.1/Chromium1228 existente sigue siendo una versión distinta, no una copia duplicada de este paquete. Las pruebas de instalación y uso pertenecen al expediente catalogo-crear-con-ia_2026-10-07_005418Z; no crear auditorias bajo la herramienta.

Investigación por chat: salida MCP en /var/lib/openproject-ia-playwright/artifacts, permisos 0700/openproject; --file-paths absolute. Las referencias se guardan en la base de datos del chat y las imágenes/descargas devueltas se copian al uploader de la aplicación; el original importado se retira tras confirmar la transacción. Evidencias y pruebas en 1_Expedientes/ia-investigacion-por-chat_2026-10-07_030201Z, sin crear otro expediente debajo de la herramienta.
