"""Simulate ADB and Android setup only, on an unprivileged host. Never mount or chroot."""
import tempfile,subprocess,shutil,os,sys
from pathlib import Path
src=Path(__file__).parent/'testkit'
rootfs=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as d:
 d=Path(d)
 shutil.copytree(src,d/'kit')
 (d/'kit'/rootfs.name).symlink_to(rootfs)
 stub=d/'adb'
 stub.write_text("""#!/usr/bin/env python3
from pathlib import Path
import sys,os,re,subprocess,shutil
root=Path(__file__).parent
a=sys.argv[1:]
def local(p):
 assert re.fullmatch('/data/local/tmp/x540-[0-9a-f]{20}-(base|payload).gz',p)
 return root/Path(p).name
if a==['shell','getprop','ro.product.model']:print('SM-X520')
elif a[0]=='push':shutil.copyfile(a[1],local(a[2]))
elif a[:3]==['shell','rm','-f']:
 for file in a[3:]:local(file).unlink()
elif a[:2]==['shell','-T']:
 raw=sys.stdin.read()
 assert 'su -c' in a[2]
 subprocess.run(['sh','-n'],input=raw,text=True,check=True)
 # Stop before mounting. Only replay setup, log reading and the busy state.
 s=raw.replace('/data/local/tmp/',str(root)+'/')
 s=s.replace('export PATH=/system/bin:/system/xbin:/vendor/bin','export PATH=/usr/bin:/bin')
 s=s.replace('$(stat -c %u:%a "$dir")','0:700').replace('$(id -u)','0').replace('$(getprop ro.product.model)','SM-X520')
 s=s.replace('set -eu','set -eu\\ngetprop(){ echo mock; }\\ngetenforce(){ echo Enforcing; }')
 s=s.replace('if [ "$action" != inside ]; then','if [ "$action" = test ]; then exit 42; fi\\nif [ "$action" != inside ]; then')
 assert 'action=cleanup' not in s and 'action=inside' not in s.split('set -eu')[0]
 assert any(('action='+k+'\\n') in s.split('set -eu')[0] for k in ['setup','test','logs'])
 s=s.split('if [ "$action" != inside ]; then')[0]
 sys.exit(subprocess.run(['sh','-s'],input=s,text=True).returncode)
else:raise ValueError(a)
""")
 stub.chmod(0o700)
 for command,rc in [('info',42),('logs',0)]:
  r=subprocess.run([sys.executable,str(d/'kit/tablet.py'),command],env=dict(os.environ,PATH=str(d)+':'+os.environ['PATH']),text=True,capture_output=True)
  assert r.returncode==rc,(r.returncode,r.stdout,r.stderr)
  print('PASS simulated',command,'exit',rc)
 session=(d/'kit/.tablet-session').read_text()
 r=d/('x540-'+session)/'root'
 assert (r/'usr/bin/unshare').is_file()
 subprocess.run(['sha256sum','--quiet','-c','SHA256SUMS'],cwd=r/'opt/x540-test/x540',check=True)
 assert 'android.txt' in (d/'kit/x540-logs.txt').read_text()
 print('PASS verified Ubuntu and diagnostic extraction, payload hashes, log retrieval. No mounts or GPU access.')
