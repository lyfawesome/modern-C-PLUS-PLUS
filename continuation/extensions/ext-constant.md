# 常量初始化的库存，还能不能卖？

一箱能装六个苹果。十二个苹果要几箱？

```cpp
constexpr int boxes_for(int items) {
    return items / 6;
}
static_assert(boxes_for(12) == 2);
```

编译通过。好，测试完毕，交付！

```cpp
static_assert(boxes_for(7) == 2);
```

```text
error: static assertion failed
the comparison reduces to '(1 == 2)'
```

原来第七个苹果得自己走回家。

这是我喜欢 `static_assert` 的一个原因。这么小的函数，我不一定愿意专门给它建个测试工程。可要是在函数底下顺手写两行，编译器每次编译都给我验一下，我就很乐意了。尤其要保留那个 7，光测整箱，刚才那么明显的错误都测不出来。

```cpp
constexpr int boxes_for(int items) {
    return items / 6 + (items % 6 != 0);
}

static_assert(boxes_for(0) == 0);
static_assert(boxes_for(6) == 1);
static_assert(boxes_for(7) == 2);
```

只收非负件数。整数除法数出满箱，取余看还有没有零头。比较得到的 `true` 参加加法会变成 1，有零头就多带一箱。小数目也可以写 `(items + 5) / 6`。真要支持一直到 `INT_MAX`，前一种写法省掉了可能溢出的 `+ 5`。

## 编译器下班以后还能不能叫它？

我们给函数写了 `constexpr`。仓库偏要等到晚上关门时才告诉你还剩几个苹果。难道要再抄一遍，删掉 `constexpr`，专门供晚上使用？

```cpp
int main() {
    int remaining{};
    if (std::cin >> remaining && remaining >= 0) {
        std::cout << boxes_for(remaining);
    }
}
```

直接调。键盘输入 `7`，同样得到 `2`。`constexpr` 函数允许参加常量求值。刚才 `static_assert` 要求当场算出答案，它能算。普通调用没提这个要求，它同样能用。

把函数头改成 `consteval int boxes_for(int items)` 再试一次。编译器指着晚上的调用说

```text
call to consteval function 'boxes_for(remaining)' is not a constant expression
```

这句话值钱的地方，在于它连忘了写 `static_assert` 的调用者一起管了。普通代码直接调用这个立即函数，实参必须让这次调用能完成常量求值。箱数还得晚上算，咱们赶紧给它改回去。

## 什么东西可以开门前就定死？

货架四排，一排六个位置。假设排数是编译这家店的程序时填的配置，想从别处临时读个数进来就算违规。

```cpp
consteval int declared_capacity(int rows) {
    return rows * 6;
}

constexpr int opening = declared_capacity(4);
```

把上面定义 `opening` 的那一行换成下面两行。特意把左边的 `constexpr` 也去掉，免得冤枉它。

```cpp
int rows = 4;
int opening = declared_capacity(rows);  // 编译错误
```

刚写在上一行的 4，编译器会不知道？这里 `rows` 是个普通可改的整数，不满足在这个常量表达式里读取它的条件。哪怕你开优化，编译器闭着眼睛都知道四乘六等于二十四，也不能把不合规的调用放过去。

单给上面的 `int rows` 加一个 `const` 再试。`const int rows = 4;` 居然可以！这个整型常量的初值本来就是常量表达式。若初值来自键盘，`const` 只说明读进来后不许再改，读键盘这件事可不会提前到编译时发生。

话说回来，若全世界只有 `constexpr int opening` 这一个调用者，我就用 `constexpr` 函数。左边已经要求了常量求值。用 `consteval`，是要连其他普通调用也限制住。

## 开门时一样，关门时可不一样

先把读键盘的那段 `main` 收起来。咱们把货架摆满。容量是 24，库存也是 24，干脆一起写成常量？

```cpp
constexpr int remaining = declared_capacity(4);
```

第一批顾客买走 19 个。可惜程序连编译这一关也过不了。

```cpp
int main() {
    int sold = 19;
    remaining -= sold;  // error: assignment of read-only variable 'remaining'
}
```

库存只需要**初值**在程序的静态初始化阶段就准备好。生意开始以后，巴不得它天天变。C++20 另给了一个词，恰好只管这件事。把外面那句定义和刚才的 `main` 一起换掉。

```cpp
constinit int remaining = declared_capacity(4);  // 放在函数外

int main() {
    constexpr int opening = declared_capacity(4);
    const int sold = remaining - 5;
    remaining -= sold;
    std::cout << "opened=" << opening << " left=" << remaining
              << " boxes=" << boxes_for(remaining) << '\n';
}
```

```text
opened=24 left=5 boxes=1
```

这里假装卖到只剩五个，所以 `sold` 是 19。`constinit` 用于具有静态或线程存储期的变量，普通局部变量前面不能随手贴一个。你要是嫌它多余，试着把全局定义改成

```cpp
int rows = 4;
constinit int remaining = rows * 6;
```

这次不调立即函数了，照样报 `does not have a constant initializer`。删掉 `constinit` 能过。保留 `constinit`，给 `rows` 加回那个 `const`，也能过。可见将来有人换个初始化方法，它还能守着这个变量。倒退回 C++17，把 `consteval` 换成 `constexpr`，删掉 `constinit`，原来的数字照印，只少了这两处检查。

<!-- lab: 18_constant -->

## 编译时和运行时能不能各说各话？

```cpp
constexpr std::string_view which_path() {
    if consteval {
        return "constant";
    } else {
        return "ordinary";
    }
}

constexpr auto label = which_path();
std::cout << label << '\n' << which_path() << '\n';
```

C++23 的这个 `if` 没有小括号。第一回初始化 `constexpr` 变量，走进上半截。第二回直接把函数结果交给输出，走进下半截。开 `-O2` 实测仍然是 `constant`、`ordinary`。

C++20 里这道题还可以包含 `<type_traits>`，把条件写成 `if (std::is_constant_evaluated())`。注意我写的是普通 `if`。你要是好心再补一个 `constexpr` 呢？

```cpp
if constexpr (std::is_constant_evaluated()) {
    return "constant";
} else {
    return "ordinary";
}
```

两回都印 `constant`。`if constexpr` 自己就要求在编译时判断条件。你偏在判断条件的时候问它“现在是不是在做常量求值”，那它哪次能回答你“没有”？

<!-- lab: 44_consteval_branch -->

[Rainer Grimm 的两个关键字实验](https://www.modernescpp.com/index.php/c-20-consteval-and-constinit/) 可以和 [立即函数 P1073R3](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2018/p1073r3.html)、[静态初始化检查 P1143R2](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2019/p1143r2.html) 对读。最后那个容易手痒多写一个词的问题，正是 [`if consteval` 提案](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2021/p1938r3.html) 讨论过的。
