#ifndef VERYSH_LANGUAGE_DOCS_H
#define VERYSH_LANGUAGE_DOCS_H
#include <string>
// Generated from syntax/documentation.verysh by tools/library_docs.py.
static const std::string LanguageSyntaxDocumentation=std::string("VerySh 基础语法：前缀表达式与括号列表\n\n")
+ R"VERYSH(Prefix
用途：标记当前文件使用 VerySh 前缀语法。

参数：
没有操作数。

返回值/执行效果：文件头，不产生值；正文语句按源码顺序执行。

每个文件只有一个 Prefix，独占一行。积木根位置不决定顺序，其内部排列才决定顺序。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( & "第一条" )
Do Call EchoLine ( & "第二条" )
```

)VERYSH"
+ R"VERYSH(list
用途：圆括号只表示不定长度列表，不做算术分组。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| 列表项 | 由父节点决定 | 否 | 允许空列表 () | Call 中是实参，Def 的参数列表是类型和名称对，正文列表是语句。 |


返回值/执行效果：列表自身不是独立的通用值；需要容器值时写 List ( ... )。

调用的实参数量仍受函数签名约束；可变的是列表长度，不代表任意函数都接受任意参数。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Def Int Add ( Int A Int B ) ( Return + A B )
Var Int Total Call Add ( 2 3 )
Do Call EchoLine ( $ Total )
```

)VERYSH"
+ R"VERYSH(Var
用途：声明一个有类型的局部或模块变量。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Type | 类型名称 | 是 | 无，必须显式提供 | 如 Int、Long、String、Map 或自定义类。 |
| Name | 标识符 | 是 | 无，必须显式提供 | 新变量名，在当前作用域可见。 |
| Initial | 表达式 | 是 | 无，必须显式提供 | 初值；普通 Var 声明不可省略。 |


返回值/执行效果：声明语句，不产生可用返回值。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Count 2
Var String Name & "VerySh"
Do Call EchoLine ( + @ Name $ Count )
```

)VERYSH"
+ R"VERYSH(Assign
用途：为已有变量、数组元素或可写字段赋值。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Target | 可赋值表达式 | 是 | 无，必须显式提供 | 已有变量名、Index 或 Member 字段。 |
| Value | 表达式 | 是 | 无，必须显式提供 | 要写入的新值，类型须与目标兼容。 |


返回值/执行效果：赋值语句，修改目标。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Count 1
Assign Count + Count 2
Do Call EchoLine ( $ Count )
```

)VERYSH"
+ R"VERYSH(Def
用途：定义可递归调用的具名函数。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Result | 类型 | 是 | 无，必须显式提供 | 返回类型；需要返回相应类型的值。 |
| Name | 标识符 | 是 | 无，必须显式提供 | 函数名称；REPL 中重定义会更新稳定符号槽。 |
| Parameters | ( 类型 名称 ... ) | 是 | 无，必须显式提供 | 每个参数类型和名称成对，零参数也写 ()。 |
| Body | ( 语句 ... ) | 是 | 无，必须显式提供 | 函数正文，Return 指定结果。 |


返回值/执行效果：定义语句；Function Name 得到 Func。

没有默认形参；所有已声明形参在调用时都必须传入。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Def Int Add ( Int Left Int Right ) ( Return + Left Right )
Do Call EchoLine ( $ Call Add ( 2 3 ) )
```

)VERYSH"
+ R"VERYSH(Call
用途：调用具名函数、模块函数、方法或函数值。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Selector | 函数选择器 | 是 | 无，必须显式提供 | 函数名、From 模块 函数、Member 方法 对象，或 Value 函数值。 |
| Arguments | ( 表达式 ... ) | 是 | 无，必须显式提供 | 按形参顺序传实参，零参数也写 ()。 |


返回值/执行效果：返回被调用函数声明的类型；错误沿调用栈传播。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Def Int Add ( Int A Int B ) ( Return + A B )
Var Int Sum Call Add ( 2 3 )
Do Call EchoLine ( $ Sum )
```

)VERYSH"
+ R"VERYSH(Do
用途：执行一个表达式并丢弃其返回值。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Expression | 表达式 | 是 | 无，必须显式提供 | 常见为 Call、ListPush、MapSet 等有副作用的表达式。 |


返回值/执行效果：语句，不保留值；不替代 Call 关键词。

表达式积木接入 Prefix/正文时自动添加真实 Do 节点，原表达式仍能单独拖走。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( & "你好" )
```

)VERYSH"
+ R"VERYSH(Return
用途：结束当前函数或闭包并返回结果。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | 表达式 | 是 | 无，必须显式提供 | 类型应符合函数返回类型，不能省略。 |


返回值/执行效果：跳出当前函数；不能在顶层独立使用。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Def Int Twice ( Int X ) ( Return * X 2 )
Do Call EchoLine ( $ Call Twice ( 6 ) )
```

)VERYSH"
+ R"VERYSH(If
用途：按条件选择一组语句执行。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Condition | Bool 表达式 | 是 | 无，必须显式提供 | True 执行第一分支，False 执行第二分支。 |
| Then | 语句列表 | 是 | 无，必须显式提供 | 条件成立时执行。 |
| Else | 语句列表 | 是 | 无，必须显式提供 | 条件不成立时执行；无操作请写 ()。 |


返回值/执行效果：控制流语句，不产生值。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int N 5
If > N 3 ( Do Call EchoLine ( & "大于 3" ) ) ( Do Call EchoLine ( & "不大于 3" ) )
```

)VERYSH"
+ R"VERYSH(While
用途：条件为 True 时重复执行正文。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Condition | Bool 表达式 | 是 | 无，必须显式提供 | 每轮开始前重新求值。 |
| Body | 语句列表 | 是 | 无，必须显式提供 | 每轮执行，可用 Break、Gap、Return。 |


返回值/执行效果：循环语句；应确保条件会变化或能退出。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int N 0
While < N 3 ( Do Call EchoLine ( $ N ) Assign N + N 1 )
```

)VERYSH"
+ R"VERYSH(For
用途：按数值区间重复执行。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Type | 整数/数值类型 | 是 | 无，必须显式提供 | 本例 Int。 |
| Name | 标识符 | 是 | 无，必须显式提供 | 循环变量名，只在循环内可见。 |
| From Start | 表达式 | 是 | 无，必须显式提供 | 起点，包含此值。 |
| To Stop | 表达式 | 是 | 无，必须显式提供 | 终点，不包含此值。 |
| Step Increment | 表达式 | 否 | 1 | 步长，不可为 0；负数递减。 |
| Body | 语句列表 | 是 | 无，必须显式提供 | 每轮执行的操作。 |


