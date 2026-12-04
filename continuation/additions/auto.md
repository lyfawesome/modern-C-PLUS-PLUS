<!-- after: ## `auto` 关键字的前世今生 -->

在 C++98 里你可以写 `auto int i = 3;`。`auto` 表明这是自动存储期，意思跟块里直接写 `int i = 3;` 一样。古代的 `auto` 勤勤恳恳地写出了程序早就知道的事。

C++11 把它借来干点正经活。写 `auto i = 3;`，类型由初值推导。把 3 换成 `3.0`，推出来的就是 `double`。程序员终于可以只交一次类型信息。[当年提案 N1984](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2006/n1984.pdf)

<!-- after: #### 避免语法歧义 -->

```cpp
std::vector<int> rows();
auto values = std::vector<int>{};
```

第一行就想造一个空向量？恭喜你声明了一个叫 `rows` 的函数，它不收参数，返回一个向量。哪里会发现写错？紧接着写 `rows.push_back(1)` 的时候。这就跟给函数试图追加一个元素一样滑稽，编译器当然不答应。第二行右侧是创建对象的表达式，`values.push_back(1)` 可以编译。嫌写太长，`std::vector<int> values{};` 也行。

<!-- after: ### `auto` 的小插曲：初始化列表 -->

```cpp
auto a{1};
auto b = {1};
```

看了半天，就多了一个等号。`a` 是 `int`，`b` 是 `std::initializer_list<int>`。于是 `b.size()` 得 1，写成 `a.size()` 却报错。把两行分别改成 `auto a{1, 2};` 和 `auto b = {1, 2};` 再编。直接用花括号推导的这一种只收一个初值，带等号的那一种照常推导列表。

<!-- lab: 43_deduction -->

<!-- after: ### `auto &&` 参数万能引用及其转发 -->

同样叫 `consume`，一个版本收 `std::string&`，会给旧字符串加上 ` stop`。另一个版本收 `std::string&&`，只打印它。转一手的人本来只想代为调用，写一句 `consume(value);` 却把两个实参都送进了修改版。为什么 `relay(std::string{"hill"})` 明明传了个临时对象？

`consume(value)` 的实参表达式 `value` 是左值，即使它所指的对象刚才是作为右值传进来的。要是痛定思痛改成 `consume(std::move(value));`，事情又倒过来了，两份一律选右值版。再看 `main` 的字符串，`oak` 没有被加上 ` stop`，显然跟直接调用的效果对不上。

```cpp
template<class T>
void relay(T&& value)
{
    consume(std::forward<T>(value));
}
```

传入 `name` 时 `T` 是 `std::string&`，`forward<T>` 给出左值。传临时字符串时 `T` 是 `std::string`，`forward<T>` 给出右值。所以最后只有 `oak` 变成了 `oak stop`。你用的是 C++20 的 `auto&& value`？用 `std::forward<decltype(value)>(value)`，效果相同。

<!-- lab: 16_forwarding -->

<!-- append -->

## 去掉一对括号，返回值就变成了副本

实验的 `points(score)` 本来返回 `int&`，调用者能直接加分。把函数里的 `return (score.points);` 改成 `return score.points;`，检查返回类型的 `static_assert` 会报错，外面的 `points(original) += 2;` 也过不了编译。`decltype(auto)` 采用 `decltype` 的规则，直接写成员名得到成员的声明类型 `int`。外面括起来以后按左值表达式处理，才得到 `int&`。这对括号平时看着最像多余的，这回删给你看。

<!-- lab: 05_auto -->

[类型推导规则](https://eel.is/c++draft/dcl.spec.auto) · [Alex 的 auto 教程](https://www.learncpp.com/cpp-tutorial/type-deduction-for-objects-using-the-auto-keyword/)
