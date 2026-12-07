# 历史记录说明

本文记录列表语法统一之前的恢复验证，不代表当前运行时兼容旧语法。相关脚本已归档到 `tests/historical/`；当前定向检查见 `tests/check.py` 和 `tests/repl_check.py`。

# 验证记录

验证日期：2026-10-22；Windows 本机，TDM-GCC 4.9.2，x86，GBK/MBCS。

## 库内文档、io、脚本 DLL 与对象扩展

- `build.ps1` 与根 Makefile 构建通过：主程序、独立 EXE 运行时、脚本 DLL 运行时模板和八个原生库。脚本 DLL 编译时不调用外部 C++ 编译器。
- 八个库各自目录的 `documentation.verysh` 是运行时扩展说明的来源，使用 Document 声明；`tools/library_docs.py --check` 验证 280 条声明。ThreadStart 等内置线程接口也从 threads 的文档源文件嵌入说明。
- 主程序 `--help syntax` 的 GBK 中文基础语法说明已做字节核对；不读取外部 Markdown。正式输入输出模块为 io.dll，旧 output/console 源码名称作为兼容别名。
- `tests/object_library_check.py`：47 个场景通过。正向场景对照当前进程运行、独立 EXE 和 DLL 内部运行；覆盖结构体复制、嵌套成员、类引用、封装、构造、继承重写、基类调用、对象数组、类型判断、循环引用回收、线程对象隔离和文档。
- DLL 测试覆盖全部五种基础 ABI 类型、持久对象状态、源码文档嵌入、依赖库打包、C++ 宿主调用、异常后继续调用、卸载再加载，以及内部类型帮助。
- 主程序和脚本 DLL 混合读取三行管道输入；无重复预读或丢行。同一 io ABI 的映像在不同 PE 构建时间戳下仍共用输入通道。
- 前缀创建写作 `New ( 类型 , 参数... )`，保留已有脚本中的 New 普通变量；Self/Base 在类方法中有接收者含义，普通函数的既有 Self 参数继续可用。Private 等修饰词按声明位置识别。
- 31 项记录输出、59 个原生工作流、26 个 console/EasyX、35 个前缀/联网/线程/三维场景继续通过。坦克碰撞规则和脚本、独立 EXE、图形窗口三轮对战通过；统计之间有重叠，不相加为独立测试数量。
- `samples/objects.verysh`、脚本库 counters 和调用方示例均实际运行；示例 DLL 已编译。

本地报告：`.cache/object-library-check.json`。当前范围是单继承、公开构造、显式 Override；基类构造须无参数，暂不支持私有构造、多重继承、泛型或用户析构。DLL 对外只传递基础类型，类和结构体可在库内使用；未实现跨 DLL 的对象类型导出。

本轮没有安装 Python/PyTorch，也没有实现 Python 桥接。相关内容仅做可行性回答。

排查备注：官方 EasyX 在一次检查期间生成过内部异常报告，进程返回码及断言仍通过；随后独立全量复跑和最终检查未出现新报告。原报告保存在 `.cache/oop-debug/`，未把全部 SDK 时序组合宣称为已验证。

## 全前缀、联网、线程和三维扩展

本轮构建覆盖解释器、内置 x86 运行时及八个 DLL。新增接口和完整语法见 [PREFIX.md](PREFIX.md)、[NETWORKING.md](NETWORKING.md)。

- `tests/prefix_network_check.py`：35 个场景，包括递归/默认参数/返回值、词法作用域、跨行语法、菱形引用去重、循环引用、导入错误定位、帮助、命令行转发、线程隔离/等待/取消/协作收尾/自动退出、队列边界，以及真实 OpenGL 像素。
- WebSocket 用独立的 Python 标准库 socket 对端验证两种方向的 HTTP Upgrade、RFC 已知接受密钥、客户端掩码、GBK/UTF-8 转换、扩展长度、分片、ping/pong、close，并拒绝未掩码的客户端帧。覆盖脚本运行和带内嵌 DLL 的独立 EXE。
- `tests/tanks_check.py`：规则碰撞测试及三轮完整对战：脚本运行、空目录独立 EXE、带窗口输入的图形客户端。自动客户端完成开火、命中、重生、计分并收取双方状态。
- 一键 `samples/tanks/play.ps1` 实际启动成功：两个游戏窗口均可见；向两个所属窗口发送关闭消息后，启动器和服务端正常退出。另有隐藏 STARTUPINFO 的图形回归，避免隐藏控制台时连带隐藏游戏窗口。
- 窗口输入测试先核对进程 PID 和 OpenGL 窗口类，再向该 HWND 发送 WM_KEYDOWN/WM_KEYUP；没有向其它应用发送输入。移动后的坐标与绘制颜色均有断言。
- `.cache/tanks-verified.png` 已实际查看：场地、墙体、两辆坦克、炮管、生命条及炮弹可见。读回发生在 GLPresent 前；相机远裁剪面覆盖整个场地。
- 独立版编译使用 `Prefix` / `Compile True`，在只有 server.exe/client.exe 的目录运行；不依赖原始脚本与插件路径。
- 原有 31 项输出回归、59 个原生工作流及 26 个 console/EasyX 场景继续通过。59 个工作流已包含原有 31 项的多模式执行，不将它们当作互不重叠的统计。

