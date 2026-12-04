<!-- after: ## 调用函数 -->

写一句 `square(7);`，打开终端看。什么也没有。计算已经做完了，没人让它打印。

```cpp
#include <print>

int square(int x)
{
    return x * x;
}

int main()
{
    std::println("square(7) = {}", square(7));
}
```

先求内侧的调用，`x` 得到 7，`return` 把 49 交回来。外侧的 `println` 再用 49 填进 `{}`，输出一行 `square(7) = 49`。用支持 `<print>` 的 GCC 和标准库执行 `g++ -std=c++23 main.cpp -o square`，再运行 `square`。Windows 上用 MSYS2 UCRT64 时，在编译命令末尾加 `-lstdc++exp`。下方整程序用 `cout` 打印，还会算一次小数的平方。

<!-- lab: 42_functions -->

<!-- after: ### 接住返回值 -->

只打印一次，写 `std::println("{}", square(7));` 就够。还要用 49 去算别的东西，就写 `int area = square(7);`。反过来只写 `square(7);`，计算结果随即被丢掉，`main` 也不会凭空多出一个名叫 `x` 的变量。

<!-- after: ### 形参 vs 实参 -->

`int square(int x)` 里的 `x` 是形参。`square(7)` 传进去的 `7` 是实参。再算 `square(3)` 时有另一个 `x`，从 3 开始。函数没有义务记得上次接待的是谁。

<!-- after: ### 按引用传参 vs 按值传参 -->

现在把函数的任务换一个。还剩 5 张票，先订 2 张，再订 4 张。要是函数写成 `bool reserve(int free, int requested)`，每次都从主程序拷到一个 5。于是两次都成功，回到主程序一数，居然**一张也没少**。

给第一个参数补个 `&`。现在 `free -= requested` 修改的是 `main` 里的那个整数。第一笔售出 2 张，剩 3 张。第二笔要 4 张，在判断处返回 `false`，余量仍是 3。把实验源码 `int& free` 的 `&` 删了再跑，亲眼看看这个抽风的卖票程序，`first=1 second=1 free=5`。

<!-- lab: 04_functions -->

<!-- after: ### C 风格变长参数 -->

`std::printf("%d\n", 7)` 里的 `%d` 要求后面交一个 `int`。把 7 换成 `7.0`，它实际交的是 `double`，格式却还是 `%d`。这种错配是未定义行为，千万别抄一遍这段错代码然后拿它打印的数当答案。C++23 前面的 `std::println("{}", 7.0)` 本来就会按实参类型格式化，连 `%d` 都省了。

<!-- after: ## 模板函数 -->

把 7 换成 1.5，`int square(int x)` 一进门就把 1.5 转成 1，还没乘呢，小数就已经没了。遇到这种问题就抄一个 `double square(double x)`？乘法还真是命苦，添一个类型就得抄一次。

```cpp
template<class T>
T square(T x) { return x * x; }
```

`square(7)` 把 `T` 推成 `int`，`square(1.5)` 把它推成 `double`。这时同一份实验应当分别给 49 和 2.25。

<!-- after: ## main 函数的参数 -->

在终端运行时，程序名后再写一个 `oak`。实验里 `argc` 变成 2，`argv[1]` 读到 `oak`。平时没人传参数，`argc` 往往只有 1，那个位置是用来收尾的空指针。程序先问 `argc > 1`，再打印。有些错误只因漏写一行判断，跟 C++ 的玄学无关。

<!-- append -->

[Alex 的形参与实参教程](https://www.learncpp.com/cpp-tutorial/introduction-to-function-parameters-and-arguments/) · [函数模板实例化](https://www.learncpp.com/cpp-tutorial/function-template-instantiation/)
