"""One local WebSocket client/server exchange per native platform."""
from pathlib import Path
import argparse,base64,hashlib,os,socket,struct,subprocess,tempfile,threading,time
ROOT=Path(__file__).resolve().parents[1]
TEXT='中文😀'
def header(sock):
    out=b''
    while not out.endswith(b'\r\n\r\n'):
        b=sock.recv(1)
        if not b:raise EOFError('header')
        out+=b
    return out.decode()
def read(sock,n):
    out=b''
    while len(out)<n:
        part=sock.recv(n-len(out))
        if not part:raise EOFError('frame')
        out+=part
    return out
def frame(sock):
    first,second=read(sock,2);n=second&127
    if n==126:n=struct.unpack('!H',read(sock,2))[0]
    mask=read(sock,4) if second&128 else b'\0'*4
    data=read(sock,n);return first&15,bytes(x^mask[i%4] for i,x in enumerate(data))
def send(sock,text,masked):
    data=text.encode();mask=b'abcd';sock.sendall(bytes([0x81,len(data)|(128 if masked else 0)])+(mask if masked else b'')+bytes(x^(mask[i%4] if masked else 0) for i,x in enumerate(data)))
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--host',required=True,type=Path);args=ap.parse_args();host=args.host.resolve();env=dict(os.environ,VERYSH_LIBRARY_DIR=str(host.parent/'lib'))
    with tempfile.TemporaryDirectory() as folder:
        work=Path(folder);errors=[]
        def guarded(fn):
            try:fn()
            except Exception as error:errors.append(error)
        with socket.socket() as listener:
            listener.bind(('127.0.0.1',0));listener.listen();listener.settimeout(10);port=listener.getsockname()[1]
            def server():
                with listener.accept()[0] as peer:
                    peer.settimeout(10);request=header(peer);key=next(line.split(':',1)[1].strip() for line in request.splitlines() if line.lower().startswith('sec-websocket-key:'))
                    accepted=base64.b64encode(hashlib.sha1((key+'258EAFA5-E914-47DA-95CA-C5AB0DC85B11').encode()).digest()).decode()
                    peer.sendall(f'HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: {accepted}\r\n\r\n'.encode());assert frame(peer)==(1,TEXT.encode());send(peer,TEXT,False);frame(peer)
            thread=threading.Thread(target=lambda:guarded(server));thread.start()
            source='''Prefix
Do Call Load ( & "io" )
Do Call Load ( & "websocket2" )
Var Int S Call WsConnect ( Call Arg ( 0 ) 3000 )
Do Call WsSend ( S & "中文😀" )
Var String Text & ""
Do Call Require ( Call WsReceive ( S Text 3000 ) & "receive timeout" )
Do Call EchoLine ( @ Text )
Do Call WsClose ( S )
''';file=work/'client.verysh';file.write_text(source,encoding='utf8')
            result=subprocess.run([str(host),str(file),f'ws://127.0.0.1:{port}/'],env=env,capture_output=True,text=True,encoding='utf8',timeout=15);thread.join(12)
            assert result.returncode==0 and result.stdout==TEXT+'\n' and not result.stderr,(result.returncode,result.stdout,result.stderr)
            assert not errors and not thread.is_alive(),errors
        with socket.socket() as probe:probe.bind(('127.0.0.1',0));port=probe.getsockname()[1]
        source='''Prefix
Do Call Load ( & "io" )
Do Call Load ( & "websocket2" )
Var Int L Call WsListen ( & "127.0.0.1" Call IntField ( Call Arg ( 0 ) 0 ) )
Var Int S Call WsAccept ( L 5000 )
Var String Text & ""
Do Call Require ( Call WsReceive ( S Text 3000 ) & "receive timeout" )
Do Call WsSend ( S @ Text )
Do Call EchoLine ( @ Text )
Do Call WsClose ( S )
Do Call WsClose ( L )
''';file=work/'server.verysh';file.write_text(source,encoding='utf8')
        child=subprocess.Popen([str(host),str(file),str(port)],env=env,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,encoding='utf8')
        try:
            deadline=time.monotonic()+10
            while True:
                try:peer=socket.create_connection(('127.0.0.1',port),timeout=1);break
                except OSError:
                    if time.monotonic()>deadline:raise
                    time.sleep(.02)
            with peer:
                peer.settimeout(5);peer.sendall(b'GET / HTTP/1.1\r\nHost: localhost\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n');assert '101' in header(peer);send(peer,TEXT,True);assert frame(peer)==(1,TEXT.encode());frame(peer)
            out,err=child.communicate(timeout=10);assert child.returncode==0 and out==TEXT+'\n' and not err,(out,err)
        finally:
            if child.poll() is None:child.kill();child.wait()
    print('WebSocket shared implementation: local client/server handshakes, masking, UTF-8 exchange and close passed.')
if __name__=='__main__':main()
