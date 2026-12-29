# SPDX-License-Identifier: MIT
"""Unprivileged Linux only. Replay APK stdin, root session and actual validation runner with stubbed device calls."""
import os,subprocess,tempfile,hashlib,tarfile,io,zipfile,shlex
from pathlib import Path
assert os.geteuid()!=0,'Run host tests without root'
build=Path('build')
apk=zipfile.ZipFile(build/'X540-Lab-alpha11.1.apk')
bundle=apk.read('assets/bundle.tar')
shell=apk.read('assets/root.sh').decode()
assert shell==(build/'assets/root.sh').read_text() and '@BUNDLE@' not in shell
assert not any(n.startswith('lib/') for n in apk.namelist())
assert apk.read('classes.dex').startswith(b'dex\n')
with tarfile.open(fileobj=io.BytesIO(bundle)) as f:
    assert f.getnames()==['base.gz','payload.gz']
    for n in f.getnames():
        assert hashlib.sha256(f.extractfile(n).read()).hexdigest() in shell
print('PASS APK dex, assembly, pinned ARM64 archive digests')
with tempfile.TemporaryDirectory() as work:
    w=Path(work)
    sid='0123456789abcdef0123456789abcdef'
    tree=w/('x540-app-'+sid)
    kit=tree/'root/opt/x540-test'
    boot=w/'boot-id'
    boot.write_text('fixture-boot')
    enforced=w/'enforcing'
    enforced.write_text('1')
    (w/'outside').write_text('preserve')
    def simulate(stage,rc,stdin=b'',policy='Enforcing',model='SM-X520',uid='0',device=True,mount_rc=0,firmware='X520XXUBDZJA',legacy=False):
        cmd=(build/'test'/stage).read_text()
        assert cmd.endswith(shell)
        if legacy:cmd=cmd[:-len(shell)]+original
        subprocess.run(['sh','-n'],input=cmd.encode(),check=True)
        cmd=cmd.replace('/data/local/tmp',work).replace('/proc/sys/kernel/random/boot_id',str(boot))
        cmd=cmd.replace('/sys/fs/selinux/enforce',str(enforced)).replace('/dev/dri/renderD$number','/dev/null' if device else '/no-render-node')
        cmd=cmd.replace('/system/bin:/system/xbin:/vendor/bin','/usr/bin:/bin')
        cmd=cmd.replace('$(id -u)',uid).replace('$(uname -m)','aarch64').replace('= 0:700 ]','= '+str(os.getuid())+':700 ]')
        cmd=cmd.replace('set -eu','set -eu\ngetprop(){ if [ "$1" = ro.build.PDA ]; then echo '+firmware+'; else echo '+model+'; fi; }\ngetenforce(){ echo '+policy+'; }')
        # Run the included namespace script's guards, stopping before any mount.
        # The real shader, buffer and DRI3 executables never run in this fixture.
        boundary='"$lib/ld-linux-aarch64.so.1" --library-path "$lib" "$r/usr/bin/unshare" --mount --propagation private /system/bin/sh "$t/android.sh"'
        assert cmd.count(boundary)==1
        cmd=cmd.replace(boundary,'python3 '+shlex.quote(str(Path('tests/stub.py').resolve())))
        assert '/system/bin/sh' not in cmd and '/data/local/tmp' not in cmd
        res=subprocess.run(['sh','-c',cmd],input=stdin,env=dict(os.environ,MOCK_MOUNT_RC=str(mount_rc)),stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=40)
        text=res.stdout.decode()
        assert res.returncode==rc,(stage,res.returncode,rc,text[-1100:])
        return text
    assert 'Temporary root denied' in simulate('info',77,uid='2000')
    assert 'Unsupported device' in simulate('info',77,model='SM-X710')
    assert 'Requires SM-X520' in simulate('info',77,firmware='OTHER')
    assert 'Keep SELinux' in simulate('info',77,policy='Permissive')
    assert 'Missing /no-render-node' in simulate('info',66,device=False)
    assert not tree.exists()
    print('PASS root, model, enforcing and missing-device guards')
    simulate('info',1,b'tampered')
    assert not (tree/'root').exists()
    assert 'CLEAN done' in simulate('cleanup',0)
    print('PASS damaged stdin refused before extraction')
    failed=simulate('info',74,bundle,mount_rc=74)
    assert 'fixture-mount' in failed and 'BEGIN chroot' not in failed and 'START info' not in failed
    assert 'info.mount' in simulate('logs',0) and not (kit/'logs/info.start').exists()
    assert 'CLEAN done' in simulate('cleanup',0)
    print('PASS namespace failure before chroot, saved mount log, no GPU access')
    result=simulate('info',0,bundle)
    assert 'CHECKED info' in result and 'END info exit=0' in result
    assert (tree/'root/usr/bin/unshare').is_file()
    subprocess.run(['sha256sum','-c','--quiet','SHA256SUMS'],cwd=kit/'x540',check=True)
    assert 'Missing prerequisite' in simulate('cube',2)
    assert 'CHECKED buffers' in simulate('buffers',0)
    assert 'Missing prerequisite' in simulate('window',2)
    assert 'CHECKED cube' in simulate('cube',0)
    assert 'CHECKED window' in simulate('window',0)
    output=simulate('logs',0)
    assert 'results.tsv' in output and 'android.txt' in output and 'LOGS end' in output
    print('PASS verified extraction, namespace preconditions, four simulated stages and log recovery')
    (tree/'.active').mkdir()
    assert 'Busy' in simulate('cleanup',75)
    boot.write_text('new-boot')
    assert 'Boot or node changed' in simulate('cube',75)
    assert 'CLEAN done' in simulate('cleanup',0)
    assert not tree.exists() and (w/'outside').read_text()=='preserve'
    assert 'CLEAN absent' in simulate('cleanup',0)
    print('PASS busy cleanup refusal, reboot gate and scoped deletion')

    # Replay an in-place update from the exact published package. All device
    # operations remain stubbed. Build the saved pixels independently of Mesa.
    previous=Path('../releases/x540-lab-alpha11/X540-Lab-alpha11.apk')
    assert hashlib.sha256(previous.read_bytes()).hexdigest()=='35d0f4c6440507296b594a1fa29242d5e74c7ccf0a59f9c9f5f83f568a7733e7'
    with zipfile.ZipFile(previous) as old:
        original=old.read('assets/root.sh').decode()
        oldbundle=old.read('assets/bundle.tar')
    audit=apk.read('assets/audit.tar')
    assert hashlib.sha256(audit).hexdigest() in shell
    simulate('info',0,oldbundle,legacy=True)
    simulate('buffers',0,legacy=True)
    stop=simulate('cube',65,legacy=True)
    assert 'PASS cube complete' in stop and 'STOP graphics submission' in stop
    logs=kit/'logs'
    oldproof={p:p.read_bytes() for p in logs.glob('cube.*')}
    assert (logs/'cube.process-exit').read_text().strip()=='0'
    pixels=bytearray()
    for c,s in [(5,0),(4,3),(3,4),(0,5)]:
        for y in range(64):
            for x in range(64):
                u=10*x+5-320
                if 18<=y<54 and abs(u)<36*(c+s):
                    pixels.extend((0,255,255,255) if u<36*(s-c) else (255,0,0,255))
                else:
                    pixels.extend((0,0,255,255))
    capture=kit/'cube.rgba'
    capture.write_bytes(pixels)
    (kit/'cube.sha256').write_text(hashlib.sha256(pixels).hexdigest()+'  cube.rgba\n')
    assert (kit/'calls').read_text().split()==['info','buffers','cube']
    verified=simulate('recheck',0,audit)
    assert 'CHECKED recheck' in verified and 'PASS recheck complete' in verified
    assert (kit/'calls').read_text().split()==['info','buffers','cube']
    assert all(p.read_bytes()==b for p,b in oldproof.items())
    assert 'CHECKED window' in simulate('window',0)
    assert (kit/'calls').read_text().split()==['info','buffers','cube','window']
    assert 'CLEAN done' in simulate('cleanup',0)
    print('PASS published Alpha 11 checker exit 65 reproduced, saved proof retained, audit-only upgrade and gated X11')
