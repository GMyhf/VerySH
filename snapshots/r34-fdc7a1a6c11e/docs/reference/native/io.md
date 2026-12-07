# io

来源：`lib/io/documentation.verysh`。

## Library

库 io。参数列表写在 Call 后的括号中。固定位置参数全部必填，没有省略时的默认值；接口明确说明的 0、空字符串等特殊值是必须传入的值。每个函数的返回类型、引用写回和完整初始化/释放示例见对应帮助。

## Echo

用途：输出文本。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 原样输出的 UTF-8 文本；不自动追加换行。 |


返回值：Bool。按插件约定返回 False，应忽略。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Echo ( & "你好" )
Do Call Echo ( & "，VerySh$n" )
```

## Text

用途：旧 Windows 窗口消息文本接口。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Window | Int | 是 | 无，必须显式传入 | 旧接口 Int 窗口标识；不能可靠表示 64 位完整 HWND。 |
| Text | String | 是 | 无，必须显式传入 | 逐字节发送的文本；空文本不发送字符。 |
| DelayMs | Int | 是 | 无，必须显式传入 | 每发送一个字节后等待的毫秒数，非负。 |
| Enter | Bool | 是 | 无，必须显式传入 | True 额外发送回车，False 不发送。 |


返回值：Bool。返回 False，应忽略。64 位自动化请避免依赖此 Int 窗口接口。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
# 旧接口的空消息示例，不向任何窗口发送字符。
Do Call Text ( 0 & "" 0 False )
```

## Speak

用途：Windows 语音朗读。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 交给 Windows 语音接口朗读的文本。 |


返回值：Bool。返回 False，应忽略；仅 Windows 语音环境可用。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Speak ( & "Hello VerySh" )
```

## EchoLine

用途：输出文本并自动追加换行。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Text | String | 是 | 无，必须显式传入 | 要输出的一整段 UTF-8 文本。 |


返回值：Bool。返回 False，应忽略。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( & "你好，VerySh" )
```

## Flush

用途：刷新控制台输出缓冲。

参数：
无参数，写空列表 ()。

返回值：Bool。返回 False，应忽略。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Echo ( & "立即显示" )
Do Call Flush ()
```

## ReadLine

用途：读取一行，包括空格，不含行结束符。

参数：
无参数，写空列表 ()。

返回值：String。String；到达 EOF 时抛出 Error。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Echo ( & "输入一行后按 Enter：" )
Var String Text Call ReadLine ()
Do Call EchoLine ( @ Text )
```

## ReadToken

用途：跳过开头空白并读取一个由空白分隔的词。

参数：
无参数，写空列表 ()。

返回值：String。String；EOF 抛出 Error，行内剩余文本留给下一次读取。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Echo ( & "输入一个单词后按 Enter：" )
Do Call EchoLine ( Call ReadToken () )
```

## ReadInt

用途：读取一个完整的有符号整数词。

参数：
无参数，写空列表 ()。

返回值：Int。Int；无效内容或 EOF 抛出 Error。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Echo ( & "输入整数，例如 42：" )
Do Call EchoLine ( $ Call ReadInt () )
```

## ReadDouble

用途：读取一个完整浮点数词。

参数：
无参数，写空列表 ()。

返回值：Double。Double；无效内容或 EOF 抛出 Error。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Echo ( & "输入小数，例如 3.5：" )
Do Call EchoLine ( $ Call ReadDouble () )
```

## ReadBool

用途：读取 True/False、true/false、1/0。

参数：
无参数，写空列表 ()。

返回值：Bool。Bool；其它内容或 EOF 抛出 Error。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Echo ( & "输入 True 或 False：" )
Do Call EchoLine ( $ Call ReadBool () )
```

## ReadChar

用途：读取一个原始字节，空白也算内容。

参数：
无参数，写空列表 ()。

返回值：Char。Char（单字节），不是完整 Unicode 字符；UTF-8 中文会占多个字节。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Echo ( & "输入英文字母 A 再按 Enter：" )
Var Char Letter Call ReadChar ()
Do Call EchoLine ( $ Int Letter )
```

## TryReadLine

用途：尝试读取一行文本并写回引用参数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Destination | String（引用写回） | 是 | 无，必须显式传入 | 接收结果的已有 String 变量，必须传变量而非字面量；失败保持原值。 |


返回值：Bool。成功 True，格式不符或 EOF 为 False；无效词会被消费。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var String Value & ""
Do Call Echo ( & "请输入一行文本：" )
Var Bool Ok Call TryReadLine ( Value )
Do Call EchoLine ( $ Ok )
Do Call EchoLine ( $ Value )
```

