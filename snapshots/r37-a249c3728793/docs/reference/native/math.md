# math

来源：`lib/math/documentation.verysh`。

## Library

库 math。参数列表写在 Call 后的括号中。固定位置参数全部必填，没有省略时的默认值；接口明确说明的 0、空字符串等特殊值是必须传入的值。每个函数的返回类型、引用写回和完整初始化/释放示例见对应帮助。

## sin

用途：计算正弦。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Radians | Double | 是 | 无，必须显式传入 | 角度，单位为弧度，π 弧度等于 180°。 |


返回值：Double。计算所得 Double；反三角函数返回弧度。无效域可能产生 NaN，而不一定抛出 Error。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "math" )
Do Call EchoLine ( $ Call sin ( 0.5 ) )
```

## cos

用途：计算余弦。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Radians | Double | 是 | 无，必须显式传入 | 角度，单位为弧度，π 弧度等于 180°。 |


返回值：Double。计算所得 Double；反三角函数返回弧度。无效域可能产生 NaN，而不一定抛出 Error。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "math" )
Do Call EchoLine ( $ Call cos ( 0.5 ) )
```

## tan

用途：计算正切。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Radians | Double | 是 | 无，必须显式传入 | 角度，单位为弧度，π 弧度等于 180°。 |


返回值：Double。计算所得 Double；反三角函数返回弧度。无效域可能产生 NaN，而不一定抛出 Error。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "math" )
Do Call EchoLine ( $ Call tan ( 0.5 ) )
```

## Asin

用途：计算反正弦。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Double | 是 | 无，必须显式传入 | 正弦值，范围 -1.0—1.0。 |


返回值：Double。计算所得 Double；反三角函数返回弧度。无效域可能产生 NaN，而不一定抛出 Error。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "math" )
Do Call EchoLine ( $ Call Asin ( 0.5 ) )
```

## Acos

用途：计算反余弦。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Double | 是 | 无，必须显式传入 | 余弦值，范围 -1.0—1.0。 |


返回值：Double。计算所得 Double；反三角函数返回弧度。无效域可能产生 NaN，而不一定抛出 Error。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "math" )
Do Call EchoLine ( $ Call Acos ( 0.5 ) )
```

## Atan

用途：计算反正切。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Double | 是 | 无，必须显式传入 | 要计算反正切的实数。 |


返回值：Double。计算所得 Double；反三角函数返回弧度。无效域可能产生 NaN，而不一定抛出 Error。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "math" )
Do Call EchoLine ( $ Call Atan ( 0.5 ) )
```

## Max

用途：取两个数的较大者。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | Double | 是 | 无，必须显式传入 | 参与比较的第一个 Double 数值。 |
| Right | Double | 是 | 无，必须显式传入 | 参与比较的第二个 Double 数值。 |


返回值：Double。计算所得 Double；反三角函数返回弧度。无效域可能产生 NaN，而不一定抛出 Error。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "math" )
Do Call EchoLine ( $ Call Max ( 2.0 3.0 ) )
```

## Min

用途：取两个数的较小者。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Left | Double | 是 | 无，必须显式传入 | 参与比较的第一个 Double 数值。 |
| Right | Double | 是 | 无，必须显式传入 | 参与比较的第二个 Double 数值。 |


返回值：Double。计算所得 Double；反三角函数返回弧度。无效域可能产生 NaN，而不一定抛出 Error。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "math" )
Do Call EchoLine ( $ Call Min ( 2.0 3.0 ) )
```

## sqrt

用途：计算平方根。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Value | Double | 是 | 无，必须显式传入 | 要开平方的非负数。 |


返回值：Double。计算所得 Double；反三角函数返回弧度。无效域可能产生 NaN，而不一定抛出 Error。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "math" )
Do Call EchoLine ( $ Call sqrt ( 9.0 ) )
```
