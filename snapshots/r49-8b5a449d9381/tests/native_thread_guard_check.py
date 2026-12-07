"""A native region must retain module thread ownership checks for IO."""
import ctypes as C,json,os,subprocess,tempfile,threading
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class Value(C.Structure):_fields_=[('abi',C.c_uint32),('tag',C.c_uint32),('integer',C.c_int64),('number',C.c_double),('data',C.c_void_p),('size',C.c_size_t),('handle',C.c_void_p)]
class Error(C.Structure):_fields_=[('message',C.c_void_p),('size',C.c_size_t)]
Invoke=C.CFUNCTYPE(C.c_int,C.c_char_p,C.POINTER(Value),C.c_size_t,C.POINTER(Value),C.POINTER(Error))
Release=C.CFUNCTYPE(None,C.POINTER(Value))
class Library(C.Structure):_fields_=[('abi',C.c_uint32),('bits',C.c_uint32),('metadata',C.c_char_p),('invoke',Invoke),('release',Release),('set_host',C.c_void_p)]
def main():
 host=ROOT/'.cache/cmake-x64/bin/vwtcc.exe'
 with tempfile.TemporaryDirectory(dir=ROOT/'.cache',prefix='native-thread-')as folder:
  work=Path(folder);dll=work/'thread.dll';source=work/'build.verysh'
  source.write_text('''Prefix
Var Code Unit Code (
 Do Call Load ( & "io" )
 Def Int Work () ( For Int I From 0 To 4 ( Nop ) Do Call EchoLine ( & "owner only" ) Return 7 )
 Def Int Entry () ( Return Call Work () )
 Export ( Entry )
)
Var Artifact Built Compile DLL Unit ( Output & "'''+dll.as_posix()+'''" Target X64 )
''',encoding='utf8')
  r=subprocess.run([host,source],env=dict(os.environ,VERYSH_LIBRARY_DIR=str(host.parent/'lib')),capture_output=True,encoding='utf8',timeout=30);assert r.returncode==0,(r.stdout,r.stderr)
  library=C.CDLL(str(dll));library.vsh_library_init_v2.restype=C.POINTER(Library);api=library.vsh_library_init_v2();assert api
  result=[]
  def invoke():
   out=Value();error=Error();code=api.contents.invoke(b'Entry',None,0,C.byref(out),C.byref(error));result.append((code,C.string_at(error.message,error.size).decode('utf8')if code else ''));api.contents.release(C.byref(out))
  thread=threading.Thread(target=invoke);thread.start();thread.join(20);assert not thread.is_alive()
  assert result and result[0][0]!=0 and 'main thread' in result[0][1],result
  library.vsh_library_close_v2()
  kernel=C.WinDLL('kernel32');kernel.FreeLibrary.argtypes=[C.c_void_p];kernel.FreeLibrary.restype=C.c_int;assert kernel.FreeLibrary(library._handle)
 print('Foreign module thread retains the console ownership check')
if __name__=='__main__':main()
