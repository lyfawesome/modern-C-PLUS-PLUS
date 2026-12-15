# 你把分钟装进盒子，单位怎么又没了？

同事叫你写一个延迟发车的函数。`delay(45)`。四十五什么？秒？分钟？工作日？

```cpp
struct Minutes {
    explicit Minutes(int count) : count{count} {}
    int count;
};

void delay(Minutes time) {
    std::cout << "delay " << time.count << " min\n";
}
```

在 `main` 里试试 `delay(45);`，编译器不答应。写成 `delay(Minutes{45});`，这才印出 `delay 45 min`。

你把 `explicit` 删掉试试。程序员偷懒写回 `delay(45)`，编译器一看，手头有个 `int`，这里缺个 `Minutes`，恰好有个构造函数愿意收 `int`，他就自作主张替你构造了。你还费劲巴拉地专门写个类干什么？

`explicit` 说的就是，明明白白地构造，`Minutes{45}`，可以。碰到刚才那种需要隐式转换的场合，就别找我了。

## 好不容易堵上的洞，套个模板又给捅开了

现在要用个盒子装一件东西，装什么都有可能。构造盒子的时候，顺便把里面那件东西构造好。

```cpp
template<class T>
struct Box {
    T value;

    template<class U>
    Box(U&& input) : value(std::forward<U>(input)) {}
};
```

先把 `Minutes` 的 `explicit` 加回去。在 `main` 里试两句。

```cpp
Box<int> count = 3;
Box<Minutes> time = 45;
```

怎么第二行居然也编过了？`Minutes` 的 `explicit` 叛变了？

外面那行等号，问的是能不能悄悄构造一个 `Box<Minutes>`。`Box` 说可以。轮到里面的 `value(...)`，用的是直接初始化，刚才那个 `explicit Minutes(int)` 本来就允许这么用。里外两位都没有违反规定，合起伙来把你给耍了。

那就给 `Box` 也加个 `explicit`。很好，第二行编不过了。第一行也编不过了！

## 我能不能看情况再决定写不写？

```cpp
template<class U>
    requires std::constructible_from<T, U>
explicit(!std::is_convertible_v<U, T>) Box(U&& input)
    : value(std::forward<U>(input)) {}
```

还真能。C++20 的 `explicit` 后面可以接一对括号，括号里填个编译期就知道真假的条件。`explicit(true)` 就跟写了 `explicit` 一样。`explicit(false)` 就跟没写一样。

把 `Box` 里原来的构造函数连同 `template<class U>` 一起换掉。`requires` 这一行先筛一遍。拿传进来的东西连 `T` 都造不出来，就不用考虑这个构造函数了。比如给装分钟的盒子传个 `"明天"`。

能造，再问一句，`U` 能隐式转成 `T` 吗？能，`is_convertible_v` 就是真，前面一个感叹号取反，变成 `explicit(false)`。不能，那咱们也老老实实写上 `explicit`。

```cpp
const Box<int> count = 3;
// const Box<Minutes> time = 45;  // 没门
const Box<Minutes> time{45};      // 可以
```

拿最后一行算一遍。盒子里装 `Minutes`，所以 `T` 是 `Minutes`。传进来一个 `45`，所以 `U` 推导为 `int`。`std::forward<U>(input)` 让有名字的 `input` 在初始化 `value` 时仍能当右值用。`Minutes` 能用这个整数直接构造，过了第一关。隐式转换却行不通，于是 `!false` 得到 `true`，盒子的构造函数也成了 `explicit`。写 `{45}` 正好是直接初始化，照样能过。

有同学说，我可不想让人拿光秃秃的 `45` 来装盒子，连 `Box<Minutes>{45}` 也不想放过。那就把上面整个构造函数模板换成 `Box(T input) : value(std::move(input)) {}`。这回得先把实参交给一个 `Minutes` 形参，跟开头的 `delay` 一样。试试 `Box<Minutes>{Minutes{45}}`，这才交得进去。

<!-- lab: 41_explicit -->

[Sy Brand 讲条件 explicit 和包装类型](https://devblogs.microsoft.com/cppblog/c20s-conditionally-explicit-constructors/) · [constructible_from 的定义](https://eel.is/c++draft/concept.constructible)
