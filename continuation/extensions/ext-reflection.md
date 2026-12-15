# 都叫 7，怎么知道你当年写的是哪个名字？

```cpp
enum class Ticket { single, weekly };

std::cout << std::meta::identifier_of(^^Ticket::weekly);
```

输出 `weekly`。

有同学说，我写 `std::cout << "weekly"` 也能输出 `weekly`，比你这个短多了。

确实。更要命的是，为了印这六个字母，我还得装一套能用 C++26 反射的编译器。咱们先看看这笔买卖到底值不值。

> {{ icon.tip }} 这是实验章。下面两个例子用 GCC 16.1、`-std=c++26 -freflection` 和 `<meta>` 实测。书里的 `reflection` 预设单独启用它们。没有这套环境，可以先照着后面的普通 `if` 写。

## 先把名字改了

```cpp
constexpr auto field = ^^Ticket::weekly;
constexpr Ticket value = [:field:];
static_assert(value == Ticket::weekly);
std::cout << std::meta::identifier_of(field) << '\n';
```

`^^` 的右边写一个枚举项，得到的是描述这个声明的编译期信息，类型是 `std::meta::info`。`identifier_of` 问这份信息“声明的时候你叫什么名字”，只给出最后那个 `weekly`。`[:field:]` 在这里反过来，把它所描述的枚举项拼回表达式里。于是 `value` 又是个普通的 `Ticket` 值了。

把枚举定义、取反射信息、断言这三处的 `weekly` 改成 `monthly`，输出自动跟着变成 `monthly`。程序里根本没写过 `"weekly"` 这个字符串。要是当初手写的日志里漏改一处，编译器还真不能怪你。月票程序里就不许出现“每周”这两个字了？

<!-- lab: 35_reflect -->

不过平时打印日志，谁会在调用的地方明明知道是周票，还非要拐个弯去查它叫什么。真正想写的多半是这种函数。

```cpp
void log(Ticket ticket) {
    std::cout << name_of(ticket) << '\n';
}
```

`ticket` 是售票机刚读进来的。这时候你写 `^^ticket`，想想看，你问到的是哪个声明？

## 同学，你问到形参的名字去了

把刚才那个 `log` 换成下面这个版本。这里先用开头的 `Ticket` 定义，连 `name_of` 都不用写。

```cpp
void log(Ticket ticket) {
    std::cout << std::meta::identifier_of(^^ticket) << '\n';
}
```

在 `main` 里依次调用 `log(Ticket::single);` 和 `log(Ticket::weekly);`。两回问的都是同一个形参的名字，当然两回都是 `ticket`。传一张周票进来，形参也不会就此改名叫 `weekly`。

另开一份源文件，先用普通 C++ 把问题说明白。这次用售票机约定的编号，单次票 1，周票 7，月票 30。

```cpp
enum class Ticket { single = 1, weekly = 7, monthly = 30 };

std::string_view name_of(Ticket value) {
    if (value == Ticket::single)  return "single";
    if (value == Ticket::weekly)  return "weekly";
    if (value == Ticket::monthly) return "monthly";
    return "?";
}
```

这里有一半的事，在编译程序那天就已经知道了。总共有哪几个枚举项，各自叫什么，等于几。剩下一半等到售票机读出一个数，才知道哪句 `if` 能进去。

想省事，该让编译器替我们把这几句 `if` 写出来。别让它猜明天顾客买什么票。保留上面的枚举，把 `name_of` 整个换掉。

```cpp
std::string_view name_of(Ticket value) {
    template for (constexpr auto item :
                  std::define_static_array(std::meta::enumerators_of(^^Ticket))) {
        if (value == [:item:]) {
            return std::meta::identifier_of(item);
        }
    }
    return "?";
}
```

咱们已经认识最里面的 `[:item:]` 和 `identifier_of(item)` 了。设想这回 `item` 描述的是周票，里面那句正好就读作

```cpp
if (value == Ticket::weekly) {
    return "weekly";
}
```

剩下的问题，是谁把周票这份信息交给 `item` 的？

