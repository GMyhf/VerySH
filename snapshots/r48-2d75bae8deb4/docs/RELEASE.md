# VerySh Studio 0.7.20

0.7.20 调整 GC 分配压力触发和线性扫描，融合普通 List 操作并缓存字段布局；Windows x64 增加可回退的类型化函数原生区域、自动构建缓存和 PCRE2 JIT。保持 Struct 值复制及容器/类引用共享。原 Windows IDE 与 x64/x86 普通运行时就地更新；本轮原生区域只支持 x64。范围与依赖见 `NATIVE_TIER.md`，冷构建和缓存后十项评测见 `NATIVE_PERFORMANCE.md`。

0.7.19 加入基于语法树的保守逃逸分析、局部对象池、临时结构体所有权转移及局部返回优化。保持 Struct 值复制和 List/Map/Class 共享引用；未知用途保留普通堆路径。原 Windows IDE、x64/x86 运行时和 io 内部 ABI 同步更新，不生成历史安装包。实现范围见 `ESCAPE_ANALYSIS.md`，完整示例见 `samples/local_allocations.verysh`；十项 Benchmarks Game 本地评估与复现见 `BENCHMARKS_GAME.md`。

0.7.18 加入 Windows x64 数值循环机器码、纯数值函数内联和类型化 Map 循环。自动选择优化并在不支持或守卫失败时回退；保持前缀语法、结构体值复制及调试行为。详细范围、停用选项和 JavaScript 实测见 `NUMERIC_TIER.md`、`PERFORMANCE.md`；完整示例为 `samples/numeric_tier.verysh`。原 Windows 目录的 x64/x86 运行时与内嵌导出模板同步更新，不生成新安装包。

0.7.17 修复同类型赋值移动路径绕过 Struct 值复制的问题，并补齐 Any 包装、传参与返回的结构体值复制边界。List、Map 和 Class 字段继续共享对象；数值快路径、表达式/语句融合、变量槽缓存及 Map 索引优化保持启用。Windows 原目录的 x64/x86 运行时与内嵌导出模板一同更新，不生成历史安装包。

0.7.16 加入共享分析缓存、参数类型检查和符号重命名。文本/积木诊断共用结果；F2 重命名同步处理跨文件静态引用、导出、文档主题和闭包捕获，支持预览与整批撤销。修复 CRLF/LF 混用导致保存后无法撤销重命名的问题。只更新原 Windows 程序，语法及运行时语义保持不变。

0.7.15 增加 Windows `.verysh` 文件关联设置入口、当前默认程序查询，以及双击/命令行指定源码文件启动。默认应用的最终选择由 Windows 系统页面完成；仅打开源码，不自动运行。只更新原 Windows 程序。

0.7.14 加入 Windows 源码调试：断点、单步进入、继续、暂停、停止，文本与积木同步定位，调用栈及可展开的变量/容器/对象查看，异常定位到表达式节点。继续沿用共享 IR 运行时。调试面板问号按钮提供用法及完整示例；详细范围见 `runtime/docs/DEBUGGER.md`。本轮只就地更新原 Windows IDE 和其 x64 调试运行时。

本次 Windows 增量更新加入 io.Format / io.FormatMap、格式化积木与补全、模板静态诊断及完整帮助示例。原免安装目录内的 IDE 和 x64/x86 io.dll 就地更新，不生成历史安装包。使用示例：runtime/samples/io_format.verysh；参考：runtime/docs/reference/native/io.md。

AutoPKU 使用随库附带并校验的内部后端，代码无需 exe 路径或 PATH。新增 Login、SetOTP、Logout；Configure 只保留 timeout。完整函数文档与模板同步更新，增量 AutoPKU 包包含 Windows 后端。

函数、变量、类型字段增加可搜索的补全选择，保留手动输入；选择库函数自动加载/导入并保留实参。积木右键、问题面板和文本诊断支持拼写/大小写一键修复。帮助入口支持搜索基础语法、库说明及函数完整文档。本轮仅更新 Windows 原程序。

新增明确的“数据 → 字符串”目录，优先显示 & 字符串常量，保留可独立编辑的引号文本子节点；统一目录与叶分类，避免父目录积木不易找到。函数诊断提示大小写和所需 Load 语句，基础 io 模板自动加载 io。仅更新 Windows 原程序。

0.7.9：简单参数横排，复杂子树下排；去掉重复标签并压缩空白。长参数备注和长字段显示省略摘要，悬停查看完整内容；保持独立节点和文本同步。仅替换 Windows 原程序。

本版恢复真正的 Blockly Geras 积木视图：凹凸接口紧密贴合，原生插入占位/让位与高亮，最近操作置顶，原生垃圾桶及自由画布。Prefix/列表提供加减槽位，移除槽位保留已有子树；完整参数节点、文本双向同步、自动 Import 和原有项目布局继续保留。

运行 `verysh-studio.exe` 打开本地编辑器。Windows 需要 WebView2；安装包可在缺少运行时时下载它。

