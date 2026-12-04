<!-- after: ## 动态多态的缺点 -->

如果模块运行起来才接入第三方对象，用共同的虚函数接口很方便。反过来，程序出厂时就知道公告只有到站和晚点两种，还要给每种公告设一个子类和虚函数？我们可以先把数据放在一起。

<!-- append -->

```cpp
using Notice = std::variant<Arrive, Delay>;
Notice notice = Arrive{2};
std::visit(Describe{}, notice);
notice = Delay{5};
std::visit(Describe{}, notice);
```

第一次 `notice` 装着到站信息，`visit` 给 `Describe::operator()(Arrive)` 一个 `platform=2`，打印 `arrive at 2`。第二次晚点版本拿到 `minutes=5`，打印 `delay 5 min`。两份 `operator()` 的返回类型都是 `void`。编译器知道完整的类型清单，运行时根据 `notice` 当前存的是哪一种，决定用哪个版本。

现在往清单里塞进一种 `struct Cancel {};`，还没来得及用它，编译器就来找 `Describe` 的麻烦了。`visit` 对每一种可能的类型都得能调用。想加一条新的显示规则，则只需另写一个访客，公告数据还可以照用。做插件时，未知类型就是需求的一部分，把它们都列出来反而办不到。

<!-- lab: 20_variant -->

## 数超速车，还要读车号吗？

三辆车的速度是 10、26、19，条码是 8001、8002、8003。每辆车的 `speed` 和 `barcode` 放在同一个结构体里，程序数出 2 辆超速。接下来把速度和条码放进不同的数组，第二个速度还是配第二个条码，数超速的时候连条码数组都不用传，还是 2 辆。

把一行数据里暂时用不到的字段拆出来，是布局问题。判断走哪个函数，是分发问题。拿这个三辆车的实验去断言改布局一定快多少倍，多少有点替秒表写答案。

<!-- lab: 23_data -->

[Bartek 的 variant 和虚函数比较](https://www.cppstories.com/2020/04/variant-virtual-polymorphism.html/) · [Richard Fabian 的数据布局](https://www.dataorienteddesign.com/dodbook/node9.html)
