"""Typed-loop parity, deoptimization and trace coverage (no network/UI)."""
import argparse,json,os,struct,subprocess,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
HEADER='Prefix\nDo Call Load ( & "io" )\n'
CASES={
'control':'''Var Int Sum 0
Var Int Count 0
For Int I From -15 To 24 Step 3 (
 If == I 0 ( Gap ) ()
 If > I 17 ( Break ) ()
 Assign Sum + Sum * I 2
 Assign Count + Count 1
)
Do Call Require ( && == Sum 0 == Count 10 & "For control" )
Var Int Backward 0
For Int J From 17 To -9 Step -4 ( Assign Backward + Backward J )
Do Call Require ( == Backward 35 & "negative step" )
Var Int I -3
Assign Sum 0
While < I 20 ( Assign I + I 2 If == I 5 ( Gap ) () If > I 15 ( Break ) () Assign Sum + Sum I )
Do Call Require ( && == Sum 58 == I 17 & "While control" )
''',
'functions':'''Def Int Step ( Int X ) ( Return + % X 17 1 )
Def Double Scale ( Double X ) ( Return + * X 0.5 1.25 )
Var Int Sum 0
For Int I From 0 To 20000 ( Assign Sum + Sum Call Step ( I ) )
Var Int Expected 0
For Int K From 0 To 20000 ( Assign Expected + Expected + % K 17 1 )
Do Call Require ( == Sum Expected & "inline function" )
Var Double Total 0.0
For Int I From 0 To 100 ( Assign Total + Total Call Scale ( I ) )
Do Call Require ( == Total 2600.0 & "Double inline function" )
''',
'changing_bounds':'''Def Int Sum ( Int N ) ( Var Int S 0 For Int I From 0 To N ( Assign S + S I ) Return S )
Do Call Require ( && == Call Sum ( 5 ) 10 == Call Sum ( 10 ) 45 & "recompile changed bounds" )
Do Call Require ( == Call Sum ( 3 ) 3 & "rebind local slots" )
Var Int Unchanged 7
For Int I From 0 To 0 ( Assign Unchanged UnknownValue )
Do Call Require ( == Unchanged 7 & "untaken body remains unevaluated" )
''',
'constant_shadow':'''Def Int Work () ( Var Int Sum 0 For Int I From 0 To 10 ( Assign Sum + Sum ENTER ) Return Sum )
Do Call Require ( == Call Work () 130 & "registered constant" )
Var Int ENTER 2
Do Call Require ( == Call Work () 20 & "a new variable shadows the cached constant" )
''',
'guards':'''Var Int I 0
Var Double Sum 0.0
Var Double Zero 0.0
Try ( While < I 10000 ( Assign Sum + Sum 1.0 If == I 5000 ( Assign Sum / Sum Zero ) () Assign I + I 1 ) ) Catch Error E (
 Do Call Require ( && == Sum 5001.0 == I 5000 & "deopt keeps prior mutations exactly once" )
 Do Call EchoLine ( Member Message E )
)
Var Int Wide 2147483600
For Int J From 0 To 100 ( Assign Wide + Wide 1 )
Do Call EchoLine ( $ Wide )
''',
'fallback':'''Var Long Wide 9223372036854775807
For Int I From 0 To 3 ( Assign Wide - Wide Long 1 )
Do Call Require ( == Wide 9223372036854775804 & "Long stays exact" )
Var Any Dynamic 1
For Int I From 0 To 10 ( Assign Dynamic + Dynamic I )
Do Call Require ( == Dynamic 46 & "Any fallback" )
Var List Items List ()
For Int I From 0 To 4 ( Do ListPush Items I )
Do Call Require ( == ListSize Items 4 & "container fallback" )
''',
'operators':'''Var Int A 7
Var Int B 3
Var Int Total 0
For Int I From 0 To 20 (
 Assign Total + Total + % I 5 ^ & A B | A B
 If && >= I 3 != I 8 ( Assign Total + Total 1 ) ()
 If || <= I 2 == I 8 ( Assign Total + Total 2 ) ()
)
Do Call EchoLine ( $ Total )
Var Double Fraction 0.0
Def Int Half ( Int X ) ( Return / X 2 )
For Int I From 3 To 8 ( Assign Fraction + Fraction Call Half ( I ) )
Do Call EchoLine ( $ Fraction )
Var Map Data Map ()
For Int I From 3 To 8 ( Do MapSet Data $ I + Call Half ( I ) 0.5 )
Assign Fraction 0.0
For Int I From 3 To 8 ( Assign Fraction + Fraction MapGet Data $ I )
Do Call EchoLine ( $ Fraction )
''',
'map_alias':'''Def Int Apply ( Map A Map B ) (
 Var Int Sum 0
 For Int I From 0 To 20 ( Do MapSet A $ I I Assign Sum + Sum MapGet B $ I )
 Return Sum
)
Var Map First Map ()
For Int I From 0 To 20 ( Do MapSet First $ I + 100 I )
Do Call Require ( == Call Apply ( First First ) 190 & "same-map aliases" )
Var Map Second Map ()
For Int I From 0 To 20 ( Do MapSet Second $ I + 100 I )
Do Call Require ( == Call Apply ( First Second ) 2190 & "cache must rebind distinct maps" )
''',
'map_order':'''Var Map Data Map ()
For Int I From 0 To 5000 ( Do MapSet Data $ I I )
For Int I From 0 To 5000 ( Do MapRemove Data $ I )
Do Call Require ( == MapSize Data 0 & "tombstone compaction" )
For Int I From 0 To 4 ( Do MapSet Data $ I I )
Do MapRemove Data & "1"
Do MapSet Data & "1" 9
Var String Keys & ""
ForEach ( K V ) Data ( Assign Keys + Keys K )
Do Call Require ( Call TextEqual ( @ Keys & "0231" ) & "delete/reinsert order" )
Var Int Seen 0
For Int I From 0 To 4 ( If MapHas Data $ I ( Assign Seen + Seen 1 ) () )
Do Call Require ( == Seen 4 & "MapHas" )
''',
'map_control':'''Var Map Data Map ()
Var Int Sum 0
For Int I From 15 To -10 Step -2 (
 If == I 7 ( Gap ) ()
 If < I -3 ( Break ) ()
 Do MapSet Data $ I I
 Assign Sum + Sum I
)
Do Call Require ( && == Sum 53 == MapSize Data 9 & "typed Map VM Break/Gap/negative step" )
Var Int J 0
While < J 5 ( Do MapSet Data $ J J Assign J + J 1 )
Do Call Require ( && == J 5 == MapGet Data & "4" 4 & "typed Map VM While" )
''',
'map_error':'''Var Map Data Map ()
Var Int Sum 0
Try ( For Int I From 0 To 10 ( Do MapSet Data $ I I Assign Sum + Sum 1 Do MapGet Data & "missing" ) ) Catch Error E (
 Do Call Require ( && == Sum 1 == MapSize Data 1 & "map effects committed once on error" )
 Do Call EchoLine ( Member Message E )
)
''',
'mixed_map':'''Var Map Data Map ( Pair & "0" & "text" )
Try ( For Int I From 0 To 1 ( Do Call EchoLine ( $ MapGet Data $ I ) ) ) Catch Error E ( Do Call EchoLine ( Member Message E ) )
Var Int Changed 0
For Int I From 0 To 2 ( Do MapSet Data $ I + I 2 Assign Changed + Changed MapGet Data $ I )
Do Call Require ( == Changed 5 & "mixed map fallback" )
'''
}
modulo=[]
for divisor in [1,2,3,7,17,31,63,97,65537,1073741823,1073741824,2147483647]:
    modulo.append('Var Double Total 0.0')
    expected=0
    for start,end in [(-2147483648,-2147483584),(-41,42),(2147483583,2147483647)]:
        modulo.append(f'For Int I From {start} To {end} ( Assign Total + Total % I {divisor} )')
        expected+=sum(x%divisor if x>=0 else-((-x)%divisor)for x in range(start,end))
    modulo.append(f'Do Call Require ( == Total {expected} & "signed constant remainder {divisor}" )')
