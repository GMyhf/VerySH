"""Plot observed benchmark distributions; never invent unmeasured language data."""
import argparse,csv,hashlib,json,math,statistics
from importlib.metadata import distribution,version
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
from matplotlib.ticker import MaxNLocator
from plotly.offline import get_plotlyjs

ROOT=Path(__file__).resolve().parents[1]
LANGUAGES={'verysh':('VerySH 原生','#087f8c'),'vm':('VerySH 普通运行时','#ba6831'),'javascript':('Node.js','#4267b2'),'python':('Python','#9565ac'),'cpp':('C++ / MSVC','#63746b')}
SHORT={'verysh':'VSH 原生','vm':'VSH 普通','javascript':'Node.js','python':'Python','cpp':'C++'}
PROFILES={'verify':'校验档','assess':'中档','throughput':'较大档','cold':'首次构建'}
COMMON={
 'body_ms':('程序体耗时','ms',1),
 'wall_ms':('整进程耗时','ms',1),
 'cpu_ms':('进程族 CPU 时间','ms',1),
 'peak_job_committed_bytes':('峰值提交内存','MiB',1024**2),
 'processes':('进程族进程数','个',1),
}
ALLOC={
 'heap_objects':('普通堆对象分配','次',1),'pooled_objects':('局部池对象分配','次',1),
 'struct_copies':('结构体复制','次',1),'elided_copies':('结构体转移 / 省去复制','次',1),
 'pool_upstream_blocks':('局部池申请系统内存块','块',1),'pool_upstream_bytes':('局部池申请系统字节','MiB',1024**2),
 'collections':('普通运行时 GC','次',1),'gc_scanned':('普通运行时扫描对象','个',1),
 'gc_edges':('普通运行时扫描引用边','条',1),'gc_reclaimed':('普通运行时回收对象','个',1),
 'gc_ms':('普通运行时 GC 时间','ms',1),'native_objects':('原生区域逻辑对象分配','个',1),
 'native_aux':('原生区域辅助对象分配','个',1),'native_collections':('原生区域 GC','次',1),
 'native_scanned':('原生区域扫描对象','个',1),'native_reclaimed':('原生区域回收对象','个',1),
 'native_gc_ms':('原生区域 GC 时间','ms',1),
}
METRICS={**COMMON,**ALLOC,'build_ms':('原生代码生成 / 编译时间','ms',1)}
ABBR=['fannkuch','nbody','spectral','mandel','fasta','knuc','revcomp','trees','pidigits','regex']

def load(source):
    data=json.loads(source.read_text(encoding='utf8'));rows=[];tasks=list(data['workloads'])
    for task,profiles in data['workloads'].items():
        for profile,entry in profiles.items():
            for language,result in entry['languages'].items():
                for sample in result['samples']:
                    assert sample['status']=='passed',(task,profile,language,sample['status'])
                    rows.append(row(task,profile,language,entry['n'],sample))
    for task,sample in data.get('cold',{}).items():
        assert sample['status']=='passed'
        rows.append(row(task,'cold','verysh',data['workloads'][task]['verify']['n'],sample))
    for task,profiles in data['workloads'].items():
        for profile,entry in profiles.items():
            for language,result in entry['languages'].items():assert len(result['samples'])==data['rounds'],(task,profile,language)
    return data,rows,tasks

def row(task,profile,language,n,sample):
    values={k:sample[k]/m[2]for k,m in COMMON.items()if k in sample}
    values.update({k:v/METRICS[k][2]for k,v in sample.get('allocations',{}).items()if k in ALLOC})
    if 'native'in sample:values['build_ms']=sum(s['build_ms']for s in sample['native'])
    assert all(math.isfinite(v)and v>=0 for v in values.values())
    return {'task':task,'profile':profile,'language':language,'round':sample['round']+1,'n':n,'values':values}

def values(rows,task,profile,language,metric):
    return [r['values'][metric]for r in rows if r['task']==task and r['profile']==profile and r['language']==language and metric in r['values']]

def axis_scale(ax,series):
    all_values=[v for group in series for v in group];positive=[v for v in all_values if v>0]
    if not positive:ax.set_ylim(0,1);return
    if max(positive)/min(positive)>15:
        if any(v==0 for v in all_values):ax.set_yscale('symlog',linthresh=min(positive)/2);ax.set_ylim(bottom=0)
        else:ax.set_yscale('log')
    elif any(v==0 for v in all_values):ax.set_ylim(bottom=0)
    ax.yaxis.set_major_locator(MaxNLocator(5))if ax.get_yscale()=='linear'else None

