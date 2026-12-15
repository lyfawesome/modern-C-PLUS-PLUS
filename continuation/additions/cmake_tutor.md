## 先看看不用 CMake 有多容易

[函数式编程](lambda.md)那一章的 `sum`，我们再借来用一下。这次先不管花样百出的求和方法，只求 `1 + 2 + 3`。

```cpp
#include <array>
#include <iostream>
#include <span>

int sum(std::span<const int> a) {
    int result = 0;
    for (int i : a) result += i;
    return result;
}

int main() {
    const std::array a{1, 2, 3};
    std::cout << sum(a) << '\n';
}
```

找个空目录存成 `main.cpp`。

```sh
g++ -std=c++20 main.cpp -o show_sum
./show_sum
```

打印 6。Windows 里可写 `./show_sum.exe`。好，下面隆重介绍 CMake 如何把一句话能办完的事变成五句话。

在旁边新建 `CMakeLists.txt`。

```cmake
cmake_minimum_required(VERSION 3.20)
project(sum_demo LANGUAGES CXX)
add_executable(show_sum main.cpp)
target_compile_features(show_sum PRIVATE cxx_std_20)
```

```sh
cmake -S . -B build -G Ninja
cmake --build build
./build/show_sum
```

居然还数少了。

`-S .` 让 CMake 到当前目录看那四行字，`-B build` 让它把生成的文件放在 `build` 目录。我们用 Ninja，所以需要事先装好 Ninja 和编译器。第一条执行完就去找 `show_sum`，找不到。此时只写好了构建规则。第二条才去调用构建工具，编译、链接。

把第二条再执行一遍。这次 Ninja 说 `no work to do`。你刚才每执行一遍 `g++`，都要把整个程序再编一次。可是这么小的一个程序，省下来这点时间连上面几行字都打不完。我们把它拆开试试。

## 只改了一行，干吗连 `main.cpp` 也重新编？

把定义挪到 `sum.cpp`，公共声明放到 `sum.hpp`。

```cpp
// sum.hpp
#pragma once
#include <span>

int sum(std::span<const int> a);
```

`sum.cpp` 和 `main.cpp` 开头都写 `#include "sum.hpp"`。先故意不动 `CMakeLists.txt`，再构建。

```text
undefined reference to ... sum ...
```

有的链接器会报 unresolved external symbol。奇怪，头文件已经包含了，怎么说没有 `sum`？打开头文件一看，连 `return` 都没有。编译 `main.cpp` 时知道参数怎么传已经够了，链接时可是要找到那段真的做加法的代码。

```cmake
add_executable(show_sum main.cpp sum.cpp)
```

只改这一行，再运行 `cmake --build build --verbose`。Ninja 发现 `CMakeLists.txt` 变了，会先重新运行 CMake。改一改 `sum.cpp` 里的实现，例如把 `result += i` 换成 `result = result + i`。这一次只要重编 `sum.cpp`，再把新的对象文件和原来的 `main.cpp` 对象文件链接起来。改公共头文件呢？两个源文件都包含了它，两个都要重新编。

## 又来一个程序也想用 `sum`

```cmake
add_executable(show_sum main.cpp sum.cpp)
add_executable(check_sum check.cpp sum.cpp)
target_compile_features(show_sum PRIVATE cxx_std_20)
target_compile_features(check_sum PRIVATE cxx_std_20)
```

`check.cpp` 里另有一个 `main`，负责检查空数组的和是不是 0。

```cpp
#include "sum.hpp"
int main() { return sum({}) == 0 ? 0 : 1; }
```

打开 `--verbose` 数一数，`sum.cpp` 编了几次？两个目标各编一次。也不能怪它，它怎么知道你不会要求第一个用 C++20，第二个用 C++23，还给其中一个额外定义几个宏呢？

现在我们就告诉它，这两份程序用同一份求和实现。

```cmake
add_library(book_math STATIC sum.cpp)
target_compile_features(book_math PUBLIC cxx_std_20)

add_executable(show_sum main.cpp)
target_link_libraries(show_sum PRIVATE book_math)

add_executable(check_sum check.cpp)
target_link_libraries(check_sum PRIVATE book_math)
```

`STATIC` 让它建一个静态库。`sum.cpp` 交给 `book_math` 编一次，两个程序都去链接它。以前给 `show_sum` 指定 C++20 的那行也可以删了，等一下就知道为什么。

## 连链接都没开始，`target_link_libraries` 居然就有用了？

把数学库整个搬到一个目录里。最后的配套工程先只保留 `show_sum`，让它打印完顺手核对答案。

```text
73_cmake/
    CMakeLists.txt
    main.cpp
    math/
        CMakeLists.txt
        sum.cpp
        include/
            sum.hpp
```

在 `math/CMakeLists.txt` 中写

```cmake
add_library(book_math STATIC sum.cpp)
target_include_directories(book_math PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(book_math PUBLIC cxx_std_20)
```

