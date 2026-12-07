# 模块、错误与容器

所有形式都保持操作在前，圆括号只表示不定长度列表。当前只有一套语法，不提供旧 Import、单项 Export、点号模块访问或 As 别名写法。

## 模块隔离

```text
Prefix
Import Counter & "modules/counter.verysh"
Do Call EchoLine ( $ Call From Counter Next () )
```

`Import 模块名 & "路径"` 的两个操作数数量固定，不另加括号。路径相对包含它的文件解析。每个文件拥有独立的函数、类型和全局变量名字空间；模块可以调用已加载的原生库函数、读取插件常量和 Compile 设置，但不能隐式读取导入者的全局变量或调用导入者的脚本函数。

模块自身显式公开接口：

```text
Prefix
Var Int Count 0
Def Int Next () (
    Assign Count + Count 1
    Return Count
)
Export ( Next )
```

Count 只在该文件中可见。跨模块函数调用写 `Call From Counter Next ()`，全局值写 `From Data Value`，赋值写 `Assign From Data Value 表达式`。读取导出的字符串变量写 `@ From Data Name`。访问导出的数组可写 `From Data Grid [ 1 , 2 ]`。

导出的类型同样显式选择：

```text
Import Actors & "modules/actors.verysh"
Var From Actors Tank T New From Actors Tank ( 1 2 )
Do Call Member Move T ( 3 0 )
```

From 会检查名字是否导出，以及它是变量、函数还是类型；直接访问私有成员在解析时失败。模块别名只在声明它的文件可见，模块自己的依赖不会自动导入到调用方。

同一规范路径只初始化一次；使用不同别名导入同一文件，共享该模块状态。不同文件中的同名私有变量与函数互不影响。循环引用、同一文件内的重复别名和重复定义报错。模块状态属于当前运行实例；不同程序和不同 DLL 实例各自独立。

`Export ( 名称 … )` 可以公开函数、类型和全局变量。主文件声明 Library 并编译 DLL 时，Export 列表只允许基础类型参数与返回值的全局函数，导入模块的接口不会自动成为 DLL 接口。

使用 `Document Library & "说明"` 和 `Document Next & "说明"` 在模块自身文件中注册帮助。调用方通过 `Call Help ( & "From Counter" )` 查看模块概览，通过 `Call Help ( & "From Counter Next" )` 查看公开成员。

线程入口用 `Function From Network NetworkPump` 获取公开脚本函数的名称，例如 `Call ThreadStart ( Function From Network NetworkPump & "config" )`。本文件函数写 `Function Work`。这是线程接口所用的名称表达式，不是闭包。工作线程仍使用独立运行状态，通过参数和消息队列传递数据，不共享主线程的模块变量或容器。

## 错误处理

```text
Try (
    Var Int X / 1 0
) Catch Error E (
    Do Call EchoLine ( Member Message E )
    Do Call EchoLine ( Member Trace E )
)
```

Try 的正文与 Catch 的正文都是语句列表。Catch 绑定的 Error 只在处理块内可见。普通运行错误（算术错误、索引越界、缺少 Map 键、插件异常等）和显式 Throw 都可以处理。解析错误发生在运行前，不能使用 Try 捕获。

Error 是内置引用类型，提供公开字段：

| 字段 | 类型 | 含义 |
|---|---|---|
| Message | String | 原始错误信息 |
| File | String | 出错文件 |
| Line | Int | 出错语句行号 |
| Trace | String | 含函数名、源文件和行号的调用栈 |

`Throw & "说明"` 在当前语句位置创建并抛出 Error。`Error & "说明"` 创建一个带当前位置和调用栈的 Error 值，`Throw E` 可以抛出或重新抛出它；重新抛出保留已有来源。

处理错误时会清理失败调用的局部作用域、表达式栈和循环状态，然后运行 Catch。已经完成的赋值、容器修改、文件或网络操作不会回滚。Return、Break 和 Gap 可以穿过 Try/Catch。未捕获的错误由命令行或 REPL 显示，REPL 随后可以继续输入。当前不提供 Finally 或按异常子类匹配。

## List 与 Map

```text
Var List Items List ( 1 2 & "three" )
Do ListPush Items 4
Do ListSet Items 0 10
Var Int First ListGet Items 0

Var Map Scores Map ( Pair & "blue" 2 Pair & "orange" 1 )
Do MapSet Scores & "blue" 3
Var Int Blue MapGet Scores & "blue"
```

List 和 Map 是内置引用类型，元素可以是任意现有值，包括字符串、结构体、类和其它容器。`()` 是空初始化列表。Map 的每个初始项以 Pair 开头，固定读取 String 键和一个值；重复键使用最后一次的值，并保留最初的插入位置。

| 前缀操作 | 结果 |
|---|---|
| `ListGet 列表 索引` | 读取元素；索引从 0 开始 |
| `ListSet 列表 索引 值` | 替换元素，返回 True |
| `ListPush 列表 值` | 追加元素，返回新长度 |
| `ListPop 列表` | 删除并返回最后一个元素 |
| `ListSize 列表` | 元素数量 |
| `MapGet 字典 键` | 读取值；缺少键时抛出 Error |
| `MapSet 字典 键 值` | 新增或替换，返回 True |
| `MapHas 字典 键` | 是否存在该键 |
| `MapRemove 字典 键` | 删除键，返回是否存在 |
| `MapSize 字典` | 键值对数量 |

这些操作的参数数量固定，不使用调用括号，也不加 Call。Call 用于脚本函数和插件函数。需要将任意元素打印为字符串时使用 `$ ListGet Items 0`；当元素类型已知为 String 时，可以直接用于 String 参数。

容器赋值与传参共享同一个容器。存入或取出结构体时按值复制；类和嵌套容器保持引用。Map 按插入顺序遍历，键使用 UTF-8 String 精确比较。List 最多一百万项，Map 最多一百万个键值对。容器与对象使用同一套循环引用回收机制。容器可通过新增 C ABI 2 的 JSON 值跨动态 DLL 传递；原注册接口只承载基础类型。

REPL 与 `$` 会显示容器内容，过长或过深时截断，对循环引用显示标记。圆括号列表本身仍然只是语法结构；只有 List 或 Map 操作才创建运行时容器。

## ForEach

```text
ForEach ( Item ) Items (
    Do Call EchoLine ( $ Item )
)
ForEach ( Key Value ) Scores (
    Do Call EchoLine ( + @ Key $ Value )
)
```

绑定列表允许一项或两项，类型根据当前值确定：

| 容器 | 一项绑定 | 两项绑定 |
|---|---|---|
| List | 值 | 索引、值 |
| Map | 键 | 键、值 |

绑定变量只在循环内有效。遍历开始时对项目做快照，循环内增删、修改原容器不会改变本次迭代的项目集合；快照中的结构体按值复制，类和容器仍保留引用。给绑定变量赋值不会写回容器，写回使用 ListSet 或 MapSet。支持 Break、Gap、Return，并能与 Try/Catch 嵌套。

完整示例：`samples/extensions.verysh`。REPL 自动加载 io，可直接输入上述语句，未闭合列表自动续行；Tab 补全包含新关键字、模块名和公开符号，函数重定义继续生效。
