<!-- after: ## `auto` 关键字的前世今生 -->

有同学说，我知道！`auto` 是 C++11 新增的关键字。

那请问，下面这段代码，为什么拿 C++98 能编过，换成 C++11，反而编不过了？

```cpp
int main() {
    auto int i = 3;
}
```

因为古代 C++ 早就有 `auto` 了！古代的 `auto` 表示自动存储期。你在函数里定义一个普通的局部变量，执行到这里就创建，出了这个作用域就销毁。

咦？我平时光写个 `int i = 3;`，不也这样吗？

对呀，所以平时谁没事干，特意再写个 `auto` 告诉编译器一遍？

到了 C++11，这个平时没人肯写的关键字，终于派上用场了。把 `auto int i = 3;` 里的 `int` 删掉，这下要由编译器自己看右边的 `3`，推导出左边应该填个 `int`。你再把 `int` 也写上去，等于同时指定了两个类型说明符，当然要报错。

> {{ icon.fun }} 要精简这行代码，C++98 的同学删掉 `auto`，C++11 的同学删掉 `int`。两个人一合并，剩下 `i = 3;`，这下哪一届的编译器都找不到 `i` 了。

<!-- lab: 90_legacy -->

<!-- end: #### 避免复读类型 -->

可有同学不放心了。以前写着 `std::shared_ptr<Test>`，一眼就知道是智能指针。现在写了个 `auto`，万一推导成了普通指针呢？

```cpp
auto test = std::make_shared<Test>();
static_assert(std::is_same_v<decltype(test), std::shared_ptr<Test>>);
```

看右边。`make_shared<Test>()` 返回什么类型，`test` 就是什么类型。你把右边换成 `new Test`，才真的会推导出一个 `Test *`。到时候上面那句 `static_assert` 就编不过了。

> {{ icon.detail }} `decltype(test)` 取出变量 `test` 声明时的类型。`std::is_same_v<A, B>` 问这两个类型是否相同。`static_assert` 让编译器当场检查，连程序都不用运行。这里特意把类型又复读一遍，纯粹为了给不放心的同学看。

<!-- end: #### 自动适配类型，避免类型隐式转换 -->

还有同学说，漏改的那几个 `int`，开一下编译器警告不就知道了？

我们干脆把两个版本写在一起，看一个没开这项警告的人能拿到什么。

```cpp
double getNum() { return 2.75; }

// 在 main 里
int old = getNum();
auto now = getNum();
std::cout << old << ' ' << now;  // 2 2.75
```

你要是嫌丢了这点小数无所谓，麻烦把 `getNum()` 的返回值改成 `0.99`，再拿这两个数分别当 `if` 的条件试试。一个进去了，另一个没进去。现在丢掉的可是一整个 `if` 里的代码！

<!-- end: #### 统一写法，更可读 -->

有人把后面那个 `(5)` 也“统一”成了 `{5}`。好嘛，原来有五个元素，好端端的给统一得只剩一个了！

```cpp
auto rows  = std::vector<int>(5);  // 0, 0, 0, 0, 0
auto other = std::vector<int>{5};  // 5
```

上面两行推导出来的类型一模一样。`vector` 的两个构造函数，一个问你要几个元素，一个让你把元素一个个列给它。

<!-- after: #### 避免语法歧义 -->

既然 `std::vector<int> rows(5);` 能创建一个有五个元素的数组，那我现在想创建一个没有元素的，干脆把 5 删掉吧。

```cpp
std::vector<int> rows();
rows.push_back(1);  // 编译出错
```

编译器说，`rows` 是个函数，哪来的 `push_back`？

我什么时候写过函数了？

```cpp
int getNum();
std::vector<int> rows();
```

现在看出来了吧。第一行声明了一个返回 `int` 的函数。第二行照葫芦画瓢，声明了一个返回 `std::vector<int>` 的函数。

```cpp
auto empty = std::vector<int>{};
empty.push_back(1);
```

当然，直接写 `std::vector<int> rows;` 也行。刚才好心给它添一对括号，反而添了个函数出来。

<!-- lab: 90_auto -->

<!-- after: ### `auto` 的小插曲：初始化列表 -->

好，刚才学会了用花括号。现在来一道小学算术题，1 加 1 等于几？

```cpp
auto one{1};
auto list = {1};

std::cout << one + 1;   // 2
std::cout << list + 1;  // 编译出错！
```

这么快就把编译器难住了？把第二行输出换成 `std::cout << list.size();`，这回居然能打印个 1 出来。你什么时候见过整数还有 `size()` 的？

