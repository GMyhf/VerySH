# VerySh：前缀语言与双模式编辑器

VerySh 是面向 Windows 的前缀脚本语言。源码与运行时字符串使用 UTF-8；括号统一表示不定长度列表，模块使用显式 `From` 选择，成员使用 `Member` 前缀。

本轮加入 Windows x64 原生后端，x86 为独立构建目标。脚本先经过共享 Rust 语法组件和 C++ 语义降低，再通过 IR 生成机器码。函数、闭包、异常、容器和动态导出共用运行时。Tauri 2 + Rust + WebView2 编辑器与静态网页版共用 CodeMirror 6、完整语法树编辑器和同一份 WASM 语法组件。

```text
Prefix
Do Call Load ( & "io" )
Var Int Offset 10
Var Func AddOffset Lambda Int ( Int X ) ( Offset ) (
    Return + X Offset
)
Do Call EchoLine ( $ Call Value AddOffset ( 5 ) )
```

## 0.8.0 开发版：静态泛型

新增 Generic 类型参数声明和 Type 前缀应用，支持带类型 List/Map、泛型 Struct/Class 及显式实例化函数；文本与积木共用 AST，保留 Struct 值复制和容器共享引用。完整示例见 [samples/generics.verysh](samples/generics.verysh)，使用范围与首版限制见 [泛型说明](docs/GENERICS.md)。当前 GitHub 已发布的 0.7.21 安装包不包含本节新语法；请使用 0.8.0 本地构建。

## 当前发布与开源许可

