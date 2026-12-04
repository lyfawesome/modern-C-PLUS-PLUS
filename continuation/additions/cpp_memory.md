## 5 还是 9？先问这两个 `int` 是不是一个数组

`pa` 只指着 `a`。这时 `pa + 1` 可以形成一个尾后指针，不能拿它指挥别的对象。`*pb = 9` 一做，程序就已经越过标准的规则了。开调试器发现 `b` 的地址挨着 `a`，只能说明那一回碰巧挨着。哪怕收到一万个 9，也没把两个局部变量变成数组。

真要给第二个位置写 9，就把这两个值放在同一个数组里。

```cpp
#include <iostream>

int main()
{
    int values[]{4, 5};
    int* first = values;
    *(first + 1) = 9;
    std::cout << values[1] << '\n';
}
```

存为 `same_array.cpp`，用 `g++ -std=c++20 same_array.cpp -o same_array` 编译。Windows 用 `./same_array.exe`，其他系统用 `./same_array`，都打印 9。

## 这回地址没错，两条线程谁先看见 42？

写线程先存 `payload = 42`，再用 `release` 把 `ready` 写成 `true`。读线程用 `acquire` 读到该次写下的 `true`，才去读 `payload`。

```cpp
payload = 42;
ready.store(true, std::memory_order_release);
ready.notify_one();
```

实验里 `wait` 只用于等标记变了。下一轮 `load` 读到 release 写入的值，才建立同步关系。把这个 `load` 的 `acquire` 换成 `relaxed`，两句看起来还和以前一样排着，语言却不再给那次普通整数读写同步保证。`notify_one()` 是叫人醒来，顺序是两边的原子操作约好的。前版在你电脑上打印了 `payload=42`，也证明不了改坏的版本正确。

<!-- lab: 25_memory -->

## 那为什么数 200 个人就敢用 relaxed？

两条线程各把同一个 `atomic<int>` 加一百次。这里要的是计数器自己每次原子加一。主线程 `join()` 等完两边再读，答案就是 200。要是一条工作线程先写普通的 `payload` 再加计数，另一条工作线程想看到计数增加后就读 `payload`，还得另有同步。这里的 `relaxed` 只保证计数器自身的原子读写，两条工作线程之间的那笔普通读写并没排好顺序。

<!-- lab: 25_relaxed -->

[标准草案 · 指针加法](https://eel.is/c++draft/expr.add) · [Jeff Preshing · 发布和接收](https://preshing.com/20120913/acquire-and-release-semantics/) · [标准草案 · 内存序](https://eel.is/c++draft/atomics.order)
