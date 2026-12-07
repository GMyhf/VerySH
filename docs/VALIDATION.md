# 本阶段定向验证

## Studio 0.7.20：GC 与类型化区域

- x64 的 Struct 复制（IR/JIT、EXE/DLL）、逃逸分析与局部池、13 组数值计划（IR/JIT）、io 格式化、源码调试定向检查通过。
- x86 的 Struct 复制与产物、逃逸分析、io 格式化及 PCRE2 定向检查通过；没有声称支持 x86 类型化区域。
- `tests/native_cpp_check.py`：9 组开关差分检查通过，明确确认原生区域实际调用；包含数值转换、Long/Bool 容器、UTF-8、全局重新绑定、方法/容器共享、ForEach 快照、循环引用、五条独立的老对象到新对象写屏障、字符串增长大回收、128 层递归、错误恢复、具体位置/调用栈及 Struct 回退。
- `tests/native_thread_guard_check.py`：通过 DLL C ABI 从另一个线程调用时，保留控制台所属线程限制。
- `tests/regex_check.py`：UTF-8、空匹配重试、捕获替换、无效模式/替换错误和完整帮助通过。前端 TypeScript/Vite 构建通过；Windows IDE 另做就地启动验证。
- 十项 Benchmarks Game 三档输入结果见 `NATIVE_PERFORMANCE.md`，原始数据与哈希在 `benchmarks/native-2026-10-25.json`；首次编译与缓存后运行单列。未重跑其他平台、网络、校园认证、OpenAI 或图形交互测试。

## 2026-10-25：逃逸分析、对象池与 Benchmarks Game（0.7.19）

- `tests/escape_analysis_check.py` 在 Windows x64 IR/JIT、x86 IR 通过开启/关闭路径对照；验证局部 Struct/List/Map，借用参数与返回、错误参数的求值顺序、局部返回生命周期、条件声明不得移走同名全局、闭包捕获、容器别名/循环、嵌套 Struct 独立性及 List/Map/Class 共享字段、异常退出与方法/构造器。两种架构的 EXE/DLL 检查通过；x64 REPL 重定义后更新逃逸计划的专项通过。
- 2000 次局部对象检查：普通堆对象事件 10119→50，池化构造 8043 次，结构体实际复制 2040→14；PMR 池上游申请 2 块。此计数不含字段 vector、字符串、索引等全部通用堆分配，不能等同于零堆分配。
- `tests/struct_copy_check.py` 的 x64 IR/JIT、x86 IR 与两种架构 EXE/DLL 保持通过，涵盖 Any、数组、字段、自赋值、普通/函数值/方法参数及返回。`tests/dynamic_objects_check.py` 的 x64/x86 DLL 函数值、宿主回调、Self 闭包、异常捕获状态及外部资源边界通过。
- `tests/numeric_tier_check.py --artifacts` 的 13 类语义和 x64 机器码/VM/回退检查通过，确认已有数值层仍启用；`tests/debugger_check.py` 的断点、单步、继续/停止、变量/字段展开和异常节点通过。
- io 内部兼容标记更新并重建 x64/x86 io.dll；`tests/io_format_check.py` 的 25 例、循环图、Long、示例及 EXE 在两个架构通过。修复该检查复用持久缓存目录导致旧载荷阻塞重测的问题：改用验证过的临时工作目录，没有添加旧载荷兼容分支。
- Benchmarks Game 十个任务的独立 VerySh、Python、Node 和 C++ 程序均通过网站校验输入，PBM 按二进制比对，浮点按绝对误差 1e-8。使用第二档较大输入和关闭逃逸优化的第五配置，共 100 个配置；98 个完成，2 个在 binary-trees N=12 达到 30 秒进程时限，未伪装成已完成耗时。
- 每个完成配置运行 3 个独立进程，包含高分辨率程序体时间、整进程时间、Job Object 进程族 CPU 与峰值提交内存；失败/超时不继续浪费重复轮次。额外验证了测量器对拥有的父子进程的超时终止与退出记账完成边界。官方最大输入、Linux/BenchExec、峰值 RSS、能耗、全平台和全部语言没有测量。
- 局部分配较大专项中位数约 181.8→147.7 ms；CPU 中位数同为 140.625 ms，进程峰值提交内存约 10.3 MiB，且存在明显波动。确认分配减少，不宣称 CPU/内存或全部任务普遍加速。报告、图表、全部原始样本、输入来源、源码/产物 SHA-256 见 `BENCHMARKS_GAME.md` 和 `benchmarks-game-2026-10-25.json`。
- Windows 原路径 IDE 升至 0.7.19，两个架构运行时、io 和内嵌导出模板同步更新；启动握手、安装目录完整样例及哈希核对作为交付检查。没有重跑无关库全量回归、制作其他平台包或历史安装包。

