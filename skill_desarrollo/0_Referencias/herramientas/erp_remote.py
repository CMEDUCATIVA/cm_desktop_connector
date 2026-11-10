from pathlib import Path
import base64
import os
import subprocess
import sys
import tempfile

access = Path('D:/Cmcoordinator/skill_desarrollo/0_Referencias/acceso.md').read_text(encoding='utf-8-sig')
section = access.split('## ERP local SSH', 1)[1].split('\n## ', 1)[0]
fields = dict((key.strip().lower(), value.strip()) for key, value in
              (line[2:].split(':', 1) for line in section.splitlines()
               if line.startswith('- ') and ':' in line))
password = next(value for key, value in fields.items() if key.startswith('contrase'))
code = Path(sys.argv[1]).read_text(encoding='utf-8-sig')
encoded = base64.b64encode(code.encode()).decode()
remote = ('python3 -c "import sys,base64;exec(base64.b64decode('
          'next(line.split(b\':\',1)[1] for line in sys.stdin.buffer '
          'if line.startswith(b\'ERP_CODE:\'))))"')
sudo = '--sudo' in sys.argv
if sudo:
    remote = 'sudo -S -p "" -- ' + remote
with tempfile.TemporaryDirectory(prefix='erp-ssh-') as directory:
    helper = Path(directory)
    (helper / 'askpass.py').write_text(
        "import os,sys;sys.stdout.write(os.environ['ERP_SSH_PASSWORD']+'\\n')", encoding='utf-8')
    (helper / 'askpass.cmd').write_text(
        '@"' + sys.executable + '" "%~dp0askpass.py"\r\n', encoding='utf-8')
    environment = os.environ.copy()
    environment.update(ERP_SSH_PASSWORD=password, SSH_ASKPASS=str(helper / 'askpass.cmd'),
                       SSH_ASKPASS_REQUIRE='force', DISPLAY='ERP')
    command = ['ssh', '-T', '-o', 'ConnectTimeout=8', '-o', 'StrictHostKeyChecking=yes',
               '-o', 'PreferredAuthentications=password', '-o', 'PubkeyAuthentication=no',
               '-o', 'NumberOfPasswordPrompts=1', '-p', fields['puerto'],
               fields['usuario'] + '@' + fields['host'], remote]
    result = subprocess.run(command, input=(password + '\n' if sudo else '') + 'ERP_CODE:' + encoded + '\n',
                            capture_output=True, text=True, encoding='utf-8', errors='replace',
                            timeout=int(os.environ.get('ERP_SSH_TIMEOUT', '45')),
                            env=environment, creationflags=subprocess.CREATE_NO_WINDOW)
    for output, target in ((result.stdout, sys.stdout), (result.stderr, sys.stderr)):
        target.buffer.write(output.replace(password, '[hidden]').encode('utf-8'))
    sys.exit(result.returncode)
