"""Small checks for the single list grammar in the persistent REPL."""
from pathlib import Path
import argparse,os,subprocess
ROOT=Path(__file__).resolve().parents[1]
HOST=Path(os.environ.get('VERYSH_TEST_HOST',str(ROOT/'.cache/cmake-x64/bin/vwtcc.exe'))).resolve()
def main():
    parser=argparse.ArgumentParser();parser.add_argument('--only',nargs='+');selected=parser.parse_args().only;passed=[]
    def case(name,source,expected,errors=(),code=0):
        if selected and name not in selected:return
        p=subprocess.run([str(HOST),'--repl'],input=source.encode('utf8'),cwd=ROOT,capture_output=True,timeout=12)
        assert p.returncode==code,(name,p.returncode,p.stdout,p.stderr)
        assert p.stdout.replace(b'\r\n',b'\n')==expected.encode('utf8'),(name,p.stdout,p.stderr)
        if errors:
            for error in errors:assert error.encode() in p.stderr,(name,p.stderr)
        else:assert not p.stderr,(name,p.stderr)
        passed.append(name)
    case('lists_and_redefinition','''Do Call EchoLine ( & "once" )
(
Var Int X 7
Assign X + X 1
)
Def Int F ( Int N ) (
Return + N 1
)
Def Int G ( Int N ) ( Return Call F ( N ) )
Call G ( 3 )
Def Int F ( Int N ) ( Return * N 2 )
Call G ( 3 )
For Int I From 0 To 3 (
Assign X + X I
)
X
:quit
''','once\n4\n6\n11\n')
    case('objects_and_shared_input','''Import Actors & "samples/modules/actors.verysh"
Var From Actors Tank T New From Actors Tank ( 1 2 )
Call Member Move T ( 3 0 )
Member X Call Member GetPosition T ()
Call Member Name T ()
Call ReadLine ()
user input
+ & "hello " & "world"
''','0\n4\nTank\nuser input\nhello world\n')
    case('recovery','''Def Int F ( Int N ) ( Return N )
Def Int G () ( Return Call F ( 1 ) )
Def String F ( String S String T ) ( Return + @ S @ T )
Call F ( & "a" & "b" )
Call G ()
For Int I From 0 To 3 Step 0 ()
Call F ( & "a" , & "b" )
Def Int Abandoned (
:abort
+ 2 3
''','ab\n5\n',('Function argument count: F','For Step cannot be zero','Lists use whitespace'))
    case('containers_and_catch','''Var List L List ( 1 2 )
ListSize L
ForEach ( Item ) L (
Do Call EchoLine ( $ Item )
)
Try (
Do MapGet Map () & "missing"
) Catch Error E (
Do Call EchoLine ( Member Message E )
)
ListGet L 0
''','2\n1\n2\nMissing Map key: missing\n1\n')
    case('unfinished_list','Def Int F () (\nReturn 1\n','',('incomplete input',),code=1)
    if selected:assert set(passed)==set(selected),('Unknown check',selected,passed)
    print('PASS',len(passed),'targeted REPL checks')
if __name__=='__main__':main()