CASES['constant_remainders']='\n'.join(modulo)+'\n'
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--host',type=Path,default=ROOT/'.cache/cmake-x64/bin/vwtcc.exe');ap.add_argument('--backend',choices=['ir','jit'],default='ir');ap.add_argument('--artifacts',action='store_true');args=ap.parse_args();host=args.host.resolve()
    env=dict(os.environ,VERYSH_BACKEND=args.backend,VERYSH_COMPILER=str(host),VERYSH_LIBRARY_DIR=str(host.parent/'lib'),VERYSH_MODULE_DIR=str(ROOT/'modules'));env.pop('VERYSH_DEBUG_DIR',None)
    with tempfile.TemporaryDirectory(prefix='numeric-tier-',dir=ROOT/'.cache')as folder:
        work=Path(folder);script=work/'case.verysh';stats=work/'stats.jsonl';records=[]
        for name,body in CASES.items():
            source=HEADER+body+'Do Call EchoLine ( & "case passed" )\n';script.write_text(source,encoding='utf8');outputs=[]
            for mode in ('0','1'):
                r=subprocess.run([str(host),str(script)],cwd=work,env=dict(env,VERYSH_NUMERIC_JIT=mode,VERYSH_NUMERIC_STATS=str(stats)),capture_output=True,text=True,encoding='utf8',timeout=20)
                assert r.returncode==0 and not r.stderr,(name,mode,r.returncode,r.stdout,r.stderr);outputs.append(r.stdout)
            assert outputs[0]==outputs[1],(name,outputs)
            if args.artifacts and name in ('functions','map_order'):
                script.write_text(source.replace('Prefix\n','Prefix\nCompile True\n',1),encoding='utf8');built=subprocess.run([str(host),'--compile-only',str(script)],cwd=work,env=env,capture_output=True,text=True,encoding='utf8',timeout=30);assert built.returncode==0,(built.stdout,built.stderr)
                result=subprocess.run([str(script.with_suffix('.exe'))],cwd=work,env=env,capture_output=True,text=True,encoding='utf8',timeout=20);assert result.returncode==0 and result.stdout==outputs[0] and not result.stderr,(name,result.stdout,result.stderr)
        if args.artifacts:
            image=host.read_bytes();pe=struct.unpack_from('<I',image,0x3c)[0];target={0x14c:'X86',0x8664:'X64'}[struct.unpack_from('<H',image,pe+4)[0]]
            dll=(work/'numeric.dll').as_posix();expected=sum(i%17+1 for i in range(20000))
            unit='Def Int Step ( Int X ) ( Return + % X 17 1 ) Def Int Sum ( Int N ) ( Var Int S 0 For Int I From 0 To N ( Assign S + S Call Step ( I ) ) Return S ) Export ( Sum )'
            script.write_text(HEADER+'Var Code Unit Code ( '+unit+' )\nVar Artifact Built Compile DLL Unit ( Output & "'+dll+'" Target '+target+' )\nVar Module M LoadArtifact Built\nDo Call Require ( == Call From M Sum ( 20000 ) '+str(expected)+' & "DLL numeric tier" )\nDo Call EchoLine ( & "dll numeric passed" )\n',encoding='utf8')
            result=subprocess.run([str(host),str(script)],cwd=work,env=env,capture_output=True,text=True,encoding='utf8',timeout=30)
            assert result.returncode==0 and result.stdout=='dll numeric passed\n' and not result.stderr,('numeric DLL',result.stdout,result.stderr)
        repl='Def Int Step ( Int X ) ( Return + X 1 )\nDef Int Work () ( Var Int Sum 0 For Int I From 0 To 100 ( Assign Sum + Sum Call Step ( I ) ) Return Sum )\nCall Work ()\nDef Int Step ( Int X ) ( Return + X 10 )\nCall Work ()\n:quit\n'
        result=subprocess.run([str(host),'--repl'],input=repl,cwd=work,env=env,capture_output=True,text=True,encoding='utf8',timeout=20)
        assert result.returncode==0 and result.stdout=='5050\n5950\n' and not result.stderr,('REPL inline invalidation',result.stdout,result.stderr)
        if stats.exists():records=[json.loads(line)for line in stats.read_text().splitlines()]
        assert any(r['native_runs']for r in records)or 'x86' in str(host),records
        assert any(r['vm_runs']for r in records),records
        assert any(r['deopts']for r in records)or 'x86' in str(host),records
        print(json.dumps({'passed':list(CASES),'backend':args.backend,'native_runs':sum(r['native_runs']for r in records),'vm_runs':sum(r['vm_runs']for r in records),'deopts':sum(r['deopts']for r in records)},ensure_ascii=False))
if __name__=='__main__':main()
