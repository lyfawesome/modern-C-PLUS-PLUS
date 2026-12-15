# 函数已经把 5 给我了，怎么接着给 7？

你写了个查找函数，整本书里只有第 5 页和第 7 页提到了“协程”。要把这两页的页码告诉我。

```cpp
std::vector<int> hits() {
    return {5, 7};
}
```

有人嫌申请内存，换成 `std::array<int, 2>`。我看还是 `vector` 实在，难道你没搜以前就知道有几页？

现在把这本书改成一万本书。我只想按一下“查找下一个”。你打算把一万本都查完，才肯告诉我头一本第 5 页就有？

## 让调用者决定查到哪儿

可以像[函数式编程](lambda.md)里做的那样，找到一页就调用一次回调。回调说够了，你就停。

```cpp
void search(auto found) {
    for (int page : {4, 5, 6, 7, 8}) {
        if (page % 2 != 0) {
            if (!found(page)) {
                return;
            }
        }
    }
}

search([](int page) {
    std::cout << page << '\n';
    return false;
});
```

这里用“页码是奇数”冒充“这一页搜到了”，方便大家检查。只要第一个结果，这么写挺好。

可过了一会儿，我又点了一下“下一个”。刚才 `return` 时，循环走到哪里，还留着吗？

你当然可以写一个类，成员里存着书翻到哪一页了。每次调用 `next()`，先从成员里取出上次的进度，找到下一页再写回去。等你写完就发现，本来 `for` 循环自己记得好好的，全因为你想中间出来一趟，害得你把它的活儿又做了一遍。

## 想出来一趟，别急着 `return`

```cpp
#include <generator>

std::generator<int> checkpoints() {
    co_yield 5;
    co_yield 7;
}

for (int page : checkpoints()) {
    std::cout << page << '\n';
}
```

这是 C++23 的 `std::generator`。`co_yield 5` 把 5 交给正在迭代它的人，函数暂停。对方往前走一步，它从刚才停下的地方继续，执行 `co_yield 7`。最后一次往前走，它才把这个函数跑完。加个 `break`，果然只打印 5。

<!-- lab: 46_generator -->

这可证明不了它偷了懒！你返回一个装满了结果的 `vector`，我在循环里 `break`，不也只打印 5 吗？

得在**查找的地方**加打印。

```cpp
struct Trace {
    ~Trace() { std::cout << "close\n"; }
};

std::generator<int> hits(std::array<int, 5> pages) {
    Trace file;
    for (int page : pages) {
        std::cout << "read " << page << '\n';
        if (page % 2 != 0) {
            co_yield page;
        }
    }
    std::cout << "end of file\n";
}
```

`Trace` 假装是一个打开的文件，析构时打印 `close`。调用代码故意多加了一层大括号。

```cpp
{
    auto results = hits({4, 5, 6, 7, 8});
    std::cout << "ready\n";
    for (int page : results) {
        std::cout << "found " << page << '\n';
        break;
    }
    std::cout << "out of loop\n";
}
std::cout << "out of scope\n";
```

```text
ready
read 4
read 5
found 5
out of loop
close
out of scope
```

现在把 `break;` 注释掉再跑一遍。多出来的可不止一句 `found 7`。

```text
ready
read 4
read 5
found 5
read 6
read 7
found 7
read 8
end of file
close
out of loop
out of scope
```

第 8 页又没搜到，干吗还读它？你知道全书只有两个结果，循环可不知道。得再找一趟，直到翻完第 8 页，才知道真没了。这一趟把函数跑到了末尾，局部对象 `file` 也就当场析构了。

再看刚才有 `break` 的那一趟。

调用 `hits` 以后先印 `ready`，一页都还没查。范围 `for` 开始取迭代器，才读第 4 页，没找到，接着读第 5 页。查找函数停在 `co_yield`，外面拿到 5，`break` 走人。

注意 `out of loop` 居然印在 `close` 前面。退出循环时 `results` 还在，第 5 页那个暂停点也在。等出了外层大括号，`results` 析构，把暂停着的协程销毁，里面还活着的局部对象才跟着析构。所以看得见 `close`，却看不见写在函数末尾的 `end of file`。

```cpp
auto results = hits({4, 5, 6, 7, 8});
auto it = results.begin();   // 第一次点查找，停在 5
if (it != results.end()) {
    std::cout << *it << '\n';
    ++it;                    // 第二次点查找，停在 7
    if (it != results.end()) {
        std::cout << *it << '\n';
    }
}
```

