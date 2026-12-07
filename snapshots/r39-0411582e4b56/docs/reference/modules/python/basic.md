# python/basic.verysh

来源：`modules/python/basic.verysh`。

## Library

Python 标准库前缀封装；具体功能、参数和示例见各函数帮助。
参数：模块命名空间本身没有函数参数。
默认值：导入别名由你选取，不存在隐式别名；下例使用 M。
返回值：Import 是声明，之后用 Call From M 函数 ( 实参 )。
需要可用的 64 位 Python 工作进程。
完整导入示例（只导入，不触发网络或窗口操作）：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( & "模块已导入，请从左侧选择具体函数查看完整例子。" )
```

## ImportModule

用途：Python 对象桥接：ImportModule。对象句柄使用后调用 Release；Python 异常转为 Error。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Name | String | 是 | 无，必须显式传入 | 可导入的 Python 模块名，如 math、json；标准库无需另装，第三方包须安装在工作进程使用的解释器中。 |

返回值：PythonObject。PythonObject，代表模块；不是 VerySh Module。

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Var PythonObject Mod Call From M ImportModule ( & "math" )
Do Call EchoLine ( Call From M TypeName ( Mod ) )
Do Call From M Release ( Mod )
```

## GetAttr

用途：Python 对象桥接：GetAttr。对象句柄使用后调用 Release；Python 异常转为 Error。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Object | PythonObject | 是 | 无，必须显式传入 | 已经创建的 Python 对象句柄；用完后 Release，不能使用已释放句柄。 |
| Path | List | 是 | 无，必须显式传入 | 属性路径 List，每项为 String，例如 List ( & "sqrt" )；不是磁盘路径。 |

返回值：Any。基础值映射为 VerySh 值；复杂属性返回需释放的 PythonObject。

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Var PythonObject Mod Call From M ImportModule ( & "math" )
Var Any Pi Call From M GetAttr ( Mod List ( & "pi" ) )
Do Call EchoLine ( $ Pi )
Do Call From M Release ( Mod )
```

## Invoke

用途：Python 对象桥接：Invoke。对象句柄使用后调用 Release；Python 异常转为 Error。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Callable | PythonObject | 是 | 无，必须显式传入 | GetAttr 返回的 Python 函数或构造函数句柄。 |
| Args | List | 是 | 无，必须显式传入 | 位置实参 List，按目标 Python 函数声明顺序填写；没有实参也写 List ()。 |
| Keywords | Map | 是 | 无，必须显式传入 | 关键字实参 Map；键为 Python 参数名称的 String，无关键字时写 Map ()。 |

返回值：Any。示例输出 3.0；异步结果会自动等待完成。

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Var PythonObject Mod Call From M ImportModule ( & "math" )
Var PythonObject Fn Call From M GetAttr ( Mod List ( & "sqrt" ) )
Do Call EchoLine ( $ Call From M Invoke ( Fn List ( 9 ) Map () ) )
Do Call From M Release ( Fn )
Do Call From M Release ( Mod )
```

## InvokeMember

用途：Python 对象桥接：InvokeMember。对象句柄使用后调用 Release；Python 异常转为 Error。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Object | PythonObject | 是 | 无，必须显式传入 | 已经创建的 Python 对象句柄；用完后 Release，不能使用已释放句柄。 |
| Path | List | 是 | 无，必须显式传入 | 属性路径 List，每项为 String，例如 List ( & "sqrt" )；不是磁盘路径。 |
| Args | List | 是 | 无，必须显式传入 | 位置实参 List，按目标 Python 函数声明顺序填写；没有实参也写 List ()。 |
| Keywords | Map | 是 | 无，必须显式传入 | 关键字实参 Map；键为 Python 参数名称的 String，无关键字时写 Map ()。 |

