"""Prueba sitemaps de las bibliotecas y guarda las URL encontradas en sitemaps.json (solo lectura HTTP)."""
import json, re, sys, urllib.request, gzip
SITES = {
    "shadcn/ui": "https://ui.shadcn.com", "ReUI": "https://reui.io", "Kibo UI": "https://www.kibo-ui.com",
    "Origin UI": "https://coss.com", "Aceternity UI": "https://ui.aceternity.com", "Magic UI": "https://magicui.design",
    "Cult UI": "https://www.cult-ui.com", "shadcn.io": "https://www.shadcn.io", "Park UI": "https://park-ui.com",
    "HyperUI": "https://www.hyperui.dev", "daisyUI": "https://daisyui.com", "Flowbite": "https://flowbite.com",
    "Preline UI": "https://preline.co", "Radix UI": "https://www.radix-ui.com", "Material UI": "https://mui.com",
    "Tremor": "https://www.tremor.so",
}
UA = {"User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/141.0 Safari/537.36"}
def get(url):
    with urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=40) as r:
        data = r.read()
        if url.endswith(".gz") or data[:2] == b"\x1f\x8b": data = gzip.decompress(data)
        return r.status, r.geturl(), data.decode("utf-8", "replace")
def locs(xml): return re.findall(r"<loc>\s*([^<\s]+)\s*</loc>", xml)
out = {}
for name, base in SITES.items():
    urls, tried = [], []
    candidates = [base + "/sitemap.xml", base + "/sitemap-index.xml", base + "/sitemap_index.xml"]
    try:
        _, _, robots = get(base + "/robots.txt")
        candidates = re.findall(r"(?im)^sitemap:\s*(\S+)", robots) + candidates
    except Exception as e: tried.append(f"robots: {e}")
    seen = set()
    queue = list(dict.fromkeys(candidates))
    while queue and len(seen) < 40:
        sm = queue.pop(0)
        if sm in seen: continue
        seen.add(sm)
        try:
            status, final, body = get(sm)
            found = locs(body)
            if "<sitemapindex" in body: queue += [u for u in found if u not in seen]
            else: urls += found
            tried.append(f"{status} {sm} -> {len(found)}")
            if urls and sm in candidates[-3:]: break
        except Exception as e: tried.append(f"ERR {sm}: {str(e)[:80]}")
    out[name] = {"base": base, "tried": tried, "urls": sorted(set(urls))}
    print(f"{name:14} {len(out[name]['urls']):5} urls | " + " ; ".join(tried[:4]), flush=True)
json.dump(out, open(sys.argv[1], "w", encoding="utf-8"), ensure_ascii=False, indent=1)
