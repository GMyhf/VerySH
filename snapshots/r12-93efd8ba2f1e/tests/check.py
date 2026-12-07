"""Targeted list syntax, control flow and native EXE/DLL checks."""
from pathlib import Path
import os,shutil,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
HOST=Path(os.environ.get('VERYSH_TEST_HOST',str(ROOT/'vwtcc.exe'))).resolve()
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
        work=Path(folder);script=work/'flow.verysh';script.write_text(source,encoding='gbk')
        good(run(HOST,script),b'15:99\n')
        script.write_text(source.replace('Prefix\n','Prefix\nCompile True\n',1),encoding='gbk')
        compiled=run(HOST,'--compile-only',script);assert compiled.returncode==0,(compiled.stdout,compiled.stderr)
        good(run(script.with_suffix('.exe')),b'15:99\n')
        actors=(ROOT/'samples/modules/actors.verysh').as_posix()
        script.write_text('Prefix\nDo Call Load ( & "io" )\nImport & "'+actors+'"\nVar Tank T New Tank ( 1 2 )\nDo Call Member Move T ( 3 0 )\nDo Call EchoLine ( + Call Member Name T () $ Member X Call Member GetPosition T () )\n',encoding='gbk')
        good(run(HOST,script),b'Tank4\n')
        library=work/'listlib.verysh'
        library.write_text('Prefix\nLibrary & "listlib"\nDocument Library & "List library"\nVar Int Total 0\nDef Int Add ( Int N ) ( Assign Total + Total N Return Total )\nDocument Add & "Accumulate N"\nExport Add\n',encoding='gbk')
        p=run(HOST,'--dll',library);assert p.returncode==0,(p.stdout,p.stderr)
        local=ROOT/'lib'/('list-check-'+str(os.getpid())+'.dll');shutil.copyfile(library.with_suffix('.dll'),local)
        try:
            script.write_text('Prefix\nDo Call Load ( & "io" )\nDo Call Load ( & "'+local.stem+'" )\nDo Call EchoLine ( $ Call Add ( 2 ) )\nDo Call EchoLine ( $ Call Add ( 3 ) )\n',encoding='gbk')
            good(run(HOST,script),b'2\n5\n')
        finally:local.unlink(missing_ok=True)
        for name,old in [('line','- Load ( & "io" )'),('def','Prefix\nDef Int F EndDef Return 1'),('sequence','Prefix\n=-= Nop Nop'),('implicit','Prefix\nDo EchoLine ( & "old" )')]:
            script.write_text(old,encoding='gbk');p=run(HOST,script);assert p.returncode!=0,(name,p.stdout,p.stderr)
    print('PASS list/control flow, standalone EXE, objects/imports, DLL state and old-syntax rejection')
if __name__=='__main__':main()
