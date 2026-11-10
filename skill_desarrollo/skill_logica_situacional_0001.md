---
name: skill-logica-situacional
description: Investigar, probar con Playwright y graficar en una caja UI de Componentes.drawio la lógica que el usuario necesite entender (cómo funciona un módulo o un flujo), separada en lógicas numeradas — gris bien, rojo error medido, azul propuesta por aprobar — cada una con cómo está, el problema y la propuesta, y la simulación del componente tal como está (y, en rojo y azul, como quedaría), por rol, en dos cuerpos con pestañas. Mantiene la caja versionada y pasa una lógica a gris cuando el usuario aprueba su propuesta y se soluciona.
version: "0001"
fecha: "2026-10-29"
idioma: es
---

# Lógica situacional: investigar, probar y graficar

Versión del documento: 0001

Una **lógica situacional** es la explicación, probada, de cómo se comporta una parte del sistema en cada situación: qué pasa cuando alguien carga, lee, sube, abre, no tiene permiso, se le corta la sesión… Se entrega como una **caja UI** interactiva en el diagrama de componentes, para que el usuario la revise, la pruebe por su cuenta y apruebe soluciones.

Referencias de formato: **UI-39** (adjuntos del paquete y Almacenamiento), el formato vigente: lógicas rojas y azules en **dos cuerpos con pestañas** (Explicación y Simulación, apartado 4.2). UI-35 y UI-38 son del formato anterior (tres filas, sin simulación).

## 0. Las reglas que no se negocian

1. **Nada en gris sin comprobar.** Gris es «funciona así»: medido con Playwright o, si no se puede medir, leído en el código **y dicho** en su evidencia.
2. **Nada en rojo sin medir.** Rojo es un error medido en el navegador o en los registros, con su cifra. Una sospecha sin medir es una nota o una propuesta azul, no un rojo.
3. **Todo rojo lleva su propuesta.** Ante un problema se propone. Una mejora sin error previo es azul.
4. **Cada fila lleva su referencia de código**, para que la IA (o quien lo revise) vaya directa al sitio:
   - en «Cómo está», dónde vive ese comportamiento;
   - en «Problema», dónde está la causa;
   - en «Propuesta», qué ficheros y líneas se tocarían.

   El formato es `ruta:línea` o `ruta:desde-hasta`, relativo a la raíz del repositorio, con el nombre del símbolo en su descripción, porque las líneas se mueven y el nombre se encuentra con `rg`. **El número de línea es obligatorio.** `construir.py` cuenta las líneas de cada fichero referenciado y la caja enseña «líneas 29–34 de 95».
   `construir.py` rechaza:
   - una fila sin referencias;
   - una referencia sin línea;
   - un fichero que no existe;
   - una línea fuera del fichero.

   En la propuesta, un fichero que aún no existe se escribe sin línea y se marca «(nuevo)».
5. **No se toca lo ajeno.** Se crean cajas nuevas. Solo se actualiza la caja propia de esa lógica, y solo con la regla del apartado 7. Nunca otras cajas, diagramas ni formas.
6. **Nunca se imprimen credenciales** (apartado 3).
7. **La simulación es fiel o no es.** Copia el componente real medido, no uno parecido; los textos de «Cómo está» son literales de lo medido, y nada se inventa (un mensaje que el producto no da no aparece). Si el proyecto ya tiene un componente para eso, la propuesta lo reutiliza (apartado 4.2).

## 1. Cuándo se usa y qué autoriza

Se usa cuando el usuario pide la lógica situacional de algo, por ejemplo: «hazme la lógica situacional de la subida de archivos», «quiero entender cómo funciona X, grafícalo como UI-38» o «revisa la lógica de UI-n».

Pedir este skill **autoriza**:

- investigar código, registros y RAG;
- ejecutar la auditoría Playwright de `skill_auditor_0012.md`. Esa auditoría forma parte del skill: la orden del usuario de usarlo cuenta como la orden expresa que exige el auditor;
- crear datos de prueba propios en un proyecto de prueba y retirarlos;
- crear **una caja nueva** en el diagrama y actualizar **esa misma** caja mientras dure el encargo.