返回值：Any。示例输出 8.0；也可调用类的构造函数或对象方法。

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Var PythonObject Mod Call From M ImportModule ( & "math" )
Do Call EchoLine ( $ Call From M InvokeMember ( Mod List ( & "pow" ) List ( 2 3 ) Map () ) )
Do Call From M Release ( Mod )
```

## Release

用途：Python 对象桥接：Release。对象句柄使用后调用 Release；Python 异常转为 Error。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Object | PythonObject | 是 | 无，必须显式传入 | 已经创建的 Python 对象句柄；用完后 Release，不能使用已释放句柄。 |

返回值：Bool。成功返回 True；重复释放或无效句柄抛出 Error。

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Var PythonObject Mod Call From M ImportModule ( & "math" )
Do Call EchoLine ( $ Call From M Release ( Mod ) )
# 此后不再访问 Mod。
```

## Iterate

用途：Python 对象桥接：Iterate。对象句柄使用后调用 Release；Python 异常转为 Error。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Any | 是 | 无，必须显式传入 | 要遍历的 List、String、Map 或 Python 可迭代对象；Map 遍历键。 |

返回值：PythonObject。可用 Next 读取的 PythonObject；同步和异步迭代器均可。

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Var PythonObject Iter Call From M Iterate ( List ( 10 20 ) )
Do Call EchoLine ( $ Call From M Next ( Iter ) )
Do Call From M Release ( Iter )
```

## Next

用途：Python 对象桥接：Next。对象句柄使用后调用 Release；Python 异常转为 Error。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Iterator | PythonObject | 是 | 无，必须显式传入 | Iterate 返回的 PythonObject 迭代器句柄。 |

返回值：Map。Map；未结束含 done=False、value，结束只含 done=True，此时不要读取 value。示例依次输出 10、True。

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Var PythonObject Iter Call From M Iterate ( List ( 10 ) )
Var Map First Call From M Next ( Iter )
Do Call EchoLine ( $ MapGet First & "value" )
Var Map End Call From M Next ( Iter )
Do Call EchoLine ( $ MapGet End & "done" )
Do Call From M Release ( Iter )
```

## Await

用途：Python 对象桥接：Await。对象句柄使用后调用 Release；Python 异常转为 Error。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Object | PythonObject | 是 | 无，必须显式传入 | PythonObject；若指向 awaitable 则等待完成，普通对象直接返回。通常 Invoke / InvokeMember 已自动等待。 |

返回值：Any。等待完成的结果；可序列化结果映射为 VerySh 值，其余返回新的对象句柄。

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Var PythonObject Mod Call From M ImportModule ( & "math" )
Var Any Resolved Call From M Await ( Mod )
Do Call EchoLine ( $ Call From M GetAttr ( Resolved List ( & "pi" ) ) )
Do Call From M Release ( Resolved )
Do Call From M Release ( Mod )
```

## SetAttr

用途：Python 对象桥接：SetAttr。对象句柄使用后调用 Release；Python 异常转为 Error。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Object | PythonObject | 是 | 无，必须显式传入 | 已经创建的 Python 对象句柄；用完后 Release，不能使用已释放句柄。 |
| Name | String | 是 | 无，必须显式传入 | 要设置的单个 Python 属性名，如 score；不是属性路径列表。 |
| Value | Any | 是 | 无，必须显式传入 | 写入属性的新值；本例为 Int 42。 |

返回值：Bool。成功返回 True；只读属性或不允许设置属性的对象会抛出 Error。

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Var PythonObject Types Call From M ImportModule ( & "types" )
Var PythonObject Item Call From M InvokeMember ( Types List ( & "SimpleNamespace" ) List () Map () )
Do Call From M SetAttr ( Item & "score" 42 )
Do Call EchoLine ( $ Call From M GetAttr ( Item List ( & "score" ) ) )
Do Call From M Release ( Item )
Do Call From M Release ( Types )
```

## Len

用途：字符串、List、Map 或 Python 对象长度。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Any | 是 | 无，必须显式传入 | 要计数的 String、List、Map 或 Python 容器；Python 字符串按 Unicode 字符计数。 |

