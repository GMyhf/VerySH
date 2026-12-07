# 库源码、文档注册和 DLL 编译

库文档是库自身的一部分。原生库的文档源文件位于各库目录的 `documentation.verysh`；用本语言编写的库，直接把 Document 写在实现文件中。说明会嵌入 DLL，运行时不读取 Markdown 或旁边的文档文件。

## 独立的文档声明语法

```text
Document 函数名 & "用途、参数、返回值和示例"
Document Library & "整个库的说明"
```

Document 是声明，内容必须是字符串字面量，可写在 Def 前后；`$n` 可插入换行。类内部的 `Document Move ...` 自动对应 `类名.Move`。签名来自函数定义或 DLL 注册信息，文档补充说明，不需要在多个地方维护签名。

```text
Def Int Add ( Int A Int B ) ( Return + A B )
Document Add & "返回 A+B。参数：Int A，Int B。示例：Call Add ( 2 3 )。"
```

`Call Help ( & "Add" )` 显示签名和说明；`Call Doc ( & "Add" )` 返回字符串。`Call Help ( & "库名" )` 显示库文档和公开函数；命令行为 `vwtcc --help 库名 [函数名]`。库应优先使用源码中的 Document 声明；RegisterDoc 可用于运行时生成的说明。

各原生库使用相同的文档声明格式。构建时，`tools/library_docs.py` 将它们转换成注册代码，再编入对应 DLL；`dlldoc` 向主程序登记，源码和 DLL 的说明一一对应。当前八个库合计有 280 条库级和函数级声明。修改某个库目录下的文档源文件后，重建该库即可更新帮助。

主程序基础语法的文档源是 `syntax/documentation.verysh`，运行时函数文档源是 `syntax/runtime.documentation.verysh`；与各库共用 Document 注册语法。`tools/library_docs.py` 生成 `.cache/library-docs/language_docs.h` 和内置注册代码。CLI、REPL 与编辑器使用相同正文：`vwtcc --help Var`、`Call Help ( & "Map" )` 或 IDE 右键帮助。`vwtcc --help syntax` 显示完整语法。

每个函数说明包括参数类型、必填项、默认值、语义、返回值、资源生命周期、运行条件和自包含示例。原生固定参数必须全部传入，API 的特殊值（如 0 表示屏幕）不是省略默认值。可选 Map 字段单独说明默认行为。`tools/export_docs.py` 将同一份源码文档导出为 [离线参考](reference/README.md)，不另外维护一套说明。

## 输入输出库 io

正式库名和产物是 **io / io.dll**，源码在 `lib/io/`。输入和输出共用同一个模块、同一条输入通道。兼容的 io ABI 会在主程序和脚本 DLL 之间共享，库重编译和文档更新不会额外创建输入预读缓冲。

```text
Prefix
Do Call Load ( & "io" )
Do Call Echo ( & "Name: " )
Var String Name Call ReadLine ()
Do Call EchoLine ( + & "Hello, " @ Name )
```

output 与 console 是兼容别名，均解析为 io.dll；不会为它们加载独立的输入或输出实现。现有 Echo、Text、Speak、ReadLine、ReadToken、ReadInt、TryRead 系列及键盘输入函数继续可用。

## 使用本语言编译 DLL

```text
Prefix
Library & "numbers"
Document Library & "一个用 VerySh 编写的数值库。"
Def Int Add ( Int A Int B ) ( Return + A B )
Document Add & "求和。示例：Call Add ( 2 3 )。"
Export ( Add )
```

保存为 numbers.verysh，然后运行：

```powershell
.\vwtcc.exe --dll numbers.verysh
Copy-Item numbers.dll lib/numbers.dll
```

生成源文件同目录、同文件名的 PE32 DLL。也可以使用 `Prefix` 后的 `Compile True` 文件头；有 Library 声明时生成 DLL，并且不会把 DLL 当 EXE 启动。Library 的名字用于库文档主题，建议与文件名及 Load 名称一致。

使用方：

```text
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "numbers" )
Do Call EchoLine ( $ Call Add ( 2 3 ) )
Do Call Help ( & "Add" )
```

DLL 包含本机机器码和内置运行时，不需要把 VerySh 源文件交给调用方，也不需要调用方安装 C++ 编译器。可使用 Import 拆分实现，内部可使用结构体、类、私有函数和持久全局状态；未列入 Export 的函数不会注册到调用方。

DLL 对外沿用原项目插件协议：PE 导出 dllinit、dlldoc、Eeg，由 dllinit 回调登记Export 列表中的各个函数。并非为每个脚本函数建立同名的 Win32 GetProcAddress 导出。C++ 宿主可按原插件协议加载；双方需要兼容的 32 位 C++ ABI。

公开参数和返回值支持 Bool、Char、Int、Double、String，按值传递；对象和结构体可在 DLL 内部使用，对外接口暂不传递它们。DLL 初始化语句在首次加载时运行；多次函数调用共享模块全局状态，并串行执行。卸载时先停止内部线程，再释放对象、机器码与依赖库。

库内 Load 默认会把依赖 DLL 一起打包；`Call Load ( & "外置库" False )` 保留外置加载。使用该 DLL 的脚本也可以继续打包成独立 EXE。产物带长度和哈希校验，同名文件只有在确认为同一来源的本工具产物时才会覆盖。

可运行示例位于 `samples/libraries/counters.verysh`：内部使用 Counter 类，对外导出两个基础类型函数。

```powershell
.\vwtcc.exe --dll samples/libraries/counters.verysh
Copy-Item samples/libraries/counters.dll lib/counters.dll
.\vwtcc.exe samples/libraries/use_counters.verysh
```

源模块通过 `Import 名称 & "路径"` 隔离加载；Library 则表示当前文件要生成原生 DLL，二者用途不同。DLL 内部可以保存 List、Map 和 Error，并使用 Try/Catch、ForEach；对外仍使用基础类型 ABI。详见 [模块、错误与容器](EXTENSIONS.md)。
