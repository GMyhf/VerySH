"""VerySh's optional 64-bit CPython sidecar. stdout is reserved for JSON RPC."""
import asyncio,inspect,json,os,queue,sys,threading,traceback,importlib,struct
from pathlib import Path
# CPython's embeddable distribution uses an isolated _pth file and does not add
# the script directory. Keep our bundled adapters discoverable in that mode.
sys.path.insert(0,str(Path(__file__).resolve().parent))
from concurrent.futures import ThreadPoolExecutor
for stream in (sys.stdin,sys.stdout,sys.stderr):
    if stream is not None and hasattr(stream,'reconfigure'):stream.reconfigure(encoding='utf-8')
if struct.calcsize('P')!=8:raise RuntimeError('VerySh requires an independent 64-bit CPython worker')
protocol=sys.stdout
sys.stdout=sys.stderr if sys.stderr is not None else open(os.devnull,'w',encoding='utf8')
objects={};next_id=1;streams={};pool=ThreadPoolExecutor(max_workers=4)
class HandleRef(dict):pass

def keep(obj):
    global next_id
    n=next_id;next_id+=1;objects[n]=obj;return HandleRef({'$object':n,'class':type(obj).__name__})
def decode(v):
    if isinstance(v,dict):
        if set(v)=={'$vsh_map'}:return {k:decode(x) for k,x in v['$vsh_map']}
        if '$object' in v:return objects[v['$object']]
        return {k:decode(x) for k,x in v.items()}
    if isinstance(v,list):return [decode(x) for x in v]
    return v
def encode(v):
    if isinstance(v,HandleRef):return v
    if v is None or isinstance(v,(str,int,float,bool)):return v
    if isinstance(v,(list,tuple)):return [encode(x) for x in v]
    if isinstance(v,dict) and all(isinstance(k,str) for k in v):
        if {'$object','$function','$vsh_map'}&v.keys():return {'$vsh_map':[[k,encode(x)] for k,x in v.items()]}
        return {k:encode(x) for k,x in v.items()}
    return keep(v)
event_loop=asyncio.new_event_loop()
threading.Thread(target=event_loop.run_forever,daemon=True).start()
async def await_value(v):return await v
def resolved(v):return asyncio.run_coroutine_threadsafe(await_value(v),event_loop).result() if inspect.isawaitable(v) else v
def attr(obj,path):
    for part in path if isinstance(path,list) else [path]:obj=getattr(obj,part)
    return obj
def event_stream(stream):
    record={'events':queue.Queue(),'stop':threading.Event(),'stream':stream}
    def read():
        try:
            for event in stream:
                if record['stop'].is_set():break
                kind=event.type
                if kind=='response.output_text.delta':record['events'].put({'type':'delta','text':event.delta})
                elif kind=='response.completed':record['events'].put({'type':'completed','id':event.response.id})
                elif kind in ('error','response.failed'):record['events'].put({'type':'error','message':str(event)})
        except Exception as e:
            if not record['stop'].is_set():record['events'].put({'type':'error','message':str(e)})
        finally:
            stream.close();record['events'].put({'type':'closed'})
    token=keep(record);streams[token['$object']]=record;pool.submit(read);return token
