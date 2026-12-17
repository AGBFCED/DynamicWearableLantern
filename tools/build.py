"""Run from an x64 Visual Studio 2022 Native Tools prompt."""
import subprocess
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
targets=sys.argv[1:] or ['se','ae']
if not set(targets)<= {'se','ae'}:raise SystemExit('Expected se and/or ae')
for rt in targets:
 def run(*args):
  subprocess.run(args,cwd=root,check=True)
 run('cmake','-S','.','-B',rt,'-G','Ninja','-DDWL_RUNTIME='+rt.upper(),'-DCMAKE_BUILD_TYPE=Release')
 # CommonLib uses __FILE__ in diagnostics. Compile source files and headers
 # with relative paths to keep local build paths out of release DLLs.
 target=root/rt
 lines=[]
 for line in (target/'build.ninja').read_text('utf8').splitlines(True):
  if line.startswith('  INCLUDES ='):
   line=line.replace(str(root)+'\\','..\\')
  if line.startswith('build ') and 'CXX_COMPILER__' in line:
   line=line.replace(str(root).replace(':','$:')+'\\','..\\')
  lines.append(line)
 (target/'release.ninja').write_text(''.join(lines),encoding='utf8',newline='\n')
 run('ninja','-C',rt,'-f','release.ninja','-j','5','DWL')
if len(set(targets))==2:run(sys.executable,'Tests/test_runtime.py')