返回值/执行效果：循环语句；边界和步长进入时各求值一次。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
For Int I From 0 To 3 ( Do Call EchoLine ( $ I ) )
For Int J From 3 To 0 Step -1 ( Do Call EchoLine ( $ J ) )
```

)VERYSH"
+ R"VERYSH(ForEach
用途：按快照顺序遍历 List 或 Map。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Bindings | ( 标识符 ... ) | 是 | 无，必须显式提供 | List 单名绑定值，双名绑定索引和值；Map 单名绑定键，双名绑定键和值。 |
| Container | List 或 Map 表达式 | 是 | 无，必须显式提供 | 开始遍历时取得快照，不随正文增删改变当前轮次。 |
| Body | 语句列表 | 是 | 无，必须显式提供 | 绑定只在循环内可见，支持 Break/Gap/Return。 |


返回值/执行效果：循环语句，不产生值。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Map Data Map ( Pair & "a" 1 Pair & "b" 2 )
ForEach ( Key Value ) Data ( Do Call EchoLine ( + @ Key $ Value ) )
```

)VERYSH"
+ R"VERYSH(Break
用途：退出最近一层循环。

参数：
没有操作数。

返回值/执行效果：控制流语句，没有返回值。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
For Int I From 0 To 10 ( If == I 3 ( Break ) () Do Call EchoLine ( $ I ) )
```

)VERYSH"
+ R"VERYSH(Gap
用途：结束当前轮，继续最近一层循环的下一轮；For 会先推进计数器。

参数：
没有操作数。

返回值/执行效果：控制流语句，没有返回值。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
For Int I From 0 To 4 ( If == I 1 ( Gap ) () Do Call EchoLine ( $ I ) )
```

)VERYSH"
+ R"VERYSH(Nop
用途：不做任何操作的语句。

参数：
没有操作数。

返回值/执行效果：控制流语句，没有返回值。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Nop
Do Call EchoLine ( & "继续" )
```

)VERYSH"
+ R"VERYSH(Exit
用途：结束当前顶层程序。

参数：
没有操作数。

返回值/执行效果：控制流语句，没有返回值。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( & "结束前" )
Exit
```

)VERYSH"
+ R"VERYSH(Scope
用途：执行局部作用域正文。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Body | 语句列表 | 是 | 无，必须显式提供 | 在内声明的变量离开 Scope 后不可直接访问。 |


返回值/执行效果：语句。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int X 1
Scope ( Var Int X 2 Do Call EchoLine ( $ X ) )
Do Call EchoLine ( $ X )
```

)VERYSH"
+ R"VERYSH(Import
用途：以显式模块名导入一个源码文件或目录包。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Alias | 标识符 | 是 | 无，必须显式提供 | 本文件选择该模块时使用的名称，可自行命名。 |
| Path | String 字面量 | 是 | 无，必须显式提供 | 相对当前源码文件查找，随后查运行时模块目录；包入口为 module.verysh/index.verysh。 |


返回值/执行效果：导入语句，模块全局只初始化一次，名称隔离。

不用点号访问，也不支持 Import As；循环导入会报错。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import Sys & "system"
Do Call EchoLine ( Call From Sys Platform () )
```

)VERYSH"
+ R"VERYSH(From
用途：选择模块导出的函数、变量、类型或子模块。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Module | 模块选择器 | 是 | 无，必须显式提供 | 模块别名或嵌套 From 选择。 |
| Name | 导出的标识符 | 是 | 无，必须显式提供 | 未 Export 的名称不能从模块外访问。 |


返回值/执行效果：值、函数选择器、类型或模块，取决于被选择成员。

本例需要 Python 工作进程；外层 Call From 和内层 From 分别选函数与子库。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import Py & "python"
Do Call EchoLine ( $ Call From From Py Math Sqrt ( 9.0 ) )
```

)VERYSH"
+ R"VERYSH(Export
用途：声明当前模块对外可见的名称。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Names | 名称列表 | 是 | 无，必须显式提供 | 函数、全局、类型和导入子库名称；空列表表示不公开名称。 |


返回值/执行效果：声明，不产生返回值。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Def Int Add ( Int A Int B ) ( Return + A B )
Export ( Add )
Do Call EchoLine ( $ Call Add ( 2 3 ) )
```

)VERYSH"
+ R"VERYSH(Function
用途：取得稳定的具名函数值。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Selector | 函数选择器 | 是 | 无，必须显式提供 | 函数名或 From 模块 函数；不是调用，不写实参列表。 |


返回值/执行效果：Func；REPL 重定义该函数后使用最新定义，签名不匹配会报错。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Def Int Twice ( Int X ) ( Return * X 2 )
Var Func F Function Twice
Do Call EchoLine ( $ Call Value F ( 4 ) )
```

)VERYSH"
+ R"VERYSH(Lambda
用途：创建匿名函数及显式捕获环境。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Result | 类型 | 是 | 无，必须显式提供 | 返回值类型。 |
| Parameters | 参数列表 | 是 | 无，必须显式提供 | 类型和名称成对，无参数写 ()。 |
| Captures | 名称列表 | 是 | 无，必须显式提供 | 要保存的外层变量名，无捕获写 ()。 |
| Body | 语句列表 | 是 | 无，必须显式提供 | 正文，用 Return 返回结果。 |


返回值/执行效果：Func；基础值和结构体复制，类/容器保留引用，环境离开原作用域后仍有效。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Offset 10
Var Func F Lambda Int ( Int X ) ( Offset ) ( Return + X Offset )
Do Call EchoLine ( $ Call Value F ( 5 ) )
```

)VERYSH"
+ R"VERYSH(Value
用途：Call Value 用于调用一个 Func。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| FunctionValue | Func 表达式 | 是 | 无，必须显式提供 | 变量、容器中取出的函数或 Lambda。 |
| Arguments | 实参列表 | 是 | 无，必须显式提供 | 按被调用函数签名提供。 |


