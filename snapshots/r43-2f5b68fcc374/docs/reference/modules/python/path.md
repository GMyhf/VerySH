# python/path.verysh

来源：`modules/python/path.verysh`。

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
Import M & "python/path.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## Join

用途：拼接路径片段列表。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Parts | List | 是 | 无，必须显式传入 | 非空 String 列表，依次为各级路径；自动使用当前平台的分隔规则。 |

返回值：String。拼接后的路径；不会创建目录或文件。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/path.verysh"
Do Call EchoLine ( $ Call From M Join ( List ( & "folder" & "example.txt" ) ) )
```

## Exists

用途：路径是否存在。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | 要检查或拆分的文件系统路径；相对路径以程序当前工作目录为基准。 |

返回值：Bool。路径存在为 True。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/path.verysh"
Do Call EchoLine ( $ Call From M Exists ( & "." ) )
```

## IsFile

用途：是否是文件。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | 要检查或拆分的文件系统路径；相对路径以程序当前工作目录为基准。 |

返回值：Bool。存在且为普通文件时 True。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/path.verysh"
Do Call EchoLine ( $ Call From M IsFile ( & "." ) )
```

## IsDirectory

用途：是否是目录。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | 要检查或拆分的文件系统路径；相对路径以程序当前工作目录为基准。 |

返回值：Bool。存在且为目录时 True。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/path.verysh"
Do Call EchoLine ( $ Call From M IsDirectory ( & "." ) )
```

## Absolute

用途：转换绝对路径。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | 要检查或拆分的文件系统路径；相对路径以程序当前工作目录为基准。 |

返回值：String。完整绝对路径，不保证该路径已经存在。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/path.verysh"
Do Call EchoLine ( $ Call From M Absolute ( & "." ) )
```

## Name

用途：末尾文件或目录名。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | 要检查或拆分的文件系统路径；相对路径以程序当前工作目录为基准。 |

返回值：String。末尾名称，本例为 example.txt。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/path.verysh"
Do Call EchoLine ( $ Call From M Name ( & "folder/example.txt" ) )
```

## Parent

用途：父目录路径。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | 要检查或拆分的文件系统路径；相对路径以程序当前工作目录为基准。 |

返回值：String。父目录部分，本例为 folder。

运行条件：可用的 Python 64 位工作进程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/path.verysh"
Do Call EchoLine ( $ Call From M Parent ( & "folder/example.txt" ) )
```
