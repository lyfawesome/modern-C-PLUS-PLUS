<!-- after: ## 虚函数的缺点 -->

[函数式设计模式](design_functor.md)里有一道题，用户输入一个 `bool`，决定是乘二还是乘三。

```cpp
auto twice  = [n = 2](int i) { return n * i; };
auto triple = [n = 3](int i) { return n * i; };

test(ok ? twice : triple);   // 编译出错
```

先别急着上设计模式。既然只差一个乘数，为什么不这样写？

```cpp
test([n = ok ? 2 : 3](int i) { return n * i; });
```

这下没人抗议了。原来问号两边是两个不同的闭包类型，现在两边都是 `int`。至于 `test` 里面，还是依次调用 `func(2)` 和 `func(3)`。

好，把第二种运算换成加三。

```cpp
auto add = [n = 3](int i) { return n + i; };
if (ok) test(twice);
else    test(add);
```

也很简单呀！谁说模板函数就不能到运行时再决定调哪一个？上次出错，甚至还没轮到 `test` 推导模板参数，光是 `?:` 那一关就没过去。

可是现在要求把这些运算先保存到一个数组里，过一会儿再从头到尾做一遍。

```cpp
std::vector<decltype(twice)> funcs;
funcs.push_back(twice);
funcs.push_back(add);    // 又来了
```

给这两个 lambda 各加一个基类，重写它的虚函数？请问往哪儿加？就算你肯把这两个 lambda 都展开成类，人家又递进来一个普通的函数指针呢？

## 不用给 lambda 加基类，给它套个有基类的东西

先照老办法写。

```cpp
struct Interface {
    virtual int apply(int i) = 0;
    virtual ~Interface() = default;
};

struct Twice : Interface {
    decltype(twice) f;
    explicit Twice(decltype(twice) g) : f(std::move(g)) {}
    int apply(int i) override { return f(i); }
};
```

这样就可以把 `twice` 塞进 `Twice`，透过 `Interface&` 调用它了。该给 `add` 写一份 `Add` 了。把上面的 `Twice` 替换成 `Add`，把 `decltype(twice)` 替换成 `decltype(add)`……

怎么又干起了复制粘贴的老本行？刚才要替换的那一项，明明是个类型！

```cpp
template<class F>
struct Model final : Interface {
    F f;
    explicit Model(F g) : f(std::move(g)) {}
    int apply(int i) override { return f(i); }
};
```

现在 `Model<decltype(twice)>` 和 `Model<decltype(add)>` 都继承了 `Interface`。两个闭包原封不动，各自在自己那一版 `Model` 里当成员变量。

```cpp
std::vector<std::unique_ptr<Interface>> funcs;
funcs.push_back(std::make_unique<Model<decltype(twice)>>(twice));
funcs.push_back(std::make_unique<Model<decltype(add)>>(add));

for (auto& p : funcs)
    std::cout << p->apply(5) << '\n';    // 10、8
```

虚函数没少用一个，尖括号倒是赚了不少。

## 把 `decltype` 也省掉

`Model` 需要知道 `F`，可每次我都把 `twice` 本人传进来了，还非要我再报一遍它的类型？让构造函数去推导。

```cpp
class Rule {
    std::unique_ptr<Interface> p;
public:
    template<class F>
    explicit Rule(F f)
        : p(std::make_unique<Model<F>>(std::move(f))) {}

    int operator()(int i) {
        if (!p) throw std::bad_function_call{};
        return p->apply(i);
    }
};
```

注意只有构造函数是模板，类名 `Rule` 后面什么也没有。

```cpp
std::vector<Rule> funcs;
funcs.emplace_back(twice);
funcs.emplace_back(add);
for (auto& f : funcs)
    std::cout << f(5) << '\n';
```

`funcs.emplace_back(add)` 做了什么？它在数组末尾直接构造一个 `Rule`。构造函数从实参推导出 `F` 是 `add` 的闭包类型，申请一个 `Model<F>`，把闭包存进去。交给 `p` 保管的却是个指向基类的指针。

现在轮到第二次 `f(5)`。这个 `f` 是数组里的 `Rule`，所以先进入 `Rule::operator()`。`p->apply(5)` 通过虚函数找到刚才那一版 `Model`。里面还有个同名的 `f`，这回才是货真价实的闭包，算出 `3 + 5`。

把 `add` 换成减三，主循环里哪一行要跟着改？一行也没有。写循环的人只见过 `Rule` 这一个类型。所谓**类型擦除**，擦就擦在这里。

### 再给你一个 `std::function` 装不下的

```cpp
auto make_add = [] {
    return [p = std::make_unique<int>(3)](int i) {
        return i + *p;
    };
};

Rule owning{make_add()};
Rule next{std::move(owning)};
std::cout << next(5) << '\n';   // 8
```

这里有两层 lambda。调用外层 `make_add()`，每回都新建一个装着 3 的 `int`，把管理它的 `unique_ptr` 交给内层闭包。调用内层闭包才做加法。

把构造 `next` 时的 `std::move(owning)` 换成 `owning`。这次要求复制一个 `Rule`，可 `Rule` 唯一的成员是个 `unique_ptr`，复制构造函数被删了。要是肯给 `Interface` 添个 `clone` 呢？轮到复制真正的闭包时，还会碰上里面那个 `unique_ptr<int>`。

<!-- lab: 38_erased -->

这回再看看标准库的选择。

```cpp
// std::function<int(int)> a = make_add();     // 取消注释，编译失败
std::move_only_function<int(int)> b = make_add();  // C++23
std::cout << b(5) << '\n';                        // 8
```

即使你保证只移动进去这一次，别人照样能写 `auto copy = a;`。所以 [`std::function` 要求里面的对象可复制](https://eel.is/c++draft/func.wrap.func.con)。只需移动时，C++23 有了第二种写法。用完把 `b` 移给别人，想再调它，记得先 `if (b)`。上面手写的 `Rule` 在空的时候主动抛异常，[`move_only_function` 则要求调用前有目标](https://eel.is/c++draft/func.wrap.move.inv)。

[Sean Parent 的类型擦除课](https://sean-parent.stlab.cc/papers-and-presentations/#value-semantics-and-concept-based-polymorphism) · [Matt Calabrese 和 Ryan McDougall 的提案](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2021/p0288r9.html)
