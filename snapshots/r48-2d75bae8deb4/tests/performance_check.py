"""Windows same-algorithm benchmark with separate cold-build and cached runs."""
import argparse,hashlib,json,os,platform,random,shutil,statistics,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tests'))
from benchmarks_game import build,sha,system_metadata,summarize
from benchgame.kernels import KERNELS,VERIFY,ASSESS
from benchgame.verify import equivalent,commands,FIXTURES
from benchgame.process_metrics import measure
LARGE={'fannkuchredux':9,'nbody':100000,'spectralnorm':500,'mandelbrot':1000,'fasta':100000,'knucleotide':100000,'revcomp':100000,'binarytrees':16,'pidigits':1000,'regexredux':100000}

def main():
 ap=argparse.ArgumentParser();ap.add_argument('--resume',action='store_true');ap.add_argument('--cold-only',action='store_true');ap.add_argument('--refresh-native',action='store_true');ap.add_argument('--rounds',type=int,default=3);ap.add_argument('--skip-build',action='store_true');ap.add_argument('--tasks',nargs='+',default=list(KERNELS));ap.add_argument('--profiles',nargs='+',default=['verify','assess','throughput']);ap.add_argument('--output',type=Path,default=ROOT/'docs/benchmarks/native-2026-10-25.json');args=ap.parse_args()
 host=ROOT/'.cache/cmake-x64/bin/vwtcc.exe';work=ROOT/'.cache/benchgame';out=ROOT/'.cache/phase0720';out.mkdir(exist_ok=True);node=shutil.which('node');assert node
 build_info={'reused':True}if args.skip_build else build(work,host)
 for name in ['io.dll','math.dll']:shutil.copy2(host.parent/'lib'/name,work/'lib'/name)
 report={'date':'2026-10-25','rounds':args.rounds,'platform':platform.platform(),'languages':['verysh','vm','javascript','python','cpp'],'system':system_metadata(work),'versions':{'python':sys.version,'node':subprocess.check_output([node,'--version'],text=True).strip(),'verysh_sha256':sha(host)},'build':build_info,'cold':{},'workloads':{},'sources':{},'support':{n:sha(work/'lib'/n)for n in ['io.dll','math.dll','bench_support.dll']},'native_sources':{n:sha(ROOT/n)for n in ['tools/native_codegen.py','include/native_kernel_runtime.h','src/native.cpp','src/objects.cpp','src/native_cpp_tier.h','src/native_cpp_build.h','include/native_kernel_abi.h','include/gc_trace.h']},'regex_engine':'PCRE2 10.49 JIT, shared source for VerySh and C++ primitives'}
 env=dict(os.environ,VERYSH_LIBRARY_DIR=str(work/'lib'),VERYSH_BACKEND='ir',VERYSH_NUMERIC_JIT='1',VERYSH_ESCAPE_ANALYSIS='1',VERYSH_NATIVE_CACHE=str(out/('cold-final-cache'if args.cold_only else'bench-cache')))
 env['PYTHONINTMAXSTRDIGITS']='0'
 if (args.resume or args.refresh_native or args.cold_only) and args.output.exists():
  previous=json.loads(args.output.read_text(encoding='utf8'));assert previous['rounds']==args.rounds and (all(previous['versions'][k]==report['versions'][k]for k in ['python','node'])if args.refresh_native else previous['versions']==report['versions'])and (args.refresh_native or previous['native_sources']==report['native_sources'])and previous['support']==report['support'],'Resume inputs changed'
  if args.refresh_native:
   (out/'before-final-native.json').write_text(json.dumps(previous,indent=2)+'\n',encoding='utf8')
   previous['prior_native_sources']=previous['native_sources'];previous['native_sources']=report['native_sources']
   previous['baseline_vm_sha256']=previous.get('baseline_vm_sha256',previous['versions']['verysh_sha256']);previous['versions']=report['versions']
   previous['reused_samples']={'languages':['vm','python','cpp'],'reason':'Typed SDK, code generator and native dispatch thread guard changed; VM samples ran with native dispatch disabled before that guard. Reference binaries, inputs, source and support DLL are unchanged. VerySh and Node.js were remeasured together for all three profiles.'}
  report=previous
 report['python_int_max_str_digits']=0
 for n in ['VERYSH_DEBUG_DIR','VERYSH_NATIVE_UNIT','VERYSH_NATIVE_DUMP']:env.pop(n,None)
 def save():
  args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
 def run(task,profile,lang,iteration,n,input_path,expected,timeout=30):
  stem=f'{task}-{profile}-{lang}-{iteration}';stdout=out/(stem+'.stdout');stderr=out/(stem+'.stderr');stats=out/(stem+'.native.jsonl');alloc=out/(stem+'.alloc.jsonl')
  for file in [stats,alloc]:file.unlink(missing_ok=True)
  settings=dict(env,VERYSH_NATIVE_CPP='0'if lang=='vm'else'1',VERYSH_NATIVE_STATS=str(stats),VERYSH_ALLOCATION_STATS=str(alloc))
  cmds=commands(work,host,task,n);cmds['vm']=cmds['verysh'];cmds['javascript'][0]=node
  sample=measure(cmds[lang],ROOT,settings,input_path,stdout,stderr,timeout);sample['round']=iteration
  if sample['status']=='passed':
   try:sample['body_ms']=json.loads(stderr.read_text(encoding='utf8'))['body_ms']
   except (ValueError,KeyError):sample.update(status='invalid_timing',error=stderr.read_text(encoding='utf8',errors='replace')[:1000])
   actual=stdout.read_bytes();sample['output_sha256']=hashlib.sha256(actual).hexdigest()
   if expected is not None and not equivalent(task,actual,expected):sample.update(status='invalid_output',preview=repr(actual[:300]))
   if stats.exists():sample['native']=[json.loads(x)for x in stats.read_text().splitlines()]
   if alloc.exists():sample['allocations']=max((json.loads(x)for x in alloc.read_text().splitlines()),key=lambda r:r['heap_objects']+r['pooled_objects']+r['native_objects'])
   if lang=='verysh':assert any(x['calls']for x in sample.get('native',[])),(task,'Native tier was not exercised',sample)
  else:sample['error']=stderr.read_text(encoding='utf8',errors='replace')[:2000]
  assert sample['status']in('passed','timeout'),sample
  return sample,stdout
 for n in [10000,100000]:
  file=out/f'input{n}.txt'
  with file.open('wb')as stream:subprocess.run([sys.executable,str(work/'programs/fasta/main.py'),str(n)],stdout=stream,check=True)
 rng=random.Random(720)
 for task in args.tasks:
  report['sources'][task]={p.name:sha(p)for p in (work/'programs'/task).iterdir()if p.suffix in('.verysh','.cpp','.cjs','.py')}
  expected=(FIXTURES/(task+'-output.txt')).read_bytes();input_small=FIXTURES/(task+'-input.txt')if task in('knucleotide','revcomp','regexredux')else None
  if args.cold_only or args.refresh_native or task not in report['cold']:
   cold,_=run(task,'cold','verysh',0,VERIFY[task],input_small,expected,120);report['cold'][task]=cold;save()
  cold=report['cold'][task]
  print(task,'cold',round(cold.get('body_ms',-1),3),'wall',round(cold['wall_ms'],1),'build',round(sum(x['build_ms']for x in cold.get('native',[])),1),flush=True)
  if args.cold_only:continue
  report['workloads'].setdefault(task,{})
  for profile in args.profiles:
   if not args.refresh_native and profile in report['workloads'][task]:
    done=report['workloads'][task][profile]['languages']
    if all(r['status']=='passed'and len(r['samples'])==args.rounds for r in done.values()):continue
   n={'verify':VERIFY,'assess':ASSESS,'throughput':LARGE}[profile][task];input_path=input_small if profile=='verify'else out/f'input{100000 if profile=="throughput"else 10000}.txt'if task in('knucleotide','revcomp','regexredux')else None
   expected=(FIXTURES/(task+'-output.txt')).read_bytes()if profile=='verify'else None
   langs=['verysh','javascript','python','cpp']if profile=='throughput'else report['languages'];raw={l:[]for l in langs}
   if args.refresh_native:
    previous=report['workloads'][task][profile]['languages']
    raw={l:[]if l in('verysh','javascript')else previous[l]['samples']for l in langs}
    if profile!='verify':
     file=out/f'{task}-{profile}-python-0.stdout';assert sha(file)==previous['python']['samples'][0]['output_sha256'];expected=file.read_bytes()
   for iteration in range(args.rounds):
    order=['verysh','javascript']if args.refresh_native else langs[:];rng.shuffle(order)
    if expected is None:order.remove('python');order.insert(0,'python')
    for lang in order:
     sample,path=run(task,profile,lang,iteration,n,input_path,expected,60 if profile=='throughput'else 30);raw[lang].append(sample)
     if expected is None:assert lang=='python'and sample['status']=='passed';expected=path.read_bytes()
    entry={'n':n,'languages':{l:summarize(r)for l,r in raw.items()}};report['workloads'][task][profile]=entry;save()
   print(task,profile,{l:round(r['median_body_ms'],3)if r['status']=='passed'else r['status']for l,r in entry['languages'].items()},flush=True)
 report['reference_binaries']={n:sha(work/'build/Release'/(n+'.exe'))for n in args.tasks}
 if args.cold_only:
  for task,profiles in report['workloads'].items():
   key=next(Path(x['path']).name for x in report['cold'][task]['native']if x['calls'])
   for profile in profiles.values():
    for sample in profile['languages']['verysh']['samples']:
     assert next(Path(x['path']).name for x in sample['native']if x['calls'])==key,(task,'stale native sample')
   for profile in profiles.values():profile['native_fingerprint']=key
 save();assert all(r['status']=='passed'for t in report['workloads'].values()for p in t.values()for r in p['languages'].values());print(args.output,flush=True)
if __name__=='__main__':main()
