# python/json.verysh

来源：`modules/python/json.verysh`。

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
Import M & "python/json.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## Loads

参数契约：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 要解析的完整 JSON String。 |

返回类型：Any（具体返回内容见下方）。

用途：把 JSON 文本解析成 VerySh 值。参数 Text：String。返回：Any，对象为 Map、数组为 List、null 为 Null；无效 JSON 抛出 Error。
```verysh
Prefix
Do Call Load ( & "io" )
Import Json & "python/json"
Var Map Data Call From Json Loads ( & "{$"name$":$"VerySh$",$"count$":3}" )
Do Call EchoLine ( MapGet Data & "name" )
# 输出 VerySh。
```

## Dumps

参数契约：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Any | 是 | 无，必须显式传入 | 要序列化为 JSON 的 VerySh 值，通常为 Map/List/基础值。 |

返回类型：String（具体返回内容见下方）。

用途：将 VerySh 值变成 JSON 字符串，保留 Unicode，拒绝非有限浮点数。
参数 Value：Any，可传 Map、List、数字、Bool、String、Null。返回：String。
```verysh
Prefix
Do Call Load ( & "io" )
Import Json & "python/json"
Var Map Data Map ( Pair & "name" & "VerySh" )
Do Call EchoLine ( Call From Json Dumps ( Data ) )
```

## DumpsOptions

参数契约：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Any | 是 | 无，必须显式传入 | 要序列化为 JSON 的 VerySh 值，通常为 Map/List/基础值。 |
| Options | Map | 是 | 无，必须显式传入 | 配置 Map，参数本身必填；空表写 Map ()。各可选键、默认值及作用见下方原始说明。 |

返回类型：String（具体返回内容见下方）。

用途：生成 JSON 字符串，同时设置缩进和键排序。
参数 Value：待编码的值。Options：Map 配置表，不是配置文件。
常用字段：indent 为 Int（如 2，表示每级缩进两个空格）；sort_keys 为 Bool（True 按键名排序）；ensure_ascii 为 Bool（False 保留中文，默认 False）；allow_nan 为 Bool（默认 False，拒绝 NaN/Infinity）。其他字段遵循 Python json.dumps。
返回：String。不能编码的对象或无效选项会抛出 Error。
```verysh
Prefix
Do Call Load ( & "io" )
Import Json & "python/json"
Var Map Data Map ( Pair & "name" & "小明" Pair & "age" 18 )
Var Map Options Map ( Pair & "indent" 2 Pair & "sort_keys" True )
Var String Text Call From Json DumpsOptions ( Data Options )
Do Call EchoLine ( @ Text )
# 输出有换行和两个空格缩进的 JSON，age 排在 name 前面。
```

## LoadFile

参数契约：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | UTF-8 JSON 文件路径。 |

返回类型：Any（具体返回内容见下方）。

用途：读取一个现有的 UTF-8 JSON 文件并解析。
参数 Path：String，文件路径。返回：Any。找不到文件、编码错误或无效 JSON 抛出 Error。

示例创建/覆盖当前练习目录的 verysh-help-data/settings.json。
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/json.verysh"
Import Files & "python/files"
Do Call From Files MakeDirectory ( & "verysh-help-data" )
Var Map Data Map ( Pair & "language" & "VerySh" )
Do Call From M SaveFile ( & "verysh-help-data/settings.json" Data )
Do Call EchoLine ( $ Call From M LoadFile ( & "verysh-help-data/settings.json" ) )
```

## SaveFile

参数契约：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | UTF-8 JSON 文件路径。 |
| Value | Any | 是 | 无，必须显式传入 | 要序列化为 JSON 的 VerySh 值，通常为 Map/List/基础值。 |

返回类型：Bool（具体返回内容见下方）。

用途：将 VerySh 值保存成 UTF-8 JSON 文件；目标文件存在时会覆盖，父目录必须存在。
参数 Path：String，目标文件路径。Value：Any，待写入的数据。返回：Bool，成功为 True；写入失败抛出 Error。

示例创建/覆盖当前练习目录的 verysh-help-data/settings.json。
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/json.verysh"
Import Files & "python/files"
Do Call From Files MakeDirectory ( & "verysh-help-data" )
Var Map Data Map ( Pair & "language" & "VerySh" )
Do Call From M SaveFile ( & "verysh-help-data/settings.json" Data )
Do Call EchoLine ( $ Call From M LoadFile ( & "verysh-help-data/settings.json" ) )
```
