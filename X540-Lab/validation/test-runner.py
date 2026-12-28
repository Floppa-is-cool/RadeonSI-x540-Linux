"""Host unit tests of the validation script, no DRM calls or rendering."""
from pathlib import Path
import tempfile, hashlib, subprocess, os
runner=Path(__file__).with_name('testkit').joinpath('validate').read_text()
stages=['info','buffers','offscreen','threads','bridge','x11']
fixture="""#!/bin/sh
echo "$1" >>calls
if [ "$1" = "$bad" ]; then
 case "$kind" in hang) sleep 5;; falsepass) echo llvmpipe; exit 0;; *) exit 42;; esac
fi
echo "PASS captured worker RGBA"
echo "PASS XGetImage 3317760 pixels"
echo "PASS X4FB 3317760 pixels"
if [ "$1" = bridge ]; then printf "FRAME %02560d\\n" 0 | tr 0 R; fi
echo 'INFO queries complete'
echo 'ELIGIBILITY failures=0'
echo 'PASS GFX COPY_DATA fence and guarded readback'
echo 'PASS worker UBO and two-axis readback'
echo 'OK amdgpu_device_deinitialize(dev)'
echo 'OK amdgpu_cs_ctx_free(ctx)'
echo 'GL_RENDERER=Samsung Xclipse 540 (experimental) (radeonsi, rembrandt, ACO, DRM 3.49, simulated)'
echo 'GLSL 330 compiled and linked'
echo 'upload fence result=0x911c'
echo 'ARIEL clear gfx blitter 64x64 linear'
echo 'ARIEL CB0 linear=1 dcc=0 info=mock'
echo 'ARIEL submit ip=0 bos=3 result=0'
echo 'clear fence result=0x911a'
echo 'PASS upload 4096 pixels'
echo 'PASS clear 4096 pixels'
echo 'PASS draw 4096 pixels'
for i in 1 2 3; do echo 'ARIEL map linear=1 staging=0 stride=256 format=mock box=64x64'; done
echo 'GL fence result=0x911c'
echo '4096 pixels correct'
echo "DRI3 provider matched $X540_NODE (mock)"
echo 'GLX swap and XGetImage verified'
"""
def prepare(p):
 (p/'x540').mkdir()
 f=p/'probe'
 f.write_text(fixture); f.chmod(0o700)
 (p/'x540/.x540-id').write_text('fixture')
 (p/'x540/SHA256SUMS').write_text(hashlib.sha256(f.read_bytes()).hexdigest()+'  ../probe\n')
 (p/'enforcing').write_text('1')
 (p/'validate').write_text(runner.replace('/sys/fs/selinux/enforce','enforcing').replace('/usr/bin/env -i','/usr/bin/env').replace('= aarch64 ]','= '+os.uname().machine+' ]').replace('/dev/dri/renderD128','/dev/null').replace('/dev/dri/renderD[0-9][0-9][0-9]','/dev/null').replace('limit=45','limit=0.25'))
def run(p,mode,rc,expected,bad='',kind='',display=':0'):
 r=subprocess.run(['/bin/sh','validate',mode],cwd=p,env=dict(HOME=str(p),X540_MODEL='SM-X520',DISPLAY=display,bad=bad,kind=kind),capture_output=True,timeout=8)
 assert r.returncode==rc,(r.returncode,r.stdout,r.stderr)
 assert ((p/'calls').read_text().split() if (p/'calls').exists() else [])==expected
for bad,kind,rc in [(s,'exit',42) for s in stages]+[('offscreen','hang',124),('offscreen','falsepass',65),('info','falsepass',65),('buffers','falsepass',65),('threads','falsepass',65),('bridge','falsepass',65)]:
 with tempfile.TemporaryDirectory() as d:
  p=Path(d); prepare(p)
  calls=stages[:stages.index(bad)+1]
  for i,s in enumerate(calls[:-1]):run(p,s,0,calls[:i+1])
  run(p,bad,rc,calls,bad,kind)
  assert (p/('logs/'+bad+'.exit')).read_text().strip()==str(rc)
  run(p,'x11',rc,calls)
  print('PASS stopped without retry',bad,kind,rc)
with tempfile.TemporaryDirectory() as d:
 p=Path(d); prepare(p); run(p,'offscreen',2,[])
 for i,s in enumerate(stages):run(p,s,0,stages[:i+1])
 run(p,'x11',0,stages)
 assert (p/'logs/display').read_text()==':0\n'
 print('PASS individual stages, ordering and repeat suppression')
with tempfile.TemporaryDirectory() as d:
 p=Path(d); prepare(p)
 for i,s in enumerate(stages[:5]):run(p,s,0,stages[:i+1])
 run(p,'x11',78,stages[:5],display='')
 run(p,'x11',0,stages)
 print('PASS missing DISPLAY stops before X11 and preserves completed prerequisites')
with tempfile.TemporaryDirectory() as d:
 p=Path(d); prepare(p); run(p,'info',0,['info']); (p/'logs/buffers.start').touch()
 run(p,'offscreen',2,['info'])
 print('PASS interrupted stage blocked')

with tempfile.TemporaryDirectory() as d:
 p=Path(d); prepare(p); (p/'enforcing').write_text('0')
 run(p,'info',2,[])
 print('PASS permissive SELinux refused before opening device')
for line in ('ARIEL clear gfx blitter','ARIEL CB0 linear=1','ARIEL submit ip=0','PASS clear 4096 pixels','ARIEL map linear=1 staging=0','upload fence result=0x911c'):
 with tempfile.TemporaryDirectory() as d:
  p=Path(d);prepare(p)
  f=p/'probe'
  f.write_text(f.read_text().replace(line,'missing'))
  (p/'x540/SHA256SUMS').write_text(hashlib.sha256(f.read_bytes()).hexdigest()+'  ../probe\n')
  for i,s in enumerate(stages[:2]):run(p,s,0,stages[:i+1])
  run(p,'offscreen',65,stages[:3])
  run(p,'threads',65,stages[:3])
  print('PASS rejected missing evidence',line)
with tempfile.TemporaryDirectory() as d:
 p=Path(d);prepare(p)
 f=p/'probe'
 f.write_text(f.read_text()+"echo 'ARIEL submit ip=0 bos=3 result=-5'\n")
 (p/'x540/SHA256SUMS').write_text(hashlib.sha256(f.read_bytes()).hexdigest()+'  ../probe\n')
 for i,s in enumerate(stages[:2]):run(p,s,0,stages[:i+1])
 run(p,'offscreen',65,stages[:3])
 run(p,'threads',65,stages[:3])
 print('PASS rejected failed kernel submit despite success markers')
