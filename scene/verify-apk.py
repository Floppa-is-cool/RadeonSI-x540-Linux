# SPDX-License-Identifier: MIT
from pathlib import Path
import zipfile,io,tarfile,hashlib
repo=Path(__file__).resolve().parents[1]
def index(f):
 return {e.name:(e.linkname,hashlib.sha256(f.extractfile(e).read()).hexdigest() if e.isfile() else None)
         for e in f if e.name.startswith('x540/')}
with zipfile.ZipFile(repo/'X540-Lab/build/X540-Lab-alpha11.1.apk') as apk:
 with tarfile.open(fileobj=io.BytesIO(apk.read('assets/bundle.tar'))) as b:
  with tarfile.open(fileobj=b.extractfile('payload.gz')) as p:
   with tarfile.open(repo/'releases/x540-lab-alpha10/x540-exp1.6-arm64.tar.xz') as dll:
    data=index(p)
    assert data==index(dll) and len(data)>150
    print('PASS Alpha 10 driver contents and links unchanged across',len(data),'entries')
   for name in ('cube','bridge/present','bridge/frames','bridge/Xvfb','bridge/run','validate','probe'):
    assert p.getmember(name).mode&0o100
   for name in ('cube','bridge/present'):
    content=p.extractfile(name).read()
    assert content[:4]==b'\x7fELF' and content[18:20]==b'\xb7\x00'
    assert all(t not in content for t in (b'INJECT_',b'llvmpipe',b'HOST CONTROL'))
   assert not {'cube.rgba','control','bridge/capture','host-present'}.intersection(p.getnames())
   print('PASS ARM64 executables, no reference capture or host injection code in payload')

def assets(path):
 with zipfile.ZipFile(path) as apk:
  with tarfile.open(fileobj=io.BytesIO(apk.read('assets/bundle.tar'))) as bundle:
   base=hashlib.sha256(bundle.extractfile('base.gz').read()).digest()
   with tarfile.open(fileobj=bundle.extractfile('payload.gz')) as payload:
    return base,{e.name:(e.mode,e.linkname,hashlib.sha256(payload.extractfile(e).read()).digest() if e.isfile() else None) for e in payload}
before,old=assets(repo/'releases/x540-lab-alpha11/X540-Lab-alpha11.apk')
after,new=assets(repo/'X540-Lab/build/X540-Lab-alpha11.1.apk')
assert before==after and old.keys()==new.keys()
assert {n for n in old if old[n]!=new[n]}=={'validate','check.awk','runner.sha256'}
print('PASS Alpha 11 Ubuntu Base, driver, GPU executables, namespace helper and X11 files unchanged')
