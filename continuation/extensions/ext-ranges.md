# C++23 给两张表配对，用写几个下标？

站名有 `oak`、`hill`、`river`，本次只收到前两站的余票 2 和 5。每站先加一张备用票，再把能配上的站名和值打印出来。

```cpp
const auto expanded = seats | std::views::transform([&add](int n) { return add(n); });
const auto snapshot = std::ranges::to<std::vector>(expanded);
for (const auto [stop, count] : std::views::zip(stops, snapshot)) {
    std::cout << stop << ": " << count << '\n';
}
```

第一行把「取出时加一」交给视图。加法要到第二行遍历它时才做，`snapshot` 则把结果 3 和 6 各自存下来。你可以在 `transform` 的 lambda 里打印 `n`，再在两行之间打印 `view ready`。按顺序看到的是 `view ready`、2、5。

`zip` 同时走两段范围，一段走完便停。第三站 `river` 没有一张对应的票数，所以根本不会出现。要是业务要求一站一个数，应该先检查两边长度。把短表多走一步，再猜读出来的 0 是不是没票？那是越界。

## 倒回 C++11，还能这么配吗？

能。把站名和票数各放进一个 `std::array`，先算出加一后的票数。配对时每次都要问两个数组有没有走完。

```cpp
std::vector<int> snapshot;
for (int n : seats) {
    snapshot.push_back(n + 1);
}
for (std::size_t i = 0; i < stops.size() && i < snapshot.size(); ++i) {
    std::cout << stops[i] << ": " << snapshot[i] << '\n';
}
```

结果一模一样，就是「两个范围各往前走一格」要自己用 `i` 伺候。只有一遍输出且不需要那份结果时，还可以让现代版 `zip` 直接读 `expanded`，省掉 `snapshot`。先问清楚谁还要这两个数，才知道值不值得先存一遍。

<!-- lab: 39_modern_library -->
<!-- lab: 56_ranges_cpp11 -->

## 找倒是找到了，东西还有吗？

`std::ranges::find(std::vector{2, 5, 7}, 5)` 的输入确实有 5。可是这份向量在表达式结束后就销毁了，交出指向 5 的迭代器又能给谁用？这个重载返回 `std::ranges::dangling`，把这枚标记当迭代器用就会报错。实验另外给它一个临时 `span`，真正装 5 的 `values` 还活着，这才拿得到可以解引用的迭代器。

> {{ icon.warn }} `span` 自己不续命。要是你也销毁了 `values`，刚才那枚迭代器照样用不得。

<!-- lab: 48_borrowed_range -->

[Eric Niebler · 视图为何惰性求值](https://ericniebler.github.io/range-v3/index.html#range-v3.views) · [WG21 · `zip`](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2021/p2321r2.html) · [标准草案 · `dangling`](https://eel.is/c++draft/range.dangling)
