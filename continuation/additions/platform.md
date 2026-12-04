<!-- after: ## IDE 不是编译器！ -->

代码刚打了个 `std::`，编辑器已经殷勤地弹了几十个选项。按运行，它又宣布找不到 `g++`。刚才认得代码的是编辑器的语言服务，真要交 `main.cpp` 去编译还得有人接。先在**报错的那个终端**里问 `g++ --version`。另外开一个恰好配好的终端证明 `g++` 存在，救不了这个终端。

<!-- after: ### 头文件搜索路径 -->

售票程序写了 `#include "fare.hpp"`，头文件偏偏在 `library/include`。用 `-Ilibrary/include` 给 GCC 或 Clang 指目录，MSVC 写 `/Ilibrary/include`。这个开关让它打开头文件，里面能找到 `fare` 的声明。好了，编译器终于认识售票的函数了。

<!-- after: ### 指定要链接的库 -->

接着却报 `undefined reference`。你把 `-I` 多写三遍也没用，函数声明已经找到了。现在链接器要找实现。若已有 `libtrip_fare.a`，用 GCC 驱动可以写 `-ltrip_fare`。只有两份源码？把定义函数的 `fare.cpp` 编进目标就行，何必为了两行减法先发明一家第三方库。

<!-- after: ### 库文件搜索路径 -->

用 `-L目录` 告诉 GCC 要在哪里找库，`-ltrip_fare` 再指定库名。用 MSVC，可以给链接器 `/LIBPATH:目录`，再指定实际的 `.lib`。跑[多文件案例](symbols.md)时，试着从构建里去掉定义 `fare` 的源码。头文件也没丢，编译还过得去，最后才报找不到符号。这三个开关对应的麻烦各不相同。

<!-- append -->

## 先在你手上的 Windows 跑出一行字

用 MSYS2 的 **UCRT64** 终端。工具链包的名字从 `mingw-w64-ucrt-x86_64-` 起，别看到几个都叫 GCC 就随手混装。

```sh
pacman -Syu
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

更新要求关掉终端时，重新打开 UCRT64，继续这一段。装完问三个版本 `g++ --version`、`cmake --version`、`ninja --version`。换回 PowerShell 后又找不到？`Get-Command g++, cmake, ninja` 可以看见它实际在用谁。MSYS2 装在默认位置时，这个 PowerShell 可以先执行 `$env:Path = "C:\msys64\ucrt64\bin;$env:Path"`。从书的根目录运行 `cmake --preset debug`，再跑下面的小程序，应该看到 `24 seats`。

也可以用 Visual Studio 的 x64 开发者终端。以 VS 2026 和 CMake 4.2 以上为例，给它单独一份构建目录。

```sh
cmake -S . -B build/msvc -G "Visual Studio 18 2026" -A x64
cmake --build build/msvc --config Debug --target 02_build
ctest --test-dir build/msvc -C Debug -V -R "^02_build$"
```

别拿同一个构建目录反复切编译器。CMake 会记得上一回选的是谁，犯不着在看第一段 C++ 以前先学怎么修缓存。

<!-- lab: 02_build -->

[MSYS2 · 不同终端的工具链](https://www.msys2.org/docs/environments/) · [Microsoft · 开发者命令行](https://learn.microsoft.com/en-us/cpp/build/building-on-the-command-line)
