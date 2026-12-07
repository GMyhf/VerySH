"""Generate real C++/VerySh interfaces from Clang AST; unsupported constructs are reported."""
import argparse,json,os,re,subprocess,shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def find_clang():
 if os.environ.get('CLANG'):return os.environ['CLANG']
 found=shutil.which('clang++')or shutil.which('clang')
 if found:return found
 sdk=Path(os.environ.get('ANDROID_HOME',os.environ.get('ANDROID_SDK_ROOT','D:/Code/Android/Sdk')))
 candidates=sorted((sdk/'ndk').glob('*/toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe'),reverse=True)
 if candidates:return str(candidates[0])
 return 'clang++'
def msvc_includes():
 if os.name!='nt':return []
 import winreg
 install=os.environ.get('VSINSTALLDIR','')
 vswhere=Path(os.environ.get('ProgramFiles(x86)','C:/Program Files (x86)'))/'Microsoft Visual Studio/Installer/vswhere.exe'
 if not install and vswhere.exists():install=subprocess.check_output([str(vswhere),'-latest','-products','*','-requires','Microsoft.VisualStudio.Component.VC.Tools.x86.x64','-property','installationPath'],text=True,encoding='utf8').strip()
 paths=[]
 if install:
  versions=sorted((Path(install)/'VC/Tools/MSVC').glob('*'),reverse=True)
  if versions:paths.append(versions[0]/'include')
 try:
  with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE,r'SOFTWARE\Microsoft\Windows Kits\Installed Roots')as key:kit=Path(winreg.QueryValueEx(key,'KitsRoot10')[0])
  versions=sorted((kit/'Include').glob('*'),reverse=True)
  if versions:paths.extend(versions[0]/part for part in ['ucrt','shared','um','winrt'])
 except OSError:pass
 return [arg for path in paths if path.is_dir()for arg in ['-isystem',str(path)]]
