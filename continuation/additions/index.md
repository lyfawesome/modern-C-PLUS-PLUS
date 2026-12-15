<!-- append -->

## 课后作业，给 `foo` 加一个参数

看完前面五种写法，我有个问题。假如给 `foo` 加了一个参数，这五份程序还管用吗？

有同学说，废话！你都给它加了参数了，我还怎么空着括号调它？

先别急。把这道题留到最后，先看看原来那五份程序，忙活了半天究竟干了什么。

```cpp
struct WithFoo {
    void foo() { std::cout << "foo\n"; }
};

struct WithoutFoo {};

int main() {
    WithFoo yes;
    WithoutFoo no;
    try_call_foo(yes);
    try_call_foo(no);
    std::cout << "done\n";
}
```

有 `foo` 的叫他干活。没 `foo` 的呢？请他什么都别干。为了请第二位同学什么都别干，咱们居然要写这么多代码。

### C++20，写了两遍，究竟调用几遍？

```cpp
void try_call_foo(auto& object) {
    if constexpr (requires { object.foo(); }) {
        object.foo();
    }
}
```

第一遍 `object.foo();` 写在 `requires` 的花括号里，问编译器“假如我这么写，行不行？”第二遍才是“行的话，给我执行一下”。

拿 `yes` 去试，打印一次。拿 `no` 去试，编译器在实例化这个函数模板时，干脆把调用 `foo` 的那个分支丢掉。最后得到两行。

```text
foo
done
```

你要是觉得 `constexpr` 看着碍眼，也可以把它删掉。条件照样算得出 `false`，编译器照样要报错，说 `WithoutFoo` 没有 `foo`。

我当然知道他没有 `foo` 了！我要是知道他有，我还写个 `if` 干嘛？

因为普通的 `if` 只管**执行不执行**。换成这里的 `if constexpr`，连这个分支里的语句要不要为 `WithoutFoo` 实例化，也一并管了。

<!-- lab: 50_intro_foo20 -->

### C++17，谁叫你拿另一个对象试的？

把 `WithFoo` 的成员改成下面这样，函数体照旧。

```cpp
void foo() & { std::cout << "foo\n"; }
```

括号后面这个 `&` 是给谁的？参数列表里明明一个参数都没有。它管的是写在点号**左边**的那个对象。

```cpp
WithFoo yes;
yes.foo();         // 可以，yes 是左值
// WithFoo{}.foo(); // 不行，这次是临时对象
```

前面 C++17 那份代码用了 `std::declval<T>()`。当 `T` 就是 `WithFoo` 时，它拿一个右值去试，试出来的结论是“没有”。于是一声不响地跳过了 `yes.foo()`。

> {{ icon.fun }} 客户说我这台电脑开不了机。你在自己电脑上按了下开关，答复他，开得了呀！

把 `T` 换成 `T&`，这回才跟真正调用时的 `object` 一样，拿左值去试。

```cpp
template<class T, class = void>
struct HasFoo : std::false_type {};

template<class T>
struct HasFoo<T, std::void_t<decltype(std::declval<T&>().foo())>>
    : std::true_type {};
```

从最里面往外念。`declval<T&>()` 让编译器按一个返回 `T&` 的调用来检查表达式，外面套着 `decltype`，所以根本不用真的去创建对象。`foo()` 能调用，`decltype` 就有结果，`void_t` 再把这个类型换成 `void`。正巧，`HasFoo<T>` 省略的第二个参数默认也是 `void`，于是匹配到了下面这个偏特化，`HasFoo<T>::value` 为真。

调用写不通呢？代入模板参数时，编译器把这份偏特化排除掉，留下上面继承 `std::false_type` 的主模板。这就是这个例子里所谓的 SFINAE，替换失败不算编译错误。

<!-- lab: 50_intro_foo17 -->

### C++14，特意写个函数，什么也不干

把上面的程序直接拿去用 C++14 编译，报的头一个错，很可能还轮不到 `if constexpr`。因为 `std::void_t` 也是 C++17 才进的标准库！先自己补一个，使用时把它前面的 `std::` 去掉。

```cpp
template<class...>
using void_t = void;
```

`class...` 表示可以收任意多个类型。收一个是 `void`，收一万个还是 `void`。那你直接写个 `void` 不就完了？

你直接写 `void`，里面那句 `object.foo()` 不就也给你删没了？我们偏偏就指望编译器检查它！

接下来把 `if constexpr` 拆成两个重载。

