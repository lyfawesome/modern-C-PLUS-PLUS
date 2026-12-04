<!-- after: ### 贴士 1.4 -->

明明手上已经有数组了，自己写一个 `int sum(const int* first, std::size_t count)`，怎么还要调用者把长度复读一遍？遇到 C 接口，它确实要这两样。到了 C++20 自己写函数，可以直接要 `std::span<const int>`。

```cpp
int sum(std::span<const int> values);
```

例子里数组是 `{7, 2, 9}`。传 `all` 就数三个，传 `all.subspan(1)` 只数 2 和 9，得到 11。`subspan(1)` 从下标 1 开始，自己把大小缩成 2。要是专门弄个新 `vector` 把 2 和 9 抄一遍来做加法，那你做的工作比题目还多。`span` 借的是原数组。原数组死了，或者 `vector` 重分配了，原来的视图就不能继续拿来读。C++20 前可以看 GSL 的 `span`，或继续明确传地址和长度。

<!-- lab: 12_views -->

<!-- append -->

## 只有一个窗口管票，何必人人都有所有权？

例子拿 `make_unique<Ticket>(8)` 发一张票。`show(*issued)` 只借这张票看一眼，于是参数写 `const Ticket&`。给归档处接手才写 `auto archive = std::move(issued)`。打印 `moved=1` 说明这次 `unique_ptr` 原来的那位已经是空指针。下一个打印的 8 是归档处在读。

轮到 9 号票，`board` 和 `kiosk` 都要决定它至少活多久，这才用 `shared_ptr`。`board.reset()` 以后，还能通过 `weak_ptr` 的 `lock()` 临时取得所有权，读到 9。把 `kiosk` 也 `reset()`，又没有别人在持有它，`expired=1`。谁可以让票继续活，谁只问一句活没活，指针种类已经写明了。

<!-- lab: 09_ownership -->

## `reserve(3)`，怎么 `size()` 还是 0？

因为你只预定放东西的空间，还什么都没放。`push_back(17)`、`push_back(28)` 以后大小才是 2。随后用大于原容量的数再 `reserve`，原来的引用就无效了。实验先拿一个 `int` 保存 17，再预留更大容量，重新 `front()` 仍读到 17。等到 `clear()`，两个元素都没了，容量留下给下次用。想让对象一直活下去，惦记的是所有者。想要原地址始终能用，光惦记所有者还活着可不够。

<!-- lab: 11_sequence -->

[C++ Core Guidelines · 从独占所有权起步](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-unique) · [标准草案 · 容量](https://eel.is/c++draft/vector.capacity)
