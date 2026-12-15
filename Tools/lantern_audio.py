"""Synthesize distinct original DWL action cues and add valid Skyrim SNDR records."""
from pathlib import Path
from array import array
import math, random, struct, wave

P=lambda f,*v:struct.pack('<'+f,*v)
U=lambda f,b,p=0:struct.unpack_from('<'+f,b,p)
Z=lambda s:s.encode('ascii')+b'\0'
rate=44100
cues=(('ignite',390,0x0100080E),('snuff',365,0x0100080F))

def synthesis(name,length):
    n=round(rate*length/1000)
    rng=random.Random(4858 if name=='ignite' else 7302)
    raw=[];sm=hh=0.0
    for i in range(n):
        t=i/rate; rnd=rng.uniform(-1.0,1.0)
        sm+=0.18*(rnd-sm);hh+=0.045*(rnd-hh)
        def tap(begin,decay,weight,freq):
            dt=t-begin
            if dt<0:return 0.0
            env=math.exp(-dt/decay)*(1.0-math.exp(-dt/0.0008))
            return env*weight*(0.55*(rnd-hh)+0.31*math.sin(math.tau*freq*dt)+0.14*math.sin(math.tau*freq*1.88*dt))
        if name=='ignite':
            v=tap(.037,.027,.45,1480)+tap(.255,.034,.36,2260)
            dt=t-.290
            if dt>0:v+=0.29*sm*min(1,dt/.006)*math.exp(-dt/.028)
        else:
            v=tap(.049,.031,.24,880)+tap(.251,.028,.50,680)+tap(.265,.043,.12,390)
            dt=t-.271
            if dt>0:v+=0.26*(sm-hh)*min(1,dt/.004)*math.exp(-dt/.037)
        tail=min(1,(n-i-1)/(rate*.014))
        raw.append(v*tail)
    peak=max(map(abs,raw))
    return array('h',(round(x/peak*0.62*32767) for x in raw))

def records(data):
    t,ln=U('4sI',data)
    if t!=b'TES4':raise ValueError(t)
    end=24+ln;fields=[]
    pos=24
    while pos<end:
        k,n=U('4sH',data,pos);pos+=6
        fields.append((k,data[pos:pos+n]));pos+=n
    groups=[];pos=end
    while pos<len(data):
        sig,n,tag,ty=U('4sI4si',data,pos); assert sig==b'GRUP' and ty==0 and n>=24 and pos+n<=len(data)
        groups.append((tag,data[pos:pos+n]));pos+=n
    return fields,groups

def rec(typ,fid,fields):
    data=b''.join(key+P('H',len(val))+val for key,val in fields)
    return typ+P('IIIIHH',len(data),0,fid,0,44,0)+data

def grp(typ,data):
    return b'GRUP'+P('I4siHHI',24+len(data),typ,0,0,0,0)+data

def add_records(old):
    header,groups=records(old)
    kept=[(t,d) for t,d in groups if t not in (b'SNDR',b'SOPM')]
    assert [v for k,v in header if k==b'MAST']==[Z('Skyrim.esm')]
    assert {t for t,d in kept}=={b'ARMO',b'ARMA',b'MISC',b'COBJ'}
    sopm=0x01000810
    sounds=[]
    for name,ms,fid in cues:
        sounds.append(rec(b'SNDR',fid,[(b'EDID',Z('DWL_Sound_'+name)),(b'CNAM',P('I',0x1EEF540A)),
            (b'ANAM',Z(r'fx\DWL'+'\\'+name+'.wav')),(b'ONAM',P('I',sopm)),(b'LNAM',P('I',0)),(b'BNAM',P('bbBBH',0,0,128,0,0))]))
    model=rec(b'SOPM',sopm,[(b'EDID',Z('DWL_SoundOutput')),(b'NAM1',P('BBBB',1,0,0,8)),(b'MNAM',P('I',0)),
        (b'ANAM',P('IffBBBBBBBB',0,20.0,1000.0,100,82,60,32,0,0,0,0))])
    head=rec(b'TES4',0,[(k,P('fII',1.70,13,0x811) if k==b'HEDR' else v) for k,v in header])
    return head+b''.join(x for _,x in kept)+grp(b'SNDR',b''.join(sounds))+grp(b'SOPM',model)

if __name__=='__main__':
    staging=Path(__file__).resolve().parents[1]/'staging'
    folder=staging/'sound'/'fx'/'DWL';folder.mkdir(parents=True,exist_ok=True)
    esp=staging/'DynamicWearableLantern.esp'
    old=esp.read_bytes();out=add_records(old);assert add_records(out)==out
    before=dict(records(old)[1]);after=dict(records(out)[1])
    assert all(after[k]==before[k] for k in (b'ARMO',b'ARMA',b'MISC',b'COBJ'))
    esp.write_bytes(out)
    for name,duration,fid in cues:
        wav=folder/(name+'.wav')
        with wave.open(str(wav),'wb') as f:
            f.setparams((1,2,rate,0,'NONE','not compressed'));f.writeframes(synthesis(name,duration).tobytes())
        with wave.open(str(wav),'rb') as f:
            assert f.getframerate()==rate and f.getsampwidth()==2 and f.getnchannels()==1
            assert f.getnframes()==round(rate*duration/1000)
            data=array('h');data.frombytes(f.readframes(f.getnframes()))
            assert data[0]==data[-1]==0 and 18000<max(abs(i) for i in data)<22000
    print('PASS: two original mono cues, exact timing, idempotent sound forms, prior game records preserved.')
