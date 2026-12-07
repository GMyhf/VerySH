"""Local mock transport for the official SDK and the CPython worker; no API credits."""
import json,os,subprocess,sys,threading,time
from http.server import ThreadingHTTPServer,BaseHTTPRequestHandler
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def response(text='hello'):
 return {'id':'resp_mock','object':'response','created_at':1,'status':'completed','model':'mock-model','output':[{'id':'msg_mock','type':'message','status':'completed','role':'assistant','content':[{'type':'output_text','text':text,'annotations':[]}]}]}
class Handler(BaseHTTPRequestHandler):
 def log_message(self,*args):pass
 def do_POST(self):
  payload=json.loads(self.rfile.read(int(self.headers['Content-Length'])));assert self.path=='/v1/responses';text=payload['input'];stream=payload.get('stream',False)
  if text=='fail':
   self.send_response(400);self.send_header('Content-Type','application/json');self.end_headers();self.wfile.write(json.dumps({'error':{'message':'mock failure','type':'invalid_request_error','code':'mock'}}).encode());return
  self.send_response(200);self.send_header('Content-Type','text/event-stream'if stream else'application/json');self.end_headers()
  if not stream:self.wfile.write(json.dumps(response('你好，😀')).encode());return
  try:
   count=100 if text=='cancel' else 2
   for i in range(count):
    event={'type':'response.output_text.delta','delta':['你','好'][i%2],'item_id':'msg_mock','output_index':0,'content_index':0,'sequence_number':i};self.wfile.write(('event: response.output_text.delta\ndata: '+json.dumps(event)+'\n\n').encode());self.wfile.flush();time.sleep(0.02)
   event={'type':'response.completed','response':response(),'sequence_number':count};self.wfile.write(('event: response.completed\ndata: '+json.dumps(event)+'\n\n').encode());self.wfile.flush()
  except (BrokenPipeError,ConnectionResetError,ConnectionAbortedError):pass
def main():
 server=ThreadingHTTPServer(('127.0.0.1',0),Handler);threading.Thread(target=server.serve_forever,daemon=True).start();env=dict(os.environ,OPENAI_API_KEY='mock-local-key',OPENAI_MODEL='mock-model',PYTHONIOENCODING='utf8',NO_PROXY='127.0.0.1,localhost',no_proxy='127.0.0.1,localhost');p=subprocess.Popen([sys.executable,'-u',str(ROOT/'interop/python_worker.py')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,encoding='utf8',env=env)
 def call(op,*args,expect_error=False):
  p.stdin.write(json.dumps({'op':op,'args':args},ensure_ascii=False)+'\n');p.stdin.flush();reply=json.loads(p.stdout.readline());assert reply['ok']!=expect_error,reply
  if expect_error:assert 'Traceback' in reply['traceback'];return reply['error']
  return reply['value']
 try:
  math=call('import','math');assert call('method',math,['isclose'],[1,1.0001],{'rel_tol':0.01})is True
  assert call('method',math,['sqrt'],[-1],{},expect_error=True)
  iterator=call('iter',[1,2]);assert call('next',iterator)=={'done':False,'value':1};call('release',iterator);call('next',iterator,expect_error=True)
  asyncio=call('import','asyncio');assert call('method',asyncio,['sleep'],[0],{'result':42})==42
  client=call('openai_client',{'base_url':f'http://127.0.0.1:{server.server_port}/v1','max_retries':0});assert call('openai_response',client,'normal',{})=='你好，😀'
  stream=call('openai_stream',client,'normal',{});events=[]
  for _ in range(20):
   e=call('next_event',stream,100)
   if e:events.append(e)
   if e and e['type']=='closed':break
  assert ''.join(e['text']for e in events if e['type']=='delta')=='你好';assert any(e['type']=='completed'for e in events);call('release',stream)
  stream=call('openai_stream',client,'cancel',{});call('next_event',stream,100);call('cancel',stream);call('release',stream)
  assert 'mock failure'in call('openai_response',client,'fail',{},expect_error=True);call('release',client);call('release',math)
  print('CPython: kwargs, object release, exception traceback, async, official SDK text, Unicode, stream, cancel and error passed (local mock only)')
 finally:
  p.stdin.close();p.wait(timeout=10);server.shutdown()
if __name__=='__main__':main()
