<!-- after: ### 我该如何抉择 -->

同一个「文件不存在」，编辑器可以新建，恢复备份的人却不能给自己造一份空备份。光看 `open` 的参数和结果，库也不知道调用者是哪一个。让它报原因，由最外面的程序决定还能做什么。

<!-- after: ## 提前返回是好习惯！ -->

读文件先看打开成没成功，失败就交给调用它的人一个退出状态。下面的 `27_files` 打开失败直接返回 2，读取错误返回 3，输入超过约定限制返回 4。一行输错时只累加 `rejected`，然后继续读。谁再写一个 `if (success) { if (not_too_large) { ... } }` 把整份代码套起来，先请他数清要检查的几种失败到底该不该退出。

<!-- lab: 27_files -->

<!-- after: ## 异常 -->

实验借出唯一一把钥匙，所以打印 `inside=0`。然后 `inspect` 在函数体中抛出异常，异常往调用者传的过程中，已经构造完成的局部对象 `key` 先析构，钥匙数加回去。等外层捕获并打印异常消息，再数已经是 `after=1`。这次检查没做完，借过的东西照样归还。

把异常处理想成「遇见错误马上 `std::exit`」就错过了关键一步。直接调用 `std::exit` 会跳开当前函数的一般局部对象析构。谁负责收尾？函数能退出的几条路，都应该拿这一句再问一遍。

<!-- lab: 08_lifetime -->

<!-- after: ## 错误码 -->

`-1` 表示打开失败，这事双方约好就行。可用户追问「打不开是文件没了，还是我没权限？」你再把 `-1` 念大声一点，也不会带来新消息。给调用方一个能区分原因的结果。

<!-- after: ## `std::error_code` -->

把系统错误码拿来模拟两种打开失败。只有值能与 `std::errc::no_such_file_or_directory` 对上时，调用方才尝试创建文件。错误码的类别也参与比较，只拿一个裸整数来猜，常常猜不出这是谁的编号。

```cpp
#include <iostream>
#include <system_error>

void explain(std::error_code error)
{
    if (error == std::errc::no_such_file_or_directory) {
        std::cout << "try creating\n";
    } else {
        std::cout << "cannot open\n";
    }
}

int main()
{
    explain(std::make_error_code(std::errc::no_such_file_or_directory));
    explain(std::make_error_code(std::errc::permission_denied));
}
```

保存为 `fail_open.cpp`，执行 `g++ -std=c++20 fail_open.cpp -o fail_open` 后运行。依次打印 `try creating` 和 `cannot open`。这里模拟错误，实际系统调用仍须把它提供的类别和值传出来。

<!-- after: ## `std::expected` -->

查一个站名，查不到的时候还不给号码，`std::optional<int>` 就能表达。实验里 `platform("river").value_or(0)` 是调用方决定缺席时显示 0，站台查询函数只交了一个 `nullopt`。

<!-- lab: 14_optional -->

读人数再这么偷懒就要挨骂了。用户填 `12x`，得叫他去掉尾巴。填 `51`，得告诉他只能填到 50。C++23 可以返回 `std::expected<int, CountError>`。合法时 `return value;`，失败就构造 `std::unexpected{CountError::malformed}` 或另一种错误。调用方先检查 `if (result)`，再读 `*result` 或 `result.error()`。一份结果只持有成功值或失败原因为二者之一。

再试实验里那串极大的数字，尾巴还拖个 `x`。`from_chars` 同时发现值超出 `int`、尾巴没读完，最后却按 `malformed` 处理，因为程序先查整格格式。若你想先报告数值超范围，得改的是这两个判断的顺序。

<!-- lab: 14_expected -->

<!-- append -->

[Alex 的栈展开示例](https://www.learncpp.com/cpp-tutorial/exceptions-functions-and-stack-unwinding/) · [expected 的设计提案](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2022/p0323r12.html)
