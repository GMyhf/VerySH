# 动态编译、绑定与 Studio

## 值与闭包

`Func`、`Code`、`Artifact`、动态 `Module`、`PythonObject`、`NativeObject` 是运行时值；`Any` 保存实际类型。`Long` 为有符号 64 位整数，整数运算不经 double，因此大于 2^53 的整数仍精确。

```text
Def Func Factory ( Int Offset ) (
    Return Lambda Int ( Int X ) ( Offset ) (
        Assign Offset + Offset 1
        Return + X Offset
    )
)
Var Func F Call Factory ( 10 )
Var List Items List ( F )
Do Call Value ListGet Items 0 ( 5 )
```

三个 Lambda 列表分别是参数、显式捕获名和正文。捕获时基础值、结构体复制；类、容器和函数环境共享引用。捕获环境拥有独立生命周期；闭包内赋值更新该环境。方法可捕获 `Self`，保留词法访问权限。工作线程接受 `Func`，将捕获图复制到独立运行时，不共享宿主变量。

具名函数值保存符号名称，REPL 替换定义后重新解析该槽位。活动的间接调用持有机器码版本，旧代码在最后一个引用释放后回收。错误的参数数量或无法转换的参数会产生 Error。REPL 的线程入口仍要求脚本文件，避免交互期间修改工作线程正在使用的程序元数据。

## 编译服务

```text
Compile EXE|DLL CodeValue (
    Output & "文件.exe或.dll"
    Target X64|X86
    Entry Main
    Capture ( Pair Symbol ValueExpression )
)
```

Output 必须提供，Target/Entry 默认为 X64/Main。`Code ( ... )` 保存原文，包括注释；`ParseCode String String` 保存运行时构造的代码与来源路径。语句列表、Return 片段和完整表达式可以包装成入口；脱离循环的 Break/Gap 不能导出。

编译使用独立服务进程，语言内、命令行 `--export`、REPL 和 Studio 共用 `--build-request` 协议。x86 和 x64 服务各自携带对应运行时模板；发布目录中的 `x86/vwtcc.exe` 负责 x86 目标。动态编译依赖编译服务，生成的普通 EXE 本身不需要编译器。

Capture 在调用时冻结对象图，按 ID 保存类、List/Map、闭包、代码值及其共享关系和循环边。所需类型、函数、模块和全局声明参与构建；未捕获的依赖全局按源码初始化。无关宿主全局初始化不会带入导出单元。冻结符号替代它的声明初始化；之后显式 Assign 仍正常执行。

原生/Python 对象、加载模块、Artifact，以及有资源标记的窗口、队列、线程和连接句柄不可直接捕获。应在生成程序里重新创建。整数算术不构成资源迁移机制；不要把转换后的句柄当成可重建资源。

每个动态产物旁生成 `.manifest.json`，记录目标、ABI、本地 DLL 及 Python 依赖。普通本地 DLL 以逻辑名收集进产物并校验 PE 架构。Python 工作进程保持外置；发布包附带 `interop/python_worker.py` 和可选的独立解释器。编译产物载荷版本已升级，拒绝旧载荷。

## 原生后端与 ABI

`syntax` 是共享 Rust 词法和前缀语法组件，保存 UTF-8 字节位置、注释及节点 ID，可构建为 Windows DLL、Rust crate 和 WASM。C++ 完成模块选择、类型与成员语义分析，并降低到 IR。`ir.h` / `machine.h` 生成两种目标的分支和辅助调用，运行时没有逐操作码解释循环。

Win64 使用 RCX/RDX/R8 参数、32 字节 shadow space、16 字节栈对齐和 64 位指针。机器码同时生成 Windows unwind 元数据，使用 `RtlAddFunctionTable` 注册；代码版本释放时注销。PE32+ 模板和资源、导出 thunk、打包器与架构校验同步升级。自有 Win32 句柄使用 Long，不再截断到 Int。

新接口见 `include/abi.h`。`vsh_library_init_v2()` 返回 ABI 版本、指针位宽、UTF-8 JSON 元数据、invoke/release 和 callback host 注册函数。invoke 返回 0 表示成功；错误消息借用到该线程下一次调用。返回值缓冲由对应库的 release 释放，不跨 CRT free。现有自有插件内部保留原注册接口，新增外部绑定和动态模块使用 C ABI 2。

JSON 参数可承载 List/Map；`$native` 是受管理类句柄，`$function` 是函数句柄。脚本 DLL 返回的原生对象可用 `Member 字段 对象` / `Call Member 方法 对象 ( ... )` 访问。C++ 生成模块提供对应方法函数及显式 `Release`。代理持有 DLL 生命周期，运行时回收代理时尝试释放它的句柄。

回调必须在所属线程调用；VerySh 错误经 ABI 返回，转换为普通 Error。保存回调的原生库必须在关闭时取消后续回调，不能在宿主退出后继续调用。

## C++ 与 OpenGL

生成器调用真实 Clang 19+ AST，并自动发现 MSVC/Windows SDK 头文件。可用 --clang 指定工具，--target X86/X64 选择目标：

```powershell
python tools/bind_cpp.py --header samples/cpp/counter.hpp --name sample_cpp --output generated/sample_cpp --manifest samples/cpp/bindings.json
```

