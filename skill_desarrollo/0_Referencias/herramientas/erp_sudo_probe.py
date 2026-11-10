import json
import os
import subprocess

def run(*args, timeout=12):
    try:
        result = subprocess.run(args, capture_output=True, text=True, timeout=timeout)
        return result.returncode, result.stdout, result.stderr[:160]
    except Exception as error:
        return -1, '', type(error).__name__

services = {}
for name in ('openproject-dev.service', 'openproject-dev-worker.service',
             'openproject-web.service', 'openproject-worker.service', 'apache2.service'):
    code, out, _ = run('systemctl', 'show', name, '--property=ActiveState,User,WorkingDirectory,FragmentPath')
    services[name] = dict(row.split('=', 1) for row in out.splitlines() if '=' in row) if code == 0 else {}

_, apache, _ = run('apache2ctl', '-S')
vhosts = [line.strip() for line in apache.splitlines()
          if 'erp.cmeducativa.es' in line or 'cmproyectos.cmeducativa.es' in line]
_, clusters, _ = run('pg_lsclusters', '--no-header')
dbs = []
for line in clusters.splitlines():
    parts = line.split()
    if len(parts) >= 4:
        version, cluster, port, state = parts[:4]
        sql = ('select current_database(), '
               "(select count(*) from pg_database where datname like 'openproject%')")
        code, out, _ = run('sudo', '-n', '-u', 'postgres', 'psql', '-p', port,
                           '-Atc', sql, timeout=8)
        dbs.append({'version': version, 'cluster': cluster, 'port': port,
                    'state': state, 'read_only_probe': code == 0, 'result': out.strip()[:80]})

print(json.dumps({'euid': os.geteuid(), 'sudo_root': os.geteuid() == 0,
                  'services': services, 'vhosts': vhosts, 'postgres': dbs}, ensure_ascii=False))
