<!-- after: ## 创建线程 -->

请两个人各给小彭老师点 100 个赞，最后看看一共点了多少个。

```cpp
int a = 0;
int b = 0;
auto work = [](int& n) {
    for (int i = 0; i < 100; ++i) ++n;
};

std::jthread t1(work, a);
std::jthread t2(work, b);
t1.join();
t2.join();
std::cout << a + b;
```

才写第一份多线程程序，已经编译出错了。连 `work(a)` 都能编译，为什么 `std::jthread t1(work, a)` 就不行？

假如上面这个函数调用者先回去了，另一条线程才刚开始执行，那 `a` 还在吗？所以线程构造函数默认会把传进来的普通参数按值保存起来。调用时，准备把保存的那一份当右值传给 `work`，结果人家要的是个 `int&`。

把 `int&` 改成 `int` 也能编过，你猜这两个人忙了半天能点出几个赞？0 个。各自在副本上加了 100 次，原来的 `a` 和 `b` 纹丝不动。

保留 `int&`，改成这样。

```cpp
std::jthread t1(work, std::ref(a));
std::jthread t2(work, std::ref(b));
t1.join();
t2.join();
std::cout << a + b;    // 200
```

`<functional>` 里的 `ref` 包了一个引用，复制它仍然指向原来的对象。`<thread>` 里的 `jthread` 是 C++20 加的，构造好线程就可以跑了，`join` 等它跑完。这里两个局部变量活得够久，每人也只管自己那一份。

```cpp
std::jthread t1(work, std::ref(a));
std::jthread t2(work, std::ref(a));   // 省掉一个 b
```

省下一只 `int`，换来一个未定义行为。`++n` 要读旧值还要写新值，两个线程同时操作同一个普通整数，事后再 `join` 只能保证你等到了两个人，管不了那两个人之间的事。

<!-- end: ## 为什么数据竞争 -->

换成一张每个人都能来点赞的表。上面两种查法单线程都可以。要是别的线程能同时删人呢？

先把问题弄得更有意思一点。假定我们已经有两个**各自加了锁**的函数，一个 `contains`，一个 `at`。

```cpp
if (contains("小彭老师")) {
    return at("小彭老师");
}
```

`contains` 拿锁，查到有，释放锁。另一个人拿锁，删掉，释放锁。`at` 再拿锁，查不到，抛出 `std::out_of_range`。

大家都很守规矩，一次数据竞争都没有，程序照样错了。两个单独正确的操作，拼起来未必做得成一件事。至于上面原本连锁都没加的版本，边查边删还可能直接发生数据竞争，连抛异常都没法保证。

```cpp
int get(const std::string& name) {
    std::lock_guard lock{mutex};
    auto it = table.find(name);
    return it == table.end() ? 0 : it->second;
}
```

锁从 `find` 之前一直拿到返回值已经拷好。要是只把 `find` 包起来，刚解锁，同学把这一行删了，你拿着 `it` 又准备去哪里找 `second`？

```cpp
void add(const std::string& name) {
    std::lock_guard lock{mutex};
    ++table[name];
}

void erase(const std::string& name) {
    std::lock_guard lock{mutex};
    table.erase(name);
}
```

注意三个 `lock` 可以是三个局部变量，`mutex` 必须是同一个。新来的名字在 `add` 里会从 0 开始加，`get` 里却故意没用 `[]`。总不能刚删了一个人，查查删掉没有，顺便又给加回去了。

<!-- lab: 72_table -->

两个线程各加 100 次。等它们都做完，`int saved = scores.get("小彭老师");`，接着删掉再查。`saved` 还是 200，重新查是 0。试试把返回类型改成 `int const&`？光是没找到时的那个 0 就麻烦了，更别提删掉以后谁来保管你的引用。

<!-- append -->

## 把 `a` 分成两份，到底分的是谁？

对话里的 `a = nullptr` 是给 `a` 赋值，`a` 这个变量还在。把第二条线程的拷贝往上挪一挪。

```cpp
auto a = std::make_shared<int>(7);
auto b = a;
std::jthread t1([&] { a.reset(); });
std::jthread t2([&] { std::cout << *b; });
```

这次 `b` 已经有自己那份所有权，`a.reset()` 不能把 7 释放掉。可要是把 `a.reset()` 改成 `*a = 8` 呢？两个指针变量是分开了，下面的 `int` 还是同一个！又回到了一边读一边写的老问题。

确实需要一个线程清空 `a`，另一个线程随时从同一个 `a` 取一份出来，C++20 可以这样写。

```cpp
std::atomic<std::shared_ptr<const int>> a{std::make_shared<const int>(7)};
std::jthread t1([&] { a.store(nullptr); });
std::jthread t2([&] {
    auto b = a.load();
    if (b) std::cout << *b;
});
```

这次允许什么都不印，也允许印 7。`load` 已经取到了非空的 `b`，`store` 随后清空 `a` 也不妨碍读 `*b`。反过来，`store` 先完成，拿到的就可能是空指针，判断不能省。这里仍要保证 `a` 自己活到两条线程结束，`atomic` 没有允许一边销毁变量一边调用它的成员。

[标准里的原子 shared_ptr](https://eel.is/c++draft/util.smartptr.atomic.shared) · [jthread 的构造与析构](https://eel.is/c++draft/thread.jthread.class)

## 没有活，先睡一会儿

现在每点一次赞就排进队尾，另一头负责累加。队列暂时空着，该退出吗？一退出，过一秒钟送来的 4 和 7 就没人管了。

```cpp
std::unique_lock lock{mutex};
while (jobs.empty()) {
    // 等着
}
```

这就更巧了，谁要往里面放东西，也得先拿你手里这把锁。你不等到有东西不放锁，他不拿到锁放不了东西。

```cpp
std::unique_lock lock{mutex};
bool ready = changed.wait(lock, stop, [&] {
    return closed || !jobs.empty();
});
if (!ready || jobs.empty()) return;
int next = jobs.front();
jobs.pop();
lock.unlock();
total += next;
```

这里用 `condition_variable_any`。条件不满足，`wait` 等待时把锁交出去。另一头在同一把锁下放进 4、7，写好 `closed = true`，解锁后 `notify_one()`。醒来的线程重新拿锁检查。就算程序开始时这三个值早都写好了，第一次检查就能通过，用不着再等一次通知。

`closed` 都已经为真了，怎么还不退出？关门只是说以后不再放，刚放的两个数总得算完吧。第一次取 4，第二次取 7，第三次队列空了才退出。这里 `total` 只有这一条线程在加，主线程等它 `join` 以后才打印 11。

<!-- lab: 24_queue -->

再看没用上的 `!ready`。把条件改成 `[] { return false; }`，这下睡到明年也没戏了。主线程调用 `request_stop()`，这个接受 `stop_token` 的 `wait` 可以在条件仍不成立时返回 `false`，于是打印 `task ready=0`。`jthread` 析构时对还可连接的线程也会先请求停止再等它结束。工作函数要是压根不理停止请求，它还是得等。

<!-- lab: 24_stop -->

[Anthony Williams 讲为什么睡醒还要检查条件](https://www.justsoftwaresolutions.co.uk/threading/condition-variable-spurious-wakes.html)
