"""New library services: explicit OpenAI config and offline AutoPKU adapter."""
from pathlib import Path
import json,os,subprocess,sys,tempfile,threading
from http.server import ThreadingHTTPServer
from python_bridge_check import Handler
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'interop'))
import autopku_bridge as pku
def main():
    server=ThreadingHTTPServer(('127.0.0.1',0),Handler);threading.Thread(target=server.serve_forever,daemon=True).start()
    env={k:v for k,v in os.environ.items() if not k.startswith('OPENAI_')};env.update(VERYSH_MODULE_DIR=str(ROOT/'modules'),VERYSH_PYTHON=sys.executable)
    try:
        with tempfile.TemporaryDirectory() as directory:
            folder=Path(directory)
            (folder/'main.verysh').write_text((ROOT/'samples/python/openai_config/main.verysh').read_text(encoding='utf8'),encoding='utf8')
            config=(ROOT/'samples/python/openai_config/settings.verysh').read_text(encoding='utf8').replace('YOUR_API_KEY','mock-explicit-key').replace('YOUR_MODEL','mock-model').replace('https://api.openai.com/v1',f'http://127.0.0.1:{server.server_port}/v1')
            (folder/'settings.verysh').write_text(config,encoding='utf8')
            runner=[str(ROOT/'.cache/cmake-x64/bin/vwtcc.exe')] if os.name=='nt' else [str(ROOT/'.cache/cmake-linux/bin/vwtcc')]
            result=subprocess.run([*runner,str(folder/'main.verysh')],env=env,capture_output=True,text=True,encoding='utf8',timeout=30)
            assert result.returncode==0 and '你好，😀' in result.stdout and not result.stderr,result
        assert pku.dispatch('info',[])['commit']=='8ecdff716ddddacd2346394fb96f93e637df8786'
        paths=pku.dispatch('workflows',[]);assert 'sub-skills/tasks/sync-notices.md' in paths
        assert '# ' in pku.dispatch('workflow',[paths[0]])
        try:pku.dispatch('workflow',['../package.json']);raise AssertionError('Path traversal accepted')
        except ValueError:pass
        calls=[];actual=pku.subprocess.run;actual_binary=pku.executable
        def fake(cmd,**kwargs):
            calls.append((cmd,kwargs));return subprocess.CompletedProcess(cmd,0,'{"course":[]}' if '--raw' in cmd else '\x1b[32m完成😀\x1b[0m','')
        pku.subprocess.run=fake;pku.executable=lambda:'managed-pku3b'
        try:
            pku.dispatch('configure',[{'timeout':12}])
            assert pku.dispatch('assignments',[True])=='完成😀'
            assert calls[-1][0][-3:]==['assignment','list','--all-term']
            assert calls[-1][1]['stdin']==subprocess.DEVNULL and calls[-1][1]['timeout']==12
            assert pku.dispatch('timetable',[])=={'course':[]}
            try:pku.dispatch('announcement',['--help']);raise AssertionError('Option injection accepted')
            except ValueError:pass
        finally:pku.subprocess.run=actual;pku.executable=actual_binary
    finally:server.shutdown()
    print('OpenAI local-config template passed with all OPENAI_* variables absent (localhost mock); AutoPKU pinned metadata/docs, path boundaries, command arguments and JSON decoding passed offline.')
if __name__=='__main__':main()
