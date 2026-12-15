<!-- after: ### 我该如何抉择 -->

上面最后一份代码，只要打开失败就试着新建一个空文件。看着挺体贴。现在把三处 `file.txt` 一起换个名字。

```cpp
auto path = "毕业论文的唯一备份.txt";
int file = open(path);
if (file == -1) {
    create_empty_file(path);
    file = open(path);
}
```

假定这个文件确实不存在，创建和第二次打开都成功了。恭喜，成功恢复了零个字。

备份没找到，还可以去另一个目录找，实在找不到就报错。新建一个空文件这招，留给第一次启动时读配置文件用吧。单独给你一个 `open` 的函数体，你根本看不出该选哪一个。

<!-- end: ## 调用者与被调用者 -->

再在中间插一层。

```cpp
int open_backup() {
    int file = open("backup.txt");
    if (file == -1)
        file = open("file.txt");
    return file;
}
```

现在 `open_backup` 到底算调用者还是被调用者？它调用 `open`，替 `main` 挽救了第一次失败。可是万一第二次也失败了，它自己又得向 `main` 报告失败。要是第一次的 `open` 直接 `exit`，第二份文件就算端端正正摆在那儿，你也永远用不上它。

接下来约定只有找不到备份才试 `file.txt`。没权限读备份就报告没权限，免得悄悄给你看另一篇文章。这个约定上面的代码还做不到，先记着。

<!-- after: ## 提前返回是好习惯！ -->

把 `main` 里接下去的工作也写出来。仍用前面虚构的文件接口。

```cpp
int main() {
    int file = open_backup();
    if (file != -1) {
        char buf[64];
        int n = read(file, buf, sizeof buf);
        close(file);
        if (n >= 0) {
            show(buf, n);
            return 0;
        } else {
            return 3;
        }
    } else {
        return 2;
    }
}
```

`return 2` 是谁的 `else` 来着？把它挪到能看见 `open_backup` 的地方。

```cpp
int main() {
    int file = open_backup();
    if (file == -1) return 2;

    char buf[64];
    int n = read(file, buf, sizeof buf);
    close(file);
    if (n < 0) return 3;

    show(buf, n);
    return 0;
}
```

现在打开失败就不会读，读失败就不会显示。`n == 0` 也能显示，空文件是允许存在的。故意把 `close` 往下挪一行试试，读取失败的那一路就漏关了。每次提前返回都得往上翻一翻，看看还有什么没关，实在麻烦。下一章的析构函数正好能把这件事包下来。

拿真正的文件再试试。配套程序在当前目录找 `readings.txt`，一行读一个 0 到 100 的数。文件里依次是 `12`、`2x`、`-1`、`20`。你猜 `std::from_chars` 读到 `2x` 会不会报错？

```cpp
const auto* end = line.data() + line.size();
const auto [next, ec] = std::from_chars(line.data(), end, value);
```

它读出了 2，`ec` 表示成功，`next` 指着没读的 `x`。可是我们要整行都是数，所以还得查 `next != end`。下一行倒是读完了，`-1` 又不在允许的范围里。两行各给 `rejected` 加一，接着读，最后得到 `total=32 rejected=2`。

要是在 `2x` 那里也提前 `return`，后面那个 20 就没了。换个不存在的文件名当命令行参数呢？连第一行也读不了，这才从 `main` 提前返回 2。

<!-- lab: 27_files -->

<!-- after: ## 异常 -->

想保留最初的写法，打开成功就往下读，又不希望 `open` 失败时把整个进程退掉，怎么办？

```cpp
int open_or_throw(const char* path) {
    int file = open(path);
    if (file == -1) throw std::runtime_error(path);
    return file;
}

int open_backup() {
    try {
        return open_or_throw("backup.txt");
    } catch (std::runtime_error const&) {
        return open_or_throw("file.txt");
    }
}
```

第一句 `return` 的右边要先求值。第一次打开失败，`throw` 使这句 `return` 没能完成，直接转到了 `catch`。这里再抛一次会怎么样？会去外面找处理它的人。这个 `catch` 只管前面 `try` 里面发生的异常，没把自己也包在里面。

那打开以后，读到一半抛了异常，下面的 `close` 还能执行吗？不能。换成一个析构时会关闭文件的对象，例如 `std::ifstream`，才可以放心地让异常往外传。

```cpp
void inspect(int& available) {
    const Lease key{available};
    std::cout << "inside=" << available << '\n';
    throw std::runtime_error("inspection stopped");
}
```

这里把“关文件”改成一件看得见的事，借出一把钥匙，计数减一，析构时加回来。`inspect` 里连 `catch` 都没有，外层接住以后再数，钥匙已经回来了。把 `throw` 换成 `std::exit(1)` 可不会这样替你析构局部变量。

