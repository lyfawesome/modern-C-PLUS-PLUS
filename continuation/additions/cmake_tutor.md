## 就想算个票价，怎么非要两个目标？

`main.cpp` 查三站多少钱，`fare.cpp` 负责算。将来另开一个窗口还要算同样的票价，函数已经有了，干嘛再抄一份。我们让价目独立做一个库，窗口只负责把答案印出来。

```cmake
add_subdirectory(library)
add_executable(trip_price main.cpp)
target_link_libraries(trip_price PRIVATE trip_fare)
```

第一句去 `library` 读配置，那里声明 `trip_fare`。第二句只登记 `main.cpp`。最后一句说 `trip_price` 这次要用 `trip_fare`，把算票价的实现一起链进来。三站的输出是 `550 cents`。

## 库已经编好了，调用它的人怎么找不到头文件？

把 `library/CMakeLists.txt` 下面这行的 `PUBLIC` 改成 `PRIVATE`。

```cmake
target_include_directories(trip_fare PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
```

编 `trip_fare` 时仍然有头文件。在编 `main.cpp` 时却找不到 `fare.hpp`。因为 `PRIVATE` 只把包含路径给库自己的源码。`PUBLIC` 还给链接这个目标的人。想让另一个目标也能看头文件，从库的使用要求发过去就行；到每个窗口的脚本里复读一遍 `-I`，哪天目录变了，是打算逐个追着窗口跑吗？

从全书工程的根目录构建这一个小工程，三条命令各管一步。

```sh
cmake -S docs/examples/29_cmake -B build/trip-price -G Ninja
cmake --build build/trip-price
ctest --test-dir build/trip-price --output-on-failure
```

第一条读工程写构建规则，第二条真编，第三条运行配置过的测试。这个工程的 `launches` 只看退出码。程序万一报个荒唐票价仍退出 0，测试照绿。全书里的案例如下，还会核对 `stdout.txt`。这里分开做一遍，才能看清哪个程序编了，哪个程序跑了，它答得对不对。

<!-- lab: 29_cmake -->

[Kitware · CMake 教程](https://cmake.org/cmake/help/latest/guide/tutorial/index.html) · [包含目录的使用要求](https://cmake.org/cmake/help/latest/command/target_include_directories.html)
