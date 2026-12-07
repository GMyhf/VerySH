# python/module.verysh

来源：`modules/python/module.verysh`。

## Library

Python 基础总库，无函数实参或返回值；它导出子库命名空间。
可选子库：Basic、Json、Math、Time、Path、Files、Collections、Random、Text（含 Regex）、OpenAI。
Import 的别名可自定，From 每增加一层就选择一个子库。
完整示例：
```verysh
Prefix
Do Call Load ( & "io" )
Import M & "python"
Do Call EchoLine ( $ Call From From M Math Sqrt ( 9.0 ) )
Do Call EchoLine ( Call From From M Json Dumps ( Map ( Pair & "ok" True ) ) )
```

## Basic

Basic 子库，使用 From Py Basic 选择。

## Json

Json 子库，使用 From Py Json 选择。

## Math

Math 子库，使用 From Py Math 选择。

## Time

Time 子库，使用 From Py Time 选择。

## Path

Path 子库，使用 From Py Path 选择。

## Files

Files 子库，使用 From Py Files 选择。

## Collections

Collections 子库，使用 From Py Collections 选择。

## Random

Random 子库，使用 From Py Random 选择。

## Text

Text 子库，使用 From Py Text 选择。

## OpenAI

OpenAI 子库，使用 From Py OpenAI 选择。