**No autoriza:**

- corregir el producto. Eso pasa al aprobar una propuesta (apartado 7), con `skill_desarrollo_0013.md`;
- desplegar: el precompilado, las migraciones y los reinicios son del usuario. Excepción: el explorador de Almacenamiento, cuyo `dist/` es del usuario de la sesión desde el 2026-10-29. Aun así, se avisa antes;
- tocar cajas ajenas;
- modificar datos de clientes;
- enviar mensajes a otras sesiones.

La instrucción vigente del usuario prevalece sobre este documento.

## 2. Qué reutiliza de los otros skills

No se repiten aquí. Se leen las partes indicadas cuando toca:

| Skill o fuente | Qué se toma | Cuándo |
|---|---|---|
| `skill_auditor_0012.md` | Versionado de documentos, expediente, puerta de investigación, RAG, Playwright, evidencias, seguimiento por hallazgo, cierre y fichas | Siempre: es la parte de prueba |
| `skill_componente_0002.md` | Regla de no reemplazo, §6 (caja UI-n) y §6.1 (ajuste al contenido y adaptable: 360/768/1280) | Al construir y publicar la caja |
| `skill_desarrollo_0013.md` | Todo el procedimiento | Solo cuando el usuario aprueba una propuesta |
| `0_Referencias/contexto_previo_0001.md` | Matriz de contexto: arquitectura, permisos, árbol de proyectos | En la investigación |
| `0_Referencias/preparar_fichas_rag_0003.md` | Cómo preparar las fichas | En el cierre |
| `0_Referencias/herramientas/rutas_0005.md` | Rutas comprobadas de Playwright, Chromium, Ruby y Rails | Antes de ejecutar |
| `0_Referencias/herramientas/logica-situacional_2026-10-29_022625Z/` | **La herramienta de este skill** (apartado 4) | Para construir y publicar |

## 3. Accesos (`0_Referencias/acceso.md`, privado y fuera de Git)

`acceso.md` es la única fuente de accesos. Se lee por secciones y **nunca se muestra ni se copia** su contenido a guiones, expedientes, fichas ni mensajes.

| Sección | Para qué |
|---|---|
| «RAG de desarrollo» | La consulta al RAG: usuario `apikey`, línea `Token:` |
| «Aplicación: acceso proporcionado por el usuario» | Entrar como el usuario, solo si él lo indica. Lo normal son las personas de prueba |
| «Acceso sudo local» | Qué se puede hacer con `sudo` en esta máquina |
| «Publicación» | Solo para publicar en GitHub, y solo si el usuario lo pide |

**Leer el token sin enseñarlo:** se carga en una variable y se usa en la misma orden, sin `echo`:

```text
T=$(sed -n '/^## RAG de desarrollo/,/^## /p' 0_Referencias/acceso.md | grep -oP '^Token:\s*\K\S+')
```

**Sesiones de prueba, sin contraseñas:** las personas de prueba se crean en un proyecto de prueba. El modelo es `1_Expedientes/caja-de-actividad-reutilizable_2026-10-28_013502Z/Auditoria/ejecuciones/playwright_2026-10-28_083000Z/scripts/datos.rb` (`ACCION=preparar|sesiones|retirar`), que se copia al expediente y se adapta: los módulos y los permisos que pida la lógica, y las personas con los roles a comparar.
- La sesión se crea con `Sessions::SqlBypass` y su `id` público va a un JSON del scratchpad (`sesiones_*.json`). Se usa como cookie en Playwright y no se imprime.
- Las sesiones caducan y el scratchpad se borra al reiniciar la máquina: se regeneran justo antes de probar.
- Para ver una restricción hacen falta personas sin ese permiso. Una prueba como administrador no demuestra restricciones.

**`rails runner` como el usuario `openproject`:** el script entra por la entrada estándar, porque `openproject` no lee el scratchpad. Así:

```text
cd /tmp && sudo -n -u openproject env VAR=… openproject run rails runner - < script.rb
```

