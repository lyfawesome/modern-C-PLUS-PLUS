<!-- end: ### `requires` 检查表达式合法性 -->

刚才写在模板外面的那两次检查，真能一个得到 `true`，另一个得到 `false` 吗？拿没有 `intro` 的那一版 `Xinxin` 单独编译试试。

```cpp
Xinxin xinxin;
bool has_intro = requires { xinxin.intro(); }; // 这里其实会编译出错
```

怎么连 `false` 都拿不到？上面那段演示漏了个前提。写死了 `Xinxin`，编译器当场就知道你在访问一个不存在的成员。要让这道题有机会答错，得先留个空给它填。

```cpp
template<class T>
constexpr bool has_intro = requires(T& dog) { dog.intro(); };

static_assert(!has_intro<Xinxin>);
static_assert( has_intro<Labrador>);
```

这回才是拿 `Xinxin` 去替换 `T` 时发现表达式不合法，检查结果是 `false`。`feeder` 里那句 `requires { dog.intro(); }` 也是这个道理，`dog` 的类型取决于模板参数。换成 `if constexpr (false)` 也不能让模板外的 `xinxin.intro()` 蒙混过关。[标准里的原例](https://eel.is/c++draft/expr.prim.req)正好可以对照。

<!-- end: ### `requires` 应用案例：迭代器 -->

不妨给上面的函数出道小学算术题。先把它改名为 `step`，省得和 `std::advance` 同名。

```cpp
std::list<int> a{10, 20, 30};
auto i = a.begin();
step(i, 2);
std::cout << *i;   // 10
```

`list` 也是挺神奇的，走了两步，原地不动。它的迭代器没有 `+=`，却有 `++` 和 `--`，所以进了双向迭代器的分支。把 2 代进去。

```cpp
if (2 > 0) {
    for (int i = 0; i < -2; ++i) {
        --it;
    }
}
```

第一次就要 `0 < -2`。从 20 那个位置试试退一步呢？`n` 是 -1，落到另一边，又要 `0 < -1`。原来的双向分支把正负两边写反了，下面再给这个判断起个 `concept` 名字也救不了它。把这一段换掉就行。

```cpp
while (n > 0) { ++it; --n; }
while (n < 0) { --it; ++n; }
```

正两步就把 2 减到 0，回一步就把 -1 加到 0。这样还省了求 `-n`，连最小负数也不用取反了。当然，这几步必须真有地方可走，连 `end` 在哪儿都没告诉 `step`，它可没法替你检查边界。

顺便把上面那句“前向迭代器不支持 `++`”改成“不支持 `--`”。要是连 `++` 都不支持，叫它怎么前进呢？

<!-- end: ### `requires` 自带干粮 -->

再把 `Dog()` 换回去，试一只特别讲究的狗。

```cpp
struct PickyDog {
    void intro() & {}
};

template<class T>
constexpr bool temporary = requires { T().intro(); };

template<class T>
constexpr bool named = requires(T& dog) { dog.intro(); };

static_assert(!temporary<PickyDog>);
static_assert(named<PickyDog>);
```

这次默认构造明明没问题。注意 `intro()` 后面还有个 `&`，只有拿左值才叫得动它。`T()` 是个临时对象，`feeder` 里写的 `dog` 却是个有名字的左值。你为了图方便，顺手把考题也换了！

还有，`requires(T& dog)` 里的 `dog` 从哪儿来的？它和函数形参一样，给后面的表达式提供一个名字和类型。编译器只检查这句能不能写，既不养一只狗，也不会真的叫它自我介绍。

C++17 那份检测代码里，试着只给 `std::declval<T>()` 多写一个 `&`，变成 `std::declval<T&>()`。同一个 `scan() &`，第一次查不到，第二次查得到。换个只接受右值的 `scan() &&`，两个答案正好颠倒。

<!-- lab: 17_detector -->

#### 全都打印了 scan，算不算做对了？

把扫描仪 `Scanner` 和一个什么也不会的 `Empty` 交给下面三份老程序。三份都只印一次 `scan`。好，现在自己照着 `Scanner` 再写个 `AnotherScanner`，也给它一个公开的 `void scan() &`，拿个有名字的变量交给 `use`。

C++14 那份，`MakeVoid` 负责把检查出来的类型变成 `void`，再由两个 `enable_if_t` 选出一个重载。新同学也能用。

<!-- lab: 35_cpp14 -->

C++11 这份，把 `enable_if` 挪到了返回类型的位置。检查通过，第一份的 `::type` 存在，恰好就是 `void`。不通过，第二份的条件取了反，选中那个空函数。新同学照样能用。

<!-- lab: 35_cpp11 -->

最后这份 C++98 的入口叫 `scan_if_allowed`，成员也要去掉当年还没有的引用限定符 `&`。新同学手里拿着扫描仪，站了半天，居然没他的事。

<!-- lab: 35_cpp98 -->

你找找，整份程序哪里检查过有没有 `scan`？根本没有！`ScanMode` 默认一律不许，只有手工写了特化的 `Scanner` 进了名单。给新同学也补一份特化，他就能用了。要是题目问“哪些设备**获准**扫描”，这办法倒是很合适。别拿它冒充“检测这个调用能不能编过”。回头看看[前言里那个默认参数](index.md)，咱们又差点把题目给换了。

<!-- append -->

## 既然 `concept` 和 `bool` 一个效果，为什么还要新造个关键字？

前面答应介绍的额外好处来了。给饲养员添两个重载。会叫就能来吃饭，会自我介绍的优先请它自我介绍。

```cpp
template<class T>
concept Barks = requires(T& dog) { dog.bark(); };

template<class T>
concept Introduces = Barks<T> && requires(T& dog) { dog.intro(); };

void greet(Barks auto&) {}  // 没有自我介绍就算了
void greet(Introduces auto& dog) { dog.intro(); }

void feeder(Barks auto& dog) {
    greet(dog);
    dog.bark();
    dog.bark();
}
```

`Barks auto&` 乍一看挺玄乎，把它展开就是

```cpp
template<class T> requires Barks<T>
void feeder(T& dog);
```

配套程序里的柴犬 `Shiba` 只会叫，`greet` 只有第一份合格。拉布拉多 `Labrador` 两份都合格，为什么没报“调用有歧义”？因为第二份明写着包含第一份的 `Barks<T>`，还多了一条要求，重载决议能认出它的约束更强。

<!-- lab: 71_feeder -->

现在帮编译器“优化”一下，把 `Barks<T>` 手动展开，合并成一个 `requires`。

```cpp
template<class T>
concept Introduces = requires(T& dog) {
    dog.bark();
    dog.intro();
};
```

柴犬仍然正常，拉布拉多倒吃不上饭了。两处独立写出来的检查，就算都写了 `dog.bark()`，编译器也不靠比较源代码字符串推理谁包含谁。恢复原来的 `Barks<T> && ...`，两处约束共享了同一条原子约束，歧义消失。只把两份条件分别算成 `constexpr bool` 再丢给两个 `requires` 子句，同样会丢掉这层关系。

[约束如何参与重载排序](https://eel.is/c++draft/temp.constr.order) · [Stroustrup 讲怎样给概念划分层次](https://www.stroustrup.com/good_concepts.pdf)

### 会自我介绍，可是说了些什么？

假设这一次 `intro()` 要把名字交出来，让饲养员自己决定印在哪里。来了一只特别简洁的。

```cpp
struct NumberedDog {
    int intro() const { return 42; }
};
```

`requires { dog.intro(); }` 当然通过。名字呢？42 号。拿 `std::string_view name = dog.intro();` 一试，编译出错。既然拿到结果以后还要转成字符串视图，检查时也得跟上。

```cpp
template<class T>
concept HasName = requires(T const& dog) {
    { dog.intro() } -> std::convertible_to<std::string_view>;
};
```

花括号里面还是刚才那个调用。箭头后面把它的结果类型拿去当 `convertible_to` 的第一个参数，目标类型写在后面。`int` 过不了这一关。下面把 `intro` 改名叫 `label`，让返回 `"oak"` 的和返回 42 的各来一次。`report` 用 `if constexpr` 分流，允许后一位打印 `no text label`。要是去掉 `report`，直接给 `show_label` 传 `Numeric{}`，约束不满足，连这个重载都选不上。

<!-- lab: 17_concepts -->

## 再让链表走两步

标准库的 `std::bidirectional_iterator` 也照这个办法，先要求满足 `std::forward_iterator`，再加上后退的本事。迭代器概念请包含 `<iterator>`。把刚才那两段循环安回去。

```cpp
template<std::forward_iterator It>
void step(It& it, std::iter_difference_t<It> n) {
    if constexpr (std::random_access_iterator<It>) {
        it += n;
    } else {
        if constexpr (std::bidirectional_iterator<It>) {
            while (n < 0) { --it; ++n; }
        } else if (n < 0) {
            throw std::invalid_argument("forward only");
        }
        while (n > 0) { ++it; --n; }
    }
}
```

`std::iter_difference_t<It>` 取这个迭代器用来表示距离的类型。`list` 先走两步再退一步，依次读到 30、20。换 `vector`，走 `+=`。换 `forward_list`，后退那几行根本不用实例化，它只有 `++`，让它退一步就报告 `forward only`。

<!-- lab: 71_advance -->

顺便试两个能编译通过的反例，免得把上表当成查找替换表。

```cpp
static_assert(std::is_signed_v<double>);
static_assert(!std::signed_integral<double>);

struct Base {};
struct Child : private Base {};
static_assert(std::is_base_of_v<Base, Child>);
static_assert(!std::derived_from<Child, Base>);
```

`double` 能带符号，可它不是整数。`Child` 的确继承了 `Base`，可外面拿到 `Child*` 不能随便转成 `Base*`，而且 `derived_from` 是派生类写在前面。标准库也没有上表的 `std::copy_assignable`、`std::move_assignable`、`std::is_equality_comparable` 和 `std::is_less_comparable`。要检查赋值可以直接写 `std::assignable_from<T&, T const&>`，检查相等可以看 `std::equality_comparable<T>`。至于满足[标准迭代器概念](https://eel.is/c++draft/iterator.concepts)还需要什么，光看一个 `iterator_category` 标签可答不出来。
