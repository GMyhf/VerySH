"""Same validated work in VerySh and Node; report cold and warm separately."""
import argparse,hashlib,json,os,shutil,statistics,subprocess,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CASES={'for_loop':200_000,'while_loop':200_000,'function_calls':100_000,'map_read_write':20_000,'map_remove':5_000}
def bodies(name,n):
    step='Def Int Step ( Int X ) ( Return + % X 17 1 )\n'
    if name=='for_loop':return '',f'Var Int Sum 0\nFor Int I From 0 To {n} ( Assign Sum + Sum % I 17 )\n','Sum',f'let sum=0;for(let i=0;i<n;i++)sum+=i%17;return [sum];',[sum(i%17 for i in range(n))]
    if name=='while_loop':return '',f'Var Int Sum 0\nVar Int I 0\nWhile < I {n} ( Assign Sum + Sum % I 17 Assign I + I 1 )\n','Sum','let sum=0,i=0;while(i<n){sum+=i%17;i++;}return [sum];',[sum(i%17 for i in range(n))]
    if name=='function_calls':return step,f'Var Int Sum 0\nFor Int I From 0 To {n} ( Assign Sum + Sum Call Step ( I ) )\n','Sum','let sum=0;for(let i=0;i<n;i++)sum+=step(i);return [sum];',[sum(i%17+1 for i in range(n))]
    if name=='map_read_write':return '',f'''Var Map M Map ()
For Int I From 0 To {n} ( Do MapSet M + & "key" $ I I )
Var Int Sum 0
For Int I From 0 To {n} ( Assign Sum + Sum MapGet M + & "key" $ I )
For Int I From 0 To {n} ( Do MapSet M + & "key" $ I * I 2 )
Var Int Updated 0
For Int I From 0 To {n} ( Assign Updated + Updated MapGet M + & "key" $ I )
Var Int Present 0
For Int I From 0 To {n} ( If MapHas M + & "key" $ I ( Assign Present + Present 1 ) () )
''','Sum Updated Present MapSize M','const m=new Map();for(let i=0;i<n;i++)m.set("key"+i,i);let sum=0;for(let i=0;i<n;i++)sum+=m.get("key"+i);for(let i=0;i<n;i++)m.set("key"+i,i*2);let updated=0;for(let i=0;i<n;i++)updated+=m.get("key"+i);let present=0;for(let i=0;i<n;i++)if(m.has("key"+i))present++;return [sum,updated,present,m.size];',[n*(n-1)//2,n*(n-1),n,n]
    if name=='map_remove':return '',f'Var Map M Map ()\nFor Int I From 0 To {n} ( Do MapSet M + & "key" $ I I )\nVar Int Removed 0\nFor Int I From 0 To {n} ( If MapRemove M + & "key" $ I ( Assign Removed + Removed 1 ) () )\n','Removed MapSize M','const m=new Map();for(let i=0;i<n;i++)m.set("key"+i,i);let removed=0;for(let i=0;i<n;i++)if(m.delete("key"+i))removed++;return [removed,m.size];',[n,0]
    raise ValueError(name)
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--host',type=Path,default=ROOT/'.cache/cmake-x64/bin/vwtcc.exe');ap.add_argument('--node',default=shutil.which('node'));ap.add_argument('--output',type=Path,required=True);ap.add_argument('--processes',type=int,default=3);ap.add_argument('--warm-runs',type=int,default=3);ap.add_argument('--core-scale',type=int,default=1);ap.add_argument('--numeric',choices=['on','off'],default='on');args=ap.parse_args()
    assert args.node and args.processes>=1 and args.warm_runs>=1 and args.core_scale>=1
    host=args.host.resolve();folder=args.output.parent;folder.mkdir(parents=True,exist_ok=True);report={'host':str(host),'host_sha256':hashlib.sha256(host.read_bytes()).hexdigest(),'node':subprocess.check_output([args.node,'--version'],text=True).strip(),'processes':args.processes,'warm_runs':args.warm_runs,'method':'First invocation is cold; following invocations reuse the same process/function. Body excludes output, includes first-use compilation; wall includes startup. All outputs are checked. VerySh timing has 1 ms resolution.','numeric':args.numeric,'workloads':{}}
    for name,count in CASES.items():
        n=count*args.core_scale if name in ('for_loop','while_loop','function_calls') else count
        defs,body,values,js,expected=bodies(name,n);assert all(-2147483648<=v<=2147483647 for v in expected)
        count=len(expected);runs=args.warm_runs+1
        code='Prefix\nDo Call Load ( & "io" )\n'+defs+'Def List Bench () (\n'+body+'Return List ( '+values+' )\n)\n'+f'''For Int Run From 0 To {runs} (
 Var Int Started Call TickMs ()
 Var List Result Call Bench ()
 Var Int Elapsed - Call TickMs () Started
'''+''.join(f'Do Call EchoLine ( $ ListGet Result {i} )\n' for i in range(count))+'Do Call EchoLine ( $ Elapsed )\n)\n'
        vs=folder/(name+'.verysh');vs.write_text(code,encoding='utf8');script=folder/(name+'.cjs');script.write_text('const {performance}=require("node:perf_hooks");function step(x){return x%17+1;}function bench(n){'+js+'}\nconst samples=[];for(let i=0;i<'+str(runs)+';i++){const start=performance.now();const result=bench('+str(n)+');const elapsed=performance.now()-start;samples.push({result,elapsed});}console.log(JSON.stringify(samples));',encoding='utf8')
        samples={'verysh':[],'javascript':[]};env=dict(os.environ,VERYSH_BACKEND='ir',VERYSH_NUMERIC_JIT='0' if args.numeric=='off' else '1');env.pop('VERYSH_DEBUG_DIR',None)
        for language,command in [('verysh',[str(host),str(vs)]),('javascript',[args.node,str(script)])]:
            for _ in range(args.processes):
                start=time.perf_counter();result=subprocess.run(command,cwd=ROOT,env=env,capture_output=True,text=True,encoding='utf8',timeout=60);wall=(time.perf_counter()-start)*1000;assert result.returncode==0 and not result.stderr,(language,name,result.stdout,result.stderr)
                if language=='verysh':
                    rows=list(map(int,result.stdout.splitlines()));assert len(rows)==runs*(count+1),(name,rows);times=[]
                    for i in range(runs):part=rows[i*(count+1):(i+1)*(count+1)];assert part[:-1]==expected,(name,part,expected);times.append(part[-1])
                else:
                    rows=json.loads(result.stdout);assert all(x['result']==expected for x in rows),(name,rows,expected);times=[x['elapsed'] for x in rows]
                samples[language].append({'cold_ms':times[0],'warm_ms':times[1:],'wall_ms':wall})
        report['workloads'][name]={'iterations':n,'expected':expected,'languages':{language:{'cold_ms':statistics.median(s['cold_ms'] for s in rows),'warm_ms':statistics.median(t for s in rows for t in s['warm_ms']),'wall_ms':statistics.median(s['wall_ms'] for s in rows),'samples':rows} for language,rows in samples.items()}}
        print(name,json.dumps({lang:{k:v for k,v in row.items() if k!='samples'} for lang,row in report['workloads'][name]['languages'].items()}),flush=True)
    args.output.write_text(json.dumps(report,indent=2),encoding='utf8');print(args.output)
if __name__=='__main__':main()
