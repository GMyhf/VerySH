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

def render_native(report,folder):
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    import numpy as np
    tasks=list(report['workloads']);x=np.arange(len(tasks));fig,axes=plt.subplots(2,1,figsize=(13,8),layout='constrained')
    values=[];lower=[];upper=[]
    for task in tasks:
        rows=report['workloads'][task]['throughput']['languages'];v,n=rows['verysh'],rows['javascript'];center=v['median_body_ms']/n['median_body_ms'];values.append(center)
        lower.append(center-v['min_body_ms']/n['max_body_ms']);upper.append(v['max_body_ms']/n['min_body_ms']-center)
    axes[0].bar(x,values,color=['#27857c'if v<=1 else'#bf8538'for v in values],width=.65)
    axes[0].errorbar(x,values,yerr=[lower,upper],fmt='none',ecolor='#3e4855',capsize=3,linewidth=.8)
    axes[0].axhline(1,color='#354e6f',linestyle='--',linewidth=1);axes[0].set_ylabel('VerySh time / Node.js time');axes[0].set_title('Cached native execution: lower is faster; Node.js = 1',loc='left')
    for i,v in enumerate(values):axes[0].text(i,v+.06,f'{v:.2f}x',ha='center',fontsize=9)
    for i,(lang,label,color)in enumerate([('verysh','VerySh 0.7.20','#27857c'),('javascript','Node.js','#557fab')]):
        rows=[report['workloads'][task]['throughput']['languages'][lang]for task in tasks];centers=[r['median_peak_job_committed_bytes']/1024**2 for r in rows]
        axes[1].bar(x+(i-.5)*.34,centers,width=.34,color=color,label=label)
    axes[1].set_ylabel('Peak committed memory (MiB)');axes[1].set_title('Process family memory; not RSS; excludes the initial native build',loc='left');axes[1].legend()
    for ax in axes:
        ax.set_xticks(x,tasks,rotation=25,ha='right');ax.grid(axis='y',alpha=.18);ax.set_axisbelow(True);ax.spines[['top','right']].set_visible(False)
    fig.suptitle('VerySh / Node.js - Windows x64, single-threaded, same-algorithm kernels\nThree process runs per configuration; observed range envelope, not a confidence interval',fontsize=12)
    folder=Path(folder);stem=folder/'benchmarks/native-2026-10-25';fig.savefig(stem.with_suffix('.png'),dpi=145);fig.savefig(stem.with_suffix('.svg'));plt.close(fig)

