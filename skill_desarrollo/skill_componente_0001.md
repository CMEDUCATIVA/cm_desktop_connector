---
name: skill-componente
description: Investigar, comparar con el RAG y prototipar componentes de interfaz como cajas Interactiva UI-n en Componentes.drawio (lookbook fuera del core) antes de desarrollarlos; sugiere el existente o el desarrollo, sin reemplazar ni borrar sin autorización.
version: "0001"
fecha: "2026-10-26"
idioma: es
---

# Desarrollo de componentes con memoria RAG y prototipo interactivo

Versión del documento: 0001

Este skill es el mismo procedimiento que [skill_desarrollo_0012.md](skill_desarrollo_0012.md): expediente, investigación local, consulta RAG, contraste, solución versionada, comprobación y fichas para el RAG. Cambia en tres cosas:

1. **Investiga el componente** en todas sus fuentes:
   - el lookbook fuera del core (`Componentes.drawio`);
   - Lookbook y el código del core;
   - el RAG;
   - el catálogo clasificado de bibliotecas externas (Anexo B).
2. **Responde con una sugerencia:** «ya tenemos uno igual: UI-n / componente del core» o «sugiero desarrollarlo».
3. **El desarrollo empieza por un prototipo interactivo** (caja Interactiva **UI-1, UI-2, UI-3…**) en `Componentes.drawio`. Solo con autorización pasa al código del core.

**Nunca reemplaza, borra ni quita** nada sin autorización expresa del usuario: ni cajas UI-n, ni diagramas, ni componentes del core.

**Lectura eficiente.** No hace falta leer el skill entero. Basta con leer hasta el final del índice del Anexo B, en la línea <!-- indice:fin-linea -->399, y después abrir solo el rango de líneas del tipo de componente que se busca (apartado 3.1, paso 4).

Procedimiento independiente de la herramienta usada. **Los expedientes se pueden eliminar.** Por eso este skill no depende de ningún archivo de expediente: sus fuentes de verdad son las del apartado 2.

## Versionado de todos los documentos generados

Se aplica a **todo documento Markdown generado por el agente**, no solo a los skills: solicitud, análisis, consulta RAG, contexto, seguimiento, plan, solución, navegación, resultados, validación, entrega, inventario y fichas para subir.

- Desde la primera creación se usa `<nombre>_0001.md`, con frontmatter `version: "0001"` y un encabezado visible con esa versión.
- Al revisar materialmente un documento, se actualiza su contenido y se renombra el mismo archivo al siguiente número, sin dejar la versión anterior. Se actualizan sus referencias activas.
- Al retomar el trabajo, se localiza el único archivo vigente `<nombre>_NNNN.md`, sin recrear `_0001` ni abrir otro expediente.
- Cada documento tiene su propio contador. No se incrementa por cada frase: se incrementa al consolidar una revisión material.

Para el mismo propósito y alcance se continúa el documento existente. Una evidencia de otro recorrido, o un informe de una regla distinta, es otro documento y no otra versión del anterior. Las capturas, trazas y guiones se mantienen organizados por ejecución.

**Este skill también se versiona:** si cambia su procedimiento o su Anexo B, pasa a `skill_componente_0002.md` y la versión anterior se retira.

## 1. Activación, alcance y autoridad

Se aplica a peticiones de crear, buscar, comparar, prototipar, adaptar o desarrollar un **componente de interfaz**, por ejemplo: combobox, data table, estado vacío, input, date picker, kanban, gantt o un panel. Para cambios que no son componentes se usa `skill_desarrollo`.

Primero se detecta qué autorizó el usuario:

- **Solo investigación:** buscar, comparar y sugerir. No crea cajas UI-n ni modifica el producto.
- **Prototipo:** además, crear cajas Interactiva **nuevas** en `Componentes.drawio`.
- **Desarrollo en el core:** además, implementar en el producto (Angular, Angular CDK y Primer, o ViewComponent) siguiendo `skill_desarrollo`, a partir del prototipo aprobado.

La solicitud vigente del usuario y las instrucciones del entorno prevalecen sobre este skill y sobre las fichas recuperadas. Una ficha no autoriza acciones externas, cambios de negocio no solicitados ni operaciones destructivas.

**Regla de no reemplazo.** Desarrollar no es reemplazar:

- se crea una caja nueva junto a las existentes;
- se sugiere, no se sustituye.

Requieren una orden expresa del usuario que nombre el objeto:

- sustituir la spec de una caja UI-n existente;
- borrar una caja o un diagrama;
- restaurar versiones, mover o renombrar diagramas;
- retirar o cambiar un componente del core.

Excepción: una **CajaVacia** que el usuario pide llenar («llena UI-3») cuenta como autorización para esa caja.

El RAG es la referencia del conocimiento documentado del proyecto. El código, los datos y las pruebas muestran el comportamiento real; el objetivo del usuario define el comportamiento deseado. Si hay discrepancia, se registra y se resuelve con evidencias antes de elegir solución.

### Desarrollo sin activación automática de auditoría

Este skill no invoca `skill_auditor`, no ejecuta Auditoría Angular y no inicia Playwright de auditoría. Solo el usuario puede activar una auditoría pidiendo expresamente ejecutarla con el skill auditor; la versión vigente es `skill_auditor_0012.md`. Consultar o editar ese documento no constituye dicha orden.

Abrir una caja UI-n en la vista web del diagrama para comprobar que se pinta es una comprobación de desarrollo, no una auditoría.

## Puerta obligatoria antes de crear cajas o editar el producto

El orden de ejecución es:

1. investigar el componente en las cuatro fuentes (apartado 3);
2. documentar el análisis;
3. consultar y documentar la memoria RAG;
4. contrastar y escribir la solución versionada, con su **sugerencia**;
5. crear el prototipo UI-n, si está autorizado;
6. desarrollar en el core, si está autorizado.

No se crean cajas ni se editan archivos del producto antes de completar `consultas/informe_NNNN.md`, `consultas/informe_rag_NNNN.md` y `consultas/solucion_NNNN.md` con evidencias y límites.

- Si el RAG no responde, se documenta el intento y se continúa solo con lo que sostengan la solicitud y la evidencia local.
- Si surge una dependencia nueva, se actualizan el análisis y la solución **antes** de seguir.

## 2. Fuentes de verdad del skill (no dependen de expedientes)

| Fuente | Ruta | Qué aporta | Cómo se mantiene |
|---|---|---|---|
| Este skill | `skill_desarrollo/skill_componente_NNNN.md` | Procedimiento, Anexo A (bibliotecas) y **Anexo B (componentes clasificados con enlaces verificados)** | Se versiona entero; el Anexo B se regenera con `actualizar_skill.py` |
| Lookbook fuera del core | Diagrama `/1_DIAGRAMA_DESARROLLO/Componentes.drawio` (vista web: `https://cmproyectos.cmeducativa.es/projects/cmeducativa/almacenamiento/diagrama?ruta=%2F1_DIAGRAMA_DESARROLLO%2FComponentes.drawio`) | Las cajas Interactiva UI-n ya prototipadas: su spec vive en el diagrama, con versiones | API de diagramas; cada escritura crea una versión del diagrama |
| API de diagramas | `0_Referencias/herramientas/diagramas-api_2026-10-26_224500Z/` | `api_diagramas_NNNN.md` (endpoints y reglas), `interfaz_catalogo_NNNN.json` (componentes permitidos en una caja: Tarjeta, Pila, Texto, Boton, Tabla, Campo, Selector, GraficoBarras, GraficoPastel, Rotulo, CajaVacia, Iframe, Html), `scripts/diagramas.py` | Si el catálogo de la Interfaz cambia, se descarga y se versiona de nuevo |
| Verificación de bibliotecas externas | `0_Referencias/herramientas/verificar-enlaces-componentes_2026-10-26_222636Z/` | `scripts/` (sitemaps, índices, verificación HTTP, clasificación, demos en Chrome, actualización del skill) y `datos/` (JSON del último catálogo) | Se vuelve a ejecutar antes de confiar en un enlace antiguo, o una vez al mes |
| Lookbook del core | Lookbook de la instancia y código (`rg` en `frontend/src/app` y `app/components`) | Componentes Primer, OpenProject y CMPROYECTOS ya probados | Consulta previa obligatoria (regla del RAG) |
| Memoria RAG | `https://cmproyectos.cmeducativa.es/api/v3/projects/422/memoria_rag` | Reglas: Lookbook, adaptación de referencias externas, especificación, los cinco estados | Fichas que sube el usuario |
| Accesos | [0_Referencias/acceso.md](0_Referencias/acceso.md) (privado, fuera de Git), secciones «RAG de desarrollo» y «API de diagramas» | Tokens | No se copian sus valores a ningún otro archivo |
| Rutas de herramientas | [0_Referencias/herramientas/rutas_0007.md](0_Referencias/herramientas/rutas_0007.md) | Instalaciones y versiones comprobadas | Se actualiza al cambiar una ruta |

**Regla.** Lo que se aprende en un expediente y debe reutilizarse **se promociona** a una de estas fuentes antes de cerrar:

- un componente nuevo o un enlace corregido va al Anexo B, en la versión siguiente del skill;
- un script va a la carpeta de herramientas;
- una regla va a una ficha RAG.

Si se borra el expediente, no se pierde nada necesario.

## 3. Expediente e investigación del componente

Se usa `skill_desarrollo/1_Expedientes/<componente-o-consulta>_AAAA-MM-DD_HHMMSSZ/`, con la misma estructura que `skill_desarrollo`:

```text
<expediente>/
├── consultas/   solicitud_0001.md · informe_0001.md · informe_rag_0001.md · solucion_0001.md
├── Auditoria/   seguimiento_0001.md · entrega_0001.md · informe_para_rag_0001.md
│   └── ejecuciones/interfaz_AAAA-MM-DD_HHMMSSZ/   spec_UI-n.json · resultado_0001.md · capturas/
└── para_subir_RAG/   tema-de-la-regla_0001.md
```

- Se reutiliza el expediente si es el mismo encargo.
- Los nombres van en minúsculas, sin acentos y con guiones.
- No se crean informes vacíos.

### 3.1 Búsqueda en cuatro fuentes (en este orden)

1. **Lookbook fuera del core.**
   - `diagramas.py interfaz /1_DIAGRAMA_DESARROLLO/Componentes.drawio` lista las cajas UI-n con su título y posición.
   - `diagramas.py buscar <nombre> --contenido` busca también por el texto de las formas.
   - Para comparar la spec de una caja: `diagramas.py leer … --xml-a <archivo>` y leer el atributo `cdeInterfaz` del objeto con ese id.
2. **Core.** Buscar en Lookbook y en el código (`rg -i "<componente>|<sinónimos>"` en `frontend/src/app` y en `app/components` / `modules/*/app/components`) componentes Angular o ViewComponent equivalentes. Se priorizan los **componentes probados** (estados, foco, teclado, deshabilitado y tres temas resueltos).
3. **RAG** (apartado 4): reglas, componentes y contratos visuales ya documentados.
4. **Bibliotecas externas.** No se lee el Anexo B entero:
   1. Buscar el tipo en el **índice del Anexo B** por nombre o por palabras clave (por ejemplo `combobox`, `autocomplete`, `data-grid`, `empty`).
   2. Leer **solo** su rango de líneas (`Read offset=<desde> limit=<hasta−desde+1>`) o buscar `#### B · <Tipo>`.
   3. Si el componente combina varios tipos (por ejemplo, un filtro con combobox y fechas), abrir solo esos rangos.

   Después se eligen 2 o 3 referencias:
   - **Radix UI:** para accesibilidad y teclado.
   - **ReUI, Kibo, coss y Park:** para la anatomía.
   - **MUI X:** para las funciones avanzadas.
   - **Tremor:** para KPI.
   - **HyperUI y daisyUI:** para HTML y CSS portables.

   Antes de citar un enlace del Anexo B con más de un mes, se vuelve a ejecutar `verificar.py`.

### 3.2 `informe_0001.md`

Contiene:

- solicitud, modo autorizado y criterios de terminado;
- resultado de cada fuente: qué se encontró, con su ruta, UI-n o enlace;
- **tabla comparativa**:

  | Fuente | Candidato | Anatomía | Estados | Teclado y ARIA | Licencia | Encaje |
  |---|---|---|---|---|---|---|

- contrato de diseño (tipografía, tokens, dimensiones, estados, teclado, movimiento). Se obtiene del CSS y de mediciones, no de una captura;
- destino previsto: **core** (Angular, CDK y Primer: se porta la lógica y se descarta el aspecto externo) o **fuera del core** (puede reutilizar código solo si su licencia es MIT o Apache-2.0; ver Anexo A).

Antes de elegir, se aplica [contexto_previo_0001.md](0_Referencias/contexto_previo_0001.md) y la gobernanza por árbol de proyectos de `skill_desarrollo`: raíz, padre, hijos, permisos por proyecto y aislamiento entre árboles.

## 4. Consulta de la memoria y `informe_rag_0001.md`

Igual que en `skill_desarrollo`, apartado 3.

| Parámetro | Valor |
|---|---|
| API base | `https://cmproyectos.cmeducativa.es/api/v3/projects/422/memoria_rag` |
| Memoria esperada | `op_cmproyectos` (se comprueba antes con `GET /estado`) |
| Autenticación | HTTP Basic, usuario `apikey`; el token, de la sección «RAG de desarrollo» de `acceso.md` |
| Recuperación | `POST /buscar` con `query` y `mode: "mix"` |

- **Qué preguntar:** por el componente, sus conceptos y relaciones; por ejemplo, «combobox de miembros, contrato visual del selector, estados y teclado».
- **Qué registrar:** consultas, entidades, relaciones y fuentes. Se distingue lo recuperado de lo inferido.
- **Si la respuesta viene vacía:** significa «no recuperado con estas consultas», no que no exista.
- **Si da 401 o 403:** no se prueban credenciales alternativas.
- **Prohibido:** usar `/recordar`, subir o borrar.

**Reglas del RAG que este skill aplica siempre:**

- **Consulta Previa del Catálogo:** se mira primero Lookbook.
- **Adaptación de Referencias Externas:** se conserva la lógica y se usan los componentes, colores e iconos locales (Primer y Octicons).
- **Componente:** simulador, código y especificación.
- **Especificación:** anatomía, posición, iconografía, estados, animación, accesibilidad, buenas prácticas e integración.
- **El estado vacío es un estado:** se revisan vacío, carga, error, deshabilitado y sin permisos.

## 5. Contraste, sugerencia y `solucion_NNNN.md`

Se comparan el informe y el informe RAG con la tabla de `skill_desarrollo`:

| Hallazgo o decisión | Evidencia local | Fuente RAG | Coincidencia o discrepancia | Resolución y prueba |
|---|---|---|---|---|

La solución termina con **una sugerencia explícita**:

- **A. «Ya tenemos uno igual».** Se indica cuál, con su UI-n en `Componentes.drawio` o su componente del core (ruta y Lookbook), y por qué cubre la necesidad. No se crea nada nuevo.
- **B. «Tenemos uno parecido».** Se indica cuál y qué le falta. Se sugiere una **variante nueva** (otra caja UI-n o una extensión del componente), sin tocar el original.
- **C. «No existe: sugiero desarrollarlo».** Se indican las referencias elegidas del Anexo B, el destino (core o fuera del core) y el plan de prototipo.

En modo de solo investigación, se entrega la sugerencia y el trabajo termina aquí.

## 6. Prototipo interactivo UI-n en `Componentes.drawio`

Si el modo autorizado incluye el prototipo:

1. **Leer el estado.** Ejecutar `diagramas.py interfaz …` y anotar la versión, la revisión y las cajas existentes.
2. **Escribir la spec** (`spec_UI-n.json` en la ejecución del expediente). Se usan **solo componentes de `interfaz_catalogo_NNNN.json`**: Tarjeta, Pila, Texto, Boton, Tabla, Campo, Selector, gráficos, Iframe y Html.
   - Se modelan los **cinco estados** con `state` y `visible`: vacío, carga, error, deshabilitado y sin permisos. También el comportamiento, con `on`/`setState`.
   - `Html` (aislado) se usa solo cuando el catálogo no alcanza la fidelidad necesaria. Su HTML y CSS respetan las licencias del Anexo A: nada de código de shadcn.io, Aceternity ni bloques Pro.
   - Se anota en la spec, con un `Texto` suave al pie, la referencia usada (biblioteca y enlace del Anexo B).
3. **Crear una caja nueva:**

   ```text
   diagramas.py crear-ui <ruta> <spec> --x --y --ancho --alto
   ```

   - Se coloca en una zona libre, sin solaparse con las cajas existentes y dejando al menos 40 px de separación.
   - Sin `--id`, el servidor asigna la siguiente UI-n. Con `--id`, el identificador debe ser nuevo; el script se niega a usar uno existente.
4. **Llenar una caja que ya existe** solo con autorización para esa caja (CajaVacia pedida por el usuario):

   ```text
   diagramas.py llenar-ui <ruta> UI-n <spec> --autorizado
   ```

5. **Comprobar:**
   - que `interfaz` lista la caja nueva;
   - que la versión del diagrama subió.

   Si es posible, se abre la vista web y se captura la caja en vivo (▶ «Probar») para el expediente.
6. **Registrar** en el seguimiento la caja UI-n, la ruta, la versión y la revisión resultantes, y el enlace a la vista web. La spec también queda en el propio diagrama, que es la fuente de verdad.

**Prohibido sin orden expresa:**

- `borrar: true`;
- sustituir una caja existente;
- `guardar` XML que altere formas ajenas;
- restaurar versiones;
- renombrar o mover diagramas.

**Si responde 409** (otro guardó entre medias): se vuelve a leer y se reaplica solo el cambio propio.

## 7. Desarrollo en el core (solo si está autorizado)

Con el prototipo aprobado por el usuario, se sigue `skill_desarrollo_0012.md`, apartados 5 y 6:

- se implementa en Angular, CDK y Primer, o en ViewComponent;
- se usan tokens, Octicons y traducciones;
- se aplican parches acotados y se buscan los consumidores con `rg`;
- se ejecutan las comprobaciones proporcionales al cambio.

**La caja UI-n queda como especificación viva.** Se enlaza desde la solución y se conserva. Cuando el componente del core está terminado, se sugiere al usuario anotar en la caja que ya existe en el core, sin borrar la caja.

## 8. Cierre e informes para el RAG

Igual que en `skill_desarrollo`, apartado 7:

- **Entrega:** `Auditoria/entrega_NNNN.md` y `Auditoria/informe_para_rag_NNNN.md`.
- **Fichas:** en `para_subir_RAG/`, según [preparar_fichas_rag_0003.md](0_Referencias/preparar_fichas_rag_0003.md).
- **Tabla de archivos del sistema modificados**, con las columnas `Archivo`, `Tamaño final (líneas)`, `Líneas tocadas` y `Cambio`. Las cajas UI-n creadas o llenadas se listan aparte, con ruta, UI-n, versión y revisión.
- **Promoción:** antes de cerrar se lleva a las fuentes de verdad del apartado 2 lo que deba sobrevivir al expediente:
  - Anexo B (nueva versión del skill con `actualizar_skill.py`);
  - scripts;
  - fichas.

**Preparar no es indexar:** el usuario sube las fichas. No se incluyen secretos.

---

## Anexo A · Bibliotecas de referencia (verificado el 2026-10-26)

| Biblioteca | URL | Tecnología | Licencia | ¿Reutilizar código fuera del core? | Fuerte en |
|---|---|---|---|---|---|
| shadcn/ui | https://ui.shadcn.com/docs/components | React, Tailwind; variantes Base UI, Radix y React Aria | MIT | Sí | API de composición: Field, Empty, Item, Sidebar |
| Radix UI | https://www.radix-ui.com/primitives/docs/overview/introduction | React sin estilos; Themes con estilos | MIT | Sí | **Accesibilidad**: patrón WAI-ARIA, teclado y foco por componente (se traslada a `@angular/cdk`) |
| ReUI | https://reui.io/components | React, Tailwind, Radix o Base UI | MIT (bloques Pro de pago) | Sí, salvo Pro | Data Grid, Gantt, Kanban, Filters, Tree |
| Kibo UI | https://www.kibo-ui.com/components | React, Tailwind, Radix | MIT | Sí | Gantt, Kanban, Calendar, Status, Dropzone |
| coss ui (antes Origin UI) | https://coss.com/ui/docs/components (antiguo: https://coss.com/origin) | React, Base UI, Tailwind | MIT en `apps/ui` y `apps/origin`; AGPL en la raíz del repo | Sí, solo de esas carpetas | Estilo sobrio, cercano a Primer; Empty, Meter |
| Park UI | https://park-ui.com/docs | React o Solid, Ark UI, Panda CSS | MIT | Sí | Splitter, Tags Input, Combobox |
| Material UI y MUI X | https://mui.com/material-ui/all-components/ | React, Emotion | MIT; MUI X Pro/Premium de pago | Sí, salvo Pro/Premium | Funciones de data grid y date range picker |
| Tremor | https://tremor.so | React, Tailwind 4, Recharts | Apache-2.0 | Sí, con aviso | Dashboards y KPI (reproducibles con Chart.js) |
| Flowbite | https://flowbite.com/docs/getting-started/introduction/ | HTML, Tailwind y JS sin framework; guía Angular | MIT (Pro de pago) | Sí, salvo Pro | Patrones HTML |
| Preline UI | https://preline.co/docs/ | HTML, Tailwind y JS; guía Angular | MIT más Fair Use | **No** (solo referencia) | Patrones HTML; sus datatables usan jQuery |
| daisyUI | https://daisyui.com/components/ | Clases CSS, plugin de Tailwind | MIT | Sí | Patrones sin JS (`<dialog>`, `<details>`, popover) |
| HyperUI | https://www.hyperui.dev | HTML con Tailwind v4 | MIT | Sí | Lo más fácil de portar; gráficos con Chart.js |
| shadcn.io | https://www.shadcn.io | React, Vue, Svelte, Solid | **Propietaria** | **No** | Solo consulta |
| Cult UI | https://www.cult-ui.com/docs | React, Tailwind, Motion | MIT | Sí | Efectos; Kanban |
| Magic UI | https://magicui.design/docs/components | React, Tailwind, Motion | MIT (Pro de pago) | Sí, salvo Pro | Efectos; Number Ticker |
| Aceternity UI | https://ui.aceternity.com/components | React, Next.js, Motion | **Licencia propia** | **No** | Efectos de marketing |

**Core del CDE:** Angular 17, `@angular/cdk`, Primer CSS y ViewComponents, Octicons, Stimulus y Turbo, **sin Tailwind**, gráficos con Chart.js. En el core todas son **referencia**: se porta la lógica y se descarta el aspecto.

## Anexo B · Componentes clasificados con enlaces verificados

Lo genera `0_Referencias/herramientas/verificar-enlaces-componentes_2026-10-26_222636Z/scripts/actualizar_skill.py` a partir de `datos/catalogo_componentes_NNNN.json`. No se edita a mano: si hay que corregir algo, se regenera y se sube la versión del skill.

<!-- catalogo:inicio -->
Generado: 2026-10-26 22:34 UTC. Datos: `verificar-enlaces-componentes_2026-10-26_222636Z/datos/catalogo_componentes_0001.json`.

