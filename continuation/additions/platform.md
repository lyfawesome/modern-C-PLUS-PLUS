<!-- after: ## IDE 不是编译器！ -->

“老师，我按了运行，明明把 Hello 改成了 Goodbye，他怎么还一个劲地 Hello 我？”

先别重装。咱们亲手造一个这样的 IDE 出来。

把刚才的程序存成 `main.cpp`。这次为了让用 C++20 的同学也能玩，用 `<iostream>` 版。

```cpp
#include <iostream>

int main()
{
    std::cout << "Hello\n";
}
```

在这个文件所在的目录开 PowerShell。已经装好 GCC 的同学跟我敲，没装的先看本节末尾。

```powershell
g++ -std=c++20 main.cpp -o greet.exe
.\greet.exe
```

现在用记事本把 Hello 改成 Goodbye，保存。按一下上箭头，回车，重复刚才最后一条命令。果然 Hello！

因为你辛辛苦苦改的是 `main.cpp`，叫他执行的却是昨天的 `greet.exe`。把第一条、第二条依次再敲一遍，这才换成 Goodbye。然后再来个更损的，删掉分号，重新编译，故意不看那几行红字，继续运行旧的 `greet.exe`。如果旧文件还在，你连语法错误都写出来了，他居然还能跟你说 Goodbye。

编辑、构建、运行，是三件事。IDE 叫集成开发环境，一按按钮替你串起来干，顺便还能在出错的代码下画个波浪线。画波浪线的语言服务、真正构建时调用的编译器，甚至可能各自看着不同版本的头文件。所以我最爱看的截图是下面那个**构建输出**窗口，特别是第一条报错和他实际执行的命令。

#### 我连第一条命令也敲不通

