# opengl3d

来源：`lib/opengl3d/documentation.verysh`。

## Library

库 opengl3d。参数列表写在 Call 后的括号中。固定位置参数全部必填，没有省略时的默认值；接口明确说明的 0、空字符串等特殊值是必须传入的值。每个函数的返回类型、引用写回和完整初始化/释放示例见对应帮助。

## GLOpen

用途：创建有深度缓冲的 3D 窗口。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Width | Int | 是 | 无，必须显式传入 | 窗口宽度，像素，正数。 |
| Height | Int | 是 | 无，必须显式传入 | 窗口高度，像素，正数。 |
| Title | String | 是 | 无，必须显式传入 | 窗口标题 String。 |


返回值：Bool。GLPixel 返回 Int RGB 值；GLKey 返回是否按住；GLPoll/GLPresent 返回窗口存活状态，其余通常为 True。

平台：Windows 桌面 OpenGL。必须在创建窗口的线程调用；示例显示 100 毫秒后关闭，GLSave 示例会覆盖当前目录 verysh-help-frame.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 320 240 & "VerySh 3D" )
Do Call GLPoll ()
Do Call GLBeginFrame ( 2105376 )
Do Call GLCamera ( 0.0 0.0 5.0 0.0 0.0 0.0 )
Do Call GLBox ( 0.0 0.0 0.0 1.0 1.0 1.0 16711680 )

Do Call GLPresent ()
Do Call SleepMs ( 100 )
Do Call GLClose ()
```

## GLPoll

用途：处理窗口事件，用户关闭时返回 False。

参数：
无参数，写空列表 ()。

返回值：Bool。GLPixel 返回 Int RGB 值；GLKey 返回是否按住；GLPoll/GLPresent 返回窗口存活状态，其余通常为 True。

平台：Windows 桌面 OpenGL。必须在创建窗口的线程调用；示例显示 100 毫秒后关闭，GLSave 示例会覆盖当前目录 verysh-help-frame.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 320 240 & "VerySh 3D" )
Do Call GLPoll ()
Do Call GLBeginFrame ( 2105376 )
Do Call GLCamera ( 0.0 0.0 5.0 0.0 0.0 0.0 )
Do Call GLBox ( 0.0 0.0 0.0 1.0 1.0 1.0 16711680 )

Do Call GLPresent ()
Do Call SleepMs ( 100 )
Do Call GLClose ()
```

## GLBeginFrame

用途：开始一帧，清屏并设置透视投影。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| RGB | Int | 是 | 无，必须显式传入 | 清屏颜色，Int，十进制的 0xRRGGBB。 |


返回值：Bool。GLPixel 返回 Int RGB 值；GLKey 返回是否按住；GLPoll/GLPresent 返回窗口存活状态，其余通常为 True。

平台：Windows 桌面 OpenGL。必须在创建窗口的线程调用；示例显示 100 毫秒后关闭，GLSave 示例会覆盖当前目录 verysh-help-frame.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 320 240 & "VerySh 3D" )
Do Call GLPoll ()
Do Call GLBeginFrame ( 2105376 )
Do Call GLCamera ( 0.0 0.0 5.0 0.0 0.0 0.0 )
Do Call GLBox ( 0.0 0.0 0.0 1.0 1.0 1.0 16711680 )

Do Call GLPresent ()
Do Call SleepMs ( 100 )
Do Call GLClose ()
```

## GLCamera

用途：设置相机位置、目标和 Y 轴向上方向。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| X | Double | 是 | 无，必须显式传入 | 相机世界坐标 X。 |
| Y | Double | 是 | 无，必须显式传入 | 相机世界坐标 Y。 |
| Z | Double | 是 | 无，必须显式传入 | 相机世界坐标 Z。 |
| TargetX | Double | 是 | 无，必须显式传入 | 目标点世界坐标 X。 |
| TargetY | Double | 是 | 无，必须显式传入 | 目标点世界坐标 Y。 |
| TargetZ | Double | 是 | 无，必须显式传入 | 目标点世界坐标 Z。 |


返回值：Bool。GLPixel 返回 Int RGB 值；GLKey 返回是否按住；GLPoll/GLPresent 返回窗口存活状态，其余通常为 True。

平台：Windows 桌面 OpenGL。必须在创建窗口的线程调用；示例显示 100 毫秒后关闭，GLSave 示例会覆盖当前目录 verysh-help-frame.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 320 240 & "VerySh 3D" )
Do Call GLPoll ()
Do Call GLBeginFrame ( 2105376 )
Do Call GLCamera ( 0.0 0.0 5.0 0.0 0.0 0.0 )
Do Call GLBox ( 0.0 0.0 0.0 1.0 1.0 1.0 16711680 )

Do Call GLPresent ()
Do Call SleepMs ( 100 )
Do Call GLClose ()
```

