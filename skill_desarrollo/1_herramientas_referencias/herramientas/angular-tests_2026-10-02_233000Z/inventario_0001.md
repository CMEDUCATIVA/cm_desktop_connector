---
version: "0001"
fecha: "2026-10-02"
---

# Configuración de pruebas Angular focalizadas

Versión del documento: 0001

Usa Angular CLI 17 y Karma existentes en `frontend/node_modules`, sin instalar dependencias. `tsconfig.whatsapp.json` hereda la configuración del producto y limita las pruebas al servicio WhatsApp, excluyendo los specs React que requieren dependencias no presentes en esta instalación. Se incluyen las declaraciones globales del producto. Se deshabilita temporalmente la caché en angular.json para ejecutar con la identidad que tiene acceso al navegador; se restaura después el archivo byte por byte. Esta configuración no modifica dependencias ni deja cambios en angular.json. Chromium se usa desde la instalación existente documentada en el inventario Playwright. No contiene credenciales.
