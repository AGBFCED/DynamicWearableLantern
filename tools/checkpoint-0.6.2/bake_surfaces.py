from pathlib import Path
from PIL import Image
from struct import pack_into, unpack_from
from hashlib import sha256
import io,json,sys
import numpy as np

# Run from dwl-runtime/d612-surface; optional argument is output folder.
P=Path('../d610-model')
OLD=Path('../d611-fix/overlay/textures/DWL/Racial')
HEADER=Path(P/'base/textures/DWL/iron.dds').read_bytes()[:128]
S=json.loads((P/'art/materials.json').read_text())
N=256
y,x=np.mgrid[0:N,0:N].astype('float32')/N
def sat(t):return np.clip(t,0,1)
def noise(r,nx,ny,u=x,v=y):
    a,b=u*nx,v*ny
    i0,j0=np.floor(a).astype('int32'),np.floor(b).astype('int32')
    dx,dy=a-i0,b-j0
    dx,dy=dx*dx*(3-2*dx),dy*dy*(3-2*dy)
    i,j,k,l=i0%nx,j0%ny,(i0+1)%nx,(j0+1)%ny
    z=r.random((ny,nx),dtype=np.float32)
    return (z[j,i]*(1-dx)+z[j,k]*dx)*(1-dy)+(z[l,i]*(1-dx)+z[l,k]*dx)*dy
def veins(r,n):
    a,b=np.floor(x*n).astype('int32'),np.floor(y*n).astype('int32')
    jx,jy=.17+.66*r.random((2,n,n),dtype=np.float32)
    m=np.full_like(x,99);q=m.copy()
    for i in (-1,0,1):
        for j in (-1,0,1):
            fx=a+i+jx[(b+j)%n,(a+i)%n];fy=b+j+jy[(b+j)%n,(a+i)%n]
            d=(fx-x*n)**2+(fy-y*n)**2
            q=np.minimum(np.maximum(d,m),q);m=np.minimum(m,d)
    return sat(1-(np.sqrt(q)-np.sqrt(m))*22)
def scratches(r,c,angle,sigma,length):
    f=np.zeros_like(x)
    for i in range(c):
        a,b=r.random(2); t=angle+r.normal(0,sigma)
        u=(x-a+.5)%1-.5;v=(y-b+.5)%1-.5
        k=u*np.cos(t)+v*np.sin(t);j=v*np.cos(t)-u*np.sin(t)
        f=np.maximum(f,np.exp(-.5*(j/.00145)**2)*sat(1-np.abs(k)/r.uniform(.26,1)*1/length)**.7*r.uniform(.45,1))
    return f
def dds(img,norm=False):
    assert unpack_from('<7I',HEADER,76)==(32,65,0,32,0xff0000,0xff00,0xff)
    h=bytearray(HEADER);w=img.width
    pack_into('<5I',h,12,w,w,w*4,0,w.bit_length())
    blocks=[]
    for i in range(w.bit_length()):
        k=w>>i
        m=img.resize((k,k),Image.Resampling.LANCZOS)
        if norm:
            p=np.array(m).astype('float32'); d=(p[:,:,:3]-127.5)/127.5
            d/=np.maximum(1e-6,np.linalg.norm(d,axis=2,keepdims=True))
            p[:,:,:3]=127.5+127.5*d;m=Image.fromarray(np.uint8(np.rint(p.clip(0,255))))
        blocks.append(m.tobytes('raw','BGRA'))
    data=bytes(h)+b''.join(blocks)
    assert len(data)==128+4*sum((w>>i)**2 for i in range(w.bit_length()))
    if not norm:assert all(t==255 for t in data[131::4])
    dec=np.array(Image.open(io.BytesIO(data)))
    if norm:
        z=(dec[:,:,:3].astype('float32')-127.5)/127.5
        assert np.max(abs(np.linalg.norm(z,axis=2)-1)) < .012
        assert np.std(dec[:,:,3])>2
    return data
