# VerySH Studio 0.7.21 发布记录

本轮的源码修改、构建、验证与部署均在 Ubuntu SSH webserver 完成。Windows 的现有 C++ 运行时/插件作为输入导入；新的 IDE exe、前端、WASM 和 x64/x86 Rust 语法 DLL 在 Ubuntu 构建。没有在 Windows 本机编译或启动本轮新 IDE。

## 构建组成

- IDE 及共享服务版本：0.7.21。
- Rust：私有工具链 1.99.1；Node：私有工具链 24.22.1；没有替换站点原有系统工具链。
- Windows：`cargo build --release --target x86_64-pc-windows-gnu --manifest-path editor/src-tauri/Cargo.toml`。完整目录必须包含 x64 WebView2Loader.dll；已与官方 SDK 1.0.3800.47 的原始文件核对，许可证随包分发。C++ 核心沿用 0.7.20 的 MSVC 产物，不宣称已重编该核心。
- Ubuntu：`cargo build --release --manifest-path editor/src-tauri/Cargo.toml` 与 `editor/server/Cargo.toml`，共用同一 Engine。核心使用当前 canonical C++ IR 运行时；另构建 null、threads、websocket2、graphics/freeglut 与 sample_cpp。io/math 使用同核心的已验证当前构建。
- 前端：Rust wasm32-unknown-unknown，随后 `npm --prefix editor run build`。三个平台分发的 WASM 字节完全相同。
- NSIS 安装器采用当前用户目录、x64 系统检查；卸载按安装清单删除文件，不递归删除用户新建项目。
- DEB 声明 Ubuntu 24.04 的 GTK/WebKitGTK、OpenSSL、freeglut 和目录选择依赖。便携包保留系统依赖要求。
- macOS 原生包需要 macOS SDK、构建机与启动验证；本轮不生成占位包。网页编辑版可用于 macOS。

## 验证

只执行与发布及语法修复对应的定向检查：

1. 五个上下文词可作为普通变量；Pair/Compile 工具箱模板仍在正确语法上下文解析；树题源码往返；Unicode 诊断位置。
2. 本机服务 ready、语法诊断、运行输出、外部 Origin 拒绝；打包目录自动发现 runtime/website。
3. 原生线程队列、C++ 类/缓冲区/回调示例、freeglut 绘制及自动关闭。
4. Linux Tauri 在独立 Xvfb/DBus 会话启动：实际前端 ready、CodeMirror、36 个积木节点、WASM 初始化成功，正常退出。只在测试环境使用软件图形合成；未禁用 WebKit 沙箱。
5. Windows PE 架构、依赖及官方加载 DLL；ZIP CRC。Windows 新 GUI 未在真实 Windows 桌面启动。
6. 五个在线下载的完整 SHA-256、HEAD、Range；网页资产白名单、非法路径拒绝；发布路由的 Range 变异检查。
7. 文档 165 主题、完整 Markdown、导航、转义、哈希重现和 7 个运行示例。

站点发布清单为 `/downloads/manifest.json`，下载入口 `/downloads/`。清单按原子文件替换发布，文件按 64 KiB 流式传输。没有保留旧版安装包，也不把源代码或服务器数据当作平台安装包分发。
