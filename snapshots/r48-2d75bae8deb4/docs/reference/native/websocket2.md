# websocket2

来源：`lib/websocket2/documentation.verysh`。

## Library

库 websocket2。参数列表写在 Call 后的括号中。固定位置参数全部必填，没有省略时的默认值；接口明确说明的 0、空字符串等特殊值是必须传入的值。每个函数的返回类型、引用写回和完整初始化/释放示例见对应帮助。

## WsListen

用途：创建 IPv4 WebSocket 监听器。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| BindIPv4 | String | 是 | 无，必须显式传入 | 监听地址，示例 127.0.0.1 仅本机；空文本表示所有接口。 |
| Port | Int | 是 | 无，必须显式传入 | 端口 1—65535；本例 32189 必须未占用。 |


返回值：Int。Int 监听器句柄。

示例只在本机监听 32189，启动一个本地客户端线程，发送 hello 并关闭；不会访问公网。若端口已占用，修改示例中的监听端口和 URL。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "websocket2" )
Def Bool Client ( String Url ) (
    Var Int C Call WsConnect ( @ Url 3000 )
    Do Call WsSend ( C & "hello" )
    Var String Reply & ""
    Do Call WsReceive ( C Reply 3000 )
    Do Call WsClose ( C )
    Return True
)
Var Int Server Call WsListen ( & "127.0.0.1" 32189 )
Var Int Task Call ThreadStart ( Function Client & "ws://127.0.0.1:32189/" )
Var Int Peer Call WsAccept ( Server 3000 )
If != Peer 0 (
    Var String Message & ""
    If Call WsReceive ( Peer Message 3000 ) (
        Do Call EchoLine ( @ Message )
        Do Call EchoLine ( $ Call WsAlive ( Peer ) )
        Do Call WsSend ( Peer & "ok" )
    ) ()
    Do Call WsClose ( Peer )
) ()
Do Call ThreadJoin ( Task -1 )
Do Call WsClose ( Server )
```

## WsAccept

用途：等待一个连接完成 WebSocket 握手。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Listener | Int | 是 | 无，必须显式传入 | WsListen 返回的监听器句柄。 |
| TimeoutMs | Int | 是 | 无，必须显式传入 | 等待毫秒数，0—30000；握手至少保留 1000ms。 |


返回值：Int。Int 连接句柄；超时为 0。

示例只在本机监听 32189，启动一个本地客户端线程，发送 hello 并关闭；不会访问公网。若端口已占用，修改示例中的监听端口和 URL。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "websocket2" )
Def Bool Client ( String Url ) (
    Var Int C Call WsConnect ( @ Url 3000 )
    Do Call WsSend ( C & "hello" )
    Var String Reply & ""
    Do Call WsReceive ( C Reply 3000 )
    Do Call WsClose ( C )
    Return True
)
Var Int Server Call WsListen ( & "127.0.0.1" 32189 )
Var Int Task Call ThreadStart ( Function Client & "ws://127.0.0.1:32189/" )
Var Int Peer Call WsAccept ( Server 3000 )
If != Peer 0 (
    Var String Message & ""
    If Call WsReceive ( Peer Message 3000 ) (
        Do Call EchoLine ( @ Message )
        Do Call EchoLine ( $ Call WsAlive ( Peer ) )
        Do Call WsSend ( Peer & "ok" )
    ) ()
    Do Call WsClose ( Peer )
) ()
Do Call ThreadJoin ( Task -1 )
Do Call WsClose ( Server )
```

## WsConnect

用途：建立客户端文本 WebSocket 连接。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Url | String | 是 | 无，必须显式传入 | ws://host:port/path 形式的地址；不支持 wss/TLS。 |
| TimeoutMs | Int | 是 | 无，必须显式传入 | 连接及握手等待毫秒数，0—30000。 |


返回值：Int。Int 连接句柄；失败或超时抛出 Error。

