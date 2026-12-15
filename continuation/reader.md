# 跑案例与版本

刚开始学，想知道自己的编译器装对了没有。老师说，找个程序跑一下就知道了。于是你打开第一个程序，报错，找不到 `<print>`。

先别忙着重装。拿同样印三个杯子的两份程序试试。

## 先把三个杯子印出来

从[这份续写的仓库](https://github.com/lyfawesome/modern-C-PLUS-PLUS)下载整个工程。解压以后，找到放着 `CMakePresets.json` 的目录，在那里开终端。已经有本地工程就用现成的。只把网页存下来，编译器可不知道 `main.cpp` 在哪儿。

下面用 CMake 3.25 以上版本和 Ninja。Windows 的安装命令在[环境章](platform.md)，用 MSYS2 的同学记得进 UCRT64。Linux 或 macOS 也能用下面的命令，先确认编译器和配套标准库支持你要跑的那一题。

```sh
cmake --preset cxx20
cmake --build --preset cxx20 --target 01_stream
ctest --preset cxx20 -V -R "^01_stream$"
```

```text
Cups ready: 3
```

看见这一行，说明用 `std::cout` 的版本已经能编译、链接、运行了。再去找 C++23 的 `std::println`。

```sh
cmake --preset debug
cmake --build --preset debug --target 01_hello
ctest --preset debug -V -R "^01_hello$"
```

还是三个杯子！第一份能印，第二份说找不到头文件，那就先查标准库的版本。头文件是它提供的。两份连第一条都过不去，看看是不是找不到 Ninja、CMake 或编译器。要是报找不到预设，再看一眼脚下是不是那个放着 `CMakePresets.json` 的目录。

### 我就改了个 3，怎么还印 3？

三条命令里，第一条给工程配环境，同一个目录配过了可以跳过。第二条才拿你刚改完的源文件去造程序。第三条运行程序，再把输出跟例子目录下的 `stdout.txt` 逐字核对。只跑第三条，测的还是上回编好的那个。

想看自己改完的输出，不想被标准答案管着，直接执行 `./build/debug/bin/01_hello.exe`。Linux 和 macOS 去掉 `.exe`。有几份程序要读文件，测试会自动到对应案例的目录里跑。自己启动时也得让它找到输入文件。

正文里的「跑一下」点开就在原处。里面的源码、输入、命令和预期输出都可以直接看。**点开不会启动你电脑里的编译器。** 书里有些程序故意写错，好看看编译器会说什么。拿能通过测试的整份程序做底稿，一次只改那个想试的地方。

### 我装的是 Visual Studio

安装“使用 C++ 的桌面开发”工作负载。用 x64 开发者终端，有 Ninja 就能在一个全新的工程目录照前面做。用过 GCC 的那个构建目录留给 GCC。下面换个目录，直接用 Visual Studio 生成器。这台机器上是 Visual Studio 2026，安装了 2022 的同学把名字改成 `Visual Studio 17 2022`。

```sh
cmake -S . -B build/vs -G "Visual Studio 18 2026" -A x64
cmake --build build/vs --config Debug --target 90_relay
ctest --test-dir build/vs -C Debug -V -R "^90_relay$"
```

这里的 `--config Debug` 和 `-C Debug` 要对上。想用老标准做对照，还得留神 MSVC 没有单独的 C++98 模式。老语法是否真能在 C++98 过关，可以拿 GCC 的 `-std=c++98 -pedantic-errors` 验一遍。

### 还有几道单独出的题

- [模块](ext-modules.md)用 `modules`，需要 CMake 3.28 以上和支持模块扫描的工具链。
- [反射](ext-reflection.md)用 `reflection`，这里是 GCC 16 的实验开关 `-freflection`。
- [CUDA](cuda_intro.md) 的设备程序用 `cuda`，要有 CUDA Toolkit、兼容的宿主编译器和能运行的 NVIDIA 设备。没有设备也可以做本章的 CPU 对照和线程编号练习。
- [结构体布局](struct_layout.md)给出的是 x64 默认布局的实测值。换了布局约定，先看成员偏移量。别为了让测试变绿就宣布所有机器上 `double` 都得这么对齐。

## 哪些是原稿？

[小彭老师和原项目贡献者的原稿](https://github.com/parallel101/cppguidebook/tree/551c72a330afc47b1405b1f80311ec622800671d)保存在 `continuation/original`，修订号是 `{original-revision}`。开头的更新时间、作者自述和面试经历都属于原稿。原作者还没写出来的两轮面试经过，这里也没有代他编。

原章里后来补上的文字单独放在 `continuation/additions`。想审一章，可以把[原来的 auto](https://github.com/parallel101/cppguidebook/blob/551c72a330afc47b1405b1f80311ec622800671d/docs/auto.md)、[补写的部分](https://github.com/lyfawesome/modern-C-PLUS-PLUS/blob/main/continuation/additions/auto.md)和[合在一起的《auto 神教》](auto.md)并排看。合书时会修补断句、空占位和错位的代码围栏。旧例子中有些说法只在特定年代成立，按上下文保留，再在附近把条件说清楚。

[接着学](continuation-extra.md)是这一版另外写的。原稿与改编文字沿用 [CC BY-NC-SA 4.0](LICENSE.txt)。