返回值/执行效果：被调用函数的结果。

Value 在此处是 Call 的选择形式，不是一个能单独求值的普通关键词。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Func F Lambda Int ( Int X ) () ( Return + X 1 )
Do Call EchoLine ( $ Call Value F ( 4 ) )
```

)VERYSH"
+ R"VERYSH(Struct
用途：定义按值复制的结构体。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Name | 标识符 | 是 | 无，必须显式提供 | 自定义类型名。 |
| Members | 成员语句列表 | 是 | 无，必须显式提供 | Field 字段定义。 |


返回值/执行效果：定义语句；New 创建值对象。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Struct Point ( Field Int X Field Int Y )
Class Counter (
    Private Field Int Number
    Public Init ( Int Start ) ( Assign Member Number Self Start )
    Public Def Int Next () ( Assign Member Number Self + Member Number Self 1 Return Member Number Self )
)
Var Point P New Point ( 2 3 )
Var Counter C New Counter ( 10 )
Do Call EchoLine ( $ Member X P )
Do Call EchoLine ( $ Call Member Next C () )
```

)VERYSH"
+ R"VERYSH(Class
用途：定义引用语义的类。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Name | 标识符 | 是 | 无，必须显式提供 | 自定义类名。 |
| Extends BaseType | 类型选择 | 否 | 无基类 | 可选单继承。 |
| Members | 成员列表 | 是 | 无，必须显式提供 | 字段、构造器、方法以及访问修饰。 |


返回值/执行效果：定义语句；赋值/传参共享实例。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Struct Point ( Field Int X Field Int Y )
Class Counter (
    Private Field Int Number
    Public Init ( Int Start ) ( Assign Member Number Self Start )
    Public Def Int Next () ( Assign Member Number Self + Member Number Self 1 Return Member Number Self )
)
Var Point P New Point ( 2 3 )
Var Counter C New Counter ( 10 )
Do Call EchoLine ( $ Member X P )
Do Call EchoLine ( $ Call Member Next C () )
```

)VERYSH"
+ R"VERYSH(Field
用途：定义一个字段。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Type | 类型 | 是 | 无，必须显式提供 | 字段值的类型。 |
| Name | 标识符 | 是 | 无，必须显式提供 | 字段名称。 |


返回值/执行效果：成员声明；未显式构造的基础字段使用类型零值。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Struct Point ( Field Int X Field Int Y )
Class Counter (
    Private Field Int Number
    Public Init ( Int Start ) ( Assign Member Number Self Start )
    Public Def Int Next () ( Assign Member Number Self + Member Number Self 1 Return Member Number Self )
)
Var Point P New Point ( 2 3 )
Var Counter C New Counter ( 10 )
Do Call EchoLine ( $ Member X P )
Do Call EchoLine ( $ Call Member Next C () )
```

)VERYSH"
+ R"VERYSH(Init
用途：定义类的构造器。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Parameters | 参数列表 | 是 | 无，必须显式提供 | 与 Def 一样的类型/名称对。 |
| Body | 语句列表 | 是 | 无，必须显式提供 | 初始化字段，Self 为新对象。 |


返回值/执行效果：构造声明，不声明返回类型；由 New 调用。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Struct Point ( Field Int X Field Int Y )
Class Counter (
    Private Field Int Number
    Public Init ( Int Start ) ( Assign Member Number Self Start )
    Public Def Int Next () ( Assign Member Number Self + Member Number Self 1 Return Member Number Self )
)
Var Point P New Point ( 2 3 )
Var Counter C New Counter ( 10 )
Do Call EchoLine ( $ Member X P )
Do Call EchoLine ( $ Call Member Next C () )
```

)VERYSH"
+ R"VERYSH(New
用途：创建结构体或类实例。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Type | 类型选择 | 是 | 无，必须显式提供 | 当前或模块导出的自定义类型。 |
| Arguments | 实参列表 | 是 | 无，必须显式提供 | 类按 Init 签名；无构造器结构体可按字段顺序或空列表默认初始化。 |


返回值/执行效果：目标类型的值/对象。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Struct Point ( Field Int X Field Int Y )
Class Counter (
    Private Field Int Number
    Public Init ( Int Start ) ( Assign Member Number Self Start )
    Public Def Int Next () ( Assign Member Number Self + Member Number Self 1 Return Member Number Self )
)
Var Point P New Point ( 2 3 )
Var Counter C New Counter ( 10 )
Do Call EchoLine ( $ Member X P )
Do Call EchoLine ( $ Call Member Next C () )
```

)VERYSH"
+ R"VERYSH(Member
用途：访问对象字段或选择方法。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Name | 标识符 | 是 | 无，必须显式提供 | 字段或方法名。 |
| Object | 对象表达式 | 是 | 无，必须显式提供 | 对应类型的已有实例；受访问权限约束。 |


返回值/执行效果：字段值或方法选择器；可写字段可作为 Assign 目标。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Struct Point ( Field Int X Field Int Y )
Class Counter (
    Private Field Int Number
    Public Init ( Int Start ) ( Assign Member Number Self Start )
    Public Def Int Next () ( Assign Member Number Self + Member Number Self 1 Return Member Number Self )
)
Var Point P New Point ( 2 3 )
Var Counter C New Counter ( 10 )
Do Call EchoLine ( $ Member X P )
Do Call EchoLine ( $ Call Member Next C () )
```

)VERYSH"
+ R"VERYSH(Self
用途：在类构造器、方法或显式捕获的闭包中表示当前对象。

参数：
没有操作数。

返回值/执行效果：当前对象引用，不能在无对象上下文中使用。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Struct Point ( Field Int X Field Int Y )
Class Counter (
    Private Field Int Number
    Public Init ( Int Start ) ( Assign Member Number Self Start )
    Public Def Int Next () ( Assign Member Number Self + Member Number Self 1 Return Member Number Self )
)
Var Point P New Point ( 2 3 )
Var Counter C New Counter ( 10 )
Do Call EchoLine ( $ Member X P )
Do Call EchoLine ( $ Call Member Next C () )
```

)VERYSH"
+ R"VERYSH(Public
用途：允许类外访问成员。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Declaration | Field、Init 或 Def 成员声明 | 是 | 无，必须显式提供 | 修饰紧随其后的一个成员声明。 |