## GLBox

用途：绘制一个中心在给定世界坐标的长方体。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| X | Double | 是 | 无，必须显式传入 | 中心世界坐标 X。 |
| Y | Double | 是 | 无，必须显式传入 | 中心世界坐标 Y。 |
| Z | Double | 是 | 无，必须显式传入 | 中心世界坐标 Z。 |
| Width | Double | 是 | 无，必须显式传入 | 盒子的宽度，世界单位。 |
| Height | Double | 是 | 无，必须显式传入 | 盒子的高度，世界单位。 |
| Depth | Double | 是 | 无，必须显式传入 | 盒子的深度，世界单位。 |
| RGB | Int | 是 | 无，必须显式传入 | 盒子颜色 Int，0xRRGGBB 的十进制值。 |


返回值：Bool。GLPixel 返回 Int RGB 值；GLKey 返回是否按住；GLPoll/GLPresent 返回窗口存活状态，其余通常为 True。

平台：Windows 桌面 OpenGL。必须在创建窗口的线程调用；示例显示 100 毫秒后关闭，GLSave 示例会覆盖当前目录 verysh-help-frame.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 320 240 & "VerySh 3D" )
Do Call GLPoll ()
Do Call GLBeginFrame ( 2105376 )
Do Call GLCamera ( 0.0 0.0 5.0 0.0 0.0 0.0 )
Do Call GLBox ( 0.0 0.0 0.0 1.0 1.0 1.0 16711680 )

Do Call GLPresent ()
Do Call SleepMs ( 100 )
Do Call GLClose ()
```

## GLPresent

用途：交换前后缓冲，显示刚绘制的画面。

参数：
无参数，写空列表 ()。

返回值：Bool。GLPixel 返回 Int RGB 值；GLKey 返回是否按住；GLPoll/GLPresent 返回窗口存活状态，其余通常为 True。

平台：Windows 桌面 OpenGL。必须在创建窗口的线程调用；示例显示 100 毫秒后关闭，GLSave 示例会覆盖当前目录 verysh-help-frame.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 320 240 & "VerySh 3D" )
Do Call GLPoll ()
Do Call GLBeginFrame ( 2105376 )
Do Call GLCamera ( 0.0 0.0 5.0 0.0 0.0 0.0 )
Do Call GLBox ( 0.0 0.0 0.0 1.0 1.0 1.0 16711680 )

Do Call GLPresent ()
Do Call SleepMs ( 100 )
Do Call GLClose ()
```

## GLKey

用途：查询窗口在前台时某个按键是否按住。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| VirtualKey | Int | 是 | 无，必须显式传入 | Windows 虚拟键码 0—255；27 表示 Esc。 |


返回值：Bool。GLPixel 返回 Int RGB 值；GLKey 返回是否按住；GLPoll/GLPresent 返回窗口存活状态，其余通常为 True。

平台：Windows 桌面 OpenGL。必须在创建窗口的线程调用；示例显示 100 毫秒后关闭，GLSave 示例会覆盖当前目录 verysh-help-frame.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 320 240 & "VerySh 3D" )
Do Call GLPoll ()
Do Call GLBeginFrame ( 2105376 )
Do Call GLCamera ( 0.0 0.0 5.0 0.0 0.0 0.0 )
Do Call GLBox ( 0.0 0.0 0.0 1.0 1.0 1.0 16711680 )
Do Call EchoLine ( $ Call GLKey ( 27 ) )
Do Call GLPresent ()
Do Call SleepMs ( 100 )
Do Call GLClose ()
```

## GLTitle

用途：修改窗口标题。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Title | String | 是 | 无，必须显式传入 | 新的窗口标题文本。 |


返回值：Bool。GLPixel 返回 Int RGB 值；GLKey 返回是否按住；GLPoll/GLPresent 返回窗口存活状态，其余通常为 True。

平台：Windows 桌面 OpenGL。必须在创建窗口的线程调用；示例显示 100 毫秒后关闭，GLSave 示例会覆盖当前目录 verysh-help-frame.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 320 240 & "VerySh 3D" )
Do Call GLPoll ()
Do Call GLBeginFrame ( 2105376 )
Do Call GLCamera ( 0.0 0.0 5.0 0.0 0.0 0.0 )
Do Call GLBox ( 0.0 0.0 0.0 1.0 1.0 1.0 16711680 )
Do Call GLTitle ( & "新标题" )
Do Call GLPresent ()
Do Call SleepMs ( 100 )
Do Call GLClose ()
```

