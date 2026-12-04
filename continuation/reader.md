# 跑案例与版本

先让终端里的 `g++`、`cmake`、`ninja` 都能报出版本。Windows 上可以用 MSYS2 UCRT64。用 Visual Studio 的，从 x64 开发者终端进来，照[环境章](platform.md)那份命令走。以下命令的当前目录要是本书工程根目录，也就是 `CMakePresets.json` 所在的目录。对着浏览器里的代码按回车，可不会凭空出现一个程序。

```sh
cmake --preset debug
cmake --build --preset debug --target 01_hello
ctest --preset debug -V -R "^01_hello$"
```

三句各管一件事。配置一次，编出 `01_hello`，再让测试运行它并核对输出。已经配置好了，要跑另一题就展开正文的「跑一下」，照抄那一题的目标名。展开里有源码、命令和预期输出。想直接运行，Windows 用 `./build/debug/bin/01_hello.exe`，Linux 和 macOS 去掉 `.exe`。

工具链暂时没有 C++23 的 `<print>`？配置一次 `cmake --preset cxx20`，构建和测试命令也用 `cxx20` 预设，问候例子换 `01_stream`。模块、CUDA 和反射用各自的预设。新特性有时差的是标准库或构建工具，光喊一声 `-std=c++23` 未必有用。

## 版本说明

这是《小彭大典》的本地续写，原稿来自小彭老师及原项目贡献者，保存的上游修订为 `{original-revision}`。续写补全部分小节并提供完整案例，「接着学」补充独立主题。原稿与改编文字沿用 CC BY-NC-SA 4.0。

[原项目](https://github.com/parallel101/cppguidebook) · [许可证](LICENSE.txt)
