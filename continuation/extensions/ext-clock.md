# 1 月 31 日开的月卡，3 月几号续费？

同学说，这个问题我小学就会了，1 月 31 日加两个月，3 月 31 日呗。

可惜你的程序每次只加一个月。

## 先办一张两日票

咱们约定 2 月 28 日买票，两天后到期。C++20 里可以直接这么写日期。前两行头文件和 `using` 放在文件开头，从 `start` 起写进 `main` 里。

```cpp
#include <chrono>
#include <iostream>
using namespace std::chrono;

constexpr auto start = 2024y / February / 28;
```

这是拿 2024 除以 2 再除以 28 吗？

`2024y` 是带后缀的字面量，得到一个 `year` 对象。第一次 `/` 调用重载的运算符，和 `February` 拼成 `year_month`。第二次再接上日，得到 `year_month_day`。这里年、月、日是三个可以分别拿出来改的字段。

```cpp
auto end = start + days{2};
```

理所当然地写下这句，GCC 给我列了二十多个候选，最后说 `no match for 'operator+'`。什么年代了，连日期加两天都不支持？

先想想加法怎么算。给 28 加 2 得 30。二月没有 30 号，多出来的得挪到下个月。多出来的是一天还是两天，又得去看年份。要是加 2000 天呢？

你小时候有没有干过这种事？想知道放暑假还有几天，先把日历翻到今天，每撕一页，离放暑假就近一天。上面印的到底几月几日，根本不影响你数了几页。

```cpp
constexpr sys_days today{start};
constexpr year_month_day end{today + days{2}};
std::cout << int{end.year()} << '-' << unsigned{end.month()}
          << '-' << unsigned{end.day()} << '\n';
```

`sys_days` 就是把时间点按天编号。先把年月日换成页码，页码加二，再看那页上印的是几月几日。两次换算都让标准库做。打印的时候，把年转成 `int`，月和日转成 `unsigned`，这样就能一个个当整数印出来。下面完整程序还多印了一行。

```text
2024-3-1
invalid rejected=1
```

第一行是到期日。只把 `start` 里的 `2024y` 换成 `2023y`，第一行就成了 `2023-3-2`。少了个闰日，两天还是两天。

第二行的 1 又是哪儿来的？例子里还夹带了一张假票。

```cpp
constexpr auto invalid = 2023y / February / 29;
static_assert(!invalid.ok());
std::cout << "invalid rejected=" << !invalid.ok() << '\n';
```

注意，拼出这个日期完全合法。`year_month_day` 能保存这三个字段，不保证日历上有这一页。`ok()` 才是检查。程序收到别人填的日期，先检查，再转成 `sys_days`，别指望转换时替你报错。

<!-- lab: 32_dates -->

## 这次偏偏能加

两日票改成月卡。照刚才的教训，是不是得先换成页码？请问，一个月有几页？

```cpp
void show(year_month_day date) {
    std::cout << int{date.year()} << '-' << unsigned{date.month()} << '-'
              << unsigned{date.day()} << " ok=" << date.ok() << '\n';
}
```

在 `main` 里试一下。

```cpp
auto jan = 2024y / January / 31;
show(jan + months{1});
```

这回 `+` 倒是编译通过了。先别急着收钱，看看 `show` 打出来的年月日和 `ok()`。

```text
2024-2-31 ok=0
```

恭喜，开了一张到 2 月 31 日才到期的月卡。

给 `year_month_day` 加 `months`，这个重载负责把年月往前挪，日期里的那个 31 原样保留。怎么处置这个 31，本来就有好几种规矩。咱们定一条，目标月份没这一天，就取当月最后一天。

```cpp
year_month_day renewal(year_month_day first, months offset) {
    auto next = first + offset;
    if (!next.ok()) {
        return next.year() / next.month() / last;
    }
    return next;
}
```

这里约好 `first` 是有效日期，偏移以后年份也在支持范围内。`last` 让库根据年份和月份找出月底。返回时转换成函数声明的 `year_month_day`，在 2024 年这个例子里就得到了 2 月 29 日。

## 现在，回到小学算术题

```cpp
auto feb = renewal(jan, months{1});
show(feb);
show(renewal(feb, months{1}));
show(renewal(jan, months{2}));
```

```text
2024-2-29 ok=1
2024-3-29 ok=1
2024-3-31 ok=1
```

两次加一和一次加二，居然不一样大。哪句加法算错了？

把 1 月 29、30、31 日办卡的三位同学都叫来。按我们的约定，三人的二月续费日都是 29 日。假如数据库里只剩一列“下次续费日”，你看着三个完全一样的 2 月 29 日，想在三月给他们恢复成三天。怎么恢复？

要是商家承诺“每月尽量按开卡日续费”，就得留着原先的开卡日。第 `k` 次续费，算 `renewal(first, months{k})`。要是约定“从这回续费起再买一个月”，那就拿这回的日期接着加。两个程序都能写，差别在于二月份替你改掉的那个 31，三月份还用不用。

<!-- lab: 82_calendar -->

再试试把年份改成 2023。这回一个程序推到了 3 月 28 日，另一个依然是 3 月 31 日。每逢闰年少差一天，倒是挺有规律。

[Howard Hinnant 的日期库教程](https://howardhinnant.github.io/date/date.html) 对照了按天计数和按字段运算两种表示。[P0355R7](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2018/p0355r7.html) 是它们进入标准库时的提案，月与日的具体处理可对照 [日历加法的定义](https://eel.is/c++draft/time.cal.ymd.nonmembers)。
