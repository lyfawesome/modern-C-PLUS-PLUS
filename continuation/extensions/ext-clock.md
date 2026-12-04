# 给 2 月 28 日加两天，为什么先问年份？

从 2024 年 2 月 28 日订两天后的票。有人看着 28，伸手就写成 30。二月没有 30 日。那就写 3 月 2 日？2024 年偏偏有个 29 日，数两步才到 3 月 1 日。

```cpp
constexpr auto start = 2024y / February / 28;
constexpr sys_days day_point{start};
constexpr year_month_day end{day_point + days{2}};
```

`2024y` 让 2024 成为 `year`。这里的 `/` 是重载运算符，把年、月、日拼成一个 `year_month_day`，28 一次除法也没挨过。`sys_days` 接着把它换成以天为单位的时间点，`+ days{2}` 往后推两天。最后转回日历字段给人看。

拿同一个实验，把 `start` 的年份改成 2023，第一行就变成 `2023-3-2`。再试着写 `2023y / February / 29`。拼接操作也会成功，真正过不去的是 `ok()`。这就是为什么程序收到的年月日得先验，再拿去计算。实验里那句 `static_assert(start.ok())` 换成检查运行时输入的普通 `if` 就是同一个道理。

<!-- lab: 32_dates -->

测一段代码跑了多久，连年月日都用不上。开始时记下 `steady_clock::now()`，结束时再取一次，两者相减。系统对时也不会把耗时拨回去。跟人约「本地凌晨两点半」才需要时区。夏令时换班时，一样的钟面时间可能来两次，也可能一次都不来。

[Howard Hinnant · 以天计数和日历字段](https://howardhinnant.github.io/date/date.html) · [WG21 · 日历及时区](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2018/p0355r7.html)
