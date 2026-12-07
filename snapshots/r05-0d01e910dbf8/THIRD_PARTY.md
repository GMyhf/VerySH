# 第三方组件

## EasyX 26.9.25

本工程的 teasyx 插件链接官方 EasyX 的 TDM-GCC 4.9.2 x86 MBCS 静态库。

- 官方网站与参考手册：[easyx.cn](https://easyx.cn/)、[docs.easyx.cn](https://docs.easyx.cn/zh-cn/intro)。
- 固定下载地址：[EasyX_26.9.25.exe](https://easyx.cn/download/EasyX_26.9.25.exe)。
- 归档 SHA-256：`801b0495653dcca3a68eda3e70afaca7830308f523eef7839ff639799335adca`。
- 使用说明及版权声明：[官方手动安装](https://docs.easyx.cn/zh-cn/manual-setup)、[版权声明](https://easyx.cn/copyright)。

`python tools/fetch_easyx.py` 会校验固定归档，读取其 7-Zip 载荷，仅提取两个头文件、所选静态库及官方 readme。不会运行安装器，也不会写入编译器的 include/lib、注册表或其他系统位置。

下载内容保存在忽略目录 `third_party/easyx/`；`provenance.json` 记录来源及各文件哈希。构建前会验证这些文件，检测到修改时会停止，不自动覆盖。EasyX SDK 本身的版权归其作者所有；本工程没有将其标为自有源码或为 SDK 指定另一份开源许可证。

开发阶段需要 SDK；发布的解释器核心和单独运行的脚本编译功能不需要重新下载 SDK。图形插件已静态链接 EasyX，使用该插件或打包后的 EXE 时不需要本地 SDK。


## WebSocket 与三维系统接口

新增 websocket2 模块的协议实现位于 `lib/websocket2/main.cpp`，以 [RFC 6455](https://www.rfc-editor.org/rfc/rfc6455) 为依据，调用 Windows Winsock2 和 CryptoAPI。没有下载或嵌入 websocketpp/Boost 等第三方 C++ 网络库。

opengl3d 模块调用 Windows 系统提供的 opengl32、GLU、GDI 和 User32，参考 [Khronos OpenGL 文档](https://registry.khronos.org/OpenGL-Refpages/gl2.1/xhtml/)。线程和队列使用 Windows 线程、事件及临界区。上述系统库不复制到仓库或打包到生成物。
