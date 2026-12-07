# 联机坦克大战

两名玩家的简易立体坦克对战。源模块采用隔离的 Import：Rules 拥有战斗状态，Network 公开线程入口，Render 公开绘图函数；调用方通过 From 访问各自的导出列表。所有源文件使用统一列表语法：`Def 类型 名字 ( 参数 ) ( 正文 )`、`Call 函数 ( 实参 )`，循环和分支直接包含语句列表。游戏规则、输入处理、状态同步和绘图均由前缀脚本实现；C++ 插件只提供 socket、线程队列及 OpenGL 基础接口。

从工程根目录运行：

```powershell
.\build.ps1
.\samples\tanks\play.ps1
```

默认启动一个服务端、两个图形客户端。点击要操作的窗口，用 WASD 或方向键移动，空格开火，Esc 或关闭窗口退出。蓝色为玩家 1，橙色为玩家 2；窗口标题显示自己编号与比分。每辆坦克有 3 点生命，炮弹命中扣血，击毁后原地阵营重生，对手加 1 分。墙壁阻挡移动和炮弹，坦克之间也有碰撞。

本机两个窗口需要切换焦点操作；两台电脑在局域网连接可同时控制各自的坦克。当前固定两名玩家，不提供观战、重新匹配或断线重连。服务器等待第二名玩家最多 30 秒；任一玩家离开会结束本轮。默认端口 19876。

## 局域网

服务端电脑：

```powershell
.\samples\tanks\play.ps1 -Mode Host -Port 19876
```

两名玩家分别运行，Server 改为服务端实际局域网 IPv4：

```powershell
.\samples\tanks\play.ps1 -Mode Join -Server 192.168.1.10 -Port 19876
```

也可直接启动：

```powershell
.\vwtcc.exe samples\tanks\server.verysh 19876
.\vwtcc.exe samples\tanks\client.verysh ws://127.0.0.1:19876/tanks
```

监听使用 `0.0.0.0`，通信为 IPv4 `ws://`。Windows 网络配置需允许该端口的局域网连接；本示例没有认证和加密，面向本机及受信任局域网。

## 独立 EXE

```powershell
.\tools\build_tanks.ps1
```

生成 `.cache/tanks-release/server.exe` 和 `client.exe`。所有被引用的脚本、函数及使用的 DLL 都已打包；可只复制这两个 EXE 到空目录后运行：

```powershell
.\server.exe 19876
.\client.exe ws://127.0.0.1:19876/tanks
# 再启动一个 client.exe
```

编译脚本会复制源文件到构建目录并加入 `Prefix` / `Compile True` 文件头，不修改随附脚本。生成物只依赖 Windows 系统库和图形驱动。

## 自动对战与画面检查

```powershell
python tests/tanks_check.py
```

会在空闲本机端口启动服务端和两个自动开火的无窗口客户端，检查状态、命中、生命、计分和退出；再在无原始脚本/DLL 的空目录运行独立 EXE，并验证真实图形客户端的窗口输入、移动与画面。

手动启动自动客户端可用：

```powershell
.\vwtcc.exe samples\tanks\server.verysh 19876 150
.\vwtcc.exe samples\tanks\client.verysh ws://127.0.0.1:19876/tanks headless 120
# 第二个自动客户端同样启动
```

服务端可选第二个参数为模拟 tick 上限；客户端可选第二个参数 `headless` 启用无窗口自动开火，第三个参数为收到快照数上限。图形客户端第二参数使用 `window`，可选第四参数为退出时保存的 BMP 路径。

## 文件分工

| 文件 | 作用 |
|---|---|
| server.verysh | 创建主线程世界状态，30 Hz 模拟，接收指令并发布快照 |
| network.verysh | Def 网络线程，持有监听与连接句柄，通过队列和主线程交换消息 |
| rules.verysh | 移动、碰撞、发射、命中、重生、计分及序列化 |
| client.verysh | 命令行、输入、网络收发、窗口循环和自动模式 |
| render.verysh | OpenGL 方块坦克、炮管、生命条、墙体和炮弹 |

服务端只接受玩家自己的按键掩码和递增序号，不接受客户端指定位置、血量或比分。数据格式是 `|` 分隔的短文本；服务端忽略不合法的整数字段、掩码和过期指令。网络线程批量排空快照队列后只发送最新状态，避免积压旧画面。该 demo 使用直连、完整快照及约 30 Hz 更新，没有延迟补偿、预测、插值或互联网部署功能。