## 2026-10-25：数值循环机器码与类型化 Map（0.7.18）

- `tests/numeric_tier_check.py`：13 类开启/关闭新层的输出一致性检查，覆盖 For/While、正负步长、Break/Gap、内联函数和转换、条件/位运算、未执行正文、局部槽重绑、常量被新变量遮蔽、Long/Any/List 回退、4096 次检查点之后的异常/溢出回退、Map 别名变化、删除重插顺序、Map 循环控制及异常副作用只执行一次。
- 常量取模覆盖 12 个除数、INT_MIN/INT_MAX 附近及正负区间，并独立核对数学预期。Windows x64 IR/JIT、x86 IR 通过；统计确认 x64 机器码、类型化 VM 和守卫回退均实际运行。x86 使用 VM，没有新机器码。
- 检查曾暴露 REPL 重定义后沿用旧内联体，现已在 UpdateRepl 中清除循环计划。已有调用者在 Step 重定义前后得到 5050/5950，三个后端检查均通过。
- x64/x86 独立 EXE（函数、Map 顺序）及动态 DLL 数值调用通过，验证内嵌模板；完整示例 `samples/numeric_tier.verysh` 实际运行。另对 60 个固定种子的 Int/Bool/Double 混合表达式循环核对旧/新路径输出一致。
- 上一版 Struct 值复制检查在 x64 IR/JIT、x86 IR 与两种架构 EXE/DLL 中保持通过；`tests/debugger_check.py` 的断点、单步、继续、暂停/停止、字段展开和具体异常节点检查通过。未重复无关库全量回归。
- `tests/javascript_benchmark.py` 校验五组与 Node 等价的输出，三进程/首次及三次后续调用分别记录。更长数值任务用来降低计时粒度影响；实测和局限见 `PERFORMANCE.md` 及 `benchmarks/javascript-2026-10-25.json`。
- 只更新原 Windows IDE、x64/x86 运行时及内嵌导出模板；保留现有 UI 和项目，不制作新安装包。最终原路径启动握手与安装目录样例作为交付检查。

## 2026-10-24：结构体值复制修复（0.7.17）

- `tests/struct_copy_check.py` 在修复前首先复现 `declaration copies Struct` 失败；修复后在 Windows x64 IR/JIT、Windows x86 IR 中通过。
- 覆盖变量初始化、显式赋值、自赋值、结构体数组元素、类字段和结构体字段；嵌套 Struct/String 的独立性；内部 List/Map/Class 的共享身份、共享修改和字段独立重绑；普通函数、函数值、方法的参数和返回；直接返回全局结构体；局部结构体返回并经历堆回收；Any 初始化/赋值/参数/返回。
- x64/x86 的独立 EXE 及动态编译 DLL 使用相同检查通过，验证内嵌运行时模板同步修复。DLL 对外只导出 Bool 检查入口，没有改变 C ABI 或对象布局。
- `tests/struct_copy_perf.py` 仅复用三个已有核心工作负载，每项前后各运行三次。程序体中位数 For 10→10 ms、While 17→16 ms、普通函数调用 8→8 ms；仅作回退检查，不宣称统计显著加速。明细保存在 `.cache/struct-copy-perf/before.json` 和 `after.json`。
- 未改语法、IR 操作、融合判定或 Map 存储；只更新 Windows 原程序与 x64/x86 运行时。未运行无关库全量回归或生成新安装包。原路径启动握手及安装目录示例作为最终检查。

