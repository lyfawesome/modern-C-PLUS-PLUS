# `std::move` 到底把什么搬走了？

手上有一批标签 `original`，开头写的是 `north`。现在另做一批，第一项改成 `south`。最省事的写法是直接复制。

```cpp
Batch copied = original;
copied.labels.front() = "south";
```

这一改，`original` 那头还是 `north`。它俩各有一个 `vector`，改一个字不能靠心灵感应传给另一个。为了一份独立副本，这次复制很有用。

然而，下一步只想给原来那批标签换个主人。要是再复制整份 `vector`，复制完又把旧的扔了，这一趟在忙些什么？把同一个 `original` 交给移动构造。

```cpp
Batch moved = std::move(original);
```

有同学把它改成 `static_cast<void>(std::move(original));`，再打印 `original.labels.front()`，发现还是 `north`。好，已经把 `std::move` 的作用测出来了。它只把 `original` 转成一个可以用来移动的右值表达式。上面有 `Batch moved = ...`，才会调用 `Batch` 的移动构造，里面的 `vector` 随成员一起移动。

> {{ icon.warn }} 原例真正移动以后，先给 `original.labels` 赋了 `{"spare"}`，然后才读第一项。库保证这个移后对象仍然有效。想读 `front()`，得先保证它有元素。可别看到自己的那版库把它留空，就顺手把「一定是空的」写进接口文档。

假设又倒退回 C++98。只是转交这个 `vector` 的内容，可以先造一个空的 `Batch moved`，然后写 `moved.labels.swap(original.labels)`。接收者原本装了什么，交出者最后就会领回什么。所以旧版实验印了 `original empty=1`，因为交换前接收者刚好是空的。将来 `Batch` 加了第二个容器，手写的交换也得跟着查一遍。这里默认生成的移动构造已经知道 `Batch` 有哪些成员。

<!-- lab: 55_move_cpp98 -->

## 既不能复制，又不能移动，怎么还能 `return`？

实验后半段把 `Marker` 的复制和移动都用 `= delete` 禁掉，`return Marker{42};` 依然通过。C++17 起，这个同类型的纯右值直接构造函数的结果对象。如果非得在外面包一层 `std::move(Marker{42})`，才真的要调用那个被删掉的移动构造。为了「让它更快」而把本来用不着的操作硬写出来，编译器只好让你一行都跑不了。

<!-- lab: 10_moves -->

[Abseil · 临时对象和移动构造](https://abseil.io/tips/77) · [标准草案 · 拷贝省略](https://eel.is/c++draft/class.copy.elision)
