from pathlib import Path
import json
import re
import subprocess
from urllib.parse import urlsplit

def safe_setting(key, value):
    key = key.strip()
    value = value.strip().strip('"\'')
    if key in ('RAILS_ENV', 'RACK_ENV', 'PORT', 'BIND', 'RAILS_RELATIVE_URL_ROOT'):
        return value
    if key == 'DATABASE_URL':
        try:
            url = urlsplit(value)
            return {'database': url.path.strip('/'), 'host': url.hostname, 'port': url.port}
        except ValueError:
            return '[configured]'
    return '[present]'

units = {}
for name in ('openproject-dev.service', 'openproject-dev-worker.service',
             'openproject-web.service', 'openproject-worker.service'):
    path = Path('/etc/systemd/system') / name
    rows = path.read_text().splitlines() if path.exists() else []
    item = {'unit': str(path), 'settings': {}}
    for row in rows:
        if row.startswith(('User=', 'Group=', 'WorkingDirectory=')):
            key, value = row.split('=', 1)
            item[key] = value
        elif row.startswith('ExecStart='):
            item['ExecStartProgram'] = row.split('=', 1)[1].split()[0]
        elif row.startswith('EnvironmentFile='):
            path_text = row.split('=', 1)[1].lstrip('-')
            item['EnvironmentFile'] = path_text
            env = Path(path_text)
            if env.exists():
                for setting in env.read_text().splitlines():
                    if '=' in setting and not setting.lstrip().startswith('#'):
                        key, value = setting.split('=', 1)
                        if key in ('RAILS_ENV', 'RACK_ENV', 'PORT', 'BIND', 'DATABASE_URL'):
                            item['settings'][key] = safe_setting(key, value)
        elif row.startswith('Environment='):
            setting = row.split('=', 1)[1]
            if '=' in setting:
                key, value = setting.split('=', 1)
                if key in ('RAILS_ENV', 'RACK_ENV', 'PORT', 'BIND', 'DATABASE_URL'):
                    item['settings'][key] = safe_setting(key, value)
    units[name] = item

apache = Path('/etc/apache2/sites-enabled/openproject.conf')
routes = []
if apache.exists():
    for row in apache.read_text().splitlines():
        stripped = row.strip()
        if stripped.startswith(('ServerName ', 'ServerAlias ', 'ProxyPass ', 'ProxyPassReverse ',
                                'RewriteRule ', '<VirtualHost ')):
            routes.append(stripped[:180])

result = subprocess.run(['ss', '-ltnp'], capture_output=True, text=True, timeout=8)
listeners = [line.strip()[:200] for line in result.stdout.splitlines() if
             any(f':{port} ' in line for port in (80, 3000, 1234, 8931, 9621))]
print(json.dumps({'units': units, 'apache_routes': routes, 'listeners': listeners}, ensure_ascii=False))
