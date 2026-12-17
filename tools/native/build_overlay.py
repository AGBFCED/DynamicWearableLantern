"""Build a fresh MO2 overlay from the original 0.8.1 Height Fit Core."""
import argparse
from pathlib import Path
import hashlib
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED
from shutil import copyfile, copytree
import lantern
import verify

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--core', type=Path, required=True)
    parser.add_argument('--dll', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    if not __debug__:
        parser.error("Run without -O to enable mesh checks")
    if not (args.core / 'meshes/DWL/Held/Nordic/Held_ON.nif').is_file():
        parser.error("Provide the extracted Height Fit Core directory")
    if args.out.suffix.lower() != '.zip' or args.out.exists():
        parser.error("Choose an unused .zip output path")
    dll = args.dll.read_bytes()
    if not dll.startswith(b'MZ') or not all(x in dll for x in (
          b'SKSEPlugin_Load', b'SKSEPlugin_Query', b'SKSEPlugin_Version', b'DWL_Held_DisplayPivot')):
        parser.error("Provide the newly built DWL.dll with the native held pivot")
    if any(x in dll for x in (b'DWL-camera.csv', b'DWL-hinge-', b'Display_Swing.nif')):
        parser.error("Unexpected legacy DLL")
    with TemporaryDirectory() as tmp:
        stage = Path(tmp)
        lantern.build(args.core, stage)
        verify.check(args.core, stage)
        copyfile(args.dll, stage / 'SKSE/Plugins/DWL.dll')
        copyfile(Path(__file__).with_name('NOTICE.txt'), stage / 'DWL_Readme.txt')
        root = Path(__file__).resolve().parents[2]
        copytree(root / 'Amber/Interface', stage / 'Interface')
        for lang in ['KO', 'EN']:
            copyfile(root / f'HUD_{lang}.txt', stage / f'DWL_HUD_{lang}.txt')
        files = sorted(f for f in stage.rglob('*') if f.is_file())
        assert len(files) == 61
        args.out.parent.mkdir(parents=True, exist_ok=True)
        with ZipFile(args.out, 'x', compression=ZIP_DEFLATED, compresslevel=7) as z:
            for f in files:
                z.write(f, f.relative_to(stage).as_posix())
        with ZipFile(args.out) as z:
            assert z.testzip() is None
            for f in files:
                assert z.read(f.relative_to(stage).as_posix()) == f.read_bytes()
    print(hashlib.sha256(args.out.read_bytes()).hexdigest(), args.out)

if __name__ == '__main__':
    main()
