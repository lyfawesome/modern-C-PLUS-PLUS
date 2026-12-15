<!-- after: ## 调用函数 -->

`square` 是平方。把上面那段定义抄到 `main` 前面，文件开头加上 `#include <print>`。好了，运行程序。

```cpp
int main()
{
}
```

> {{ icon.fun }} 这位同学用非常精巧的算法，只花了零次乘法就算完了他所要求的全部平方。因为他一个也没要求。

```cpp
int main()
{
    square(3);
}
```

还是没动静。第一种写法连算都没叫他算，第二种写法倒是请他算了，可惜人家交回来的 9 当场就给你扔了。既然没人看，编译器甚至可以把这次乘法整个省掉。

```cpp
int main()
{
    std::println("{} 的平方是 {}", 3, square(3));
    std::println("{} 的平方是 {}", 4, square(4));
}
```

这次终于有了动静。

```text
3 的平方是 9
4 的平方是 16
```

`square(3)` 也是一个表达式。执行到第一次调用 `println`，得先准备好交给他的参数，其中一个参数还得请 `square` 去算。`square` 这次拿到的 `x` 为 3，执行 `return x * x;`，于是我们就可以把外面那句理解成 `std::println("{} 的平方是 {}", 3, 9);`。两个 `{}` 按次序取格式串后面的两个参数。

这话可别听成“写在左边的函数一定先执行”。`std::println("{} {}", square(3), square(4));` 里谁先算都行，9 仍然填在第一个位置，16 仍然填在第二个。**位置有先后，求值次序是另一回事。**

<!-- after: ### 接住返回值 -->

有人嫌上面连写两个 `println` 太麻烦，提议把打印也搬进去。把文件开头那个 `int square` 整个换成下面这段，别把两个版本都留下。

```cpp
void square(int x)
{
    std::println("{} 的平方是 {}", x, x * x);
}
```

于是 `main` 里写 `square(3); square(4);` 就大功告成。很好。现在请这位同学帮我验算一下勾股定理。

```cpp
int a = square(3);
int b = square(4);
std::println("{}", a + b == square(5));
```

第一句就编译出错。屏幕上明明写着 9，你叫 `a` 接什么？拿摄像头对准屏幕再来一遍文字识别？

赶快把 `square` 改回本章开头那个返回 `int` 的版本。这下 `a` 和 `b` 分别初始化为 9 和 16，最后打印 `true`。你喜欢的话，连这两位接应的同学都可以省掉。

```cpp
std::println("{}", square(3) + square(4) == square(5));
```

那从前那种一句话就印出平方的便利性也想要呢？再写个函数就行了。

```cpp
void printSquare(int x)
{
    std::println("{} 的平方是 {}", x, square(x));
}
```

留意两个版本的依赖关系。知道怎么算平方的人根本不需要认识 `println`。知道怎么排版的人也用不着把乘法再写一遍。哪天你要在网页上画个三角形，尽管拿走 `square` 去用，保证不会每画一条边就从后台蹦一行字出来。

<!-- after: ### 形参 vs 实参 -->

```cpp
int square(int x)
{
    return x * x;
}

int main()
{
    int x = 3;
    std::println("{}", square(x + 1));
    std::println("{}", x);
}
```

这个 `x` 究竟是 3 还是 4？劳驾你把 `square` 里的两个 `x` 和参数表里的一个 `x` 一道改名叫 `y`，`main` 里一个字也不改。照常印出 16、3。

定义函数时括号里的 `int y` 叫**形式参数**，简称形参。调用函数时括号里的 `x + 1` 叫**实际参数**，简称实参。进函数时，好比做了句 `int y = x + 1;`。这里的加法在调用处完成，`square` 里只管拿到 4 以后怎么办。写 `square(4)`、`square(x + 1)` 甚至 `square(square(2))`，外面那次 `square` 根本无从分辨。

这也解释了一个很常见的错误。

```cpp
std::println("{}", square(1.5));   // 1
```

`int y = 1.5;` 这一步已经把 0.5 给你抹掉了。别光把函数最前面的返回类型改成 `double`！两个 1 再怎么乘也救不回 2.25。先记着这个问题，等会儿一次解决。

<!-- after: ### 按引用传参 vs 按值传参 -->

上回说到给小明加一分。来，封装一下。

```cpp
void addOne(int mark)
{
    ++mark;
    std::println("里头 {}", mark);
}

int main()
{
    int ming = 42;
    addOne(ming);
    std::println("外头 {}", ming);
}
```

里头 43，外头 42。老师很满意，小明很不满意。

用刚才那招，在脑子里补上一句 `int mark = ming;`。新定义了一个整数，把小明的分数抄了进去，往后你尽管在这张草稿纸上批改，跟登记簿有何相干？这叫**按值传参**。

把定义处的 `int mark` 改成 `int &mark`，其他一字不动。两行都印 43。单独拿出来写就是这样。

```cpp
int ming = 42;
int &mark = ming;
++mark;
```

`&` 在这里表示**引用**。`mark` 是 `ming` 的另一个名字，这次两个名字指的是同一个整数。`addOne` 返回了，形参的名字用不着了，那次加分可没撤销。