返回值/执行效果：访问修饰语句。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Struct Point ( Field Int X Field Int Y )
Class Counter (
    Private Field Int Number
    Public Init ( Int Start ) ( Assign Member Number Self Start )
    Public Def Int Next () ( Assign Member Number Self + Member Number Self 1 Return Member Number Self )
)
Var Point P New Point ( 2 3 )
Var Counter C New Counter ( 10 )
Do Call EchoLine ( $ Member X P )
Do Call EchoLine ( $ Call Member Next C () )
```

)VERYSH"
+ R"VERYSH(Private
用途：仅定义类的内部可访问。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Declaration | Field、Init 或 Def 成员声明 | 是 | 无，必须显式提供 | 修饰紧随其后的一个成员声明。 |


返回值/执行效果：访问修饰语句。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Struct Point ( Field Int X Field Int Y )
Class Counter (
    Private Field Int Number
    Public Init ( Int Start ) ( Assign Member Number Self Start )
    Public Def Int Next () ( Assign Member Number Self + Member Number Self 1 Return Member Number Self )
)
Var Point P New Point ( 2 3 )
Var Counter C New Counter ( 10 )
Do Call EchoLine ( $ Member X P )
Do Call EchoLine ( $ Call Member Next C () )
```

)VERYSH"
+ R"VERYSH(Protected
用途：允许定义类及派生类内部访问。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Declaration | Field、Init 或 Def 成员声明 | 是 | 无，必须显式提供 | 修饰紧随其后的一个成员声明。 |


返回值/执行效果：访问修饰语句。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Struct Point ( Field Int X Field Int Y )
Class Counter (
    Private Field Int Number
    Public Init ( Int Start ) ( Assign Member Number Self Start )
    Public Def Int Next () ( Assign Member Number Self + Member Number Self 1 Return Member Number Self )
)
Var Point P New Point ( 2 3 )
Var Counter C New Counter ( 10 )
Do Call EchoLine ( $ Member X P )
Do Call EchoLine ( $ Call Member Next C () )
```

)VERYSH"
+ R"VERYSH(Extends
用途：声明类的单一基类。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| BaseType | 类型选择 | 是 | 无，必须显式提供 | 已定义的类，支持 From 模块 类名。 |


返回值/执行效果：Class 定义的一部分；当前基类 Init 需要无参数。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Class Parent ( Public Def Int Value () ( Return 1 ) )
Class Child Extends Parent ( Public Override Def Int Value () ( Return + Call Member Value Base () 1 ) )
Var Child C New Child ()
Do Call EchoLine ( $ Call Member Value C () )
```

)VERYSH"
+ R"VERYSH(Override
用途：明确重写继承方法。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Method | Def 声明 | 是 | 无，必须显式提供 | 须匹配可重写基类方法的名称和签名。 |


返回值/执行效果：成员修饰，不产生值。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Class Parent ( Public Def Int Value () ( Return 1 ) )
Class Child Extends Parent ( Public Override Def Int Value () ( Return + Call Member Value Base () 1 ) )
Var Child C New Child ()
Do Call EchoLine ( $ Call Member Value C () )
```

)VERYSH"
+ R"VERYSH(Base
用途：从派生类方法中选择基类实现。

参数：
没有操作数。

返回值/执行效果：基类视图，用于 Call Member 方法 Base ( ... )。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Class Parent ( Public Def Int Value () ( Return 1 ) )
Class Child Extends Parent ( Public Override Def Int Value () ( Return + Call Member Value Base () 1 ) )
Var Child C New Child ()
Do Call EchoLine ( $ Call Member Value C () )
```

)VERYSH"
+ R"VERYSH(Null
用途：表示空引用。

参数：
没有操作数。

返回值/执行效果：空值；不能直接访问其字段或方法。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Any X Null
Do Call EchoLine ( $ IsNull X )
```

)VERYSH"
+ R"VERYSH(IsNull
用途：判断值是否为空。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | 任意表达式 | 是 | 无，必须显式提供 | 要判断的值。 |


返回值/执行效果：Bool。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ IsNull Null )
```

)VERYSH"
+ R"VERYSH(IsA
用途：判断对象是否属于给定类或其派生类型。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Type | 类类型 | 是 | 无，必须显式提供 | 目标类型。 |
| Object | 对象表达式 | 是 | 无，必须显式提供 | 待判断的实例。 |


返回值/执行效果：Bool；Null 不属于目标对象类型。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Class Animal ()
Class Cat Extends Animal ()
Var Cat C New Cat ()
Do Call EchoLine ( $ IsA Animal C )
```

)VERYSH"
+ R"VERYSH(Try
用途：执行正文并在错误时展开调用栈进入处理列表。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Body | 语句列表 | 是 | 无，必须显式提供 | 需要捕获异常的操作。 |
| Catch | 固定关键词 | 是 | 无，必须显式提供 | 紧随正文。 |
| Type | Error | 是 | 无，必须显式提供 | 当前异常类型。 |
| Name | 标识符 | 是 | 无，必须显式提供 | 处理列表中的异常变量名。 |
| Handler | 语句列表 | 是 | 无，必须显式提供 | 可以读取 Message/File/Line/Trace。 |


返回值/执行效果：控制流；已完成的副作用不会自动回滚。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Try ( Throw & "示例错误" ) Catch Error E ( Do Call EchoLine ( Member Message E ) )
```

)VERYSH"
+ R"VERYSH(Throw
用途：抛出消息或重新抛出 Error。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| ErrorOrMessage | String 或 Error 表达式 | 是 | 无，必须显式提供 | 消息会转换为 Error，已有 Error 保留来源调用信息。 |


返回值/执行效果：中断当前执行，寻找外层 Catch。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Try ( Throw Error & "无法继续" ) Catch Error E ( Do Call EchoLine ( Member Message E ) )
```

)VERYSH"
+ R"VERYSH(Catch
用途：Try 中声明异常处理分支。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Type | Error | 是 | 无，必须显式提供 | 异常类型。 |
| Name | 标识符 | 是 | 无，必须显式提供 | 接收 Error 值。 |
| Handler | 语句列表 | 是 | 无，必须显式提供 | 异常发生后执行的处理。 |


返回值/执行效果：仅作为 Try 的一部分。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Try ( Throw & "错误" ) Catch Error E ( Do Call EchoLine ( Member Message E ) )
```

)VERYSH"
+ R"VERYSH(Error
用途：从文本构造 Error。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Message | String 表达式 | 是 | 无，必须显式提供 | 错误说明；可用于 Throw。 |


