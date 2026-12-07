# VeryShG：脚本解释器与轻量 x86 编译器

VeryShG 是一个保留空格分隔、类型标记和前缀运算风格的 Windows x86 脚本语言。源文件以 `Prefix` 开头，括号统一表示不定长度列表：函数参数、实参、语句和类成员都使用同一套边界规则。支持递归、模块隔离、结构体、继承多态、Try/Catch 和 List/Map，只保留当前列表语法。

主程序内置 x86 代码生成器及运行时模板。前缀脚本直接运行时也只解析一次再生成机器码；加入 `Compile True` 可生成独立 EXE，使用者无需安装外部编译器。插件支持 console/EasyX、WebSocket、真正的工作线程及基础 OpenGL 三维绘图。

## 交互运行 REPL

直接运行 `vwtcc.exe` 或 `vwtcc.exe --repl`。默认使用列表语法并加载 io；表达式自动显示值，语句只执行新输入，变量、函数、类和对象在会话内保留。

```text
>>> Var Int X 1
>>> Assign X + X 2
>>> + X 4
7
>>> Def Int Twice ( Int N ) (
...     Return * N 2
... )
>>> Call Twice ( X )
6
```

未闭合的列表自动续行，只有完整输入才执行；`:abort` 放弃当前多行输入，`:help` 查看命令，`:syntax` 查看基础语法，`:quit`/`:exit`/`Exit` 退出。语法或运行错误后可继续输入，已经发生的赋值和输出不会回滚。Import 以启动目录为基准；不重放已有输入。会话会重新生成累计代码，但保留运行状态；当前不支持在 REPL 启动工作线程或编译 Library/Export，使用脚本文件完成这些任务。

控制台中用 ↑/↓ 浏览历史，↓ 回到末尾时恢复尚未提交的草稿；支持左右移动、Home/End、Backspace/Delete，Ctrl+U 或 Esc 清空当前行，Ctrl+C 放弃当前续行。Tab 补全关键字、当前变量、用户函数、已加载插件函数、类型和成员名；有多个匹配时先补齐共同前缀，再按 Tab 显示候选（最多 20 个）。

历史按输入行保存，最多 500 条，默认文件为 `%LOCALAPPDATA%\VerySh\repl_history.txt`（UTF-8）。`:history` 查看，`:clear-history` 清除；环境变量 `VERYSH_REPL_HISTORY` 可指定文件，设为 `-` 禁用持久化。重定向输入继续使用 io 的读取通道，不访问历史文件。

REPL 允许再次 `Def` 同名全局函数，函数体、参数和返回类型可更新，已有函数的调用也使用最新定义；参数数量不匹配时在调用时报错。变量和对象状态保留，已有语句不会重新执行。类和方法的重复声明、普通脚本中的重复 `Def` 仍按原有规则处理。

```text
>>> Def Int Twice ( Int N ) ( Return * N 2 )
>>> Call Twice ( 3 )
6
>>> Def Int Twice ( Int N ) ( Return * N 3 )
>>> Call Twice ( 3 )
9
```

## 模块、错误处理和容器

模块使用显式前缀选择，不使用点号访问或 As 别名：

```text
Prefix
Do Call Load ( & "io" )
Import Counter & "modules/counter.verysh"
Do Call EchoLine ( $ Call From Counter Next () )
Var Map Scores Map ( Pair & "blue" 3 Pair & "orange" 1 )
ForEach ( Team Score ) Scores (
    Do Call EchoLine ( + @ Team $ Score )
)
Try ( Do MapGet Scores & "unknown" ) Catch Error E (
    Do Call EchoLine ( Member Message E )
)
```

上例可在 `samples/` 下保存运行；完整示例为 `samples/extensions.verysh`。模块通过 `Export ( 名称 … )` 公开接口，私有名字互不影响，同一文件的多个导入共享状态。容器支持增删读写、快照遍历及循环引用回收，Error 提供消息、文件、行号与调用栈。详细规则见 [模块、错误与容器](docs/EXTENSIONS.md)。REPL 支持新语法的多行输入、显示、补全及错误恢复。

