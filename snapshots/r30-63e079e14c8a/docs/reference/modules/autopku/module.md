# autopku/module.verysh

来源：`modules/autopku/module.verysh`。

## Library

AutoPKU 包：读取随包工作流文档，并通过 pku3b 查询课程、公告和作业。
Import PKU & "autopku" 将这个库命名为 PKU；调用形如 Call From PKU Info ()，子库形如 Call From From PKU Notices List ( False )。
需要可用的 64 位 Python；完整 Python 便携包已附带。Info、Available、Version 和 Workflows 不需要登录。教学网功能需要先在系统终端完成 pku3b init。
Configure 通常可以省略；其 config 选项是登录配置文件的路径，详情见 Configure 帮助。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Do Call EchoLine ( $ Call From PKU Available () )
Do Call EchoLine ( $ Call From PKU Info () )
```

## Info

参数契约：
无参数，仍须传入空列表 ()。

返回类型：Map（具体返回内容见下方）。

用途：读取这个包的来源、固定版本、许可证和子命令版本信息，不联网。
参数：无，写空列表 ()。
返回：Map。含 name、version、upstream、commit、license、pku3b、platforms 等键；pku3b 本身也是 Map。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var Map Package Call From PKU Info ()
Do Call EchoLine ( MapGet Package & "name" )
Do Call EchoLine ( MapGet Package & "version" )
# 输出 autopku 和这个适配包的版本。
```

## Available

参数契约：
无参数，仍须传入空列表 ()。

返回类型：Bool（具体返回内容见下方）。

用途：检查是否能找到 pku3b 可执行文件，不检查教学网登录状态，也不联网。
参数：无，写 ()。
返回：Bool；True 表示找到了程序，False 表示未找到。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var Bool Found Call From PKU Available ()
Do Call EchoLine ( $ Found )
# 随包程序存在时输出 True；未找到时输出 False。
```

## Version

参数契约：
无参数，仍须传入空列表 ()。

返回类型：String（具体返回内容见下方）。

用途：运行本地 pku3b --version，取得工具版本，不联网。
参数：无，写 ()。
返回：String，通常以 pku3b 0.16.1 开头。找不到程序或进程失败时抛出 Error。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
If Call From PKU Available () (
    Do Call EchoLine ( Call From PKU Version () )
) (
    Do Call EchoLine ( & "未找到 pku3b，请安装或配置 executable。" )
)
```

## Configure

参数契约：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Options | Map | 是 | 无，必须显式传入 | 配置 Map，参数本身必填；空表写 Map ()。各可选键、默认值及作用见下方原始说明。 |

返回类型：Bool（具体返回内容见下方）。

用途：调整这个 VerySh 进程的 pku3b 调用选项。它不会创建配置文件、登录账户或保存密码。
参数 Options：一个 Map，也就是由 Pair 键 值 组成的配置表。Options 是参数名称，不是需要创建的文件。

三个可选字段（键名要写成 & "字段名"）：
• executable：String，pku3b.exe / pku3b 的实际路径。不填时依次使用先前设置、PKU3B_BINARY、随包程序、PATH 中的程序。
• config：String，pku3b 登录配置文件 cfg.toml 的路径。不是 JSON，也不是另一份 VerySh 源码。通常不填，让 pku3b 使用 PKU3B_CONFIG 或系统默认位置。
• timeout：Int 或 Double，单次子命令最多等待的秒数，范围 1—600，初始为 60。

返回：Bool，接受配置后为 True。未知字段、路径类型错误、超出范围的 timeout 会抛出 Error。此函数不检查文件是否已经存在；具体调用时才读取。
只更新传入的字段，Map () 保留当前设置，不重置；config / executable 传入空字符串可清除之前的显式路径。设置只在当前 Python 工作进程内有效，重新运行程序后恢复初始值。

最简单的用法：只修改超时，不需要任何配置文件。
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var Map Options Map ( Pair & "timeout" 90 )
Var Bool Accepted Call From PKU Configure ( Options )
Do Call EchoLine ( $ Accepted )
# 输出 True。这里只修改选项，没有登录或联网。
```

config 文件从哪里来？请先在系统终端执行 pku3b init，按提示完成登录，pku3b 会生成 TOML 配置。通常不必知道其默认位置，也不必调用 Configure。
要自己指定位置，下面是在 Windows PowerShell 中运行的示例。把两处路径都换成你的实际位置：
```powershell
& "D:/Apps/VerySh/runtime/interop/autopku/bin/pku3b.exe" --config "D:/PKU/cfg.toml" init
```
完成后，在 VerySh 中使用同一个路径：
```verysh
Prefix
Import PKU & "autopku"
Do Call From PKU Configure ( Map (
    Pair & "config" & "D:/PKU/cfg.toml"
    Pair & "timeout" 90
) )
# 之后显式调用 Courses、Notices 或 Assignments 时会使用这份配置。
```
如果自己的 pku3b 没有放在随包位置，可再加入 Pair & "executable" & "D:/Tools/pku3b.exe"。Windows 路径建议使用 /，减少路径书写困扰。

## Workflows

工作流文档子库；只读取本地 Markdown，不执行文档内的指令。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var List Paths Call From From PKU Workflows List ()
Do Call EchoLine ( $ Paths )
```

## Courses

课程子库；使用 pku3b init 已生成的登录配置。Timetable 返回课表数据，Selected 返回选课结果文本。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var Any Schedule Call From From PKU Courses Timetable ()
Do Call EchoLine ( $ Schedule )
```

## Notices

公告子库；需要先在系统终端登录。List ( False ) 列出本学期公告，Show ( Id ) 读取某条公告。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Do Call EchoLine ( Call From From PKU Notices List ( False ) )
```

## Assignments

作业子库；需要先登录。List 查看作业，Download 下载，Submit 是实际提交。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Do Call EchoLine ( Call From From PKU Assignments List ( False ) )
```
