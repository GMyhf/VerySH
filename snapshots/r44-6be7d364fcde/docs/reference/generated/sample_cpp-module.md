# generated/sample_cpp/module.verysh

来源：`generated/sample_cpp/module.verysh`。

## Library

自动生成的库绑定；已公开函数的具体参数与示例见各函数帮助。
参数：模块命名空间本身没有函数参数。
默认值：导入别名由你选取，不存在隐式别名；下例使用 M。
返回值：Import 是声明，之后用 Call From M 函数 ( 实参 )。
需要匹配本机平台/架构的对应原生绑定。
完整导入示例（只导入，不触发网络或窗口操作）：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/sample_cpp/module.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## LengthSquared

用途：计算 Point 的 X²+Y²。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| p | Any | 是 | 无，必须显式传入 | 包含 X、Y 两个数值键的 Point Map，由 Point_Make 创建。 |

返回值：Any。Any 中实际为 Double，本例 25.0。

运行条件：与当前架构匹配的 sample_cpp C ABI 2 原生库。Any 为绑定声明类型，实际值种类已在返回值中注明。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/sample_cpp/module.verysh"
Var Any Point Call From M Point_Make ( 3.0 4.0 )
Var Any Counter Call From M Counter_Create ( 10 )
Def Int Twice ( Int X ) ( Return * X 2 )
Do Call EchoLine ( $ Call From M LengthSquared ( Point ) )
Do Call From M Release ( Counter )
```

## Scale

用途：将缓冲区每项乘 2，返回修改后的复制缓冲。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Data | Any | 是 | 无，必须显式传入 | 待缩放的数值 List；跨 C ABI 时复制，返回值中的 Data 是修改后的副本。 |
| Count | Any | 是 | 无，必须显式传入 | Data 的元素数，必须恰好相等。 |

返回值：Any。Any 中实际为 Map，含 result=Null 和修改后的 Data List。

运行条件：与当前架构匹配的 sample_cpp C ABI 2 原生库。Any 为绑定声明类型，实际值种类已在返回值中注明。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/sample_cpp/module.verysh"
Var Any Point Call From M Point_Make ( 3.0 4.0 )
Var Any Counter Call From M Counter_Create ( 10 )
Def Int Twice ( Int X ) ( Return * X 2 )
Do Call EchoLine ( $ Call From M Scale ( List ( 1.0 2.0 ) 2 ) )
Do Call From M Release ( Counter )
```

## Apply

用途：把 Int 数值传入 VerySh 回调，返回其结果。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Any | 是 | 无，必须显式传入 | 传给回调的 Int 数值。 |
| Callback | Any | 是 | 无，必须显式传入 | Func，签名为 Def Int 函数 ( Int X )；仅在本次调用期间使用。 |

返回值：Any。Any 中实际为 Int，回调结果，本例 10。

运行条件：与当前架构匹配的 sample_cpp C ABI 2 原生库。Any 为绑定声明类型，实际值种类已在返回值中注明。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/sample_cpp/module.verysh"
Var Any Point Call From M Point_Make ( 3.0 4.0 )
Var Any Counter Call From M Counter_Create ( 10 )
Def Int Twice ( Int X ) ( Return * X 2 )
Do Call EchoLine ( $ Call From M Apply ( 5 Function Twice ) )
Do Call From M Release ( Counter )
```

## AddLong

用途：计算两个 64 位整数的和。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| a | Any | 是 | 无，必须显式传入 | 要相加的第一个 64 位整数。 |
| b | Any | 是 | 无，必须显式传入 | 要相加的第二个 64 位整数。 |

返回值：Any。Any 中实际为 Long，本例 5。

运行条件：与当前架构匹配的 sample_cpp C ABI 2 原生库。Any 为绑定声明类型，实际值种类已在返回值中注明。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/sample_cpp/module.verysh"
Var Any Point Call From M Point_Make ( 3.0 4.0 )
Var Any Counter Call From M Counter_Create ( 10 )
Def Int Twice ( Int X ) ( Return * X 2 )
Do Call EchoLine ( $ Call From M AddLong ( 2 3 ) )
Do Call From M Release ( Counter )
```

## Counter_Create

用途：创建受管理 C++ Counter。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| initial | Any | 是 | 无，必须显式传入 | 新 Counter 的初始 Int 值。 |

