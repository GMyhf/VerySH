# generated/python_math.verysh

来源：`generated/python_math.verysh`。

## Library

自动生成的库绑定；已公开函数的具体参数与示例见各函数帮助。
参数：模块命名空间本身没有函数参数。
默认值：导入别名由你选取，不存在隐式别名；下例使用 M。
返回值：Import 是声明，之后用 Call From M 函数 ( 实参 )。
需要可用的 64 位 Python 工作进程。
完整导入示例（只导入，不触发网络或窗口操作）：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/python_math.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## sqrt

用途：自动生成的 Python math.sqrt 包装。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Args | List | 是 | 无，必须显式传入 | 位置参数 List：sqrt 需要 1 个非负数；pow 需要底数与指数；isclose 需要两个待比较数。 |
| Keywords | Map | 是 | 无，必须显式传入 | 关键字参数 Map，没有关键字仍写 Map ()；isclose 可设 rel_tol、abs_tol。 |

返回值：Any。Any 中实际为 Double（sqrt/pow）或 Bool（isclose）。

Python sqrt/pow 的参数为仅位置参数，请放 Args 中。isclose 的可选关键字 rel_tol（Double，默认 1e-9）、abs_tol（Double，默认 0.0）放 Keywords Map；容差不能为负。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/python_math.verysh"
Do Call EchoLine ( $ Call From M sqrt ( List ( 9.0 ) Map () ) )
```

## pow

用途：自动生成的 Python math.pow 包装。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Args | List | 是 | 无，必须显式传入 | 位置参数 List：sqrt 需要 1 个非负数；pow 需要底数与指数；isclose 需要两个待比较数。 |
| Keywords | Map | 是 | 无，必须显式传入 | 关键字参数 Map，没有关键字仍写 Map ()；isclose 可设 rel_tol、abs_tol。 |

返回值：Any。Any 中实际为 Double（sqrt/pow）或 Bool（isclose）。

Python sqrt/pow 的参数为仅位置参数，请放 Args 中。isclose 的可选关键字 rel_tol（Double，默认 1e-9）、abs_tol（Double，默认 0.0）放 Keywords Map；容差不能为负。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/python_math.verysh"
Do Call EchoLine ( $ Call From M pow ( List ( 2.0 3.0 ) Map () ) )
```

## isclose

用途：自动生成的 Python math.isclose 包装。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Args | List | 是 | 无，必须显式传入 | 位置参数 List：sqrt 需要 1 个非负数；pow 需要底数与指数；isclose 需要两个待比较数。 |
| Keywords | Map | 是 | 无，必须显式传入 | 关键字参数 Map，没有关键字仍写 Map ()；isclose 可设 rel_tol、abs_tol。 |

返回值：Any。Any 中实际为 Double（sqrt/pow）或 Bool（isclose）。

Python sqrt/pow 的参数为仅位置参数，请放 Args 中。isclose 的可选关键字 rel_tol（Double，默认 1e-9）、abs_tol（Double，默认 0.0）放 Keywords Map；容差不能为负。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "generated/python_math.verysh"
Do Call EchoLine ( $ Call From M isclose ( List ( 1.0 1.0001 ) Map ( Pair & "rel_tol" 0.001 ) ) )
```
