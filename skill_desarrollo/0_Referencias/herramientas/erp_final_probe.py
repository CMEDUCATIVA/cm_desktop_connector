from pathlib import Path
import json
import re
import subprocess
import urllib.request
import urllib.error
from urllib.parse import urlsplit

def run(*args):
    result = subprocess.run(args, capture_output=True, text=True, timeout=10)
    return result.returncode, result.stdout.strip()

repo = Path('/opt/openproject')
_, changed = run('git', '-C', str(repo), 'diff', '--name-only')
_, staged = run('git', '-C', str(repo), 'diff', '--cached', '--name-only')
unit = Path('/etc/systemd/system/openproject-dev.service').read_text()
unit_info = {'mentions_6000': '6000' in unit, 'mentions_repo': str(repo) in unit,
             'mentions_development': bool(re.search(r'RAILS_ENV[= ]development|RAILS_ENV=dev', unit))}
_, sockets = run('ss', '-ltnp')
listener = [line.strip() for line in sockets.splitlines() if ':6000 ' in line]

endpoints = {}
for label, url, host in (
    ('dev_direct', 'http://127.0.0.1:6000/', None),
    ('apache_erp', 'http://127.0.0.1/', 'erp.cmeducativa.es'),
):
    headers = {'Host': host} if host else {}
    request = urllib.request.Request(url, headers=headers, method='HEAD')
    try:
        with urllib.request.urlopen(request, timeout=8) as response:
            status, location = response.status, response.headers.get('Location', '')
    except urllib.error.HTTPError as error:
        status, location = error.code, error.headers.get('Location', '')
    except Exception as error:
        status, location = type(error).__name__, ''
    parsed = urlsplit(location)
    endpoints[label] = {'status': status, 'redirect_host': parsed.hostname,
                        'redirect_path': parsed.path[:100]}

print(json.dumps({'repo_tracked_changes': changed.splitlines(),
                  'repo_staged_changes': staged.splitlines(),
                  'unit': unit_info, 'port_6000': listener[:2], 'http': endpoints}, ensure_ascii=False))