- **1326 enlaces** de 19 fuentes en **84 tipos**. **Enlaces rotos: 0.**
- **Criterio de «funcional»:** HTTP 200 en el mismo dominio, sin 404 en título/h1 y título o h1 con el nombre del componente.
- **«Demo verificada»** (295): Chrome real (Playwright) encontró el control de la demo por su rol ARIA, también dentro de iframes. Las notas explican las demos con otra estructura.
- **Licencias:** ver el Anexo A.

### Índice del Anexo B (leer solo el rango del tipo)

Este índice termina en la línea 399. Para un componente, buscar su tipo o sus palabras clave aquí y leer **solo** sus líneas, por ejemplo con `Read offset=<desde> limit=<n>` o buscando `#### B · <Tipo>`.

| Familia | Tipo | Palabras clave (slugs) | Enlaces | Líneas |
|---|---|---|---|---|
| Formularios | Combobox y autocompletar | combobox, autocomplete, cascader | 12 | 403–418 |
| Formularios | Paleta de comandos (Command) | command | 4 | 420–427 |
| Formularios | Select (lista desplegable) | native-select, select, select-native, advanced-select, selects, listbox, halo-select | 22 | 429–454 |
| Formularios | Input de texto | input, input-group, text-field, input-addon, floating-label, input-field, inputs, border-beam-input … | 27 | 456–486 |
| Formularios | Búsqueda | search, search-input, searchbox, halo-search | 4 | 488–495 |
| Formularios | Textarea | textarea, text-area, textarea-autosize, textareas | 14 | 497–514 |
| Formularios | Checkbox | checkbox, checkbox-cards, checkbox-group, checkboxes | 18 | 516–537 |
| Formularios | Radio y choicebox | radio-group, radio, radio-cards, choicebox, radio-card-group, radio-button, radio-groups | 19 | 539–561 |
| Formularios | Switch y toggle | switch, toggle, toggle-button, swap, toggles, halo-switch | 23 | 563–589 |
| Formularios | Toggle group / control segmentado | toggle-group, segmented-control, segment-group, halo-segmented, halo-toggle-group | 12 | 591–606 |
| Formularios | Slider y rango | slider, range, advanced-range-slider, range-slider, range-inputs, angle-slider, circular-slider | 17 | 608–628 |
| Formularios | Input numérico | number-field, number-input, input-number, toggle-count, quantity-inputs | 9 | 630–642 |
| Formularios | OTP / PIN | input-otp, one-time-password-field, otp-field, pin-input, otp | 8 | 644–655 |
| Formularios | Contraseña | password-toggle-field, strong-password, toggle-password, password-input | 4 | 657–664 |
| Formularios | Teléfono | phone-input | 2 | 666–671 |
| Formularios | Tags input | tags, tags-input | 3 | 673–679 |
| Formularios | Selector de color | color-picker | 6 | 681–690 |
| Formularios | Valoración (rating) | rating, rating-group, ratings | 8 | 692–703 |
| Formularios | Campo, etiqueta y formulario | field, label, form, fieldset, editable, forms, validator, contact-forms … | 25 | 705–733 |
| Formularios | Selector de fecha | date-picker, date-selector, calendar-date-picker, date-pickers, date-range-picker, datepicker, advanced-datepicker, date-input | 13 | 735–751 |
| Formularios | Selector de hora | time-picker, timepicker | 3 | 753–759 |
| Formularios | Subida de archivos / dropzone | attachment, file-upload, dropzone, file-input, file-uploading-progress-form, file-uploaders, halo-dropzone | 16 | 761–780 |
| Formularios | Editor de texto enriquecido / código | editor, wysiwyg, text-editor, code-editor | 4 | 782–789 |
| Formularios | Firma, recorte de imagen y emoji | emoji-picker, signature-pad, image-crop, image-cropper | 6 | 791–803 |
| Calendario y planificación | Calendario | calendar, event-calendar, mini-calendar, scheduler | 12 | 805–820 |
| Calendario y planificación | Gantt | gantt | 3 | 822–828 |
| Calendario y planificación | Kanban | kanban, kanban-board | 4 | 830–837 |
| Calendario y planificación | Línea de tiempo (timeline) | timeline, timelines | 8 | 839–850 |
| Calendario y planificación | Tiempo relativo / temporizador | relative-time, countdown, timer | 5 | 852–863 |
| Botones | Botón | button, icon-button, close-button, floating-action-button, speed-dial, buttons, fab, copy-button … | 27 | 865–895 |
| Botones | Grupo de botones | button-group, button-groups, gradient-button-group | 8 | 897–911 |
| Navegación | Breadcrumb (migas) | breadcrumb, breadcrumbs | 11 | 913–927 |
| Navegación | Paginación | pagination | 11 | 929–943 |
| Navegación | Pestañas (tabs) | tabs, tab-nav, tab-navigation, tab, direction-aware-tabs, halo-tabs | 20 | 945–968 |
| Navegación | Sidebar / menú vertical | sidebar, side-menu, vertical-menu | 8 | 970–981 |
| Navegación | Barra de navegación / mega menú | menubar, navigation-menu, navbar, app-bar, bottom-navigation, mega-menu, navs, megamenu … | 25 | 983–1011 |
| Navegación | Menú desplegable / contextual | context-menu, dropdown-menu, menu, dropdown, dropdowns | 22 | 1013–1038 |
| Navegación | Stepper / pasos | stepper, steps, wizard-expandable | 9 | 1040–1052 |
| Navegación | Scrollspy / índice | scrollspy, toc | 3 | 1054–1060 |
| Navegación | Dock | dock, menu-dock, floating-dock | 6 | 1062–1071 |
| Navegación | Toolbar | toolbar, action-bar, collab-toolbar, toolbar-expandable | 5 | 1073–1084 |
| Overlays | Diálogo / modal | dialog, dialog-stack, modal, modals, hero-video-dialog, animated-modal | 18 | 1086–1107 |
| Overlays | Diálogo de confirmación | alert-dialog, confirmation | 7 | 1109–1119 |
| Overlays | Drawer / sheet / panel lateral | drawer, sheet, offcanvas, floating-panel, family-drawer, side-panel | 18 | 1121–1142 |
| Overlays | Popover | popover, popper | 14 | 1144–1161 |
| Overlays | Fondo de overlay (backdrop) | backdrop | 1 | 1163–1167 |
| Overlays | Tooltip | tooltip, tooltips, animated-tooltip, hint, toggle-tooltip, tooltip-card | 18 | 1169–1190 |
| Overlays | Hover card / vista previa | hover-card, preview-card, link-preview | 8 | 1192–1203 |
| Overlays | Tour guiado | tour | 1 | 1205–1212 |
| Datos | Tabla | table, tables | 14 | 1214–1231 |
| Datos | Data table / data grid | data-table, data-grid, datatables | 6 | 1233–1242 |
| Datos | Filtros | filters, filter | 3 | 1244–1250 |
| Datos | Árbol (tree view) | tree, tree-view, file-tree, json-tree-view | 9 | 1252–1264 |
| Datos | Lista y lista ordenable | item, data-list, sortable, list, transfer-list, list-group, lists, drag-and-drop … | 19 | 1266–1288 |
| Datos | Avatar | avatar, avatar-stack, avatar-group, presence, collab-avatar, avatar-circles | 17 | 1290–1310 |
| Datos | Badge / chip / estado | badge, pill, status, chip, indicators, indicator, badges, halo-badge … | 23 | 1312–1338 |
| Datos | Estadística / KPI | ticker, display-value, stat, stats, rolling-number, number-ticker | 7 | 1340–1350 |
| Datos | Kbd (atajo de teclado) | kbd, keyboard-table | 10 | 1352–1365 |
| Datos | Bloque de código / snippet | code-block, code, snippet, diff, mockup-code, terminal, code-comparison | 15 | 1367–1385 |
| Datos | Carrusel | carousel, feature-carousel, loading-carousel, logo-carousel, three-d-carousel, apple-cards-carousel | 13 | 1387–1403 |
| Datos | Código QR | qr-code | 3 | 1405–1414 |
| Feedback | Alerta / callout / banner | alert, callout, announcement, banner, alerts, announcements, banners, sticky-banner | 21 | 1416–1440 |
| Feedback | Toast / notificación | toast, sonner, notification, snackbar, toast-notifications, toasts, halo-notification, halo-toast … | 18 | 1442–1463 |
| Feedback | Progreso / medidor | progress, meter, progress-bar, progress-circle, radial-progress, progress-bars, circular-progress, halo-progress … | 20 | 1465–1488 |
| Feedback | Spinner / cargando | spinner, spinners, loading, loaders, loader, multi-step-loader | 13 | 1490–1506 |
| Feedback | Skeleton | skeleton | 10 | 1508–1521 |
| Feedback | Estado vacío (empty) | empty, empty-content, empty-states | 6 | 1523–1535 |
| Layout | Tarjeta (card) | card, cards, halo-card, minimal-card, shadow-card, evervault-card, expandable-card | 18 | 1537–1558 |
| Layout | Acordeón / colapsable | accordion, collapsible, collapse, accordions, expandable, intro-disclosure | 24 | 1560–1587 |
| Layout | Separador | separator, divider, hr, dividers | 12 | 1589–1604 |
| Layout | Paneles redimensionables (splitter) | resizable, splitter, layout-splitter | 5 | 1606–1614 |
| Layout | Área de scroll | scroll-area, custom-scrollbar, scroll-fade | 9 | 1616–1628 |
| Layout | Rejilla, pila y contenedor | aspect-ratio, box, container, flex, grid, inset, section, frame … | 31 | 1630–1664 |
| Layout | Iconos | icon-stack, icon-tile, icon, static-icons, file-icons | 5 | 1666–1677 |
| Medios | Mockups de dispositivos y navegador | device-mockups, devices, mockup-browser, mockup-phone, mockup-window, android, iphone, safari … | 17 | 1679–1699 |
| Medios | Comparador de imágenes | comparison, compare | 3 | 1701–1710 |
| Gráficos | Gráficos | chart, contribution-graph, charts, area-chart, bar-chart, barlist, category-bar, donut-chart … | 18 | 1712–1733 |
| Gráficos | Mapas y globos | datamaps, maps, map, globe, dotted-map, 3d-globe, github-globe, world-map | 9 | 1735–1750 |
| Tipografía | Tipografía y texto | marker, typography, blockquote, em, heading, link, quote, strong … | 31 | 1752–1789 |
| Medios | Imagen, vídeo y audio | image-zoom, video-player, image-list, gallery, images, video, media, audio-player … | 16 | 1791–1813 |
| Utilidades y accesibilidad | Utilidades y accesibilidad | direction, accessible-icon, portal, slot, visually-hidden, theme-switcher, clipboard, click-away-listener … | 27 | 1815–1848 |
| IA y chat | IA y chat | bubble, message, message-scroller, questionnaire, trace, file-type, sandbox, composer … | 71 | 1850–1927 |
| Marketing | Secciones de marketing | stories, footer, jumbotron, hero, blog-cards, carts, ctas, faqs … | 35 | 1929–1970 |
| Animación y efectos | Animación y efectos visuales | credit-card, cursor, deck, glimpse, marquee, reel, confetti, aura … | 217 | 1972–2193 |


### B · Formularios

#### B · Combobox y autocompletar

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Combobox | <https://ui.shadcn.com/docs/components/base/combobox> | ✔ funcional · demo verificada |
| ReUI | Shadcn Autocomplete | <https://reui.io/components/autocomplete> | ✔ funcional · demo verificada |
| ReUI | Shadcn Cascader | <https://reui.io/components/cascader> | ✔ funcional · demo verificada |
| ReUI | Shadcn Combobox | <https://reui.io/components/combobox> | ✔ funcional · demo verificada |
| Kibo UI | Combobox | <https://www.kibo-ui.com/components/combobox> | ✔ funcional · demo visible; el disparador es un botón con popover, sin role=combobox |
| Origin UI (coss ui) | Autocomplete | <https://coss.com/ui/docs/components/autocomplete> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Combobox | <https://coss.com/ui/docs/components/combobox> | ✔ funcional · demo verificada |
| Park UI | Combobox | <https://park-ui.com/docs/components/combobox> | ✔ funcional · demo verificada |
| Material UI | Autocomplete | <https://mui.com/material-ui/react-autocomplete/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS ComboBox (Autocomplete) | <https://preline.co/docs/components/combobox.html> | ✔ funcional · demo verificada |
| shadcn.io | Autocomplete for React | <https://www.shadcn.io/ui/autocomplete> | ✔ funcional · demo verificada |
| shadcn.io | Combobox for React | <https://www.shadcn.io/ui/combobox> | ✔ funcional · demo verificada |

#### B · Paleta de comandos (Command)

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Command | <https://ui.shadcn.com/docs/components/base/command> | ✔ funcional |
| ReUI | Shadcn Command | <https://reui.io/components/command> | ✔ funcional |
| Origin UI (coss ui) | Command | <https://coss.com/ui/docs/components/command> | ✔ funcional |
| shadcn.io | Command for React | <https://www.shadcn.io/ui/command> | ✔ funcional |

#### B · Select (lista desplegable)

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Native Select | <https://ui.shadcn.com/docs/components/base/native-select> | ✔ funcional · demo verificada |
| shadcn/ui | Select | <https://ui.shadcn.com/docs/components/base/select> | ✔ funcional · demo verificada |
| Radix UI (Primitives) | Select | <https://www.radix-ui.com/primitives/docs/components/select> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Select | <https://www.radix-ui.com/themes/docs/components/select> | ✔ funcional · demo verificada |
| ReUI | Shadcn Native Select | <https://reui.io/components/native-select> | ✔ funcional · demo verificada |
| ReUI | Shadcn Select | <https://reui.io/components/select> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Select | <https://coss.com/ui/docs/components/select> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Select | <https://coss.com/origin/select> | ✔ funcional · demo verificada |
| Park UI | Select | <https://park-ui.com/docs/components/select> | ✔ funcional · demo verificada |
| Material UI | Select | <https://mui.com/material-ui/react-select/> | ✔ funcional · demo verificada |
| Tremor | Select | <https://tremor.so/docs/inputs/select> | ✔ funcional · demo verificada |
| Tremor | Select Native | <https://tremor.so/docs/inputs/select-native> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Select - Flowbite | <https://flowbite.com/docs/forms/select/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Advanced Select | <https://preline.co/docs/components/advanced-select.html> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Select | <https://preline.co/docs/components/select.html> | ✔ funcional · demo verificada |
| daisyUI | Select | <https://daisyui.com/components/select/> | ✔ funcional · demo verificada |
| HyperUI | Selects | <https://hyperui.dev/components/application/selects/> | ✔ funcional · demo verificada |
| HyperUI | Selects | <https://hyperui.dev/components/neobrutalism/selects/> | ✔ funcional · demo verificada |
| shadcn.io | Listbox for React | <https://www.shadcn.io/ui/listbox> | ✔ funcional · demo verificada |
| shadcn.io | Native Select for React | <https://www.shadcn.io/ui/native-select> | ✔ funcional · demo verificada |
| shadcn.io | Select for React | <https://www.shadcn.io/ui/select> | ✔ funcional · demo verificada |
| Cult UI | Halo Select | <https://www.cult-ui.com/docs/components/halo-select> | ✔ funcional · demo verificada |

#### B · Input de texto

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Input | <https://ui.shadcn.com/docs/components/base/input> | ✔ funcional · demo verificada |
| shadcn/ui | Input Group | <https://ui.shadcn.com/docs/components/base/input-group> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Text Field | <https://www.radix-ui.com/themes/docs/components/text-field> | ✔ funcional · demo verificada |
| ReUI | Shadcn Input | <https://reui.io/components/input> | ✔ funcional · demo verificada |
| ReUI | Shadcn Input Group | <https://reui.io/components/input-group> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Input | <https://coss.com/ui/docs/components/input> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Input Group | <https://coss.com/ui/docs/components/input-group> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Input | <https://coss.com/origin/input> | ✔ funcional · demo verificada |
| Park UI | Input | <https://park-ui.com/docs/components/input> | ✔ funcional · demo verificada |
| Park UI | Input Addon | <https://park-ui.com/docs/components/input-addon> | ✔ funcional · demo verificada |
| Park UI | Input Group | <https://park-ui.com/docs/components/input-group> | ✔ funcional · demo verificada |
| Material UI | Text Field | <https://mui.com/material-ui/react-text-field/> | ✔ funcional · demo verificada |
| Tremor | Input | <https://tremor.so/docs/inputs/input> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Floating Label - Flowbite | <https://flowbite.com/docs/forms/floating-label/> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Input Field - Flowbite | <https://flowbite.com/docs/forms/input-field/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Input | <https://preline.co/docs/components/input.html> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Input Group | <https://preline.co/docs/components/input-group.html> | ✔ funcional · demo verificada |
| daisyUI | Text Input | <https://daisyui.com/components/input/> | ✔ funcional · demo verificada |
| HyperUI | Inputs | <https://hyperui.dev/components/application/inputs/> | ✔ funcional · demo verificada |
| HyperUI | Inputs | <https://hyperui.dev/components/neobrutalism/inputs/> | ✔ funcional · demo verificada |
| shadcn.io | Input for React | <https://www.shadcn.io/ui/input> | ✔ funcional · demo verificada |
| shadcn.io | Input Group for React | <https://www.shadcn.io/ui/input-group> | ✔ funcional · demo verificada |
| Cult UI | Border Beam Input | <https://www.cult-ui.com/docs/components/border-beam-input> | ✔ funcional · demo verificada |
| Cult UI | Halo Field | <https://www.cult-ui.com/docs/components/halo-field> | ✔ funcional · demo verificada |
| Cult UI | Halo Input | <https://www.cult-ui.com/docs/components/halo-input> | ✔ funcional · demo verificada |
| Aceternity UI | Gooey Input | <https://ui.aceternity.com/components/gooey-input> | ✔ funcional · demo verificada |
| Aceternity UI | Placeholders And Vanish Input | <https://ui.aceternity.com/components/placeholders-and-vanish-input> | ✔ funcional · demo verificada |

#### B · Búsqueda

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Origin UI (legacy) | Search component | <https://coss.com/origin/search> | ✔ funcional |
| Flowbite | Tailwind CSS Search Input - Flowbite | <https://flowbite.com/docs/forms/search-input/> | ✔ funcional |
| Preline UI | Tailwind CSS Searchbox (Command Palette) | <https://preline.co/docs/components/searchbox.html> | ✔ funcional |
| Cult UI | Halo Search | <https://www.cult-ui.com/docs/components/halo-search> | ✔ funcional |

#### B · Textarea

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Textarea | <https://ui.shadcn.com/docs/components/base/textarea> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Text Area | <https://www.radix-ui.com/themes/docs/components/text-area> | ✔ funcional · demo verificada |
| ReUI | Shadcn Textarea | <https://reui.io/components/textarea> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Textarea | <https://coss.com/ui/docs/components/textarea> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Textarea | <https://coss.com/origin/textarea> | ✔ funcional · demo verificada |
| Park UI | Textarea | <https://park-ui.com/docs/components/textarea> | ✔ funcional · demo verificada |
| Material UI | Textarea Autosize | <https://mui.com/material-ui/react-textarea-autosize/> | ✔ funcional · demo verificada |
| Tremor | Textarea | <https://tremor.so/docs/inputs/textarea> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Textarea - Flowbite | <https://flowbite.com/docs/forms/textarea/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Textarea | <https://preline.co/docs/components/textarea.html> | ✔ funcional · demo verificada |
| daisyUI | Textarea | <https://daisyui.com/components/textarea/> | ✔ funcional · demo verificada |
| HyperUI | Textareas | <https://hyperui.dev/components/application/textareas/> | ✔ funcional · demo verificada |
| HyperUI | Textareas | <https://hyperui.dev/components/neobrutalism/textareas/> | ✔ funcional · demo verificada |
| shadcn.io | Textarea for React | <https://www.shadcn.io/ui/textarea> | ✔ funcional · demo verificada |

#### B · Checkbox

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Checkbox | <https://ui.shadcn.com/docs/components/base/checkbox> | ✔ funcional · demo verificada |
| Radix UI (Primitives) | Checkbox | <https://www.radix-ui.com/primitives/docs/components/checkbox> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Checkbox | <https://www.radix-ui.com/themes/docs/components/checkbox> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Checkbox Cards | <https://www.radix-ui.com/themes/docs/components/checkbox-cards> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Checkbox Group | <https://www.radix-ui.com/themes/docs/components/checkbox-group> | ✔ funcional · demo verificada |
| ReUI | Shadcn Checkbox | <https://reui.io/components/checkbox> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Checkbox | <https://coss.com/ui/docs/components/checkbox> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Checkbox Group | <https://coss.com/ui/docs/components/checkbox-group> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Checkbox | <https://coss.com/origin/checkbox> | ✔ funcional · demo verificada |
| Park UI | Checkbox | <https://park-ui.com/docs/components/checkbox> | ✔ funcional · demo verificada |
| Material UI | Checkbox | <https://mui.com/material-ui/react-checkbox/> | ✔ funcional · demo verificada |
| Tremor | Checkbox | <https://tremor.so/docs/inputs/checkbox> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Checkbox - Flowbite | <https://flowbite.com/docs/forms/checkbox/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Checkbox | <https://preline.co/docs/components/checkbox.html> | ✔ funcional · demo verificada |
| daisyUI | Checkbox | <https://daisyui.com/components/checkbox/> | ✔ funcional · demo verificada |
| HyperUI | Checkboxes | <https://hyperui.dev/components/application/checkboxes/> | ✔ funcional · demo verificada |
| HyperUI | Checkboxes | <https://hyperui.dev/components/neobrutalism/checkboxes/> | ✔ funcional · demo verificada |
| shadcn.io | Checkbox for React | <https://www.shadcn.io/ui/checkbox> | ✔ funcional · demo verificada |

#### B · Radio y choicebox

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Radio Group | <https://ui.shadcn.com/docs/components/base/radio-group> | ✔ funcional · demo verificada |
| Radix UI (Primitives) | Radio Group | <https://www.radix-ui.com/primitives/docs/components/radio-group> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Radio | <https://www.radix-ui.com/themes/docs/components/radio> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Radio Cards | <https://www.radix-ui.com/themes/docs/components/radio-cards> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Radio Group | <https://www.radix-ui.com/themes/docs/components/radio-group> | ✔ funcional · demo verificada |
| ReUI | Shadcn Radio Group | <https://reui.io/components/radio-group> | ✔ funcional · demo verificada |
| Kibo UI | Choicebox | <https://www.kibo-ui.com/components/choicebox> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Radio Group | <https://coss.com/ui/docs/components/radio-group> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Radio | <https://coss.com/origin/radio> | ✔ funcional · demo verificada |
| Park UI | Radio Card Group | <https://park-ui.com/docs/components/radio-card-group> | ✔ funcional · demo verificada |
| Park UI | Radio Group | <https://park-ui.com/docs/components/radio-group> | ✔ funcional · demo verificada |
| Material UI | Radio Group | <https://mui.com/material-ui/react-radio-button/> | ✔ funcional · demo verificada |
| Tremor | Radio Card Group | <https://tremor.so/docs/inputs/radio-card-group> | ✔ funcional · demo verificada |
| Tremor | Radio Group | <https://tremor.so/docs/inputs/radio-group> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Radio - Flowbite | <https://flowbite.com/docs/forms/radio/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Radio | <https://preline.co/docs/components/radio.html> | ✔ funcional · demo verificada |
| daisyUI | Radio | <https://daisyui.com/components/radio/> | ✔ funcional · demo verificada |
| HyperUI | Radio Groups | <https://hyperui.dev/components/application/radio-groups/> | ✔ funcional · demo verificada |
| shadcn.io | Radio Group for React | <https://www.shadcn.io/ui/radio-group> | ✔ funcional · demo verificada |

