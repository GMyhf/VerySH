# python/text/regex.verysh

来源：`modules/python/text/regex.verysh`。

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
Import M & "python/text/regex.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## FindAll

用途：返回全部匹配；多捕获组返回列表。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Pattern | String | 是 | 无，必须显式传入 | Python 正则表达式文本；此例匹配连续数字。 |
| Text | String | 是 | 无，必须显式传入 | 从中搜索匹配的原文本。 |

返回值：List。所有匹配组成的 List；有多个捕获组时每项为子 List。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/text/regex.verysh"
Do Call EchoLine ( $ Call From M FindAll ( & "[0-9]+" & "a12 b34" ) )
```

## Substitute

用途：正则替换。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Pattern | String | 是 | 无，必须显式传入 | 需要替换的正则表达式。 |
| Replacement | String | 是 | 无，必须显式传入 | 每次匹配替换成的文本；反斜杠按 Python re 的替换规则解释。 |
| Text | String | 是 | 无，必须显式传入 | 待替换的原文本。 |

返回值：String。aX bX

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/text/regex.verysh"
Do Call EchoLine ( $ Call From M Substitute ( & "[0-9]+" & "X" & "a12 b34" ) )
```

## IsMatch

用途：是否完全匹配。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Pattern | String | 是 | 无，必须显式传入 | 要求整个字符串满足的正则表达式。 |
| Text | String | 是 | 无，必须显式传入 | 待检查的原文本。 |

返回值：Bool。True；使用 fullmatch，不只是查找一个子串。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/text/regex.verysh"
Do Call EchoLine ( $ Call From M IsMatch ( & "[0-9]+" & "123" ) )
```

## Search

用途：返回 Map(text,start,end,groups)，不匹配返回 Null。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Pattern | String | 是 | 无，必须显式传入 | 要搜索的 Python 正则表达式。 |
| Text | String | 是 | 无，必须显式传入 | 从中查找第一处匹配的原文本。 |

返回值：Any。找到时为 Map(text,start,end,groups)，索引为 Unicode 字符位置且 end 不包含；未找到返回 Null。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/text/regex.verysh"
Do Call EchoLine ( $ Call From M Search ( & "[0-9]+" & "a12" ) )
```
