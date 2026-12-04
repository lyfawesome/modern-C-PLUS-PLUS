<!-- append -->

## 把前面的五份程序真的跑一遍

给编译器两个对象。`WithFoo` 有 `foo()`，调用一次就打印一行 `foo`。`WithoutFoo` 是空的。两次都让 `try_call_foo` 处理，最后打印 `done`。只看结果的话，五种标准应该一模一样。

### C++20

```cpp
void try_call_foo(auto& object)
{
    if constexpr (requires { object.foo(); }) {
        object.foo();
    }
}
```

`auto&` 让参数的类型随传入的对象而推导。`requires { object.foo(); }` 只检查里面那句话能不能编译，所以它不会打印一遍 `foo`。接下来 `if constexpr` 根据检查结果决定要不要保留函数体里的那次调用。换成普通的 `if` 试试，空对象那边马上报错。条件明明是假的，普通 `if` 的分支还是得合法。

<!-- lab: 50_intro_foo20 -->

### C++17

没了 `requires`，只好请 `decltype` 间接检查。它要知道 `std::declval<T&>().foo()` 的类型，就不得不先判断这个表达式能否成立。`declval<T&>()` 的返回类型是 `T&`，所以这个调用表达式是左值。在 `decltype` 里只是检查，既没造对象，也没调用 `foo`。

```cpp
template<class T, class = void>
struct HasFoo : std::false_type {};

template<class T>
struct HasFoo<T, std::void_t<decltype(std::declval<T&>().foo())>>
    : std::true_type {};
```

调用者写的是 `HasFoo<T>`，第二个参数默认为 `void`。表达式合法时，`void_t` 把它的类型换成 `void`，刚好匹配第二份定义。表达式不合法，编译器丢掉这份候选，剩下继承 `std::false_type` 的主模板，此时 `HasFoo<T>::value` 是 `false`。这就是这里的 SFINAE。检查完类型总算可以写 `if constexpr` 了。

> {{ icon.warn }} 前面那段用了 `declval<T>()`。参数是 `T&`，测试时也要用 `T&`。把成员改成 `void foo() &`，这个小小的 `&` 会让它只能在左值对象上调用。前一种探测拿了右值来问，竟会错过明明能调用的函数。[这里可以看两个判定恰好颠倒的例子](design_concept.md)。

<!-- lab: 50_intro_foo17 -->

### C++14

库里还没 `std::void_t`，得补一句 `template<class...> using void_t = void;`。`if constexpr` 也没了，只好写两份同名函数。

```cpp
template<class T, std::enable_if_t<HasFoo<T>::value, int> = 0>
void try_call_foo(T& object) { object.foo(); }

template<class T, std::enable_if_t<!HasFoo<T>::value, int> = 0>
void try_call_foo(T&) {}
```

`std::enable_if_t<条件, int>` 在条件为真时才有 `int` 这个类型，故意让条件为假的那份凑不出模板参数。空对象最终调用了什么？另一份空函数。为了一行不执行的代码，我们还专门写了个函数来不执行它。

<!-- lab: 50_intro_foo14 -->

### C++11

再退一步，`enable_if_t` 的 `_t` 也得自己展开。`typename` 告诉编译器 `::type` 是个类型。连前面的 `void_t` 都可以改用逗号表达式，写出一条很有 C++11 年代感的代码。

```cpp
template<class T>
struct HasFoo<T, decltype(static_cast<void>(std::declval<T&>().foo()), void())>
    : std::true_type {};

template<class T, typename std::enable_if<HasFoo<T>::value, int>::type = 0>
void try_call_foo(T& object) { object.foo(); }
```

编译器得先检查逗号左边，整个表达式的类型取自右边的 `void()`。如果左边根本编不过，右边写得再漂亮也没用。完整程序里那份空函数还得留着，它也要照抄这一串 `typename`。

<!-- lab: 50_intro_foo11 -->

### C++98

`decltype` 也还没发明。这里把要求缩窄，只问 `&U::foo` 能否作为 `void (U::*)()` 这种成员函数指针来用。

```cpp
template<class T>
class HasExactFoo {
    template<class U, void (U::*)()>
    struct Match;

    template<class U>
    static char probe(Match<U, &U::foo>*);

    template<class U>
    static char (&probe(...))[2];

public:
    enum { value = sizeof(probe<T>(0)) == 1 };
};
```

能就选返回 `char` 的重载，否则选返回两个字符的数组引用的重载。`sizeof` 只看结果占几个字节，一次 `probe` 都不用真的调用。接着还得给 `true` 和 `false` 各写一份调用规则。

多传一个有默认参数的 `void foo(int = 0)` 试试。明明能写 `object.foo()`，C++98 这份却跳过了它。原因很简单，程序查的是签名，问的早已不是同一个问题。C++20 那一行查的才是准备写下去的表达式。

<!-- lab: 50_intro_foo98 -->

[先把编译器装好](continuation.md) · [接着学](continuation-extra.md) · [规则原文](https://eel.is/c++draft/expr.prim.req)
