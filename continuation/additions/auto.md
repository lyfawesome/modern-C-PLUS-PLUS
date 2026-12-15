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

到了 C++11，这个平时没人肯写的关键字，终于派上用场了。把 `auto int i = 3;` 里的 `int` 删掉，这下要由编译器自己看右边的 `3`，推导出左边应该填个 `int`。至于 `auto int`，新规矩里明文不许这么搭配。

> {{ icon.fun }} 要精简这行代码，C++98 的同学删掉 `auto`，C++11 的同学删掉 `int`。你要是两边的建议都采纳，剩下 `i = 3;`，这下哪一届的编译器都找不到 `i` 了。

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

你说，漏改了一个 `int` 又怎么样，大不了少几个小数位呗。

好。假设刚才那个 `getNum` 返回的是顾客付了多少钱。今天搞活动，原价九块九，现价九毛九！

```cpp
double getNum() { return 0.99; }

// 在 main 里
int old = getNum();
auto now = getNum();
std::cout << old << ' ' << now << '\n';

if (old) std::cout << "old paid\n";
if (now) std::cout << "now paid\n";
```

```text
0 0.99
now paid
```

我明明付过钱了，怎么还催我付款？

`if (old)` 得看见一个非零的数才肯进去。可 `0.99` 一转成 `int`，小数部分就舍掉了，交到它手里的只有一个 0。你看，光盯着那句 `if` 找错，找到明天也找不着。

> {{ icon.detail }} 真要卖东西，这道题直接按分算就行，九毛九是整数 99。这里特意沿用上面那个改了返回类型的函数，看看调用者漏改一处会发生什么。

<!-- end: #### 统一写法，更可读 -->

上面那位 `aVeryLongName` 同学，名字实在太长了，下面简称 `rows`。有人把后面那个 `(5)` 也“统一”成了 `{5}`。好嘛，原来有五个元素，好端端的给统一得只剩一个了！

```cpp
auto rows  = std::vector<int>(5);  // 0, 0, 0, 0, 0
auto other = std::vector<int>{5};  // 5
```

上面两行推导出来的类型一模一样。`vector` 的两个构造函数，一个问你要几个元素，一个让你把元素一个个列给它。

<!-- after: #### 避免语法歧义 -->

还记得刚才那五个 0 吗？既然 `std::vector<int> rows(5);` 能创建一个有五个元素的数组，那我现在想创建一个没有元素的，干脆把 5 删掉吧。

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

先把第二句输出注释掉，确实得到 2。好，现在把两句输出一起换成下面这句。

```cpp
std::cout << one << ' ' << list.size() << '\n';  // 1 1
```

有意思，第二个 1 居然是问 `list` 有几个元素问出来的。你什么时候见过整数还有 `size()` 的？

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

> {{ icon.tip }} 真打算把实现藏起来，头文件直接写 `int answer();` 就行。`auto answer() -> int;` 也行，后面那个 `int` 已经告诉调用者答案了。上面那个求平方的 `f`，展开后也得把形参保留下来，写成 `int f(int x) { return x * x; }`。

<!-- before: ### 真正的万能 `decltype(auto)` -->

> {{ icon.tip }} 前面几份同名的 `getRef` 是让你挑一份试的。试只读版本，先把 `const int i;` 改成 `const int i = 42;`。这个 `int` 连初值都没给，编译器可等不到检查你的返回类型就先报错了。

刚才那几个返回引用的函数有个共同点，`str` 全写在函数外面。你把 `std::string str;` 从函数外面挪到里面试试。

```cpp
auto&& getRVRef() {
    std::string str = "hello";
    return std::move(str);   // 别拿这个返回值去打印
}
```

我都说了要把 `str` 移出去，怎么还不行？

请问你移到谁家去了？返回类型是 `std::string&&`，从头到尾就这一个字符串。出了函数，`str` 析构，外面拿到的引用指向谁？想把字符串带走，老老实实按值返回就行。

```cpp
auto getValue() {
    std::string str = "hello";
    return str;
}
```

