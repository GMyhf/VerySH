# WebSocket、多线程与 OpenGL

示例使用 Prefix：`Call 函数 ( 实参列表 )`，括号内以空白分隔；接口表中的括号是参数说明。

这三个模块沿用 `Load`、函数注册及 Help/Doc 接口，均可打包进独立 EXE。构建命令为根目录的 `build.ps1`；所有原生库统一在 `cmake/Libraries.cmake` 注册，可用 `-Libraries websocket2` 做定向构建。

## websocket2

底层是 Windows Winsock2，网络协议是 [RFC 6455 WebSocket](https://www.rfc-editor.org/rfc/rfc6455)，可以和其它语言的 WebSocket 实现通信。没有额外的 C++ 模板库依赖。

```text
Prefix
Do Call Load ( & "console" )
Do Call Load ( & "websocket2" )
Var Int Connection Call WsConnect ( & "ws://127.0.0.1:19876/example" 5000 )
Do Call WsSend ( Connection & "hello" )
Var String Reply & ""
If Call WsReceive ( Connection Reply 1000 ) (
    Do Call EchoLine ( @ Reply )
) (
    Do Call EchoLine ( & "no message yet" )
)
Do Call WsClose ( Connection )
```

| 函数 | 参数与结果 |
|---|---|
| WsListen | `(绑定IPv4字符串, 端口) -> Int监听句柄`；空地址监听所有接口 |
| WsAccept | `(监听句柄, 毫秒) -> Int连接句柄`；等待超时返回 0 |
| WsConnect | `(ws://地址, 毫秒) -> Int连接句柄` |
| WsSend | `(连接, String文本) -> Bool`；已知断线/连接重置返回 False |
| WsReceive | `(连接, String引用目标, 毫秒) -> Bool`；收到完整消息才修改目标 |
| WsAlive | `(连接) -> Bool`；反映已处理的状态，需收取数据才能发现远端关闭 |
| WsClose | `(监听或连接句柄) -> Bool`；关闭并释放句柄，再次使用会报错 |

接收超时设为 0 即轮询，超时或正常断线返回 False。网络异常和协议错误提供异常说明。消息边界完整保留，支持分片文本、客户端随机掩码、HTTP Upgrade 校验、ping/pong 和 close；脚本 UTF-8 String 在网络上转换为 UTF-8。消息上限约 64 KiB，发送上限 65535 个 UTF-8 字节；控制帧限制 125 字节。

当前范围是 IPv4 的 `ws://` 文本通信，不提供 `wss://`、二进制帧、压缩、身份认证、自动重连或房间匹配。适合本机及受信任局域网 demo。地址解析使用系统 DNS，解析耗时不受 socket 超时控制。常规超时参数为 0..30000 ms；发送上限 3000 ms；接受连接后的 HTTP 握手至少允许 1000 ms。

连接操作用锁保护，同一连接的收发按调用串行执行。释放句柄后不会复用旧编号。库卸载会关闭遗留连接；脚本提前退出时也执行清理。

实现参考：[Microsoft Winsock](https://learn.microsoft.com/en-us/windows/win32/winsock/getting-started-with-winsock)。

## threads

ThreadStart/Join/Stop/Result 是运行时内置函数；`Call Load ( & "threads" )` 增加线程安全的 String 队列。线程功能用于前缀脚本及其独立 EXE。

```text
Prefix
Do Call Load ( & "console" )
Do Call Load ( & "threads" )
Def String Work ( String QueueNumber ) (
    Do Call QueuePush ( Call IntField ( @ QueueNumber 0 ) & "work complete" )
    Return & "ok"
)
Var Int Inbox Call QueueCreate ( 16 )
Var Int Worker Call ThreadStart ( Function Work $ Inbox )
Var String Message & ""
If Call QueuePop ( Inbox Message 2000 ) (
    Do Call EchoLine ( @ Message )
) ()
Do Call Require ( Call ThreadJoin ( Worker 2000 ) & "worker timeout" )
Do Call EchoLine ( Call ThreadResult ( Worker ) )
Do Call QueueRelease ( Inbox )
```

| 函数 | 行为 |
|---|---|
| ThreadStart(name, argument) | 用一个 String 参数启动 Def，返回 Int 句柄；最多启动 64 个线程/程序 |
| ThreadJoin(handle, timeoutMs) | 完成返回 True，超时 False；-1 表示一直等待 |
| ThreadResult(handle) | 已完成结果转为 String；运行中或任务失败会报错 |
| ThreadError(handle) | 已完成任务的错误文本；成功或协作停止为空字符串 |
| ThreadStop(handle) | 请求停止，前缀执行点及 SleepMs 会响应 |
| ThreadStopping() | 检查当前工作线程是否收到停止请求 |
| SleepMs(ms) | 等待 0..30000 ms，工作线程收到停止请求会提前醒来 |
| QueueCreate(capacity) | 创建容量 1..4096 的队列，返回句柄 |
| QueuePush(queue, text) | 复制字符串；满或已关闭返回 False；每条最多 64 KiB |
| QueuePop(queue, String目标, ms) | 等待 0..30000 ms；没有消息或已关闭且排空时返回 False 并保留目标 |
| QueueClose(queue) | 拒绝新消息，唤醒接收方；已经排队的数据仍可读取 |
| QueueRelease(queue) | 关闭并使句柄失效 |

每个线程有独立参数、变量、调用栈和循环状态。不会复制主线程全局变量；通过参数传递队列/连接的句柄，通过队列交换字符串。函数定义和生成的只读代码共享。Thread 句柄由主线程管理，结束前先 Join，再释放共享队列。

先 Load 全部库，再启动线程；运行中存在工作线程时拒绝 Load 和 RegisterDoc。console、EasyX、系统 UI、OpenGL 和帮助操作留在主线程，运行时会阻止工作线程调用这些现有模块。math、队列和 websocket2 可以在工作线程使用；其它第三方插件需要作者保证线程安全，不应在任务中重新注册函数。

程序结束时会发出停止请求，并等待所有线程退出后再释放机器码与卸载 DLL。停止是协作式的：不强杀线程；插件内的阻塞调用需要自行返回，因而网络/队列循环应采用短超时。停止请求会先留出最多 512 个执行检查点，让轮询 ThreadStopping 的任务自行收尾；持续执行的任务随后在检查点取消。不要依赖任意长度的清理语句一定完成，遗留队列和 socket 由模块最终清理。线程句柄在本次程序结束时统一回收。

## opengl3d

使用系统 opengl32/GLU 的固定管线、透视投影和深度缓冲，不需要安装着色器工具链或额外图形 SDK。是适合小型立体 demo 的基础库。

```text
Prefix
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 800 600 & "VerySh 3D" )
While Call GLPoll () (
    Do Call GLBeginFrame ( 1120304 )
    Do Call GLCamera ( 4 3 6 0 0 0 )
    Do Call GLBox ( 0 0 0 2 2 2 43775 )
    Do Call GLPresent ()
    Do Call SleepMs ( 16 )
)
Do Call GLClose ()
```

GLOpen 创建窗口；GLPoll 处理事件并报告窗口是否继续运行；GLBeginFrame 清屏；GLCamera 设置相机；GLBox 绘制有明暗面的长方体；GLPresent 交换缓冲；GLKey 读取窗口按键；GLTitle 更新标题；GLPixel 在 GLPresent 前读取 RGB 像素；GLSave 在 GLPresent 前保存当前帧 BMP；GLClose 关闭并释放资源。

坐标为 X/Z 地面、Y 向上；颜色是十进制表示的 `0xRRGGBB` 整数。窗口创建、消息、绘图和关闭必须在同一个主线程。窗口初始尺寸为 64..4096。没有材质加载、动画骨骼、模型导入或现代着色器封装；坦克 demo 使用方块组合模型。

接口依据：[Khronos OpenGL 参考](https://registry.khronos.org/OpenGL-Refpages/gl2.1/xhtml/)。

导入模块的线程入口使用 `Function From 模块名 函数名`，并由目标文件 Export 公开。工作线程保持独立状态，以参数和队列传值。
