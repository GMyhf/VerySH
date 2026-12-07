# null

来源：`lib/null/documentation.verysh`。

## Library

库 null。参数列表写在 Call 后的括号中。固定位置参数全部必填，没有省略时的默认值；接口明确说明的 0、空字符串等特殊值是必须传入的值。每个函数的返回类型、引用写回和完整初始化/释放示例见对应帮助。

## ABC

用途：旧数值示例：先把 Numerator/Divisor 向零截断为 Int，再判断 Limit 是否大于等于该商。

参数：
| 参数 | 类型 | 必填 | 默认值 | 含义 |
| --- | --- | --- | --- | --- |
| Numerator | Int | 是 | 无，必须显式传入 | 被除数 Int。 |
| Divisor | Double | 是 | 无，必须显式传入 | 除数 Double，必须非零且商可装入 Int。 |
| Limit | Double | 是 | 无，必须显式传入 | 比较上限 Double。 |


返回值：Bool。Bool；本例 6>=5 为 True。


完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Do Call Load ( & "null" )
Do Call EchoLine ( $ Call ABC ( 10 2.0 6.0 ) )
```
