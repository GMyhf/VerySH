# VerySh Studio 0.4.1

运行 `verysh-studio.exe` 打开本地编辑器。Windows 需要 WebView2；安装包可在缺少运行时时下载它。

便携目录中的主要入口：

```powershell
.\verysh-studio.exe
.\runtime\vwtcc.exe --repl
.\runtime\vwtcc.exe .\runtime\samples\closures.verysh
.\runtime\vwtcc.exe .\runtime\samples\freeglut.verysh
.\verysh-studio.exe --serve --web .\website --port 32123
```

本地网页地址为 `http://127.0.0.1:32123/`。单独部署 website 目录可离线编辑、导入/导出项目；编译与执行需使用上述本地服务的同源界面。

含 Python 的分发会优先使用 `runtime/python/python.exe`，是独立的 64 位 CPython，官方 OpenAI SDK 固定 2.47.0。也可通过 `VERYSH_PYTHON` 指定外部 64 位解释器。AI 使用本地 `OPENAI_API_KEY` 与 `OPENAI_MODEL`，不会把密钥写入网页或产物。

现代绘图示例需要支持 OpenGL 3.3 的驱动。x86 编译器放在 `runtime/x86/`，可以从 x64 编译服务选择 `Target X86`。

完整接口见 `runtime/docs/NEXT_STAGE.md`；实际检查见 `runtime/docs/VALIDATION.md`。新产物不兼容旧载荷与旧语法。项目文件、布局和凭据均不包含在空白编辑器分发中。

编辑器工作区、积木编辑、项目模板和实时诊断见同目录 `STUDIO.md`。主题、面板布局会记住上次选择。标准便携包不含 Python；`VerySh-Studio-portable-python.zip` 附独立 Python 工作进程。