def main():
 p=argparse.ArgumentParser();p.add_argument('--header',required=True);p.add_argument('--name',required=True);p.add_argument('--output',required=True);p.add_argument('--clang',default=find_clang());p.add_argument('--manifest');p.add_argument('--target',choices=['X86','X64'],default='X64');p.add_argument('--clang-arg',action='append',default=[]);a=p.parse_args()
 header=Path(a.header).resolve();out=Path(a.output).resolve();out.mkdir(parents=True,exist_ok=True);manifest=json.loads(Path(a.manifest).read_text(encoding='utf-8-sig')) if a.manifest else {}
 cmd=[a.clang,'--target='+('i686'if a.target=='X86'else'x86_64')+'-pc-windows-msvc','-std=c++17','-fms-extensions',*msvc_includes(),*a.clang_arg,'-fsyntax-only','-Xclang','-ast-dump=json',str(header)]
 result=subprocess.run(cmd,capture_output=True,text=True,encoding='utf8')
 if result.returncode:raise SystemExit(result.stderr)
 ast=json.loads(result.stdout);entries=[];unsupported=[];classes={};pods={};constants={};enums=set()
 def typ(t):
  t=re.sub(r'\bconst\b|\bvolatile\b|[&]','',t).strip()
  return 'std::string' if t.startswith('std::basic_string<char') else t
 primitives={'int','short','unsigned int','unsigned short','long','unsigned long','long long','unsigned long long','float','double','bool','char','signed char','unsigned char','std::string'}
 def walk(node,scope=''):
  k=node.get('kind');name=node.get('name','');children=node.get('inner',[]);loc=node.get('loc',{})
  if loc.get('includedFrom') or loc.get('file',str(header)).replace('\\','/')!=header.as_posix():return
  if k=='NamespaceDecl':
   for n in children:walk(n,scope+name+'::')
  elif k=='EnumDecl':
   enums.add(scope+name);value=-1
   for n in children:
    if n.get('kind')=='EnumConstantDecl':
     def val(x):
      if 'value'in x:return x['value']
      for c in x.get('inner',[]):
       found=val(c)
       if found is not None:return found
     found=val(n);value=int(found) if found is not None else value+1;constants[n['name']]=value
  elif k=='FunctionTemplateDecl' or k=='ClassTemplateDecl':unsupported.append({'cpp':scope+name,'reason':'Templates require a concrete instantiation in the manifest header'})
  elif k=='CXXRecordDecl' and node.get('completeDefinition') and name:
   full=scope+name
   if node.get('bases'):unsupported.append({'cpp':full,'reason':'Inheritance/layout requires an explicit adapter'});return
   if node.get('definitionData',{}).get('isPOD') and node.get('tagUsed')=='struct':pods[full]=[n for n in children if n.get('kind')=='FieldDecl'];return
   classes[full]=node;access='public' if node.get('tagUsed')=='struct' else 'private';user_ctor=any(n.get('kind')=='CXXConstructorDecl' and not n.get('isImplicit')for n in children)
   for n in children:
    if n.get('kind')=='AccessSpecDecl':access=n['access'];continue
    if n.get('isImplicit') or access!='public':continue
    nk=n.get('kind');params=[x for x in n.get('inner',[])if x.get('kind')=='ParmVarDecl'];member=n.get('name','')
    if nk=='CXXConstructorDecl':entries.append(dict(name=name+'_Create',cpp=full,kind='ctor',params=params,result=full+' *'))
    elif nk=='CXXMethodDecl' and not member.startswith('operator'):entries.append(dict(name=name+'_'+member,cpp=full+'::'+member,owner=full,kind='method',static=n.get('storageClass')=='static',params=params,result=n['type']['qualType'].split('(',1)[0].strip()))
    elif nk=='FieldDecl':
     entries.append(dict(name=name+'_Get_'+member,cpp=full+'::'+member,owner=full,kind='get',params=[],result=n['type']['qualType']))
     if 'const'not in n['type']['qualType']:entries.append(dict(name=name+'_Set_'+member,cpp=full+'::'+member,owner=full,kind='set',params=[{'name':'Value','type':n['type']}],result='void'))
   if not user_ctor and not node.get('definitionData',{}).get('isAbstract'):entries.append(dict(name=name+'_Create',cpp=full,kind='ctor',params=[],result=full+' *'))
  elif k=='FunctionDecl' and name and not node.get('isImplicit'):
   if node.get('variadic'):unsupported.append({'cpp':scope+name,'reason':'C variadic functions require an adapter'});return
   entries.append(dict(name=(scope+name).replace('::','__'),cpp=scope+name,kind='function',params=[x for x in children if x.get('kind')=='ParmVarDecl'],result=node['type']['qualType'].split('(',1)[0].strip()))
  elif k=='TranslationUnitDecl':
   for n in children:walk(n,scope)
 walk(ast)
 counts={};generated=[];sources=[];docs=[];helpers=[];aliases=[]
 def q(s):return json.dumps(s,ensure_ascii=True)
 def string(s):return '& "'+s.replace('$','$$').replace('"','$"').replace('\n','$n')+'"'
 def scalar(t,j):
  t=typ(t)
  if t in pods:return 'read_'+t.replace('::','__')+'('+j+')'
  if t in classes:return '*object<'+t+'>('+j+')'
  if t.endswith('*')and typ(t[:-1])in classes:return f'object<{typ(t[:-1])}>({j}).get()'
  if t in ('char *','char*'):return j+'.get_ref<const std::string&>().c_str()'
  if t in enums:return 'static_cast<'+t+'>('+j+'.get<int>())'
  if t in primitives:return j+'.get<'+t+'>()'
  raise ValueError('unsupported type '+t)
 # PODs are transparent Maps with named fields. Unknown layout is never guessed.
 valid_pods={}
 for name,fields in pods.items():
  try:
   if any('['in f['type']['qualType']or ':'in f.get('name','') for f in fields):raise ValueError('POD arrays/bitfields need an adapter')
   assignments=''.join('v.'+f['name']+'='+scalar(f['type']['qualType'],'j.at('+q(f['name'])+')')+';'for f in fields)
   members=','.join('{'+q(f['name'])+',v.'+f['name']+'}'for f in fields)
   helpers.append('static '+name+' read_'+name.replace('::','__')+'(const Json& j){'+name+' v{};'+assignments+'return v;}\nstatic Json write(const '+name+'& v){return Json{'+members+'};}')
   valid_pods[name]=fields
  except ValueError as e:unsupported.append({'cpp':name,'reason':str(e)})
 pods=valid_pods
 for item in entries:
  local_helpers=[]
  try:
   name=item['name'];counts[name]=counts.get(name,0)+1
   if counts[name]>1:name+='__'+str(counts[name])
   owner=item.get('owner');offset=1 if owner and not item.get('static')else 0;args=[];setup='';buffers=[];rules=manifest.get('functions',{}).get(name,manifest.get('functions',{}).get(item['cpp'],{}));paramrules=rules.get('parameters',{})
   for i,param in enumerate(item['params']):
    t=param['type'].get('desugaredQualType',param['type']['qualType']);j=f'args.at({i+offset})';rule=paramrules.get(param.get('name',''),{})
    if 'callback'in rule:
     spec=rule['callback'];params=spec['parameters'];ret=spec.get('result','void')
     if spec.get('lifetime','call')!='call':raise ValueError('Stored callbacks require a library-specific owner-thread/unregister adapter')
     if any(typ(t) not in primitives for t in params) or (ret!='void' and typ(ret) not in primitives):raise ValueError('Unsupported callback signature')
     unique=name+'_callback_'+str(i);declaration=','.join(t+' a'+str(n)for n,t in enumerate(params));values=','.join('a'+str(n)for n in range(len(params)));call='cabi::callback('+unique+'_id,Json::array({'+values+'}))';body=call+';'if ret=='void'else 'return '+call+'.get<'+ret+'>();'
     local_helpers.append('static thread_local uint64_t '+unique+'_id;static '+ret+' '+unique+'('+declaration+'){'+body+'}')
     if spec.get('lifetime','call')=='call':setup+='CallbackGuard guard'+str(i)+'('+unique+'_id,'+j+'.at("$function").get<uint64_t>());'
     else:setup+=unique+'_id='+j+'.at("$function").get<uint64_t>();'
     args.append('&'+unique)
    elif 'buffer'in rule:
     element=rule.get('element',typ(t).rstrip('*').strip());var='buffer'+str(i);setup+='std::vector<'+element+'> '+var+'='+j+'.get<std::vector<'+element+'>>();';args.append(var+'.data()')
     if 'length'in rule:
      count=next(n for n,p in enumerate(item['params'])if p.get('name')==rule['length']);setup+='if('+var+'.size()!=args.at('+str(count+offset)+').get<size_t>())throw std::runtime_error("Buffer length mismatch");'
     if rule['buffer']in('out','inout'):buffers.append((param.get('name',var),var))
    else:args.append(scalar(t,j))
   if item['kind']=='ctor':body='return keep(std::make_shared<'+item['cpp']+'>('+','.join(args)+'));'
   else:
    call=('object<'+owner+'>(args.at(0))->'+item['cpp'].split('::')[-1]if offset else item['cpp'])
    if item['kind']=='get':pass
    elif item['kind']=='set':call+='='+args[0]
    else:call+='('+','.join(args)+')'
    r=typ(item['result']);expr=None
    if r=='void':body=call+';';expr='nullptr'
    elif r in primitives:body='auto value='+call+';';expr='Json(value)'
    elif r in ('char *','char*'):body='auto value='+call+';';expr='value?Json(std::string(value)):Json()'
    elif r in enums:body='auto value='+call+';';expr='Json((int)value)'
    elif r in pods:body='auto value='+call+';';expr='write(value)'
    elif r in classes:body='auto value='+call+';';expr='keep(std::make_shared<'+r+'>(value))'
    elif r.endswith('*')and typ(r[:-1])in classes:
     ct=typ(r[:-1]);ownership=rules.get('result',{}).get('ownership')
     if ownership not in('owned','borrowed'):raise ValueError('pointer result needs owned/borrowed ownership annotation')
     body='auto value='+call+';';expr='keep(std::shared_ptr<'+ct+'>(value'+(',[]('+ct+'*){}'if ownership=='borrowed'else '')+'))'
    else:raise ValueError('unsupported result '+r)
    body+='return '+('Json{{"result",'+expr+'},'+','.join('{'+q(n)+','+v+'}'for n,v in buffers)+'}'if buffers else expr)+';'
   params=(['Object']if offset else [])+[x.get('name')or 'Arg'+str(i)for i,x in enumerate(item['params'])]
   sources.append('if(name=='+q(name)+'){if(args.size()!='+str(len(params))+')throw std::runtime_error("Argument count");'+setup+body+'}')
   if owner and offset:
    member=item['cpp'].split('::')[-1]+(('__'+str(counts[item['name']]))if counts[item['name']]>1 else '')
    selector=('$get:' if item['kind']=='get'else'$method:')+member
    aliases.append('if(name=='+q(selector)+' && objects.at(args.at(0).at("$native").get<long long>()).type==typeid('+owner+'))return dispatch('+q(name)+',args);')
   helpers+=local_helpers;generated.append(dict(name=name,parameters=params,result=item['result'],cpp=item['cpp'],annotations=rules))
   docs.extend(['Def Any '+name+' ( '+' '.join('Any '+n for n in params)+' ) ( Return Native Cpp ( & "'+a.name+'" & "'+name+'" '+' '.join(params)+' ) )','Document '+name+' '+string('Generated Clang binding: '+item['cpp']+'; '+item['result']+' ('+', '.join(p['type']['qualType']for p in item['params'])+')')])
  except (ValueError,StopIteration)as e:unsupported.append({'cpp':item['cpp'],'reason':str(e)})
 code='''#include "@HEADER@"
#include "@SUPPORT@"
#include <memory>
#include <unordered_map>
#include <typeindex>
using cabi::Json;
struct Slot{std::shared_ptr<void> object;std::type_index type;};
static std::unordered_map<long long,Slot> objects;static long long next_id=1;
template<class T> Json keep(std::shared_ptr<T> p){if(!p)return nullptr;long long id=next_id++;objects.emplace(id,Slot{p,typeid(T)});return Json{{"$native",id}};}
template<class T> std::shared_ptr<T> object(const Json& j){auto& slot=objects.at(j.at("$native").get<long long>());if(slot.type!=typeid(T))throw std::runtime_error("Native class type mismatch");return std::static_pointer_cast<T>(slot.object);}
struct CallbackGuard{uint64_t& slot;uint64_t previous;CallbackGuard(uint64_t& s,uint64_t n):slot(s),previous(s){s=n;}~CallbackGuard(){slot=previous;}};
@HELPERS@
static Json dispatch(const std::string& name,const Json& args){if(name=="$release"){objects.erase(args.at(0).at("$native").get<long long>());return true;}if(name=="$method:Release")return dispatch("$release",args);@ALIASES@@BODIES@ throw std::runtime_error("Unknown binding: "+name);}
static int invoke(const char* name,const VshValue* values,size_t count,VshValue* result,VshError* error){return cabi::invoke(dispatch,name,values,count,result,error);}
extern "C" __declspec(dllexport) const VshLibrary* vsh_library_init_v2(){++cabi::clients;static VshLibrary api={2,sizeof(void*)*8,R"META(@METADATA@)META",invoke,cabi::release,cabi::set_host};return &api;}
extern "C" __declspec(dllexport) void vsh_library_close_v2(){std::lock_guard<std::recursive_mutex> lock(cabi::mutex);if(--cabi::clients==0)objects.clear();}
'''
 for key,value in {'HEADER':os.path.relpath(header,out).replace('\\','/'),'SUPPORT':os.path.relpath(ROOT/'lib/cabi_support.h',out).replace('\\','/'),'HELPERS':'\n'.join(helpers),'BODIES':'\n'.join(sources),'ALIASES':'\n'.join(aliases),'METADATA':json.dumps(generated)}.items():code=code.replace('@'+key+'@',value)
 (out/'binding.cpp').write_text(code,encoding='utf8');lines=['Prefix','Document Library & "Clang-generated C++ bindings: '+a.name+'; PODs map to named Maps, classes use explicit NativeObject handles."',*docs]
 for name,fields in pods.items():
  fn=name.replace('::','__')+'_Make';names=[f['name']for f in fields];lines.append('Def Map '+fn+' ( '+' '.join('Any '+n for n in names)+' ) ( Return Map ( '+' '.join('Pair '+string(n)+' '+n for n in names)+' ) )');lines.append('Document '+fn+' '+string('Construct a POD Map for '+name+' with fields '+', '.join(names)));generated.append({'name':fn,'parameters':names,'result':'Map','cpp':name})
 lines+=['Def Bool Release ( NativeObject Object ) ( Return Native Cpp ( & "'+a.name+'" & "$$release" Object ) )','Document Release & "Release an explicitly managed native class instance."'];lines+=['Var Long '+n+' '+str(v)for n,v in constants.items()];lines.append('Export ( '+' '.join([x['name']for x in generated]+list(constants)+['Release'])+' )');(out/'module.verysh').write_text('\n'.join(lines)+'\n',encoding='utf8')
 (out/'bindings.json').write_text(json.dumps({'functions':generated,'unsupported':unsupported,'clang':a.clang,'header':str(header)},indent=2),encoding='utf8');(out/'CMakeLists.txt').write_text('add_library('+a.name+' SHARED binding.cpp)\nset_target_properties('+a.name+' PROPERTIES RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin/lib")\n',encoding='utf8');print(json.dumps({'generated':len(generated),'unsupported':unsupported},indent=2))
if __name__=='__main__':main()