示例只在本机监听 32189，启动一个本地客户端线程，发送 hello 并关闭；不会访问公网。若端口已占用，修改示例中的监听端口和 URL。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "websocket2" )
Def Bool Client ( String Url ) (
    Var Int C Call WsConnect ( @ Url 3000 )
    Do Call WsSend ( C & "hello" )
    Var String Reply & ""
    Do Call WsReceive ( C Reply 3000 )
    Do Call WsClose ( C )
    Return True
)
Var Int Server Call WsListen ( & "127.0.0.1" 32189 )
Var Int Task Call ThreadStart ( Function Client & "ws://127.0.0.1:32189/" )
Var Int Peer Call WsAccept ( Server 3000 )
If != Peer 0 (
    Var String Message & ""
    If Call WsReceive ( Peer Message 3000 ) (
        Do Call EchoLine ( @ Message )
        Do Call EchoLine ( $ Call WsAlive ( Peer ) )
        Do Call WsSend ( Peer & "ok" )
    ) ()
    Do Call WsClose ( Peer )
) ()
Do Call ThreadJoin ( Task -1 )
Do Call WsClose ( Server )
```

## WsSend

用途：发送一条文本 WebSocket 消息。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Connection | Int | 是 | 无，必须显式传入 | 有效的客户端或服务端连接句柄。 |
| Text | String | 是 | 无，必须显式传入 | UTF-8 文本消息，最多 65535 字节。 |


返回值：Bool。成功为 True，超时/断开抛出 Error。

示例只在本机监听 32189，启动一个本地客户端线程，发送 hello 并关闭；不会访问公网。若端口已占用，修改示例中的监听端口和 URL。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "websocket2" )
Def Bool Client ( String Url ) (
    Var Int C Call WsConnect ( @ Url 3000 )
    Do Call WsSend ( C & "hello" )
    Var String Reply & ""
    Do Call WsReceive ( C Reply 3000 )
    Do Call WsClose ( C )
    Return True
)
Var Int Server Call WsListen ( & "127.0.0.1" 32189 )
Var Int Task Call ThreadStart ( Function Client & "ws://127.0.0.1:32189/" )
Var Int Peer Call WsAccept ( Server 3000 )
If != Peer 0 (
    Var String Message & ""
    If Call WsReceive ( Peer Message 3000 ) (
        Do Call EchoLine ( @ Message )
        Do Call EchoLine ( $ Call WsAlive ( Peer ) )
        Do Call WsSend ( Peer & "ok" )
    ) ()
    Do Call WsClose ( Peer )
) ()
Do Call ThreadJoin ( Task -1 )
Do Call WsClose ( Server )
```

## WsReceive

用途：读取一条完整文本消息并处理 ping/pong、分片和关闭帧。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Connection | Int | 是 | 无，必须显式传入 | 有效连接句柄。 |
| Destination | String（引用写回） | 是 | 无，必须显式传入 | 已有 String 变量，收到完整消息后写回；失败保持原值。 |
| TimeoutMs | Int | 是 | 无，必须显式传入 | 等待毫秒数，0—30000，0 立即轮询。 |


返回值：Bool。收到消息为 True；超时/关闭为 False。

