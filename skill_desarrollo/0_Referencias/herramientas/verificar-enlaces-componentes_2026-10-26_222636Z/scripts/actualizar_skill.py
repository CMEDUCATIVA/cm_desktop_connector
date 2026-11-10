"""Escribe el Anexo B (componentes clasificados con enlaces verificados) dentro del skill, entre
<!-- catalogo:inicio --> y <!-- catalogo:fin -->, con un índice que da a cada tipo sus palabras clave y el
rango exacto de líneas de su tabla, para que el agente lea solo ese rango. También actualiza la línea marcada
<!-- indice:fin-linea --> del procedimiento con la línea donde termina el índice.
Uso: actualizar_skill.py <catalogo_componentes_NNNN.json> <skill_componente_NNNN.md>
Si el contenido cambia, versionar el skill según el procedimiento; este script no renombra archivos."""
import json, re, sys
from urllib.parse import urlparse

cat_path, skill_path = sys.argv[1:3]
data = json.load(open(cat_path, encoding="utf-8"))
cats = data["categorias"]
total = sum(len(v) for v in cats.values())
libs = sorted({x["biblioteca"] for v in cats.values() for x in v})
demo = sum(1 for v in cats.values() for x in v if "demo verificada" in x["estado"])
broken = sum(1 for v in cats.values() for x in v if not x["estado"].startswith("✔"))


def slug(url):
    s = urlparse(url).path.rstrip("/").split("/")[-1]
    return re.sub(r"\.html$", "", re.sub(r"^react-", "", s))


def keywords(items, limit=8):
    seen = []
    for x in items:
        s = slug(x["url"])
        if s not in seen:
            seen.append(s)
    return ", ".join(seen[:limit]) + (" …" if len(seen) > limit else "")


def tables():
    out, fam = [], None
    for key, items in cats.items():
        f, t = key.split(" · ", 1)
        if f != fam:
            out += ["", f"### B · {f}", ""]; fam = f
        out += [f"#### B · {t}", "", "| Biblioteca | Componente | Enlace | Estado |", "|---|---|---|---|"]
        out += [f"| {x['biblioteca']} | {x['componente'].replace('|', '/')} | <{x['url']}> | {x['estado']} |" for x in items]
        out.append("")
    return out


def header(ranges, end_line):
    out = [f"Generado: {data['generado']}. Datos: `{cat_path.replace(chr(92), '/').split('herramientas/')[-1]}`.", "",
           f"- **{total} enlaces** de {len(libs)} fuentes en **{len(cats)} tipos**. **Enlaces rotos: {broken}.**",
           f"- **Criterio de «funcional»:** {data['criterio']}.",
           f"- **«Demo verificada»** ({demo}): Chrome real (Playwright) encontró el control de la demo por su rol ARIA, también dentro de iframes. Las notas explican las demos con otra estructura.",
           "- **Licencias:** ver el Anexo A.", "",
           "### Índice del Anexo B (leer solo el rango del tipo)", "",
           f"Este índice termina en la línea {end_line}. Para un componente, buscar su tipo o sus palabras clave aquí y leer **solo** sus líneas, por ejemplo con `Read offset=<desde> limit=<n>` o buscando `#### B · <Tipo>`.", "",
           "| Familia | Tipo | Palabras clave (slugs) | Enlaces | Líneas |", "|---|---|---|---|---|"]
    for key, items in cats.items():
        f, t = key.split(" · ", 1)
        a, b = ranges.get(key, (0, 0))
        out.append(f"| {f} | {t} | {keywords(items)} | {len(items)} | {a}–{b} |")
    return out + [""]


text = open(skill_path, encoding="utf-8").read()
if "<!-- catalogo:inicio -->" not in text or "<!-- catalogo:fin -->" not in text:
    sys.exit("El skill no tiene los marcadores del Anexo B.")
before, rest = text.split("<!-- catalogo:inicio -->", 1)
_, after = rest.split("<!-- catalogo:fin -->", 1)

# Dos pasadas: el índice tiene un número fijo de líneas, así que los rangos calculados con un índice provisional valen.
body = tables()
draft = header({}, 0)
start = before.count("\n") + 2  # primera línea tras el marcador de inicio
idx_end = start + len(draft) - 1
ranges, line = {}, start + len(draft)
cur = None
for i, l in enumerate(body):
    n = line + i
    if l.startswith("#### B · "):
        if cur: ranges[cur] = (ranges[cur][0], n - 2)
        t = l[len("#### B · "):]
        cur = next(k for k in cats if k.split(" · ", 1)[1] == t)
        ranges[cur] = (n, n)
if cur: ranges[cur] = (ranges[cur][0], line + len(body) - 1)
block = "\n".join(header(ranges, idx_end) + body)
new_before = re.sub(r"(<!-- indice:fin-linea -->)\s*\d*", lambda m: m.group(1) + str(idx_end), before)
new = new_before + "<!-- catalogo:inicio -->\n" + block + "\n<!-- catalogo:fin -->" + after
open(skill_path, "w", encoding="utf-8", newline="\n").write(new)

# Verificación: cada rango empieza en su encabezado.
lines = new.split("\n")
bad = [k for k, (a, _) in ranges.items() if not lines[a - 1].startswith("#### B · " + k.split(" · ", 1)[1])]
print(f"Anexo B escrito: {total} enlaces, {len(cats)} tipos; índice termina en la línea {idx_end}; rangos erróneos: {len(bad)}")
if bad: sys.exit(1)