返回值：Long。3

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M Len ( List ( 10 20 30 ) ) )
```

## ToInt

用途：按 Python 规则转换整数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Any | 是 | 无，必须显式传入 | 整数、浮点数或可解析的十进制文本；不能解析时抛出 Error。 |

返回值：Long。42

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M ToInt ( & "42" ) )
```

## ToDouble

用途：按 Python 规则转换浮点数。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Any | 是 | 无，必须显式传入 | 数字或可解析的浮点文本。 |

返回值：Double。3.5

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M ToDouble ( & "3.5" ) )
```

## ToString

用途：按 Python 规则转换字符串。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Any | 是 | 无，必须显式传入 | 要按 Python str 规则转成文本的值。 |

返回值：String。42

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M ToString ( 42 ) )
```

## ToBool

用途：按 Python 规则判断真值。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Any | 是 | 无，必须显式传入 | 按 Python 真值规则判断的值：空容器、空文本、0 和 Null 为 False。 |

返回值：Bool。False

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M ToBool ( List () ) )
```

## ToList

用途：把可迭代对象转换为 List。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Any | 是 | 无，必须显式传入 | 要展开成列表的可迭代值，例如文本、Map 的键或迭代器。 |

返回值：List。List(a,b,c)

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M ToList ( & "abc" ) )
```

## Sum

用途：求数值列表之和。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Values | List | 是 | 无，必须显式传入 | 要相加的数值 List，不接受混合文本。 |

返回值：Any。6

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M Sum ( List ( 1 2 3 ) ) )
```

## Sorted

用途：返回排序后的新列表。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Values | List | 是 | 无，必须显式传入 | 元素可互相比较的 List；不修改原 List。 |

返回值：List。升序的新 List

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M Sorted ( List ( 3 1 2 ) ) )
```

## Enumerate

用途：返回 [索引, 值] 列表。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Values | List | 是 | 无，必须显式传入 | 要附加从 0 开始索引的 List。 |

返回值：List。由 [索引, 值] 两项 List 组成的新 List

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M Enumerate ( List ( & "a" & "b" ) ) )
```

## Range

用途：构造整数序列，不包含 Stop；Step 不可为零。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Start | Int | 是 | 无，必须显式传入 | 序列起点，包含此值。 |
| Stop | Int | 是 | 无，必须显式传入 | 序列终点，不包含此值。 |
| Step | Int | 是 | 无，必须显式传入 | 每次增加的步长，允许负数，不可为 0；没有省略参数的重载。 |

返回值：List。List (1,3,5)

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M Range ( 1 6 2 ) )
```

## TypeName

用途：返回 Python 类型名。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Any | 是 | 无，必须显式传入 | 要观察其 Python 类型名称的值；基础值会先映射到 Python。 |

返回值：String。int

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M TypeName ( 42 ) )
```

## GetItem

用途：按 Python 索引或键读取对象。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Object | Any | 是 | 无，必须显式传入 | 待索引的 List、Map、String 或 Python 可索引对象。 |
| Key | Any | 是 | 无，必须显式传入 | List/String 用从 0 开始的整数索引，支持负索引；Map 用实际键。 |

返回值：Any。20

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M GetItem ( List ( 10 20 ) 1 ) )
```

## Contains

用途：判断容器是否包含值。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Object | Any | 是 | 无，必须显式传入 | 待查询的容器；Map 检查键，String 检查子串。 |
| Value | Any | 是 | 无，必须显式传入 | 要查找的元素；本例检查整数 20。 |

返回值：Bool。True

运行条件：Python 3.10+ 64 位工作进程；使用后释放 PythonObject。Python 异常携带 traceback 转为 VerySh Error。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python/basic.verysh"
Do Call EchoLine ( $ Call From M Contains ( List ( 10 20 ) 20 ) )
```
