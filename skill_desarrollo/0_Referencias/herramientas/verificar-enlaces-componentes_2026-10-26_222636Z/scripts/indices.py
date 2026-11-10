"""Extrae enlaces de componentes de los índices oficiales de las bibliotecas sin sitemap útil. Salida: indices.json."""
import json, re, sys, urllib.request, urllib.parse
UA = {"User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/141.0 Safari/537.36"}
INDEXES = {
    "Kibo UI": ("https://www.kibo-ui.com/components", r"^/components/[a-z0-9-]+$"),
    "Origin UI (coss ui)": ("https://coss.com/ui/docs/components/button", r"^/ui/docs/components/[a-z0-9-]+$"),
    "Origin UI (legacy)": ("https://coss.com/origin", r"^/origin/[a-z0-9-]+$"),
    "Flowbite": ("https://flowbite.com/docs/getting-started/introduction/", r"^/docs/(components|forms|typography|plugins)/[a-z0-9-]+/$"),
    "Radix UI (Primitives)": ("https://www.radix-ui.com/primitives/docs/overview/introduction", r"^/primitives/docs/components/[a-z0-9-]+$"),
    "Radix UI (Themes)": ("https://www.radix-ui.com/themes/docs/overview/getting-started", r"^/themes/docs/components/[a-z0-9-]+$"),
    "Material UI": ("https://mui.com/material-ui/all-components/", r"^/material-ui/react-[a-z0-9-]+/?$"),
    "MUI X": ("https://mui.com/x/introduction/", r"^/x/react-[a-z0-9-]+/?$"),
}
out = {}
for name, (url, rx) in INDEXES.items():
    try:
        with urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=40) as r:
            html = r.read().decode("utf-8", "replace"); final = r.geturl()
        base = "{0.scheme}://{0.netloc}".format(urllib.parse.urlparse(final))
        hrefs = set()
        for h in re.findall(r'href=["\']([^"\'#?]+)', html) + re.findall(r'"(/[a-z0-9/_-]+/?)"', html):
            path = urllib.parse.urlparse(h).path if h.startswith("http") else h
            if h.startswith("http") and urllib.parse.urlparse(h).netloc not in urllib.parse.urlparse(base).netloc: continue
            if re.match(rx, path): hrefs.add(base + path)
        out[name] = sorted(hrefs)
        print(f"{name:24} {len(hrefs):4} desde {final}", flush=True)
    except Exception as e:
        out[name] = []; print(f"{name:24} ERROR {e}", flush=True)
json.dump(out, open(sys.argv[1], "w", encoding="utf-8"), indent=1)