返回值/执行效果：Error 值，字段 Message、File、Line、Trace 可读取。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Error E Error & "示例"
Do Call EchoLine ( Member Message E )
```

)VERYSH"
+ R"VERYSH(List
用途：创建异构引用列表。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Values | 表达式列表 | 否 | List () 创建空列表 | 依次存入元素，可含基础值、容器、对象、Func。 |


返回值/执行效果：List；赋值和传参保留引用。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var List Items List ( 1 & "two" )
Do ListPush Items 3
Do Call EchoLine ( $ ListSize Items )
```

)VERYSH"
+ R"VERYSH(Map
用途：创建以 String 为键的有序引用映射。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Pairs | Pair 列表 | 否 | Map () 创建空映射 | 每项为 Pair 键表达式 值表达式。 |


返回值/执行效果：Map；赋值和传参保留引用，键必须是 String。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Map Options Map ( Pair & "timeout" 60 Pair & "title" & "VerySh" )
Do Call EchoLine ( $ MapGet Options & "timeout" )
```

)VERYSH"
+ R"VERYSH(Pair
用途：在 Map/Capture 选项内声明一个键值对。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Key | String 或 Capture 符号 | 是 | 无，必须显式提供 | Map 里是 String 键，Capture 里是符号名称。 |
| Value | 表达式 | 是 | 无，必须显式提供 | 与键关联的值。 |


返回值/执行效果：父列表使用的键值项，不是独立的通用二元组。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Map Data Map ( Pair & "score" 42 )
Do Call EchoLine ( $ MapGet Data & "score" )
```

)VERYSH"
+ R"VERYSH(ListGet
用途：读取列表元素。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Items | List | 是 | 无，必须显式提供 | 待读取的列表。 |
| Index | Int | 是 | 无，必须显式提供 | 从 0 开始的索引，必须在范围内。 |


返回值/执行效果：Any，指定位置的值。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var List Items List ( 1 2 )
Do Call EchoLine ( $ ListGet Items 0 )
```

)VERYSH"
+ R"VERYSH(ListSet
用途：替换列表元素。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Items | List | 是 | 无，必须显式提供 | 要修改的列表。 |
| Index | Int | 是 | 无，必须显式提供 | 从 0 开始的有效索引。 |
| Value | Any | 是 | 无，必须显式提供 | 替换的新元素。 |


返回值/执行效果：Bool，写入成功。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var List Items List ( 1 2 )
Do Call EchoLine ( $ ListSet Items 0 9 )
```

)VERYSH"
+ R"VERYSH(ListPush
用途：向列表末尾追加元素。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Items | List | 是 | 无，必须显式提供 | 要追加的列表。 |
| Value | Any | 是 | 无，必须显式提供 | 追加到末尾的元素。 |


返回值/执行效果：Int，追加后的列表长度。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var List Items List ( 1 2 )
Do Call EchoLine ( $ ListPush Items 3 )
```

)VERYSH"
+ R"VERYSH(ListPop
用途：删除并返回末尾元素。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Items | List | 是 | 无，必须显式提供 | 非空列表，删除其末尾元素。 |


返回值/执行效果：Any，被移除的末尾元素；空列表抛出 Error。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var List Items List ( 1 2 )
Do Call EchoLine ( $ ListPop Items )
```

)VERYSH"
+ R"VERYSH(ListSize
用途：读取列表长度。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Items | List | 是 | 无，必须显式提供 | 要查询元素数的列表。 |


返回值/执行效果：Int 元素个数。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var List Items List ( 1 2 )
Do Call EchoLine ( $ ListSize Items )
```

)VERYSH"
+ R"VERYSH(MapGet
用途：读取键对应的值。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Data | Map | 是 | 无，必须显式提供 | 要操作的映射。 |
| Key | String | 是 | 无，必须显式提供 | 要查找/写入/删除的键名。 |


返回值/执行效果：Any，键对应值；缺失键抛出 Error。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Map Data Map ( Pair & "score" 42 )
Do Call EchoLine ( $ MapGet Data & "score" )
```

)VERYSH"
+ R"VERYSH(MapSet
用途：设置一个键值对。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Data | Map | 是 | 无，必须显式提供 | 要操作的映射。 |
| Key | String | 是 | 无，必须显式提供 | 要查找/写入/删除的键名。 |
| Value | Any | 是 | 无，必须显式提供 | 写入的新值。 |


返回值/执行效果：Bool，添加/更新成功。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Map Data Map ( Pair & "score" 42 )
Do Call EchoLine ( $ MapSet Data & "score" 99 )
```

)VERYSH"
+ R"VERYSH(MapHas
用途：检查键是否存在。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Data | Map | 是 | 无，必须显式提供 | 要操作的映射。 |
| Key | String | 是 | 无，必须显式提供 | 要查找/写入/删除的键名。 |


返回值/执行效果：Bool，键存在为 True。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Map Data Map ( Pair & "score" 42 )
Do Call EchoLine ( $ MapHas Data & "score" )
```

)VERYSH"
+ R"VERYSH(MapRemove
用途：删除一个键值对。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Data | Map | 是 | 无，必须显式提供 | 要操作的映射。 |
| Key | String | 是 | 无，必须显式提供 | 要查找/写入/删除的键名。 |


返回值/执行效果：Bool，是否移除了键。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Map Data Map ( Pair & "score" 42 )
Do Call EchoLine ( $ MapRemove Data & "score" )
```

)VERYSH"
+ R"VERYSH(MapSize
用途：查询键的个数。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Data | Map | 是 | 无，必须显式提供 | 要操作的映射。 |


返回值/执行效果：Int 键值对个数。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Map Data Map ( Pair & "score" 42 )
Do Call EchoLine ( $ MapSize Data )
```

)VERYSH"
+ R"VERYSH(Index
用途：读取或赋值数组元素。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Array | 数组名 | 是 | 无，必须显式提供 | 用 Var Type @ Name [维度] 声明的数组。 |
| Indices | [ 整数 , 整数 ... ] | 是 | 无，必须显式提供 | 每维从 0 开始，数量须与维数一致。 |


