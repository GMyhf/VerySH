# 库接口与兼容输入输出 API

库文档的正式来源是每个库目录的 `documentation.verysh`，使用独立 `Document` 声明并编入 DLL；主程序内置基础语法文档。库开发与脚本 DLL 导出见 [LIBRARIES.md](LIBRARIES.md)。以下保留原插件 ABI 和函数调用兼容说明。


插件继续使用原有 `dllinit(Setfunc)`。`plugin.h` 另外提供两个可选导出，旧 DLL 不需要修改：

```cpp
extern "C" __declspec(dllexport) bool dllinit(Setfunc set);
extern "C" __declspec(dllexport) void dlldoc(Setdoc set);
extern "C" __declspec(dllexport) void dllconstants(Setconstant set);
```

宿主加载 DLL 后，依次调用函数注册、常量注册、文档注册。`dlldoc` 接收 `(名称, 说明文本)`；文本可包含参数、约束、换行和例子。`dllconstants` 接收 `(名称, Int值)`。文档显示时会自动附上已解析的函数参数类型及返回类型，不必手写另一份类型声明。

旧 SDK 回调采用 C++ `std::string` ABI，主程序与 DLL 必须使用相同目标架构及兼容的 C++ 标准库；新原生库应使用版本化 C ABI 2，而不是扩展此旧协议。额外导出没有改变原有三参数 `Setfunc`、`void*` 参数数组或结果指针协议。

## 一处维护函数、签名和说明

```cpp
#include "plugin.h"

static bool __cdecl Twice(void* args[], void* result) {
    *static_cast<int*>(result) = 2 * *static_cast<int*>(args[0]);
    return false;
}

static const PluginFunction entries[] = {
    {"Twice", "ii", Twice,
     "Twice(Int value) -> Int: double a value. Example: Twice ( 21 )."}
};

extern "C" __declspec(dllexport) bool dllinit(Setfunc set) {
    RegisterFunctions(set, entries, sizeof(entries) / sizeof(entries[0]));
    return false;
}
extern "C" __declspec(dllexport) void dlldoc(Setdoc set) {
    RegisterDocuments(set, entries, sizeof(entries) / sizeof(entries[0]));
}
```

签名首字符是返回类型，其余是参数类型：`b/c/i/d/s` 对应 Bool/Char/Int/Double/String，参数大写表示引用，如 `bS` 表示返回 Bool、接收 String 引用。C++ 函数的 `bool` 返回值仍由旧协议保留；真正的脚本返回值必须写入 `result` 指向的类型，不能只用 C++ `return` 返回。

没有额外文档的旧插件仍可显示类型签名，并明确说明没有注册扩展文档。重新注册同名函数会清除旧说明，避免展示过期文档。文档、常量与函数注册属于当前运行会话，卸载收尾时清理。

## 查看帮助

```powershell
.\vwtcc.exe --help
.\vwtcc.exe --help console
.\vwtcc.exe --help console ReadLine
.\vwtcc.exe --help teasyx circle
```

命令行查询插件时，会先加载该 DLL 并执行其注册入口，再显示帮助；不会调用被查询的绘图、输入或其他业务函数。

脚本中先加载所需库，再调用：

```text
Prefix
Do Call Load ( & "console" )
Do Call Help ( & "ReadLine" )
Do Call Help ( & "console" )
Do Call Echo ( Call Doc ( & "ReadLine" ) )
```

`Help` 打印说明，`Doc` 返回 String。查询空字符串会列出当前已加载函数与常量；未知主题报告错误。两种执行模式和打包后的独立 EXE 均使用同一注册机制，查询不需要联网。

也可临时覆盖说明或增加脚本主题：

```text
Prefix
Do Call RegisterDoc ( & "MyTopic" & "参数: value$n说明: 自定义文档$n例子: Call Help ( & $"MyTopic$" )" )
Do Call Help ( & "MyTopic" )
```

## 合并后的控制台模块

正式库名为 `io`，源码位于 `lib/io/`。`console` 和 `output` 是兼容别名，三者解析为同一个 `io.dll`。因此重复使用这两个名称不会创建第二套输入缓冲；Echo/Text/Speak 等接口仍可通过显式 Call 调用。

| 函数 | 用途 |
|---|---|
| `Echo(String)` / `EchoLine(String)` / `Flush()` | 原样输出、追加换行、刷新输出 |
| `ReadLine()` / `ReadToken()` | 读取整行或空白分隔的词，返回 String |
| `ReadInt()` / `ReadDouble()` / `ReadBool()` | 读取完整数值或 Bool 词；无效输入和 EOF 报错 |
| `ReadChar()` | 读取一个原始 UTF-8 字节，包含空白；CRLF 作为一个换行处理 |
| `TryReadLine(String&)` / `TryReadChar(Char&)` | 失败返回 False，并保留目标值 |
| `TryReadInt(Int&)` / `TryReadDouble(Double&)` / `TryReadBool(Bool&)` | 失败返回 False，并保留目标值；无效词会被消费 |
| `InputEOF()` / `ClearInput()` / `DiscardLine()` | 查询 EOF、清除流状态、丢弃当前行余下内容 |
| `GetKey()` / `KeyHit()` | 交互式控制台无回显按键及待处理按键查询 |

Bool 输入接受 True/False、true/false、1/0。ReadToken/ReadInt 等保留分隔符；若下一步要读新的一整行，先 DiscardLine。GetKey 的扩展键按 Windows `_getch` 约定先返回 0/224，下一次调用返回键码；它与 KeyHit 需要交互式控制台。

String 返回函数可直接用于 String 表达式，字符串变量仍使用 `@`：

```text
Prefix
Do Call Load ( & "console" )
Do Call Echo ( & "Name: " )
Var String Name & ""
Assign Name Call ReadLine ()
Do Call EchoLine ( + & "Hello, " @ Name )
Exit
```

输入通道独立持有调用者的标准输入句柄，保留自己的解析缓冲；EasyX 的窗口初始化或关闭不会丢弃已预读的数据。图形适配层在调用官方 SDK 前后恢复标准 CRT 流与 Win32 标准句柄，保留管道重定向。输出继续使用共享 CRT 流，以保持与旧插件 printf/std::cout 的写入顺序。
