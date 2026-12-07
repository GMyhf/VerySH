"""OOP values, source documentation, native DLL export and old plugin ABI."""
from pathlib import Path
import json,shutil,subprocess,tempfile,struct
ROOT=Path(__file__).resolve().parents[1];HOST=ROOT/'dist/runtime/vwtcc.exe';RESULTS=[]
def run(*args,cwd=ROOT,timeout=25):return subprocess.run(list(map(str,args)),cwd=cwd,capture_output=True,timeout=timeout)
def check(p,expected=None):
 assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
 if expected is not None:assert p.stdout.replace(b'\r\n',b'\n')==expected,(p.stdout,p.stderr,expected)
def main():
 with tempfile.TemporaryDirectory(prefix='objects-libraries-',dir=ROOT/'.cache') as folder:
  work=Path(folder);(work/'lib').mkdir();(work/'clean').mkdir()
  for dll in (ROOT/'lib').glob('*.dll'):shutil.copy2(dll,work/'lib'/dll.name)
  def write(name,text):p=work/name;p.parent.mkdir(exist_ok=True,parents=True);p.write_text(text,encoding='gbk');return p
  def modes(name,text,expected):
   p=write(name+'.verysh','Prefix\nDo Load ( & "io" )\n'+text)
   check(run(HOST,p,cwd=work),expected)
   p.write_text(p.read_text(encoding='gbk').replace('Prefix\n','Prefix\nCompile True\n',1),encoding='gbk');check(run(HOST,p,cwd=work),expected)
   exe=work/'clean'/(name+'.exe');shutil.copy2(p.with_suffix('.exe'),exe);check(run(exe,cwd=work/'clean'),expected);RESULTS.append(name)
  modes('contextual_keyword_names','''Var Int Private 99
Var Int Struct 7
Var Int New 4
Def Int Identity Int Self EndDef Return Self
Do Require ( == Identity ( New ) 4 , & "contextual New/Self" )
Def Int Class EndDef Return Private
Do EchoLine ( $ Class () )
Do EchoLine ( $ Struct )
''',b'99\n7\n')
  modes('struct_copy','''Struct Point Field Int X Field Int Y EndStruct
Var Point A New ( Point , 2 , 3 )
Var Point B A
Assign Member X B 99
Do EchoLine ( $ Member X A )
Do EchoLine ( $ Member X B )
Do Require ( != A B , & "value equality" )
''',b'2\n99\n')
  modes('nested_lvalues','''Struct Point Field Int X EndStruct
Struct Pose Field Point Position EndStruct
Var Pose A New ( Pose )
Assign Member X Member Position A 17
Var Pose B A
Assign Member X Member Position B 9
Do EchoLine ( $ Member X Member Position A )
Do EchoLine ( $ Member X Member Position B )
''',b'17\n9\n')
  modes('class_alias_init','''Class Counter
 Private Field Int Value
 Init Int Start EndDef Assign Member Value Self Start
 Public Def Int Add Int N EndDef =-= Assign Member Value Self + Member Value Self N Return Member Value Self
EndClass
Var Counter A New ( Counter , 10 )
Var Counter B A
Do Call Add ( B , 3 )
Do EchoLine ( $ Call Add ( A , 2 ) )
Do Require ( == A B , & "class identity" )
''',b'15\n')
  modes('typed_functions','''Struct Point Field Int X Field Int Y EndStruct
Def Point Shift Point P EndDef =-= Assign Member X P + Member X P 10 Return P
Var Point A New ( Point , 2 , 4 )
Var Point B Shift ( A )
Do EchoLine ( $ Member X A )
Do EchoLine ( $ Member X B )
Def Point Default EndDef Nop
Do EchoLine ( $ Member X Default () )
''',b'2\n12\n0\n')
  modes('polymorphism_base','''Class Actor
 Protected Field Int Health
 Init EndDef Assign Member Health Self 10
 Public Def String Name EndDef Return & "actor"
 Public Def Int Hp EndDef Return Member Health Self
EndClass
Class Tank Extends Actor
 Public Override Def String Name EndDef Return + Call Name ( Base ) & ":tank"
 Public Def Int Damage Int N EndDef =-= Assign Member Health Self - Member Health Self N Return Member Health Self
EndClass
Var Actor A New ( Tank )
Do EchoLine ( Call Name ( A ) )
Def String Describe Actor A EndDef Return Call Name ( A )
Do EchoLine ( Describe ( A ) )
Do Require ( IsA Tank A , & "runtime type" )
Do EchoLine ( $ Call Hp ( A ) )
''',b'actor:tank\nactor:tank\n10\n')
  modes('object_arrays','''Struct Cell Field Int X EndStruct
Class Box Public Field Int X EndClass
Var Cell @ S [ 3 ]
Var Box @ C [ 3 ]
Assign Member X S [ 0 ] 7
Do EchoLine ( $ Member X S [ 1 ] )
Do Require ( IsNull C [ 0 ] , & "class array default" )
Assign C [ 0 ] New ( Box )
Assign Member X C [ 0 ] 8
Do EchoLine ( $ Member X C [ 0 ] )
''',b'0\n8\n')
  modes('class_fields_in_struct','''Class Box Public Field Int X EndClass
Struct Holder Field Box Ref EndStruct
Var Box C New ( Box )
Var Holder A New ( Holder , C )
Var Holder B A
Assign Member X Member Ref B 11
Do EchoLine ( $ Member X Member Ref A )
''',b'11\n')
  modes('string_members_methods','''Class Box
 Public Field String Text
 Init String S EndDef Assign Member Text Self @ S
 Public Def String Get EndDef Return Member Text Self
EndClass
Var Box B New ( Box , & "text" )
Do EchoLine ( Member Text B )
Do EchoLine ( Call Get ( B ) )
''',b'text\ntext\n')
  modes('struct_field_ref_plugin','''Do Load ( & "threads" )
Struct Message Field String Text EndStruct
Var Message M New ( Message )
Var Int Q QueueCreate ( 2 )
Do QueuePush ( Q , & "member-ref" )
Do Require ( QueuePop ( Q , Member Text M , 0 ) , & "pop" )
Do EchoLine ( Member Text M )
Do QueueRelease ( Q )
''',b'member-ref\n')
  modes('cycles_and_gc','''Class Link Public Field Link Next Public Field Int Number EndClass
Var Link Keep New ( Link )
Assign Member Next Keep Keep
Var Int I 0
While < I 2500
 =-= Var Link Temp New ( Link )
 =-= Assign Member Next Temp Temp
     Assign I + I 1
Assign Member Number Keep 42
Do EchoLine ( $ Member Number Member Next Keep )
''',b'42\n')
  modes('object_workers','''Class Box Public Field Int X EndClass
Def Int Worker String S EndDef
 =-= Var Box B New ( Box )
 =-= Assign Member X B 7
     Return Member X B
Var Int T ThreadStart ( & "Worker" , & "" )
Do Require ( ThreadJoin ( T , 2000 ) , & "join" )
Do EchoLine ( ThreadResult ( T ) )
''',b'7\n')
  write('parts/types.verysh','Prefix\nStruct Vector Field Int X EndStruct\nClass Thing Public Field Vector Position EndClass\n')
  modes('imported_types','Import & "parts/types.verysh"\nVar Thing T New ( Thing )\nAssign Member X Member Position T 6\nDo EchoLine ( $ Member X Member Position T )\n',b'6\n')
  modes('source_documents','''Document Twice & "Twice the argument; example Double ( 4 )."
Def Int Twice Int N EndDef Return * N 2
Do EchoLine ( $ Twice ( 3 ) )
Do Require ( > TextLength ( Doc ( & "Twice" ) ) 20 , & "function help" )
''',b'6\n')
  errors={
   'method_string_prefix':'Class A Public Def Int F EndDef Return 1 EndClass Var A V New ( A ) Do EchoLine ( Call F ( V ) )',
   'private_field':'Class A Private Field Int X EndClass Var A V New ( A ) Do EchoLine ( $ Member X V )',
   'protected_field':'Class A Protected Field Int X EndClass Var A V New ( A ) Do EchoLine ( $ Member X V )',
   'private_method':'Class A Private Def Int F EndDef Return 1 EndClass Var A V New ( A ) Do Call F ( V )',
   'null_member':'Class A Public Field Int X EndClass Var A V Null Do EchoLine ( $ Member X V )',
   'null_method':'Class A Public Def Int F EndDef Return 1 EndClass Var A V Null Do Call F ( V )',
   'bad_struct_arity':'Struct S Field Int X Field Int Y EndStruct Var S V New ( S , 1 )',
   'bad_init_arity':'Class A Init Int N EndDef Nop EndClass Var A V New ( A )',
   'bad_object_assignment':'Class A EndClass Class B EndClass Var A V New ( B )',
   'null_struct':'Struct S Field Int X EndStruct Var S V Null',
   'value_cycle':'Struct A Field A Value EndStruct',
   'inheritance_cycle':'Class A Extends B EndClass Class B Extends A EndClass',
   'missing_override':'Class A Public Def Int F EndDef Return 1 EndClass Class B Extends A Public Def Int F EndDef Return 2 EndClass',
   'wrong_override':'Class A Public Def Int F Int N EndDef Return N EndClass Class B Extends A Public Override Def Int F EndDef Return 2 EndClass',
   'override_without_base':'Class A Public Override Def Int F EndDef Return 1 EndClass',
   'field_redeclaration':'Class A Public Field Int X EndClass Class B Extends A Public Field Int X EndClass',
   'primitive_object_compare':'Class A EndClass Var A V Null Do == V 0',
   'private_constructor':'Class A Private Init EndDef Nop EndClass',
   'override_constructor':'Class A Override Init EndDef Nop EndClass',
   'constructor_return':'Class A Init EndDef Return 1 EndClass',
   'bad_export_object':'Class A EndClass Def A Make EndDef Return New ( A ) Export Make',
   'unknown_export':'Export Missing',
   'isa_primitive_type':'Class A EndClass Var A V New ( A ) Do IsA Int V',
  }
  for name,text in errors.items():
   p=write(name+'.verysh','Prefix\n'+text+'\n');r=run(HOST,p,cwd=work);assert r.returncode!=0 and r.stderr,(name,r.stdout,r.stderr);RESULTS.append(name)
  # The module maintains an object internally; only primitive values cross its ABI.
  library=write('counterlib.verysh','''Prefix
Library & "counterlib"
Document Library & "Counter library documentation is stored in this source."
Document Add & "Increase by N and return the persistent total. Example: Add ( 3 )."
Document Greet & "Return a greeting for Name."
Class Counter
 Private Field Int Value
 Public Def Int Add Int N EndDef =-= Assign Member Value Self + Member Value Self N Return Member Value Self
EndClass
Var Counter Instance New ( Counter )
Def Int Add Int N EndDef Return Call Add ( Instance , N )
Def String Greet String Name EndDef Return + & "hello " @ Name
Def Int Fail EndDef Return / 1 0
Export Add
Export Greet
Export Fail
Def Bool Invert Bool B EndDef Return ! B
Export Invert
Def Char NextChar Char C EndDef Return Char + Int C 1
Export NextChar
Def Double Half Double D EndDef Return / D 2
Export Half
Def String TypeDocs EndDef Return Doc ( & "Counter" )
Export TypeDocs
''')
  check(run(HOST,'--dll',library,cwd=work));dll=library.with_suffix('.dll');assert dll.read_bytes()[:2]==b'MZ';shutil.copy2(dll,work/'lib/counterlib.dll');RESULTS.append('compile_script_dll')
  modes('dll_calls_and_state','''Do Load ( & "counterlib" )
Do EchoLine ( $ Add ( 2 ) )
Do EchoLine ( $ Add ( 3 ) )
Do EchoLine ( Greet ( & "world" ) )
Do EchoLine ( $ Invert ( True ) )
Do EchoLine ( $ NextChar ( Char 65 ) )
Do EchoLine ( $ Half ( 10.5 ) )
Do Require ( > TextLength ( TypeDocs () ) 20 , & "DLL internal type docs" )
Do Require ( > TextLength ( Doc ( & "counterlib" ) ) 30 , & "library docs" )
Do Require ( > TextLength ( Doc ( & "Add" ) ) 30 , & "function docs" )
''',b'2\n5\nhello world\nFalse\nB\n5.25\n')
  p=write('dll_failure.verysh','Prefix\nDo Load ( & "counterlib" )\nDo Fail ()\n');r=run(HOST,p,cwd=work);assert r.returncode!=0 and b'zero' in r.stderr.lower(),(r.stdout,r.stderr);RESULTS.append('dll_error_propagation')
  reader=write('readerlib.verysh','''Prefix
Library & "readerlib"
Do Load ( & "io" )
Def String LibraryRead EndDef Return ReadLine ()
Export LibraryRead
Document LibraryRead & "Read from the shared I/O channel."
''')
  check(run(HOST,'--dll',reader,cwd=work));shutil.copy2(reader.with_suffix('.dll'),work/'lib/readerlib.dll')
  caller=write('shared_io.verysh','''Prefix
Do Load ( & "io" )
Do Load ( & "readerlib" )
Do EchoLine ( ReadLine () )
Do EchoLine ( LibraryRead () )
Do EchoLine ( ReadLine () )
''')
  for packed in (False,True):
   if packed:caller.write_text(caller.read_text(encoding='gbk').replace('Prefix\n','Prefix\nCompile True\n',1),encoding='gbk')
   checked=subprocess.run([str(HOST),str(caller)],cwd=work,input=b'first\nsecond\nthird\n',capture_output=True,timeout=25);check(checked,b'first\nsecond\nthird\n')
  RESULTS.append('io_shared_across_script_dll')
  image=bytearray((work/'lib/io.dll').read_bytes());pe=struct.unpack_from('<I',image,0x3c)[0];stamp=struct.unpack_from('<I',image,pe+8)[0];struct.pack_into('<I',image,pe+8,stamp^1);(work/'lib/io.dll').write_bytes(image)
  checked=subprocess.run([str(HOST),str(caller)],cwd=work,input=b'first\nsecond\nthird\n',capture_output=True,timeout=25);check(checked,b'first\nsecond\nthird\n');RESULTS.append('io_shared_after_compatible_rebuild')

  fixture=work/'module_host.exe'
  compiled=run('D:/Code/Dev-Cpp/MinGW64/bin/g++.exe','-m32','-std=c++11','-O2','-static-libgcc','-static-libstdc++',ROOT/'tests/fixtures/script_module_host.cpp','-o',fixture)
  check(compiled);check(run(fixture,dll,cwd=work),b'DLL recovery and reload passed\n');RESULTS.append('cpp_plugin_abi_recovery_and_reload')
  # New library canonical name and both aliases resolve even without output.dll.
  (work/'lib/output.dll').unlink(missing_ok=True)
  check(run(HOST,'--help','io','ReadLine',cwd=work));check(run(HOST,'--help','output','ReadLine',cwd=work));check(run(HOST,'--help','console','ReadLine',cwd=work));RESULTS.append('canonical_io_without_old_dll')
  help_result=run(HOST,'--help','syntax',cwd=work);check(help_result);assert b'Document' in help_result.stdout and b'EndClass' in help_result.stdout and '基础语法'.encode('gbk') in help_result.stdout;RESULTS.append('embedded_core_syntax_docs')
  no_library=write('not_a_library.verysh','Prefix\nNop\n');failed=run(HOST,'--dll',no_library,cwd=work);assert failed.returncode==1 and b'Library' in failed.stderr;RESULTS.append('dll_flag_requires_library')
  # Only libraries and exported functions, never the Markdown documents, are present here.
  check(run(HOST,'--help','counterlib','Add',cwd=work));RESULTS.append('dll_embedded_source_docs')
 (ROOT/'.cache/object-library-check.json').write_text(json.dumps({'passed':len(RESULTS),'checks':RESULTS},indent=2))
 print('PASS',len(RESULTS),'object/DLL/source-documentation scenarios')
if __name__=='__main__':main()
