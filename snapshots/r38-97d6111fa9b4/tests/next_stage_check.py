"""Necessary focused checks for the new native backend and dynamic language values."""
from pathlib import Path
import os,subprocess,tempfile,json,sys
ROOT=Path(__file__).resolve().parents[1]
def invoke(host,source,folder,name='case'):
 file=folder/(name+'.verysh');file.write_text(source,encoding='utf8');p=subprocess.run([str(host),str(file)],cwd=ROOT,capture_output=True,text=True,encoding='utf8',timeout=40)
 assert p.returncode==0,(host,p.returncode,p.stdout,p.stderr);assert not p.stderr,p.stderr;return p.stdout.replace('\r\n','\n')
def main():
 for arch in ['x64','x86']:
  host=ROOT/f'.cache/cmake-{arch}/bin/vwtcc.exe'
  with tempfile.TemporaryDirectory(prefix='next-stage-',dir=ROOT/'.cache')as temp:
   folder=Path(temp)
   core='''Prefix
Do Call Load ( & "io" )
Def Func Factory ( Int Offset ) (
 Return Lambda Int ( Int X ) ( Offset ) ( Assign Offset + Offset 1 Return + X Offset )
)
Var Func F Call Factory ( 10 )
Do Call EchoLine ( $ Call Value F ( 5 ) )
Var List L List ( F )
Do Call EchoLine ( $ Call Value ListGet L 0 ( 5 ) )
Do Call EchoLine ( $ + 9007199254740993 2 )
Try ( Do Call Value F () ) Catch Error E ( Do Call EchoLine ( & "signature error" ) )
Try ( Do / 1 0 ) Catch Error E ( Do Call EchoLine ( & "caught" ) )
Var Func Work Lambda String ( String Text ) ( F ) ( Return $ Call Value F ( 1 ) )
Var Int Thread Call ThreadStart ( Work & "worker" )
Do Call ThreadJoin ( Thread -1 )
Do Call EchoLine ( Call ThreadResult ( Thread ) )
'''
   assert invoke(host,core,folder)=='16\n17\n9007199254740995\nsignature error\ncaught\n14\n'
   dll=(folder/'snapshot.dll').as_posix()
   dynamic=f'''Prefix
Do Call Load ( & "io" )
Var Int Offset 41
Var List Ring List ()
Do ListPush Ring Ring
Var Map Removed Map ( Pair & "drop" 1 Pair & "keep" 2 )
Do MapRemove Removed & "drop"
Var Code Unit Code (
 Def Int AddOffset ( Int X ) ( Return + X Offset )
 Def Bool Cycle () ( Return == ListGet Ring 0 Ring )
 Def Int LiveCount () ( Return MapSize Removed )
 Export ( AddOffset Cycle LiveCount )
)
Var Artifact Built Compile DLL Unit ( Output & "{dll}" Target {'X64'if arch=='x64'else'X86'} Capture ( Pair Offset Offset Pair Ring Ring Pair Removed Removed ) )
Assign Offset 99
Var Module M LoadArtifact Built
Do Call EchoLine ( $ Call From M AddOffset ( 1 ) )
Do Call EchoLine ( $ Call From M Cycle () )
Do Call EchoLine ( $ Call From M LiveCount () )
'''
   assert invoke(host,dynamic,folder,'snapshot')=='42\nTrue\n1\n'
   exe=(folder/'standalone.exe').as_posix()
   export=f'''Prefix
Var Code Unit Code ( Def Int Main () ( Return 7 ) )
Var Artifact A Compile EXE Unit ( Output & "{exe}" Target {'X64'if arch=='x64'else'X86'} )
'''
   invoke(host,export,folder,'exe');p=subprocess.run([exe],cwd=folder,capture_output=True,timeout=10);assert p.returncode==7,(p.returncode,p.stderr)
   invalid=f'''Prefix
Try ( Do Compile EXE ParseCode & "Break" & "bad.verysh" ( Output & "{(folder/'bad.exe').as_posix()}" Target {'X64'if arch=='x64'else'X86'} ) ) Catch Error E ( Do Call Require ( True & "diagnostic" ) )
'''
   invoke(host,invalid,folder,'invalid');assert not(folder/'bad.exe').exists()
   for sample,expect in [('cpp_bindings.verysh','15\n25\nList ( 2 4 6 )\n42\n'),('python_bindings.verysh','9\nTrue\n')]:
    p=subprocess.run([str(host),str(ROOT/'samples'/sample)],cwd=ROOT,capture_output=True,text=True,encoding='utf8',timeout=30);assert p.returncode==0 and not p.stderr,(sample,p.returncode,p.stderr);assert p.stdout.startswith(expect),(sample,p.stdout)
  print(arch+': closures, containers, Long, errors, threads, snapshot DLL, standalone EXE, rejection, C++ and Python passed')
 host=ROOT/'.cache/cmake-x64/bin/vwtcc.exe';p=subprocess.run([str(host),'--repl'],input='Def Int Work ( Int X ) ( Return + X 1 )\nVar Func F Function Work\nDef Int Work ( Int X ) ( Return + X 10 )\nCall Value F ( 2 )\n:quit\n',cwd=ROOT,capture_output=True,text=True,encoding='utf8');assert p.returncode==0 and p.stdout=='12\n' and not p.stderr,(p.stdout,p.stderr)
 print('REPL symbol replacement passed')
if __name__=='__main__':main()
