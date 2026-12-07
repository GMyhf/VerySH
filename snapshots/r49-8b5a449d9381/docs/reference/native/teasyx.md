# teasyx

来源：`lib/teasyx/documentation.verysh`。

## Library

库 teasyx。参数列表写在 Call 后的括号中。固定位置参数全部必填，没有省略时的默认值；接口明确说明的 0、空字符串等特殊值是必须传入的值。每个函数的返回类型、引用写回和完整初始化/释放示例见对应帮助。

## initg

用途：创建 EasyX 窗口（旧名称），成功返回 True。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| Height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |


返回值：Bool。旧接口成功返回 True；与 void 包装的 False 约定不同。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ Call initg ( 64 48 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## closeg

用途：关闭 EasyX 会话（closegraph 的旧名称）。

参数：
无参数，写空列表 ()。

返回值：Bool。旧接口成功返回 True；与 void 包装的 False 约定不同。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call closeg (  ) )
```

## colorpoint

用途：设置一个像素颜色（旧名称）。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| X | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| Y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| Color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Bool。旧接口成功返回 True；与 void 包装的 False 约定不同。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call colorpoint ( 10 10 Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## clearcolor

用途：设置清屏颜色（旧名称）。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Bool。旧接口成功返回 True；与 void 包装的 False 约定不同。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call clearcolor ( Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## clearg

用途：清屏（旧名称）。

参数：
无参数，写空列表 ()。

返回值：Bool。旧接口成功返回 True；与 void 包装的 False 约定不同。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call clearg (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## makergbcolor

用途：按红绿蓝分量组合 COLORREF（旧名称）。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Red | Int | 是 | 无，必须显式传入 | 红色分量，0—255。 |
| Green | Int | 是 | 无，必须显式传入 | 绿色分量，0—255。 |
| Blue | Int | 是 | 无，必须显式传入 | 蓝色分量，0—255。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call makergbcolor ( 255 0 0 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## loadimage_resource_ids

用途：读取宿主 EXE 内嵌的图像资源，对整数/字符串资源标识作明确区分。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| image | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |
| typeId | Int | 是 | 无，必须显式传入 | 宿主 EXE 中嵌入的资源类型/名称，整数版接受 Win32 整数资源 ID；普通文件运行环境通常没有这些资源。 |
| nameId | Int | 是 | 无，必须显式传入 | 宿主 EXE 中嵌入的资源类型/名称，整数版接受 Win32 整数资源 ID；普通文件运行环境通常没有这些资源。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| resize | Bool | 是 | 无，必须显式传入 | 是否按照指定宽高缩放来源图像。 |


返回值：Int。Int，EasyX SDK 的真实加载状态码；无效路径/内嵌资源可能失败，不承诺返回对象句柄。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
此接口需要宿主 EXE 中真实存在的资源；示例展示 ID 1 / 名称 DEMO，无嵌入资源时会失败，必须按实际宿主修改，普通图像文件请改用 loadimage。
文件示例会创建/覆盖当前工作目录的 verysh-help-image.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call loadimage_resource_ids ( Image 1 1 64 48 False ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## loadimage_resource_type_id

用途：读取宿主 EXE 内嵌的图像资源，对整数/字符串资源标识作明确区分。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| image | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |
| typeId | Int | 是 | 无，必须显式传入 | 宿主 EXE 中嵌入的资源类型/名称，整数版接受 Win32 整数资源 ID；普通文件运行环境通常没有这些资源。 |
| name | String | 是 | 无，必须显式传入 | 宿主 EXE 中嵌入的资源类型/名称，整数版接受 Win32 整数资源 ID；普通文件运行环境通常没有这些资源。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| resize | Bool | 是 | 无，必须显式传入 | 是否按照指定宽高缩放来源图像。 |


返回值：Int。Int，EasyX SDK 的真实加载状态码；无效路径/内嵌资源可能失败，不承诺返回对象句柄。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
此接口需要宿主 EXE 中真实存在的资源；示例展示 ID 1 / 名称 DEMO，无嵌入资源时会失败，必须按实际宿主修改，普通图像文件请改用 loadimage。
文件示例会创建/覆盖当前工作目录的 verysh-help-image.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call loadimage_resource_type_id ( Image 1 & "DEMO" 64 48 False ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## loadimage_resource_name_id

用途：读取宿主 EXE 内嵌的图像资源，对整数/字符串资源标识作明确区分。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| image | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |
| type | String | 是 | 无，必须显式传入 | 宿主 EXE 中嵌入的资源类型/名称，整数版接受 Win32 整数资源 ID；普通文件运行环境通常没有这些资源。 |
| nameId | Int | 是 | 无，必须显式传入 | 宿主 EXE 中嵌入的资源类型/名称，整数版接受 Win32 整数资源 ID；普通文件运行环境通常没有这些资源。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| resize | Bool | 是 | 无，必须显式传入 | 是否按照指定宽高缩放来源图像。 |


返回值：Int。Int，EasyX SDK 的真实加载状态码；无效路径/内嵌资源可能失败，不承诺返回对象句柄。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
此接口需要宿主 EXE 中真实存在的资源；示例展示 ID 1 / 名称 DEMO，无嵌入资源时会失败，必须按实际宿主修改，普通图像文件请改用 loadimage。
文件示例会创建/覆盖当前工作目录的 verysh-help-image.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call loadimage_resource_name_id ( Image & "BITMAP" 1 64 48 False ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## initgraph

用途：创建 EasyX 窗口并保留控制台。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |


返回值：Long。Long 借用的 Windows HWND/HDC；不要传给 ReleaseObject。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ Call initgraph ( 64 48 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## initgraph_ex

用途：按指定标志创建 EasyX 窗口。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| flags | Int | 是 | 无，必须显式传入 | 窗口创建标志；可用 | 组合 EX_SHOWCONSOLE、EX_NOCLOSE 等。 |


返回值：Long。Long 借用的 Windows HWND/HDC；不要传给 ReleaseObject。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ Call initgraph_ex ( 64 48 EX_SHOWCONSOLE ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## closegraph

用途：释放当前图形会话及对象，再关闭窗口。

参数：
无参数，写空列表 ()。

返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call closegraph (  ) )
```

## cleardevice

用途：用当前背景色清空设备。

参数：
无参数，写空列表 ()。

