#!/usr/bin/env python3
# CM Desktop Connector: genera los iconos de la marca a partir del icono «cloud-sync» de Iconoir (MIT, ver
# admin/cmdc/ICONOS_LICENCIA.md). Regla: el icono del programa lleva su propio fondo (cuadrado redondeado azul #05002C
# con la nube en blanco), porque Windows lo muestra igual con el tema claro y el oscuro; la bandeja, sin fondo, cambia
# de color con el tema: trazo blanco sobre la barra oscura y azul #05002C sobre la clara.
#   theme/colored/CMDesktopConnector-icon.svg                 icono del programa (.exe, acceso directo, barra de tareas,
#                                                             ventanas): cuadrado azul con la nube blanca
#   theme/colored/es.cmeducativa...-icon.svg                  el mismo (Linux)
#   theme/colored/CMDesktopConnector-w10startmenu.svg         mosaico del menú Inicio (fondo #05002C del manifiesto): blanco
#   theme/colored/icons/CMDesktopConnector-icon-win-folder.svg carpeta del Explorador con el icono en blanco
#   theme/white/state-*.svg  bandeja con la barra oscura: icono blanco + insignia de estado
#   theme/black/state-*.svg  bandeja con la barra clara: icono azul + insignia de estado
# La insignia es el icono de estado de theme/colored (sin cambiar). Sin <svg> anidados (QtSvg es SVG Tiny 1.2).
# Uso: python admin/cmdc/generar_iconos.py   (desde la raíz del repositorio). Borra los PNG generados de esos iconos para
# que la compilación los rehaga (GenerateIconsUtils.cmake no los regenera si existen).
import glob, os, re

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
T = os.path.join(RAIZ, 'theme')
AZUL, BLANCO = '#05002C', '#FFFFFF'
NUBE = ('<path d="M20 17.6073C21.4937 17.0221 23 15.6889 23 13C23 9 19.6667 8 18 8C18 6 18 2 12 2C6 2 6 6 6 8C4.33333 8 1 9 1 13C1 15.6889 2.50628 17.0221 4 17.6073"/>'
        '<path d="M16.4203 19.4874L14.6525 21.2552C13.0904 22.8173 10.5577 22.8173 8.99564 21.2552L8.64209 20.9016"/>'
        '<path d="M16.0667 21.9623L16.4203 19.4874L13.9454 19.841L16.0667 21.9623Z"/>'
        '<path d="M7.58059 16.9016L9.34836 15.1339C10.9105 13.5718 13.4431 13.5718 15.0052 15.1339L15.3588 15.4874"/>'
        '<path d="M7.93413 14.4268L7.58058 16.9017L10.0554 16.5481L7.93413 14.4268Z"/>')
CAB = '<?xml version="1.0" encoding="UTF-8"?>\n<!-- CM Desktop Connector: {q}. Icono «cloud-sync» de Iconoir (MIT). Generado por admin/cmdc/generar_iconos.py. -->\n'

def nube(color, trazo, transform):
    return (f'<g transform="{transform}" fill="none" stroke="{color}" stroke-width="{trazo}" '
            f'stroke-linecap="round" stroke-linejoin="round">{NUBE}</g>')

def escribir(rel, contenido):
    ruta = os.path.join(T, rel)
    if os.path.exists(ruta) and open(ruta, encoding='utf-8').read() == contenido:
        return  # igual que antes: sus PNG siguen valiendo
    open(ruta, 'w', encoding='utf-8', newline='\n').write(contenido)
    base = os.path.splitext(os.path.basename(ruta))[0]
    for png in set(glob.glob(os.path.join(os.path.dirname(ruta), f'*{base}*.png'))):
        os.remove(png)
    print('escrito', rel)

def app(color, q):
    return CAB.format(q=q) + f'<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 256 256">{nube(color, 1.7, "translate(32 30) scale(8)")}</svg>\n'

def programa(q):
    # Margen de 8 px para que el cuadrado no toque el borde del icono; la nube, centrada y algo más gruesa para 16 px.
    return (CAB.format(q=q) + '<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 256 256">'
            f'<rect x="8" y="8" width="240" height="240" rx="52" fill="{AZUL}"/>{nube(BLANCO, 2.0, "translate(44 43) scale(7)")}</svg>\n')

escribir(r'colored\CMDesktopConnector-icon.svg', programa('icono del programa, nube blanca sobre cuadrado azul #05002C'))
linux = [l for l in glob.glob(os.path.join(T, 'colored', '*cmdesktopconnector-icon.svg')) if os.path.basename(l).startswith('es.')]
for l in linux:
    escribir(os.path.relpath(l, T), programa('icono del programa (Linux), nube blanca sobre cuadrado azul #05002C'))
escribir(r'colored\CMDesktopConnector-w10startmenu.svg', app(BLANCO, 'mosaico del menú Inicio: blanco sobre el #05002C del manifiesto'))
escribir(r'colored\icons\CMDesktopConnector-icon-win-folder.svg', CAB.format(q='carpeta sincronizada en el Explorador') +
         '<svg xmlns="http://www.w3.org/2000/svg" width="300" height="300" viewBox="0 0 300 300">'
         '<path d="M20 70 Q20 52 38 52 H112 Q124 52 132 62 L146 80 H262 Q280 80 280 98 V236 Q280 254 262 254 H38 Q20 254 20 236 Z" fill="#0E2045"/>'
         '<path d="M20 104 Q20 92 32 92 H268 Q280 92 280 104 V236 Q280 254 262 254 H38 Q20 254 20 236 Z" fill="#163473"/>'
         + nube(BLANCO, 1.8, 'translate(98 104) scale(4.4)') + '</svg>\n')

# Bandeja: el icono + la insignia de estado (el icono de estado de theme/colored, a 15 px, abajo a la derecha, con un aro
# del color de la barra para separarlo del icono).
def interior(svg):
    s = re.sub(r'<\?xml[^>]*\?>|<!--.*?-->', '', svg, flags=re.S).strip()
    return re.sub(r'^<svg[^>]*>|</svg>\s*$', '', s, flags=re.S)
for sabor, color, aro in (('white', BLANCO, '#202020'), ('black', AZUL, '#F3F3F3')):
    for estado in sorted(glob.glob(os.path.join(T, 'colored', 'state-*.svg'))):
        nombre = os.path.basename(estado)
        insignia = interior(open(estado, encoding='utf-8').read())
        escribir(os.path.join(sabor, nombre), CAB.format(q=f'bandeja con la barra {"oscura" if sabor == "white" else "clara"}, {nombre[6:-4]}') +
                 '<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 32 32">'
                 + nube(color, 2.0, 'translate(0 1) scale(1.08)') +
                 f'<circle cx="24.5" cy="24.5" r="8" fill="{aro}"/><g transform="translate(17 17) scale(0.9375)">{insignia}</g></svg>\n')
