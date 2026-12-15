# 一门课没选，居然全及格了

教务处说，选的课必须全部及格，才能领证。你写了个函数。

```cpp
bool pass(int score) {
    std::cout << score << ' ';
    return score >= 60;
}

template<class... T>
bool qualified(T... scores) {
    return (pass(scores) && ...);
}
```

把每次查过的分数打印一下，免得有人说老师没给他查。再给 `std::cout` 发个 `std::boolalpha`，让它把真假打印成 `true` 和 `false`。

```cpp
std::cout << std::boolalpha;
std::cout << qualified(80, 59, 100) << '\n';
std::cout << qualified(80, 60, 100) << '\n';
std::cout << qualified() << '\n';
```

```text
80 59 false
80 60 100 true
true
```

第一位同学有意见，我考了一门一百分，你提都不提一下？第三位同学倒是没意见，他压根就没上过学。

## 省略号不是叫你自己把代码补完

先把第一位同学的三个成绩代进去。`class... T` 一口气收下三个类型，碰巧全是 `int`。`T... scores` 则给这一串形参起了个名字。这样的东西叫参数包。你没法写 `scores[1]` 去取 59，他连数组都不是，三个参数的类型甚至可以各不相同。

```cpp
return (pass(scores) && ...);
```

C++17 管这种写法叫折叠表达式。把 `...` 放在右边，展开来就是

```cpp
return pass(80) && (pass(59) && pass(100));
```

括号可不能随手删掉，最外面那一对本身就是折叠表达式的语法。里头用的是普通的逻辑与。`pass(59)` 已经给出 `false`，就算最后一门考了一万分，也没法把结果救回来。于是连 `pass(100)` 都不用调用了。

> {{ icon.warn }} 那我写 `qualified(read(), read(), read())`，是不是可以少读一次？想得美。调用 `qualified` 以前就得先把三个实参都准备好，连哪个 `read()` 先执行你都不能指定。能省的是函数体里面那次 `pass`。

## 他有哪一门不及格？你倒是找出来呀！

从头查到尾，找出一门不及格的就返回假。查不到呢？当然返回真。现在把一张白纸交给你，劳驾，找一门不及格的课出来。

于是对空参数包做 `&&` 折叠，结果就是 `true`。同理，如果问“有没有一门及格”，用 `||`，空包的结果就是 `false`。

教务处不肯给第三位同学发证。那就请他把需求说完整，至少选一门，而且门门及格。

```cpp
return sizeof...(scores) != 0 && (pass(scores) && ...);
```

把 `qualified` 里的 `return` 换成这一句，再跑一次。前两行一字没变，第三行变成了光秃秃的 `false`。`sizeof...(scores)` 数的是有几个参数。一个也没有，左边的 `0 != 0` 就已经是假了。别把那个省略号漏了，`sizeof(int)` 问的是占几个字节，完全是两回事。

## 既然这么聪明，帮我把总分也算一下

```cpp
template<class... T>
auto total(T... scores) {
    return (0 + ... + scores);
}
```

`total(80, 59, 100)` 展开成 `((0 + 80) + 59) + 100`，等于 239。`total()` 展开完只剩下那个 0。

那我把开头的 `0 +` 也省了呢？还有成绩的时候可以。一个成绩都没有，`(... + scores)` 就编译不过了。

你看着 `+` 当然觉得应该返回零。`std::string` 也有加号，难道你还准备给人家返回一个 `int`？这里的 0 是我们给整数成绩选的起点。

<!-- lab: 92_pack -->

## 总分可以从零算起，第一门成绩也能填零吗？

```cpp
template<class T, std::size_t N>
T first_or(const std::array<T, N>& a, T fallback) {
    if constexpr (N > 0) return a.front();
    else return fallback;
}
```

刚才算总分，没成绩就从 0 开始。现在我想看看第一门得了几分，没成绩时还拿 0 来糊弄我？人家考了个零蛋，好歹是去考了呀。调用者决定用 −1 表示没有成绩，传进去就好。数组长度 `N` 写在类型里，编译时就知道。对 `std::array<int, 0>` 实例化，取第一项的分支直接丢掉。

```cpp
const std::array seats{5, 9};
const std::array<int, 0> none{};
std::cout << first_or(seats, -1) << ' ' << first_or(none, -1) << '\n';  // 5 -1
```

完整例子借了两组余票数来试这两个函数。把 `seats` 里的 5 改成 0，再跑一次。这回印出 `0 -1`。第一站没票，和表里连一个站都没有，总算分开了。

<!-- lab: 16_templates -->

[Jonathan Müller 用短路控制调用次数](https://www.foonathan.net/2020/05/fold-tricks/) · [David Mazières 从参数包讲到折叠](https://www.scs.stanford.edu/~dm/blog/param-pack.html)
