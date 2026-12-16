from pathlib import Path
from zipfile import ZipFile
from subprocess import run
donor='../d54-flame/input/meshes/chesko/_wl_wearabletorchbugmesh_held.nif'
base=Path('../d619-left/overlay/meshes/DWL')
with ZipFile('../d624-release/DWL_0.7.4_MO2.zip') as z:
    names=[n for n in z.namelist() if n.startswith('meshes/DWL/') and n.endswith('.nif') and 'World_OFF' not in n]
    assert len(names)==56
    for n in names:
        target=Path('mesh_from')/n
        if '/Held/' in n:
            family=target.parent.name; lit='ON' if target.stem.endswith('_ON') else 'OFF'
            orig=base/family/('BackRight_'+lit+'.nif')
            if family=='Imperial': orig=base/('DWL_Lantern_BackRight_'+('ON_MaterialTest' if lit=='ON' else 'OFF')+'.nif')
            run(['./held',orig,donor,target,family,lit],check=True)
        else:
            target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(z.read(n))
        run(['./nofade',target,Path('overlay')/n],check=True)
print('PASS 56 worn meshes, excluding 7 world meshes')
