<!-- after: ## 这个黑色的窗口是？ -->

咱们刚才写的 `return 0;`，有哪位同学在黑色窗口里看到这个 0 了？

我也没看到。再把第一节的 `compute` 请回来，干脆给他返回个大一点的数。

```cpp
int compute()
{
    return 42;
}

int main()
{
    return compute();
}
```

依然什么都没有！双击生成的 `main.exe`，有时连那个黑色窗口都没来得及看清就没了。

这次反过来。在 `main.exe` 所在的目录，先打开一个终端，譬如 Windows 的 PowerShell，叫他帮忙启动这个程序。

```powershell
.\main.exe
$LASTEXITCODE
```

这下有 42 了！不过是**第二条命令**印出来的。`.\` 表示当前目录。PowerShell 启动了我们的程序，等他退出，把退出码记在 `$LASTEXITCODE` 里。换成 Linux 上的 Bash，可以敲 `./main`，紧接着敲 `echo $?`。别在两句当中插队运行别的程序哦。

原来 `compute` 把 42 交给了 `main`，`main` 又原封不动地交了出去。自始至终没一个人负责往屏幕上写字。至于窗口，这次连运行程序之前就已经开着，程序都下班了，PowerShell 还在那里等你下一句吩咐。

> {{ icon.fun }} 有些教程让你在 `main` 末尾加个“请按任意键继续”。我明明请他干完活就回来，他非要等我批个条子才肯走。以后连着跑一百个测试，难道还要我亲自按一百次？

<!-- after: ## 打印一些信息 -->

我们再给程序分派一件工作。下面用到 C++23 的 `std::println`，请在源文件**最上面**补一句 `#include <print>`，让编译器先认识他。本书后面的短例子也常常把这样的头文件省掉。

<!-- end: ## 打印一些信息 -->

把刚才的两个程序拼起来玩玩。文件开头留着 `#include <print>`，接下来放返回 42 的 `compute`，末尾只留一个 `main`。先试这一版。

```cpp
int main()
{
    std::println("compute()");
    return 0;
}
```

打印出来的是 `compute()`。老兄，你用双引号把他保护得好好的，编译器哪敢自作主张给你算了？真要算，把他请到双引号外面来。

```cpp
int main()
{
    std::println("compute() = {}", compute());
    return 0;
}
```

这回屏幕上有了 `compute() = 42`，再查退出码，得 0。`{}` 给后面算出来的值占了一个位置。把 42 换成 43，左边的文字一动不动，右边跟着变。这正是我们往后检查程序最常用的一招。

下面两份程序都印 `Cups ready: 3`。第一份用刚学的 `println`。手头的标准库还没有 `<print>`，就跑第二份。读那一串 `<<` 时，从左往右看，先往 `std::cout` 送一段文字，再送杯子的数目，最后送一个换行符 `'\n'`。

想用第二份重做刚才的实验？先把 43 改回 42，再把上面那个 `compute` 的定义放到 `main` 前面，再把 `main` 里数杯子、印杯子数的两行一起换成这一行。先猜猜看，这次用了几个 `{}`？

```cpp
std::cout << "compute() = " << compute() << '\n';
```

一个也没用。文字送完了，紧跟着把 42 送过去就是了。

<!-- lab: 01_hello -->

<!-- lab: 01_stream -->

> {{ icon.detail }} 关于这两个窗口里常用的东西，微软写过 [PowerShell 怎样记退出码](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_automatic_variables#lastexitcode)，Alex 在 [Learn C++ 的输入输出课](https://www.learncpp.com/cpp-tutorial/introduction-to-iostream-cout-cin-and-endl/)里专门拿换行做了几次实验。
