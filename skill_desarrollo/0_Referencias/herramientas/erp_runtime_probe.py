import json
import os
import re
import subprocess
import urllib.request
import urllib.error
from urllib.parse import urlsplit

def run(*args):
    result = subprocess.run(args, capture_output=True, text=True, timeout=10)
    return result.returncode, result.stdout.strip()

units = {}
for name in ('openproject-dev.service', 'openproject-dev-worker.service',
             'openproject.service', 'openproject-web.service'):
    _, result = run('systemctl', 'show', name,
                    '--property=MainPID,ActiveState,SubState,NRestarts,ExecMainStatus')
    units[name] = dict(row.split('=', 1) for row in result.splitlines() if '=' in row)

processes = []
_, result = run('ps', '-eo', 'pid=,ppid=,comm=')
for row in result.splitlines():
    cells = row.split(None, 2)
    if len(cells) != 3 or cells[2] not in ('ruby', 'bash', 'puma'):
        continue
    pid, ppid, name = cells
    if name != 'ruby' and pid not in {entry.get('MainPID') for entry in units.values()}:
        continue
    data = {}
    try:
        fields = os.read(os.open(f'/proc/{pid}/environ', os.O_RDONLY), 100000).split(b'\x00')
        for field in fields:
            if b'=' not in field:
                continue
            key, value = field.split(b'=', 1)
            key = key.decode(errors='replace')
            if key in ('RAILS_ENV', 'RACK_ENV', 'PORT'):
                data[key] = value.decode(errors='replace')
            if key == 'DATABASE_URL':
                parsed = urlsplit(value.decode(errors='replace'))
                data['DATABASE_URL'] = {'database': parsed.path.strip('/'), 'host': parsed.hostname}
    except OSError:
        pass
    processes.append({'pid': int(pid), 'ppid': int(ppid), 'name': name, 'env': data})

http = {}
for port in (3000, 6000):
    request = urllib.request.Request(f'http://127.0.0.1:{port}/',
                                     headers={'Host': 'erp.cmeducativa.es'}, method='HEAD')
    try:
        with urllib.request.urlopen(request, timeout=5) as response:
            status, headers = response.status, response.headers
    except urllib.error.HTTPError as error:
        status, headers = error.code, error.headers
    except Exception as error:
        status, headers = type(error).__name__, {}
    location = urlsplit(headers.get('Location', ''))
    http[port] = {'status': status, 'served_by': headers.get('X-Served-By'),
                  'redirect_host': location.hostname, 'redirect_path': location.path}

_, journal = run('journalctl', '-u', 'openproject-dev.service', '-n', '35',
                  '--no-pager', '-o', 'cat')
signals = {word: len(re.findall(word, journal, re.I))
           for word in ('error', 'failed', 'exit', 'bind', 'listening', 'started', 'restart')}
print(json.dumps({'units': units, 'processes': processes, 'http': http,
                  'dev_journal_signals': signals}, ensure_ascii=False))