## Python 开发脚本与快速迭代

Python 脚本服务于开发流程；解释器、生成的 EXE 和脚本 DLL 均由 C++ 实现，运行时无需 Python。

- `tools/library_docs.py`：构建时将各库文件内的 `Document` 声明转成嵌入文档。
- `tools/fetch_easyx.py`：构建时下载并校验固定版本的 EasyX SDK，已缓存时复用。
- `tools/easyx_catalog.py`：开发时检查 EasyX 接口和文档覆盖情况。
- `tests/check.py`、`tests/repl_check.py`：当前语法的定向检查；`tests/tanks_check.py`：按需验证游戏。历史检查保存在 `tests/historical/`。

快速迭代时优先增量编译，只检查本次改动的关键路径；完整回归和性能比较留到发布前或需要排查相关问题时运行。`.cache/` 中的临时调试脚本和检查结果是可再生的开发产物。

## 先运行联机坦克 demo

```powershell
.\build.ps1
.\samples\tanks\play.ps1
```

自动启动服务端和两个图形客户端。点击窗口后用 WASD/方向键移动，空格开火，Esc 退出。支持碰撞、炮弹、生命、重生和比分；服务端统一计算战斗结果。局域网、独立 EXE 及自动对战命令见 [坦克 demo](samples/tanks/README.md)。

## 新语法示例

```text
Prefix
Do Call Load ( & "io" )
Def Int Sum ( Int N ) (
    Var Int Total 0
    For Int I From 0 To N (
        Assign Total + Total I
    )
    Return Total
)
Do Call EchoLine ( $ Call Sum ( 5 ) )
```

完整规则见 [全前缀语法](docs/PREFIX.md)、[结构体与类](docs/OBJECTS.md)。库源码、文档声明和 DLL 编译见 [库开发说明](docs/LIBRARIES.md)；联网、线程和三维接口见 [新库说明](docs/NETWORKING.md)。

## 库自带文档与脚本 DLL

各库的文档写在自己的 `lib/库名/documentation.verysh` 中，用独立声明注册并嵌入 DLL：

```text
Document Library & "库整体说明"
Document ReadLine & "读取一整行；返回 String。示例：Call ReadLine ()。"
```

主程序的基础语法文档直接内置，可用 `vwtcc --help syntax` 查看，不依赖外部说明文件。正式输入输出库为 `io.dll`，旧的 output/console 是兼容别名。

本语言也可以编写库：使用 `Library & "名称"` 声明，`Export ( 函数名 )` 公开接口，然后编译：

```powershell
.\vwtcc.exe --dll samples\libraries\counters.verysh
Copy-Item samples\libraries\counters.dll lib\counters.dll
.\vwtcc.exe samples\libraries\use_counters.verysh
.\vwtcc.exe samples\objects.verysh
```

生成真正的 32 位插件 DLL，保留模块全局状态，内部可以使用类和结构体；对外参数和返回值沿用原插件的五种基础类型。


```text
VeryShG.dev             主解释器项目，生成 vwtcc.exe
main.cpp               运行时值、变量及命令行入口
verysh.h               类型、变量、读取器、层次和执行器
plugin.h               与原包兼容的插件调用接口
lex.h                  按行拥有的词元缓存与读取游标
compiler.cpp           x86 机器码生成
prefix.cpp             统一列表解析、函数和多文件关联
native.cpp             本机代码、函数、对象调用与持久 DLL 模块运行状态
objects.cpp            自定义结构体/类、值复制与循环引用回收
module.cpp             脚本 DLL 的插件入口与导出函数适配
package.cpp            EXE 生成、DLL 打包、子进程和清理
docs.cpp               函数、常量与插件离线帮助注册
lib/
  math/math.dev        数学函数
  io/io.dev            合并输入输出、文本、语音；各库内有文档源文件
  dailysystem/dailysystem.dev  系统与键鼠函数
  teasyx/teasyx.dev    官方 EasyX SDK 图形接口
  null/null.dev        原包 eg.zip 中的 ABC 示例
  websocket2/          WebSocket 文本连接，基于 Winsock2
  threads/             线程安全 String 队列
  opengl3d/            系统 OpenGL/GLU 的基础立体图形
  *.dll                各项目的编译产物
samples/               可运行示例
build.ps1              可选的一键编译脚本
```

