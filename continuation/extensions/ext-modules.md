# 减法只要一行，`import` 怎么报了三种错？

一节车厢一共 12 个座位，卖掉 3 个，剩几个？

```cpp
int remaining(int capacity, int booked) {
    return capacity - booked;
}
```

现在窗口和手机上都要显示这个数。按[多文件编译](symbols.md)那一章的写法，我会把声明放进 `count.hpp`，两个地方分别 `#include "count.hpp"`。定义放进 `count.cpp`，编译一次，最后一起链接。

今天听说 C++20 可以用模块了。咱们也赶一回时髦，把声明和定义合在一起，存成 `count.cppm`。

```cpp
export module trip.count;

export int remaining(int capacity, int booked)
{
    return capacity - booked;
}
```

再写一个 `main.cpp`。

```cpp
#include <iostream>

import trip.count;

int main()
{
    std::cout << "available=" << remaining(12, 3) << '\n';
}
```

先别上 CMake。把这两个文件单独放在一个新目录里，咱们故意少做几步。以下用的是 Windows 上的 GCC 16.1，`-fmodules` 是这版 GCC 开启模块支持的选项，文件后缀和缓存目录也按这套工具来讲。

## 第一回，能不能先编 `main.cpp`？

以前哪怕 `count.cpp` 一个字都还没写，头文件里有声明，`main.cpp` 就能先编成 `main.o`。咱们也这么干。

```sh
g++ -std=c++20 -fmodules -c main.cpp
```

```text
trip.count: error: failed to read compiled module: No such file or directory
trip.count: note: compiled module file is 'gcm.cache/trip.count.gcm'
trip.count: note: imports must be built before being imported
```

`count.cppm` 明明就躺在旁边啊！你把它改名叫 `trip.count.cppm` 也没用。它在找的文件，连后缀都叫 `.gcm`。

`#include` 能把指定的头文件拉过来，交给当前翻译单元一起处理。`import trip.count;` 只给了一个模块名。这里的点和文件夹没关系，哪一份源文件提供这个名字，是由 `export module trip.count;` 声明的。GCC 在这套默认配置下要先读到编译过的接口。

```sh
g++ -std=c++20 -fmodules -c count.cppm
```

编完以后，目录里多了两样东西。

```text
count.o
gcm.cache/trip.count.gcm
```

同一份源代码，为什么给了两份编译结果？先假装只看见第二份。

## 第二回，`main.cpp` 不是已经编过去了吗？

```sh
g++ -std=c++20 -fmodules -c main.cpp
g++ main.o -o trip.exe
```

第一句一声不吭，第二句才报错。摘出最有用的一段。

```text
undefined reference to `remaining@trip.count(int, int)'
```

这回轮到链接器来讨债了。刚才读取编译过的模块接口，足够让编译器知道 `remaining` 收两个整数，返回一个整数，因而能给 `main` 生成调用代码。你拿 `main.o` 单独去链接，这份调用代码要去哪里找函数体编出来的机器码？

把刚才假装没看见的那一份也交上去。

```sh
g++ main.o count.o -o trip.exe
./trip.exe
```

```text
available=9
```

一个 `count.cppm` 同时干了以前头文件和源文件的活。两份产物恰好提醒我们，原先两个活儿还都在。编译 `main.cpp` 时缺的是能读的接口，链接时缺的是目标文件。

## 第三回，删掉一个重复的 `export`

既然第一行都写了 `export`，下面函数头上还写一遍干什么？

```cpp
export module trip.count;

int remaining(int capacity, int booked) {
    return capacity - booked;
}
```

把 `count.cppm` 和 `main.cpp` **按顺序重新编译**。

```sh
g++ -std=c++20 -fmodules -c count.cppm
g++ -std=c++20 -fmodules -c main.cpp
```

第一句又顺顺当当地交出了一份 `.gcm`。第二句却过不去了，这回连链接器的面都没见着。

```text
error: 'remaining' was not declared in this scope
```

第一处 `export module` 声明这份文件是模块的主接口单元。第二处 `export` 才把函数名提供给导入者。在接口文件里写了个辅助函数，只想留给自己用，恰好就不用给那个函数写 `export`。

> {{ icon.warn }} 改完源文件，别只敲最后一句链接命令。上回成功生成的 `.o` 文件可能还躺在原地。看见它又给你印了个 9，不能证明新代码编译通过了。

## 那么是谁替我先编 `count.cppm` 的？

先把 `remaining` 前面的 `export` 补回去。总不能指望同事都按我喜欢的顺序把文件名打出来。工程里给 `30_module` 登记了这两句。

```cmake
target_sources(30_module PRIVATE FILE_SET CXX_MODULES FILES 30_module/count.cppm)
set_property(TARGET 30_module PROPERTY CXX_SCAN_FOR_MODULES ON)
```

第一句告诉 CMake，哪些源文件提供模块接口。第二句让它扫描目标里的 C++ 源文件。这里用的 Ninja 根据扫描出的“谁提供 `trip.count`、谁要导入它”安排编译顺序。把 `main.cpp` 写在源文件列表的第一位，也用不着先编它。

本书给这个例子单独准备了 `modules` 预设。需要 CMake 3.28 或更高版本，还得配合支持扫描的编译器和生成器。自己写的 `trip.count` 编过去了，只能证明这个例子能用。开头的 `#include <iostream>` 若想也换成 `import std;`，还得另查工具链对标准库模块的支持。

<!-- lab: 30_module -->

以后看到一句“找不到函数”，先问问是哪一步说的。连 `trip.count` 都读不到，去看接口的编译顺序。模块读到了，唯独函数名没见着，去看 `export`。连参数类型都给你列出来了，最后链接才找不到，再去翻 `count.o`。这三种错，我只用一行减法就全给凑齐了。

可以对照 [Microsoft 的模块入门课](https://learn.microsoft.com/en-us/cpp/cpp/modules-cpp) 看另一套工具的写法。模块设计见 [P1103R3](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2019/p1103r3.pdf)，具体的命令和依赖扫描分别查 [GCC 手册](https://gcc.gnu.org/onlinedocs/gcc/C_002b_002b-Modules.html) 和 [CMake 模块手册](https://cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html)。
