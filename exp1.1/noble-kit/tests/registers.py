"""Usage: python3 registers.py path/to/gc_10_4_0_offset_m2.h path/to/ac_titan_kmap.h"""
import sys,re,hashlib
from pathlib import Path
src=Path(sys.argv[1]).read_bytes()
print("M2 sha256",hashlib.sha256(src).hexdigest())
m=dict(re.findall(r'#define mm(\w+)\s+(0x\w+)',src.decode()))
s=Path(sys.argv[2]).read_text()
for name,base,count in [('ctx',0,337),('sh',0x19a0,13),('ucfg',0x2000,2)]:
 part=s.split('ac_titan_kmap_'+name+'(')[1].split('default:')[0]
 rows=re.findall(r'case (0x\w+): return (0x\w+);\s+/\* (\w+) ',part)
 assert len(rows)==count
 assert len(set(d for _,d,k in rows))==len(rows)
 for a,d,k in rows:
  assert int(m[k],16)==int(d,16)+base,(k,m[k],d)
 print(name,len(rows),'destinations agree with Samsung names')
assert int(m['VGT_GS_OUT_PRIM_TYPE'],16)==0x2241
print('VGT_GS_OUT_PRIM_TYPE moved to UCONFIG 0x241')
