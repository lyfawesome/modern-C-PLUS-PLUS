<!-- end: #### 按引用捕获 -->

> {{ icon.tip }} 照着最后一段试验前，先把 `std::function<void(int)>` 和 `(int i)` 改成 `std::function<void()>` 和 `()`，或者给两处 `lambda()` 都传个整数。否则还没轮到研究悬空，编译器先嫌你少传了个参数。走出内层花括号后就不要再调用那个引用捕获的版本了。

<!-- after: #### 按值移动捕获 -->

给刚才那位 985 同学换个宿舍。

```cpp
auto p = std::make_unique<int>(985);
auto read = [p] { return *p; };
```

编译器说 `unique_ptr` 的拷贝构造函数被删除了。一根独占指针交给你，捕获列表里写个 `[p]` 又想照抄一份，独占了个寂寞。

改成 `[&p]` 果然能编。可惜我还想像前面那个任务队列一样，把 `read` 交给别人，过一会儿再调用。等他拿到的时候，外面那根叫 `p` 的指针自己都析构了，就算曾经指着堆上的整数又有什么用？

```cpp
auto make_task()
{
    auto p = std::make_unique<int>(985);
    auto read = [q = std::move(p)] { return *q; };
    std::cout << (p == nullptr) << '\n';
    return read;
}
```

在 `main` 里写 `auto f = make_task();`，停，先不要调 `f()`。已经印出 1 了！

`[q = std::move(p)]` 可以设想成给闭包类定义了一个成员，构造闭包时拿 `std::move(p)` 初始化它。`std::move` 本身只做转换，真正接过所有权的是 `q` 的移动构造函数。`make_task` 返回，空的 `p` 析构，整数还归闭包里的 `q` 管。现在再印 `f()`，得 985。调用十次也是 985，函数体里只有解引用，哪有第二次移动？

```cpp
auto read = [p = std::move(p)] { return *p; };
```

这句更省名字。等号右边的 `p` 是外面的旧指针，左边是新成员，花括号里面用的也是新成员。别读成自己移动给自己了。下面程序仍用 `q` 这个名字。输出的头两行 `moved 1` 和 `985` 分别来自 `make_task` 里和 `main` 里。最后一行稍后再来破案。

<!-- lab: 62_closure -->

<!-- after: #### 自定义表达式捕获 -->

既然能写 `q = std::move(p)`，我何必专门在外面造根指针再搬一趟呢？

```cpp
auto read = [p = std::make_unique<int>(985)] { return *p; };
```

这叫初始化捕获，C++14 就有了。等号右边连外部变量都不必牵涉。来道容易做错的题。

```cpp
int i = 0;
auto f = [n = ++i] { return n; };
std::cout << i << ' ' << f() << ' ' << f() << '\n';
```

结果 `1 1 1`。把自增放到花括号里去试试。

```cpp
int i = 0;
auto f = [&i] { return ++i; };
std::cout << i << ' ' << f() << ' ' << f() << '\n';
```

C++17 以来这样连着输出，得到 `0 1 2`。方括号里那个表达式在**制造**函数对象时算，花括号里那个表达式在**使用**函数对象时算。两者中间可以隔几百万次循环，甚至可能根本没人用他。做延迟计算，别把最贵的计算写进方括号！

