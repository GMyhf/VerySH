# VerySH 与所有已测语言的指标分布

[交互查看器](index.html) · [全部图表 PDF](all-charts.pdf) · [原始样本 CSV](samples.csv) · [统计 CSV](summary.csv)

现有数据包括 VerySH、Node.js、Python、C++，以及 VerySH 普通运行时对照；不代表测量了所有编程语言。覆盖 10 个任务、3 档输入、420 条有效缓存后样本，另列 10 条 VerySH 首构建观测。

样本 CSV 保留源指标单位（毫秒、字节、计数）；统计 CSV 与图表在 unit 列标明 MiB 等显示单位。缺失列留空。

五项通用指标：程序体耗时、整进程耗时、进程族 CPU 时间、峰值提交内存和进程族进程数。17 项分配/GC 指标只对 VerySH 有记录；其他语言标为未采集。原生生成/编译时间另列，不能视为其他语言的编译时间。

每配置只有 3 次运行，默认柱高表示中位数、误差线表示最小—最大范围；交互页可切换为全部样本点，不使用平滑密度、置信区间或显著性结论。不同任务的绝对耗时不混为一组分布；总览先按同任务的 C++ 中位数归一化。CPU 的零值可能低于计量粒度，参考值为零时不计算比值。内存是 Windows Job 的峰值提交内存，不是 RSS。

VerySH/Node 的最终样本与本轮先前已验证的 VM/Python/C++ 样本合并；复用信息保留于 metadata.json。原始记录未改动，其 SHA-256 为 `dd96d6d66444c91c23b5d07e10bd1dc24c759a74b86806a6db7e8ebe64948617`。首构建独立展示，每任务只有一次，不产生分布估计。

交互查看器默认柱状图，支持切换原始样本点，以及任务、输入档、指标、语言、相对 C++ 归一化和坐标选择。柱状图的自动坐标从零开始；手动选择对数轴时，柱高不表示线性倍数。文件与 plotly.min.js 放在同一目录，可以离线使用。所有静态图另有 SVG，便于放大和导出。

复现：`python tools/plot_benchmark_distributions.py`，只读取已有数据，不重新跑基准或编译 IDE。

- [较大档：四种语言、全部通用指标](overview.png) · [SVG](overview.svg)
- [校验档 · 程序体耗时](verify_body_ms.png) · [SVG](verify_body_ms.svg)
- [校验档 · 整进程耗时](verify_wall_ms.png) · [SVG](verify_wall_ms.svg)
- [校验档 · 进程族 CPU 时间](verify_cpu_ms.png) · [SVG](verify_cpu_ms.svg)
- [校验档 · 峰值提交内存](verify_peak_job_committed_bytes.png) · [SVG](verify_peak_job_committed_bytes.svg)
- [校验档 · 进程族进程数](verify_processes.png) · [SVG](verify_processes.svg)
- [校验档 · 17 项分配与 GC 指标](verify_allocations.png) · [SVG](verify_allocations.svg)
- [中档 · 程序体耗时](assess_body_ms.png) · [SVG](assess_body_ms.svg)
- [中档 · 整进程耗时](assess_wall_ms.png) · [SVG](assess_wall_ms.svg)
- [中档 · 进程族 CPU 时间](assess_cpu_ms.png) · [SVG](assess_cpu_ms.svg)
- [中档 · 峰值提交内存](assess_peak_job_committed_bytes.png) · [SVG](assess_peak_job_committed_bytes.svg)
- [中档 · 进程族进程数](assess_processes.png) · [SVG](assess_processes.svg)
- [中档 · 17 项分配与 GC 指标](assess_allocations.png) · [SVG](assess_allocations.svg)
- [较大档 · 程序体耗时](throughput_body_ms.png) · [SVG](throughput_body_ms.svg)
- [较大档 · 整进程耗时](throughput_wall_ms.png) · [SVG](throughput_wall_ms.svg)
- [较大档 · 进程族 CPU 时间](throughput_cpu_ms.png) · [SVG](throughput_cpu_ms.svg)
- [较大档 · 峰值提交内存](throughput_peak_job_committed_bytes.png) · [SVG](throughput_peak_job_committed_bytes.svg)
- [较大档 · 进程族进程数](throughput_processes.png) · [SVG](throughput_processes.svg)
- [较大档 · 17 项分配与 GC 指标](throughput_allocations.png) · [SVG](throughput_allocations.svg)
- [首次构建六项指标（单次观测）](cold.png) · [SVG](cold.svg)
