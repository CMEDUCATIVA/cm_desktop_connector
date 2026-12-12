#!/usr/bin/env python3
# CM Desktop Connector: traducciones al español de la ventana principal nueva (ActivitiesWindow.qml). Las añade al
# contexto «ActivitiesWindow» de translations/client_es.ts si aún no están. Uso: python admin/cmdc/traducir_ventana.py
import html, os
RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TS = os.path.join(RAIZ, 'translations', 'client_es.ts')
T = [
    ("More options", "Más opciones"),
    ("Log out", "Cerrar sesión"),
    ("This computer is not syncing yet", "Este equipo todavía no sincroniza"),
    ("Your account is connected, but the folder where your projects are saved has not been chosen yet.", "Tu cuenta está conectada, pero falta elegir la carpeta donde se guardan tus proyectos."),
    ("Changes in the CDE do not reach this computer until you resume.", "Los cambios del CDE no llegan a este equipo hasta que continúes."),
    ("Choose folder", "Elegir carpeta"),
    ("Retry", "Reintentar"),
    ("Sync now", "Sincronizar ahora"),
    ("Open folder", "Abrir carpeta"),
    ("No folder yet", "Aún no hay carpeta"),
    ("Manage projects", "Gestionar proyectos"),
    ("Choose which projects this computer downloads", "Elige qué proyectos baja este equipo"),
    ("Open the CDE", "Abrir el CDE"),
    ("Projects on this computer", "Proyectos en este equipo"),
    ("Manage…", "Gestionar…"),
    ("Choose the folder and the projects you mark in the CDE will download.", "Elige la carpeta y bajarán los proyectos que marques en el CDE."),
    ("No projects yet: mark them in «Manage projects».", "Aún no hay proyectos: márcalos en «Gestionar proyectos»."),
    ("Open", "Abrir"),
    ("Recent activity", "Actividad reciente"),
    ("No local folder", "Sin carpeta local"),
    ("Choose", "Elegir"),
    ("Change", "Cambiar"),
]
NUMERUS = ("%n project(s) on this computer", ["%n proyecto en este equipo", "%n proyectos en este equipo"])

s = open(TS, encoding='utf-8').read()
ini = s.index('<name>ActivitiesWindow</name>')
fin = s.index('</context>', ini)
bloque = s[ini:fin]
nuevos = ''
for src, tr in T:
    e = html.escape(src, quote=False)
    if f'<source>{e}</source>' in bloque:
        continue
    nuevos += f'    <message>\n        <source>{e}</source>\n        <translation>{html.escape(tr, quote=False)}</translation>\n    </message>\n'
e = html.escape(NUMERUS[0], quote=False)
if f'<source>{e}</source>' not in bloque:
    formas = ''.join(f'            <numerusform>{html.escape(f, quote=False)}</numerusform>\n' for f in NUMERUS[1])
    nuevos += f'    <message numerus="yes">\n        <source>{e}</source>\n        <translation>\n{formas}        </translation>\n    </message>\n'
s = s[:fin] + nuevos + s[fin:]
open(TS, 'w', encoding='utf-8', newline='').write(s)
print('añadidas', nuevos.count('<message'), 'traducciones a ActivitiesWindow')
