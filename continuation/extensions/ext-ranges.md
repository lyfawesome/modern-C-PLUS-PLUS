# 第三站有五张票，怎么给第二站卖了？

有三个站，依次叫 `oak`、`hill`、`river`，分别剩下 2、0、5 张票。要求打印还有票的站，没票的就别拿出来馋人了。

在 C++23 里把两张表拉到一块儿，叫 `zip`。把不合格的数筛掉，叫 `filter`。咱们两个都学会了，写起来多简单！

```cpp
namespace views = std::views;
const std::array<std::string_view, 3> names{"oak", "hill", "river"};
std::array seats{2, 0, 5};

auto positive = [](int n) { return n > 0; };
for (auto [name, n] : views::zip(names, seats | views::filter(positive))) {
    std::cout << name << ' ' << n << '\n';
}
```

```text
oak 2
hill 5
```

`hill` 的乘客看了很高兴。

你可能怀疑 `filter` 没起作用，明明说了不要第二站呀？单独把 `seats | views::filter(positive)` 遍历一遍，出来的确实是 2 和 5。一个 0 都没有。

把两张表照你交给 `zip` 时的样子画出来。

```text
oak   hill   river
  2      5
```

`filter` 又不知道隔壁还有一张表！它跳过了 0，隔壁的迭代器可没跟着跳。`zip` 拿到第一个站名配第一个数，第二个站名配第二个数。到这儿数字用完了，它也就停了。`river` 连出场机会都没有。

## 到底要筛掉一个数，还是一整行？

倒退回手写循环，反倒不容易犯这个错误。

```cpp
for (std::size_t i = 0; i < seats.size(); ++i) {
    if (seats[i] > 0) {
        std::cout << names[i] << ' ' << seats[i] << '\n';
    }
}
```

好就好在这个 `i`，两个数组**共用**一个 `i`！轮到 `i == 1`，这一轮要么都打印，要么都不打印。咱们刚才嫌下标碍眼，把维系两个数据关系的东西给删了。

现在先让 `zip` 把关系恢复出来。

```cpp
auto rows = views::zip(names, seats);
auto available = rows | views::filter([](auto row) {
    auto [name, n] = row;
    return n > 0;
});
for (auto [name, n] : available) {
    std::cout << name << ' ' << n << '\n';
}
```

`|` 是重载过的运算符。这里也可以写成 `views::filter(rows, 谓词)`，谓词就是那个告诉它“这一行要不要”的函数。之前传给函数的是整数，现在是一整行。跳过一行，两个迭代器一起往前走。于是得到了 `oak 2` 和 `river 5`。

要我选，假如两个数组都归我管，我宁可一开始就存成 `std::vector<Stop>`，`Stop` 里面有名字和余票。可惜站名是读配置文件来的，余票是问服务器要的。为了打印一次，专门申请一块内存，把所有的站再组装一遍？`zip` 让我们在取这一行时才把两项配起来。

> {{ icon.warn }} 这仍然要求两边原先顺序一致。服务器如果直接漏发了中间那站，发来 `{2, 5}`，光凭这两个整数，谁能猜出漏了哪个站？要么约定等长等序并检查长度，要么让它连站号一起发过来，按站号找。

## 你以为你在改一个局部变量

刚才的 `seats` 只记对外出售的票。每站另有一张备用票，咱们来算算连备用票在内一共有几张。

```cpp
auto extra = seats | views::transform([](int n) { return n + 1; });
auto saved = std::ranges::to<std::vector>(extra);
```

`transform` 在这里交给咱们一个视图，读哪一项，就拿那一项调用一次 `n + 1` 的小函数。`to<std::vector>` 紧接着把整个视图读一遍，另存成一个 `vector<int>`。现在 `extra[0]` 和 `saved[0]` 都是 3。有人买了一张 `oak` 的票。

```cpp
for (auto [name, n] : rows) {
    if (name == "oak") {
        --n;
    }
}
std::cout << seats[0] << ' ' << extra[0] << ' ' << saved[0] << '\n';
```

原来依次是 `2 3 3`。猜一猜，三个数变了几个？前两个变了，印出来是 `1 2 3`。

我明明写的是 `auto`，又没写 `auto&`，怎么原数组也改了？

`zip` 取出的一行，里面装的是**引用**。你完全可以把这一行拷贝一份，可拷贝过去的引用仍旧指着原来那一格。把这个现象单独摘出来，连 `zip` 都用不着。

```cpp
int tickets = 2;
std::tuple<int&> row{tickets};
auto [n] = row;
--n;
std::cout << tickets;  // 1
```

再看 `extra`。它记住了去哪儿取数，和取到数以后调用哪个函数。再次读 `extra[0]`，现取到的已经是 1，现加一就是 2。`saved` 在售票前就把算出来的 3 存进了自己的 `vector`，所以现在还能用它查旧账。

<!-- lab: 81_zip -->

## 那我能不能不存，现用现查？

可以。再看一个会被编译器拦住的“现查”。

```cpp
auto it = std::ranges::find(std::vector{2, 5, 7}, 5);
std::cout << *it;
```

GCC 报 `no match for 'operator*'`。查找结果的类型居然叫 `std::ranges::dangling`，翻译过来就是“悬空了”。

临时的 `vector` 在第一个分号处就销毁了。即使刚才找到了 5，也不能再把指向那块地方的迭代器交给你。这个重载根据传入的范围类型和传法决定返回类型，跟找没找到无关。

```cpp
const std::vector values{2, 5, 7};
auto it = std::ranges::find(std::span{values}, 5);
if (it != std::span{values}.end()) {
    std::cout << *it;  // 5
}
```

这里 `span` 也是个临时对象，分号一到照样没了。可真正装着 5 的 `values` 还在。像 `span` 这样，迭代器的有效性并不依赖那个范围对象自身的寿命，叫做可借用范围。直接传左值 `values` 也行，还省得加 `span`。拿到迭代器以后要是再把 `values` 销毁，标准库可没法追到你家去把迭代器换回 `dangling`。

<!-- lab: 48_borrowed_range -->

最后专门留一道**允许长度不同**的题。这回服务器明确说，只发了前两站的余票，`oak` 有 2 张，`hill` 有 5 张。咦，跟开篇那个错答案一模一样！区别就在于这次事先约好了，缺的是末尾的 `river`。每个数加一，保存，再打印收到的部分。新旧两版都打印 `oak: 3`、`hill: 6`、`listed=2`。先看 C++11 版循环头里哪两个条件在管这件事，再去 C++23 版里找它们藏哪儿了。

<!-- lab: 56_ranges_cpp11 -->

<!-- lab: 39_modern_library -->

[Eric Niebler 的 Range-v3 教程](https://ericniebler.github.io/range-v3/index.html#range-v3.views) 讲了为什么视图可以等到最后才干活。[Tim Song 的 `zip` 提案](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2021/p2321r2.html) 里还专门为这些装引用的 `tuple` 费了一番功夫。[标准草案里 `dangling` 的例子](https://eel.is/c++draft/range.dangling) 也值得跑一遍。