<!-- lab: 08_lifetime -->

[Alex 逐层演示异常传播和栈展开](https://www.learncpp.com/cpp-tutorial/exceptions-functions-and-stack-unwinding/)

<!-- after: ## 错误码 -->

不过，刚才抛出的异常里只有文件名，还是没交代为什么打不开。把 `-1` 改成 `throw`，并没有凭空多出一条情报。

那就给原来的函数加个出参。

```cpp
enum class Error { ok, missing, denied };
int open(const char* path, Error& error);

Error error{};
int file = open("backup.txt", error);
if (error == Error::missing)
    file = open("file.txt", error);
if (error != Error::ok)
    return 2;
```

猜猜实现 `open` 的人最容易漏写哪一句？成功时的 `error = Error::ok;`。第一份文件不存在，第二份打开成功，`file` 已经拿到了，`error` 却还在告第一份文件的状。

<!-- after: ## `std::error_code` -->

换成真正的系统错误，光是把每个平台的错误编号抄一遍就够呛了。标准库里有个专门保存错误编号和所属类别的类型。

```cpp
std::error_code ec = std::make_error_code(std::errc::permission_denied);
std::cout << ec.category().name() << ' ' << ec.value() << ' ' << ec.message();
```

最后的 `message()` 给人看，文字可能随系统语言变化。程序里判断要不要重试，怎么写？

```cpp
if (ec == std::errc::no_such_file_or_directory) {
    // 试试另一份文件
}
```

这个例子用 `make_error_code` 模拟了“没权限”，所以不会进去。右边的 `errc` 在比较时可以转成可移植的错误条件，由类别判断这个错误是否与条件等价。自己拿 `ec.value()` 和网上查来的某个整数比，可就把类别丢了。

```cpp
if (ec) { /* 有错误 */ }
```

注意这个 `if`。等会儿我们只换一个返回类型，它的意思就反过来了。[错误码和错误条件如何比较](https://eel.is/c++draft/syserr.compare)

<!-- after: ## `std::expected` -->

出参有个麻烦，`file` 和 `error` 是两份各自独立的变量，可以一个说成功，一个说失败。能不能把返回值改成“要么给你文件句柄，要么给你错误码”？

```cpp
using Result = std::expected<int, std::error_code>;

Result try_open(std::string_view path) {
    if (path == "file.txt") return 0;
    if (path == "private.txt")
        return std::unexpected{std::make_error_code(std::errc::permission_denied)};
    return std::unexpected{std::make_error_code(std::errc::no_such_file_or_directory)};
}
```

这是个假文件系统，只有 `file.txt` 能打开。为了防止有同学偷懒，特意发给他一个 **0 号句柄**。

```cpp
Result open_backup(std::string_view path) {
    auto f = try_open(path);
    if (f) return f;
    if (f.error() != std::errc::no_such_file_or_directory) return f;
    return try_open("file.txt");
}
```

`if (f)` 问的是有没有拿到句柄。`try_open("file.txt")` 返回的 `Result` 里面装着 0，条件居然为真。进了 `if (f)` 这个成功分支，才可以在里面再写 `if (*f)`，这回拿那个 0 当条件，结果才是假。可别直接把外层的判断换掉了！失败时根本没有句柄供你取，这时才能去问 `f.error()`。

`std::unexpected{...}` 又是干什么的？你把一个 `int` 交给 `Result`，它就当成成功的句柄收下。用 `unexpected` 把错误码包起来交给它，它就知道该收在失败的那一边了。

```text
file.txt -> handle 0
missing.txt -> handle 0
private.txt -> denied
```

第二行走到最后一句，第三行在倒数第二句就回去了。现在试试把倒数第二句删掉。程序照样能编，没权限读的那篇文章又被另一篇顶替了。

<!-- lab: 72_open -->

这里选 `error_code` 是为了跟系统打交道。自己写的函数完全可以另选一种错误类型。譬如读一个 1 到 50 的整数，`12x` 和 `51` 都没法用，前者该让人删掉 `x`，后者该让人改小一点。下面例子把第二个模板参数换成了自己的 `CountError`。

<!-- lab: 14_expected -->

[`std::expected` 的设计提案](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2022/p0323r12.html) · [标准库接口](https://eel.is/c++draft/expected)

<!-- append -->

> {{ icon.tip }} 上面提到的 Boost 替代方案要看具体项目提供的库。这里直接用 C++23 的 `<expected>`。别把 `boost::expected` 当成每套 Boost 都能直接包含的现成类型。
