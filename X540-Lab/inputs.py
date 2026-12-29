# SPDX-License-Identifier: MIT
"""Build a deterministically ordered, checksum-locked root input."""
from pathlib import Path
import os,hashlib,sys,tarfile,io,zipfile
sha=lambda data:hashlib.sha256(data).hexdigest()
dest=Path("build/assets")
dest.mkdir(exist_ok=True,parents=True)
base=Path(sys.argv[1]).read_bytes()
with zipfile.ZipFile(sys.argv[2]) as kit:
    payload=kit.read('payload.tar.gz')
vals={'BASE':sha(base),'PAYLOAD':sha(payload)}
assert vals['BASE']=='a91d5a93010193712d346d761372b7c9db6dfcf093893161c64ca107f05914f2'
assert vals['PAYLOAD']==os.environ['LAB_PAYLOAD']
with tarfile.open(fileobj=io.BytesIO(payload),mode='r:gz') as kit:
    with tarfile.open(dest/'audit.tar','w',format=tarfile.USTAR_FORMAT) as tar:
        for name in ('check.awk','validate','runner.sha256'):
            entry=tarfile.TarInfo(name)
            entry.mode=0o700 if name=='validate' else 0o600
            entry.size=kit.getmember(name).size
            tar.addfile(entry,kit.extractfile(name))
    vals['AUDIT']=sha((dest/'audit.tar').read_bytes())
    vals['HELPER']=sha(kit.extractfile('mount-private').read())
    vals['RUNNER']=sha(kit.extractfile('runner.sha256').read())
    vals['INSIDE']=sha(kit.extractfile('android.sh').read())
    vals['MANIFEST']=sha(kit.extractfile('x540/SHA256SUMS').read())
assert vals['INSIDE']=='5a2949ff1f2afd6bfd2ef23de793489c92c13bb0e2c53176826d176ecf54470f'
assert vals['MANIFEST']==os.environ['LAB_MANIFEST']
with tarfile.open(dest/'bundle.tar','w',format=tarfile.USTAR_FORMAT) as tar:
    for name,data in [('base.gz',base),('payload.gz',payload)]:
        entry=tarfile.TarInfo(name)
        entry.mode=0o600
        entry.size=len(data)
        tar.addfile(entry,io.BytesIO(data))
vals['BUNDLE']=sha((dest/'bundle.tar').read_bytes())
script=Path('root.sh').read_text()
for k,v in vals.items():
    script=script.replace('@'+k+'@',v)
(dest/'root.sh').write_text(script)
print(vals)
