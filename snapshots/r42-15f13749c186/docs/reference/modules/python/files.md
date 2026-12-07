# python/files.verysh

来源：`modules/python/files.verysh`。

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
Import M & "python/files.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## ReadText

用途：读取 UTF-8 文本。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | 目标文件路径。 |

返回值：String。UTF-8 文本，本例为 你好。

运行条件：可用的 Python 64 位工作进程。示例会在当前工作目录创建 verysh-help-data，并覆盖其中 example.txt；请在练习目录运行。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/files.verysh"
Import Files & "python/files"
Do Call From Files MakeDirectory ( & "verysh-help-data" )
Do Call From Files WriteText ( & "verysh-help-data/example.txt" & "你好" )
Do Call EchoLine ( $ Call From M ReadText ( & "verysh-help-data/example.txt" ) )
```

## WriteText

用途：写入 UTF-8 文本，已有文件会被覆盖。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | 目标文件路径。 |
| Text | String | 是 | 无，必须显式传入 | 要写入的完整 UTF-8 文本，支持中文和 $n 换行。 |

返回值：Bool。写入完成返回 True，已有文件会覆盖。

运行条件：可用的 Python 64 位工作进程。示例会在当前工作目录创建 verysh-help-data，并覆盖其中 example.txt；请在练习目录运行。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/files.verysh"
Import Files & "python/files"
Do Call From Files MakeDirectory ( & "verysh-help-data" )
Do Call From Files WriteText ( & "verysh-help-data/example.txt" & "你好" )
Do Call EchoLine ( $ Call From M WriteText ( & "verysh-help-data/example.txt" & "VerySh" ) )
```

## AppendText

用途：追加 UTF-8 文本。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | 目标文件路径。 |
| Text | String | 是 | 无，必须显式传入 | 要写入的完整 UTF-8 文本，支持中文和 $n 换行。 |

返回值：Bool。追加成功为 True，原内容保留。

运行条件：可用的 Python 64 位工作进程。示例会在当前工作目录创建 verysh-help-data，并覆盖其中 example.txt；请在练习目录运行。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/files.verysh"
Import Files & "python/files"
Do Call From Files MakeDirectory ( & "verysh-help-data" )
Do Call From Files WriteText ( & "verysh-help-data/example.txt" & "你好" )
Do Call EchoLine ( $ Call From M AppendText ( & "verysh-help-data/example.txt" & "，世界" ) )
```

## ListDirectory

用途：返回排序后的目录项名称。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | 目标目录路径。 |

返回值：List。排序后的名称 List，不含父目录完整路径。

运行条件：可用的 Python 64 位工作进程。示例会在当前工作目录创建 verysh-help-data，并覆盖其中 example.txt；请在练习目录运行。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/files.verysh"
Import Files & "python/files"
Do Call From Files MakeDirectory ( & "verysh-help-data" )
Do Call From Files WriteText ( & "verysh-help-data/example.txt" & "你好" )
Do Call EchoLine ( $ Call From M ListDirectory ( & "verysh-help-data" ) )
```

## MakeDirectory

用途：递归创建目录；已有目录视为成功。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | 目标目录路径。 |

返回值：Bool。成功或目录已存在为 True；递归创建父目录。

运行条件：可用的 Python 64 位工作进程。示例会在当前工作目录创建 verysh-help-data，并覆盖其中 example.txt；请在练习目录运行。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/files.verysh"
Import Files & "python/files"
Do Call From Files MakeDirectory ( & "verysh-help-data" )
Do Call From Files WriteText ( & "verysh-help-data/example.txt" & "你好" )
Do Call EchoLine ( $ Call From M MakeDirectory ( & "verysh-help-data/sub" ) )
```