## 2026-10-24：共享分析与符号重命名（0.7.16）

- `tests/shared_analysis_check.ts`：参数、引用参数、函数值/闭包、方法、构造器、继承兼容及 Any 边界；同一 Map 内修改模块签名后的调用方失效更新；多级模块导出和别名、同名局部变量、闭包捕获、Unicode 名称、类型明确的对象字段及继承方法重命名；冲突、遮蔽、语法错误及动态成员歧义拒绝。
- 同一套定向样例中，预热后连续 20 次文本/积木/补全/诊断读取新增 WASM 解析次数为 0。该结果仅证明缓存复用，不代表大型项目的整体加速倍数。共享 AST 只读、积木可变视图隔离；TextBuffers 的 CRLF/LF 统一检查通过。
- 相关现有检查：`tests/symbol_choices_check.ts` 和 `tests/io_format_editor_check.ts` 通过，保留拼写修复、自动加载、格式化专项诊断及原有文本往返行为。
- 实际 IDE 页面：从文本 F2 和积木右键发起 Add→Sum，预览并更新两个文件的五处引用（含 Export/Document 主题）；文本/积木均更新，注释和字符串正文不变；保存后从“编辑”菜单整批撤销成功，覆盖最初为 CRLF 的未打开文件。
- 类型错误实参在文本、问题面板和对应积木同步显示。最终执行 Windows 构建及原路径启动检查，不运行其他库的全量回归。
- 补充定向检查：未完成的调用仍能解析已声明的模块、带 `$$` 转义的模块路径可补全；跨文件重命名前后真实运行时输出同为 `5`、`9`；后端拒绝过期磁盘版本。统一诊断界面证据：`.cache/analysis0716/diagnostics.png`。

## 2026-10-24：文件关联（0.7.15）

- Rust 定向检查覆盖带中文/空格的启动命令引用、注册表操作限定为当前用户且不写 UserChoice、显式文件的启动优先级、大小写扩展名、缺少参数及项目参数区分。
- TypeScript/Vite 构建检查及 Windows 本地构建。文件关联注册不会在启动时自动执行；测试未替用户修改当前默认打开程序。
- 最终原路径启动握手及中文/空格路径的 `--open` 启动报告检查。

## 2026-10-23：统一源码调试器（0.7.14，Windows 增量）

- `tests/debugger_check.py`：实际共享运行时验证入口暂停、断点、单步进入函数、继续、暂停/停止、调用方/被调用方变量、List 和结构体字段展开、精确异常表达式范围、程序标准输入独立、跨文件导入函数断点、Compile True 文件直接源码调试。
- 实际 IDE 页面：F9 设置函数内断点，继续命中后 F11 单步；Next 从 0 更新为 5；展开 Items 和 Player，看到 List 元素及中文 Map 键值；调用栈显示 Add 和 main，文本/积木黄色位置一致。
- 实际 IDE 页面：除零时文本标记内容为 `/ 1 0`、积木标记的节点类型为 `/`；停止后进程结束且执行高亮清除。证据保存于 `.cache/debugger-ui/paused.png`、`.cache/debugger-ui/error.png`。
- `tests/debugger_backend_check.py`：最终 0.7.14 桌面程序的后端验证调试事件、继续、阻塞 ReadLine 时停止、进程结束反馈，以及停止后开启新调试会话。
- TypeScript/Vite 构建检查；最终 Windows Tauri 构建及原路径启动握手。没有重跑其他库的全量回归，也未生成其他平台或历史安装包。
- 范围：主执行线程源码调试；外部 C++/Python 实现、已编译产物及独立工作线程不支持内部单步。

## 2026-10-23：io 格式化（0.7.13，Windows 增量）

