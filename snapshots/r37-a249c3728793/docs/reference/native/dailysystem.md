# dailysystem

来源：`lib/dailysystem/documentation.verysh`。

## Library

库 dailysystem。参数列表写在 Call 后的括号中。固定位置参数全部必填，没有省略时的默认值；接口明确说明的 0、空字符串等特殊值是必须传入的值。每个函数的返回类型、引用写回和完整初始化/释放示例见对应帮助。

## GetL

用途：获取当前前台窗口中获得键盘焦点的控件。

参数：
无参数，写空列表 ()。

返回值：Long。Long 借用 HWND；可能为 0，不可按对象句柄释放。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Do Call EchoLine ( $ Call GetL (  ) )
```

## Delay

用途：暂停当前线程。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Milliseconds | Int | 是 | 无，必须显式传入 | 暂停的毫秒数，建议非负且较小。 |


返回值：Bool。返回 Bool 占位值，不应作为成功判断。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Do Call Delay ( 10 )
```

## Key

用途：向指定窗口发送键盘按下/释放消息。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Window | Long | 是 | 无，必须显式传入 | 目标窗口 HWND，Long；0 不是有效目标。 |
| Action | Int | 是 | 无，必须显式传入 | 1 为按下，2 为释放。 |
| VirtualKey | Int | 是 | 无，必须显式传入 | Windows 虚拟键码，如 65 表示 A。 |


返回值：Bool。Bool 占位 False；示例会向自己的控制台发送 A 键消息。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Var Long Window Call GetCW ()
If != Window 0 ( Do Call Key ( Window 1 65 ) Do Call Key ( Window 2 65 ) ) ()
```

## Mouse

用途：向指定窗口发送鼠标按钮消息。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Window | Long | 是 | 无，必须显式传入 | 目标窗口 HWND，Long。 |
| Action | Int | 是 | 无，必须显式传入 | 1 左键按下、2 左键释放、3 右键按下、4 右键释放。 |
| X | Int | 是 | 无，必须显式传入 | 客户区横坐标像素。 |
| Y | Int | 是 | 无，必须显式传入 | 客户区纵坐标像素。 |


返回值：Bool。Bool 占位 False；示例仅向自己的控制台发送一组左键消息。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Var Long Window Call GetCW ()
If != Window 0 ( Do Call Mouse ( Window 1 10 10 ) Do Call Mouse ( Window 2 10 10 ) ) ()
```

## System

用途：通过系统 shell 执行一个命令。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Command | String | 是 | 无，必须显式传入 | 完整系统 shell 命令 String；只有你明确传入的命令才会执行。 |


返回值：Bool。Bool 占位 False，不返回 shell 退出码；示例仅打印 VerySh。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Do Call System ( & "echo VerySh" )
```

## KeyD

用途：检测某个按键是否正被按住。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| VirtualKey | Int | 是 | 无，必须显式传入 | Windows 虚拟键码，0—255；27 为 Esc，65 为 A。 |


返回值：Bool。按住为 True，否则 False。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Do Call EchoLine ( $ Call KeyD ( 27 ) )
```

## GetCP

用途：读取当前鼠标的屏幕坐标。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| X | Int（引用写回） | 是 | 无，必须显式传入 | Int 引用输出，屏幕鼠标横坐标像素。 |
| Y | Int（引用写回） | 是 | 无，必须显式传入 | Int 引用输出，屏幕鼠标纵坐标像素。 |


返回值：Bool。Bool 占位 False；实际结果写回 X、Y。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Var Int X 0
Var Int Y 0
Do Call GetCP ( X Y )
Do Call EchoLine ( + $ X + & "," $ Y )
```

## GetWCP

用途：将一个屏幕坐标转换为目标窗口客户区坐标。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Window | Long | 是 | 无，必须显式传入 | 目标 HWND，Long，必须是有效窗口。 |
| X | Int（引用写回） | 是 | 无，必须显式传入 | Int 引用输入/输出，先为屏幕横坐标，随后变为客户区横坐标。 |
| Y | Int（引用写回） | 是 | 无，必须显式传入 | Int 引用输入/输出，先为屏幕纵坐标，随后变为客户区纵坐标。 |


返回值：Bool。Bool 占位 False，转换结果写回 X、Y。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Var Long Window Call GetCW ()
Var Int X 0
Var Int Y 0
Do Call GetCP ( X Y )
If != Window 0 ( Do Call GetWCP ( Window X Y ) Do Call EchoLine ( + $ X + & "," $ Y ) ) ()
```

## SetCP

用途：移动系统鼠标到给定屏幕位置；示例设回原位置。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| X | Int | 是 | 无，必须显式传入 | 目标屏幕横坐标，像素。 |
| Y | Int | 是 | 无，必须显式传入 | 目标屏幕纵坐标，像素。 |


返回值：Bool。Bool 占位值，不保证代表系统成功状态。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Var Int X 0
Var Int Y 0
Do Call GetCP ( X Y )
Do Call SetCP ( X Y )
```

## GetFW

用途：读取当前前台窗口。

参数：
无参数，写空列表 ()。

返回值：Long。Long 借用 HWND，可能为 0。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Do Call EchoLine ( $ Call GetFW (  ) )
```

## GetCW

用途：读取当前进程的控制台窗口。

参数：
无参数，写空列表 ()。

返回值：Long。Long 借用 HWND，GUI/无控制台环境可为 0。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Do Call EchoLine ( $ Call GetCW (  ) )
```

## WindowS

用途：显示或隐藏指定窗口。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Window | Long | 是 | 无，必须显式传入 | 要显示/隐藏的 HWND，Long。 |
| Visible | Int | 是 | 无，必须显式传入 | Int，0 隐藏，非 0 显示。 |


返回值：Bool。Bool 占位值，应忽略。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Var Long Window Call GetCW ()
If != Window 0 ( Do Call WindowS ( Window 1 ) ) ()
```

## Beep

用途：播放一段 Windows 提示音。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Frequency | Int | 是 | 无，必须显式传入 | 提示音频率 Hz，Windows 常用有效范围 37—32767。 |
| Milliseconds | Int | 是 | 无，必须显式传入 | 持续毫秒数，非负整数。 |


返回值：Bool。Bool 占位值，应忽略。

平台：仅 Windows；窗口、键鼠和提示音示例会作用于本地桌面。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "dailysystem" )
Do Call Beep ( 440 100 )
```
