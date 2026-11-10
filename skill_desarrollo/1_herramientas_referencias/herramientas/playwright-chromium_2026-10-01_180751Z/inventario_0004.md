---
version: "0004"
fecha: "2026-10-01"
herramienta: "Playwright y Chromium"
---

# Inventario de Playwright y Chromium

Versión del documento: 0004

- Playwright: 1.61.1.
- Paquete existente: `/home/vinfrancis/.npm/_npx/e41f203b7505f1fb/node_modules/playwright`.
- Chromium: revisión 1228.
- Ejecutable existente: `/home/vinfrancis/.cache/ms-playwright/chromium-1228/chrome-linux64/chrome`.
- Caché existente: `/home/vinfrancis/.cache/ms-playwright`.
- Primera comprobación registrada: 2026-10-01 18:07:51 UTC.
- Los binarios no se duplican aquí porque ya están administrados por la caché de Playwright.
- Las nuevas instalaciones controladas deben usar `instalacion/` como destino cuando Playwright permita configurar `PLAYWRIGHT_BROWSERS_PATH`.

## Instalación accesible para openproject, comprobada 2026-10-03

Se reutiliza la caché existente, sin instalar binarios: Playwright 1.62.1 en `/home/openproject/.npm/_npx/e41f203b7505f1fb/node_modules/playwright`; Chromium revisión1234 en `/home/openproject/.cache/ms-playwright/chromium-1234/chrome-linux64/chrome`. La instalación anterior bajo vinfrancis permanece sin cambios. Ejecuciones nuevas en auditorias/toolbar-estimaciones_2026-10-03/. No conservar cookies ni estados de sesión: sesión temporal eliminada en ensure del ejecutor Rails.


## Auditoría de contexto y audio IA (2026-10-05)

[ia-contexto-audio_2026-10-05_170009Z](auditorias/ia-contexto-audio_2026-10-05_170009Z/resultado_0001.md): render/compilación, límites de acceso e identidad, solicitudes al servicio real y navegador en escritorio/móvil. Guiones en la carpeta del recorrido; sin nueva instalación. Dispositivo sintético para audio, sin envío a modelos ni cambios de configuración. Sesiones temporales borradas; diagnósticos y capturas ignorados por Git.


Auditoría de cortinilla independiente: ia-panel-independiente_2026-10-05_204310Z; render Rails, navegador real autenticado, navegación Turbo con conservación de identidad DOM, borrador y agente, simulación controlada de respuesta tardía y audio. Sin proveedores ni datos de negocio. Sesión temporal eliminada.
