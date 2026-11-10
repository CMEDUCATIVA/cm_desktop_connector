"""Cliente de la API de diagramas del CDE (draw.io y cajas Interactiva «GenUI»).

El token se lee de la variable DIAGRAMAS_API_TOKEN (sección «API de diagramas» de acceso.md); nunca se imprime.
Salida JSON en UTF-8.

Uso:
  diagramas.py listar
  diagramas.py buscar <texto> [--contenido]
  diagramas.py leer <ruta> [--xml-a <archivo>]
  diagramas.py versiones <ruta>
  diagramas.py interfaz <ruta>                       # lista las cajas UI-n
  diagramas.py catalogo [--a <archivo>]              # catálogo de componentes de la Interfaz
  diagramas.py crear-ui <ruta> <spec.json> [--x N --y N --ancho N --alto N --pagina N --id NOMBRE]
  diagramas.py llenar-ui <ruta> <UI-n> <spec.json> --autorizado
        Sustituye la spec de una caja existente. Solo con autorización expresa del usuario para ESA caja
        (por ejemplo, una CajaVacia que el usuario pidió llenar).
No hay orden de borrado: borrar una caja o un diagrama requiere que el usuario lo pida y se hace aparte.
"""
import argparse, base64, json, os, sys, urllib.error, urllib.parse, urllib.request

BASE = "https://cmproyectos.cmeducativa.es/projects/cmeducativa/almacenamiento/diagramas"
sys.stdout.reconfigure(encoding="utf-8")


def call(method, route, params=None, body=None):
    token = os.environ.get("DIAGRAMAS_API_TOKEN")
    if not token:
        sys.exit("Falta DIAGRAMAS_API_TOKEN (ver la sección «API de diagramas» de acceso.md).")
    url = BASE + ("/" + route.strip("/") if route.strip("/") else "")
    if params:
        url += "?" + urllib.parse.urlencode(params)
    data = json.dumps(body, ensure_ascii=False).encode("utf-8") if body is not None else None
    req = urllib.request.Request(url, data=data, method=method, headers={
        "Authorization": "Basic " + base64.b64encode(("apikey:" + token).encode()).decode(),
        "Content-Type": "application/json", "Accept": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=90) as r:
            raw = r.read().decode("utf-8")
            return r.status, (json.loads(raw) if raw.strip().startswith(("{", "[")) else raw)
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode("utf-8", "replace")[:2000]


def show(status, payload):
    print(json.dumps({"status": status, "respuesta": payload}, ensure_ascii=False, indent=1))
    if status >= 400:
        sys.exit(1)


def main():
    p = argparse.ArgumentParser()
    sub = p.add_subparsers(dest="orden", required=True)
    sub.add_parser("listar")
    b = sub.add_parser("buscar"); b.add_argument("texto"); b.add_argument("--contenido", action="store_true")
    l = sub.add_parser("leer"); l.add_argument("ruta"); l.add_argument("--xml-a")
    v = sub.add_parser("versiones"); v.add_argument("ruta")
    i = sub.add_parser("interfaz"); i.add_argument("ruta")
    c = sub.add_parser("catalogo"); c.add_argument("--a")
    cr = sub.add_parser("crear-ui"); cr.add_argument("ruta"); cr.add_argument("spec")
    for k in ("x", "y", "ancho", "alto", "pagina"):
        cr.add_argument("--" + k, type=int)
    cr.add_argument("--id")
    ll = sub.add_parser("llenar-ui"); ll.add_argument("ruta"); ll.add_argument("id"); ll.add_argument("spec")
    ll.add_argument("--autorizado", action="store_true")
    for k in ("ancho", "alto"):
        ll.add_argument("--" + k, type=int)
    a = p.parse_args()

    if a.orden == "listar":
        show(*call("GET", ""))
    elif a.orden == "buscar":
        show(*call("GET", "buscar", {"texto": a.texto, **({"contenido": "true"} if a.contenido else {})}))
    elif a.orden == "leer":
        status, data = call("GET", "leer", {"ruta": a.ruta})
        if a.xml_a and isinstance(data, dict):
            open(a.xml_a, "w", encoding="utf-8").write(data.get("xml", ""))
            data = {k: v for k, v in data.items() if k != "xml"}
        show(status, data)
    elif a.orden == "versiones":
        show(*call("GET", "versiones", {"ruta": a.ruta}))
    elif a.orden == "interfaz":
        show(*call("GET", "interfaz", {"ruta": a.ruta}))
    elif a.orden == "catalogo":
        status, data = call("GET", "interfaz/catalogo")
        if a.a:
            open(a.a, "w", encoding="utf-8").write(data if isinstance(data, str) else json.dumps(data, ensure_ascii=False, indent=1))
            data = f"guardado en {a.a}"
        show(status, data)
    elif a.orden == "crear-ui":
        # Sin id crea la siguiente UI-n. Si se da un id, debe ser NUEVO: nunca se usa crear-ui para cambiar una caja existente.
        status, actuales = call("GET", "interfaz", {"ruta": a.ruta})
        if a.id and isinstance(actuales, dict) and any(it["id"] == a.id for it in actuales.get("items", [])):
            sys.exit(f"{a.id} ya existe: crear-ui no sustituye cajas. Usa llenar-ui solo con autorización del usuario.")
        body = {"ruta": a.ruta, "spec": json.load(open(a.spec, encoding="utf-8"))}
        for k in ("x", "y", "ancho", "alto", "pagina", "id"):
            if getattr(a, k) is not None:
                body[k] = getattr(a, k)
        show(*call("POST", "interfaz", body=body))
    elif a.orden == "llenar-ui":
        if not a.autorizado:
            sys.exit("llenar-ui sustituye una caja existente: requiere --autorizado (autorización expresa del usuario para esa caja).")
        body = {"ruta": a.ruta, "id": a.id, "spec": json.load(open(a.spec, encoding="utf-8"))}
        for k in ("ancho", "alto"):
            if getattr(a, k) is not None:
                body[k] = getattr(a, k)
        show(*call("POST", "interfaz", body=body))


if __name__ == "__main__":
    main()