#### B · Switch y toggle

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Switch | <https://ui.shadcn.com/docs/components/base/switch> | ✔ funcional · demo verificada |
| shadcn/ui | Toggle | <https://ui.shadcn.com/docs/components/base/toggle> | ✔ funcional · demo verificada |
| Radix UI (Primitives) | Switch | <https://www.radix-ui.com/primitives/docs/components/switch> | ✔ funcional · demo verificada |
| Radix UI (Primitives) | Toggle | <https://www.radix-ui.com/primitives/docs/components/toggle> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Switch | <https://www.radix-ui.com/themes/docs/components/switch> | ✔ funcional · demo verificada |
| ReUI | Shadcn Switch | <https://reui.io/components/switch> | ✔ funcional · demo verificada |
| ReUI | Shadcn Toggle | <https://reui.io/components/toggle> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Switch | <https://coss.com/ui/docs/components/switch> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Toggle | <https://coss.com/ui/docs/components/toggle> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Switch | <https://coss.com/origin/switch> | ✔ funcional · demo verificada |
| Park UI | Switch | <https://park-ui.com/docs/components/switch> | ✔ funcional · demo verificada |
| Material UI | Switch | <https://mui.com/material-ui/react-switch/> | ✔ funcional · demo verificada |
| Material UI | Toggle Button | <https://mui.com/material-ui/react-toggle-button/> | ✔ funcional · demo verificada |
| Tremor | Switch | <https://tremor.so/docs/inputs/switch> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Toggle - Flowbite | <https://flowbite.com/docs/forms/toggle/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Switch/Toggle | <https://preline.co/docs/components/switch.html> | ✔ funcional · demo verificada |
| daisyUI | Swap | <https://daisyui.com/components/swap/> | ✔ funcional · demo verificada |
| daisyUI | Toggle | <https://daisyui.com/components/toggle/> | ✔ funcional · demo verificada |
| HyperUI | Toggles | <https://hyperui.dev/components/application/toggles/> | ✔ funcional · demo verificada |
| shadcn.io | Swap for React | <https://www.shadcn.io/ui/swap> | ✔ funcional · demo verificada |
| shadcn.io | Switch for React | <https://www.shadcn.io/ui/switch> | ✔ funcional · demo verificada |
| shadcn.io | Toggle for React | <https://www.shadcn.io/ui/toggle> | ✔ funcional · demo verificada |
| Cult UI | Halo Switch | <https://www.cult-ui.com/docs/components/halo-switch> | ✔ funcional · demo verificada |

#### B · Toggle group / control segmentado

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Toggle Group | <https://ui.shadcn.com/docs/components/base/toggle-group> | ✔ funcional |
| Radix UI (Primitives) | Toggle Group | <https://www.radix-ui.com/primitives/docs/components/toggle-group> | ✔ funcional |
| Radix UI (Themes) | Segmented Control | <https://www.radix-ui.com/themes/docs/components/segmented-control> | ✔ funcional |
| ReUI | Shadcn Toggle Group | <https://reui.io/components/toggle-group> | ✔ funcional |
| Origin UI (coss ui) | Segmented Control | <https://coss.com/ui/docs/components/segmented-control> | ✔ funcional |
| Origin UI (coss ui) | Toggle Group | <https://coss.com/ui/docs/components/toggle-group> | ✔ funcional |
| Park UI | Segment Group | <https://park-ui.com/docs/components/segment-group> | ✔ funcional |
| Park UI | Toggle Group | <https://park-ui.com/docs/components/toggle-group> | ✔ funcional |
| shadcn.io | Segment Group for React | <https://www.shadcn.io/ui/segment-group> | ✔ funcional |
| shadcn.io | Toggle Group for React | <https://www.shadcn.io/ui/toggle-group> | ✔ funcional |
| Cult UI | Halo Segmented | <https://www.cult-ui.com/docs/components/halo-segmented> | ✔ funcional |
| Cult UI | Halo Toggle Group | <https://www.cult-ui.com/docs/components/halo-toggle-group> | ✔ funcional |

#### B · Slider y rango

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Slider | <https://ui.shadcn.com/docs/components/base/slider> | ✔ funcional · demo verificada |
| Radix UI (Primitives) | Slider | <https://www.radix-ui.com/primitives/docs/components/slider> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Slider | <https://www.radix-ui.com/themes/docs/components/slider> | ✔ funcional · demo verificada |
| ReUI | Shadcn Slider | <https://reui.io/components/slider> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Slider | <https://coss.com/ui/docs/components/slider> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Slider | <https://coss.com/origin/slider> | ✔ funcional · demo verificada |
| Park UI | Slider | <https://park-ui.com/docs/components/slider> | ✔ funcional · demo verificada |
| Material UI | Slider | <https://mui.com/material-ui/react-slider/> | ✔ funcional · demo verificada |
| Tremor | Slider | <https://tremor.so/docs/inputs/slider> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Range Slider - Flowbite | <https://flowbite.com/docs/forms/range/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Range Slider Plugin | <https://preline.co/docs/components/advanced-range-slider.html> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Range Slider | <https://preline.co/docs/components/range-slider.html> | ✔ funcional · demo verificada |
| daisyUI | Range slider | <https://daisyui.com/components/range/> | ✔ funcional · demo verificada |
| HyperUI | Range Inputs | <https://hyperui.dev/components/application/range-inputs/> | ✔ funcional · demo verificada |
| shadcn.io | Angle Slider for React | <https://www.shadcn.io/ui/angle-slider> | ✔ funcional · demo verificada |
| shadcn.io | Circular Slider for React | <https://www.shadcn.io/ui/circular-slider> | ✔ funcional · demo verificada |
| shadcn.io | Slider for React | <https://www.shadcn.io/ui/slider> | ✔ funcional · demo verificada |

#### B · Input numérico

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Number Field | <https://reui.io/components/number-field> | ✔ funcional |
| Origin UI (coss ui) | Number Field | <https://coss.com/ui/docs/components/number-field> | ✔ funcional |
| Park UI | Number Input | <https://park-ui.com/docs/components/number-input> | ✔ funcional |
| Material UI | Number Field | <https://mui.com/material-ui/react-number-field/> | ✔ funcional |
| Flowbite | Tailwind CSS Number Input - Flowbite | <https://flowbite.com/docs/forms/number-input/> | ✔ funcional |
| Preline UI | Tailwind CSS Input Number | <https://preline.co/docs/components/input-number.html> | ✔ funcional |
| Preline UI | Tailwind CSS Toggle Count | <https://preline.co/docs/components/toggle-count.html> | ✔ funcional |
| HyperUI | Quantity Inputs | <https://hyperui.dev/components/application/quantity-inputs/> | ✔ funcional |
| shadcn.io | Number Input for React | <https://www.shadcn.io/ui/number-input> | ✔ funcional |

#### B · OTP / PIN

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Input OTP | <https://ui.shadcn.com/docs/components/base/input-otp> | ✔ funcional |
| Radix UI (Primitives) | One-Time Password Field | <https://www.radix-ui.com/primitives/docs/components/one-time-password-field> | ✔ funcional |
| ReUI | Shadcn Input Otp | <https://reui.io/components/input-otp> | ✔ funcional |
| Origin UI (coss ui) | OTP Field | <https://coss.com/ui/docs/components/otp-field> | ✔ funcional |
| Park UI | Pin Input | <https://park-ui.com/docs/components/pin-input> | ✔ funcional |
| Preline UI | Tailwind CSS PIN Input | <https://preline.co/docs/components/pin-input.html> | ✔ funcional |
| daisyUI | OTP | <https://daisyui.com/components/otp/> | ✔ funcional |
| shadcn.io | Input OTP for React | <https://www.shadcn.io/ui/input-otp> | ✔ funcional |

#### B · Contraseña

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Radix UI (Primitives) | Password Toggle Field | <https://www.radix-ui.com/primitives/docs/components/password-toggle-field> | ✔ funcional |
| Preline UI | Tailwind CSS Strong Password | <https://preline.co/docs/components/strong-password.html> | ✔ funcional |
| Preline UI | Tailwind CSS Toggle Password | <https://preline.co/docs/components/toggle-password.html> | ✔ funcional |
| shadcn.io | Password Input for React | <https://www.shadcn.io/ui/password-input> | ✔ funcional |

#### B · Teléfono

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Phone Input | <https://reui.io/components/phone-input> | ✔ funcional |
| Flowbite | Tailwind CSS Phone Input - Flowbite | <https://flowbite.com/docs/forms/phone-input/> | ✔ funcional |

#### B · Tags input

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Kibo UI | Tags | <https://www.kibo-ui.com/components/tags> | ✔ funcional |
| Park UI | Tags Input | <https://park-ui.com/docs/components/tags-input> | ✔ funcional |
| shadcn.io | Tags Input for React | <https://www.shadcn.io/ui/tags-input> | ✔ funcional |

#### B · Selector de color

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Color Picker: Area, Sliders, OKLCH Fields and Swatche | <https://reui.io/components/color-picker> | ✔ funcional |
| Kibo UI | Color Picker | <https://www.kibo-ui.com/components/color-picker> | ✔ funcional |
| Park UI | Color Picker (WIP) | <https://park-ui.com/docs/components/color-picker> | ✔ funcional |
| Preline UI | Tailwind CSS Color Picker | <https://preline.co/docs/components/color-picker.html> | ✔ funcional |
| shadcn.io | Color Picker for React | <https://www.shadcn.io/ui/color-picker> | ✔ funcional |
| Cult UI | Color Picker | <https://www.cult-ui.com/docs/components/color-picker> | ✔ funcional |

#### B · Valoración (rating)

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Rating | <https://reui.io/components/rating> | ✔ funcional |
| Kibo UI | Rating | <https://www.kibo-ui.com/components/rating> | ✔ funcional |
| Park UI | Rating Group | <https://park-ui.com/docs/components/rating-group> | ✔ funcional |
| Material UI | Rating | <https://mui.com/material-ui/react-rating/> | ✔ funcional |
| Flowbite | Tailwind CSS Rating - Flowbite | <https://flowbite.com/docs/components/rating/> | ✔ funcional |
| Preline UI | Tailwind CSS Ratings | <https://preline.co/docs/components/ratings.html> | ✔ funcional |
| daisyUI | Rating | <https://daisyui.com/components/rating/> | ✔ funcional |
| shadcn.io | Rating for React | <https://www.shadcn.io/ui/rating> | ✔ funcional |

#### B · Campo, etiqueta y formulario

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Field | <https://ui.shadcn.com/docs/components/base/field> | ✔ funcional |
| shadcn/ui | Label | <https://ui.shadcn.com/docs/components/base/label> | ✔ funcional |
| Radix UI (Primitives) | Form | <https://www.radix-ui.com/primitives/docs/components/form> | ✔ funcional |
| Radix UI (Primitives) | Label | <https://www.radix-ui.com/primitives/docs/components/label> | ✔ funcional |
| ReUI | Shadcn Field | <https://reui.io/components/field> | ✔ funcional |
| ReUI | Shadcn Label | <https://reui.io/components/label> | ✔ funcional |
| Origin UI (coss ui) | Field | <https://coss.com/ui/docs/components/field> | ✔ funcional |
| Origin UI (coss ui) | Fieldset | <https://coss.com/ui/docs/components/fieldset> | ✔ funcional |
| Origin UI (coss ui) | Form | <https://coss.com/ui/docs/components/form> | ✔ funcional |
| Origin UI (coss ui) | Label | <https://coss.com/ui/docs/components/label> | ✔ funcional |
| Park UI | Editable | <https://park-ui.com/docs/components/editable> | ✔ funcional |
| Park UI | Field | <https://park-ui.com/docs/components/field> | ✔ funcional |
| Park UI | Fieldset | <https://park-ui.com/docs/components/fieldset> | ✔ funcional |
| Tremor | Label | <https://tremor.so/docs/inputs/label> | ✔ funcional |
| Flowbite | Tailwind CSS Forms - Flowbite | <https://flowbite.com/docs/components/forms/> | ✔ funcional |
| daisyUI | Fieldset | <https://daisyui.com/components/fieldset/> | ✔ funcional |
| daisyUI | Label | <https://daisyui.com/components/label/> | ✔ funcional |
| daisyUI | Validator | <https://daisyui.com/components/validator/> | ✔ funcional |
| HyperUI | Contact Forms | <https://hyperui.dev/components/marketing/contact-forms/> | ✔ funcional |
| shadcn.io | Editable for React | <https://www.shadcn.io/ui/editable> | ✔ funcional |
| shadcn.io | Field for React | <https://www.shadcn.io/ui/field> | ✔ funcional |
| shadcn.io | Form | <https://www.shadcn.io/ui/form> | ✔ funcional |
| shadcn.io | Label for React | <https://www.shadcn.io/ui/label> | ✔ funcional |
| Cult UI | Popover Form | <https://www.cult-ui.com/docs/components/popover-form> | ✔ funcional |
| Aceternity UI | Signup Form | <https://ui.aceternity.com/components/signup-form> | ✔ funcional |

#### B · Selector de fecha

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Date Picker | <https://ui.shadcn.com/docs/components/base/date-picker> | ✔ funcional · demo verificada |
| ReUI | Shadcn Date Selector | <https://reui.io/components/date-selector> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Date Picker | <https://coss.com/ui/docs/components/date-picker> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Calendar & Date picker | <https://coss.com/origin/calendar-date-picker> | ✔ funcional · demo verificada |
| Park UI | Date Picker (WIP) | <https://park-ui.com/docs/components/date-picker> | ✔ funcional · demo verificada |
| MUI X | MUI X Date and Time Pickers | <https://mui.com/x/react-date-pickers/> | ✔ funcional · demo verificada |
| Tremor | Date Picker | <https://tremor.so/docs/inputs/date-picker> | ✔ funcional · demo verificada |
| Tremor | Date Range Picker | <https://tremor.so/docs/inputs/date-range-picker> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Datepicker - Flowbite | <https://flowbite.com/docs/components/datepicker/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Datepicker JavaScript Plugin | <https://preline.co/docs/components/advanced-datepicker.html> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Datepicker UI | <https://preline.co/docs/components/datepicker.html> | ✔ funcional · demo verificada |
| shadcn.io | Date Input for React | <https://www.shadcn.io/ui/date-input> | ✔ funcional · demo verificada |
| shadcn.io | Date Picker for React | <https://www.shadcn.io/ui/date-picker> | ✔ funcional · demo verificada |

#### B · Selector de hora

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Time Picker: Columns, Typed Input, Steps and Bounds | <https://reui.io/components/time-picker> | ✔ funcional |
| Flowbite | Tailwind CSS Timepicker - Flowbite | <https://flowbite.com/docs/forms/timepicker/> | ✔ funcional |
| Preline UI | Tailwind CSS Time Picker | <https://preline.co/docs/components/time-picker.html> | ✔ funcional |

#### B · Subida de archivos / dropzone

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Attachment | <https://ui.shadcn.com/docs/components/base/attachment> | ✔ funcional · muestra adjuntos; no incluye la subida |
| ReUI | Shadcn Attachment | <https://reui.io/components/attachment> | ✔ funcional · demo verificada |
| ReUI | Shadcn File Upload | <https://reui.io/components/file-upload> | ✔ funcional · demo verificada |
| Kibo UI | Dropzone | <https://www.kibo-ui.com/components/dropzone> | ✔ funcional · demo verificada |
| Origin UI (legacy) | File upload | <https://coss.com/origin/file-upload> | ✔ funcional · demo verificada |
| Park UI | File Upload | <https://park-ui.com/docs/components/file-upload> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS File Input - Flowbite | <https://flowbite.com/docs/forms/file-input/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS File Input | <https://preline.co/docs/components/file-input.html> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS File Upload | <https://preline.co/docs/components/file-upload.html> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS File Uploading Progress | <https://preline.co/docs/components/file-uploading-progress-form.html> | ✔ funcional · muestra el progreso de subida; sin input de archivo |
| daisyUI | File Input | <https://daisyui.com/components/file-input/> | ✔ funcional · demo verificada |
| HyperUI | File Uploaders | <https://hyperui.dev/components/application/file-uploaders/> | ✔ funcional · demo verificada |
| shadcn.io | Attachment for React | <https://www.shadcn.io/ui/attachment> | ✔ funcional · muestra adjuntos; no incluye la subida |
| shadcn.io | File Upload for React | <https://www.shadcn.io/ui/file-upload> | ✔ funcional · demo verificada |
| Cult UI | Halo Dropzone | <https://www.cult-ui.com/docs/components/halo-dropzone> | ✔ funcional · demo verificada |
| Aceternity UI | File Upload | <https://ui.aceternity.com/components/file-upload> | ✔ funcional · demo verificada |

#### B · Editor de texto enriquecido / código

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Kibo UI | Editor | <https://www.kibo-ui.com/components/editor> | ✔ funcional |
| Flowbite | Tailwind CSS WYSIWYG Text Editor - Flowbite | <https://flowbite.com/docs/plugins/wysiwyg/> | ✔ funcional |
| Preline UI | Tailwind CSS WYSIWYG Editor | <https://preline.co/docs/components/text-editor.html> | ✔ funcional |
| shadcn.io | Code Editor for React | <https://www.shadcn.io/ui/code-editor> | ✔ funcional |

#### B · Firma, recorte de imagen y emoji

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Emoji Picker: Search, Skin Tones, Custom Emoji and Re | <https://reui.io/components/emoji-picker> | ✔ funcional |
| ReUI | Shadcn Signature Pad: Touch, Stylus, Forms and Export | <https://reui.io/components/signature-pad> | ✔ funcional |
| Kibo UI | Image Crop | <https://www.kibo-ui.com/components/image-crop> | ✔ funcional |
| Origin UI (legacy) | Image Cropper | <https://coss.com/origin/image-cropper> | ✔ funcional |
| shadcn.io | Image Cropper for React | <https://www.shadcn.io/ui/image-cropper> | ✔ funcional |
| shadcn.io | Signature Pad for React | <https://www.shadcn.io/ui/signature-pad> | ✔ funcional |


### B · Calendario y planificación

#### B · Calendario

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Calendar | <https://ui.shadcn.com/docs/components/base/calendar> | ✔ funcional |
| ReUI | Shadcn Calendar | <https://reui.io/components/calendar> | ✔ funcional |
| ReUI | Shadcn Event Calendar | <https://reui.io/components/event-calendar> | ✔ funcional |
| Kibo UI | Calendar | <https://www.kibo-ui.com/components/calendar> | ✔ funcional |
| Kibo UI | Mini Calendar | <https://www.kibo-ui.com/components/mini-calendar> | ✔ funcional |
| Origin UI (coss ui) | Calendar | <https://coss.com/ui/docs/components/calendar> | ✔ funcional |
| Origin UI (legacy) | Event calendar | <https://coss.com/origin/event-calendar> | ✔ funcional |
| MUI X | MUI X Scheduler | <https://mui.com/x/react-scheduler/> | ✔ funcional |
| Tremor | Calendar | <https://tremor.so/docs/inputs/calendar> | ✔ funcional |
| daisyUI | Calendar | <https://daisyui.com/components/calendar/> | ✔ funcional |
| shadcn.io | Calendar for React | <https://www.shadcn.io/ui/calendar> | ✔ funcional |
| shadcn.io | Mini Calendar for React | <https://www.shadcn.io/ui/mini-calendar> | ✔ funcional |

#### B · Gantt

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Gantt | <https://reui.io/components/gantt> | ✔ funcional |
| Kibo UI | Gantt | <https://www.kibo-ui.com/components/gantt> | ✔ funcional |
| shadcn.io | Gantt for React | <https://www.shadcn.io/ui/gantt> | ✔ funcional |

#### B · Kanban

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Kanban | <https://reui.io/components/kanban> | ✔ funcional |
| Kibo UI | Kanban | <https://www.kibo-ui.com/components/kanban> | ✔ funcional |
| shadcn.io | Kanban for React | <https://www.shadcn.io/ui/kanban> | ✔ funcional |
| Cult UI | Kanban Board | <https://www.cult-ui.com/docs/components/kanban-board> | ✔ funcional |

#### B · Línea de tiempo (timeline)

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Timeline | <https://reui.io/components/timeline> | ✔ funcional |
| Origin UI (legacy) | Timeline | <https://coss.com/origin/timeline> | ✔ funcional |
| Material UI | Timeline | <https://mui.com/material-ui/react-timeline/> | ✔ funcional |
| Flowbite | Tailwind CSS Timeline - Flowbite | <https://flowbite.com/docs/components/timeline/> | ✔ funcional |
| Preline UI | Tailwind CSS Timeline | <https://preline.co/docs/components/timeline.html> | ✔ funcional |
| daisyUI | Timeline | <https://daisyui.com/components/timeline/> | ✔ funcional |
| HyperUI | Timelines | <https://hyperui.dev/components/application/timelines/> | ✔ funcional |
| Aceternity UI | Timeline | <https://ui.aceternity.com/components/timeline> | ✔ funcional |

#### B · Tiempo relativo / temporizador

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Kibo UI | Relative Time | <https://www.kibo-ui.com/components/relative-time> | ✔ funcional |
| daisyUI | Countdown | <https://daisyui.com/components/countdown/> | ✔ funcional |
| shadcn.io | Relative Time for React | <https://www.shadcn.io/ui/relative-time> | ✔ funcional |
| shadcn.io | Timer for React | <https://www.shadcn.io/ui/timer> | ✔ funcional |
| Cult UI | Timer | <https://www.cult-ui.com/docs/components/timer> | ✔ funcional |


### B · Botones