## TryReadInt

用途：尝试读取整数并写回引用参数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Destination | Int（引用写回） | 是 | 无，必须显式传入 | 接收结果的已有 Int 变量，必须传变量而非字面量；失败保持原值。 |


返回值：Bool。成功 True，格式不符或 EOF 为 False；无效词会被消费。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Int Value 0
Do Call Echo ( & "请输入整数：" )
Var Bool Ok Call TryReadInt ( Value )
Do Call EchoLine ( $ Ok )
Do Call EchoLine ( $ Value )
```

## TryReadDouble

用途：尝试读取小数并写回引用参数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Destination | Double（引用写回） | 是 | 无，必须显式传入 | 接收结果的已有 Double 变量，必须传变量而非字面量；失败保持原值。 |


返回值：Bool。成功 True，格式不符或 EOF 为 False；无效词会被消费。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Double Value 0.0
Do Call Echo ( & "请输入小数：" )
Var Bool Ok Call TryReadDouble ( Value )
Do Call EchoLine ( $ Ok )
Do Call EchoLine ( $ Value )
```

## TryReadBool

用途：尝试读取True/False并写回引用参数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Destination | Bool（引用写回） | 是 | 无，必须显式传入 | 接收结果的已有 Bool 变量，必须传变量而非字面量；失败保持原值。 |


返回值：Bool。成功 True，格式不符或 EOF 为 False；无效词会被消费。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Bool Value False
Do Call Echo ( & "请输入True/False：" )
Var Bool Ok Call TryReadBool ( Value )
Do Call EchoLine ( $ Ok )
Do Call EchoLine ( $ Value )
```

## TryReadChar

用途：尝试读取ASCII 字符并写回引用参数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Destination | Char（引用写回） | 是 | 无，必须显式传入 | 接收结果的已有 Char 变量，必须传变量而非字面量；失败保持原值。 |


返回值：Bool。成功 True，格式不符或 EOF 为 False；无效词会被消费。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Var Char Value Char 0
Do Call Echo ( & "请输入ASCII 字符：" )
Var Bool Ok Call TryReadChar ( Value )
Do Call EchoLine ( $ Ok )
Do Call EchoLine ( $ Value )
```

## InputEOF

用途：检查前一次输入是否遇到 EOF。

参数：
无参数，写空列表 ()。

返回值：Bool。到达 EOF 返回 True；不主动读取。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ Call InputEOF (  ) )
```

## ClearInput

用途：清除输入流的错误和 EOF 状态，不丢弃已有字节。

参数：
无参数，写空列表 ()。

返回值：Bool。返回 False，应忽略。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call ClearInput ()
Do Call EchoLine ( $ Call InputEOF () )
```

## DiscardLine

用途：丢弃当前行剩余内容和换行，常用于数字读取后改读整行。

参数：
无参数，写空列表 ()。

返回值：Bool。返回 False，应忽略；可能等待用户输入换行。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Echo ( & "输入整数并按 Enter：" )
Var Int N Call ReadInt ()
Do Call DiscardLine ()
Do Call Echo ( & "再输入完整一行：" )
Do Call EchoLine ( Call ReadLine () )
```

## GetKey

用途：阻塞读取终端按键，不回显。

参数：
无参数，写空列表 ()。

返回值：Int。Int 字节键码；Windows 扩展键先返回 0/224，下一次读取返回键码。IDE 管道终端可能不支持。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( & "请在系统交互终端按一个键" )
Do Call EchoLine ( $ Call GetKey () )
```

## KeyHit

用途：检查交互终端是否有等待读取的按键。

参数：
无参数，写空列表 ()。

返回值：Bool。存在返回 True；不消费按键，IDE 管道终端不保证可用。

读取示例需要在终端/REPL 输入；不会假设输入已有默认值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call EchoLine ( $ Call KeyHit (  ) )
```
