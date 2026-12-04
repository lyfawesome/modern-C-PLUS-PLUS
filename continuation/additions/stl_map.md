<!-- after: ### 小学生来的顺序已经有序的情况 -->

先试一个足够老实的输入，键严格递增。每次直接往当前队尾插。

```cpp
for (int height : heights) {
    students.insert(students.end(), {height, 1});
}
```

`end()` 是队尾后面，正确落点恰好在提示位置**之前**。标准保证这种情况插入是摊还常数。拿上一次刚插入的同学当提示，碰上递增输入，新来的反倒要排到这位同学**后面**。有的库会顺手看后面一位，做得一样快。你要引用标准的规定，就得把那个「之前」看仔细，免得出题的人还比编译器宽松。[关联容器的复杂度要求](https://eel.is/c++draft/associative.reqmts)

<!-- after: ### map 和 function 结合使用 -->

做一张命令表，`"double"` 对应一个能接整数、还整数的函数。统一用 `std::function<int(int)>` 装，无论是普通函数还是带捕获的 lambda。想试试不存在的命令？千万忍住别写下面这句。

```cpp
commands["doube"](5);
```

两个错误连成一条语句。前半边把拼错的命令插进表，后半边立刻调用新建的空 `std::function`，于是抛出 `std::bad_function_call`。老实写 `find`，确认存在再调用 `it->second(5)`。

<!-- lab: 20_erasure -->

<!-- after: ### map 和 variant 结合使用 -->

配置的值有时是 `3`，有时是 `"oak"`。为了塞进同一张表，就把整数转成文本，再让取配置的人转一次？下面用 `std::variant<int, std::string>` 明确列出两个类型。取出 `config.at("retries")` 后可以用 `std::get_if<int>(&value)` 检查是不是整数。要对两种类型都做事，交给 `std::visit`，添新类型时编译器还会追问你有没有处理它。

<!-- lab: 20_variant -->

<!-- after: ### map 和 string_view 结合使用透明查找案例 -->

键继续用 `std::string`，表自己持有内容。来查询的那一位给个 `string_view` 就行。运行下面的程序，再把 `std::less<>` 从模板参数里删了重编。默认比较器只收 `std::string`，这时候 `find(query)` 就不肯接你的 `std::string_view`。查个已有的名字，何苦先抄一份新的？

```cpp
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <string_view>
#include <variant>

int main()
{
    std::map<int, int> students;
    for (int height : {130, 132, 135}) {
        students.insert(students.end(), {height, 1});
    }
    std::cout << "tallest=" << students.rbegin()->first << '\n';

    std::map<std::string, std::function<int(int)>> commands{
        {"double", [](int n) { return 2 * n; }}
    };
    try {
        commands["doube"](5);
    } catch (const std::bad_function_call&) {
        std::cout << "empty command, keys=" << commands.size() << '\n';
    }

    using Setting = std::variant<int, std::string>;
    std::map<std::string, Setting, std::less<>> config{
        {"retries", 3}, {"host", std::string{"oak"}}
    };
    const std::string_view query = "retries";
    if (const auto it = config.find(query); it != config.end()) {
        if (const auto* retries = std::get_if<int>(&it->second)) {
            std::cout << query << '=' << *retries << '\n';
        }
    }
}
```

用 `g++ -std=c++17 table.cpp -o table` 编译运行，三行分别是 `tallest=135`、`empty command, keys=2` 和 `retries=3`。下面另一个计数程序直接用 `string_view` 作键。那里的站名全是字符串字面量，整个程序运行期间都活着。接到用户给的临时字符串再这么存，表就可能只剩一组已经过期的地址。

<!-- lab: 11_lookup -->

<!-- after: ### 全局句柄表实现仿 C 语言 API -->

C 程序拿到一个号码，C++ 这边需要找回对应的学生。可以用 `map<int, unique_ptr<Student>>`。创建时从库里发号，map 持有对象，关闭时删除。不要发完 7、关闭 7、再把 7 原样发给下一位，上一位存下来的旧号码会凭空复活。要允许复用位置，句柄得同时带着一个更新过的版本，查到了位置再检查版本。

下面的 C 接口实验缩小了一步，只计算票价。合法时通过 `int* result` 交出 550，不合法时返回 1，输出的位置仍保留上一次的 550。如果你只读输出参数而不看返回码，恭喜你已经把上一次成功算出来的钱收了第二遍。

<!-- lab: 40_abi -->

<!-- after: ### 全局注册表实现动态反射 -->

再把查找的结果换成创建函数。注册时把 `"student"` 和一个创建 `Student` 的函数放进表，使用时接到字符串再 `find`，找到才创建。类里添了个字段，运行时的那张表可不会自己从 C++ 源码里把字段抄过来。需要查哪些名字，注册时就得明确登记。只想创建对象的话，写到工厂这一步已经够了。

<!-- after: ### 带缓存的编译函数 -->

如果拿文件名当缓存键，`main.cpp` 包含的 `settings.hpp` 从 7 改成 8，`main.cpp` 路径完全没变。照这个设计一查表，拿到的还是印 7 的结果。缓存就这么成功地帮你省略了修 bug 后的第一次编译。

要重用结果，键得能区分实际输入，比如源文件和依赖内容、编译器及其选项。编译失败也不该留下一个能被当成成功结果读取的条目。[Bazel 的 action cache](https://bazel.build/remote/caching)

<!-- after: ## 问题：多线程安全 -->

一个线程 `find` 到学生，另一线程删了这个学生。第一个线程再读成绩就太晚了。从找名字到读完所需的数据，整段都要受同一把锁保护。只在 `find` 那一行上锁，查到了一个被删掉的位置依然没法用。

下面的例子用队列说明同一件事。工作线程持锁查队首、取值、移除，把 4 和 7 各自抄到普通整数里，然后解锁做加法。它不需要带着队首的引用跑出去，这样就不会拿着一个已被移除的元素继续算。主线程 `join` 回来之后才能安全读取总数。

<!-- lab: 24_queue -->

[容器的数据竞争规则](https://eel.is/c++draft/container.requirements.dataraces)