返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call cleardevice (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## clearcliprgn

用途：清空当前剪裁区域中的内容。

参数：
无参数，写空列表 ()。

返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call clearcliprgn (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setorigin

用途：设置绘图逻辑原点。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setorigin ( 10 10 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setaspectratio

用途：设置横纵坐标缩放比例。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| xasp | Double | 是 | 无，必须显式传入 | 横轴缩放比例，1.0 为原比例。 |
| yasp | Double | 是 | 无，必须显式传入 | 纵轴缩放比例，1.0 为原比例。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setaspectratio ( 1.0 1.0 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setrop2

用途：设置二元绘图模式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| mode | Int | 是 | 无，必须显式传入 | 此函数的枚举模式：R2_COPYPEN 为本例采用的具体常量。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setrop2 ( R2_COPYPEN ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setpolyfillmode

用途：设置多边形填充模式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| mode | Int | 是 | 无，必须显式传入 | 此函数的枚举模式：WINDING 为本例采用的具体常量。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setpolyfillmode ( WINDING ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## graphdefaults

用途：恢复默认绘图状态。

参数：
无参数，写空列表 ()。

返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call graphdefaults (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setlinecolor

用途：设置画笔颜色。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setlinecolor ( Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## settextcolor

用途：设置文字颜色。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call settextcolor ( Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setfillcolor

用途：设置填充颜色。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setfillcolor ( Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setbkcolor

用途：设置背景颜色。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setbkcolor ( Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setbkmode

用途：设置背景模式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| mode | Int | 是 | 无，必须显式传入 | 此函数的枚举模式：OPAQUE 为本例采用的具体常量。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setbkmode ( OPAQUE ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## putpixel

用途：设置指定坐标的像素颜色。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call putpixel ( 10 10 Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## line

用途：绘制线段。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x1 | Int | 是 | 无，必须显式传入 | 线段起点横坐标，像素。 |
| y1 | Int | 是 | 无，必须显式传入 | 线段起点纵坐标，像素。 |
| x2 | Int | 是 | 无，必须显式传入 | 线段终点横坐标，像素。 |
| y2 | Int | 是 | 无，必须显式传入 | 线段终点纵坐标，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call line ( 10 10 120 80 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## BeginBatchDraw

用途：开始批量绘图。

参数：
无参数，写空列表 ()。

返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call BeginBatchDraw (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## FlushBatchDraw

用途：刷新批量绘图缓冲。

参数：
无参数，写空列表 ()。

返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call FlushBatchDraw (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## EndBatchDraw

用途：刷新并结束批量绘图。

参数：
无参数，写空列表 ()。

返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call EndBatchDraw (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setcapture

用途：捕获窗口外的鼠标事件。

参数：
无参数，写空列表 ()。

返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setcapture (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## releasecapture

用途：释放鼠标捕获。

参数：
无参数，写空列表 ()。

返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call releasecapture (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getrop2

用途：读取二元绘图模式。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getrop2 (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getpolyfillmode

用途：读取多边形填充模式。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getpolyfillmode (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getlinecolor

用途：读取画笔颜色。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getlinecolor (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## gettextcolor

用途：读取文字颜色。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call gettextcolor (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getfillcolor

用途：读取填充颜色。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getfillcolor (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getbkcolor

用途：读取背景颜色。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getbkcolor (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getbkmode

用途：读取背景模式。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getbkmode (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getpixel

用途：读取指定坐标的 COLORREF 像素颜色。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getpixel ( 10 10 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getwidth

用途：读取设备宽度。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getwidth (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getheight

用途：读取设备高度。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getheight (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## RGBtoGRAY

用途：将 COLORREF 转为灰度色。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| rgb | Int | 是 | 无，必须显式传入 | Windows COLORREF 输入颜色；不是图像缓冲区的原始 DWORD 布局。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call RGBtoGRAY ( Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## HSLtoRGB

用途：将 HSL 颜色转为 COLORREF。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| H | Double | 是 | 无，必须显式传入 | H 色相，单位为度，0≤H<360；引用参数用于接收结果。 |
| S | Double | 是 | 无，必须显式传入 | S 饱和度，0.0—1.0；引用参数用于接收结果。 |
| L | Double | 是 | 无，必须显式传入 | L 亮度，0.0—1.0。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
颜色范围参考 https://docs.easyx.cn/zh-cn/rgbtohsl 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call HSLtoRGB ( 120.0 0.5 0.5 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## HSVtoRGB

用途：将 HSV 颜色转为 COLORREF。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| H | Double | 是 | 无，必须显式传入 | H 色相，单位为度，0≤H<360；引用参数用于接收结果。 |
| S | Double | 是 | 无，必须显式传入 | S 饱和度，0.0—1.0；引用参数用于接收结果。 |
| V | Double | 是 | 无，必须显式传入 | V 明度，0.0—1.0。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
颜色范围参考 https://docs.easyx.cn/zh-cn/rgbtohsl 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call HSVtoRGB ( 120.0 0.5 0.5 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## textwidth

用途：测量文本所占像素宽度。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| str | String | 是 | 无，必须显式传入 | 需要绘制或测量的文本；_char 版本只接受 Char 单字节。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call textwidth ( & "Hello VerySh" ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## textheight

用途：测量文本所占像素高度。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| str | String | 是 | 无，必须显式传入 | 需要绘制或测量的文本；_char 版本只接受 Char 单字节。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call textheight ( & "Hello VerySh" ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## RGB

用途：将三个 0—255 分量组合为 COLORREF。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| red | Int | 是 | 无，必须显式传入 | 红色分量，0—255。 |
| green | Int | 是 | 无，必须显式传入 | 绿色分量，0—255。 |
| blue | Int | 是 | 无，必须显式传入 | 蓝色分量，0—255。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call RGB ( 255 0 0 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## BGR

用途：交换 COLORREF 的红蓝通道。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call BGR ( Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetRValue

用途：提取 COLORREF 的红通道。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call GetRValue ( Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetGValue

用途：提取 COLORREF 的绿通道。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call GetGValue ( Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetBValue

用途：提取 COLORREF 的蓝通道。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call GetBValue ( Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## rectangle

用途：绘制矩形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call rectangle ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## fillrectangle

用途：填充并描边绘制矩形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call fillrectangle ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## solidrectangle

用途：实体填充绘制矩形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call solidrectangle ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## clearrectangle

用途：清除矩形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call clearrectangle ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## circle

用途：绘制圆。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| radius | Int | 是 | 无，必须显式传入 | 圆半径，像素，非负。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call circle ( 10 10 30 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## fillcircle

用途：填充并描边绘制圆。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| radius | Int | 是 | 无，必须显式传入 | 圆半径，像素，非负。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call fillcircle ( 10 10 30 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## solidcircle

用途：实体填充绘制圆。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| radius | Int | 是 | 无，必须显式传入 | 圆半径，像素，非负。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call solidcircle ( 10 10 30 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## clearcircle

用途：清除圆。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| radius | Int | 是 | 无，必须显式传入 | 圆半径，像素，非负。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call clearcircle ( 10 10 30 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## ellipse

用途：绘制椭圆。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call ellipse ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## fillellipse

用途：填充并描边绘制椭圆。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call fillellipse ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## solidellipse

用途：实体填充绘制椭圆。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call solidellipse ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## clearellipse

用途：清除椭圆。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call clearellipse ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## roundrect

用途：绘制圆角矩形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |
| ellipsewidth | Int | 是 | 无，必须显式传入 | 圆角椭圆宽度，像素。 |
| ellipseheight | Int | 是 | 无，必须显式传入 | 圆角椭圆高度，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call roundrect ( 10 10 180 120 16 16 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## fillroundrect

用途：填充并描边绘制圆角矩形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |
| ellipsewidth | Int | 是 | 无，必须显式传入 | 圆角椭圆宽度，像素。 |
| ellipseheight | Int | 是 | 无，必须显式传入 | 圆角椭圆高度，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call fillroundrect ( 10 10 180 120 16 16 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## solidroundrect

用途：实体填充绘制圆角矩形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |
| ellipsewidth | Int | 是 | 无，必须显式传入 | 圆角椭圆宽度，像素。 |
| ellipseheight | Int | 是 | 无，必须显式传入 | 圆角椭圆高度，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call solidroundrect ( 10 10 180 120 16 16 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## clearroundrect

用途：清除圆角矩形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |
| ellipsewidth | Int | 是 | 无，必须显式传入 | 圆角椭圆宽度，像素。 |
| ellipseheight | Int | 是 | 无，必须显式传入 | 圆角椭圆高度，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call clearroundrect ( 10 10 180 120 16 16 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## pie

用途：绘制扇形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |
| stangle | Double | 是 | 无，必须显式传入 | 起始角度，单位为弧度。 |
| endangle | Double | 是 | 无，必须显式传入 | 终止角度，单位为弧度。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call pie ( 10 10 180 120 0.0 3.14 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## fillpie

用途：填充并描边绘制扇形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |
| stangle | Double | 是 | 无，必须显式传入 | 起始角度，单位为弧度。 |
| endangle | Double | 是 | 无，必须显式传入 | 终止角度，单位为弧度。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call fillpie ( 10 10 180 120 0.0 3.14 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## solidpie

用途：实体填充绘制扇形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |
| stangle | Double | 是 | 无，必须显式传入 | 起始角度，单位为弧度。 |
| endangle | Double | 是 | 无，必须显式传入 | 终止角度，单位为弧度。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call solidpie ( 10 10 180 120 0.0 3.14 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## clearpie

用途：清除扇形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |
| stangle | Double | 是 | 无，必须显式传入 | 起始角度，单位为弧度。 |
| endangle | Double | 是 | 无，必须显式传入 | 终止角度，单位为弧度。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call clearpie ( 10 10 180 120 0.0 3.14 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## arc

用途：绘制椭圆弧。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |
| stangle | Double | 是 | 无，必须显式传入 | 起始角度，单位为弧度。 |
| endangle | Double | 是 | 无，必须显式传入 | 终止角度，单位为弧度。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call arc ( 10 10 180 120 0.0 3.14 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getaspectratio

用途：将当前横纵坐标缩放比例写回 Double 引用。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Double（引用写回） | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 此位置是输出引用，必须传已有变量。 |
| y | Double（引用写回） | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 此位置是输出引用，必须传已有变量。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Double Result0 0.0
Var Double Result1 0.0
Do Call EchoLine ( $ Call getaspectratio ( Result0 Result1 ) )
Do Call EchoLine ( $ Result0 )
Do Call EchoLine ( $ Result1 )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## RGBtoHSL

用途：转换 COLORREF 并将 H、S、L 写回 Double 变量。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |
| h | Double（引用写回） | 是 | 无，必须显式传入 | H 色相，单位为度，0≤H<360；引用参数用于接收结果。 此位置是输出引用，必须传已有变量。 |
| s | Double（引用写回） | 是 | 无，必须显式传入 | S 饱和度，0.0—1.0；引用参数用于接收结果。 此位置是输出引用，必须传已有变量。 |
| component | Double（引用写回） | 是 | 无，必须显式传入 | RGBtoHSL 接收 L 亮度，RGBtoHSV 接收 V 明度，0.0—1.0。 此位置是输出引用，必须传已有变量。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
颜色范围参考 https://docs.easyx.cn/zh-cn/rgbtohsl 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Double Result1 0.0
Var Double Result2 0.0
Var Double Result3 0.0
Do Call EchoLine ( $ Call RGBtoHSL ( Call RGB ( 255 0 0 ) Result1 Result2 Result3 ) )
Do Call EchoLine ( $ Result1 )
Do Call EchoLine ( $ Result2 )
Do Call EchoLine ( $ Result3 )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## RGBtoHSV

用途：转换 COLORREF 并将 H、S、V 写回 Double 变量。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |
| h | Double（引用写回） | 是 | 无，必须显式传入 | H 色相，单位为度，0≤H<360；引用参数用于接收结果。 此位置是输出引用，必须传已有变量。 |
| s | Double（引用写回） | 是 | 无，必须显式传入 | S 饱和度，0.0—1.0；引用参数用于接收结果。 此位置是输出引用，必须传已有变量。 |
| component | Double（引用写回） | 是 | 无，必须显式传入 | RGBtoHSL 接收 L 亮度，RGBtoHSV 接收 V 明度，0.0—1.0。 此位置是输出引用，必须传已有变量。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
颜色范围参考 https://docs.easyx.cn/zh-cn/rgbtohsl 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Double Result1 0.0
Var Double Result2 0.0
Var Double Result3 0.0
Do Call EchoLine ( $ Call RGBtoHSV ( Call RGB ( 255 0 0 ) Result1 Result2 Result3 ) )
Do Call EchoLine ( $ Result1 )
Do Call EchoLine ( $ Result2 )
Do Call EchoLine ( $ Result3 )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## polyline

用途：绘制折线。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call polyline ( Points ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## polyline_ex

用途：绘制折线。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |
| count | Int | 是 | 无，必须显式传入 | 要处理的元素数量，不得大于对应点集/缓冲区长度；贝塞尔点数必须为 3n+1。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call polyline_ex ( Points 4 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## polygon

用途：绘制多边形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call polygon ( Points ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## polygon_ex

用途：绘制多边形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |
| count | Int | 是 | 无，必须显式传入 | 要处理的元素数量，不得大于对应点集/缓冲区长度；贝塞尔点数必须为 3n+1。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call polygon_ex ( Points 4 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## fillpolygon

用途：填充并描边绘制多边形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call fillpolygon ( Points ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## fillpolygon_ex

用途：填充并描边绘制多边形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |
| count | Int | 是 | 无，必须显式传入 | 要处理的元素数量，不得大于对应点集/缓冲区长度；贝塞尔点数必须为 3n+1。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call fillpolygon_ex ( Points 4 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## solidpolygon

用途：实体填充绘制多边形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call solidpolygon ( Points ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## solidpolygon_ex

用途：实体填充绘制多边形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |
| count | Int | 是 | 无，必须显式传入 | 要处理的元素数量，不得大于对应点集/缓冲区长度；贝塞尔点数必须为 3n+1。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call solidpolygon_ex ( Points 4 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## clearpolygon

用途：清除多边形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call clearpolygon ( Points ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## clearpolygon_ex

用途：清除多边形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |
| count | Int | 是 | 无，必须显式传入 | 要处理的元素数量，不得大于对应点集/缓冲区长度；贝塞尔点数必须为 3n+1。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call clearpolygon_ex ( Points 4 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## polybezier

用途：绘制三次贝塞尔曲线。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call polybezier ( Points ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## polybezier_ex

用途：绘制三次贝塞尔曲线。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |
| count | Int | 是 | 无，必须显式传入 | 要处理的元素数量，不得大于对应点集/缓冲区长度；贝塞尔点数必须为 3n+1。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call polybezier_ex ( Points 4 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## floodfill

用途：从种子点执行洪水填充。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| X | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| Y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| Color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call floodfill ( 10 10 Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## floodfill_ex

用途：按明确模式执行洪水填充。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| X | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| Y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| Color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |
| Mode | Int | 是 | 无，必须显式传入 | 此函数的枚举模式：FLOODFILLBORDER 为本例采用的具体常量。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call floodfill_ex ( 10 10 Call RGB ( 255 0 0 ) FLOODFILLBORDER ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## outtextxy

用途：在指定坐标输出文本。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| str | String | 是 | 无，必须显式传入 | 需要绘制或测量的文本；_char 版本只接受 Char 单字节。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call outtextxy ( 10 10 & "Hello VerySh" ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## outtextxy_char

用途：在指定坐标输出 ASCII 字符。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| str | Char | 是 | 无，必须显式传入 | 一个单字节 Char，示例 Char 65 为 ASCII A；不是 String。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call outtextxy_char ( 10 10 Char 65 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## textwidth_char

用途：测量单字节字符的像素宽度。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| str | Char | 是 | 无，必须显式传入 | 一个单字节 Char，示例 Char 65 为 ASCII A；不是 String。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call textwidth_char ( Char 65 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## textheight_char

用途：测量单字节字符的像素高度。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| str | Char | 是 | 无，必须显式传入 | 一个单字节 Char，示例 Char 65 为 ASCII A；不是 String。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call textheight_char ( Char 65 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## drawtext

用途：在矩形内排版并绘制文本。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| text | String | 是 | 无，必须显式传入 | 要在矩形中绘制的文本。 |
| rectHandle | Int | 是 | 无，必须显式传入 | CreateRect 返回的受管理 RECT 句柄；DT_CALCRECT 可修改它。 |
| format | Int | 是 | 无，必须显式传入 | 文字排版标志，可用位运算 | 组合 DT_LEFT、DT_WORDBREAK 等。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Rect Call CreateRect ( 0 0 200 100 )
Do Call EchoLine ( $ Call drawtext ( & "Hello VerySh" Rect DT_LEFT ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## drawtext_char

用途：在矩形内绘制单字节字符。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| value | Char | 是 | 无，必须显式传入 | 一个单字节 Char，示例 Char 65 为 ASCII A；不是 String。 |
| rectHandle | Int | 是 | 无，必须显式传入 | CreateRect 返回的受管理 RECT 句柄；DT_CALCRECT 可修改它。 |
| format | Int | 是 | 无，必须显式传入 | 文字排版标志，可用位运算 | 组合 DT_LEFT、DT_WORDBREAK 等。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Rect Call CreateRect ( 0 0 200 100 )
Do Call EchoLine ( $ Call drawtext_char ( Char 65 Rect DT_LEFT ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## settextstyle

用途：设置字体样式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| fontFace | String | 是 | 无，必须显式传入 | 字体名称 String；宽度参数设 0 可保持字体比例。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
字段单位参考 https://docs.easyx.cn/zh-cn/settextstyle 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call settextstyle ( 48 0 & "Arial" ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## settextstyle_full

用途：设置字体样式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| face | String | 是 | 无，必须显式传入 | 字体名称 String；如 Arial、Consolas。 |
| escapement | Int | 是 | 无，必须显式传入 | 字符串书写方向，单位 0.1 度。 |
| orientation | Int | 是 | 无，必须显式传入 | 单个字符的方向，单位 0.1 度。 |
| weight | Int | 是 | 无，必须显式传入 | 字重，0—1000；0 为默认，400 普通，700 粗体。 |
| italic | Bool | 是 | 无，必须显式传入 | 是否使用斜体。 |
| underline | Bool | 是 | 无，必须显式传入 | 是否使用下划线。 |
| strikeout | Bool | 是 | 无，必须显式传入 | 是否使用删除线。 |
| charset | Int | 是 | 无，必须显式传入 | Windows 字符集编号，通常 DEFAULT_CHARSET。 |
| outprecision | Int | 是 | 无，必须显式传入 | 字体输出精度枚举，0 为系统默认。 |
| clipprecision | Int | 是 | 无，必须显式传入 | 字体剪裁精度枚举，0 为系统默认。 |
| quality | Int | 是 | 无，必须显式传入 | 字体输出质量枚举；ANTIALIASED_QUALITY 表示抗锯齿。 |
| pitchandfamily | Int | 是 | 无，必须显式传入 | 字体字距与字体族标志，0 使用默认。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
字段单位参考 https://docs.easyx.cn/zh-cn/settextstyle 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call settextstyle_full ( 48 0 & "Arial" 0 0 400 False False False DEFAULT_CHARSET 0 0 ANTIALIASED_QUALITY 0 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## settextstyle_font

用途：设置字体样式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| fontHandle | Int | 是 | 无，必须显式传入 | gettextstyle 返回的受管理 LOGFONT 快照。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
字段单位参考 https://docs.easyx.cn/zh-cn/settextstyle 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Font Call gettextstyle ()
Do Call EchoLine ( $ Call settextstyle_font ( Font ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## gettextstyle

用途：读取字体样式。

参数：
无参数，写空列表 ()。

返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
字段单位参考 https://docs.easyx.cn/zh-cn/settextstyle 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call gettextstyle (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getlinestyle

用途：读取线型。

参数：
无参数，写空列表 ()。

返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getlinestyle (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setlinestyle

用途：设置线型。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Style | Int | 是 | 无，必须显式传入 | 画笔样式，常用 PS_SOLID；填充样式函数使用 BS_SOLID 等刷子枚举。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setlinestyle ( PS_SOLID ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setlinestyle_width

用途：设置线型。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Style | Int | 是 | 无，必须显式传入 | 画笔样式，常用 PS_SOLID；填充样式函数使用 BS_SOLID 等刷子枚举。 |
| Thickness | Int | 是 | 无，必须显式传入 | 线宽，像素，通常正整数。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setlinestyle_width ( PS_SOLID 1 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setlinestyle_object

用途：设置线型。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| styleHandle | Int | 是 | 无，必须显式传入 | 对应 getfillstyle / getlinestyle 返回的样式快照句柄。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int LineStyle Call getlinestyle ()
Do Call EchoLine ( $ Call setlinestyle_object ( LineStyle ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setlinestyle_ex

用途：设置线型。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| style | Int | 是 | 无，必须显式传入 | 画笔样式，常用 PS_SOLID；填充样式函数使用 BS_SOLID 等刷子枚举。 |
| thickness | Int | 是 | 无，必须显式传入 | 线宽，像素，通常正整数。 |
| bufferHandle | Int | 是 | 无，必须显式传入 | CreateBuffer 或 GetImageBuffer 返回的 DWORD 缓冲句柄。 |
| count | Int | 是 | 无，必须显式传入 | 要处理的元素数量，不得大于对应点集/缓冲区长度；贝塞尔点数必须为 3n+1。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Buffer Call CreateBuffer ( 8 )
Do Call BufferSet ( Buffer 0 3 )
Do Call BufferSet ( Buffer 1 3 )
Do Call EchoLine ( $ Call setlinestyle_ex ( PS_SOLID 1 Buffer 4 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getfillstyle

用途：读取填充样式。

参数：
无参数，写空列表 ()。

返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getfillstyle (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setfillstyle

用途：设置填充样式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Style | Int | 是 | 无，必须显式传入 | 画笔样式，常用 PS_SOLID；填充样式函数使用 BS_SOLID 等刷子枚举。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setfillstyle ( BS_SOLID ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setfillstyle_hatch

用途：设置填充样式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Style | Int | 是 | 无，必须显式传入 | 画笔样式，常用 PS_SOLID；填充样式函数使用 BS_SOLID 等刷子枚举。 |
| Hatch | Int | 是 | 无，必须显式传入 | 阴影填充图案枚举，如 HS_HORIZONTAL。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setfillstyle_hatch ( BS_HATCHED HS_HORIZONTAL ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setfillstyle_ex

用途：设置填充样式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| style | Int | 是 | 无，必须显式传入 | 画笔样式，常用 PS_SOLID；填充样式函数使用 BS_SOLID 等刷子枚举。 |
| hatch | Int | 是 | 无，必须显式传入 | 阴影填充图案枚举，如 HS_HORIZONTAL。 |
| imageHandle | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call setfillstyle_ex ( BS_SOLID HS_HORIZONTAL Image ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setfillstyle_object

用途：设置填充样式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| styleHandle | Int | 是 | 无，必须显式传入 | 对应 getfillstyle / getlinestyle 返回的样式快照句柄。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int FillStyle Call getfillstyle ()
Do Call EchoLine ( $ Call setfillstyle_object ( FillStyle ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setfillstyle_pattern

用途：设置填充样式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| bufferHandle | Int | 是 | 无，必须显式传入 | CreateBuffer 或 GetImageBuffer 返回的 DWORD 缓冲句柄。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Buffer Call CreateBuffer ( 8 )
Do Call BufferSet ( Buffer 0 3 )
Do Call BufferSet ( Buffer 1 3 )
Do Call EchoLine ( $ Call setfillstyle_pattern ( Buffer ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setcliprgn

用途：选择受管理剪裁区域，0 表示清除。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| regionHandle | Int | 是 | 无，必须显式传入 | 区域创建函数返回的受管理 HRGN 句柄；setcliprgn 另允许 0 表示清空。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Region Call CreateRectRegion ( 0 0 100 100 )
Do Call EchoLine ( $ Call setcliprgn ( Region ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## ImageCreate

用途：创建受管理 IMAGE 图像；返回 Int 句柄。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call ImageCreate ( 64 48 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## ImageCopy

用途：深复制 IMAGE。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| imageHandle | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call ImageCopy ( Image ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## ImageAssign

用途：用来源图像深复制赋值目标图像。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| destination | Int | 是 | 无，必须显式传入 | 目标 IMAGE 句柄。 |
| source | Int | 是 | 无，必须显式传入 | 来源 IMAGE 句柄。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Destination Call ImageCreate ( 64 48 )
Var Int Source Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call ImageAssign ( Destination Source ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## loadimage

用途：从文件读入图像。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| imageHandle | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |
| file | String | 是 | 无，必须显式传入 | 本地图像文件路径；saveimage 会覆盖它，loadimage 读取现有图像。 |


返回值：Int。Int，EasyX SDK 的真实加载状态码；无效路径/内嵌资源可能失败，不承诺返回对象句柄。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
文件示例会创建/覆盖当前工作目录的 verysh-help-image.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call saveimage ( & "verysh-help-image.bmp" 0 )
Do Call EchoLine ( $ Call loadimage ( Image & "verysh-help-image.bmp" ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## loadimage_ex

用途：按指定缩放参数读入图像文件。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| image | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |
| file | String | 是 | 无，必须显式传入 | 本地图像文件路径；saveimage 会覆盖它，loadimage 读取现有图像。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| resize | Bool | 是 | 无，必须显式传入 | 是否按照指定宽高缩放来源图像。 |


返回值：Int。Int，EasyX SDK 的真实加载状态码；无效路径/内嵌资源可能失败，不承诺返回对象句柄。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
文件示例会创建/覆盖当前工作目录的 verysh-help-image.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call saveimage ( & "verysh-help-image.bmp" 0 )
Do Call EchoLine ( $ Call loadimage_ex ( Image & "verysh-help-image.bmp" 64 48 False ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## loadimage_resource

用途：读取宿主内嵌图像资源。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| image | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |
| resourceType | String | 是 | 无，必须显式传入 | 宿主 EXE 中嵌入的资源类型/名称，整数版接受 Win32 整数资源 ID；普通文件运行环境通常没有这些资源。 |
| resourceName | String | 是 | 无，必须显式传入 | 宿主 EXE 中嵌入的资源类型/名称，整数版接受 Win32 整数资源 ID；普通文件运行环境通常没有这些资源。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| resize | Bool | 是 | 无，必须显式传入 | 是否按照指定宽高缩放来源图像。 |


返回值：Int。Int，EasyX SDK 的真实加载状态码；无效路径/内嵌资源可能失败，不承诺返回对象句柄。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
此接口需要宿主 EXE 中真实存在的资源；示例展示 ID 1 / 名称 DEMO，无嵌入资源时会失败，必须按实际宿主修改，普通图像文件请改用 loadimage。
文件示例会创建/覆盖当前工作目录的 verysh-help-image.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call loadimage_resource ( Image & "BITMAP" & "DEMO" 64 48 False ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## saveimage

用途：将图像或屏幕保存到文件。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| file | String | 是 | 无，必须显式传入 | 本地图像文件路径；saveimage 会覆盖它，loadimage 读取现有图像。 |
| imageHandle | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
文件示例会创建/覆盖当前工作目录的 verysh-help-image.bmp。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call saveimage ( & "verysh-help-image.bmp" Image ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getimage

用途：截取当前设备的一块区域到 IMAGE。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| destination | Int | 是 | 无，必须显式传入 | 目标 IMAGE 句柄。 |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Destination Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call getimage ( Destination 10 10 64 48 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## putimage

用途：将 IMAGE 绘制到当前设备。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| imageHandle | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call putimage ( 10 10 Image ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## putimage_rop

用途：按指定光栅操作绘制 IMAGE。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| imageHandle | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |
| rop | Int | 是 | 无，必须显式传入 | 三元光栅操作枚举，如 SRCCOPY。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call putimage_rop ( 10 10 Image SRCCOPY ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## putimage_region

用途：绘制来源 IMAGE 中的指定区域。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| image | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |
| sourceX | Int | 是 | 无，必须显式传入 | 来源图像区域的左侧横坐标，像素。 |
| sourceY | Int | 是 | 无，必须显式传入 | 来源图像区域的顶部纵坐标，像素。 |
| rop | Int | 是 | 无，必须显式传入 | 三元光栅操作枚举，如 SRCCOPY。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call putimage_region ( 10 10 64 48 Image 0 0 SRCCOPY ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## rotateimage

用途：旋转来源图像并写入目标 IMAGE。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| destination | Int | 是 | 无，必须显式传入 | 目标 IMAGE 句柄。 |
| source | Int | 是 | 无，必须显式传入 | 来源 IMAGE 句柄。 |
| radians | Double | 是 | 无，必须显式传入 | 旋转角，单位为弧度。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Destination Call ImageCreate ( 64 48 )
Var Int Source Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call rotateimage ( Destination Source 0.5 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## rotateimage_ex

用途：按背景和采样选项旋转图像。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| destination | Int | 是 | 无，必须显式传入 | 目标 IMAGE 句柄。 |
| source | Int | 是 | 无，必须显式传入 | 来源 IMAGE 句柄。 |
| radians | Double | 是 | 无，必须显式传入 | 旋转角，单位为弧度。 |
| background | Int | 是 | 无，必须显式传入 | 旋转后空白部分的 COLORREF 背景色。 |
| autosize | Bool | 是 | 无，必须显式传入 | 是否自动调整目标图像大小以容纳旋转结果。 |
| highquality | Bool | 是 | 无，必须显式传入 | 是否启用较高质量旋转采样。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Destination Call ImageCreate ( 64 48 )
Var Int Source Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call rotateimage_ex ( Destination Source 0.5 0 True True ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## Resize

用途：调整图像或屏幕尺寸。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| imageHandle | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call Resize ( Image 64 48 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetImageBuffer

用途：取得受管理 DWORD 像素缓冲；不是原始地址。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| imageHandle | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call GetImageBuffer ( Image ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetWorkingImage

用途：取得当前绘图目标的 IMAGE 句柄或屏幕 0。

参数：
无参数，写空列表 ()。

返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call GetWorkingImage (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## SetWorkingImage

用途：切换绘图目标，0 代表屏幕。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| imageHandle | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call SetWorkingImage ( Image ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetImageHDC

用途：取得借用 Windows HDC，不要传给 ReleaseObject。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| imageHandle | Int | 是 | 无，必须显式传入 | ImageCreate 返回的 IMAGE 句柄；仅明确支持屏幕的函数才可传 0。 |


返回值：Long。Long 借用的 Windows HWND/HDC；不要传给 ReleaseObject。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Image Call ImageCreate ( 64 48 )
Do Call EchoLine ( $ Call GetImageHDC ( Image ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## FlushBatchDraw_region

用途：刷新批量绘图中的指定矩形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call FlushBatchDraw_region ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## EndBatchDraw_region

用途：刷新指定矩形并结束批量绘图。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call EndBatchDraw_region ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetHWnd

用途：取得当前图形窗口的借用 HWND。

参数：
无参数，写空列表 ()。

返回值：Long。Long 借用的 Windows HWND/HDC；不要传给 ReleaseObject。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call GetHWnd (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetEasyXVer

用途：取得所链接官方 EasyX 的版本字符串。

参数：
无参数，写空列表 ()。

返回值：String。返回上述查询或计算所得的 String。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call GetEasyXVer (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## InputBox

用途：显示输入对话框，将确认后的文字写回 String 变量。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| output | String（引用写回） | 是 | 无，必须显式传入 | 已有 String 变量，确认后写回输入文字；取消保持原值。 |
| capacity | Int | 是 | 无，必须显式传入 | 可接收的文本缓冲容量，正整数且小于 Int 最大值。 |
| prompt | String | 是 | 无，必须显式传入 | 输入对话框提示文字。 |


返回值：Bool。确认输入为 True 并写回 Output，取消为 False，保留原变量。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var String InputText & ""
Do Call EchoLine ( $ Call InputBox ( InputText 128 & "请输入文本" ) )
Do Call EchoLine ( $ InputText )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## InputBox_ex

用途：显示可指定标题、初值和尺寸的输入对话框。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| output | String（引用写回） | 是 | 无，必须显式传入 | 已有 String 变量，确认后写回输入文字；取消保持原值。 |
| capacity | Int | 是 | 无，必须显式传入 | 可接收的文本缓冲容量，正整数且小于 Int 最大值。 |
| prompt | String | 是 | 无，必须显式传入 | 输入对话框提示文字。 |
| title | String | 是 | 无，必须显式传入 | 输入对话框标题。 |
| initial | String | 是 | 无，必须显式传入 | 输入框初始文字；参数仍然必须显式填写。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| onlyOK | Bool | 是 | 无，必须显式传入 | True 只显示确认按钮，False 允许取消。 |


返回值：Bool。确认输入为 True 并写回 Output，取消为 False，保留原变量。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var String InputText & ""
Do Call EchoLine ( $ Call InputBox_ex ( InputText 128 & "请输入文本" & "VerySh" & "hello" 64 48 False ) )
Do Call EchoLine ( $ InputText )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getmessage

用途：阻塞等到一条事件，返回需要释放的 ExMessage。

参数：
无参数，写空列表 ()。

返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
这是阻塞式示例，运行后请在图形窗口中移动鼠标/按键以产生事件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getmessage (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getmessage_filter

用途：按类型阻塞等待一条事件，返回 ExMessage 句柄。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| filter | Int | 是 | 无，必须显式传入 | 消息类型位掩码，如 EX_MOUSE、EX_KEY；-1 表示全部类型。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
这是阻塞式示例，运行后请在图形窗口中移动鼠标/按键以产生事件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getmessage_filter ( -1 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getmessage_into

用途：阻塞等待一条事件并写入已有 ExMessage。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| messageHandle | Int | 是 | 无，必须显式传入 | CreateMessage 返回的 ExMessage 句柄。 |
| filter | Int | 是 | 无，必须显式传入 | 消息类型位掩码，如 EX_MOUSE、EX_KEY；-1 表示全部类型。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
这是阻塞式示例，运行后请在图形窗口中移动鼠标/按键以产生事件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Message Call CreateMessage ()
Do Call EchoLine ( $ Call getmessage_into ( Message -1 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## peekmessage

用途：非阻塞地把一条消息写入已有 ExMessage 对象。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| messageHandle | Int | 是 | 无，必须显式传入 | CreateMessage 返回的 ExMessage 句柄。 |


返回值：Bool。Bool，取得/存在消息时 True，没有消息 False；非阻塞。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Message Call CreateMessage ()
Do Call EchoLine ( $ Call peekmessage ( Message ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## peekmessage_ex

用途：按类型过滤非阻塞读取消息。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| messageHandle | Int | 是 | 无，必须显式传入 | CreateMessage 返回的 ExMessage 句柄。 |
| filter | Int | 是 | 无，必须显式传入 | 消息类型位掩码，如 EX_MOUSE、EX_KEY；-1 表示全部类型。 |
| remove | Bool | 是 | 无，必须显式传入 | True 读取后移除消息，False 只观察。 |


返回值：Bool。Bool，取得/存在消息时 True，没有消息 False；非阻塞。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Message Call CreateMessage ()
Do Call EchoLine ( $ Call peekmessage_ex ( Message -1 True ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## flushmessage

用途：清空 ExMessage 消息队列。

参数：
无参数，写空列表 ()。

返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call flushmessage (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## flushmessage_filter

用途：按类型清空 ExMessage 队列。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| filter | Int | 是 | 无，必须显式传入 | 消息类型位掩码，如 EX_MOUSE、EX_KEY；-1 表示全部类型。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call flushmessage_filter ( -1 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## ReleaseObject

用途：释放一个受管理对象；不是释放原生 HWND/HDC。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| handle | Int | 是 | 无，必须显式传入 | 有效受管理对象句柄，本例用 RECT；ReleaseObject 不接受借用的 Win32 句柄。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Rect Call CreateRect ( 0 0 200 100 )
Do Call EchoLine ( $ Call ReleaseObject ( Rect ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## CreatePoints

用途：创建受管理 POINT 列表。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| count | Int | 是 | 无，必须显式传入 | 要处理的元素数量，不得大于对应点集/缓冲区长度；贝塞尔点数必须为 3n+1。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call CreatePoints ( 4 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## SetPoint

用途：设置点集中的一个 POINT 坐标。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |
| index | Int | 是 | 无，必须显式传入 | 从 0 开始的点或 DWORD 索引，必须小于对象长度。 |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call SetPoint ( Points 0 10 10 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetPointX

用途：读取点集某个点的 X 坐标。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |
| index | Int | 是 | 无，必须显式传入 | 从 0 开始的点或 DWORD 索引，必须小于对象长度。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call GetPointX ( Points 0 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetPointY

用途：读取点集某个点的 Y 坐标。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |
| index | Int | 是 | 无，必须显式传入 | 从 0 开始的点或 DWORD 索引，必须小于对象长度。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call GetPointY ( Points 0 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## CreateRect

用途：创建受管理 RECT。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call CreateRect ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## CreateMessage

用途：创建空 ExMessage 对象。

参数：
无参数，写空列表 ()。

返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call CreateMessage (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## CreateMouseMessage

用途：创建空 MOUSEMSG 对象。

参数：
无参数，写空列表 ()。

返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call CreateMouseMessage (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## CreateBuffer

用途：创建零初始化 DWORD 缓冲。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| count | Int | 是 | 无，必须显式传入 | 要处理的元素数量，不得大于对应点集/缓冲区长度；贝塞尔点数必须为 3n+1。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call CreateBuffer ( 8 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## BufferSize

用途：读取缓冲的 DWORD 个数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| bufferHandle | Int | 是 | 无，必须显式传入 | CreateBuffer 或 GetImageBuffer 返回的 DWORD 缓冲句柄。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Buffer Call CreateBuffer ( 8 )
Do Call BufferSet ( Buffer 0 3 )
Do Call BufferSet ( Buffer 1 3 )
Do Call EchoLine ( $ Call BufferSize ( Buffer ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## BufferGet

用途：读取缓冲中一个原始 32 位 DWORD。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| bufferHandle | Int | 是 | 无，必须显式传入 | CreateBuffer 或 GetImageBuffer 返回的 DWORD 缓冲句柄。 |
| index | Int | 是 | 无，必须显式传入 | 从 0 开始的点或 DWORD 索引，必须小于对象长度。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Buffer Call CreateBuffer ( 8 )
Do Call BufferSet ( Buffer 0 3 )
Do Call BufferSet ( Buffer 1 3 )
Do Call EchoLine ( $ Call BufferGet ( Buffer 0 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## BufferSet

用途：写入缓冲中一个原始 DWORD。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| bufferHandle | Int | 是 | 无，必须显式传入 | CreateBuffer 或 GetImageBuffer 返回的 DWORD 缓冲句柄。 |
| index | Int | 是 | 无，必须显式传入 | 从 0 开始的点或 DWORD 索引，必须小于对象长度。 |
| value | Int | 是 | 无，必须显式传入 | 写入的整数值；缓冲区使用 32 位 DWORD，字段接口需符合对应字段范围。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Buffer Call CreateBuffer ( 8 )
Do Call BufferSet ( Buffer 0 3 )
Do Call BufferSet ( Buffer 1 3 )
Do Call EchoLine ( $ Call BufferSet ( Buffer 0 1 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetObjectInt

用途：读取受管理对象的一个整数属性。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| handle | Int | 是 | 无，必须显式传入 | 有效受管理对象句柄，本例用 RECT；ReleaseObject 不接受借用的 Win32 句柄。 |
| field | String | 是 | 无，必须显式传入 | 对象字段名 String：RECT 的 left/top/right/bottom；字体和样式支持其对应字段；消息/图像字段只读。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Rect Call CreateRect ( 0 0 200 100 )
Do Call EchoLine ( $ Call GetObjectInt ( Rect & "left" ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## SetObjectInt

用途：修改 RECT、字体或样式快照的整数属性；消息和图像尺寸字段只读。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| handle | Int | 是 | 无，必须显式传入 | 有效受管理对象句柄，本例用 RECT；ReleaseObject 不接受借用的 Win32 句柄。 |
| field | String | 是 | 无，必须显式传入 | 对象字段名 String：RECT 的 left/top/right/bottom；字体和样式支持其对应字段；消息/图像字段只读。 |
| value | Int | 是 | 无，必须显式传入 | 写入的整数值；缓冲区使用 32 位 DWORD，字段接口需符合对应字段范围。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Rect Call CreateRect ( 0 0 200 100 )
Do Call EchoLine ( $ Call SetObjectInt ( Rect & "left" 1 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetFontFace

用途：读取字体快照中的字体名称。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| fontHandle | Int | 是 | 无，必须显式传入 | gettextstyle 返回的受管理 LOGFONT 快照。 |


返回值：String。返回上述查询或计算所得的 String。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Font Call gettextstyle ()
Do Call EchoLine ( $ Call GetFontFace ( Font ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## SetFontFace

用途：修改字体快照名称，应用时再调用 settextstyle_font。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| fontHandle | Int | 是 | 无，必须显式传入 | gettextstyle 返回的受管理 LOGFONT 快照。 |
| name | String | 是 | 无，必须显式传入 | LegacyFillStyle 的宏名称，例如 CROSS_FILL 或 DOT3_FILL。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Font Call gettextstyle ()
Do Call EchoLine ( $ Call SetFontFace ( Font & "CROSS_FILL" ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## LineStyleBuffer

用途：复制样式中的自定义虚线 DWORD 数组，返回受管理缓冲句柄。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| styleHandle | Int | 是 | 无，必须显式传入 | 对应 getfillstyle / getlinestyle 返回的样式快照句柄。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int LineStyle Call getlinestyle ()
Do Call EchoLine ( $ Call LineStyleBuffer ( LineStyle ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## LineStyleSetPattern

用途：替换线型快照中的虚线模式；再用 setlinestyle_object 应用。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| styleHandle | Int | 是 | 无，必须显式传入 | 对应 getfillstyle / getlinestyle 返回的样式快照句柄。 |
| bufferHandle | Int | 是 | 无，必须显式传入 | CreateBuffer 或 GetImageBuffer 返回的 DWORD 缓冲句柄。 |
| count | Int | 是 | 无，必须显式传入 | 要处理的元素数量，不得大于对应点集/缓冲区长度；贝塞尔点数必须为 3n+1。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int LineStyle Call getlinestyle ()
Var Int Buffer Call CreateBuffer ( 8 )
Do Call BufferSet ( Buffer 0 3 )
Do Call BufferSet ( Buffer 1 3 )
Do Call EchoLine ( $ Call LineStyleSetPattern ( LineStyle Buffer 4 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## FillStyleImage

用途：复制填充快照中的图案 IMAGE，没有图案时返回 0。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| styleHandle | Int | 是 | 无，必须显式传入 | 对应 getfillstyle / getlinestyle 返回的样式快照句柄。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int FillStyle Call getfillstyle ()
Do Call EchoLine ( $ Call FillStyleImage ( FillStyle ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## CreateRectRegion

用途：创建矩形 GDI 区域。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call CreateRectRegion ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## CreateEllipseRegion

用途：创建椭圆 GDI 区域。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call CreateEllipseRegion ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## CreatePolygonRegion

用途：根据点集创建多边形 GDI 区域。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |
| fillMode | Int | 是 | 无，必须显式传入 | 多边形填充规则，ALTERNATE 或 WINDING。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call CreatePolygonRegion ( Points WINDING ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## CombineRegion

用途：组合两个区域并写入目标区域。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| destination | Int | 是 | 无，必须显式传入 | 目标 GDI 区域句柄。 |
| source1 | Int | 是 | 无，必须显式传入 | 参与组合的来源区域句柄，必须由区域创建函数返回。 |
| source2 | Int | 是 | 无，必须显式传入 | 参与组合的来源区域句柄，必须由区域创建函数返回。 |
| mode | Int | 是 | 无，必须显式传入 | 此函数的枚举模式：RGN_OR 为本例采用的具体常量。 |


返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Destination Call ImageCreate ( 64 48 )
Var Int Region Call CreateRectRegion ( 0 0 100 100 )
Var Int Region1 Call CreateRectRegion ( 0 0 100 100 )
Var Int Region2 Call CreateEllipseRegion ( 0 0 80 80 )
Do Call EchoLine ( $ Call CombineRegion ( Region Region1 Region2 RGN_OR ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetRegionBox

用途：取得区域外包矩形，返回需要释放的 RECT 句柄。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| regionHandle | Int | 是 | 无，必须显式传入 | 区域创建函数返回的受管理 HRGN 句柄；setcliprgn 另允许 0 表示清空。 |


返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Region Call CreateRectRegion ( 0 0 100 100 )
Do Call EchoLine ( $ Call GetRegionBox ( Region ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## bar

用途：绘制矩形填充。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call bar ( 10 10 180 120 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## bar3d

用途：绘制立体柱。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| left | Int | 是 | 无，必须显式传入 | 矩形左边界横坐标，像素。 |
| top | Int | 是 | 无，必须显式传入 | 矩形上边界纵坐标，像素。 |
| right | Int | 是 | 无，必须显式传入 | 矩形右边界横坐标，像素。 |
| bottom | Int | 是 | 无，必须显式传入 | 矩形下边界纵坐标，像素。 |
| depth | Int | 是 | 无，必须显式传入 | 立体柱的深度，像素。 |
| topflag | Bool | 是 | 无，必须显式传入 | 是否绘制立体柱顶面。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call bar3d ( 10 10 180 120 12 True ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getmaxx

用途：读取最大横坐标。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getmaxx (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getmaxy

用途：读取最大纵坐标。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getmaxy (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getcolor

用途：读取当前画笔颜色。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getcolor (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setcolor

用途：设置当前画笔颜色。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| color | Int | 是 | 无，必须显式传入 | Windows COLORREF 颜色 Int，0x00BBGGRR；建议用 Call RGB ( 红 绿 蓝 ) 创建。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setcolor ( Call RGB ( 255 0 0 ) ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setwritemode

用途：设置旧文本背景模式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| mode | Int | 是 | 无，必须显式传入 | 此函数的枚举模式：OPAQUE 为本例采用的具体常量。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setwritemode ( OPAQUE ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getx

用途：读取当前横坐标。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getx (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## gety

用途：读取当前纵坐标。

参数：
无参数，写空列表 ()。

返回值：Int。返回上述查询或计算所得的 Int。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call gety (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## moveto

用途：将当前绘图位置移到绝对坐标。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call moveto ( 10 10 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## moverel

用途：相对移动当前绘图位置。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| dx | Int | 是 | 无，必须显式传入 | 相对当前横坐标的位移，像素。 |
| dy | Int | 是 | 无，必须显式传入 | 相对当前纵坐标的位移，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call moverel ( 10 10 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## lineto

用途：从当前位置画线到绝对坐标。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| x | Int | 是 | 无，必须显式传入 | 横坐标，像素，以当前绘图原点为基准。 |
| y | Int | 是 | 无，必须显式传入 | 纵坐标，像素，默认向下增加。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call lineto ( 10 10 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## linerel

用途：从当前位置画线到相对偏移坐标。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| dx | Int | 是 | 无，必须显式传入 | 相对当前横坐标的位移，像素。 |
| dy | Int | 是 | 无，必须显式传入 | 相对当前纵坐标的位移，像素。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call linerel ( 10 10 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## outtext

用途：从当前位置输出文本并推进位置。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| str | String | 是 | 无，必须显式传入 | 需要绘制或测量的文本；_char 版本只接受 Char 单字节。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call outtext ( & "Hello VerySh" ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## outtext_char

用途：从当前位置输出一个 ASCII 字符。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| str | Char | 是 | 无，必须显式传入 | 一个单字节 Char，示例 Char 65 为 ASCII A；不是 String。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call outtext_char ( Char 65 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## drawpoly

用途：用旧接口绘制点集围成的多边形轮廓。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call drawpoly ( Points ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## fillpoly

用途：用旧接口填充点集围成的多边形。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| pointsHandle | Int | 是 | 无，必须显式传入 | CreatePoints 创建的 POINT 列表句柄；先用 SetPoint 填入坐标。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Points Call CreatePoints ( 4 )
Do Call SetPoint ( Points 0 10 10 )
Do Call SetPoint ( Points 1 80 10 )
Do Call SetPoint ( Points 2 80 80 )
Do Call SetPoint ( Points 3 10 80 )
Do Call EchoLine ( $ Call fillpoly ( Points ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setfont

用途：设置字体。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| Width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| Face | String | 是 | 无，必须显式传入 | 字体名称 String；如 Arial、Consolas。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
字段单位参考 https://docs.easyx.cn/zh-cn/settextstyle 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setfont ( 48 0 & "Arial" ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setfont_full

用途：设置字体。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| Width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| Face | String | 是 | 无，必须显式传入 | 字体名称 String；如 Arial、Consolas。 |
| Escapement | Int | 是 | 无，必须显式传入 | 字符串书写方向，单位 0.1 度。 |
| Orientation | Int | 是 | 无，必须显式传入 | 单个字符的方向，单位 0.1 度。 |
| Weight | Int | 是 | 无，必须显式传入 | 字重，0—1000；0 为默认，400 普通，700 粗体。 |
| Italic | Bool | 是 | 无，必须显式传入 | 是否使用斜体。 |
| Underline | Bool | 是 | 无，必须显式传入 | 是否使用下划线。 |
| StrikeOut | Bool | 是 | 无，必须显式传入 | 是否使用删除线。 |
| Charset | Int | 是 | 无，必须显式传入 | Windows 字符集编号，通常 DEFAULT_CHARSET。 |
| OutPrecision | Int | 是 | 无，必须显式传入 | 字体输出精度枚举，0 为系统默认。 |
| ClipPrecision | Int | 是 | 无，必须显式传入 | 字体剪裁精度枚举，0 为系统默认。 |
| Quality | Int | 是 | 无，必须显式传入 | 字体输出质量枚举；ANTIALIASED_QUALITY 表示抗锯齿。 |
| PitchAndFamily | Int | 是 | 无，必须显式传入 | 字体字距与字体族标志，0 使用默认。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
字段单位参考 https://docs.easyx.cn/zh-cn/settextstyle 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setfont_full ( 48 0 & "Arial" 0 0 400 False False False DEFAULT_CHARSET 0 0 ANTIALIASED_QUALITY 0 ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setfont_object

用途：设置字体。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| fontHandle | Int | 是 | 无，必须显式传入 | gettextstyle 返回的受管理 LOGFONT 快照。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
字段单位参考 https://docs.easyx.cn/zh-cn/settextstyle 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int Font Call gettextstyle ()
Do Call EchoLine ( $ Call setfont_object ( Font ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## getfont

用途：读取字体。

参数：
无参数，写空列表 ()。

返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
字段单位参考 https://docs.easyx.cn/zh-cn/settextstyle 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call getfont (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## MouseHit

用途：检查旧鼠标消息队列是否有事件。

参数：
无参数，写空列表 ()。

返回值：Bool。Bool，取得/存在消息时 True，没有消息 False；非阻塞。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call MouseHit (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## GetMouseMsg

用途：阻塞等到旧鼠标消息，返回 MOUSEMSG 句柄。

参数：
无参数，写空列表 ()。

返回值：Int。Int 受管理对象句柄；用 ReleaseObject 释放，closegraph 也会统一回收；允许返回 0 的查询表示当前无对象/使用屏幕。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
这是阻塞式示例，运行后请在图形窗口中移动鼠标/按键以产生事件。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call GetMouseMsg (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## PeekMouseMsg

用途：非阻塞读取旧鼠标消息。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| mouseMessageHandle | Int | 是 | 无，必须显式传入 | CreateMouseMessage 返回的旧 MOUSEMSG 句柄。 |


返回值：Bool。Bool，取得/存在消息时 True，没有消息 False；非阻塞。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int MouseMessage Call CreateMouseMessage ()
Do Call EchoLine ( $ Call PeekMouseMsg ( MouseMessage ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## PeekMouseMsg_ex

用途：非阻塞观察或移除旧鼠标消息。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| mouseMessageHandle | Int | 是 | 无，必须显式传入 | CreateMouseMessage 返回的旧 MOUSEMSG 句柄。 |
| remove | Bool | 是 | 无，必须显式传入 | True 读取后移除消息，False 只观察。 |


返回值：Bool。Bool，取得/存在消息时 True，没有消息 False；非阻塞。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Var Int MouseMessage Call CreateMouseMessage ()
Do Call EchoLine ( $ Call PeekMouseMsg_ex ( MouseMessage True ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## FlushMouseMsgBuffer

用途：清空旧鼠标消息队列。

参数：
无参数，写空列表 ()。

返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call FlushMouseMsgBuffer (  ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## LegacyFillStyle

用途：按宏名称应用旧填充样式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| name | String | 是 | 无，必须显式传入 | LegacyFillStyle 的宏名称，例如 CROSS_FILL 或 DOT3_FILL。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call LegacyFillStyle ( & "CROSS_FILL" ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## settextstyle_style

用途：设置字体样式。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| face | String | 是 | 无，必须显式传入 | 字体名称 String；如 Arial、Consolas。 |
| escapement | Int | 是 | 无，必须显式传入 | 字符串书写方向，单位 0.1 度。 |
| orientation | Int | 是 | 无，必须显式传入 | 单个字符的方向，单位 0.1 度。 |
| weight | Int | 是 | 无，必须显式传入 | 字重，0—1000；0 为默认，400 普通，700 粗体。 |
| italic | Bool | 是 | 无，必须显式传入 | 是否使用斜体。 |
| underline | Bool | 是 | 无，必须显式传入 | 是否使用下划线。 |
| strikeout | Bool | 是 | 无，必须显式传入 | 是否使用删除线。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
字段单位参考 https://docs.easyx.cn/zh-cn/settextstyle 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call settextstyle_style ( 48 0 & "Arial" 0 0 400 False False False ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## setfont_style

用途：设置字体。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| height | Int | 是 | 无，必须显式传入 | 高度，像素；字体高度为逻辑单位。 |
| width | Int | 是 | 无，必须显式传入 | 宽度，像素；图像加载扩展函数中 0 保持来源尺寸，常规创建需要有效大小。 |
| face | String | 是 | 无，必须显式传入 | 字体名称 String；如 Arial、Consolas。 |
| escapement | Int | 是 | 无，必须显式传入 | 字符串书写方向，单位 0.1 度。 |
| orientation | Int | 是 | 无，必须显式传入 | 单个字符的方向，单位 0.1 度。 |
| weight | Int | 是 | 无，必须显式传入 | 字重，0—1000；0 为默认，400 普通，700 粗体。 |
| italic | Bool | 是 | 无，必须显式传入 | 是否使用斜体。 |
| underline | Bool | 是 | 无，必须显式传入 | 是否使用下划线。 |
| strikeout | Bool | 是 | 无，必须显式传入 | 是否使用删除线。 |


返回值：Bool。原生 void 包装为 Bool False，应忽略，不能将 False 当成操作失败。

平台：Windows + 已编入 teasyx 的官方 EasyX。所有参数数量固定，C++ 默认参数通过不同名称的重载表达，不能省略位置参数。对象参数均为受管理 Int 句柄，窗口/HDC 才是 Long。示例关闭窗口时回收所有剩余对象。
字段单位参考 https://docs.easyx.cn/zh-cn/settextstyle 。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call initgraph ( 320 240 )
Do Call EchoLine ( $ Call setfont_style ( 48 0 & "Arial" 0 0 400 False False False ) )
Do Call SleepMs ( 100 )
Do Call closegraph ()
```

## BLACK

用途：BLACK，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ BLACK )
```

## BLUE

用途：BLUE，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ BLUE )
```

## GREEN

用途：GREEN，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ GREEN )
```

## CYAN

用途：CYAN，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ CYAN )
```

## RED

用途：RED，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ RED )
```

## MAGENTA

用途：MAGENTA，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ MAGENTA )
```

## BROWN

用途：BROWN，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ BROWN )
```

## LIGHTGRAY

用途：LIGHTGRAY，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ LIGHTGRAY )
```

## DARKGRAY

用途：DARKGRAY，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DARKGRAY )
```

## LIGHTBLUE

用途：LIGHTBLUE，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ LIGHTBLUE )
```

## LIGHTGREEN

用途：LIGHTGREEN，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ LIGHTGREEN )
```

## LIGHTCYAN

用途：LIGHTCYAN，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ LIGHTCYAN )
```

## LIGHTRED

用途：LIGHTRED，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ LIGHTRED )
```

## LIGHTMAGENTA

用途：LIGHTMAGENTA，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ LIGHTMAGENTA )
```

## YELLOW

用途：YELLOW，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ YELLOW )
```

## WHITE

用途：WHITE，Windows COLORREF 颜色常量（0x00BBGGRR），用于画笔、填充与文字颜色。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WHITE )
```

## EX_SHOWCONSOLE

用途：EX_SHOWCONSOLE，EasyX 窗口/消息筛选标志，按对应窗口或消息参数使用。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EX_SHOWCONSOLE )
```

## EX_NOCLOSE

用途：EX_NOCLOSE，EasyX 窗口/消息筛选标志，按对应窗口或消息参数使用。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EX_NOCLOSE )
```

## EX_NOMINIMIZE

用途：EX_NOMINIMIZE，EasyX 窗口/消息筛选标志，按对应窗口或消息参数使用。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EX_NOMINIMIZE )
```

## EX_DBLCLKS

用途：EX_DBLCLKS，EasyX 窗口/消息筛选标志，按对应窗口或消息参数使用。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EX_DBLCLKS )
```

## EX_MOUSE

用途：EX_MOUSE，EasyX 窗口/消息筛选标志，按对应窗口或消息参数使用。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EX_MOUSE )
```

## EX_KEY

用途：EX_KEY，EasyX 窗口/消息筛选标志，按对应窗口或消息参数使用。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EX_KEY )
```

## EX_CHAR

用途：EX_CHAR，EasyX 窗口/消息筛选标志，按对应窗口或消息参数使用。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EX_CHAR )
```

## EX_WINDOW

用途：EX_WINDOW，EasyX 窗口/消息筛选标志，按对应窗口或消息参数使用。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EX_WINDOW )
```

## SHOWCONSOLE

用途：SHOWCONSOLE，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ SHOWCONSOLE )
```

## NOCLOSE

用途：NOCLOSE，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ NOCLOSE )
```

## NOMINIMIZE

用途：NOMINIMIZE，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ NOMINIMIZE )
```

## EW_SHOWCONSOLE

用途：EW_SHOWCONSOLE，旧 EasyX 窗口标志。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EW_SHOWCONSOLE )
```

## EW_NOCLOSE

用途：EW_NOCLOSE，旧 EasyX 窗口标志。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EW_NOCLOSE )
```

## EW_NOMINIMIZE

用途：EW_NOMINIMIZE，旧 EasyX 窗口标志。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EW_NOMINIMIZE )
```

## EW_DBLCLKS

用途：EW_DBLCLKS，旧 EasyX 窗口标志。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EW_DBLCLKS )
```

## EM_MOUSE

用途：EM_MOUSE，旧 EasyX 消息筛选标志。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EM_MOUSE )
```

## EM_KEY

用途：EM_KEY，旧 EasyX 消息筛选标志。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EM_KEY )
```

## EM_CHAR

用途：EM_CHAR，旧 EasyX 消息筛选标志。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EM_CHAR )
```

## EM_WINDOW

用途：EM_WINDOW，旧 EasyX 消息筛选标志。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EM_WINDOW )
```

## PS_SOLID

用途：PS_SOLID，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_SOLID )
```

## PS_DASH

用途：PS_DASH，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_DASH )
```

## PS_DOT

用途：PS_DOT，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_DOT )
```

## PS_DASHDOT

用途：PS_DASHDOT，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_DASHDOT )
```

## PS_DASHDOTDOT

用途：PS_DASHDOTDOT，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_DASHDOTDOT )
```

## PS_NULL

用途：PS_NULL，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_NULL )
```

## PS_INSIDEFRAME

用途：PS_INSIDEFRAME，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_INSIDEFRAME )
```

## PS_USERSTYLE

用途：PS_USERSTYLE，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_USERSTYLE )
```

## PS_GEOMETRIC

用途：PS_GEOMETRIC，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_GEOMETRIC )
```

## PS_ENDCAP_ROUND

用途：PS_ENDCAP_ROUND，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_ENDCAP_ROUND )
```

## PS_ENDCAP_SQUARE

用途：PS_ENDCAP_SQUARE，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_ENDCAP_SQUARE )
```

## PS_ENDCAP_FLAT

用途：PS_ENDCAP_FLAT，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_ENDCAP_FLAT )
```

## PS_JOIN_ROUND

用途：PS_JOIN_ROUND，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_JOIN_ROUND )
```

## PS_JOIN_BEVEL

用途：PS_JOIN_BEVEL，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_JOIN_BEVEL )
```

## PS_JOIN_MITER

用途：PS_JOIN_MITER，画笔线型/连接/端点标志，用于 setlinestyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PS_JOIN_MITER )
```

## BS_SOLID

用途：BS_SOLID，画刷样式，用于 setfillstyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ BS_SOLID )
```

## BS_NULL

用途：BS_NULL，画刷样式，用于 setfillstyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ BS_NULL )
```

## BS_HOLLOW

用途：BS_HOLLOW，画刷样式，用于 setfillstyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ BS_HOLLOW )
```

## BS_HATCHED

用途：BS_HATCHED，画刷样式，用于 setfillstyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ BS_HATCHED )
```

## BS_PATTERN

用途：BS_PATTERN，画刷样式，用于 setfillstyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ BS_PATTERN )
```

## BS_DIBPATTERN

用途：BS_DIBPATTERN，画刷样式，用于 setfillstyle 系列。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ BS_DIBPATTERN )
```

## HS_HORIZONTAL

用途：HS_HORIZONTAL，阴影图案，用于 setfillstyle_hatch。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ HS_HORIZONTAL )
```

## HS_VERTICAL

用途：HS_VERTICAL，阴影图案，用于 setfillstyle_hatch。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ HS_VERTICAL )
```

## HS_FDIAGONAL

用途：HS_FDIAGONAL，阴影图案，用于 setfillstyle_hatch。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ HS_FDIAGONAL )
```

## HS_BDIAGONAL

用途：HS_BDIAGONAL，阴影图案，用于 setfillstyle_hatch。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ HS_BDIAGONAL )
```

## HS_CROSS

用途：HS_CROSS，阴影图案，用于 setfillstyle_hatch。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ HS_CROSS )
```

## HS_DIAGCROSS

用途：HS_DIAGCROSS，阴影图案，用于 setfillstyle_hatch。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ HS_DIAGCROSS )
```

## NULL_FILL

用途：NULL_FILL，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ NULL_FILL )
```

## EMPTY_FILL

用途：EMPTY_FILL，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ EMPTY_FILL )
```

## SOLID_FILL

用途：SOLID_FILL，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ SOLID_FILL )
```

## TRANSPARENT

用途：TRANSPARENT，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ TRANSPARENT )
```

## OPAQUE

用途：OPAQUE，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ OPAQUE )
```

## ALTERNATE

用途：ALTERNATE，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ ALTERNATE )
```

## WINDING

用途：WINDING，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WINDING )
```

## FLOODFILLBORDER

用途：FLOODFILLBORDER，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ FLOODFILLBORDER )
```

## FLOODFILLSURFACE

用途：FLOODFILLSURFACE，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ FLOODFILLSURFACE )
```

## SRCCOPY

用途：SRCCOPY，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ SRCCOPY )
```

## SRCPAINT

用途：SRCPAINT，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ SRCPAINT )
```

## SRCAND

用途：SRCAND，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ SRCAND )
```

## SRCINVERT

用途：SRCINVERT，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ SRCINVERT )
```

## SRCERASE

用途：SRCERASE，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ SRCERASE )
```

## NOTSRCCOPY

用途：NOTSRCCOPY，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ NOTSRCCOPY )
```

## NOTSRCERASE

用途：NOTSRCERASE，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ NOTSRCERASE )
```

## MERGECOPY

用途：MERGECOPY，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ MERGECOPY )
```

## MERGEPAINT

用途：MERGEPAINT，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ MERGEPAINT )
```

## PATCOPY

用途：PATCOPY，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PATCOPY )
```

## PATPAINT

用途：PATPAINT，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PATPAINT )
```

## PATINVERT

用途：PATINVERT，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ PATINVERT )
```

## DSTINVERT

用途：DSTINVERT，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DSTINVERT )
```

## BLACKNESS

用途：BLACKNESS，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ BLACKNESS )
```

## WHITENESS

用途：WHITENESS，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WHITENESS )
```

## R2_BLACK

用途：R2_BLACK，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_BLACK )
```

## R2_WHITE

用途：R2_WHITE，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_WHITE )
```

## R2_COPYPEN

用途：R2_COPYPEN，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_COPYPEN )
```

## R2_XORPEN

用途：R2_XORPEN，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_XORPEN )
```

## R2_NOT

用途：R2_NOT，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_NOT )
```

## R2_NOP

用途：R2_NOP，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_NOP )
```

## R2_MASKPEN

用途：R2_MASKPEN，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_MASKPEN )
```

## R2_MERGEPEN

用途：R2_MERGEPEN，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_MERGEPEN )
```

## R2_NOTCOPYPEN

用途：R2_NOTCOPYPEN，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_NOTCOPYPEN )
```

## R2_NOTMERGEPEN

用途：R2_NOTMERGEPEN，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_NOTMERGEPEN )
```

## R2_MASKNOTPEN

用途：R2_MASKNOTPEN，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_MASKNOTPEN )
```

## R2_MASKPENNOT

用途：R2_MASKPENNOT，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_MASKPENNOT )
```

## R2_NOTMASKPEN

用途：R2_NOTMASKPEN，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_NOTMASKPEN )
```

## R2_MERGENOTPEN

用途：R2_MERGENOTPEN，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_MERGENOTPEN )
```

## R2_MERGEPENNOT

用途：R2_MERGEPENNOT，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_MERGEPENNOT )
```

## R2_NOTXORPEN

用途：R2_NOTXORPEN，二元光栅操作模式，用于 setrop2。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ R2_NOTXORPEN )
```

## NULLREGION

用途：NULLREGION，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ NULLREGION )
```

## SIMPLEREGION

用途：SIMPLEREGION，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ SIMPLEREGION )
```

## COMPLEXREGION

用途：COMPLEXREGION，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ COMPLEXREGION )
```

## RGN_AND

用途：RGN_AND，区域组合规则，用于 CombineRegion。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ RGN_AND )
```

## RGN_OR

用途：RGN_OR，区域组合规则，用于 CombineRegion。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ RGN_OR )
```

## RGN_XOR

用途：RGN_XOR，区域组合规则，用于 CombineRegion。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ RGN_XOR )
```

## RGN_DIFF

用途：RGN_DIFF，区域组合规则，用于 CombineRegion。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ RGN_DIFF )
```

## RGN_COPY

用途：RGN_COPY，区域组合规则，用于 CombineRegion。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ RGN_COPY )
```

## DT_LEFT

用途：DT_LEFT，文字排版标志，用于 drawtext 的 format。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DT_LEFT )
```

## DT_CENTER

用途：DT_CENTER，文字排版标志，用于 drawtext 的 format。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DT_CENTER )
```

## DT_RIGHT

用途：DT_RIGHT，文字排版标志，用于 drawtext 的 format。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DT_RIGHT )
```

## DT_TOP

用途：DT_TOP，文字排版标志，用于 drawtext 的 format。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DT_TOP )
```

## DT_VCENTER

用途：DT_VCENTER，文字排版标志，用于 drawtext 的 format。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DT_VCENTER )
```

## DT_BOTTOM

用途：DT_BOTTOM，文字排版标志，用于 drawtext 的 format。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DT_BOTTOM )
```

## DT_WORDBREAK

用途：DT_WORDBREAK，文字排版标志，用于 drawtext 的 format。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DT_WORDBREAK )
```

## DT_SINGLELINE

用途：DT_SINGLELINE，文字排版标志，用于 drawtext 的 format。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DT_SINGLELINE )
```

## DT_CALCRECT

用途：DT_CALCRECT，文字排版标志，用于 drawtext 的 format。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DT_CALCRECT )
```

## DT_NOPREFIX

用途：DT_NOPREFIX，文字排版标志，用于 drawtext 的 format。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DT_NOPREFIX )
```

## DT_END_ELLIPSIS

用途：DT_END_ELLIPSIS，文字排版标志，用于 drawtext 的 format。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DT_END_ELLIPSIS )
```

## FW_NORMAL

用途：FW_NORMAL，字体字重常量。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ FW_NORMAL )
```

## FW_BOLD

用途：FW_BOLD，字体字重常量。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ FW_BOLD )
```

## DEFAULT_CHARSET

用途：DEFAULT_CHARSET，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ DEFAULT_CHARSET )
```

## GB2312_CHARSET

用途：GB2312_CHARSET，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ GB2312_CHARSET )
```

## ANTIALIASED_QUALITY

用途：ANTIALIASED_QUALITY，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ ANTIALIASED_QUALITY )
```

## CLEARTYPE_QUALITY

用途：CLEARTYPE_QUALITY，API 枚举常量
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ CLEARTYPE_QUALITY )
```

## WM_MOUSEMOVE

用途：WM_MOUSEMOVE，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_MOUSEMOVE )
```

## WM_MOUSEWHEEL

用途：WM_MOUSEWHEEL，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_MOUSEWHEEL )
```

## WM_LBUTTONDOWN

用途：WM_LBUTTONDOWN，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_LBUTTONDOWN )
```

## WM_LBUTTONUP

用途：WM_LBUTTONUP，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_LBUTTONUP )
```

## WM_LBUTTONDBLCLK

用途：WM_LBUTTONDBLCLK，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_LBUTTONDBLCLK )
```

## WM_RBUTTONDOWN

用途：WM_RBUTTONDOWN，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_RBUTTONDOWN )
```

## WM_RBUTTONUP

用途：WM_RBUTTONUP，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_RBUTTONUP )
```

## WM_RBUTTONDBLCLK

用途：WM_RBUTTONDBLCLK，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_RBUTTONDBLCLK )
```

## WM_MBUTTONDOWN

用途：WM_MBUTTONDOWN，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_MBUTTONDOWN )
```

## WM_MBUTTONUP

用途：WM_MBUTTONUP，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_MBUTTONUP )
```

## WM_MBUTTONDBLCLK

用途：WM_MBUTTONDBLCLK，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_MBUTTONDBLCLK )
```

## WM_KEYDOWN

用途：WM_KEYDOWN，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_KEYDOWN )
```

## WM_KEYUP

用途：WM_KEYUP，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_KEYUP )
```

## WM_CHAR

用途：WM_CHAR，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_CHAR )
```

## WM_ACTIVATE

用途：WM_ACTIVATE，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_ACTIVATE )
```

## WM_MOVE

用途：WM_MOVE，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_MOVE )
```

## WM_SIZE

用途：WM_SIZE，Windows 窗口消息类型，读取消息的 message 字段后与之比较。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ WM_SIZE )
```

## VK_ESCAPE

用途：VK_ESCAPE，Windows 虚拟键码，用于键盘状态检查。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ VK_ESCAPE )
```

## VK_RETURN

用途：VK_RETURN，Windows 虚拟键码，用于键盘状态检查。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ VK_RETURN )
```

## VK_SPACE

用途：VK_SPACE，Windows 虚拟键码，用于键盘状态检查。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ VK_SPACE )
```

## VK_LEFT

用途：VK_LEFT，Windows 虚拟键码，用于键盘状态检查。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ VK_LEFT )
```

## VK_RIGHT

用途：VK_RIGHT，Windows 虚拟键码，用于键盘状态检查。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ VK_RIGHT )
```

## VK_UP

用途：VK_UP，Windows 虚拟键码，用于键盘状态检查。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ VK_UP )
```

## VK_DOWN

用途：VK_DOWN，Windows 虚拟键码，用于键盘状态检查。
参数：无，这是 Int 常量，不是函数，不写 Call。
默认值：常量没有可省略参数；固定值由本机图形 SDK 注册。
返回值：读取此名称得到 Int，下面示例打印实际数值。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "teasyx" )
Do Call EchoLine ( $ VK_DOWN )
```
