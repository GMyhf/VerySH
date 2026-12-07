# autopku/assignments.verysh

来源：`modules/autopku/assignments.verysh`。

## Library

作业子库；已有登录配置会自动复用；也可先调用根库 Login。List 查询、Download 下载，只有 Submit 进行实际提交。

## List

参数契约：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| AllTerms | Bool | 是 | 无，必须显式传入 | 是否包含历史学期：False 为当前学期，True 为全部学期；必须显式传入。 |

返回类型：String（具体返回内容见下方）。

用途：查询按截止日期排序的作业，会联网。
参数 AllTerms：Bool。False 查询当前学期，True 包含历史学期。
返回：String，实际作业列表文本，ID 从此列表复制。失败时抛出 Error。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Do Call EchoLine ( Call From From PKU Assignments List ( False ) )
```

## Download

参数契约：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Id | String | 是 | 无，必须显式传入 | List 查询结果中真实的公告或作业 ID，非空且不能以 - 开头。 |
| Directory | String | 是 | 无，必须显式传入 | 作业附件的本地接收目录；建议用绝对路径。 |

返回类型：String（具体返回内容见下方）。

用途：把指定作业的说明和附件下载到本地目录，会联网并创建文件。
参数 Id：String，来自 Assignments List 的实际作业 ID。Directory：String，接收下载文件的目录，建议使用绝对路径。
返回：String，pku3b 命令输出；下载失败抛出 Error。

完整交互示例（须先登录；会下载文件）：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "autopku"
Do Call EchoLine ( Call From From M Assignments List ( False ) )
Do Call Echo ( & "输入实际作业 ID：" )
Var String Id Call ReadLine ()
Do Call Echo ( & "输入下载目录：" )
Var String Path Call ReadLine ()
Do Call EchoLine ( Call From From M Assignments Download ( @ Id @ Path ) )
```

## Submit

参数契约：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Id | String | 是 | 无，必须显式传入 | List 查询结果中真实的公告或作业 ID，非空且不能以 - 开头。 |
| File | String | 是 | 无，必须显式传入 | 待实际提交的本地现有文件路径。 |

返回类型：String（具体返回内容见下方）。

用途：将一个本地文件提交给教学网中的指定作业。这是实际提交，不是预览。
参数 Id：String，实际作业 ID。File：String，待提交的现有文件路径，建议使用绝对路径。
返回：String，pku3b 提交结果；文件不存在、ID 无效或提交失败抛出 Error。

完整交互示例（须先登录；会实际提交作业）：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "autopku"
Do Call EchoLine ( Call From From M Assignments List ( False ) )
Do Call Echo ( & "输入实际作业 ID：" )
Var String Id Call ReadLine ()
Do Call Echo ( & "输入待提交文件完整路径：" )
Var String Path Call ReadLine ()
Do Call Echo ( & "将实际提交，输入 YES 确认：" )
Var String Confirm Call ReadLine ()
If Call TextEqual ( @ Confirm & "YES" ) ( Do Call EchoLine ( Call From From M Assignments Submit ( @ Id @ Path ) ) ) ( Do Call EchoLine ( & "已取消" ) )
```
