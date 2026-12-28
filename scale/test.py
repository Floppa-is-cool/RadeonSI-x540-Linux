# SPDX-License-Identifier: MIT
"""Replay the three-stage controller in a disposable host directory without DRM."""
from pathlib import Path
import tempfile, hashlib, subprocess, os, shutil
here=Path(__file__).resolve().parent
runner=(here/'validate').read_text()
fixture=(here.parent/'X540-Lab/tests/fixture').read_text()
stages=['info','buffers','texture']
def prepare(p,script=fixture):
 (p/'x540').mkdir()
 shutil.copy(here/'check.awk',p)
 f=p/'probe'
 f.write_text(script); f.chmod(0o700)
 (p/'x540/.x540-id').write_text('fixture')
 (p/'x540/SHA256SUMS').write_text(hashlib.sha256(f.read_bytes()).hexdigest()+'  ../probe\n')
 (p/'enforcing').write_text('1')
 (p/'validate').write_text(runner.replace('sync -f logs',':').replace('/sys/fs/selinux/enforce','enforcing').replace('/usr/bin/env -i','/usr/bin/env').replace('= aarch64 ]','= '+os.uname().machine+' ]').replace('/dev/dri/renderD128','/dev/null').replace('/dev/dri/renderD[0-9][0-9][0-9]','/dev/null').replace('limit=45','limit=0.25'))
def run(p,mode,rc,expected,bad='',kind=''):
 r=subprocess.run(['/bin/sh','validate',mode],cwd=p,env=dict(HOME=str(p),X540_MODEL='SM-X520',bad=bad,kind=kind),capture_output=True,timeout=8)
 assert r.returncode==rc,(r.returncode,r.stdout,r.stderr)
 assert ((p/'calls').read_text().split() if (p/'calls').exists() else [])==expected
for bad,kind,rc in [(s,'exit',42) for s in stages]+[('texture','hang',124)]+[(s,'falsepass',65) for s in stages]:
 with tempfile.TemporaryDirectory() as d:
  p=Path(d);prepare(p)
  calls=stages[:stages.index(bad)+1]
  for i,s in enumerate(calls[:-1]):run(p,s,0,calls[:i+1])
  run(p,bad,rc,calls,bad,kind)
  assert (p/('logs/'+bad+'.exit')).read_text().strip()==str(rc)
  run(p,'texture',rc,calls)
  print('PASS stopped without retry',bad,kind,rc)
with tempfile.TemporaryDirectory() as d:
 p=Path(d);prepare(p);run(p,'texture',2,[])
 for i,s in enumerate(stages):run(p,s,0,stages[:i+1])
 run(p,'texture',0,stages)
 print('PASS individual stages, ordering and repeat suppression')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);prepare(p);run(p,'info',0,['info']);(p/'logs/buffers.start').touch()
 run(p,'texture',2,['info'])
 print('PASS interrupted stage blocked')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);prepare(p);(p/'enforcing').write_text('0')
 run(p,'info',2,[])
 print('PASS permissive SELinux refused before opening device')
for old,new in [('ARIEL image','missing'),('format=42','format=56'),('last=0','last=1'),
 ('ARIEL CB0 linear=1','missing'),('mismatch=0','mismatch=1'),('opaque=4096','opaque=4095'),
 ('PASS image','missing'),('PASS tile','missing'),('256x256','64x64'),
 ('i=$((i+1))','i=$((i+2))'),('i%4*64','0'),('lt 16','lt 15'),('lt 16','lt 17'),('staging=0','staging=1'),('stride=256','stride=512'),
 ('bos=6 result=0','bos=6 result=-5'),('FENCE sample result=0x911c','FENCE sample result=0x911b'),
 ('BEGIN tile','missing'),('GL_RENDERER=Samsung','GL_RENDERER=llvmpipe'),
 ('PASS texture complete','missing'),('BEGIN glReadPixels','BEGIN glReadPixels\nBEGIN glReadPixels'),
 ('FENCE upload result=0x911a','FENCE upload result=0x911a\nFAIL injected')]:
 with tempfile.TemporaryDirectory() as d:
  p=Path(d);assert old in fixture
  prepare(p,fixture.replace(old,new))
  for i,s in enumerate(stages[:2]):run(p,s,0,stages[:i+1])
  run(p,'texture',65,stages)
  run(p,'texture',65,stages)
  print('PASS rejected altered evidence',old)