`^^Ticket` 反射的是整个枚举类型。`enumerators_of` 按声明顺序列出里面的各个枚举项，`std::define_static_array` 把这批结果放进静态数组，返回指向它的视图。`template for` 是展开语句，对其中的每一项分别展开一份函数体里的判断。各份里的 `item` 都是编译期常量，都能拿去做 `[:item:]`。

## 太长了，试试删几处

普通 `for (auto item : ...)` 不行吗？普通循环里同一个变量这回拿到单次票，下回拿到周票。咱们却要求在编译这句 `[:item:]` 时就知道它指哪个声明。GCC 会报 `consteval-only` 的对象用到了常量求值之外。

那中间这么长的 `std::define_static_array` 能不能删？我把 `std::meta::enumerators_of(^^Ticket)` 直接交给上面的展开语句，GCC 16.1 报

```text
not a constant expression because it refers to a result of 'operator new'
```

`enumerators_of` 给的是一份动态大小的 `vector`。常量求值过程中可以临时申请内存，可不能就把这次计算临时申请的那块存储留给这里用。那句长长的函数调用，正好把内容另存到可以保留下来的地方。

最后把 `if` 改成 `if constexpr`，让编译器再多干点活儿？这回它说 `'value' is not a constant expression`。对呀，右边的 `Ticket::weekly` 早就定了，左边的 `value` 得等人来买票。留给运行时的比较，一句也没许诺能省。

## 现在麻烦来了，老代码还在用旧名字

有人嫌 `weekly` 没有 `week_pass` 清楚。为了兼容旧代码，两个名字暂时都留着。

```cpp
enum class Ticket { single = 1, weekly = 7, week_pass = 7, monthly = 30 };
```

```cpp
std::cout << std::meta::identifier_of(^^Ticket::week_pass) << '\n';
for (int code : {1, 7, 30, 2}) {
    std::cout << code << ' ' << name_of(static_cast<Ticket>(code)) << '\n';
}
```

```text
week_pass
1 single
7 weekly
30 monthly
2 ?
```

第一行还能认出 `week_pass`。第三行给的却只是一个整数 7，怎么偏要叫 `weekly`？把 `name_of(Ticket::week_pass)` 的结果也印出来试试。连名字都替它写好了，它居然还答 `weekly`。

把刚才的循环在纸上再展开一次。

```cpp
if (value == Ticket::weekly)    return "weekly";
if (value == Ticket::week_pass) return "week_pass";
```

两个条件一模一样。只要第二个能成立，第一个早就 `return` 了。交换枚举里两个名字的声明顺序再试，这回果然印 `7 week_pass`。想改成 `switch`，每个名字生成一条 `case`？连编译都过不去，`duplicate case value`。

直接对着声明问名字，它知道你指的是哪一个。可一旦只留下编号 7，连 `Ticket::weekly == Ticket::week_pass` 都是真的。你让程序从 7 还原当初写代码时用了哪几个字母，这信息早就丢了。

<!-- lab: 83_enum -->

再给枚举添一个 `two = 2`，什么别的都不改，最后一行就从 `2 ?` 变成 `2 two`。做到这儿，我才觉得开头那六个字母没白折腾。

调试时想看源码里叫什么，用这招很方便。真要把名字写进存档，答应过十年前的存档今天还能读，那张手写的对应表我反倒会留下。哪天程序员心血来潮换个变量名，总不能连用户硬盘里的存档也要跟着做一次重构。

可以从 [P2996R13 的枚举例子](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2025/p2996r13.html) 继续看。这里另外用到的两样工具分别见 [展开语句 P1306R5](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2025/p1306r5.html) 和 [静态数组 P3491R3](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2025/p3491r3.html)。想看更大的例子，有 [Barry Revzin 从 JSON 生成 C++ 对象的演示](https://brevzin.github.io/c++/2025/06/26/json-reflection/)。编译开关见 [GCC 16 发布说明](https://gcc.gnu.org/gcc-16/changes.html)。
