#ifndef VERYSH_LANGUAGE_DOCS_H
#define VERYSH_LANGUAGE_DOCS_H
static const char* LanguageSyntaxDocumentation=R"VERYSH(
VerySh 基础语法（主程序内置文档）
Prefix：启用前缀语法。可选的 Compile True 独占下一行，编译独立 EXE。
=-= 语句甲 语句乙：依次运行两条语句；可递归组合。
Var Int X 0 / Assign X + X 1：声明与赋值；类型含 Bool Char Int Double String。
Var Int @ Grid [ 8 , 6 ] / Grid [ 1 , 2 ]：多维数组。
Do 函数 ( 参数 , 参数 )：调用并忽略结果；表达式中的调用省略 Do。
If 条件 真语句 假语句 / While 条件 语句 / Scope 语句。
Break 退出循环，Gap 继续下一轮，Nop 空语句，Exit 结束程序。
Def Int Add Int A Int B EndDef Return + A B：函数与返回值。
Import & "relative/file.verysh"：相对当前源文件引用；去重并检测循环。
& "文本"：字符串；@ S：读取字符串变量；$ 表达式：转为文字；+ 连接字符串。
字符串转义：$n 换行，$t 制表，$$ 美元符号，$" 双引号。
# 行注释；## 成对块注释。除文件头外换行仅用于排版。

Struct Vec2 Field Int X Field Int Y EndStruct：值类型，字段默认为零值。
Var Vec2 P New ( Vec2 , 2 , 3 )：创建结构体；New ( Vec2 ) 使用全部默认值。
Class Counter
 Private Field Int Value
 Init Int Start EndDef Assign Member Value Self Start
 Public Def Int Add Int N EndDef
  =-= Assign Member Value Self + Member Value Self N Return Member Value Self
EndClass
Var Counter C New ( Counter , 10 ) / Do Call Add ( C , 2 )：类实例与方法。
Member 字段 对象：成员读取；Assign Member 字段 对象 值：成员赋值。
类按引用传递；Self 当前对象；Public/Protected/Private 控制成员可见性。
Class Child Extends Parent ... EndClass：单继承；Override Def 显式重写。
Call 方法 ( Base , 参数 )：直接调用基类版本。当前基类 Init 必须无参数。
Null、IsNull 对象、IsA 类型 对象：空引用及类型判断。

Document 主题 & "说明、参数和示例"：在源文件中注册文档。
类中 Document 方法名 & "说明" 自动注册为 类名.方法名。
Document Library & "库说明"：库级文档；随编译产物嵌入。
Help ( & "主题" ) 显示，Doc ( & "主题" ) 返回文档；Help ( & "syntax" ) 查看本页。
Library & "calc" / Export Add：声明库及公开函数；vwtcc --dll calc.verysh 导出 DLL。
DLL 对外使用基础类型，可在内部使用类、结构体、Import 和其它库。
Load ( & "io" )：合并输入输出；output/console 是兼容别名。
命令行：vwtcc script.verysh [参数...] / --compile-only / --dll / --help [库 [函数]]。
)VERYSH";
#endif