## 4. La herramienta

Carpeta: `0_Referencias/herramientas/logica-situacional_2026-10-29_022625Z/` (ver su `inventario_0003.md`).

| Guion | Qué hace |
|---|---|
| `scripts/motor.html` | El motor de la caja: sin dependencias, tokens de Primer, sin `localStorage` (la caja es un iframe sandbox) |
| `scripts/construir.py <datos.json> [alto]` | Valida los datos (colores, numeración, rojo con problema y propuesta, referencias de código que existan…) y escribe `caja.html` y `spec_UI.json` junto a ellos. Para si el spec pasa de 65 536 bytes, el límite de la Interfaz |
| `scripts/caja_local.cjs <caja.html> <capturas> [ancho]` | La caja en un iframe sandbox como el del diagrama, a su ancho y a 360/768/1280: errores, desbordes, teclado, alto máximo (el alto del spec es ese + 8) y una captura por color. Solo mide las pestañas abiertas por defecto |
| `scripts/pestanas.cjs <caja.html> [capturas] [ancho]` | Con pestañas: recorre cada lógica, cada combinación de pestañas y cada rol de «Ver como»; da el `alto_spec` real, desbordes y errores, y una captura por combinación |
| `scripts/diagrama_leer.rb` | Solo lectura: versión, revisión, secciones, cajas con posición absoluta. Con `ID` guarda el HTML de una caja; con `SECCION`, `ANCHO` y `ALTO` propone una zona libre en esa sección |
| `scripts/diagrama_guardar.rb` | `MODO=crear` (zona libre) o `MODO=actualizar` (solo si la caja sigue igual a lo leído); `VER=1` solo comprueba. Para si cambiaría alguna forma ajena |
| `ejemplo/datos_0001.json` | Un ejemplo con una lógica de cada color |

### 4.1 Los datos (`datos_NNNN.json` del expediente)

```text
titulo, subtitulo, version (entero; la caja enseña «Lógica vN · fecha»), fecha, pie (fuentes),
niveles: [[letra, nombre]…]          opcional: los permisos o niveles que pintan las personas
personas: [{id, nombre, niveles, papel}]
grupos: [{id, nombre}]               opcional: las filas de números (Cargar, Leer, Subir…); sin grupos, una sola fila
extras: [{id, titulo, html}]         opcional: referencias (matriz de permisos…)
cuerpos: "pestanas"                  el formato vigente (apartado 4.2); sin él, el anterior de filas
estilos: "<style>…</style><svg>símbolos</svg>"   CSS y símbolos SVG comunes a todas las simulaciones (se cargan una vez)
roles: [[id de una letra, nombre]…]  las pestañas «Ver como» de la simulación (apartado 4.2)
logicas: [{
  n, grupo, titulo, estado: "gris" | "rojo" | "azul", persona,
  como:      {pasos, dado, cuando, entonces, permisos, evidencia, codigo}   fila 1 · Cómo está (siempre)
  problema:  {pasos, texto, medido, impacto, codigo}                        fila 2 · Problema (solo en rojo)
  propuesta: {pasos, texto, cambia, codigo, aprobacion}                     fila 3 · Propuesta (rojo y azul)
  codigo: [["plugins/…/archivo.ts:21-30", "símbolo: qué hay ahí"]…]          obligatorio en cada fila (regla 4)
  aprobada: true                                                            el usuario la aprobó para desarrollar: verde con texto blanco (apartado 7)
  revision: true                                                            aprobada y desarrollada, pendiente de la revisión del usuario: amarillo con texto negro (apartado 7)
  probar: [pasos para que el usuario lo pruebe], historial: [[fecha, texto]]
  simulacion: {como: HTML, propuesta: HTML, roles: {como|propuesta: {rol: nota}}}   en todas; en gris, solo `como`
}]
paso: [título, línea 1, línea 2, tono?]   tono "rojo" en el paso que falla y "azul" en el que cambia; los demás, neutros
```