## 在 Dev-C++ 中使用

1. 打开 `VeryShG.dev`，选择“编译并运行”。项目通过自定义 `Makefile.win` 构建内置运行时资源，默认运行 `samples/prefix.verysh`。
2. 若修改某个 DLL，可打开它的 `.dev` 项目或运行对应 `Makefile.win` 编译。产物会输出到上一级的 `lib/*.dll`。
3. DLL 本身不直接运行；返回主解释器项目，用脚本调用它即可。
4. 运行目录应为本工程根目录，因为原来的 Load 函数按 `./lib/名称.dll` 加载插件。

原有源码及 `.dev` 为 **GBK / Windows 中文 ANSI**；新增 C++ 文件使用兼容 GBK 的 ASCII，编译器输入和执行字符集也指定为 GBK。
编辑器打开源码时选择 GBK；不要把它当 UTF-8 再保存。此 Markdown 说明文件是 UTF-8。
所有工程都显式指定 `-m32`，主程序、DLL 及其标准库 ABI 必须兼容。

本次使用本机 Dev-C++ 所带 MinGW 4.9.2，已执行主程序和每个 DLL 的独立 Makefile 构建。
另有不依赖 IDE 的编译方式：

```powershell
.\build.ps1 -Compiler 'D:\Code\Dev-Cpp\MinGW64\bin\g++.exe'
.\vwtcc.exe samples\demo.verysh
```

开发构建会用 Python 3 和 Windows 自带 tar 校验并解包固定版本的官方 EasyX SDK，保存到本地 `third_party/easyx/`，不运行安装器或修改编译器安装目录。首次构建需要联网；之后文件哈希匹配时可离线构建。来源与哈希见 [THIRD_PARTY.md](THIRD_PARTY.md)。

## 控制台输入与帮助

正式模块为 `io`，`console` 和原来的 `output` 都指向它，可以同时使用原有输出函数及新的输入函数：

```text
Prefix
Do Call Load ( & "io" )
Do Call Echo ( & "Name: " )
Var String Name Call ReadLine ()
Do Call EchoLine ( + & "Hello, " @ Name )
Do Call Help ( & "ReadLine" )
```

提供 ReadLine/ReadToken/ReadInt/ReadDouble/ReadBool/ReadChar、保留目标值的 TryRead 系列及 GetKey/KeyHit。String 返回函数可直接写在 String 表达式中，字符串变量仍使用 `@`。

插件可选导出 `dlldoc(Setdoc)` 注册参数说明及示例；脚本可通过 Help/Doc 查询，命令行使用 `vwtcc --help console ReadLine`。原有 DLL 注册 ABI 保持兼容。完整说明见 [输入与插件文档](docs/PLUGINS.md)。

## 官方 EasyX

图形插件使用官方 EasyX 26.9.25 的 32 位 TDM-GCC 静态库，保留原有六个名称，并提供 189 个脚本接口，覆盖官方头文件的 114 个全局函数名。支持绘图、文字、图像读写、工作图像、批量绘制、线型与填充、裁剪区域、现代及旧式消息 API。

复杂类型通过受管理的 Int 句柄提供；closegraph/closeg 会在关闭 SDK 前释放这些对象。标准输入输出通道在 SDK 初始化、关闭前后保留，避免破坏重定向。具体重载名称、类型适配、参数和示例见 [EasyX 接口清单](docs/EASYX.md)。

## 编译为独立 EXE

