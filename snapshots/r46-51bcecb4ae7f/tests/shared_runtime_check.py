"""Focused parity contract: identical sources/expectations for every host/backend."""
from pathlib import Path
import argparse,json,os,subprocess,sys,tempfile
ROOT=Path(__file__).resolve().parents[1]
CORE='''Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Import Actors & "actors.verysh"
Import Sys & "system"
Import Py & "python"
Var Int @ Grid [ 2 , 3 ]
Assign Grid [ 1 , 2 ] 7
Do Call Require ( == Grid [ 1 , 2 ] 7 & "array" )
Var From Actors Tank Tank New From Actors Tank ( 10 20 )
Var From Actors Actor BaseRef Tank
Def String GetName ( From Actors Actor Item ) ( Return Call Member Name Item () )
Do Call Require ( Call TextEqual ( Call GetName ( BaseRef ) & "Tank" ) & "virtual dispatch" )
Do Call Member Move Tank ( 4 -2 )
Var From Actors Vec2 Position Call Member GetPosition BaseRef ()
Assign Member X Position 999
Do Call Require ( == Member X Call Member GetPosition Tank () 14 & "struct copy" )
Try ( Do Member Health Tank ) Catch Error E ( Do Call EchoLine ( & "private denied" ) )
Try ( Do Grid [ 2 , 0 ] ) Catch Error E ( Do Call EchoLine ( & "bounds denied" ) )
Def Func Factory ( Int Offset ) (
 Return Lambda Int ( Int X ) ( Offset ) ( Assign Offset + Offset 1 Return + X Offset )
)
Var Func F Call Factory ( 10 )
Var List Functions List ( F )
Do Call Require ( == Call Value ListGet Functions 0 ( 5 ) 16 & "closure lifetime" )
Do Call Require ( == Call Value F ( 5 ) 17 & "shared closure environment" )
Var Func Work Lambda String ( String Text ) ( F ) ( Return $ Call Value F ( 1 ) )
Var Int Worker Call ThreadStart ( Work & "worker" )
Do Call ThreadJoin ( Worker -1 )
Do Call Require ( Call TextEqual ( Call ThreadResult ( Worker ) & "14" ) & "thread snapshot" )
Do Call Require ( == Call Value F ( 1 ) 14 & "isolated worker capture" )
Var Int Queue Call QueueCreate ( 2 )
Do Call QueuePush ( Queue & "中文😀" )
Var String Message & ""
Do Call Require ( Call QueuePop ( Queue Message 0 ) & "queue" )
Do Call Require ( Call TextEqual ( @ Message & "中文😀" ) & "queue Unicode" )
Do Call QueueRelease ( Queue )
Var Int Total 0
For Int I From 0 To 4 ( If == I 2 ( Gap ) () Assign Total + Total I )
Do Call Require ( == Total 4 & "For/Gap" )
While True ( Break )
Var Map Data Map ( Pair & "a" 3 Pair & "b" 4 )
ForEach ( K V ) Data ( Assign Total + Total V )
Do Call Require ( == Total 11 & "ForEach" )
Try ( Do MapGet Data & "missing" ) Catch Error E ( Do Call EchoLine ( & "map denied" ) )
Try ( Do Call Value F () ) Catch Error E ( Do Call EchoLine ( & "signature denied" ) )
Def Int Fail () ( Scope ( Throw & "nested" ) Return 0 )
Try ( Do Call Fail () ) Catch Error E ( Do Call Require ( Call TextEqual ( Member Message E & "nested" ) & "exception unwind" ) )
Do Call Require ( == + 9007199254740993 2 9007199254740995 & "Long precision" )
Do Call Require ( == / 5 2 2 & "Int division" )
Do Call From From Py Json Loads ( & "{}" )
Do Call From Sys SetEnv ( & "VERYSH_SHARED_TEST" & "中文😀" )
Do Call Require ( Call TextEqual ( Native Python ( & "invoke_path" & "os" List ( & "getenv" ) List ( & "VERYSH_SHARED_TEST" ) Map () ) & "中文😀" ) & "environment bridge" )
Do Call From Sys UnsetEnv ( & "VERYSH_SHARED_TEST" )
Do Call EchoLine ( & "core passed" )
'''
EXPORT='''Prefix
Do Call Load ( & "io" )
Var Int Offset 41
Var List Ring List ()
Do ListPush Ring Ring
Var Int Count 0
Var Func Next Lambda Int () ( Count ) ( Assign Count + Count 1 Return Count )
Def Int Twice ( Int X ) ( Return * X 2 )
Var Code Unit Code (
 Def Int Value () ( Return Offset )
 Def Bool Cycle () ( Return == ListGet Ring 0 Ring )
 Def Func Counter () ( Return Next )
 Def String Read () ( Return Call ReadLine () )
 Def Int Apply ( Func F ) ( Return Call Value F ( 21 ) )
 Export ( Value Cycle Counter Apply Read )
)
Var Artifact Built Compile DLL Unit ( Output & "state.dll" Capture ( Pair Offset Offset Pair Ring Ring Pair Next Next ) )
Var Artifact First Compile DLL Unit ( Output & "named-library.so" Capture ( Pair Offset Offset Pair Ring Ring Pair Next Next ) )
Var Artifact Again Compile DLL Unit ( Output & "named-library.so" Capture ( Pair Offset Offset Pair Ring Ring Pair Next Next ) )
Var Module Named LoadArtifact Again
Do Call Require ( == Call From Named Value () 41 & "explicit output path" )
Assign Offset 99
Var Module M LoadArtifact Built
Do Call Require ( Call TextEqual ( Call From M Read () & "first" ) & "DLL input" )
Do Call Require ( Call TextEqual ( Call ReadLine () & "second" ) & "shared input stream" )
Do Call Require ( == Call From M Value () 41 & "snapshot" )
Do Call Require ( Call From M Cycle () & "cyclic graph" )
Var Func C Call From M Counter ()
Do Call Require ( == Call Value C () 1 & "returned closure" )
Do Call Require ( == Call Value C () 2 & "closure state" )
Do Call Require ( == Call From M Apply ( Function Twice ) 42 & "ABI callback" )
Var Artifact Exe Compile EXE Code ( Def Int Main () ( Do Call EchoLine ( & "standalone" ) Return 7 ) ) ( Output & "standalone.exe" )
Var PythonObject Resource Native Python ( & "import" & "math" )
Try ( Do Compile DLL Code ( Return Resource ) ( Output & "invalid.dll" Capture ( Pair Resource Resource ) ) ) Catch Error E ( Do Call EchoLine ( & "resource denied" ) )
Do Native Python ( & "release" Resource )
Do Call EchoLine ( & "export passed" )
'''
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--host',type=Path,required=True);ap.add_argument('--backend',choices=['ir','jit'],default='ir');ap.add_argument('--report',type=Path);ap.add_argument('--export-only',action='store_true');args=ap.parse_args();host=args.host.resolve()
    env=dict(os.environ,VERYSH_MODULE_DIR=str(ROOT/'modules'),VERYSH_LIBRARY_DIR=str(host.parent/'lib'),VERYSH_COMPILER=str(host),VERYSH_PYTHON=sys.executable,VERYSH_BACKEND=args.backend)
    results={}
    with tempfile.TemporaryDirectory(prefix='verysh-shared-') as folder:
        work=Path(folder);(work/'actors.verysh').write_bytes((ROOT/'samples/modules/actors.verysh').read_bytes())
        def run(file,expected,code=0,input=None):
            r=subprocess.run([str(host),str(file)],input=input,cwd=work,env=env,capture_output=True,text=True,encoding='utf8',timeout=60)
            assert r.returncode==code and r.stdout==expected and not r.stderr,(args.backend,str(file),r.returncode,r.stdout,r.stderr)
            return r.stdout
        for name,source,expected in [('core',CORE,'private denied\nbounds denied\nmap denied\nsignature denied\ncore passed\n'),('export',EXPORT,'resource denied\nexport passed\n')]:
            if args.export_only and name!='export':continue
            file=work/(name+'.verysh');file.write_text(source,encoding='utf8');results[name]=run(file,expected,input='first\nsecond\n' if name=='export' else None)
        assert not (work/'invalid.dll').exists()
        standalone=subprocess.run([str(work/'standalone.exe')],cwd=work,env=env,capture_output=True,text=True,encoding='utf8',timeout=30)
        assert standalone.returncode==7 and standalone.stdout=='standalone\n' and not standalone.stderr,(standalone.returncode,standalone.stdout,standalone.stderr)
        results['standalone']=standalone.stdout
        if not args.export_only:results['cpp']=run(ROOT/'samples/cpp_bindings.verysh','15\n25\nList ( 2 4 6 )\n42\n')
        # The exact same REPL owns and redefines the function slot on every OS.
        repl='Def Int Add ( Int X ) ( Return + X 1 )\nVar Func Saved Function Add\nDef Int Add ( Int X ) ( Return + X 2 )\nCall Value Saved ( 3 )\n:quit\n'
        if not args.export_only:results['repl']=run('--repl','5\n',input=repl)
    if args.report:args.report.write_text(json.dumps(results,ensure_ascii=False,indent=2),encoding='utf8')
    if args.export_only:print(f'{host.name}: dynamic exports and explicit output-path replacement passed.');return
    print(f'{host.name} / {args.backend}: arrays, module types, inheritance/private access, closures, loops, errors, Long, threads/queues, Python, cyclic capture, dynamic library/callback, standalone EXE, C++ binding and REPL passed.')
if __name__=='__main__':main()