示例只在本机监听 32189，启动一个本地客户端线程，发送 hello 并关闭；不会访问公网。若端口已占用，修改示例中的监听端口和 URL。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "websocket2" )
Def Bool Client ( String Url ) (
    Var Int C Call WsConnect ( @ Url 3000 )
    Do Call WsSend ( C & "hello" )
    Var String Reply & ""
    Do Call WsReceive ( C Reply 3000 )
    Do Call WsClose ( C )
    Return True
)
Var Int Server Call WsListen ( & "127.0.0.1" 32189 )
Var Int Task Call ThreadStart ( Function Client & "ws://127.0.0.1:32189/" )
Var Int Peer Call WsAccept ( Server 3000 )
If != Peer 0 (
    Var String Message & ""
    If Call WsReceive ( Peer Message 3000 ) (
        Do Call EchoLine ( @ Message )
        Do Call EchoLine ( $ Call WsAlive ( Peer ) )
        Do Call WsSend ( Peer & "ok" )
    ) ()
    Do Call WsClose ( Peer )
) ()
Do Call ThreadJoin ( Task -1 )
Do Call WsClose ( Server )
```

## WsAlive

用途：检查当前已知连接状态；不会主动收帧。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Connection | Int | 是 | 无，必须显式传入 | 有效连接句柄。 |


返回值：Bool。Bool；需调用 WsReceive 才能及时处理对端关闭。

示例只在本机监听 32189，启动一个本地客户端线程，发送 hello 并关闭；不会访问公网。若端口已占用，修改示例中的监听端口和 URL。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "websocket2" )
Def Bool Client ( String Url ) (
    Var Int C Call WsConnect ( @ Url 3000 )
    Do Call WsSend ( C & "hello" )
    Var String Reply & ""
    Do Call WsReceive ( C Reply 3000 )
    Do Call WsClose ( C )
    Return True
)
Var Int Server Call WsListen ( & "127.0.0.1" 32189 )
Var Int Task Call ThreadStart ( Function Client & "ws://127.0.0.1:32189/" )
Var Int Peer Call WsAccept ( Server 3000 )
If != Peer 0 (
    Var String Message & ""
    If Call WsReceive ( Peer Message 3000 ) (
        Do Call EchoLine ( @ Message )
        Do Call EchoLine ( $ Call WsAlive ( Peer ) )
        Do Call WsSend ( Peer & "ok" )
    ) ()
    Do Call WsClose ( Peer )
) ()
Do Call ThreadJoin ( Task -1 )
Do Call WsClose ( Server )
```

## WsClose

用途：关闭并释放一个套接字句柄。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Handle | Int | 是 | 无，必须显式传入 | 监听器或连接的 Int 句柄；关闭后不要继续使用。 |


返回值：Bool。成功为 True。

示例只在本机监听 32189，启动一个本地客户端线程，发送 hello 并关闭；不会访问公网。若端口已占用，修改示例中的监听端口和 URL。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "websocket2" )
Def Bool Client ( String Url ) (
    Var Int C Call WsConnect ( @ Url 3000 )
    Do Call WsSend ( C & "hello" )
    Var String Reply & ""
    Do Call WsReceive ( C Reply 3000 )
    Do Call WsClose ( C )
    Return True
)
Var Int Server Call WsListen ( & "127.0.0.1" 32189 )
Var Int Task Call ThreadStart ( Function Client & "ws://127.0.0.1:32189/" )
Var Int Peer Call WsAccept ( Server 3000 )
If != Peer 0 (
    Var String Message & ""
    If Call WsReceive ( Peer Message 3000 ) (
        Do Call EchoLine ( @ Message )
        Do Call EchoLine ( $ Call WsAlive ( Peer ) )
        Do Call WsSend ( Peer & "ok" )
    ) ()
    Do Call WsClose ( Peer )
) ()
Do Call ThreadJoin ( Task -1 )
Do Call WsClose ( Server )
```

## Eeg

用途：内部清理所有残留连接；通常由卸载自动执行。

参数：
无参数，写空列表 ()。

返回值：Bool。Bool 占位，应忽略。

示例只在本机监听 32189，启动一个本地客户端线程，发送 hello 并关闭；不会访问公网。若端口已占用，修改示例中的监听端口和 URL。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "websocket2" )
Def Bool Client ( String Url ) (
    Var Int C Call WsConnect ( @ Url 3000 )
    Do Call WsSend ( C & "hello" )
    Var String Reply & ""
    Do Call WsReceive ( C Reply 3000 )
    Do Call WsClose ( C )
    Return True
)
Var Int Server Call WsListen ( & "127.0.0.1" 32189 )
Var Int Task Call ThreadStart ( Function Client & "ws://127.0.0.1:32189/" )
Var Int Peer Call WsAccept ( Server 3000 )
If != Peer 0 (
    Var String Message & ""
    If Call WsReceive ( Peer Message 3000 ) (
        Do Call EchoLine ( @ Message )
        Do Call EchoLine ( $ Call WsAlive ( Peer ) )
        Do Call WsSend ( Peer & "ok" )
    ) ()
    Do Call WsClose ( Peer )
) ()
Do Call ThreadJoin ( Task -1 )
Do Call WsClose ( Server )
Do Call Eeg ()
```
