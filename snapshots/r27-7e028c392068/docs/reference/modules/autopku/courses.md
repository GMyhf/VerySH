# autopku/courses.verysh

来源：`modules/autopku/courses.verysh`。

## Library

课程子库。以下调用会连接教学网，请先在系统终端执行 pku3b init；不需要另写 config 文件。

## Timetable

参数契约：
无参数，仍须传入空列表 ()。

返回类型：Any（具体返回内容见下方）。

用途：查询当前账户的课表，会联网。
参数：无，写 ()。
返回：Any，内容是 pku3b coursetable --raw 的实际 JSON 数据：JSON 对象对应 Map、数组对应 List。这里不假定其字段；可以先打印整个结果。未登录、网络失败时抛出 Error。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var Any Schedule Call From From PKU Courses Timetable ()
Do Call EchoLine ( $ Schedule )
```

## Selected

参数契约：
无参数，仍须传入空列表 ()。

返回类型：String（具体返回内容见下方）。

用途：查询选课结果，会联网。
参数：无，写 ()。
返回：String，是 pku3b syllabus show 的文本，已去除终端颜色代码。未登录或查询失败时抛出 Error。

完整示例（VerySh）：
```verysh
Prefix
Do Call Load ( & "io" )
Import PKU & "autopku"
Var String Courses Call From From PKU Courses Selected ()
Do Call EchoLine ( @ Courses )
```
