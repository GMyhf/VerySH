# AutoPKU：只调用函数，不配置程序路径

当前 Windows 完整运行时已经包含 AutoPKU 后端。写 VerySh 程序时，不需要提供 `pku3b.exe` 路径、不需要设置 PATH 或 PKU3B_BINARY，也不需要运行下载脚本。

```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Do Call EchoLine ( Call From PKU Version () )
Do Call EchoLine ( $ Call From PKU Available () )
```

后端相对于库自身定位并校验，和你的源码目录、当前工作目录无关。移动整个 VerySh 便携目录后仍可使用。这里只隐藏并管理依赖位置，底层仍使用随库附带的 pku3b 0.16.1，没有声称将 Rust 实现改成 Python SDK。

## 登录也通过函数完成

如果此前已有 pku3b 账户配置，可直接调用查询函数，库会自动复用；无需知道配置路径。新用户通过 `Login` 登录，不需要到系统终端执行初始化。

```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
# 以下三个值替换为你的账号输入变量。会联网验证登录。
Do Call From PKU Login ( & "YOUR_USERNAME" & "YOUR_PASSWORD" & "" )
Do Call EchoLine ( Call From From PKU Notices List ( False ) )
Do Call From PKU Logout ()
```

`Login ( Username Password Otp )` 的三个参数均为 String；前两项必填且非空，Otp 不需要时明确传 `& ""`，需要时传当前 6—10 位数字。成功返回 True；登录失败抛出 Error，并保留之前可用的会话。它通过读取公告列表验证教学网登录，不执行提交或选课。

密码由库写入私有临时文件供上游读取，不放入子进程参数。Windows 关闭文件句柄时会自动删除密码文件；会话缓存也隔离在临时目录，正常退出或 Logout 时清理。异常终止可能保留临时缓存，但不会保留这个 Windows 密码文件。OTP 通过上游命令行选项传递，不写入错误信息。

库不会将登录会话导出为 DLL/EXE。若你把真实密码写成源码常量，它仍会随源码和产物保存；示例文件只放占位符，实际程序宜从自己的输入界面取得。项目模板将 login.verysh 加入 .gitignore。

验证码过期时，可以更新令牌再查询：

```verysh
Prefix
Import PKU & "autopku"
Do Call From PKU SetOTP ( & "123456" )
# 123456 只是格式示例，实际要传当前有效的验证码。
```

`Logout ()` 清理当前工作进程的会话，不删除用户原有配置，也不执行服务端注销。本进程之后的受保护查询需重新 Login；本地版本与工作流文档仍能访问。

## 函数与子库

| 位置 | 函数 | 是否联网 |
| --- | --- | --- |
| 根库 | Info、Available、Version | 否 |
| 根库 | Login | 是，验证账户并读取公告列表 |
| 根库 | SetOTP、Logout、Configure | 否 |
| Workflows | List、Read | 否，仅返回本地 Markdown 数据 |
| Courses | Timetable、Selected | 是，读取课表/选课结果 |
| Notices | List、Show | 是，读取公告 |
| Assignments | List、Download、Submit | 是；Submit 是实际提交 |

每个函数的参数类型、必填项、默认值、返回值和完整示例注册在 `modules/autopku/*.verysh`，可从 IDE 帮助搜索函数名。

## Configure 现在只管超时

通常不需要 Configure。如需调整等待时间：

```verysh
Prefix
Import PKU & "autopku"
Do Call From PKU Configure ( Map ( Pair & "timeout" 90 ) )
```

Options 是必填 Map，可以写 Map ()。唯一可选键 timeout 的值为 Int/Double，范围 1—600 秒，初始值 60。空表保持当前设置，成功返回 True。旧代码中的 executable/config 项应删除；程序和登录会话位置已经由库管理。

## 交付与实现来源

`dist/VerySh-AutoPKU.zip` 是带 Windows 后端的增量库包；合并到 VerySh 完整运行时即可使用，不再要求下载额外程序或配置路径。本轮直接更新的 Windows 原程序已经完成这些步骤。Python 仍由 VerySh 完整运行时提供；单独复制一个解释器 EXE 不等于复制完整运行时。

[AutoPku](https://github.com/WindGraham/AutoPku) 主要提供工作流文档；实际教学网调用沿用固定版本的 [pku3b](https://github.com/sshwy/pku3b/tree/13d9963fdc7019a627adbe6a8b11bac687fe675d)，均保留 MIT 许可与固定提交信息。导入库不会执行上游 Markdown 中的指令。

本轮验证包括目录搬移、空 PATH、错误 PKU3B_BINARY、组件校验、模拟登录回滚/清理，以及真实 VerySh 的离线版本调用；未使用真实账户、联网查询或提交作业。