def fmt(a):return Image.fromarray(np.uint8(np.rint(np.clip(a,0,255))))
out=Path(sys.argv[1]) if len(sys.argv)>1 else Path('overlay/textures/DWL/Racial')
dry=str(out)=='--dry-run'
if not dry:out.mkdir(parents=True,exist_ok=True)
metal={'Wornredcopper':.57,'Elvenelectrum':.76,'TarnishedDwemerbrass':.58,'Brasscutedges':.73,'Silverfiligree':.76,'Veingold':.62,'Deepbronzepatina':.38}
profiles={}
for src in sorted(OLD.glob('*.dds')):
    name=src.stem
    if name in {'CoreTeal','CoreBlue','Flamewarmcore','Resinyellowgreen'}:
        if not dry:(out/src.name).write_bytes(src.read_bytes())
        continue
    base=np.median(np.array(Image.open(src).convert('RGB')),axis=(0,1)).astype('float32')
    r=np.random.default_rng(int.from_bytes(sha256(name.encode()).digest()[:8],'little'))
    big=noise(r,5,5)-.5;mid=noise(r,15,15)-.5;fine=noise(r,56,56)-.5
    fleck=noise(r,150,150)-.5
    if name=='Obsidianfinishediron':
        p=sat((.32-noise(r,54,54))*4.3)**1.7
        hammer=noise(r,10,11)-.5
        sc=scratches(r,35,.02,.72,.024)
        col=23*hammer+8*fine+5*fleck-11*p+14*sc
        h=.51*hammer+.095*fine-.21*p-.065*sc
        spec=.50+.14*hammer-.29*p+.07*sc
    elif name in metal:
        warp=noise(r,5,7)-.5
        grain=noise(r,8,153,x,y+.023*warp)-.5
        tarn=sat((.32-noise(r,10,10))*3.3)
        sc=scratches(r,30,.12,.44,.045)
        cf=16*big+9*mid+13*grain+5*fleck+15*sc
        col=cf-22*tarn
        h=.07*big+.095*grain+.035*fine-.065*tarn-.07*sc
        spec=metal[name]+.11*big+.09*grain-.31*tarn+.07*sc
    elif name in {'Oxbloodlacquer','Ivoryenamel','Lapisenamel'}:
        line=veins(r,21)*sat((noise(r,8,8)-.32)*1.7)
        sc=scratches(r,15,.5,1.9,.022)
        col=12*big+8*mid+5*fine-12*line-10*sc
        h=.15*big+.045*fine-.063*line-.021*sc
        spec=.56+.16*big-.20*line-.18*sc
    elif name=='Blackwoodandresin':
        u=x+.042*noise(r,4,7)+.018*noise(r,6,8); v=y+.043*noise(r,4,9)
        g=noise(r,91,5,u,v)-.5
        f=noise(r,151,11,u,v)-.5
        pore=sat((.29-noise(r,99,10,u,v))*4)
        col=12*big+32*g+13*f-8*pore
        h=.091*f+.19*g-.095*pore+.08*mid
        spec=.21+.10*g-.14*pore
    elif name=='Reedfiber':
        u=x+.013*noise(r,9,9)
        g=noise(r,143,6,u,y)-.5; f=noise(r,39,11,u,y)-.5
        col=19*big+27*g+14*f+8*fleck
        h=.095*g+.065*f+.042*fine
        spec=.16+.13*g+.07*f
    elif name=='Carvedgreenstone':
        vein=veins(r,8)*sat(.22+.72*noise(r,9,9))
        frac=noise(r,30,22)-.5
        col=33*big+11*mid+10*frac+17*vein
        h=.11*mid+.062*vein+.061*frac
        spec=.40+.16*big+.11*vein
    else: raise AssertionError(name)
    if name in metal:
        strength=.74+.32*float(S[name]['metal']); gloss=26+36*(1-float(S[name]['rough']))
    elif name=='Obsidianfinishediron': strength=.82;gloss=39
    elif name in {'Reedfiber','Blackwoodandresin'}:strength=.37;gloss=19
    else:strength=.67;gloss=47
    profiles[name]={"specularStrength":round(strength,2),"glossiness":round(gloss,1)}
    # Match approved palette; surface values are albedo only (no directional highlights baked in).
    if name in {'Obsidianfinishediron','Oxbloodlacquer','Lapisenamel','Blackwoodandresin'}:base+=5
    tint=np.asarray([1.1,1,.94]) if name in {'Wornredcopper','TarnishedDwemerbrass','Brasscutedges'} else np.ones(3)
    rgb=base+col[:,:,None]*tint
    dif=fmt(np.dstack((rgb, np.full_like(x,255))))
    # Height is periodic. 0.006 of tile width is subtle relief magnitude.
    dx=(np.roll(h,-1,axis=1)-np.roll(h,1,axis=1))*(N*.003)
    dy=(np.roll(h,-1,axis=0)-np.roll(h,1,axis=0))*(N*.003)
    normal=np.stack((-dx,-dy,np.ones_like(dx)),axis=2)
    normal/=np.linalg.norm(normal,axis=2,keepdims=True)
    nor=fmt(np.dstack((127.5+127.5*normal,255*sat(spec))))
    a,b=dds(dif),dds(nor,True)
    if not dry:
        (out/src.name).write_bytes(a)
        (out/(name+'_n.dds')).write_bytes(b)
    print(name, 'diffuse mean', np.array(dif)[:,:,:3].mean(axis=(0,1)).round(), 'norm alpha',nor.getchannel('A').getextrema())
if not dry:(out.parents[3]/'material_settings.json').write_text(json.dumps(profiles,indent=2)+'\n')
print(len(profiles),'panels ready; 4 solid diffuses preserved')