返回值/执行效果：声明的元素类型值，可用 Assign 写入。

方括号仅用于数组维度/索引，是列表圆括号之外明确保留的索引语法。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int @ Grid [ 2 , 3 ]
Assign Grid [ 1 , 2 ] 7
Do Call EchoLine ( $ Grid [ 1 , 2 ] )
```

)VERYSH"
+ R"VERYSH(+
用途：相加，或连接两个字符串。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 数值或两个 String | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 数值或两个 String | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ + 2 3 )
```

)VERYSH"
+ R"VERYSH(-
用途：相减。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 数值 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 数值 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ - 7 2 )
```

)VERYSH"
+ R"VERYSH(*
用途：相乘。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 数值 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 数值 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ * 3 4 )
```

)VERYSH"
+ R"VERYSH(/
用途：相除，除数不能为 0。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 数值 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 数值 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ / 8 2 )
```

)VERYSH"
+ R"VERYSH(%
用途：取余，右操作数不能为 0。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 整数 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 整数 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ % 7 3 )
```

)VERYSH"
+ R"VERYSH(&
用途：整数按位与；若后接带引号文本则是字符串前缀。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 整数 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 整数 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ & 6 3 )
```

)VERYSH"
+ R"VERYSH(|
用途：整数按位或。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 整数 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 整数 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ | 4 1 )
```

)VERYSH"
+ R"VERYSH(^
用途：整数按位异或。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 整数 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 整数 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ ^ 7 3 )
```

)VERYSH"
+ R"VERYSH(==
用途：比较是否相等。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 可比较的同类值 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 可比较的同类值 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ == 2 2 )
```

)VERYSH"
+ R"VERYSH(!=
用途：比较是否不相等。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 可比较的同类值 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 可比较的同类值 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ != 2 3 )
```

)VERYSH"
+ R"VERYSH(>
用途：比较左值是否较大。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 可比较数值 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 可比较数值 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ > 3 2 )
```

)VERYSH"
+ R"VERYSH(>=
用途：比较左值是否不小于右值。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 可比较数值 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 可比较数值 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ >= 3 3 )
```

)VERYSH"
+ R"VERYSH(<
用途：比较左值是否较小。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 可比较数值 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 可比较数值 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ < 2 3 )
```

)VERYSH"
+ R"VERYSH(<=
用途：比较左值是否不大于右值。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | 可比较数值 | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | 可比较数值 | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ <= 2 2 )
```

)VERYSH"
+ R"VERYSH(&&
用途：逻辑与；使用前缀书写。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | Bool | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | Bool | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ && True False )
```

)VERYSH"
+ R"VERYSH(||
用途：逻辑或；使用前缀书写。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | Bool | 是 | 无，必须显式提供 | 第一个操作数，仍可为嵌套前缀表达式。 |
| Right | Bool | 是 | 无，必须显式提供 | 第二个操作数，仍可为嵌套前缀表达式。 |


返回值/执行效果：比较/逻辑返回 Bool，其余返回运算结果的数值类型或 String。

例如 + + 1 2 3 的树为 +(+(1,2),3)，不要加算术分组括号。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ || True False )
```

)VERYSH"
+ R"VERYSH(!
用途：逻辑取反。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Bool | 是 | 无，必须显式提供 | True 变 False，False 变 True。 |


返回值/执行效果：Bool。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ ! False )
```

)VERYSH"
+ R"VERYSH(@
用途：显式读取字符串变量。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Name | String 变量名 | 是 | 无，必须显式提供 | 必须是已声明的 String 变量，不加引号。 |


返回值/执行效果：String 值。

在 Var Type @ Name [维度] 中，@ 是数组声明标记，不是字符串读取。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var String Text & "Hello"
Do Call EchoLine ( @ Text )
```

)VERYSH"
+ R"VERYSH($
用途：将一个值转换为可输出的文本。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | 表达式 | 是 | 无，必须显式提供 | 数值、Bool、对象或容器等。 |


返回值/执行效果：String；不会把容器深复制为 JSON，请用 JSON 库取得 JSON。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ + 2 3 )
```

)VERYSH"
+ R"VERYSH(string
用途：用 & 和带引号文字创建 UTF-8 字符串。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| QuotedText | 带引号文本 | 是 | 无，必须显式提供 | 写作 & "文本"；用 $n/$t/$$/$" 表示换行、制表、美元和引号。 |


返回值/执行效果：String。

& 的字符串子节点与整体字符串表达式独立；输出变量时应替换整个 & 子树。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var String Text & "你好$nVerySh"
Do Call EchoLine ( @ Text )
```

)VERYSH"
+ R"VERYSH(Int
用途：把值转换或装入 Int 类型。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | 表达式 | 是 | 无，必须显式提供 | 源值必须支持此类型的转换；Char 为单字节，Long 为 64 位整数。 |


返回值/执行效果：Int 值；失败抛出 Error。

Var、Def、Field 等位置中的该词是类型标识，不需要再跟一个转换值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Value Int 3.7
Do Call EchoLine ( $ Value )
```

)VERYSH"
+ R"VERYSH(Long
用途：把值转换或装入 Long 类型。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | 表达式 | 是 | 无，必须显式提供 | 源值必须支持此类型的转换；Char 为单字节，Long 为 64 位整数。 |


返回值/执行效果：Long 值；失败抛出 Error。

Var、Def、Field 等位置中的该词是类型标识，不需要再跟一个转换值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Long Value Long 42
Do Call EchoLine ( $ Value )
```

)VERYSH"
+ R"VERYSH(Double
用途：把值转换或装入 Double 类型。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | 表达式 | 是 | 无，必须显式提供 | 源值必须支持此类型的转换；Char 为单字节，Long 为 64 位整数。 |


返回值/执行效果：Double 值；失败抛出 Error。

Var、Def、Field 等位置中的该词是类型标识，不需要再跟一个转换值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Double Value Double 3
Do Call EchoLine ( $ Value )
```

)VERYSH"
+ R"VERYSH(Bool
用途：把值转换或装入 Bool 类型。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | 表达式 | 是 | 无，必须显式提供 | 源值必须支持此类型的转换；Char 为单字节，Long 为 64 位整数。 |