- Las lógicas se **numeran seguidas en el orden de los grupos**: se ordenan por grupo antes de numerar.
- Cada paso tiene como mucho unos 14 caracteres por línea, porque el texto se encoge para caber en su recuadro.
- Lo «leído en el código» se dice en `evidencia`.
- El detalle de cada campo nuevo y las trampas del CSS del motor están en el inventario de la herramienta.

### 4.2 Cómo se presenta (formato vigente, UI-39)

| Lógica | Qué lleva |
|---|---|
| Gris | **1 · Explicación** (Cómo está) y **2 · Simulación** (Cómo está) |
| Roja o azul | **1 · Explicación**, con pestañas Cómo está · Problema (solo en rojo) · Propuesta. **2 · Simulación**, con pestañas Cómo está · Propuesta |

**Todas las lógicas llevan simulación, también las grises**: al ver el comportamiento dibujado por rol, el usuario descubre cosas que el texto no enseña. Una simulación por número, nunca agrupadas. Al hacerla, revisar que «Permisos que influyen» de la explicación coincide con lo que se ve por rol.

Así la caja mide lo que la pestaña más alta, no la suma de todo.

**Por rol («Ver como»):** la simulación se ve como cada rol que importe. Los habituales: **Admin** (del sistema), **Administrador** (del proyecto, con «Administrar el almacenamiento» o lo que gobierne ese módulo), **Miembro con permiso** y **Miembro sin permiso**.
- En el HTML de la simulación, lo que solo ven algunos roles lleva `data-r=` con sus letras (`data-r=apc`); lo que ve quien no tiene acceso, `data-r=s` (por ejemplo, «Sin acceso al Almacenamiento (403)»). Lo que no lleva `data-r` lo ven todos.
- `simulacion.roles` añade una nota corta por rol cuando algo no se ve en el dibujo (un nivel que hace falta, una opción que no le sale).
- **Cada rol se mide** con su persona de prueba (apartado 3): qué botones tiene, qué devuelve la API (`_links`), si entra al módulo. El rol que no se puede crear de prueba (el admin del sistema) se lee en el código y así se dice en el `pie`.
- Ojo con los permisos por carpeta: «Ver el módulo» no da carpetas; un miembro sin nivel en la carpeta no ve nada (`sin_acceso`). El `pie` dice con qué nivel se midió.

**Cómo se hace una simulación fiel:**
- **Medir el componente real** con Playwright: estructura, estilos calculados (fuente, tamaños, colores, radios, sombras), textos y alto de las filas. El modelo es `1_Expedientes/logica-adjuntos-y-almacenamiento_2026-10-29_043430Z/Auditoria/ejecuciones/playwright_2026-10-29/scripts/estilos_core.cjs`, que deja `estilos_core.json` y capturas para comparar.
- **Iconos originales:** los SVG del núcleo (`frontend/src/app/spot/icon-font/icons/`) o los del módulo (lucide en el Almacenamiento), como símbolos en `estilos` y usados con `<use href="#…">`.
- **Reutilizar lo que ya existe** en la propuesta: si el proyecto tiene la pieza (la caja «Conflicto», el chip de versión, el panel de transferencias…), la simulación es esa pieza con sus medidas, no una nueva. Se busca antes con `rg` y se cita en `codigo`.
- **Un componente global se usa tal cual**: ni en la propuesta ni en la simulación se le cambian textos ni se le añade nada (está hecho para todo el CDE). Sus textos se copian de su código, no de memoria.
- **Lo que el usuario descarta no vuelve** a la simulación (por ejemplo, menús o selectores que no quiere).
- Comparar la captura de la simulación con la del componente real antes de publicar.

### 4.3 El límite de 65 536 bytes

