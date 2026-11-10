---
version: "0004"
fecha: "2026-11-10"
---
# Seguimiento 0004 — Conectar el Almacenamiento con cm_desktop_connector

Versión del documento: 0004

| Fecha UTC | Paso | Resultado | Siguiente decisión |
|---|---|---|---|
| 2026-11-10 02:00 | Revisión de `D:\cm_desktop_connector` | Cliente de escritorio de Nextcloud 35.0.50, sin Git y sin cambios propios | Inventariar lo que espera del servidor |
| 02:05 | Clon de solo lectura de `cmproyectosbim` (`main`, `a6a6124`) solo con `plugins/almacenamiento` | Leídos: README, rutas, `Nodo`, `Acceso`, `Cuota`, `Rutas`, `Arbol`, `TamanosDeCarpetas` y la conexión de diagramas | — |
| 02:08 | Página `almacenamiento/conexion` | No está en GitHub (ni ruta ni ramas). En producción responde 302 (existe); una ruta inventada da 404. | Leerla en producción |
| 02:10 | `rails runner` de solo lectura en producción (`server-scripts/almacenamiento_conexion_leer.rb`) | **Bloqueado** por los permisos de la sesión. No se reintentó ni se buscó otra vía. | Pedir al usuario el contenido o la autorización |
| 02:20 | Memoria RAG: 5 consultas `mix` | `op_cmproyectos`; token personal y Basic confirmados; sin conocimiento de escritorio ni de `conexion` | `informe_rag_0001.md` |
| 02:40 | Inventario del cliente (agente) y comprobación de dos puntos en el código | Campos obligatorios por entrada (`discovery.cpp:849`); sondeo del `etag` de la raíz (`folder.cpp:431`); servidor fijo (`NEXTCLOUD.cmake:82-83`) | — |
| 02:45 | Rutas al estilo Nextcloud en producción | Todas dan 404: no hay choque | Montarlas bajo `almacenamiento/escritorio/` |
| 02:50 | Hipótesis «`id` estable al mover» | Confirmada: `Arbol#reubicar` hace `update!` del mismo nodo | `oc:id` = id del nodo |
| 03:00 | `informe_0001.md` y `solucion_0001.md` (hoy en la versión 0002) | Propuesta A: pasarela compatible con Nextcloud dentro del Almacenamiento, en 6 fases | Esperar las 6 decisiones del usuario. **Sin desarrollo:** el encargo es solo de análisis. |
| 2026-11-10 ~03:15 | El usuario da el acceso SSH a producción (192.168.1.50); lectura con la credencial cifrada de `cde.ps1` | Encontrada sin commit la «API del Almacenamiento para la IA» (UI-64): página `conexion`, `almacenamiento/archivos/…` con token y permiso nuevo `almacenamiento_usar_api`. Producción: 40 modificados y 11 nuevos sin commit; `desplegar.sh:269` hace `checkout -- .` | Informe → 0002 y solución → 0002 (reutilizar la autenticación y los servicios de UI-64; MOVE síncrono con `Arbol`; decisiones 6 y 7). Avisar al usuario del riesgo de perder los cambios. |
| 2026-11-10 ~03:40 | El usuario decide: reutilizar el cliente como «CM Desktop Connector» para cualquier servidor como el nuestro | Revisión de la marca en el cliente: `NEXTCLOUD.cmake`, GUID en `CMakeLists.txt:35-50`, 3 textos visibles, URL de nextcloud.com, `theme/`, flujo de Windows en Actions. Comprobado: una 301 de `status.php` cambia la base (`networkjobs.cpp:650-656`). | Solución → 0003 (apartado 3.7 reescrito; fase 5; decisión 5) |
| 2026-11-10 ~03:55 | El usuario decide el recorrido: instalar, URL, usuario y contraseña | Asistente comprobado: ServerStep, BasicAuthStep, SyncOptionsStep (`accountwizardcontroller.h:105-110`); el modo Basic guarda la contraseña real y la envía en cada petición, sin cambiarla por token | Solución → 0004, apartado 3.3: primero Basic con la contraseña del CDE; después el cambio a token por equipo |
| 2026-11-10 ~04:15 | Preocupación del usuario: los tokens se perdían al rehacer el servidor | Producción: `HashedToken` = SHA256(token + secret_key_base); la clave está en `/etc/openproject` (solo root, no leída); la copia diaria no la incluye. Cliente: con token rechazado pide entrar y conserva lo local; protege ante un servidor vacío y ante una huella de datos distinta. | Solución → 0005, apartado 3.3 ter: tabla propia de equipos (independiente de la clave), reentrada sin perder nada, huella de datos y guardar la SECRET_KEY_BASE |
