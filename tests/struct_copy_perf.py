"""Reuse existing small core workloads; measure only the changed VerySh host."""
import argparse,json,os,statistics,subprocess,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--output',type=Path,required=True);ap.add_argument('--compare',type=Path);args=ap.parse_args();host=ROOT/'.cache/cmake-x64/bin/vwtcc.exe'
    suite=ROOT/'.cache/benchmarks/micro-tuned-v3-core';reference=json.loads((suite/'results.json').read_text());result={}
    for name,case in reference['workloads'].items():
        samples=[]
        for _ in range(3):
            started=time.perf_counter();r=subprocess.run([str(host),str(suite/(name+'.verysh'))],cwd=ROOT,env=dict(os.environ,VERYSH_BACKEND='ir'),capture_output=True,text=True,encoding='utf8',timeout=20)
            wall=(time.perf_counter()-started)*1000;assert r.returncode==0 and not r.stderr,(name,r.stdout,r.stderr)
            lines=r.stdout.splitlines();assert list(map(int,lines[:-1]))==case['expected'],(name,r.stdout);samples.append({'body_ms':int(lines[-1]),'wall_ms':wall})
        result[name]={'samples':samples,'body_ms':statistics.median(s['body_ms'] for s in samples),'wall_ms':statistics.median(s['wall_ms'] for s in samples)}
    args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(result,indent=2),encoding='utf8')
    print(json.dumps({'current':result,'before':json.loads(args.compare.read_text()) if args.compare else None}))
if __name__=='__main__':main()
