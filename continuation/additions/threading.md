<!-- after: ## 创建线程 -->

主线程往队列塞 4、7，工作线程把值一个个取出来，加到 `total`。有同学问，线程都创建了，紧跟着打印 11 行不行？创建只表示它能跑了，没说活已经干完。原例在 `worker.join()` 返回后才读，打印 `total=11`。把这句打印挪到 `join()` 前面，连一次安全的读都没了。此时工作线程可能正在写同一个 `int`。

<!-- append -->

## 少查一次表，怎么也没把竞争查没？

前面的 `count`、`at` 的确可以合成一次 `find`。可另一线程仍可能在「找到」和「取 `it->second`」之间删掉这一行。队列里有一模一样的麻烦。`front` 取值和 `pop` 删除都放在同一把锁内，先把那份 `int` 拿到手，解锁后才加到工作线程自己写的 `total`。

```cpp
const int next = jobs.front();
jobs.pop();
lock.unlock();
total += next;
```

这里还有一句 `changed.wait(lock, stop, [&] { return closed || !jobs.empty(); })`。等的时候释放锁，好让另一头真的能放任务。醒来拿回锁再核对条件。收到「关闭」并且没事可干，就返回。只听见有人敲一声 `notify_one` 就抓队首，任务没来时你准备抓什么？

取消实验把条件永远设为 `false`，主线程调用 `request_stop()` 后，等待返回 `false`，打印 `task ready=0`。C++20 的 `jthread` 析构也会先请求停止，再等可连接的线程结束。工作函数既不检查停止，又不肯返回时，这个析构照样得等，可别把 `request_stop()` 当成强杀。

<!-- lab: 24_queue -->
<!-- lab: 24_stop -->

## 引用计数用原子，外面的变量也跟着原子了？

原例里争的是同一个 `a`：一个线程读它来复制，另一个改它的值。复制不同的 `shared_ptr` 句柄可以共用引用计数，和同时动同一格 `a` 是两回事。C++20 给同一格的并发读写准备了 `std::atomic<std::shared_ptr<T>>`。下面存入 7，先取一份副本，再清空那格。

```cpp
#include <atomic>
#include <iostream>
#include <memory>
#include <thread>

int main()
{
    std::atomic<std::shared_ptr<const int>> slot{std::make_shared<const int>(7)};
    const auto snapshot = slot.load();
    std::jthread erase([&] { slot.store(nullptr); });
    erase.join();
    std::cout << *snapshot << ' ' << static_cast<bool>(slot.load()) << '\n';
}
```

存为 `shared_slot.cpp`，执行 `g++ -std=c++20 -pthread shared_slot.cpp -o shared_slot` 并运行。输出 `7 0`。第二个数说格子空了，第一个说手里那份副本还拥有对象。这里只让对象存 `const int`，省得下一位同学想当然地给可修改的 `int` 上一层智能指针，就宣布它能到处并发写了。

[Anthony Williams · 条件变量为什么需要条件](https://www.justsoftwaresolutions.co.uk/threading/condition-variable-spurious-wakes.html) · [标准草案 · 原子 shared_ptr](https://eel.is/c++draft/util.smartptr.atomic.shared)
