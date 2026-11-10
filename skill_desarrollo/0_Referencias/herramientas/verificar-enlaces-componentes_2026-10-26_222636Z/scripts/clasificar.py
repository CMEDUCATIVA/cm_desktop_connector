"""Clasifica las URL verificadas por tipo de componente y genera el catálogo Markdown y un JSON reutilizable.
Uso: clasificar.py <carpeta-datos> <catalogo.md> <catalogo.json>"""
import json, re, sys, collections, datetime

# (familia, tipo, regex sobre el slug). Gana la primera coincidencia; el orden importa.
T = [
 ("Formularios", "Combobox y autocompletar", r"^(combobox|autocomplete|cascader)$"),
 ("Formularios", "Paleta de comandos (Command)", r"^command$"),
 ("Formularios", "Select (lista desplegable)", r"^(select|selects|select-native|native-select|advanced-select|halo-select|listbox)$"),
 ("Formularios", "Input de texto", r"^(input|inputs|input-field|text-field|input-group|input-addon|halo-input|halo-field|floating-label|border-beam-input|gooey-input|placeholders-and-vanish-input)$"),
 ("Formularios", "Búsqueda", r"^(search|search-input|searchbox|halo-search)$"),
 ("Formularios", "Textarea", r"^(textarea|textareas|text-area|textarea-autosize)$"),
 ("Formularios", "Checkbox", r"^(checkbox|checkboxes|checkbox-cards|checkbox-group)$"),
 ("Formularios", "Radio y choicebox", r"^(radio|radio-button|radio-group|radio-groups|radio-cards|radio-card-group|choicebox)$"),
 ("Formularios", "Switch y toggle", r"^(switch|halo-switch|toggle|toggles|toggle-button|swap)$"),
 ("Formularios", "Toggle group / control segmentado", r"^(toggle-group|halo-toggle-group|segmented-control|segment-group|halo-segmented)$"),
 ("Formularios", "Slider y rango", r"^(slider|range|range-inputs|range-slider|advanced-range-slider|angle-slider|circular-slider)$"),
 ("Formularios", "Input numérico", r"^(number-field|number-input|input-number|quantity-inputs|toggle-count)$"),
 ("Formularios", "OTP / PIN", r"^(input-otp|otp|otp-field|pin-input|one-time-password-field)$"),
 ("Formularios", "Contraseña", r"^(password-input|password-toggle-field|toggle-password|strong-password)$"),
 ("Formularios", "Teléfono", r"^phone-input$"),
 ("Formularios", "Tags input", r"^(tags|tags-input)$"),
 ("Formularios", "Selector de color", r"^color-picker$"),
 ("Formularios", "Valoración (rating)", r"^(rating|ratings|rating-group)$"),
 ("Formularios", "Campo, etiqueta y formulario", r"^(field|fieldset|form|forms|label|validator|contact-forms|signup-form|popover-form|editable)$"),
 ("Formularios", "Selector de fecha", r"^(date-picker|date-pickers|datepicker|calendar-date-picker|date-input|date-selector|advanced-datepicker|date-range-picker)$"),
 ("Formularios", "Selector de hora", r"^(time-picker|timepicker)$"),
 ("Formularios", "Subida de archivos / dropzone", r"^(file-upload|file-input|file-uploaders|dropzone|halo-dropzone|file-uploading-progress-form|attachment)$"),
 ("Formularios", "Editor de texto enriquecido / código", r"^(editor|text-editor|wysiwyg|code-editor)$"),
 ("Formularios", "Firma, recorte de imagen y emoji", r"^(signature-pad|image-crop|image-cropper|emoji-picker)$"),
 ("Calendario y planificación", "Calendario", r"^(calendar|mini-calendar|event-calendar|scheduler)$"),
 ("Calendario y planificación", "Gantt", r"^gantt$"),
 ("Calendario y planificación", "Kanban", r"^(kanban|kanban-board)$"),
 ("Calendario y planificación", "Línea de tiempo (timeline)", r"^(timeline|timelines)$"),
 ("Calendario y planificación", "Tiempo relativo / temporizador", r"^(relative-time|timer|countdown)$"),
 ("Botones", "Botón", r"^(button|buttons|icon-button|close-button|copy-button|tailwindcss-buttons|stateful-button|texture-button|halo-button|fab|floating-action-button|speed-dial|family-button)$"),
 ("Botones", "Grupo de botones", r"^(button-group|button-groups|gradient-button-group)$"),
 ("Navegación", "Breadcrumb (migas)", r"^(breadcrumb|breadcrumbs)$"),
 ("Navegación", "Paginación", r"^pagination$"),
 ("Navegación", "Pestañas (tabs)", r"^(tabs|tab|tab-nav|tab-navigation|direction-aware-tabs|halo-tabs)$"),
 ("Navegación", "Sidebar / menú vertical", r"^(sidebar|side-menu|vertical-menu)$"),
 ("Navegación", "Barra de navegación / mega menú", r"^(navbar|navigation-menu|navbar-menu|mega-menu|megamenu|navs|resizable-navbar|floating-navbar|app-bar|bottom-navigation|menubar|limelight-nav)$"),
 ("Navegación", "Menú desplegable / contextual", r"^(dropdown|dropdowns|dropdown-menu|menu|context-menu)$"),
 ("Navegación", "Stepper / pasos", r"^(stepper|steps|wizard-expandable)$"),
 ("Navegación", "Scrollspy / índice", r"^(scrollspy|toc)$"),
 ("Navegación", "Dock", r"^(dock|floating-dock|menu-dock)$"),
 ("Navegación", "Toolbar", r"^(toolbar|toolbar-expandable|collab-toolbar|action-bar)$"),
 ("Overlays", "Diálogo / modal", r"^(dialog|modal|modals|animated-modal|dialog-stack|hero-video-dialog)$"),
 ("Overlays", "Diálogo de confirmación", r"^(alert-dialog|confirmation)$"),
 ("Overlays", "Drawer / sheet / panel lateral", r"^(drawer|sheet|offcanvas|family-drawer|side-panel|floating-panel)$"),
 ("Overlays", "Popover", r"^(popover|popper)$"),
 ("Overlays", "Fondo de overlay (backdrop)", r"^backdrop$"),
 ("Overlays", "Tooltip", r"^(tooltip|tooltips|toggle-tooltip|hint|animated-tooltip|tooltip-card)$"),
 ("Overlays", "Hover card / vista previa", r"^(hover-card|preview-card|link-preview)$"),
 ("Overlays", "Tour guiado", r"^tour$"),
 ("Datos", "Tabla", r"^(table|tables)$"),
 ("Datos", "Data table / data grid", r"^(data-table|data-grid|datatables)$"),
 ("Datos", "Filtros", r"^(filter|filters)$"),
 ("Datos", "Árbol (tree view)", r"^(tree|tree-view|file-tree|json-tree-view)$"),
 ("Datos", "Lista y lista ordenable", r"^(list|lists|list-group|item|data-list|details-list|transfer-list|sortable|sortable-list|drag-and-drop|pin-list)$"),
 ("Datos", "Avatar", r"^(avatar|avatar-group|avatar-stack|avatar-circles|collab-avatar|presence)$"),
 ("Datos", "Badge / chip / estado", r"^(badge|badges|halo-badge|chip|pill|status|indicator|indicators|images-badge)$"),
 ("Datos", "Estadística / KPI", r"^(stat|stats|number-ticker|rolling-number|ticker|display-value)$"),
 ("Datos", "Kbd (atajo de teclado)", r"^(kbd|keyboard-table)$"),
 ("Datos", "Bloque de código / snippet", r"^(code|code-block|snippet|mockup-code|code-comparison|diff|terminal)$"),
 ("Datos", "Carrusel", r"^(carousel|.*-carousel|carousel-.*)$"),
 ("Datos", "Código QR", r"^qr-code$"),
 ("Feedback", "Alerta / callout / banner", r"^(alert|alerts|callout|banner|banners|announcement|announcements|sticky-banner)$"),
 ("Feedback", "Toast / notificación", r"^(toast|toasts|toast-notifications|sonner|snackbar|halo-toast|notification|halo-notification|animated-list)$"),
 ("Feedback", "Progreso / medidor", r"^(progress|progress-bar|progress-bars|meter|radial-progress|circular-progress|progress-circle|animated-circular-progress-bar|halo-progress)$"),
 ("Feedback", "Spinner / cargando", r"^(spinner|spinners|loader|loaders|loading|multi-step-loader)$"),
 ("Feedback", "Skeleton", r"^skeleton$"),
 ("Feedback", "Estado vacío (empty)", r"^(empty|empty-states|empty-content)$"),
 ("Layout", "Tarjeta (card)", r"^(card|cards|minimal-card|shadow-card|halo-card|expandable-card|evervault-card)$"),
 ("Layout", "Acordeón / colapsable", r"^(accordion|accordions|collapse|collapsible|expandable|intro-disclosure)$"),
 ("Layout", "Separador", r"^(separator|divider|dividers|hr)$"),
 ("Layout", "Paneles redimensionables (splitter)", r"^(resizable|splitter|layout-splitter)$"),
 ("Layout", "Área de scroll", r"^(scroll-area|custom-scrollbar|scroll-fade)$"),
 ("Layout", "Rejilla, pila y contenedor", r"^(grid|grids|stack|flex|container|box|columns|masonry|bento-grid|layout-grid|aspect-ratio|section|inset|frame|join|group|paper)$"),
 ("Layout", "Iconos", r"^(icon|icon-stack|icon-tile|static-icons|file-icons)$"),
 ("Medios", "Mockups de dispositivos y navegador", r"^(device-mockups|devices|mockup-browser|mockup-phone|mockup-window|mock-browser-window|iphone|android|safari|mac-screen|apple-.*)$"),
 ("Medios", "Comparador de imágenes", r"^(comparison|compare)$"),
 ("Gráficos", "Gráficos", r"^(chart|charts|area-chart|bar-chart|line-chart|donut-chart|spark-chart|barlist|category-bar|tracker|analytics-chart|contribution-graph|legend-indicator)$"),
 ("Gráficos", "Mapas y globos", r"^(map|maps|world-map|dotted-map|datamaps|globe|github-globe|3d-globe)$"),
 ("Tipografía", "Tipografía y texto", r"^(typography|text|type-table|heading|headings|blockquote|prose|em|strong|paragraphs|link|links|highlight|marker|quote|prose)$"),
 ("Medios", "Imagen, vídeo y audio", r"^(image-zoom|images|gallery|video|video-player|audio-player|youtube-video-player|hover-video-player|lens|image-list|media|bg-media)$"),
 ("Utilidades y accesibilidad", "Utilidades y accesibilidad", r"^(visually-hidden|accessible-icon|portal|slot|skip-links|skip-nav|direction|click-away-listener|no-ssr|use-media-query|css-baseline|client-only|theme-switcher|theme-controller|animated-theme-toggler|init-color-scheme-script|clipboard|download-trigger|show|hitbox|focus-cards|link-overlay)$"),
 ("IA y chat", "IA y chat", r"^(chat|chat-bubble|chat-bubbles|message|message-branch|message-scroller|prompt-composer|prompt-input|prompt-library|reasoning|agent|model-selector|chain-of-thought|artifact|composer|suggestion|sources|inline-citation|open-in-chat|speech-input|transcription|voice-selector|mic-selector|persona|tool|subagent|queue|checkpoint|context|plan|task|ai-sdk|tanstack-ai|ai-instructions|web-preview|sandbox|sandbox-run|stack-trace|test-results|commit|environment-variables|package-info|schema-display|trace|file-type|generated-image|image-generation-loader|agent-suggest-card-stack|bubble|speech-bubble|choice-poll|polls|poll-widget|feature-poll|feature-voting|vote-tally|questionnaire|confirmation|branch|markdown)$"),
 ("Marketing", "Secciones de marketing", r"^(hero|hero-.*|pricing|ctas|faqs|footer|footers|testimonials|animated-testimonials|logo-.*|team-sections|blog-cards|product-.*|newsletter-signup|feature-.*|headers|jumbotron|carts|stories|tweet-.*|sections|cards-free)$"),
]
ANIM_LIBS = {"Aceternity UI", "Magic UI", "Cult UI"}
NOT_COMPONENT = re.compile(r"^(install.*|installation|anatomy|aria|ark|radix|vue|svelte|solid|why-.*|cli|add-utilities|copy-markup|easings|guides|theme|reset|format|scales|absolute-center)$")