这时返回的是一个 `std::string`。编译器还可以直接在放返回值的地方构造 `str`，连搬家的工夫都省了。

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
auto copied_points = points(original);
copied_points += 2;
std::cout << original.points;   // 10
```

怎么回事？我连 `return` 那里最容易漏掉的括号都给你加上了！

函数的确返回了 `int&`。可是你在外面接的时候用了 `auto copied_points`，又亲手把这个 `int` 拷贝了一份。随便你加，加一百分，人家也还是十分。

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

明明两行都没写 `&`，第一个数组纹丝不动，第二个数组怎么叛变了？

先问一个问题。**`j` 到底是什么类型？**

普通 `vector<int>` 的下标可以返回 `int&`。可 `vector<bool>` 为了省地方，可以把好几个布尔值挤在同一个字节里。你能取一个字节的地址，怎么单独取出其中第三位的地址，再给人家一个 `bool&` 呢？

所以这个非常特殊的 `vector`，在上面这个可写的 `b` 上调用 `b[0]`，返回的是一个小对象，类型叫 `std::vector<bool>::reference`。这个对象知道自己管哪一位。`j` 收下的就是这个小对象。哪怕再把 `j` 拷贝一份，新对象管的还是那一位。你写 `j = true`，调用它的赋值运算符，就把那一位给改了。

```cpp
bool saved = b[0];
b[0] = false;
std::cout << j << ' ' << saved;   // 0 1
```

这回特意写明 `bool`，拿到的才是当时的真假。`auto` 老老实实地按右边推导了两次类型。想当然地以为右边一定是个布尔值的，是谁呀？

> {{ icon.warn }} 别把这种 `j` 带出 `b` 的生存期。想保留一个值，就趁原来的元素还有效时读成 `bool`。

回到这一节开头的范围 `for`。刚才才把这一位清成了 `false`，故意再漏写一次 `&`。

```cpp
for (auto bit : b) bit = true;
std::cout << b[0];   // 1
```

迭代器交给你的也是这么个替一位数据跑腿的对象，叫作**代理**。再把 `auto bit` 换成 `bool bit`，改的就只剩你自己那份了。

<!-- lab: 90_proxy -->

<!-- end: ### `auto` 在多态中的妙用 -->

等一等，明明只让你算个平方，怎么还得保证 `T()` 这种写法能编过？万一人家的类必须给一个参数才能构造呢？

```cpp
template<class T>
auto square(T x) {
    return x * x;
}
```

这才是 `auto square(auto x)` 展开后的写法。老早就能从实参推导 `T` 了。C++20 省掉的是你每次都得写的那行 `template<class T>`。上面那个 `decltype(T() * T())` 对 `int` 和 `double` 没什么区别，换成不能默认构造的类型，连乘法还没轮上，先卡在 `T()` 了。

例如，小学三年级都会做的题目，正方形边长三厘米，面积几平方厘米？

```cpp
struct Length {
    explicit Length(int n) : value(n) {}
    int value;
};

int operator*(Length a, Length b) {
    return a.value * b.value;
}

