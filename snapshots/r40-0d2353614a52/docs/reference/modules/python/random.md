# python/random.verysh

来源：`modules/python/random.verysh`。

## Library

Python 标准库前缀封装；具体功能、参数和示例见各函数帮助。
参数：模块命名空间本身没有函数参数。
默认值：导入别名由你选取，不存在隐式别名；下例使用 M。
返回值：Import 是声明，之后用 Call From M 函数 ( 实参 )。
需要可用的 64 位 Python 工作进程。
完整导入示例（只导入，不触发网络或窗口操作）：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/random.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## Integer

用途：生成闭区间中的随机整数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Minimum | Int | 是 | 无，必须显式传入 | 允许生成的最小整数，包含此边界。 |
| Maximum | Int | 是 | 无，必须显式传入 | 允许生成的最大整数，包含此边界；不得小于 Minimum。 |

返回值：Int。1—6 内的一个 Int。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/random.verysh"
Do Call EchoLine ( $ Call From M Integer ( 1 6 ) )
```

## Choice

用途：随机选择一项，空列表抛错。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Values | List | 是 | 无，必须显式传入 | 非空 List；每个元素都有机会被选中。 |

返回值：Any。列表中的一个值；空列表抛出 Error。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/random.verysh"
Do Call EchoLine ( $ Call From M Choice ( List ( & "红" & "蓝" ) ) )
```

## Shuffle

用途：返回打乱顺序的新列表。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Values | List | 是 | 无，必须显式传入 | 待打乱的 List；原 List 不会被修改。 |

返回值：List。元素相同、顺序随机的新 List。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/random.verysh"
Do Call EchoLine ( $ Call From M Shuffle ( List ( 1 2 3 ) ) )
```

## Seed

用途：设置随机种子以便复现。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Long | 是 | 无，必须显式传入 | 随机种子 Long；相同 Python 版本和调用顺序可复现结果。 |

返回值：Bool。成功为 True。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/random.verysh"
Do Call EchoLine ( $ Call From M Seed ( 123 ) )
```