返回值/执行效果：Bool 值；失败抛出 Error。

Var、Def、Field 等位置中的该词是类型标识，不需要再跟一个转换值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Bool Value Bool 1
Do Call EchoLine ( $ Value )
```

)VERYSH"
+ R"VERYSH(Char
用途：把值转换或装入 Char 类型。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | 表达式 | 是 | 无，必须显式提供 | 源值必须支持此类型的转换；Char 为单字节，Long 为 64 位整数。 |


返回值/执行效果：Char 值；失败抛出 Error。

Var、Def、Field 等位置中的该词是类型标识，不需要再跟一个转换值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Char Value Char 65
Do Call EchoLine ( $ Value )
```

)VERYSH"
+ R"VERYSH(String
用途：把值转换或装入 String 类型。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | 表达式 | 是 | 无，必须显式提供 | 源值必须支持此类型的转换；Char 为单字节，Long 为 64 位整数。 |


返回值/执行效果：String 值；失败抛出 Error。

Var、Def、Field 等位置中的该词是类型标识，不需要再跟一个转换值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var String Value String 42
Do Call EchoLine ( $ Value )
```

)VERYSH"
+ R"VERYSH(Any
用途：把值转换或装入 Any 类型。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | 表达式 | 是 | 无，必须显式提供 | 源值必须支持此类型的转换；Char 为单字节，Long 为 64 位整数。 |


返回值/执行效果：Any 值；失败抛出 Error。

Var、Def、Field 等位置中的该词是类型标识，不需要再跟一个转换值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Any Value Any 42
Do Call EchoLine ( $ Value )
```

)VERYSH"
+ R"VERYSH(True
用途：布尔常量。

参数：
没有操作数。

返回值/执行效果：Bool。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ True )
```

)VERYSH"
+ R"VERYSH(False
用途：布尔常量。

参数：
没有操作数。

返回值/执行效果：Bool。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ False )
```

)VERYSH"
+ R"VERYSH(Random
用途：产生运行时随机值。

参数：
没有操作数。

返回值/执行效果：运行时数值，不能作为可复现序列的固定种子。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ Random )
```

)VERYSH"
+ R"VERYSH(Code
用途：保存一段程序而不立即执行。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Body | 语句列表 | 是 | 无，必须显式提供 | 要封装的完整语句；内部可以有定义和 Export。 |


返回值/执行效果：Code。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Code Unit Code ( Def Int Add ( Int A Int B ) ( Return + A B ) Export ( Add ) )
Do Call EchoLine ( & "代码值已保存，尚未运行" )
```

)VERYSH"
+ R"VERYSH(ParseCode
用途：在运行时解析源码文本。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Source | String | 是 | 无，必须显式提供 | 可组成完整表达式或语句列表的源码。 |
| Origin | String | 是 | 无，必须显式提供 | 诊断所用来源路径或名称，不必是现有文件。 |


返回值/执行效果：Code；语法错误抛出 Error。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Code Unit ParseCode & "Def Int Main () ( Return 3 )" & "memory.verysh"
Do Call EchoLine ( & "解析成功" )
```

)VERYSH"
+ R"VERYSH(Compile
用途：把 Code 动态导出为 DLL 或 EXE，使用与命令行相同的编译服务。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Kind | DLL 或 EXE | 是 | 无，必须显式提供 | 产物种类。 |
| Unit | Code | 是 | 无，必须显式提供 | 要编译的代码值。 |
| Options | 选项列表 | 是 | 无，必须显式提供 | Output、Target、Entry、Capture 等选项；当前 Compile 必须包含非空 Output。 |


返回值/执行效果：Artifact，包含产物及依赖信息；编译错误为 Error。

示例在当前工作目录创建 verysh-help.dll（其他平台为本机动态库格式）。Output 必须显式指定且非空，没有默认路径；Target 默认当前运行时架构，Entry 默认 Main。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Offset 10
Var Code Unit Code ( Def Int Add ( Int X ) ( Return + X Offset ) Export ( Add ) )
Var Artifact Built Compile DLL Unit ( Output & "verysh-help.dll" Capture ( Pair Offset Offset ) )
Var Module M LoadArtifact Built
Do Call EchoLine ( $ Call From M Add ( 5 ) )
```

)VERYSH"
+ R"VERYSH(Output
用途：指定 Compile 的产物路径。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式提供 | 输出文件路径，可相对当前工作目录。 |


返回值/执行效果：编译选项。

仅在 Compile 的选项列表中使用；窗口、Python 对象、文件/网络连接和原生指针不能直接捕获。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Offset 10
Var Code Unit Code ( Def Int Add ( Int X ) ( Return + X Offset ) Export ( Add ) )
Var Artifact Built Compile DLL Unit ( Output & "verysh-help.dll" Capture ( Pair Offset Offset ) )
Var Module M LoadArtifact Built
Do Call EchoLine ( $ Call From M Add ( 5 ) )
```

)VERYSH"
+ R"VERYSH(Target
用途：指定目标架构。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Architecture | X64 或 X86 | 是 | 无，必须显式提供 | Windows 目标架构；各平台只能加载匹配的本机二进制。 |


返回值/执行效果：编译选项；省略时为当前运行时架构。

仅在 Compile 的选项列表中使用；窗口、Python 对象、文件/网络连接和原生指针不能直接捕获。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Offset 10
Var Code Unit Code ( Def Int Add ( Int X ) ( Return + X Offset ) Export ( Add ) )
Var Artifact Built Compile DLL Unit ( Output & "verysh-help.dll" Capture ( Pair Offset Offset ) )
Var Module M LoadArtifact Built
Do Call EchoLine ( $ Call From M Add ( 5 ) )
```

)VERYSH"
+ R"VERYSH(Entry
用途：选择 EXE 入口。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Name | 标识符 | 是 | 无，必须显式提供 | EXE 入口函数名，默认 Main。 |


返回值/执行效果：编译选项。

