# glut.verysh

来源：`modules/glut.verysh`。

## Library

freeglut 窗口、事件和脚本回调。
参数：模块命名空间本身没有函数参数。
默认值：导入别名由你选取，不存在隐式别名；下例使用 M。
返回值：Import 是声明，之后用 Call From M 函数 ( 实参 )。
需要匹配本机平台/架构的对应原生绑定。
完整导入示例（只导入，不触发网络或窗口操作）：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "glut.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## Window

用途：创建一个 OpenGL core-profile 窗口，返回窗口编号。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Title | String | 是 | 无，必须显式传入 | 窗口标题，UTF-8 文本。 |
| Width | Int | 是 | 无，必须显式传入 | 客户区宽度，正整数像素。 |
| Height | Int | 是 | 无，必须显式传入 | 客户区高度，正整数像素。 |
| Major | Int | 是 | 无，必须显式传入 | 请求的 OpenGL 主版本；本例 3。 |
| Minor | Int | 是 | 无，必须显式传入 | 请求的 OpenGL 次版本；本例 3，即 3.3。 |

返回值：Int。Window 返回 Int 窗口编号；Poll 在仍有窗口时 True、最后窗口关闭后 False；其余成功为 True。

运行条件：可用的桌面 OpenGL/freeglut，回调和图形操作均在窗口所属线程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import W & "glut"
Var Int Window Call From W Window ( & "VerySh" 320 240 3 3 )
Do Call EchoLine ( $ Window )
Do Call From W Poll ()
Do Call From W Close ( Window )
```

## Poll

用途：处理一批窗口、绘制、键鼠和计时事件，并将回调错误转换为 VerySh Error。

参数：
无参数，仍须传入空列表 ()。

返回值：Bool。仍有窗口为 True、全部关闭为 False。

运行条件：可用的桌面 OpenGL/freeglut，回调和图形操作均在窗口所属线程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import G & "gl"
Import W & "glut"
Var Int Window Call From W Window ( & "VerySh 图形示例" 320 240 3 3 )
Do Call EchoLine ( $ Call From W Poll (  ) )
Do Call From W Close ( Window )
```

## Close

用途：销毁指定窗口和相关图形上下文。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Window | Int | 是 | 无，必须显式传入 | Window 返回的窗口 Int 编号。 |

返回值：Bool。成功为 True；回调失败会从 Poll 抛出 Error。

运行条件：可用的桌面 OpenGL/freeglut，回调和图形操作均在窗口所属线程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import G & "gl"
Import W & "glut"
Var Int Window Call From W Window ( & "VerySh 图形示例" 320 240 3 3 )
Do Call EchoLine ( $ Call From W Close ( Window ) )
```

## UseWindow

用途：选择之后操作的当前窗口。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Window | Int | 是 | 无，必须显式传入 | Window 返回的窗口 Int 编号。 |

返回值：Bool。成功为 True；回调失败会从 Poll 抛出 Error。

运行条件：可用的桌面 OpenGL/freeglut，回调和图形操作均在窗口所属线程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import G & "gl"
Import W & "glut"
Var Int Window Call From W Window ( & "VerySh 图形示例" 320 240 3 3 )
Do Call EchoLine ( $ Call From W UseWindow ( Window ) )
Do Call From W Close ( Window )
```

## OnDraw

用途：注册 OnDraw 回调。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Callback | Func | 是 | 无，必须显式传入 | 脚本函数值 Func；回调在创建窗口的线程中执行，其参数见下文。 |

返回值：Bool。成功为 True；回调失败会从 Poll 抛出 Error。

运行条件：可用的桌面 OpenGL/freeglut，回调和图形操作均在窗口所属线程。
Callback 签名：无参数，返回 Bool，示例返回 True。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import G & "gl"
Import W & "glut"
Var Int Window Call From W Window ( & "VerySh 图形示例" 320 240 3 3 )
Def Bool Callback () ( Return True )
Do Call From W OnDraw ( Function Callback )
Do Call From W Redraw ()
For Int I From 0 To 3 ( Do Call From W Poll () Do Call SleepMs ( 10 ) )
Do Call From W Close ( Window )
```

## OnKey

用途：注册 OnKey 回调。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Callback | Func | 是 | 无，必须显式传入 | 脚本函数值 Func；回调在创建窗口的线程中执行，其参数见下文。 |

返回值：Bool。成功为 True；回调失败会从 Poll 抛出 Error。

运行条件：可用的桌面 OpenGL/freeglut，回调和图形操作均在窗口所属线程。
Callback 签名：Int Key 为按下的字节键码，Int X/Int Y 为鼠标像素位置。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import G & "gl"
Import W & "glut"
Var Int Window Call From W Window ( & "VerySh 图形示例" 320 240 3 3 )
Def Bool Callback ( Int Key Int X Int Y ) ( Return True )
Do Call From W OnKey ( Function Callback )
Do Call From W Redraw ()
For Int I From 0 To 3 ( Do Call From W Poll () Do Call SleepMs ( 10 ) )
Do Call From W Close ( Window )
```

