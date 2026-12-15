<!-- after: ### 贴士 1.4 -->

对于你自己的 C++ 函数，就没必要再提供一个光秃秃的指针，外加一个来历不明的长度了。

譬如上面那个 `find_max`，先约好给它一个起点和一个非零的元素个数。来，请帮忙找一下中间三个数的最大值。头尾两个数是额外的信息，不归它管。

```cpp
// 放在 main 前，包含 <algorithm> 和 <cstddef>
int find_max(int const* p, std::size_t n) {
    return *std::max_element(p, p + n);
}

// 以下放在 main 里，另需 <vector>
std::vector<int> mem{99, 7, 2, 9, 88};
auto max = find_max(mem.data() + 1, mem.size() - 1);
```

`mem.data() + 1` 指着 7。`mem.size() - 1` 是 4，从 7 数四个，7、2、9、88。恭喜，连末尾那位也算上了，最大值是 88。还真没越界，内存检查工具也挑不出毛病。头一个跳过了，末尾那个呢？

你说补一个 `- 1` 不就完了？好。再请你把刚才那一段原封不动地发给求和函数、打印函数、排序函数。我的天，每调一个函数，都得给他重新解释一遍从哪儿开始、到哪儿结束。干脆给这一段本身取个名字吧。

```cpp
auto body = std::span{mem}.subspan(1, 3);
```

`<span>` 是 C++20 的头文件。`std::span{mem}` 表示整段，`subspan(1, 3)` 从下标 1 开始，取 **3 个**，第二个参数别写成结束下标。现在 `body.data()` 指着 7，`body.size()` 等于 3。写成 `body[0] = 12;`，去查 `mem[1]`，居然也成了 12！并没有把那三个数拷贝一遍。

```cpp
std::optional<int> find_max(std::span<int const> a)
{
    if (a.empty())
        return std::nullopt;
    return *std::max_element(a.begin(), a.end());
}
```

把 `main` 前面的函数换成这个新版，删掉原来传两个参数的调用，留下 `mem` 和 `body`。`find_max(body).value()` 取出最大值，没改分以前是 9，改过以后是 12。怎么又多出来个 `optional`？我问你，`body.first(0)` 只取开头 **0 个**元素，最大的是几？返回 0 吧，人家真给你一段全是负数的怎么办。这里空段就没结果，否则 `max_element` 找到最大元素的位置，`*` 把那个位置上的整数取出来，按值交还。

`int const` 说明不许 `find_max` 经此修改这些整数。写成 `std::span<int> const` 就闹笑话了，那只是说这一张写着地址和长度的纸条不许改，纸条上指定的整数照样可以改！

<!-- lab: 63_subspan -->

打开源码看一眼，我又偷偷把 `vector` 换成了 `array`，`find_max` 一个字没动。末尾那次只问 `.has_value()`，印出 0，意思是没找到最大值。你若坚持对这个空结果调用 `.value()`，就会抛出 `std::bad_optional_access`。

再打开下面的 `12_views`。这回 `values` 只有 7、2、9，`all.subspan(1)` 没写第二个参数，跳过 7 一直取到末尾，`sum` 算出 11。把这一句里的 `all.subspan(1)` 改成 `all`，才是刚才那三个数的和 18。

<!-- lab: 12_views -->

> {{ icon.warn }} `span` 不会替你检查约定的数据格式。只有一个元素就要取中间三个，`subspan` 自己的前提条件已经不成立了。要去掉任意长度数据的首尾，先检查 `mem.size() >= 2`，再用 `subspan(1, mem.size() - 2)`。原容器已经销毁，或者扩容把那段存储搬走了，原来的 `span` 也得作废。

