"""Targeted list syntax, control flow and native EXE/DLL checks."""
from pathlib import Path
import os,shutil,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
HOST=Path(os.environ.get('VERYSH_TEST_HOST',str(ROOT/'.cache/cmake-x64/bin/vwtcc.exe'))).resolve()
def run(*args):return subprocess.run(list(map(str,args)),cwd=ROOT,capture_output=True,timeout=15)
def good(p,expected):
    assert p.returncode==0 and not p.stderr,(p.returncode,p.stdout,p.stderr)
    assert p.stdout.replace(b'\r\n',b'\n')==expected,(p.stdout,expected)
def main():
    source='''Prefix
Do Call Load ( & "io" )
Def Int Find () (
    For Int I From 0 To 10 (
        Scope ( If == I 3 ( Return I ) () )
    )
    Return -1
)
Var Int I 99
Var Int Total 0
For Int I From 0 To 6 (
    If == I 1 ( Gap ) ()
    If == I 4 ( Break ) ()
    Assign Total + Total I
)
( Assign Total + Total Call Find () )
For Int J From 3 To 0 Step -1 ( Assign Total + Total J )
While True ( Assign Total + Total 1 Break )
Do Call EchoLine ( + $ Total + & ":" $ I )
'''
    with tempfile.TemporaryDirectory(prefix='lists-',dir=ROOT/'.cache') as folder:
        work=Path(folder);script=work/'flow.verysh';script.write_text(source,encoding='utf8')
        good(run(HOST,script),b'15:99\n')
        script.write_text(source.replace('Prefix\n','Prefix\nCompile True\n',1),encoding='utf8')
        compiled=run(HOST,'--compile-only',script);assert compiled.returncode==0,(compiled.stdout,compiled.stderr)
        good(run(script.with_suffix('.exe')),b'15:99\n')
        actors=(ROOT/'samples/modules/actors.verysh').as_posix()
        script.write_text('Prefix\nDo Call Load ( & "io" )\nImport Actors & "'+actors+'"\nVar From Actors Tank T New From Actors Tank ( 1 2 )\nDo Call Member Move T ( 3 0 )\nDo Call EchoLine ( + Call Member Name T () $ Member X Call Member GetPosition T () )\n',encoding='utf8')
        good(run(HOST,script),b'Tank4\n')
        library=work/'listlib.verysh'
        library.write_text('Prefix\nLibrary & "listlib"\nDocument Library & "List library"\nVar Map Totals Map ( Pair & "total" 0 )\nDef Int Add ( Int N ) ( Do MapSet Totals & "total" + MapGet Totals & "total" N Return MapGet Totals & "total" )\nDef Int Fail () ( ForEach ( Item ) List ( 1 ) ( Throw & "dll failure" ) Return 0 )\nExport ( Fail )\nDocument Add & "Accumulate N"\nExport ( Add )\n',encoding='utf8')
        p=run(HOST,'--dll',library);assert p.returncode==0,(p.stdout,p.stderr)
        local=ROOT/'lib'/('list-check-'+str(os.getpid())+'.dll');shutil.copyfile(library.with_suffix('.dll'),local)
        try:
            script.write_text('Prefix\nDo Call Load ( & "io" )\nDo Call Load ( & "'+local.stem+'" )\nTry ( Do Call Fail () ) Catch Error E ( Nop )\nDo Call EchoLine ( $ Call Add ( 2 ) )\nDo Call EchoLine ( $ Call Add ( 3 ) )\n',encoding='utf8')
            good(run(HOST,script),b'2\n5\n')
        finally:local.unlink(missing_ok=True)
        (work/'a.verysh').write_text('Prefix\nVar Int Count 0\nDef Int Next () ( Assign Count + Count 1 Return Count )\nDef Int Fail () ( Return / 1 0 )\nDef Int Leak () ( Return RootOnly )\nExport ( Next Fail Leak )\n',encoding='utf8')
        (work/'b.verysh').write_text('Prefix\nVar Int Count 0\nDef Int Next () ( Assign Count + Count 10 Return Count )\nExport ( Next )\n',encoding='utf8')
        features="""Prefix
Do Call Load ( & "io" )
Var Int RootOnly 42
Import A & "a.verysh"
Do Call EchoLine ( $ Call From A Next () )
Import Again & "a.verysh"
Do Call EchoLine ( $ Call From Again Next () )
Import B & "b.verysh"
Do Call EchoLine ( $ Call From B Next () )
Var List Items List ( 1 2 3 )
Var Int Total 0
ForEach ( Index Item ) Items (
    Assign Total + Total Item
    Do ListPush Items 9
)
Do Call Require ( && == Total 6 == ListSize Items 6 & "snapshot traversal" )
Var Map Scores Map ( Pair & "a" 4 Pair & "b" 5 )
ForEach ( K V ) Scores ( Assign Total + Total V Do MapSet Scores & "new" 7 )
Do Call Require ( && == Total 15 == MapSize Scores 3 & "map traversal" )
Do MapSet Scores & "a" 8
Do Call Require ( && MapHas Scores & "a" == MapGet Scores & "a" 8 & "map update" )
Do MapRemove Scores & "new"
Do MapRemove Scores & "a"
Do MapSet Scores & "a" 9
Var String KeyOrder & ""
ForEach ( K V ) Scores ( Assign KeyOrder + KeyOrder K )
Do Call Require ( Call TextEqual ( @ KeyOrder & "ba" ) & "Map remove/reinsert order" )
Do Call Require ( == MapSize Scores 2 & "Map live size" )
Def Int Fact ( Int N ) ( If <= N 1 ( Return 1 ) () Return * N Call Fact ( - N 1 ) )
Do Call Require ( == Call Fact ( 6 ) 720 & "recursive fallback" )
Do ListSet Items 0 10
Do Call Require ( && == ListGet Items 0 10 == ListPop Items 9 & "list operations" )
Def Int Early () (
    ForEach ( Item ) List ( 1 2 3 ) (
        Try ( If == Item 2 ( Return Item ) () ) Catch Error E ( Throw E )
    )
    Return 0
)
Do Call Require ( == Call Early () 2 & "return across traversal and try" )
Try ( Do Call From A Fail () ) Catch Error E (
    Do Call Require ( > Call TextLength ( Member Trace E ) 10 & "call stack missing" )
    Do Call EchoLine ( Member Message E )
)
Try ( Do Call From A Leak () ) Catch Error E ( Do Call EchoLine ( Member Message E ) )
Try ( Do MapGet Scores & "missing" ) Catch Error E ( Do Call EchoLine ( Member Message E ) )
Try (
    Try ( Throw Error & "manual" ) Catch Error Inner ( Throw Inner )
) Catch Error Outer ( Do Call EchoLine ( Member Message Outer ) )
Do Call EchoLine ( & "features-ok" )
"""
        expected=b'1\n2\n10\nDivision by zero\nUnknown module value: RootOnly\nMissing Map key: missing\nmanual\nfeatures-ok\n'
        script.write_text(features,encoding='utf8');good(run(HOST,script),expected)
        script.write_text(features.replace('Prefix\n','Prefix\nCompile True\n',1),encoding='utf8')
        p=run(HOST,'--compile-only',script);assert p.returncode==0,(p.stdout,p.stderr)
        good(run(script.with_suffix('.exe')),expected)
        script.write_text('Prefix\nImport A & "a.verysh"\nDo Call From A Count ()\n',encoding='utf8')
        p=run(HOST,script);assert p.returncode!=0 and b'does not export Count' in p.stderr,(p.stdout,p.stderr)
        for name,old in [('line','- Load ( & "io" )'),('def','Prefix\nDef Int F EndDef Return 1'),('sequence','Prefix\n=-= Nop Nop'),('implicit','Prefix\nDo EchoLine ( & "old" )'),('import','Prefix\nImport & "a.verysh"'),('export','Prefix\nExport Add')]:
            script.write_text(old,encoding='utf8');p=run(HOST,script);assert p.returncode!=0,(name,p.stdout,p.stderr)
    print('PASS modules, error unwinding, containers/traversal, EXE/DLL state and strict syntax')
if __name__=='__main__':main()