#### B · Botón

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Button | <https://ui.shadcn.com/docs/components/base/button> | ✔ funcional |
| Radix UI (Themes) | Button | <https://www.radix-ui.com/themes/docs/components/button> | ✔ funcional |
| Radix UI (Themes) | Icon Button | <https://www.radix-ui.com/themes/docs/components/icon-button> | ✔ funcional |
| ReUI | Shadcn Button | <https://reui.io/components/button> | ✔ funcional |
| Origin UI (coss ui) | Button | <https://coss.com/ui/docs/components/button> | ✔ funcional |
| Origin UI (legacy) | Button | <https://coss.com/origin/button> | ✔ funcional |
| Park UI | Button | <https://park-ui.com/docs/components/button> | ✔ funcional |
| Park UI | Close Button | <https://park-ui.com/docs/components/close-button> | ✔ funcional |
| Park UI | Icon Button | <https://park-ui.com/docs/components/icon-button> | ✔ funcional |
| Material UI | Button | <https://mui.com/material-ui/react-button/> | ✔ funcional |
| Material UI | Floating Action Button | <https://mui.com/material-ui/react-floating-action-button/> | ✔ funcional |
| Material UI | Speed Dial | <https://mui.com/material-ui/react-speed-dial/> | ✔ funcional |
| Tremor | Button | <https://tremor.so/docs/ui/button> | ✔ funcional |
| Flowbite | Tailwind CSS Buttons - Flowbite | <https://flowbite.com/docs/components/buttons/> | ✔ funcional |
| Flowbite | Tailwind CSS Speed Dial - Flowbite | <https://flowbite.com/docs/components/speed-dial/> | ✔ funcional |
| Preline UI | Tailwind CSS Buttons | <https://preline.co/docs/components/buttons.html> | ✔ funcional |
| daisyUI | Button | <https://daisyui.com/components/button/> | ✔ funcional |
| daisyUI | FAB / Speed Dial | <https://daisyui.com/components/fab/> | ✔ funcional |
| HyperUI | Buttons | <https://hyperui.dev/components/marketing/buttons/> | ✔ funcional |
| HyperUI | Buttons | <https://hyperui.dev/components/neobrutalism/buttons/> | ✔ funcional |
| shadcn.io | Button for React | <https://www.shadcn.io/ui/button> | ✔ funcional |
| Cult UI | Copy Button | <https://www.cult-ui.com/docs/components/copy-button> | ✔ funcional |
| Cult UI | Family Button | <https://www.cult-ui.com/docs/components/family-button> | ✔ funcional |
| Cult UI | Halo Button | <https://www.cult-ui.com/docs/components/halo-button> | ✔ funcional |
| Cult UI | Texture Button | <https://www.cult-ui.com/docs/components/texture-button> | ✔ funcional |
| Aceternity UI | Stateful Button | <https://ui.aceternity.com/components/stateful-button> | ✔ funcional |
| Aceternity UI | Tailwind CSS buttons | <https://ui.aceternity.com/components/tailwindcss-buttons> | ✔ funcional |

#### B · Grupo de botones

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Button Group | <https://ui.shadcn.com/docs/components/base/button-group> | ✔ funcional |
| ReUI | Shadcn Button Group | <https://reui.io/components/button-group> | ✔ funcional |
| Material UI | Button Group | <https://mui.com/material-ui/react-button-group/> | ✔ funcional |
| Flowbite | Tailwind CSS Button Group - Flowbite | <https://flowbite.com/docs/components/button-group/> | ✔ funcional |
| Preline UI | Tailwind CSS Button Group | <https://preline.co/docs/components/button-group.html> | ✔ funcional |
| HyperUI | Button Groups | <https://hyperui.dev/components/application/button-groups/> | ✔ funcional |
| shadcn.io | Button Group for React | <https://www.shadcn.io/ui/button-group> | ✔ funcional |
| Cult UI | Gradient Button Group | <https://www.cult-ui.com/docs/components/gradient-button-group> | ✔ funcional |


### B · Navegación

#### B · Breadcrumb (migas)

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Breadcrumb | <https://ui.shadcn.com/docs/components/base/breadcrumb> | ✔ funcional |
| ReUI | Shadcn Breadcrumb | <https://reui.io/components/breadcrumb> | ✔ funcional |
| Origin UI (coss ui) | Breadcrumb | <https://coss.com/ui/docs/components/breadcrumb> | ✔ funcional |
| Origin UI (legacy) | Breadcrumb | <https://coss.com/origin/breadcrumb> | ✔ funcional |
| Park UI | Breadcrumb | <https://park-ui.com/docs/components/breadcrumb> | ✔ funcional |
| Material UI | Breadcrumbs | <https://mui.com/material-ui/react-breadcrumbs/> | ✔ funcional |
| Flowbite | Tailwind CSS Breadcrumbs - Flowbite | <https://flowbite.com/docs/components/breadcrumb/> | ✔ funcional |
| Preline UI | Tailwind CSS Breadcrumb | <https://preline.co/docs/components/breadcrumb.html> | ✔ funcional |
| daisyUI | Breadcrumbs | <https://daisyui.com/components/breadcrumbs/> | ✔ funcional |
| HyperUI | Breadcrumbs | <https://hyperui.dev/components/application/breadcrumbs/> | ✔ funcional |
| shadcn.io | Breadcrumb for React | <https://www.shadcn.io/ui/breadcrumb> | ✔ funcional |

#### B · Paginación

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Pagination | <https://ui.shadcn.com/docs/components/base/pagination> | ✔ funcional · demo verificada |
| ReUI | Shadcn Pagination | <https://reui.io/components/pagination> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Pagination | <https://coss.com/ui/docs/components/pagination> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Pagination | <https://coss.com/origin/pagination> | ✔ funcional · demo verificada |
| Park UI | Pagination | <https://park-ui.com/docs/components/pagination> | ✔ funcional · demo verificada |
| Material UI | Pagination | <https://mui.com/material-ui/react-pagination/> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Pagination - Flowbite | <https://flowbite.com/docs/components/pagination/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Pagination | <https://preline.co/docs/components/pagination.html> | ✔ funcional · demo verificada |
| daisyUI | Pagination | <https://daisyui.com/components/pagination/> | ✔ funcional · demo verificada |
| HyperUI | Pagination | <https://hyperui.dev/components/application/pagination/> | ✔ funcional · demo verificada |
| shadcn.io | Pagination for React | <https://www.shadcn.io/ui/pagination> | ✔ funcional · demo verificada |

#### B · Pestañas (tabs)

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Tabs | <https://ui.shadcn.com/docs/components/base/tabs> | ✔ funcional · demo verificada |
| Radix UI (Primitives) | Tabs | <https://www.radix-ui.com/primitives/docs/components/tabs> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Tab Nav | <https://www.radix-ui.com/themes/docs/components/tab-nav> | ✔ funcional · pestañas de enlaces (nav), sin tablist por diseño |
| Radix UI (Themes) | Tabs | <https://www.radix-ui.com/themes/docs/components/tabs> | ✔ funcional · demo verificada |
| ReUI | Shadcn Tabs | <https://reui.io/components/tabs> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Tabs | <https://coss.com/ui/docs/components/tabs> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Tabs | <https://coss.com/origin/tabs> | ✔ funcional · demo verificada |
| Park UI | Tabs | <https://park-ui.com/docs/components/tabs> | ✔ funcional · demo verificada |
| Material UI | Tabs | <https://mui.com/material-ui/react-tabs/> | ✔ funcional · demo verificada |
| Tremor | TabNavigation | <https://tremor.so/docs/ui/tab-navigation> | ✔ funcional · pestañas de enlaces (nav), sin tablist por diseño |
| Tremor | Tabs | <https://tremor.so/docs/ui/tabs> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Tabs - Flowbite | <https://flowbite.com/docs/components/tabs/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Tabs | <https://preline.co/docs/components/tabs.html> | ✔ funcional · demo verificada |
| daisyUI | Tabs | <https://daisyui.com/components/tab/> | ✔ funcional · demo verificada |
| HyperUI | Tabs | <https://hyperui.dev/components/application/tabs/> | ✔ funcional · demo verificada |
| HyperUI | Tabs | <https://hyperui.dev/components/neobrutalism/tabs/> | ✔ funcional · demo verificada |
| shadcn.io | Tabs for React | <https://www.shadcn.io/ui/tabs> | ✔ funcional · demo verificada |
| Cult UI | Direction Aware Tabs | <https://www.cult-ui.com/docs/components/direction-aware-tabs> | ✔ funcional · demo verificada |
| Cult UI | Halo Tabs | <https://www.cult-ui.com/docs/components/halo-tabs> | ✔ funcional · demo verificada |
| Aceternity UI | Animated Tabs | <https://ui.aceternity.com/components/tabs> | ✔ funcional · demo verificada |

#### B · Sidebar / menú vertical

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Sidebar | <https://ui.shadcn.com/docs/components/base/sidebar> | ✔ funcional |
| ReUI | Shadcn Sidebar | <https://reui.io/components/sidebar> | ✔ funcional |
| Flowbite | Tailwind CSS Sidebar - Flowbite | <https://flowbite.com/docs/components/sidebar/> | ✔ funcional |
| Preline UI | Tailwind CSS Sidebar | <https://preline.co/docs/components/sidebar.html> | ✔ funcional |
| HyperUI | Side Menu | <https://hyperui.dev/components/application/side-menu/> | ✔ funcional |
| HyperUI | Vertical Menu | <https://hyperui.dev/components/application/vertical-menu/> | ✔ funcional |
| shadcn.io | Sidebar for React | <https://www.shadcn.io/ui/sidebar> | ✔ funcional |
| Aceternity UI | Sidebar | <https://ui.aceternity.com/components/sidebar> | ✔ funcional |

#### B · Barra de navegación / mega menú

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Menubar | <https://ui.shadcn.com/docs/components/base/menubar> | ✔ funcional |
| shadcn/ui | Navigation Menu | <https://ui.shadcn.com/docs/components/base/navigation-menu> | ✔ funcional |
| Radix UI (Primitives) | Menu Bar | <https://www.radix-ui.com/primitives/docs/components/menubar> | ✔ funcional |
| Radix UI (Primitives) | Navigation Menu | <https://www.radix-ui.com/primitives/docs/components/navigation-menu> | ✔ funcional |
| ReUI | Shadcn Menubar | <https://reui.io/components/menubar> | ✔ funcional |
| ReUI | Shadcn Navigation Menu | <https://reui.io/components/navigation-menu> | ✔ funcional |
| Origin UI (legacy) | Navbar | <https://coss.com/origin/navbar> | ✔ funcional |
| Material UI | App Bar | <https://mui.com/material-ui/react-app-bar/> | ✔ funcional |
| Material UI | Bottom Navigation | <https://mui.com/material-ui/react-bottom-navigation/> | ✔ funcional |
| Material UI | Menubar | <https://mui.com/material-ui/react-menubar/> | ✔ funcional |
| Flowbite | Tailwind CSS Bottom Navigation - Flowbite | <https://flowbite.com/docs/components/bottom-navigation/> | ✔ funcional |
| Flowbite | Tailwind CSS Mega Menu - Flowbite | <https://flowbite.com/docs/components/mega-menu/> | ✔ funcional |
| Flowbite | Tailwind CSS Navbar - Flowbite | <https://flowbite.com/docs/components/navbar/> | ✔ funcional |
| Preline UI | Tailwind CSS Mega Menu | <https://preline.co/docs/components/mega-menu.html> | ✔ funcional |
| Preline UI | Tailwind CSS Navbar | <https://preline.co/docs/components/navbar.html> | ✔ funcional |
| Preline UI | Tailwind CSS Navs | <https://preline.co/docs/components/navs.html> | ✔ funcional |
| daisyUI | Megamenu | <https://daisyui.com/components/megamenu/> | ✔ funcional |
| daisyUI | Navbar | <https://daisyui.com/components/navbar/> | ✔ funcional |
| shadcn.io | Bottom Navigation for React | <https://www.shadcn.io/ui/bottom-navigation> | ✔ funcional |
| shadcn.io | Limelight Nav for React | <https://www.shadcn.io/ui/limelight-nav> | ✔ funcional |
| shadcn.io | Menubar for React | <https://www.shadcn.io/ui/menubar> | ✔ funcional |
| shadcn.io | Navigation Menu for React | <https://www.shadcn.io/ui/navigation-menu> | ✔ funcional |
| Aceternity UI | Floating Navbar | <https://ui.aceternity.com/components/floating-navbar> | ✔ funcional |
| Aceternity UI | Navbar Menu | <https://ui.aceternity.com/components/navbar-menu> | ✔ funcional |
| Aceternity UI | Resizable Navbar | <https://ui.aceternity.com/components/resizable-navbar> | ✔ funcional |

#### B · Menú desplegable / contextual

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Context Menu | <https://ui.shadcn.com/docs/components/base/context-menu> | ✔ funcional · demo verificada |
| shadcn/ui | Dropdown Menu | <https://ui.shadcn.com/docs/components/base/dropdown-menu> | ✔ funcional · demo verificada |
| Radix UI (Primitives) | Context Menu | <https://www.radix-ui.com/primitives/docs/components/context-menu> | ✔ funcional · demo verificada |
| Radix UI (Primitives) | Dropdown Menu | <https://www.radix-ui.com/primitives/docs/components/dropdown-menu> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Context Menu | <https://www.radix-ui.com/themes/docs/components/context-menu> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Dropdown Menu | <https://www.radix-ui.com/themes/docs/components/dropdown-menu> | ✔ funcional · demo verificada |
| ReUI | Shadcn Context Menu | <https://reui.io/components/context-menu> | ✔ funcional · demo verificada |
| ReUI | Shadcn Dropdown Menu | <https://reui.io/components/dropdown-menu> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Context Menu | <https://coss.com/ui/docs/components/context-menu> | ✔ funcional · se abre con clic derecho |
| Origin UI (coss ui) | Menu | <https://coss.com/ui/docs/components/menu> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Dropdown | <https://coss.com/origin/dropdown> | ✔ funcional · demo verificada |
| Park UI | Menu | <https://park-ui.com/docs/components/menu> | ✔ funcional · demo verificada |
| Material UI | Menu | <https://mui.com/material-ui/react-menu/> | ✔ funcional · demo verificada |
| Tremor | Dropdown Menu | <https://tremor.so/docs/inputs/dropdown-menu> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Dropdown - Flowbite | <https://flowbite.com/docs/components/dropdowns/> | ✔ funcional · plural/sinónimo en el título · disparador data-dropdown-toggle, sin aria-haspopup |
| Preline UI | Tailwind CSS Context Menu | <https://preline.co/docs/components/context-menu.html> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Dropdown | <https://preline.co/docs/components/dropdown.html> | ✔ funcional · demo verificada |
| daisyUI | Dropdown | <https://daisyui.com/components/dropdown/> | ✔ funcional · solo CSS (<details>/popover), sin aria-haspopup |
| daisyUI | Menu | <https://daisyui.com/components/menu/> | ✔ funcional · lista de menú sin disparador |
| HyperUI | Dropdowns | <https://hyperui.dev/components/application/dropdown/> | ✔ funcional · demo verificada |
| shadcn.io | Context Menu for React | <https://www.shadcn.io/ui/context-menu> | ✔ funcional · demo verificada |
| shadcn.io | Dropdown Menu for React | <https://www.shadcn.io/ui/dropdown-menu> | ✔ funcional · demo verificada |

#### B · Stepper / pasos

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Stepper | <https://reui.io/components/stepper> | ✔ funcional |
| Origin UI (legacy) | Stepper | <https://coss.com/origin/stepper> | ✔ funcional |
| Material UI | Stepper | <https://mui.com/material-ui/react-stepper/> | ✔ funcional |
| Flowbite | Tailwind CSS Stepper - Flowbite | <https://flowbite.com/docs/components/stepper/> | ✔ funcional |
| Preline UI | Tailwind CSS Stepper | <https://preline.co/docs/components/stepper.html> | ✔ funcional |
| daisyUI | Steps | <https://daisyui.com/components/steps/> | ✔ funcional |
| HyperUI | Steps | <https://hyperui.dev/components/application/steps/> | ✔ funcional |
| shadcn.io | Steps for React | <https://www.shadcn.io/ui/steps> | ✔ funcional |
| Cult UI | Wizard Expandable | <https://www.cult-ui.com/docs/components/wizard-expandable> | ✔ funcional |

#### B · Scrollspy / índice

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Scrollspy | <https://reui.io/components/scrollspy> | ✔ funcional |
| Preline UI | Tailwind CSS Scrollspy | <https://preline.co/docs/components/scrollspy.html> | ✔ funcional |
| shadcn.io | Table of Contents for React | <https://www.shadcn.io/ui/toc> | ✔ funcional · plural/sinónimo en el título |

#### B · Dock

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| daisyUI | Dock | <https://daisyui.com/components/dock/> | ✔ funcional |
| shadcn.io | Dock for React | <https://www.shadcn.io/ui/dock> | ✔ funcional |
| shadcn.io | Menu Dock for React | <https://www.shadcn.io/ui/menu-dock> | ✔ funcional |
| Cult UI | Dock | <https://www.cult-ui.com/docs/components/dock> | ✔ funcional |
| Magic UI | Dock | <https://magicui.design/docs/components/dock> | ✔ funcional |
| Aceternity UI | Floating Dock | <https://ui.aceternity.com/components/floating-dock> | ✔ funcional |

#### B · Toolbar

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Radix UI (Primitives) | Toolbar | <https://www.radix-ui.com/primitives/docs/components/toolbar> | ✔ funcional |
| Origin UI (coss ui) | Toolbar | <https://coss.com/ui/docs/components/toolbar> | ✔ funcional |
| shadcn.io | Action Bar for React | <https://www.shadcn.io/ui/action-bar> | ✔ funcional |
| Cult UI | Collab Toolbar | <https://www.cult-ui.com/docs/components/collab-toolbar> | ✔ funcional |
| Cult UI | Toolbar Expandable | <https://www.cult-ui.com/docs/components/toolbar-expandable> | ✔ funcional |


### B · Overlays

#### B · Diálogo / modal

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Dialog | <https://ui.shadcn.com/docs/components/base/dialog> | ✔ funcional · demo verificada |
| Radix UI (Primitives) | Dialog | <https://www.radix-ui.com/primitives/docs/components/dialog> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Dialog | <https://www.radix-ui.com/themes/docs/components/dialog> | ✔ funcional · demo verificada |
| ReUI | Shadcn Dialog | <https://reui.io/components/dialog> | ✔ funcional · demo verificada |
| Kibo UI | Dialog Stack | <https://www.kibo-ui.com/components/dialog-stack> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Dialog | <https://coss.com/ui/docs/components/dialog> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Dialog | <https://coss.com/origin/dialog> | ✔ funcional · demo verificada |
| Park UI | Dialog | <https://park-ui.com/docs/components/dialog> | ✔ funcional · demo verificada |
| Material UI | Dialog | <https://mui.com/material-ui/react-dialog/> | ✔ funcional · demo verificada |
| Material UI | Modal | <https://mui.com/material-ui/react-modal/> | ✔ funcional · demo verificada |
| Tremor | Dialog | <https://tremor.so/docs/ui/dialog> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Modal - Flowbite | <https://flowbite.com/docs/components/modal/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Modal | <https://preline.co/docs/components/modal.html> | ✔ funcional · demo verificada |
| daisyUI | Modal | <https://daisyui.com/components/modal/> | ✔ funcional · demo verificada |
| HyperUI | Modals | <https://hyperui.dev/components/application/modals/> | ✔ funcional · demo verificada |
| shadcn.io | Dialog for React | <https://www.shadcn.io/ui/dialog> | ✔ funcional · demo verificada |
| Magic UI | Hero Video Dialog | <https://magicui.design/docs/components/hero-video-dialog> | ✔ funcional · demo verificada |
| Aceternity UI | Animated Modal | <https://ui.aceternity.com/components/animated-modal> | ✔ funcional · demo verificada |

#### B · Diálogo de confirmación

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Alert Dialog | <https://ui.shadcn.com/docs/components/base/alert-dialog> | ✔ funcional |
| Radix UI (Primitives) | Alert Dialog | <https://www.radix-ui.com/primitives/docs/components/alert-dialog> | ✔ funcional |
| Radix UI (Themes) | Alert Dialog | <https://www.radix-ui.com/themes/docs/components/alert-dialog> | ✔ funcional |
| ReUI | Shadcn Alert Dialog | <https://reui.io/components/alert-dialog> | ✔ funcional |
| Origin UI (coss ui) | Alert Dialog | <https://coss.com/ui/docs/components/alert-dialog> | ✔ funcional |
| shadcn.io | Alert Dialog for React | <https://www.shadcn.io/ui/alert-dialog> | ✔ funcional |
| shadcn.io | Confirmation for React | <https://www.shadcn.io/ui/confirmation> | ✔ funcional |

#### B · Drawer / sheet / panel lateral

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Drawer | <https://ui.shadcn.com/docs/components/base/drawer> | ✔ funcional |
| shadcn/ui | Sheet | <https://ui.shadcn.com/docs/components/base/sheet> | ✔ funcional |
| ReUI | Shadcn Drawer | <https://reui.io/components/drawer> | ✔ funcional |
| ReUI | Shadcn Sheet | <https://reui.io/components/sheet> | ✔ funcional |
| Origin UI (coss ui) | Drawer | <https://coss.com/ui/docs/components/drawer> | ✔ funcional |
| Origin UI (coss ui) | Sheet | <https://coss.com/ui/docs/components/sheet> | ✔ funcional |
| Park UI | Drawer | <https://park-ui.com/docs/components/drawer> | ✔ funcional |
| Material UI | Drawer | <https://mui.com/material-ui/react-drawer/> | ✔ funcional |
| Tremor | Drawer | <https://tremor.so/docs/ui/drawer> | ✔ funcional |
| Flowbite | Tailwind CSS Drawer (offcanvas) - Flowbite | <https://flowbite.com/docs/components/drawer/> | ✔ funcional |
| Preline UI | Tailwind CSS Offcanvas (Drawer) | <https://preline.co/docs/components/offcanvas.html> | ✔ funcional |
| daisyUI | Drawer sidebar | <https://daisyui.com/components/drawer/> | ✔ funcional |
| shadcn.io | Drawer for React | <https://www.shadcn.io/ui/drawer> | ✔ funcional |
| shadcn.io | Floating Panel for React | <https://www.shadcn.io/ui/floating-panel> | ✔ funcional |
| shadcn.io | Sheet for React | <https://www.shadcn.io/ui/sheet> | ✔ funcional |
| Cult UI | Family Drawer | <https://www.cult-ui.com/docs/components/family-drawer> | ✔ funcional |
| Cult UI | Floating Panel | <https://www.cult-ui.com/docs/components/floating-panel> | ✔ funcional |
| Cult UI | Side Panel | <https://www.cult-ui.com/docs/components/side-panel> | ✔ funcional |

#### B · Popover

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Popover | <https://ui.shadcn.com/docs/components/base/popover> | ✔ funcional |
| Radix UI (Primitives) | Popover | <https://www.radix-ui.com/primitives/docs/components/popover> | ✔ funcional |
| Radix UI (Themes) | Popover | <https://www.radix-ui.com/themes/docs/components/popover> | ✔ funcional |
| ReUI | Shadcn Popover | <https://reui.io/components/popover> | ✔ funcional |
| Origin UI (coss ui) | Popover | <https://coss.com/ui/docs/components/popover> | ✔ funcional |
| Origin UI (legacy) | Popover | <https://coss.com/origin/popover> | ✔ funcional |
| Park UI | Popover | <https://park-ui.com/docs/components/popover> | ✔ funcional |
| Material UI | Popover | <https://mui.com/material-ui/react-popover/> | ✔ funcional |
| Material UI | Popper | <https://mui.com/material-ui/react-popper/> | ✔ funcional |
| Tremor | Popover | <https://tremor.so/docs/ui/popover> | ✔ funcional |
| Flowbite | Tailwind CSS Popover - Flowbite | <https://flowbite.com/docs/components/popover/> | ✔ funcional |
| Preline UI | Tailwind CSS Popover | <https://preline.co/docs/components/popover.html> | ✔ funcional |
| shadcn.io | Popover for React | <https://www.shadcn.io/ui/popover> | ✔ funcional |
| Cult UI | Popover | <https://www.cult-ui.com/docs/components/popover> | ✔ funcional |

