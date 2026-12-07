# Python 总库与多级库

Python 的 `json` 等标准库已经包含在独立 CPython 中，无需另装。VerySh 现在提供带类型、参数和库内 `Document` 帮助的前缀接口。

```text
Prefix
Do Call Load ( & "io" )
Import Py & "python"
Var Map Data Map ( Pair & "name" & "VerySh" Pair & "value" 42 )
Var String Encoded Call From From Py Json Dumps ( Data )
Var Map Decoded Call From From Py Json Loads ( @ Encoded )
Do Call EchoLine ( @ Encoded )
Do Call EchoLine ( $ MapGet Decoded & "value" )
```

`From Py Json` 选择总库中的 Json 子库；外层 `Call From ... Loads` 调用其函数。更深的选择保持同一个前缀规则：

```text
Call From From From Py Text Regex FindAll ( & "[0-9]+" & "A12 B34" )
```

也可直接导入子库：`Import Json & "python/json"`，随后 `Call From Json Loads ( ... )`。

| 子库 | 内容 |
| --- | --- |
| Basic | ImportModule、GetAttr、Invoke、InvokeMember、SetAttr、Release、Iterate、Next、Await；类型转换、Len、Range、Sum、Sorted、Enumerate、GetItem、Contains |
| Json | Loads、Dumps、DumpsOptions、LoadFile、SaveFile |
| Math | Sqrt、Sin、Cos、Pow、Floor、Ceil、IsFinite |
| Time | Unix、Now、Sleep、Format |
| Path | Join、Exists、IsFile、IsDirectory、Absolute、Name、Parent |
| Files | ReadText、WriteText、AppendText、ListDirectory、MakeDirectory |
| Collections | Unique、Frequencies |
| Random | Integer、Choice、Shuffle、Seed |
| Text | Lower、Upper、Strip、Split、Join、Replace、Equals；包含 Regex 子库 |
| Text → Regex | FindAll、Substitute、IsMatch、Search |
| OpenAI | CreateClient、Respond、StartStream、NextEvent、Cancel、Close |

所有函数的说明都写在各自 `.verysh` 库文件中。参数说明、签名和积木目录从这些模块生成。String 变量传给 String 参数时使用 `@ Name`；需要将其他值转换为字符串时使用 `$ Value`。

## 定义自己的多级库

一个目录的入口为 `module.verysh`（也支持 `index.verysh`）。入口导入子库，并用 Export 公开子库名称：

```text
Prefix
Import Json & "json.verysh"
Import Text & "text"
Document Library & "我的工具总库"
Document Json & "JSON 子库"
Export ( Json Text )
```

相对路径优先从当前模块所在目录查找。未找到的库名再从 `VERYSH_MODULE_DIR` 或运行时旁的 `modules` 目录查找；可以省略 `.verysh` 后缀。未导出的子库和函数仍然不可跨模块访问，同一文件只初始化一次。循环导入会报错。

目录层级与库的公开接口分开控制：把文件放进目录并不会自动公开它，仍需 Import 和 Export。DLL 导出接口仍以函数为单位。

## Python 基础示例

- `samples/python/basics.verysh`：列表、求和、JSON、三级子库、直接 Python 对象调用、迭代器与释放。
- `samples/python/json_files.verysh`：JSON 文件、UTF-8 文本读写；会在运行目录创建 `python-demo.json` 和 `python-demo.txt`。

List、Map 和基础值按值跨 Python 进程传递；复杂对象保持为 PythonObject 句柄，使用后调用 Basic Release。Python 异常及 traceback 转为 VerySh Error，可用 Try/Catch 处理。JSON 中的 `$object` 等键经过协议转义，可以作为普通数据往返。

## OpenAI 示例

在启动 IDE 或解释器前设置环境变量：

```powershell
$env:OPENAI_API_KEY = "你的 API 密钥"
$env:OPENAI_MODEL = "账户可用的模型 ID"
.\dist\portable\runtime\vwtcc.exe .\samples\python\openai_text.verysh
```

CreateClient 支持在 Options Map 显式传入 api_key、base_url、timeout、max_retries；省略 api_key 时读取环境变量。配置由本地 Python 工作进程使用。完整 Python 便携包使用已锁定的 OpenAI SDK 2.47.0；标准便携包需可用的外部 64 位 Python 环境。

- `openai_text.verysh`：通过 Python 总库发送一次文本请求，打印回复并关闭客户端。
- `openai_chat.verysh`：控制台多轮对话，维护 user/assistant 消息列表，输入 `/exit` 结束。
- `openai_stream.verysh`：逐段打印文本，处理完成和错误事件，演示取消及资源关闭。

多轮例子每次传入完整消息历史，配合默认 `store=False`。这是 Responses API 支持的对话方式；本轮示例没有使用服务器保存的响应链。[官方对话状态文档](https://developers.openai.com/api/docs/guides/conversation-state)

流式绑定将 `response.output_text.delta`、完成、失败事件转为 VerySh Map，示例使用 NextEvent 读取。[官方流式响应文档](https://developers.openai.com/api/docs/guides/streaming-responses)

本轮验证通过本机模拟 HTTP 服务完成，没有发送真实 OpenAI 请求或消耗 API 额度。

## 不使用环境变量的 OpenAI 配置

新建项目选择“OpenAI · 本地配置”，编辑 `settings.verysh` 中的 `YOUR_API_KEY` 与 `YOUR_MODEL`，然后运行 main.verysh。完整示例位于 `samples/python/openai_config/`，settings.verysh 已写入该示例的 .gitignore。也可以在你的代码中直接传入：

```text
Import AI & "openai"
Var PythonObject Client Call From AI CreateClient ( Map (
    Pair & "api_key" & "YOUR_API_KEY"
    Pair & "base_url" & "https://api.openai.com/v1"
) )
Var String Reply Call From AI Respond ( Client & "你好" Map ( Pair & "model" & "YOUR_MODEL" ) )
Do Call From AI Close ( Client )
```

显式 api_key 优先于环境变量，这是官方 Python SDK 支持的初始化方式。[官方 Python SDK](https://developers.openai.com/api/reference/python)

## system 环境变量

```text
Import Sys & "system"
Do Call From Sys SetEnv ( & "OPENAI_MODEL" & "YOUR_MODEL" )
Var Any Model Call From Sys GetEnv ( & "OPENAI_MODEL" )
Do Call From Sys UnsetEnv ( & "OPENAI_MODEL" )
```

GetEnv 不存在返回 Null；空字符串仍算已设置。HasEnv 判断存在性。SetEnv/UnsetEnv 修改当前进程及其后续子进程，并同步已有 Python 工作进程，不更改系统永久设置。Platform/Architecture 查询运行平台。参数和文档在 `modules/system.verysh`。