- `tests/io_format_check.py`：25 个正反例验证数值精度、补零、十六进制、Unicode 码点宽度、位置/命名替换、花括号及类型错误、Try 捕获；另验证循环对象图、Long 全精度、完整示例和导出 EXE 输出一致。
- `tests/io_format_editor_check.ts`：同一组模板验证静态诊断；验证 List/Map 类型签名、积木目录、源码往返、补全、自动 Load、拼写修复；动态未知值及同名用户函数不会被误诊为 io 格式化调用。
- `tests/io_format_blocks_check.ts`：真实 Blockly/WASM 页面验证自动 Load、模板和列表的独立节点、字段编辑到文本同步、独立拖出与撤销、文本往返及带完整示例的函数候选帮助。
- x64、x86 的 io DLL 构建成功；x86 运行完整示例输出与 x64 相同。只运行以上定向检查及 Windows 原程序启动检查，不重跑无关库、不制作其他平台或历史安装包。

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

本机没有同时配置 OPENAI_API_KEY 与 OPENAI_MODEL，因此真实请求未执行。使用 AI 时可配置环境变量或显式 Options Map；外部客户端和连接不能进入导出快照。图形功能仍依赖支持 OpenGL 3.3 的驱动；本地编辑器依赖 WebView2，安装包可引导安装。

只运行本阶段需要的定向检查。没有重跑 `tests/historical/` 或无关的完整游戏回归。首版绑定与跨 DLL 的边界见 NEXT_STAGE.md。

## 0.6 定向验证（2026-10-23）

- Library tree：嵌套目录、签名和文档、游离积木不导入、自动 Import、别名复用/冲突、去重、单次撤销/重做通过。实际浏览器拖放 system.Platform 进入 Prefix，文本自动生成 Import system；截图在开发目录 .cache/studio-library-tree-060.png。
- portable_check：Windows 解释器和原生 x64/x86、Linux WSL 均通过闭包寿命、函数容器/重定义、循环、结构体复制、公开类调用、异常，以及 Unicode 环境变量与已经启动的 Python 工作进程同步。
- library_services_check：清空全部 OPENAI_* 环境变量后，新本地配置模板通过 localhost 模拟 Responses 请求。没有真实 API 请求。AutoPKU 文档、路径边界、模拟命令参数及 JSON 解析通过；Windows/Linux 实际 pku3b --version 为 0.16.1。未访问真实账户。
- Linux 成品服务启动、静态编辑器入口、能力标识和 runDraft 调用 Python 总库输出 15 通过。Linux 的首次冷启动需要数秒，定向检查允许 30 秒。macOS 未实机验证。

本轮没有重跑无关的图形、联网游戏或动态编译回归。跨平台限制见 CROSS_PLATFORM.md。

发布验证：原路径 dist/portable/verysh-studio.exe 的真实 WebView2 启动报告为 0.6.0 / ready=true / shared_syntax=true；附带隔离版 CPython 中的 AutoPKU 适配器路径已修正并验证，可在无开发环境路径的情况下找到随包 pku3b。

## 0.7 统一运行时定向验证（2026-10-23）

- 同一份 shared_runtime_check 源码在 Windows x64 IR、Windows x86 IR、Windows x64 JIT 与 Linux x64 IR 上通过，四份 JSON 结果逐项相等。覆盖数组、模块限定类型、继承/私有访问、结构体复制、闭包、控制流、容器、异常展开、Long、线程/队列与 Python 环境同步。
- 相同代码完成循环对象图快照、动态库返回闭包、跨 ABI 回调、跨动态库共享 io 输入缓冲、独立 EXE（退出码 7）、C++ 绑定和 REPL 重定义。
- Windows/Linux 均通过本地 WebSocket 客户端及服务端握手、掩码、中文/emoji 收发和关闭。未连接外部服务器。
- Linux 使用 Xvfb 与现有 samples/freeglut.verysh，实际编译着色器、绘制回调、计时回调、删除图形资源并自动关闭，输出 freeglut closed。
- macOS 未进行实机验证；平台专用 Win32 库仍按 CROSS_PLATFORM.md 列出。

本轮没有重跑无关的游戏和全部历史用例。0.6 的 Python 语言解释器及对应重复测试已移除。

附加定向检查：三种宿主均通过显式 .so 文件名的动态导出与重复替换；POSIX PTY 实测 Tab 补全声明变量、上键历史回放和 Ctrl-D 退出。

## 0.7.1 编辑器定向验证（2026-10-23）