## GLPixel

用途：读取后缓冲的一个 RGB 像素；必须在 GLPresent 前。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| X | Int | 是 | 无，必须显式传入 | 从左上角算起的像素横坐标。 |
| Y | Int | 是 | 无，必须显式传入 | 从左上角算起的像素纵坐标。 |


返回值：Int。GLPixel 返回 Int RGB 值；GLKey 返回是否按住；GLPoll/GLPresent 返回窗口存活状态，其余通常为 True。

平台：Windows 桌面 OpenGL。必须在创建窗口的线程调用；示例显示 100 毫秒后关闭，GLSave 示例会覆盖当前目录 verysh-help-frame.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 320 240 & "VerySh 3D" )
Do Call GLPoll ()
Do Call GLBeginFrame ( 2105376 )
Do Call GLCamera ( 0.0 0.0 5.0 0.0 0.0 0.0 )
Do Call GLBox ( 0.0 0.0 0.0 1.0 1.0 1.0 16711680 )
Do Call EchoLine ( $ Call GLPixel ( 160 120 ) )
Do Call GLPresent ()
Do Call SleepMs ( 100 )
Do Call GLClose ()
```

## GLSave

用途：把当前后缓冲保存为 24 位 BMP；必须在 GLPresent 前。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Path | String | 是 | 无，必须显式传入 | 要写入的 BMP 文件路径，已有文件会覆盖。 |


返回值：Bool。GLPixel 返回 Int RGB 值；GLKey 返回是否按住；GLPoll/GLPresent 返回窗口存活状态，其余通常为 True。

平台：Windows 桌面 OpenGL。必须在创建窗口的线程调用；示例显示 100 毫秒后关闭，GLSave 示例会覆盖当前目录 verysh-help-frame.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 320 240 & "VerySh 3D" )
Do Call GLPoll ()
Do Call GLBeginFrame ( 2105376 )
Do Call GLCamera ( 0.0 0.0 5.0 0.0 0.0 0.0 )
Do Call GLBox ( 0.0 0.0 0.0 1.0 1.0 1.0 16711680 )
Do Call GLSave ( & "verysh-help-frame.bmp" )
Do Call GLPresent ()
Do Call SleepMs ( 100 )
Do Call GLClose ()
```

## GLClose

用途：释放窗口和上下文，可重复调用。

参数：
无参数，写空列表 ()。

返回值：Bool。GLPixel 返回 Int RGB 值；GLKey 返回是否按住；GLPoll/GLPresent 返回窗口存活状态，其余通常为 True。

平台：Windows 桌面 OpenGL。必须在创建窗口的线程调用；示例显示 100 毫秒后关闭，GLSave 示例会覆盖当前目录 verysh-help-frame.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 320 240 & "VerySh 3D" )
Do Call GLPoll ()
Do Call GLBeginFrame ( 2105376 )
Do Call GLCamera ( 0.0 0.0 5.0 0.0 0.0 0.0 )
Do Call GLBox ( 0.0 0.0 0.0 1.0 1.0 1.0 16711680 )

Do Call GLPresent ()
Do Call SleepMs ( 100 )
Do Call GLClose ()
```

## Eeg

用途：库卸载清理，一般不手工调用。

参数：
无参数，写空列表 ()。

返回值：Bool。GLPixel 返回 Int RGB 值；GLKey 返回是否按住；GLPoll/GLPresent 返回窗口存活状态，其余通常为 True。

平台：Windows 桌面 OpenGL。必须在创建窗口的线程调用；示例显示 100 毫秒后关闭，GLSave 示例会覆盖当前目录 verysh-help-frame.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "opengl3d" )
Do Call GLOpen ( 320 240 & "VerySh 3D" )
Do Call GLPoll ()
Do Call GLBeginFrame ( 2105376 )
Do Call GLCamera ( 0.0 0.0 5.0 0.0 0.0 0.0 )
Do Call GLBox ( 0.0 0.0 0.0 1.0 1.0 1.0 16711680 )

Do Call GLPresent ()
Do Call SleepMs ( 100 )
Do Call GLClose ()
Do Call Eeg ()
```
