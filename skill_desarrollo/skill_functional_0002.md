---
name: skill-functional
description: Evaluar, integrar y verificar en el CDE una aplicación «Fully Functional Frontend-Only Application with Pluggable API Adapter» (frontend completo que accede a los datos solo mediante un adaptador intercambiable). Activar cuando el usuario pida usar skill_functional, revisar si una aplicación cumple este patrón o reutilizar una aplicación de terceros con adaptadores (Mock, Rails).
version: "0002"
fecha: "2026-10-23"
idioma: es
---

# Aplicaciones frontend con adaptador de API intercambiable

Versión del documento: 0002

## 1. Qué es y cuándo se aplica

Una **Fully Functional Frontend-Only Application with Pluggable API Adapter** es una aplicación que funciona completa en el navegador (pantallas, navegación, validaciones, estados de carga, vacío y error) y que **nunca llama directamente a un servidor**. Pide los datos a un **contrato** (una interfaz con operaciones tipadas), y ese contrato lo cumplen **adaptadores enchufables**:

| Adaptador | Para qué |
|---|---|
| **Mock** (en memoria) | Desarrollar, hacer demos y probar sin servidor |
| **Local** (localStorage/IndexedDB), opcional | Prototipos persistentes o trabajo sin conexión |
| **Rails** | Operaciones reales contra CMProyectos (endpoints de un plugin, con permisos en Rails) |

Regla de oro: **ningún componente sabe de dónde vienen los datos**. Un `fetch('/api/…')` dentro de un componente rompe el patrón.

Se activa este skill cuando el usuario:
- pide expresamente usar `skill_functional`;
- quiere saber si una aplicación cumple el patrón;
- quiere reutilizar en el CDE una aplicación o librería frontend de terceros con adaptadores.

Este skill tiene su propia forma de trabajar: **primero montar y ver, después conectar**. No exige el expediente previo de `skill_desarrollo_NNNN.md` para la fase de montaje; el usuario decide cuándo pasar al método completo, por ejemplo para el adaptador Rails y los permisos. La auditoría con Playwright sigue siendo exclusiva de `skill_auditor_NNNN.md` y solo se ejecuta si el usuario la pide.

## 2. Fases de trabajo

1. **Evaluar** la aplicación con la lista del apartado 3 y explicar el resultado **antes de desarrollar**.
2. **Montar** la aplicación tal cual, con su adaptador Mock y sus ejemplos, en un módulo del CDE, para que el usuario vea cómo queda.
3. **Decidir con el usuario**: dónde se guardan los datos, ámbito (proyecto, subproyectos), permisos e idioma.
4. **Conectar**: contrato documentado, adaptador Rails, endpoints y permisos en Rails.
5. **Probar** éxitos, errores y permisos, y dejar el módulo listo para actualizarse.

No se pasa de una fase a la siguiente sin que el usuario lo indique.

## 3. Lista de comprobación

Cada punto se marca ✅ cumple, 🟡 parcial o ❌ no cumple, **con la evidencia** (fichero, línea, comando o resultado). Nunca se marca ✅ por suposición.

| # | Requisito | Cómo se comprueba |
|---|---|---|
| 1 | Se reutiliza el código fuente original y se respeta su licencia | §4.1 |
| 2 | El frontend compila y funciona sin el backend original | §4.2 |
| 3 | Las pantallas, estilos e interacciones originales se conservan | §4.3 |
| 4 | Existe un contrato de API documentado e independiente | §4.4 |
| 5 | El Mock Adapter permite probar las operaciones sin servidor | §4.5 |
| 6 | El Rails Adapter conecta operaciones reales con CMProyectos | §4.6 |
| 7 | Los permisos se verifican en Rails, no solo en el frontend | §4.7 |
| 8 | No quedan llamadas ocultas al backend original | §4.8 |
| 9 | Existen pruebas de operaciones exitosas, errores y permisos | §4.9 |
| 10 | El módulo puede actualizarse y mantenerse sin reescribirlo | §4.10 |

Además, comprobaciones propias del CDE (§5): aislamiento de estilos, política de seguridad (CSP), servicio de ficheros, registro del plugin, idioma y despliegue.

## 4. Cómo comprobar cada punto

