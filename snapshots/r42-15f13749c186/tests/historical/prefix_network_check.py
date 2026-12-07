"""Integration checks for prefix functions/imports, actual threads, WebSockets and GL."""
from pathlib import Path
import base64, hashlib, json, os, shutil, socket, struct, subprocess, tempfile, threading, time
ROOT=Path(__file__).resolve().parents[1]
HOST=ROOT/'dist/runtime/vwtcc.exe'
REPORT=[]
def run(*cmd,cwd=ROOT,timeout=25):
 return subprocess.run(list(map(str,cmd)),cwd=cwd,capture_output=True,timeout=timeout)
def good(p,expected=None):
 assert p.returncode==0,(p.returncode,p.stdout,p.stderr)
 if expected is not None: assert p.stdout.replace(b'\r\n',b'\n')==expected,(p.stdout,p.stderr,expected)
def wait_port(port,process):
 # Never connect here: a test connection would consume a real player slot.
 time.sleep(.25)
 assert process.poll() is None,process.communicate()
def freeport():
 with socket.socket() as s:s.bind(('127.0.0.1',0));return s.getsockname()[1]
def recv_exact(s,n):
 b=b''
 while len(b)<n:
  part=s.recv(n-len(b));assert part,'unexpected EOF';b+=part
 return b
def recv_frame(s):
 a,b=recv_exact(s,2);n=b&127
 if n==126:n=struct.unpack('!H',recv_exact(s,2))[0]
 if n==127:n=struct.unpack('!Q',recv_exact(s,8))[0]
 mask=recv_exact(s,4) if b&128 else b'';payload=recv_exact(s,n)
 if mask:payload=bytes(c^mask[i%4] for i,c in enumerate(payload))
 return a&15,payload,bool(b&128)
def send_frame(s,text,opcode=1,fin=True,masked=True):
 data=text.encode('utf8') if isinstance(text,str) else text;n=len(data);mask=os.urandom(4) if masked else b''
 header=bytes([(128 if fin else 0)|opcode,(128 if masked else 0)|(n if n<126 else 126)])
 if n>=126:header+=struct.pack('!H',n)
 s.sendall(header+mask+(bytes(c^mask[i%4] for i,c in enumerate(data)) if masked else data))
def handshake_client(s,port):
 key='dGhlIHNhbXBsZSBub25jZQ=='
 s.sendall(('GET /test HTTP/1.1\r\nHost: localhost:'+str(port)+'\r\nUpgrade: websocket\r\nConnection: keep-alive, Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: '+key+'\r\n\r\n').encode())
 reply=b''
 while b'\r\n\r\n' not in reply:reply+=s.recv(4096)
 assert b'101 Switching Protocols' in reply and b's3pPLMBiTxaQ9kYGzzhZRbK+xOo=' in reply,reply