> {{ icon.story }} Bartłomiej Filipek 在 [Lambda Week 的捕获篇](https://www.cppstories.com/2020/08/lambda-capturing.html/)里把闭包拆成成员和 `operator()` 来看。你也可以把上面两句拆开，看看那句 `++i` 究竟落到哪里。

<!-- after: #### `auto` 推导参数类型 -->

本章开头的 `add(int, int)` 有个坏毛病，喂给他两个 `1.5`，还你一个 2。换成 lambda 呢？

```cpp
auto add = [](int x, int y) { return x + y; };
```

还是 2。害你的两个 `int` 一个也没走嘛。

```cpp
auto add = [](auto x, auto y) { return x + y; };

std::cout << add(1.5, 1.5) << '\n'; // 3
std::cout << add(1, 1.5) << '\n';   // 2.5
```

这就是 C++14 的泛型 lambda。后一次调用还告诉我们，两处 `auto` 是各自推导的。把闭包类写个大概，原来模板长在这里。

```cpp
struct Add {
    template <class X, class Y>
    auto operator()(X x, Y y) const { return x + y; }
};
```

`add` 自己的类型始终只有一个。会根据不同的参数变出好几个版本的，是他肚子里的 `operator()`。

<!-- after: #### `auto` 参数实现多次实例化的应用 -->

```cpp
auto twice = [](auto x) { return x + x; };
std::cout << twice(21) << '\n';
std::cout << twice(std::string{"哈"}) << '\n';
```

第二回加法变成了字符串拼接，印出“哈哈”。试试 `twice("哈")`。诶？两个指针不能相加。按值推导时字符串字面量的数组退化成了 `char const *`。刚才明明只比现在多写了个 `std::string`，却是人家专门给你提供了拼接运算符！

再看一个真能省代码的地方。

```cpp
auto print_sum = [](auto const &a) {
    auto s = a.front();
    for (std::size_t i = 1; i < a.size(); ++i)
        s += a[i];
    std::cout << s << '\n';
};
print_sum(std::vector{1, 2, 3});
print_sum(std::array{1.5, 2.25});
```

同一个循环，得到 6 和 3.75。这里跟本章开头的 `generic_sum` 一样要求非空。至于那个 `generic_sum`，即使把传给他的加法改成泛型，入口还写着 `vector<int>`，里面还有个 `int ret`！要支持小数，光改加法够吗？

<!-- after: #### `auto &` 与 `auto const &` 的应用 -->

```cpp
std::vector<int> a{1, 2, 3};
std::for_each(a.begin(), a.end(), [](auto x) { ++x; });
```

同学在调试器里单步跟进，明明 1、2、3 都分别加到了 2、3、4，怎么一回来又全变回去了？

每次拿一个整数出来，做的相当于 `auto x = a[i];`，加的都是副本。请把 `auto x` 改成 `auto &x`，这回 `x` 直接指代容器里的那个整数。循环完检查 `a[0]`，终于是 2。

换成 `[](auto const &x) { std::cout << x; }` 表示只借来看看。这里要看的是小整数，按值拿一份也挺方便。把元素换成一大串 `std::string`，你就不会想为了印一句话先把整句话抄一遍了。

<!-- after: #### `auto &&` 万能引用 -->

不但要把人家交过来的东西转交给另一个函数，连人家答没答应让你搬也得一道转交。

```cpp
void use(std::string const &) { std::cout << "borrow\n"; }
void use(std::string &&)      { std::cout << "take\n"; }
```

```cpp
auto relay = [](auto &&x) { use(x); };
std::string s = "hello";
relay(s);
relay(std::string{"world"});
```

两次都是 `borrow`。第二回传进来的明明是个临时对象，怎么到了里面又不肯搬了？给他取了个名字 `x`，用这个名字当表达式，他就是左值。若把里面写死成 `use(std::move(x));`，两次又都是 `take`，连人家没答应搬走的 `s` 都肯拿去搬！

```cpp
auto relay = [](auto &&x) {
    use(std::forward<decltype(x)>(x));
};
```

现在才是一次 `borrow`、一次 `take`。别急着去看 `s` 还剩几个字符，我们写的两版 `use` 都只印了一行字。`take` 说明选中了能接右值的那个重载，至于拿到手以后究竟搬不搬，还得看函数体。在这里 `auto &&` 是转发引用，第一回 `decltype(x)` 得 `std::string &`，第二回得 `std::string &&`。`<utility>` 里的 `forward` 按这个类型把传进来时的左右值区别恢复出来。假如这里只想打印两次，老实用 `x` 两次就好，别第一回把他转交给别人搬走了，第二回又埋怨怎么东西不见了。

<!-- after: #### `decltype(auto)` 保留真正的原始返回类型 -->

进口的引用保住了，出口还有一关。

```cpp
auto first = [](auto &v) { return v.front(); };
std::vector<int> a{42};
first(a) = 100;    // 编译错误
```

`a.front() = 100;` 明明可以。省略的返回类型按 `auto` 推导，`front()` 交回的 `int &` 到了这里成了 `int`。包一层函数就把人家原本可以赋值的性质包没了。

```cpp
auto first = [](auto &v) -> decltype(auto) { return v.front(); };
std::vector<int> a{42};
first(a) = 100;
std::cout << a.front();   // 100
```

`decltype(auto)` 用 `decltype(v.front())` 的规则决定返回类型。为什么入口还特意写 `auto &`？换成 `auto v`，你费心保留下来的可就是函数内部那份**副本**的元素引用，函数一返回就悬空了。这里要求容器非空，返回后容器还活着，期间也没有使该元素引用失效的操作。

<!-- after[1]: #### 应用案例 -->

> {{ icon.tip }} 复现刚才的 `lambda_list`，两处 `push_back` 的末尾都得把 `};` 补成 `});`，右圆括号是给 `push_back` 的。容器类型请写 `std::vector<std::function<int(int)>>`。`function<void(int)>` 也能装下有返回值的函数，但调用时他会把返回值丢了，后面 `int ret = lambda(2);` 就接不到东西。把乘法和加法区分开，不妨把实参 2 换成 3，结果才一个 5、一个 6。两个 2 做加法、乘法碰巧都得 4，测试了个寂寞。没装 fmt 的同学，把循环里最后一句换成 `std::cout << ret << '\n';`。

<!-- after: ##### 代码复用 -->

给求和程序添一项小功能。读到 0 算一组结束，输出这一组的和。最后一组后面不一定有 0，连着两个 0 不算一组。

```cpp
std::vector<int> a{1, 2, 0, 0, 4, -4, 0, 7};
int s = 0;
bool seen = false;
auto flush = [&] {
    if (seen)
        std::cout << s << '\n';
    s = 0;
    seen = false;
};
for (int x : a) {
    if (x == 0) {
        flush();
    } else {
        s += x;
        seen = true;
    }
}
flush();
```

输出 3、0、7。删掉最后一句，7 没了。有人说 `seen` 多余，把 `if (seen)` 换成 `if (s)` 就行。那 4 和 -4 两位同学白来了？把“结算一组”的规矩包在局部函数里，循环中和循环后各叫一次，就不怕修好了中间那组，却忘了最后一组。

<!-- after: ##### 就地调用的 lambda-idiom -->

刚才写 `int s = 0;` 很自然。可是要求最大值呢？全是负数时，0 这个来历不明的家伙会荣登榜首。干脆规定开头给个空数组就报错。

```cpp
auto const biggest = [&] {
    if (a.empty())
        throw std::invalid_argument("empty");
    int best = a.front();
    for (int x : a)
        if (x > best)
            best = x;
    return best;
}();
```

最后的 `()` 是调用。把它删掉，`biggest` 是函数对象；加上它，`biggest` 才是算好的整数。里面的 `best` 爱怎么改怎么改，外面的 `biggest` 从出生就能写 `const`。当然，真要求最大值，非空时一句 `*std::max_element(a.begin(), a.end())` 就得了，不要学了个就地调用就连现成的算法也不要了。

<!-- end[2]: #### 应用案例 -->

先用上面单个文件里 `auto make_adder(int x)` 那一版，把这几句放进 `main`。

```cpp
auto plus2 = make_adder(2);
auto plus100 = make_adder(100);
std::cout << plus2(3) << ' ' << plus100(3) << ' ' << plus2(3);
```

`5 103 5`。两个加法器来自同一个 lambda 表达式，类型相同，各自存的 `x` 却不同。要分离编译，上面的 `adder.h` 和 `adder.cpp` 两处签名都得改成 `std::function<int(int)> make_adder(int x)`，还剩一个 `y` 等着以后传，不能写成不收参数的 `int()`。

<!-- after: ### 接受一个函数对象做参数 -->

```cpp
int apply_twice(auto f, int x)
{
    return f(f(x));
}

std::cout << apply_twice(make_adder(2), 3);   // 放在 main 里
```

里层 `f(3)` 等于 5，外层 `f(5)` 等于 7。传给 `apply_twice` 的是 `make_adder(2)`，并没有写成 `make_adder(2)(3)`。后一种写法一口气把两次调用都做完了，交出去的是 5，`apply_twice` 拿着个整数，怎么给你调用两遍？

<!-- after[3]: #### 应用案例 -->

##### 策略模式

```cpp
auto twice = [](int x) { return 2 * x; };
std::cout << apply_twice(twice, 3) << '\n';           // 12
std::cout << apply_twice(make_adder(2), 3) << '\n';   // 7
```

拿同一个“连续做两次”的算法，换了“做什么”的策略。下面的 `apply` 更懒，只做一次，函数指针和带状态的闭包都让进。猜猜外面已经把 `bonus` 改成了 8，里面为什么还只给 5 加了 3？

<!-- lab: 38_strategy -->

##### 延迟回调

再把 `apply` 偷偷改成记账，等今天所有的加分政策都发布完了再统一执行。

```cpp
std::vector<std::function<int()>> todo;
auto later = [&](auto f, int x) {
    todo.push_back([f, x] { return f(x); });
};

later(make_adder(2), 3);
later(twice, 3);
// 到这里还一次加法、乘法都没做
for (auto const &run : todo)
    std::cout << run() << '\n';
```

这次是 5、6。拿第一句 `later(make_adder(2), 3)` 来拆。`make_adder(2)` 先造出个记着 2 的加法器。进 `later` 时，`f` 就是这个加法器，`x` 是 3。外层的 `[&]` 让 `push_back` 往原来的 `todo` 里添一项。添进去的是什么？一份带着加法器和 3 的闭包。里层的 `[f, x]` 趁两位还在就各抄了一份。

等到循环第一次执行 `run()`，才算 `f(3)`，得到 5。第二项带的是乘二的函数和 3，所以得到 6。这里每项只调用一次，前面那个 `apply_twice` 可没来。

<!-- end[3]: #### 注意捕获变量的生命周期 -->

想把里层也改成 `[&]`？`f` 和 `x` 都是 `later` 按值接收的形参。第一次 `later` 一返回，留给第一个任务的两个引用就已经不能用了，根本不必等 `main` 返回。

回头看 `62_closure` 输出的第三、第四行。两位回调一个印 985，一个印 211。这次引用捕获没问题，因为 `x` 还在，甚至我们就是要读他改过以后的值。要是把回调表整个返回给上一层用，才又犯了前面的毛病。

<!-- end: ### 生命周期问题总结：何时使用 `[=]` 或 `[&]` -->

> {{ icon.warn }} 对上面“值捕获肯定没错”再出道加试题。`std::string s = "hello"; std::string_view v = s;`，返回 `[=] { return v.size(); }` 是把长度也抄走了。那返回 `[=] { return v[0]; }` 呢？抄走的 `v` 仍然指着 `s` 的字符，局部 `s` 一死，再去取第一个字符仍然出错。要把字符也带走，写 `[s] { return s[0]; }`。值捕获拷贝的是你点了名的东西，绝不会顺着指针把整个世界也拷贝走。

<!-- after: ### lambda 在 STL 中的使用案例 -->

给 `{60, 42, 95, 60}` 四个分数排个名，只给及格的同学发奖状。有人手快，上去就是一个 `sort`。排完才想到，95 分那张奖状该写谁的名字？

原先第 2 号同学得了 95 分（从 0 数起），把成绩表本身排序，恰好把最有用的消息弄丢了。我们来排**下标**。这种操作在数值计算里常叫 argsort。

```cpp
std::vector<std::size_t> order(score.size());
std::iota(order.begin(), order.end(), std::size_t{0});
```

`<numeric>` 里的 `iota` 依次填入 0、1、2、3。接下来三处 lambda，一不小心就会搞混收到的到底是下标还是分数。

<!-- lab: 62_argsort -->

`count_if` 遍历的是 `score`，交给 `pass` 的第一个数是 60。得到 3，得准备三张奖状。`erase_if` 遍历的是 `order`，第一个数却是 0，要拿 `score[0]` 去问 `pass`，再把答案取反，因为返回真表示**删掉**。删完剩 `0, 2, 3`。最后让两个下标背后的分数比大小，得 `2, 0, 3`。

为什么用 `stable_sort`？同分的两位保留原先顺序，先给 0 号，再给 3 号。绝对不要为了“同分也排前面”把 `>` 改成 `>=`。那你拿 0 号和他自己比，居然也要排在自己前面，比较器的严格弱序要求都破坏了。

<!-- end: #### thread 膝盖中箭 -->

> {{ icon.warn }} 第一个版本实际到不了打印 0 那一步。你传给 `std::thread` 一个 `x`，它存下一份 `int` 副本。启动时拿这份副本当右值传给 `thread_func`，偏偏形参 `int &` 又接不了右值，于是编译失败。还可以写 `std::thread t(thread_func, std::ref(x));`，`t.join();` 以后再读 `x`，得到 42。`std::ref` 只做引用包装，原来的 `x` 仍须活到工作做完。

<!-- end: #### 案例：绑定随机数生成器 -->

> {{ icon.tip }} 这儿要写 `auto frand = [uni, &gen]() mutable { return uni(gen); };`。值捕获的 `uni` 在默认的 `const` 调用运算符里用不了那个非常量的分布器调用。加了 `mutable`，闭包能修改自己的分布器，`gen` 仍然用外面那台。

<!-- after: ### `std::bind_front` 和 `std::bind_back` -->

> {{ icon.tip }} 下文两处提到 C++17，实际要用 `std::bind_front` 请打开 C++20，`std::bind_back` 要到 C++23。

<!-- before: #### 使用 lambda 代替 -->

> {{ icon.warn }} 标准选对了，刚才的 `Class` 还是编不过。你看，两位 `world` 同名，光写 `&Class::world`，绑定之前就不知道要选谁。想要接一个 `double` 的版本，可以在 `hello` 里这样写。

```cpp
using Method = void (Class::*)(double);
auto f = std::bind_front(static_cast<Method>(&Class::world), this);
f(3.14);
```

演示时把两个 `world` 的函数体分别改成 `std::printf("world(%d, %d)\n", x, y);` 和 `std::printf("world(%f)\n", x);`，记得在类定义末尾补分号。要是希望 `f(1, 2)` 和 `f(3.14)` 都能用，就别在绑定的时候选死。写 `auto f = [this](auto... xs) { world(xs...); };`，见到了实参再挑重载。

<!-- after: ### bind 与标准库自带的运算符仿函数配合 -->

```cpp
using namespace std::placeholders;
auto fail = std::bind(std::less<>{}, _1, 60);
auto excellent = std::bind(std::less<>{}, 90, _1);
```

`fail(42)` 展开是 `42 < 60`。`excellent(95)` 展开是 `90 < 95`。拿刚好 90 分的试试？`90 < 90` 为假。如果规矩是 90 分及以上就算优秀，应该写 `std::bind(std::less_equal<>{}, 90, _1)`。你还得把眼珠子转过来想一想，谁小于等于谁。

```cpp
auto excellent = [](int x) { return x >= 90; };
```

再请刚好 90 分的同学来试，终于评上优秀了。

<!-- end: ### lambda 避免全局重载函数捕获为变量时恼人的错误 -->

```cpp
auto f = [](auto const &x) { print(x); };
f(42);
f(std::string{"hello"});
```

`auto f = print;` 是在还没看见参数时就让编译器给你挑一位。套上 lambda，`f` 的类型已经确定，里面的 `print(x)` 等见到具体的 `x` 再挑。第一次挑 `int` 版，第二次挑字符串版。假如从头到尾只想要那位整数版，倒是可以直说 `void (*f)(int) = print;`。

<!-- after: ### lambda 配合 if-constexpr 实现编译期三目运算符 -->

```cpp
auto count = [](auto const &x) {
    return requires { x.size(); } ? x.size() : 1;
};
```

`count(42)` 编译出错！左边已经检查过他没有 `size()` 了，怎么还报错？三目运算只保证运行时不会两边都求值，编译时还是要把两个操作数看明白，算出整个表达式的类型。

```cpp
auto count = [](auto const &x) {
    return [&] {
        if constexpr (requires { x.size(); })
            return x.size();
        else
            return 1;
    }();
};
```

对 `int` 实例化时，回去调用 `x.size()` 的分支被丢弃，`count(42)` 返回 1。换 `std::string{"hello"}` 返回 5。这儿 `return` 后只允许写表达式，就地调用能把一段语句塞进去。不过这个小例子里外层 lambda 本来就有个函数体，干脆把 `if constexpr` 提到外面，把中间那层删了还少一对括号。

<!-- end: ### 推荐用 C++23 的 `std::move_only_function` 取代 `std::function` -->

```cpp
auto f = [p = std::make_unique<int>(985)] { return *p; };
std::function<int()> a = std::move(f);   // 还是编译出错
```

都已经 `move` 给你了，为什么还惦记着拷贝？我现在要是写一句 `auto b = a;`，`std::function` 答应过我的，`b` 要有一份自己的函数对象。里面那根独占指针谁给他拷贝呢？所以入口就得拦住。

```cpp
std::move_only_function<int()> a = std::move(f);
auto b = std::move(a);
if (b)
    std::cout << b();    // 985
```

这次容器本身也不让拷贝。注意 `move_only` 修饰的是容器的搬运方式，没说只许调用一次。没有目标时别调用，`std::function` 会抛 `std::bad_function_call`，这个版本却要求调用前就得有目标。见 [WG21 的设计提案 P0288](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2021/p0288r9.html)。

<!-- lab: 39_modern_library -->

这份 C++23 实验把同一个 `add` 调两次，分别把 2 和 5 加成 3 和 6。没有 C++23 时，已知具体类型就留作 `auto`，要装不同类型可以看下面这份精简版。`Rule` 把能调用的东西藏在一个独占对象里，搬走这个对象就能连函数一起搬走。

<!-- lab: 38_erased -->

<!-- after: ### 无状态 lambda 隐式转换为函数指针 -->

```cpp
using Op = int (*)(int);
Op f = [](int x) { return x + 2; };
std::cout << f(3);   // 5
```

把 2 改成由外面一个普通局部整数 `n` 提供，写 `Op f = [n](int x) { return x + n; };` 就不行了。人家只有函数地址，每次只传给你一个 `x`，你那份 `n` 指望从哪儿取？接口要迁就这种旧式回调，可以传空捕获列表的 lambda。即使用不到外部变量，也别顺手把 `[]` 换成 `[=]`，捕获默认符也会让这条转换用不上。

<!-- after: ### 与 `std::variant` 和 `std::visit` 配合实现动态多态 -->

同一张显示屏，有时收到到站通知，有时收到延误通知。

<!-- lab: 20_variant -->

请把例子里的 `Describe` 这个结构体整个删掉，在 `main` 里两次调用之前定义下面这个 lambda，额外包含 `<type_traits>`。

```cpp
auto describe = [](auto event) {
    if constexpr (std::is_same_v<decltype(event), Arrive>)
        std::cout << "arrive at " << event.platform << '\n';
    else
        std::cout << "delay " << event.minutes << " min\n";
};
```

两处改成 `std::visit(describe, notice);`。第一次 `notice` 里面装着 `Arrive{2}`，`visit` 把这份通知交给 `describe`，于是印 `arrive at 2`。再给 `notice` 赋个 `Delay{5}`，同一句调用印 `delay 5 min`。运行时选中哪种通知，编译时就已准备好了相应的 `operator()` 版本。拿掉 `constexpr`，编译器就会追问 `Arrive` 的 `minutes` 去哪儿了。更多写法见 [C++ Stories 的 variant 例子](https://www.cppstories.com/2020/04/variant-virtual-polymorphism.html/)。

<!-- after: ### 配合 `shared_from_this` 实现延长 this 生命周期 -->

```cpp
struct Student : std::enable_shared_from_this<Student> {
    int score = 42;

    auto report() {
        return [self = shared_from_this()] { return self->score; };
    }
};
```

```cpp
auto stu = std::make_shared<Student>();
auto run = stu->report();
stu->score = 43;
stu.reset();
std::cout << run();     // 43
```

改成 `[this] { return score; }`，原来那个 `shared_ptr` 一放手，学生就没了。改成 `[n = score] { return n; }`，人是可以走了，却只能报 42。现在要的是**这位学生后来的成绩**，所以让回调也持有指向同一个学生的 `shared_ptr`。`shared_from_this()` 必须在对象已经由合适的 `shared_ptr` 接管后再调用，别在构造函数里抢跑。

要是 `Student` 自己还有个成员长期保存这个 `run`，学生抓着回调，回调又抓着学生，谁也走不了。此时可以捕获 `weak_from_this()`，执行时再 `lock()`，想好学生已经走了怎么办。可对照 [Raymond Chen 的回调写法](https://devblogs.microsoft.com/oldnewthing/20190104-00/?p=100635)。

<!-- after: ### `mutable` lambda 实现计数器 -->

```cpp
auto next = [i = 0]() mutable { return ++i; };
std::cout << next() << ' ';  // 1
auto copy = next;
std::cout << next() << ' ' << copy();   // 2 2
```

`mutable` 去掉了默认 `operator()` 的 `const` 限制，让他能改自己的成员。第二位同学接手时复印了一份已经数到 1 的计数器，所以各自再数一次都是 2。要是写 `auto &copy = next;`，两位轮流按同一台计数器，最后就是 2、3。回头看 `62_closure` 末尾的 `2 4 2`，他在第一次调用**以前**就拷贝了，每次又是加 2。

<!-- after: ### C++20 中的 lambda 扩展用法 -->

还记得前面 `[](auto x, auto y)` 两个参数各自推导吗？如果偏要他们保持同一种类型呢？

```cpp
auto add = []<class T>(T x, T y) { return x + y; };
std::cout << add(1, 2);        // 3
// add(1, 2.5);                // 同一个 T 同时推成 int 和 double，编译失败
```

C++20 允许在方括号后面写显式模板参数列表。还有一个好用的地方，终于能把容器拆开来问了。

```cpp
auto zeros = []<class T, class A>(std::vector<T, A> const &v) {
    return std::count(v.begin(), v.end(), T{});
};
std::cout << zeros(std::vector{0, 1, 0});  // 2
```

`T` 就是元素类型，`A` 是分配器类型。免去了从 `decltype(v)` 上剥掉引用、再去查 `value_type` 的工夫。不过拿这个招牌一挂，连原来能用的 `std::array` 也给拒之门外了。犯不着为了省几个字，硬把通用的算法限制在一种容器上。
