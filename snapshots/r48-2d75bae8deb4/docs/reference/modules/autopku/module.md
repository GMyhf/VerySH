# autopku/module.verysh

来源：`modules/autopku/module.verysh`。

## Library

AutoPKU：函数式调用课程、公告、作业与本地工作流。后端和登录配置位置由库管理，不需要 exe 路径、PATH、Configure executable 或外部初始化命令。
已有 pku3b 登录配置可自动复用；新用户通过 Login ( 用户名 密码 验证码 ) 登录，验证码不需要时传 & ""。Login 会联网验证；Import、Info、Available、Version、Workflows 不联网。
完整本地示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Do Call EchoLine ( Call From PKU Version () )
Do Call EchoLine ( $ Call From PKU Available () )
```
需要 VerySh 完整 Windows 运行时中的 Python；AutoPKU 包已附带经过校验的内部后端。移动整个运行时目录后仍可使用。

## Info

用途：读取 AutoPKU 的来源、版本、许可证及内部后端说明，不联网。
参数：没有参数，仍写 ()；没有必填项或默认值。
返回值：Map，包含 name、version、upstream、commit、license、pku3b、runtime 等字段，不返回账户或密码。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var Map Info Call From PKU Info ()
Do Call EchoLine ( MapGet Info & "name" )
Do Call EchoLine ( MapGet Info & "version" )
```

## Available

用途：验证随库附带的内部后端文件及 SHA-256，不查询 PATH、不读取 PKU3B_BINARY，也不联网或检查账户。
参数：没有参数，仍写 ()；没有必填项或默认值。
返回值：Bool；完整包应为 True，组件缺失或损坏为 False。无需在代码中指定程序路径；缺失时修复运行时包。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Do Call EchoLine ( $ Call From PKU Available () )
```

## Version

用途：取得库内置的 pku3b 版本，不联网、不登录，不需要路径配置。
参数：没有参数，仍写 ()；没有必填项或默认值。
返回值：String，通常为 pku3b 0.16.1；内部组件缺失或损坏时抛出 Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Do Call EchoLine ( Call From PKU Version () )
Do Call EchoLine ( $ Call From PKU Available () )
```

## Configure

用途：调整当前 Python 工作进程的调用超时。通常可完全省略本函数；不登录、不联网、不创建账号配置。
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Options | Map | 是 | 无，必须显式传入 | 可为空表 Map ()；仅支持 timeout 键。 |
timeout 的值为 Int 或 Double，范围 1—600 秒，初始为 60。只修改提供的设置，空表保持原值。executable 和 config 已从本接口移除，程序及会话文件由库管理；旧代码请删除这两项，并使用 Login。
返回值：Bool，设置成功为 True；未知字段或非法超时抛出 Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Do Call EchoLine ( $ Call From PKU Configure ( Map ( Pair & "timeout" 90 ) ) )
```

## Login

用途：以传入的账号建立本次运行的会话，并通过读取教学网公告列表验证登录。会主动联网，但不会提交作业或选课；不需要外部终端初始化，也不需要任何程序/配置文件路径。
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Username | String | 是 | 无，必须显式传入 | 本人的 PKU IAAA 学号/用户名，非空。 |
| Password | String | 是 | 无，必须显式传入 | 账号密码，非空；建议从你自己的输入界面取得，不要提交到版本库。 |
| Otp | String | 是 | 无，必须显式传入 | 手机令牌；不需要时传 & ""，否则传 6—10 位数字。 |
返回值：Bool；成功为 True。失败抛出 Error，并保留之前可用的会话。未使用真实账户前，下面示例中的占位符需要替换或改成输入变量。
库不把密码放入子进程参数，也不导出登录会话；如果把真实密码写成源码常量，它仍会随源码或产物保存。上游读取库创建的私有临时 TOML；Windows 文件句柄关闭时自动删除。会话缓存也隔离在临时目录，正常退出或 Logout 时清理。异常终止可能保留临时缓存，但 Windows 不保留此密码文件。OTP 通过上游支持的命令行参数传入，不写入错误日志。
完整示例（需真实账号，会联网）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Do Call From PKU Login ( & "YOUR_USERNAME" & "YOUR_PASSWORD" & "" )
Do Call EchoLine ( Call From From PKU Notices List ( False ) )
Do Call From PKU Logout ()
```

## SetOTP

用途：为后续公告、作业、课表查询更新手机令牌，不联网、不修改密码。
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Token | String | 是 | 无，必须显式传入 | 空字符串表示不使用令牌，否则为当前 6—10 位数字。 |
返回值：Bool，接受为 True；格式非法抛出 Error。验证码失效时由实际查询返回 Error，重新传入新验证码即可。
完整示例（仅清空令牌，不联网）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Do Call EchoLine ( $ Call From PKU SetOTP ( & "" ) )
```

## Logout

用途：结束当前工作进程中的 AutoPKU 会话，清理库创建的临时密码文件和会话缓存；不删除用户原有 pku3b 配置，也不执行服务端注销。
参数：没有参数，仍写 ()；没有必填项或默认值。
返回值：Bool，完成为 True；之后受保护的查询需要再次 Login。本地 Version、Info、Workflows 仍可使用。
完整示例（不联网）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Do Call EchoLine ( $ Call From PKU Logout () )
Do Call EchoLine ( Call From PKU Version () )
```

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

课程子库；使用根库 Login 建立的当前会话或已有登录配置。Timetable 返回课表数据，Selected 返回选课结果文本。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var Any Schedule Call From From PKU Courses Timetable ()
Do Call EchoLine ( $ Schedule )
```

## Notices

公告子库；使用 Login 建立的会话或已有登录配置。List ( False ) 列出本学期公告，Show ( Id ) 读取某条公告。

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
