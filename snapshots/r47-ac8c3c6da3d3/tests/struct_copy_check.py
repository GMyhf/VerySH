"""Focused value/reference boundaries; same program for IR, JIT and artifacts."""
from pathlib import Path
import argparse,json,os,struct,subprocess,tempfile

ROOT=Path(__file__).resolve().parents[1]
DEFINITIONS='''Class Counter (
 Public Field Int Value
 Init ( Int Start ) ( Assign Member Value Self Start )
)
Struct Inner ( Field Int Value )
Struct Packet (
 Field Int Tag
 Field String Label
 Field Inner Nested
 Field List Items
 Field Map Properties
 Field Counter Object
)
Struct Envelope ( Field Packet Data )
Class Holder ( Public Field Packet Data )
Def Int Mutate ( Packet P ) (
 Assign Member Tag P 50
 Assign Member Value Member Nested P 999
 Do ListPush Member Items P 41
 Do MapSet Member Properties P & "param" 71
 Assign Member Value Member Object P 55
 Assign Member Items P List ( 3 )
 Return Member Tag P
)
Def Packet Echo ( Packet P ) ( Return P )
Def Packet GlobalPacket () ( Return Original )
Def Any GlobalAny () ( Return Original )
Def Packet Make () (
 Var List LocalItems List ( 7 8 )
 Var Packet Local New Packet ( 3 & "local" New Inner ( 9 ) LocalItems Map ( Pair & "x" 4 ) New Counter ( 7 ) )
 Return Local
)
Def Any EchoAny ( Any P ) ( Assign Member Tag P 80 Return P )
Class Operations ( Public Def Packet Echo ( Packet P ) ( Return P ) )
'''
CHECKS='''Var Packet Original New Packet ( 1 & "original" New Inner ( 7 ) List ( 1 2 ) Map ( Pair & "a" 3 ) New Counter ( 10 ) )
Var Packet Copy Original
Assign Member Tag Copy 2
Assign Member Label Copy & "copy"
Assign Member Value Member Nested Copy 8
Do Call Require ( == Member Tag Original 1 & "declaration copies Struct" )
Do Call Require ( Call TextEqual ( Member Label Original & "original" ) & "String field is a value" )
Do Call Require ( == Member Value Member Nested Original 7 & "nested Struct copies recursively" )
Do Call Require ( == Member Items Copy Member Items Original & "List identity is shared" )
Do Call Require ( == Member Properties Copy Member Properties Original & "Map identity is shared" )
Do Call Require ( == Member Object Copy Member Object Original & "Class identity is shared" )
Do ListPush Member Items Copy 9
Do MapSet Member Properties Copy & "a" 33
Assign Member Value Member Object Copy 44
Do Call Require ( == ListSize Member Items Original 3 & "List mutation is shared" )
Do Call Require ( == MapGet Member Properties Original & "a" 33 & "Map mutation is shared" )
Do Call Require ( == Member Value Member Object Original 44 & "Class mutation is shared" )
Assign Member Items Copy List ( 99 )
Assign Member Properties Copy Map ( Pair & "b" 5 )
Assign Member Object Copy New Counter ( 100 )
Do Call Require ( == ListSize Member Items Original 3 & "List field rebinding is local" )
Do Call Require ( ! MapHas Member Properties Original & "b" & "Map field rebinding is local" )
Do Call Require ( == Member Value Member Object Original 44 & "Class field rebinding is local" )
Var Packet Assigned New Packet ()
Assign Assigned Original
Assign Member Tag Assigned 3
Assign Member Nested Assigned New Inner ( 11 )
Do Call Require ( == Member Tag Original 1 & "Assign copies Struct" )
Do Call Require ( == Member Value Member Nested Original 7 & "Assign copies nested fields" )
Assign Original Original
Do Call Require ( == Member Tag Original 1 & "self assignment" )
Var Packet @ Slots [ 2 ]
Assign Slots [ 0 ] Original
Assign Slots [ 1 ] Slots [ 0 ]
Assign Member Tag Slots [ 1 ] 4
Do Call Require ( && == Member Tag Slots [ 0 ] 1 == Member Tag Original 1 & "array element assignment copies" )
Var Holder H New Holder ()
Assign Member Data H Original
Assign Member Tag Member Data H 5
Do Call Require ( == Member Tag Original 1 & "Class field assignment copies Struct" )
Var Envelope Wrapped New Envelope ( Original )
Assign Member Tag Member Data Wrapped 6
Assign Member Data Wrapped Original
Assign Member Value Member Nested Member Data Wrapped 12
Do Call Require ( && == Member Tag Original 1 == Member Value Member Nested Original 7 & "constructor and Struct field assignment copy" )
Do Call Require ( == Call Mutate ( Original ) 50 & "typed parameter executes" )
Do Call Require ( && == Member Tag Original 1 == Member Value Member Nested Original 7 & "typed parameter copies Struct" )
Do Call Require ( && == ListSize Member Items Original 4 MapHas Member Properties Original & "param" & "parameter container fields share" )
Do Call Require ( == Member Value Member Object Original 55 & "parameter Class field shares" )
Var Func Saved Function Mutate
Do Call Require ( == Call Value Saved ( Original ) 50 & "function-value parameter executes" )
Do Call Require ( && == Member Tag Original 1 == ListSize Member Items Original 5 & "function-value parameter copies and shares" )
Var Packet Returned Call GlobalPacket ()
Assign Member Tag Returned 7
Assign Member Value Member Nested Returned 13
Do ListPush Member Items Returned 51
Do MapSet Member Properties Returned & "returned" 81
Assign Member Value Member Object Returned 65
Do Call Require ( && == Member Tag Original 1 == Member Value Member Nested Original 7 & "typed return copies Struct" )
Do Call Require ( && == ListSize Member Items Original 6 MapHas Member Properties Original & "returned" & "returned containers share" )
Do Call Require ( == Member Value Member Object Original 65 & "returned Class field shares" )
Var Packet Echoed Call Echo ( Original )
Assign Member Tag Echoed 70
Do Call Require ( == Member Tag Original 1 & "typed parameter-return chain copies" )
Var Operations Ops New Operations ()
Var Packet MethodResult Call Member Echo Ops ( Original )
Assign Member Tag MethodResult 8
Do Call Require ( == Member Tag Original 1 & "method parameter and return copy" )
Var Packet Built Call Make ()
For Int I From 0 To 1300 ( Do New Counter ( I ) )
Do Call Require ( && == Member Tag Built 3 == Member Value Member Nested Built 9 & "returned local Struct survives collection" )
Do Call Require ( && == ListSize Member Items Built 2 == MapGet Member Properties Built & "x" 4 & "returned local containers survive" )
Do Call Require ( == Member Value Member Object Built 7 & "returned local Class survives" )
Var Any Dynamic Original
Assign Member Tag Dynamic 9
Do Call Require ( == Member Tag Original 1 & "Any declaration copies Struct value" )
Assign Dynamic Original
Assign Member Value Member Nested Dynamic 14
Do Call Require ( == Member Value Member Nested Original 7 & "Any assignment copies Struct value" )
Var Any AnyResult Call EchoAny ( Original )
Assign Member Tag AnyResult 90
Do ListPush Member Items AnyResult 61
Do Call Require ( && == Member Tag Original 1 == ListSize Member Items Original 7 & "Any parameter and return preserve value/ref boundaries" )
Var Any GlobalResult Call GlobalAny ()
Assign Member Tag GlobalResult 91
Do Call Require ( == Member Tag Original 1 & "Any return of a global Struct copies" )
Var List ListAlias Member Items Original
Do ListPush ListAlias 71
Var Map MapAlias Member Properties Original
Do MapSet MapAlias & "alias" 91
Var Counter ObjectAlias Member Object Original
Assign Member Value ObjectAlias 75
Do Call Require ( && == ListSize Member Items Original 8 MapHas Member Properties Original & "alias" & "direct container assignment still shares" )
Do Call Require ( == Member Value Member Object Original 75 & "direct Class assignment still shares" )
'''

