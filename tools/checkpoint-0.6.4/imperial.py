from collections import defaultdict
from math import hypot,sin,cos,pi,sqrt
from pathlib import Path
import sys,struct,io,numpy as np
from PIL import Image
OUT=Path(sys.argv[1] if len(sys.argv)>1 else '.')
DRY='--dry' in sys.argv
H=Path('../d610-model/base/textures/DWL/iron.dds')
if not H.exists():H=Path('dwl-runtime/d610-model/base/textures/DWL/iron.dds')
G=defaultdict(lambda:([],[]))
I,R,B='ImperialTemperedIron','ImperialOxblood','Brasscutedges'
M={I:(.82,.37),R:(.18,.31),B:(.85,.28)}
def minus(a,b):return tuple(x-y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def tri(m,a,b,c):
    n=cross(minus(b,a),minus(c,a)); s=sqrt(sum(e*e for e in n))
    if s<1e-9:return
    n=tuple(x/s for x in n); ax=max(range(3),key=lambda k:abs(n[k])); u,v=[k for k in range(3) if k!=ax]
    V,F=G[m];j=len(V)
    for p in (a,b,c):V.append((*p,*n,.50+p[u]*.92,.43+p[v]*.92))
    F.append((j,j+1,j+2))
def quad(m,a,b,c,d):tri(m,a,b,c);tri(m,a,c,d)
def outline(s,ch,z):
    d=s-ch
    return [(*p,z) for p in [(-d,-s),(d,-s),(s,-d),(s,d),(d,s),(-d,s),(-s,d),(-s,-d)]]
def tiers(rows,mat,cxy=(0,0),cap=True):
    ss=[[(x+cxy[0],y+cxy[1],z) for x,y,z in outline(a,b,z)] for z,a,b in rows]
    for k in range(len(ss)-1):
        m=mat if isinstance(mat,str) else mat[k]
        for j in range(8):
            i=(j+1)%8;quad(m,ss[k][j],ss[k][i],ss[k+1][i],ss[k+1][j])
    if cap:
        for k in (0,-1):
            m=mat if isinstance(mat,str) else mat[k]
            p=ss[k];mid=(*cxy,p[0][2])
            for j in range(8):
                i=(j+1)%8
                if k:tri(m,p[j],p[i],mid)
                else:tri(m,p[i],p[j],mid)
def face(s,x,y,z): # x tangent, y outward; spin by cardinal side
    return [(x,-y,z),(y,x,z),(-x,y,z),(-y,-x,z)][s]
def badge(s,coords,y,m):
    coords=list(coords)
    if sum(a*d-b*c for (a,b),(c,d) in zip(coords,coords[1:]+coords[:1]))<0:coords.reverse()
    pts=[face(s,x,y,z) for x,z in coords]
    for n in range(1,len(pts)-1):tri(m,pts[0],pts[n],pts[n+1])
def pilaster(s,x,z,y,r):
    pp=[face(s,x+cos(pi*j/5)*r,y,z+sin(pi*j/5)*r) for j in range(10)]
    qq=[face(s,x+cos(pi*j/5)*r*.82,y+.017,z+sin(pi*j/5)*r*.82) for j in range(10)]
    for j in range(10):
        k=(j+1)%10
        quad(B,pp[j],pp[k],qq[k],qq[j])
        tri(B,qq[j],qq[k],face(s,x,y+.028,z))
# Wide practical oil pan and crimped brass bottom seams; squared chamfers.
tiers([(0,.42,.092),(.043,.51,.095),(.12,.535,.103),(.193,.535,.10),(.225,.485,.085),(.304,.480,.082),(.34,.507,.087),(.39,.508,.09),(.405,.463,.085)],[I,I,R,B,I,B,I,I])
# Four independent structural uprights. Leave window apertures clear.
for x in (-.414,.414):
 for y in (-.414,.414):
    tiers([(.35,.083,.018),(.47,.083,.015),(.493,.06,.014),(1.452,.064,.015),(1.505,.088,.017),(1.67,.088,.017)],[B,I,I,B,I],(x,y))
# Oil burner tray and wick socket, flame is retained by NIF converter.
tiers([(.393,.22,.077),(.417,.28,.083),(.46,.25,.078),(.477,.20,.065)],[I,B,I])
tiers([(.474,.092,.038),(.514,.098,.043),(.539,.064,.022)],I)
# Forged upper frame and segmented bell roof with gilded rolled edging.
tiers([(1.537,.511,.088),(1.594,.545,.106),(1.661,.55,.107),(1.713,.538,.105),(1.759,.465,.087),(1.82,.439,.086),(1.906,.357,.073),(2.016,.229,.055),(2.069,.192,.050),(2.094,.183,.043),(2.149,.183,.046),(2.20,.156,.037),(2.27,.142,.036)],[I,B,R,B,I,I,I,B,I,B,I,I])
# Thin furniture accents, embossed Imperial-style stylized triangular sun/feather.
for s in range(4):
 for x in (-.365,.365):
    for z,y,r in [(.16,.535,.037),(1.628,.55,.037),(.370,.508,.027)]:
        pilaster(s,x,z,y,r)
 # Ox-blood strip above each aperture, central brass triplet chevron, four rivets.
 # CCW in the tangent/up plane points outward.
 def mark(points,y=.548):badge(s,points,y,B)
 mark([(-.139,1.683),(-.019,1.658),(0,1.628),(-.097,1.650)])
 mark([(.019,1.658),(.139,1.683),(.097,1.650),(0,1.628)])
 mark([(-.020,1.618),(.02,1.618),(.020,1.679),(0,1.697),(-.020,1.679)])
 for x in (-.266,-.218,.218,.266):
    pilaster(s,x,1.624,.55,.017)
 # Hinged window corner tabs are contrasted brass, not crossing the flame.
 for x in (-.366,.366):
    dx=1 if x<0 else -1
    mark([(x, .404),(x+dx*.089,.404),(x+dx*.066,.461),(x,.482)],.489)
    mark([(x,1.453),(x+dx*.066,1.464),(x+dx*.089,1.535),(x,1.535)],.487)
assert len(G)==3 and sum(len(F) for V,F in G.values())<4500
for m,(vs,ts) in list(G.items()):
    lookup={}; compact=[]; ix=[]
    for a in vs:
        key=tuple(round(x,6) for x in a)
        if key not in lookup:lookup[key]=len(compact);compact.append(key)
        ix.append(lookup[key])
    G[m]=(compact,[tuple(ix[i] for i in tri) for tri in ts])
P=[p for V,F in G.values() for p in V]
assert min(p[2] for p in P)==0 and max(p[2] for p in P)==2.27 and max(hypot(*p[:2]) for p in P)<.8
assert not any(abs(p[0])<.31 and abs(p[1])<.31 and .57<p[2]<1.49 for p in P)
if not DRY:
    OUT.mkdir(parents=True,exist_ok=True)
    with (OUT/'Imperial.dwlgeo').open('w') as f:
        print(len(G),file=f)
        for m,(V,F) in G.items():
            print(m,len(V),len(F),*M[m],file=f)
            for p in V:print(*('%0.6f'%x for x in p),file=f)
            for t in F:print(*t,file=f)
N=256; Y,X=np.mgrid[:N,:N].astype(float)/N
def noise(r,wx,wy):
    x=X*wx;y=Y*wy;i=x.astype(int);j=y.astype(int);a=x-i;b=y-j
    a=a*a*(3-2*a);b=b*b*(3-2*b);q=r.random((wy,wx))
    return (q[j,i]*(1-a)+q[j,(i+1)%wx]*a)*(1-b)+(q[(j+1)%wy,i]*(1-a)+q[(j+1)%wy,(i+1)%wx]*a)*b
def image(data):return Image.fromarray(np.round(np.clip(data,0,255)).astype('uint8'))
def dds(v,isnormal):
    h=bytearray(H.read_bytes()[:128]); assert struct.unpack_from('<7I',h,76)==(32,65,0,32,0xff0000,0xff00,0xff)
    struct.pack_into('<5I',h,12,N,N,4*N,0,9)
    parts=[bytes(h)]
    for w in (256,128,64,32,16,8,4,2,1):
        m=v.resize((w,w),Image.Resampling.LANCZOS)
        if isnormal:
            q=np.asarray(m).astype(float);d=(q[:,:,:3]-127.5)/127.5;d/=np.maximum(1.e-6,np.linalg.norm(d,axis=-1,keepdims=True))
            q[:,:,:3]=127.5+127.5*d;m=image(q)
        parts.append(m.tobytes('raw','BGRA'))
    raw=b''.join(parts);a=np.array(Image.open(io.BytesIO(raw)))
    assert len(raw)==349652
    if isnormal:
        assert 4 < a[:,:,3].std() and np.all(np.abs(np.linalg.norm((a[:,:,:3]-127.5)/127.5,axis=-1)-1)<.014)
    else:assert np.all(a[:,:,3]==255)
    return raw
path=OUT/'textures/DWL/Racial'
if not DRY:path.mkdir(parents=True,exist_ok=True)
for enamel,key in enumerate((I,R)):
    r=np.random.default_rng(6620+enamel)
    coarse=noise(r,9,11); grit=noise(r,75,83); brushed=noise(r,9,108); pitted=np.clip((noise(r,36,39)-.79)*4,0,1)
    scratched=np.zeros_like(X)
    for i in range(49):
        a,b=r.random(2); w,v=(X-a+.5)%1-.5,(Y-b+.5)%1-.5
        theta=r.normal(.08,.24);u=w*np.cos(theta)+v*np.sin(theta);v=-w*np.sin(theta)+v*np.cos(theta)
        length=r.uniform(.025,.105)
        scratched=np.maximum(scratched,np.exp(-(v/.0019)**2)*np.clip(1-(u/length)**2,0,1)*r.uniform(.3,1))
    if enamel:
        chip=np.clip((coarse+.27*grit-.93)*5.,0,1)*.82
        rgb=np.array([105,33,29])+(coarse-.5)[...,None]*np.array([45,18,14])+(grit-.5)[...,None]*11
        rgb=rgb*(1-chip[...,None])+np.array([146,120,91])*chip[...,None]+scratched[...,None]*16
        height=.024*coarse+.017*grit+.026*chip+.010*scratched
        spec=139+49*coarse-61*chip+8*grit
    else:
        rgb=np.array([60,65,67])+(coarse-.5)[...,None]*np.array([38,35,32])+(brushed-.5)[...,None]*21+(grit-.5)[...,None]*14+pitted[...,None]*np.array([25,16,8])+scratched[...,None]*45
        height=.032*coarse+.021*grit+.017*brushed-.04*pitted+.014*scratched
        spec=99+47*coarse+44*brushed-39*pitted+30*scratched
    dx=(np.roll(height,-1,axis=1)-np.roll(height,1,axis=1))*7
    dy=(np.roll(height,-1,axis=0)-np.roll(height,1,axis=0))*7
    nr=np.stack((-dx,-dy,np.ones_like(dx)),axis=-1)
    nr/=np.linalg.norm(nr,axis=-1,keepdims=True)
    for suffix,a in [('',np.dstack((rgb,np.full_like(X,255)))),('_n',np.dstack((127.5+127.5*nr,spec)))]:
        v=dds(image(a),bool(suffix))
        if not DRY:(path/(key+suffix+'.dds')).write_bytes(v)
        print(key+suffix,len(v))
print('Imperial geometry',[(m,len(V),len(F)) for m,(V,F) in G.items()])