输出包括 C ABI 包装、VerySh 模块、库内 Document 和 `bindings.json` 支持/拒绝报告；构建目标统一在 `cmake/Libraries.cmake` 注册，不再由生成器重复写 CMake 文件；报告只记录仓库相对头路径和编译器文件名。示例目标可用 `VSH_BUILD_SAMPLES=OFF` 关闭。清单以生成函数名或 C++ 符号名索引 functions。基础类型、UTF-8 字符串、枚举、POD、普通函数、重载编号以及简单公开类的构造、方法和显式 Release 可生成；POD 透明映射为 Map，类实例保留为 NativeObject。

```json
{"functions":{"Scale":{"parameters":{"Data":{"buffer":"inout","element":"float","length":"Count","ownership":"borrowed"}}},"Apply":{"parameters":{"Callback":{"callback":{"parameters":["int"],"result":"int","lifetime":"call"}}}}}}
```

缓冲区清单给出元素类型、输入/输出与长度参数，生成器检查长度；inout/out 返回包含 result 和缓冲区字段的 Map。类指针结果须明确 owned/borrowed。通用生成器首版支持 call 生命周期回调；stored 回调需要专门的所属线程与注销适配器，否则进入报告。freeglut 已提供这类适配器。模板需先在头文件中实例化；复杂继承布局、未支持类型和未标注指针会进入具体报告。

freeglut 固定 3.6.0，来自上游 commit `566cd459201ae29003ef5686c06506d8646e55c6`，静态链接进 graphics.dll。`modules/glut.verysh` 注册窗口、Poll、键鼠、resize、timer 和 draw 回调，Poll 可退出。`modules/gl.verysh` 提供 OpenGL 3.3 函数加载、GLSL、VBO、VAO、RGBA 纹理、uniform 和 Draw。OpenGL 上下文实际版本取决于显卡驱动；着色器及加载错误会作为 Error 返回。现有 opengl3d 保持高层封装。

## Python 与 AI

```text
Import Py & "../modules/python/basic.verysh"
Var PythonObject Math Call From Py ImportModule ( & "math" )
Do Call From Py InvokeMember ( Math List ( & "sqrt" ) List ( 81 ) Map () )
Do Call From Py Release ( Math )
```

工作进程必须为 64 位 CPython，通过 UTF-8 NDJSON 管道同时服务 x86/x64。可序列化值直接映射，复杂实例变成显式对象句柄；异常与 traceback 变成 VerySh Error。支持函数、构造器、属性、方法、位置和关键字参数、同步/异步迭代及 awaitable。异步值由持续运行的事件循环解析。通用 Python 回调反向调用 VerySh 当前不提供；原生 C ABI 回调已有独立实现。

`tools/bind_python.py` 用 inspect 签名、注解文档和可选清单生成前缀包装；包装统一接受 Args List 和 Keywords Map，避免把 Python 的可选参数规则复制到语法里。没有签名的符号进入报告。包实现仍在 Python 中执行。

OpenAI 绑定锁定官方 SDK 2.47.0。CreateClient 接受 Options Map 中的 api_key、base_url，也可读取本地 OPENAI_API_KEY；模型由请求 Options Map 的 model 或 OPENAI_MODEL 指定。Respond 可接受字符串或 role/content 消息 List；多轮对话由调用方保存历史。StartStream / NextEvent 提供 delta、completed、error、closed；Cancel / Close 取消连接并释放资源。

`interop/python.lock.json` 是打包锁的唯一事实来源，固定 CPython 3.13.9 x64 与每个 wheel 的官方来源、大小、SHA-256。`tools/package_python.py` 构建可携带工作进程，不包含 Anaconda。环境变量 VERYSH_PYTHON 优先，其次附带 python/python.exe，最后 PATH 中的 python.exe。密钥、客户端实例和连接不能进入快照。

## Studio

文本视图提供高亮、缩进、括号匹配、折叠、名称补全、函数签名、语法诊断与 F12 定义跳转。Blockly 视图从同一 Rust 语法树生成，每个节点和列表项对应插槽，支持嵌套拖放、增删、复制与撤销。程序可完全通过语言模板和词元积木构建；注释和节点间原文单独保存在语法片段中。非法文本保留原文及上次有效积木。

本地版通过 Rust 管理项目文件、编译服务、运行/停止、持久 REPL、Python 工作进程和 AI 聊天；退出时清理子进程。静态版只需 WASM，可导入/导出 ZIP 项目；执行需要打开本地服务提供的同源页面。服务只监听 127.0.0.1，拒绝跨源执行请求；没有公网执行服务。

布局保存为 `.verysh-layout.json`，语义与布局分开。导入路径遵循前缀模块的显式路径规则；一个可携带项目应同时带上自己的模块。静态网页应通过 HTTP 服务打开，浏览器 file:// 对 WASM 的限制不由编辑器绕过。

## 首版边界

动态 DLL 的用户对象和外部对象在调用方表现为 NativeObject 代理。可用 Member / Call Member 访问，也可传回该 DLL 的导出函数；外部 Python 对象不属于调用方自己的 Python 工作进程。带关键字参数等复杂调用可封装成 DLL 的前缀导出函数。库作者应显式提供 Close/Release 操作。

JSON 桥接在跨库时复制 List/Map 的可序列化内容；引用对象使用所属库的句柄，Capture 则采用保留循环和共享关系的对象图协议。桥接元数据使用 $native、$function、$object、$resource 等保留键。通用 C++ 生成器的持久回调需另写所属线程和注销适配器；freeglut 已实现专门适配。
