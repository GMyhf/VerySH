# 前缀表达式与列表

文件以 `Prefix` 开头。项目只支持这一套语法，没有版本切换或旧语法兼容模式。操作位于参数之前；固定参数直接读取，不定长度的列表使用圆括号。换行和缩进只负责排版，文件头各占一行。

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

## 括号只有一种职责

`( … )` 是零项或多项组成的列表，具体项目由前面的结构规定。参数列表中的项目是表达式，函数体中的项目是语句，类中的项目是成员声明。`()` 是空列表。列表以空白分隔，不用逗号。

括号不表示算术优先级，也不自动建立作用域。`* + A B - C D` 已经明确表示先计算 A+B 和 C-D，再相乘。括号列表不是可以任意存入变量的运行时容器。

```text
Call Add ( 1 2 )
Def Int Add ( Int A Int B ) ( Return + A B )
If > X 0 ( Assign X - X 1 ) ()
While < X 10 ( Assign X + X 1 )
Scope ( Var Int Temp 3 Do Call EchoLine ( $ Temp ) )
```

函数定义中的参数声明列表与函数体分别占一个列表。列表长度不固定不意味着函数接受任意数量的实参：上面的 Add 仍严格要求两个参数。数组保留独立的方括号索引形式，例如 `Grid [ 1 , 2 ]`；其中的逗号仅用于维度分隔。

## 语句与顺序执行

| 写法 | 含义 |
|---|---|
| `Var Int X 表达式` | 声明一个变量并初始化 |
| `Var Int @ Grid [ 8 , 6 ]` | 创建零值数组 |
| `Assign X 表达式` | 赋值；支持数组和 Member 目标 |
| `Do 表达式` | 求值并丢弃结果，例如 `Do Call EchoLine ( & "hello" )` |
| `( 语句 … )` | 顺序执行零条或多条语句，不额外创建作用域 |
| `If 条件 ( 语句 … ) ( 语句 … )` | 真分支、假分支；没有动作时写 `()` |
| `While 条件 ( 语句 … )` | 重复执行循环体 |
| `For Int I From 起点 To 终点 Step 步长 ( 语句 … )` | 整数范围循环；Step 可省略，默认 1 |
| `Scope ( 语句 … )` | 建立明确的局部作用域 |
| `Break` / `Gap` | 退出最近循环 / 继续下一轮 |
| `Return 表达式` | 返回当前函数，可穿过循环与 Scope |
| `Nop` / `Exit` | 空语句 / 结束顶层程序；函数退出使用 Return |

顶层、函数体和循环体直接顺序排列多条语句，无需顺序连接符。原来的 `=-=`、`EndDef`、`EndClass`、`EndStruct`、独立 Else、`Sf/Ef/Vf` 和 `- 函数…` 均已移除。

For 的起点、终点和步长在进入循环时各求值一次，终点不包含在范围内。步长不可为零；负步长向下计数。循环变量由 For 创建，在循环内有效，遮蔽同名外层变量，结束后恢复外层变量。Gap 同样会推进计数器。函数和循环拥有自身的局部状态；额外的括号不增加一层作用域。

```text
For Int I From 3 To 0 Step -1 (
    If == I 2 ( Gap ) ()
    Do Call EchoLine ( $ I )
)
# 输出 3、1。
```

## 函数、调用与对象

```text
Def 返回类型 函数名 ( 类型 参数名 … ) ( 语句 … )
Call 函数名 ( 表达式 … )
Call Member 方法名 对象表达式 ( 表达式 … )
New 类型 ( 构造实参 … )
```

省略的参数类型和返回类型为 Double。普通文件中同名重复 Def 报错；REPL 可以重新定义全局函数，已有调用使用最新定义，参数数量在调用时检查。参数数量不会影响源文件的语法边界。

调用必须显式写 Call；不支持 `Name ( … )` 隐式调用。Member 字段读取保持 `Member 字段名 对象表达式`，也可用于 Assign 的目标。结构体按值复制，类按引用共享；构造器、方法、继承和访问控制详见 [结构体与类](OBJECTS.md)。

函数支持递归、向前引用和互相调用，不允许嵌套定义。函数可以读取自身参数、局部变量及全局变量，不读取调用者的局部变量。递归最多 128 层，解析嵌套最多 256 层。

String 使用 `& "文本"` 字面量、`@ Name` 读取变量、`$ 表达式` 转为文字、`+ 字符串甲 字符串乙` 连接。转义为 `$n`、`$t`、`$$`、`$"`。字符串不跨行。逻辑运算 &&/|| 都会计算两边。`#` 是行注释，`##` 成对包裹注释。

## 多文件、文档与编译

```text
Prefix
Do Call Load ( & "io" )
Import Numbers & "modules/numbers.verysh"
Document Main & "本文件展示 Import 和函数帮助。"
Do Call EchoLine ( $ Call From Numbers Factorial ( 6 ) )
Do Call Help ( & "From Numbers Factorial" )
```

Import 相对包含它的文件解析；同一文件展开一次，初始化语句在首次 Import 处执行。每个文件有独立的类型、函数和全局变量名字空间，只有 Export 列表中的成员能通过 From 显式访问；循环引用和重复定义报错。所有源文件使用相同列表语法。

模块与容器的完整规则见 [模块、错误与容器](EXTENSIONS.md)。

库内使用 `Document 名称 & "说明、参数和示例"`、`Document Library & "库说明"` 注册文档。`Call Help ( & "名称" )` 显示，`Call Doc ( & "名称" )` 返回文档。主程序基础文档使用 `vwtcc --help syntax` 查看。

在 Prefix 后添加独占一行的 `Compile True` 生成并运行独立 EXE；`--compile-only` 只生成。`Library & "名称"` 和 `Export ( 函数名 )` 配合 `--dll` 生成原生插件 DLL。源文件只在加载或编译阶段解析，语句列表、函数和控制流统一生成所选 x86/x64 目标的机器码。详见 [库开发](LIBRARIES.md)。

REPL 自动补充 Prefix 和 io，无需手动加载。未闭合的列表继续读取下一行，`:abort` 放弃当前输入；历史、上下键、Tab 补全和函数重定义继续可用。裸表达式自动显示值，语句列表只执行一次；已有变量和对象状态保留。完整示例见 `samples/lists.verysh`、`samples/objects.verysh` 和 `samples/tanks/`。

## 函数值与动态代码

本轮新增 Func/Lambda、Code/ParseCode、Compile、Artifact、LoadArtifact 和动态 Module。它们全部保留前缀及括号列表规则，可直接用于 REPL；详细语法、显式快照与示例见 [NEXT_STAGE.md](NEXT_STAGE.md)。源码和 String 统一使用 UTF-8，Long 支持 64 位整数。

## 静态泛型（0.8.0）

Generic ( T ) ( Struct Box ( Field T Value ) ) 声明泛型；Type Box ( Int ) 实例化。带类型容器写 Type List ( Int )、Type Map ( String Int )；函数调用写 Call Type Identity ( Int ) ( 3 )。类型表达式也是独立子树，括号继续表示列表。完整示例、约束和首版限制见 [GENERICS.md](GENERICS.md)。
