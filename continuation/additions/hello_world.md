<!-- after: ## 这个黑色的窗口是？ -->

双击程序，黑窗口刚出现就没了。它把字打出来、把程序退掉，总共也用不了一秒。打开 PowerShell **再**运行，程序退出以后终端还在，刚才写的字也还在。

先跑底下第一份程序。`std::println` 把 `Cups ready: 3` 写到终端。然后 `return 0;` 给运行它的环境交一个退出状态。紧接着在 PowerShell 输入 `$LASTEXITCODE`，能看到 0。

把源码里的 `return 0;` 改成 `return 7;`，重新构建并直接运行 `.\build\debug\bin\01_hello.exe`。画面还是那三个杯子，`$LASTEXITCODE` 却变成了 7。你要写一句“任务失败”给人看，光改 `return` 显然不行。

<!-- lab: 01_hello -->

如果编译器报找不到 `<print>`，先用下面这份。两份都打印同一行，老办法用 `<<` 把标题和数字分别插进去，再单独加一个换行。只是打印一个数，就把三个 `<<` 都请来了。

<!-- lab: 01_stream -->

<!-- append -->

[Alex 的输入输出教程](https://www.learncpp.com/cpp-tutorial/introduction-to-iostream-cout-cin-and-endl/) · [编译环境](platform.md)
