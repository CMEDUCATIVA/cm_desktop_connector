#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 CM Educativa
# SPDX-License-Identifier: GPL-2.0-or-later
#
# CM Desktop Connector: publica una versión en las releases de GitHub para la descarga a mano y para el actualizador
# automático del programa (NSISUpdater). Sube el instalador y update.xml, lo que consulta el programa en
# https://github.com/CMEDUCATIVA/cm_desktop_connector/releases/latest/download/update.xml (APPLICATION_UPDATE_URL de
# NEXTCLOUD.cmake). La versión, 35.0.50-cm.N, sale de VERSION.cmake y de CMDC_VERSION_CM de NEXTCLOUD.cmake.
#
# Uso (desde la raíz del repositorio, con el commit ya subido a GitHub):
#   python admin/cmdc/publicar_release.py <instalador .exe> [--notas notas.md]
#   python admin/cmdc/publicar_release.py --solo-xml <archivo>     escribe update.xml sin publicar nada
# La credencial de GitHub es la que Git ya tiene guardada (git credential fill); no se muestra ni se guarda.
import argparse
import hashlib
import json
import re
import subprocess
import sys
import urllib.error
import urllib.request
from pathlib import Path
from xml.sax.saxutils import escape

RAIZ = Path(__file__).resolve().parents[2]
REPO = 'CMEDUCATIVA/cm_desktop_connector'
PRODUCTO = 'CM Desktop Connector'
API = f'https://api.github.com/repos/{REPO}'


def leer_cmake(archivo, variable):
    texto = (RAIZ / archivo).read_text(encoding='utf-8')
    m = re.search(r'^\s*set\(\s*' + variable + r'\s+"?(\d+)"?\s*\)', texto, re.M)
    if not m:
        sys.exit(f'{archivo}: no se encontró {variable}')
    return int(m.group(1))


def version():
    """(35.0.50.N para el actualizador, 35.0.50-cm.N para las personas)."""
    base = '.'.join(str(leer_cmake('VERSION.cmake', f'MIRALL_VERSION_{p}')) for p in ('MAJOR', 'MINOR', 'PATCH'))
    cm = leer_cmake('NEXTCLOUD.cmake', 'CMDC_VERSION_CM')
    return f'{base}.{cm}', f'{base}-cm.{cm}'


def nombres(humana):
    etiqueta = f'v{humana}'
    instalador = f'CM-Desktop-Connector-{humana}-setup.exe'
    web = f'https://github.com/{REPO}/releases/tag/{etiqueta}'
    descarga = f'https://github.com/{REPO}/releases/download/{etiqueta}/{instalador}'
    return etiqueta, instalador, web, descarga


def update_xml(numerica, humana):
    """Lo que lee UpdateInfo::parseString(): <owncloudclient> con version, versionstring, web y downloadurl."""
    _, _, web, descarga = nombres(humana)
    return ('<?xml version="1.0" encoding="UTF-8"?>\n<owncloudclient>\n'
            f'  <version>{escape(numerica)}</version>\n'
            f'  <versionstring>{escape(f"{PRODUCTO} {humana}")}</versionstring>\n'
            f'  <web>{escape(web)}</web>\n'
            f'  <downloadurl>{escape(descarga)}</downloadurl>\n'
            '</owncloudclient>\n')


def notas_por_defecto(humana, sha256):
    return (f'{PRODUCTO} {humana} para Windows 10 y 11 (64 bits).\n\n'
            '## Instalación\n'
            '- **Con el programa ya instalado** (desde la 35.0.50-cm.11): se actualiza solo. Descarga la versión nueva en '
            'segundo plano, avisa y la instala al volver a abrirlo. Las versiones anteriores no se actualizan solas: '
            'instala una vez a mano la cm.11 o una posterior.\n'
            f'- **A mano:** descarga `{nombres(humana)[1]}` (en «Assets», abajo), ábrelo y sigue el asistente. Si ya '
            'tienes una versión anterior, se actualiza encima.\n'
            '- El instalador no está firmado: si Windows muestra «Windows protegió su PC», pulsa «Más información» y '
            '«Ejecutar de todas formas».\n\n'
            f'SHA-256 del instalador: `{sha256}`\n')


def token():
    salida = subprocess.run(['git', 'credential', 'fill'], input='protocol=https\nhost=github.com\n\n',
                            capture_output=True, text=True, timeout=120, check=True).stdout
    valor = dict(linea.split('=', 1) for linea in salida.splitlines() if '=' in linea).get('password')
    if not valor:
        sys.exit('Git no tiene una credencial de github.com')
    return valor