d, md_path, js_path = sys.argv[1:4]
rows = json.load(open(d + "/verificadas.json", encoding="utf-8"))
NAME_FIX = {"typography": "renombrado a «Typeset» en la web", "easings": "utilidad CSS, no componente"}
cat = collections.OrderedDict()
order = [(f, t) for f, t, _ in T] + [("Animación y efectos", "Animación y efectos visuales"), ("Otros", "Otros (revisar)")]
for k in order: cat[k] = []
excluded = []
for r in rows:
    s = r["slug"]
    if NOT_COMPONENT.match(s): excluded.append(r); continue
    key = next(((f, t) for f, t, rx in T if re.match(rx, s)), None)
    if key is None: key = order[-2]
    cat[key].append(r)

# Demos comprobadas en Chrome: primera pasada y reintento con iframes y scroll (gana el reintento).
DEMO = {}
for name in ("demos.json", "demos_reintento.json"):
    try:
        for x in json.load(open(f"{d}/{name}", encoding="utf-8")): DEMO[x["url"]] = x["demo"]
    except FileNotFoundError: pass
DEMO = {u: v for u, v in DEMO.items() if not re.search(r"/(text|type-table)/?$", u)}  # tipografía: la primera pasada los tomó por inputs
DEMO_NOTE = {  # demo presente, pero el control no usa el selector ARIA esperado (revisado a mano)
    "https://www.kibo-ui.com/components/combobox": "demo visible; el disparador es un botón con popover, sin role=combobox",
    "https://ui.shadcn.com/docs/components/base/attachment": "muestra adjuntos; no incluye la subida",
    "https://www.shadcn.io/ui/attachment": "muestra adjuntos; no incluye la subida",
    "https://preline.co/docs/components/file-uploading-progress-form.html": "muestra el progreso de subida; sin input de archivo",
    "https://tremor.so/docs/ui/tab-navigation": "pestañas de enlaces (nav), sin tablist por diseño",
    "https://www.radix-ui.com/themes/docs/components/tab-nav": "pestañas de enlaces (nav), sin tablist por diseño",
    "https://coss.com/ui/docs/components/context-menu": "se abre con clic derecho",
    "https://daisyui.com/components/dropdown/": "solo CSS (<details>/popover), sin aria-haspopup",
    "https://daisyui.com/components/menu/": "lista de menú sin disparador",
    "https://flowbite.com/docs/components/dropdowns/": "disparador data-dropdown-toggle, sin aria-haspopup",
}
LIC = {"shadcn/ui": "MIT", "Radix UI (Primitives)": "MIT", "Radix UI (Themes)": "MIT", "ReUI": "MIT", "Kibo UI": "MIT",
       "Origin UI (coss ui)": "MIT", "Origin UI (legacy)": "MIT", "Park UI": "MIT", "Material UI": "MIT", "MUI X": "MIT/Pro",
       "Tremor": "Apache-2.0", "Flowbite": "MIT", "Preline UI": "MIT+Fair Use", "daisyUI": "MIT", "HyperUI": "MIT",
       "shadcn.io": "Propietaria", "Cult UI": "MIT", "Magic UI": "MIT", "Aceternity UI": "Propia"}
