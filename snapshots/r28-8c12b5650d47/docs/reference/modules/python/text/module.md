# python/text/module.verysh

来源：`modules/python/text/module.verysh`。

## Library

文本与正则总库。返回新文本，不修改原 String；使用 Python Unicode 文本规则。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/text"
Do Call EchoLine ( Call From M Upper ( & "Hello" ) )
Do Call EchoLine ( $ Call From From M Regex FindAll ( & "[0-9]+" & "A12 B34" ) )
```

## Lower

用途：转为小写。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 待处理的原始文本；返回新值，不修改原 String。 |

返回值：String。abc

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/text/module.verysh"
Do Call EchoLine ( $ Call From M Lower ( & "AbC" ) )
```

## Upper

用途：转为大写。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 待处理的原始文本；返回新值，不修改原 String。 |

返回值：String。ABC

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/text/module.verysh"
Do Call EchoLine ( $ Call From M Upper ( & "AbC" ) )
```

## Strip

用途：去除首尾空白。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 待处理的原始文本；返回新值，不修改原 String。 |

返回值：String。abc

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/text/module.verysh"
Do Call EchoLine ( $ Call From M Strip ( & "  abc  " ) )
```

## Split

用途：按分隔符拆分。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 待处理的原始文本；返回新值，不修改原 String。 |
| Separator | String | 是 | 无，必须显式传入 | 连接或拆分时使用的分隔文本；Split 不接受空分隔符。 |

返回值：List。含 a、b 的 List

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/text/module.verysh"
Do Call EchoLine ( $ Call From M Split ( & "a,b" & "," ) )
```

## Join

用途：连接字符串列表。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Separator | String | 是 | 无，必须显式传入 | 连接或拆分时使用的分隔文本；Split 不接受空分隔符。 |
| Values | List | 是 | 无，必须显式传入 | 需要连接的 String 列表，不能混入数字。 |

返回值：String。a,b

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/text/module.verysh"
Do Call EchoLine ( $ Call From M Join ( & "," List ( & "a" & "b" ) ) )
```

## Replace

用途：替换字符串内容。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 待处理的原始文本；返回新值，不修改原 String。 |
| Old | String | 是 | 无，必须显式传入 | 需要匹配并替换的原子串。 |
| NewValue | String | 是 | 无，必须显式传入 | 替换后的新子串。 |

返回值：String。heLLo

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/text/module.verysh"
Do Call EchoLine ( $ Call From M Replace ( & "hello" & "l" & "L" ) )
```

## Regex

正则子库：From From Py Text Regex。

## Equals

用途：比较两个字符串是否完全相同。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | String | 是 | 无，必须显式传入 | 左侧待比较的文本。 |
| Right | String | 是 | 无，必须显式传入 | 右侧待比较的文本，逐字符区分大小写。 |

返回值：Bool。True

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/text/module.verysh"
Do Call EchoLine ( $ Call From M Equals ( & "abc" & "abc" ) )
```