- `studio_editing_check`：Prefix 增加/删减空位置、删除含嵌套正文的指定子树、剩余语句顺序、成组撤销/重做、序列化和注释保留通过；GB18030 解码、无效编码保留、文件名及重名建议通过。
- 共享 Rust 文件系统的两个定向检查通过：真实目录和空目录、图片/二进制/GB18030/UTF-16、路径边界，以及新建项目、保存冲突、确认覆盖和独占新建文件的行为。
- 实际浏览器验证：资源目录展开与图片预览、GB18030 中文显示、Prefix − 删除后同步文本及撤销恢复；新建同名文件/项目保留对话框输入，改名后成功创建；已存在项目内容未覆盖。调试捕获未记录页面或控制台错误。
- Linux 0.7.1 成品服务验证：静态入口、启动时指定项目、真实目录、旧编码与二进制文件读取、嵌套 UTF-8 文件创建通过。Windows/Linux 使用同一个后端文件模块；本轮未重跑无关语言、图形或游戏回归。

## 0.7.2 资源菜单与连接规则定向验证（2026-10-23）

- 连接检查通过：原始 Call 接入 Prefix 和函数正文自动生成 Do；移到变量初值后恢复为值表达式；语句不能填入表达式槽。显式 Do 注释、Unicode、文本往返及库自动导入/别名/成组撤销通过。
- Rust 共享文件模块通过三个定向检查，包括目录重命名保留内容、拒绝同名覆盖及项目根/越界操作。
- 实际浏览器通过：空白处右键新建目录，目录内右键新建文件，F2 重命名文件夹后同步标签页和未保存内容；取消删除保留资源与编辑缓冲，Delete 确认后移到 Windows 回收站并关闭受影响标签页，随后保存不会复活该目录。
- 使用与用户截图相同的原始 Call From glut Window 游离积木，右键“接入 Prefix 末尾”成功，警告消失，文本和磁盘源码生成 Do Call；没有执行图形调用。浏览器工具没有鼠标拖拽接口，因此拖入兼容性由真实 Blockly 连接检查验证，实际界面验证了右键接入和同步。捕获没有页面或控制台错误。
- 只检查本轮涉及的文件生命周期、连接、紧凑字段与库导入；未重跑无关语言、图形和游戏用例。

Linux 0.7.2 成品服务补充验证：Unicode 文件夹重命名、Freedesktop 回收站实际移动、项目根保护通过（隔离的临时 XDG 回收站）。macOS 未实机验证。

## 0.7.3 文件传输与 IDE 定向验证（2026-10-23）

- Import 重构：模块入站/出站路径、目录包和扩展名省略、复制隔离、注释/字符串/Unicode/$ 转义，以及最近项目去重排序通过。
- Rust 文件事务检查通过：普通/二进制文件、空目录复制，移动并修改受版本检查的引用；拒绝自包含、目标冲突、陈旧源版本和根目录操作。事务回滚不留历史副本。
- 资源树 DOM 检查通过：根目录第一级与完整地址、根目录不可拖动、拖拽目标文件夹和 Ctrl 复制分支。
- 实际浏览器检查：Ctrl+X/V 移动库目录，同时更新未打开源码和当前未保存缓冲；Ctrl+C/V 副本修正自身相对路径，原调用不指向副本；使用浏览器 DragEvent/DataTransfer 驱动实际拖放处理器移动入口文件。工具没有物理拖拽接口，未声称验证鼠标手势。
- 无 --project 启动后恢复上次根目录与 src/main.verysh；最近项目列表显示实际路径；Import 语句右键显示主程序语法文档。
- 复现并修正 Windows 内部长路径传给原生编译器导致相对 Import 失败的问题；菜单生成 src/main.exe，资源树自动显示 EXE 和清单，完整输出路径可见，实际运行退出码为预期的 6。
- 未重跑无关的图形、网络游戏、AI 或全部历史用例。

补充修正：异步模块加载完成后立即刷新 CodeMirror 诊断，避免问题列表已清空而 Import 仍保留旧黄线。

Linux 0.7.3 成品服务定向检查通过：受源版本检查的 Import 更新、目录移动与复制、二进制字节、执行权限、空目录及链接指向自身时的拒绝处理。Windows 引用匹配遵循文件系统的大小写规则。

