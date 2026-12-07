# threads

来源：`lib/threads/documentation.verysh`。

## Library

库 threads。参数列表写在 Call 后的括号中。固定位置参数全部必填，没有省略时的默认值；接口明确说明的 0、空字符串等特殊值是必须传入的值。每个函数的返回类型、引用写回和完整初始化/释放示例见对应帮助。

## QueueCreate

用途：创建容量有限的线程安全字符串队列。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Capacity | Int | 是 | 无，必须显式传入 | 最大待取消息数，1—4096。 |


返回值：Int。Int 队列句柄，最后 QueueRelease。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Var Int Queue Call QueueCreate ( 4 )
Do Call EchoLine ( $ Queue )
Do Call QueueRelease ( Queue )
```

## QueuePush

用途：向队列追加一条消息。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Queue | Int | 是 | 无，必须显式传入 | QueueCreate 返回的有效队列句柄。 |
| Text | String | 是 | 无，必须显式传入 | 要复制入队的 String，最多 65536 个 UTF-8 字节。 |


返回值：Bool。成功 True；队列已满或关闭为 False。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Var Int Queue Call QueueCreate ( 4 )
Do Call QueuePush ( Queue & "hello" )
Var String Text & ""
Do Call EchoLine ( $ Call QueuePush ( Queue & "second" ) )
Do Call QueueRelease ( Queue )
```

## QueuePop

用途：从队列取出最早消息。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Queue | Int | 是 | 无，必须显式传入 | 有效队列句柄。 |
| Destination | String（引用写回） | 是 | 无，必须显式传入 | 已有 String 变量，接收取出的消息；超时不修改。 |
| TimeoutMs | Int | 是 | 无，必须显式传入 | 等待毫秒数，0—30000；0 立即轮询。 |


返回值：Bool。取到为 True；超时或关闭且无剩余消息为 False。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Var Int Queue Call QueueCreate ( 4 )
Do Call QueuePush ( Queue & "hello" )
Var String Text & ""
Do Call EchoLine ( $ Call QueuePop ( Queue Text 0 ) )
Do Call EchoLine ( @ Text )
Do Call QueueRelease ( Queue )
```

## QueueClose

用途：拒绝后续入队并唤醒等待者；已排队消息仍可取完。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Queue | Int | 是 | 无，必须显式传入 | 要关闭的队列句柄，关闭后仍需 Release。 |


返回值：Bool。成功 True。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Var Int Queue Call QueueCreate ( 4 )
Do Call QueuePush ( Queue & "hello" )
Var String Text & ""
Do Call QueueClose ( Queue )
Do Call EchoLine ( $ Call QueuePop ( Queue Text 0 ) )
Do Call QueueRelease ( Queue )
```

## QueueRelease

用途：关闭并释放队列。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Queue | Int | 是 | 无，必须显式传入 | 有效队列句柄，释放后不要再访问。 |


返回值：Bool。成功 True。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Var Int Queue Call QueueCreate ( 4 )
Do Call QueuePush ( Queue & "hello" )
Var String Text & ""
Do Call QueueRelease ( Queue )
```

## Eeg

用途：内部清理此库拥有的资源；一般由卸载时自动执行。

参数：
无参数，写空列表 ()。

返回值：Bool。Bool 占位值，应忽略。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Do Call Eeg ()
```

## ThreadStart

用途：在独立运行时中启动脚本函数；捕获对象图复制。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Function | Func | 是 | 无，必须显式传入 | Func，必须接受一个 String 参数；先用 Function 或 Lambda 创建。 |
| Argument | String | 是 | 无，必须显式传入 | 传给工作函数的 String。 |


返回值：Int。Int 任务句柄。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Def String Worker ( String Text ) ( Return + @ Text & "!" )
Var Int Task Call ThreadStart ( Function Worker & "hello" )
Do Call ThreadJoin ( Task -1 )
Do Call EchoLine ( Call ThreadResult ( Task ) )
```

## ThreadJoin

用途：等待工作函数结束。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Task | Int | 是 | 无，必须显式传入 | ThreadStart 返回的句柄。 |
| TimeoutMs | Int | 是 | 无，必须显式传入 | 最大等待毫秒数；-1 一直等到完成，0 立即检查。 |


返回值：Bool。完成 True；超时 False。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Def String Worker ( String Text ) ( Return + @ Text & "!" )
Var Int Task Call ThreadStart ( Function Worker & "hello" )
Do Call EchoLine ( $ Call ThreadJoin ( Task -1 ) )
Do Call EchoLine ( Call ThreadResult ( Task ) )
```

## ThreadStop

用途：请求协作取消；Prefix 执行与 SleepMs 会观察取消。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Task | Int | 是 | 无，必须显式传入 | 要请求停止的任务句柄。 |


返回值：Bool。请求已发出为 True，不保证调用瞬间已停止。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Def String Worker ( String Text ) ( Return + @ Text & "!" )
Var Int Task Call ThreadStart ( Function Worker & "hello" )
Do Call ThreadStop ( Task )
Do Call ThreadJoin ( Task -1 )
Do Call EchoLine ( Call ThreadError ( Task ) )
```

## ThreadResult

用途：读取已完成任务的返回值文本。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Task | Int | 是 | 无，必须显式传入 | 已经 ThreadJoin 完成的任务句柄。 |


返回值：String。String，数值也转为文本；未完成或工作函数抛错会抛出 Error。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Def String Worker ( String Text ) ( Return + @ Text & "!" )
Var Int Task Call ThreadStart ( Function Worker & "hello" )
Do Call ThreadJoin ( Task -1 )
Do Call EchoLine ( Call ThreadResult ( Task ) )
```

## ThreadError

用途：查询已完成任务的错误文本。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Task | Int | 是 | 无，必须显式传入 | 已经结束的任务句柄。 |


返回值：String。String；成功为空字符串，未完成会抛出 Error。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Def String Worker ( String Text ) ( Return + @ Text & "!" )
Var Int Task Call ThreadStart ( Function Worker & "hello" )
Do Call ThreadJoin ( Task -1 )
Do Call EchoLine ( Call ThreadError ( Task ) )
```

## ThreadStopping

用途：检查当前工作线程是否收到取消请求。

参数：
无参数，写空列表 ()。

返回值：Bool。Bool；主线程通常为 False。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Do Call EchoLine ( $ Call ThreadStopping (  ) )
```

## SleepMs

用途：暂停当前线程。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Milliseconds | Int | 是 | 无，必须显式传入 | 等待毫秒数，0—30000；工作线程可被取消唤醒。 |


返回值：Bool。Bool 占位 False，应忽略。

ThreadStart 等线程函数为运行时内置；队列来自 threads 库。须在启动线程前 Load 所需库。REPL 不支持 ThreadStart，请运行完整文件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "threads" )
Do Call SleepMs ( 10 )
Do Call EchoLine ( & "等待结束" )
```
