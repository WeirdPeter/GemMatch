# 宝石消消乐 · C++17

数据结构综合实训项目。玩家在 8×8 棋盘上交换相邻宝石，完成直线、环形、L 形或 T 形匹配。支持自定义关卡、无尽模式、连续消除、撤销与重做。

**快速体验**　下载并解压源码，用浏览器打开 [index.html](index.html)。首次进入默认关卡，交换第二行第 4、5 列，四轮依次得到 30、60、90、120 分，合计 300 分。

| 模块 | 文件 | 实现 |
| --- | --- | --- |
| 规则与状态 | [game.cpp](game.cpp) | 二维数组、位集合、广度优先搜索、消除队列与双栈 |
| Windows 端 | [desktop.cpp](desktop.cpp) | Win32 窗口、GDI+ 绘制和事件处理 |
| 网页端 | [game.js](game.js) | 与 WebAssembly 交换棋盘数据 |
| 验证 | [test.cpp](test.cpp) · [测试摘要](results.txt) | 边界、交叉匹配、级联和状态回退 |

## 原生 Windows 程序

课程提交包中可双击「宝石消消乐.exe」。从 GitHub 下载源码后请按下文编译。程序使用 Win32 接收鼠标键盘消息，使用 GDI+ 绘图，直接链接 game.cpp。无需浏览器、WebView 或额外资源文件。桌面战绩位于 %LOCALAPPDATA%\GemMatch\scores.dat，与手机版独立。

模式选择中点击数值后直接输入数字，也可按上下方向键。Esc 取消或返回。重启程序后第一次开始使用固定种子 2，后续新局随机。默认关卡、中档下，第二行第四、五列交换后可得 300 分。

源代码在 desktop.cpp，资源清单在 assets.rc。配置 MinGW 的 g++ 和 windres 后在仓库根目录运行 build.bat，将在上级目录生成 Gems.exe。desktop.cpp 已包含 game.cpp，不要重复编译。发布版使用 MinGW 6.3.0，目标为 Windows x86，兼容支持 32 位程序的 Windows x64 系统。

桌面自测：在编译参数中增加 -DSELFTEST，使用不同输出文件名。运行该测试版会在当前目录生成界面截图，退出码 0 表示通过，不改动真实战绩。

## 浏览器与手机


用现代浏览器打开 index.html。手机可单独复制该文件。网页已内嵌编译结果与图片，不需要服务器。浏览器必须启用 JavaScript 与 WebAssembly。

## 源码分工

- game.cpp 是游戏模型。Board 保存二维数组，Game::scan 使用四邻接 BFS 和 64 位集合，Game::move 生成逐轮动画数据。past 和 future 是两个容量 100 的快照栈。
- game.wasm 由 game.cpp 编译。game.js 负责把输入传给 C++，并读取 WebAssembly 内存。index.html 管理显示、动画、触控和本地战绩。
- test.cpp 直接包含 game.cpp，独立编译时只传 test.cpp。test.js 检查浏览器桥接接口。

## Windows PowerShell 原生测试

在仓库根目录执行以下命令，返回码 0 表示通过。失败时返回 test.cpp 中的断言行号。

    g++ -std=c++17 -O2 test.cpp -o test.exe
    ./test.exe
    $LASTEXITCODE

## 重新构建网页

使用 Zig 0.13.0 提供的 Clang C++ 前端，以及 Node.js。修改核心后执行下列命令，最后一步会把新编译的模块和桥接代码嵌入现有网页。

    zig c++ -target wasm32-freestanding -std=c++17 -O2 -fno-exceptions -fno-rtti -nostdlib '-Wl,--no-entry' -rdynamic game.cpp -o game.wasm
    node test.js
    node embed.js

原生回归测试和网页共用同一份 C++ 核心。网页版界面需要浏览器，test.exe 是测试程序。