### 4.1 Licencia y origen
- Leer `LICENSE` y `package.json` (`name`, `version`, `license`, `repository`).
- Licencias permisivas (MIT, Apache-2.0, BSD): se puede reutilizar y modificar conservando el aviso de copyright y la licencia. Licencias GPL/AGPL o sin licencia: **parar y consultar al usuario**.
- Registrar en el `README.md` del módulo: nombre, versión, autor, licencia, enlace y si se modificó algo.
- No borrar ni editar `LICENSE` ni los avisos de copyright.

### 4.2 Compila y funciona sin backend
- Comprobar que no hay código de servidor (solo `src/` de frontend, sin rutas ni base de datos).
- Instalar dependencias **sin ejecutar scripts de terceros**, en la carpeta de la aplicación:

  ```bash
  npm install --ignore-scripts --legacy-peer-deps --no-audit --no-fund
  ```

  - `--ignore-scripts`: paquetes como `lefthook` instalan ganchos de Git al instalarse y podrían cambiar los del repositorio del CDE (`core.hooksPath = .githooks`). Comprobar después que sigue igual.
  - `--legacy-peer-deps`: algunas versiones de npm (la 10.8.2 de este servidor) fallan con «Cannot read properties of null (reading 'edgesOut')» al resolver dependencias peer.
  - Las dependencias *peer* que no estén en `devDependencies` (p. ej. `react`, `react-dom`) no se instalan con esa opción: se ponen en el `package.json` **de nuestra compilación**, no en el del autor.
- Compilar y anotar tamaños y avisos (`npx vite build` o el script de la aplicación). Un aviso de `eval` de una dependencia se anota para §5.2.

### 4.3 Pantallas, estilos e interacciones conservados
- No reescribir componentes. Montar la aplicación original (su demo o su componente) y comparar con la demo publicada por el autor.
- Los cambios de aspecto se hacen con las variables CSS o las opciones de tema que exponga la librería, no editando sus estilos.
- Cualquier cambio inevitable en el código original (idioma, por ejemplo) se hace como **parche mínimo, aislado y documentado**, fácil de reaplicar al actualizar.

### 4.4 Contrato de API documentado e independiente
- Localizar el tipo o interfaz del adaptador (la definición que deben cumplir todos los adaptadores) y listar:
  - operaciones **obligatorias** y **opcionales** (las opcionales deben ocultar su botón si el adaptador no las implementa);
  - formato de entrada y salida de cada una;
  - errores tipados (por ejemplo: acceso denegado, no encontrado, conflicto, dato inválido, operación no soportada, cancelada).
- Documentar en español, en el módulo, el contrato y su traducción a endpoints JSON de Rails (método, ruta, parámetros, respuesta, código HTTP de cada error).
- El contrato no depende de ningún backend: si una operación solo tiene sentido para un proveedor concreto, no forma parte del contrato común.

### 4.5 Mock Adapter
- Debe existir un adaptador en memoria que implemente **todas** las operaciones del contrato, incluidas las opcionales.
- Debe poder sembrarse con datos de ejemplo y simular errores (acceso denegado, no encontrado, conflicto).
- Debe elegirse por configuración, sin cambiar el código de las pantallas.

### 4.6 Rails Adapter
- Adaptador en TypeScript que cumple el contrato llamando a endpoints de un plugin del CDE (`/projects/:project_id/<modulo>/…`).
- Envía la sesión y el token CSRF del CDE; no guarda credenciales en el navegador.
- Traduce cada respuesta HTTP al error tipado del contrato (403 → acceso denegado, 404 → no encontrado, 409 → conflicto, 422 → dato inválido…).
- Si la aplicación descarga o muestra ficheros, usa URLs firmadas o rutas del propio CDE protegidas por permisos.

### 4.7 Permisos en Rails
- Cada endpoint exige sesión y el permiso del módulo **en ese proyecto** (`before_action :authorize` con el permiso declarado en `engine.rb`).
- El frontend puede ocultar botones, pero **la decisión la toma Rails**: probar cada operación con un usuario sin permiso y esperar 403.
- Validar en el servidor rutas y nombres (sin `..`, sin salir de la carpeta del proyecto), tamaños, tipos y cuotas.
- Respetar la gobernanza del CDE: cada proyecto ve lo suyo; lo compartido con subproyectos solo si se decide expresamente.

### 4.8 Sin llamadas ocultas
Revisar el código fuente y el compilado:

```bash
# En el código: peticiones fuera de los adaptadores
grep -rnE "fetch\(|XMLHttpRequest|axios|new WebSocket|EventSource|navigator\.sendBeacon|https?://" src \
  --include=*.ts --include=*.tsx | grep -v "^src/adapters/"
```

