# 逃逸分析与对象所有权优化（0.7.19，Windows）

自动启用，不增加语法或改变 Struct/List/Map/Class 的值与引用规则。共享运行时载入 Program 后，对每个函数的语法树构建一次保守逃逸计划；源码、独立 EXE、动态 DLL 使用同一逻辑。REPL 替换代码时重新构建计划。

## 哪些对象可以使用局部池

分析以分配表达式和局部声明为单位，区分函数，不按整个项目中的同名字符串合并对象。嵌套作用域内存在同名声明、参数或捕获时，对该名字退回普通存储，避免混淆绑定。

- 新建的局部 Struct：只通过字段读取、字段赋值等安全方式使用，整个值未返回、捕获、传入未知调用或保存到其他对象。
- 新建的局部 List/Map：初始内容和后续写入都能证明是基础值，并且仅作为相应容器操作的接收者使用。
- 默认局部 Struct 及其默认嵌套 Struct 可以一起使用局部池。
- 返回对象、捕获、别名、普通/原生调用、重新绑定、数组或无法确定的写入会保留普通堆路径。通过局部 Struct 字段返回一个已有 List/Class 引用不会让外层 Struct 自身逃逸，引用仍由其 shared_ptr 独立持有。

第一版是函数内的保守分析，没有跨过程不逃逸摘要或控制流敏感的完整对象图分析。部分实际上安全的程序会保守回退。这不会改变执行结果。

## 局部池的实际含义

局部对象及其 shared_ptr 控制块通过每个运行时状态独立的标准 C++ PMR 池分配，释放后复用相同的块，不逐个登记到 GC 表。对象在最后一个有效引用释放后析构；池按峰值需求增长，在运行时结束时释放。

这减少对象与控制块逐次进入通用堆的次数，**没有把整个对象表示变成栈变量**。字段 vector、字符串、List 缓冲区、Map 索引仍可能单独堆分配；尚未实现标量替换或内联小容器存储。池分配器本身持有池的共享所有权，不把控制块放进可能先销毁的栈内存。循环引用和未知对象内容不进入这条局部容器路径。

普通 GC 继续采用引用计数加同步非移动的循环回收。池化结构体引用的普通堆对象仍被视为外部根，不会提前回收；必要时 GC 发现的对象也能登记回正常对象表。

## 减少结构体复制

编译运行时在实参就绪、函数绑定、初始化赋值和返回等边界传递表达式的所有权。只有 Struct 的类型兼容，且引用计数证明除 GC 登记表外没有其他持有者时，才直接转移整个值。借用的变量、对象字段或存在别名的值仍执行原来的结构体复制。

最后一个操作是直接返回本函数自有的局部 Struct 或按值 Struct 参数时，可以转移局部槽，再用所有权守卫决定是否省掉复制。捕获别名和全局变量不会被移走；条件声明没有执行时，也不会误把同名全局当作局部。

- Struct 及嵌套 Struct 保持独立的值。
- 内部 List/Map/Class 字段保持原共享引用。
- 自赋值、Any 包装、参数错误的发生顺序及异常传播不变。
- 调试时关闭局部池及局部返回槽转移，保留变量观察；其他边界仍由引用所有权守卫保证安全。

`io` 的 C++ 内部兼容标记升级为 v2，并与两个架构的运行时同步更新。公开 C ABI、现有 IR 和载荷版本不变。

## 完整示例

```text
Prefix
Do Call Load ( & "io" )
Struct Point ( Field Int X Field Int Y )
Def Int Work ( Int N ) (
    Var Int Total 0
    For Int I From 0 To N (
        Var Point P New Point ( I + I 1 )
        Var List Values List ( I + I 2 )
        Var Map Attributes Map ( Pair & "bonus" 3 )
        Assign Total + Total + Member X P + ListGet Values 1 MapGet Attributes & "bonus"
    )
    Return Total
)
Def Point Build ( Int X ) (
    Var Point P New Point ( X + X 1 )
    Return P
)
Var Point A Call Build ( 7 )
Var Point B A
Assign Member X B 99
Do Call EchoLine ( Call Format ( & "Work={0}; A.X={1}; B.X={2}" List ( Call Work ( 10000 ) Member X A Member X B ) ) )
```

输出：`Work=100040000; A.X=7; B.X=99`。例子也在 `samples/local_allocations.verysh`。

## 定向验证和诊断

`tests/escape_analysis_check.py` 对开启/关闭优化的执行结果进行对照，覆盖局部分配、普通/函数值/方法参数返回的相关既有检查、错误参数求值顺序、局部返回、条件声明、全局保护、闭包、容器别名/循环、嵌套 Struct 复制及 List/Map/Class 字段共享、异常与 EXE/DLL。

可在启动进程前设置：

- `VERYSH_ESCAPE_ANALYSIS=0`：关闭本轮局部池和结构体所有权转移，保留之前的数值/融合优化。字段容量预留仍保留。
- `VERYSH_ALLOCATION_STATS=绝对路径`：追加每线程累计 JSONL 分配统计。heap_objects 为普通堆对象构造事件（含 Struct 克隆），pooled_objects 为池化对象构造事件，struct_copies/elided_copies 为实际/省去的结构体复制边界，pool_upstream_blocks/bytes 为 PMR 池向上游申请的块和字节，collections 为 GC 次数。它们不是全部 malloc、RSS 或分配字节总数。多状态/模块可能写出多条累计记录，不能直接相加。

专项分配与耗时结果，以及涵盖十项任务的更广评估见 [BENCHMARKS_GAME.md](BENCHMARKS_GAME.md)。没有用池化计数代替真实 CPU/内存测量。
