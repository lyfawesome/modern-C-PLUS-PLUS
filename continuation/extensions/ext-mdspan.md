# 数组有六个数，第二行第一个是 4 还是 2？

把 `1 2 3 4 5 6` 存成一条数组，尺寸说好是两行三列。你写了 `i * 3 + j`。另一个同学看都不看，写 `i + j * 2`。拿第二行第一列 `[1, 0]` 喂进去，一个算出偏移 3，另一个算出偏移 1。同一段内存，谁算错了？

```cpp
using Shape = std::extents<std::size_t, 2, 3>;
std::mdspan<int, Shape> row_major{storage.data()};
std::mdspan<int, Shape, std::layout_left> column_major{storage.data()};
```

两个人都能算对，只是一个拿数组按行排，另一个按列排。默认 `layout_right` 让最右边的列下标连续。`layout_left` 让最左边的行下标连续。`extents` 说的是每一维有多大，布局才决定沿哪边走一步。你看，传进去的是同一个地址，没人悄悄复制一份转置矩阵。

C++23 的 `operator[]` 可收多个参数。`row_major[1, 0] = 40` 改的是 `storage[3]`，所以实验随后直接读数组也得 40。那你现在再加一句 `std::cout << column_major[1, 1] << '\n';` 呢？按列算偏移正好是 `1 + 1 * 2`，还是同一处，打印 40。只改了一边，另一边就变了。因为两边本来就在看同一个东西。

> {{ icon.warn }} 这个视图是借来的。手里只有 5 个元素还说是两行三列，最后那格也不会因为你写了 `extents` 就长出来。按实际缓冲区长度和约定布局构造视图，原数组要活到最后一次访问。

<!-- lab: 45_mdspan -->

[Nevin Liber · 多维视图与布局](https://nwcpp.org/talks/2023/MDSPAN.pdf#page=20) · [WG21 · `mdspan`](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2022/p0009r18.html)
