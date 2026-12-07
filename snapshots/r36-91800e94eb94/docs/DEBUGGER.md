# VerySh Studio 调试器

点击顶部“调试”或按 F5，程序会在第一条可执行语句之前暂停。调试使用与正常运行相同的 VerySh 运行时；没有另外一套解释器，也不要求改变前缀语法。即使源文件写了 Compile True，IDE 的调试会话也直接执行当前源码，并保留源码位置。

| 操作 | 使用方法 |
| --- | --- |
| 设置或删除断点 | 点击文本行号左侧空白栏；也可把光标放到该行按 F9，或右键积木选择“切换此行断点”。断点应放在可执行语句所在行，注释和 Def 声明不会执行。 |
| 继续 | F5 或调试面板的“继续”，运行到下一个断点、异常或程序结束。 |
| 单步 | F11 或“单步”，执行到下一条语句；调用 VerySh 函数时会进入函数体。循环会停在下一次条件检查或循环体语句。 |
| 暂停 | 点击调试面板“暂停”，在下一个运行时检查点暂停；外部库阻塞期间需等其返回。 |
| 停止 | Shift+F5、顶部停止按钮或调试面板停止按钮。结束本次进程及其子进程；阻塞在程序输入或外部调用时也可停止。 |

黄色表示当前执行位置，红色表示异常节点。文本和积木自动切换到同一文件并定位同一源码范围；异常发生在表达式中时，定位到出错的运算、调用或参数节点。语法错误仍由原有实时诊断处理。异常在抛出时暂停；点击继续后，已有 Try/Catch 会按语言规则处理它，未捕获错误则结束程序。

“调试”面板包含调用栈、当前帧变量和全局变量。点击调用栈条目可切换到调用方并查看那一帧的变量。展开 List、Map、结构体或类实例查看内容；#编号标识同一个对象，循环引用不会自动无限展开。对象字段每次加载 100 项，可点击“加载更多”；标量预览最多 2048 个 UTF-8 字节，每个变量列表最多 500 项。查看值不调用用户方法或 Python 属性。运行期间不能查看新的展开内容；结束后保留最后一次快照。

调试期间源码暂时只读，避免运行版本和编辑版本错位；可以查看其他文件、设置/删除断点、移动画布和阅读帮助。停止后恢复编辑。终端新增“程序输入”，输入内容按 Enter 发给程序的 ReadLine/ReadInt 等函数；它与调试命令、REPL 输入分开。

当前调试范围是 Windows IDE 启动的 VerySh 源文件主执行线程，包含导入模块、函数、闭包和对象方法。C++ DLL、Python 工作进程及已经编译的外部产物是调用边界，不能进入其实现内部单步；工作线程没有独立的断点/暂停控制。停止调试会结束本次程序的进程树。

## 完整示例

打开 `runtime/samples/debugger/main.verysh`，在 `Increment` 函数内的 `Var Int Next` 行设置断点，然后按 F5。继续到断点后可看到参数 Value，按 F11 看到 Next 更新，再展开全局 Items/Player/Position。示例的最后一条语句故意除以零，用于验证红色节点定位。

```verysh
Prefix
Do Call Load ( & "io" )
Var List Items List ( 1 2 )
Var Map Player Map ( Pair & "name" & "小明" Pair & "hp" 100 )
Struct Point ( Field Int X Field Int Y )
Var Point Position New Point ( 3 4 )
Def Int Increment ( Int Value ) (
    Var Int Next + Value 1
    Do ListPush Items Next
    Return Next
)
Var Int Result Call Increment ( 4 )
Do Call EchoLine ( Call Format ( & "结果：{}" List ( Result ) ) )
# 故意触发异常：文本与积木应同时高亮 / 1 0
Do / 1 0
```
