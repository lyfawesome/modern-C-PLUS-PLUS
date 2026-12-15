# 为了节省内存，把火车开晚了

刚学完[结构体布局](struct_layout.md)，知道挪一挪成员变量，有时候就能省内存。有位同学很勤快，看见结构体就想挪两下。

```cpp
struct Departure {
    int hour;
    int minute;
    auto operator<=>(const Departure&) const = default;
};
```

先别动，排个序给我看看。两份时刻表都用下面这个函数打印，免得一会儿又怀疑是我把时和分印反了。

```cpp
void print(const auto& times) {
    for (const auto time : times) {
        std::cout << time.hour << ':' << (time.minute < 10 ? "0" : "")
                  << time.minute << '\n';
    }
}
```

在 `main` 里先试第一份。

```cpp
std::array times{Departure{10, 5}, Departure{9, 50}, Departure{10, 0}};
std::ranges::sort(times);
print(times);
```

```text
9:50
10:00
10:05
```

他把 `minute` 换到前面。我知道你准备笑话他初始化顺序写反了。人家还真没写反，连初始化的地方也一起换了。

```cpp
struct MinuteFirst {
    int minute;
    int hour;
    auto operator<=>(const MinuteFirst&) const = default;
};

std::array other{MinuteFirst{5, 10}, MinuteFirst{50, 9}, MinuteFirst{0, 10}};
std::ranges::sort(other);
print(other);
```

```text
10:00
10:05
9:50
```

内存一个字节都没省下来。赶九点五十那班车的同学，已经开始退票了。

## 谁告诉他先比较分钟的？

`<=>` 长得像不像一架飞碟？这就是 C++20 的三路比较运算符，俗称太空船运算符。拿最初那两个时刻来试试。

```cpp
Departure a{9, 50}, b{10, 0};
auto order = a <=> b;
std::cout << (order < 0);  // 1
```

既然小于零，说明 `a` 排在 `b` 前面。是零，两者在这个次序下等价。大于零，排在后面。这里两个成员都是 `int`，推导出来的结果类型叫 `std::strong_ordering`，别把它当成两个时刻相减得出的分钟数。

`= default` 叫编译器自己给出比较办法。就这两个结构体而言，按成员**声明的先后**比较，分出胜负就停手。第一版先比 9 和 10，连 50 都懒得看。第二版上来就比 50 和 0，那当然要颠倒过来了。

可是 `sort` 又没写 `<=>` 呀？

当你写 `a < b`，编译器可以拿 `(a <=> b) < 0` 来完成这次比较。再加上这里默认化的 `<=>` 还让编译器给出了相应的 `==`，这两个类已经能满足这里排序的要求了。以后自己手写 `<=>` 的函数体，可别忘了，`==` 就没这份赠品了。

## 真想随便挪，怎么办？

反正一天就这么多分钟，按从零点起过了多少分钟排，不就得了？

```cpp
std::ranges::sort(other, {}, [](const MinuteFirst& t) {
    return t.hour * 60 + t.minute;
});
```

第二个参数的 `{}` 让比较器照旧用默认的“小于”。第三个参数叫投影，告诉算法，比较前先把这两个对象各自变成什么。9 点 50 分得到 590，10 点整得到 600。再调一次 `print(other)`，九点五十总算回到第一行了。

那么 `other[0] < other[1]` 总该成立了吧？还真不成立！刚才咱们只给这一次 `sort` 指定了比较的依据。你自己写 `<`，用的还是 `MinuteFirst` 那套规矩，先比 50 和 0。

<!-- lab: 41_compare -->

咦，590 到底是分钟还是秒？[下一节干脆让编译器替我们问](ext-explicit.md)。

[Cameron DaCamara 讲三路比较](https://devblogs.microsoft.com/cppblog/simplify-your-code-with-rocket-science-c20s-spaceship-operator/) · [默认比较的确切次序](https://eel.is/c++draft/class.compare.default)