在顶层写

```cmake
cmake_minimum_required(VERSION 3.20)
project(sum_demo LANGUAGES CXX)
add_subdirectory(math)
add_executable(show_sum main.cpp)
target_link_libraries(show_sum PRIVATE book_math)
```

`add_subdirectory(math)` 进去读下一级的 `CMakeLists.txt`。在里面，`CMAKE_CURRENT_SOURCE_DIR` 就是那个 `math` 目录。于是 `sum.cpp` 能找到 `include/sum.hpp`，单独编译它没问题。轮到编译 `main.cpp` 呢？

```text
fatal error: sum.hpp: No such file or directory
```

两份源码写着一模一样的 `#include "sum.hpp"`。怎么一个找得到，一个找不到？把 `--verbose` 打开，比较两次编译命令。编译 `sum.cpp` 的那行有 `-I.../math/include`，编译 `main.cpp` 的那行没有。刚才写的 `PRIVATE`，人家可真给你保密了。

只改一个单词。

```cmake
target_include_directories(book_math PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
```

再编一次，`main.cpp` 的命令里也有了那条 `-I`。到底是谁告诉 `show_sum` 去哪里找 `sum.hpp` 的？顶层唯一提到这两个名字的地方就是

```cmake
target_link_libraries(show_sum PRIVATE book_math)
```

`show_sum` 要使用 `book_math`，所以生成**编译命令**的时候就得把后者公开的使用要求带上。等到链接那一步再通知，头文件早就找不到了。

`cxx_std_20` 也是一样。`sum.hpp` 的声明就用到 `std::span`，连调用它的人也至少要用 C++20。编译器默认已经够新时，命令里未必另加 `-std=`。如果把头文件改成只收两个指针，只有实现内部才用到 `span`，那一项就可以改成 `PRIVATE`。

反过来写 `INTERFACE` 会怎样？路径只给使用这个库的人，库自己却拿不到。现在倒是 `main.cpp` 能编了，`sum.cpp` 找不到自己的头文件。这三个单词想不起来的时候，问两个问题就行。自己需不需要？使用我的人需不需要？

## 终于编完了，怎么算出的是 7？

把 `sum.cpp` 里的 `int result = 0;` 改成 `int result = 1;`，编译器毫无意见。让 `main` 来提意见。

```cpp
const int s = sum(a);
std::cout << s << '\n';
return s == 6 ? 0 : 1;
```

在顶层文件最后加两行。

```cmake
enable_testing()
add_test(NAME sum123 COMMAND show_sum)
```

从全书根目录可以直接拿最后的工程试。要改坏它做实验，先把 `docs/examples/73_cmake` 拷到别处，再把下面 `-S` 后面的路径指过去。

```sh
cmake -S docs/examples/73_cmake -B build/sum -G Ninja
cmake --build build/sum --verbose
ctest --test-dir build/sum --output-on-failure
```

`sum123` 是测试的名字，`show_sum` 是前面建的可执行目标。这里 CTest 看的是退出码。把结果从 7 修回 6 以后，先别重新构建，直接跑最后一句。怎么还错？你测试的当然还是昨天那个会算出 7 的程序。再跑一遍第二、三句就好了。

<!-- lab: 73_cmake -->

这个目录自己就是一个能单独配置的工程。同时，全书的工程只把它的 `math` 子目录加进来，给同一份 `main.cpp` 起了另一个目标名 `73_cmake`，还拿 `stdout.txt` 对照输出。两边各有一个构建目录，它们可不会互相替对方更新可执行文件。

### 这回换你给售票员编个程序

上回算车费，`fare.cpp` 和 `main.cpp` 一起交给编译器。这回把算车费的部分做成一个库。把下面三行和刚才的 `book_math` 对一对，看 `main.cpp` 是怎么找到藏在 `library/include` 里的 `fare.hpp` 的。

```cmake
add_subdirectory(29_cmake/library)
add_example(29_cmake 20)
target_link_libraries(29_cmake PRIVATE trip_fare)
```

中间那个 `add_example` 是本书根目录里自己写的函数，负责替这个例子建可执行目标并登记输出测试。真正把头文件目录告诉使用者的那句 `PUBLIC`，藏在展开后的 `library/CMakeLists.txt` 里。三个区，依旧收你 550。

<!-- lab: 29_cmake -->

[Henry Schreiner 从一个库和一个程序讲起](https://cliutils.gitlab.io/modern-cmake/example/) · [Kitware 的 CMake 教程](https://cmake.org/cmake/help/latest/guide/tutorial/index.html) · [包含路径](https://cmake.org/cmake/help/latest/command/target_include_directories.html) · [语言特性](https://cmake.org/cmake/help/latest/command/target_compile_features.html) · [目标的使用要求怎样传递](https://cmake.org/cmake/help/latest/command/target_link_libraries.html)
