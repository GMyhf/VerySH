# 0.7.21：编译选项的上下文识别与源码节点诊断

`Output`、`Target`、`Entry`、`Capture` 只在 `Compile EXE|DLL CodeValue ( … )` 的选项列表中解释为编译选项；在普通表达式中作为标识符。`Pair` 只在 `Map` 或 `Capture` 的对应列表中解析为键值项。现有前缀运算符、括号列表规则及运行时值语义不变。

例如原来会失败的程序现在合法：

```verysh
Prefix
Var Int Target 3
If == 3 Target ( Nop ) ()
```

Rust 前端失败结果继续提供 `ok`、`error`，同时增加 `diagnostics`，包含 `message`、`line`、`column`、`start`、`end`、`node_id`、`kind`。行列从 1 开始，列以 Unicode 字符计，范围为 UTF-8 字节。错误指向触发词或缺少操作数的前缀头；未闭合列表指向其左括号。CLI 显示文件、行、列、节点标识和字节范围；C++ 语义分析错误也带源位置。

只运行本次定向验证：

- Rust 6 项：普通标识符、真实编译选项/Capture、Map、缺少操作数、非法选项与未闭合列表、中文列和字节范围。
- CLI 13 项；用户原始树解析程序（不改 `Target`）8 组输入。
- 变异检查：临时恢复全局 `Target` 识别时，标识符测试确实失败。
- 评测站真实 HTTP：原树程序、5 个上下文词、具体节点诊断和 A+B 实交 Accepted。
- 网站错误点击选中节点的 UTF-8/UTF-16 转换。

运行时部署在 `/opt/verysh-oj/runtime`，`VERSION.json` 为 `0.7.21-oj.1`。Windows x64/x86 的语法 DLL 在 Ubuntu 使用官方 Rust GNU 目标及 MinGW 构建，导出相同的 `vsh_syntax_parse` / `vsh_syntax_free` C ABI，仅依赖 Windows 系统 DLL。Windows 原生 GUI 是否完整更新，以实际 IDE 下载包清单为准；不能仅凭替换 DLL 声称其内嵌 WASM 已更新。
