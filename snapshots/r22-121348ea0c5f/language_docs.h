#ifndef VERYSH_LANGUAGE_DOCS_H

#define VERYSH_LANGUAGE_DOCS_H

static const char* LanguageSyntaxDocumentation=R"VERYSH(

VerySh 基础语法（括号列表）

Prefix：源文件头。仅支持当前列表语法，文件头独占一行。

Compile True：可选编译头，紧接 Prefix；生成独立 EXE。

( ... )：不定长度列表，() 为空。列表以空白分隔，不用逗号。

括号不表示算术分组，也不自动创建作用域；* + A B - C D 是前缀计算。

Var Int X 0 / Assign X + X 1：声明与赋值。基础类型 Bool Char Int Long Double String；Long 为 64 位有符号整数。

Var Int @ Grid [ 8 , 6 ] / Grid [ 1 , 2 ]：数组维度、索引保留方括号。

Do Call 函数 ( 实参 ... )：求值并丢弃结果；表达式中的调用仍必须写 Call。

Def Int Add ( Int A Int B ) ( Return + A B )：参数列表、函数体列表。

Call Add ( 2 3 )：调用参数数量须符合函数签名，列表不意味着任意实参。

If 条件 ( 真分支语句 ... ) ( 假分支语句 ... )：空分支使用 ()。

While 条件 ( 语句 ... ) / Scope ( 局部语句 ... )。

For Int I From 0 To 10 Step 1 ( 语句 ... )：左闭右开，Step 默认 1，不可为零。

For 边界与步长求值一次，循环变量局部可见，负步长递减。

Break 退出最近循环，Gap 继续下一轮（For 会推进计数器）。

Return 表达式：从函数返回；Exit 结束顶层程序；Nop 为空语句。

Import Net & "relative/file.verysh"：隔离导入；同一文件初始化一次。

Export ( Connect Data Type Child )：公开函数、值、类型及导入的子库；未公开的成员不可跨模块访问。

Call From Net Connect ( 参数 ) / From Net Data / New From Net Type ( 参数 )。
Import Py & "python"：目录包使用 module.verysh 或 index.verysh，.verysh 后缀可省略。
Call From From Py Json Loads ( 参数 )：从总库选择子库。更多层级继续嵌套 From。

& "文本" / @ S / $ 表达式：字符串字面量、变量和转文字；+ 连接字符串。

转义：$n 换行、$t 制表、$$ 美元、$" 引号。# 行注释，## 成对注释。



Struct Vec2 ( Field Int X Field Int Y )：值结构体，字段默认零值。

Var Vec2 P New Vec2 ( 2 3 ) / New Vec2 ()：构造参数或全部默认值。

Class Counter (

 Private Field Int Value

 Init ( Int Start ) ( Assign Member Value Self Start )

 Public Def Int Add ( Int N ) (

  Assign Member Value Self + Member Value Self N

  Return Member Value Self

 )

)

Var Counter C New Counter ( 10 ) / Call Member Add C ( 2 )：类实例与方法。

Member 字段 对象 / Assign Member 字段 对象 值：字段访问与赋值。

Self 当前对象；类按引用传递。Public/Protected/Private 控制访问。

Class Child Extends Parent ( ... )：单继承；Override Def 显式重写。

Call Member 方法 Base ( 实参 )：基类调用；基类 Init 当前要求无参数。

Null / IsNull 对象 / IsA 类型 对象：空引用与类型判断。



Document 名称 & "说明、参数和示例"：在库自身源文件中注册文档。

Document Library & "库说明"：库级文档；库内方法说明自动按类名限定。

Call Help ( & "名称" ) 显示，Call Doc ( & "名称" ) 返回说明。

Library & "calc" / Export ( Add )：vwtcc --dll calc.verysh 编译插件 DLL。

DLL 对外使用基础类型，内部可使用类、结构体、Import 和其它库。

Call Load ( & "io" )：合并输入输出库，console/output 是库名别名。

REPL：vwtcc --repl；列表自动续行，:abort 放弃输入，:syntax 查看本页。

历史与上下键、Tab 补全可用；同名 Def 更新全局函数，已有调用使用最新定义。

旧语法、旧 Import/Export、点号模块访问和 As 别名均不支持。

Try ( 语句 ) Catch Error E ( 处理语句 )：捕获运行错误。

Throw & "消息" / Error & "消息" / Throw E：抛出、构造及重新抛出。

Member Message E / Member File E / Member Line E / Member Trace E：错误内容与调用栈。

List ( 1 & "two" ) / Map ( Pair & "key" 3 )：异构引用容器。

ListGet L I / ListSet L I V / ListPush L V / ListPop L / ListSize L。

MapGet M K / MapSet M K V / MapHas M K / MapRemove M K / MapSize M：String 键。

ForEach ( Item ) L ( 语句 ) / ForEach ( Key Value ) M ( 语句 )：快照遍历。

List 双绑定为索引和值；Map 单绑定为键。绑定在循环内有效，支持 Break/Gap/Return。

Function Work / Function From Net Work：获得稳定符号槽的 Func，REPL 重定义后调用最新定义。

Help ( From Net ) 等主题在字符串中写为 Call Help ( & "From Net" )。


Func：可放入 List/Map、作为参数及返回值，用 Call Value F ( 参数 ) 调用。
Lambda Int ( Int X ) ( Offset ) ( Return + X Offset )：返回类型、参数列表、显式捕获列表、正文列表。
捕获基础值与结构体按值复制，类和容器保留引用；闭包环境在离开创建作用域后仍有效。
方法中可显式捕获 Self；闭包保留词法成员访问权限。闭包中的赋值会更新独立捕获环境。
ThreadStart 接受 Func 与一个 String 参数；工作线程使用捕获对象图的独立快照。
Code ( 代码 ) 保存代码而不执行；ParseCode & "源文本" & "来源路径" 运行时构造代码值。
Compile DLL|EXE 代码值 ( Output & "文件名" Target X64|X86 Entry Main Capture ( Pair Offset Offset ) )。
默认使用当前运行时的位宽，Entry Main；只需 Output。可在程序和 REPL 中随时导出，无需编译头或 Library。
Capture 在调用时冻结显式符号值，支持共享和循环对象图；外部对象、窗口、文件、连接不可捕获。
Var Module M LoadArtifact Built / Call From M Add ( 2 3 )：通过 C ABI 2 加载并调用动态 DLL。
命令行：vwtcc --export EXE|DLL source.verysh --target X64 --output path.exe --entry Main。
Native Cpp ( & "库名" & "函数名" 参数 )：调用 C ABI 2 绑定；通常使用自动生成的前缀模块。
Native Python ( & "操作名" 参数 )：调用独立 64 位 CPython 工作进程；复杂对象用 PythonObject 显式释放。
String 与源文件统一为 UTF-8；TextLength 返回 UTF-8 字节数。各平台共用 C++ 语义分析、IR、对象与异常运行时。EXE/DLL 表示可执行程序/动态库种类，产物使用构建主机的 PE、ELF 或 Mach-O 格式。Windows 可显式选择 X86/X64；不同平台的二进制库不能混用。
)VERYSH";

#endif

