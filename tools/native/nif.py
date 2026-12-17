import numpy as np, struct as s
from pathlib import Path

def get(b,i,fmt='i'):
 a=s.unpack_from('<'+fmt,b,i)
 return a[0] if len(a)==1 else a
def put(b,i,fmt,*v):s.pack_into('<'+fmt,b,i,*v)
def v(b,i,n=3):return np.frombuffer(b,'<f4',n,i)
class Nif:
 def __init__(self,p):
  self.p=p;b=bytearray(p.read_bytes());i=b.index(10)+10
  def read(f='i'):
   nonlocal i
   a=get(b,i,f);i+=s.calcsize('<'+f);return a
  def st(f='i'):return read(str(read(f))+'s').decode(errors='replace')
  n=read();assert read()==100
  for _ in range(3):st('B')
  types=[st() for j in range(read('H'))]
  self.t=[types[read('H')] for j in range(n)]
  self.sizepos=i
  sizes=[read() for j in range(n)]
  ns=read();read()
  self.strings=[st() for j in range(ns)]+['-']
  assert read()==0
  self.header=b[:i];self.b=[]
  for l in sizes:self.b.append(b[i:i+l]);i+=l
  self.tail=b[i:];assert len(self.tail)==8
 def name(self,j):return self.strings[get(self.b[j],0)]
 def shapes(self):return [j for j,t in enumerate(self.t) if t=='BSTriShape']
 def save(self,p):
  for j,b in enumerate(self.b):put(self.header,self.sizepos+4*j,'I',len(b))
  p.parent.mkdir(exist_ok=True,parents=True);p.write_bytes(self.header+b''.join(self.b)+self.tail)