> {{ icon.fun }} 再试试 `addOne(42);`。原来按值传的时候完全可以，现在却编译出错。你要人家在登记簿上改，他问你登记簿呢？你塞给他一张写着 42 的纸片。

不过像加一分这么个事，我还挺喜欢如下的写法。

```cpp
int corrected(int mark) { return mark + 1; }

// 在 main 里
ming = corrected(ming);
```

光看 `main` 就知道谁改了。按引用传固然能省一个赋值号，可惜单看 `addOne(ming)` 很难看出小明究竟有没有挨改。

什么时候我觉得用引用也挺好？譬如两个人互换分数，`swap(a, b)`。又譬如下面的 `reserve` 一面要扣减剩余数量，一面还得回答“刚才扣成功了吗”。初值 5，第一回扣 2 成功，第二回想扣 4，只剩 3，不够，直接 `return false;`，连减法都没做。把 `int& free` 改成 `int free` 试试看。两次居然都汇报成功，外头还剩 5。可惜这么好的事只发生在程序里。

等会儿，屏幕上哪儿有“成功”二字？这里用 `std::cout`，默认把 `true` 印成 1，`false` 印成 0。按引用传时看见 `first=1 second=0 free=3`。按值传时，头一回扣剩的 3 随着形参一起消失了，第二回又从外头抄来一个 5，难怪扣 4 也能成功。最前面的 `price=420` 是 `discounted(500, 80)` 算出来的价钱，两回都一样。

<!-- lab: 04_functions -->

有时只想看一下人家的登记簿，抄一份太贵，交个能改的引用又不放心。此时可以写 `void show(std::vector<int> const &marks)`，用 `const` 限制自己，不能通过 `marks` 给人改分。至于只读一个 `int`，按值拿来用就挺好。

#### Python 可以在函数里改列表啊？

当然可以。你试试在同一个函数里连做两件事。

```python
def fix(a):
    a[0] += 1
    a = [100]

marks = [42]
fix(marks)
print(marks)       # [43]
```

调用时，Python 形参 `a` 与外面的 `marks` 指着同一张列表。第一句在那张列表上改，第二句让局部名字 `a` 去指另一张新列表，管不着外面 `marks` 这个名字。

Java 呢？

```java
static void fix(int[] a) {
    a[0] += 1;
    a = new int[]{100};
}
```

拿 `int[] marks = {42};` 调用 `fix(marks);`，`marks[0]` 同样是 43。Java 按值传递，传进来的是一份指向同一个数组的引用值。重新给这份副本赋值不影响调用者。

原样翻译成 C++，千万当心这第二句！

```cpp
void fix(std::vector<int> &a)
{
    a[0] += 1;
    a = {100};
}
```

传入 `std::vector<int> marks{42};`，最后得到的是 100。引用一旦绑定，`a = {100};` 就是给原来的 `vector` 赋值。改成按值接收 `std::vector<int> a` 呢？这次连容器和里面的整数都拷贝了一份，外面还是 42。三个实验做完，再看见“某语言是引用传递”这样的口诀，你就知道该请他说清楚究竟改了谁了。