Length side{3};
std::cout << square(side);  // 9
```

`Length` 只有一个要你交出数字的构造函数。`explicit` 挡住了从整数到 `Length` 的隐式转换。你把它删掉，还是没给 `Length` 添上一个无参构造函数。两条边怎么相乘呢？上面的 `operator*` 已经教给编译器了。你要是问他 `side * side`，他算得出 9。你偏要让他先检查 `Length() * Length()`，人家当然要追问，边长呢？

> {{ icon.detail }} `decltype` 里的两条边不会真的造出来。可你写的表达式得合法呀！为了放在一起试，下面把展开版叫作 `spelled_out`，把老写法改名成 `old_square`，让 `requires` 先试着调一下，能调就印 1，不能就印 0。`int` 得 1，`Length` 得 0。前面两份真正拿着边长去算的写法倒是都得了 9。

<!-- lab: 93_square -->

<!-- end: ### 参数 `auto` 推导为引用 -->

> {{ icon.tip }} 回头试第二段 `passByRef` 时，先把 `passByRef(i)` 改成 `passByRef(x)`，那一段里声明的变量叫 `x`。函数体这回写的是 `x = 1;`，把 `const_x` 交进去，哪怕本来就是 1，照样不让写。只读的意思可不是“改完跟原来一样就行”。

<!-- after: ### `auto &&` 参数万能引用及其转发 -->

刚才 `passByConstRef(i)` 和 `passByConstRef(42)` 都能打印 42。那我怎么知道，传给它的究竟是变量 `i`，还是临时写上去的 42 呢？

隔着 `const int&`，两次看见的都是一个只读的 `int`。先把它撇开，让 `i` 和 `42` 自己去挑重载。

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

奇怪了。`relay(42)` 那次，`x` 明明是个右值引用呀？

不信我们先把 `auto`、模板、函数转发，统统丢掉。

```cpp
int&& r = 42;
print(42);  // R
print(r);   // L
```

当初怎么声明的 `r`？`int&& r`，右值引用。第二次调用 `print`，你写的实参是什么？就一个 `r`。用这个名字访问它所指的整数，表达式 `r` 是左值。你完全可以写 `r = 43;`。你倒是写一句 `42 = 43;` 给我看看？

> {{ icon.detail }} 前面那对讨厌的括号又回来了。`decltype(r)` 直接查声明，得到 `int&&`。`decltype((r))` 问这次表达式是怎么用的，左值给你 `int&`。这个区别稍后还要用。

<!-- after: ### `std::forward` 帮手函数介绍 -->

上面说的“退化成左值类型”，到底是哪儿变了？`relay(42)` 这一次，形参的声明类型还是 `int&&`。到了 `print(x)`，用来传参的表达式 `x` 却是左值。好，照上面说的，给它补一个 `std::move` 试试。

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

我明明传进来一个叫 `i` 的变量，谁叫你也替我选右值版的？

还好，`print(int&&)` 只印一个 R，`i` 的值依旧是 42。你仔细数数，刚才谁干了移动的活？`std::move(x)` 把 `x` 当右值交出去，`print` 看了一眼，完了。根本没人搬东西。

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

#### 你说没搬就没搬？拿个真能搬的东西来！

用一个人保管的智能指针 `unique_ptr` 试试。它要是真把东西交给另一位保管，原来那根指针就会变空。这可比猜一个字符串搬走以后还剩几个字靠谱多了。

```cpp
auto p = std::make_unique<int>(42);
auto&& alias = std::move(p);

std::cout << (&alias == &p) << '\n';  // 1
std::cout << *p << ' ' << *alias;    // 42 42
```

`move` 都写完了，`p` 怎么还有东西？不光有，连 `&alias` 和 `&p` 都相等！你给同一个智能指针取了两个名字，还指望他自己把东西搬给自己？

```cpp
// auto q = alias;           // 想拷贝？unique_ptr 不答应
auto q = std::move(alias);
std::cout << (p == nullptr) << ' '
          << (alias == nullptr) << ' ' << *q;   // 1 1 42
```

这回终于有人接手了。`auto q` 后面没带引用，得构造一个新的智能指针。`unique_ptr` 的移动构造函数把那份所有权交给了 `q`。`p` 空了，`alias` 呢？废话，这俩本来就是同一根指针呀！

<!-- lab: 93_move -->

#### 两次都选右值版，还能看出区别吗？

假如你还想替 `move` 辩护，说刚才那个 `print` 太懒，咱们就换个勤快的。谁敢把右值交给他，一律清零。

```cpp
void clear(int&& n) {
    n = 0;
    std::cout << "inside " << n;
}

