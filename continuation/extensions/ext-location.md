# 出事了，请到日志函数第 4 行找我

为了知道哪里出了问题，我们特意把源代码行号打进日志。偏偏今天收到的几百条报错，全部出在同一行。

你点过去一看，正是自己写的打印行号那一行。

## 这两种写法，就差把一句话搬出大括号

新建一份空文件，从第一行开始抄，别加空行。C++20 起可以直接问 `std::source_location` 现在写到哪儿了。

```cpp
#include <source_location>
#include <iostream>
using Site = std::source_location;
Site naive() { return Site::current(); }
Site right(Site where = Site::current()) { return where; }
int main() {
    std::cout << naive().line() << " ";
    std::cout << naive().line() << " ";
    std::cout << right().line() << " ";
    std::cout << right().line() << "\n";
}
```

```text
4 4 9 10
```

第一个函数谁叫都说 4。第二个函数倒奇怪了，`current()` 明明写在第 5 行，偏偏一次也没报过 5。

`Site` 是我给 `std::source_location` 取的短名字。`current()` 取得源代码位置，`line()` 读行号，`file_name()` 读文件名。你把 `current()` 写进 `naive` 的函数体，它当然老老实实地报告函数体里面那一行。

`right` 多了个形参 `where`。调用 `right()` 时没给实参，就用等号右边的默认实参。对于**写在默认实参里的 `current()`**，标准特意建议编译器报告使用这个默认实参的调用位置。这里的第 9 和第 10 行就是这么来的。为了看清数据往哪走，可以把最后两次调用想成在各自那一行亲手填了 `right(Site::current())`。

现在试着在 `main` 的第一条输出前面插一行空行。结果变成 `4 4 10 11`，只有后两个号码跟着走。

这也解释了它为什么用不着等到出事再去翻调用栈。编译器编到第 9 行的时候，难道会不知道自己编到了第几行？

## 当年为了少写这几个字，发明了多少个宏

早些年，在每个地方老实传文件名和行号也可以。

```cpp
report("stock too low", __FILE__, __LINE__);
```

`__LINE__` 在哪一行展开，就给哪一行的行号。你要是嫌每个调用者都得写，把它搬到普通函数体里，马上又回到第 4 行的问题。于是有人写宏。

```cpp
#define REPORT(msg) report((msg), __FILE__, __LINE__)

REPORT("stock too low");
```

宏在用它的地方展开，终于有了想要的行号。C++20 里咱们把实参换成一个位置对象，就又能用普通函数了。

```cpp
struct Report {
    std::string_view message;
    Site site;
};

Report report(std::string_view message,
              Site site = Site::current()) {
    return {message, site};
}
```

程序怎么检查它报对了？写死第 9 行，明天加一条注释，测试就坏了。咱们借老朋友 `__LINE__` 用一下。

```cpp
constexpr auto call_line = __LINE__ + 1;
const auto note = report("stock too low");
std::cout << "at caller=" << (note.site.line() == call_line) << '\n';
```

上一行预报下一行的号码，下一行真的调用。实验输出 `at caller=1`。把返回句换成 `return {message, Site::current()};`，结果立刻变成 `at caller=0`。收到的 `site` 都装好了，你非要临走又查一次。

<!-- lab: 47_location -->

## 再封装一层，怎么又错了？

库存报警写得多了，咱们专门给它写个函数。为了能把临时拼出来的文字留在记录里，这回让 `Report` 自己存一份 `std::string`。

```cpp
struct Report {
    std::string message;
    Site site;
};

Report report(std::string text, Site site = Site::current()) {
    return {std::move(text), site};
}

Report wrong(int left) {
    return report("left=" + std::to_string(left));
}
```

```cpp
auto a = wrong(3);
```

猜猜 `a.site` 指到哪去了？

指到了 `wrong` 里面那句 `return report(...)`。它指得一点儿也没错！你问的是“谁调用了 `report`”，它回答“`wrong`”。可你想知道的是“谁调用了 `wrong`”。

```cpp
Report stock(int left, Site site = Site::current()) {
    return report("left=" + std::to_string(left), site);
}

auto b = stock(2);
```

这回让最外层的 `stock` 接收调用位置，再明明白白交给里层。`report` 的第二个实参已经填了，默认的 `current()` 自然用不上。

想看得更清楚，在下面完整例子的 `main` 末尾补一句。

```cpp
std::cout << a.site.line() << ' ' << b.site.line() << '\n';
```

只在末尾加，前面的行号就不会动。`main` 分别在第 31 和 33 行调用这两个函数。你会看到 `20 33`，第 20 行就是 `wrong` 里面那句。原来那两行输出只检查行号跟 `main` 里的调用对不对得上。

```text
left=3 caller=0
left=2 caller=1
```

把 `stock` 里最后那个 `, site` 删掉，程序照样编得过，两个结果却都成了 0。里层的默认参数越方便，外层漏传的时候就越安静。

<!-- lab: 83_location -->

再想想刚才为什么顺便把 `string_view` 也换掉了。第一版的 `"stock too low"` 是字符串字面量，程序运行期间一直在。第二版 `"left=" + std::to_string(left)` 算出来的是临时字符串。要是只把一片指向它的视图留给 `main`，等你按行号找到出事地点，连当时还剩几个都没法安全地读了。

[C++ Stories 的日志小实验](https://www.cppstories.com/2019/04/file-pos-log/) 演示了用宏省参数的来龙去脉。默认实参这项特殊待遇可以对照 [P1208R6](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2019/p1208r6.pdf) 和 [标准草案的 `current()` 条文](https://eel.is/c++draft/support.srcloc)。
