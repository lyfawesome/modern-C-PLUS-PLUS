<!-- after: #### 按值移动捕获 -->

上面拷贝一个 `int`，大家相安无事。现在把 `int` 换成 `unique_ptr<int>`，再写 `[p]`，编译器就开始投诉了。独占指针不能拷贝，编译器当然也不能凭一个方括号帮你复制。

```cpp
auto p = std::make_unique<int>(3);
auto add = [saved = std::move(p)](int value) { return value + *saved; };
```

等号右边是旧的 `p`，左边是新闭包里的 `saved`。闭包创建时就移动了指针，调用 `add(5)` 只是用它算出 8。在此之前要是回头解引用原来的 `p`，里面已经是空的。下方实验让闭包直接从 `make_unique<int>(3)` 接到这个指针，再把整个闭包装进规则包装器。

<!-- lab: 38_erased -->

<!-- after: #### 自定义表达式捕获 -->

把独占指针重新换回普通整数。原来写 `[bonus]` 就是存当前那份 `bonus`。改成 `[bonus = base + 3]` 可以在存之前多算一步。这个 `base + 3` 在创建闭包的时候算一次。要是你原本想每次调用都跟随最新的 `base`，那就把表达式写进函数体，自己再解决新的访问和生命周期问题。

<!-- after: #### `auto` 推导参数类型 -->

两份加法函数都在写 `return x + y;`，一份收整数，一份收小数。到了 C++14，可以让形参写 `auto`。

```cpp
auto sum = [](auto x, auto y) { return x + y; };
```

`sum(1, 2)` 走两个 `int` 实参的版本，`sum(1, 2.5)` 得到 3.5。闭包里是一个函数模板，每次从实参推导形参。C++20 还有 `[]<class T>(T x, T y) { return x + y; }`。再把混合整数和小数的那一句扔进去，两个参数非要推成同一个 `T`，编译器这次不依。写两次 `auto` 的时候，它其实一直可以填两个不同的类型。

<!-- after: ##### 代码复用 -->

规定一次「给当前分数增加 `bonus`」。直接复制 `points + bonus` 到几个地方，等需求改成只给得分为正的人加，看看谁漏改了一处。把规则写成一个局部 lambda，调用的地方只写 `add_bonus(points)`。实验里 `apply` 还能拿同一个 5 调不同规则，普通函数翻倍得到 10，闭包加 3 得到 8。

<!-- lab: 38_strategy -->

<!-- after: ##### 就地调用的 lambda-idiom -->

```cpp
const int initial = [raw] {
    if (raw < 0) {
        return 0;
    }
    return raw;
}();
```

尾巴那对 `()` 别漏，函数体现在就执行，结果交给 `const int`。你只写到 `}` 就是在拿一个函数对象初始化整数，难怪编译器不肯替你猜「是不是想叫它一下」。

<!-- after: ### 返回一个函数对象做返回值 -->

往下看 `make_adder(2)`，先造一个闭包，后来调用 `adder(3)` 才得 5。不要把局部参数改为 `[&x]` 再返回，相加的时候 `x` 已经没了。分离头文件的示意里，签名要写 `std::function<int(int)>`，括号里的 `int` 是闭包接受的那个参数。写成 `int()`，编译器就当你承诺好了不用传参数。

<!-- after: ### 接受一个函数对象做参数 -->

```cpp
template<class Function>
int apply(int value, Function rule)
{
    return std::invoke(rule, value);
}
```

这个实验的 `rule` 可以是一根函数指针，也可以是有捕获的闭包。`std::invoke` 按实际对象调用。`apply` 马上算完就返回，函数里没有要在明天响起来的任务。如果改成先存回调、以后再叫它，程序必须同时安排存在哪里、借过来的状态到时还活不活。按值捕获一个指向别处的裸指针或 `string_view`，背后的东西仍然是借来的。

<!-- lab: 38_strategy -->

<!-- after: ### lambda 在 STL 中的使用案例 -->

比如票数 `{2, 0, 5}`。只数有票的站、删掉有票的站，用的都是「票数大于零」，但别以为函数名也能随便换。数完和删完，再按余票从少到多排行号，故意不碰原数组。

```cpp
#include <algorithm>
#include <iostream>
#include <numeric>
#include <vector>

int main()
{
    const std::vector seats{2, 0, 5};
    const auto has_seats = [](int n) { return n > 0; };
    std::cout << std::ranges::count_if(seats, has_seats) << '\n';

    auto remaining = seats;
    std::erase_if(remaining, has_seats);
    std::cout << remaining.front() << '\n';

    std::vector<int> index(seats.size());
    std::iota(index.begin(), index.end(), 0);
    std::ranges::sort(index, {}, [&seats](int i) { return seats[i]; });
    for (int i : index) {
        std::cout << i << '\n';
    }
}
```

用 `g++ -std=c++20 seats.cpp -o seats` 编译，再运行。数出来是 2，删完副本就剩一个 0，最后打印行号 1、0、2。`iota` 先按顺序填行号，`sort` 的第三个参数负责把待比较的行号转换成余票值。下一个实验直接给车次排序，再让 lambda 筛掉余票太少的车次。

<!-- lab: 13_ranges -->

<!-- after: ### bind 与标准库自带的运算符仿函数配合 -->

`std::bind(std::less<int>{}, std::placeholders::_1, 3)` 要把调用时的第一个参数交给 `less`，右侧永远是 3。你绕了一大圈，总算把「小于三」写了出来。放着 `[](int n) { return n < 3; }` 在这里，真的还要让同事先去查 `_1` 是什么？

<!-- after: ### 推荐用 C++23 的 `std::move_only_function` 取代 `std::function` -->

```cpp
std::move_only_function<int(int)> add =
    [reserve = std::make_unique<int>(1)](int seats) { return seats + *reserve; };
```

先用例子里的这行。`add(2)` 应得 3。把 `std::move_only_function` 改成 `std::function`，lambda 明明还是同一个，怎么突然无法编译？`std::function` 能被复制，所以要求里面的目标也能复制。谁也不能给里面那只 `unique_ptr` 补一份副本。C++23 的这个包装器允许把可调用对象移进去，它自己也只能移动。

<!-- lab: 39_modern_library -->

<!-- after: ### 与 `std::variant` 和 `std::visit` 配合实现动态多态 -->

还可以把闭包传给 `visit`。先看实验中的普通仿函数 `Describe`，它针对 `Arrive`、`Delay` 各有一份 `operator()`。把它改成泛型 lambda，内部用 `if constexpr` 选输出，也要让两种实参都能编译。到站的时候来一份到站公告，晚点的时候再来另一份，同一个调用点就够了。

<!-- lab: 20_variant -->

<!-- append -->

[Alex 的捕获教程](https://www.learncpp.com/cpp-tutorial/lambda-captures/) · [Abseil 对 bind 与 lambda 的比较](https://abseil.io/tips/108)
