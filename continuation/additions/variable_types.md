## 平均值明明是 `double`，怎么印了个整数？

数一遍数组 `{1, 4, 0, 2}`。`continue` 跳掉 0，最后 `total` 是 7，`active_rows` 是 3。刚学会用 `double`，想必下面这行就能印出 2.33333……

```cpp
const double average = total / active_rows;
```

实际印了 2。`total` 和 `active_rows` 都是整数，除法先产生整数 2，轮到左边 `double` 接手的时候，小数早没了。给左边换成 `long double` 也救不回来。把类型改在右边，除法开始之前就把一个操作数转成小数。

```cpp
const double average = static_cast<double>(total) / active_rows;
```

尖括号里写目标类型，圆括号里写要转换的值。这次用 `double` 做除法，才得到 2.33333。还得留心输入。如果 0 都被跳过，数组里又全是 0，那么 `active_rows` 就是 0。求平均值之前得先决定这种情况下输出什么。

### 三个 7，还是一个 3 和一个 7？

```cpp
std::vector<int> repeated(3, 7);
std::vector<int> listed{3, 7};
```

第一种拿两个数当构造函数的参数，用 7 重复 3 次。第二种有 `initializer_list` 构造函数可用，拿两个数当元素，所以 `size()` 分别是 3 和 2。看到变量刚定义就在给初值叫初始化，之后再写 `total = 42;` 就是改值。例子开头的 `int total{};` 从 0 开始，删掉 `{}` 会让随后第一次 `+=` 去读一个尚未初始化的局部整数。

<!-- lab: 03_types -->

## 「12 seats」也能读出 12，为什么要拒绝？

`std::from_chars` 看开头，能读多少就读多少。`"12 seats"` 开头确实有个数，`error` 可以表示成功，`tail` 却停在空格上。我们要解析整格数字，把检查 `tail` 的条件删掉再试，`12 seats` 果然也能买到票。

```cpp
const auto [tail, error] = std::from_chars(begin, end, value);
```

方括号把返回结果拆成两个名字。`tail` 表示字符读到哪里，`error` 交代转换有没有失败。整格读完了，还要问业务自己肯不肯收。`"-1"` 格式没错，然而你大概也没见过退还负一张票的售票机。

<!-- lab: 03_input -->

[Alex 的初始化一课](https://www.learncpp.com/cpp-tutorial/variable-assignment-and-initialization/) · [整数转换规则](https://eel.is/c++draft/charconv.from.chars)
