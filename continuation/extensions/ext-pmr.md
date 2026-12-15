# 给了 4096 字节，怎么塞进了 8192 个字符？

[前面](cpp_tricks.md)有位同学，想要一块 1024 字节的缓冲区。后来发现，直接给他一个数组就行了。

现在还是这位同学。他想把收到的一行文字按空格拆成好几个单词，每个单词还想改一改，所以要用 `vector<string>`。他又嫌这样到处申请内存，希望处理这一行时，临时用到的东西统统在他给的数组里放。用完一行，整块地腾出来，处理下一行。

“那你就往数组里放一个 `vector` 嘛。”

请问，往数组里放了一个 `vector`，它的元素会跟着住进去吗？

## 先把房东找对

```cpp
std::vector<int> v;
v.push_back(4);
v.push_back(7);
```

`v` 本身是个局部变量。越放越多的整数存在另一块地方。地方不够，`vector` 算出自己想要多大一块，找它的分配器要。你就算把 `v` 本人塞进保险柜，整数也不会更安全。

C++17 在 `<memory_resource>` 里提供了一种办法。先拿一块地，交给一个专门管内存的对象。

```cpp
alignas(std::max_align_t) std::array<std::byte, 1024> storage{};
std::pmr::monotonic_buffer_resource pool{
    storage.data(), storage.size(), std::pmr::null_memory_resource()
};
std::pmr::vector<int> counts{&pool};
counts.assign({4, 7});
std::cout << "first=" << counts.front() << " size=" << counts.size() << '\n';
```

`std::byte` 一格一个字节。`alignas` 让数组的起点有合适的对齐。`pool` 记下起点和字节数，收到申请，就在剩下的空间里找个符合对齐要求的位置，从那里切一块出去。

注意第三个参数。你借给它 1024 字节，只说明“这儿有现成的，可以先用”。没说“不够时不许再去别处买”。不给第三个参数，它还会找默认的上游资源。这里指定的上游 `null_memory_resource()` 特别省心，问它要多少，它都抛 `std::bad_alloc`。

试着绕过容器，直接问 `pool` 要 4096 字节。

```cpp
try {
    (void)pool.allocate(4096);
} catch (const std::bad_alloc&) {
    std::cout << "budget exhausted\n";
}
```

```text
first=4 size=2
budget exhausted
```

把上游换成 `std::pmr::new_delete_resource()` 再跑一次，我这里只有第一行了。第二次申请太大，找上游拿到了，稍后由 `pool` 统一还给它。

<!-- lab: 40_pmr -->

`pmr` 是 polymorphic memory resource 的缩写。上面那句 `std::pmr::vector<int>` 展开来就是

```cpp
std::vector<int, std::pmr::polymorphic_allocator<int>>
```

`vector` 仍旧找自己的分配器，分配器再通过保存的资源指针去找 `pool`。这有个好处，把 `&pool` 换成另一个资源的指针，`counts` 的类型一个字也不变。给它写的函数还可以照用。

## 把 `int` 换成 `string`

好，回到拆单词的需求。这次大方一点，把上面的数组扩充到 4096 字节，上游照旧一毛不拔。第一个单词就有 8192 个字母。

```cpp
std::pmr::vector<std::string> loose{&pool};
loose.emplace_back(8192, 'x');
std::cout << loose.front().size();  // 8192
```

居然进去了！刚刚明明试过，超出限额一定会抛异常的呀？

先别管 `pmr`，拆开 `emplace_back` 看一下它要干哪两件事。

1. `vector` 要找个位置，能放下一个 `std::string` 对象。它找了 `pool`，这点要求很好满足。
2. 在这个位置上构造 `std::string(8192, 'x')`。字符串往哪儿放这八千多个字符？它也有自己的分配器。咱们写的是**普通的** `std::string`，从头到尾没人告诉它这里有个 `pool`！

等于给一摞书签规定了总重量，发现一张书签居然能夹进八千页的书里。

```cpp
std::pmr::vector<std::pmr::string> tight{&pool};
tight.emplace_back("abc");
std::cout << (tight.front().get_allocator().resource() == &pool) << '\n';  // 1
try {
    tight.emplace_back(8192, 'x');
} catch (const std::bad_alloc&) {
    std::cout << "rejected, first=" << tight.front() << '\n';
}
```

这回能看到 `rejected, first=abc`。长单词没放进去，头一个短单词还在。里面也换成 `pmr::string` 以后，外层分配器在构造元素时，能把分配器一并传进去。`emplace_back` 的参数还是原来两个，字符串却知道了那条规定。

为什么第一回特地用八千多个字符？因为拿 `"abc"` 做实验，有些实现直接把三个字符放在字符串对象肚子里，压根没去申请内存。看它没去堆上分配，就宣布字符串听你的了，冤不冤？所以短串我们直接问它，`get_allocator().resource()` 是谁。

## 那我把结果拷贝一份带走

```cpp
auto copy = tight;
std::cout << (copy.get_allocator().resource() == &pool);  // 0
```

刚才好不容易才传进来的分配器，又没传过去！

这里是**拷贝构造**。容器要向原分配器请教一件事，`select_on_container_copy_construction()`。多态分配器的回答是给你一个默认构造的分配器。这里没有改过默认资源，所以副本没跟着原件用这个局部的 `pool`。

想让副本也挤在里面？自己指名。

```cpp
decltype(tight) another{tight, &pool};
std::cout << (another.front().get_allocator().resource() == &pool);  // 1
```

`decltype(tight)` 就是把上面那个很长的容器类型照抄下来。至于该不该加 `&pool`，想想你这份副本准备留到什么时候。

<!-- lab: 81_pool -->

## 第一行处理完了，`clear()` 一下？

`clear()` 把单词析构了，`vector` 还留着容量。就算让整个容器析构，`monotonic_buffer_resource` 也不靠单独归还某一块来倒退分配位置。另开一次实验，保留 `storage` 和 `pool` 的定义，把 `loose`、`tight` 和那几份副本都换成下面这个循环。可别直接把循环接在它们后面，那几个容器还活着呢！

```cpp
for (int line = 0; line < 2; ++line) {
    {
        std::pmr::vector<std::pmr::string> words{&pool};
        words.emplace_back("hello");
        // 在这里用完 words
    }                 // 先析构所有借用这块内存的对象
    pool.release();   // 再整批归还，重新使用初始缓冲
}
```

你要是提前 `release()`，还活着的容器以为那块地方归它，下一个来申请的人也以为那块地方归它。省内存省到两个人合用同一个地址，可就省过头了。

[Ian McFarlane 的例子](https://www.kdab.com/a-guide-to-polymorphic-memory-allocators-in-c/) 还演示了怎样把每次分配都打印出来。设计缘由见 [Pablo Halpern 的 N3525](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2013/n3525.pdf)，拷贝时的选择和释放规则分别见 [多态分配器](https://eel.is/c++draft/mem.poly.allocator.mem) 与 [单调缓冲资源](https://eel.is/c++draft/mem.res.monotonic.buffer)。
