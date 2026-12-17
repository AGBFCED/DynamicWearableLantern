from mesh import *
import math

def unit(a):
 a=np.asarray(a,dtype=float)
 return a/np.maximum(np.linalg.norm(a,axis=-1,keepdims=True),1e-9)
def pack3(v):return np.clip(np.rint((v+1)*127.5),0,255).astype('u1')
def geo(P,N,T,U,F):
 N=unit(N);T=unit(T-N*np.sum(N*T,axis=1,keepdims=True));B=np.cross(N,T)
 buf=np.zeros((len(P),28),'u1')
 def field(k,dt,data):
  a=np.ascontiguousarray(data,dtype=dt).view('u1').reshape(len(P),-1);buf[:,k:k+a.shape[1]]=a
 field(0,'<f4',P);field(12,'<f4',B[:,0]);field(16,'<f2',U)
 buf[:,20:23]=pack3(N);buf[:,23]=pack3(B[:,1]);buf[:,24:27]=pack3(T);buf[:,27]=pack3(B[:,2])
 return buf,np.asarray(F,int)
def join(*pieces):
 bs=[];ts=[];i=0
 for b,t in pieces:
  bs.append(b);ts.append(t+i);i+=len(b)
 return np.vstack(bs),np.vstack(ts)
def tube(path,r,axis,closed=True,q=12):
 p=np.array(path,float);rows=len(p);a=np.arange(q)*2*np.pi/q
 t=unit(np.roll(p,-1,axis=0)-np.roll(p,1,axis=0))
 if not closed:t[0]=unit(p[1]-p[0]);t[-1]=unit(p[-1]-p[-2])
 b=unit(np.cross(t,axis));u=unit(np.cross(b,t))
 normals=np.cos(a)[None,:,None]*u[:,None,:]+np.sin(a)[None,:,None]*b[:,None,:]
 pos=p[:,None,:]+r*normals
 i=np.arange((rows if closed else rows-1)*q);k=(i//q)*q+(i+1)%q
 j=(i+q)%(rows*q);l=(k+q)%(rows*q)
 tris=np.vstack([np.stack((i,k,l),1),np.stack((i,l,j),1)])
 uv=np.stack([np.repeat(np.linspace(.15,.23,rows),q),np.tile(np.linspace(.19,.23,q),rows)],1)
 return geo(pos.reshape(-1,3),normals.reshape(-1,3),np.repeat(t,q,axis=0),uv,tris)
def lathe(o,axis,profile,q=24):
 # Profile runs from base to top. Cap rings meet at the axis.
 z=unit(axis);x=unit(np.cross(z,[0,1,0] if abs(z[1])<.8 else [1,0,0]));y=np.cross(z,x)
 a=np.arange(q)*2*np.pi/q;radial=np.outer(np.cos(a),x)+np.outer(np.sin(a),y)
 tan=np.cross(z,radial);parts=[]
 for (h,r),(k,sr) in zip(profile,profile[1:]):
  n=unit((k-h)*radial-(sr-r)*z);p=np.vstack([o+h*z+r*radial,o+k*z+sr*radial])
  i=np.arange(q);j=(i+1)%q;f=[]
  if r>0:f.extend(np.stack([i,j,i+q],1))
  if sr>0:f.extend(np.stack([i+q,j,j+q],1))
  uv=np.stack([np.tile(np.linspace(.15,.23,q),2),np.repeat([.195,.225],q)],1)
  parts.append(geo(p,np.vstack([n,n]),np.vstack([tan,tan]),uv,f))
 return join(*parts)
def move(g,M,O):
 b,f=g;b=b.copy()
 a=b[:,:12].copy().view('<f4');a[:]=a@M.T+O;b[:,:12]=a.view('u1')
 bt=np.column_stack((b[:,12:16].copy().view('<f4').ravel(),b[:,[23,27]]/127.5-1))@M.T
 b[:,12:16]=np.ascontiguousarray(bt[:,0],'<f4').view('u1').reshape(-1,4)
 b[:,[23,27]]=pack3(bt[:,1:])
 for k in (20,24):b[:,k:k+3]=pack3((b[:,k:k+3]/127.5-1)@M.T)
 return b,f
def raw(m):return np.ndarray((len(m.pos),28),'u1',m.buf,m.start,(m.stride,1)).copy(),m.tr.astype(int)
def replace(m,g):
 b,f=g;nv=len(b);nt=len(f);assert nv<65536 and nt<65536 and f.min()>=0 and f.max()<nv
 tri=f.astype('<u2').tobytes()
 if not m.skin:
  assert m.stride==28 and len(m.b)==m.start+len(m.pos)*28+len(m.tr)*6+4
  data=b.tobytes()+tri
  m.n.b[m.j]=m.b[:m.start-8]+s.pack('<HHI',nt,nv,len(data))+data+m.b[-4:]
  return
 assert m.stride==40 and m.info[2:]==(1,0,4)
 d,p=get(m.n.b[get(m.b,m.o+76)],0,'ii')
 vertices=np.zeros((nv,40),'u1');vertices[:,:28]=b;vertices[:,29]=60
 vi=np.arange(nv,dtype='<u2')
 weights=np.empty(nv,dtype=[('index','<u2'),('w','<f4')]);weights['index']=vi;weights['w']=1
 m.n.b[d]=m.d[:125]+s.pack('<H',nv)+weights.tobytes()
 payload=s.pack('<3IQ',1,nv*40,40,m.desc)+vertices.tobytes()
 payload+=s.pack('<6HB',nv,nt,1,0,4,0,1)+vi.tobytes()+b'\x01'+s.pack('<4f',1,0,0,0)*nv
 payload+=b'\x01'+tri+b'\x01'+bytes(4*nv)+s.pack('<HQ',0,m.desc)+tri
 m.n.b[p]=bytearray(payload)
def flame(m):return 'EmbeddedFlame' in m.name
def bounds(n,pivot=None):
 ms=meshes(n)
 allpos=np.concatenate([m.pos for m in ms if not flame(m)])
 # A shared sphere centered on the hinge encloses every rotation of the
 # swinging case and the fixed handle, even if a rest bound is reused.
 c=(allpos.min(0)+allpos.max(0))*.5 if pivot is None else pivot
 rad=max(np.linalg.norm(allpos-c,axis=1))+1.15
 for m in ms:
  if flame(m):continue
  assert m.alpha==-1 and get(m.sh,64,'f')==1
  put(m.sh,20,'I',(get(m.sh,20,'I')|0x19)&~0x8000)
  m.bound[:3]=c;m.bound[3]=rad
  if m.skin:
   m.bs[:3]=v(m.d,57,9).reshape(3,3)@c+v(m.d,93);m.bs[3]=rad
def hit(m,pt):
 a,b,c=m.pos[m.tr].astype(float).transpose(1,0,2)
 x,y=(pt-a[:,:2]).T
 u,vv,w=(b-a).T;r,s1,t=(c-a).T
 det=u*s1-vv*r
 with np.errstate(invalid='ignore',divide='ignore'):
  l=(x*s1-y*r)/det;j=(y*u-x*vv)/det
  ok=(l>=-1e-6)&(j>=-1e-6)&(l+j<=1.000001)&(abs(det)>1e-7)
  return (a[:,2]+w*l+t*j)[ok].max(initial=-1000)
def roofinfo(ms):
 bodies=[m for m in ms if not flame(m) and not m.name.endswith(('HingedEye','BeltClip','Keyring'))]
 high=max(bodies,key=lambda m:m.pos[:,2].max());z=high.pos[:,2].max()
 top=high.pos[high.pos[:,2]>=z-.48];xy=(top.min(0)+top.max(0))[:2]/2
 best=(-1e9,None,None,None)
 for dx,dy in [(0,0),(.35,0),(-.35,0),(0,.35),(0,-.35)]:
  pt=xy+[dx,dy]
  for part in bodies:
   if part.pos[:,2].max()<z-1:continue
   h=hit(part,pt)
   if h-abs(dx)-abs(dy)>best[0]:best=(h-abs(dx)-abs(dy),pt,h,part)
 _,pt,h,roof=best
 assert z-h<1.6,(high.name,h,z,pt)
 o=np.r_[pt,h];d=ms[-1].pos.mean(0)-o;d[2]=0;d=unit(d)
 return roof,o,np.stack([d,np.cross([0,0,1],d),[0,0,1]],1)
def bez(points,count):
 t=np.linspace(0,1,count,endpoint=False)[:,None]
 return sum(math.comb(len(points)-1,i)*t**i*(1-t)**(len(points)-1-i)*np.array(p) for i,p in enumerate(points))

A=np.array([[1,0,0],[0,0,-1],[0,1,0]],float)
def link(top,bottom,w,r,side=False):
 a=np.arange(56)*np.pi/28
 P=np.array([4.,(top+bottom)*.5,2.])+np.outer(np.sin(a),[0,0,w] if side else [w,0,0])+np.outer(np.cos(a),[0,(top-bottom)*.5,0])
 return tube(P,r,[1,0,0] if side else [0,0,1],True,12)