```cpp
static_assert(std::is_same_v<decltype(one), int>);
static_assert(std::is_same_v<decltype(list), std::initializer_list<int>>);
```

直接写 `auto one{1}`，就拿唯一的那个元素推导。加个等号，`auto list = {1}`，编译器专门给这套写法开了个后门，推导出一个**初始化列表**。你只给了一个元素，那也是一个列表。

再往里塞个 2。`auto list = {1, 2};` 没问题，`auto one{1, 2};` 反倒报错了。再把 2 换成 `2.0`，连前一种也不行了，两个元素一个 `int` 一个 `double`，推不出统一的元素类型。

<!-- lab: 43_deduction -->

<!-- before: ### 返回引用类型 -->

### `auto f();` 到底是哪一行编不过？

```cpp
auto answer();                // 只声明，没问题
// auto n = answer();         // 在这里用，太早了
auto answer() { return 42; }
auto n = answer();            // 现在才知道 n 是 int
```

把上面的“看不到函数体”说得再精确一点。单独声明 `auto answer();` 是合法的。要用到返回类型时，编译器得已经看过足以推导这一类型的定义。你光把定义写在另一个 `.cpp`，即使最后两个文件一起链接，编译这个 `.cpp` 的时候，它上哪儿偷看去？

> {{ icon.tip }} 真打算把实现藏起来，头文件直接写 `int answer();` 就行。`auto answer() -> int;` 也行，后面那个 `int` 已经告诉调用者答案了。上面那个 `square` 式的平方函数，展开后也得把形参保留下来，写成 `int f(int x) { return x * x; }`。

<!-- end: ### 真正的万能 `decltype(auto)` -->

再来做个实验。这次你给同学加了两分，他跑去查分，说一分都没加上。你让他看代码。

```cpp
struct Score { int points; };

decltype(auto) points(Score& score) {
    return (score.points);
}
```

```cpp
Score original{10};
auto copy = points(original);
copy += 2;
std::cout << original.points;   // 10
```

怎么回事？我连 `return` 那里最容易漏掉的括号都给你加上了！

函数的确返回了 `int&`。可是你在外面接的时候用了 `auto copy`，又亲手把这个 `int` 拷贝了一份。随便你加，加一百分，人家也还是十分。

```cpp
auto& ref = points(original);
ref += 2;                 // 改到了 original.points
points(original) += 2;    // 既然是引用，连 ref 也可以省了
```

这回再把 `return (score.points);` 的括号删掉。连上面这两种写法也都编不过了。`decltype` 对没加括号的成员访问有特殊规定，`decltype(score.points)` 直接取成员声明的类型 `int`。写成 `decltype((score.points))` 才按表达式的值类别来推导。这里访问的是左值，所以得到 `int&`。

<!-- lab: 05_auto -->

<!-- end: ## 范围 for 循环中的 `auto &` -->

### 我没写 `&`，怎么把原数组改了？

```cpp
std::vector<int>  a{0};
std::vector<bool> b{false};

auto i = a[0];
auto j = b[0];
i = 1;
j = true;
std::cout << a[0] << ' ' << b[0];  // 0 1
```

按刚学的知识，`i` 和 `j` 都是拷贝出来的。第一个数组果然纹丝不动，第二个数组怎么叛变了？

先问一个问题。**`j` 拷贝了什么？**

普通 `vector<int>` 的下标可以返回 `int&`。可 `vector<bool>` 为了省地方，可以把好几个布尔值挤在同一个字节里。你能取一个字节的地址，怎么单独取出其中第三位的地址，再给人家一个 `bool&` 呢？

所以这个非常特殊的 `vector`，在上面这个可写的 `b` 上调用 `b[0]`，返回的是一个小对象，类型叫 `std::vector<bool>::reference`。这个对象知道自己管哪一位。你把它拷贝一份，新对象管的还是那一位。你写 `j = true`，调用它的赋值运算符，就把那一位给改了。

```cpp
bool saved = b[0];
b[0] = false;
std::cout << j << ' ' << saved;   // 0 1
```

这回特意写明 `bool`，拿到的才是当时的真假。`auto` 老老实实地按右边推导了两次类型。想当然地以为右边一定是个布尔值的，是谁呀？

> {{ icon.warn }} 别把这种 `j` 带出 `b` 的生存期。想保留一个值，就趁原来的元素还有效时读成 `bool`。

<!-- lab: 90_proxy -->

<!-- end: ### `auto` 在多态中的妙用 -->

等一等，明明只让你算个平方，怎么还要凭空造两个 `T()` 出来？万一人家的类必须给一个参数才能构造呢？

```cpp
template<class T>
auto square(T x) {
    return x * x;
}
```