Windows 下走 GCC 这条路，可以装 [MSYS2](https://www.msys2.org/)，打开名字里带 **UCRT64** 的终端，在那里更新并安装工具。下文顺手把跑本书案例用的 CMake 和 Ninja 一并装了。

```sh
pacman -Syu
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

如果更新中途要求关掉终端，重新打开 UCRT64，重复第一条直到更新完再装包。留在这个终端，运行程序用 `./greet.exe`。想切回 PowerShell，默认安装目录下可以给这一个 PowerShell 会话加上搜索路径。下面这三句在 PowerShell 里敲。

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
Get-Command g++, cmake, ninja
g++ --version
```

看一眼三个人究竟是从哪个目录请来的。本节的 GCC 命令在 Windows 用的就是这套工具。后文说到 GCC 在 Windows 上的移植时，请认准 [MSYS2 的环境表](https://www.msys2.org/docs/environments/)里的 UCRT64 一行。

已经用 Visual Studio 安装了“使用 C++ 的桌面开发”的同学，用 [x64 开发者命令提示符](https://learn.microsoft.com/en-us/cpp/build/building-on-the-command-line)就可以了。第一条相应地换成 `cl /EHsc /utf-8 /std:c++20 main.cpp /Fe:greet.exe`。换成普通命令提示符却找不到 `cl`，通常是前者启动时已经替你设置了程序、头文件和库的搜索路径。

Linux 上有 GCC 的同学把输出取名为 `greet`，运行 `./greet`。用 Clang 就把 `g++` 换成 `clang++`。稍后要是换回 `std::println`，记得选 C++23 和支持 `<print>` 的标准库。本书在 MinGW 的 GCC 下还给那一个例子链接了 `-lstdc++exp`。

<!-- end: ### C++ 标准 -->

> {{ icon.warn }} 照抄命令时当心两件事。微软[列出的标准开关](https://learn.microsoft.com/en-us/cpp/build/reference/std-specify-language-standard-version)最低只到 `/std:c++14`，上面按年份列举的 `/std:c++98`、`/std:c++11` 在现代 MSVC 上都选不了。上条 `cl.exe` 命令还多了个 `/c`，意思是编到目标文件就停，要当场得到 exe，就去掉它。

<!-- end: ### 优化等级 -->

> {{ icon.warn }} 别把这里对优化等级的经验描述当成保证。比如 `int a[2]{};`，读取 `a[2]`，哪怕你用 `-O0`、`-Og` 或 `/Od` 也已经越界了。调试时“印出来是 0”只能说明这一次看见了 0。`-g` 给调试器提供信息，也没答应替你检查下标。

<!-- after: ### 头文件搜索路径 -->

我们真做个库试试。新建一个目录，在里面放好三个文件。其中只有第一个多藏了一层，故意给编译器添点堵。

```cpp
// inc/mathbox.hpp
int square(int x);
```

```cpp
// mathbox.cpp
#include "mathbox.hpp"
int square(int x) { return x * x; }
```

```cpp
// main.cpp
#include "mathbox.hpp"
#include <iostream>
int main() { std::cout << square(7) << '\n'; }
```

`g++ -c main.cpp`，找不到 `mathbox.hpp`。告诉他也到 `inc` 目录下面找。

```sh
g++ -Iinc -c main.cpp -o main.o
g++ -Iinc -c mathbox.cpp -o mathbox.o
```

两句都成功了，目录里就多了 `main.o` 和 `mathbox.o`。这里大写的 `I` 取自 include，后面跟**目录**。`-c` 让他编译完就停，暂且别管还缺几个函数。MSVC 下相应的选项是 `/Iinc` 和 `/c`，默认产物后缀是 `.obj`。

<!-- after: ### 指定要链接的库 -->

现在敲 `g++ main.o -o main.exe`。又报错，这回却找不到 `square(int)` 了。

`main.cpp` 读到的那行 `int square(int x);`，只说好给他个整数，还你个整数。至于怎么乘，藏在 `mathbox.o` 里呢！直接写 `g++ main.o mathbox.o -o main.exe` 就能运行了。

偏偏写库的同学说，我这里文件多得很，干脆把目标文件打个包给你吧。请先建个 `lib` 子目录，再运行下面两句。这里的 `ar` 是归档工具。

```sh
ar rcs lib/libmathbox.a mathbox.o
g++ main.o lib/libmathbox.a -o main.exe
```

和刚才一样，运行得到 49。这里明确写出了静态库的路径。如果人家给的是 MSVC 版的 `mathbox.lib`，相应地写 `cl main.obj lib\mathbox.lib /Fe:main.exe`。别光给 `.a` 文件改个后缀就假装是另一套工具编出来的了。

<!-- after: ### 库文件搜索路径 -->

现在把最后一条 GCC 命令改写成下面这样。

```sh
g++ main.o -Llib -lmathbox -o main.exe
```

小写的 `-lmathbox` 报库名，大写的 `-Llib` 报库所在的目录。这里恰好从 `lib` 目录里找到了叫 `libmathbox.a` 的库。要是同时有动态库，还得看平台和链接选项。MSVC 给链接器传目录可以用 `/link /LIBPATH:lib`。

做个破坏实验。只删 `-Llib`，在没装过这个库的电脑上，报找不到 `-lmathbox`。只删 `-lmathbox`，又回到找不到 `square(int)`。同时删掉当初的 `-Iinc` 重新编译，连 `main.o` 都造不出来。三个错误长得都挺像“找不到”，现在你会给他指哪条路了？

> {{ icon.tip }} 遇到静态库，先写需要他的目标文件，再写提供实现的库。某些链接器从左往右扫一遍，扫到库时还没见谁要用 `square`，就不把那个目标文件请出来了。[GCC 的链接选项](https://gcc.gnu.org/onlinedocs/gcc/Link-Options.html)专门举了顺序的例子。

<!-- end: ### 定义宏 -->

```cpp
#include <iostream>
int main() { std::cout << square_of << '\n'; }
```

单独把这几行存成 `test.cpp`，`g++ -Dsquare_of=49 test.cpp -o test.exe` 编译通过，运行得到 49。去掉 `-D` 就会抱怨 `square_of` 没声明。这里是预处理时把名字换成了 49，你去调试器里找一个叫 `square_of` 的变量可找不到。MSVC 相应写 `/Dsquare_of=49`。

<!-- after: ### 警告开关 -->

给刚才的 `square` 捣个乱，把 `return x * x;` 改成 `x * x;`。表达式倒是算了，结果往哪儿交呢？

```sh
g++ -Iinc -Wall -Wextra -Werror=return-type -c mathbox.cpp
```

`-Wall -Wextra` 请他多检查些可疑的写法，`-Werror=return-type` 点名把这类缺返回值的警告当成错误。写错的版本咱们到此为止，不拿去运行。MSVC 可以试 `/W4 /we4716`。

<!-- append -->

> {{ icon.detail }} 真碰上 `std::__cxx11` 出现在链接错误里，先对照 [libstdc++ 的双 ABI 说明](https://gcc.gnu.org/onlinedocs/libstdc++/manual/using_dual_abi.html)。`_GLIBCXX_USE_CXX11_ABI` 选择的是新旧两套库接口，例如 `std::string` 要用哪套实现。和 `-std=c++11` 分开控制。别为了学 C++11 先把这个宏抄到每一份新代码里。

## 我按的那个三角形到底做了什么？

回到本书根目录，在装好 GCC、CMake 和 Ninja 的终端里敲下面三句。

```sh
cmake --preset debug
cmake --build --preset debug --target 02_build --verbose
ctest --preset debug -V -R "^02_build$"
```

第一句给这套工程选好工具、生成构建规则。第二句只编指定的例子，`--verbose` 请他把平时藏起来的命令也印出来。第三句让测试程序去运行，拿输出和文件里约好的答案核对。用 MSVC 的同学也可以在准备好 CMake 和 Ninja 的 x64 开发者终端里用这三句，第一次配置就要选对终端，换编译器时另用一份构建目录。

<!-- lab: 02_build -->

这里的程序极其无聊，四排，每排六个座位，印出 `24 seats`。把 `docs/examples/02_build/main.cpp` 里的 4 改成 5，暂时**只执行第三句**。居然还说测试通过！第三句只管运行已有的程序，连 `main.cpp` 都没看一眼。再执行第二句和第三句。现在程序老老实实印出 `30 seats`，测试反而不通过了。打开同目录的 `stdout.txt` 看看，里面写着 24 呢。做完实验把 5 改回 4，再依次执行第二、第三句，直到重新看到 `24 seats` 和测试通过的消息。

开头那位 Hello 同学，换了身 CMake 的衣服，你还认得他吗？

> {{ icon.story }} 关于编译、目标文件和链接，Alex 的[编译器和链接器图解](https://www.learncpp.com/cpp-tutorial/introduction-to-the-compiler-linker-and-libraries/)也很适合放在构建输出旁边对照着看。
