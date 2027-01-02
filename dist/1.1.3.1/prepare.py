"""Reproduce the hotfix from the approved 1.1.3.1 DLLs and the 1.1.3 release."""
from hashlib import sha256
from pathlib import Path
import shutil
import sys
import tempfile
from zipfile import ZipFile
from xml.etree import ElementTree as ET

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
BASE = ROOT / 'dist/1.1.3'
OUT = Path(sys.argv[1])
sys.path.insert(0, str(ROOT / 'tools'))
import package as pkg

# The Windows jobs built d5b52f1794b85b64b9be4da79ad765462932a2c5 in run 53305248306.
HASHES = {
    'se': '84bc9ab99b7f9017cf63c5d9199b97d34b4adc902dfe41bc5ed3b0d21d6ffc5d',
    'ae': '44664586af5839d96e082eca41a56f4f03809247b6cc2d03f9178e7120a5054c',
}
assert __debug__
assert sha256((BASE / 'SHA256.txt').read_bytes()).hexdigest() == 'b5a999535d04f94e7ad97d286a0d758a017bae82126581a8f45ebe93e2e56f35'
OUT.mkdir(parents=True, exist_ok=True)
patch = HERE / 'DWL_1.1.3.1_DLL_Update_SE-AE_MO2.zip'
assert sha256(patch.read_bytes()).hexdigest() == '7df72109aedbc192a2fa356e3989c4631efd9b74859044d95e2d67d4170d619b'
dlls = {}
with ZipFile(patch) as z, tempfile.TemporaryDirectory() as tmp:
    assert z.testzip() is None and len(z.namelist()) == 4
    assert ET.fromstring(z.read(pkg.INFO)).findtext('Version') == '1.1.3.1'
    groups = ET.fromstring(z.read(pkg.XML)).findall('installSteps/installStep/optionalFileGroups/group')
    assert len(groups) == 1 and groups[0].get('type') == 'SelectExactlyOne'
    choices = groups[0].findall('plugins/plugin')
    assert len(choices) == 2
    pkg.ROOT = Path(tmp)
    for rt, choice in zip(pkg.RUNTIMES, choices):
        assert choice.get('name') == pkg.RUNTIMES[rt][0]
        folder, = choice.findall('files/folder')
        assert folder.get('destination') == '' and folder.get('source') == 'Runtime/' + rt.upper()
        blob = z.read(folder.get('source') + '/' + pkg.DLL)
        assert sha256(blob).hexdigest() == HASHES[rt]
        (pkg.ROOT / rt).mkdir()
        (pkg.ROOT / rt / 'DWL.dll').write_bytes(blob)
        dlls[rt] = pkg.checked_dll(rt)
pkg.ROOT = ROOT
shutil.copyfile(patch, OUT / patch.name)
for entry in (BASE / 'SHA256.txt').read_text().splitlines():
    expected, name = entry.split()
    source = BASE / name
    target = OUT / name.replace('_1.1.3_', '_1.1.3.1_')
    assert sha256(source.read_bytes()).hexdigest() == expected
    if '_Skin_' in name:
        shutil.copyfile(source, target)
        continue
    if '_DLL_Update_' in name:
        continue
    with ZipFile(source) as z:
        old = {k: z.read(k) for k in z.namelist()}
    files = old.copy()
    info, config = (ET.fromstring(old[k]) for k in (pkg.INFO, pkg.XML))
    assert info.findtext('Version') == '1.1.3'
    info.find('Version').text = '1.1.3.1'
    for node in (info.find('Name'), config.find('moduleName')):
        node.text = node.text.replace('Lantern 1.1.3', 'Lantern 1.1.3.1')
    files[pkg.INFO] = pkg.xml(info)
    files[pkg.XML] = pkg.xml(config)
    for rt, dll in dlls.items():
        files['Runtime/' + rt.upper() + '/' + pkg.DLL] = dll
    for lang in ('ko', 'en'):
        files[f'Language/{lang}/DWL_Readme.txt'] = pkg.data((ROOT / f'docs/Readme_{lang.upper()}.txt').read_text('utf8'))
    assert files.keys() == old.keys()
    pkg.save(target, files)
    pkg.test(target, dlls, old, '_Update_' in name)
zips = sorted(OUT.glob('*.zip'))
assert len(zips) == 5
(OUT / 'SHA256.txt').write_text(''.join(sha256(p.read_bytes()).hexdigest() + '  ' + p.name + '\n' for p in zips))
