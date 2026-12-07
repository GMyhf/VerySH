# 结构体与面向对象

类型、参数和函数体统一使用列表语法。源文件以 Prefix 开头；没有 EndStruct、EndClass 或 EndDef。

## Struct：值类型

```text
Prefix
Struct Vec2 (
    Field Int X
    Field Int Y
)
Var Vec2 A New Vec2 ( 2 3 )
Var Vec2 B A
Assign Member X B 9
# A.X 为 2，B.X 为 9。
```

字段默认为对应类型的零值。`New Vec2 ()` 使用全部默认值；传参时必须按声明顺序提供全部字段。结构体赋值、参数及返回值会复制字段，其中的类字段共享引用。结构体不支持方法或继承；直接或间接按值包含自身会报错。

结构体内部的 Struct 字段递归按值复制，String 也按值保存；List、Map 和 Class 字段保留引用身份。通过这些字段修改容器元素或类实例，其他持有同一引用的对象会看到变化；给副本的字段重新赋一个新容器或新实例，则只改变该副本的字段。Any 包装结构体时同样遵循结构体值复制规则。

0.7.17 修复了同类型赋值移动路径绕过结构体复制的问题，覆盖变量初始化、Assign、数组元素及对象字段赋值。基础值和引用对象继续保留快速路径；数值、循环、函数和 Map 的现有融合优化保持启用。可运行示例见 `samples/struct_copy.verysh`。

## Class：引用类型

```text
Class Counter (
    Private Field Int Value
    Init ( Int Start ) (
        Assign Member Value Self Start
    )
    Public Def Int Add ( Int N ) (
        Assign Member Value Self + Member Value Self N
        Return Member Value Self
    )
    Document Add & "累加 N。示例：Call Member Add C ( 2 )。"
)
Var Counter C New Counter ( 10 )
Do Call EchoLine ( $ Call Member Add C ( 2 ) )
```

Init 的两个列表分别是参数声明与正文，没有名称或返回类型；构造器公开且不可 Return。没有 Init 时使用无参数默认构造。方法和全局函数均使用 Def。Self 是当前实例。

`Call Member 方法名 对象 ( 实参 … )` 先计算接收对象，再从左到右计算实参。`Member 字段名 对象` 读取字段，也可作为 Assign 或插件引用参数的目标。嵌套读取写成 `Member X Member Position Self`。

Public 对所有调用者可见，Protected 对本类和派生类可见，Private 只对声明类可见。Class 成员默认 Private，Struct 字段必须公开。每个访问修饰符只作用于下一项声明。

类变量、参数和返回值共享对象身份。派生对象赋给基类变量仍保留实际类型，成员访问按声明类型检查接口，方法按实际类型动态分派。

## 继承与多态

```text
Class Actor (
    Protected Field Int Health
    Init () ( Assign Member Health Self 3 )
    Public Def String Name () ( Return & "Actor" )
)
Class Tank Extends Actor (
    Public Override Def String Name () (
        Return + Call Member Name Base () & ":Tank"
    )
)
Var Actor A New Tank ()
Do Call EchoLine ( Call Member Name A () )
# 输出 Actor:Tank。
```

重写必须标注 Override，并保持参数、返回类型及不更严格的可见性。Base 跳过动态分派，调用直接基类的方法。基类无参数构造先执行，再执行派生类构造；当前要求基类构造无参数。

字段不能与继承字段同名，不支持多重继承、泛型、接口、重载、静态成员或用户析构。

## 数组、空引用与生命周期

```text
Var Vec2 @ Positions [ 2 ]
Var Counter @ Counters [ 2 ]
Assign Counters [ 0 ] New Counter ( 0 )
Assign Member X Positions [ 0 ] 7
```

结构体数组逐个初始化，类数组默认为 Null。`IsNull 对象` 检查空引用，`IsA 类型 对象` 检查实际类型，Null 的 IsA 为 False。结构体支持按值比较，类按实例身份比较；对象不隐式参与数值运算。

对象堆可以回收不可达的循环引用；程序或 DLL 卸载时清理对象。工作线程使用独立对象堆，通过 String 消息通信。跨文件类型和函数可向前引用；Import 检查循环引用和重复定义。DLL 对外接口仍只支持五种基础类型，内部可以使用自定义类型。

可运行示例：`samples/objects.verysh`、`samples/modules/actors.verysh`、`samples/libraries/counters.verysh`。

跨模块类型使用 `Var From Actors Tank T New From Actors Tank ( 1 2 )`；类型须由 Actors 文件通过 `Export ( Tank )` 公开。容器和错误与对象共享生命周期机制，详见 [模块、错误与容器](EXTENSIONS.md)。
