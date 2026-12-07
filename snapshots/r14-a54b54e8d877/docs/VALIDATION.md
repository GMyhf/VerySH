# 本阶段定向验证

验证环境：2026-10-22，Windows x64；MSVC 19.44、Rust 1.97.1、CMake 3.22、Clang 19.0.1。自有运行时、DLL 和 Rust 语法组件分别构建为 x86/x64；WASM 另行构建。旧语法与旧载荷不进入兼容测试。

## 实际通过

- `tests/next_stage_check.py`：两种架构均通过离开作用域后的闭包、可变捕获、List 中的函数、超过 2^53 的 Long、函数签名错误、异常、线程闭包快照、循环 List 捕获、DLL 加载调用、独立 EXE 的入口及退出码、非法 Break 拒绝、C++/Python 示例；REPL 函数值在重定义后使用最新定义。
- `tests/dynamic_objects_check.py`：两种架构均通过 DLL 返回的闭包、宿主函数回调、类对象及方法、捕获 Self、抛错前的捕获状态、原生句柄捕获拒绝、String 签名检查、导出单元与宿主同名全局隔离，以及经 DLL 返回的 C++、Python 对象方法。
- C++：真实 Clang AST 生成 Counter、POD Point、缓冲区和回调包装，再由 MSVC 构建并运行；另外实际构建 std::string/C 字符串与重载包装，经 C ABI 调用并核对中文/Emoji 和结果缓冲释放。原生类支持前缀 `Call Member` 调用。
- freeglut：x86/x64 均实际建立 OpenGL 3.3 上下文、编译 GLSL、创建 VAO/VBO、绘制三角形，经计时回调关闭，事件轮询返回；输出 `freeglut closed`。
- Python/AI：`tests/python_bridge_check.py` 在开发解释器和附带的 CPython 3.13.9 中通过位置/关键字参数、对象释放、异常 traceback、异步、官方 SDK 2.47.0 的普通响应、Unicode、流式事件、取消和错误。本地 HTTP 模拟服务承担传输，没有发送真实 API 请求。
- 编辑器：`tests/editor_check.ts` 通过全部语言模板、库模块的 WASM 解析、文本→树→文本的逐字符往返、注释/Unicode 保留、非法列表诊断、UTF-8 位置转换，以及积木修改后的来源位置更新；引号与注释中的 `)` / `]` 保持数据语义。
- 网页实际启动：CodeMirror/Blockly/WASM 正常显示；从本地服务打开项目并运行，终端输出与退出码正常；未闭合列表保留文本和上次有效积木；实际修改积木字符串为中文/Emoji 后，生成前缀文本且保留注释。
- 本地 Tauri/WebView2 实际启动：前端初始化成功后通过 IPC 向 Rust 回报 CodeMirror、积木数量和 WASM 状态，完成启动握手。
- 发布编译器：x64 服务在指定 X86 后正确选择 x86 库，生成 PE32 EXE，并从独立目录运行及返回指定退出码；导入模块内部构造的 Code 可冻结私有用户对象并经 DLL 调用。
- 已检查 PE 依赖；发布目录附带 x86/x64 Rust 语法 DLL 所需的对应 vcruntime140.dll。生成的普通 EXE 使用静态 C++ 运行时。

## 交付与外部环境

交付 NSIS 安装包、便携目录/ZIP、静态网站目录及锁定的 Python 工作进程分发。主程序帮助、各库自身的 Document、REPL 提示和示例同步更新。

本机没有同时配置 OPENAI_API_KEY 与 OPENAI_MODEL，因此真实请求未执行。使用 AI 时在本地配置它们；密钥不进入前端、源码或导出快照。图形功能仍依赖支持 OpenGL 3.3 的驱动；本地编辑器依赖 WebView2，安装包可引导安装。

只运行本阶段需要的定向检查。没有重跑 `tests/historical/` 或无关的完整游戏回归。首版绑定与跨 DLL 的边界见 NEXT_STAGE.md。
