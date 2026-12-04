# 明明准备了 1024 字节，凭什么再到堆上拿？

处理一条消息，几个容器同时开工、一起走人。想让它们先用这一段 1024 字节的缓冲，不够就报错。平常的 `std::vector<int>` 调整容量时向自己的分配器要空间，没听过我们这条规矩。C++17 让 `std::pmr::vector<int>` 换一份内存资源。

```cpp
std::pmr::monotonic_buffer_resource pool{
    storage.data(), storage.size(), std::pmr::null_memory_resource()
};
std::pmr::vector<int> counts{&pool};
```

把 4、7 放进 `counts`，它向 `pool` 要位子。接着直接向同一个资源要 4096 字节，池内还没满也放不下，就去找上游。`null_memory_resource()` 的工作就是拒绝任何分配，抛出 `std::bad_alloc`，实验捕获后打印 `budget exhausted`。把构造 `pool` 的第三个参数换成 `std::pmr::new_delete_resource()`，再来一遍。这次在内存充足时能从上游拿到那块，输出少一行。谁穷了找谁要，应该让构造资源的人决定。

> {{ icon.warn }} 先让容器退出作用域，再 `pool.release()`。容器销毁整数或其他元素，资源负责放掉成批的存储。`monotonic` 不会在容器单独调用释放时回收旧块，也不会替还活着的容器挨个析构元素。谁先走都交代清楚了，才有资格省这几次分配。

<!-- lab: 40_pmr -->

[Ian McFarlane · 用同一资源管理分配](https://www.kdab.com/a-guide-to-polymorphic-memory-allocators-in-c/) · [标准草案 · 单调缓冲资源](https://eel.is/c++draft/mem.res.monotonic.buffer)
