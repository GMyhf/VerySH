# openai.verysh

来源：`modules/openai.verysh`。

## Library

官方 OpenAI Python SDK 2.47.0 桥接，密钥和模型从本地配置读取。
参数：模块命名空间本身没有函数参数。
默认值：导入别名由你选取，不存在隐式别名；下例使用 M。
返回值：Import 是声明，之后用 Call From M 函数 ( 实参 )。
需要可用的 64 位 Python 工作进程。
完整导入示例（只导入，不触发网络或窗口操作）：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "openai.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## Respond

用途：发送一次 Responses 文本请求。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Client | PythonObject | 是 | 无，必须显式传入 | CreateClient 返回的 PythonObject 客户端；用完 Close。 |
| Input | Any | 是 | 无，必须显式传入 | 提问文本 String，或 Responses 消息 List（每项为包含 role、content 的 Map）；不是对象句柄。 |
| Options | Map | 是 | 无，必须显式传入 | Map 配置表，参数本身必填；不设置选项也写 Map ()。内部字段见下表。 |

返回值：String。String，汇总的 output_text；失败抛出带 Python traceback 的 Error。

运行条件：锁定 OpenAI SDK 2.47.0 的 Python 工作进程和网络连接。示例未配置密钥/模型时仅打印提示；配置后会发送真实请求并可能计费。
| 选项键 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| model | String | 否，但必须能从此字段或环境变量取得 | OPENAI_MODEL | 当前账户可用的模型 ID；没有值时抛出 Error。 |
| store | Bool | 否 | False（桥接层设置） | 是否让服务端保存响应。 |
| max_output_tokens | Int | 否 | SDK/API 未显式设置 | 输出 token 上限；本例显式设 64。 |
| previous_response_id | String | 否 | 无 | 使用已有服务端响应继续对话；与权限和 store 设置有关。 |

官方说明：https://developers.openai.com/api/reference/python 与 https://developers.openai.com/api/docs/guides/streaming-responses 。选项以本地锁定 SDK 为准。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import AI & "openai"
Import Sys & "system"
If && Call From Sys HasEnv ( & "OPENAI_API_KEY" ) Call From Sys HasEnv ( & "OPENAI_MODEL" ) (
Var PythonObject Client Call From AI CreateClient ( Map () )
Do Call EchoLine ( Call From AI Respond ( Client & "只回复：你好" Map ( Pair & "max_output_tokens" 64 ) ) )
Do Call From AI Close ( Client )
) ( Do Call EchoLine ( & "请先在启动 IDE 的环境中配置 OPENAI_API_KEY 和 OPENAI_MODEL，再运行此示例。" ) )
```

## StartStream

用途：发送流式 Responses 请求，在本地后台读取增量。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Client | PythonObject | 是 | 无，必须显式传入 | CreateClient 返回的 PythonObject 客户端；用完 Close。 |
| Input | Any | 是 | 无，必须显式传入 | 提问文本 String，或 Responses 消息 List（每项为包含 role、content 的 Map）；不是对象句柄。 |
| Options | Map | 是 | 无，必须显式传入 | Map 配置表，参数本身必填；不设置选项也写 Map ()。内部字段见下表。 |

返回值：PythonObject。PythonObject 流句柄；NextEvent 读取流事件。

运行条件：锁定 OpenAI SDK 2.47.0 的 Python 工作进程和网络连接。示例未配置密钥/模型时仅打印提示；配置后会发送真实请求并可能计费。
| 选项键 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| model | String | 否，但必须能从此字段或环境变量取得 | OPENAI_MODEL | 当前账户可用的模型 ID；没有值时抛出 Error。 |
| store | Bool | 否 | False（桥接层设置） | 是否让服务端保存响应。 |
| max_output_tokens | Int | 否 | SDK/API 未显式设置 | 输出 token 上限；本例显式设 64。 |
| previous_response_id | String | 否 | 无 | 使用已有服务端响应继续对话；与权限和 store 设置有关。 |

官方说明：https://developers.openai.com/api/reference/python 与 https://developers.openai.com/api/docs/guides/streaming-responses 。选项以本地锁定 SDK 为准。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import AI & "openai"
Import Sys & "system"
If && Call From Sys HasEnv ( & "OPENAI_API_KEY" ) Call From Sys HasEnv ( & "OPENAI_MODEL" ) (
Var PythonObject Client Call From AI CreateClient ( Map () )
Var PythonObject Stream Call From AI StartStream ( Client & "只回复：你好" Map ( Pair & "max_output_tokens" 64 ) )
While True (
    Var Any Event Call From AI NextEvent ( Stream 500 )
    If IsNull Event () (
        Var String Kind MapGet Event & "type"
        If Call TextEqual ( @ Kind & "delta" ) ( Do Call Echo ( MapGet Event & "text" ) ) ()
        If Call TextEqual ( @ Kind & "completed" ) ( Break ) ()
        If Call TextEqual ( @ Kind & "error" ) ( Do Call EchoLine ( $ Event ) Break ) ()
        If Call TextEqual ( @ Kind & "closed" ) ( Break ) ()
    )
)
Do Call From AI Close ( Stream )
Do Call From AI Close ( Client )
) ( Do Call EchoLine ( & "请先在启动 IDE 的环境中配置 OPENAI_API_KEY 和 OPENAI_MODEL，再运行此示例。" ) )
```

