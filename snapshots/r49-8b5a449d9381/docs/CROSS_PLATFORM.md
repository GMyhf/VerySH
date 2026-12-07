# 统一运行时与跨平台（0.7）

0.6 的独立 Python 解释器已移除。所有平台构建使用同一条语言实现路径：

```text
Rust 语法前端
    → src/prefix.cpp：模块解析、语义分析
    → src/compiler.cpp：统一 IR
    → src/native.cpp：IR 执行器、共享运行时函数
    → src/objects.cpp / src/runtime_extensions.h / src/value_graph.h
```

IR 执行器只处理调用、跳转、结果保存等编译指令，不另外实现 Var、Class、Try、List 等语言规则。数值转换、数组、继承、Public/Protected/Private、闭包、模块类型、容器、异常展开、对象图捕获和 REPL 重定义直接复用原 C++ 实现。线程和队列也共用标准 C++ 实现。

Windows 默认同样执行统一 IR。原 x86/x64 JIT 保留为可选后端，设置 `VERYSH_BACKEND=jit` 可启用；它消费相同 IR、调用相同运行时函数。

## 运行

```sh
./runtime/vwtcc project/main.verysh
./runtime/vwtcc --repl
./verysh-studio-server --serve
# 打开 http://127.0.0.1:32123/
```

Windows 入口仍为 `dist/portable/verysh-studio.exe`，CLI 是 `runtime/vwtcc.exe`。运行核心语言不再依赖 Python 或 Node。Python/OpenAI/AutoPKU 按自身需要启动独立的 Python 工作进程。

REPL 语义、历史命令、补全候选和重定义逻辑共用 src/repl.cpp；Windows Console 和 POSIX termios 只负责行编辑。POSIX 也提供上下键、Tab、光标移动和历史保存。

## 动态导出

相同代码可以在 Windows 和 Linux 上运行：

```text
Prefix
Var Int Offset 41
Var Code Unit Code (
    Def Int Add ( Int X ) ( Return + X Offset )
    Export ( Add )
)
Var Artifact Built Compile DLL Unit (
    Output & "calc.dll"
    Capture ( Pair Offset Offset )
)
Var Module Calc LoadArtifact Built
Do Call Require ( == Call From Calc Add ( 1 ) 42 & "capture" )
```

EXE/DLL 是语言产物种类：Windows 使用 PE，Linux 使用 ELF，macOS 构建入口使用 Mach-O 模板。扩展名不改变格式，Linux 的 calc.dll 实际是 ELF 共享库；也可通过 Output 明确命名为 calc.so。

默认目标改为当前运行时的位宽，避免 32 位程序默认导出无法加载的 64 位库。Windows 仍支持显式 Target X86/X64，需要相应架构编译器。二进制库不能跨操作系统直接加载，应在目标平台重新导出。

产物载荷版本为 **8**，统一 C ABI 保持 **2**；旧产物需重新生成，没有添加旧语法分支。独立 EXE 携带共享运行时和 IR，不需要语言解释服务。动态库复用相同运行时和 C ABI，支持返回闭包、接收回调及循环对象图捕获。

## 系统接口与库

差异集中在 include/platform.h、进程通道、终端、动态库加载与产物包装。

| 能力 | 当前状态 |
| --- | --- |
| 核心语言、模块、完整对象模型、动态代码 | Windows/Linux 共用实现，并进行相同源码的对照验证 |
| io、math、线程/队列、system | 共用实现；跨动态库共享 io 输入缓冲 |
| websocket2 | 相同协议实现，Winsock/POSIX socket 适配 |
| C++ C ABI、Python、OpenAI、AutoPKU | 相同语言接口，依赖目标平台对应原生库或工作进程 |
| gl / glut | 同一套绑定，通过 freeglut 加载现代 OpenGL 函数 |
| EasyX、dailysystem 的 Win32 操作、旧 opengl3d 窗口实现 | Windows 专用系统库，尚未跨平台适配 |
| macOS | 有统一核心及 Tauri 构建入口，尚未实机验证，不作为已验证成品发布 |

缺失的平台专用窗口、驱动或原生库会报告错误，不改变语言求值规则，也不返回伪实现。图形需要 OpenGL 3.3 环境，Linux 还需 freeglut/OpenGL 系统库。Linux 核心二进制依赖系统 C++ 运行库与 OpenSSL 3。

## 构建

Windows 继续使用 build.ps1。Linux/macOS 依赖 C++17、CMake 3.22+、Rust stable 和 OpenSSL 开发包；生成文档使用 Python，构建前端使用 Node/npm。

```sh
cmake -S . -B .cache/cmake-linux -DCMAKE_BUILD_TYPE=Release
cmake --build .cache/cmake-linux --parallel 4
python3 tools/build_portable.py
# 已构建运行时与前端时，仅打包服务版：
python3 tools/build_portable.py --skip-runtime --skip-frontend
# Tauri 桌面版另需平台 WebView 开发依赖：
python3 tools/build_portable.py --desktop
```

CLI 从相邻位置加载 Rust 语法动态库；网页编辑器使用同源 Rust 前端的 WASM。Linux 服务版和归档位于 dist/VerySh-linux-x86_64；原 Windows 入口不变。找不到 freeglut/OpenGL 开发文件时，构建明确报告跳过 graphics 插件，核心语言不受影响。

## 定向验证

`tests/shared_runtime_check.py` 在每个宿主执行相同源码和断言：数组、模块类型、继承/私有访问、结构体复制、闭包、容器、循环、Long、异常展开、线程隔离、队列、Python、循环捕获、动态库闭包/回调、跨 DLL 输入流、独立 EXE、C++ 绑定和 REPL 重定义。

`tests/transport_check.py` 只检查本地 WebSocket 客户端/服务端；freeglut 使用已有自动关闭示例检查绘制回调与事件退出。实际验证环境和结果记录在 VALIDATION.md。
