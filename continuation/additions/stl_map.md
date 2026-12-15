<!-- end: ### 小学生来的顺序已经有序的情况 -->

来，老师站好，三位同学分别高 130、132、135 厘米，就按这个次序来。现在要把 135 插到 132 **后面**，还是插到 `end()` **前面**？

> {{ icon.fun }} 什么毛病，这两个位置有区别吗？

位置没区别，递给 `insert` 的迭代器有区别。查一下[关联容器带提示插入的复杂度约定](https://eel.is/c++draft/associative.reqmts)，保证摊还常数的条件写的是，恰好插在提示位置的**紧前面**。递增时写成下面这样就对上了。

```cpp
std::map<int, int> tab;
for (int h : {130, 132, 135})
    tab.insert(tab.end(), {h, 1});
```

上面那种记住上一次位置的写法，换成 135、132、130 依次到场才刚刚好。递增时有的实现也会顺手看看提示的后一个位置，可能照样很快。错给提示，容器也不会把 135 塞到 130 前面，他自己再找就是了。至于具体从哪里开始比、总共比几次，前面老师排队的故事不能替标准库打包票。

如果接着又来一个 132 呢？`map` 说班上已经有这个身高，不收了！真要给班上排队得用 `multimap`，或者把学号也编进键里。要是只想统计每个身高来了几位，反倒轮到前面那句 `++tab[h]` 大显身手了。

<!-- after: ### map 和 function 结合使用 -->

还记得前面 `multimap` 发小红花的例子吗？班主任要给及格的发一轮，数学老师说等一等，他还想单独表扬一下优秀的。那就让两位老师自己报项目名吧。

```cpp
struct Student {
    std::string name;
    int score;
};

using Rule = std::function<bool(Student const &)>;
std::map<std::string, Rule> rules{
    {"pass", [](Student const &s) { return s.score >= 60; }},
    {"excellent", [](Student const &s) { return s.score >= 90; }},
};
```

```cpp
Student ming{"Ming", 60};
std::cout << rules["pass"](ming) << '\n';      // 1
std::cout << rules["excellent"](ming) << '\n'; // 0
```

第一对中括号取出函数对象，后一对小括号才调用。现在保留刚才那两句，在 `main` 里接着写。故意少打一个 s，这回得把调用也放进 `try` 里面。

```cpp
try {
    rules["pas"](ming);
} catch (std::bad_function_call const &) {
    std::cout << rules.size() << '\n';    // 3
}
```

`[]` 尽职尽责地发明了第三条校规。可惜默认构造出来的 `std::function` 肚子里什么也没有，你马上又叫他执行。空函数抛异常，**前面已经完成的插入并不会因此撤销**。在老师上台之前改掉这个毛病。

```cpp
auto reward = [&](std::string const &name, Student const &s) {
    auto it = rules.find(name);
    if (it == rules.end() || !it->second) {
        std::cout << "unknown rule\n";
        return;
    }
    if (it->second(s))
        std::cout << "flower for " << s.name << '\n';
};
```

```cpp
reward("pass", ming);       // flower for Ming
reward("excellent", ming);  // 没有输出
reward("pas", ming);        // unknown rule
```

想想看，这个 `"pas"` 到底找到了没有？

要是刚才故意拼错的那段 `try` 还留着，找到了！`it != rules.end()`，可是 `it->second` 是那个空函数，第二道检查拦住了它。把整段 `try`、`catch` 删掉再运行，表里压根没有 `"pas"`，第一道检查就拦住了它。`||` 左边既然已经成立，右边也就不会去碰那个不能解引用的 `end()`。两回都印 `unknown rule`。“评选项目有问题”和“某项评选没通过”是两码事，别让小明背老师拼写错误的锅。

同样装着函数对象，下面的 `vector` 从头到尾挨个叫，得到两条广播。今天换成 `map`，才可以凭老师交来的名字单点一位。要是名单从来都得全跑一遍，这个名字也没人查，我就懒得建这棵树了。

<!-- lab: 20_erasure -->

<!-- after: ### map 和 variant 结合使用 -->

又有位老师想做张可选栏目成绩单，用户点“姓名”就给姓名，点“成绩”就给成绩。先拿一行数据试试。

```cpp
using Field = std::variant<int, std::string>;
std::map<std::string, Field> row{
    {"name", ming.name},
    {"score", ming.score},
};
```

有人问，为什么不干脆一律存字符串？你把 9 分和 100 分都转成字符串，跑一下 `std::string{"9"} > "100"`，9 分的同学就可以上台领奖了。

```cpp
for (auto const &[key, value] : row) {
    std::cout << key << '=';
    std::visit([](auto const &v) { std::cout << v << '\n'; }, value);
}
```

输出 `name=Ming`、`score=60`。两种类型都可以打印。若是要给某个字段**加一分**，就别请两种类型一起上了。

```cpp
if (auto p = std::get_if<int>(&row.at("score")))
    ++*p;
```

`at` 查名字，找不到就抛 `std::out_of_range`。`get_if` 再查这一格实际装了什么，类型不对就给空指针。两个检查通过，表中变成 61。现在去问 `ming.score`，怎么还是 60？

建表时抄的是他的成绩！每来一个人建一张表，每改一次分两边还得同步。我宁愿只建一张表，记住“去哪个成员读”，留给后面两节解决。

<!-- after: ### map 和 string_view 结合使用透明查找案例 -->

有位同学嫌菜单点起来麻烦，直接在输入框里写了一句 `score>=60`。我们打算取出开头的 `score` 去查表。

```cpp
std::string query = "score>=60";
std::string_view key{query.data(), 5};
std::cout << key << '\n';        // score
std::cout << key.data() << '\n'; // score>=60
```

哎，`key.data()` 是个地址，按 C 字符串打印时会一直读到 `'\0'`。这里那个结束标记恰好在 60 后面，根本没有在第 5 个字符后面给你专门插一个。碰上别的视图，后面还未必有能合法读到的结束标记。

保留上节的 `Field` 和 `ming`，把原来定义 `row`、加分的那几句一起换掉。这次只查分。

```cpp
std::map<std::string, Field, std::less<>> row{
    {"name", ming.name}, {"score", ming.score}
};
if (auto it = row.find(key); it != row.end())
    std::cout << std::get<int>(it->second);
```

查到了 60。`std::less<>` 允许这里用两种类型比较，`find` 可以直接借那五个字符查。把 `std::less<>` 去掉再编，默认的 `std::less<std::string>` 就不提供这条查找路径了。非要用默认比较器也成，把查找写成 `row.find(std::string(key))`，每问一次都先造个字符串。可参看 [Bartłomiej Filipek 的异构查找实验](https://www.cppstories.com/2021/heterogeneous-access-cpp20/)。

那干脆让键也变成 `string_view`？下面这个计数程序确实这么干了。不过那里几个名字都是字符串字面量，整个程序运行期间都活着。若是借输入框里的字符建表，用户把 `score` 改成 `grade`，连已经在树里排好队的键也可能跟着变，或是整段内存都失效了。查询时借一下和长期存在表里，该分开考虑。

<!-- lab: 11_lookup -->

<!-- end: ### 全局句柄表实现仿 C 语言 API -->

刚才那个 `Student` 连移动也不准许了，又要给 C 程序用。别急着给 C 程序员补习 C++，给他一个学号就行。入学时交给他，查分和退学时再拿回来。

下面是一个单线程的小实验，`0` 保留作失败。C++ 文件里用 `extern "C"` 声明接口，配套给 C 的头文件稍后再看。

```cpp
#include <map>

struct Student {
    int score;
    explicit Student(int n) : score(n) {}
    Student(Student &&) = delete;
};

namespace {
    std::map<unsigned, Student> school;
    unsigned nextId = 1;
}

extern "C" unsigned enter(int score) noexcept
{
    if (score < 0 || score > 100 || nextId == 0)
        return 0;
    try {
        auto id = nextId;
        if (!school.try_emplace(id, score).second)
            return 0;
        ++nextId;
        return id;
    } catch (...) {
        return 0;
    }
}

extern "C" int lookup(unsigned id, int *out) noexcept
{
    if (!out)
        return 1;
    auto it = school.find(id);
    if (it == school.end())
        return 1;
    *out = it->second.score;
    return 0;
}

extern "C" int leave(unsigned id) noexcept
{
    return school.erase(id) == 1 ? 0 : 1;
}
```

`try_emplace(id, score)` 把构造参数直接递进去，在节点里造学生，免去了先在外面造一个再往里搬。分配失败不让 C++ 异常跑出这个 C 接口。这里用的整数键、默认比较和这个极简单的学生类，查找、删除也不必执行用户写的可抛出操作。

```cpp
unsigned id = enter(60);
int n = -1;
std::cout << lookup(id, &n) << ' ' << n << '\n';  // 0 60
leave(id);
std::cout << lookup(id, &n) << ' ' << n << '\n';  // 1 60
```

都退学了怎么还查得到 60？第二次压根没给 `n` 写东西，你印的是上一次留下来的值。调用者得先查返回码，确认成功再用输出参数，还得保证传进来的是可写的有效地址。

`nextId` 为什么不干脆用 `school.size() + 1`？让 1 号和 2 号入学，再让 1 号退学，下一位还是 2 号，跟在读同学撞了。就算因为退学的恰好是 2 号而没撞上，拿着旧学号的人又能读到新同学的分数了。这里故意不重复发号，无符号数用尽绕回 0 就拒绝入学。

下面那份跨语言案例把 C 头文件、实现和 C++ 调用者分开了。留意头文件里 `__cplusplus` 保护着哪几行，再看失败时留下来的 550。钱和成绩都有这个毛病。

<!-- lab: 40_abi -->

<!-- after: ### 全局注册表实现动态反射 -->

现在来还“每改一次分都得更新两份”的债。`Student` 改回带姓名和成绩的版本。

```cpp
using Getter = std::function<Field(Student const &)>;
const std::map<std::string, Getter, std::less<>> fields{
    {"name", [](Student const &s) { return s.name; }},
    {"score", [](Student const &s) { return s.score; }},
};
```

让小明再经历一次查卷加分。

```cpp
ming.score = 59;
auto old = fields.at("score")(ming);
ming.score = 60;
auto now = fields.at("score")(ming);
```

读一遍 `fields.at("score")(ming)`。先从所有学生共用的表里找出一条“取成绩”的办法，再把眼前这个学生交给他。第二次问就能取到 60。原先领回家的那份 `old` 仍然装着 59，要当前值就得**再问一次**。现在班上有一千人，表里仍然只有两项。

能不能让用户打个 `"age"` 就把年龄也打印出来？光在类里新加个 `age` 还不行，得再把取年龄的函数登记到表里。这种按名字运行时查询成员的本领，是咱们手工登记出来的。只登记允许对外查询的字段，反而省心。

<!-- before: #### 智能指针帮你避免移动 -->

> {{ icon.tip }} 等等，刚才那三句 `insert` 少打了两只花括号。给 `map` 插入的是**一项**，得把键和值包在一起，例如 `m.insert({"资源1号", std::make_unique<RAII>(1)});`。想把两件东西分开传，就用 `m.emplace("资源1号", std::make_unique<RAII>(1));`。这里搬进去的是智能指针，托它保管的 `RAII` 本人可一步也没挪。

<!-- after: ### 带缓存的编译函数 -->

把刚才那句 `score>=60` 真做出来。这个小语言只接受 `score>=` 后跟 0 到 100 的十进制整数。所谓“编译”，就是检查一次文字，把门槛读成整数，再生成一个以后拿到学生就能执行的函数。

```cpp
return [n](Student const &s) { return s.score >= n; };
```

第一位同学上台，编译。第二位同学上台，又编译。来一千位，光是把同一个 60 从文字翻译成整数就干了一千回。怎么办？

```cpp
cache.try_emplace(source, compile(source));
```

这是专门留给认真读过前面 `try_emplace` 一节的同学的一道陷阱题。假定这里 `source` 是 `std::string`。已经有这个键，保证不会再往里面造一个函数对象。那 `compile` 究竟调没调？

**进 `try_emplace` 的门以前，参数就得先准备好。** 下面的程序已经在 `compile` 开头加了打印。先原样跑一次，再到 `match` 里面，把 `auto it = cache.find(source);` 和紧跟着的 `if` 整段换成 `auto it = cache.try_emplace(std::string(source), compile(source)).first;`，数数 `compile score>=60` 印了几遍。

<!-- lab: 63_registry -->

原版第一行光秃秃的 `59` 是 `fields` 查出来的分数，缓存还没出场。往下看，`compile score>=60` 这一整行只出现了一遍。第一次小明 59，得 0。查完卷变 60，还是原来那条规则，得 1。缓存的是规则，缓存判定结果可就害苦他了。最后那条 `score>=60?` 的数字部分倒读出来了，可惜 `from_chars` 停在问号前面。是 `compile` 发现 `p != end`，主动抛了 `std::invalid_argument`。还没走到插入那句，所以最后印 `rules 1`。换成那句看似更短的写法，两次查合法规则都会先调用 `compile`。第二次造出来的函数连用都没用上，`try_emplace` 一看表里已经有了，仍旧把老的那份交给你。两版末尾都是 `rules 1`，光数表里有几项可抓不住这次白忙活。

再问一句，如果以后允许写 `score>=及格线`，而及格线由各科老师另行指定，拿字符串做键还够吗？有人把 60 固化进了闭包，有人规定体育只要 50，把两门课算成同一条规则就错了。要么连当时采用的门槛一起放进键，要么把门槛留到调用时再传进去。

<!-- end: ## 问题：多线程安全 -->

一接到多线程需求，有人立刻给 `lookup` 修了一把锁。

```cpp
auto findStudent(unsigned id)
{
    std::lock_guard guard(mutex);
    return school.find(id);
}
```

这位同学请留步。你拿着锁找到了人，函数返回，锁开了。此时另一位老师替他办理了退学，`school.erase(id)`。你回到外面才拿着刚才那个迭代器读分数。就算退学时也老老实实拿了同一把锁，两边也完全没同时操作，迭代器还是失效了。

```cpp
std::optional<int> scoreOf(unsigned id)
{
    std::lock_guard guard(mutex);
    auto it = school.find(id);
    if (it == school.end())
        return std::nullopt;
    return it->second.score;
}
```

同一把锁得从查找管到**把成绩抄出来**。`enter` 的发号、插入，`leave` 的删除，改成绩以及别的访问也要一起遵守这个约定。释放锁以后人家退学，你这张纸条上仍然是抄的时候那份成绩。要的是“他此刻一定还在校并且我要给他加一分”，又得把检查和修改合成一个锁内的操作。

有同学问，两位老师同时拿只读的 `fields` 调 `find` 也得排队？没人在改表，比较器也没有共享着可写状态，查找可以同时做。查到了 `Getter` 去读同一个学生的成绩，另有人在改那份成绩，就又是学生自己的事了。尤其别拿 `school[id]` 当成只读查询，它会尝试补一位新同学，这里的 `Student` 连默认构造函数都没有，编译器先不答应。[标准的容器数据竞争条款](https://eel.is/c++draft/container.requirements.dataraces)还特别把关联容器的 `operator[]` 排除在那组视为只读的操作之外。
