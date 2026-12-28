# SPDX-License-Identifier: MIT
"""Extract just the expected Ubuntu archive from the supplied local signed APK."""
import hashlib,io,sys,tarfile,zipfile
from pathlib import Path
with zipfile.ZipFile(sys.argv[1]) as apk:
    with tarfile.open(fileobj=io.BytesIO(apk.read('assets/bundle.tar'))) as tar:
        base=tar.extractfile('base.gz').read()
if hashlib.sha256(base).hexdigest()!='a91d5a93010193712d346d761372b7c9db6dfcf093893161c64ca107f05914f2':
    raise SystemExit('Incorrect Ubuntu archive')
out=Path('inputs/ubuntu-base-24.04.5-base-arm64.tar.gz')
out.parent.mkdir(exist_ok=True)
out.write_bytes(base)
