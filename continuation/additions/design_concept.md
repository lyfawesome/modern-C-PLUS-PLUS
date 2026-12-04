## 都有 `label()`，怎么有一个不能印站名？

`Printed::label()` 还你 `"oak"`，`Numeric::label()` 还你 42。只写 `requires { item.label(); }`，两位都能通过。随后把 42 强行当成文本视图，编译器仍然会在函数体内拒绝。有了名字，怎么就提前宣布能用了？

```cpp
template<class T>
concept HasLabel = requires(const T& item) {
    { item.label() } -> std::convertible_to<std::string_view>;
};
```

外层 `requires(const T& item)` 规定拿一个常左值来检查。里面的花括号检查这个调用，箭头再要求它的结果可以转换成 `std::string_view`。`template<HasLabel T>` 限制 `show_label` 接受的类型。直接让 `show_label(Numeric{})` 试一次，诊断会指向没有满足约束。在实验中先走 `report`，里面的 `if constexpr` 根据相同的约束选择，才有机会打印 `no text label`。

> {{ icon.warn }} 上面的 `requires { xinxin.intro(); }` 若放在模板外，找不到成员会直接报错。这个实验在模板中检查依赖于 `T` 的表达式，替换失败才可以得到 `false`。

<!-- lab: 17_concepts -->

## 明明打算传左值，怎么拿右值验了一遍？

前言里 `declval<T>()` 的 `T` 和 `declval<T&>()` 的 `T&` 只差一个符号。拿 `AtDesk` 和 `TemporaryOnly` 各问一次。前者的 `scan() &` 只能在左值上叫，后者的 `scan() &&` 只能在右值上叫。旧检测得 0、1，新检测得 1、0。最后真正调用的是 `device.scan()`，`device` 这个表达式是左值，所以中间只出现一行 `desk`。判据照着真实调用写，能少一大类「检查都通过了怎么还编不过」的问题。

<!-- lab: 17_detector -->

## 既然一个 if 已经够用了

模板可以用 `if constexpr` 看数组长度 `N`。下面的 `first_or` 检查 `N > 0`，有值才取 `items.front()`，空数组就返回 `-1`。这件事查的是数组的大小，来一套专为它定做的 `concept` 就只好自己陪自己折腾了。

<!-- lab: 16_templates -->

> {{ icon.detail }} 随手用 `it += n` 看迭代器会不会跳还行，标准库的迭代器概念要求远比它多。前面演示用的双向循环里，正步数应做 `++it`，负步数做 `--it`。查 `std::derived_from<Derived, Base>` 的时候也别把模板参数看反。标准库没有上表的 `std::copy_assignable`、`std::move_assignable` 或 `std::is_equality_comparable`。可以从实际操作出发查 `std::assignable_from` 和 `std::equality_comparable`。

[标准的 requires 表达式](https://eel.is/c++draft/expr.prim.req) · [标准库迭代器概念](https://eel.is/c++draft/iterator.concepts)
