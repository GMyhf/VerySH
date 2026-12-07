"""Only offline AutoPKU payload/session checks; never accesses real accounts."""
from pathlib import Path
import importlib.util,json,os,shutil,subprocess,sys,tempfile,tomllib
ROOT=Path(__file__).resolve().parents[1]

def load(path,name):
    spec=importlib.util.spec_from_file_location(name,path);module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module);return module

def main():
    pku=load(ROOT/'interop/autopku_bridge.py','pku_managed_test')
    assert pku.dispatch('available',[])
    with tempfile.TemporaryDirectory(prefix='verysh-pku-test-') as directory:
        base=Path(directory)/'移动 后的包';base.mkdir()
        shutil.copy2(ROOT/'interop/autopku_bridge.py',base/'autopku_bridge.py')
        for name in ['runtime.json','package.json']:
            (base/'autopku').mkdir(exist_ok=True);shutil.copy2(ROOT/'interop/autopku'/name,base/'autopku'/name)
        (base/'autopku/bin').mkdir();shutil.copy2(ROOT/'interop/autopku/bin/pku3b.exe',base/'autopku/bin/pku3b.exe')
        moved=load(base/'autopku_bridge.py','pku_moved_test')
        old_cwd=Path.cwd();old_path=os.environ.get('PATH');old_binary=os.environ.get('PKU3B_BINARY')
        try:
            os.chdir(directory);os.environ['PATH']='';os.environ['PKU3B_BINARY']='Z:/does-not-exist/wrong.exe'
            assert moved.dispatch('available',[])
            assert moved.dispatch('version',[]).startswith('pku3b 0.16.1')
            assert str(base) in moved.executable()
        finally:
            os.chdir(old_cwd)
            for key,value in [('PATH',old_path),('PKU3B_BINARY',old_binary)]:
                if value is None:os.environ.pop(key,None)
                else:os.environ[key]=value
        binary=base/'autopku/bin/pku3b.exe';data=bytearray(binary.read_bytes());data[-1]^=1;binary.write_bytes(data)
        assert not moved.dispatch('available',[])
        try:moved.dispatch('version',[]);raise AssertionError('Corrupt backend executed')
        except FileNotFoundError:pass
    try:pku.dispatch('configure',[{'executable':1}]);raise AssertionError('Removed path option accepted')
    except ValueError as error:assert 'timeout' in str(error) and 'Login' in str(error)
    pku.dispatch('configure',[{'timeout':12}]);calls=[];fail=False;actual=pku.subprocess.run
    def fake(cmd,**kwargs):
        calls.append((cmd,kwargs));assert kwargs['stdin']==subprocess.DEVNULL;assert kwargs['timeout']==12
        assert 'fake-password-not-real' not in cmd
        cfg=pku._session['file'];cfg.seek(0);credentials=tomllib.loads(cfg.read());assert credentials['password']=='fake-password-not-real'
        assert cmd[cmd.index('--config')+1]==str(pku._session['config'])
        if fail:return subprocess.CompletedProcess(cmd,1,'','server error fake-password-not-real 123456')
        return subprocess.CompletedProcess(cmd,0,'{"course":[]}' if '--raw' in cmd else '\x1b[32moffline mock\x1b[0m','')
    pku.subprocess.run=fake
    try:
        assert pku.dispatch('login',['test-user','fake-password-not-real','123456'])
        first=pku._session;assert first['config'].exists()
        assert '--cache-dir' in calls[-1][0] and '--otp-code' in calls[-1][0]
        assert pku.dispatch('timetable',[])=={'course':[]}
        fail=True
        try:pku.dispatch('login',['test-user','fake-password-not-real','123456']);raise AssertionError('Login failure ignored')
        except RuntimeError as error:assert 'fake-password-not-real' not in str(error) and '123456' not in str(error)
        assert pku._session is first and first['config'].exists()
        fail=False
        assert pku.dispatch('set_otp',[''])
        assert pku.dispatch('assignments',[True])=='offline mock'
        assert calls[-1][0][-3:]==['assignment','list','--all-term']
        assert pku.dispatch('logout',[]) and not first['config'].exists()
        try:pku.dispatch('announcements',[False]);raise AssertionError('Logged out query reused another account')
        except RuntimeError:pass
    finally:pku.subprocess.run=actual;pku._clear_session()
    native=ROOT/'.cache/cmake-x64/bin/vwtcc.exe'
    with tempfile.TemporaryDirectory(prefix='verysh-pku-code-') as directory:
        source=Path(directory)/'main.verysh';source.write_text('Prefix\nDo Call Load ( & "io" )\nImport PKU & "autopku"\nDo Call EchoLine ( Call From PKU Version () )\nDo Call EchoLine ( $ Call From PKU Available () )\nDo Call From PKU Configure ( Map ( Pair & "timeout" 30 ) )\nDo Call From PKU SetOTP ( & "" )\nDo Call From PKU Logout ()\n',encoding='utf8')
        env=dict(os.environ,VERYSH_MODULE_DIR=str(ROOT/'modules'),VERYSH_PYTHON=str(ROOT/'dist/portable/runtime/python/python.exe'),PKU3B_BINARY='Z:/wrong.exe')
        result=subprocess.run([str(native),str(source)],cwd=directory,env=env,capture_output=True,text=True,encoding='utf8',timeout=20)
        assert result.returncode==0 and 'pku3b 0.16.1' in result.stdout,(result.returncode,result.stdout,result.stderr)
    print('Managed backend relocation, empty PATH/bad override, integrity checks, offline session rollback/cleanup/redaction and native VerySh path-free calls passed.')

if __name__=='__main__':main()
