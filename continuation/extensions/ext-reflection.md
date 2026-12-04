# 枚举改了名字，日志什么时候才改口？

枚举里是 `Ticket::weekly`，日志还得自己再写一遍 `"weekly"`。日后把枚举改成 `Ticket::monthly`，编译器会告诉你旧标识符在哪儿。可日志里的 `"weekly"` 只是一串字符，改名工具凭什么认领它？

```cpp
constexpr auto field = ^^Ticket::weekly;
constexpr Ticket value = [:field:];
std::cout << std::meta::identifier_of(field) << '\n';
```

`^^` 在编译期取得枚举项的反射信息，`identifier_of` 从中取标识符，打印 `weekly`。`[:field:]` 反过来让这份信息指向的枚举项成为表达式。最后 `static_assert` 再核对它就是那张周票。把实验里三处标识符 `weekly` 改成 `monthly`，输出应当也变了，全篇找不到一个需要你额外改名的字符串字面量。

往后倒到 C++23，常见做法是 `switch` 列出每个值与名字。这张对应表如果同时承诺了固定的序列化格式，保留它才有道理。日志只是为了显示源码名字，手写一堆永远跟着枚举改的 `case` 就是在交两份作业。

> {{ icon.tip }} 本例是 C++26 反射实验，书里的预设用支持这项功能的 GCC 16，传 `-freflection`。2026 年 11 月的 WG21 会后报告预计更新稿将再次进入批准投票。能不能采用，要看手头的具体编译器与标准库。

<!-- lab: 35_reflect -->

[WG21 · C++ 反射提案](https://open-std.org/JTC1/SC22/WG21/docs/papers/2025/p2996r13.html) · [GCC 16 实现](https://gcc.gnu.org/gcc-16/changes.html) · [Herb Sutter · 2026 年 11 月会后报告](https://herbsutter.com/2026/11/21/c26-is-done-again-trip-report-november-2026-iso-c-standards-meeting-buzios-brazil/)
