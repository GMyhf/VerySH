# 运行时函数

来源：`syntax/runtime.documentation.verysh`。

## ArgCount

用途：读取传给脚本的命令行参数个数。

参数：
无参数，写 ()。

返回值：Int；不包括解释器与源文件名。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ Call ArgCount () )
```

## Arg

用途：读取一个命令行参数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Index | Int | 是 | 无，必须显式传入 | 从 0 开始的参数位置；负数或越界返回空字符串。 |


返回值：String；本例未传参数时为空。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( Call Arg ( 0 ) )
```

## TextEqual

用途：判断两个字符串是否完全相同。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | String | 是 | 无，必须显式传入 | 左侧 UTF-8 文本。 |
| Right | String | 是 | 无，必须显式传入 | 右侧 UTF-8 文本，区分大小写。 |


返回值：Bool。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ Call TextEqual ( & "abc" & "abc" ) )
```

## TextLength

用途：计算字符串的字节数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 要计算长度的 UTF-8 字符串。 |


返回值：Int；不是 Unicode 字符个数，中文通常占多个字节。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ Call TextLength ( & "abc" ) )
```

## Field

用途：按字符 | 拆分并读取一个字段。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 用竖线分隔的文本，如 a|42|c。 |
| Index | Int | 是 | 无，必须显式传入 | 从 0 开始的字段索引，不能为负；不存在返回空字符串。 |


返回值：String，不解析引号或转义分隔符。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( Call Field ( & "a|42|c" 1 ) )
```

## IntField

用途：读取指定字段并解析为 Int。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 竖线分隔文本。 |
| Index | Int | 是 | 无，必须显式传入 | 从 0 开始的字段位置，目标必须是完整整数文本。 |


返回值：Int；字段不存在或不是完整整数时抛出 Error。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ Call IntField ( & "a|42|c" 1 ) )
```

## TryIntField

用途：尝试把一个字段解析到引用变量。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 竖线分隔文本。 |
| Index | Int | 是 | 无，必须显式传入 | 从 0 开始的字段位置，不能为负。 |
| Destination | Int（引用写回） | 是 | 无，必须显式传入 | 已有 Int 变量，成功后写回，解析失败保持原值。 |


返回值：Bool；解析成功 True，格式不符 False。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Number 0
Do Call EchoLine ( $ Call TryIntField ( & "a|42|c" 1 Number ) )
Do Call EchoLine ( $ Number )
```

## TickMs

用途：读取单调计时器。

参数：
无参数，写 ()。

返回值：Int，毫秒计数模 2^31；不是 Unix 时间，长时间运行可能回绕。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ Call TickMs () )
```

## Require

用途：断言一个条件成立。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Condition | Bool | 是 | 无，必须显式传入 | 必须满足的 Bool 条件。 |
| Message | String | 是 | 无，必须显式传入 | 条件为 False 时的错误说明 String。 |


返回值：Bool 占位值；False 条件抛出 Error，不会静默返回失败。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Require ( == + 2 3 5 & "加法结果不正确" )
Do Call EchoLine ( & "检查通过" )
```

## Help

用途：把已注册的帮助打印到控制台。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Topic | String | 是 | 无，必须显式传入 | 帮助主题 String，如 Var、Map、EchoLine、From 模块 函数；空字符串列已加载函数。 |


返回值：Bool 占位 False，应忽略。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Help ( & "Map" )
```

## Doc

用途：取得完整帮助文本，供界面或程序使用。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Topic | String | 是 | 无，必须显式传入 | 要读取的帮助主题 String，规则与 Help 相同。 |


返回值：String，含签名及说明；不存在的主题抛出 Error。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var String Text Call Doc ( & "Map" )
Do Call EchoLine ( @ Text )
```

## RegisterDoc

用途：在当前运行时中注册或替换文档。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Topic | String | 是 | 无，必须显式传入 | 新主题名称 String，不能为空。 |
| Text | String | 是 | 无，必须显式传入 | 帮助正文 String，可包含换行和代码示例。 |


返回值：Bool 占位 False；库文档优先使用源码 Document 声明。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call RegisterDoc ( & "Demo" & "这是会话内的演示主题，无参数、无返回值。" )
Do Call Help ( & "Demo" )
```

## Load

用途：加载一个原生库并注册函数、常量和库内文档。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Library | String | 是 | 无，必须显式传入 | 要加载的库名 String，如 io、math、threads；选择与当前平台架构匹配的库。 |
| Pack | Bool | 否 | 初始 Compile 设置 | 可选 Bool，是否打包 DLL 依赖；普通运行可省略。 |


返回值：Bool；旧接口的占位结果，不宜作为加载成功判断，失败抛出 Error。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "math" )
Do Call EchoLine ( $ Call sqrt ( 9.0 ) )
```

## RegexCount

用途：计算不重叠的 UTF-8 正则匹配数，使用随程序静态链接的 PCRE2 JIT。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Pattern | String | 是 | 无 | PCRE2 模式；如 [0-9]+。 |
| Text | String | 是 | 无 | 要搜索的 UTF-8 文本。 |

返回值：Int。无匹配为 0；模式错误抛出 Error，包含字节位置。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $$ Call RegexCount ( & "[0-9]+" & "a12b34" ) )
```

## RegexReplace

用途：全局替换 UTF-8 正则匹配。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Pattern | String | 是 | 无 | PCRE2 模式，可用括号捕获。 |
| Replacement | String | 是 | 无 | 替换文本；$1 引用第一个捕获组，$$ 表示字面美元符号。VerySh 源码中的美元符号需再用 $$ 转义。 |
| Text | String | 是 | 无 | 待替换的 UTF-8 文本。 |

返回值：String。未匹配则保持原文；模式、UTF-8 或替换表达式错误抛出 Error。输出上限 64 MiB。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( Call RegexReplace ( & "[0-9]+" & "#" & "a12b34" ) )
```

## RegexVersion

用途：查询内置 PCRE2 版本。

参数：
无参数，写 ()。

返回值：String；例如 10.49 及上游发布日期。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( Call RegexVersion () )
```

## RegexJITSupported

用途：查询内置正则引擎是否支持 JIT。具体模式无法 JIT 时会自动由 PCRE2 解释执行。

参数：
无参数，写 ()。

返回值：Bool；表示引擎能力，不代表每个模式都成功生成机器码。

完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $$ Call RegexJITSupported () )
```