def dispatch(op,args):
    a=[decode(x) for x in args]
    if op=='environment':
        if a[1] is None:os.environ.pop(a[0],None)
        else:os.environ[a[0]]=a[1]
        return True
    if op.startswith('autopku_'):
        from autopku_bridge import dispatch as autopku
        return autopku(op.removeprefix('autopku_'),a)
    if op=='range':return list(range(*a))
    if op=='enumerate':return list(enumerate(a[0]))
    if op=='type_name':return type(a[0]).__name__
    if op=='unique':return list(dict.fromkeys(a[0]))
    if op=='frequencies':
        from collections import Counter
        if not all(isinstance(x,str) for x in a[0]):raise TypeError('Frequencies requires strings')
        return dict(Counter(a[0]))
    if op=='shuffle':
        import random
        result=list(a[0]);random.shuffle(result);return result
    if op=='string_method':return getattr(a[1],a[0])(*a[2])
    if op=='json_dumps':return json.dumps(a[0],**dict({'ensure_ascii':False,'allow_nan':False},**a[1]))
    if op=='json_load':
        with open(a[0],encoding='utf8') as f:return json.load(f)
    if op=='json_save':
        with open(a[0],'w',encoding='utf8') as f:json.dump(a[1],f,ensure_ascii=False,allow_nan=False,indent=2)
        return True
    if op in ('read_text','write_text','append_text','list_directory','make_directory'):
        from pathlib import Path
        path=Path(a[0])
        if op=='read_text':return path.read_text(encoding='utf8')
        if op=='write_text':path.write_text(a[1],encoding='utf8');return True
        if op=='append_text':
            with path.open('a',encoding='utf8') as f:f.write(a[1])
            return True
        if op=='list_directory':return sorted(p.name for p in path.iterdir())
        path.mkdir(parents=True,exist_ok=True);return True
    if op=='time_now':
        from datetime import datetime
        return datetime.now().astimezone().isoformat()
    if op=='time_format':
        import time
        return time.strftime(a[1],time.localtime(a[0]))
    if op in ('regex_match','regex_search'):
        import re
        found=re.fullmatch(a[0],a[1]) if op=='regex_match' else re.search(a[0],a[1])
        if op=='regex_match':return found is not None
        return None if found is None else {'text':found.group(),'start':found.start(),'end':found.end(),'groups':list(found.groups())}
    if op=='import':return importlib.import_module(a[0])
    if op=='attr':return attr(a[0],a[1])
    if op=='call':return resolved(a[0](*a[1],**(a[2] if len(a)>2 else {})))
    if op=='method':return resolved(attr(a[0],a[1])(*a[2],**(a[3] if len(a)>3 else {})))
    if op=='invoke_path':return resolved(attr(importlib.import_module(a[0]),a[1])(*a[2],**a[3]))
    if op=='setattr':setattr(a[0],a[1],a[2]);return True
    if op=='iter':return a[0].__aiter__() if hasattr(a[0],'__aiter__') else iter(a[0])
    if op=='next':
        try:return {'done':False,'value':encode(resolved(a[0].__anext__()) if hasattr(a[0],'__anext__') else next(a[0]))}
        except (StopIteration,StopAsyncIteration):return {'done':True}
    if op=='await':return resolved(a[0])
    if op=='release':
        identifier=args[0]['$object'];obj=objects.pop(identifier)
        if identifier in streams:
            record=streams.pop(identifier);record['stop'].set();record['stream'].close()
        elif hasattr(obj,'close'):obj.close()
        return True
    if op=='openai_client':
        import openai
        if openai.__version__!='2.47.0':raise RuntimeError('Use the locked OpenAI SDK 2.47.0 environment')
        from openai import OpenAI
        options=dict(a[0] if a else {})
        return OpenAI(**options)
    if op=='openai_response':
        options=dict(a[2] if len(a)>2 else {});options.setdefault('model',os.environ.get('OPENAI_MODEL',''))
        if not options['model']:raise ValueError('Configure OPENAI_MODEL or supply a model in the options Map')
        options.setdefault('store',False);return a[0].responses.create(input=a[1],**options).output_text
    if op=='openai_stream':
        options=dict(a[2] if len(a)>2 else {});options.setdefault('model',os.environ.get('OPENAI_MODEL',''))
        if not options['model']:raise ValueError('Configure OPENAI_MODEL or supply a model')
        options['stream']=True;options.setdefault('store',False);return event_stream(a[0].responses.create(input=a[1],**options))
    if op=='next_event':
        try:return a[0]['events'].get(timeout=(a[1] if len(a)>1 else 100)/1000)
        except queue.Empty:return None
    if op=='cancel':a[0]['stop'].set();a[0]['stream'].close();return True
    if op=='signature':
        obj=a[0];return {'name':getattr(obj,'__name__',type(obj).__name__),'signature':str(inspect.signature(obj)),'documentation':inspect.getdoc(obj) or ''}
    if op=='dump':return a[0].model_dump(mode='json') if hasattr(a[0],'model_dump') else vars(a[0])
    raise ValueError('Unknown Python operation: '+op)
for line in sys.stdin:
    try:
        request=json.loads(line);result=dispatch(request['op'],request.get('args',[]))
        # Explicit object references created by streaming and iteration must not be re-registered.
        reply={'ok':True,'value':encode(result)}
        serialized=json.dumps(reply,ensure_ascii=False,allow_nan=False)
    except Exception as e:serialized=json.dumps({'ok':False,'error':str(e),'traceback':traceback.format_exc()},ensure_ascii=False)
    protocol.write(serialized+'\n');protocol.flush()