> {{ icon.story }} 可以对照 [Python FAQ 的例子](https://docs.python.org/3/faq/programming.html#how-do-i-write-a-function-with-output-parameters-call-by-reference)、[Oracle 的 Java 参数课](https://docs.oracle.com/javase/tutorial/java/javaOO/arguments.html)和 [Alex 的 C++ 引用传参实验](https://www.learncpp.com/cpp-tutorial/pass-by-lvalue-reference/)。

<!-- after: ### C 风格变长参数 -->

`square` 只让你交一个参数。`println` 呢？刚才一个 `{}` 配一个数，两个 `{}` 配两个数，同一个函数名，怎么连参数个数也能变？以前的 C 语言是怎么做到这点的？

```cpp
#include <cstdio>

int main()
{
    std::printf("%d\n", 3);
    std::printf("%d * %d = %d\n", 3, 3, 9);
}
```

`printf` 的声明大致是 `int printf(char const *format, ...);`。这个省略号还真就是三个点，后面还有多少个参数，都是些什么类型，得靠双方事先约好。这里靠第一个参数里的 `%d` 一个个通知他去取 `int`。

来，自己定个更偷懒的规矩。咱们只加 `int`，第一个参数报个数就行了。

```cpp
#include <cstdarg>

int sum(int n, ...)
{
    va_list args;
    va_start(args, n);
    int s = 0;
    for (int i = 0; i < n; ++i) {
        s += va_arg(args, int);
    }
    va_end(args);
    return s;
}
```

`va_start` 准备开始取，`va_arg` 按指定类型取出下一项并向后走，最后 `va_end` 收工。`sum(3, 1, 2, 3)` 是 6。故意谎报军情，写成 `sum(2, 1, 2, 3)`，只取两次，结果是 3。谎报得多了呢？`sum(4, 1, 2, 3)` 会去取根本没传的第四项，未定义行为，不要运行！

`sum(2, 1, 2.5f)` 一样危险，经过省略号时 `float` 还会提升成 `double`，我们却执意按 `int` 去取。编译器可能认得 `printf` 帮你检查格式串，自己发明一个 `sum` 他上哪儿猜规矩去。要加的都是整数，用上一章的数组交给函数，连数人头都省了。要是想像 `println` 那样连每一项的类型都带过去，现代 C++ 另有**变参模板**。

<!-- after: ## 模板函数 -->

欠人家的 2.25 还没还。有人说，再写一个函数！

```cpp
int square(int x) { return x * x; }
double square(double x) { return x * x; }
```

好。两个函数可以同名，参数表不同就行，这叫**重载**。`square(3)` 选第一个，`square(1.5)` 选第二个。单单返回类型不同可不行，否则 `square(3);` 这种没人接返回值的调用该选谁？

我又想算 `long long` 的平方了。每种数都请我手抄一份 `return x * x;`，明天要改成立方还得挨个乘一次。我出个主意，两份旧函数都删掉，告诉编译器怎么抄。

```cpp
template <class T>
T square(T x)
{
    return x * x;
}
```

`T` 是这份模板中的类型参数。`class` 在这里也可以写成 `typename`，并没有规定 `T` 非得是个类。看到 `square(3)`，从实参推出 `T` 为 `int`，把两处 `T` 都换成 `int` 看，正好第一份。看到 `square(1.5)` 又推出 `double`，得第二份。按模板产生具体函数叫做**实例化**。`square(4)` 呢？刚才已经有 `int` 版了，4 和 3 虽然不相等，类型却一样，用同一份就行。

> {{ icon.tip }} 你也可以故意钦定 `square<int>(1.5)`，老毛病立刻复发，得到 1。写上尖括号，有时恰恰是为了制止自动推导。

难道什么类型都能平方？`square(std::string{"hi"})` 倒是能推导出 `T`，可惜实例化到 `x * x` 那一行，两个字符串之间没有乘法，编译出错。模板能帮你抄代码，没答应帮你发明乘法。

C++20 还可以再短一点。

```cpp
auto square(auto x) { return x * x; }
```

后一个 `auto` 免去了手写模板参数，前一个 `auto` 让编译器从 `return` 后面的表达式推导返回类型。前面两次调用结果一样，但两种写法还真有区别。在常见的 16 位 `short`、32 位 `int` 的机器上，拿两个 `short` 做乘法会先提升到 `int`，上一版说好返回 `T`，还得转回 `short`。这一版干脆把乘法算出来的 `int` 交出去。下一章再好好研究这位 `auto` 同学。

<!-- after: ## main 函数的参数 -->

写了半天给别人用的函数，这次轮到别人给 `main` 传参了。下面的程序请编成 `sq.exe`。用 GCC 可以在案例的源码目录敲 `g++ -std=c++20 main.cpp -o sq.exe`。

<!-- lab: 42_functions -->

先只敲 `.\sq.exe`，印出 `49 2.25`。然后试试下面两次调用。

```powershell
.\sq.exe 7 8
.\sq.exe "7 8"
```

前面那行平方照旧。第一次多印了一行 `7`，第二次多印了一行 `7 8`。引号怎么还管到我们的 C++ 代码里来了？

先看签名 `int main(int argc, char* argv[])`。`argc` 是字符串的个数，`argv` 让你按下标取出一个个 C 风格字符串。这里 `char*` 指向字符串开头的字符，后面一直读到结束标记 `'\0'` 为止。在常见的命令行环境里，`argv[0]` 留给程序名。第一回有三个字符串，第二回引号把两个数和中间的空格圈成了一项，只有两个字符串。我们的程序只在 `argc > 1` 时打印 `argv[1]`，所以看见的内容不同。这个检查不能省，`argv[argc]` 已经是空指针。

想让他算命令行上那个 7 的平方？把 `std::cout << argv[1]` 天真地改成 `std::cout << square(argv[1])` 又会编译出错。这次 `T` 推导成了 `char*`，两根指针也不能相乘。回到[上一章](variable_types.md)末尾，用 `from_chars` 先把字读成数，再让 `square` 开工。

```cpp
// 文件开头另加 <charconv>、<string_view> 和 <system_error>
// 把原来 main 中的 if 整段替换掉
if (argc > 1) {
    std::string_view text = argv[1];
    int x{};
    auto end = text.data() + text.size();
    auto [p, ec] = std::from_chars(text.data(), end, x);
    if (ec != std::errc{} || p != end || x < -100 || x > 100) {
        std::cerr << "expected an integer from -100 to 100\n";
        return 1;
    }
    std::cout << square(x) << '\n';
}
```

这次给 `7` 就真多印一个 49，给 `"7 8"` 读到空格就停了，`p != end`，报告错误并返回 1。这里把范围定得很小是我偷懒，保证平方在 `int` 里装得下。能把原数读进一个整数，可没有保证它的平方还装得下哦。

> {{ icon.story }} 课外可以看 Alex 的[命令行参数](https://www.learncpp.com/cpp-tutorial/command-line-arguments/)，他把同一个程序连续处理许多张图片的需求也提了出来。