仅在 Compile 的选项列表中使用；窗口、Python 对象、文件/网络连接和原生指针不能直接捕获。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Offset 10
Var Code Unit Code ( Def Int Add ( Int X ) ( Return + X Offset ) Export ( Add ) )
Var Artifact Built Compile DLL Unit ( Output & "verysh-help.dll" Capture ( Pair Offset Offset ) )
Var Module M LoadArtifact Built
Do Call EchoLine ( $ Call From M Add ( 5 ) )
```

)VERYSH"
+ R"VERYSH(Capture
用途：保存指定变量当前值作为导出快照。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Pairs | Pair 符号 值表达式 的列表 | 否 | 不捕获宿主状态 | 显式冻结指定符号的当前对象图。 |


返回值/执行效果：编译选项。

仅在 Compile 的选项列表中使用；窗口、Python 对象、文件/网络连接和原生指针不能直接捕获。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Offset 10
Var Code Unit Code ( Def Int Add ( Int X ) ( Return + X Offset ) Export ( Add ) )
Var Artifact Built Compile DLL Unit ( Output & "verysh-help.dll" Capture ( Pair Offset Offset ) )
Var Module M LoadArtifact Built
Do Call EchoLine ( $ Call From M Add ( 5 ) )
```

)VERYSH"
+ R"VERYSH(LoadArtifact
用途：加载编译产生的动态模块。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Built | Artifact | 是 | 无，必须显式提供 | Compile DLL 返回的产物值。 |


返回值/执行效果：Module，用 Call From M 函数 ( ... ) 调用导出。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Offset 10
Var Code Unit Code ( Def Int Add ( Int X ) ( Return + X Offset ) Export ( Add ) )
Var Artifact Built Compile DLL Unit ( Output & "verysh-help.dll" Capture ( Pair Offset Offset ) )
Var Module M LoadArtifact Built
Do Call EchoLine ( $ Call From M Add ( 5 ) )
```

)VERYSH"
+ R"VERYSH(Artifact
用途：动态编译结果的类型。

参数：
没有操作数。

返回值/执行效果：Compile 返回 Artifact；不是一个独立的无参构造函数。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Offset 10
Var Code Unit Code ( Def Int Add ( Int X ) ( Return + X Offset ) Export ( Add ) )
Var Artifact Built Compile DLL Unit ( Output & "verysh-help.dll" Capture ( Pair Offset Offset ) )
Var Module M LoadArtifact Built
Do Call EchoLine ( $ Call From M Add ( 5 ) )
```

)VERYSH"
+ R"VERYSH(Module
用途：动态模块值的类型。

参数：
没有操作数。

返回值/执行效果：LoadArtifact 返回 Module；静态模块由 Import 选择。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Offset 10
Var Code Unit Code ( Def Int Add ( Int X ) ( Return + X Offset ) Export ( Add ) )
Var Artifact Built Compile DLL Unit ( Output & "verysh-help.dll" Capture ( Pair Offset Offset ) )
Var Module M LoadArtifact Built
Do Call EchoLine ( $ Call From M Add ( 5 ) )
```

)VERYSH"
+ R"VERYSH(Func
用途：函数值类型，可放容器、作为形参和返回值。

参数：
没有操作数。

返回值/执行效果：Function 或 Lambda 生成 Func，Call Value 调用。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Func F Lambda Int ( Int X ) () ( Return + X 1 )
Do Call EchoLine ( $ Call Value F ( 2 ) )
```

)VERYSH"
+ R"VERYSH(Native
用途：调用已绑定的 C++、Python 或 System 后端。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Backend | Cpp / Python / System | 是 | 无，必须显式提供 | 固定后端选择。 |
| Arguments | 后端参数列表 | 是 | 无，必须显式提供 | 操作名和具体参数；每个绑定的规则见其库文档。 |


返回值/执行效果：由操作决定的值；外部错误转换为 Error。

需要可用的 Python 工作进程；普通代码优先使用带文档的前缀模块，避免手写底层协议。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ Native Python ( & "invoke_path" & "math" List ( & "sqrt" ) List ( 9.0 ) Map () ) )
```

)VERYSH"
+ R"VERYSH(PythonObject
用途：Python 外部对象的句柄类型。

参数：
没有操作数。

返回值/执行效果：由 Python 绑定创建，不能直接捕获进 DLL/EXE。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import B & "python/basic"
Var PythonObject Mod Call From B ImportModule ( & "math" )
Do Call EchoLine ( $ Call From B GetAttr ( Mod List ( & "pi" ) ) )
Do Call From B Release ( Mod )
```

)VERYSH"
+ R"VERYSH(NativeObject
用途：C++ 外部对象的句柄类型。

参数：
没有操作数。

返回值/执行效果：由绑定创建，必须通过该绑定释放，不是 Int 指针。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import C & "generated/sample_cpp/module.verysh"
Var Any Counter Call From C Counter_Create ( 1 )
Do Call EchoLine ( $ Call From C Counter_Get ( Counter ) )
Do Call From C Release ( Counter )
```

)VERYSH"
+ R"VERYSH(Document
用途：在库自己的文件中注册用途、参数和示例说明。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Topic | 标识符 | 是 | 无，必须显式提供 | 函数名、类内方法名，或 Library。 |
| Body | String 字面量 | 是 | 无，必须显式提供 | 说明文本，可用 $n 换行和 $" 引号。 |


返回值/执行效果：文档声明，不执行例子。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Def Int Add ( Int A Int B ) ( Return + A B )
Document Add & "参数 A/B 均为必填 Int，无默认值；返回两数之和。示例：Call Add ( 2 3 )。"
Do Call Help ( & "Add" )
```

)VERYSH"
+ R"VERYSH(syntax
用途：声明源码库的文档名。

参数：
| 参数/位置 | 类型或语法角色 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Name | String 字面量 | 是 | 无，必须显式提供 | 库名，用于说明和导出；动态 Compile 不要求该声明。 |


返回值/执行效果：库声明。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Library & "demo"
Document Library & "示例库"
Def Int Add ( Int A Int B ) ( Return + A B )
Export ( Add )
Do Call EchoLine ( $ Call Add ( 2 3 ) )
```

)VERYSH"
+ R"VERYSH(comments
用途：在源码中添加注释。

参数：
没有操作数。

返回值/执行效果：忽略注释内容；树和文本转换时保留。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
# 这是行注释
## 这是成对注释 ##
Do Call EchoLine ( & "注释不执行" )
```

)VERYSH"
;
#endif
