# 静态泛型：第一阶段（0.8.0）

泛型将类型作为编译期参数。原始语法始终使用前缀表达式和括号列表，不引入尖括号或点号访问。

## 当前语法

    Generic ( T U ... ) (
        一个 Struct、Class 或显式返回类型的 Def 定义
    )

    Type 构造器 ( 类型实参 ... )
    Call Type 函数名 ( 类型实参 ... ) ( 值实参 ... )
    Function Type 函数名 ( 类型实参 ... )

Generic 的类型形参和定义正文分别是两个独立子树；Type 的名称与类型实参列表也是独立子树。所有类型参数必须显式给出；括号仍只表示列表。

| 参数 | 含义/类型 | 必填 | 默认值 |
| --- | --- | --- | --- |
| Generic 的形参列表 | 1–16 个不重复的类型参数名称 | 是 | 无 |
| Generic 的正文列表 | 一条 Struct、Class 或带显式类型的 Def 声明 | 是 | 无 |
| Type 的构造器 | 本文件泛型名称，或 List / Map | 是 | 无 |
| Type 的类型实参列表 | 类型名称、嵌套 Type、或明确的 From 类型选择 | 是 | 无 |
| 泛型函数的值实参列表 | 和专门化后的签名对应 | 是 | 无；零参数仍写 () |

Type 是类型/函数选择表达式，不是运行时数据；Generic 声明本身不执行正文。尚未实例化的定义不产生具体函数或对象类型。

## 可直接运行的完整程序

```verysh
Prefix
Do Call Load ( & "io" )

Generic ( T ) (
    Struct Box (
        Field T Value
    )
)
Generic ( T ) (
    Def T Identity ( T X ) (
        Return X
    )
)

Var Type Box ( Int ) NumberBox New Type Box ( Int ) ( 42 )
Var Type Box ( String ) TextBox New Type Box ( String ) ( & "hello" )
Var Type List ( Int ) Numbers List ( 1 2 3 )
Var Type Map ( String Int ) Scores Map ( Pair & "Ada" 10 )

Do ListPush Numbers 4
Do MapSet Scores & "Lin" 20
Do Call EchoLine ( $ Member Value NumberBox )
Do Call EchoLine ( Member Value TextBox )
Do Call EchoLine ( $ Call Type Identity ( Int ) ( 7 ) )
Do Call EchoLine ( Call Type Identity ( String ) ( & "same" ) )
Do Call EchoLine ( $ ListGet Numbers 3 )
Do Call EchoLine ( $ MapGet Scores & "Lin" )
```

输出：

```text
42
hello
7
same
4
20
```

## 带类型的 List 和 Map

    Var Type List ( Int ) A List ( 1 2 )
    Var Type List ( Type List ( Int ) ) Grid List ( List ( 1 2 ) )
    Var Type Map ( String Int ) M Map ( Pair & "x" 1 )
    Var Type List ( Int ) Empty New Type List ( Int ) ()

ListGet / ListPop / MapGet 的静态结果类型来自容器类型参数。ListPush、ListSet 和 MapSet 会检查元素类型。容器元素不做隐式数值转换：Type List ( Long ) 中写入整数文字时，使用 Long 1 明确构造 Long。

第一阶段 Map 的键仍固定为 String，写法为 Type Map ( String V )。Type Map ( Int V ) 会给出明确错误，不假装支持尚未实现的非字符串键。非空 Map 初始化继续使用 Map ( Pair ... )，New Type Map ( String Int ) () 只创建空映射。

已有 List / Map 仍可异构存值。把普通容器赋给带类型的变量，会先检查现有内容，再对同一共享对象绑定类型约束；失败时不部分修改约束。已经有不同类型参数的容器不能互相转换，包含 Any 的参数也不例外。

    Var List Raw List ( 1 )
    Var Type List ( Int ) Typed Raw
    Var Any Alias Raw
    Try (
        Do ListPush Alias & "wrong"
    ) Catch Error E (
        Do Call EchoLine ( Member Message E )
    )

补上文件头与 io 加载即可运行上面的片段。Alias 与 Typed 仍指向同一个对象，但 Alias 不能绕过 Int 约束。

## 复制、引用和函数值

泛型 Struct 仍按值复制，其内部 List、Map、Class 字段仍共享引用。泛型 Class 与普通 Class 一样保留对象身份。捕获、传参和返回复用现有语义。

    Var Func F Function Type Identity ( Int )
    Do Call Value F ( 3 )

需要 String 的泛型函数实例会将其已知 String 局部变量引用降低为现有字符串引用节点，使同一份 Return X 可以用于 Int 与 String。普通字符串表达式的前缀规则不变；值相等比较 == / != 现在统一支持两个 String，按字符串内容比较，IR、机器码与调试路径一致。标量参数和返回仍沿用既有数值转换；容器元素采用严格检查。

## 分析、错误与限制

静态可知的类型错误在执行前报告来源位置；Any、普通容器别名、外部返回值等无法证明的边界在运行时检查。带类型容器的内部描述字段不能通过 Member 访问或修改。

本阶段不做类型实参推导、默认类型实参、重载选择、trait/接口约束或用户特化。类型参数只在所属声明内可见，值形参不能与类型形参同名；参数位置要求显式类型和名称成对。

泛型模板本轮限定在所属文件；需要跨文件复用时，在定义文件提供普通的具体类型包装函数并 Export，其他文件照常使用 Call From。From M ConcreteType 可以作为类型实参，但不支持 Type From M GenericTemplate 的跨模块模板选择。实例按当前文件中的显式类型选择写法区分，同一导入类型应使用一致的模块别名；本轮不提供跨别名的实例归一。

REPL 支持定义泛型并逐次调用不同实例；普通 Def 的重定义仍可用。本轮重复声明同名 Generic 会明确拒绝，不伪造模板热重定义支持。

每文件最多 96 个实例、32 层实例化深度，以及 100000 个生成 token。超过限制会诊断，避免类型不断扩大的递归实例化使编辑器或编译器失控。底层类型 ID 的 Any 保留槽也受保护。

编译器先将实例化定义降低为具体类型，再复用现有 IR / 机器码后端；动态 EXE/DLL 依赖会保留所需声明。原生载荷升级为 9，C ABI 保持 2；旧载荷需要重新编译。

## 积木与帮助

“函数 / 对象 / 泛型”和“数据 / 泛型容器”提供 Generic、Type、带类型 List/Map 模板。类型实参列表中的每个类型都可独立编辑、拖动、嵌套与增删；类型槽接受 Type 子树，文本与积木仍使用同一份 Rust AST。

CLI/REPL 的 Help / --help Generic 和 --help Type、IDE 悬停/右键帮助来自 syntax/documentation.verysh；不是仅在外部手册里写说明。
