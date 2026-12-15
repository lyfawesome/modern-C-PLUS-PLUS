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

照着作业敲代码的同学，先给 `main` 里的两个整数补上 `int a, b;`。再看 `getCalculator`，写了四遍 `calculator = new ...`，局部变量 `calculator` 在哪儿声明的？就算补上声明，四条路走完，有哪条路把选好的计算器还给 `main` 了？

真要每次都 `new` 一个，接下来还得回答谁负责 `delete`，怎么通过基类指针正确析构，以及中途抛异常怎么办。

等等，加法计算器里面存了什么？什么也没存。上次算过 `1 + 2`，也不会妨碍这次算 `6 + 3`。那还每次都给我寄一台新的计算器干嘛？

```cpp
const Calculator* getCalculator(char op) {
    static const Add add;
    static const Subtract subtract;
    static const Multiply multiply;
    static const Divide divide;
    switch (op) {
    case '+': return &add;
    case '-': return &subtract;
    case '*': return &multiply;
    case '/': return &divide;
    default:  return nullptr;
    }
}
```

函数里的四台 `static` 计算器各只有一份，函数返回后还在，下次进来接着用。指针只借给调用者，可千万别 `delete`。碰到没见过的运算符，连一台也没借到，先查一下。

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

先让 6 和 3 把四台计算器各试一次，再专门出三道怪题。程序开头七行是

```text
9
3
18
2
0
invalid operands
unknown operator
```

后三次分别算 `0 / 3`、`6 / 0` 和 `6 ? 3`。一个有答案，一个有计算器却没答案，一个连计算器都没找到。假如全用 0 表示失败，你又得从头发明一套办法把这三种情况分开。

### 除数已经不是零了，怎么还算不出来？

```cpp
struct Divide final : Calculator {
    std::optional<int> calculate(int a, int b) const override {
        if (b == 0) return std::nullopt;
        return checked(static_cast<long long>(a) / b);
    }
};
```

`final` 说派生到 `Divide` 就到头了。`override` 则叫编译器替我把关。你把它前面的 `const` 删掉试试，马上有人告诉你，你写的这个函数根本没覆盖基类里那一份。要是连 `override` 也删了，等你想造出 `divide` 那个对象，才发现这位同学还欠了一道纯虚函数没实现。

可我问的是除法，你给我扯这么多干什么？好，拿这台机器上最小的 `int`，除以 −1。

```text
−2147483648 ÷ (−1) = 2147483648
```

小学算术是算完了。请问你把答案放到哪儿？最大的 `int` 才 2147483647，差一个！你要是先写 `a / b`，再强转成 `long long`，在这个 `int` 除法里就已经触发了未定义行为。先把 `a` 转成更宽的类型，`b` 也会跟着转换，这才来得及。

```cpp
std::optional<int> checked(long long value) {
    if (value < Range::min() || value > Range::max())
        return std::nullopt;
    return static_cast<int>(value);
}
```

这里 `Range` 是 `std::numeric_limits<int>` 的简称。`std::nullopt` 说这一次没有能交回去的整数。你现在去看加减乘，三位老兄也全跑来找 `checked` 了。程序最后四次拿最大值加一、最小值减一、最大值乘二、最小值除以负一，在这台机器上挨个印出 `invalid operands`。

> {{ icon.detail }} 这份练习开头用 `static_assert` 限定了 `int` 最多有 31 个不算符号的数值位。即便把两个 −2³¹ 相乘，得到的 2⁶² 也放得进标准保证至少 64 位的 `long long`。你把输入也改成 `long long`，这一招就不能照搬了。[微软用乘法讲为什么强转要赶在运算前面](https://devblogs.microsoft.com/cppblog/arithmetic-overflow-checks-in-c-core-check/)。

<!-- lab: 91_calculator -->

想按原作业的规矩，自己敲两个数和一个运算符？上面编完后，从工程根目录运行 `./build/debug/bin/91_calculator.exe --input`，没有 `.exe` 的系统去掉扩展名。输入 `6 3 /`，得到 2。你要是按平时的习惯输入 `6 / 3`，读第二个整数时先撞上斜杠，这回连哪台计算器出场都还没来得及选。

> {{ icon.tip }} 这个作业要练虚函数，所以特意保留了虚接口。真只有四个固定算式，一个 `switch` 直接算完也行。日后换成每种计算器都得记自己的历史记录，刚才那四个共用的静态对象就不合适了。

[基类析构和 override 的用法](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-dtor-virtual) · [组件模式的原始示例](https://gameprogrammingpatterns.com/component.html)
