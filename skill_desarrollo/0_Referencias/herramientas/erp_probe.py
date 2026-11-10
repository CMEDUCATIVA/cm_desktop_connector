from pathlib import Path
import grp
import json
import os
import pwd
import socket
import subprocess

def run(*args):
    try:
        result = subprocess.run(args, capture_output=True, text=True, timeout=8)
        return result.returncode, result.stdout.strip()
    except Exception:
        return -1, ''

roots = [Path('/opt'), Path('/srv'), Path('/var/www'), Path('/home/vinfrancis')]
repos = []
for root in roots:
    if not root.is_dir():
        continue
    candidates = [root]
    try:
        entries = list(root.iterdir())
    except PermissionError:
        entries = []
    for first in entries:
        if first.is_dir() and not first.is_symlink():
            candidates.append(first)
            if root != Path('/home/vinfrancis'):
                try:
                    candidates.extend(x for x in first.iterdir() if x.is_dir() and not x.is_symlink())
                except PermissionError:
                    pass
    for path in candidates:
        if (path / '.git').exists():
            _, branch = run('git', '-C', str(path), 'branch', '--show-current')
            _, sha = run('git', '-C', str(path), 'rev-parse', '--short', 'HEAD')
            _, status = run('git', '-C', str(path), 'status', '--porcelain', '--untracked-files=no')
            _, remote = run('git', '-C', str(path), 'remote', 'get-url', 'origin')
            if '@' in remote and '://' in remote:
                remote = remote.split('://', 1)[0] + '://[hidden]@' + remote.rsplit('@', 1)[-1]
            repos.append({'path': str(path), 'branch': branch, 'sha': sha,
                          'tracked_changes': len(status.splitlines()), 'origin': remote,
                          'owner': pwd.getpwuid(path.stat().st_uid).pw_name,
                          'writable_by_login': os.access(path, os.W_OK)})

_, services = run('systemctl', 'list-units', '--type=service', '--state=running',
                  '--no-pager', '--plain', '--no-legend')
names = [line.split()[0] for line in services.splitlines() if any(
    word in line.lower() for word in ('nginx', 'apache', 'openproject', 'postgres',
                                      'redis', 'docker', 'puma', 'sidekiq', 'erp'))]
ports = []
for name in ('/proc/net/tcp', '/proc/net/tcp6'):
    try:
        for line in Path(name).read_text().splitlines()[1:]:
            cells = line.split()
            if cells[3] == '0A':
                ports.append(int(cells[1].split(':')[1], 16))
    except OSError:
        pass
print(json.dumps({'user': pwd.getpwuid(os.getuid()).pw_name,
                  'groups': [grp.getgrgid(g).gr_name for g in os.getgroups()],
                  'hostname': socket.gethostname(), 'cwd': os.getcwd(),
                  'repos': repos, 'relevant_services': sorted(names),
                  'listening_ports': sorted(set(ports))[:80],
                  'root_entries': {str(root): sorted(x.name for x in root.iterdir())[:25]
                                   if root.is_dir() and os.access(root, os.R_OK) else [] for root in roots}}, ensure_ascii=False))
