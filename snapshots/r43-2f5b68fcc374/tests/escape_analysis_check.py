"""Focused ownership/escape checks; compare optimized and ordinary paths."""
import argparse,json,os,struct,subprocess,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SOURCE='''Prefix
Do Call Load ( & "io" )
Struct Point ( Field Int X Field Int Y )
Struct Other ( Field Int X )
Class Counter ( Public Field Int Value )
Struct Packet ( Field Point Position Field List Items Field Map Attributes Field Counter Object )
Var Int Effects 0
Var Point Global New Point ( 7 8 )
Def Int SideEffect () ( Assign Effects + Effects 1 Return Effects )
Def Int Accept ( Point P Int N ) ( Assign Member X P 91 Return Member Y P )
Def Point Echo ( Point P ) ( Return P )
Def Int LocalWork ( Int N ) (
 Var Int Sum 0
 For Int I From 0 To N (
  Var Point P New Point ( I + I 1 )
  Assign Member X P + Member X P 2
  Var List L List ( I + I 1 )
  Do ListPush L + I 2
  Do ListSet L 0 + I 3
  Var Map M Map ( Pair & "x" I )
  Do MapSet M & "x" + I 4
  Assign Sum + Sum + Member X P + ListGet L 0 MapGet M & "x"
 )
 Return Sum
)
Do Call Require ( == Call LocalWork ( 2000 ) 6015000 & "local pooled struct/List/Map" )
Var Point Copied Call Echo ( Global )
Assign Member X Copied 100
Do Call Require ( == Member X Global 7 & "borrowed parameter/return copies" )
Do Call Require ( == Call Accept ( Global 2 ) 8 & "ordinary parameter" )
Do Call Require ( == Member X Global 7 & "parameter mutation isolated" )
Try ( Do Call Accept ( New Other ( 1 ) Call SideEffect () ) ) Catch Error E ( Nop )
Do Call Require ( == Effects 0 & "conversion failure occurs before next argument" )
Def Point Build () ( Var Point Local New Point ( 3 4 ) Return Local )
Var Point Built Call Build ()
Assign Member X Built 30
Do Call Require ( == Member Y Built 4 & "local return lifetime" )
Def Point Conditional () ( If False ( Var Point Global New Point ( 1 2 ) ) () Return Global )
Var Point ConditionalCopy Call Conditional ()
Assign Member X ConditionalCopy 55
Do Call Require ( == Member X Global 7 & "conditional declaration must not move global" )
Def Func Capture () (
 Var Point P New Point ( 8 9 )
 Return Lambda Int () ( P ) ( Return Member X P )
)
Var Func Captured Call Capture ()
Do Call Require ( == Call Value Captured () 8 & "captured struct lifetime" )
Def List Shared () ( Var List L List ( 1 2 ) Var List Alias L Do ListPush Alias 3 Return L )
Var List SharedList Call Shared ()
Do Call Require ( == ListSize SharedList 3 & "local alias and escaped List identity" )
Def List Cycle () ( Var List L List () Do ListPush L L Return L )
Var List Cyclic Call Cycle ()
Do Call Require ( == ListGet Cyclic 0 Cyclic & "escaped cycle identity" )
Var Packet Original New Packet ( New Point ( 1 2 ) List ( 4 ) Map ( Pair & "a" 5 ) New Counter () )
Def Packet Transfer () ( Var Packet P Original Return P )
Var Packet Result Call Transfer ()
Assign Member X Member Position Result 80
Do ListPush Member Items Result 6
Do MapSet Member Attributes Result & "b" 7
Assign Member Value Member Object Result 9
Do Call Require ( == Member X Member Position Original 1 & "nested struct remains independent" )
Do Call Require ( && == ListSize Member Items Original 2 == MapGet Member Attributes Original & "b" 7 & "container fields share" )
Do Call Require ( == Member Value Member Object Original 9 & "class fields share" )
Def Int Unwind () (
 Var Point P New Point ( 1 2 )
 Try ( Var List Temp List ( 3 4 ) Throw & "expected" ) Catch Error E ( Assign Member X P 8 )
 Return Member X P
)
Do Call Require ( == Call Unwind () 8 & "exception unwinds pooled locals" )
Class Holder (
 Public Field Point Value
 Public Init ( Point P ) ( Assign Member Value Self P )
 Public Def Point Get () ( Return Member Value Self )
)
Var Holder H New Holder ( Global )
Var Point FromMethod Call Member Get H ()
Assign Member X FromMethod 32
Do Call Require ( == Member X Member Value H 7 & "constructor/method copies" )
Do Call Require ( == Call LocalWork ( 10 ) 225 & "cached analysis rebind" )
Do Call EchoLine ( & "escape checks passed" )
'''

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--host',type=Path,default=ROOT/'.cache/cmake-x64/bin/vwtcc.exe');ap.add_argument('--backend',choices=['ir','jit'],default='ir');ap.add_argument('--artifacts',action='store_true');args=ap.parse_args();host=args.host.resolve()
    env=dict(os.environ,VERYSH_BACKEND=args.backend,VERYSH_COMPILER=str(host),VERYSH_MODULE_DIR=str(ROOT/'modules'),VERYSH_LIBRARY_DIR=str(host.parent/'lib'));env.pop('VERYSH_DEBUG_DIR',None)
    with tempfile.TemporaryDirectory(dir=ROOT/'.cache',prefix='escape-check-')as folder:
        work=Path(folder);assert work.resolve().is_relative_to((ROOT/'.cache').resolve())
        source=work/'main.verysh';source.write_text(SOURCE,encoding='utf8');stats={}
        def run(command,mode,expected='escape checks passed\n'):
            trace=work/(mode+'.jsonl');r=subprocess.run(list(map(str,command)),cwd=work,env=dict(env,VERYSH_ESCAPE_ANALYSIS=mode,VERYSH_ALLOCATION_STATS=str(trace)),capture_output=True,text=True,encoding='utf8',timeout=30)
            assert r.returncode==0 and r.stdout==expected and not r.stderr,(mode,r.returncode,r.stdout,r.stderr)
            records=[json.loads(line)for line in trace.read_text().splitlines()];return max(records,key=lambda x:x['heap_objects']+x['pooled_objects'])
        for mode in ('0','1'):stats[mode]=run([host,source],mode)
        assert stats['1']['pooled_objects']>=8000,stats
        assert stats['1']['struct_copies']<stats['0']['struct_copies'],stats
        assert stats['1']['heap_objects']<stats['0']['heap_objects']//2,stats
        assert stats['1']['pool_upstream_blocks']<stats['1']['pooled_objects']//20,stats
        if args.artifacts:
            source.write_text(SOURCE.replace('Prefix\n','Prefix\nCompile True\n',1),encoding='utf8');r=subprocess.run([str(host),'--compile-only',str(source)],cwd=work,env=env,capture_output=True,text=True,encoding='utf8',timeout=30);assert r.returncode==0 and not r.stderr,(r.stdout,r.stderr)
            run([source.with_suffix('.exe')],'1')
            image=host.read_bytes();pe=struct.unpack_from('<I',image,0x3c)[0];target={0x14c:'X86',0x8664:'X64'}[struct.unpack_from('<H',image,pe+4)[0]]
            dll=(work/'escape.dll').as_posix();source.write_text('Prefix\nVar Code Unit Code (\n'+SOURCE.split('\n',1)[1]+'Def Bool Passed () ( Return True )\nExport ( Passed )\n)\nVar Artifact Built Compile DLL Unit ( Output & "'+dll+'" Target '+target+' )\nVar Module M LoadArtifact Built\nDo Call From M Passed ()\n',encoding='utf8');run([host,source],'1')
        repl='Def Any Work () ( Var List L List ( 1 ) Return ListGet L 0 )\nCall Work ()\nDef Any Work () ( Var List L List ( 2 ) Return L )\nCall Work ()\n:quit\n'
        result=subprocess.run([str(host),'--repl'],input=repl,cwd=work,env=env,capture_output=True,text=True,encoding='utf8',timeout=20)
        assert result.returncode==0 and result.stdout=='1\nList ( 2 )\n' and not result.stderr,('REPL escape-plan invalidation',result.stdout,result.stderr)
    print(json.dumps({'backend':args.backend,'artifacts':args.artifacts,'allocations':stats},ensure_ascii=False))
if __name__=='__main__':main()
