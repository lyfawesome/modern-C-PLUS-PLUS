# 你把分钟装进盒子，单位怎么又没了？

同事叫你写一个延迟发车的函数。`delay(45)`。四十五什么？秒？分钟？工作日？

```cpp
struct Minutes {
    explicit Minutes(int count) : count{count} {}
    int count;
};

void delay(Minutes time);
```

这下大家都得写 `delay(Minutes{45})` 了。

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

先看 `requires`。给来的东西连里面那个 `T` 都造不出来，那这份构造函数根本不用考虑了。比如给装分钟的盒子传个 `"明天"`。

能造，再问一句，`U` 能隐式转成 `T` 吗？能，`is_convertible_v` 就是真，前面一个感叹号取反，变成 `explicit(false)`。不能，那咱们也老老实实写上 `explicit`。

```cpp
const Box<int> count = 3;
// const Box<Minutes> time = 45;  // 没门
const Box<Minutes> time{45};      // 可以
```

最后那一行依旧允许你直接拿整数构造盒子。假如你的要求是，凡是涉及时间的地方，必须亲手打出 `Minutes` 这七个字母，那连这一行也不该放过。这时候干脆只收 `Minutes` 好了，何苦替人家把构造函数也转发了。

<!-- lab: 41_explicit -->

[Sy Brand 讲条件 explicit 和包装类型](https://devblogs.microsoft.com/cppblog/c20s-conditionally-explicit-constructors/) · [constructible_from 的定义](https://eel.is/c++draft/concept.constructible)