```cpp
template<class T, std::enable_if_t<HasFoo<T>::value, int> = 0>
void try_call_foo(T& object) { object.foo(); }

template<class T, std::enable_if_t<!HasFoo<T>::value, int> = 0>
void try_call_foo(T&) {}
```

`enable_if_t<条件, int>` 在条件为真时给出 `int`，这时第二个模板参数就是个默认值为 0 的整数。为假时凑不出这个类型，该重载退出。两份条件正好相反。你看，为了让 `try_call_foo(no)` 什么也不干，还要特意给它写个什么也不干的函数。

<!-- lab: 50_intro_foo14 -->

### C++11，省掉的两个字母又回来了

```cpp
template<class T, typename std::enable_if<HasFoo<T>::value, int>::type = 0>
void try_call_foo(T& object) { object.foo(); }
```

`enable_if_t` 的 `_t` 到底替我们省了多少字？后面一个 `::type`，前面一个 `typename`。后者告诉编译器，这个跟 `T` 有关的名字要当作类型来读。当然，那份什么都不干的函数也不能幸免。

这一版顺便演示一下，早年还常见到的这串逗号表达式。

```cpp
decltype(static_cast<void>(std::declval<T&>().foo()), void())
```

编译器先得认得左边那句调用。把结果转成 `void`，就免得碰巧遇上某个类自己重载的逗号运算符。内建逗号表达式取右边 `void()` 的类型，正好也是 `void`。外面还套着 `decltype`，所以没有真的调用。今天再写到这里，翻回去看一眼 C++20 那句 `requires` 吧。

<!-- lab: 50_intro_foo11 -->

### C++98，终于轮到修改需求了

前面用 `decltype` 写的 C++98 版本只能用来示意。真开 `-std=c++98`，哪怕你把那两个帮手都实现了，编译器也不认识 `decltype`，更不支持给函数模板的模板参数写默认值。

下面选一种容易拿去编译的老办法。先把需求缩小到能不能取得一个这样签名的成员函数指针。

```cpp
template<class U, void (U::*)()>
struct Match;
```

`void (U::*)()` 从中间看，`U::*` 是指向 `U` 的成员的指针，右边 `()` 说它不带参数，左边 `void` 说它不返回值。

```cpp
template<class U>
static char probe(Match<U, &U::foo>*);

template<class U>
static char (&probe(...))[2];
```

拿 `probe<T>(0)` 去试，第一份能用，0 就能当空指针传进去，选它。否则只剩下兜底的 `...`。第一份返回一个 `char`，第二份返回一个长度为 2 的字符数组的引用。拿 `sizeof` 一量，1 和 2，这下总算能区分了。两份 `probe` 都只声明，连函数体都懒得写，因为根本不会执行。

```cpp
template<class T>
void try_call_foo(T& object) {
    CallFoo<HasExactFoo<T>::value>::run(object);
}
```

头一次拿到 `WithFoo`，`sizeof` 量出 1，`value` 就是真，去找专门写的 `CallFoo<true>`，里面才有一句 `object.foo();`。第二次量出 2，走主模板，`run` 的花括号里空空如也。现在回头看 C++20 的 `if constexpr`，你就知道它替你省掉了哪两份代码。

<!-- lab: 50_intro_foo98 -->

好，现在来交作业。只把最前面那个 `WithFoo` 的成员改一行。

```cpp
void foo(int = 0) { std::cout << "foo\n"; }
```

给了默认参数，`yes.foo()` 还能不能调用？当然能。再编一遍，C++20 照常打印 `foo` 和 `done`，这份 C++98 程序却只剩一个 `done` 了。

**费了半天劲，连题目都给做错了！**

`void (WithFoo::*)(int)` 和 `void (WithFoo::*)()` 是两种类型。给参数填上默认值，并不会把一个参数的函数变成零个参数的函数。我们刚才亲手把“能不能这么调用”，偷换成了“是不是恰好长这个样子”。

回过头来，`requires { object.foo(); }` 这句代码最好的地方，倒还不光是它短。程序里准备怎么调用，检查的时候就怎么写。随便你改函数声明去。

> {{ icon.tip }} 第一次看，能看懂最后这个默认参数的例子就够了。想自己编译，先看[环境怎么装](platform.md)。这五份完整程序都可以在本页展开。

[Walter Brown 讲探测惯用法](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2015/n4502.pdf) · [简单要求如何检查表达式](https://eel.is/c++draft/expr.prim.req.simple)
