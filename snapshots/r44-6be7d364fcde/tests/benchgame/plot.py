"""Render completed medians/ranges; never turn a timeout into a timing point."""
import json
from pathlib import Path
def render(report,folder,stem="benchmarks-game"):
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    import numpy as np
    tasks=list(report['workloads']);languages=['verysh','javascript','python','cpp'];colors=['#b34b43','#3975b5','#c18a29','#418d73'];labels=['VerySh (EA on)','Node.js','Python','C++ / MSVC']
    fig,axes=plt.subplots(2,1,figsize=(14,8.5),layout='constrained');x=np.arange(len(tasks));width=.19
    for axis,field,scale,title in [(axes[0],'body_ms',1,'Kernel execution time (ms, logarithmic scale)'),(axes[1],'peak_job_committed_bytes',1024**2,'Peak process-family committed memory (MiB; not RSS)')]:
        for i,(lang,color,label)in enumerate(zip(languages,colors,labels)):
            positions=x+(i-1.5)*width;values=[];low=[];high=[]
            for task in tasks:
                row=report['workloads'][task].get('assess',{}).get('languages',{}).get(lang,{})
                if row.get('status')=='passed':
                    center=row['median_'+field]/scale;values.append(center);low.append(center-row['min_'+field]/scale);high.append(row['max_'+field]/scale-center)
                else:values.append(float('nan'));low.append(0);high.append(0)
            axis.bar(positions,values,width,color=color,label=label,edgecolor='white',linewidth=.4)
            axis.errorbar(positions,values,yerr=[low,high],fmt='none',ecolor='#363f49',elinewidth=.65,capsize=1.5)
        axis.set_xticks(x,tasks,rotation=25,ha='right');axis.set_title(title,loc='left',fontsize=11);axis.grid(axis='y',alpha=.18);axis.set_axisbelow(True);axis.spines[['top','right']].set_visible(False)
    axes[0].set_yscale('log');axes[0].legend(ncols=4,loc='upper left',fontsize=9);axes[0].set_ylim(bottom=.2,top=max(axes[0].get_ylim()[1]*2,5000))
    for j,task in enumerate(tasks):
        row=report['workloads'][task].get('assess',{}).get('languages',{}).get('verysh',{})
        if row.get('status')=='timeout':axes[0].annotate(f"VerySh timeout\n{report['timeout_seconds']} s process limit",(j,axes[0].get_ylim()[1]/1.7),ha='center',fontsize=8,color=colors[0])
    fig.suptitle('Benchmarks Game-derived kernels / Windows x64\nModerate inputs; 3 separate process runs; whiskers show observed min-max',fontsize=13)
    folder=Path(folder);fig.savefig(folder/(stem+'.png'),dpi=145);fig.savefig(folder/(stem+'.svg'));plt.close(fig)
if __name__=='__main__':
    root=Path(__file__).resolve().parents[2]/'docs';render(json.loads((root/'benchmarks-game-2026-10-25.json').read_text(encoding='utf8')),root)
