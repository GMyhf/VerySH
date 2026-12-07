"""Focused differential checks for the optional Windows typed native tier."""
import argparse,json,os,subprocess,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
HEADER='Prefix\nDo Call Load ( & "io" )\n'
CASES={
'defaults':'''Class Box ( Public Field List L Public Field Map M )
Var Int Offset 3
Def Int Main () (
 Var List L L Var Map M M Var Box B New Box ()
 Do Call Require ( && IsNull L IsNull M & "default local Null" )
 Do Call Require ( && IsNull Member L B IsNull Member M B & "default field Null" )
 Assign L List () Assign M Map () Assign Member L B List () Assign Member M B Map ()
 Do ListPush L 9 Do MapSet M & "k" 8
 Do ListPush Member L B 7 Do MapSet Member M B & "k" 6
 For Int I From 0 To 4 ( Nop )
 Return + Offset + ListSize L + MapGet M & "k" + ListSize Member L B MapGet Member M B & "k"
)
Do Call EchoLine ( $ Call Main () )
Assign Offset 8
Do Call EchoLine ( $ Call Main () )
''',
'values':'''Class Box ( Public Field Int X Public Field List Items Public Field Map Meta
 Public Init ( Int N List L Map M ) ( Assign Member X Self N Assign Member Items Self L Assign Member Meta Self M )
 Public Def Int Add ( Int N ) ( Assign Member X Self + Member X Self N Return Member X Self ) )
Def Int Sum ( List L ) ( Var Int S 0 ForEach ( I V ) L ( Assign S + S V ) Return S )
Def Int Main () (
 Var List L List ( 1 2 3 ) Var List A L Do ListSet A 0 5
 Var Map M Map ( Pair & "x" 1 ) Var Map B M Do MapSet B & "x" 8
 Var Box O New Box ( 2 L M ) Var Box P O
 Do Call Require ( == Call Member Add P ( 3 ) 5 & "method/identity" )
 Do ListPush Member Items P 4
 Do Call Require ( == Call Sum ( L ) 14 & "List shared" )
 Do Call Require ( == MapGet Member Meta O & "x" 8 & "Map shared" )
 Var String Text & "你好" Assign Text + @ Text & "世界"
 Do Call Require ( == Call TextLength ( @ Text ) 12 & "UTF8" )
 Var Int K 0 For Int I From 0 To 2000 ( Assign K + K 1 )
 Return + K Member X O
)
Do Call EchoLine ( $ Call Main () )
''',
'numeric':'''Def Double Half ( Int N ) ( Return / N 2 )
Def Int Add ( Int A Int B ) ( Return + A B )
Def Int Main () (
 Var Int V + / 5 2 / 5 2
 Do Call EchoLine ( $ V )
 Assign V + / 5 2 / 5 2
 Do Call EchoLine ( $ V )
 Do Call EchoLine ( $ Call Add ( / 5 2 / 5 2 ) )
 Do Call EchoLine ( $ + Call Half ( 5 ) Call Half ( 5 ) )
 Var List L List ( + / 5 2 / 5 2 ) Do Call EchoLine ( $ ListGet L 0 )
 Var Long Wide Long 9007199254740993
 Assign Wide + Wide Long 7
 Do Call EchoLine ( $ Wide )
 Var Bool Flag Bool 1 Do Call EchoLine ( $ + Flag Flag )
 Var List Flags List ( True False ) Do ListSet Flags 1 True Do ListPush Flags False
 Do Call Require ( && ListGet Flags 0 ListGet Flags 1 & "Bool List storage" )
 Var Int S 0 For Int I From -20 To 30 ( Assign S + S % I 7 )
 Return S
)
Do Call EchoLine ( $ Call Main () )
''',
'gc_graph':'''Class Node ( Public Field Node Next Public Field List Data Public Field Int Value Public Def Bool Link ( Node Value ) ( Assign Member Next Self Value Return True ) )
Def Int Main () (
 Var Node Kept New Node () Assign Member Value Kept 91
 Assign Member Next Kept Kept Assign Member Data Kept List ( 4 5 )
 Var List L List ( Kept ) Var Map M Map ( Pair & "kept" Kept Pair & "replace" Kept )
 For Int I From 0 To 20000 (
  Var Node Temp New Node () Assign Member Next Temp Temp
  Assign Member Data Temp List ( I I )
 )
 Var Node Young New Node () Assign Member Value Young 123
 Do Call Member Link Kept ( Young ) Assign Young Null
 Var Node YoungSet New Node () Assign Member Value YoungSet 124 Do ListSet L 0 YoungSet Assign YoungSet Null
 Var Node YoungPush New Node () Assign Member Value YoungPush 125 Do ListPush L YoungPush Assign YoungPush Null
 Var Node YoungReplace New Node () Assign Member Value YoungReplace 126 Do MapSet M & "replace" YoungReplace Assign YoungReplace Null
 Var Node YoungInsert New Node () Assign Member Value YoungInsert 127 Do MapSet M & "young" YoungInsert Assign YoungInsert Null
 For Int I From 0 To 25000 ( Var Node Temp New Node () Assign Member Next Temp Temp )
 Do Call Require ( == Member Value Member Next Kept 123 & "old class to young edge" )
 Do Call Require ( == Member Value ListGet L 0 124 & "old ListSet to young edge" )
 Do Call Require ( == Member Value ListGet L 1 125 & "old ListPush to young edge" )
 Do Call Require ( == Member Value MapGet M & "replace" 126 & "old Map replacement to young edge" )
 Do Call Require ( == Member Value MapGet M & "young" 127 & "old Map insertion to young edge" )
 Assign Member Next Kept Kept Do ListSet L 0 Kept
 Var List Growing List () For Int I From 0 To 20000 ( Do ListPush Growing I )
 Var String S & "x" For Int I From 0 To 24 ( Assign S + @ S @ S )
 Do Call Require ( == Call TextLength ( @ S ) 16777216 & "string growth roots" )
 Var Node Found MapGet M & "kept"
 Do Call Require ( == Found ListGet L 0 & "retained alias" )
 Do Call Require ( == Member Next Found Kept & "retained cycle" )
 Return + Member Value Found + ListSize Growing ListGet Member Data Kept 1
)
Do Call EchoLine ( $ Call Main () )
''',
'iteration':'''Def Int Main () (
 Var List L List ( 1 2 3 ) Var Int S 0
 ForEach ( I V ) L ( Do ListPush L 9 Assign S + S V )
 Var Map M Map ( Pair & "a" 1 Pair & "b" 2 )
 ForEach ( K V ) M ( Do MapSet M & "c" 7 Assign S + S V )
 Do MapRemove M & "a" Do MapSet M & "a" 8
 ForEach ( K V ) M ( Do Call EchoLine ( + @ K $ V ) )
 For Int I From 0 To 4 ( Assign I 99 Assign S + S 1 )
 Return + S ListSize L
)
Do Call EchoLine ( $ Call Main () )
''',
'error':'''Class Box ( Public Field List Items )
Def Int Fail ( Box B Int N ) ( Return ListGet Member Items B N )
Def Int Main () (
 Var Box B New Box () Assign Member Items B List ( 1 )
 For Int I From 0 To 2 ( Nop )
 Return Call Fail ( B 8 )
)
Do Call Main ()
''',
'recursion':'''Def Int Recurse ( Int N ) ( Var Int Local N Return Call Recurse ( + Local 1 ) )
Def Int Main () ( For Int I From 0 To 1 ( Nop ) Return Call Recurse ( 0 ) )
Do Call Main ()
''',
'error_recovery':'''Def Int Main () ( Var List L List ( 1 ) For Int I From 0 To 4 ( Nop ) Return ListGet L 5 )
Try ( Do Call Main () ) Catch Error E ( Do Call EchoLine ( Member Message E ) )
Do Call EchoLine ( & "recovered" )
''',
'fallback':'''Struct Packet ( Field Int N Field List L )
Def Int Main () (
 Var Packet P New Packet ( 1 List ( 2 ) ) Var Packet Q P
 Assign Member N Q 9 Do ListPush Member L Q 3
 For Int I From 0 To 3 ( Nop )
 Do Call Require ( == Member N P 1 & "struct value" )
 Return ListSize Member L P
)
Do Call EchoLine ( $ Call Main () )
'''
}