def peticion(metodo, url, credencial, datos=None, tipo=None):
    cabeceras = {'Authorization': f'Bearer {credencial}', 'Accept': 'application/vnd.github+json',
                 'X-GitHub-Api-Version': '2022-11-28', 'User-Agent': 'cmdc-publicar-release'}
    if tipo:
        cabeceras['Content-Type'] = tipo
    req = urllib.request.Request(url, data=datos, method=metodo, headers=cabeceras)
    try:
        with urllib.request.urlopen(req, timeout=900) as r:
            return r.status, json.loads(r.read() or b'{}')
    except urllib.error.HTTPError as e:
        return e.code, json.loads(e.read() or b'{}')


def commit_publicado():
    """El commit actual, que ya debe estar en GitHub (la etiqueta se crea sobre él)."""
    sha = subprocess.run(['git', 'rev-parse', 'HEAD'], cwd=RAIZ, capture_output=True, text=True, check=True).stdout.strip()
    remotas = subprocess.run(['git', 'branch', '-r', '--contains', sha], cwd=RAIZ, capture_output=True, text=True,
                             check=True).stdout
    if 'origin/' not in remotas:
        sys.exit(f'El commit {sha[:7]} no está en GitHub: súbelo antes de publicar.')
    return sha


def descargar(url):
    req = urllib.request.Request(url, headers={'User-Agent': 'cmdc-publicar-release'})
    with urllib.request.urlopen(req, timeout=900) as r:
        return r.read()


def publicar(instalador, notas):
    numerica, humana = version()
    etiqueta, nombre_instalador, _, descarga = nombres(humana)
    if instalador.name != nombre_instalador:
        sys.exit(f'El instalador se llama {instalador.name}; para la versión {humana} debe llamarse {nombre_instalador}')
    contenido = instalador.read_bytes()
    sha256 = hashlib.sha256(contenido).hexdigest().upper()
    sha = commit_publicado()
    credencial = token()

    estado, _ = peticion('GET', f'{API}/releases/tags/{etiqueta}', credencial)
    if estado != 404:
        sys.exit(f'Ya hay una release {etiqueta} (HTTP {estado}): sube CMDC_VERSION_CM en NEXTCLOUD.cmake.')
    cuerpo = notas.read_text(encoding='utf-8') if notas else notas_por_defecto(humana, sha256)
    estado, release = peticion('POST', f'{API}/releases', credencial, json.dumps({
        'tag_name': etiqueta, 'target_commitish': sha, 'name': f'{PRODUCTO} {humana}', 'body': cuerpo,
        'draft': False, 'prerelease': False, 'make_latest': 'true'}).encode(), 'application/json')
    if estado != 201:
        sys.exit(f'GitHub no creó la release (HTTP {estado}): {release.get("message")} {release.get("errors")}')
    print('release:', release['html_url'])

    subida = release['upload_url'].split('{')[0]
    for nombre, datos, tipo in ((nombre_instalador, contenido, 'application/vnd.microsoft.portable-executable'),
                                ('update.xml', update_xml(numerica, humana).encode('utf-8'), 'application/xml')):
        estado, recurso = peticion('POST', f'{subida}?name={nombre}', credencial, datos, tipo)
        if estado != 201:
            sys.exit(f'No se subió {nombre} (HTTP {estado}): {recurso.get("message")}')
        print('subido:', recurso['browser_download_url'])

    # Lo que verá el programa: update.xml de la última release, y el instalador al que apunta.
    xml = descargar(f'https://github.com/{REPO}/releases/latest/download/update.xml').decode('utf-8')
    if f'<version>{numerica}</version>' not in xml or descarga not in xml:
        sys.exit('update.xml de la última release no es el de esta versión')
    if hashlib.sha256(descargar(descarga)).hexdigest().upper() != sha256:
        sys.exit('El instalador descargado no coincide con el local')
    print(f'comprobado: update.xml anuncia {numerica} y el instalador descargado coincide (SHA-256 {sha256})')


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('instalador', nargs='?', type=Path)
    args.add_argument('--notas', type=Path, help='texto de la release (Markdown); por defecto, el de instalación')
    args.add_argument('--solo-xml', type=Path, help='escribe update.xml en este archivo y no publica nada')
    a = args.parse_args()
    if a.solo_xml:
        a.solo_xml.write_text(update_xml(*version()), encoding='utf-8', newline='\n')
        print('escrito', a.solo_xml)
    elif a.instalador:
        publicar(a.instalador, a.notas)
    else:
        args.error('falta el instalador')


if __name__ == '__main__':
    main()