Si no cabe, `construir.py` **comprime los datos solo** (deflate en base64; el motor los descomprime al abrir) y lo dice: «Datos comprimidos». Entonces el HTML de la caja ya no se lee a simple vista: lo legible es `datos_NNNN.json` del expediente. Si ni comprimido cabe, en este orden (el spec escapa el HTML dos veces: cada comilla cuesta el doble):
1. Lo común a `estilos`: clases CSS y símbolos SVG una sola vez.
2. Atributos sin comillas cuando el valor no tiene espacios (`class=nm`; delante de `/>`, un espacio).
3. Lo repetido en cada icono o fila, a una clase (`svg.l` para los atributos de trazo, `svg.k` para el tamaño, un texto fijo con `::before`).
4. Acortar textos **sin cambiar su sentido**, y nunca las medidas ni las referencias de código.
5. Si aun así no cabe, partir la lógica en dos cajas.

## 5. Expediente y versiones

Un expediente por lógica, según `skill_auditor_0012.md`: `1_Expedientes/logica-<tema>_AAAA-MM-DD_HHMMSSZ/`. Si ya existe uno de esa lógica, se continúa en él.

```text
consultas/   solicitud · informe (fuentes y lógica leída) · informe_rag · solucion (sugerencia y propuestas)
Auditoria/   plan · seguimiento (cada hallazgo: id, fecha, esperado/observado, evidencia, causa, estado) · evidencias · entrega · informe_para_rag
Auditoria/ejecuciones/playwright_<fecha>/   scripts · capturas · diagnostico · navegacion · resultado
Auditoria/ejecuciones/interfaz_<fecha>/     datos_NNNN.json · caja.html · spec_UI.json · capturas · diagnostico (cajas leídas)
para_subir_RAG/                              logica-<tema>_NNNN.md
```

**Tres versiones distintas, enlazadas en el seguimiento:**
- **Documentos:** `_NNNN.md`, una sola vigente.
- **Datos de la lógica:** `datos_NNNN.json`, con su número en el campo `version`. La caja enseña «Lógica vN · fecha».
- **Diagrama:** número de versión y revisión de `Componentes.drawio`.

Cada cambio material de la lógica (nueva lógica, otro color, propuesta aprobada o cambiada por el usuario…) sube la versión de los datos y deja una entrada en el `historial` de la lógica afectada. Un cambio solo de presentación sube la versión de los datos, pero no se anota en el `historial`: va en el seguimiento y en la entrega.

## 6. Procedimiento

### 6.1 Solicitud y alcance
Anotar qué lógica se quiere entender, el módulo, los proyectos y las personas o roles que importan, y en qué **sección** del diagrama va la caja: la del módulo; si no hay sección, preguntar.

### 6.2 Investigación (puerta previa, sin tocar nada)
- **Diagrama:** con `diagrama_leer.rb`, ver si ya hay una caja de esa lógica. Si la hay, se continúa esa (apartado 7), no se crea otra.
- **Código:** con `rg`, en los dos sentidos (de qué depende y quién depende de esto), más el README del módulo. Anotar las discrepancias entre código y documentación.
- **Registros**, si la lógica tiene red o tiempos:
  - Puma: `journalctl -u openproject-web-1`, que da la `duration` de cada petición.
  - Apache: `/var/log/apache2/openproject_access.log`, que da la hora a la que **llega** cada petición. Comparando las dos se separa la espera del servidor de la del navegador.
- **RAG:** `GET /estado` (`op_cmproyectos`) y `POST /buscar` en modo `mix`, sobre las reglas y las relaciones del tema. Se registra lo recuperado y lo que no.
- Con todo eso, `informe`, `informe_rag` y `solucion`.

### 6.3 Separar la lógica en lógicas
- Una **lógica** es una situación con un solo «cuando»: abrir, entrar en una carpeta, subir con un nombre ocupado, sin permiso…
- Se ordenan por lo que hace la persona (Cargar, Leer y recorrer, Subir y escribir, Abrir y permisos…). Los grupos en la caja son opcionales: sin ellos, los números van en una sola fila (UI-39).
- No faltan los estados que nadie recuerda: vacío, carga, carga lenta, error, sin permiso, sesión caducada, nombre ocupado, límite (cuota, tamaño, cantidad) y lo que cambia otra persona a la vez.
- Para cada una: Dado, Cuando, Entonces, permisos que influyen, cómo probarla y **su código**: `rg -n` el símbolo y anotar `ruta:línea` con el nombre de la función o el componente.
- Antes de actualizar una caja (apartado 7), volver a comprobar las referencias de las lógicas tocadas. Si el código se movió, se corrige la línea; `construir.py` solo garantiza que la línea existe, no que sigue siendo la misma función.

