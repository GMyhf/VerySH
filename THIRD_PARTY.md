# 第三方组件

根目录 MIT License 仅适用于本项目有权许可的原创贡献。下列第三方组件、SDK、字体、图标与数据保留各自版权和许可；原始创作及 AI 协作记录见 AUTHORS.md。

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

## 新增工具链与编辑器依赖

- Blockly 12.5.1：编辑器使用其原生 Geras 渲染、连接、插入预览、拖动和垃圾桶；[Apache 2.0 许可全文](docs/licenses/Blockly-Apache-2.0.txt) 随静态网站和本地版分发。VerySh 的语法角色、AST 映射及表达式自动 Do 适配由本项目实现。

- freeglut 3.6.0：官方仓库 https://github.com/freeglut/freeglut ，固定 commit 见 third_party/freeglut.lock.json；静态链接至 graphics.dll，保留 COPYING。
- Clang AST：使用 LLVM/Clang 19+，可发现 Android NDK 中的主机工具；其实现不复制进 VerySh 运行时。
- Rust/serde、Tauri 2、CodeMirror 6、Blockly、JSZip、Vite：版本由 syntax/Cargo.lock、editor/src-tauri/Cargo.lock 与 editor/package-lock.json 锁定。
- CPython 3.13.9 x64：来自 python.org 的官方 embeddable 分发；保留 LICENSE.txt。
- OpenAI Python SDK 2.47.0 与其依赖：来自官方 PyPI wheel，URL、大小和 SHA-256 见 interop/python.lock.json。仅提供独立工作进程，不复制 Anaconda 环境；wheel 内的 license/dist-info 随发布包保留。

## AutoPKU / pku3b

- AutoPKU: https://github.com/WindGraham/AutoPku ，提交 8ecdff716ddddacd2346394fb96f93e637df8786，MIT；原始 Markdown 和 LICENSE 位于 interop/autopku/upstream。文档作为数据随包分发，不作为构建或自动化指令执行。
- pku3b: https://github.com/sshwy/pku3b ，版本 0.16.1，提交 13d9963fdc7019a627adbe6a8b11bac687fe675d，MIT；许可证在 interop/autopku/pku3b-LICENSE。tools/fetch_pku3b.py 按官方发布包的固定 SHA-256 校验后只提取命令程序。

## POSIX 系统依赖

Linux/macOS 包装与 WebSocket 的 SHA/RNG 调用系统 OpenSSL；图形绑定使用系统 freeglut/OpenGL。源码没有复制它们的实现；构建配置见 cmake/Posix.cmake。

- [trash-rs 5.2.9](https://github.com/ArturKovacs/trash)：Rust 系统回收站接口，[MIT 许可全文](docs/licenses/trash-MIT.txt)；Windows、Linux、macOS 编辑器共用。


## Benchmarks Game 校验数据

`tests/benchgame/fixtures/` 中的输入/输出文件来自 The Computer Language Benchmarks Game，采用网站列出的 Revised BSD license。原始许可全文保留在同目录 `LICENSE.html`，每个数据文件的来源 URL、SHA-256 与长度保留在 `sources.json`。算法按公开任务说明独立实现；没有把网站程序源码作为 VerySh 运行后端。项目不代表该网站认可 VerySh 或这些本地测量。

## PCRE2 10.49

使用官方发布源代码，`tools/fetch_pcre2.py` 固定 URL 并校验 SHA-256。静态链接 8 位 UTF-8/JIT 引擎至 Windows x64/x86 运行时；原始许可全文保留在 `docs/licenses/PCRE2-10.49.md`，也嵌入运行时帮助 `license.pcre2`。来源：https://github.com/PCRE2Project/pcre2/releases/tag/pcre2-10.49 。
