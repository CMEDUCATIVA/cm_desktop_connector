from pathlib import Path
import json
import subprocess

tokens = ('codex-erp-0499e58d27a6', '6045b8fc-270f-4fce-befa-e6f0554dace2')
paths = [Path('/opt/openproject/log/development.log'),
         Path('/opt/openproject/log/production.log')]
evidence = {}
for path in paths:
    if path.is_file():
        with path.open('rb') as stream:
            stream.seek(max(0, path.stat().st_size - 8_000_000))
            data = stream.read().decode('utf-8', errors='replace')
        evidence[str(path)] = {token: token in data for token in tokens}
for unit in ('openproject-dev.service', 'openproject.service'):
    result = subprocess.run(['journalctl', '-u', unit, '--since', '5 minutes ago',
                             '--no-pager', '-o', 'cat'], capture_output=True, text=True,
                            timeout=12)
    evidence[unit] = {token: token in result.stdout for token in tokens}
print(json.dumps({'matches': evidence}, ensure_ascii=False))