标准库还没上 C++20 的项目，可以看看微软的 [`gsl::span`](https://github.com/microsoft/GSL) 和 Glen Fernandes 实现的 [`boost::span`](https://www.boost.org/doc/libs/latest/libs/core/doc/html/core/span.html)，后者用 `<boost/core/span.hpp>`。微软这个实现要求边界检查，别由此推论 C++20 的 `std::span` 下标越界也会替你报错。

### 缓冲区有 1024 个字节，读回来的也有 1024 个？

假设文件里只有三个字节 `ABC`。先暂且不用系统调用，把上面那段改成标准 C 的 `fread`。`file` 是已经检查过、用二进制模式打开的有效文件指针。

```cpp
std::vector<char> mem(1024);
auto n = std::fread(mem.data(), 1, mem.size(), file);
if (std::ferror(file))
    throw std::runtime_error("read failed");
auto text = std::span{mem}.first(n);
```

`mem.size()` 是 1024，`text.size()` 却是 3。我们每次要求读一个字节大小的元素，`fread` 返回实际读到的完整元素个数。要是只关心这一次读到的内容，也可以直接 `mem.resize(n);`。下一轮还想往 1024 个位置里写，就得先把大小恢复回去。

> {{ icon.detail }} 上文 `read` 若按 POSIX 系统调用来试，第一项是文件描述符，通常 0 才是标准输入，1 是标准输出。返回值还可能是负数，先判错再当长度用。两种接口别把错误处理也照搬了。

“那既然我要自己往里写，把第一句换成空 `vector` 再 `reserve(1024)`，能不能省掉初始化？”

这时 `mem.size()` 是 **0**。原样交给 `fread`，他很听话地去读零个字节。自己把参数硬改成 1024 也不行，预留容量没让这 1024 个位置成为你有权当作容器元素写入的范围。

<!-- lab: 11_sequence -->

这里预留三个位置，塞进去两个数，`size()` 才变成 2。后面又故意多要一个超过原容量的位置，逼他重新分配。提前抄出来的整数 17 还在，假如当初记住的是 `front()` 的引用，就再也不能拿来用了。刚才的 `span` 也一样。

<!-- end: ### 贴士 2.1 -->

### 同学，你到底要谁持久存在？

再听一遍这位同学的原话，“如果要返回或存起来的话根本用不了”。光是为了把一个东西返回，就得去堆上分配吗？

```cpp
#include <iostream>

struct Foo {
    int age;
};

Foo hello()
{
    return Foo{42};
}

int main()
{
    Foo a = hello();
    std::cout << a.age << '\n';
}
```

函数都退出了，还能印 42。要是你怀疑中途有人偷偷把 `Foo` 拷贝出来了，给 `Foo` 添三行，再用 C++17 或更新的标准编译。

```cpp
explicit Foo(int n) : age(n) {}
Foo(Foo const &) = delete;
Foo(Foo &&) = delete;
```

还是 42。两条搬运的路都给堵死了，怎么出来的？这里 `return Foo{42};` 直接构造调用者要的那个 `a`，中间根本没有另一位 `Foo` 等着搬走。写成 `Foo &hello()`，里面造一个局部 `Foo` 再把引用交出去，才真是出门就找不到人了。

换个要求，`Foo` 造出来以后地址不能变，今天归甲负责，明天归乙负责。乙接手以后，甲就不应该再有一份。现在我倒愿意要一个**不许拷贝**的指针了。保留刚添的三行，加上 `<memory>` 和 `<utility>`，把 `main` 里面换成下面几句。

```cpp
auto a = std::make_unique<Foo>(42);
auto old_address = a.get();
auto b = std::move(a);
std::cout << (a == nullptr) << ' ' << (b.get() == old_address) << '\n';
```

留神，交给 `make_unique` 的是构造参数 42。要是写 `make_unique<Foo>(Foo{42})`，你先在外面造好一个 `Foo`，又叫它往里面搬，这才真要撞上刚删掉的移动构造函数。

印出 `1 1`。`get()` 只让你看一眼地址，`old_address` 记下它。现在 `a` 空了，`b` 里的地址还跟原来一样。刚才连移动构造函数都删掉的 `Foo`，换了主人，没换住处。下面的例子里，`show(*issued)` 借来看一眼，`archive` 才是真正来接班的。

<!-- lab: 09_ownership -->

再看下半段。`board` 和 `kiosk` 都说“只要我还在，这个对象就不能死”。这时候确实该用 `shared_ptr`。去掉 `auto kiosk = board;` 和对应的 `kiosk.reset();`，原先那行 `seat=9` 就不印了。因为 `board.reset()` 以后只剩 `monitor`，而 `weak_ptr` 的 `lock()` 只能趁对象还活着时取得一份所有权，没本事起死回生。

> {{ icon.story }} [C++ Core Guidelines 的 R.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rr-unique)主张先考虑独占。跟前面为初学者选的学习顺序放在一起看挺有意思，学会了两种以后，光凭“我要持久存在”这句话，其实连要不要用指针都还定不下来。

<!-- end: ### 提前释放 -->

> {{ icon.warn }} 等一下，刚才 `11_sequence` 的最后一行明明印的是 `empty=1 capacity_kept=1`。你用 `clear()` 把房客全请出去了，房子还租着呢！`size()` 变成 0，原来预留的 `capacity()` 还在。写成 `v = {}` 也别指望一定能交还那块存储。要是一会儿还打算装同样多的东西，留着反倒正合适。

<!-- append -->

> {{ icon.tip }} 给上面的 `Foo` 对一下参数。既然只声明了 `Foo(int age)`，`<memory>` 里的调用应当写成 `std::construct_at(reinterpret_cast<Foo *>(buffer), 42)`，多出来那个 `"hello"` 会让编译器去找不存在的双参数构造函数。`destroy_at` 负责析构，`buffer` 的存储由外面的作用域管。要是这两句之间会抛异常，又得设法保证有人收拾。

如果你只是想“先留个空位，过一会儿条件满足了再造一个 `Foo`”，试试 `<optional>`。

```cpp
std::optional<Foo> slot;
slot.emplace(42);
slot.reset();
```

第一句还没有 `Foo`，第二句直接在 `slot` 里构造，最后一句就地销毁。哪怕 `Foo` 不让移动，这三句也能用。`reset` 忘了写，`slot` 自己析构时也会收拾里面仍然活着的对象。刚学会不用 `new`，别转头就给自己揽一份手动析构的差事。