def observations(ax,x,ys,color,width=.18):
    if not ys:return
    mid=statistics.median(ys);ax.vlines(x,min(ys),max(ys),color=color,linewidth=1.5,alpha=.75)
    ax.hlines(mid,x-width,x+width,color=color,linewidth=2.6)
    for i,v in enumerate(ys):ax.scatter(x+(i-(len(ys)-1)/2)*.055,v,s=23,color=color,edgecolor='white',linewidth=.35,zorder=3,clip_on=False)

def finish(fig,title,subtitle):
    fig.suptitle(title+'\n'+subtitle,fontsize=15,weight='semibold')
    for ax in fig.axes:
        ax.grid(axis='y',alpha=.15);ax.set_axisbelow(True);ax.spines[['top','right']].set_visible(False);ax.tick_params(labelsize=9)

def common_figure(rows,tasks,profile,metric):
    fig,axes=plt.subplots(2,5,figsize=(17.5,8),layout='constrained')
    languages=[l for l in LANGUAGES if any(r['profile']==profile and r['language']==l for r in rows)]
    title,unit,_=METRICS[metric]
    for task,ax in zip(tasks,axes.flat):
        series=[values(rows,task,profile,l,metric)for l in languages]
        for i,(l,ys)in enumerate(zip(languages,series)):observations(ax,i,ys,LANGUAGES[l][1])
        axis_scale(ax,series);ax.set_xticks(range(len(languages)),[SHORT[l]for l in languages],rotation=25,ha='right');ax.set_ylabel(unit)
        n=next(r['n']for r in rows if r['task']==task and r['profile']==profile);ax.set_title(f'{task}\nN = {n:,}',fontsize=11)
    note='点 = 每次独立运行；短线 = 中位数；竖线 = 最小—最大。各任务坐标独立；跨度大时使用对数 / 保留零值的对称对数。'
    if metric=='cpu_ms':note+='  CPU 的 0 可能低于计量粒度。'
    finish(fig,f'VerySH 与全部已测语言 · {title} · {PROFILES[profile]}',note)
    return fig

def allocation_figure(rows,tasks,profile):
    fig,axes=plt.subplots(5,4,figsize=(20,20),layout='constrained');languages=['verysh']+(['vm']if profile!='throughput'else[])
    for (metric,(title,unit,_)),ax in zip(ALLOC.items(),axes.flat):
        series=[]
        for i,task in enumerate(tasks):
            for j,l in enumerate(languages):
                ys=values(rows,task,profile,l,metric);series.append(ys);observations(ax,i+(j-(len(languages)-1)/2)*.28,ys,LANGUAGES[l][1],.09)
        axis_scale(ax,series);ax.set_xticks(range(len(tasks)),ABBR,rotation=40,ha='right');ax.set_ylabel(unit);ax.set_title(title+'\n'+metric,fontsize=11)
    for ax in list(axes.flat)[len(ALLOC):]:ax.set_axis_off()
    from matplotlib.lines import Line2D
    axes.flat[-1].legend(handles=[Line2D([],[],color=LANGUAGES[l][1],marker='o',label=LANGUAGES[l][0])for l in languages],loc='upper left',frameon=False)
    finish(fig,'VerySH 分配与 GC：全部 17 项记录 · '+PROFILES[profile],'每任务 3 次观测；其他语言没有采集这些计数，未用零填充。分配事件不是全部 malloc 次数；对象回收计数不含上下文结束时统一释放。')
    return fig

def cold_figure(rows,tasks):
    fig,axes=plt.subplots(2,3,figsize=(18,9),layout='constrained')
    for metric,ax in zip([*COMMON,'build_ms'],axes.flat):
        ys=[values(rows,t,'cold','verysh',metric)[0]for t in tasks]
        ax.plot(range(len(tasks)),ys,'o-',color=LANGUAGES['verysh'][1],linewidth=1);ax.set_xticks(range(len(tasks)),ABBR,rotation=35,ha='right');ax.set_title(METRICS[metric][0]);ax.set_ylabel(METRICS[metric][1]);axis_scale(ax,[ys])
    finish(fig,'VerySH 首次构建：6 项指标','仅 VerySH 采集空缓存首构建，每任务 1 次；展示观测值，不伪造分布或其他语言编译时间。内存与 CPU 包含编译器子进程。')
    return fig