int i = 42;
clear(auto(i));
std::cout << " outside " << i << '\n';
clear(std::move(i));
std::cout << " outside " << i << '\n';
```

```text
inside 0 outside 42
inside 0 outside 0
```

哎，`auto` 怎么跑到小括号外面来了？

C++23 允许这么写。这里的 `auto(i)` 相当于按 `auto copy = i;` 的规矩取一份值，连 `copy` 这个名字也省了。`clear` 清掉的是那份临时的 42。第二次 `std::move(i)` 可没替你多准备一个整数，`n` 直接绑到了 `i`。你在里面写 `n = 0;`，外面还能指望 `i` 安然无恙吗？

所以前面那个 R 只能告诉你挑中了哪个重载。想知道改没改到原件，还得问一句，**这个引用究竟绑在谁身上？**

<!-- lab: 93_copy -->

> {{ icon.detail }} [这个语法的提案](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2021/p0849r8.html)里管它叫 decay-copy。这里 `i` 是整数左值，确实取到了一份整数。前面 `vector<bool>` 那个例子可别忘了，写 `auto(b[0])`，类型还是代理。想留下当时那一位的值，写 `bool(b[0])`。

#### 编译器不是早知道了吗，为什么还要我写尖括号？

我们把刚才参数里的 `auto` 起个名字叫 `T`。暂时不转发，先请编译器报一下，他到底推导出了个什么东西。

```cpp
template<class T>
void inspect(T&& x) {
    // 依次打印 T、decltype(x)、decltype((x))
}

int i = 42;
const int c = 42;
inspect(i);
inspect(42);
inspect(c);
```

| 实参 | `T` | `decltype(x)` | `decltype((x))` |
| --- | --- | --- | --- |
| `i` | `int&` | `int&` | `int&` |
| `42` | `int` | `int&&` | `int&` |
| `c` | `const int&` | `const int&` | `const int&` |

第一行就怪得很。明明传进去的是个 `int` 变量，凭什么 `T` 里面还夹带了一个 `&`？

这是专门给**转发引用**开的后门，也就是上面说的万能引用。这里的 `T&&` 要从这次调用推导 `T`。你给他一个左值，他特意把左值引用记到 `T` 里。于是把 `T` 代回 `T&&`，就碰上了刚才讲过的引用折叠。

```cpp
using T = int&;
using X = T&&;
static_assert(std::is_same_v<X, int&>);
```

`&` 碰上 `&&`，剩一个 `&`。第二行传 42，没有夹带的 `&`，`int` 后面接上 `&&`，得到 `int&&`。第三行那个 `const` 从头到尾没丢过。

现在请你把表格左边三列用手盖住。只给你看最后一列，头两次调用哪一次传的是 42？

看不出来吧！你让我写个 `forward(x)`，光拿 `x` 重新推导一次，我也看不出来呀！所以才要把**上一次推导出来的结果**用尖括号告诉他。

```cpp
int&& r = 42;
inspect(r);             // 和第一行一样
inspect(std::move(r));  // 和第二行一样
```

下面的程序连这两行也印了。`name<U>()` 用 `std::is_same_v` 逐个核对类型。它只认得咱们这道题里的四种类型。传个 `3.14` 试试，`static_assert` 宁可让你编不过，也不肯把 `double` 谎报成 `int&&`。`std::setw` 只管对齐列，删了无非难看点。

<!-- lab: 93_deduce -->

> {{ icon.warn }} 那么 `template<class T> void f(const T&& x)` 呢？多了个 `const`，就不是这条特殊规则里的 `T&&` 了，`f(i)` 连门都进不去。要是你索性把 `T` 钉死，写 `inspect<int>(i)`，剩下一个货真价实的 `int&&`，照样接不住左值。

#### 那还要什么标准库，我自己写一个！

好，咱们只实现刚才用到的那一份，专门接收有名字的 `x`。

```cpp
template<class T>
constexpr T&& my_forward(std::remove_reference_t<T>& x) noexcept {
    return static_cast<T&&>(x);
}
```

先别管 `constexpr` 和 `noexcept`。前者让它也能参加常量求值，后者承诺不把异常扔出去。里面只做一次类型转换。

`std::remove_reference_t<T>` 是干什么吃的？前脚好不容易给 `T` 记上一个 `&`，后脚又给我删了？把最早那份印出 LL 的 `relay` 整个换掉，咱们进去看看。

```cpp
template<class T>
void relay(T&& x) {
    print(my_forward<T>(x));
}
```

拿 `relay(i)` 和 `relay(42)` 各代一遍。看看 `my_forward` 拿什么类型的形参接住 `x`，又给 `print` 交出去什么。

| 调用 | `T` | 形参类型 | 返回类型 |
| --- | --- | --- | --- |
| `relay(i)` | `int&` | `int&` | `int&` |
| `relay(42)` | `int` | `int&` | `int&&` |

看形参那一列。扔掉引用，再统一加个 `&`，因为进来的 `x` 两次都是左值。看最后一列，`T` 本人可没改，所以出去的时候又能分清左右了。

> {{ icon.detail }} 忘写尖括号，光写 `my_forward(x)` 会怎么样？把 `<type_traits>` 里的 `std::remove_reference_t<T>` 展开，就是 `typename std::remove_reference<T>::type`。这里的 `T` 躲在 `::` 左边，模板实参推导不会从右边那个 `type` 倒着猜它。这叫非推导上下文。你看表里两份形参都是 `int&`，倒着猜，猜哪一个呢？

细心的同学说，传 42 时，`forward<T>` 的尖括号里是 `int`，可前面 `forward<decltype(x)>` 填的明明是 `int&&`，你怎么算出一样的结果的？

因为返回类型还要接一个 `&&`。拿 `int` 来，接完是 `int&&`。拿 `int&&` 来，两个右值引用折叠，还是 `int&&`。你要是再热心一点，给 `x` 多套一对括号，`decltype((x))` 变成了 `int&`，这一回才真变了！拿 `int&` 再接 `&&`，折叠成 `int&`，右值也给送进了左值版。

标准库还有一份接收右值的重载，给别的写法用。实际写程序请用 `<utility>` 里的现成货。上面自己动手拆一遍，到这里就够了。

#### 计数器到底加不加了？

```cpp
int calls = 0;

