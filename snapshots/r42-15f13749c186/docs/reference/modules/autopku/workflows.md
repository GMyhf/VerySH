# autopku/workflows.verysh

来源：`modules/autopku/workflows.verysh`。

## Library

AutoPKU 本地工作流文档子库；不登录、不联网、不自动执行 Markdown 中的指令。导入总库后使用 Call From From PKU Workflows 函数 ( 参数 )。

## List

参数契约：
无参数，仍须传入空列表 ()。

返回类型：List（具体返回内容见下方）。

用途：列出随包工作流文档的相对路径。
参数：无，写 ()。
返回：List，每一项是 String，能直接传给 Read。无需登录。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var List Paths Call From From PKU Workflows List ()
ForEach ( Path ) Paths (
    Do Call EchoLine ( $ Path )
)
```

## Read

参数契约：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | Workflows List 返回的随包 Markdown 相对路径，不允许越出包目录。 |

返回类型：String（具体返回内容见下方）。

用途：读取某份随包工作流文档的 Markdown 原文；不会执行文档内容。
参数 Path：String，使用 List 返回的相对路径。
返回：String。路径越出包目录、文件不存在或不是 .md 时抛出 Error。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var String Guide Call From From PKU Workflows Read ( & "sub-skills/tasks/sync-notices.md" )
Do Call EchoLine ( @ Guide )
```