## CreateClient

用途：创建官方 Python SDK 2.47.0 客户端。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Options | Map | 是 | 无，必须显式传入 | Map 配置表，参数本身必填；不设置选项也写 Map ()。内部字段见下表。 |

返回值：PythonObject。PythonObject 客户端，创建时通常还未发送 Responses 请求。

运行条件：锁定 OpenAI SDK 2.47.0 的 Python 工作进程和网络连接。示例未配置密钥/模型时仅打印提示；配置后会发送真实请求并可能计费。
| 选项键 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| api_key | String | 否，但本地必须有密钥来源 | OPENAI_API_KEY | 显式填写时优先于环境变量；不要写进公开示例或产物。 |
| base_url | String | 否 | 官方 SDK 地址 | 兼容服务的 API 根地址。 |
| timeout | Double | 否 | SDK 2.47.0 的 600 秒 | 单次 HTTP 请求超时秒数。 |
| max_retries | Int | 否 | 2 | 请求失败后的重试次数，0 禁用。 |

官方说明：https://developers.openai.com/api/reference/python 与 https://developers.openai.com/api/docs/guides/streaming-responses 。选项以本地锁定 SDK 为准。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import AI & "openai"
Import Sys & "system"
If && Call From Sys HasEnv ( & "OPENAI_API_KEY" ) Call From Sys HasEnv ( & "OPENAI_MODEL" ) (
Var PythonObject Client Call From AI CreateClient ( Map () )
Do Call EchoLine ( & "客户端已创建" )
Do Call From AI Close ( Client )
) ( Do Call EchoLine ( & "请先在启动 IDE 的环境中配置 OPENAI_API_KEY 和 OPENAI_MODEL，再运行此示例。" ) )
```

## NextEvent

用途：从已启动流中取一条事件。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Stream | PythonObject | 是 | 无，必须显式传入 | StartStream 返回的 PythonObject 流对象，必须与客户端区分。 |
| TimeoutMs | Int | 是 | 无，必须显式传入 | 等待一条本地流事件的毫秒数；参数必填，0 为立即轮询，本例 500。 |

返回值：Any。等待超时返回 Null；否则 Map 的 type 为 delta/completed/error/closed。delta 的 text 为文本增量；error 的 message 为失败说明。

运行条件：锁定 OpenAI SDK 2.47.0 的 Python 工作进程和网络连接。示例未配置密钥/模型时仅打印提示；配置后会发送真实请求并可能计费。

官方说明：https://developers.openai.com/api/reference/python 与 https://developers.openai.com/api/docs/guides/streaming-responses 。选项以本地锁定 SDK 为准。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import AI & "openai"
Import Sys & "system"
If && Call From Sys HasEnv ( & "OPENAI_API_KEY" ) Call From Sys HasEnv ( & "OPENAI_MODEL" ) (
Var PythonObject Client Call From AI CreateClient ( Map () )
Var PythonObject Stream Call From AI StartStream ( Client & "只回复：你好" Map ( Pair & "max_output_tokens" 64 ) )
While True (
    Var Any Event Call From AI NextEvent ( Stream 500 )
    If IsNull Event () (
        Var String Kind MapGet Event & "type"
        If Call TextEqual ( @ Kind & "delta" ) ( Do Call Echo ( MapGet Event & "text" ) ) ()
        If Call TextEqual ( @ Kind & "completed" ) ( Break ) ()
        If Call TextEqual ( @ Kind & "error" ) ( Do Call EchoLine ( $ Event ) Break ) ()
        If Call TextEqual ( @ Kind & "closed" ) ( Break ) ()
    )
)
Do Call From AI Close ( Stream )
Do Call From AI Close ( Client )
) ( Do Call EchoLine ( & "请先在启动 IDE 的环境中配置 OPENAI_API_KEY 和 OPENAI_MODEL，再运行此示例。" ) )
```