def report_native(report,folder):
    tasks=list(report['workloads']);labels={'verysh':'VerySh 原生区域','vm':'VerySh 普通运行时','javascript':'Node.js','python':'Python','cpp':'C++'}
    fast=sum(report['workloads'][t]['throughput']['languages']['verysh']['median_body_ms']<=report['workloads'][t]['throughput']['languages']['javascript']['median_body_ms']for t in tasks)
    within=sum(report['workloads'][t]['throughput']['languages']['verysh']['median_body_ms']<=2*report['workloads'][t]['throughput']['languages']['javascript']['median_body_ms']for t in tasks)
    lines=['# VerySh 0.7.20：十项性能复测（2026-10-25）','',
      f'本机 Windows x64、单线程、同算法测试覆盖十项任务，三个输入档全部完成并通过输出校验。缓存后的较大输入中，{fast}/10 项快于本机 Node.js，{within}/10 项耗时在 Node.js 的两倍以内。binary-trees 已解决超时，仍有明显差距，不能宣称所有榜单都达到 Node.js 水平。','',
      '本次交付包含 GC 分配压力/扫描、普通 List 融合与字段缓存、可回退的类型化原生区域、对象池、分代回收及 PCRE2 JIT。Struct 值复制与 List/Map/Class 共享引用保持原语义；未覆盖的语言特性继续使用完整运行时。[实现范围与依赖](NATIVE_TIER.md)。','',
      '## 方法与限制','',
      '任务来自 [Benchmarks Game](https://benchmarksgame-team.pages.debian.net/benchmarksgame/)，官方输出及许可、SHA-256 保存在 tests/benchgame/fixtures。十个算法由受限 AST 生成器输出四种语言的独立源码；VerySh 不调用 Python 计算内核，不按任务名称特判。类型化生成器读取真正的 VerySh Program 模型。所有树节点均实际构造。','',
      'i7-1360P；版本、编译选项、源码/产物哈希和每轮原始数据见 [JSON](benchmarks/native-2026-10-25.json)。程序体采用各自高分辨率计时；整进程、CPU 和峰值提交内存由 Windows Job Object 计量，覆盖子进程。提交内存不是 RSS。没有锁定 CPU 频率、清空系统缓存或隔离全部后台负载。每项 3 个独立进程，范围可由原始样本复核。','',
      '这是 Windows 上的本地实现评估；输入小于官网建议的最大规模，不能和官网 Linux/BenchExec 榜单数字直接拼接，也不能推导所有应用的语言排名。数值/对象内核与库成本需分别理解。','',
      'VerySh 的普通运行时组设置 VERYSH_NATIVE_CPP=0，保留原有数值计划和逃逸分析。原生组每个进程首次调用函数，但已存在相同代码的磁盘编译缓存；构建成本不包含在这些程序体表格里，下面另列缓存未命中的测量。大整数和正则使用共享的基础 C++ 绑定，C++ 参考直接使用同源实现；Python/Node 使用各自内置实现。大整数仍是字符串接口，正则升级为 PCRE2 10.49 JIT，这些项目包含库与绑定差异。','',
      '最终只改类型化 SDK 与原生调用的线程守卫后，重新交错测量 VerySh/Node 全部配置；VM、Python、C++ 复用本轮已验证的同源码、同输入、同参考二进制样本。VM 组在进入新线程守卫前已关闭原生调用。JSON 的 reused_samples 和 baseline_vm_sha256 明确记录了复用。Python 的大整数转换位数限制仅对受控基准设为 0，避免 1000 位 pidigits 的中间值触发默认 4300 位限制。','',
      '## 输入规模','', '| 任务 | 官方输出校验档 N | 中档 N | 本轮较大档 N |','| --- | ---: | ---: | ---: |']
    for t in tasks:lines.append('| '+t+' | '+' | '.join(str(report['workloads'][t][p]['n'])for p in ['verify','assess','throughput'])+' |')
    lines+=['','FASTA 消费任务的 N 指生成 DNA 输入时的参数。小档逐字节核对官方输出，nbody/spectralnorm 允许 1e-8 浮点误差；另外两档以已通过官方小档校验的 Python 实现生成参考，所有语言每轮均核对输出。','']
    for profile,title in [('assess','中档'),('throughput','较大档')]:
        langs=['verysh','vm','javascript','python','cpp']if profile=='assess'else['verysh','javascript','python','cpp']
        lines+=['## '+title+'：程序体毫秒，中位数','','| 任务 | '+' | '.join(labels[l]for l in langs)+' | VerySh / Node |','| --- | '+' | '.join('---:'for _ in range(len(langs)+1))+' |']
        for t in tasks:
            row=report['workloads'][t][profile]['languages'];lines.append('| '+t+' | '+' | '.join(f'{row[l]["median_body_ms"]:.3f}'for l in langs)+f' | {row["verysh"]["median_body_ms"]/row["javascript"]["median_body_ms"]:.2f}× |')
        lines+=['','比值小于 1 表示本轮 VerySh 更快；不是跨语言通用加速倍数。','']
    for field,title,scale in [('wall_ms','整进程毫秒',1),('cpu_ms','CPU 毫秒',1),('peak_job_committed_bytes','峰值提交内存 MiB',1024**2)]:
        lines+=['## 较大档：'+title+'，中位数','','| 任务 | VerySh | Node.js | Python | C++ |','| --- | ---: | ---: | ---: | ---: |']
        for t in tasks:
            row=report['workloads'][t]['throughput']['languages'];lines.append('| '+t+' | '+' | '.join(f'{row[l]["median_"+field]/scale:.3f}'for l in ['verysh','javascript','python','cpp'])+' |')
        lines.append('')
    lines+=['## 首次构建：独立空缓存','', '| 任务 | 原生生成/编译 ms | 整进程 ms | 程序体 ms | 峰值提交内存 MiB |','| --- | ---: | ---: | ---: | ---: |']
    for t in tasks:
        row=report['cold'][t];build=sum(s['build_ms']for s in row.get('native',[]));lines.append(f'| {t} | {build:.1f} | {row["wall_ms"]:.1f} | {row["body_ms"]:.3f} | {row["peak_job_committed_bytes"]/1024**2:.2f} |')
    lines+=['','首构建只采集一次，用官方校验档并检查输出；独立缓存不等于清空操作系统文件缓存。进程族统计包括代码生成器和 MSVC，因而内存远高于缓存后的运行。首次构建需要兼容的 MSVC 与 Python；缺少工具时仍可运行完整 VM。缓存后整进程仍有解析/启动成本，不能把程序体表格当作首次启动速度。','',
      '## 验证与仍有差距的部分','',
      '定向检查覆盖 Struct 赋值/传参/返回与内部引用共享、数值转换、List/Map 别名与 ForEach 快照、循环引用、老对象分别通过字段/ListSet/ListPush/Map 插入和替换持有新对象、字符串增长大回收、128 层递归限制、异常后的继续执行、具体错误节点与调用栈、调试器、EXE/DLL 和模块线程守卫。x86 验证普通运行时，不宣称支持本轮 x64 类型化区域。','',
      'binary-trees 的中档从历史 0.7.19 的 30 秒进程超时降到本轮普通运行时约 3 秒，再降到表中的原生耗时。较大树档仍慢于 Node，剩余成本包括递归调用、对象分配和 GC；没有用无分配公式替代树。其他项目接近或超过本机 Node 的结果只适用于这些输入、算法和已支持的原生区域。官方最大规模、长期服务、并发、SIMD、其他机器以及全部动态语言特性不在本轮性能结论中。','',
      '复现：`python tests/performance_check.py --rounds 3`。已有生成源码和基础库可加 `--skip-build`；中断后用 `--resume`，工具校验哈希。`--cold-only` 单独采集空缓存首构建；`python tests/benchgame/plot.py --native` 生成此报告及图。需要本机 MSVC/CMake、Node 和 Python，不安装或升级系统工具。','',
      '![程序体相对耗时与峰值提交内存](benchmarks/native-2026-10-25.png)','',
      '图上范围是本次观察到的最小/最大包络，不是置信区间；原始样本、构建成本和对象分配计数一并公开。']
    (Path(folder)/'NATIVE_PERFORMANCE.md').write_text('\n'.join(lines)+'\n',encoding='utf8')

if __name__=='__main__':
    import sys
    root=Path(__file__).resolve().parents[2]/'docs'
    if '--native' in sys.argv:
        data=json.loads((root/'benchmarks/native-2026-10-25.json').read_text(encoding='utf8'));render_native(data,root);report_native(data,root)
    else:render(json.loads((root/'benchmarks-game-2026-10-25.json').read_text(encoding='utf8')),root)
