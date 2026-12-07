"""Generate prefix modules from CPython signatures; opaque instances stay in the worker."""
import argparse,inspect,importlib,json,re
from pathlib import Path

def main():
 p=argparse.ArgumentParser();p.add_argument('module');p.add_argument('--output',required=True);p.add_argument('--manifest');a=p.parse_args()
 module=importlib.import_module(a.module);manifest=json.loads(Path(a.manifest).read_text(encoding='utf8')) if a.manifest else {};names=manifest.get('exports',[n for n in vars(module) if not n.startswith('_')]);lines=['Prefix',f'Document Library & "Generated Python module: {a.module}; CPython 64-bit worker, UTF-8 values and explicit object handles."'];exports=[];report=[]
 def string(s):return '& "'+s.replace('$','$$').replace('"','$"').replace('\n','$n')+'"'
 def generate(name,path,obj,instance=False):
  try:signature=str(inspect.signature(obj))
  except (ValueError,TypeError) as e:report.append({'symbol':'.'.join(path),'reason':str(e)});return
  prefix='PythonObject Object ' if instance else '';params=prefix+'List Args Map Keywords'
  operation='& "method" Object List ( '+string(path[-1])+' )' if instance else '& "invoke_path" '+string(a.module)+' List ( '+' '.join(map(string,path))+' )'
  lines.append(f'Def Any {name} ( {params} ) ( Return Native Python ( {operation} Args Keywords ) )')
  lines.append('Document '+name+' '+string(signature+'\n'+(inspect.getdoc(obj) or '')[:3500]));exports.append(name)
 for name in names:
  if not re.fullmatch(r'[A-Za-z_]\w*',name):report.append({'symbol':name,'reason':'Unsupported prefix name'});continue
  obj=getattr(module,name)
  if callable(obj):generate(name,[name],obj)
  if inspect.isclass(obj):
   for member,value in vars(obj).items():
    if member.startswith('_'):continue
    if inspect.isfunction(value) or inspect.ismethoddescriptor(value):generate(name+'_'+member,[name,member],value,True)
    elif isinstance(value,property):
     key=name+'_Get_'+member;lines.extend([f'Def Any {key} ( PythonObject Object ) ( Return Native Python ( & "attr" Object List ( {string(member)} ) ) )','Document '+key+' '+string(inspect.getdoc(value) or 'Python property getter')]);exports.append(key)
     if value.fset:
      key=name+'_Set_'+member;lines.extend([f'Def Bool {key} ( PythonObject Object Any Value ) ( Return Native Python ( & "setattr" Object {string(member)} Value ) )','Document '+key+' & "Python property setter"']);exports.append(key)
 lines.append('Export ( '+' '.join(exports)+' )');output=Path(a.output);output.parent.mkdir(parents=True,exist_ok=True);output.write_text('\n'.join(lines)+'\n',encoding='utf8');output.with_suffix('.bindings.json').write_text(json.dumps({'module':a.module,'exports':exports,'unsupported':report},ensure_ascii=False,indent=2),encoding='utf8');print(json.dumps({'generated':len(exports),'unsupported':len(report)}))
if __name__=='__main__':main()
