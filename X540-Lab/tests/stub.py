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
val=(kit/'validate').read_text()
val=val.replace('/sys/fs/selinux/enforce',str(root.parent/'enforcing')).replace('= aarch64 ]','= '+os.uname().machine+' ]')
val=val.replace('/dev/dri/renderD[0-9][0-9][0-9]','/dev/null').replace('/proc/sys/kernel/random/boot_id',str(root.parent/'boot-id'))
val=val.replace('"$base/probe"','"$base/stub-probe"')
(kit/'mock').write_text(val)
probe=kit/'stub-probe'
probe.write_bytes((Path(__file__).parent/'fixture').read_bytes())
probe.chmod(0o700)
os.chdir(kit)
os.environ.update(X540_NODE='/dev/null',X540_MODEL='SM-X520',DISPLAY=os.environ['display'])
os.execv('/bin/sh',['sh','mock',os.environ['stage']])