在第一个有效语句处声明编译模式，前面可以有空行及注释：

```text
Prefix
Compile True
Do Call Load ( & "io" )
Do Call Load ( & "math" False )
Do Call Echo ( $ Call sqrt ( 9 ) )
Exit
```

运行 `vwtcc.exe demo.verysh` 后，生成同目录的 `demo.exe` 并立即运行；
也可以使用 `vwtcc.exe --compile-only demo.verysh` 只生成文件。生成物运行时无需源脚本或 VeryShG。
省略编译头或声明 `Compile False` 时，在当前进程生成并运行机器码。开关只在文件开头生效，后续赋值不切换执行方式。

`Load` 的第二个可选布尔参数控制 DLL 打包，省略时跟随最初的 `Compile` 设置：

- 编译模式中的 `Do Call Load ( & "io" )` 将 `io.dll` 打包进 EXE。
- `Do Call Load ( & "math" False )` 保留外置加载，仍按原来的 `./lib/名称.dll` 规则查找。
- 只有外置加载允许动态库名。打包库名必须是字面量且不含路径；打包参数必须是 `True`、`False` 或初始 `Compile` 值，属于构建设置。
- 直接运行时，显式打包参数也按声明处理。

编译器读取 DLL 的 PE32 导入表，递归收集本地非系统依赖，不在构建时执行插件。
系统 DLL 仍由 Windows 提供。延迟导入 DLL 暂不支持打包，可以选择外置加载。
已打包 DLL 在运行时释放到独立临时目录，执行对应 `Load` 时才初始化，卸载后清理。
清理失败会保留文件并报告位置；强制终止生成程序时可能留下临时文件。

生成物包含预先生成的 x86 机器码和共享运行时，不包含字节码解释循环或通用 C++ 编译工具链。
变量、动态类型运算、字符串及 DLL ABI 由共享辅助函数处理，分支和循环生成为本机跳转。
生成独立产物需要承担打包和进程启动开销。

编译失败不会运行旧 EXE；同名文件只有在可验证为同一源路径的本工具产物时才会更新。
载荷保存版本、长度、源码位置和 SHA-256 校验，校验用于发现损坏，不是发布者身份认证。
直接运行和编译都会先解析整个脚本；解析嵌套深度上限为 256。

## 验证与性能测量

```powershell
python tests/check.py
python tests/repl_check.py
```

当前检查覆盖模块隔离与导出、异常展开、List/Map/ForEach、现有控制流、EXE/DLL 产物及 REPL 恢复。图形和联网场景按改动需要另行验证。原恢复阶段的基线脚本与记录归档到 tests/historical 和 [历史验证记录](docs/VALIDATION.md)，不作为当前语法的兼容要求。

## 更多示例

`samples/lists.verysh` 展示顺序列表、函数、For 和 Scope；`samples/objects.verysh` 展示类和多态。所有 samples 源文件均使用当前列表语法，包括联机坦克 demo。

字符串以 `& "..."` 表示，字符串变量用 `@ Name`，数值转字符串用 `$`。算术运算采用前缀形式，无需分组括号。完整规则见 [语法说明](docs/PREFIX.md)。

## 恢复基线的验证与边界

- 34 组脚本与原 EXE 输出一致，包含类型转换、中文、数组、嵌套循环和插件引用参数。
- 五个 DLL 均能重新编译；null 的 ABC 调用、图形像素读回和图形脚本已通过检查。
- 原包完整 `easyx.verysh` 示例已运行成功。
- 二进制及原始反编译证据另存于上一层分析目录，不混入这个维护工程。

这是根据符号、反编译结果、现存 DLL 源码和运行对照重建的可维护源码，不能逐字还原原始注释、
局部变量名和文件划分。具体兼容行为和必要修正见 [RECOVERY.md](RECOVERY.md)。

恢复基线曾使用自制 Win32 图形兼容层；当前版本已将其替换为官方 SDK，原始六个接口通过兼容名称保留。
