# 前缀结构体和面向对象

自定义类型用于 Prefix 脚本，直接运行、独立 EXE 和 DLL 内部使用相同语义。已有基础类型、函数、插件和按行脚本继续兼容。

## Struct：按值复制的数据

```text
Struct Vec2
    Field Int X
    Field Int Y
EndStruct

Var Vec2 A New ( Vec2 , 2 , 3 )
Var Vec2 B A
Assign Member X B 9
# A.X 仍为 2，B.X 为 9。
```

Field 后依次为类型和名字，默认值为对应类型的零值：数值 0、Bool False、String 空字符串、结构体逐字段初始化、类引用 Null。`New ( Vec2 )` 使用默认值；有参数时必须按声明顺序提供全部字段。

结构体字段全部公开，可嵌套其它结构体和类引用；赋值、参数传递及返回值会复制结构体内容。其中的类字段仍引用同一个对象。结构体不定义方法或继承，需要行为时使用 Class。直接或间接按值包含自身会被拒绝，防止无限展开。

## Class：封装数据与方法

```text
Class Counter
    Private Field Int Value
    Init Int Start EndDef
        Assign Member Value Self Start
    Public Def Int Add Int N EndDef
        =-= Assign Member Value Self + Member Value Self N
            Return Member Value Self
    Document Add & "累加 N 并返回结果。示例：Call Add ( C , 2 )。"
EndClass

Var Counter C New ( Counter , 10 )
Do EchoLine ( $ Call Add ( C , 2 ) )
```

- `Init 参数列表 EndDef 一条语句` 是构造函数，参数规则沿用 Def；构造函数不能显式 Return。没有 Init 时使用无参数默认构造。本轮 Init 固定为公开，不支持 Private/Protected 构造或 Override Init。
- `Self` 是当前实例，方法使用既有 Def 和 Return 语法。
- `Call 方法名 ( 对象 , 参数... )` 是方法调用；对象作为第一个参数，避免与普通函数的括号产生歧义。普通函数仍写 `Name ( 参数... )`。
- `Member 字段名 对象表达式` 读取字段，也可作为 Assign 或插件引用参数的目标。嵌套访问写 `Member X Member Position Self`。
- Public 可从外部访问；Protected 允许本类和派生类；Private 只允许声明该成员的类。每个访问修饰符只作用于紧随的一项声明，Class 未标注的成员默认为 Private。

类变量和类参数保存引用。`Assign B A` 后，A 与 B 指向同一实例；将派生对象赋给基类变量也保留实际类型。成员访问根据声明类型检查接口，调用方法时根据实际类型分派。

## 单继承和多态

```text
Class Actor
    Protected Field Int Health
    Init EndDef Assign Member Health Self 3
    Public Def String Name EndDef Return & "Actor"
EndClass

Class Tank Extends Actor
    Public Override Def String Name EndDef
        Return + Call Name ( Base ) & ":Tank"
EndClass

Var Actor A New ( Tank )
Do EchoLine ( Call Name ( A ) )
# 输出 Actor:Tank。
```

方法按实例实际类型调用，重写必须显式标注 Override，并保持参数、返回类型及不更严格的可见性。`Call 方法 ( Base , 参数... )` 跳过动态分派，调用直接基类版本；Base 只在有基类的方法中可用。

字段不能在派生类中同名重声明。基类的无参数构造先执行，随后执行派生类 Init；这一版要求用于继承的基类构造不带参数。暂不提供多重继承、接口、泛型、重载、静态成员或用户析构函数。

## 类型、数组和生命周期

自定义类型可用于 Var、数组、Def 参数及返回类型；跨文件类型和函数可向前引用。仍然使用 Import 合并并检查重复定义与循环引用。

```text
Var Vec2 @ Positions [ 2 ]
Var Counter @ Counters [ 2 ]
Assign Counters [ 0 ] New ( Counter , 0 )
Assign Member X Positions [ 0 ] 7
```

结构体数组每个元素独立初始化；类数组默认都是 Null，需显式 New。`IsNull 对象` 检查空引用，`IsA 类型 对象` 检查实际类型，Null 的 IsA 结果为 False。读取 Null 的字段或调用其方法会报告脚本错误。

结构体 `==/!=` 按字段值比较，类按实例身份比较；对象不隐式参与数值运算。用 `$ 对象` 获得类型和实例标识的简要文字，不展开私有状态。

对象保存在各运行状态独立的堆中，支持回收不可达的循环引用；程序或 DLL 卸载时清理剩余对象。成员赋值目标和插件引用参数会保留其所属对象，避免表达式中重新赋值或回收造成悬空引用。工作线程只能使用自己的对象，通过既有 String 参数与队列通信，不共享对象指针。

完整示例：`samples/objects.verysh` 与 `samples/modules/actors.verysh`。运行：`vwtcc samples/objects.verysh`；用 Help 查看类、方法和源码 Document 声明的说明。