### 6.4 Probar (auditoría Playwright, `skill_auditor_0012.md`)
**Plan:** cada caso con su lógica, lo esperado, lo que se mide y la persona.

**Datos de prueba:**
- Solo en el proyecto de prueba, creados como lo haría el producto: su API, con la sesión y el CSRF de la página.
- Se retiran al final **pase lo que pase**, también de la papelera, y se comprueba que ya no existen.

**Entrar como la persona:** por el menú, recargando, con Atrás y Adelante, desde otro módulo…

**Medir, no suponer:** tiempos (cuándo **sale** la petición y cuándo vuelve), textos, geometría, consola y red.

**Lo que no se puede provocar de verdad** (servidor lento, CPU lenta, atasco):
- Servidor lento o atasco: `route` con retraso.
- CPU lenta: `Emulation.setCPUThrottlingRate` por CDP.
- Se declara como **simulación**.

**Verificar sin caché:** `Network.clearBrowserCache` y `Network.setCacheDisabled` por CDP en cada página. Además, comprobar las cabeceras `Cache-Control` de la página y de los recursos.

**Clasificar cada fallo** antes de llevarlo a la caja:
- **del producto:** va en rojo;
- **del guion:** se corrige el guion y se repite;
- **del entorno:** por ejemplo, un reinicio ajeno del web. Se repite la pasada.

Para cerrar, una pasada final limpia.

**Colores:**
- **gris:** medido bien, o leído en el código y así indicado;
- **rojo:** medido mal, con su cifra y su propuesta;
- **azul:** mejora propuesta sin error medido.

### 6.5 Construir y comprobar la caja
1. Escribir `datos_0001.json` en `interfaz_<fecha>/`.
2. `python3 <herramienta>/scripts/construir.py datos_0001.json`.
3. `node <herramienta>/scripts/caja_local.cjs caja.html capturas 1100`. Tiene que salir `"correcto": true`.
4. Con pestañas, además `node <herramienta>/scripts/pestanas.cjs caja.html capturas/pestanas 1100`: su `alto_spec` es el que vale.
5. Volver a construir con `alto_spec`: `construir.py datos_0001.json <alto_spec>`.
6. Mirar las capturas: una de cada color, cada simulación (cómo está y propuesta) con cada rol de «Ver como», y la de 360 px.

### 6.6 Publicar en el diagrama
1. Leer: `diagrama_leer.rb` con `SECCION`, `ANCHO` y `ALTO` (el alto del spec + 40), y anotar la versión y la revisión.
2. Comprobar: `diagrama_guardar.rb` con `MODO=crear`, `X`, `Y`, `ANCHO`, `ALTO` y `VER=1`.
3. Guardar: lo mismo sin `VER`. Lo guarda como `admin`, en una versión nueva, y el servidor asigna la UI-n siguiente.
4. Releer con `diagrama_leer.rb ID=UI-n`. `UI-n.html` tiene que ser idéntico a `caja.html`, y las demás cajas no pueden haber cambiado.
5. **Antes de entregar**, volver a releer: otras sesiones guardan el diagrama a la vez. Comprobar que la caja sigue ahí y sigue igual.

**Actualizar la caja propia** (nueva versión de los datos):
1. Leer con `diagrama_leer.rb ID=UI-n` y `DIR=…/diagnostico/antes_vN`. El HTML leído tiene que ser el de tu última publicación (`tras_vN-1`); si no, otra sesión la tocó: parar y avisar.
2. Comprobar con `MODO=actualizar ID=UI-n LEIDO=…/antes_vN/UI-n.html ALTO=<alto_spec> VER=1`.
3. Guardar: lo mismo sin `VER`.
4. Releer a `tras_vN` y comparar su HTML con el de `spec_UI.json`: tienen que ser idénticos.
6. Vista web: `https://cmproyectos.cmeducativa.es/projects/cmeducativa/almacenamiento/diagrama?ruta=%2F1_DIAGRAMA_DESARROLLO%2FComponentes.drawio`. Si las personas de prueba no son miembros de `cmeducativa`, se declara y basta la prueba sandbox de `caja_local.cjs`.

