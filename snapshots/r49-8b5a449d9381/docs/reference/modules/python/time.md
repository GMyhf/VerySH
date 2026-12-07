# python/time.verysh

来源：`modules/python/time.verysh`。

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
Import M & "python/time.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## Unix

用途：当前 Unix 秒数。

参数：
无参数，仍须传入空列表 ()。

返回值：Double。自 1970-01-01 UTC 起的当前秒数，含小数；不是毫秒。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/time.verysh"
Do Call EchoLine ( $ Call From M Unix (  ) )
```

## Now

用途：本地日期时间的 ISO 字符串。

参数：
无参数，仍须传入空列表 ()。

返回值：String。当前本地时间及 UTC 时区偏移的 ISO 文本。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/time.verysh"
Do Call EchoLine ( $ Call From M Now (  ) )
```

## Sleep

用途：暂停指定秒数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Seconds | Double | 是 | 无，必须显式传入 | 等待秒数，可为小数且不能为负；0.01 等于 10 毫秒。 |

返回值：Bool。等待结束后返回 True。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/time.verysh"
Do Call EchoLine ( $ Call From M Sleep ( 0.01 ) )
```

## Format

用途：用 strftime 格式输出时间。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Timestamp | Double | 是 | 无，必须显式传入 | Unix 秒数，不是毫秒；示例使用 0。 |
| Pattern | String | 是 | 无，必须显式传入 | strftime 格式：%Y 年、%m 月、%d 日、%H 时、%M 分、%S 秒。 |

返回值：String。按本地时区格式化的时间文本，不同机器的时区可能不同。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/time.verysh"
Do Call EchoLine ( $ Call From M Format ( 0.0 & "%Y-%m-%d %H:%M:%S" ) )
```