返回值：Any。Any 中实际为 NativeObject；由 Release 释放。

运行条件：与当前架构匹配的 sample_cpp C ABI 2 原生库。Any 为绑定声明类型，实际值种类已在返回值中注明。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/sample_cpp/module.verysh"
Var Any Counter Call From M Counter_Create ( 10 )
Do Call EchoLine ( $ Call From M Counter_Get ( Counter ) )
Do Call From M Release ( Counter )
```

## Counter_Add

用途：向 C++ Counter 累加整数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Object | Any | 是 | 无，必须显式传入 | Counter_Create 返回的 NativeObject 句柄；释放后失效。 |
| n | Any | 是 | 无，必须显式传入 | 累加到 Counter 的 Int 增量。 |

返回值：Any。修改后的 Int 值，本例 12。

运行条件：与当前架构匹配的 sample_cpp C ABI 2 原生库。Any 为绑定声明类型，实际值种类已在返回值中注明。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/sample_cpp/module.verysh"
Var Any Point Call From M Point_Make ( 3.0 4.0 )
Var Any Counter Call From M Counter_Create ( 10 )
Def Int Twice ( Int X ) ( Return * X 2 )
Do Call EchoLine ( $ Call From M Counter_Add ( Counter 2 ) )
Do Call From M Release ( Counter )
```

## Counter_Get

用途：读取 Counter 当前值。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Object | Any | 是 | 无，必须显式传入 | Counter_Create 返回的 NativeObject 句柄；释放后失效。 |

返回值：Any。当前 Counter 的 Int 值。

运行条件：与当前架构匹配的 sample_cpp C ABI 2 原生库。Any 为绑定声明类型，实际值种类已在返回值中注明。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/sample_cpp/module.verysh"
Var Any Point Call From M Point_Make ( 3.0 4.0 )
Var Any Counter Call From M Counter_Create ( 10 )
Def Int Twice ( Int X ) ( Return * X 2 )
Do Call EchoLine ( $ Call From M Counter_Get ( Counter ) )
Do Call From M Release ( Counter )
```

## Point_Make

用途：创建传给 C++ POD 参数的 Point Map。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| X | Any | 是 | 无，必须显式传入 | Point 的 X 数值坐标。 |
| Y | Any | 是 | 无，必须显式传入 | Point 的 Y 数值坐标。 |

返回值：Map。Map，含 X、Y；普通值，无需 Release。

运行条件：与当前架构匹配的 sample_cpp C ABI 2 原生库。Any 为绑定声明类型，实际值种类已在返回值中注明。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/sample_cpp/module.verysh"
Var Any Point Call From M Point_Make ( 3.0 4.0 )
Var Any Counter Call From M Counter_Create ( 10 )
Def Int Twice ( Int X ) ( Return * X 2 )
Do Call EchoLine ( $ Call From M Point_Make ( 3.0 4.0 ) )
Do Call From M Release ( Counter )
```

## Release

用途：释放一个 C++ Counter 实例。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Object | NativeObject | 是 | 无，必须显式传入 | Counter_Create 返回的 NativeObject 句柄；释放后失效。 |

返回值：Bool。成功为 True。

运行条件：与当前架构匹配的 sample_cpp C ABI 2 原生库。Any 为绑定声明类型，实际值种类已在返回值中注明。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/sample_cpp/module.verysh"
Var Any Point Call From M Point_Make ( 3.0 4.0 )
Var Any Counter Call From M Counter_Create ( 10 )
Def Int Twice ( Int X ) ( Return * X 2 )
Do Call EchoLine ( $ Call From M Release ( Counter ) )
```

## Blue

用途：C++ 示例 Color 枚举中的 Blue。
参数：无，常量不是函数，不写 Call。
默认值/固定值：Long 1。
返回值：读取此名称得到 Long。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/sample_cpp/module.verysh"
Do Call EchoLine ( $ From M Blue )
```

## Orange

用途：C++ 示例 Color 枚举中的 Orange。
参数：无，常量不是函数，不写 Call。
默认值/固定值：Long 2。
返回值：读取此名称得到 Long。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/sample_cpp/module.verysh"
Do Call EchoLine ( $ From M Orange )
```