### 6.7 Entregar
`entrega_NNNN.md` y el mensaje al usuario llevan:
- la caja (UI-n, posición, versión del diagrama y de la lógica);
- la lista de lógicas con su color;
- los rojos con la cifra medida y su propuesta, y los azules;
- lo no comprobado;
- los datos de prueba retirados;
- la tabla de archivos del sistema modificados, normalmente ninguno.

Después, las fichas para el RAG.

## 7. Revisión del usuario y aprobación

El usuario revisa y prueba por su cuenta. Su respuesta decide:

| El usuario dice | Qué se hace |
|---|---|
| «La N está mal» o encuentra algo | Se reproduce y se mide. Si se confirma, la N pasa a rojo con su problema y su propuesta; si no, se le explica con la medición. Versión +1 de los datos |
| «Apruebo la N», «está ok» o «listo para desarrollar» | `aprobada: true`: la N sale en **verde con texto blanco** (número, chip «Aprobada · para desarrollar» y leyenda) y su historial lo anota. **No se desarrolla todavía** si el usuario no lo dice |
| Corrige la N («ponlo así», «no va esto») | Se rehace su propuesta como dice. Si lo dice como decisión, queda aprobada (verde); si duda («creo», «sugiéreme»), sigue azul con la propuesta nueva |
| «Soluciona la N» o «desarrolla» | `skill_desarrollo_0013.md` con la propuesta como solución y `skill_auditor_0012.md` para comprobarla. La orden autoriza el cambio del producto y el de la caja |
| «Ponla pendiente de revisión» (desarrollada, falta que el usuario la revise) | `revision: true` (con `aprobada`): la N sale en **amarillo con texto negro** (número, chip «Desarrollada · pendiente de revisión» y leyenda) y su historial lo anota. Sigue en su color hasta que el usuario la dé por buena; entonces, a gris |
| Rechaza la N («no va») | Su propuesta y su simulación de la propuesta salen de la caja y quedan en el historial como «rechazada»; si era rojo, sigue rojo; si era azul, pasa a gris con la decisión en «Entonces» |

**Cuando la solución está desarrollada, publicada y auditada (también en producción y sin caché):**
- La N pasa a **gris**.
- Su fila «Cómo está» describe el comportamiento nuevo, con lo medido.
- Su problema y su propuesta salen de las filas y quedan en el `historial`: «Era rojo: … Aprobado, desarrollado y auditado; pasa a gris».
- Se sube la versión de los datos y se actualiza la **misma** caja con `MODO=actualizar`: solo si sigue igual a la última lectura y nunca otra.

Si el desarrollo está hecho pero no publicado, la lógica sigue en su color, con `aprobacion: "Aprobada · pendiente de publicar"`.

## 8. Contrato visual de la caja (motor)