## Cancel

用途：取消本地流读取并关闭连接。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Stream | PythonObject | 是 | 无，必须显式传入 | StartStream 返回的 PythonObject 流对象，必须与客户端区分。 |

返回值：Bool。成功为 True，停止本地 HTTP 流；它不是服务端后台响应的取消 API。

运行条件：锁定 OpenAI SDK 2.47.0 的 Python 工作进程和网络连接。示例未配置密钥/模型时仅打印提示；配置后会发送真实请求并可能计费。

官方说明：https://developers.openai.com/api/reference/python 与 https://developers.openai.com/api/docs/guides/streaming-responses 。选项以本地锁定 SDK 为准。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import AI & "openai"
Import Sys & "system"
If && Call From Sys HasEnv ( & "OPENAI_API_KEY" ) Call From Sys HasEnv ( & "OPENAI_MODEL" ) (
Var PythonObject Client Call From AI CreateClient ( Map () )
Var PythonObject Stream Call From AI StartStream ( Client & "只回复：你好" Map ( Pair & "max_output_tokens" 64 ) )
Do Call From AI Cancel ( Stream )
Do Call From AI Close ( Stream )
Do Call From AI Close ( Client )
) ( Do Call EchoLine ( & "请先在启动 IDE 的环境中配置 OPENAI_API_KEY 和 OPENAI_MODEL，再运行此示例。" ) )
```

## Close

用途：显式释放客户端或流对象。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Object | PythonObject | 是 | 无，必须显式传入 | 要释放的客户端或流句柄；释放后不得再次访问。 |

返回值：Bool。成功为 True；同时关闭可关闭对象并释放本地句柄。

运行条件：锁定 OpenAI SDK 2.47.0 的 Python 工作进程和网络连接。示例未配置密钥/模型时仅打印提示；配置后会发送真实请求并可能计费。

官方说明：https://developers.openai.com/api/reference/python 与 https://developers.openai.com/api/docs/guides/streaming-responses 。选项以本地锁定 SDK 为准。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import AI & "openai"
Import Sys & "system"
If && Call From Sys HasEnv ( & "OPENAI_API_KEY" ) Call From Sys HasEnv ( & "OPENAI_MODEL" ) (
Var PythonObject Client Call From AI CreateClient ( Map () )
Do Call EchoLine ( $ Call From AI Close ( Client ) )
) ( Do Call EchoLine ( & "请先在启动 IDE 的环境中配置 OPENAI_API_KEY 和 OPENAI_MODEL，再运行此示例。" ) )
```
