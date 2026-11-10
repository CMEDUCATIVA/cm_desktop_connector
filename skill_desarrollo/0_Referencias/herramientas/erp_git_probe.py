import json
import os
import subprocess

def run(*args):
    try:
        result = subprocess.run(args, capture_output=True, text=True, timeout=15)
        return {'exit': result.returncode, 'out': result.stdout.strip()[:160],
                'error_type': 'authentication' if 'Permission denied' in result.stderr else
                              ('network' if 'Could not resolve' in result.stderr else None)}
    except subprocess.TimeoutExpired:
        return {'exit': 'timeout'}

print(json.dumps({
    'app_owner': run('id', '-un', 'openproject'),
    'repo_read_as_owner': run('sudo', '-n', '-u', 'openproject', 'git', '-C', '/opt/openproject',
                              'ls-remote', 'origin', 'refs/heads/main'),
    'ruby_executable': os.readlink('/proc/788/exe'),
    'ruby': run('sudo', '-n', '-u', 'openproject', os.readlink('/proc/788/exe'), '--version'),
    'node': run('sudo', '-n', '-u', 'openproject', 'node', '--version'),
}, ensure_ascii=False))