便携目录中的主要入口：

```powershell
.\verysh-studio.exe
.\runtime\vwtcc.exe --repl
.\runtime\vwtcc.exe .\runtime\samples\closures.verysh
.\runtime\vwtcc.exe .\runtime\samples\freeglut.verysh
.\verysh-studio.exe --serve --web .\website --port 32123
```

本地网页地址为 `http://127.0.0.1:32123/`。单独部署 website 目录可离线编辑、导入/导出项目；编译与执行需使用上述本地服务的同源界面。

含 Python 的分发会优先使用 `runtime/python/python.exe`，是独立的 64 位 CPython，官方 OpenAI SDK 固定 2.47.0。也可通过 `VERYSH_PYTHON` 指定外部 64 位解释器。AI 支持显式配置或环境变量；“OpenAI · 本地配置”模板在 settings.verysh 中填写 key、模型和地址。空白分发只有占位符。

现代绘图示例需要支持 OpenGL 3.3 的驱动。x86 编译器放在 `runtime/x86/`，可以从 x64 编译服务选择 `Target X86`。

完整接口见 `runtime/docs/NEXT_STAGE.md`；实际检查见 `runtime/docs/VALIDATION.md`。新产物不兼容旧载荷与旧语法。项目文件、布局和凭据均不包含在空白编辑器分发中。

编辑器工作区、积木编辑、项目模板和实时诊断见同目录 `STUDIO.md`。主题、面板布局会记住上次选择。标准便携包不含 Python；`VerySh-Studio-portable-python.zip` 附独立 Python 工作进程。

Python 总库与使用示例见 `runtime/docs/PYTHON_LIBRARY.md`，示例位于 `runtime/samples/python/`。

0.6 新增可展开的库/子库积木树、自动导入与文档提示；system 环境变量接口；无需环境变量的 OpenAI 模板；AutoPKU 包和 pku3b 命令。详见 runtime/docs/AUTOPKU.md。

统一 C++ 运行时、Linux 本地服务包及 macOS 构建入口见 runtime/docs/CROSS_PLATFORM.md。Windows/Linux 的语言与动态导出使用同一实现；Windows 专用系统库及未验证环境在文档中单独列出。

0.7 使用统一 C++ IR 运行时，载荷升级为 7（C ABI 仍为 2）。Linux 使用相同语言模型与动态导出；运行核心语言不再需要 Node/Python。独立 Python 解释器已从源码与活动分发移除。

发布目录按产物类别只保留当前版本。发布脚本会清理旧安装包、旧发布备份和过期网页资源，不再创建历史便携目录或 SDK 副本；编译依赖缓存继续复用。可用 `tools/clean_releases.ps1` 单独清理，或加 `-WhatIf` 预览。

0.7.1 修复资源管理器与本地项目操作：按需展开真实目录，显示普通文本、图片与二进制资源；支持 GB18030 和带 BOM 的 UTF-16/UTF-8。新建项目与保存已有文件分离，重名保留输入并显示行内提示；保存冲突先确认。Prefix 根新增 − 删减位置/末尾子树，右键可删除指定整条语句及子树；每行只保留顺序编号，右键或 Alt+↑/↓ 排序，支持撤销与文本同步。

0.7.2 新增资源管理器右键菜单、F2 重命名与 Delete 移到回收站，文件夹操作同步标签页和未保存缓冲；修正表达式无法接入 Prefix 的连接规则，语句位置自动生成 Do，提供右键接入末尾。

0.7.3：资源复制/剪切/粘贴与拖拽传输、Import 路径重构、根目录与完整位置、最近项目、语句右键帮助、统一 Codicons；构建完成自动显示产物，并修复 Windows 相对模块导入的长路径问题。

0.7.4：积木改为完整语法树，每个参数、类型、名称和列表都是独立节点。🍃 叶子行仅压缩显示；加法形态统一，字符串前缀可整体替换为变量。增加角色与类型配色、通用子树替换、拖放替换保护及旧布局迁移，继续保留文本同步、自动导入和撤销。

0.7.5：库函数目录移除重复的 Do 模板，按接入位置自动决定调用形式。库内帮助支持正确的换行与引号解码、独立代码示例和复制；AutoPKU、JSON 帮助补充具体参数与示例，说明 config 的含义及生成方法。

0.7.6：全部随包库与基础语法补充参数契约、默认值、返回值及完整初始化/释放示例；编辑器、CLI、REPL 和 DLL 帮助共用源码说明，提供离线参考索引。积木恢复拼接凹口与开放 C 形分支，保留完整独立节点及文本同步。修正 CLI 将核心帮助主题当库名加载、生成绑定模块资源路径查找的问题。

0.7.7：按焦点管理选择和快捷键，修复字段文字选择与面板拖动取消。积木连接凹凸配对，支持自由画布坐标、接口吸附、垃圾桶与恢复、复制剪切粘贴和撤销；保持 Prefix 执行顺序、完整节点及文本同步。布局格式 6 保存游离位置和临时不完整树。