## Studio 0.7.4 完整树编辑

- `tests/tree_editor_check.ts`：共享 WASM 目录往返、所有语法模板角色检查、两种加法的统一节点及嵌套、独立的 &/字符串叶子、叶子变为表达式并撤销/重做、Int 角色及类型标识、空列表和 Unicode 注释、索引列表增删、Import 别名与整体撤销、旧布局游离节点迁移。
- 保留的库目录及多级补全检查迁移为共享 AST 检查，移除只适用于旧字段压缩层的测试。
- 浏览器实测叶子输入回写 CodeMirror、嵌套加法展开和撤销；通过实际 DOM DragEvent/DataTransfer 处理器将变量替换整个 & 节点，确认移出的字符串子树在游离区且源位置缺失时阻止运行。未宣称工具验证了物理鼠标拖拽手势。
- 检视明暗主题下叶子横排、嵌套分支与类型配色；未运行无关语言后端、AI、图形或游戏回归。

## Studio 0.7.5 库目录与具体帮助

- `tests/library_help_check.ts` 定向检查 AutoPKU 根分类中每个函数只有一份 Call 条目、Document 共享词元解码、19 段 VerySh 示例的语法、帮助 HTML 转义和复制代码块。
- 用当前原生解释器执行文档中的 Configure、JSON Loads、DumpsOptions 示例，分别得到 True、VerySh 和含中文的缩进 JSON；运行时 Help 也显示解码后的中文说明和完整示例。
- 浏览器实际右键调用节点打开 Configure 帮助，确认参数、config 文件说明和三段代码分别显示，点击“复制示例”成功。完整帮助仍只在请求时显示。
- 只读取固定版本 pku3b 的 --help / init --help 和上游配置实现，没有执行 init、登录、教学网查询、下载或提交。

## Studio 0.7.6 完整文档与拼接轮廓

- `tests/documentation_check.ts` 检查 678 个语法/函数/原生常量条目的参数契约、必填项、默认值和返回说明，解析 679 段完整 VerySh 示例；另验证文档表格及 SVG 拼接轮廓。全部可读文档从源码 Document 导出到 docs/reference，不维护另一套说明。
- Windows x64 实际执行 Var、For、Map、Lambda、Class、sqrt、TryIntField、Python Sqrt/InvokeMember/ReadText、C++ Scale 和 QueuePop 的 12 段代表性示例。Windows x86 及 Linux 执行 Map/闭包，Linux 另检查数学函数；两个 Windows 目标和 Linux 均验证核心主题及 DLL 内置帮助。未批量运行会输入、联网或开启图形窗口的例子。
- 修正直接 CLI 核心主题查询错误加载库的问题；生成绑定的 generated/ 模块资源从运行时包根目录以及显式模块目录的相邻 generated 目录解析，示例能找到实际交付的绑定模块。
- 浏览器检视开放 C 形分支、嵌套表达式、参数表和完整可复制示例；叶子编辑、文本回写和撤销由同一树模型定向检查验证。视图不再绘制闭合的层层矩形框。源文件、执行顺序和树结构继续共享原模型。
- Windows x64/x86 原生库、主程序和 Linux 共享运行时重新构建；只做上述定向检查，不重复游戏、真实 AI 请求或校园账户操作。

## Studio 0.7.7 选择、连接和自由画布

- `tests/studio_interaction_check.ts`：Ctrl+A 的输入/源码/画布/界面范围、PointerEvent 拖放与取消、游离坐标及宽度持久化、垃圾桶/撤销与 Prefix 保护、不完整树恢复接入、类型轮廓、无效文本保护、工具箱拖放和复制剪切粘贴。
- 继续运行树模型定向检查，确认参数独立性、文本往返、Import 与撤销、原布局迁移不受影响；没有重跑语言后端、图形、网络、游戏或 AI 回归。
- 浏览器使用真实按键验证 Ctrl+A 只选择相应区域，积木字符串输入支持 Shift+方向键选择局部文本；测得相邻语句在连接处按设计重叠 6 像素。
- 使用实际页面的 PointerEvent 处理器验证游离位置改变而源码不变、垃圾桶删除与 Ctrl+Z 恢复；保存格式 6 后重新打开，坐标与非零 SVG 尺寸保留。工具未验证物理鼠标拖拽手势，不将合成事件检查表述为物理拖拽测试。