def main():
    parser=argparse.ArgumentParser();parser.add_argument('--host',type=Path,default=ROOT/'.cache/cmake-x64/bin/vwtcc.exe');parser.add_argument('--backend',choices=['ir','jit','both'],default='both');parser.add_argument('--artifacts',action='store_true');args=parser.parse_args()
    host=args.host.resolve();backends=['ir','jit'] if args.backend=='both' else [args.backend]
    env=dict(os.environ,VERYSH_LIBRARY_DIR=str(host.parent/'lib'),VERYSH_MODULE_DIR=str(ROOT/'modules'),VERYSH_COMPILER=str(host));env.pop('VERYSH_DEBUG_DIR',None)
    with tempfile.TemporaryDirectory(prefix='struct-copy-',dir=ROOT/'.cache') as folder:
        work=Path(folder);assert work.resolve().is_relative_to((ROOT/'.cache').resolve())
        source=work/'copy.verysh';program='Prefix\nDo Call Load ( & "io" )\n'+DEFINITIONS+CHECKS+'Do Call EchoLine ( & "copy passed" )\n'
        source.write_text(program,encoding='utf8')
        def run(command,expected,backend):
            r=subprocess.run(list(map(str,command)),cwd=work,env=dict(env,VERYSH_BACKEND=backend),capture_output=True,text=True,encoding='utf8',timeout=30)
            assert r.returncode==0 and not r.stderr and r.stdout==expected,(backend,r.returncode,r.stdout,r.stderr)
        for backend in backends:run([host,source],'copy passed\n',backend)
        if args.artifacts:
            source.write_text(program.replace('Prefix\n','Prefix\nCompile True\n',1),encoding='utf8');run([host,'--compile-only',source],'','ir');run([source.with_suffix('.exe')],'copy passed\n','ir')
            image=host.read_bytes();pe=struct.unpack_from('<I',image,0x3c)[0];target={0x14c:'X86',0x8664:'X64'}[struct.unpack_from('<H',image,pe+4)[0]];dll=(work/'copy.dll').as_posix()
            source.write_text('Prefix\nDo Call Load ( & "io" )\nVar Code Unit Code (\nDo Call Load ( & "io" )\n'+DEFINITIONS+CHECKS+'Def Bool Passed () ( Return True )\nExport ( Passed )\n)\nVar Artifact Built Compile DLL Unit ( Output & "'+dll+'" Target '+target+' )\nVar Module M LoadArtifact Built\nDo Call Require ( Call From M Passed () & "DLL checks" )\nDo Call EchoLine ( & "dll copy passed" )\n',encoding='utf8')
            run([host,source],'dll copy passed\n','ir')
    print(json.dumps({'host':str(host),'backends':backends,'artifacts':args.artifacts,'passed':['Struct assignment/declaration/self-assignment/array/field','nested Struct and String value copies','List/Map/Class sharing and independent field rebinding','ordinary/function-value/method parameters and returns','local return lifetime across collection','Any value boundaries']},ensure_ascii=False))
if __name__=='__main__':main()
