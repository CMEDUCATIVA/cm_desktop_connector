"""Reúne las URL de componentes de cada biblioteca (sitemaps + índices) y verifica cada una por HTTP.
Funcional = 200, mismo dominio, sin señales de 404 en <title>/<h1>, y el título o el h1 contienen el nombre del componente."""
import json, re, sys, html as H, urllib.request, urllib.parse, concurrent.futures as cf
from collections import OrderedDict
UA = {"User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/141.0 Safari/537.36",
      "Accept-Language": "en,es;q=0.8"}
d = sys.argv[1]
sm = json.load(open(d + "/sitemaps.json", encoding="utf-8"))
ix = json.load(open(d + "/indices.json", encoding="utf-8"))

def pick(lib, rx, prefix=""):
    return sorted({prefix + u if u.startswith("/") else u for u in sm[lib]["urls"] if re.search(rx, prefix + u if u.startswith("/") else u)})

C = OrderedDict()
C["shadcn/ui"] = pick("shadcn/ui", r"ui\.shadcn\.com/docs/components/base/[a-z0-9-]+$")
C["ReUI"] = pick("ReUI", r"reui\.io/components/[a-z0-9-]+$")
C["Kibo UI"] = ix["Kibo UI"]
C["Origin UI (coss ui)"] = ix["Origin UI (coss ui)"]
C["Origin UI (legacy)"] = ix["Origin UI (legacy)"]
C["Aceternity UI"] = pick("Aceternity UI", r"ui\.aceternity\.com/components/[a-z0-9-]+$")
C["Magic UI"] = pick("Magic UI", r"magicui\.design/docs/components/[a-z0-9-]+$")
C["Cult UI"] = pick("Cult UI", r"cult-ui\.com/docs/components/[a-z0-9-]+$")
C["shadcn.io"] = pick("shadcn.io", r"shadcn\.io/ui/[a-z0-9-]+$")
C["Park UI"] = pick("Park UI", r"park-ui\.com/docs/components/[a-z0-9-]+$")
C["HyperUI"] = pick("HyperUI", r"hyperui\.dev/components/(application|marketing|neobrutalism)/[a-z0-9-]+/?$")
C["daisyUI"] = pick("daisyUI", r"daisyui\.com/components/[a-z0-9-]+/?$")
C["Flowbite"] = ix["Flowbite"]
C["Preline UI"] = pick("Preline UI", r"preline\.co/docs/components/[a-z0-9-]+\.html$")
C["Radix UI (Primitives)"] = ix["Radix UI (Primitives)"]
C["Radix UI (Themes)"] = ix["Radix UI (Themes)"]
C["Material UI"] = ix["Material UI"]
C["MUI X"] = ix["MUI X"]
C["Tremor"] = pick("Tremor", r"^https://tremor\.so/docs/(inputs|ui|visualizations)/[a-z0-9-]+$", "https://tremor.so")

def slug(url):
    s = urllib.parse.urlparse(url).path.rstrip("/").split("/")[-1]
    return re.sub(r"\.html$", "", re.sub(r"^react-", "", s))

BAD = re.compile(r"\b(404|not found|page not found|no encontrad)", re.I)
def check(lib, url):
    s = slug(url)
    words = [w for w in re.split(r"[-_]", s) if len(w) > 2 and w not in ("the", "and", "with")] or [s]
    try:
        req = urllib.request.Request(url, headers=UA)
        with urllib.request.urlopen(req, timeout=45) as r:
            body = r.read(1_500_000).decode("utf-8", "replace"); status = r.status; final = r.geturl()
    except urllib.error.HTTPError as e:
        return dict(lib=lib, url=url, slug=s, status=e.code, ok=False, reason=f"HTTP {e.code}")
    except Exception as e:
        return dict(lib=lib, url=url, slug=s, status=0, ok=False, reason=str(e)[:80])
    title = H.unescape(re.sub(r"\s+", " ", (re.search(r"<title[^>]*>(.*?)</title>", body, re.S | re.I) or [None, ""])[1])).strip()
    h1 = H.unescape(re.sub(r"<[^>]+>|\s+", " ", (re.search(r"<h1[^>]*>(.*?)</h1>", body, re.S | re.I) or [None, ""])[1])).strip()
    same = urllib.parse.urlparse(final).netloc.split(".")[-2:] == urllib.parse.urlparse(url).netloc.split(".")[-2:]
    hay = (title + " " + h1).lower().replace("-", " ")
    named = any(w.lower() in hay for w in words)
    bad = bool(BAD.search(title) or BAD.search(h1))
    ok = status == 200 and same and not bad and named
    reason = "" if ok else ("redirige a otro dominio" if not same else "título de 404" if bad else "título no corresponde")
    return dict(lib=lib, url=url, final=final if final != url else None, slug=s, status=status, ok=ok, title=title[:120], h1=h1[:80], reason=reason)

jobs = [(lib, u) for lib, urls in C.items() for u in urls]
print("candidatas:", len(jobs), {k: len(v) for k, v in C.items()}, flush=True)
res = []
with cf.ThreadPoolExecutor(max_workers=12) as ex:
    for i, r in enumerate(ex.map(lambda a: check(*a), jobs), 1):
        res.append(r)
        if i % 100 == 0: print(i, flush=True)
json.dump(res, open(d + "/verificadas.json", "w", encoding="utf-8"), ensure_ascii=False, indent=1)
from collections import Counter
print("ok por biblioteca:", {lib: f"{sum(r['ok'] for r in res if r['lib']==lib)}/{sum(1 for r in res if r['lib']==lib)}" for lib in C})
for r in res:
    if not r["ok"]: print("FALLA", r["lib"], r["url"], r.get("status"), r.get("reason"), "|", r.get("title", "")[:60])
