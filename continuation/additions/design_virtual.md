<!-- after: # 组件模式 -->

同学说，既然已经有了 `PigPet`，现在给猪加个“能游泳”的功能，我就再写个 `SwimmingPigPet`。那猫也会游泳呢？再来个 `SwimmingCatPet`。

明天两只又都会飞了。其中一只既会飞又会游泳。后天又说飞到一半，翅膀掉了。

请问你准备在飞到一半的时候，怎么把一个对象的类型从 `FlyingSwimmingPigPet` 改回 `SwimmingPigPet`？

会变化的这几项本事，可以拆成对象拥有的组件。翅膀掉了，就摘掉飞行组件，猪还是那头猪。具体怎么给对象装上组件，怎么让一个组件通知另一个组件，[下一章直接拿移动和按键来做](design_gamedev.md)。

<!-- after: ## 返回 bool 的虚函数 -->

给计算器加一个检查。`canCalculate(a, b)` 返回 `true`，就可以接着调用 `calculate(a, b)`。想法很美好。

```cpp
if (op.canCalculate(a, b))
    std::cout << op.calculate(a, b);
```

过两天，同事加了个快捷键，按回车直接调用 `calculate`。请问，之前精心写好的除零检查，跑到哪儿去了？

问题就出在两个函数得成对使用，而写第二个函数的人，根本没法保证将来每个调用者都记得写第一个。干脆在做除法的地方自己检查。商是 0 也可能算对了，所以再多带一个“有没有算出结果”的信息。

```cpp
struct Calculator {
    virtual std::optional<int> calculate(int a, int b) const = 0;
    virtual ~Calculator() = default;
};
```

`const` 说明这次运算不用改计算器本身，`= 0` 说明这是个纯虚函数。子类想交给人家一个能用的计算器，就得有具体实现。`std::optional<int>` 里面可以放个整数，也可以空着。这样一来，调用者只提一次问题就够了。

<!-- end: ## 课后作业 -->

### 算一道加法，为什么还要申请一次堆内存？

先做作业里最容易漏掉的一步。上面的 `getCalculator` 选好了计算器，还得把它返回给 `main`。真要每次都 `new` 一个，接下来还得回答谁负责 `delete`，怎么通过基类指针正确析构，以及中途抛异常怎么办。

等等，加法计算器里面存了什么？什么也没存。上次算过 `1 + 2`，也不会妨碍这次算 `6 + 3`。那还每次都给我寄一台新的计算器干嘛？

```cpp
const Calculator* getCalculator(char op) {
    static const Add add;
    static const Divide divide;
    switch (op) {
    case '+': return &add;
    case '/': return &divide;
    default:  return nullptr;
    }
}
```

这次只挑加法、除法两种来做。函数里的两台 `static` 计算器各只有一份，函数返回后还在，下次进来接着用。指针只借给调用者，可千万别 `delete`。碰到没见过的运算符，连一台也没借到，先查一下。

```cpp
const auto* calculator = getCalculator(op);
if (!calculator) {
    std::cout << "unknown operator\n";
    return;
}
if (auto value = calculator->calculate(a, b)) {
    std::cout << *value << '\n';
} else {
    std::cout << "invalid operands\n";
}
```

这里最有意思的是 `0 / 3`。你要是把返回值写成普普通通的 `int`，拿它直接当条件，算得一个 0 就进不了 `if`。现在条件问的是 `optional` **里面有没有值**。有，值是 0，于是老老实实打印 0。

```text
9
2
0
invalid operands
unknown operator
```

后三次分别算 `0 / 3`、`6 / 0` 和 `6 ? 3`。一个有答案，一个有计算器却没答案，一个连计算器都没找到。假如全用 0 表示失败，你又得从头发明一套办法把这三种情况分开。

<!-- lab: 91_calculator -->

> {{ icon.tip }} 这个作业要练虚函数，所以特意保留了虚接口。真只有两个固定算式，一个 `switch` 直接算完也行。日后换成每种计算器都得记自己的历史记录，刚才那两个共用的静态对象就不合适了。

[基类析构和 override 的用法](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-dtor-virtual) · [组件模式的原始示例](https://gameprogrammingpatterns.com/component.html)
