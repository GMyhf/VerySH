"""Reproducible Windows assessment of all ten Benchmarks Game tasks.

The sources share an algorithm AST, not a computation backend. Every language
executes its own generated kernel. The support DLL only supplies primitives.
"""
import argparse,hashlib,json,os,platform,random,re,shutil,statistics,subprocess,sys,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tests/benchgame'))
from generate import generate
from kernels import KERNELS,VERIFY,ASSESS
from verify import equivalent,commands,FIXTURES
from process_metrics import measure

OFFICIAL={'fannkuchredux':12,'nbody':50000000,'spectralnorm':5500,'mandelbrot':16000,'fasta':25000000,'knucleotide':25000000,'revcomp':25000000,'binarytrees':21,'pidigits':10000,'regexredux':5000000}
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def system_metadata(work):
    import winreg
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE,r'HARDWARE\DESCRIPTION\System\CentralProcessor\0')as key:cpu=winreg.QueryValueEx(key,'ProcessorNameString')[0].strip()
    compiler={}
    for file in (work/'build/CMakeFiles').glob('*/CMakeCXXCompiler.cmake'):
        for name,value in re.findall(r'set\((CMAKE_CXX_COMPILER(?:_VERSION|_ID)?) "([^"]+)"\)',file.read_text(encoding='utf8')):compiler[name]=value
    return {'cpu':cpu,'logical_cpus':os.cpu_count(),'compiler':compiler,'measurement':'Separate processes, high-resolution body timer, Windows Job CPU and peak committed memory; no fixed CPU frequency or cleared caches.'}
def build(work,host):
    started=time.perf_counter()
    for name,source in KERNELS.items():generate(source,work/'programs'/name)
    root=ROOT.as_posix();out=work.as_posix()
    config='cmake_minimum_required(VERSION 3.22)\nproject(VeryShBenchGame LANGUAGES CXX)\nset(CMAKE_CXX_STANDARD 17)\nset(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)\nadd_compile_options(/utf-8 /EHsc)\nadd_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)\n'
    config+=f'set(PCRE2_BUILD_PCRE2_8 ON CACHE BOOL "" FORCE)\nset(PCRE2_BUILD_PCRE2_16 OFF CACHE BOOL "" FORCE)\nset(PCRE2_BUILD_PCRE2_32 OFF CACHE BOOL "" FORCE)\nset(PCRE2_BUILD_PCRE2GREP OFF CACHE BOOL "" FORCE)\nset(PCRE2_BUILD_TESTS OFF CACHE BOOL "" FORCE)\nset(PCRE2_SUPPORT_JIT ON CACHE BOOL "" FORCE)\nset(BUILD_SHARED_LIBS OFF)\nadd_compile_definitions(PCRE2_STATIC=1 PCRE2_CODE_UNIT_WIDTH=8)\nadd_subdirectory("{root}/third_party/pcre2-10.49" pcre2 EXCLUDE_FROM_ALL)\n'
    config+=f'add_library(bench_support SHARED "{root}/tests/benchgame/support.cpp")\nset_target_properties(bench_support PROPERTIES RUNTIME_OUTPUT_DIRECTORY_RELEASE "{out}/lib")\n'
    for name in KERNELS:config+=f'add_executable({name} programs/{name}/main.cpp)\ntarget_include_directories({name} PRIVATE "{root}/tests/benchgame")\n'
    for target in ['bench_support',*KERNELS]:config+=f'target_link_libraries({target} PRIVATE pcre2-8-static)\n'
    (work/'CMakeLists.txt').write_text(config,encoding='utf8')
    cmake=shutil.which('cmake')
    if not cmake:
        cmake=next(line.split('=',1)[1]for line in (ROOT/'.cache/cmake-x64/CMakeCache.txt').read_text(encoding='utf8').splitlines()if line.startswith('CMAKE_COMMAND:INTERNAL='))
    for command in [[cmake,'-S',str(work),'-B',str(work/'build'),'-G','Visual Studio 17 2022','-A','x64'],[cmake,'--build',str(work/'build'),'--config','Release','-j','2']]:
        r=subprocess.run(command,cwd=ROOT,capture_output=True,text=True,encoding='utf8',errors='replace');assert r.returncode==0,(r.stdout[-5000:],r.stderr[-2000:])
    for name in ['io.dll','math.dll']:shutil.copy2(host.parent/'lib'/name,work/'lib'/name)
    return {'elapsed_ms':(time.perf_counter()-started)*1000,'cmake':subprocess.check_output([cmake,'--version'],text=True).splitlines()[0],'cpp_flags':'MSVC Release /O2 /Ob2 /MT /fp:precise; C++17; single-threaded kernels'}

