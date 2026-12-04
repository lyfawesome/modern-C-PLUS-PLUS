# 用 `import` 以后，少编译一个文件行不行？

两份文件做同一件小事。售票程序要问「有 12 张，订走 3 张，还剩几张？」接口文件把能回答这道题的函数交出来。

```cpp
export module trip.count;
export int remaining(int capacity, int booked)
{
    return capacity - booked;
}
```

第一行声明 `trip.count` 的模块接口。`trip.count` 是名字，中间的点不让它变成文件路径。第二个 `export` 决定 `import trip.count;` 的文件能用 `remaining`。把它删掉再构建。函数还在接口文件里，名字却没出口，于是调用者报 `remaining` 未声明。哪一段实现是给别人用的，这回在定义边上就能看见。

## 以前两个 `.cpp` 各编各的，现在谁先编？

以前见到 `#include "count.hpp"`，编译器可以把头文件拉进两个翻译单元分别处理。这里一见 `import trip.count;`，它得先读编出来的模块接口。CMake 会扫描依赖，生成器据此让 `count.cppm` 先编。项目给它登记为 `FILE_SET CXX_MODULES`，CMake 3.28 开始才有这套支持。先看编译器和生成器也在不在支持列表里，入口用下面 `modules` 预设。

编好的接口是给编译器读的。最后还得把模块的目标文件与 `main` 链成程序。你要是以为写了 `import` 就省了链接，把它移出链接目标，链接器依然会来讨实现。标准库的 `import std;` 另有工具链要求。一个自家小模块能跑，离导入标准库还有一项支持要查。

<!-- lab: 30_module -->

[Kitware · CMake 扫描和编译顺序](https://cmake.org/cmake/help/latest/manual/cmake-cxxmodules.7.html) · [标准草案 · 模块](https://eel.is/c++draft/module)