def main():
 cache=ROOT/'.cache';cache.mkdir(exist_ok=True)
 with tempfile.TemporaryDirectory(prefix='prefix-check-',dir=cache) as td:
  work=Path(td);(work/'lib').mkdir();(work/'clean').mkdir()
  for dll in (ROOT/'lib').glob('*.dll'):shutil.copy2(dll,work/'lib'/dll.name)
  def write(name,body):
   p=work/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(body,encoding='gbk');return p
  def modes(name,body,expected,args=()):
   p=write(name+'.verysh','Prefix\nDo Load ( & "console" )\n'+body)
   good(run(HOST,p,*args,cwd=work),expected)
   p.write_text('Var Bool Compile = True\n'+p.read_text(encoding='gbk'),encoding='gbk')
   good(run(HOST,p,*args,cwd=work),expected)
   target=work/'clean'/(name+'.exe');shutil.copy2(p.with_suffix('.exe'),target)
   good(run(target,*args,cwd=work/'clean'),expected);REPORT.append(name)
  modes('recursive_return','''Def Int Fact Int N EndDef If <= N 1 Return 1 Return * N Fact ( - N 1 )
Def String Greet String S EndDef Return + & "hello " @ S
Do EchoLine ( $ Fact ( 7 ) )
Do EchoLine ( Greet ( & "world" ) )
''',b'5040\nhello world\n')
  modes('default_parameters','Def Add A B EndDef Return + A B\nDo EchoLine ( $ Add ( 1.5 , 2.25 ) )\n',b'3.75\n')
  modes('lexical_scope','''Var Int G 1
Def Int Read EndDef Return G
Def Int Caller EndDef =-= Var Int G 9 Return Read ()
Do EchoLine ( $ Caller () )
Do EchoLine ( $ G )
''',b'1\n1\n')
  modes('loops_and_scope','''Def Int Sum EndDef
 =-= Var Int I 0
 =-= Var Int S 0
 =-= While < I 10
     =-= Assign I + I 1
     =-= If == I 2 Gap Nop
     =-= If == I 6 Break Nop
         Assign S + S I
     Return S
Do EchoLine ( $ Sum () )
Scope =-= Var Int X 99 Do EchoLine ( $ X )
''',b'13\n99\n')
  modes('nested_return','''Def String Find Int N EndDef
 Scope While True If == N 3 Return & "found" Assign N + N 1
Do EchoLine ( Find ( 0 ) )
''',b'found\n')
  modes('prefix_multiline','''=-=
 Var Double X +
  1e2 0.5
 Do EchoLine (
  $ X
 )
''',b'100.5\n')
  modes('arguments','Do EchoLine ( Arg ( 0 ) )\nDo EchoLine ( Arg ( 1 ) )\nDo EchoLine ( $ ArgCount () )\n',b'hello world\na"b\\\n2\n',('hello world','a"b\\'))
  write('shared/common.verysh','Prefix\nDo EchoLine ( & "once" )\nDef Int Twice Int X EndDef Return * X 2\n')
  write('shared/a.verysh','Prefix\nImport & "common.verysh"\n')
  write('shared/b.verysh','Prefix\nImport & "COMMON.verysh"\n')
  modes('diamond_import','Import & "shared/a.verysh"\nImport & "shared/b.verysh"\nDo EchoLine ( $ Twice ( 21 ) )\n',b'once\n42\n')
  modes('user_help','Def Int Identity Int X EndDef Return X\nDo Require ( > TextLength ( Doc ( & "Identity" ) ) 20 , & "missing user docs" )\nDo EchoLine ( & "help-ok" )\n',b'help-ok\n')
  modes('queues_threads','''Do Load ( & "threads" )
Def String Work String Config EndDef
 =-= Do SleepMs ( 50 )
 =-= Do Require ( QueuePush ( IntField ( @ Config , 0 ) , @ Config ) , & "push failed" )
 Return + & "done:" @ Config
Var Int Q QueueCreate ( 8 )
Var Int A ThreadStart ( & "Work" , $ Q )
Var Int B ThreadStart ( & "Work" , $ Q )
Do Require ( ! ThreadJoin ( A , 0 ) , & "worker should still be sleeping" )
Var String S & ""
Do Require ( QueuePop ( Q , S , 2000 ) , & "pop 1" )
Do Require ( QueuePop ( Q , S , 2000 ) , & "pop 2" )
Do Require ( ThreadJoin ( A , 2000 ) , & "join A" )
Do Require ( ThreadJoin ( B , 2000 ) , & "join B" )
Do EchoLine ( ThreadResult ( A ) )
Do EchoLine ( ThreadResult ( B ) )
Do QueueRelease ( Q )
''',b'done:1\ndone:1\n')
  modes('thread_stop','''Def Int Spin String S EndDef While True Nop
Var Int T ThreadStart ( & "Spin" , & "" )
Do ThreadStop ( T )
Do Require ( ThreadJoin ( T , 2000 ) , & "cancel failed" )
Do Require ( TextEqual ( ThreadError ( T ) , & "" ) , & "cancellation error" )
Do EchoLine ( & "stopped" )
''',b'stopped\n')
  modes('thread_cooperative_cleanup','''Do Load ( & "threads" )
Def String Work String Config EndDef
 =-= Do QueuePush ( IntField ( @ Config , 0 ) , & "ready" )
 =-= While ! ThreadStopping () Do SleepMs ( 2 )
 =-= Do QueuePush ( IntField ( @ Config , 0 ) , & "cleaned" )
 Return & "ok"
Var Int Q QueueCreate ( 4 )
Var Int T ThreadStart ( & "Work" , $ Q )
Var String S & ""
Do Require ( QueuePop ( Q , S , 2000 ) , & "ready timeout" )
Do ThreadStop ( T )
Do Require ( ThreadJoin ( T , 2000 ) , & "stop timeout" )
Do Require ( QueuePop ( Q , S , 0 ) , & "cleanup not observed" )
Do EchoLine ( @ S )
Do EchoLine ( ThreadResult ( T ) )
Do QueueRelease ( Q )
''',b'cleaned\nok\n')
  modes('automatic_worker_shutdown','''Def Int Spin String S EndDef While True Nop
Var Int T ThreadStart ( & "Spin" , & "" )
Do SleepMs ( 20 )
Do EchoLine ( & "exiting" )
''',b'exiting\n')
  modes('thread_errors_isolation','''Var Int Private 99
Def Int Bad String S EndDef Return Private
Var Int T ThreadStart ( & "Bad" , & "" )
Do Require ( ThreadJoin ( T , 2000 ) , & "join" )
Do Require ( > TextLength ( ThreadError ( T ) ) 0 , & "variables leaked" )
Do EchoLine ( & "isolated" )
''',b'isolated\n')
  modes('queue_bounds','''Do Load ( & "threads" )
Var Int Q QueueCreate ( 1 )
Do Require ( QueuePush ( Q , & "first" ) , & "push" )
Do Require ( ! QueuePush ( Q , & "second" ) , & "capacity" )
Do QueueClose ( Q )
Var String S & "unchanged"
Do Require ( QueuePop ( Q , S , 0 ) , & "drain" )
Do EchoLine ( @ S )
Do Require ( ! QueuePop ( Q , S , 0 ) , & "closed" )
Do EchoLine ( @ S )
Do QueueRelease ( Q )
''',b'first\nfirst\n')
  bad_cases={
   'return_outside':'Return 1','break_outside':'Break','missing_sequence_child':'=-= Nop',
   'duplicate_def':'Def F EndDef Nop Def F EndDef Nop','arity':'Def F X EndDef Return X Do F ()',
   'recursion_limit':'Def F EndDef Return F () Do F ()',
   'nested_def':'Def A EndDef Def B EndDef Nop',
   'worker_loading':'Def Int Busy String S EndDef While True Nop Var Int T ThreadStart ( & "Busy" , & "" ) Do Load ( & "math" )',
   'bad_worker_signature':'Def Int F Int X EndDef Return X Do ThreadStart ( & "F" , & "" )',
   'released_queue':'Do Load ( & "threads" ) Var Int Q QueueCreate ( 1 ) Do QueueRelease ( Q ) Do QueuePush ( Q , & "x" )',
  }
  for name,body in bad_cases.items():
   p=write(name+'.verysh','Prefix\n'+body+'\n');result=run(HOST,p,cwd=work);assert result.returncode!=0 and result.stderr,(name,result.stdout,result.stderr);REPORT.append(name)
  write('cycle_a.verysh','Prefix\nImport & "cycle_b.verysh"\n');p=write('cycle_b.verysh','Prefix\nImport & "cycle_a.verysh"\n');assert b'Circular Import' in run(HOST,p,cwd=work).stderr;REPORT.append('cycle_detection')
  write('broken.verysh','Prefix\nDo Unknown ()\n');p=write('source_location.verysh','Prefix\nImport & "broken.verysh"\n');result=run(HOST,p,cwd=work);assert b'broken.verysh:2:' in result.stderr,result.stderr;REPORT.append('imported_error_location')
  # Independent Python socket peer checks RFC handshake, masking, UTF-8, fragmentation and ping/pong.
  for compiled in (False,True):
   port=freeport();p=write('ws_server'+str(compiled)+'.verysh',('Var Bool Compile = True\n' if compiled else '')+'''Prefix
Do Load ( & "console" )
Do Load ( & "websocket2" )
Var Int L WsListen ( & "127.0.0.1" , '''+str(port)+''' )
Var Int C WsAccept ( L , 5000 )
Do Require ( != C 0 , & "accept timeout" )
Var String S & "preserve"
Do Require ( ! WsReceive ( C , S , 0 ) , & "poll should time out" )
Do Require ( WsReceive ( C , S , 5000 ) , & "receive timeout" )
Do EchoLine ( @ S )
Do WsSend ( C , @ S )
Do WsClose ( C )
Do WsClose ( L )
''')
   command=[HOST,p]
   if compiled:good(run(HOST,'--compile-only',p,cwd=work));target=work/'clean'/'ws_server.exe';shutil.copy2(p.with_suffix('.exe'),target);command=[target]
   process=subprocess.Popen(list(map(str,command)),cwd=work,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
   try:
    wait_port(port,process)
    with socket.create_connection(('127.0.0.1',port),timeout=5) as peer:
     handshake_client(peer,port);time.sleep(.1)
     send_frame(peer,'中',fin=False);send_frame(peer,b'probe',opcode=9);send_frame(peer,'文:'+('x'*140),opcode=0)
     opcode,data,masked=recv_frame(peer);assert (opcode,data,masked)==(10,b'probe',False)
     opcode,data,masked=recv_frame(peer);assert opcode==1 and data.decode()=='中文:'+('x'*140) and not masked,(opcode,data,masked)
    out,err=process.communicate(timeout=8);assert process.returncode==0,(out,err);assert out.replace(b'\r\n',b'\n')==('中文:'+('x'*140)+'\n').encode('gbk'),out
   finally:
    if process.poll() is None:process.kill();process.wait()
   REPORT.append('websocket_python_peer_'+str(compiled))
  for compiled in (False,True):
   port=freeport();listener=socket.socket();listener.bind(('127.0.0.1',port));listener.listen(1);listener.settimeout(8);errors=[]
   def python_server():
    try:
     with listener:
      peer,_=listener.accept()
      with peer:
       peer.settimeout(6);request=b''
       while b'\r\n\r\n' not in request:request+=peer.recv(4096)
       lines=request.decode().split('\r\n');headers=dict(line.split(': ',1) for line in lines[1:] if ': ' in line)
       key=headers['Sec-WebSocket-Key'];assert len(base64.b64decode(key))==16
       accept=base64.b64encode(hashlib.sha1((key+'258EAFA5-E914-47DA-95CA-C5AB0DC85B11').encode()).digest())
       peer.sendall(b'HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: '+accept+b'\r\n\r\n')
       op,data,masked=recv_frame(peer);assert (op,masked)==(1,True) and data.decode()=='客户端:'+'z'*140,(op,data,masked)
       send_frame(peer,'服务器:',fin=False,masked=False);send_frame(peer,'ping',opcode=9,masked=False);send_frame(peer,'ok',opcode=0,masked=False)
       op,data,masked=recv_frame(peer);assert (op,data,masked)==(10,b'ping',True)
       send_frame(peer,b'\x03\xe8',opcode=8,masked=False)
       op,data,masked=recv_frame(peer);assert (op,data,masked)==(8,b'\x03\xe8',True)
    except Exception as e:errors.append(repr(e))
   worker=threading.Thread(target=python_server,daemon=True);worker.start()
   body='Prefix\nDo Load ( & "console" )\nDo Load ( & "websocket2" )\nVar Int C WsConnect ( & "ws://127.0.0.1:'+str(port)+'/test" , 5000 )\nDo WsSend ( C , & "客户端:'+('z'*140)+'" )\nVar String S & ""\nDo Require ( WsReceive ( C , S , 5000 ) , & "no reply" )\nDo EchoLine ( @ S )\nDo Require ( ! WsReceive ( C , S , 5000 ) , & "close expected" )\nDo Require ( ! WsAlive ( C ) , & "still alive" )\nDo WsClose ( C )\n'
   p=write('ws_client'+str(compiled)+'.verysh',('Var Bool Compile = True\n' if compiled else '')+body)
   command=[HOST,p]
   if compiled:
    good(run(HOST,'--compile-only',p,cwd=work));target=work/'clean'/'ws_client.exe';shutil.copy2(p.with_suffix('.exe'),target);command=[target]
   result=run(*command,cwd=work,timeout=15);worker.join(8);assert not worker.is_alive() and not errors,errors;good(result,'服务器:ok\n'.encode('gbk'));REPORT.append('websocket_python_server_'+str(compiled))
  port=freeport();p=write('ws_bad_mask.verysh','Prefix\nDo Load ( & "websocket2" )\nVar Int L WsListen ( & "127.0.0.1" , '+str(port)+' )\nVar Int C WsAccept ( L , 5000 )\nVar String S & ""\nDo WsReceive ( C , S , 5000 )\n')
  process=subprocess.Popen([str(HOST),str(p)],cwd=work,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
  try:
   wait_port(port,process)
   with socket.create_connection(('127.0.0.1',port),timeout=5) as peer:
    handshake_client(peer,port);send_frame(peer,'invalid unmasked client frame',masked=False);op,data,masked=recv_frame(peer);assert op==8 and data==b'\x03\xea' and not masked
   out,err=process.communicate(timeout=8);assert process.returncode!=0 and b'invalid WebSocket frame' in err,(out,err)
  finally:
   if process.poll() is None:process.kill();process.wait()
  REPORT.append('websocket_rejects_unmasked_client')
  # Both canonical prefix-only compile headers and noncompiled Compile values.
  p=write('canonical.verysh','Prefix\nCompile True\nDo Load ( & "console" )\nDo EchoLine ( $ Compile )\n');good(run(HOST,p,cwd=work),b'True\n');REPORT.append('canonical_compile_header')
  p=write('notcompiled.verysh','Prefix\nCompile False\nDo Load ( & "console" )\nDo EchoLine ( $ Compile )\n');good(run(HOST,p,cwd=work),b'False\n');REPORT.append('canonical_false_header')
  # Render a real depth-tested box and read back pixels, in both execution modes.
  image=work/'scene.bmp'
  modes('opengl_pixels','''Do Load ( & "opengl3d" )
Do GLOpen ( 160 , 120 , & "VerySh OpenGL integration check" )
Do GLBeginFrame ( 0 )
Do GLCamera ( 0 , 0 , 5 , 0 , 0 , 0 )
Do GLBox ( 0 , 0 , 0 , 2 , 2 , 2 , 16711680 )
Do Require ( > GLPixel ( 80 , 60 ) 0 , & "no rendered pixels" )
Do GLSave ( & "'''+str(image).replace('\\','/')+'''" )
Do GLPresent ()
Do GLClose ()
Do GLClose ()
Do EchoLine ( & "gl-ok" )
''',b'gl-ok\n')
  from PIL import Image
  picture=Image.open(image);assert picture.size==(160,120);assert picture.getpixel((80,60))[0]>100;shutil.copy2(image,cache/'opengl-verified.bmp')
 (cache/'prefix-network-check.json').write_text(json.dumps({'passed':len(REPORT),'checks':REPORT},indent=2))
 print('PASS',len(REPORT),'prefix/network/thread/GL scenarios')
if __name__=='__main__':main()