void counted(auto&& x) {
    ++calls;
    print(std::forward<decltype(x)>(x));
}

counted(i);
counted(42);
```

顺便给那个喜欢到处加括号的同学也留一份，让他把 `decltype(x)` 改成 `decltype((x))`。下面一个程序试了三个函数，每个都传一遍 `i`，再传一遍 42。`mine` 用的是刚才自己写的 `my_forward`，`extra` 就是多加括号那一份。

```text
mine    LR
extra   LL
counted LR
calls   2
```

折腾了半天，需求总算做完了。两次打印都没改坏，计数器也是 2。至于第二行那位同学，你把刚才盖住表格的手拿开，看看自己把哪一列交给 `forward` 了？

<!-- lab: 93_forward -->

#### 如果公司的编译器只支持 C++11 呢？

另开一个文件。这回把两个 `print` 换成两个叫 `consume` 的函数。

```cpp
template<class T>
void relay(T&& value) {
    consume(std::forward<T>(value));
}
```

刚才 `T` 已经有名字了，直接用 `forward<T>` 就行。留道题，这回不许看 L 和 R 了。

```cpp
void consume(std::string& name) {
    name += " stop";
    std::cout << "editable: " << name << '\n';
}

void consume(std::string&& name) {
    std::cout << "rvalue: " << name << '\n';
}
```

把这两个重载定义在 `relay` 前面。先传一个叫 `name` 的字符串，里面是 `"oak"`。再传一个临时的 `std::string{"hill"}`。最后回到 `main` 打印 `name`。哪一行会多出一个 `stop`？哪一行能让调用者回去以后还看得见这个 `stop`？

<!-- lab: 16_forwarding -->

左值那一份给原件加了字，所以第一行和最后一行都有 `stop`。试试把 `forward<T>` 换成 `move`，第一行变成了 `rvalue: oak`，最后一行只剩 `caller: oak`。先前那个 R 到底会闯多大的祸，现在知道了吧。

[当年为什么要改造 auto](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2006/n1984.pdf) · [花括号推导规则](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n3922.html) · [vector&lt;bool&gt; 的特殊规定](https://eel.is/c++draft/vector.bool) · [Scott Meyers 讲哪些双引用能转发](https://isocpp.org/blog/2012/11/universal-references-in-c11-scott-meyers) · [Eli Bendersky 的转发实验](https://eli.thegreenplace.net/2014/perfect-forwarding-and-universal-references-in-c/) · [Howard Hinnant 的 forward 实现讨论](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2009/n2951.html) · [标准里的两份重载](https://eel.is/c++draft/forward)
