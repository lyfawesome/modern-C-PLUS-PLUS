<!-- end: ### thread 膝盖中箭 -->

> {{ icon.warn }} 第一个版本实际到不了打印 0 那一步。传进去的 `x` 被 `std::thread` 抄成一份 `int`。调用时这份副本按右值传出，`thread_func` 要的 `int &` 接不了，编译失败。还可以写 `std::thread t(thread_func, std::ref(x));`，`t.join();` 以后再读 `x`，得到 42。`std::ref` 只做引用包装，原来的 `x` 仍须活到工作做完。

<!-- end: ### 举个绑定随机数生成器例子 -->

> {{ icon.tip }} 这儿要写 `auto frand = [uni, &gen]() mutable { return uni(gen); };`。值捕获的 `uni` 在默认的 `const` 调用运算符里用不了那个非常量的分布器调用。加了 `mutable`，闭包能修改自己的分布器，`gen` 仍然用外面那台。

<!-- end: ## bind 绑定成员函数是陋习，改用 lambda 或 bind_front -->

> {{ icon.warn }} 两个版本号先改一下。`std::bind_front` 是 C++20，`std::bind_back` 是 C++23。再看刚才那个 `Class`，两位 `world` 同名，光写 `&Class::world`，绑定之前就不知道要选谁。想要接一个 `double` 的版本，可以在 `hello` 里这样写。

```cpp
using Method = void (Class::*)(double);
auto f = std::bind_front(static_cast<Method>(&Class::world), this);
f(3.14);
```

演示时把两个 `world` 的函数体分别改成 `std::printf("world(%d, %d)\n", x, y);` 和 `std::printf("world(%f)\n", x);`，记得在类定义末尾补分号。要是希望 `f(1, 2)` 和 `f(3.14)` 都能用，就别在绑定的时候选死。写 `auto f = [this](auto... xs) { world(xs...); };`，见到了实参再挑重载。


<!-- after: ## 打表法代替 if-else -->

刚才按空格切字符串切得挺开心。小明把名字从 Excel 复制来，中间是制表符。加一个 `|| c == '\t'`。又从网页复制来一行，末尾有换行。再加一个 `|| c == '\n'`。有位同学索性把全班人的要求都写在了纸上。

```cpp
constexpr auto separator = [] {
    std::array<bool, UCHAR_MAX + 1u> table{};
    for (char c : std::string_view{" \t\r\n,;"})
        table[static_cast<unsigned char>(c)] = true;
    return table;
}();
```

头文件用 `<array>`、`<climits>`、`<string_view>`。`table{}` 先把每一项都设为假，拿到一张白纸。循环在空格、制表、回车、换行、逗号、分号对应的位置各打一个勾。最后那对 `()` 把刚才讲的就地调用又用上了。换掉上面 `split` 里判断空格的那一句。

```cpp
if (separator[static_cast<unsigned char>(c)])
    push_last();
else
    last += c;
```

`"a,b;c"` 分成三段。`"a,;b"` 呢？中间多了个空字符串。表只说“这里该切一刀”，要不要收下空的那一段是 `push_last` 说了算。给 `list.push_back(last)` 加个 `if (!last.empty())`，连续几个分隔符之间的空段就都不收了。读 CSV 可别随手这么改，别人的空栏位也是栏位。

为什么每次都要转一次 `unsigned char`？有些平台 `char` 带符号，碰上高位为 1 的字节会变成负数，直接当下标可就跑出表了。我们在这儿只识别几个单字节分隔符，全角逗号“，”的 UTF-8 编码占好几个字节，别往上面再填一个“，”就指望万事大吉。

<!-- after: ## map + any 外挂属性 -->

假设游戏里已经有一千种物体。美工写的插件想给其中几个物体附上一项颜色，调试插件又想顺手记一下这个物体挨画了几次。每来一个插件，你都肯给物体的基类添一个成员变量吗？

```cpp
std::map<std::string, std::any> props;
props["draws"] = 0;
props["color"] = "blue";
```

读颜色的时候出了怪事。

