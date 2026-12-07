# system.verysh

来源：`modules/system.verysh`。

## Library

当前进程环境变量及平台信息，不修改永久系统设置。
参数：模块命名空间本身没有函数参数。
默认值：导入别名由你选取，不存在隐式别名；下例使用 M。
返回值：Import 是声明，之后用 Call From M 函数 ( 实参 )。

完整导入示例（只导入，不触发网络或窗口操作）：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "system.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## GetEnv

用途：GetEnv ( String Name ) → Any。读取 UTF-8 环境变量；不存在返回 Null，已设置为空则返回空字符串。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Name | String | 是 | 无，必须显式传入 | 环境变量的完整名称；不能为空，不能含 = 或 NUL；示例只用练习专属名称。 |

返回值：Any。存在返回 String（空值返回空文本），不存在为 Null。

作用于当前进程及之后启动的子进程，同步到已启动的 Python 工作进程；不会修改操作系统永久环境。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "system.verysh"
Do Call From M SetEnv ( & "VERYSH_HELP_DEMO" & "你好" )
Do Call EchoLine ( $ Call From M GetEnv ( & "VERYSH_HELP_DEMO" ) )
Do Call From M UnsetEnv ( & "VERYSH_HELP_DEMO" )
```

## HasEnv

用途：HasEnv ( String Name ) → Bool。判断变量是否存在，空字符串也算存在。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Name | String | 是 | 无，必须显式传入 | 环境变量的完整名称；不能为空，不能含 = 或 NUL；示例只用练习专属名称。 |

返回值：Bool。存在为 True，值为空也算存在。

作用于当前进程及之后启动的子进程，同步到已启动的 Python 工作进程；不会修改操作系统永久环境。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "system.verysh"
Do Call From M SetEnv ( & "VERYSH_HELP_DEMO" & "你好" )
Do Call EchoLine ( $ Call From M HasEnv ( & "VERYSH_HELP_DEMO" ) )
Do Call From M UnsetEnv ( & "VERYSH_HELP_DEMO" )
```

## SetEnv

用途：SetEnv ( String Name String Value ) → Bool。设置进程环境并同步到 Python 工作进程；失败抛出 Error。支持 Unicode，禁止空名称、等号名称和 NUL。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Name | String | 是 | 无，必须显式传入 | 环境变量的完整名称；不能为空，不能含 = 或 NUL；示例只用练习专属名称。 |
| Value | String | 是 | 无，必须显式传入 | 新变量的 UTF-8 文本值，空字符串合法。 |

返回值：Bool。成功为 True；非法名称或系统调用失败抛出 Error。

作用于当前进程及之后启动的子进程，同步到已启动的 Python 工作进程；不会修改操作系统永久环境。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "system.verysh"
Do Call EchoLine ( $ Call From M SetEnv ( & "VERYSH_HELP_DEMO" & "你好" ) )
Do Call From M UnsetEnv ( & "VERYSH_HELP_DEMO" )
```

## UnsetEnv

用途：UnsetEnv ( String Name ) → Bool。删除当前进程变量并同步 Python；删除不存在的名称也成功。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Name | String | 是 | 无，必须显式传入 | 环境变量的完整名称；不能为空，不能含 = 或 NUL；示例只用练习专属名称。 |

返回值：Bool。成功为 True，原本不存在也成功。

作用于当前进程及之后启动的子进程，同步到已启动的 Python 工作进程；不会修改操作系统永久环境。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "system.verysh"
Do Call From M SetEnv ( & "VERYSH_HELP_DEMO" & "你好" )
Do Call EchoLine ( $ Call From M UnsetEnv ( & "VERYSH_HELP_DEMO" ) )
Do Call From M UnsetEnv ( & "VERYSH_HELP_DEMO" )
```

## Platform

用途：Platform () → String。返回 Windows、Linux 或 Darwin（macOS）。

参数：
无参数，仍须传入空列表 ()。

返回值：String。Windows、Linux 或 Darwin（macOS）之一。

作用于当前进程及之后启动的子进程，同步到已启动的 Python 工作进程；不会修改操作系统永久环境。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "system.verysh"
Do Call EchoLine ( $ Call From M Platform (  ) )
Do Call From M UnsetEnv ( & "VERYSH_HELP_DEMO" )
```

## Architecture

用途：Architecture () → String。返回当前运行时架构 X64、X86 或 ARM64。

参数：
无参数，仍须传入空列表 ()。

返回值：String。当前 VerySh 运行时的 X64、X86 或 ARM64，不是目标导出产物的架构。

作用于当前进程及之后启动的子进程，同步到已启动的 Python 工作进程；不会修改操作系统永久环境。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "system.verysh"
Do Call EchoLine ( $ Call From M Architecture (  ) )
Do Call From M UnsetEnv ( & "VERYSH_HELP_DEMO" )
```
