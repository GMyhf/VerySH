"""VerySh's optional 64-bit CPython sidecar. stdout is reserved for JSON RPC."""
import asyncio,inspect,json,os,queue,sys,threading,traceback,importlib,struct
from concurrent.futures import ThreadPoolExecutor
for stream in (sys.stdin,sys.stdout,sys.stderr):
    if stream is not None and hasattr(stream,'reconfigure'):stream.reconfigure(encoding='utf-8')
if struct.calcsize('P')!=8:raise RuntimeError('VerySh requires an independent 64-bit CPython worker')
protocol=sys.stdout
sys.stdout=sys.stderr if sys.stderr is not None else open(os.devnull,'w',encoding='utf8')
objects={};next_id=1;streams={};pool=ThreadPoolExecutor(max_workers=4)
def keep(obj):
    global next_id
    n=next_id;next_id+=1;objects[n]=obj;return {'$object':n,'class':type(obj).__name__}
def decode(v):
    if isinstance(v,dict):
        if '$object' in v:return objects[v['$object']]
        return {k:decode(x) for k,x in v.items()}
    if isinstance(v,list):return [decode(x) for x in v]
    return v
def encode(v):
    if v is None or isinstance(v,(str,int,float,bool)):return v
    if isinstance(v,(list,tuple)):return [encode(x) for x in v]
    if isinstance(v,dict) and all(isinstance(k,str) for k in v):return {k:encode(x) for k,x in v.items()}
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
        if 'api_key' in options:raise ValueError('Read OPENAI_API_KEY in the local worker; do not pass keys in source code')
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
        reply={'ok':True,'value':result if isinstance(result,dict) and '$object' in result else encode(result)}
        serialized=json.dumps(reply,ensure_ascii=False,allow_nan=False)
    except Exception as e:serialized=json.dumps({'ok':False,'error':str(e),'traceback':traceback.format_exc()},ensure_ascii=False)
    protocol.write(serialized+'\n');protocol.flush()
