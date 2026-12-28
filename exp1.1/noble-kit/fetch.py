import concurrent.futures,hashlib,subprocess as sp,pathlib
def get(row):
 a,n,version,sha,path=row.split()
 p=pathlib.Path('debs',a+'_'+n+'.deb')
 if not p.exists():
  for url in ('https://deb.debian.org/debian/'+path,'https://snapshot.debian.org/archive/debian/20261228T000000Z/'+path):
   if sp.call(['curl','-fsSL','--retry','2',url,'-o',str(p)])==0:break
 if hashlib.sha256(p.read_bytes()).hexdigest()!=sha:raise ValueError(p)
 return (str(p),'host' if a=='amd64' else 'sys')
with concurrent.futures.ThreadPoolExecutor(6) as pool:
 for p,d in pool.map(get,open('packages.lock')):
  sp.run(['dpkg-deb','-x',p,d],check=True)
