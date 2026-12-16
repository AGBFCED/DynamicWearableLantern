from ctypes import *
from pathlib import Path
import hashlib,os
a=CDLL('libarchive.so.13');P=c_void_p
def f(name,out,*args):
 proc=getattr(a,name);proc.restype=out;proc.argtypes=list(args);return proc
error=f('archive_error_string',c_char_p,P)
W=f('archive_write_new',P)
fmt=f('archive_write_set_format_7zip',c_int,P)
opt=f('archive_write_set_options',c_int,P,c_char_p)
openw=f('archive_write_open_filename',c_int,P,c_char_p)
entry=f('archive_entry_new',P)
path=f('archive_entry_set_pathname_utf8',None,P,c_char_p)
size=f('archive_entry_set_size',None,P,c_int64)
typ=f('archive_entry_set_filetype',None,P,c_uint)
perm=f('archive_entry_set_perm',None,P,c_uint)
header=f('archive_write_header',c_int,P,P)
write=f('archive_write_data',c_ssize_t,P,P,c_size_t)
eclose=f('archive_write_finish_entry',c_int,P)
closew=f('archive_write_close',c_int,P)
freew=f('archive_write_free',c_int,P)
efree=f('archive_entry_free',None,P)
R=f('archive_read_new',P)
support=f('archive_read_support_format_7zip',c_int,P)
openr=f('archive_read_open_filename',c_int,P,c_char_p,c_size_t)
nexthead=f('archive_read_next_header',c_int,P,POINTER(P))
pathname=f('archive_entry_pathname_utf8',c_char_p,P)
read=f('archive_read_data',c_ssize_t,P,P,c_size_t)
freer=f('archive_read_free',c_int,P)
def check(ar,n):
 if n<0:raise RuntimeError(error(ar))
 return n
def pack(output,files):
 ar=W()
 try:
  check(ar,fmt(ar));check(ar,opt(ar,b'compression=lzma2,compression-level=7'));check(ar,openw(ar,os.fsencode(output)))
  for key,blob in sorted(files.items()):
   assert not key.startswith('/') and '..' not in key.split('/')
   e=entry()
   try:
    path(e,key.encode('utf-8'));size(e,len(blob));typ(e,0o100000);perm(e,0o644)
    check(ar,header(ar,e));assert check(ar,write(ar,blob,len(blob)))==len(blob);check(ar,eclose(ar))
   finally:efree(e)
  check(ar,closew(ar))
 finally:freew(ar)
 ar=R()
 try:
  check(ar,support(ar));check(ar,openr(ar,os.fsencode(output),1<<16))
  seen=set();buf=create_string_buffer(1<<16)
  while True:
   e=P();rc=check(ar,nexthead(ar,byref(e)))
   if rc==1:break
   name=pathname(e).decode('utf-8');assert name not in seen and name in files
   h=hashlib.sha256();total=0
   while n:=check(ar,read(ar,buf,len(buf))):h.update(buf.raw[:n]);total+=n
   assert total==len(files[name]) and h.digest()==hashlib.sha256(files[name]).digest()
   seen.add(name)
  assert seen==set(files)
 finally:freer(ar)