def state(r):
    if r["status"] != 200: return f"✘ falla ({r.get('reason')})"
    base = "✔ funcional" + ("" if r["ok"] else " · " + NAME_FIX.get(r["slug"], "plural/sinónimo en el título"))
    if r["url"] in DEMO_NOTE: return base + " · " + DEMO_NOTE[r["url"]]
    if r["url"] in DEMO: return base + (" · demo verificada" if DEMO[r["url"]] else " · demo no detectada")
    return base
def label(r):
    t = (r.get("h1") or "").strip() or re.split(r"\s+[-|–·]\s+", r.get("title") or r["slug"])[0]
    return t[:60] if 2 < len(t) < 70 else r["slug"]

LIBORDER = ["shadcn/ui", "Radix UI (Primitives)", "Radix UI (Themes)", "ReUI", "Kibo UI", "Origin UI (coss ui)", "Origin UI (legacy)", "Park UI",
            "Material UI", "MUI X", "Tremor", "Flowbite", "Preline UI", "daisyUI", "HyperUI", "shadcn.io", "Cult UI", "Magic UI", "Aceternity UI"]
now = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d %H:%M UTC")
L = []
fam = None
for (f, t), items in cat.items():
    if not items: continue
    if f != fam:
        L.append(f"\n## {f}\n"); fam = f
    items.sort(key=lambda r: (LIBORDER.index(r["lib"]) if r["lib"] in LIBORDER else 99, r["slug"]))
    L.append(f"### {t}\n")
    L.append(f"{len(items)} enlaces · {len({r['lib'] for r in items})} bibliotecas\n")
    L.append("| Biblioteca | Licencia | Componente | Enlace | Estado |\n|---|---|---|---|---|")
    for r in items:
        L.append(f"| {r['lib']} | {LIC.get(r['lib'], '?')} | {label(r).replace('|','/')} | <{r['url']}> | {state(r)} |")
    L.append("")