## Studio 0.7.8 Blockly 原生积木

- 共享 AST 定向检查与快捷键范围检查通过。完整语法模板、注释/Unicode、独立操作数和列表变更均使用真实 Rust/WASM 前端。
- `tests/blockly_browser_check.ts` 在 Chromium 中使用真实 Blockly SVG 和拖动策略检查：所有连接坐标严格重合、语句插入占位和让位、表达式拖入 Prefix 自动 Do、自由布局与最近操作置顶、加减槽位及已有子树保留、旧布局与不完整草稿、自动 Import/撤销、非法字段和无效文本保护、拖动取消、垃圾桶恢复与 Prefix 保护。直接调用原生拖动策略，不把它表述为物理鼠标拖拽。
- 实际页面通过真实点击检查加号和撤销，真实按键检查文本 Ctrl+A 的选区范围，并检视明暗主题。简单字段不使用叶子图标。未重复后端、网络、游戏、图形和 AI 测试。
- 本轮按用户要求仅更新 Windows IDE，不重新发布 Linux/macOS、跨平台服务包或历史安装包。

## Studio 0.7.9 紧凑布局

- `tests/blockly_compact_check.ts` 在真实 Blockly SVG 中验证简单参数同排、复杂子树下排、重复标签消除、每个节点独立编辑和移出、一次撤销恢复、连接坐标贴合、注释与源码往返。
- 长参数备注的完整契约保留在提示中，真实悬停验证全文可见；长中文字段显示缩短，但编辑值、提示和往返源码保持完整。
- 仅更新 Windows 原程序并检查原生前端启动；未重跑其他平台或无关运行时回归。

## Studio 0.7.10 字符串目录与诊断

- `tests/string_palette_check.ts` 定向验证字符串常量目录、所有本级积木保留在可选择的叶分类、EchoLine 大小写建议、io 未加载提示及基础模板依赖。
- 使用 Windows 交付的 vwtcc.exe 实际加载 io 并输出 VerySh io OK。未执行 AutoPKU 账户、网络或配置操作。
- 浏览器控制的现有共享 daemon IPC 不可达，未改动或重启共享服务；本轮未声称通过真实浏览器目录点击。Windows 原生启动另外检查。

## Studio 0.7.11 名称补全与修复

- `tests/symbol_choices_check.ts` 定向验证作用域内变量/形参、基础和项目类型、库函数、模糊匹配、Unicode 范围修复、Load/Import 去重与别名避让、保留实参。
- `tests/symbol_field_browser_check.ts` 在独立后台页面使用真实 Blockly/DOM 验证下拉打开、模糊搜索、键盘选择、手写新名字、依赖与撤销、缺参空槽、类型修复和切换文件后的菜单清理。
- 使用后台内嵌浏览器真实点击 IDE 的问题面板，依次修复函数名、类型和变量；确认源码、积木和诊断同步。真实搜索 EchoLine 并打开参数表与完整示例。此前浏览器扩展 daemon 不可达，本轮使用独立的后台内嵌浏览器，未修改共享 daemon。
- Windows 原生前端另检查启动；不重复后端、跨平台、网络、AI 或游戏回归。

## Studio 0.7.12 AutoPKU 内部依赖

- tests/autopku_managed_check.py：移动带中文和空格的库目录，清空 PATH 并设置错误 PKU3B_BINARY 后，真实内置后端仍返回版本；损坏组件拒绝执行。
- 模拟认证验证临时配置、独立缓存、验证码传递、失败回滚、错误脱敏和 Logout 清理。真实后端离线读取测试用的 Windows 删除即关闭临时配置成功。
- 真实 VerySh 从另一工作目录调用 Version、Available、Configure、SetOTP、Logout 成功；没有登录真实账号或执行校园网络操作。
- 仅更新 Windows 原程序及当前 AutoPKU 增量包，不生成历史安装包。
