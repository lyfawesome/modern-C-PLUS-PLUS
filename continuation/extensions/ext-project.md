# 给我两张票，后面那个 x 也要吗？

卖票的同学交来一个 `trips.txt`。一行一个站名，逗号后面是还剩几张票。

```text
oak,2
river,0
hill,5
```

他要按站名排序，再加个总数。这有什么难的？

```text
hill: 5
oak: 2
river: 0
total: 7
```

你交了作业。老师把第一行改成 `oak,2x`。结果你又交了一遍一模一样的答案。

## 你问他有没有读出数，人家确实读出来了

C++17 里有个专门把字符转成数的函数 `std::from_chars`。给他一段字符的开头、末尾，再给他一个地方放答案。

```cpp
std::string_view seats = "2x";
int value{};
const auto end = seats.data() + seats.size();
const auto [tail, error] = std::from_chars(seats.data(), end, value);
```

`value` 等于 2。`error` 等于 `std::errc{}`，表示成功。我说老师呀，你看标准库都没报错，你凭什么扣我分？

再看一眼方括号。`from_chars` 返回的结果里有两样东西，咱们给它们分别起了名字，叫 `tail` 和 `error`。你只问了后一个，前一个呢？这回 `tail` 指着 `x`。从开头到这里，能当整数读的部分人家读完了。至于剩下的 `x` 合不合法，得去问那个规定文件格式的人。

假如题目写的是“读出 `2km` 里的数和单位”，你还巴不得他把 `km` 留给你。余票表却规定，后面一个字也不能多。而且一站最多五十张。

```cpp
if (error != std::errc{} || tail != end || value < 0 || value > 50)
    return false;
```

拿 `x2` 来，连开头都读不出整数，第一关不让过。`2x` 第二关被拦住。`51` 读得干干净净，最后一关才给他打回去。`0` 倒是一路畅通。票卖光了也得让人家交表呀。

## 那么零号站台又是哪儿来的？

先把余票表放一放，顺手做个小实验。给 `oak` 和 `hill` 编了 1、2 两个站台号，`river` 还没分配。查不到就返回一个空的 `std::optional<int>`。

```cpp
std::optional<int> platform(std::string_view name) {
    if (name == "oak") return 1;
    if (name == "hill") return 2;
    return std::nullopt;
}
```

先用两句 `if` 代替下面例子里的查表循环。在 `main` 里写一句。

```cpp
std::cout << platform("river").value_or(0);
```

打印 0。请到车站去找找零号站台。

`value_or(0)` 是**调用者**给没查到的情况选的显示办法。查表的函数只返回了 `std::nullopt`。假如查的是余票，`river` 这个站明明存在，余票恰好为 0。你再把不存在的站也显示成 0，旅客得等到什么时候才知道自己把站名打错了？

<!-- lab: 14_optional -->

## 同一个站交了两次呢？

```text
oak,2
oak,4
```

现在一共有几张票？六张？四张？售票员说你先别卖了，我回去问问。

本题规定退回整张表。拿 `stops_[std::string{name}] = value;` 这句来写，第二张就把第一张盖掉了，等你准备检查的时候，证据也让你给销毁了。

```cpp
return stops_.try_emplace(std::string{name}, value).second;
```

`stops_` 是 `std::map<std::string, int>`。`try_emplace` 返回一对东西。`first` 指向那一项，`second` 告诉你这次有没有真的插入。第二次来，`second` 是假，原来的 2 依然是 2。`add` 交回假，外面的 `main` 报第二行有错，返回 3，根本不去调用 `print`。

这儿故意把 `name` 从 `string_view` 变成 `string` 存起来。`main` 手里只有一个 `char buffer[65]`，下一次 `getline` 还往里写。你要是嫌拷贝几个字母太浪费，把站名全存成看这块缓冲区的视图，第二行一来，第一行站名就让人给改了。要命的是，`map` 还指望这些键乖乖待在排好的位置呢！

## 究竟是谁把 hill 排到第一位的？

```cpp
for (const auto& [name, seats] : stops_) {
    output << name << ": " << seats << '\n';
    total += seats;
}
```

`map` 迭代时已经按键的次序走，根本不用再排一次。每行站名只收一到十二个小写英文字母，最多收两百行，最多加到一万。你也可以只改题目，不动原表，按余票从多到少，印出至少还有两张票的站名。巧了，还是 `hill` 在前，`oak` 在后。光看这两行，万一你忘了按余票排序，谁知道呢？

把下面例子里的 `Trip{"oak", 2}` 改成 `Trip{"oak", 8}`。按站名排，`hill` 仍在前面。按余票从多到少排，这才轮到 `oak` 打头。这里用的是能重新排列的数组，改动不会影响前面那张 `map`。

<!-- lab: 13_ranges -->

## 专门交几份错作业

程序还附了几份有毛病的输入，连应该往标准错误里写什么，都替你准备好了。把下面这份展开，先看 `trip.cpp`，再回头看 `main.cpp` 里哪一句决定放弃整张表。

<!-- lab: 36_project -->

```sh
ctest --preset debug -V -R "^36_project"
```

从工程根目录运行这句命令。注意这里少了一个 `$`。带它只挑名字恰好叫 `36_project` 的测试，去掉它，就连名字以它开头的六份作业也一起收来了。开头那份 `oak,2x` 在 `trailing.txt`，第 1 行就报错，返回 3，连一个总数也不印。空文件印出 `total: 0`。找不到文件返回 2。超过五十、站名重复、行长超过缓冲区允许的范围，分别按约定报错，返回 3。**程序明明报错了，测试怎么还说通过？** 因为这回交给他的就是错作业，谁敢给它算出七张票来，谁才是错的。

程序还有一道小机关。`getline` 读到换行符，`gcount()` 连被取走的换行符也算在内，缓冲区里却没有它，所以算行长时要减 1。最后一行如果直接到了文件尾，哪儿还有换行符给你减？你可以把最后的换行删掉再试，五张票不能凭空消失。

[从字符转换成数字的几个实验](https://www.cppstories.com/2018/12/fromchars/) · [Raymond Chen 比较 map 的几种写法](https://devblogs.microsoft.com/oldnewthing/20241118-00/?p=110535) · [LearnCpp 讲 optional](https://www.learncpp.com/cpp-tutorial/stdoptional/)
