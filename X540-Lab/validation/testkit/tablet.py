#!/usr/bin/env python3
"""Stage a private SM-X520 or SM-A566 chroot over ADB and collect one pass of each probe."""
import argparse, hashlib, os, re, secrets, shlex, subprocess, sys, urllib.request
from pathlib import Path

HERE=Path(__file__).resolve().parent
BASE='ubuntu-base-24.04.5-base-arm64.tar.gz'
URL='https://cdimage.ubuntu.com/ubuntu-base/releases/24.04/release/'+BASE
STATE=HERE/'.tablet-session'
LOG=HERE/'x540-logs.txt'

def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def adb(*args,check=True):
    return subprocess.run(['adb',*args],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
                          check=check,text=True,errors='replace')

def write(text):
    print(text, end='', flush=True)
    with LOG.open('a',encoding='utf-8') as f:
        f.write(text)

def remote(action,session,args):
    vals=dict(dir='/data/local/tmp/x540-'+session,action=action,stage=args.command,
              node='/dev/dri/renderD'+str(args.node),display=args.display,
              socket=args.socket,auth=args.auth,basehash=hashes[BASE],payloadhash=hashes['payload.tar.gz'])
    # Send the script via stdin to avoid platform-specific shell command length limits.
    script=''.join(k+'='+shlex.quote(v)+'\n' for k,v in vals.items())
    script+=(HERE/'android.sh').read_text(encoding='utf-8')
    write('\n--- '+action+' / '+args.command+' ---\n')
    proc=subprocess.Popen(['adb','shell','-T',"su -c '/system/bin/sh -s'"],stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,errors='replace')
    try:
        proc.stdin.write(script+'\n')
        proc.stdin.close()
    except BrokenPipeError:
        pass
    for line in proc.stdout:
        write(line)
    rc=proc.wait()
    write('adb exit='+str(rc)+'\n')
    return rc

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('command', choices=['info','buffers','offscreen','threads','bridge','x11','logs','cleanup'])
    parser.add_argument('--node',type=int,default=128,choices=range(128,192),metavar='N')
    parser.add_argument('--display',default='')
    parser.add_argument('--socket',default='')
    parser.add_argument('--auth',default='')
    a=parser.parse_args()
    if a.command == 'x11' and not re.fullmatch(r':[0-9]{1,3}',a.display):
        parser.error('Supply --display :0 or another local display. Run the first five stages individually.')
    for path in (a.auth,a.socket):
        if path and (not re.fullmatch('/[a-zA-Z0-9_./+-]+',path) or '..' in path.split('/')):
            parser.error('Use an absolute Android socket or authority path')
    if a.command != 'x11' and any((a.auth,a.socket,a.display)):
        parser.error('X options belong to x11')
    for name in ['android.sh','payload.tar.gz']:
        if digest(HERE/name)!=hashes[name]:
            sys.exit('Bad checksum: '+name)
    if not re.fullmatch('SM-X520|SM-A566[A-Za-z0-9]*',adb('shell','getprop','ro.product.model').stdout.strip()):
        sys.exit('Requires one connected and authorized SM-X520 or SM-A566. Select it with ANDROID_SERIAL if needed.')
    if not STATE.exists():
        if a.command != 'info':
            sys.exit('No session. Start with info.')
        base=HERE/BASE
        if not base.exists():
            print('Downloading the official Ubuntu Base ARM64 archive...',flush=True)
            pending=base.with_suffix('.partial')
            urllib.request.urlretrieve(URL,pending)
            if digest(pending)!=hashes[BASE]:
                sys.exit('Ubuntu Base checksum mismatch. No root action taken.')
            pending.replace(base)
        if digest(base)!=hashes[BASE]:
            sys.exit('Ubuntu Base checksum mismatch. No root action taken.')
        session=secrets.token_hex(10)
        with STATE.open('x') as f:
            f.write(session)
        target='/data/local/tmp/x540-'+session
        try:
            for src,suffix in [(base,'base'),(HERE/'payload.tar.gz','payload')]:
                adb('push',str(src),target+'-'+suffix+'.gz')
            rc=remote('setup',session,a)
        finally:
            adb('shell','rm','-f',target+'-base.gz',target+'-payload.gz',check=False)
        if rc:
            return rc
    session=STATE.read_text().strip()
    if not re.fullmatch('[a-f0-9]{20}',session):
        sys.exit('Invalid session file')
    action=a.command if a.command in ('logs','cleanup') else 'test'
    rc=remote(action,session,a)
    if action=='cleanup' and rc==0:
        STATE.unlink()
    if action=='test' and rc:
        print('Stopped. No retry. Use the logs command to retrieve partial logs.')
    print('Local transcript:',LOG)
    return rc

if __name__=='__main__':
    hashes={name:h for h,name in (line.split() for line in (HERE/'checksums.txt').read_text().splitlines())}
    try:
        sys.exit(main())
    except subprocess.CalledProcessError as e:
        sys.exit(e.stdout or str(e))
    except (OSError,KeyboardInterrupt) as e:
        sys.exit('Stopped without a retry. '+str(e))