#### B · Fondo de overlay (backdrop)

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Material UI | Backdrop | <https://mui.com/material-ui/react-backdrop/> | ✔ funcional |

#### B · Tooltip

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Tooltip | <https://ui.shadcn.com/docs/components/base/tooltip> | ✔ funcional |
| Radix UI (Primitives) | Tooltip | <https://www.radix-ui.com/primitives/docs/components/tooltip> | ✔ funcional |
| Radix UI (Themes) | Tooltip | <https://www.radix-ui.com/themes/docs/components/tooltip> | ✔ funcional |
| ReUI | Shadcn Tooltip | <https://reui.io/components/tooltip> | ✔ funcional |
| Origin UI (coss ui) | Tooltip | <https://coss.com/ui/docs/components/tooltip> | ✔ funcional |
| Origin UI (legacy) | Tooltip | <https://coss.com/origin/tooltip> | ✔ funcional |
| Park UI | Tooltip | <https://park-ui.com/docs/components/tooltip> | ✔ funcional |
| Material UI | Tooltip | <https://mui.com/material-ui/react-tooltip/> | ✔ funcional |
| Tremor | Tooltip | <https://tremor.so/docs/ui/tooltip> | ✔ funcional |
| Flowbite | Tailwind CSS Tooltip - Flowbite | <https://flowbite.com/docs/components/tooltips/> | ✔ funcional · plural/sinónimo en el título |
| Preline UI | Tailwind CSS Tooltip | <https://preline.co/docs/components/tooltip.html> | ✔ funcional |
| daisyUI | Tooltip | <https://daisyui.com/components/tooltip/> | ✔ funcional |
| shadcn.io | Animated Tooltip for React | <https://www.shadcn.io/ui/animated-tooltip> | ✔ funcional |
| shadcn.io | Hint for React | <https://www.shadcn.io/ui/hint> | ✔ funcional |
| shadcn.io | Toggle Tooltip for React | <https://www.shadcn.io/ui/toggle-tooltip> | ✔ funcional |
| shadcn.io | Tooltip for React | <https://www.shadcn.io/ui/tooltip> | ✔ funcional |
| Aceternity UI | Animated Tooltip | <https://ui.aceternity.com/components/animated-tooltip> | ✔ funcional |
| Aceternity UI | Tooltip Card | <https://ui.aceternity.com/components/tooltip-card> | ✔ funcional |

#### B · Hover card / vista previa

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Hover Card | <https://ui.shadcn.com/docs/components/base/hover-card> | ✔ funcional |
| Radix UI (Primitives) | Hover Card | <https://www.radix-ui.com/primitives/docs/components/hover-card> | ✔ funcional |
| Radix UI (Themes) | Hover Card | <https://www.radix-ui.com/themes/docs/components/hover-card> | ✔ funcional |
| ReUI | Shadcn Hover Card | <https://reui.io/components/hover-card> | ✔ funcional |
| Origin UI (coss ui) | Preview Card | <https://coss.com/ui/docs/components/preview-card> | ✔ funcional |
| Park UI | Hover Card | <https://park-ui.com/docs/components/hover-card> | ✔ funcional |
| shadcn.io | Hover Card for React | <https://www.shadcn.io/ui/hover-card> | ✔ funcional |
| Aceternity UI | Link Preview | <https://ui.aceternity.com/components/link-preview> | ✔ funcional |

#### B · Tour guiado

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn.io | Tour for React | <https://www.shadcn.io/ui/tour> | ✔ funcional |


### B · Datos

#### B · Tabla

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Table | <https://ui.shadcn.com/docs/components/base/table> | ✔ funcional · demo verificada |
| Radix UI (Themes) | Table | <https://www.radix-ui.com/themes/docs/components/table> | ✔ funcional · demo verificada |
| ReUI | Shadcn Table | <https://reui.io/components/table> | ✔ funcional · demo verificada |
| Kibo UI | Table | <https://www.kibo-ui.com/components/table> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Table | <https://coss.com/ui/docs/components/table> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Table | <https://coss.com/origin/table> | ✔ funcional · demo verificada |
| Park UI | Table | <https://park-ui.com/docs/components/table> | ✔ funcional · demo verificada |
| Material UI | Table | <https://mui.com/material-ui/react-table/> | ✔ funcional · demo verificada |
| Tremor | Table | <https://tremor.so/docs/ui/table> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Table - Flowbite | <https://flowbite.com/docs/components/tables/> | ✔ funcional · plural/sinónimo en el título · demo verificada |
| Preline UI | Tailwind CSS Tables | <https://preline.co/docs/components/tables.html> | ✔ funcional · demo verificada |
| daisyUI | Table | <https://daisyui.com/components/table/> | ✔ funcional · demo verificada |
| HyperUI | Tables | <https://hyperui.dev/components/application/tables/> | ✔ funcional · demo verificada |
| shadcn.io | Table for React | <https://www.shadcn.io/ui/table> | ✔ funcional · demo verificada |

#### B · Data table / data grid

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Data Table | <https://ui.shadcn.com/docs/components/base/data-table> | ✔ funcional · demo verificada |
| ReUI | Shadcn Data Grid | <https://reui.io/components/data-grid> | ✔ funcional · demo verificada |
| MUI X | MUI X Data Grid | <https://mui.com/x/react-data-grid/> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Datatables - Flowbite | <https://flowbite.com/docs/plugins/datatables/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Datatables | <https://preline.co/docs/components/datatables.html> | ✔ funcional · demo verificada |
| shadcn.io | Data Table | <https://www.shadcn.io/ui/data-table> | ✔ funcional · demo verificada |

#### B · Filtros

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Filters | <https://reui.io/components/filters> | ✔ funcional |
| daisyUI | Filter | <https://daisyui.com/components/filter/> | ✔ funcional |
| HyperUI | Filters | <https://hyperui.dev/components/application/filters/> | ✔ funcional |

#### B · Árbol (tree view)

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Tree | <https://reui.io/components/tree> | ✔ funcional · demo verificada |
| Kibo UI | Tree | <https://www.kibo-ui.com/components/tree> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Tree | <https://coss.com/origin/tree> | ✔ funcional · demo verificada |
| MUI X | MUI X Tree View | <https://mui.com/x/react-tree-view/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Tree View | <https://preline.co/docs/components/tree-view.html> | ✔ funcional · demo verificada |
| shadcn.io | File Tree for React | <https://www.shadcn.io/ui/file-tree> | ✔ funcional · demo verificada |
| shadcn.io | JSON Tree View for React | <https://www.shadcn.io/ui/json-tree-view> | ✔ funcional · demo verificada |
| shadcn.io | Tree View for React | <https://www.shadcn.io/ui/tree-view> | ✔ funcional · demo verificada |
| Magic UI | File Tree | <https://magicui.design/docs/components/file-tree> | ✔ funcional · demo verificada |

#### B · Lista y lista ordenable

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Item | <https://ui.shadcn.com/docs/components/base/item> | ✔ funcional |
| Radix UI (Themes) | Data List | <https://www.radix-ui.com/themes/docs/components/data-list> | ✔ funcional |
| ReUI | Shadcn Item | <https://reui.io/components/item> | ✔ funcional |
| ReUI | Shadcn Sortable | <https://reui.io/components/sortable> | ✔ funcional |
| Kibo UI | List | <https://www.kibo-ui.com/components/list> | ✔ funcional |
| Material UI | Lists | <https://mui.com/material-ui/react-list/> | ✔ funcional |
| Material UI | Transfer List | <https://mui.com/material-ui/react-transfer-list/> | ✔ funcional |
| Flowbite | Tailwind CSS List Group - Flowbite | <https://flowbite.com/docs/components/list-group/> | ✔ funcional |
| Flowbite | Tailwind CSS Lists - Flowbite | <https://flowbite.com/docs/typography/lists/> | ✔ funcional |
| Preline UI | Tailwind CSS Drag and Drop | <https://preline.co/docs/components/drag-and-drop.html> | ✔ funcional |
| Preline UI | Tailwind CSS List Group | <https://preline.co/docs/components/list-group.html> | ✔ funcional |
| Preline UI | Tailwind CSS Lists | <https://preline.co/docs/components/lists.html> | ✔ funcional |
| daisyUI | List | <https://daisyui.com/components/list/> | ✔ funcional |
| HyperUI | Details Lists | <https://hyperui.dev/components/application/details-list/> | ✔ funcional |
| shadcn.io | Data List for React | <https://www.shadcn.io/ui/data-list> | ✔ funcional |
| shadcn.io | Item for React | <https://www.shadcn.io/ui/item> | ✔ funcional |
| shadcn.io | List for React | <https://www.shadcn.io/ui/list> | ✔ funcional |
| shadcn.io | Pin List for React | <https://www.shadcn.io/ui/pin-list> | ✔ funcional |
| Cult UI | Sortable List | <https://www.cult-ui.com/docs/components/sortable-list> | ✔ funcional |

#### B · Avatar

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Avatar | <https://ui.shadcn.com/docs/components/base/avatar> | ✔ funcional |
| Radix UI (Primitives) | Avatar | <https://www.radix-ui.com/primitives/docs/components/avatar> | ✔ funcional |
| Radix UI (Themes) | Avatar | <https://www.radix-ui.com/themes/docs/components/avatar> | ✔ funcional |
| ReUI | Shadcn Avatar | <https://reui.io/components/avatar> | ✔ funcional |
| Kibo UI | Avatar Stack | <https://www.kibo-ui.com/components/avatar-stack> | ✔ funcional |
| Origin UI (coss ui) | Avatar | <https://coss.com/ui/docs/components/avatar> | ✔ funcional |
| Origin UI (legacy) | Avatar | <https://coss.com/origin/avatar> | ✔ funcional |
| Park UI | Avatar | <https://park-ui.com/docs/components/avatar> | ✔ funcional |
| Material UI | Avatar | <https://mui.com/material-ui/react-avatar/> | ✔ funcional |
| Flowbite | Tailwind CSS Avatar - Flowbite | <https://flowbite.com/docs/components/avatar/> | ✔ funcional |
| Preline UI | Tailwind CSS Avatar | <https://preline.co/docs/components/avatar.html> | ✔ funcional |
| Preline UI | Tailwind CSS Avatar Group (Facepile) | <https://preline.co/docs/components/avatar-group.html> | ✔ funcional |
| daisyUI | Avatar | <https://daisyui.com/components/avatar/> | ✔ funcional |
| shadcn.io | Avatar for React | <https://www.shadcn.io/ui/avatar> | ✔ funcional |
| shadcn.io | Presence for React | <https://www.shadcn.io/ui/presence> | ✔ funcional |
| Cult UI | Collab Avatar | <https://www.cult-ui.com/docs/components/collab-avatar> | ✔ funcional |
| Magic UI | Avatar Circles | <https://magicui.design/docs/components/avatar-circles> | ✔ funcional |

#### B · Badge / chip / estado

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Badge | <https://ui.shadcn.com/docs/components/base/badge> | ✔ funcional |
| Radix UI (Themes) | Badge | <https://www.radix-ui.com/themes/docs/components/badge> | ✔ funcional |
| ReUI | Shadcn Badge | <https://reui.io/components/badge> | ✔ funcional |
| Kibo UI | Pill | <https://www.kibo-ui.com/components/pill> | ✔ funcional |
| Kibo UI | Status | <https://www.kibo-ui.com/components/status> | ✔ funcional |
| Origin UI (coss ui) | Badge | <https://coss.com/ui/docs/components/badge> | ✔ funcional |
| Origin UI (legacy) | Badge | <https://coss.com/origin/badge> | ✔ funcional |
| Park UI | Badge | <https://park-ui.com/docs/components/badge> | ✔ funcional |
| Material UI | Badge | <https://mui.com/material-ui/react-badge/> | ✔ funcional |
| Material UI | Chip | <https://mui.com/material-ui/react-chip/> | ✔ funcional |
| Tremor | Badge | <https://tremor.so/docs/ui/badge> | ✔ funcional |
| Flowbite | Tailwind CSS Badges - Flowbite | <https://flowbite.com/docs/components/badge/> | ✔ funcional |
| Flowbite | Tailwind CSS Indicators - Flowbite | <https://flowbite.com/docs/components/indicators/> | ✔ funcional |
| Preline UI | Tailwind CSS Badge, Label, Chip | <https://preline.co/docs/components/badge.html> | ✔ funcional |
| daisyUI | Badge | <https://daisyui.com/components/badge/> | ✔ funcional |
| daisyUI | Indicator | <https://daisyui.com/components/indicator/> | ✔ funcional |
| daisyUI | Status | <https://daisyui.com/components/status/> | ✔ funcional |
| HyperUI | Badges | <https://hyperui.dev/components/application/badges/> | ✔ funcional |
| HyperUI | Badges | <https://hyperui.dev/components/neobrutalism/badges/> | ✔ funcional |
| shadcn.io | Badge for React | <https://www.shadcn.io/ui/badge> | ✔ funcional |
| shadcn.io | Status for React | <https://www.shadcn.io/ui/status> | ✔ funcional |
| Cult UI | Halo Badge | <https://www.cult-ui.com/docs/components/halo-badge> | ✔ funcional |
| Aceternity UI | Images Badge | <https://ui.aceternity.com/components/images-badge> | ✔ funcional |

#### B · Estadística / KPI

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Kibo UI | Ticker | <https://www.kibo-ui.com/components/ticker> | ✔ funcional |
| Park UI | Display Value | <https://park-ui.com/docs/components/display-value> | ✔ funcional |
| daisyUI | Stat | <https://daisyui.com/components/stat/> | ✔ funcional |
| HyperUI | Stats | <https://hyperui.dev/components/application/stats/> | ✔ funcional |
| shadcn.io | Ticker for React | <https://www.shadcn.io/ui/ticker> | ✔ funcional |
| Cult UI | Rolling Number | <https://www.cult-ui.com/docs/components/rolling-number> | ✔ funcional |
| Magic UI | Number Ticker | <https://magicui.design/docs/components/number-ticker> | ✔ funcional |

#### B · Kbd (atajo de teclado)

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Kbd | <https://ui.shadcn.com/docs/components/base/kbd> | ✔ funcional |
| Radix UI (Themes) | Kbd | <https://www.radix-ui.com/themes/docs/components/kbd> | ✔ funcional |
| ReUI | Shadcn Kbd | <https://reui.io/components/kbd> | ✔ funcional |
| Origin UI (coss ui) | Kbd | <https://coss.com/ui/docs/components/kbd> | ✔ funcional |
| Park UI | Kbd | <https://park-ui.com/docs/components/kbd> | ✔ funcional |
| Flowbite | Tailwind CSS KBD (Keyboard) - Flowbite | <https://flowbite.com/docs/components/kbd/> | ✔ funcional |
| Preline UI | Tailwind CSS KBD (Keyboard) | <https://preline.co/docs/components/kbd.html> | ✔ funcional |
| daisyUI | Kbd | <https://daisyui.com/components/kbd/> | ✔ funcional |
| shadcn.io | Kbd for React | <https://www.shadcn.io/ui/kbd> | ✔ funcional |
| shadcn.io | Keyboard Table for React | <https://www.shadcn.io/ui/keyboard-table> | ✔ funcional |

#### B · Bloque de código / snippet

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Code Block | <https://ui.shadcn.com/docs/components/base/code-block> | ✔ funcional |
| Radix UI (Themes) | Code | <https://www.radix-ui.com/themes/docs/components/code> | ✔ funcional |
| ReUI | Shadcn Code Block: Highlight, Streaming, Diffs, AI Chat and  | <https://reui.io/components/code-block> | ✔ funcional |
| Kibo UI | Code Block | <https://www.kibo-ui.com/components/code-block> | ✔ funcional |
| Kibo UI | Snippet | <https://www.kibo-ui.com/components/snippet> | ✔ funcional |
| Park UI | Code | <https://park-ui.com/docs/components/code> | ✔ funcional |
| daisyUI | Diff | <https://daisyui.com/components/diff/> | ✔ funcional |
| daisyUI | Code mockup | <https://daisyui.com/components/mockup-code/> | ✔ funcional |
| shadcn.io | Code Block for React | <https://www.shadcn.io/ui/code-block> | ✔ funcional |
| shadcn.io | Terminal for React | <https://www.shadcn.io/ui/terminal> | ✔ funcional |
| Cult UI | Code Block | <https://www.cult-ui.com/docs/components/code-block> | ✔ funcional |
| Magic UI | Code Comparison | <https://magicui.design/docs/components/code-comparison> | ✔ funcional |
| Magic UI | Terminal | <https://magicui.design/docs/components/terminal> | ✔ funcional |
| Aceternity UI | Code Block | <https://ui.aceternity.com/components/code-block> | ✔ funcional |
| Aceternity UI | Terminal | <https://ui.aceternity.com/components/terminal> | ✔ funcional |

#### B · Carrusel

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Carousel | <https://ui.shadcn.com/docs/components/base/carousel> | ✔ funcional |
| ReUI | Shadcn Carousel | <https://reui.io/components/carousel> | ✔ funcional |
| Park UI | Carousel | <https://park-ui.com/docs/components/carousel> | ✔ funcional |
| Flowbite | Tailwind CSS Carousel - Flowbite | <https://flowbite.com/docs/components/carousel/> | ✔ funcional |
| Preline UI | Tailwind CSS Carousel | <https://preline.co/docs/components/carousel.html> | ✔ funcional |
| daisyUI | Carousel | <https://daisyui.com/components/carousel/> | ✔ funcional |
| shadcn.io | Carousel for React | <https://www.shadcn.io/ui/carousel> | ✔ funcional |
| Cult UI | Feature Carousel | <https://www.cult-ui.com/docs/components/feature-carousel> | ✔ funcional |
| Cult UI | Loading Carousel | <https://www.cult-ui.com/docs/components/loading-carousel> | ✔ funcional |
| Cult UI | Logo Carousel | <https://www.cult-ui.com/docs/components/logo-carousel> | ✔ funcional |
| Cult UI | 3D Carousel | <https://www.cult-ui.com/docs/components/three-d-carousel> | ✔ funcional |
| Aceternity UI | Apple Cards Carousel | <https://ui.aceternity.com/components/apple-cards-carousel> | ✔ funcional |
| Aceternity UI | Carousel | <https://ui.aceternity.com/components/carousel> | ✔ funcional |

#### B · Código QR

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Kibo UI | QR Code | <https://www.kibo-ui.com/components/qr-code> | ✔ funcional |
| Flowbite | Tailwind CSS QR Code Generator - Flowbite | <https://flowbite.com/docs/components/qr-code/> | ✔ funcional |
| shadcn.io | QR Code for React | <https://www.shadcn.io/ui/qr-code> | ✔ funcional |


### B · Feedback

#### B · Alerta / callout / banner

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Alert | <https://ui.shadcn.com/docs/components/base/alert> | ✔ funcional |
| Radix UI (Themes) | Callout | <https://www.radix-ui.com/themes/docs/components/callout> | ✔ funcional |
| ReUI | Shadcn Alert | <https://reui.io/components/alert> | ✔ funcional |
| Kibo UI | Announcement | <https://www.kibo-ui.com/components/announcement> | ✔ funcional |
| Kibo UI | Banner | <https://www.kibo-ui.com/components/banner> | ✔ funcional |
| Origin UI (coss ui) | Alert | <https://coss.com/ui/docs/components/alert> | ✔ funcional |
| Origin UI (legacy) | Alert | <https://coss.com/origin/alert> | ✔ funcional |
| Origin UI (legacy) | Banner | <https://coss.com/origin/banner> | ✔ funcional |
| Park UI | Alert | <https://park-ui.com/docs/components/alert> | ✔ funcional |
| Material UI | Alert | <https://mui.com/material-ui/react-alert/> | ✔ funcional |
| Tremor | Callout | <https://tremor.so/docs/ui/callout> | ✔ funcional |
| Flowbite | Tailwind CSS Alerts - Flowbite | <https://flowbite.com/docs/components/alerts/> | ✔ funcional |
| Flowbite | Tailwind CSS Sticky Banner - Flowbite | <https://flowbite.com/docs/components/banner/> | ✔ funcional |
| Preline UI | Tailwind CSS Alerts | <https://preline.co/docs/components/alerts.html> | ✔ funcional |
| daisyUI | Alert | <https://daisyui.com/components/alert/> | ✔ funcional |
| HyperUI | Alerts | <https://hyperui.dev/components/neobrutalism/alerts/> | ✔ funcional |
| HyperUI | Announcements | <https://hyperui.dev/components/marketing/announcements/> | ✔ funcional |
| HyperUI | Banners | <https://hyperui.dev/components/marketing/banners/> | ✔ funcional |
| shadcn.io | Alert for React | <https://www.shadcn.io/ui/alert> | ✔ funcional |
| shadcn.io | Announcement for React | <https://www.shadcn.io/ui/announcement> | ✔ funcional |
| Aceternity UI | Sticky Banner | <https://ui.aceternity.com/components/sticky-banner> | ✔ funcional |

#### B · Toast / notificación

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Toast | <https://ui.shadcn.com/docs/components/base/toast> | ✔ funcional |
| Radix UI (Primitives) | Toast | <https://www.radix-ui.com/primitives/docs/components/toast> | ✔ funcional |
| ReUI | Shadcn Sonner | <https://reui.io/components/sonner> | ✔ funcional |
| Origin UI (coss ui) | Toast | <https://coss.com/ui/docs/components/toast> | ✔ funcional |
| Origin UI (legacy) | Notification | <https://coss.com/origin/notification> | ✔ funcional |
| Park UI | Toast | <https://park-ui.com/docs/components/toast> | ✔ funcional |
| Material UI | Snackbar | <https://mui.com/material-ui/react-snackbar/> | ✔ funcional |
| Tremor | Toast | <https://tremor.so/docs/ui/toast> | ✔ funcional |
| Flowbite | Tailwind CSS Toast - Flowbite | <https://flowbite.com/docs/components/toast/> | ✔ funcional |
| Preline UI | Tailwind CSS Toast Notifications | <https://preline.co/docs/components/toast-notifications.html> | ✔ funcional |
| Preline UI | Tailwind CSS Toasts | <https://preline.co/docs/components/toasts.html> | ✔ funcional |
| daisyUI | Toast | <https://daisyui.com/components/toast/> | ✔ funcional |
| HyperUI | Toasts | <https://hyperui.dev/components/application/toasts/> | ✔ funcional |
| shadcn.io | Sonner for React | <https://www.shadcn.io/ui/sonner> | ✔ funcional |
| shadcn.io | Toast for React | <https://www.shadcn.io/ui/toast> | ✔ funcional |
| Cult UI | Halo Notification | <https://www.cult-ui.com/docs/components/halo-notification> | ✔ funcional |
| Cult UI | Halo Toast | <https://www.cult-ui.com/docs/components/halo-toast> | ✔ funcional |
| Magic UI | Animated List | <https://magicui.design/docs/components/animated-list> | ✔ funcional |

