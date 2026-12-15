## 先别看 `b`，把它删掉

```cpp
int a = 4;
modify(&a);
```

现在应该没什么争议了。一个 `int`，怎么能往第二个 `int` 里写呢？那在下面补一句 `int b = 5;`，什么时候就算给 `a` 扩容了？

有人说，调试的时候看见 `&b` 的确就在 `&a` 后面，刚巧差了 `sizeof(int)`。

还有个更好的办法，根本不用碰运气。

```cpp
struct Pair { int a, b; };
Pair p{4, 5};
modify(&p.a);   // 还是错
```

就算在你的平台上这两个成员紧挨着，`p.a` 仍然是一个单独的 `int`。对指针做加减时，这样的对象按只有一个元素的数组处理。

```cpp
int* pa = &p.a;
int* pb = pa + 1;   // 可以，到了尾后
int* pc = pb - 1;   // 可以，又回来了
*pc = 9;            // 可以，改的是 a
*pb = 9;            // 不可以，尾后没有元素
```

假如连 `pa + 1` 都不许算，那前面学过的 `for (auto it = begin; it != end; ++it)` 走到最后一个元素时，岂不是连循环都退不出去了？一个范围用左闭右开表示，允许到达终点，到了终点就不能再取值了。

所以开头那道题的错误发生在 `*pb = 9`。到了这里已经是未定义行为，再追问 `return b` 只能在 5 和 9 里选一个，编译器可没参加这场单选考试。

## 那怎么写才能保证第二个数从 5 变成 9？

先改调用，再改接口。

```cpp
int values[]{4, 5};
modify(values);
std::cout << values[1];   // 9
```

`modify` 一行没改，`values` 转成指向第一个元素的指针，这下 `pa + 1` 真有第二个元素可指了。可另外一个人还是能写出 `modify(&a)`。既然明摆着需要两个元素，干吗不让他传两个？

把原来接收 `int*` 的函数整个换掉。别留着给新函数当重载，否则 `modify(one)` 还能从老路溜进去，连 `modify(two)` 都会优先选指针版。

```cpp
void modify(std::span<int, 2> a) {
    a[1] = 9;
}

int a = 4;
int one[]{4};
int two[]{4, 5};
modify(two);    // 编译通过
modify(one);    // 编译出错
modify(&a);     // 编译出错
```

`std::span<int, 2>` 里的 2 是类型的一部分。传内置数组时，编译器知道数组有多长。那传 `int three[]{4, 5, 6};` 呢？照样编译出错！我们写的是“正好两个”。如果打算只改前三个数中的第二个，可以明说 `modify(std::span{three}.first<2>())`。

要是非要自己写 `std::span<int, 2>{&a, 2}` 呢？那是你亲口保证从 `&a` 开始有两个元素。这个保证是假的，构造视图时就已经违反了前提。

[指针的加减法](https://eel.is/c++draft/expr.add) · [span 的构造条件](https://eel.is/c++draft/span.cons)

## 不越界了，怎么又有未定义行为？

把第二个元素的修改交给另一条线程。

```cpp
int values[]{4, 5};
std::jthread t([&] { values[1] = 9; });
std::cout << values[1];
```

这回同一个数组，同一个元素，绝对没有认错。到底输出 5 还是 9？

怎么又是这道题！

恰好因为两边碰的是同一个 `int`，一边写一边读，既没有用原子操作，又没有同步把它们排好先后，构成了**数据竞争**。还是未定义行为。哪怕一边写 5，另一边也只想读出 5，照样不行。

```cpp
int values[]{4, 5};
std::cout << values[1] << ' ';  // 5
std::jthread t([&] { values[1] = 9; });
t.join();
std::cout << values[1];         // 9
```

第一次读的时候，线程还没创建。第二次读的时候，`join` 已经等它结束。`jthread` 的析构函数不是也会等吗？可惜上一版打印完才出作用域，等得有点晚。

## 只等这一句写完，剩下的你接着干

假如线程写完数据，后面还有一个小时的工作，`join` 就等得太久了。给它加个进度标志。

```cpp
int payload = 0;
std::atomic<bool> ready{false};

std::jthread writer([&] {
    payload = 42;
    ready.store(true, std::memory_order_release);
    ready.notify_one();
});

// 主线程接着读
while (!ready.load(std::memory_order_acquire)) {
    ready.wait(false, std::memory_order_relaxed);
}
std::cout << payload;
```

`wait(false, ...)` 里的 `false` 是“等它变成假”吗？刚好读反了。它说的是“值还是 `false` 就等着”。碰巧写线程在 `load` 和 `wait` 两句之间就干完了，`wait` 一看已经是 `true`，也就不用睡了。

`payload` 也是普通 `int`，凭什么这次就敢读？

用手指沿着程序走一遍。42 写好以后，写线程才以 `release` 存入 `true`。读线程在 `load` 那一行以 `acquire` 读到了这次存的 `true`，才跳出循环读 42。两个线程各自内部的先后顺序，由中间这一对原子操作接了起来。这条从写 42 到读 42 的先后关系，叫作 happens-before。

试着把整个 `while` 换成下面一行。

```cpp
ready.wait(false, std::memory_order_acquire);
```

这里也行。标志只从假变真一次，`wait(false)` 发现值已经变了就返回，哪怕通知在它开始等以前就发出去了。原版特地把 `wait` 写成 `relaxed`，醒了再到循环条件做一次 `acquire`。要是两个地方都改成 `relaxed`，`ready` 自己没问题，两个普通的 `payload` 访问却又缺了同步。多喊几遍 `notify_one` 也补不回来。

<!-- lab: 25_memory -->

## 只管自己就够了的原子变量

门口放一个 `std::atomic<int> visitors{0};`，东西两扇门各有一位同学负责计数，每边都进了 100 个人。每来一个人，照下面这样加一，总数能少吗？

```cpp
auto n = visitors.load(std::memory_order_relaxed);
visitors.store(n + 1, std::memory_order_relaxed);
```

两人先后都读到 0，再先后都写入 1。两次加一，合计加一。把内存序全部改成最强的 `seq_cst` 也允许这个顺序。

```cpp
visitors.fetch_add(1, std::memory_order_relaxed);
```

把读、加、写合成一次原子操作，才不会丢掉另一个人的加一。这回没有 `payload` 要顺便传出去，两次 `join` 以后再看总数就得到 200。

<!-- lab: 25_relaxed -->

[Jeff Preshing 讲 acquire 和 release](https://preshing.com/20120913/acquire-and-release-semantics/) · [标准中的数据竞争](https://eel.is/c++draft/intro.races) · [内存序](https://eel.is/c++draft/atomics.order) · [原子等待](https://eel.is/c++draft/atomics.wait)
