# 日志天天报同一行，谁犯的错？

程序一块儿写了十几个 `report(...)`。出事了，记录却永远指向 `report` 函数体里那一行。你定位到了什么？定位到日志都是由日志函数打出来的。谢谢，早就知道了。

```cpp
Report report(std::string_view message,
              std::source_location site = std::source_location::current())
{
    return {message, site};
}
```

`report("stock too low")` 只给一个实参。第二个实参采用那个默认表达式，`current()` 记录的是调用所在的位置。函数把消息和这个位置都交回去，实验比较记录的行和调用行，打印 `at caller=1`。

不信就把 `current()` 挪进函数体。把返回句改成 `return {message, std::source_location::current()};`，再次运行，最后变成 `at caller=0`。再包一层 `report_stock` 时也是这个道理。要让真正的调用者出现在记录里，默认参数要放在外层，由它把收到的 `site` 传给里层。

以前可以在每个调用点写 `__FILE__`、`__LINE__`，嫌复读就再定义一个宏。C++20 连这些实参都能省。可这只省了报位置的功夫。例子里的 `message` 借的是字符串字面量。把字面量换成一个临时 `std::string`，临时对象在调用所在的完整表达式结束时就销毁了。想留着消息，给 `Report` 一个自己的 `std::string` 成员。

<!-- lab: 47_location -->

[WG21 · `source_location`](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2019/p1208r6.pdf) · [标准草案 · `current()`](https://eel.is/c++draft/support.srcloc)