```python
# En el compilado: dominios que aparecen (ejecutar con python3 -I)
import re, collections, glob
for f in glob.glob("dist/assets/*"):
    t = open(f, encoding="utf-8", errors="ignore").read()
    print(f, collections.Counter(re.findall(r'https?://([a-zA-Z0-9.-]+\.[a-z]{2,})', t)).most_common(15))
```

- Distinguir peticiones reales (fuentes, CDN, analítica, telemetría, `import()` remotos) de cadenas inofensivas (espacios de nombres XML de Office/SVG, enlaces de mensajes de error).
- Un `fetch(url)` fuera de los adaptadores solo es aceptable si la URL la proporciona el propio adaptador (por ejemplo, un recurso firmado).
- Revisar el `index.html` (fuentes de Google, scripts externos, metadatos de la web del autor).
- Retirar configuraciones del autor que no son de la aplicación: `.mcp.json`, `.codex/`, `.factory/`, `.grok/`, `.cursor/`, etc. Pueden apuntar a servidores privados del autor.

### 4.9 Pruebas
- Ejecutar las pruebas de la propia librería si existen (`npm test` / `vitest`) y anotar el resultado.
- Pruebas del contrato que se ejecutan **contra el Mock y contra el Rails Adapter** con los mismos casos: cada operación del contrato (leer, crear, modificar, borrar y las específicas de la aplicación).
- Pruebas de **errores**: no encontrado, conflicto, nombre inválido, servidor caído.
- Pruebas de **permisos** en Rails: con permiso (200), sin permiso (403), sin sesión (redirección a inicio de sesión), otro proyecto (404/403).
- Desde consola, una petición completa por la pila Rails necesita la cabecera `Host` (`Rack::MockRequest.env_for(url, "HTTP_HOST" => Setting.host_name, "HTTPS" => "on")`); sin ella responde 400 «Invalid host_name configuration».
- Lo que cambie datos se prueba dentro de una transacción que se deshace.

### 4.10 Mantenible y actualizable
- **Separar** el código del autor de lo nuestro:
  - `plugins/<aplicacion>/`: el original, sin modificar (salvo parches documentados);
  - `plugins/<modulo>/frontend/`: nuestra compilación (`package.json`, `vite.config.ts`, entrada, adaptador Rails);
  - `plugins/<modulo>/`: el plugin Rails (engine, controlador, vistas, rutas, traducciones).
- Actualizar = sustituir `plugins/<aplicacion>/` por la versión nueva, reaplicar parches, recompilar y repetir esta lista.
- Versionar el compilado (`frontend/dist`) para que la actualización de los clientes no necesite compilar; no versionar `node_modules` (añadir al `.gitignore`).
- Registrar en el `README.md` del módulo cómo instalar, compilar y actualizar.

## 5. Comprobaciones propias del CDE

### 5.1 Aislamiento de estilos
- Si la aplicación trae estilos globales (reinicio de Tailwind, reglas sobre `body`, `html`, `*`), **no se inyecta en la página del CDE**: desajustaría la cabecera y el menú. Se monta en un **iframe** servido por el plugin, o se compila sin el reinicio global y con estilos acotados a su contenedor.
- Comprobar que el resto del CDE no cambia: misma cabecera, menú y tipografía en otras páginas.

### 5.2 Política de seguridad (CSP)
- La CSP del CDE (`config/initializers/secure_headers.rb`) solo admite el propio sitio en `connect-src`, `media-src` y `script-src`.
- Si la aplicación usa `blob:` o `data:` (vistas previas, datos de ejemplo) o alguna dependencia usa `eval`, se amplía **solo en su página**, como hacen otros plugins:

  ```ruby
  append_content_security_policy_directives(
    script_src: %w['self' 'unsafe-eval'],   # solo si una dependencia usa eval
    connect_src: %w['self' blob: data:],
    media_src: %w['self' blob: data:],
    worker_src: %w['self' blob:],
    img_src: %w['self' blob: data:]
  )
  ```

- Anotar cada ampliación y su motivo; revisar si `unsafe-eval` puede evitarse en la versión final.
- La página del iframe debe responder con `frame-ancestors 'self'`.

