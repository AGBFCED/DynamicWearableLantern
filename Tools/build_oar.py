"""Stage nine OAR replacements and one non-persistent DWL selector record."""
from pathlib import Path
import json,sys,shutil,struct
from lantern_audio import P,U,Z,records,rec,grp
s=Path(sys.argv[1])
esp=s/'DynamicWearableLantern.esp'
old=esp.read_bytes(); header,groups=records(old)
preserved=[(tag,part) for tag,part in groups if tag!=b'GLOB']
assert {t for t,_ in preserved}=={b'ARMO',b'ARMA',b'MISC',b'COBJ',b'SNDR',b'SOPM'}
form=0x01000811
selector=rec(b'GLOB',form,[(b'EDID',Z('DWL_OARAction')), (b'FNAM',b'f'), (b'FLTV',P('f',0.0))])
head=rec(b'TES4',0,[(k,P('fII',1.70,15,0x812) if k==b'HEDR' else v) for k,v in header])
new=head+b''.join(part for _,part in preserved)+grp(b'GLOB',selector)
for k,v in preserved:assert dict(records(new)[1])[k]==v
esp.write_bytes(new)
base=s/'meshes'/'actors'/'character'/'animations'
oar=base/'OpenAnimationReplacer'/'DynamicWearableLantern'
oar.mkdir(parents=True,exist_ok=True)
(oar/'config.json').write_text(json.dumps({"name":"Dynamic Wearable Lantern","author":"Hantoosa","description":"DWL player-only arm-only action poses; no behavior patcher."},indent=2)+'\n')
mapping=[]
for p,(position,suffix) in enumerate((('BackRight',''),('FrontRight','_fr'),('FrontLeft','_fl'))):
    for a,(action,asset) in enumerate((('Equip','equip'),('On','lantern_on'),('Off','lantern_off'))):
        idx=1+p*3+a; folder=oar/f'{idx:02d}_{position}_{action}'
        folder.mkdir(exist_ok=True)
        config={"name":f"DWL {position} {action}", "description":"Active only during this DWL action on the player.",
                "priority":1999700000+idx,"ignoreDontConvertAnnotationsToTriggersFlag":True,
                "conditions":[{"condition":"IsForm","requiredVersion":"1.0.0",
                               "Form":{"pluginName":"Skyrim.esm","formID":"14"}},
                              {"condition":"CompareValues","requiredVersion":"1.0.0",
                               "Value A":{"form":{"pluginName":"DynamicWearableLantern.esp","formID":"811"}},
                               "Comparison":"==","Value B":{"value":idx}}]}
        (folder/'config.json').write_text(json.dumps(config,indent=2)+'\n')
        data=(base/'DWL'/f'dwl_{asset}{suffix}.hkx').read_bytes()
        assert data[:8]==bytes.fromhex('57e0e05710c0c010') and data[16]==8
        if action!='Equip':assert f'OAR.DWL_Lantern{action}Cue'.encode() in data
        (folder/'OffsetCarryBucket.hkx').write_bytes(data)
        mapping.append({"id":idx,"position":position,"action":action,"file":folder.name+"/OffsetCarryBucket.hkx"})
shutil.rmtree(base/'DWL')
(s/'DWL_OAR_검증.json').write_text(json.dumps({"hostEvent":"OffsetCarryBucketStart","hostExplicitExit":"OffsetStop",
    "selector":"0x811~DynamicWearableLantern.esp","onlyReference":"0x14~Skyrim.esm","variants":mapping},indent=2)+'\n')
print('PASS nine mutually-exclusive guarded OAR replacements + untouched prior ESP groups.')
