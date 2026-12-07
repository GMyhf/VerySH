"""One local server startup and draft execution check against the built package."""
from pathlib import Path
import json,socket,subprocess,sys,time,urllib.request
package=Path(sys.argv[1]).resolve()
with socket.socket() as probe:probe.bind(('127.0.0.1',0));port=probe.getsockname()[1]
server=subprocess.Popen([str(package/'verysh-studio-server'),'--serve','--port',str(port)],cwd=package,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
def request(body):
    req=urllib.request.Request(f'http://127.0.0.1:{port}/api',data=json.dumps(body).encode(),headers={'Content-Type':'application/json','X-VerySh-Request':'studio','Origin':f'http://127.0.0.1:{port}'})
    return json.load(urllib.request.urlopen(req,timeout=15))
try:
    assert 'VerySh Studio:' in server.stdout.readline()
    assert 'VerySh Studio' in urllib.request.urlopen(f'http://127.0.0.1:{port}/').read().decode()
    ready=request({'action':'ready'})['value'];assert ready['platform']=='linux' and ready['nativeCompiler'] is True and ready['runtimeBackend']=='shared-ir'
    source='Prefix\nDo Call Load ( & "io" )\nImport Py & "python"\nDo Call EchoLine ( $ Call From From Py Basic Sum ( List ( 4 5 6 ) ) )\n'
    reply=request({'action':'runDraft','path':'main.verysh','files':{'main.verysh':source}});assert reply['ok'],reply
    identifier=reply['value']['id'];output=''
    for _ in range(600):
        reply=request({'action':'poll','id':identifier});assert reply['ok'],reply;value=reply['value'];output+=value['output']
        if value['done']:
            assert value['code']==0,value
            if '15' in output:break
        time.sleep(.05)
    assert output.strip()=='15',(output,ready,reply)
    print('Linux packaged Studio: HTTP startup, shared syntax readiness, native export capability flag and Python-library draft execution passed.')
finally:server.terminate();server.wait(timeout=5)