本地结果：`.cache/prefix-network-check.json`、`.cache/tanks-check.json`；独立 EXE 位于 `.cache/tanks-release/`。自动对战使用本机回环地址；没有声称已验证跨电脑局域网、广域网延迟、TLS、全部显卡或其它 Windows/编译器版本。

以下保留上一轮输入、帮助与 EasyX 验证细节；其体积是当时产物，不代表扩展后的文件大小。

## 上一轮已执行

- `build.ps1`：解释器、内置运行时及全部五个 DLL 构建成功。
- 根目录、output、teasyx 的独立 Makefile：构建成功，后两者采用优化和符号剥离的默认配置。
- `tests/check.py`：原有 31 项记录输出回归通过。
- `tests/native_check.py`：59 个兼容工作流场景通过，包含解释/编译/独立 EXE 对照、引用参数、传递 DLL 依赖、损坏载荷、取消回收、清理失败重试及旧插件协议。
- `tests/io_easyx_check.py`：26 个新场景通过；数据与说明查询在解释、编译后运行、无原始 DLL 的独立 EXE 中对照。
- `tools/easyx_catalog.py --check`：189 个绑定的参数访问类型与签名核对通过；官方头文件 114 个全局函数名均有映射；189 个绑定已核对运行时注册。
- `tools/fetch_easyx.py`：重复执行验证固定 SDK 文件哈希，通过后不重写文件。
- console/help/easyx_full 三个随附示例实际运行；图形示例按指定尺寸生成 PNG，并核对圆心和矩形边界像素。

## 新功能场景

- read_line
- read_numbers
- alias_shared_input
- try_input
- input_survives_graphics
- late_console_after_graphics
- try_string_bool_char
- script_documentation
- documentation_contents
- documentation_reload
- cli_plugin_and_constant_help
- every_binding_registered_at_runtime
- legacy_plugin_replacement_help
- official_graphics
- pixel_and_png_readback
- image_handles
- styles_points_regions
- screen_buffer_has_own_bounds
- image_pattern_lifetime
- bad_int
- missing_doc
- released_handle
- buffer_bounds
- wrong_handle_kind
- stale_screen_buffer
- owned_window_character_messages

## 体积

| 产物 | 字节 | MiB |
|---|---:|---:|
| vwtcc.exe | 1,720,320 | 1.64 |
| runtime.exe | 815,616 | 0.78 |
| output.dll | 670,720 | 0.64 |
| teasyx.dll | 768,512 | 0.73 |

SDK 静态链接到 teasyx，开发机 SDK 与 Python 不属于运行时依赖。上述体积不代表 agent token、运行速度或内存消耗；本轮未测量新增功能的 CPU、峰值内存或 RSS。

## 未验证范围

- 交互式控制台 GetKey/KeyHit、InputBox 对话框、真实鼠标输入，以及旧 Text/Speak 的外部动作。
- 全部 SDK 重载参数组合、其它 Windows/编译器版本。静态覆盖和成功链接不等于这些组合均已运行。
- C++ 默认参数和重载经固定参数数目的显式脚本名称适配；复杂对象使用受管理的 Int 句柄，closegraph/closeg 会使当前会话句柄失效。

像素核对使用官方 SDK 实际生成的 PNG；WM_CHAR 测试仅向与测试子进程 PID 匹配的窗口发消息，没有向其他应用发送输入。
本地原始结果：`.cache/native-check.json`、`.cache/io-easyx-check.json`；图像：`.cache/easyx-verified.png`、`.cache/easyx-example.png`。