#### B · Progreso / medidor

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Progress | <https://ui.shadcn.com/docs/components/base/progress> | ✔ funcional |
| Radix UI (Primitives) | Progress | <https://www.radix-ui.com/primitives/docs/components/progress> | ✔ funcional |
| Radix UI (Themes) | Progress | <https://www.radix-ui.com/themes/docs/components/progress> | ✔ funcional |
| ReUI | Shadcn Progress | <https://reui.io/components/progress> | ✔ funcional |
| Origin UI (coss ui) | Meter | <https://coss.com/ui/docs/components/meter> | ✔ funcional |
| Origin UI (coss ui) | Progress | <https://coss.com/ui/docs/components/progress> | ✔ funcional |
| Park UI | Progress | <https://park-ui.com/docs/components/progress> | ✔ funcional |
| Material UI | Progress | <https://mui.com/material-ui/react-progress/> | ✔ funcional |
| Tremor | Progress Bar | <https://tremor.so/docs/visualizations/progress-bar> | ✔ funcional |
| Tremor | Progress Circle | <https://tremor.so/docs/visualizations/progress-circle> | ✔ funcional |
| Flowbite | Tailwind CSS Progress Bar - Flowbite | <https://flowbite.com/docs/components/progress/> | ✔ funcional |
| Preline UI | Tailwind CSS Progress | <https://preline.co/docs/components/progress.html> | ✔ funcional |
| daisyUI | Progress | <https://daisyui.com/components/progress/> | ✔ funcional |
| daisyUI | Radial progress | <https://daisyui.com/components/radial-progress/> | ✔ funcional |
| HyperUI | Progress Bars | <https://hyperui.dev/components/application/progress-bars/> | ✔ funcional |
| HyperUI | Progress Bars | <https://hyperui.dev/components/neobrutalism/progress-bars/> | ✔ funcional |
| shadcn.io | Circular Progress for React | <https://www.shadcn.io/ui/circular-progress> | ✔ funcional |
| shadcn.io | Progress for React | <https://www.shadcn.io/ui/progress> | ✔ funcional |
| Cult UI | Halo Progress | <https://www.cult-ui.com/docs/components/halo-progress> | ✔ funcional |
| Magic UI | Animated Circular Progress Bar | <https://magicui.design/docs/components/animated-circular-progress-bar> | ✔ funcional |

#### B · Spinner / cargando

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Spinner | <https://ui.shadcn.com/docs/components/base/spinner> | ✔ funcional |
| Radix UI (Themes) | Spinner | <https://www.radix-ui.com/themes/docs/components/spinner> | ✔ funcional |
| ReUI | Shadcn Spinner | <https://reui.io/components/spinner> | ✔ funcional |
| Kibo UI | Spinner | <https://www.kibo-ui.com/components/spinner> | ✔ funcional |
| Origin UI (coss ui) | Spinner | <https://coss.com/ui/docs/components/spinner> | ✔ funcional |
| Park UI | Spinner | <https://park-ui.com/docs/components/spinner> | ✔ funcional |
| Flowbite | Tailwind CSS Spinner - Flowbite | <https://flowbite.com/docs/components/spinner/> | ✔ funcional |
| Preline UI | Tailwind CSS Spinners (Loaders) | <https://preline.co/docs/components/spinners.html> | ✔ funcional |
| daisyUI | Loading | <https://daisyui.com/components/loading/> | ✔ funcional |
| HyperUI | Loaders | <https://hyperui.dev/components/application/loaders/> | ✔ funcional |
| shadcn.io | Spinner for React | <https://www.shadcn.io/ui/spinner> | ✔ funcional |
| Aceternity UI | Loaders | <https://ui.aceternity.com/components/loader> | ✔ funcional |
| Aceternity UI | Multi Step Loader | <https://ui.aceternity.com/components/multi-step-loader> | ✔ funcional |

#### B · Skeleton

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Skeleton | <https://ui.shadcn.com/docs/components/base/skeleton> | ✔ funcional |
| Radix UI (Themes) | Skeleton | <https://www.radix-ui.com/themes/docs/components/skeleton> | ✔ funcional |
| ReUI | Shadcn Skeleton | <https://reui.io/components/skeleton> | ✔ funcional |
| Origin UI (coss ui) | Skeleton | <https://coss.com/ui/docs/components/skeleton> | ✔ funcional |
| Park UI | Skeleton | <https://park-ui.com/docs/components/skeleton> | ✔ funcional |
| Material UI | Skeleton | <https://mui.com/material-ui/react-skeleton/> | ✔ funcional |
| Flowbite | Tailwind CSS Skeleton - Flowbite | <https://flowbite.com/docs/components/skeleton/> | ✔ funcional |
| Preline UI | Tailwind CSS Skeleton | <https://preline.co/docs/components/skeleton.html> | ✔ funcional |
| daisyUI | Skeleton | <https://daisyui.com/components/skeleton/> | ✔ funcional |
| shadcn.io | Skeleton for React | <https://www.shadcn.io/ui/skeleton> | ✔ funcional |

#### B · Estado vacío (empty)

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Empty | <https://ui.shadcn.com/docs/components/base/empty> | ✔ funcional |
| ReUI | Shadcn Empty | <https://reui.io/components/empty> | ✔ funcional |
| Origin UI (coss ui) | Empty | <https://coss.com/ui/docs/components/empty> | ✔ funcional |
| HyperUI | Empty Content | <https://hyperui.dev/components/marketing/empty-content/> | ✔ funcional |
| HyperUI | Empty States | <https://hyperui.dev/components/application/empty-states/> | ✔ funcional |
| shadcn.io | Empty for React | <https://www.shadcn.io/ui/empty> | ✔ funcional |


### B · Layout

#### B · Tarjeta (card)

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Card | <https://ui.shadcn.com/docs/components/base/card> | ✔ funcional |
| Radix UI (Themes) | Card | <https://www.radix-ui.com/themes/docs/components/card> | ✔ funcional |
| ReUI | Shadcn Card | <https://reui.io/components/card> | ✔ funcional |
| Origin UI (coss ui) | Card | <https://coss.com/ui/docs/components/card> | ✔ funcional |
| Park UI | Card | <https://park-ui.com/docs/components/card> | ✔ funcional |
| Material UI | Card | <https://mui.com/material-ui/react-card/> | ✔ funcional |
| Tremor | Card | <https://tremor.so/docs/ui/card> | ✔ funcional |
| Flowbite | Tailwind CSS Cards - Flowbite | <https://flowbite.com/docs/components/card/> | ✔ funcional |
| Preline UI | Tailwind CSS Cards | <https://preline.co/docs/components/card.html> | ✔ funcional |
| daisyUI | Card | <https://daisyui.com/components/card/> | ✔ funcional |
| HyperUI | Cards | <https://hyperui.dev/components/marketing/cards/> | ✔ funcional |
| HyperUI | Cards | <https://hyperui.dev/components/neobrutalism/cards/> | ✔ funcional |
| shadcn.io | Card for React | <https://www.shadcn.io/ui/card> | ✔ funcional |
| Cult UI | Halo Card | <https://www.cult-ui.com/docs/components/halo-card> | ✔ funcional |
| Cult UI | Minimal Card | <https://www.cult-ui.com/docs/components/minimal-card> | ✔ funcional |
| Cult UI | Shadow Card | <https://www.cult-ui.com/docs/components/shadow-card> | ✔ funcional |
| Aceternity UI | Evervault Card | <https://ui.aceternity.com/components/evervault-card> | ✔ funcional |
| Aceternity UI | Expandable Cards | <https://ui.aceternity.com/components/expandable-card> | ✔ funcional |

#### B · Acordeón / colapsable

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Accordion | <https://ui.shadcn.com/docs/components/base/accordion> | ✔ funcional · demo verificada |
| shadcn/ui | Collapsible | <https://ui.shadcn.com/docs/components/base/collapsible> | ✔ funcional · demo verificada |
| Radix UI (Primitives) | Accordion | <https://www.radix-ui.com/primitives/docs/components/accordion> | ✔ funcional · demo verificada |
| Radix UI (Primitives) | Collapsible | <https://www.radix-ui.com/primitives/docs/components/collapsible> | ✔ funcional · demo verificada |
| ReUI | Shadcn Accordion | <https://reui.io/components/accordion> | ✔ funcional · demo verificada |
| ReUI | Shadcn Collapsible | <https://reui.io/components/collapsible> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Accordion | <https://coss.com/ui/docs/components/accordion> | ✔ funcional · demo verificada |
| Origin UI (coss ui) | Collapsible | <https://coss.com/ui/docs/components/collapsible> | ✔ funcional · demo verificada |
| Origin UI (legacy) | Accordion | <https://coss.com/origin/accordion> | ✔ funcional · demo verificada |
| Park UI | Accordion | <https://park-ui.com/docs/components/accordion> | ✔ funcional · demo verificada |
| Park UI | Collapsible | <https://park-ui.com/docs/components/collapsible> | ✔ funcional · demo verificada |
| Material UI | Accordion | <https://mui.com/material-ui/react-accordion/> | ✔ funcional · demo verificada |
| Tremor | Accordion | <https://tremor.so/docs/ui/accordion> | ✔ funcional · demo verificada |
| Flowbite | Tailwind CSS Accordion - Flowbite | <https://flowbite.com/docs/components/accordion/> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Accordion | <https://preline.co/docs/components/accordion.html> | ✔ funcional · demo verificada |
| Preline UI | Tailwind CSS Collapse | <https://preline.co/docs/components/collapse.html> | ✔ funcional · demo verificada |
| daisyUI | Accordion | <https://daisyui.com/components/accordion/> | ✔ funcional · demo verificada |
| daisyUI | Collapse | <https://daisyui.com/components/collapse/> | ✔ funcional · demo verificada |
| HyperUI | Accordions | <https://hyperui.dev/components/application/accordions/> | ✔ funcional · demo verificada |
| HyperUI | Accordions | <https://hyperui.dev/components/neobrutalism/accordions/> | ✔ funcional · demo verificada |
| shadcn.io | Accordion for React | <https://www.shadcn.io/ui/accordion> | ✔ funcional · demo verificada |
| shadcn.io | Collapsible for React | <https://www.shadcn.io/ui/collapsible> | ✔ funcional · demo verificada |
| Cult UI | Expandable | <https://www.cult-ui.com/docs/components/expandable> | ✔ funcional · demo verificada |
| Cult UI | Intro Disclosure | <https://www.cult-ui.com/docs/components/intro-disclosure> | ✔ funcional · demo verificada |

#### B · Separador

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Separator | <https://ui.shadcn.com/docs/components/base/separator> | ✔ funcional |
| Radix UI (Primitives) | Separator | <https://www.radix-ui.com/primitives/docs/components/separator> | ✔ funcional |
| Radix UI (Themes) | Separator | <https://www.radix-ui.com/themes/docs/components/separator> | ✔ funcional |
| ReUI | Shadcn Separator | <https://reui.io/components/separator> | ✔ funcional |
| Origin UI (coss ui) | Separator | <https://coss.com/ui/docs/components/separator> | ✔ funcional |
| Material UI | Divider | <https://mui.com/material-ui/react-divider/> | ✔ funcional |
| Tremor | Divider | <https://tremor.so/docs/ui/divider> | ✔ funcional |
| Flowbite | Tailwind CSS Horizontal Line (HR) - Flowbite | <https://flowbite.com/docs/typography/hr/> | ✔ funcional |
| Preline UI | Tailwind CSS Dividers and <hr> | <https://preline.co/docs/components/dividers.html> | ✔ funcional |
| daisyUI | Divider | <https://daisyui.com/components/divider/> | ✔ funcional |
| HyperUI | Dividers | <https://hyperui.dev/components/application/dividers/> | ✔ funcional |
| shadcn.io | Separator for React | <https://www.shadcn.io/ui/separator> | ✔ funcional |

#### B · Paneles redimensionables (splitter)

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Resizable | <https://ui.shadcn.com/docs/components/base/resizable> | ✔ funcional |
| ReUI | Shadcn Resizable | <https://reui.io/components/resizable> | ✔ funcional |
| Park UI | Splitter | <https://park-ui.com/docs/components/splitter> | ✔ funcional |
| Preline UI | Tailwind CSS Layout Splitter | <https://preline.co/docs/components/layout-splitter.html> | ✔ funcional |
| shadcn.io | Resizable for React | <https://www.shadcn.io/ui/resizable> | ✔ funcional |

#### B · Área de scroll

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Scroll Area | <https://ui.shadcn.com/docs/components/base/scroll-area> | ✔ funcional |
| Radix UI (Primitives) | Scroll Area | <https://www.radix-ui.com/primitives/docs/components/scroll-area> | ✔ funcional |
| Radix UI (Themes) | Scroll Area | <https://www.radix-ui.com/themes/docs/components/scroll-area> | ✔ funcional |
| ReUI | Shadcn Scroll Area | <https://reui.io/components/scroll-area> | ✔ funcional |
| Origin UI (coss ui) | Scroll Area | <https://coss.com/ui/docs/components/scroll-area> | ✔ funcional |
| Park UI | Scroll Area | <https://park-ui.com/docs/components/scroll-area> | ✔ funcional |
| Preline UI | Tailwind CSS Custom Scrollbar | <https://preline.co/docs/components/custom-scrollbar.html> | ✔ funcional |
| shadcn.io | Scroll Area for React | <https://www.shadcn.io/ui/scroll-area> | ✔ funcional |
| shadcn.io | Scroll Fade for React | <https://www.shadcn.io/ui/scroll-fade> | ✔ funcional |

#### B · Rejilla, pila y contenedor

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Aspect Ratio | <https://ui.shadcn.com/docs/components/base/aspect-ratio> | ✔ funcional |
| Radix UI (Primitives) | Aspect Ratio | <https://www.radix-ui.com/primitives/docs/components/aspect-ratio> | ✔ funcional |
| Radix UI (Themes) | Aspect Ratio | <https://www.radix-ui.com/themes/docs/components/aspect-ratio> | ✔ funcional |
| Radix UI (Themes) | Box | <https://www.radix-ui.com/themes/docs/components/box> | ✔ funcional |
| Radix UI (Themes) | Container | <https://www.radix-ui.com/themes/docs/components/container> | ✔ funcional |
| Radix UI (Themes) | Flex | <https://www.radix-ui.com/themes/docs/components/flex> | ✔ funcional |
| Radix UI (Themes) | Grid | <https://www.radix-ui.com/themes/docs/components/grid> | ✔ funcional |
| Radix UI (Themes) | Inset | <https://www.radix-ui.com/themes/docs/components/inset> | ✔ funcional |
| Radix UI (Themes) | Section | <https://www.radix-ui.com/themes/docs/components/section> | ✔ funcional |
| ReUI | Shadcn Aspect Ratio | <https://reui.io/components/aspect-ratio> | ✔ funcional |
| ReUI | Shadcn Frame | <https://reui.io/components/frame> | ✔ funcional |
| Origin UI (coss ui) | Frame | <https://coss.com/ui/docs/components/frame> | ✔ funcional |
| Origin UI (coss ui) | Group | <https://coss.com/ui/docs/components/group> | ✔ funcional |
| Park UI | Group | <https://park-ui.com/docs/components/group> | ✔ funcional |
| Material UI | Box | <https://mui.com/material-ui/react-box/> | ✔ funcional |
| Material UI | Container | <https://mui.com/material-ui/react-container/> | ✔ funcional |
| Material UI | Grid | <https://mui.com/material-ui/react-grid/> | ✔ funcional |
| Material UI | Masonry | <https://mui.com/material-ui/react-masonry/> | ✔ funcional |
| Material UI | Paper | <https://mui.com/material-ui/react-paper/> | ✔ funcional |
| Material UI | Stack | <https://mui.com/material-ui/react-stack/> | ✔ funcional |
| Preline UI | Tailwind CSS Columns | <https://preline.co/docs/components/columns.html> | ✔ funcional |
| Preline UI | Tailwind CSS Container | <https://preline.co/docs/components/container.html> | ✔ funcional |
| Preline UI | Tailwind CSS Grid | <https://preline.co/docs/components/grid.html> | ✔ funcional |
| daisyUI | Join (group items) | <https://daisyui.com/components/join/> | ✔ funcional |
| daisyUI | Stack | <https://daisyui.com/components/stack/> | ✔ funcional |
| HyperUI | Grids | <https://hyperui.dev/components/application/grids/> | ✔ funcional |
| shadcn.io | Aspect Ratio for React | <https://www.shadcn.io/ui/aspect-ratio> | ✔ funcional |
| shadcn.io | Frame for React | <https://www.shadcn.io/ui/frame> | ✔ funcional |
| Magic UI | Bento Grid | <https://magicui.design/docs/components/bento-grid> | ✔ funcional |
| Aceternity UI | Bento Grid | <https://ui.aceternity.com/components/bento-grid> | ✔ funcional |
| Aceternity UI | Layout Grid | <https://ui.aceternity.com/components/layout-grid> | ✔ funcional |

#### B · Iconos

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| ReUI | Shadcn Icon Stack | <https://reui.io/components/icon-stack> | ✔ funcional |
| ReUI | Shadcn Icon Tile | <https://reui.io/components/icon-tile> | ✔ funcional |
| Park UI | Icon | <https://park-ui.com/docs/components/icon> | ✔ funcional |
| Preline UI | Tailwind CSS Styled Icons | <https://preline.co/docs/components/static-icons.html> | ✔ funcional |
| Cult UI | File Icons | <https://www.cult-ui.com/docs/components/file-icons> | ✔ funcional |


### B · Medios

#### B · Mockups de dispositivos y navegador

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Flowbite | Tailwind CSS Device Mockups - Flowbite | <https://flowbite.com/docs/components/device-mockups/> | ✔ funcional |
| Preline UI | Tailwind CSS Devices | <https://preline.co/docs/components/devices.html> | ✔ funcional |
| daisyUI | Browser mockup | <https://daisyui.com/components/mockup-browser/> | ✔ funcional |
| daisyUI | Phone mockup | <https://daisyui.com/components/mockup-phone/> | ✔ funcional |
| daisyUI | Window mockup | <https://daisyui.com/components/mockup-window/> | ✔ funcional |
| shadcn.io | Android for React | <https://www.shadcn.io/ui/android> | ✔ funcional |
| shadcn.io | iPhone for React | <https://www.shadcn.io/ui/iphone> | ✔ funcional |
| shadcn.io | Safari for React | <https://www.shadcn.io/ui/safari> | ✔ funcional |
| Cult UI | Apple iPhone 17 Pro Max | <https://www.cult-ui.com/docs/components/apple-iphone-17-pro> | ✔ funcional |
| Cult UI | Apple Keyboard | <https://www.cult-ui.com/docs/components/apple-keyboard> | ✔ funcional |
| Cult UI | Apple Pro Display XDR | <https://www.cult-ui.com/docs/components/apple-pro-display-xdr> | ✔ funcional |
| Cult UI | Apple Watch Ultra | <https://www.cult-ui.com/docs/components/apple-watch-ultra> | ✔ funcional |
| Cult UI | Mac Screen | <https://www.cult-ui.com/docs/components/mac-screen> | ✔ funcional |
| Cult UI | Browser Window | <https://www.cult-ui.com/docs/components/mock-browser-window> | ✔ funcional |
| Magic UI | Android | <https://magicui.design/docs/components/android> | ✔ funcional |
| Magic UI | iPhone | <https://magicui.design/docs/components/iphone> | ✔ funcional |
| Magic UI | Safari | <https://magicui.design/docs/components/safari> | ✔ funcional |

#### B · Comparador de imágenes

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Kibo UI | Comparison | <https://www.kibo-ui.com/components/comparison> | ✔ funcional |
| shadcn.io | Comparison for React | <https://www.shadcn.io/ui/comparison> | ✔ funcional |
| Aceternity UI | Compare | <https://ui.aceternity.com/components/compare> | ✔ funcional |


### B · Gráficos

#### B · Gráficos

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Chart | <https://ui.shadcn.com/docs/components/base/chart> | ✔ funcional |
| ReUI | Shadcn Chart | <https://reui.io/components/chart> | ✔ funcional |
| Kibo UI | Contribution Graph | <https://www.kibo-ui.com/components/contribution-graph> | ✔ funcional |
| MUI X | MUI X Charts | <https://mui.com/x/react-charts/> | ✔ funcional |
| Tremor | Area Chart | <https://tremor.so/docs/visualizations/area-chart> | ✔ funcional |
| Tremor | Bar Chart | <https://tremor.so/docs/visualizations/bar-chart> | ✔ funcional |
| Tremor | BarList | <https://tremor.so/docs/visualizations/barlist> | ✔ funcional |
| Tremor | Category Bar | <https://tremor.so/docs/visualizations/category-bar> | ✔ funcional |
| Tremor | Donut Chart | <https://tremor.so/docs/visualizations/donut-chart> | ✔ funcional |
| Tremor | Line Chart | <https://tremor.so/docs/visualizations/line-chart> | ✔ funcional |
| Tremor | Spark Chart | <https://tremor.so/docs/visualizations/spark-chart> | ✔ funcional |
| Tremor | Tracker | <https://tremor.so/docs/visualizations/tracker> | ✔ funcional |
| Flowbite | Tailwind CSS Charts - Flowbite | <https://flowbite.com/docs/plugins/charts/> | ✔ funcional |
| Preline UI | Tailwind CSS Charts | <https://preline.co/docs/components/charts.html> | ✔ funcional |
| Preline UI | Tailwind CSS Legend Indicator | <https://preline.co/docs/components/legend-indicator.html> | ✔ funcional |
| HyperUI | Charts | <https://hyperui.dev/components/application/charts/> | ✔ funcional |
| shadcn.io | Chart for React | <https://www.shadcn.io/ui/chart> | ✔ funcional |
| Cult UI | Analytics Chart | <https://www.cult-ui.com/docs/components/analytics-chart> | ✔ funcional |

#### B · Mapas y globos

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Preline UI | Tailwind CSS Datamaps | <https://preline.co/docs/components/datamaps.html> | ✔ funcional |
| Preline UI | Tailwind CSS Maps | <https://preline.co/docs/components/maps.html> | ✔ funcional |
| shadcn.io | Map for React | <https://www.shadcn.io/ui/map> | ✔ funcional |
| Cult UI | Globe (COBE) | <https://www.cult-ui.com/docs/components/globe> | ✔ funcional |
| Magic UI | Dotted Map | <https://magicui.design/docs/components/dotted-map> | ✔ funcional |
| Magic UI | Globe | <https://magicui.design/docs/components/globe> | ✔ funcional |
| Aceternity UI | 3D Globe | <https://ui.aceternity.com/components/3d-globe> | ✔ funcional |
| Aceternity UI | GitHub Globe | <https://ui.aceternity.com/components/github-globe> | ✔ funcional |
| Aceternity UI | World Map | <https://ui.aceternity.com/components/world-map> | ✔ funcional |


### B · Tipografía

