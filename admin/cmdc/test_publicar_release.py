#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 CM Educativa
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Pruebas de publicar_release.py sin red: la versión, update.xml y que coincidan con lo que consulta el programa.
# Uso: python -m unittest admin/cmdc/test_publicar_release.py   (desde la raíz del repositorio)
import re
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import publicar_release as pr  # noqa: E402


class PublicarRelease(unittest.TestCase):
    def test_la_version_sale_de_cmake(self):
        numerica, humana = pr.version()
        cm = pr.leer_cmake('NEXTCLOUD.cmake', 'CMDC_VERSION_CM')
        self.assertRegex(numerica, r'^\d+\.\d+\.\d+\.\d+$')
        self.assertTrue(numerica.endswith(f'.{cm}'))
        self.assertEqual(humana, numerica.rsplit('.', 1)[0] + f'-cm.{cm}')

    def test_update_xml_es_lo_que_lee_el_actualizador(self):
        numerica, humana = pr.version()
        raiz = ET.fromstring(pr.update_xml(numerica, humana))
        self.assertEqual(raiz.tag, 'owncloudclient')
        self.assertEqual(raiz.findtext('version'), numerica)
        self.assertEqual(raiz.findtext('versionstring'), f'CM Desktop Connector {humana}')
        etiqueta, instalador, web, descarga = pr.nombres(humana)
        self.assertEqual(raiz.findtext('web'), web)
        self.assertEqual(raiz.findtext('downloadurl'), descarga)
        # El programa guarda la descarga con el último tramo de la URL y solo ejecuta en silencio un .exe.
        self.assertEqual(descarga.rsplit('/', 1)[1], instalador)
        self.assertTrue(instalador.endswith('.exe'))
        self.assertIn(f'/download/{etiqueta}/', descarga)

    def test_caracteres_especiales_se_escapan(self):
        raiz = ET.fromstring(pr.update_xml('1.2.3.4', '1.2.3-cm.4 <&>'))
        self.assertEqual(raiz.findtext('versionstring'), 'CM Desktop Connector 1.2.3-cm.4 <&>')

    def test_el_programa_consulta_el_update_xml_de_la_ultima_release(self):
        texto = (pr.RAIZ / 'NEXTCLOUD.cmake').read_text(encoding='utf-8')
        url = re.search(r'set\(\s*APPLICATION_UPDATE_URL\s+"([^"]+)"', texto).group(1)
        self.assertEqual(url, f'https://github.com/{pr.REPO}/releases/latest/download/update.xml')
        self.assertIn('set( MIRALL_VERSION_BUILD ${CMDC_VERSION_CM} )', texto)

    def test_variable_ausente_termina_con_error(self):
        with self.assertRaises(SystemExit):
            pr.leer_cmake('NEXTCLOUD.cmake', 'NO_EXISTE')

    def test_solo_xml_escribe_el_archivo(self):
        with tempfile.TemporaryDirectory() as carpeta:
            destino = Path(carpeta) / 'update.xml'
            sys.argv = ['publicar_release.py', '--solo-xml', str(destino)]
            pr.main()
            self.assertEqual(destino.read_text(encoding='utf-8'), pr.update_xml(*pr.version()))


if __name__ == '__main__':
    unittest.main()
