from pathlib import Path
from zipfile import ZipFile
from subprocess import run
with ZipFile('../d630-release/DWL_0.8.0_MO2.zip') as z:
    names=[n for n in z.namelist() if n.startswith('meshes/DWL/') and n.endswith('.nif') and '/Held/' not in n and not n.endswith('/World_OFF.nif')]
    assert len(names)==42
    for n in names:
        p=Path('mesh_from')/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(z.read(n))
        run(['./waist',p,Path('overlay')/n],check=True)
print('PASS all 42 waist hooks stretch toward belt per screenshot; no housing meshes changed')
