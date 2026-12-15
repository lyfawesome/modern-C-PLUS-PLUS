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

把 `work(a)` 拆开看。直接调用，`a` 是个左值，形参 `int& n` 正好能绑定它。交给线程时，构造函数默认把这个整数复制一份存起来。等新线程去调用 `work`，交出去的是那份副本的右值，`int&` 可不肯接。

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

两个线程各加 100 次。等它们都做完，`int saved = scores.get("小彭老师");`，接着删掉再查。`saved` 还是 200，重新查是 0。

要是嫌拷贝一个 `int` 太贵，把返回类型改成 `int const&` 呢？再看一眼 `? 0 : it->second`。一边是字面量 0，另一边是表里的整数，条件表达式给出的是一个 `int` 值。即使找到了，返回的引用也会指向临时对象！把两种情况分开写，直接 `return it->second`，又得回答另一个问题，解锁以后同学把这一项删了怎么办？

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
std::mutex mutex;
std::condition_variable_any changed;
std::queue<int> jobs;
bool closed = false;
int total = 0;

std::jthread worker([&](std::stop_token stop) {
    for (;;) {
        std::unique_lock lock{mutex};
        bool ready = changed.wait(lock, stop, [&] {
            return closed || !jobs.empty();
        });
        if (!ready || jobs.empty()) return;
        int next = jobs.front();
        jobs.pop();
        lock.unlock();
        total += next;
    }
});
```

这里的 `changed` 是个 `std::condition_variable_any`，`stop` 是 `jthread` 调用这个 lambda 时传进来的停止令牌。`wait` 先调用最后那个 lambda 检查条件。还没关门，队列又空，才放开锁等着。等它醒来，会重新拿锁，再查一次条件。

主线程这么干。

```cpp
{
    std::lock_guard lock{mutex};
    jobs.push(4);
    jobs.push(7);
    closed = true;
}
changed.notify_one();
worker.join();
std::cout << "total=" << total << '\n';
```

要是主线程动作太快，通知发出去了，工作线程连第一遍循环都还没进呢？通知是错过了，队列里的 4 和 7 又没跑。第一次检查就能通过，用不着再等一次通知。

`closed` 都已经为真了，怎么还不退出？关门只是说以后不再放，刚放的两个数总得算完吧。第一次取 4，第二次取 7，第三次队列空了才退出。这里 `total` 只有这一条线程在加，主线程等它 `join` 以后才打印 11。

<!-- lab: 24_queue -->

再看没用上的 `!ready`。单独做个实验，拿掉整个队列，把条件换成 `[] { return false; }`。这下睡到明年也等不到条件成立了。主线程也不送任务了，改成调用 `worker.request_stop()`。

接到停止请求，带 `stop_token` 的 `wait` 再检查条件，仍然不成立，返回 `false`。下面的程序用 `<future>` 里的 `std::promise<bool>` 把这个结果传回来。工作线程调用 `result.set_value(ready)`，主线程在 `finished.get()` 那儿等到结果，打印 `task ready=0`。

`jthread` 析构时对还可连接的线程也会先请求停止再等它结束。工作函数要是压根不理停止请求，它还是得等。

<!-- lab: 24_stop -->

[Anthony Williams 讲为什么睡醒还要检查条件](https://www.justsoftwaresolutions.co.uk/threading/condition-variable-spurious-wakes.html)
