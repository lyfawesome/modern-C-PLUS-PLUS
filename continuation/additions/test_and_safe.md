## 一个字都不拿，怎么还会越界？

写一个 `slice("oak", offset, length)`。规定取不够数就拒绝。`offset=3, length=0` 可以取到空串。长度加成 1，一个字都不剩，必须拒绝。把起点变成 4，哪怕只取 0 个字，起点也已越界。这三组就差一点，程序可别把成功的空串和失败的 `nullopt` 通通算成空。

```cpp
if (offset > input.size() || length > input.size() - offset) {
    return std::nullopt;
}
```

先验起点。只要它超了，`||` 右边不求值。左边通过了，再问往后还够不够取。有人说 `offset + length > input.size()` 好懂一些。试试实验里的 `offset=1`、`length=npos`。这两个都是无符号数，`1 + npos` 刚好绕回 0，结果使劲要求拿最多的那一笔反倒过了。用减法做剩余检查，前提正是先把偏移量查过。

想看看测试是在认真盯这件事，还是永远印「通过」？把条件改到只剩 `offset > input.size()`。`substr(3, 1)` 会给你一个截短后的空串，于是测例报 `unexpected slice at 3, length=1`。它能检查的是函数有没有遵守你定的规则。编译成功可没替你担保那一条。

<!-- lab: 28_testing -->

## 除以 0 知道拦，除以 -1 怎么也不让？

最小的 `int` 除以 -1，数学上是个正数，存到 `int` 里却超了。先检查 `right == 0`，再拦住这一个组合，最后才做除法。`7 / 3` 仍然是 2，`-7 / 3` 仍然是 -2。别只写一个能整除的 `6 / 3` 来证明语言对负数也按你的想法取整。

<!-- lab: 37_checked -->

编译器若提供 AddressSanitizer，从本书根目录拿同一份源码作实验。下面用带该运行库的 Clang。

```sh
clang++ -std=c++20 -g -fsanitize=address -fno-omit-frame-pointer docs/examples/28_testing/main.cpp -o checked_slice
./checked_slice
```

在 Windows 的 MSVC x64 开发者终端，若已安装 AddressSanitizer，则用 `cl /std:c++20 /EHsc /Zi /fsanitize=address /Fechecked_slice.exe docs\examples\28_testing\main.cpp`，再运行 `./checked_slice.exe`。正常还是印 `5 checks passed`。AddressSanitizer 能检查执行过的内存访问。「取不够就拒绝」是你定的，它可不知道本来该报错还是该还空串。正好，你上面那五条测试没有白写。

[GoogleTest · 写会在条件出错时失败的测试](https://google.github.io/googletest/primer.html) · [Clang · AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html) · [标准草案 · 整数除法](https://eel.is/c++draft/expr.mul)