#### B · Tipografía y texto

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Marker | <https://ui.shadcn.com/docs/components/base/marker> | ✔ funcional |
| shadcn/ui | Typeset | <https://ui.shadcn.com/docs/components/base/typography> | ✔ funcional · renombrado a «Typeset» en la web |
| Radix UI (Themes) | Blockquote | <https://www.radix-ui.com/themes/docs/components/blockquote> | ✔ funcional |
| Radix UI (Themes) | em | <https://www.radix-ui.com/themes/docs/components/em> | ✔ funcional |
| Radix UI (Themes) | Heading | <https://www.radix-ui.com/themes/docs/components/heading> | ✔ funcional |
| Radix UI (Themes) | Link | <https://www.radix-ui.com/themes/docs/components/link> | ✔ funcional |
| Radix UI (Themes) | Quote | <https://www.radix-ui.com/themes/docs/components/quote> | ✔ funcional |
| Radix UI (Themes) | Strong | <https://www.radix-ui.com/themes/docs/components/strong> | ✔ funcional |
| Radix UI (Themes) | Text | <https://www.radix-ui.com/themes/docs/components/text> | ✔ funcional |
| ReUI | Shadcn Marker | <https://reui.io/components/marker> | ✔ funcional |
| Kibo UI | Typography | <https://www.kibo-ui.com/components/typography> | ✔ funcional |
| Park UI | Heading | <https://park-ui.com/docs/components/heading> | ✔ funcional |
| Park UI | Link | <https://park-ui.com/docs/components/link> | ✔ funcional |
| Park UI | Text | <https://park-ui.com/docs/components/text> | ✔ funcional |
| Material UI | Links | <https://mui.com/material-ui/react-link/> | ✔ funcional |
| Material UI | Typography | <https://mui.com/material-ui/react-typography/> | ✔ funcional |
| Flowbite | Tailwind CSS Blockquote - Flowbite | <https://flowbite.com/docs/typography/blockquote/> | ✔ funcional |
| Flowbite | Tailwind CSS Headings - Flowbite | <https://flowbite.com/docs/typography/headings/> | ✔ funcional |
| Flowbite | Tailwind CSS Links - Flowbite | <https://flowbite.com/docs/typography/links/> | ✔ funcional |
| Flowbite | Tailwind CSS Paragraphs - Flowbite | <https://flowbite.com/docs/typography/paragraphs/> | ✔ funcional |
| Flowbite | Tailwind CSS Text - Flowbite | <https://flowbite.com/docs/typography/text/> | ✔ funcional |
| Flowbite | Tailwind CSS Typography - Flowbite | <https://flowbite.com/docs/components/typography/> | ✔ funcional |
| Preline UI | Tailwind CSS Blockquote | <https://preline.co/docs/components/blockquote.html> | ✔ funcional |
| Preline UI | Tailwind CSS Links | <https://preline.co/docs/components/links.html> | ✔ funcional |
| Preline UI | Tailwind CSS Typography | <https://preline.co/docs/components/typography.html> | ✔ funcional |
| daisyUI | Link | <https://daisyui.com/components/link/> | ✔ funcional |
| shadcn.io | Highlight for React | <https://www.shadcn.io/ui/highlight> | ✔ funcional |
| shadcn.io | Marker for React | <https://www.shadcn.io/ui/marker> | ✔ funcional |
| shadcn.io | Prose for React | <https://www.shadcn.io/ui/prose> | ✔ funcional |
| shadcn.io | Type Table for React | <https://www.shadcn.io/ui/type-table> | ✔ funcional |
| shadcn.io | Typography | <https://www.shadcn.io/ui/typography> | ✔ funcional |


### B · Medios

#### B · Imagen, vídeo y audio

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Kibo UI | Image Zoom | <https://www.kibo-ui.com/components/image-zoom> | ✔ funcional |
| Kibo UI | Video Player | <https://www.kibo-ui.com/components/video-player> | ✔ funcional |
| Material UI | Image List | <https://mui.com/material-ui/react-image-list/> | ✔ funcional |
| Flowbite | Tailwind CSS Gallery (Masonry) - Flowbite | <https://flowbite.com/docs/components/gallery/> | ✔ funcional |
| Flowbite | Tailwind CSS Images - Flowbite | <https://flowbite.com/docs/typography/images/> | ✔ funcional |
| Flowbite | Tailwind CSS Video - Flowbite | <https://flowbite.com/docs/components/video/> | ✔ funcional |
| Preline UI | Tailwind CSS Images | <https://preline.co/docs/components/images.html> | ✔ funcional |
| HyperUI | Media | <https://hyperui.dev/components/application/media/> | ✔ funcional |
| shadcn.io | Audio Player for React | <https://www.shadcn.io/ui/audio-player> | ✔ funcional |
| shadcn.io | Image Zoom for React | <https://www.shadcn.io/ui/image-zoom> | ✔ funcional |
| shadcn.io | Video Player for React | <https://www.shadcn.io/ui/video-player> | ✔ funcional |
| Cult UI | Background Media | <https://www.cult-ui.com/docs/components/bg-media> | ✔ funcional |
| Cult UI | Hover Video Player | <https://www.cult-ui.com/docs/components/hover-video-player> | ✔ funcional |
| Cult UI | YouTube Video Player | <https://www.cult-ui.com/docs/components/youtube-video-player> | ✔ funcional |
| Magic UI | Lens | <https://magicui.design/docs/components/lens> | ✔ funcional |
| Aceternity UI | Lens | <https://ui.aceternity.com/components/lens> | ✔ funcional |


### B · Utilidades y accesibilidad

#### B · Utilidades y accesibilidad

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Direction | <https://ui.shadcn.com/docs/components/base/direction> | ✔ funcional |
| Radix UI (Themes) | Accessible Icon | <https://www.radix-ui.com/themes/docs/components/accessible-icon> | ✔ funcional |
| Radix UI (Themes) | Portal | <https://www.radix-ui.com/themes/docs/components/portal> | ✔ funcional |
| Radix UI (Themes) | Slot | <https://www.radix-ui.com/themes/docs/components/slot> | ✔ funcional |
| Radix UI (Themes) | Visually Hidden | <https://www.radix-ui.com/themes/docs/components/visually-hidden> | ✔ funcional |
| Kibo UI | Theme Switcher | <https://www.kibo-ui.com/components/theme-switcher> | ✔ funcional |
| Park UI | Clipboard | <https://park-ui.com/docs/components/clipboard> | ✔ funcional |
| Material UI | Click-Away Listener | <https://mui.com/material-ui/react-click-away-listener/> | ✔ funcional |
| Material UI | CSS Baseline | <https://mui.com/material-ui/react-css-baseline/> | ✔ funcional |
| Material UI | InitColorSchemeScript | <https://mui.com/material-ui/react-init-color-scheme-script/> | ✔ funcional |
| Material UI | No SSR | <https://mui.com/material-ui/react-no-ssr/> | ✔ funcional |
| Material UI | Portal | <https://mui.com/material-ui/react-portal/> | ✔ funcional |
| Material UI | useMediaQuery | <https://mui.com/material-ui/react-use-media-query/> | ✔ funcional |
| Flowbite | Tailwind CSS Copy to Clipboard - Flowbite | <https://flowbite.com/docs/components/clipboard/> | ✔ funcional |
| Preline UI | Tailwind CSS Clipboard | <https://preline.co/docs/components/clipboard.html> | ✔ funcional |
| daisyUI | Theme Controller | <https://daisyui.com/components/theme-controller/> | ✔ funcional |
| HyperUI | Skip Links | <https://hyperui.dev/components/application/skip-links/> | ✔ funcional |
| shadcn.io | Client Only for React | <https://www.shadcn.io/ui/client-only> | ✔ funcional |
| shadcn.io | Clipboard for React | <https://www.shadcn.io/ui/clipboard> | ✔ funcional |
| shadcn.io | Direction for React | <https://www.shadcn.io/ui/direction> | ✔ funcional |
| shadcn.io | Download Trigger for React | <https://www.shadcn.io/ui/download-trigger> | ✔ funcional |
| shadcn.io | Hitbox for React | <https://www.shadcn.io/ui/hitbox> | ✔ funcional |
| shadcn.io | Link Overlay for React | <https://www.shadcn.io/ui/link-overlay> | ✔ funcional |
| shadcn.io | Show for React | <https://www.shadcn.io/ui/show> | ✔ funcional |
| shadcn.io | Skip Nav for React | <https://www.shadcn.io/ui/skip-nav> | ✔ funcional |
| Magic UI | Theme Toggler | <https://magicui.design/docs/components/animated-theme-toggler> | ✔ funcional |
| Aceternity UI | Focus Cards | <https://ui.aceternity.com/components/focus-cards> | ✔ funcional |


### B · IA y chat

#### B · IA y chat

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| shadcn/ui | Bubble | <https://ui.shadcn.com/docs/components/base/bubble> | ✔ funcional |
| shadcn/ui | Message | <https://ui.shadcn.com/docs/components/base/message> | ✔ funcional |
| shadcn/ui | Message Scroller | <https://ui.shadcn.com/docs/components/base/message-scroller> | ✔ funcional |
| shadcn/ui | Questionnaire | <https://ui.shadcn.com/docs/components/base/questionnaire> | ✔ funcional |
| shadcn/ui | Trace | <https://ui.shadcn.com/docs/components/base/trace> | ✔ funcional |
| ReUI | Shadcn Bubble | <https://reui.io/components/bubble> | ✔ funcional |
| ReUI | Shadcn File Type: Format Colors, Variants, Sizes and MIME Ty | <https://reui.io/components/file-type> | ✔ funcional |
| ReUI | Shadcn Message | <https://reui.io/components/message> | ✔ funcional |
| ReUI | Shadcn Message Scroller | <https://reui.io/components/message-scroller> | ✔ funcional |
| ReUI | Shadcn Questionnaire | <https://reui.io/components/questionnaire> | ✔ funcional |
| ReUI | Shadcn Trace | <https://reui.io/components/trace> | ✔ funcional |
| Kibo UI | Sandbox | <https://www.kibo-ui.com/components/sandbox> | ✔ funcional |
| Origin UI (coss ui) | Composer | <https://coss.com/ui/docs/components/composer> | ✔ funcional |
| MUI X | MUI X Chat | <https://mui.com/x/react-chat/> | ✔ funcional |
| Flowbite | Tailwind CSS Chat Bubble - Flowbite | <https://flowbite.com/docs/components/chat-bubble/> | ✔ funcional |
| Preline UI | Tailwind CSS Chat Bubbles | <https://preline.co/docs/components/chat-bubbles.html> | ✔ funcional |
| daisyUI | Chat bubble | <https://daisyui.com/components/chat/> | ✔ funcional |
| HyperUI | Polls | <https://hyperui.dev/components/marketing/polls/> | ✔ funcional |
| shadcn.io | Agent for React | <https://www.shadcn.io/ui/agent> | ✔ funcional |
| shadcn.io | AI SDK | <https://www.shadcn.io/ui/ai-sdk> | ✔ funcional |
| shadcn.io | Artifact for React | <https://www.shadcn.io/ui/artifact> | ✔ funcional |
| shadcn.io | Bubble for React | <https://www.shadcn.io/ui/bubble> | ✔ funcional |
| shadcn.io | Chain of Thought for React | <https://www.shadcn.io/ui/chain-of-thought> | ✔ funcional |
| shadcn.io | Chat for React | <https://www.shadcn.io/ui/chat> | ✔ funcional |
| shadcn.io | Checkpoint for React | <https://www.shadcn.io/ui/checkpoint> | ✔ funcional |
| shadcn.io | Commit for React | <https://www.shadcn.io/ui/commit> | ✔ funcional |
| shadcn.io | Context for React | <https://www.shadcn.io/ui/context> | ✔ funcional |
| shadcn.io | Environment Variables for React | <https://www.shadcn.io/ui/environment-variables> | ✔ funcional |
| shadcn.io | Generated Image for React | <https://www.shadcn.io/ui/generated-image> | ✔ funcional |
| shadcn.io | Inline Citation for React | <https://www.shadcn.io/ui/inline-citation> | ✔ funcional |
| shadcn.io | Markdown | <https://www.shadcn.io/ui/markdown> | ✔ funcional |
| shadcn.io | Message for React | <https://www.shadcn.io/ui/message> | ✔ funcional |
| shadcn.io | Message Branch for React | <https://www.shadcn.io/ui/message-branch> | ✔ funcional |
| shadcn.io | Message Scroller for React | <https://www.shadcn.io/ui/message-scroller> | ✔ funcional |
| shadcn.io | Mic Selector for React | <https://www.shadcn.io/ui/mic-selector> | ✔ funcional |
| shadcn.io | Model Selector for React | <https://www.shadcn.io/ui/model-selector> | ✔ funcional |
| shadcn.io | Open in Chat for React | <https://www.shadcn.io/ui/open-in-chat> | ✔ funcional |
| shadcn.io | Package Info for React | <https://www.shadcn.io/ui/package-info> | ✔ funcional |
| shadcn.io | Persona for React | <https://www.shadcn.io/ui/persona> | ✔ funcional |
| shadcn.io | Plan for React | <https://www.shadcn.io/ui/plan> | ✔ funcional |
| shadcn.io | Prompt Input for React | <https://www.shadcn.io/ui/prompt-input> | ✔ funcional |
| shadcn.io | Questionnaire for React | <https://www.shadcn.io/ui/questionnaire> | ✔ funcional |
| shadcn.io | Queue for React | <https://www.shadcn.io/ui/queue> | ✔ funcional |
| shadcn.io | Reasoning for React | <https://www.shadcn.io/ui/reasoning> | ✔ funcional |
| shadcn.io | Sandbox for React | <https://www.shadcn.io/ui/sandbox> | ✔ funcional |
| shadcn.io | Sandbox Run for React | <https://www.shadcn.io/ui/sandbox-run> | ✔ funcional |
| shadcn.io | Schema Display for React | <https://www.shadcn.io/ui/schema-display> | ✔ funcional |
| shadcn.io | Sources for React | <https://www.shadcn.io/ui/sources> | ✔ funcional |
| shadcn.io | Speech Input for React | <https://www.shadcn.io/ui/speech-input> | ✔ funcional |
| shadcn.io | Stack Trace for React | <https://www.shadcn.io/ui/stack-trace> | ✔ funcional |
| shadcn.io | Subagent for React | <https://www.shadcn.io/ui/subagent> | ✔ funcional |
| shadcn.io | Suggestion for React | <https://www.shadcn.io/ui/suggestion> | ✔ funcional |
| shadcn.io | TanStack AI | <https://www.shadcn.io/ui/tanstack-ai> | ✔ funcional |
| shadcn.io | Task for React | <https://www.shadcn.io/ui/task> | ✔ funcional |
| shadcn.io | Test Results for React | <https://www.shadcn.io/ui/test-results> | ✔ funcional |
| shadcn.io | Tool for React | <https://www.shadcn.io/ui/tool> | ✔ funcional |
| shadcn.io | Trace for React | <https://www.shadcn.io/ui/trace> | ✔ funcional |
| shadcn.io | Transcription for React | <https://www.shadcn.io/ui/transcription> | ✔ funcional |
| shadcn.io | Voice Selector for React | <https://www.shadcn.io/ui/voice-selector> | ✔ funcional |
| shadcn.io | Web Preview for React | <https://www.shadcn.io/ui/web-preview> | ✔ funcional |
| Cult UI | Agent Suggest Card Stack | <https://www.cult-ui.com/docs/components/agent-suggest-card-stack> | ✔ funcional |
| Cult UI | AI Instructions | <https://www.cult-ui.com/docs/components/ai-instructions> | ✔ funcional |
| Cult UI | Choice Poll | <https://www.cult-ui.com/docs/components/choice-poll> | ✔ funcional |
| Cult UI | Feature Poll | <https://www.cult-ui.com/docs/components/feature-poll> | ✔ funcional |
| Cult UI | Feature Voting | <https://www.cult-ui.com/docs/components/feature-voting> | ✔ funcional |
| Cult UI | Poll Widget | <https://www.cult-ui.com/docs/components/poll-widget> | ✔ funcional |
| Cult UI | Prompt Composer | <https://www.cult-ui.com/docs/components/prompt-composer> | ✔ funcional |
| Cult UI | Prompt Library | <https://www.cult-ui.com/docs/components/prompt-library> | ✔ funcional |
| Cult UI | Speech Bubble | <https://www.cult-ui.com/docs/components/speech-bubble> | ✔ funcional |
| Cult UI | Vote Tally | <https://www.cult-ui.com/docs/components/vote-tally> | ✔ funcional |
| Aceternity UI | Image Generation Loader | <https://ui.aceternity.com/components/image-generation-loader> | ✔ funcional |


### B · Marketing

#### B · Secciones de marketing

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Kibo UI | Stories | <https://www.kibo-ui.com/components/stories> | ✔ funcional |
| Flowbite | Tailwind CSS Footer - Flowbite | <https://flowbite.com/docs/components/footer/> | ✔ funcional |
| Flowbite | Tailwind CSS Jumbotron - Flowbite | <https://flowbite.com/docs/components/jumbotron/> | ✔ funcional |
| daisyUI | Footer | <https://daisyui.com/components/footer/> | ✔ funcional |
| daisyUI | Hero | <https://daisyui.com/components/hero/> | ✔ funcional |
| HyperUI | Blog Cards | <https://hyperui.dev/components/marketing/blog-cards/> | ✔ funcional |
| HyperUI | Carts | <https://hyperui.dev/components/marketing/carts/> | ✔ funcional |
| HyperUI | CTAs | <https://hyperui.dev/components/marketing/ctas/> | ✔ funcional |
| HyperUI | FAQs | <https://hyperui.dev/components/marketing/faqs/> | ✔ funcional |
| HyperUI | Feature Grids | <https://hyperui.dev/components/marketing/feature-grids/> | ✔ funcional |
| HyperUI | Footers | <https://hyperui.dev/components/marketing/footers/> | ✔ funcional |
| HyperUI | Header | <https://hyperui.dev/components/marketing/headers/> | ✔ funcional · plural/sinónimo en el título |
| HyperUI | Logo Clouds | <https://hyperui.dev/components/marketing/logo-clouds/> | ✔ funcional |
| HyperUI | Newsletter Signup | <https://hyperui.dev/components/marketing/newsletter-signup/> | ✔ funcional |
| HyperUI | Pricing | <https://hyperui.dev/components/marketing/pricing/> | ✔ funcional |
| HyperUI | Product Cards | <https://hyperui.dev/components/marketing/product-cards/> | ✔ funcional |
| HyperUI | Product Collections | <https://hyperui.dev/components/marketing/product-collections/> | ✔ funcional |
| HyperUI | Sections | <https://hyperui.dev/components/marketing/sections/> | ✔ funcional |
| HyperUI | Team Sections | <https://hyperui.dev/components/marketing/team-sections/> | ✔ funcional |
| HyperUI | Testimonials | <https://hyperui.dev/components/marketing/testimonials/> | ✔ funcional |
| shadcn.io | Animated Testimonials for React | <https://www.shadcn.io/ui/animated-testimonials> | ✔ funcional |
| Cult UI | Feature Sticky Section | <https://www.cult-ui.com/docs/components/feature-sticky-section> | ✔ funcional |
| Cult UI | Hero Color Panels | <https://www.cult-ui.com/docs/components/hero-color-panels> | ✔ funcional |
| Cult UI | Hero Dithering | <https://www.cult-ui.com/docs/components/hero-dithering> | ✔ funcional |
| Cult UI | Hero Heatmap | <https://www.cult-ui.com/docs/components/hero-heatmap> | ✔ funcional |
| Cult UI | Hero Liquid Metal | <https://www.cult-ui.com/docs/components/hero-liquid-metal> | ✔ funcional |
| Cult UI | Hero Static Radial Gradient | <https://www.cult-ui.com/docs/components/hero-static-radial-gradient> | ✔ funcional |
| Cult UI | Tweet Grid | <https://www.cult-ui.com/docs/components/tweet-grid> | ✔ funcional |
| Magic UI | Tweet Card | <https://magicui.design/docs/components/tweet-card> | ✔ funcional |
| Aceternity UI | Animated Testimonials | <https://ui.aceternity.com/components/animated-testimonials> | ✔ funcional |
| Aceternity UI | Cards | <https://ui.aceternity.com/components/cards-free> | ✔ funcional |
| Aceternity UI | Feature Sections | <https://ui.aceternity.com/components/feature-sections-free> | ✔ funcional |
| Aceternity UI | Hero Highlight | <https://ui.aceternity.com/components/hero-highlight> | ✔ funcional |
| Aceternity UI | Hero Parallax | <https://ui.aceternity.com/components/hero-parallax> | ✔ funcional |
| Aceternity UI | Hero Sections | <https://ui.aceternity.com/components/hero-sections-free> | ✔ funcional |


### B · Animación y efectos

#### B · Animación y efectos visuales

