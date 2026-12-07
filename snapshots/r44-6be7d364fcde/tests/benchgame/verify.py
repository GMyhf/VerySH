import argparse,json,os,subprocess,sys,time
from pathlib import Path
from kernels import KERNELS,VERIFY
ROOT=Path(__file__).resolve().parents[2]
FIXTURES=Path(__file__).parent/'fixtures'
def equivalent(name,actual,expected):
    if name!='mandelbrot':actual=actual.replace(b'\r\n',b'\n');expected=expected.replace(b'\r\n',b'\n')
    if name in('nbody','spectralnorm'):
        try:return len(actual.split())==len(expected.split())and all(abs(float(a)-float(b))<=1e-8 for a,b in zip(actual.split(),expected.split()))
        except ValueError:return False
    return actual==expected
def commands(work,host,name,n):
    folder=work/'programs'/name
    return {'python':[sys.executable,str(folder/'main.py'),str(n)],'cpp':[str(work/'build/Release'/(name+'.exe')),str(n)],'javascript':['node',str(folder/'main.cjs'),str(n)],'verysh':[str(host),str(folder/'main.verysh'),str(n)]}
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--languages',nargs='+',default=['python','cpp','javascript','verysh']);ap.add_argument('--tasks',nargs='+',default=list(KERNELS));ap.add_argument('--timeout',type=int,default=40);args=ap.parse_args();work=ROOT/'.cache/benchgame';path=work/'verification.json';results=json.loads(path.read_text())if path.exists()else{}
    for name in args.tasks:
        expected=(FIXTURES/(name+'-output.txt')).read_bytes();input_path=FIXTURES/(name+'-input.txt');data=input_path.read_bytes()if input_path.exists()else b'';rows=results.setdefault(name,{})
        for language in args.languages:
            cmd=commands(work,ROOT/'.cache/cmake-x64/bin/vwtcc.exe',name,VERIFY[name])[language];start=time.perf_counter()
            try:
                r=subprocess.run(cmd,cwd=ROOT,env=dict(os.environ,VERYSH_LIBRARY_DIR=str(work/'lib')),input=data,capture_output=True,timeout=args.timeout)
                passed=r.returncode==0 and equivalent(name,r.stdout,expected)
                rows[language]={'status':'passed'if passed else'failed','wall_ms':(time.perf_counter()-start)*1000,'exit':r.returncode,'stderr':r.stderr.decode('utf8',errors='replace')[:1200]}
                if not passed:rows[language]['output']=repr(r.stdout[:500]);(work/(name+'-'+language+'-bad.bin')).write_bytes(r.stdout)
            except subprocess.TimeoutExpired:rows[language]={'status':'timeout'}
            print(name,language,json.dumps(rows[language]),flush=True);path.write_text(json.dumps(results,indent=2),encoding='utf8')
    assert all(results[t][l]['status']=='passed'for t in args.tasks for l in args.languages),path
if __name__=='__main__':main()
