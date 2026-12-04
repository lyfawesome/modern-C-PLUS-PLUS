<!-- after: ## 虚函数的缺点 -->

给播报程序存一组待办。先放一条捕获站名的 lambda，再放一个用成员变量记延误分钟数的 `Delay`。你要给 lambda 补个共同的基类？它连类名都没地方给你写。

```cpp
std::vector<std::function<std::string()>> announcements;
announcements.emplace_back([name = std::move(stop)] { return "next: " + name; });
announcements.emplace_back(Delay{5});
```

数组的元素全是 `std::function<std::string()>`，约好无参数、返回字符串。播报时每项都直接写 `announce()`。真正的闭包和 `Delay` 还各自待在包装器里，这就是把具体类型从调用者眼里擦掉。

<!-- lab: 20_erasure -->

## 擦掉之后，到底是谁在算 5？

手写版的入口类型叫 `Rule`。一个 `Rule` 只持有一个 `unique_ptr<Interface>`。构造函数收到具体的函数对象，分配一个 `Model<F>` 并把函数对象移进其成员。拿实例写 `next(5)`，先进 `Rule::operator()`，再通过 `Interface::apply` 那个虚函数找到 `Model<F>::apply`，最后才算出 8。

这一版擦掉类型之后还有虚函数。我们免的是让每种函数对象自己继承一个基类。把 `Rule next{std::move(owning)};` 改成 `Rule next{owning};`，编译器会抱怨 `Rule` 的复制构造已删除，因为成员 `unique_ptr<Interface>` 不可复制。另外，捕获着独占指针的 lambda 本身也不可复制。C++23 的 `std::move_only_function<int(int)>` 可以直接接收这个 lambda，无须要它交第二份。

<!-- lab: 38_erased -->

[Sean Parent 的值语义与基于概念的多态讲义](https://sean-parent.stlab.cc/papers-and-presentations/#value-semantics-and-concept-based-polymorphism)
