"""Windows x64. Probe the actual exports without entering Skyrim."""
import ctypes as c
import sys
from pathlib import Path
class Query(c.Structure):
 _fields_=[('skse',c.c_uint32),('runtime',c.c_uint32),('editorVersion',c.c_uint32),('editor',c.c_uint32),('api',c.c_void_p*4)]
class Info(c.Structure):
 _fields_=[('info',c.c_uint32),('name',c.c_char_p),('version',c.c_uint32)]
targets=sys.argv[1:] or ['se','ae']
assert __debug__ and set(targets)<= {'se','ae'}
for rt,target in [('se',0x01050610),('ae',0x01064920)]:
 if rt not in targets:continue
 dll=c.WinDLL(str(Path(__file__).resolve().parents[1]/rt/'DWL.dll'))
 query=dll.SKSEPlugin_Query
 query.argtypes=[c.POINTER(Query),c.POINTER(Info)]
 query.restype=c.c_bool
 start=dll.SKSEPlugin_Load
 start.argtypes=[c.POINTER(Query)]
 start.restype=c.c_bool
 assert not start(None)
 info=Info()
 for runtime in (0x01050610,0x01064920,0x01062800,0x010649b1,0x01064921,0x01070680,0x010400f0,0):
  for editor in (0,1):
   q=Query(0,runtime,0,editor)
   match=runtime==target and not editor
   assert query(c.byref(q),c.byref(info))==match,(rt,runtime,editor)
   assert info.info==1 and info.name==b'DWL' and info.version==0x01010020
   if not match:assert not start(c.byref(q))
 print('PASS',rt,'matching query accepted, wrong runtime, editor and null load rejected')
