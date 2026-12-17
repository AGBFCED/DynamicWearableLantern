from nif import *
class Mesh:
 def __init__(self,n,j):
  self.n=n;self.j=j;self.name=n.name(j);b=n.b[j];self.b=b
  o=12+get(b,4)*4; self.o=o
  self.bound=v(b,o+60,4)
  k,sh,alpha,desc,nt,nv,sz=get(b,o+76,'iiiQHHI')
  self.alpha=alpha;self.sh=n.b[sh];self.effect=n.t[sh]=='BSEffectShaderProperty'
  self.skin=k!=-1;self.stride=4*(desc&15);self.desc=desc
  if self.skin:
   inst=n.b[k]; d,p,rt,nb,bone=get(inst,0,'iiiii');assert nb==1
   self.d=n.b[d];self.bone=bone;self.bname=n.name(bone)
   self.bs=v(self.d,109,4); self.part=n.b[p]
   npart,sz2,st,desc2=get(self.part,0,'iiiQ');assert st==self.stride and npart==1
   nv=sz2//st;self.buf=self.part;self.start=20
   i=20+sz2
   verts,nt,bones,strips,weights=get(self.part,i,'5H');self.info=(verts,nt,bones,strips,weights)
   self.io=i
   self.tr=np.frombuffer(self.buf,'<u2',nt*3,len(self.buf)-nt*6).reshape(-1,3)
  else:
   self.start=o+104;self.buf=b;self.bname='-'
   self.tr=np.frombuffer(b,'<u2',nt*3,self.start+nv*self.stride).reshape(-1,3)
  self.pos=np.ndarray((nv,3),dtype='<f4',buffer=self.buf,offset=self.start,strides=(self.stride,4))
 def descinfo(self):
  return (self.name,self.bname,len(self.pos),self.pos.min(0),self.pos.max(0),self.bound,round(float(np.linalg.norm(self.pos-self.bound[:3],axis=1).max()-self.bound[3]),3),self.alpha,hex(get(self.sh,20,'I')))
def meshes(n):return [Mesh(n,j) for j in n.shapes()]
