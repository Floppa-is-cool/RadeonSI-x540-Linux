"""Host unit tests of the validation script, no DRM calls or rendering."""
from pathlib import Path
import tempfile, hashlib, subprocess, os
runner=Path(__file__).with_name('testkit').joinpath('validate').read_text()
stages=['info','buffers','offscreen','x11']
fixture="""#!/bin/sh
echo "$1" >>calls
if [ "$1" = "$bad" ]; then
 case "$kind" in hang) sleep 5;; falsepass) echo llvmpipe; exit 0;; *) exit 42;; esac
fi
echo 'OK amdgpu_device_deinitialize(dev)'
echo 'OK amdgpu_cs_ctx_free(ctx)'
echo 'GL_RENDERER=Samsung Xclipse 540 (experimental) (radeonsi, rembrandt, ACO, DRM 3.49, simulated)'
echo 'GLSL 330 compiled and linked'
echo 'GL fence result=0x911c'
echo '4096 pixels correct'
echo 'GLX swap and XGetImage verified'
"""
def prepare(p):
 (p/'x540').mkdir()
 f=p/'x540/run'
 f.write_text(fixture); f.chmod(0o700)
 (p/'x540/.x540-id').write_text('fixture')
 (p/'x540/SHA256SUMS').write_text(hashlib.sha256(f.read_bytes()).hexdigest()+'  run\n')
 (p/'validate').write_text(runner.replace('= aarch64 ]','= '+os.uname().machine+' ]').replace('/dev/dri/renderD128','/dev/null').replace('/dev/dri/renderD[0-9][0-9][0-9]','/dev/null').replace('limit=45','limit=0.25'))
def run(p,mode,rc,expected,bad='',kind='',display=':0'):
 r=subprocess.run(['/bin/sh','validate',mode],cwd=p,env=dict(DISPLAY=display,bad=bad,kind=kind),capture_output=True,timeout=8)
 assert r.returncode==rc,(r.returncode,r.stdout,r.stderr)
 assert ((p/'calls').read_text().split() if (p/'calls').exists() else [])==expected
for bad,kind,rc in [(s,'exit',42) for s in stages]+[('offscreen','hang',124),('offscreen','falsepass',65)]:
 with tempfile.TemporaryDirectory() as d:
  p=Path(d); prepare(p)
  calls=stages[:stages.index(bad)+1]
  run(p,'all',rc,calls,bad,kind)
  assert (p/('logs/'+bad+'.exit')).read_text().strip()==str(rc)
  run(p,'all',rc,calls)
  print('PASS stopped without retry',bad,kind,rc)
with tempfile.TemporaryDirectory() as d:
 p=Path(d); prepare(p); run(p,'offscreen',2,[])
 for i,s in enumerate(stages):run(p,s,0,stages[:i+1])
 run(p,'all',0,stages)
 print('PASS individual stages, ordering and repeat suppression')
with tempfile.TemporaryDirectory() as d:
 p=Path(d); prepare(p); run(p,'all',78,stages[:3],display='')
 run(p,'x11',0,stages)
 print('PASS missing DISPLAY stops before X11 and preserves completed prerequisites')
with tempfile.TemporaryDirectory() as d:
 p=Path(d); prepare(p); run(p,'info',0,['info']); (p/'logs/buffers.start').touch()
 run(p,'headless',2,['info'])
 print('PASS interrupted stage blocked')
