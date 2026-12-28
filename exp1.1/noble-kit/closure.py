import re,subprocess as sp,sys,pathlib,shutil
P=pathlib.Path
root=P('pkg/opt/x540')
lib=root/'lib'
syslib=P('sys/usr/lib/aarch64-linux-gnu')
todo=[f for f in root.rglob('*') if f.is_file() and f.read_bytes()[:4]==b'\x7fELF']
seen=set()
base={'libc.so.6','libm.so.6','libpthread.so.0','libdl.so.2','librt.so.1','ld-linux-aarch64.so.1'}
while todo:
 f=todo.pop()
 if f.resolve() in seen:continue
 seen.add(f.resolve())
 meta=sp.check_output(['readelf','-hd',f],text=True)
 assert 'AArch64' in meta
 for name in re.findall(r'Shared library: \[(.*?)\]',meta):
  if name in base:continue
  if not (lib/name).exists():
   src=(syslib/name).resolve(strict=True)
   owner=next((x for x in open('packages.lock') if x.startswith('arm64 ') and ('/'+src.name+'\n') in sp.check_output(['dpkg-deb','-c','debs/arm64_'+x.split()[1]+'.deb'],text=True)),None)
   assert owner,src
   pkg=owner.split()[1]
   print(name,pkg,owner.split()[2])
   shutil.copy2(src,lib/name)
   shutil.copyfile(P('sys/usr/share/doc')/pkg/'copyright',root/'notices'/(pkg+'.copyright'))
  todo.append(lib/name)