| Aspecto | Valor |
|---|---|
| Fuente | La del sistema, 13 px con interlineado 1,45 |
| Títulos | h1 de 16 px; título de la lógica de 15 px |
| Colores (tokens de Primer) | `--t #1f2328`, `--s #57606a`, gris `#8c959f`, borde `#d0d7de`, fondo `#f6f8fa`, rojo `#cf222e` / `#ffebe9`, azul `#0969da` / `#ddf4ff`, bien `#1a7f37` |
| Números | Círculos de 32 px: gris con borde, rojo con borde rojo, azul con fondo azul claro; el seleccionado, relleno |
| Leyenda | Cuántas lógicas hay de cada color |
| Código | Bajo el texto de cada fila: «Código», una lista con la ruta (11 px, monoespaciada, fondo `#f6f8fa`, borde `#d0d7de`, radio 4), «línea N» o «líneas N–M» seguido de «de T» (11 px, negrita; T es el tamaño del fichero, calculado al construir) y su descripción |
| Filas | Borde izquierdo de 4 px en gris, rojo o azul; flujo SVG (viewBox 600×170, pasos de 80 px con radio 6; «!» rojo en el paso que falla y «+» azul en el que cambia) y su texto a la derecha; en menos de 760 px, el texto debajo |
| Persona | Solo en la fila 1: círculo de 20 px, nombre y una casilla por nivel |
| Cuerpos con pestañas | Rojo y azul: «1 · Explicación» y «2 · Simulación», cada uno con su barra de pestañas (`role=tablist`); abierta la primera; la seleccionada, subrayada (en rojo «Problema», en azul «Propuesta») |
| Simulación | A todo el ancho del cuerpo, con las medidas del componente real; sus iconos a su tamaño (sin la regla `svg{width:100%}` de los flujos) |
| Aprobada | Número relleno en verde (`--ok`) con texto blanco y un anillo al seleccionarlo; chip «Aprobada · para desarrollar» verde con texto blanco; en la leyenda, «Aprobada para desarrollar (n)» |
| Ver como | Encima de las pestañas de la simulación: «VER COMO» y una píldora por rol (`role=tab`); la elegida, rellena; se mantiene al cambiar de lógica |
| Navegación | Clic; ← y → del teclado; «Anterior» y «Siguiente» de 32 px |
| Accesibilidad | `role=tablist` y `tab`, `aria-selected` y `aria-live="polite"` en el panel |
| Adaptable | Sin desbordes a 360, 768, 1280 ni al ancho de la caja; las tablas se desplazan dentro de su caja; el texto largo corta |

## 9. Trampas conocidas (medidas en la sesión del 2026-10-29)

**Playwright y la caja:**
- Playwright no registra los marcos creados mientras se analiza el `srcdoc` de un iframe sandbox. `caja_local.cjs` monta la caja tras la carga.
- No usar `networkidle`: el tiempo real deja una conexión abierta y nunca llega. Esperar a algo visible, como las filas.
- Un enlace del menú lateral plegado no se puede pulsar: se activa con `el.click()` desde el propio elemento.
- Leer el texto de una fila puede dar la etiqueta del icono («TXT») en vez del nombre. Filtrar esas etiquetas.
- Al navegar mientras una página aún carga, salen `ERR_ABORTED` y `ERR_FAILED` de esa página. Identificarlos con `requestfailed` antes de achacarlos al producto.
- Un reinicio ajeno del web en mitad de la pasada da `ERR_FAILED` y «jQuery is not defined». Mirar la hora de arranque de `openproject-web-1` y repetir la pasada.

**El diagrama:**
- Cada caja nueva sube el contador `cdeInterfazUltimo` de la raíz: no es un cambio ajeno.
- Otra sesión puede guardar entre tu lectura y tu escritura. La revisión lo detecta; se vuelve a leer y se reaplica solo lo tuyo.

**La API del Almacenamiento:**
- En `api/subir`, `ruta` es la ruta **del archivo**, no la de la carpeta.
- Borrar lleva a la papelera; para retirar los datos de prueba, además `papelera/eliminar`.

**Tiempos en la interfaz:**
- El explorador va en un iframe que comparte el hilo principal con la página del CDE. Tras un precompilado, el primer arranque puede tardar 15–20 s sin culpa del servidor.
- Un reloj que se despierta en el umbral más cercano ha de compararse con el último momento evaluado, no con la hora del efecto. Si no, se salta un umbral que pasó por milisegundos.

## 10. Cierre

- Las fichas para el RAG, según `preparar_fichas_rag_0003.md`: una por lógica nueva o por regla aprendida, con el contrato visual si la lógica es de interfaz.
- Lo reutilizable va a las fuentes del apartado 2: guiones a la herramienta (con su inventario) y reglas a fichas.
- El resumen final al usuario se da solo con la caja publicada y releída, y empieza por la lista de lógicas y sus colores.
