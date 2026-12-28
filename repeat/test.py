# SPDX-License-Identifier: MIT
"""Replay the three-stage controller in a disposable host directory without DRM."""
from pathlib import Path
import tempfile, hashlib, subprocess, os, shutil
here=Path(__file__).resolve().parent
runner=(here/'validate').read_text()
fixture=(here.parent/'X540-Lab/tests/fixture').read_text()
stages=['info','buffers','frames']
def prepare(p,script=fixture):
 (p/'x540').mkdir()
 shutil.copy(here/'check.awk',p)
 f=p/'probe'
 f.write_text(script); f.chmod(0o700)
 (p/'x540/.x540-id').write_text('fixture')
 (p/'x540/SHA256SUMS').write_text(hashlib.sha256(f.read_bytes()).hexdigest()+'  ../probe\n')
 (p/'enforcing').write_text('1')
 (p/'validate').write_text(runner.replace('/sys/fs/selinux/enforce','enforcing').replace('/usr/bin/env -i','/usr/bin/env').replace('= aarch64 ]','= '+os.uname().machine+' ]').replace('/dev/dri/renderD128','/dev/null').replace('/dev/dri/renderD[0-9][0-9][0-9]','/dev/null').replace('limit=45','limit=0.25'))
def run(p,mode,rc,expected,bad='',kind=''):
 r=subprocess.run(['/bin/sh','validate',mode],cwd=p,env=dict(HOME=str(p),X540_MODEL='SM-X520',bad=bad,kind=kind),capture_output=True,timeout=8)
 assert r.returncode==rc,(r.returncode,r.stdout,r.stderr)
 assert ((p/'calls').read_text().split() if (p/'calls').exists() else [])==expected
for bad,kind,rc in [(s,'exit',42) for s in stages]+[('frames','hang',124)]+[(s,'falsepass',65) for s in stages]:
 with tempfile.TemporaryDirectory() as d:
  p=Path(d);prepare(p)
  calls=stages[:stages.index(bad)+1]
  for i,s in enumerate(calls[:-1]):run(p,s,0,calls[:i+1])
  run(p,bad,rc,calls,bad,kind)
  assert (p/('logs/'+bad+'.exit')).read_text().strip()==str(rc)
  run(p,'frames',rc,calls)
  print('PASS stopped without retry',bad,kind,rc)
with tempfile.TemporaryDirectory() as d:
 p=Path(d);prepare(p);run(p,'frames',2,[])
 for i,s in enumerate(stages):run(p,s,0,stages[:i+1])
 run(p,'frames',0,stages)
 print('PASS individual stages, ordering and repeat suppression')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);prepare(p);run(p,'info',0,['info']);(p/'logs/buffers.start').touch()
 run(p,'frames',2,['info'])
 print('PASS interrupted stage blocked')
with tempfile.TemporaryDirectory() as d:
 p=Path(d);prepare(p);(p/'enforcing').write_text('0')
 run(p,'info',2,[])
 print('PASS permissive SELinux refused before opening device')
for old,new in [('ARIEL clear gfx blitter','missing'),('ARIEL CB0 linear=1','missing'),('0 1 2 3','0 1 3 2'),('0 1 2 3','0 1 1 3'),('6 7;','6;'),('PASS clear','missing'),('staging=0','staging=1'),('stride=256','stride=512'),('result=0\'','result=-5\''),('GL fence result=0x911c','GL fence result=0x911b'),('PASS draw','missing'),('GL_RENDERER=Samsung','GL_RENDERER=llvmpipe'),('PASS reuse frames=8','missing')]:
 with tempfile.TemporaryDirectory() as d:
  p=Path(d);assert old in fixture
  prepare(p,fixture.replace(old,new))
  for i,s in enumerate(stages[:2]):run(p,s,0,stages[:i+1])
  run(p,'frames',65,stages)
  run(p,'frames',65,stages)
  print('PASS rejected altered evidence',old)
