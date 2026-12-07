# autopku/notices.verysh

来源：`modules/autopku/notices.verysh`。

## Library

公告子库；会连接教学网。已有登录配置会自动复用；也可先调用根库 Login。公告 ID 从 List 返回的实际列表中取得。

## List

参数契约：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| AllTerms | Bool | 是 | 无，必须显式传入 | 是否包含历史学期：False 为当前学期，True 为全部学期；必须显式传入。 |

返回类型：String（具体返回内容见下方）。

用途：查询公告列表，会联网。
参数 AllTerms：Bool。False 只查询当前学期，True 加上历史学期。
返回：String，pku3b 的实际列表文本；不是 Map 或 List 容器。未登录或查询失败时抛出 Error。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var String Notices Call From From PKU Notices List ( False )
Do Call EchoLine ( @ Notices )
```

## Show

参数契约：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Id | String | 是 | 无，必须显式传入 | List 查询结果中真实的公告或作业 ID，非空且不能以 - 开头。 |

返回类型：String（具体返回内容见下方）。

用途：读取指定公告正文，会联网。
参数 Id：String，复制公告列表中实际显示的 ID；不能以 - 开头。
返回：String，公告正文。ID 不存在或读取失败时抛出 Error。

完整示例（须先登录，运行后输入真实公告 ID）：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "autopku"
Do Call EchoLine ( Call From From M Notices List ( False ) )
Do Call Echo ( & "请输入上面列表中的公告 ID：" )
Var String Id Call ReadLine ()
Do Call EchoLine ( Call From From M Notices Show ( @ Id ) )
```
