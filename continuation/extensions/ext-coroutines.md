# `return 5` 写完了，怎么再给一个 7？

写一个函数给调用者两个检查点 5、7。你想说，打包成 `vector` 送出去不就好了？当然。可调用者读完 5 就可能停，第二个值也可能得算半天。这里希望对方要一个，我们才算一个。

```cpp
std::generator<int> checkpoints()
{
    co_yield 5;
    co_yield 7;
}
```

第一次迭代，协程在第一句 `co_yield` 交出 5，暂停。迭代器前进一步，它从暂停处继续，交出 7。把实验里输出那一行后面加一个 `break`，就只看得到 5。别给这几行想象一个没写过的后台线程，例子就是在迭代它的线程上恢复的。

<!-- lab: 46_generator -->

## C++20 带了 `co_yield`，怎么还要写这么多？

C++20 已经允许函数暂停。它没送你 C++23 的 `std::generator`。要自己实现 `Steps`，谁把 5 留下来、哪一次恢复到 7、不再读取后谁销毁协程帧，这几件事马上就得有人签字。

`co_yield first` 让 `promise_type::yield_value(5)` 把 5 写进 `current`，它返回 `std::suspend_always`，于是这个 `co_yield` 的等待总会暂停。调用者的 `next()` 恢复协程，若还没到最终暂停点，就读 `current`。再调用，读到 7。第三次恢复碰到 `co_return`，它进入最终暂停，`next()` 看见 `done()` 才还你 `nullopt`，然后 `while` 退出，打印 `done`。`Steps` 析构时用它持有的句柄 `destroy()`。

> {{ icon.warn }} 给协程参数传 `int first`，帧能留住自己的那个整数。若改成 `const int& first` 又借来一个马上会销毁的对象，下次恢复时可没有人替你把那个对象变回来。

`co_await` 使用等待对象决定是否暂停、怎么恢复和恢复后得到什么。`co_yield` 把要交付的值先给 promise，再等待 `yield_value` 返回的对象。`co_return` 把结束这件事也交给 promise。上面的 `generator` 省掉的就是这些协议代码，哪怕你只想交两个整数，它们也得有人写。

<!-- lab: 31_coroutine -->

[Lewis Baker · 暂停、恢复、销毁](https://lewissbaker.github.io/2017/09/25/coroutine-theory) · [WG21 · `std::generator`](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2022/p2502r2.pdf)
