"""Focused package/Python checks; AI requests use a local mock only."""
from pathlib import Path
import os,subprocess,sys,tempfile,threading
from http.server import ThreadingHTTPServer
from python_bridge_check import Handler
ROOT=Path(__file__).resolve().parents[1]

def main():
    with tempfile.TemporaryDirectory(prefix='python-packages-',dir=ROOT/'.cache') as directory:
        folder=Path(directory)
        env=dict(os.environ,VERYSH_MODULE_DIR=str(ROOT/'modules'),VERYSH_PYTHON=str(ROOT/'dist/runtime/python/python.exe'),NO_PROXY='127.0.0.1,localhost',no_proxy='127.0.0.1,localhost')
        def run(arch,path,success=True,input_text=None):
            configured=dict(env,VERYSH_LIBRARY_DIR=str(ROOT/f'.cache/cmake-{arch}/bin/lib'))
            result=subprocess.run([str(ROOT/f'.cache/cmake-{arch}/bin/vwtcc.exe'),str(path)],cwd=folder,env=configured,capture_output=True,text=True,encoding='utf8',timeout=30,input=input_text)
            assert (result.returncode==0)==success,(result.returncode,result.stdout,result.stderr)
            return result.stdout.replace('\r\n','\n'),result.stderr
        source='''Prefix
Do Call Load ( & "io" )
Import Py & "python"
Var Map Value Map ( Pair & "$$object" 7 Pair & "$$function" 8 Pair & "$$vsh_map" List ( 1 2 ) )
Var String Encoded Call From From Py Json Dumps ( Value )
Var Map Decoded Call From From Py Json Loads ( @ Encoded )
Do Call EchoLine ( $ MapGet Decoded & "$$object" )
Do Call EchoLine ( $ MapGet Decoded & "$$function" )
Do Call EchoLine ( $ ListSize MapGet Decoded & "$$vsh_map" )
Var Func ParseJson Function From From Py Json Loads
Do Call EchoLine ( $ MapGet Call Value ParseJson ( & "{$"answer$":42}" ) & "answer" )
Try ( Do Call From From Py Json Loads ( & "bad json" ) ) Catch Error E ( Do Call EchoLine ( & "caught-json" ) )
'''
        check=folder/'reserved.verysh';check.write_text(source,encoding='utf8')
        pkg=folder/'package';pkg.mkdir();(pkg/'module.verysh').write_text('Prefix\nImport Child & "child"\nExport ( Child )\n',encoding='utf8')
        (pkg/'child.verysh').write_text('Prefix\nDef Int PublicValue () ( Return 41 )\nDef Int PrivateValue () ( Return 99 )\nExport ( PublicValue )\n',encoding='utf8')
        public=folder/'public.verysh';public.write_text('Prefix\nDo Call Load ( & "io" )\nImport P & "package"\nDo Call EchoLine ( $ Call From From P Child PublicValue () )\n',encoding='utf8')
        private=folder/'private.verysh';private.write_text(public.read_text(encoding='utf8').replace('PublicValue','PrivateValue'),encoding='utf8')
        for arch in ['x64','x86']:
            result,_=run(arch,ROOT/'samples/python/basics.verysh');assert result.startswith('10\n') and '小明😀' in result and '\n9\n' in result
            run(arch,ROOT/'samples/python/json_files.verysh');assert '中文😀' in (folder/'python-demo.json').read_text(encoding='utf8')
            assert run(arch,check)[0]=='7\n8\n2\n42\ncaught-json\n'
            assert run(arch,public)[0]=='41\n';assert 'does not export' in run(arch,private,False)[1]
        server=ThreadingHTTPServer(('127.0.0.1',0),Handler);threading.Thread(target=server.serve_forever,daemon=True).start()
        env.update(OPENAI_API_KEY='mock-local-key',OPENAI_MODEL='mock-model',OPENAI_BASE_URL=f'http://127.0.0.1:{server.server_port}/v1')
        try:
            assert '你好，😀' in run('x64',ROOT/'samples/python/openai_text.verysh')[0]
            assert '你好' in run('x64',ROOT/'samples/python/openai_stream.verysh')[0]
            assert run('x64',ROOT/'samples/python/openai_chat.verysh',input_text='hello\nsecond\n/exit\n')[0].count('你好，😀')==2
        finally:server.shutdown()
    print('x64/x86: nested packages, private exports, Python basics, JSON/UTF-8/files/reserved keys and function values passed; OpenAI examples passed via localhost mock.')
if __name__=='__main__':main()
