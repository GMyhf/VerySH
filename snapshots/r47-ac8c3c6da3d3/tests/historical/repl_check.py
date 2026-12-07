"""Persistent native REPL; no command replay, interactive input sharing and recovery."""
from pathlib import Path
import json,subprocess
ROOT=Path(__file__).resolve().parents[1]
def main():
    checks=[]
    def case(name,text,expected,errors=(),code=0,default=False):
        args=[str(ROOT/'dist/runtime/vwtcc.exe')]+([] if default else ['--repl'])
        p=subprocess.run(args,input=text.encode('gbk'),cwd=ROOT,capture_output=True,timeout=20)
        assert p.returncode==code,(name,p.returncode,p.stdout,p.stderr)
        assert p.stdout.replace(b'\r\n',b'\n')==expected.encode('gbk'),(name,p.stdout,p.stderr)
        if errors:
            for message in errors:assert message.encode() in p.stderr,(name,p.stderr)
        else:assert not p.stderr,(name,p.stderr)
        checks.append(name)
    case('state_and_no_replay','Do EchoLine ( & "once" )\nVar Int X 1\nAssign X + X 1\nX\n+ X 3\n:quit\n','once\n2\n5\n')
    case('functions_multiline','Def Int Fact Int N EndDef\nIf <= N 1 Return 1 Return * N Fact ( - N 1 )\nFact ( 6 )\n:quit\n','720\n')
    case('redefine_existing_caller','Var Int X 7\nDef Int F Int N EndDef Return + N 1\nDef Int G Int N EndDef Return F ( N )\nG ( 3 )\nDef Int F Int N EndDef Return * N 2\nG ( 3 )\nX\n','4\n6\n7\n')
    case('redefine_signature','Def Int F Int N EndDef Return N\nDef Int G EndDef Return F ( 1 )\nDef String F String S String T EndDef Return + @ S @ T\nF ( & "a" , & "b" )\nG ()\n+ 2 3\n','ab\n5\n',('Function argument count: F',))
    case('sequence_multiline','=-=\nVar Int X 5\nAssign X + X 2\nX\n','7\n')
    case('expressions_multiline','+ 1\n2\n- 9 4\n+ & "hello " & "world"\n','3\n5\nhello world\n')
    case('objects','Class C\nPublic Field Int X\nPublic Def Int Add Int N EndDef =-= Assign Member X Self + Member X Self N Return Member X Self\nEndClass\nVar C A New ( C )\nCall Add ( A , 3 )\nClass Other Public Field String S EndClass\nCall Add ( A , 2 )\nMember X A\n','3\n5\n5\n')
    case('imported_type_ids','Import & "samples/modules/actors.verysh"\nVar Tank T New ( Tank , 1 , 2 )\nClass Local Public Field Int N EndClass\nCall Move ( T , 3 , 0 )\nMember X Call GetPosition ( T )\nCall Name ( T )\n','0\n4\nTank\n')
    case('runtime_recovery','Var Int X 4\nAssign X / 1 0\nX\nDef Int Bad EndDef =-= Var Int Y 9 Return / 1 0\nBad ()\nAssign X + X 1\nX\n','4\n5\n',('Division by zero',))
    case('parse_recovery_abort','Var Unknown X 0\nDef Int Abandoned\n:abort\nVar Int X 7\nX\n','7\n',('Unknown type',))
    case('shared_io','ReadLine ()\n用户输入\n+ 2 3\n','用户输入\n5\n')
    case('exit','=-= Do EchoLine ( & "bye" ) Exit\nDo EchoLine ( & "unreachable" )\n','bye\n')
    case('block_comments','##\nnot code\n##\n+ 2 3\n','5\n')
    case('default_entry','+ 1 2\n:exit\n','3\n',default=True)
    case('unfinished_eof','Def Int F EndDef\n','',('incomplete input',),code=1)
    case('thread_guard','Def Int F String S EndDef Return 1\nThreadStart ( & "F" , & "" )\n+ 1 2\n','3\n',('unavailable in REPL',))
    (ROOT/'.cache/repl-check.json').write_text(json.dumps({'passed':len(checks),'checks':checks},indent=2))
    print('PASS',len(checks),'REPL scenarios')
if __name__=='__main__':main()
