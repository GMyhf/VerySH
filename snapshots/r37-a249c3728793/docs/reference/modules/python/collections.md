# python/collections.verysh

来源：`modules/python/collections.verysh`。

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
Import M & "python/collections.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## Unique

用途：对可哈希值去重并保持首次出现顺序。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Values | List | 是 | 无，必须显式传入 | 元素为数字、String、Bool 等可哈希值的 List；不接受嵌套 List/Map。 |

返回值：List。按首次出现顺序去重的新 List，本例为 2、1。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/collections.verysh"
Do Call EchoLine ( $ Call From M Unique ( List ( 2 1 2 ) ) )
```

## Frequencies

用途：统计字符串列表中各项出现次数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Values | List | 是 | 无，必须显式传入 | 只包含 String 的 List，要统计每个字符串的出现次数。 |

返回值：Map。Map，本例键 a 为 2，键 b 为 1。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/collections.verysh"
Do Call EchoLine ( $ Call From M Frequencies ( List ( & "a" & "b" & "a" ) ) )
```
