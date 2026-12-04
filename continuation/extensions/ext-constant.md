# 三个 `const`，哪个能让仓库继续卖货？

货架一排放 6 件，4 排就是 24 件。关门时还剩 5 件，装一箱就行。我们要让编译器先验算货架容量。至于最后剩几个，得等这一天真过完了才知道。

```cpp
constexpr int boxes_for(int items) { return (items + 5) / 6; }
static_assert(boxes_for(12) == 2);
```

`static_assert` 在编译时检查结果，写错就不给你程序。`constexpr` 写在函数上，允许在常量求值中用它，普通运行也能叫 `boxes_for(remaining)`。代码用的是小的非负件数。要接任意非负 `int`，`items / 6 + (items % 6 != 0)` 可以省掉可能溢出的那次加法。

```cpp
consteval int declared_capacity(int rows) { return rows * 6; }
constinit int remaining = declared_capacity(4);
```

这里两个长得差不多的关键字，管的压根是两回事。

- `consteval` 管函数。实验里的 `declared_capacity(4)` 必须能在常量求值时算出 24。随手把普通调用点的 4 换成一个非 `const` 局部变量 `rows`，哪怕刚写 `int rows = 4`，编译器也不准你调用。
- `constinit` 管变量的初始化。要求 `remaining` 在静态初始化阶段就有初值。后面的 `remaining -= sold` 照写，跑出来还是 `opened=24 left=5 boxes=1`。不信就把 `constinit` 改成变量的 `constexpr`，看编译器会在哪一行不让你卖货。

倒回 C++17，把函数改成 `constexpr`，`main` 里的 `constexpr int opening = declared_capacity(4);` 仍然会检查常量求值。全局库存改写为 `int remaining = declared_capacity(4);` 也就能跑，只是将来改掉初值时，编译器又允许它在运行期初始化了。这是 C++20 那两个词值回票价的地方。

<!-- lab: 18_constant -->

## 同一函数调用两遍，为什么印两样？

C++23 的 `if consteval` 选择当前求值正在走的分支。第一笔用 `constexpr auto label = which_path();`，印 `constant`。第二笔把 `which_path()` 直接交给输出，印 `ordinary`。哪怕把优化开到 `-O2`，第二笔也不会偷偷改口。优化器知道答案，和源码要求这次做常量求值，是两件事。

<!-- lab: 44_consteval_branch -->

[Rainer Grimm · `consteval` 与 `constinit`](https://www.modernescpp.com/index.php/c-20-consteval-and-constinit/) · [标准草案 · `if consteval`](https://eel.is/c++draft/stmt.if)