## OnMouse

用途：注册 OnMouse 回调。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Callback | Func | 是 | 无，必须显式传入 | 脚本函数值 Func；回调在创建窗口的线程中执行，其参数见下文。 |

返回值：Bool。成功为 True；回调失败会从 Poll 抛出 Error。

运行条件：可用的桌面 OpenGL/freeglut，回调和图形操作均在窗口所属线程。
Callback 签名：Int Button 为鼠标按钮，Int State 为按下/释放状态，Int X/Int Y 为像素位置。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import G & "gl"
Import W & "glut"
Var Int Window Call From W Window ( & "VerySh 图形示例" 320 240 3 3 )
Def Bool Callback ( Int Button Int State Int X Int Y ) ( Return True )
Do Call From W OnMouse ( Function Callback )
Do Call From W Redraw ()
For Int I From 0 To 3 ( Do Call From W Poll () Do Call SleepMs ( 10 ) )
Do Call From W Close ( Window )
```

## OnResize

用途：注册 OnResize 回调。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Callback | Func | 是 | 无，必须显式传入 | 脚本函数值 Func；回调在创建窗口的线程中执行，其参数见下文。 |

返回值：Bool。成功为 True；回调失败会从 Poll 抛出 Error。

运行条件：可用的桌面 OpenGL/freeglut，回调和图形操作均在窗口所属线程。
Callback 签名：Int Width/Int Height 为新的客户区像素尺寸。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import G & "gl"
Import W & "glut"
Var Int Window Call From W Window ( & "VerySh 图形示例" 320 240 3 3 )
Def Bool Callback ( Int Width Int Height ) ( Return True )
Do Call From W OnResize ( Function Callback )
Do Call From W Redraw ()
For Int I From 0 To 3 ( Do Call From W Poll () Do Call SleepMs ( 10 ) )
Do Call From W Close ( Window )
```

## Timer

用途：注册 Timer 回调。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Milliseconds | Int | 是 | 无，必须显式传入 | 延迟毫秒数，非负整数；需要持续 Poll 才会派发回调。 |
| Callback | Func | 是 | 无，必须显式传入 | 脚本函数值 Func；回调在创建窗口的线程中执行，其参数见下文。 |

返回值：Bool。成功为 True；回调失败会从 Poll 抛出 Error。

运行条件：可用的桌面 OpenGL/freeglut，回调和图形操作均在窗口所属线程。
Callback 签名：无参数，执行一次；必须通过 Poll 派发，非后台工作线程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import G & "gl"
Import W & "glut"
Var Int Window Call From W Window ( & "VerySh 图形示例" 320 240 3 3 )
Def Bool Callback () ( Return True )
Do Call From W Timer ( 0 Function Callback )
Do Call From W Redraw ()
For Int I From 0 To 3 ( Do Call From W Poll () Do Call SleepMs ( 10 ) )
Do Call From W Close ( Window )
```

## Redraw

用途：请求一次绘制回调，不会立即阻塞绘制。

参数：
无参数，仍须传入空列表 ()。

返回值：Bool。成功为 True；回调失败会从 Poll 抛出 Error。

运行条件：可用的桌面 OpenGL/freeglut，回调和图形操作均在窗口所属线程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import G & "gl"
Import W & "glut"
Var Int Window Call From W Window ( & "VerySh 图形示例" 320 240 3 3 )
Do Call EchoLine ( $ Call From W Redraw (  ) )
Do Call From W Close ( Window )
```

## Swap

用途：交换当前窗口双缓冲，显示完成的画面。

参数：
无参数，仍须传入空列表 ()。

返回值：Bool。成功为 True；回调失败会从 Poll 抛出 Error。

运行条件：可用的桌面 OpenGL/freeglut，回调和图形操作均在窗口所属线程。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import G & "gl"
Import W & "glut"
Var Int Window Call From W Window ( & "VerySh 图形示例" 320 240 3 3 )
Do Call EchoLine ( $ Call From W Swap (  ) )
Do Call From W Close ( Window )
```

## LEFT_BUTTON

用途：freeglut 左鼠标按钮。
参数：无，常量不是函数，不写 Call。
默认值/固定值：Int 0。
返回值：读取此名称得到 Int。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "glut.verysh"
Do Call EchoLine ( $ From M LEFT_BUTTON )
```

## DOWN

用途：freeglut 鼠标按钮按下状态。
参数：无，常量不是函数，不写 Call。
默认值/固定值：Int 0。
返回值：读取此名称得到 Int。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "glut.verysh"
Do Call EchoLine ( $ From M DOWN )
```

## UP

用途：freeglut 鼠标按钮释放状态。
参数：无，常量不是函数，不写 Call。
默认值/固定值：Int 1。
返回值：读取此名称得到 Int。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "glut.verysh"
Do Call EchoLine ( $ From M UP )
```