### 5.3 Servir los ficheros compilados
- Si la aplicación se sirve desde el plugin (por ejemplo `index.html` y `assets/*` de `frontend/dist`), todas esas acciones llevan `before_action :authorize`: **sin sesión o sin permiso no se sirve nada**.
- Rutas con `format: false` y restricción del nombre (`[A-Za-z0-9._-]+`), comprobando que la ruta real queda dentro de la carpeta (`File.realpath`).
- Rails responde 500 al servir JavaScript a un GET que no es AJAX (`verify_same_origin_request`): en la acción que sirve ficheros, `skip_after_action :verify_same_origin_request, only: <accion>`.
- Tipos MIME explícitos y caché larga para ficheros con huella.

### 5.4 Registro del plugin y menú
- `engine.rb` con `include OpenProject::Plugins::ActsAsOpEngine`, `project_module` con sus permisos (acciones del controlador) y `menu :project_menu` con `icon:` (nombre de un octicon) y `caption:` traducido.
- Añadir la gema a `Gemfile.plugins` (no a `Gemfile.custom`) y ejecutar `openproject run bundle install`; revisar que `Gemfile.lock` solo suma el plugin.
- Traducciones mínimas: `label_<modulo>`, `project_module_<modulo>`, `permission_<permiso>`.
- El módulo solo aparece en los proyectos donde se activa (Configuración → Módulos).

### 5.5 Idioma
- Comprobar si la librería permite cambiar sus textos (props, diccionario, i18n). Si los admite, usar esa vía.
- Si están fijos en el código, **traducir al compilar sin modificar los ficheros del autor**: un complemento del empaquetador (p. ej. Vite, `enforce: 'pre'`) que, solo en los ficheros de la librería, sustituye:
  - textos exactos (entre comillas o texto JSX), **nunca en comparaciones** (`=== 'Delete'` puede ser una tecla);
  - fragmentos exactos para plantillas con variables y plurales (`${n} items`), con el fichero de cada uno;
  - reglas generales (fechas con `toLocale…('es-ES')`, coma decimal).
- El diccionario vive en nuestra compilación y el complemento **avisa de cada texto o fragmento que ya no aparece**: es la lista que revisar al actualizar la librería.
- Ordenar los fragmentos de más largo a más corto cuando uno contiene a otro (el corto «roba» el trozo al largo).
- Antes de aplicar, buscar si algún texto se usa también como valor de la lógica (`setModo('Edit')` / `modo === 'Edit'`).
- Verificar con Playwright: barrido del texto visible y de `aria-label`/`title`/`placeholder` buscando palabras del idioma original, más una prueba de las acciones principales con la interfaz traducida. Revisar a ojo los contadores («2 of 2», plurales «1 seleccionado»): el barrido no los detecta todos.
- Si nuestro CSS se apoya en un `aria-label` de la librería, actualizar el selector al texto traducido.

### 5.6 Despliegue en producción
- Ficheros del producto con propietario `openproject` (o con ACL que dé `rwx` a `openproject`); nunca crear con `sudo` dentro del CDE sin devolver la propiedad.
- Comprobar antes de recargar: `rails runner` con `Rails.application.eager_load!`, permiso registrado, rutas reconocidas y compilado presente.
- Precompilar solo plugins si hay CSS/JS de Sprockets: `openproject run env RECOMPILE_ANGULAR_ASSETS=false RECOMPILE_RAILS_ASSETS=true rake assets:precompile` (Angular intacto: `public/assets/frontend` con el mismo número de ficheros).
- Recargar con `kill -USR2` al proceso `puma 6.6.0 (tcp://127.0.0.1:6000)` (no al MainPID del servicio) y reiniciar `openproject-worker-1`; esperar `/login` 200.
- Comprobar por HTTP: sin sesión → redirección; con permiso → 200 en página, iframe, JS y CSS; intento de `../` → 404.

## 6. Informe al usuario

Al evaluar o terminar una fase, entregar:
1. Qué es la aplicación (nombre, versión, licencia, tecnología, tamaño).
2. La tabla de los 10 puntos con ✅/🟡/❌, evidencia y qué haría para cumplirlos.
3. Las comprobaciones del CDE (§5) que apliquen.
4. Las decisiones pendientes del usuario (dónde se guardan los datos, ámbito, permisos, idioma).
5. Qué se ha probado de verdad y qué no (por ejemplo, «no visto en navegador»).

No se declara cumplido un punto sin evidencia, ni «funciona» sin haberlo comprobado.
