# AutoPKU 包

查到的项目是 [WindGraham/AutoPku](https://github.com/WindGraham/AutoPku)（旧地址 ICUlizhi/AutoPku 已重定向）。它主要发布 AI 工作流文档，实际教学网操作通过 [sshwy/pku3b](https://github.com/sshwy/pku3b) 执行，不是可直接 import 的 Python SDK。

本包固定 AutoPKU 提交 `8ecdff716ddddacd2346394fb96f93e637df8786` 和 pku3b `0.16.1`，均采用 MIT 许可。原始文档、许可证及版本清单在 `interop/autopku/`，VerySh 函数说明注册在 `modules/autopku/*.verysh` 中。

```text
Prefix
Import PKU & "autopku"
Var Map Package Call From PKU Info ()
Var List Documents Call From From PKU Workflows List ()
Var String Guide Call From From PKU Workflows Read ( & "sub-skills/tasks/sync-notices.md" )
```

| 子库 | 函数 |
| --- | --- |
| 根库 | Info、Available、Version、Configure |
| Workflows | List、Read |
| Courses | Timetable、Selected |
| Notices | List、Show |
| Assignments | List、Download、Submit |

`Import` 不会联网或执行工作流。`Workflows.Read` 仅返回 Markdown 文本，不会让 VerySh 自动执行其中的 agent、安装、账户或提交指令。要让 AI 使用这些内容，需要你自己的调用代码。

Windows 完整便携目录附带官方 pku3b x64 命令；Linux x64/macOS ARM64 构建脚本按平台下载，校验固定 SHA-256。也可运行 `python tools/fetch_pku3b.py`。

## Configure 和 config 分别是什么

通常可以跳过 Configure，直接使用随包的 pku3b。`Configure` 是一个 VerySh 函数；它的参数 `Options` 是 Map 配置表。小写 `config` 是这张表中的可选键，值为 **pku3b 登录配置文件的路径**，不是一个叫 Config 的 VerySh 变量，也不是需要你另写的 JSON 文件。

| Map 中的键 | 值类型 | 意义与初始行为 |
| --- | --- | --- |
| `executable` | String | 选择已有的 pku3b.exe / pku3b。未显式设置时查找 PKU3B_BINARY、随包程序和 PATH。 |
| `config` | String | 选择登录配置 TOML 文件；未设置时让 pku3b 使用 PKU3B_CONFIG 或系统默认位置。 |
| `timeout` | Int / Double | 子命令最多等待多少秒，范围 1—600，初始 60。 |

只改超时的完整示例，不需要登录或配置文件：

```text
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var Map Options Map ( Pair & "timeout" 90 )
Var Bool Accepted Call From PKU Configure ( Options )
Do Call EchoLine ( $ Accepted )
# 输出 True；没有登录、联网或创建配置文件。
```

`Map ( Pair & "timeout" 90 )` 就是一张只有一个设置项的表。`Pair` 后面先写键、再写值。多个设置项继续写在同一 Map 列表内，不需要逗号。

Configure 仅修改传入的字段；`Map ()` 保留已有设置，不会重置。传入 `Pair & "config" & ""` 会清除之前的显式配置路径。设置保留在当前 Python 工作进程里，结束运行后不保存。

## 登录文件如何生成

在**系统终端**中运行 pku3b init 并按提示登录，工具会生成 `cfg.toml`。通常不需要你知道默认路径，也不需要手工编写该文件。SDK 桥接不提供交互终端，不能在普通 VerySh 调用里输入密码或验证码。

如果你要明确指定保存位置，在 Windows PowerShell 运行以下命令（两处路径要改成实际位置）：

```powershell
& "D:/Apps/VerySh/runtime/interop/autopku/bin/pku3b.exe" --config "D:/PKU/cfg.toml" init
```

在 VerySh 中选择刚才生成的同一份文件：

```text
Prefix
Import PKU & "autopku"
Do Call From PKU Configure ( Map (
    Pair & "config" & "D:/PKU/cfg.toml"
    Pair & "timeout" 90
) )
```

只有 pku3b 放在自定义位置时才需要再加入 `Pair & "executable" & "D:/Tools/pku3b.exe"`。Linux/macOS 可以使用 `/home/yourname/pku/cfg.toml` 这样的绝对路径。Configure 本身不读取文件、不验证账户，只在后续调用时使用路径；文件不存在或登录失效会从实际查询返回 Error。[固定版本的配置文件读写实现](https://github.com/sshwy/pku3b/blob/13d9963fdc7019a627adbe6a8b11bac687fe675d/src/config.rs)。

## 登录后的查询

```text
Var String Notices Call From From PKU Notices List ( False )
Var String Homework Call From From PKU Assignments List ( False )
Var Any Schedule Call From From PKU Courses Timetable ()
Do Call From From PKU Assignments Download ( & "作业ID" & "downloads" )
# Submit 会进行真实提交，仅在确定提交时主动调用：
# Do Call From From PKU Assignments Submit ( & "作业ID" & "answer.pdf" )
```

课程/公告/作业列表保持 pku3b 的真实文本并去除 ANSI 控制码；课表解析其 `--raw` JSON。失败和超时转换成 VerySh Error。参数直接传给进程，不拼接 shell 命令。

示例 `samples/autopku/main.verysh` 默认只查询本地包、版本和文档；需要登录联网的调用保持为注释。本轮验证没有登录、读取真实账户或提交作业。