这才是 `auto square(auto x)` 展开后的写法。老早就能从实参推导 `T` 了。C++20 省掉的是你每次都得写的那行 `template<class T>`。上面那个 `decltype(T() * T())` 对 `int` 和 `double` 没什么区别，换成不能默认构造的类型，连乘法还没轮上，先卡在 `T()` 了。

<!-- after: ### `auto &&` 参数万能引用及其转发 -->

刚才 `passByConstRef(i)` 和 `passByConstRef(42)` 都能打印 42。那我怎么知道，传给它的究竟是变量 `i`，还是临时写上去的 42 呢？

这还不好办，重载两个 `print`。

```cpp
void print(int&)  { std::cout << 'L'; }
void print(int&&) { std::cout << 'R'; }
```

`L` 表示选中了左值引用版，`R` 表示选中了右值引用版。参数名都省了，反正根本不关心它的值是多少。

```cpp
int i = 42;
print(i);
print(42);  // 合起来打印 LR
```

现在有个需求，所有调用 `print` 的地方，都要经过我写的 `relay`。将来要统计一共打印过几次，就在里面加个计数器。这个计数器暂时还没写，先原封不动地帮忙调一下 `print` 吧。

```cpp
void relay(auto&& x) {
    print(x);
}

relay(i);
relay(42);
```

请问，打印什么？

```text
LL
```

> {{ icon.fun }} 计数器还没加，功能已经让我改坏了。

第二次调用，`x` 的声明类型明明推导成了 `int&&`。可是拿 `x` 这个名字去调用 `print(x)`，这个表达式是左值。你要是不信，可以在 `relay` 里同时检查 `decltype(x)` 和 `decltype((x))`。传入 42 时，前一个是 `int&&`，后一个是 `int&`。前面那对讨厌的括号又回来了！

<!-- after: ### `std::forward` 帮手函数介绍 -->

好，照上面说的，给它补一个 `std::move`。

```cpp
void relay_move(auto&& x) {
    print(std::move(x));
}

relay_move(i);
relay_move(42);
```

```text
RR
```

第二个终于对了。第一个又错了！

我叫你转发一下，你怎么还替我决定把 `i` 也移动了？这里的 `print` 只打印一个字母，换成一个真会接走资源的函数，调用者就有意见了。

我们明明知道，传入 `i` 时 `decltype(x)` 是 `int&`，传入 42 时是 `int&&`。刚才推导得好好的，干嘛不用呢？

```cpp
void relay_forward(auto&& x) {
    print(std::forward<decltype(x)>(x));
}
```

`std::forward` 定义在 `<utility>` 里。尖括号里填刚才推导出的类型，小括号里给它刚才那个 `x`。就这两次调用而言，把它展开来看，事情就清楚了。

```cpp
// relay_forward(i)
print(static_cast<int&>(x));   // L

// relay_forward(42)
print(static_cast<int&&>(x));  // R
```

```text
direct  LR
plain   LL
move    RR
forward LR
```

兜了这么大一圈，终于成功地实现了什么功能呢？**跟没写 `relay` 一样！**

这恰好就是我们对转发的要求。现在，你总算可以放心地去写那个计数器了。

<!-- lab: 90_relay -->

#### 如果公司的编译器只支持 C++11 呢？

把上面那个 `auto` 自己起个名字叫 `T`。

```cpp
template<class T>
void relay(T&& value) {
    consume(std::forward<T>(value));
}
```

这次的 `consume` 真会改字符串。左值版在末尾加上 `" stop"`，右值版只打印。`relay(name)` 传入一个叫 `name` 的字符串时，`T` 推导成 `std::string&`，`T&&` 折叠成 `std::string&`。所以最后调用者手里的 `oak` 也变成了 `oak stop`。传入临时的 `std::string{"hill"}` 时，`T` 是 `std::string`，走右值版。

> {{ icon.detail }} 老写法中模板参数 `T` 已经有名字，直接用 `forward<T>` 就够了。C++20 缩写函数模板省去了这个名字，我们才改用 `decltype(x)`。至于你刚刚很想多加的那对括号，自己把 `forward<decltype(x)>` 换成 `forward<decltype((x))>`，看看是不是又得到了 `LL`？

<!-- lab: 16_forwarding -->

[当年为什么要改造 auto](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2006/n1984.pdf) · [花括号推导规则](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n3922.html) · [vector&lt;bool&gt; 的特殊规定](https://eel.is/c++draft/vector.bool) · [Eli Bendersky 的转发实验](https://eli.thegreenplace.net/2014/perfect-forwarding-and-universal-references-in-c/)
