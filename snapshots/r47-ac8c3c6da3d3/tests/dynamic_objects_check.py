"""Focused C ABI object/callback and closure-lifetime checks after integration."""
from pathlib import Path
import subprocess,tempfile,os
ROOT=Path(__file__).resolve().parents[1]
def main():
 for arch in ['x64','x86']:
  with tempfile.TemporaryDirectory(prefix='objects-v2-',dir=ROOT/'.cache')as folder:
   work=Path(folder);dll=(work/'objects.dll').as_posix();exe=(work/'unused.exe').as_posix();file=work/'objects.verysh'
   file.write_text(f'''Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Class Counter (
 Public Field Int N
 Public Init ( Int X ) ( Assign Member N Self X )
 Public Def Int Next () ( Assign Member N Self + Member N Self 1 Return Member N Self )
 Public Def Func Reader () ( Return Lambda Int () ( Self ) ( Return Member N Self ) )
)
Def Counter Make ( Int X ) ( Return New Counter ( X ) )
Def Int Twice ( Int X ) ( Return * X 2 )
Var Int Start 0
Var Func G Lambda Int () ( Start ) ( Assign Start + Start 1 Return Start )
Var Any Unrelated ParseCode & "Break" & "unused.verysh"
Var Code Unit Code (
 Def Func GetClosure () ( Return G )
 Def Int Apply ( Func F ) ( Return Call Value F ( 5 ) )
 Export ( GetClosure Apply Make )
)
Var Artifact A Compile DLL Unit ( Output & "{dll}" Target {'X64'if arch=='x64'else'X86'} Capture ( Pair G G ) )
Var Module M LoadArtifact A
Var Func F Call From M GetClosure ()
Do Call EchoLine ( $ Call Value F () )
Do Call EchoLine ( $ Call Value F () )
Do Call EchoLine ( $ Call From M Apply ( Function Twice ) )
Var NativeObject C Call From M Make ( 10 )
Do Call EchoLine ( $ Call Member Next C () )
Do Call EchoLine ( $ Member N C )
Var Func Read Call Member Reader C ()
Do Call EchoLine ( $ Call Value Read () )
Var Long Window Call GetCW ()
Try ( Do Compile EXE Code ( Return 0 ) ( Output & "{exe}" Target {'X64'if arch=='x64'else'X86'} Capture ( Pair Window Window ) ) ) Catch Error E ( Do Call EchoLine ( & "resource rejected" ) )
Var Int Count 0
Var Func Fail Lambda Int () ( Count ) ( Assign Count + Count 1 If == Count 1 ( Throw & "once" ) () Return Count )
Try ( Do Call Value Fail () ) Catch Error E ()
Do Call EchoLine ( $ Call Value Fail () )
Def String TextOnly ( String Text ) ( Return @ Text )
Var Func TextFn Function TextOnly
Try ( Do Call Value TextFn ( 1 ) ) Catch Error E ( Do Call EchoLine ( & "string signature rejected" ) )
Var Code Own Code ( Var Int Start 50 Def Int OwnValue () ( Return Start ) Export ( OwnValue ) )
Var Artifact OwnBuilt Compile DLL Own ( Output & "{(work/'own.dll').as_posix()}" Target {'X64'if arch=='x64'else'X86'} )
Var Module OwnModule LoadArtifact OwnBuilt
Do Call EchoLine ( $ Call From OwnModule OwnValue () )
''',encoding='utf8')
   host=ROOT/f'.cache/cmake-{arch}/bin/vwtcc.exe';p=subprocess.run([str(host),str(file)],cwd=ROOT,capture_output=True,text=True,encoding='utf8',timeout=40);assert p.returncode==0 and not p.stderr,(arch,p.returncode,p.stdout,p.stderr);assert p.stdout=='1\n2\n10\n11\n11\n11\nresource rejected\n2\nstring signature rejected\n50\n',(arch,p.stdout);assert not Path(exe).exists()
   cpp=(ROOT/'generated/sample_cpp/module.verysh').as_posix();bridge=work/'foreign.verysh';bridge_dll=(work/'foreign.dll').as_posix()
   bridge.write_text(f'''Prefix
Do Call Load ( & "io" )
Import Cpp & "{cpp}"
Var Code Unit Code (
 Def NativeObject MakeCpp () ( Return Call From Cpp Counter_Create ( 10 ) )
 Def PythonObject MakePy () ( Return Native Python ( & "import" & "math" ) )
 Export ( MakeCpp MakePy )
)
Var Artifact Built Compile DLL Unit ( Output & "{bridge_dll}" Target {'X64'if arch=='x64'else'X86'} )
Var Module Lib LoadArtifact Built
Var NativeObject C Call From Lib MakeCpp ()
Do Call EchoLine ( $ Call Member Add C ( 5 ) )
Do Call EchoLine ( $ Call Member Get C () )
Var NativeObject P Call From Lib MakePy ()
Do Call EchoLine ( $ Call Member sqrt P ( 81 ) )
''',encoding='utf8')
   q=subprocess.run([str(host),str(bridge)],cwd=ROOT,capture_output=True,text=True,encoding='utf8',timeout=40);assert q.returncode==0 and q.stdout=='15\n15\n9\n' and not q.stderr,(arch,q.stdout,q.stderr)
   print(arch+': DLL function values, host callbacks, class/method/Self closures, native resource rejection and exception-persistent capture passed')
if __name__=='__main__':main()
