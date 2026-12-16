from pathlib import Path
import importlib.util,sys,struct,hashlib
s=importlib.util.spec_from_file_location('old','../d613-esp/update_recipe.py')
m=importlib.util.module_from_spec(s);s.loader.exec_module(m)
p=Path(sys.argv[1]);b=p.read_bytes()
assert hashlib.sha256(b).hexdigest()=='9ebd0a74782f78f9d9da983bdae2f45dd16139ec1c135e4f5dc6638d62e0c740'
head,groups,rs=m.parse(b)
ip,nord=m.ID(0x801),m.ID(0x813)
names={ip:'제국군 순찰등',nord:'노드 매듭등'}
pack=[head]
for header,rows in groups:
 data=[]
 for fid,record in rows:
  if fid not in names:data.append(record);continue
  changes={b'FULL':names[fid].encode('utf-8')+b'\0'}
  if fid==ip: changes.update({k:b'DWL\\Imperial\\World_OFF.nif\0' for k in (b'MOD2',b'MOD4')})
  data.append(m.encode_fields(record,[(k,changes.get(k,v)) for k,v in m.fields(record)]))
 block=b''.join(data)
 pack.extend([header[:4]+struct.pack('<I',24+len(block))+header[8:],block])
out=b''.join(pack)
h,g,check=m.parse(out)
assert head==h and rs.keys()==check.keys() and {i for i in rs if rs[i]!=check[i]}==set(names)
for i in names:
 a,b=dict(m.fields(rs[i])),dict(m.fields(check[i]))
 assert a.keys()==b.keys() and {k for k in a if a[k]!=b[k]}==({b'FULL',b'MOD2',b'MOD4'} if i==ip else {b'FULL'})
Path(sys.argv[2]).write_bytes(out)
print('ESPFE: unchanged records/IDs except two FULLs and new Imperial world path:',hashlib.sha256(out).hexdigest())
