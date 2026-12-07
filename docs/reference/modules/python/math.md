# python/math.verysh

来源：`modules/python/math.verysh`。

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
Import M & "python/math.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## Sqrt

用途：平方根。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Double | 是 | 无，必须显式传入 | 被开平方的非负数，单位与输入相同；负数抛出 Error。 |

返回值：Double。3.0

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/math.verysh"
Do Call EchoLine ( $ Call From M Sqrt ( 9.0 ) )
```

## Sin

用途：正弦，角度为弧度。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Radians | Double | 是 | 无，必须显式传入 | 角度，单位为弧度；π 弧度等于 180°。 |

返回值：Double。0.0

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/math.verysh"
Do Call EchoLine ( $ Call From M Sin ( 0.0 ) )
```

## Cos

用途：余弦，角度为弧度。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Radians | Double | 是 | 无，必须显式传入 | 角度，单位为弧度。 |

返回值：Double。1.0

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/math.verysh"
Do Call EchoLine ( $ Call From M Cos ( 0.0 ) )
```

## Pow

用途：浮点幂。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Double | 是 | 无，必须显式传入 | 幂运算的底数。 |
| Power | Double | 是 | 无，必须显式传入 | 指数；本例计算 2 的 3 次方。 |

返回值：Double。8.0

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/math.verysh"
Do Call EchoLine ( $ Call From M Pow ( 2.0 3.0 ) )
```

## Floor

用途：向下取整。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Double | 是 | 无，必须显式传入 | 向负无穷方向取整的有限数。 |

返回值：Long。Long 2

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/math.verysh"
Do Call EchoLine ( $ Call From M Floor ( 2.8 ) )
```

## Ceil

用途：向上取整。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Double | 是 | 无，必须显式传入 | 向正无穷方向取整的有限数。 |

返回值：Long。Long 3

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/math.verysh"
Do Call EchoLine ( $ Call From M Ceil ( 2.1 ) )
```

## IsFinite

用途：是否为有限数值。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Double | 是 | 无，必须显式传入 | 被检测的浮点数；NaN 和正负无穷返回 False。 |

返回值：Bool。True

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/math.verysh"
Do Call EchoLine ( $ Call From M IsFinite ( 3.5 ) )
```
