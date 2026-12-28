# SPDX-License-Identifier: MIT
import os,subprocess,sys
from pathlib import Path
root=Path(os.environ['dir'])
kit=root/'root/opt/x540-test'
assert os.geteuid()!=0 and root.name=='x540-app-0123456789abcdef0123456789abcdef'
assert os.environ['action']=='inside'
inside=(kit/'android.sh').read_text()
assert 'mount -o' not in inside
assert '"$t/mount-private"' in inside
inside=inside.split('exec "$lib/ld-linux-aarch64.so.1"')[0]
helper='"$lib/ld-linux-aarch64.so.1" --library-path "$lib" "$t/mount-private"'
assert inside.count(helper)==1
inside=inside.replace(helper, 'mock_mount')
inside='mock_mount(){ echo fixture-mount; return "${MOCK_MOUNT_RC:-0}"; }\n'+inside
inside=inside.replace('$(id -u)','0').replace('$(getprop ro.product.model)','SM-X520').replace('$(getenforce)','Enforcing')
inside=inside.replace('= 0:700 ]','= '+str(os.getuid())+':700 ]').replace('/data/local/tmp/',str(root.parent)+'/')
inside=inside.replace('/system/bin:/system/xbin:/vendor/bin','/usr/bin:/bin')
assert '\nmount ' not in inside
rc=subprocess.run(['sh','-c',inside]).returncode
if rc:sys.exit(rc)
if os.environ['stage']=='x11':assert (root/'cookie').read_bytes()==b'private-test-cookie'
val=(kit/'validate').read_text()
val=val.replace('/sys/fs/selinux/enforce',str(root.parent/'enforcing')).replace('= aarch64 ]','= '+os.uname().machine+' ]')
val=val.replace('/dev/dri/renderD[0-9][0-9][0-9]','/dev/null').replace('/proc/sys/kernel/random/boot_id',str(root.parent/'boot-id'))
val=val.replace('"$base/probe"','"$base/stub-probe"')
(kit/'mock').write_text(val)
probe=kit/'stub-probe'
probe.write_text("""#!/bin/sh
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
echo 'DRI3 provider matched /dev/null (fixture)'
echo 'GLX swap and XGetImage verified'
""")
probe.chmod(0o700)
os.chdir(kit)
os.environ.update(X540_NODE='/dev/null',X540_MODEL='SM-X520',DISPLAY=os.environ['display'])
os.execv('/bin/sh',['sh','mock',os.environ['stage']])
