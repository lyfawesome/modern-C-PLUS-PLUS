## 第一个测试就测失败

现在请你写个函数，从字符串里抠出来指定长度的一段。只给你三个字母 `oak`，我要从下标 1 开始拿三个字母。拿不够就告诉我，别偷偷少给。

```cpp
std::optional<std::string_view> slice(std::string_view s,
                                      std::size_t pos, std::size_t n) {
    return s.substr(pos, n);
}
```

编译通过。运行一下。

```cpp
auto r = slice("oak", 1, 3);
if (r) std::cout << "got " << *r;
else   std::cout << "rejected";
```

输出 `got ak`。三个字母，拿到了两个，还好意思报告成功？翻开 [`substr` 的说明](https://eel.is/c++draft/string.view.ops)，发现人家早就说了，长度不够就截到末尾。写错的是我们自己的 `slice`。

```cpp
if (pos + n > s.size()) return std::nullopt;
return s.substr(pos, n);
```

很好，再试一次，`rejected`。这次把 3 换成 `std::string_view::npos`，也就是 `size_t` 能表示的最大值。

```cpp
auto r = slice("oak", 1, std::string_view::npos);
```

又是 `got ak`。

## 三个都给不起，要到 `size_t` 的上限反倒给得起了？

假定 `size_t` 是 64 位的，刚才做的加法是

```text
1 + 18446744073709551615 = 0
```

无符号整数运算按模回绕，0 当然不大于 3。于是又放行了。`substr` 收到 `npos` 正合心意，继续交给你 `ak`。

好，把 `pos` 移到不等式右边。

```cpp
if (n > s.size() - pos) return std::nullopt;
```

再送你一组，`pos = 4, n = 0`。`3 - 4` 变成刚才那个天文数字，0 当然不大于它。接下来 `substr(4, 0)` 连起点都找不到，直接抛 `std::out_of_range`。

看来移项以前还得先看一眼能不能减。

```cpp
if (pos > s.size() || n > s.size() - pos)
    return std::nullopt;
return s.substr(pos, n);
```

左边已经越界，`||` 右边不用算。左边没越界，减法就有保证了。把 `>` 改成 `>=`，是不是更保险？`slice("oak", 3, 0)` 本来应该成功拿到一个空串。一个字都不要还不给，未免也太小气了。

## 每改一行，难道都要把上面的题再考一遍？

是的。找个不怕烦的来考，例如 `for` 循环。

```cpp
struct Check {
    std::size_t start, length;
    std::optional<std::string_view> expected;
};

constexpr std::array checks{
    Check{0, 3, "oak"},
    Check{3, 0, ""},
    Check{3, 1, std::nullopt},
    Check{4, 0, std::nullopt},
    Check{1, std::string_view::npos, std::nullopt}
};
```

第二行 `""` 是有结果，结果长度为零。第三行 `nullopt` 是没有结果，正好能把这两种情况分开。

```cpp
int failed = 0;
for (auto const& [start, length, expected] : checks) {
    if (slice("oak", start, length) != expected) {
        std::cerr << "unexpected slice at " << start << ", length=" << length << '\n';
        ++failed;
    }
}
if (failed != 0) return 1;
std::cout << checks.size() << " checks passed\n";
```

<!-- lab: 28_testing -->

跑完是 `5 checks passed`。先别高兴，把判断改回第一版加法，看看到底有没有人在阅卷。配套程序里 `s`、`pos`、`n` 分别叫 `input`、`offset`、`length`，把 `slice` 的函数体换成下面这两行。

```cpp
if (offset + length > input.size()) return std::nullopt;
return input.substr(offset, length);
```

64 位环境中第五题报了

```text
unexpected slice at 1, length=18446744073709551615
```

故意改坏了，测试才红。现在即使过两年你把这串数字忘了，别人嫌两次判断太长，善意地帮你缩回一句加法，程序也会提醒他。想多留一道题，把最早的 `Check{1, 3, std::nullopt}` 补进数组就行。配套工程还核对完整输出，改成六题记得把 `stdout.txt` 里的 5 也改成 6。

## 开了 AddressSanitizer，可以少考一道吗？

在装有 [AddressSanitizer](https://learn.microsoft.com/en-us/cpp/sanitizers/asan-building) 的 Visual Studio x64 开发者终端，把上面完整的程序另存成 `slice.cpp`。

```sh
cl /std:c++20 /EHsc /Zi /fsanitize=address /Feslice.exe slice.cpp
./slice.exe
```

有相应运行库的 Clang 用户也可以这样试。

```sh
clang++ -std=c++20 -g -fsanitize=address -fno-omit-frame-pointer slice.cpp -o slice
./slice
```

把加法版拿来再考一遍。第五题依旧只有我们写的 `unexpected slice`，AddressSanitizer 一声不吭。`substr` 给出的是个指向 `ak` 的视图。连一个字母都不用复制，更没有越界读写。我们跟用户说好要凑齐指定的长度，AddressSanitizer 从哪儿知道这件事？

最后，把 `slice` 改回正确版本，加上 `<string>`，再出一道题。

```cpp
auto r = slice(std::string("oak"), 0, 3);
if (r) std::cout << *r;  // 错，视图已经悬空
```

`if (r)` 明明检查过了呀？它只能告诉你 `optional` 里面有个 `string_view`。第一行末尾的分号一过，临时的 `string` 就销毁了，视图还在，字母却没了。试着先写 `std::string word = "oak";`，再把 `word` 传给 `slice`。只要 `word` 活到打印完，中途也没做让视图失效的修改，这次就可以读。

[Clang 的 AddressSanitizer 示例](https://clang.llvm.org/docs/AddressSanitizer.html) · [GoogleTest 教程中的失败报告](https://google.github.io/googletest/primer.html)

## 换一道题，自己找出第二个不能除的数

```cpp
std::optional<int> divide(int a, int b) {
    if (b == 0) return std::nullopt;
    return a / b;
}
```

拿最小的 `int` 除以 -1。假设是 32 位，数学答案是 2147483648，比最大值大了 1。C++ 规定整数商表示不下时，这次除法也是未定义行为。算完再看商是不是负的，已经晚了。

```cpp
if (b == 0 || (a == std::numeric_limits<int>::min() && b == -1))
    return std::nullopt;
```

下面的例子还试了 `7 / 3` 和 `-7 / 3`。要是你只给它出 `6 / 3`，谁也看不出你究竟打算向下取整，还是像 [C++ 整数除法](https://eel.is/c++draft/expr.mul)这样向零截断。

<!-- lab: 37_checked -->