def summarize(rows):
    valid=[r for r in rows if r['status']=='passed']
    if len(valid)!=len(rows):return {'status':next(r['status']for r in rows if r['status']!='passed'),'samples':rows}
    result={'status':'passed','samples':rows}
    for field in ['body_ms','wall_ms','cpu_ms','peak_job_committed_bytes']:
        values=[r[field]for r in valid];result['median_'+field]=statistics.median(values);result['min_'+field]=min(values);result['max_'+field]=max(values)
    return result

def report_markdown(report,destination):
    langs=report['languages'];labels={'verysh':'VerySh','verysh_no_ea':'VerySh 关闭逃逸优化','javascript':'Node.js','python':'Python','cpp':'C++'}
    lines=['# Benchmarks Game 本地评估（2026-10-25）','',
      'Windows x64，本地同机、同算法、单线程比较；覆盖网站列出的全部十项任务。结果属于本项目的实现评估，不是官方榜单，也不能推导所有程序的语言排名。',
      '', '任务与方法来源：[官方任务目录](https://benchmarksgame-team.pages.debian.net/benchmarksgame/)、[测量方法](https://benchmarksgame-team.pages.debian.net/benchmarksgame/how-programs-are-measured.html)。官网使用 Linux/BenchExec；本轮使用 Windows Job Object，未清空文件缓存或隔离其他负载，输入规模也较小，不能直接拼接官方数字。',
      '', '## 实现与公平性','',
      '十个内核写在 `tests/benchgame/kernels.py`，由受限 AST 生成器输出独立的 VerySh、Python、JavaScript 和 C++ 源码；运行时不调用 Python 代算 VerySh 内核。生成源码保存在 `.cache/benchgame/programs/`。四种语言使用相同循环、数值步骤和输出格式；所有树叶与内部节点均实际分配，FASTA 每次更新随机数，k-nucleotide 使用各自标准哈希表。',
      '', 'VerySh 缺少部分字符串原语，因此本评估使用独立的 `bench_support.dll` 提供切片、字节读取、大小写、缓冲 I/O、格式化等基本操作；它不包含任务算法。正则使用 std::regex 绑定；大整数以十进制字符串通过基础加法/小整数乘法/商提取绑定调用。同一套正则和大整数实现也由 C++ 直接使用；Python/Node 使用各自内置实现。相关项目反映库和绑定成本，不能视为纯解释器吞吐量。这个 DLL 只用于评估，不安装进 IDE。',
      '', 'C++ 使用 MSVC Release、C++17、/O2、/Ob2、/MT、默认精确浮点；Node/Python 使用本机版本。动态数组、Map 与类在 C++ 参考实现中通过 shared_ptr 保持与其余实现相同的共享语义，没有预填结果或跳过树构建。详细版本、源码/产物 SHA-256、原始样本在 [JSON 记录](benchmarks-game-2026-10-25.json)。',
      '', '## 校验与规模','',
      '| 任务 | 校验输入 N | 评估输入 N | 官网建议的大输入 N |','| --- | ---: | ---: | ---: |']
    for task in KERNELS:lines.append(f'| {task} | {VERIFY[task]} | {ASSESS[task]} | {OFFICIAL[task]} |')
    lines+=['','DNA 消费任务的 N 指生成输入的 FASTA 参数；官网 regex-redux 大输入以其任务页面为准。校验档逐字节比对下载的官方输出，浮点项目按绝对误差 1e-8 检查；较大档使用通过校验的 Python 实现生成参考输出，其他语言必须与之匹配。官网建议输入远大于本轮输入，未假装完成那些规模。','',
      f'每个配置启动 {report["rounds"]} 个独立进程，按固定随机种子交错语言顺序；每次函数计时都包含该进程第一次执行/JIT。这里没有进程内预热结果。首轮保存并校验输出，后续轮重定向 NUL，源码哈希保持相同。冷启动仅指本轮首次观察，不表示清空操作系统缓存。','',
      '程序体用高分辨率计时，排除解析/库加载和进程启动；整进程计时包含这些成本。CPU 与峰值提交内存来自进程启动前绑定的 Windows Job Object，覆盖子进程；提交内存不是 RSS。CPU 小任务可能低于计数粒度。超时按任务单独记录，不拿超时或失败结果计算加速比。','',
      '## 较大档：程序体毫秒，中位数','', '| 任务 | '+' | '.join(labels[l]for l in langs)+' |','| --- | '+' | '.join('---:'for l in langs)+' |']
    for task,entry in report['workloads'].items():
        row=entry.get('assess',{}).get('languages',{})
        lines.append('| '+task+' | '+' | '.join(f'{row[l]["median_body_ms"]:.3f}'if row.get(l,{}).get('status')=='passed'else row.get(l,{}).get('status','未运行')for l in langs)+' |')
    for field,title in [('wall_ms','整进程毫秒'),('cpu_ms','CPU 毫秒'),('peak_job_committed_bytes','峰值提交内存 MiB')]:
        lines+=['','## 较大档：'+title+'，中位数','','| 任务 | '+' | '.join(labels[l]for l in langs)+' |','| --- | '+' | '.join('---:'for l in langs)+' |']
        for task,entry in report['workloads'].items():
            row=entry.get('assess',{}).get('languages',{});scale=1024**2 if field=='peak_job_committed_bytes'else 1
            lines.append('| '+task+' | '+' | '.join(f'{row[l]["median_"+field]/scale:.3f}'if row.get(l,{}).get('status')=='passed'else row.get(l,{}).get('status','未运行')for l in langs)+' |')
    lines+=['','## 逃逸优化专项','','该专项包含局部 Struct/List/Map、借用参数、返回、闭包、循环引用、异常与字段共享检查。数字是这个样例的分配事件，不是全部 malloc 次数。容器缓冲区、Map 索引和字符串仍可能单独分配。','', '| 配置 | 程序体 ms | 普通堆对象 | 池化对象 | 结构体复制 | 池向系统申请块数 |','| --- | ---: | ---: | ---: | ---: | ---: |']
    for lang,row in report.get('escape_micro',{}).items():
        if row['status']=='passed':
            a=row['samples'][0]['allocations'];lines.append(f'| {labels[lang]} | {row["median_body_ms"]:.3f} | {a["heap_objects"]} | {a["pooled_objects"]} | {a["struct_copies"]} | {a["pool_upstream_blocks"]} |')
    rows=[row for task in report['workloads'].values()for profile in task.values()for row in profile['languages'].values()]
    counts={status:sum(row['status']==status for row in rows)for status in ['passed','timeout']}
    lines+=['',f"本轮共 {len(rows)} 个配置：{counts['passed']} 个完成并通过输出检查，{counts['timeout']} 个达到进程时限。未完成的程序体耗时不参与倍数比较。"]
    for task,profiles in report['workloads'].items():
        for name,profile in profiles.items():
            timed=[labels[l]for l,r in profile['languages'].items()if r['status']=='timeout']
            if timed:lines+=['',f"{task} 的 {name} 档 N={profile['n']}：{'、'.join(timed)} 达到 {report['timeout_seconds']} 秒进程时限。"]
    micro=report.get('escape_micro',{})
    if all(micro.get(l,{}).get('status')=='passed'for l in ['verysh','verysh_no_ea']):
        before,after=micro['verysh_no_ea'],micro['verysh'];old,new=before['samples'][0]['allocations'],after['samples'][0]['allocations']
        lines+=['',f"局部分配专项：普通堆对象 {old['heap_objects']}→{new['heap_objects']}，池化对象 {new['pooled_objects']}，结构体复制 {old['struct_copies']}→{new['struct_copies']}，GC 次数 {old['collections']}→{new['collections']}；池向上游申请 {new['pool_upstream_blocks']} 个块。",
          '',f"程序体中位数 {before['median_body_ms']:.1f}→{after['median_body_ms']:.1f} ms，开启组范围 {after['min_body_ms']:.1f}–{after['max_body_ms']:.1f} ms；CPU 中位数 {before['median_cpu_ms']:.3f}→{after['median_cpu_ms']:.3f} ms，峰值提交内存 {before['median_peak_job_committed_bytes']/1024**2:.2f}→{after['median_peak_job_committed_bytes']/1024**2:.2f} MiB。分配事件下降不等同于整进程内存或 CPU 的稳定下降。"]
    lines+=['','更广任务的开启/关闭样本范围与原始记录一并公开，不由专项样例推断普遍加速。正则项的 C++/VerySh 使用同源基础函数，但编译单元、调用边界和库实现不同，不能把某一项的优势归为语言整体优势。', '',
      '从源码推断，下一阶段的重点是普通调用/参数帧、List 取写与对象字段的类型化降低，以及 GC 扫描成本；当前 GC 根据登记对象数量的模数触发，在保留较大活对象图时可能反复扫描。这里尚未用 CPU 采样分解各自占比，不把推断当作已测出的热点百分比。']
    lines+=['','## 范围与下一步','',
      '逃逸优化只覆盖能证明安全的局部对象，返回值、未知调用、捕获、容器别名和对象图需要保留的对象仍走普通堆路径；binary-trees 的树节点必须逃逸到父节点，本轮没有把它替换成无分配公式。仅有数值循环接近 Node 的微基准，不能推广到这些包含调用、容器、字段和分配的任务。',
      '', '本轮未测官网全部语言、官方最大输入、SIMD/多线程特化、IDE 大文件交互、长期服务、能耗、代理 token 用量或其他机器；没有把十项微基准称为真实应用的全面代表。较小任务可能主要测到启动/绑定成本，需结合程序体和进程两张表。',
      '', '复现：`python tests/benchmarks_game.py --rounds 3 --timeout 30`。需要现有 MSVC/CMake、Node 与 Python；工具不会安装或升级它们。使用 `--skip-build` 复用本轮生成程序；缩小范围时可用 `--tasks`、`--profiles` 并指定 `--output .cache/benchgame/subset.json`，避免覆盖完整记录。完整原始记录包含各轮的最小/中位/最大值和分配计数，未采集或保存环境凭据。']
    if report.get('chart'):lines+=['','![程序体时间与峰值提交内存对照]('+report['chart']+')','图中误差线为本轮最小/最大值，超时项目不绘制已完成耗时或内存柱。']
    destination.write_text('\n'.join(lines).replace('benchmarks-game-2026-10-25.json',report.get('record_file','benchmarks-game-2026-10-25.json'))+'\n',encoding='utf8')

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--host',type=Path,default=ROOT/'.cache/cmake-x64/bin/vwtcc.exe');ap.add_argument('--output',type=Path,default=ROOT/'docs/benchmarks-game-2026-10-25.json');ap.add_argument('--rounds',type=int,default=3);ap.add_argument('--timeout',type=int,default=30);ap.add_argument('--skip-build',action='store_true');ap.add_argument('--tasks',nargs='+',default=list(KERNELS));ap.add_argument('--profiles',nargs='+',choices=['verify','assess'],default=['verify','assess']);args=ap.parse_args();assert args.rounds>=1
    work=ROOT/'.cache/benchgame';work.mkdir(exist_ok=True);host=args.host.resolve();node=shutil.which('node');assert node,'Node is required for this comparison'
    build_info=build(work,host)if not args.skip_build else {'reused':True}
    # Refresh ABI-dependent libraries even when benchmark sources are reused.
    for name in ['io.dll','math.dll']:shutil.copy2(host.parent/'lib'/name,work/'lib'/name)
    langs=['verysh','verysh_no_ea','javascript','python','cpp'];report={'date':'2026-10-25','platform':platform.platform(),'rounds':args.rounds,'timeout_seconds':args.timeout,'memory_limit_bytes':1024**3,'languages':langs,'versions':{'python':sys.version,'node':subprocess.check_output([node,'--version'],text=True).strip(),'verysh_sha256':sha(host)},'build':build_info,'record_file':args.output.name,'sources':{},'workloads':{}}
    for name in KERNELS:report['sources'][name]={file.name:sha(file)for file in (work/'programs'/name).iterdir()if file.suffix in ['.py','.cpp','.cjs','.verysh']}
    report['support']={name:sha(work/'lib'/name)for name in ['bench_support.dll','io.dll','math.dll']}
    report['system']=system_metadata(work)
    report['support_sources']={name:sha(ROOT/'tests/benchgame'/name)for name in ['support.h','support.cpp','generate.py','kernels.py']}
    report['fixture_sources']=json.loads((FIXTURES/'sources.json').read_text())
    for name,metadata in report['fixture_sources'].items():assert sha(FIXTURES/name)==metadata['sha256']
    data_large=work/'input10000.txt'
    with data_large.open('wb')as out:
        r=subprocess.run([sys.executable,str(work/'programs/fasta/main.py'),'10000'],stdout=out,stderr=subprocess.PIPE);assert r.returncode==0
    env=dict(os.environ,VERYSH_LIBRARY_DIR=str(work/'lib'),VERYSH_BACKEND='ir',VERYSH_NUMERIC_JIT='1');env.pop('VERYSH_DEBUG_DIR',None)
    def execute(task,profile,language,round_index,cmd,input_path,expected):
        stem=f'{task}-{profile}-{language}-{round_index}';error=work/(stem+'.stderr');output=work/(stem+'.stdout')if round_index==0 else None;stats=work/(stem+'.allocations.jsonl')
        if stats.exists():stats.unlink()
        settings=dict(env,VERYSH_ESCAPE_ANALYSIS='0'if language=='verysh_no_ea'else'1')
        if language.startswith('verysh'):settings['VERYSH_ALLOCATION_STATS']=str(stats)
        sample=measure(cmd,ROOT,settings,input_path,output,error,args.timeout);sample['round']=round_index
        if sample['status']=='passed':
            try:sample['body_ms']=json.loads(error.read_text(encoding='utf8'))['body_ms']
            except (ValueError,KeyError):sample['status']='invalid_timing';sample['error']=error.read_text(encoding='utf8')[:1500]
            if round_index==0:
                actual=output.read_bytes();sample['output_sha256']=hashlib.sha256(actual).hexdigest()
                if expected is not None and not equivalent(task,actual,expected):sample['status']='invalid_output';sample['output_preview']=repr(actual[:200])
            if stats.exists():sample['allocations']=max((json.loads(line)for line in stats.read_text().splitlines()),key=lambda r:r['heap_objects']+r['pooled_objects'])
        else:sample['error']=error.read_text(encoding='utf8',errors='replace')[:1500]
        return sample,output
    def save():
        args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
    rng=random.Random(719)
    for task in args.tasks:
        report['workloads'][task]={}
        for profile in args.profiles:
            n=(VERIFY if profile=='verify'else ASSESS)[task];input_path=FIXTURES/(task+'-input.txt')if task in ('knucleotide','revcomp','regexredux')and profile=='verify'else data_large if task in ('knucleotide','revcomp','regexredux')else None
            expected=(FIXTURES/(task+'-output.txt')).read_bytes()if profile=='verify'else None
            entry={'n':n,'input_sha256':sha(input_path)if input_path else None,'languages':{}};raw={l:[]for l in langs};cmds=commands(work,host,task,n);cmds['verysh_no_ea']=cmds['verysh'];cmds['javascript'][0]=node
            for iteration in range(args.rounds):
                order=langs[:];rng.shuffle(order)
                if iteration==0 and expected is None:order.remove('python');order.insert(0,'python')
                for language in order:
                    if raw[language]and raw[language][-1]['status']!='passed':continue
                    sample,path=execute(task,profile,language,iteration,cmds[language],input_path,expected);raw[language].append(sample)
                    if expected is None and language=='python'and iteration==0:
                        assert sample['status']=='passed',sample;expected=path.read_bytes()
                entry['languages']={l:summarize(rows)for l,rows in raw.items()if rows};report['workloads'][task][profile]=entry;save()
            print(task,profile,json.dumps({l:({'body_ms':round(r['median_body_ms'],3),'peak_mib':round(r['median_peak_job_committed_bytes']/1024**2,2)}if r['status']=='passed'else r['status'])for l,r in entry['languages'].items()}),flush=True)
    sys.path.insert(0,str(ROOT/'tests'));from escape_analysis_check import SOURCE
    micro=work/'escape-micro.verysh';micro.write_text(SOURCE.replace('Do Call Load ( & "io" )','Do Call Load ( & "io" )\nDo Call Load ( & "bench_support" )\nVar Double BenchStarted Call BClock ()',1).replace('Call LocalWork ( 2000 ) 6015000','Call LocalWork ( 20000 ) 600150000')+'Do Call Flush ()\nDo Call BReport ( BenchStarted )\n',encoding='utf8')
    report['escape_micro']={}
    for language in ['verysh_no_ea','verysh']:
        rows=[]
        for iteration in range(args.rounds):rows.append(execute('escape_micro','local',language,iteration,[host,micro],None,b'escape checks passed\n')[0])
        report['escape_micro'][language]=summarize(rows)
    save()
    if any(row.get('status')=='passed'for task in report['workloads'].values()for row in task.get('assess',{}).get('languages',{}).values()):
        try:
            from plot import render
            stem='benchmarks-game'if args.output.resolve()==(ROOT/'docs/benchmarks-game-2026-10-25.json').resolve()else args.output.stem
            render(report,args.output.parent,stem);report['chart']=stem+'.png';save()
        except ImportError:print('Optional matplotlib chart unavailable; tables and raw samples are complete.')
    report_markdown(report,ROOT/'docs/BENCHMARKS_GAME.md'if args.output.resolve()==(ROOT/'docs/benchmarks-game-2026-10-25.json').resolve()else args.output.with_suffix('.md'));print(args.output)
    assert all(row['status'] in ('passed','timeout')for entry in report['workloads'].values()for profile in entry.values()for row in profile['languages'].values()),'A configuration failed correctness or execution checks; see the explicit statuses'
    assert all(row['status']=='passed'for entry in report['workloads'].values()for row in entry.get('verify',{}).get('languages',{}).values()),'Official correctness configuration did not complete'
if __name__=='__main__':main()