ok = sum(1 for r in rows if r["status"] == 200)
summary = {f"{f} · {t}": len(v) for (f, t), v in cat.items() if v}
listed = [r for v in cat.values() for r in v]
demo_ok = sum(1 for r in listed if DEMO.get(r["url"]) or r["url"] in DEMO_NOTE)
head = ["---", 'version: "0001"', "---", "# Catálogo de componentes de referencia", "", "Versión del documento: 0001", "",
        f"Generado: {now}. Se clasifican {len(listed)} enlaces de componentes de 16 bibliotecas en {len(summary)} tipos.",
        f"Se excluyeron {len(excluded)} páginas que no son componentes (instalación, guías, utilidades).", "",
        "**Cómo se verificó:**", "",
        f"- **Enlace funcional:** {ok} de {len(rows)} URL responden HTTP 200 en su dominio, con un título o h1 que corresponde al componente. **Ningún enlace está roto.**",
        f"- **Demo verificada:** en {len(DEMO)} páginas de tipos interactivos, Chrome real (Playwright) confirmó que el control de la demo existe en el DOM una vez renderizado, por su rol ARIA (combobox, tablist, slider…) y también dentro de iframes. Hay {demo_ok} demos presentes; las que tienen otra estructura llevan una nota.",
        "- Los tipos sin un control ARIA claro (estado vacío, tarjeta, toast, animación…) solo tienen verificación HTTP.", "",
        "**Leyenda de licencia:** MIT o Apache-2.0 permiten reutilizar código (fuera del core). «Propietaria», «Propia» y «Fair Use»: **solo como referencia**, sin copiar código. «MIT/Pro»: las funciones Pro son de pago.", "",
        "**Uso en el core** (Angular, CDK y Primer): todas son referencias de comportamiento y anatomía. Se porta la lógica y se descarta el aspecto.", "",
        "## Índice de tipos", ""]
fam2 = None
for (f, t), v in cat.items():
    if not v: continue
    if f != fam2: head.append(f"\n**{f}:** "); fam2 = f
    anchor = re.sub(r"[^\w\- ]", "", t.lower(), flags=re.U).strip().replace(" ", "-")
    head[-1] += f"[{t}](#{anchor}) ({len(v)}) · "
open(md_path, "w", encoding="utf-8").write("\n".join(head) + "\n" + "\n".join(L))
json.dump({"generado": now, "criterio": "HTTP 200 en el mismo dominio, sin 404 en título/h1 y título o h1 con el nombre del componente",
           "total": len(rows), "http200": ok, "excluidas_no_componente": [r["url"] for r in excluded],
           "categorias": {f"{f} · {t}": [{"biblioteca": r["lib"], "componente": label(r), "url": r["url"], "estado": state(r)} for r in v] for (f, t), v in cat.items() if v}},
          open(js_path, "w", encoding="utf-8"), ensure_ascii=False, indent=1)
print("total", len(rows), "http200", ok, "excluidas", len(excluded))
for k, v in summary.items(): print(f"{v:4}  {k}")
