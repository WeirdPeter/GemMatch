# 宝石消消乐 · C++17

用现代浏览器打开 Gems/index.html。手机可单独复制该文件。网页已内嵌编译结果与图片，不需要服务器。浏览器必须启用 JavaScript 与 WebAssembly。

## 源码分工

- game.cpp 是游戏模型。Board 保存二维数组，Game::scan 使用四邻接 BFS 和 64 位集合，Game::move 生成逐轮动画数据。past 和 future 是两个容量 100 的快照栈。
- game.wasm 由 game.cpp 编译。game.js 负责把输入传给 C++，并读取 WebAssembly 内存。index.html 管理显示、动画、触控和本地战绩。
- test.cpp 直接包含 game.cpp，独立编译时只传 test.cpp。test.js 检查浏览器桥接接口。

## Windows PowerShell 原生测试

在 Gems 文件夹执行以下命令，返回码 0 表示通过。失败时返回 test.cpp 中的断言行号。

    g++ -std=c++17 -O2 test.cpp -o test.exe
    ./test.exe
    $LASTEXITCODE

## 重新构建网页

使用 Zig 0.13.0 提供的 Clang C++ 前端，以及 Node.js。修改核心后执行下列命令，最后一步会把新编译的模块和桥接代码嵌入现有网页。

    zig c++ -target wasm32-freestanding -std=c++17 -O2 -fno-exceptions -fno-rtti -nostdlib '-Wl,--no-entry' -rdynamic game.cpp -o game.wasm
    node test.js
    node embed.js

原生回归测试和网页共用同一份 C++ 核心。图形界面需要浏览器，test.exe 是测试程序。
