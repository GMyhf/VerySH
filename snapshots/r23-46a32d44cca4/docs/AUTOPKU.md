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

Windows 完整便携目录附带官方 pku3b x64 命令；Linux x64/macOS ARM64 构建脚本按平台下载，校验固定 SHA-256。也可运行 `python tools/fetch_pku3b.py`，或通过 Configure 指定已有命令：

```text
Do Call From PKU Configure ( Map (
    Pair & "executable" & "/path/to/pku3b"
    Pair & "config" & "/path/to/cfg.toml"
    Pair & "timeout" 60
) )
```

首次登录请在系统终端运行 `pku3b init`，或 `pku3b --config /path/to/cfg.toml init`。桥接使用该本地配置，stdin 关闭，因此需要密码或 OTP 交互时会返回 Error；请在系统终端完成登录再运行。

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
