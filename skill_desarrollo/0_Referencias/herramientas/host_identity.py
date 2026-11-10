from pathlib import Path
import hashlib
import json
import socket
import subprocess
value = Path('/etc/machine-id').read_text().strip()
boot = Path('/proc/sys/kernel/random/boot_id').read_text().strip()
result = subprocess.run(['ip', '-4', '-o', 'addr', 'show'], capture_output=True, text=True, timeout=5)
ips = [row.split()[3] for row in result.stdout.splitlines() if len(row.split()) >= 4]
print(json.dumps({'hostname': socket.gethostname(),
                  'machine_fingerprint': hashlib.sha256(value.encode()).hexdigest()[:16],
                  'boot_fingerprint': hashlib.sha256(boot.encode()).hexdigest()[:16],
                  'ipv4': ips}))