当前版本为 **0.7.21**：[GitHub Release 与全部下载](https://github.com/Very12345/VerySH/releases/latest)。

- [Windows 安装版](https://github.com/Very12345/VerySH/releases/download/v0.7.21/VerySH-Studio-0.7.21-Windows-x64-setup.exe)
- [Windows 免安装版（含 Python）](https://github.com/Very12345/VerySH/releases/download/v0.7.21/VerySH-Studio-0.7.21-Windows-x64-portable.zip)
- Ubuntu 安装包、便携包与静态网页版见 Release 页面。
- [版本说明与验证边界](docs/releases/0.7.21.md)；[机器可读清单](docs/releases/current.json)。

项目原创贡献采用 [MIT License](LICENSE)；原始设计、维护者及 Codex/AI 的协作分工见 [AUTHORS.md](AUTHORS.md)。第三方组件保留原许可证，详见 [THIRD_PARTY.md](THIRD_PARTY.md)。旧安装包不保留；恢复出的旧源码保存在独立归档分支。

## 项目结构

- `src/`：C++ 编译器、统一 IR、运行时、REPL 与动态模块实现。
- `include/`：插件、平台、I/O 与 C ABI 公共头文件。
- `syntax/`：Rust 语法前端及语言文档源。
- `lib/`、`modules/`：原生库和 VerySh 库。
- `editor/`：Tauri/Web 编辑器；历史 Dev-C++ 工程位于 `editor/legacy/`。
- `tools/`、`tests/`：构建与生成工具、回归检查。
- `resources/`、`docs/`：运行时资源、项目文档。
- `.cache/`、`dist/`：可重建的中间产物与发布产物。

## Studio 0.7.21

编辑器提供明暗主题、可拖动停靠面板、多文件标签、项目模板，以及 VerySh 专属补全和实时诊断。语法、库函数和常量节点自动生成。类型、名称、参数和列表均可独立编辑、拖动与替换；🍃 行只压缩叶子排列，完整子树与文本双向同步。项目通过原生目录对话框创建或打开。使用方法见 [Studio 文档](docs/STUDIO.md)。只重建编辑器和便携包可运行 `tools/release_studio.ps1`，复用已有运行时。

每个文件有一个 Prefix 根积木，语句在根内有序排列；游离积木不执行。Python 总库支持 Json、Basic、Math、Text/Regex 等分层子库，使用 `Call From From Py Json Loads (...)`。参见 [Python 库与 OpenAI 示例](docs/PYTHON_LIBRARY.md)。

基础语法和随包库的具体参数、默认值、返回值及完整示例见 [完整参考索引](docs/reference/README.md)，也可在 IDE 右键查看或使用 `vwtcc --help Var`。积木使用拼接凹口与开放 C 形分支，保持每个参数的独立性。

## 构建与启动

需要 MSVC Build Tools 2022、CMake 3.22+、Rust MSVC 稳定工具链、Node.js 及构建用 Python。Rust 安装 `i686-pc-windows-msvc`、`wasm32-unknown-unknown` 目标。`editor/legacy/` 中的 `.dev` 配置是历史 IDE 文件；现代构建统一走 CMake。

```powershell
# 两种架构的运行时
.\build.ps1 -NoEditor
# 完整编辑器、安装包、便携包、静态网站，附独立 Python 工作进程
.\build.ps1 -Release -WithPython
# 仅本阶段的定向检查
.\build.ps1 -Check
# 仅重建指定内置库，不组装完整发布包
.\build.ps1 -Arch x64 -NoEditor -Libraries io

.\dist\runtime\vwtcc.exe --repl
.\dist\runtime\vwtcc.exe samples\cpp_bindings.verysh
.\dist\portable\verysh-studio.exe
# 同源本地网页版，供浏览器编辑和执行
.\dist\portable\verysh-studio.exe --serve --web .\dist\website --port 32123
```

`-Arch x64` / `-Arch x86` 选择目标；`-RustBin`、`-CMake`、`-Python` 可指定工具位置。构建会验证 EasyX 26.9.25 与 freeglut 3.6.0 的固定版本。生成文件保存在 `.cache` 和 `dist`。

## 语言

- 基础值：Bool、Char（字节）、Int、Long（64 位）、Double、String；`Any` 保存动态类型。
- 函数：`Def Int Add ( Int A Int B ) ( Return + A B )`。
- 函数值：`Function Add`、`Call Value F ( 2 3 )`；具名函数值使用稳定名称，REPL 重定义后调用新定义。
- 闭包：`Lambda 返回类型 ( 参数 ) ( 显式捕获名 ) ( 正文 )`。基础值和结构体复制，类、容器及函数环境保留引用。离开原作用域后仍可调用；赋值更新独立捕获环境。
- 模块：`Import Net & "net.verysh"`，`Export ( Connect )`，`Call From Net Connect ( ... )`。
- 对象：`Struct`、`Class`、`Field`、`Init`、`New`、`Member`、`Call Member`、`Self`、`Base`、`Extends`、`Override` 及访问控制。
- 容器：`List ( ... )`、`Map ( Pair 键 值 ... )`；`ForEach` 使用快照遍历。
- 错误：`Try ( ... ) Catch Error E ( ... )`、`Throw`，错误附来源位置和调用栈。
- 文档：每个库文件里的 `Document 主题 & "说明"`，主程序基础语法内嵌在运行时；通过 `Call Help ( & "From Net" )` 查看。

括号不表示算术分组；列表用空白分隔。没有旧结束词语法、点号访问或 `Import … As …`。

## 随时导出 EXE / DLL

```text
Var Code Unit Code (
    Def Int AddOffset ( Int X ) ( Return + X Offset )
    Export ( AddOffset )
)
Var Artifact Built Compile DLL Unit (
    Output & "calc.dll"
    Target X64
    Capture ( Pair Offset Offset )
)
Var Module M LoadArtifact Built
Do Call EchoLine ( $ Call From M AddOffset ( 5 ) )
```

`Code` 不执行正文；`ParseCode 源字符串 来源路径` 支持动态文本。`Compile EXE|DLL` 支持 Output、Target、Entry、Capture，默认 X64/Main。完整语句或表达式可包装成入口，无需设置 `Compile True` 或 `Library`。快照保留共享与循环引用；原生/Python 对象及带标记的窗口、网络、队列等资源句柄不能捕获。所需全局按源码初始化，显式捕获替代初始化值。

命令行、REPL 和编辑器调用同一个编译服务：

```powershell
.\dist\runtime\vwtcc.exe --export EXE samples\closures.verysh --output hello.exe
.\dist\runtime\vwtcc.exe --export DLL calc.verysh --target X86 --output calc.dll
```

DLL 同时提供 VerySh 插件入口和版本化 C ABI 2，外部调用方不需要 C++ ABI。详情见 [动态编译与绑定](docs/NEXT_STAGE.md)。

## 库与绑定

原有 `io`、math、dailysystem、EasyX、threads、websocket2、opengl3d 均按 x86/x64 独立构建；输入和输出放在 io。

- `modules/gl.verysh`：着色器、缓冲区、顶点数组、纹理、uniform 与基本绘制。
- `modules/glut.verysh`：窗口、键鼠、计时和绘制回调，`Poll` 可返回。
- `modules/python/basic.verysh`：独立 64 位 CPython，位置/关键字参数、属性、方法、迭代器、异步、显式对象释放；`modules/python/module.verysh` 是总库入口。
- `modules/openai.verysh`：官方 OpenAI SDK **2.47.0**，Responses 文本、多轮历史、流式输出、取消和关闭。

```powershell
python tools/bind_cpp.py --header samples/cpp/counter.hpp --name sample_cpp --output generated/sample_cpp --manifest samples/cpp/bindings.json
python tools/bind_python.py math --output generated/python_math.verysh --manifest samples/python/math.bindings.json
```

C++ 生成器读取真实 Clang AST，生成 C ABI 包装、前缀模块、库内文档与未支持项报告；支持简单公开类、POD Map、枚举、明确重载，以及清单标注的缓冲区、所有权和回调。复杂模板、继承布局和未标注指针不会生成假实现。

Python 包通过接口绑定接入，复杂实例留在工作进程中。它不是把任意 C++/Python 实现源码翻译成 VerySh。默认使用 `VERYSH_PYTHON` 指定的 64 位解释器或附带解释器；发布包不会复制整个 Anaconda。

AI 支持 CreateClient Options Map 中的 `api_key`、`base_url`，也支持本地 `OPENAI_API_KEY`；模型使用请求 Options Map 或 `OPENAI_MODEL`。新增“OpenAI · 本地配置”模板，无需环境变量。真实密钥仅由用户配置，本轮使用本地模拟测试。

## 示例与文档

| 文件 | 内容 |
|---|---|
| [closures.verysh](samples/closures.verysh) | 离开作用域的闭包、函数容器、Long |
| [dynamic_export.verysh](samples/dynamic_export.verysh) | 显式快照、EXE/DLL 与加载调用 |
| [cpp_bindings.verysh](samples/cpp_bindings.verysh) | Clang 生成类、POD、缓冲区、回调 |
| [python_bindings.verysh](samples/python_bindings.verysh) | Python 关键字参数、迭代与释放 |
| [freeglut.verysh](samples/freeglut.verysh) | 现代 GLSL 三角形与回调退出 |
| [openai_chat.verysh](samples/python/openai_chat.verysh) | AI 多轮对话；同目录另有流式与取消示例 |

基础语法见 [PREFIX.md](docs/PREFIX.md)，对象见 [OBJECTS.md](docs/OBJECTS.md)，模块、错误与容器见 [EXTENSIONS.md](docs/EXTENSIONS.md)，本轮接口、构建和边界见 [NEXT_STAGE.md](docs/NEXT_STAGE.md)。实际检查记录见 [VALIDATION.md](docs/VALIDATION.md)。

## 0.6：库目录、系统接口与便携运行

Studio 库目录可逐级展开，拖入函数自动导入，悬停显示参数及库内文档。system 增加 GetEnv/HasEnv/SetEnv/UnsetEnv；OpenAI 新模板支持不使用环境变量。

- [跨平台运行与构建](docs/CROSS_PLATFORM.md)：Windows/Linux 共用 C++ 语义分析、IR 和运行时，独立 Python 解释器已移除；macOS 构建入口待实机验证。平台能力与当前限制均列在文档中。
- [AutoPKU 包](docs/AUTOPKU.md)：固定上游工作流资产、pku3b 版本与许可证；课程、公告和作业子库。

## 0.7：统一 C++ 运行时

移除 0.6 的 Python 语言解释器。各平台默认执行统一 IR，调用原 C++ 类型、对象、闭包、异常和容器实现；Windows JIT 作为同 IR 的可选后端保留。Linux 支持数组、完整对象模型、线程/队列和动态 EXE/DLL 导出。详情见 [跨平台说明](docs/CROSS_PLATFORM.md)。