```cpp
auto &value = props.at("color");
std::cout << (std::any_cast<std::string>(&value) != nullptr) << '\n';
std::cout << (std::any_cast<char const *>(&value) != nullptr) << '\n';
```

输出 0、1。原来写进去的 `"blue"` 经过退化，保存在 `any` 里的是 `char const *`。`any_cast` 只管核对类型，可不会因为你要一个 `std::string`，就给你现造一个出来。赶快改成 `props["color"] = std::string{"blue"};`。这次输出对调了。

```cpp
if (auto it = props.find("draws"); it != props.end()) {
    if (auto p = std::any_cast<int>(&it->second))
        ++*p;
}
```

第一关问有没有登记过这个属性，第二关问登记的是不是整数。传地址给 `any_cast`，失败给空指针；拿到指针时，指的正是 `any` 里的那个整数。想看见加完的结果，在两层 `if` 外面补一句 `std::cout << std::any_cast<int>(props.at("draws")) << '\n';`，印出 1。现在把内层 `if` 和下面的 `++*p;` 一起换成 `auto n = std::any_cast<int>(it->second); ++n;`，重新运行，外面查一遍还是 0。你刚才加的是局部副本 `n`。

顺便印一下 `props.size()`，再查一遍 `props["draw"]`，少了个 s，大小从 2 变 3，白送你一个空 `any`。所以，固定的那几个人人都有的属性请直接写成员。要是连插件将来会添什么类型都说不准，我才愿意每回都查一遍名字、再查一遍类型。`std::any` 还要求所存类型能拷贝，想往里扔 `unique_ptr` 的同学先留步。[C++ Stories 的 any 实验](https://www.cppstories.com/2018/06/any/)也演示了类型猜错时的另一种结果。

<!-- after: ## 自定义 shared_ptr 的 deleter -->

```cpp
auto p = std::fopen("hello.txt", "rb");
if (!p)
    return;
std::shared_ptr<std::FILE> file(p);
```

这个程序真体贴，走的时候记得帮我 `delete p`。可我叫你干的是 `fclose(p)` 啊！上面最后一句别拿去运行，改成下面这样。

```cpp
std::shared_ptr<std::FILE> file(p, [](std::FILE *f) {
    std::puts("close");
    std::fclose(f);
});
auto copy = file;
file.reset();
std::puts("still open");
copy.reset();
```

输出先 `still open`，再 `close`，只关一次。两份指针共用的那份管理信息里还记着，最后要调用哪个函数。不要用 `std::shared_ptr<std::FILE> copy(p, std::fclose);` 去替换拷贝那一句！同一个地址领了两本互不知情的账，最后两位各关一次。

没打算共享，就用 `std::unique_ptr<std::FILE, decltype(&std::fclose)> file(p, std::fclose);`。上面开头那个判空也别漏，给 `shared_ptr` 传一个取值为空的 `FILE *` 和自定义删除器，最后照样会叫删除器来办事。

<!-- after: ## CHECK_CUDA 类错误检测宏 -->

```cpp
if (cudaMalloc(&p, bytes) != cudaSuccess)
    std::cerr << "cudaMalloc failed\n";
```

一份源代码里有二十处 `cudaMalloc`。用户发过来一句 `cudaMalloc failed`，让我猜是哪一处。你倒是把行号也给我印出来啊！

```cpp
#include <cuda_runtime.h>
#include <iostream>
#include <stdexcept>

void checkCuda(cudaError_t e, char const *expr, char const *file, int line)
{
    if (e == cudaSuccess)
        return;
    std::cerr << file << ':' << line << ' ' << expr
              << " failed, code=" << static_cast<int>(e) << '\n';
    throw std::runtime_error("CUDA error");
}

#define CHECK_CUDA(expr) checkCuda((expr), #expr, __FILE__, __LINE__)
```

`CHECK_CUDA(cudaMalloc(&p, bytes));` 展开后，第一个参数是真的函数调用，第二个参数 `#expr` 变成字符串 `"cudaMalloc(&p, bytes)"`。千万别在出错时为了打印错误码再执行一遍 `expr`，显存申请两次谁负责？把宏缩到只管留下源码文字和位置，真正的处理放进普通函数里。在上一层捕获异常，已经申请到的显存请交给 [RAII 那章里的删除器](type_rich_api.md)善后。

核函数启动语法 `kernel<<<blocks, threads>>>(p);` 没有返回一个 `cudaError_t` 让你包。可以在后面另写两行。

```cpp
CHECK_CUDA(cudaGetLastError());
CHECK_CUDA(cudaDeviceSynchronize());
```

前一句取最近记录的运行时错误并清除记录，后一句在主机端等设备完成先前的工作，执行中出的问题也有机会在这时暴露。异步工作可能把错误带到后面的调用，印出来的行号表示**在哪儿发现**，还得往前找起因。调试时这么等方便定位，正式程序每次启动后都等一遍可就把本来能重叠的工作拆开了。见 NVIDIA 关于[错误处理](https://docs.nvidia.com/cuda/cuda-runtime-api/group__CUDART__ERROR.html)和[设备同步](https://docs.nvidia.com/cuda/cuda-runtime-api/group__CUDART__DEVICE.html)的说明。

<!-- after: ## 函数默认参数求值的位置是调用者 -->

```cpp
int i = 10;
void foo(int x = ++i) { std::cout << x << '\n'; }

int main()
{
    int i = 100;
    foo();
    foo(7);
    foo();
    std::cout << i << '\n';
}
```

猜 101、7、102、102 的同学，恭喜你把“调用者”三个字理解过头了。

答案是 11、7、12、100。写下默认参数时，`i` 这个名字就已经找到上面那个全局变量了。等到每一次调用，缺了这个参数才现场计算 `++i`。所以第二次 `foo(7)` 既没给全局加，也没给局部加。要真像宏一样在调用处把 `++i` 那几个字符粘过去，才轮得到局部的 100。

再想想，给库的头文件写了 `void draw(int size = 12);`，用户程序编译好了。你把头文件改成 14，只重新发布库文件，用户那份旧程序还能把字变大吗？他编译时早就准备好要传 12 了。你说，我这就往库里加一个 `void draw() { draw(14); }`！可惜老程序调的仍然是 `draw(int)`，新添的函数一次也进不去。

倘若一开始就打算让动态库决定默认字号，头文件里就声明 `void draw(int);` 和 `void draw();`，别给有参版写默认值。用户写 `draw()`，这回编译进去的是对无参版的调用。将来再把动态库里那句 `draw(12);` 改成 `draw(14);`，换上新库，旧程序才有机会跟着变。

<!-- after: ## 花括号实现安全的类型转换检查 -->

```cpp
int x = 300;
unsigned char a = x;
unsigned char b{x};
```

先注释掉 `b` 那一行。在一个字节 8 位的平台上，`a` 的值是 44，想把它当数看，记得写 `std::cout << static_cast<int>(a);`。要是直接 `std::cout << a;`，在常用的 ASCII 环境里，辛辛苦苦算了半天，你只看见一个逗号。

恢复 `b` 那一行，花括号里的窄化转换要求编译器给出诊断。GCC 默认可能只警告，想让它停下来，可以加 `-pedantic-errors`。把 300 改成 42 还是会被拦！编译器看的是源表达式能不能在编译期确定并且装得下。

```cpp
constexpr int x = 42;
unsigned char b{x};   // 这次才行
```

若是从文件里读来的整数，得先判断 `0 <= x && x <= UCHAR_MAX`，范围合适再 `static_cast<unsigned char>(x)`。先强转再给外面补一对花括号，溢出来的部分早就扔掉了，他还检查个啥？

<!-- after: ## 成员函数针对 this 的移动重载 -->

```cpp
struct Text {
    std::string data;
    std::string const &str() const { return data; }
};
```

想省一次拷贝，返回成员的常量引用。很好。`auto const &s = Text{"hello"}.str();`，分号一过，`Text` 析构，返回的引用指向已经死掉的成员。那干脆每次都按值返回？有名字、打算长期使用的那个 `Text` 又得次次给你拷贝。

```cpp
struct Text {
    std::string data;
    std::string const &str() const & { return data; }
    std::string str() && { return std::move(data); }
    std::string str() const && { return data; }
};
```

```cpp
Text t{"hello"};
auto const &a = t.str();
auto b = Text{"world"}.str();
```

`a` 借用 `t` 的成员。临时的 `Text` 调用第二个版本，趁他还活着，把字符串移出来给 `b`。右边那个 `&&` 写在参数列表**以后**，管的是句点左边那位。要是连临时对象都带 `const`，第三个版本老实给你拷贝一份。别心疼那点开销又把返回类型改成 `std::string &&`，又给人家交出去一根悬空引用。


<!-- after: ## ADL 机制实现静态多态 -->

假设凡是能画的东西，我都想给他画两遍。

```cpp
#include <iostream>

template <class T>
void twice(T const &x)
{
    paint(x);
    paint(x);
}

namespace ui {
    struct Button {};
    void paint(Button const &) { std::cout << "button\n"; }
}

namespace game {
    struct Student {};
    void paint(Student const &) { std::cout << "student\n"; }
}

int main()
{
    twice(ui::Button{});
    twice(game::Student{});
}
```

明明我写 `twice` 的时候，全世界还没有一个叫 `paint` 的函数。后来写了两位，连名字空间也不对。居然还能编，还各画两遍！

`paint(x)` 是个没写限定名的调用，实参类型依赖模板参数。实例化时，拿 `ui::Button` 来就可以去关联的 `ui` 名字空间找，拿 `game::Student` 来就可以去 `game` 找。这个本领就叫实参依赖查找（ADL）。没让任何人继承统一的 `Drawable` 基类，也没开虚函数，编译时就能选定具体画法。

把里面两句都改成 `::paint(x)`。多两个冒号，编译器立刻追问，全局哪有 `paint`？限定了名字空间，ADL 这条路就给堵上了。碰上 `swap` 也有类似的事，先 `using std::swap;` 给他找个通用的保底，再写 `swap(a, b);` 给自家的重载留个机会。见 [Arthur O’Dwyer 拿 swap 做的实验](https://quuxplusone.github.io/blog/2020/07/11/the-std-swap-two-step/)。

<!-- after: ## shared_from_this -->

刚才一个文件领两本账的笑话，到了类里面还会再犯一次。

```cpp
struct Student {
    std::shared_ptr<Student> keep() {
        return std::shared_ptr<Student>(this);    // 错
    }
};
```

`auto a = std::make_shared<Student>(); auto b = a->keep();`。`this` 知道地址，却没带上原先那本账。这样造出来的 `b` 会试图自己删除同一个对象，别运行。

```cpp
struct Student : std::enable_shared_from_this<Student> {
    std::shared_ptr<Student> keep() {
        return shared_from_this();
    }
};
```

现在再试，`a.use_count()` 是 2。`a.reset()` 以后，`b.use_count()` 是 1。公开继承的这个基类里存着一个弱引用，最初建立共享所有权时把它跟那本账关联起来。你偏要写 `Student s; s.keep();`，哪本账也没有，C++17 起会抛 `std::bad_weak_ptr`。在构造函数里面也别急着叫 `keep()`，那时候接管手续还没办完。

<!-- after: ## requires 语法检测是否存在指定成员函数 -->

回到前面讲实参依赖查找的 `game::Student` 和 `ui::Button`，保留 `game::paint` 和 `ui::paint`。上次故意写坏的 `twice` 要先删掉，或者把两句 `::paint(x)` 都改回 `paint(x)`。现在想给学生加个 `draw` 成员，老按钮却只有 `paint` 可用。两派都不肯改自己的名字。

```cpp
template <class T>
void show(T const &x)
{
    if constexpr (requires { x.draw(); })
        x.draw();
    else
        paint(x);
}
```

`requires { x.draw(); }` 问的是“在这里，照这样写，能不能编过去”。检查时并不真画一遍，所以后面再写一句 `x.draw();` 才真画了一遍。`if constexpr` 在实例化时丢掉没选的分支。这回传来 `ui::Button`，照旧去找 `ui::paint`。

把 `show` 放在上面那份完整程序的 `main` 前面，两处 `twice` 调用改成 `show`。再把 `game` 里的 `struct Student {};` 换成下面这段。

```cpp
struct Student {
    void draw() { std::cout << "drawing student\n"; }
};
```

运行一看，仍然印 `button` 和 `student`，居然还在走 `paint`。注意我们手里只有 `T const &`，这个成员函数不许常量对象调。补成 `void draw() const` 再试，第二行才变成 `drawing student`。可见连标题的“是否存在”也得念仔细了，**有这么个名字**和**你能这么调**差了十万八千里。

<!-- end: ## 设置 locale 为 .utf8 解决 Windows 编码难问题 -->

> {{ icon.warn }} 上面第二句的第一个参数请去掉引号，写成 `if (!std::setlocale(LC_ALL, ".UTF8")) std::puts("locale failed");`，头文件是 `<clocale>` 和 `<cstdio>`。`LC_ALL` 是指定类别的宏，字符串 `"LC_ALL"` 连参数类型都对不上。微软 [UCRT 的 setlocale 文档](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/setlocale-wsetlocale)说明了 UTF-8 模式的适用条件。设置 C 运行库的 locale、改变控制台代码页和请编译器按 UTF-8 读源文件，是三件分别要查的事。

<!-- end: ## 位域（bit-field） -->

> {{ icon.warn }} 写文件格式时，请认准刚才第二段的移位和掩码。上面裸写的 `0x21` 是 `int`，如果和 `Flag` 大小不同，`bit_cast` 就拒绝编译。即使改成 `std::uint8_t{0x21}`，位域如何排列、有没有填充也得看实现。协议上写死低四位放 a，最好也把这条规矩明明白白写成 `f & 0xF`。

<!-- after: ## vector + unordered_map = LRU cache -->

只能记住两个人的成绩。刚查了 1 号，再查 2 号，又查一回 1 号。现在要放进来一位 3 号，踢谁？

踢 2 号。虽然 1 号来得最早，**最近一次**看他却是刚才。这叫 Least Recently Used，简称 LRU。那我用个 `unordered_map<int, int>`，满了就删 `begin()` 好不好？

你连一次 `find(1)` 的记录都没留下，他怎么知道你刚才看过 1 号？除了“人在哪儿”，还得另外记“谁最后来”。我们先拿一个小小的 `vector<int>` 来排队，最早的站最前面。

<!-- lab: 63_lru -->

放进两人，`order` 是 `[1, 2]`。`get(1)` 找到 42，顺便调用 `touch(1)`。`rotate(it, it + 1, order.end())` 把从 `it` 开始的这段向左轮转一格，原来站 `it` 那位到了末尾，队伍变成 `[2, 1]`。现在放 3 号，先从表里删 2，再从队里去掉队首，把 3 号接到末尾。队伍是 `[1, 3]`。

改坏它很简单。在 `get` 里漏掉 `touch(key)` 试试，第一行照样查到 42，第二行的 `1 0` 却颠倒成了 `0 1`。原先叫“最近用过”，现在近似成了“最近写过”。更新已有成绩时也要挪动一次，不能让同一个人在队里站两次。

> {{ icon.detail }} 这份写法的 `find` 查哈希表平均是常数，可是挪队和在队里找人都可能扫完 K 个位置，K 是缓存容量。真要大容量下平均常数，把队伍换成 `std::list<int>`，表里连每人对应的链表迭代器一起记住，命中时 `order.splice(order.end(), order, it)` 把那个节点接到尾巴，省掉查队和搬家。只换一个链表却仍旧 `std::find`，那还得挨个找一遍。

<!-- after: ## Lambda 捕获 unique_ptr 导致 function 报错怎么办 -->

```cpp
auto task = [p = std::make_unique<int>(42)] { return *p; };
std::function<int()> f = std::move(task);
```

编译器不答应。你现在的确只打算移动一次，可是转头一位同事要写 `auto g = f;`，`std::function` 拿什么复制里面的独占指针？

如果只是下一行叫他干活，直接 `task()`。如果必须把许多种这样的任务排在一个队里，C++23 可以把第二行换成 `std::move_only_function<int()> f = std::move(task);`。现在同事写 `auto g = f;` 就轮到他编译失败了。真要求两人共享同一个对象，才轮到 `shared_ptr` 上场。详见[下一章的移动捕获实验](lambda.md)。

<!-- after: ## 多线程通信应基于队列，而不是共享全局变量 -->

```cpp
job = 4;
ready = true;
job = 7;
ready = true;
```

先假设这些读写全都加了锁，工作线程恰好到第四行执行完才轮得上。一看，`ready` 是真，取走 7。那 4 呢？大家互不打架，4 还是没了。一个格子本来就装不下两件还没来得及做的工作。

如果消息是“鼠标现在在哪儿”，我可能就想要最后一个位置。若消息是“请把这个数加进总和”，你替我省掉一个 4，工资就差那么一点点了。

<!-- lab: 24_queue -->

生产者在锁里依次 `push(4)`、`push(7)`，最后宣布关门。消费者被唤醒时检查 `closed || !jobs.empty()`，即使已经关门，只要队里还有工作就继续拿。取出队首，弹掉，开锁，再做加法。等 `join()` 回来，结果是 11。把退出条件偷改成“一见 `closed` 就回家”，在这个例子里两份工作都要泡汤。关门是说不再收新活儿，架子上的得做完。

<!-- after: ## RAII 的 finally 帮手类 -->

```cpp
busy = true;
if (cancelled)
    return;
work();
busy = false;
```

这里的 `busy` 只是单线程里表示界面忙碌的标志。取消一次，以后就永远忙碌了。你说在 `return` 前补一句？明天 `work()` 抛异常呢？

```cpp
template <class F>
struct Finally {
    F action;
    explicit Finally(F f) : action(std::move(f)) {}
    Finally(Finally const &) = delete;
    Finally &operator=(Finally const &) = delete;
    ~Finally() noexcept { action(); }
};
```

```cpp
busy = true;
Finally reset{[&]() noexcept { busy = false; }};
if (cancelled)
    return;
work();
```

C++17 起构造时可以推导出 `F`，离开作用域时，正常走到末尾、半路 `return`、抛异常展开栈，都会经过 `reset` 的析构函数。这里假定进入时 `busy` 为假，清理动作也保证不抛。把变量名 `reset` 去掉试试，`Finally{...};` 成了临时对象，第一个分号就宣布不忙了，正事还没开始呢！

当然，已经有 `lock_guard` 的活请不要再拿这个帮手包一遍。上面这个小玩具甚至没有考虑保存回调本身可能失败的情形，只够招待这种捕获简单、清理也简单的例子。

<!-- after: ## swap 缩小 mutex 区间代价 -->

假设刚才的消费者拿走一条消息得写一次磁盘。抱着锁写，生产者在旁边干等。每弹一条都开锁，下一条又要重新拿锁。我们来个狠的，连锅端。

```cpp
std::queue<int> batch;
{
    std::lock_guard lock(mutex);
    batch.swap(jobs);
}
while (!batch.empty()) {
    process(batch.front());
    batch.pop();
}
```

外面事先准备了一口空锅。交换时锁里原有 4、7，交换后生产者面前立刻是一口空锅，又可以往里面放 9 了。消费者只管慢慢处理自己这口锅里的 4 和 7。这里是普通默认容器的交换，没把每个任务复制一遍。

前提也挺实在。`batch` 进门时得是空的，`jobs` 要受同一把锁保护，还要想好 `process` 做到一半抛异常，剩下的任务怎么办。如果好几个工人在抢同一批任务，让第一位全端走，第二位连口汤都喝不上。这时宁可规定一次最多拿十条。
