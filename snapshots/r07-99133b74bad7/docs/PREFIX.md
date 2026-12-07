# 全前缀语法

新脚本以 `Prefix` 开头。Prefix 和可选 Compile 文件头各占一行；其余词之间用空白分隔，换行只用于排版；函数名在参数之前，算术运算符在操作数之前。原有按行脚本继续兼容，不加 `Prefix` 即可沿用。

```text
Prefix
Compile True
Do Load ( & "console" )

Def Int Factorial Int N EndDef
    If <= N 1
        Return 1
        Return * N Factorial ( - N 1 )

=-=
    Var Int Answer Factorial ( 6 )
    Do EchoLine ( $ Answer )
```

`Compile True` 是可选的文件头，位于 `Prefix` 后第一个有效位置；运行脚本会生成并启动同名独立 EXE。`Compile False` 或省略时直接在当前进程生成和运行机器码。`--compile-only` 只生成 EXE。旧的 `Var Bool Compile = True` 文件头仍可放在 `Prefix` 前。

## 语句

下表中 `表达式` 返回值，`语句` 执行动作。顶层可顺序写多条语句；控制结构与函数体各接收一条语句，使用 `=-=` 将多条动作组合起来。

| 写法 | 含义 |
|---|---|
| `=-= 语句甲 语句乙` | 严格读取两条语句，先甲后乙；不创建作用域 |
| `Var Int X 表达式` | 声明一个变量并初始化；支持基础类型及自定义 Struct/Class 类型 |
| `Var Int @ Grid [ 8 , 6 ]` | 声明零值数组；维数与索引沿用旧格式 |
| `Assign X 表达式` | 修改变量；数组可写 `Assign Grid [ 1 , 2 ] 7` |
| `Do 函数名 ( 参数 , 参数 )` | 求值并丢弃结果；旧的 `-` 写法也可用 |
| `If 条件 语句甲 语句乙` | 真执行甲，假执行乙；两条分支都必须写 |
| `While 条件 语句` | 条件为真时重复执行 |
| `Scope 语句` | 建立块作用域，离开时释放局部变量 |
| `Break` / `Gap` | 退出最近的 While / 继续下一轮；必须位于循环体内 |
| `Return 表达式` | 从当前函数返回，穿过循环和 Scope |
| `Nop` | 空语句，可用于没有动作的 If 分支 |
| `Exit` | 结束顶层程序；函数内使用 Return |
| `Import & "relative/file.verysh"` | 引用另一个前缀文件 |

例如，三条动作写成 `=-= A =-= B C`。可以逐行排列：

```text
Def Int Count Int Limit EndDef
    =-= Var Int I 0
    =-= While < I Limit
            =-= Do EchoLine ( $ I )
                Assign I + I 1
        Return I
```

新语法的 `Var` 每次声明一个名字且标量必须初始化；新 `If` 自带两个分支，不再搭配独立 Else。前缀模式的控制结构使用新语义，旧脚本的按行 For/Else、块括号及 Exit 行为保持兼容。

## 函数

```text
Def 返回类型 函数名 类型 参数名 类型 参数名 EndDef 一条函数体语句
```

`EndDef` 结束参数列表，之后立刻读取函数体。函数名是紧接可选返回类型的名字；列表中的类型可以省略，省略的参数和返回类型均为 Double：

```text
Def Add A B EndDef Return + A B
Def String Greeting String Name EndDef Return + & "Hello, " @ Name
```

调用仍采用熟悉的 `Add ( 2 , 3 )`，函数名位于参数前，括号和逗号明确参数边界。零参数写 `Name ()` 或 `Name ( )`。可以递归、向前调用及互相调用；同名重复定义会报错。Def 是文件级声明并在运行前收集，不允许嵌套定义。

参数按声明类型转换；基础值和结构体按值传递，类参数复制引用并共享实例。函数读取自己的参数、局部变量和主线程的文件级全局变量，不会读取调用者的局部变量。函数的局部变量在调用结束时释放；未执行 Return 时返回对应类型的零值或空字符串。递归最多 128 层，语法嵌套最多 256 层。插件原有的大写类型引用参数继续可用，脚本函数本轮提供值参数。

String 仍用 `& "文本"` 表示字面量、`@ Name` 读取字符串变量、`$ 数值表达式` 转成文字、`+ 字符串甲 字符串乙` 连接。保留 `$n`、`$t`、`$$`、`$"` 转义；字符串不能跨行。数值运算与旧模式相同，包括 `&&`/`||` 都会计算左右两边。

## 多文件与帮助

Import 相对**包含它的文件**解析，不依赖启动目录。路径按 Windows 大小写规则、绝对路径去重；同一文件只展开一次，文件级初始化语句在第一次 Import 处执行。所有文件共享函数及全局名字空间，循环引用和重复 Def 会报告错误；最多 256 个文件、64 层引用。被引用的文件也必须以 Prefix 开头。编译时会合并源文件及函数，独立 EXE 不需要这些脚本文件。

```text
# main.verysh
Prefix
Do Load ( & "console" )
Import & "utils/numbers.verysh"
Do EchoLine ( $ Square ( 9 ) )
Do Help ( & "Square" )
```

```text
# utils/numbers.verysh
Prefix
Def Int Square Int N EndDef Return * N N
```

Def 自动注册参数和返回类型说明。用 `Do RegisterDoc ( & "Square" , & "计算 N 的平方。示例：Square ( 9 )。" )` 可补充说明；`Help` 显示，`Doc` 返回字符串。导入文件发生运行错误时报告对应文件路径和行号。

## 命令行和常用工具

`vwtcc.exe script.verysh 参数...` 与 `script.exe 参数...` 都支持 `ArgCount ()`、零起始的 `Arg ( 索引 )`。编译后立即运行时也会转发参数，保留空格、引号和反斜杠。

内置 `Field ( 文本 , 索引 )` 按 `|` 拆分文本；`IntField` 严格读取整数字段，`TryIntField ( 文本 , 索引 , Int变量 )` 在失败时保留目标值。另有 TextEqual、TextLength、TickMs、SleepMs、Require。可通过 `Help` 查询各函数。

前缀模式和生成的 EXE 使用同一套 x86 代码生成与运行时；函数调用、顺序执行、分支、循环均生成本机调用和跳转。源文件只在加载/编译阶段解析，不在每一帧重新解析。


## 自定义类型、库和文档

新增 Struct、Class、Field、Init、Extends、Override、Member、Call、Self/Base、Null/IsNull/IsA。详见 [结构体与面向对象](OBJECTS.md)。

库级文档和函数文档写在库自己的文件中，使用 `Document Library & "说明"`、`Document 函数名 & "说明"` 声明；`Library & "名称"`、`Export 函数名` 配合 `vwtcc --dll` 编译为原生插件 DLL。详见 [库开发](LIBRARIES.md)。主程序基础语法可直接用 `vwtcc --help syntax` 查询。