真要做“下一个”按钮，把 `results` 和这个迭代器都留下。别每次按按钮都重新 `begin()`，同一个 `std::generator` 只许这样开始一遍。这里也没人替你开后台线程，碰到一本难搜的书，按按钮的线程照样得等。

<!-- lab: 82_yield -->

## 倒回 C++20，谁在保管刚才那个 5？

C++20 已经有 `co_yield`，还没有标准库的 `generator`。咱们只求能交出整数，自己做个 `Steps`。调用者想这么写。

```cpp
Steps checkpoints(int first) {
    co_yield first;
    co_yield first + 2;
    co_return;
}

auto steps = checkpoints(5);
while (const auto value = steps.next()) {
    std::cout << *value << '\n';
}
```

`next()` 返回 `std::optional<int>`，有值就用，没有就退出。要给上次停下的函数打个招呼，`Steps` 里得留一个协程句柄 `handle_`。函数的参数、跨暂停点还要用的局部状态，以及一个叫 promise 的对象，都能随协程帧一起保存。

那 `steps` 是谁造出来的？翻到完整例子的 `Steps::promise_type` 里，先看这一小段。

```cpp
Steps get_return_object() noexcept {
    return Steps{Handle::from_promise(*this)};
}
```

这里的 `*this` 就是这次调用的 promise 对象。`Handle` 是 `std::coroutine_handle<promise_type>` 的简写，`from_promise` 找到对应的协程句柄。编译器安排调用 `get_return_object()`，于是外面拿到一个保存着这个句柄的 `Steps`。以后你叫 `steps.next()`，它就知道该恢复哪一次调用了。

还差一件事。外面怎么知道这回查到了几？咱们在同一个 promise 对象里留一格整数。

```cpp
int current{};

std::suspend_always yield_value(int value) noexcept {
    current = value;
    return {};
}
```

在这里，可以把 `co_yield first` 理解为 `co_await promise.yield_value(first)`。先把 5 写进 `current`，再等那个返回的 `std::suspend_always`。顾名思义，它总要求暂停，于是轮到调用 `resume()` 的人接着干。

```cpp
std::optional<int> next() {
    if (!handle_ || handle_.done()) {
        return std::nullopt;
    }
    handle_.resume();
    if (handle_.done()) {
        return std::nullopt;
    }
    return handle_.promise().current;
}
```

为什么前后各问一遍？

第一次进来，`initial_suspend()` 让它停在函数体开始前。恢复，写 5，暂停，没结束，读到 5。第二次恢复，写 7，暂停，读到 7。第三次恢复，`co_return` 会走 `return_void()`，随后停在 `final_suspend()`。此时 `current` 里**还是 7**！恢复后不问 `done()` 就会再发一次。恢复前问，是防止有人拿着走完的句柄又来一次 `resume()`。开头的 `!handle_` 还照顾了句柄已经被移走的对象。

最后 `Steps` 析构时调用 `destroy()`。移动构造用 `std::exchange` 拿走句柄，给原对象留下空句柄，免得销毁两遍。这个短例子对未捕获的异常直接 `std::terminate()`，没有实现把异常带回调用者的功能。

<!-- lab: 31_coroutine -->

## 给它插一行，看看咱们偷了什么懒

```cpp
co_yield first;
co_await std::suspend_always{};
co_yield first + 2;
```

在前面的完整例子里改 `checkpoints`，保留末尾的 `co_return;`。我只在中间歇了一下，怎么依次印出了 `5`、`5`、`7`、`done`？

第二次暂停没经过 `yield_value`，根本没有新整数。咱们却把“恢复后还没结束”当成了“刚交了一个整数”。原来 `next()` 能用，全靠约好**中途只在交出结果时暂停**。标准库 `generator` 的 promise 干脆不让你随便在里面写这种 `co_await`。

还有一个字也别随便添。`checkpoints(int first)` 把整数留在帧里，改成 `const int& first` 再写 `auto s = checkpoints(5);`，那个临时的 5 在分号处就到寿了。等 `s.next()` 来读，函数甚至还没来得及执行第一句。

[Lewis Baker 的协程入门](https://lewissbaker.github.io/2017/09/25/coroutine-theory) 从普通函数的栈帧讲起。再看 [生成器提案 P2502R2](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2022/p2502r2.pdf) 和 [标准库的 `generator`](https://eel.is/c++draft/coro.generator)，可以查到 `begin` 的前提和被删除的 `await_transform`。