def main():
 ap=argparse.ArgumentParser();ap.add_argument('--cases',nargs='+',choices=list(CASES),default=list(CASES));ap.add_argument('--host',type=Path,default=ROOT/'.cache/cmake-x64/bin/vwtcc.exe');args=ap.parse_args();host=args.host.resolve()
 env=dict(os.environ,VERYSH_BACKEND='ir',VERYSH_LIBRARY_DIR=str(host.parent/'lib'));env.pop('VERYSH_DEBUG_DIR',None);env.pop('VERYSH_NATIVE_UNIT',None)
 result={}
 with tempfile.TemporaryDirectory(dir=ROOT/'.cache',prefix='native-check-')as folder:
  work=Path(folder)
  for name in args.cases:
   body=CASES[name]
   source=work/(name+'.verysh');source.write_text(HEADER+body,encoding='utf8');runs=[]
   for mode in ['0','1']:
    trace=work/(name+mode+'.jsonl');alloc=work/(name+mode+'.alloc.jsonl')
    r=subprocess.run([str(host),str(source)],env=dict(env,VERYSH_NATIVE_CPP=mode,VERYSH_NATIVE_STATS=str(trace),VERYSH_ALLOCATION_STATS=str(alloc)),capture_output=True,encoding='utf8',timeout=100)
    runs.append(r)
    if mode=='1':records=[json.loads(x)for x in trace.read_text().splitlines()]if trace.exists()else[]
   off,on=runs
   assert off.stdout==on.stdout and off.returncode==on.returncode,(name,[(r.returncode,r.stdout,r.stderr)for r in runs])
   if name=='recursion':
    assert on.returncode!=0 and 'recursion' in on.stderr.lower() and 'Recurse' in on.stderr,(name,on.stderr)
   elif name=='error':
    assert on.returncode!=0 and 'List index' in on.stderr and 'Fail' in on.stderr and 'Main' in on.stderr,(name,on.stderr)
   else:assert on.returncode==0 and not on.stderr,(name,on.stdout,on.stderr)
   active=[r for r in records if r['function']=='Main'and r['calls']]
   if name=='fallback':assert not active,records
   else:assert active,records
   if name=='gc_graph':
    stats=[json.loads(x)for x in alloc.read_text().splitlines()];assert any(r['native_reclaimed']>30000 for r in stats),stats
   result[name]={'native_calls':sum(r['calls']for r in active),'stdout':on.stdout,'error_checked':name=='error'}
 print(json.dumps(result,ensure_ascii=False))
if __name__=='__main__':main()