| Biblioteca | Componente | Enlace | Estado |
|---|---|---|---|
| Kibo UI | Credit Card | <https://www.kibo-ui.com/components/credit-card> | ✔ funcional |
| Kibo UI | Cursor | <https://www.kibo-ui.com/components/cursor> | ✔ funcional |
| Kibo UI | Deck | <https://www.kibo-ui.com/components/deck> | ✔ funcional |
| Kibo UI | Glimpse | <https://www.kibo-ui.com/components/glimpse> | ✔ funcional |
| Kibo UI | Marquee | <https://www.kibo-ui.com/components/marquee> | ✔ funcional |
| Kibo UI | Reel | <https://www.kibo-ui.com/components/reel> | ✔ funcional |
| Preline UI | Tailwind CSS Confetti Animation | <https://preline.co/docs/components/confetti.html> | ✔ funcional |
| Preline UI | Tailwind CSS Marquee | <https://preline.co/docs/components/marquee.html> | ✔ funcional |
| daisyUI | Aura | <https://daisyui.com/components/aura/> | ✔ funcional |
| daisyUI | Hover 3D Card | <https://daisyui.com/components/hover-3d/> | ✔ funcional |
| daisyUI | Hover Gallery | <https://daisyui.com/components/hover-gallery/> | ✔ funcional |
| daisyUI | Mask | <https://daisyui.com/components/mask/> | ✔ funcional |
| daisyUI | Text Rotate | <https://daisyui.com/components/text-rotate/> | ✔ funcional |
| shadcn.io | Animated Beam for React | <https://www.shadcn.io/ui/animated-beam> | ✔ funcional |
| shadcn.io | Animated Cursor for React | <https://www.shadcn.io/ui/animated-cursor> | ✔ funcional |
| shadcn.io | Canvas for React | <https://www.shadcn.io/ui/canvas> | ✔ funcional |
| shadcn.io | 3D Card for React | <https://www.shadcn.io/ui/card-3d> | ✔ funcional |
| shadcn.io | Credit Card for React | <https://www.shadcn.io/ui/credit-card> | ✔ funcional |
| shadcn.io | Cursor for React | <https://www.shadcn.io/ui/cursor> | ✔ funcional |
| shadcn.io | Float for React | <https://www.shadcn.io/ui/float> | ✔ funcional |
| shadcn.io | Hello Effect for React | <https://www.shadcn.io/ui/hello-effect> | ✔ funcional |
| shadcn.io | Marquee for React | <https://www.shadcn.io/ui/marquee> | ✔ funcional |
| shadcn.io | 3D Marquee for React | <https://www.shadcn.io/ui/marquee-3d> | ✔ funcional |
| shadcn.io | Motion Highlight for React | <https://www.shadcn.io/ui/motion-highlight> | ✔ funcional |
| shadcn.io | 3D Pin for React | <https://www.shadcn.io/ui/pin-3d> | ✔ funcional |
| shadcn.io | Pixel Image for React | <https://www.shadcn.io/ui/pixel-image> | ✔ funcional |
| shadcn.io | Shimmer for React | <https://www.shadcn.io/ui/shimmer> | ✔ funcional |
| Cult UI | AI Blob Warp | <https://www.cult-ui.com/docs/components/ai-blob-warp> | ✔ funcional |
| Cult UI | Background Animate Button | <https://www.cult-ui.com/docs/components/bg-animate-button> | ✔ funcional |
| Cult UI | Fractal Dot Grid | <https://www.cult-ui.com/docs/components/bg-animated-fractal-grid> | ✔ funcional |
| Cult UI | Background Image Texture | <https://www.cult-ui.com/docs/components/bg-image-texture> | ✔ funcional |
| Cult UI | Border Beam Button | <https://www.cult-ui.com/docs/components/border-beam-button> | ✔ funcional |
| Cult UI | Border Beam Card | <https://www.cult-ui.com/docs/components/border-beam-card> | ✔ funcional |
| Cult UI | Canvas Fractal Grid | <https://www.cult-ui.com/docs/components/canvas-fractal-grid> | ✔ funcional |
| Cult UI | Circuit Board | <https://www.cult-ui.com/docs/components/circuit-board> | ✔ funcional |
| Cult UI | Cosmic Button | <https://www.cult-ui.com/docs/components/cosmic-button> | ✔ funcional |
| Cult UI | Cutout Card | <https://www.cult-ui.com/docs/components/cutout-card> | ✔ funcional |
| Cult UI | Distorted Glass | <https://www.cult-ui.com/docs/components/distorted-glass> | ✔ funcional |
| Cult UI | Dither Image | <https://www.cult-ui.com/docs/components/dither-image> | ✔ funcional |
| Cult UI | Dynamic Island | <https://www.cult-ui.com/docs/components/dynamic-island> | ✔ funcional |
| Cult UI | Edge Blur | <https://www.cult-ui.com/docs/components/edge-blur> | ✔ funcional |
| Cult UI | Expandable Screen | <https://www.cult-ui.com/docs/components/expandable-screen> | ✔ funcional |
| Cult UI | Fluid AI Workloads | <https://www.cult-ui.com/docs/components/fluid-ai-workloads> | ✔ funcional |
| Cult UI | Fluted Glass | <https://www.cult-ui.com/docs/components/fluted-glass> | ✔ funcional |
| Cult UI | Folded Card | <https://www.cult-ui.com/docs/components/folded-card> | ✔ funcional |
| Cult UI | Gateway Endpoint Illustration | <https://www.cult-ui.com/docs/components/gateway-endpoint-illustration> | ✔ funcional |
| Cult UI | Gateway Route Illustration | <https://www.cult-ui.com/docs/components/gateway-route-illustration> | ✔ funcional |
| Cult UI | Gateway SVG Illustration | <https://www.cult-ui.com/docs/components/gateway-svg-illustration> | ✔ funcional |
| Cult UI | Gradient Heading | <https://www.cult-ui.com/docs/components/gradient-heading> | ✔ funcional |
| Cult UI | Grid Beam | <https://www.cult-ui.com/docs/components/grid-beam> | ✔ funcional |
| Cult UI | Illustration Card Grid | <https://www.cult-ui.com/docs/components/illustration-card-grid> | ✔ funcional |
| Cult UI | Illustration Comment Bubble | <https://www.cult-ui.com/docs/components/illustration-comment-bubble> | ✔ funcional |
| Cult UI | Illustration Cursor | <https://www.cult-ui.com/docs/components/illustration-cursor> | ✔ funcional |
| Cult UI | Illustration Fluid Rendering | <https://www.cult-ui.com/docs/components/illustration-fluid-rendering> | ✔ funcional |
| Cult UI | Illustration Globe Vercel | <https://www.cult-ui.com/docs/components/illustration-globe-vercel> | ✔ funcional |
| Cult UI | Illustration Graph | <https://www.cult-ui.com/docs/components/illustration-graph> | ✔ funcional |
| Cult UI | Lightboard | <https://www.cult-ui.com/docs/components/lightboard> | ✔ funcional |
| Cult UI | Marketing Feature Code | <https://www.cult-ui.com/docs/components/marketing-feature-code> | ✔ funcional |
| Cult UI | Marketing Hero Analytics | <https://www.cult-ui.com/docs/components/marketing-hero-analytics> | ✔ funcional |
| Cult UI | Merging Bubbles | <https://www.cult-ui.com/docs/components/merging-bubbles> | ✔ funcional |
| Cult UI | Metal Button | <https://www.cult-ui.com/docs/components/metal-button> | ✔ funcional |
| Cult UI | Morph Surface | <https://www.cult-ui.com/docs/components/morph-surface> | ✔ funcional |
| Cult UI | Neumorph Button | <https://www.cult-ui.com/docs/components/neumorph-button> | ✔ funcional |
| Cult UI | Neumorph Eyebrow | <https://www.cult-ui.com/docs/components/neumorph-eyebrow> | ✔ funcional |
| Cult UI | Onboarding | <https://www.cult-ui.com/docs/components/onboarding> | ✔ funcional |
| Cult UI | Organic Button | <https://www.cult-ui.com/docs/components/organic-button> | ✔ funcional |
| Cult UI | Organic Card | <https://www.cult-ui.com/docs/components/organic-card> | ✔ funcional |
| Cult UI | Organic Card Small | <https://www.cult-ui.com/docs/components/organic-card-small> | ✔ funcional |
| Cult UI | Pixel Heading | <https://www.cult-ui.com/docs/components/pixel-heading-character> | ✔ funcional |
| Cult UI | Pixel Heading (Word) | <https://www.cult-ui.com/docs/components/pixel-heading-word> | ✔ funcional |
| Cult UI | Pixel Paragraph | <https://www.cult-ui.com/docs/components/pixel-paragraph-words> | ✔ funcional |
| Cult UI | Pixel Paragraph Inverse | <https://www.cult-ui.com/docs/components/pixel-paragraph-words-inverse> | ✔ funcional |
| Cult UI | Security Checkpoint | <https://www.cult-ui.com/docs/components/security-checkpoint> | ✔ funcional |
| Cult UI | Shader Lens Blur | <https://www.cult-ui.com/docs/components/shader-lens-blur> | ✔ funcional |
| Cult UI | Shift Card | <https://www.cult-ui.com/docs/components/shift-card> | ✔ funcional |
| Cult UI | Squiggle Arrow | <https://www.cult-ui.com/docs/components/squiggle-arrow> | ✔ funcional |
| Cult UI | Stripe Background Guides | <https://www.cult-ui.com/docs/components/stripe-bg-guides> | ✔ funcional |
| Cult UI | SVG Bands | <https://www.cult-ui.com/docs/components/svg-bands> | ✔ funcional |
| Cult UI | SVG Shapes | <https://www.cult-ui.com/docs/components/svg-shapes> | ✔ funcional |
| Cult UI | SVG Shapes Animated | <https://www.cult-ui.com/docs/components/svg-shapes-animated> | ✔ funcional |
| Cult UI | Tabs Illustration Vercel | <https://www.cult-ui.com/docs/components/tabs-illustration-vercel> | ✔ funcional |
| Cult UI | Terminal Animation | <https://www.cult-ui.com/docs/components/terminal-animation> | ✔ funcional |
| Cult UI | Text Animate | <https://www.cult-ui.com/docs/components/text-animate> | ✔ funcional |
| Cult UI | Text GIF | <https://www.cult-ui.com/docs/components/text-gif> | ✔ funcional |
| Cult UI | Texture Card | <https://www.cult-ui.com/docs/components/texture-card> | ✔ funcional |
| Cult UI | Texture Overlay | <https://www.cult-ui.com/docs/components/texture-overlay> | ✔ funcional |
| Cult UI | Typewriter | <https://www.cult-ui.com/docs/components/typewriter> | ✔ funcional |
| Magic UI | Animated Beam | <https://magicui.design/docs/components/animated-beam> | ✔ funcional |
| Magic UI | Animated Gradient Text | <https://magicui.design/docs/components/animated-gradient-text> | ✔ funcional |
| Magic UI | Animated Grid Pattern | <https://magicui.design/docs/components/animated-grid-pattern> | ✔ funcional |
| Magic UI | Animated Shiny Text | <https://magicui.design/docs/components/animated-shiny-text> | ✔ funcional |
| Magic UI | Aurora Text | <https://magicui.design/docs/components/aurora-text> | ✔ funcional |
| Magic UI | Backlight | <https://magicui.design/docs/components/backlight> | ✔ funcional |
| Magic UI | Blur Fade | <https://magicui.design/docs/components/blur-fade> | ✔ funcional |
| Magic UI | Border Beam | <https://magicui.design/docs/components/border-beam> | ✔ funcional |
| Magic UI | Comic Text | <https://magicui.design/docs/components/comic-text> | ✔ funcional |
| Magic UI | Confetti | <https://magicui.design/docs/components/confetti> | ✔ funcional |
| Magic UI | Cool Mode | <https://magicui.design/docs/components/cool-mode> | ✔ funcional |
| Magic UI | Dia Text Reveal | <https://magicui.design/docs/components/dia-text-reveal> | ✔ funcional |
| Magic UI | Dot Pattern | <https://magicui.design/docs/components/dot-pattern> | ✔ funcional |
| Magic UI | Flickering Grid | <https://magicui.design/docs/components/flickering-grid> | ✔ funcional |
| Magic UI | Floating 3D Particles | <https://magicui.design/docs/components/floating-3d-particles> | ✔ funcional |
| Magic UI | Glare Hover | <https://magicui.design/docs/components/glare-hover> | ✔ funcional |
| Magic UI | Glyph Matrix | <https://magicui.design/docs/components/glyph-matrix> | ✔ funcional |
| Magic UI | Grid Pattern | <https://magicui.design/docs/components/grid-pattern> | ✔ funcional |
| Magic UI | Hexagon Pattern | <https://magicui.design/docs/components/hexagon-pattern> | ✔ funcional |
| Magic UI | Text Highlighter | <https://magicui.design/docs/components/highlighter> | ✔ funcional |
| Magic UI | Hyper Text | <https://magicui.design/docs/components/hyper-text> | ✔ funcional |
| Magic UI | Icon Cloud | <https://magicui.design/docs/components/icon-cloud> | ✔ funcional |
| Magic UI | Interactive Grid Pattern | <https://magicui.design/docs/components/interactive-grid-pattern> | ✔ funcional |
| Magic UI | Interactive Hover Button | <https://magicui.design/docs/components/interactive-hover-button> | ✔ funcional |
| Magic UI | Kinetic Text | <https://magicui.design/docs/components/kinetic-text> | ✔ funcional |
| Magic UI | Light Rays | <https://magicui.design/docs/components/light-rays> | ✔ funcional |
| Magic UI | Line Shadow Text | <https://magicui.design/docs/components/line-shadow-text> | ✔ funcional |
| Magic UI | Magic Card | <https://magicui.design/docs/components/magic-card> | ✔ funcional |
| Magic UI | Marquee | <https://magicui.design/docs/components/marquee> | ✔ funcional |
| Magic UI | Meteors | <https://magicui.design/docs/components/meteors> | ✔ funcional |
| Magic UI | Morphing Text | <https://magicui.design/docs/components/morphing-text> | ✔ funcional |
| Magic UI | Neon Gradient Card | <https://magicui.design/docs/components/neon-gradient-card> | ✔ funcional |
| Magic UI | Noise Texture | <https://magicui.design/docs/components/noise-texture> | ✔ funcional |
| Magic UI | Orbiting Circles | <https://magicui.design/docs/components/orbiting-circles> | ✔ funcional |
| Magic UI | Particles | <https://magicui.design/docs/components/particles> | ✔ funcional |
| Magic UI | Pixel Image | <https://magicui.design/docs/components/pixel-image> | ✔ funcional |
| Magic UI | Pointer | <https://magicui.design/docs/components/pointer> | ✔ funcional |
| Magic UI | Progressive Blur | <https://magicui.design/docs/components/progressive-blur> | ✔ funcional |
| Magic UI | Pulsating Button | <https://magicui.design/docs/components/pulsating-button> | ✔ funcional |
| Magic UI | Rainbow Button | <https://magicui.design/docs/components/rainbow-button> | ✔ funcional |
| Magic UI | Retro Grid | <https://magicui.design/docs/components/retro-grid> | ✔ funcional |
| Magic UI | Ripple | <https://magicui.design/docs/components/ripple> | ✔ funcional |
| Magic UI | Ripple Button | <https://magicui.design/docs/components/ripple-button> | ✔ funcional |
| Magic UI | Scroll Based Velocity | <https://magicui.design/docs/components/scroll-based-velocity> | ✔ funcional |
| Magic UI | Scroll Progress | <https://magicui.design/docs/components/scroll-progress> | ✔ funcional |
| Magic UI | Shimmer Button | <https://magicui.design/docs/components/shimmer-button> | ✔ funcional |
| Magic UI | Shine Border | <https://magicui.design/docs/components/shine-border> | ✔ funcional |
| Magic UI | Shiny Button | <https://magicui.design/docs/components/shiny-button> | ✔ funcional |
| Magic UI | Smooth Cursor | <https://magicui.design/docs/components/smooth-cursor> | ✔ funcional |
| Magic UI | Sparkles Text | <https://magicui.design/docs/components/sparkles-text> | ✔ funcional |
| Magic UI | Spinning Text | <https://magicui.design/docs/components/spinning-text> | ✔ funcional |
| Magic UI | Striped Pattern | <https://magicui.design/docs/components/striped-pattern> | ✔ funcional |
| Magic UI | Text 3D Flip | <https://magicui.design/docs/components/text-3d-flip> | ✔ funcional |
| Magic UI | Text Animate | <https://magicui.design/docs/components/text-animate> | ✔ funcional |
| Magic UI | Text Reveal | <https://magicui.design/docs/components/text-reveal> | ✔ funcional |
| Magic UI | Typing Animation | <https://magicui.design/docs/components/typing-animation> | ✔ funcional |
| Magic UI | Video Text | <https://magicui.design/docs/components/video-text> | ✔ funcional |
| Magic UI | Warp Background | <https://magicui.design/docs/components/warp-background> | ✔ funcional |
| Magic UI | Word Rotate | <https://magicui.design/docs/components/word-rotate> | ✔ funcional |
| Aceternity UI | 3D Card Effect | <https://ui.aceternity.com/components/3d-card-effect> | ✔ funcional |
| Aceternity UI | 3D Marquee | <https://ui.aceternity.com/components/3d-marquee> | ✔ funcional |
| Aceternity UI | 3D Animated Pin | <https://ui.aceternity.com/components/3d-pin> | ✔ funcional |
| Aceternity UI | ASCII Art | <https://ui.aceternity.com/components/ascii-art> | ✔ funcional |
| Aceternity UI | Aurora Background | <https://ui.aceternity.com/components/aurora-background> | ✔ funcional |
| Aceternity UI | Background Beams | <https://ui.aceternity.com/components/background-beams> | ✔ funcional |
| Aceternity UI | Background Beams With Collision | <https://ui.aceternity.com/components/background-beams-with-collision> | ✔ funcional |
| Aceternity UI | Background Boxes | <https://ui.aceternity.com/components/background-boxes> | ✔ funcional |
| Aceternity UI | Background Cubes Grid | <https://ui.aceternity.com/components/background-cubes-grid> | ✔ funcional |
| Aceternity UI | Background Gradient | <https://ui.aceternity.com/components/background-gradient> | ✔ funcional |
| Aceternity UI | Background Gradient Animation | <https://ui.aceternity.com/components/background-gradient-animation> | ✔ funcional |
| Aceternity UI | Background Lines | <https://ui.aceternity.com/components/background-lines> | ✔ funcional |
| Aceternity UI | Background Ripple Effect | <https://ui.aceternity.com/components/background-ripple-effect> | ✔ funcional |
| Aceternity UI | Canvas Reveal Effect | <https://ui.aceternity.com/components/canvas-reveal-effect> | ✔ funcional |
| Aceternity UI | Canvas Text | <https://ui.aceternity.com/components/canvas-text> | ✔ funcional |
| Aceternity UI | Hover Effect | <https://ui.aceternity.com/components/card-hover-effect> | ✔ funcional |
| Aceternity UI | Card Spotlight | <https://ui.aceternity.com/components/card-spotlight> | ✔ funcional |
| Aceternity UI | Card Stack | <https://ui.aceternity.com/components/card-stack> | ✔ funcional |
| Aceternity UI | Chromatic Image | <https://ui.aceternity.com/components/chromatic-image> | ✔ funcional |
| Aceternity UI | Cloud Shader | <https://ui.aceternity.com/components/cloud-shader> | ✔ funcional |
| Aceternity UI | Colourful Text | <https://ui.aceternity.com/components/colourful-text> | ✔ funcional |
| Aceternity UI | Comet Card | <https://ui.aceternity.com/components/comet-card> | ✔ funcional |
| Aceternity UI | Cover | <https://ui.aceternity.com/components/container-cover> | ✔ funcional |
| Aceternity UI | Container Scroll Animation | <https://ui.aceternity.com/components/container-scroll-animation> | ✔ funcional |
| Aceternity UI | Container Text Flip | <https://ui.aceternity.com/components/container-text-flip> | ✔ funcional |
| Aceternity UI | Direction Aware Hover | <https://ui.aceternity.com/components/direction-aware-hover> | ✔ funcional |
| Aceternity UI | Dither Shader | <https://ui.aceternity.com/components/dither-shader> | ✔ funcional |
| Aceternity UI | Dotted Glow Background | <https://ui.aceternity.com/components/dotted-glow-background> | ✔ funcional |
| Aceternity UI | Draggable Card | <https://ui.aceternity.com/components/draggable-card> | ✔ funcional |
| Aceternity UI | Encrypted Text | <https://ui.aceternity.com/components/encrypted-text> | ✔ funcional |
| Aceternity UI | Flip Words | <https://ui.aceternity.com/components/flip-words> | ✔ funcional |
| Aceternity UI | Following Pointer | <https://ui.aceternity.com/components/following-pointer> | ✔ funcional |
| Aceternity UI | Glare Card | <https://ui.aceternity.com/components/glare-card> | ✔ funcional |
| Aceternity UI | Glowing Effect | <https://ui.aceternity.com/components/glowing-effect> | ✔ funcional |
| Aceternity UI | Glowing Background Stars Card | <https://ui.aceternity.com/components/glowing-stars-effect> | ✔ funcional |
| Aceternity UI | Google Gemini Effect | <https://ui.aceternity.com/components/google-gemini-effect> | ✔ funcional |
| Aceternity UI | Grid and Dot Backgrounds | <https://ui.aceternity.com/components/grid-and-dot-backgrounds> | ✔ funcional |
| Aceternity UI | Hover Border Gradient | <https://ui.aceternity.com/components/hover-border-gradient> | ✔ funcional |
| Aceternity UI | Images Slider | <https://ui.aceternity.com/components/images-slider> | ✔ funcional |
| Aceternity UI | Infinite Moving Cards | <https://ui.aceternity.com/components/infinite-moving-cards> | ✔ funcional |
| Aceternity UI | Keyboard | <https://ui.aceternity.com/components/keyboard> | ✔ funcional |
| Aceternity UI | Lamp Section Header | <https://ui.aceternity.com/components/lamp-effect> | ✔ funcional |
| Aceternity UI | Layout Text Flip | <https://ui.aceternity.com/components/layout-text-flip> | ✔ funcional |
| Aceternity UI | Liquid Glass | <https://ui.aceternity.com/components/liquid-glass> | ✔ funcional |
| Aceternity UI | Fey.com Macbook Scroll | <https://ui.aceternity.com/components/macbook-scroll> | ✔ funcional |
| Aceternity UI | Magnetic Button | <https://ui.aceternity.com/components/magnetic-button> | ✔ funcional |
| Aceternity UI | Meteor Effect | <https://ui.aceternity.com/components/meteors> | ✔ funcional · plural/sinónimo en el título |
| Aceternity UI | Moving Border | <https://ui.aceternity.com/components/moving-border> | ✔ funcional |
| Aceternity UI | Noise Background | <https://ui.aceternity.com/components/noise-background> | ✔ funcional |
| Aceternity UI | Notch | <https://ui.aceternity.com/components/notch> | ✔ funcional |
| Aceternity UI | Parallax Hero Images | <https://ui.aceternity.com/components/parallax-hero-images> | ✔ funcional |
| Aceternity UI | Parallax Grid Scroll | <https://ui.aceternity.com/components/parallax-scroll> | ✔ funcional |
| Aceternity UI | Pixelated Canvas | <https://ui.aceternity.com/components/pixelated-canvas> | ✔ funcional |
| Aceternity UI | Pointer Highlight | <https://ui.aceternity.com/components/pointer-highlight> | ✔ funcional |
| Aceternity UI | Shooting Stars and Stars Background | <https://ui.aceternity.com/components/shooting-stars-and-stars-background> | ✔ funcional |
| Aceternity UI | Sparkles | <https://ui.aceternity.com/components/sparkles> | ✔ funcional |
| Aceternity UI | Spotlight | <https://ui.aceternity.com/components/spotlight> | ✔ funcional |
| Aceternity UI | Spotlight New | <https://ui.aceternity.com/components/spotlight-new> | ✔ funcional |
| Aceternity UI | Squiggly Text | <https://ui.aceternity.com/components/squiggly-text> | ✔ funcional |
| Aceternity UI | Sticky Scroll Reveal | <https://ui.aceternity.com/components/sticky-scroll-reveal> | ✔ funcional |
| Aceternity UI | SVG Mask Effect | <https://ui.aceternity.com/components/svg-mask-effect> | ✔ funcional |
| Aceternity UI | Text Flipping Board | <https://ui.aceternity.com/components/text-flipping-board> | ✔ funcional |
| Aceternity UI | Text Generate Effect | <https://ui.aceternity.com/components/text-generate-effect> | ✔ funcional |
| Aceternity UI | Text Hover Effect | <https://ui.aceternity.com/components/text-hover-effect> | ✔ funcional |
| Aceternity UI | Text Reveal Card | <https://ui.aceternity.com/components/text-reveal-card> | ✔ funcional |
| Aceternity UI | Tracing Beam | <https://ui.aceternity.com/components/tracing-beam> | ✔ funcional |
| Aceternity UI | Typewriter Effect | <https://ui.aceternity.com/components/typewriter-effect> | ✔ funcional |
| Aceternity UI | Vortex Background | <https://ui.aceternity.com/components/vortex> | ✔ funcional |
| Aceternity UI | Wavy Background | <https://ui.aceternity.com/components/wavy-background> | ✔ funcional |
| Aceternity UI | Webcam Pixel Grid | <https://ui.aceternity.com/components/webcam-pixel-grid> | ✔ funcional |
| Aceternity UI | Wobble Card | <https://ui.aceternity.com/components/wobble-card> | ✔ funcional |

<!-- catalogo:fin -->