def overview_figure(rows,tasks):
    fig,axes=plt.subplots(2,3,figsize=(17,10),layout='constrained');languages=[l for l in LANGUAGES if l!='vm']
    for metric,ax in zip(COMMON,axes.flat):
        series=[]
        for i,l in enumerate(languages):
            ys=[]
            for task in tasks:
                reference=values(rows,task,'throughput','cpp',metric);reference=statistics.median(reference)if reference else 0
                if reference>0:ys.extend(v/reference for v in values(rows,task,'throughput',l,metric))
            series.append(ys)
            # Spread individual task/run observations deterministically.
            for k,v in enumerate(sorted(ys)):ax.scatter(i+((k*7)%13-6)*.025,v,s=20,alpha=.65,color=LANGUAGES[l][1],linewidth=0)
            if ys:ax.hlines(statistics.median(ys),i-.24,i+.24,color=LANGUAGES[l][1],linewidth=3)
        ax.axhline(1,linestyle='--',color='#737d8d',linewidth=.9);axis_scale(ax,series);ax.set_xticks(range(4),[SHORT[l]for l in languages]);ax.set_ylabel('相对 C++ 倍数');ax.set_title(METRICS[metric][0]+'（C++ = 1）')
    axes.flat[-1].set_axis_off();axes.flat[-1].text(0,.9,'读图说明\n\n• 每个点是一项任务的一轮测量。\n• 先按同任务的 C++ 中位数归一化。\n• 不直接混合不同任务的毫秒数。\n• CPU 参考值为 0 时跳过该任务。\n• 这不是总体概率分布或置信区间。',va='top',fontsize=13,linespacing=1.8)
    finish(fig,'较大输入：四种语言的五项指标分布','10 项任务，每配置 3 次；同任务 C++ 中位数 = 1。短线是各任务 / 各轮比值的中位数，并非全语言综合排名。')
    return fig

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--skip-plots',action='store_true');ap.add_argument('--source',type=Path,default=ROOT/'docs/benchmarks/native-2026-10-25.json');ap.add_argument('--output',type=Path,default=ROOT/'docs/benchmarks/distributions');args=ap.parse_args()
    data,rows,tasks=load(args.source);args.output.mkdir(parents=True,exist_ok=True)
    if args.skip_plots:
        cached=json.loads((args.output/'metadata.json').read_text(encoding='utf8'))
        assert cached['sha256']==hashlib.sha256(args.source.read_bytes()).hexdigest(),'Cached figures use a different source'
    plt.rcParams.update({'font.family':'Microsoft YaHei','axes.unicode_minus':False,'font.size':10,'savefig.facecolor':'white'})
    metadata={'source':str(args.source.relative_to(ROOT)),'sha256':hashlib.sha256(args.source.read_bytes()).hexdigest(),'languages':LANGUAGES,'profiles':PROFILES,'metrics':METRICS,'tasks':tasks,'counts':{'warm':sum(r['profile']!='cold'for r in rows),'cold':sum(r['profile']=='cold'for r in rows)},'system':data['system'],'renderers':{'matplotlib':matplotlib.__version__,'plotly':version('plotly')},'versions':data['versions'],'reused_samples':data.get('reused_samples'),'notes':['只有四种语言；VM 是 VerySH 对照执行模式。','每配置仅三轮，展示经验样本，不做密度估计或显著性推断。','没有采集其他语言 GC，缺失值不是零。','提交内存不是 RSS；CPU 计量的零值可能来自粒度限制。','首构建仅 VerySH、每任务一轮，与缓存后样本分开。']}
    (args.output/'metadata.json').write_text(json.dumps(metadata,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
    with (args.output/'samples.csv').open('w',encoding='utf-8-sig',newline='')as stream:
        writer=csv.DictWriter(stream,fieldnames=['task','profile','language','round','n',*METRICS]);writer.writeheader()
        for r in rows:
            raw={k:int(v*METRICS[k][2])if METRICS[k][2]!=1 else v for k,v in r['values'].items()}
            writer.writerow({k:r[k]for k in ['task','profile','language','round','n']}|raw)
    with (args.output/'summary.csv').open('w',encoding='utf-8-sig',newline='')as stream:
        writer=csv.writer(stream);writer.writerow(['task','profile','language','metric','unit','n_samples','minimum','median','maximum'])
        for task in tasks:
            for p in PROFILES:
                for l in LANGUAGES:
                    for m in METRICS:
                        ys=values(rows,task,p,l,m)
                        if ys:writer.writerow([task,p,l,m,METRICS[m][1],len(ys),min(ys),statistics.median(ys),max(ys)])
    charts=[]
    if args.skip_plots:
        charts=[('overview','较大档：四种语言、全部通用指标')]
        for profile in ['verify','assess','throughput']:
            charts.extend((profile+'_'+m,PROFILES[profile]+' · '+METRICS[m][0])for m in COMMON)
            charts.append((profile+'_allocations',PROFILES[profile]+' · 17 项分配与 GC 指标'))
        charts.append(('cold','首次构建六项指标（单次观测）'))
        assert all((args.output/(stem+ext)).exists()for stem,_ in charts for ext in ['.png','.svg'])
    else:
      with PdfPages(args.output/'all-charts.pdf')as pdf:
          def save(fig,stem,label):
              fig.savefig(args.output/(stem+'.png'),dpi=135);fig.savefig(args.output/(stem+'.svg'));pdf.savefig(fig);plt.close(fig);charts.append((stem,label));print(stem,flush=True)
          save(overview_figure(rows,tasks),'overview','较大档：四种语言、全部通用指标')
          for p in ['verify','assess','throughput']:
              for m in COMMON:save(common_figure(rows,tasks,p,m),p+'_'+m,PROFILES[p]+' · '+METRICS[m][0])
              save(allocation_figure(rows,tasks,p),p+'_allocations',PROFILES[p]+' · 17 项分配与 GC 指标')
          save(cold_figure(rows,tasks),'cold','首次构建六项指标（单次观测）')
    (args.output/'plotly.min.js').write_text(get_plotlyjs(),encoding='utf8')
    license_file=next(f for f in distribution('plotly').files if str(f).endswith('licenses/LICENSE.txt'))
    (args.output/'plotly-LICENSE.txt').write_bytes(Path(distribution('plotly').locate_file(license_file)).read_bytes())
    payload=json.dumps({'metadata':metadata,'rows':rows},ensure_ascii=False,separators=(',',':')).replace('<',r'<')
    template=(ROOT/'tools/benchmark_distributions.html').read_text(encoding='utf8')
    (args.output/'index.html').write_text(template.replace('__DATA__',payload),encoding='utf8')
    readme=['# VerySH 与所有已测语言的指标分布','','[交互查看器](index.html) · [全部图表 PDF](all-charts.pdf) · [原始样本 CSV](samples.csv) · [统计 CSV](summary.csv)','','现有数据包括 VerySH、Node.js、Python、C++，以及 VerySH 普通运行时对照；不代表测量了所有编程语言。覆盖 10 个任务、3 档输入、420 条有效缓存后样本，另列 10 条 VerySH 首构建观测。','',
      '样本 CSV 保留源指标单位（毫秒、字节、计数）；统计 CSV 与图表在 unit 列标明 MiB 等显示单位。缺失列留空。','',
      '五项通用指标：程序体耗时、整进程耗时、进程族 CPU 时间、峰值提交内存和进程族进程数。17 项分配/GC 指标只对 VerySH 有记录；其他语言标为未采集。原生生成/编译时间另列，不能视为其他语言的编译时间。','',
      '每配置只有 3 次运行，因此显示全部样本点、中位数及最小—最大范围，不使用平滑密度、置信区间或显著性结论。不同任务的绝对耗时不混为一组分布；总览先按同任务的 C++ 中位数归一化。CPU 的零值可能低于计量粒度，参考值为零时不计算比值。内存是 Windows Job 的峰值提交内存，不是 RSS。','',
      'VerySH/Node 的最终样本与本轮先前已验证的 VM/Python/C++ 样本合并；复用信息保留于 metadata.json。原始记录未改动，其 SHA-256 为 `'+metadata['sha256']+'`。首构建独立展示，每任务只有一次，不产生分布估计。','',
      '交互查看器支持任务、输入档、指标、语言、相对 C++ 归一化和坐标选择。文件与 plotly.min.js 放在同一目录，可以离线使用。所有静态图另有 SVG，便于放大和导出。','',
      '复现：`python tools/plot_benchmark_distributions.py`，只读取已有数据，不重新跑基准或编译 IDE。','']
    readme += ['- ['+label+']('+stem+'.png) · [SVG]('+stem+'.svg)'for stem,label in charts]
    (args.output/'README.md').write_text('\n'.join(readme)+'\n',encoding='utf8')
    assert len(charts)==20
    print(json.dumps({'charts':len(charts),'observations':len(rows),'output':str(args.output)},ensure_ascii=False))
if __name__=='__main__':main()
