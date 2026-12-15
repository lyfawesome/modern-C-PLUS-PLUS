<!-- end: ## 结构体传参 -->

> {{ icon.warn }} 上面两处把 `.phone` 挪到 `.age` 前面的写法，标准 C++20 会拒绝。指定初始化可以跳过成员，却不能颠倒声明次序。试试 `foo({.name = "小彭老师", .age = 24, .phone = 12345, .address = 67890});`。这次跳过了 `sex`，他拿自己的默认值 0。可见参数名写错会报错，连写乱顺序也能帮你抓出来。

<!-- end: ## 点名表扬的 STL 部分 -->

> {{ icon.tip }} 上机时把上文的三分钟写成 `3min`，`3m` 不是标准库的分钟后缀。再把 `chrono::minutes three_minutes = 180s;` 改成 `auto three_minutes = std::chrono::duration_cast<std::chrono::minutes>(180s);`。有人说 180 正好整除 60 啊，干嘛还要我显式转换？再试 `181s`，结果仍然是 3 分钟，那 1 秒就没了。两个表达式类型相同，编译器按类型判断能不能隐式转换，哪会专门替 180 破例。

<!-- end: ## RAII 封装 -->

### 真的一个犯错的机会也没有了？

趁作者不注意，往 `hello.txt` 里写四个字母 `ABCD`，不加换行。咱们先读字符，免得还要讨论机器上的 `int` 占几个字节。

```cpp
// 只沿用上文的 FileHandle、FileResult 和 file_read，放在 main 里
auto raw = std::fopen("hello.txt", "rb");
if (!raw)
    return 1;
FileHandle file(raw, std::fclose);
char arr[8]{};
auto ret = file_read(file, std::span<char>{arr});
```

这里刻意写了 `std::span<char>`。上面的 `file_read` 是个模板，直接给他裸数组，编译器没法先猜出 `std::span<T>` 的 `T`，再替你做隐式转换。

为什么没照抄上面的 `file_open`？Windows 的 `_wfopen` 连打开模式都要宽字符串，要给 `L"rb"`，不能给 `std::string` 的 `c_str()`。还有个更隐蔽的毛病，假如打开失败，把空指针和 `std::fclose` 一块交给 `shared_ptr`，即使判断指针为空就返回，析构时照样会调用删除器。`fclose(nullptr)` 可不行。先验收 `raw`，确实有文件才把关文件的差事派出去。

`fread` 每个元素读一个字节，要求八个，只拿到四个就到文件末尾了。代回刚才的返回语句看看。

```cpp
.numElements = n == 0 ? std::optional(n) : std::nullopt,
```

读到四个，`n == 0` 为假，于是返回空的 `optional`。调用者兴高采烈地一 `.value()`，抛异常了。反过来，空文件读出来的 0，倒给原原本本保留了。条件写反了！

但我不准备只翻一下这个等号。四个字节有没有读到？有。文件到底了没有？也到了。这两个事实完全可以同时成立。假如读取中途出错，已经完整读进来的那几个字节也不会凭空消失。何必逼着“读了几个”和“有没有出事”二选一？

```cpp
struct ReadResult {
    std::size_t count;
    bool eof;
    bool error;
};
```

让 `count` 老老实实装 `fread` 返回的数。`feof` 和 `ferror` 各管一个状态，后者非零表示错误指示器已置位，拿这个非零值硬转成 `std::errc` 可没法查出病因。这里约定调用者收到错误就停。若还想继续读，则要另行处理错误和流上留下的状态。

<!-- lab: 63_file_read -->

直接运行时，把工作目录切到放着 `input.txt` 的案例目录。书里的测试命令已经替你安排好了。原版输出 `read=4 eof=1 error=0`。把 `std::array<char, 8>` 改成 `std::array<char, 4>`，重新编译，看看多出来的这一行。

```text
read=4 eof=0 error=0
read=0 eof=1 error=0
```

文件明明只有四个字母，居然得读**两次**才能看到 `eof=1`。第一回四个全拿到了，何必再往后偷看文件还有没有字？第二回试图多拿一个，才知道没有了。别用 `while (!feof(file))` 预言下一次读取的成败。

这份程序有意只做读。原来 `OpenMode` 那里也埋了个雷，没指定数值的前三项依次为 0、1、2，结果 `Read | Write` 等于 `0 | 1`，跟 `Write` 完全撞车。况且 `"w+"` 会截断已有文件。要是选项只允许几种固定组合，我宁愿直接列出 `ReadExisting`、`UpdateExisting`、`CreateOrTruncate` 等意图，各自映射到 `"r"`、`"r+"`、`"w"`。千万别拿重要文件去试前面那张表。

<!-- after: ## Mutex 封装 -->

刚才的 `FILE` 已经封装好了。两个线程同时读同一个文件，每个线程都说我要一条记录，一条记录由两行组成。于是有人写了个类，每次读一行之前加锁。

```cpp
std::string readLine()
{
    std::lock_guard lock(mutex);
    return readLineUnlocked();
}
```

文件里四行，依次是 `小明`、`42`、`小红`、`43`。线程甲拿锁，读完“小明”，返回，锁开了。操作系统恰好在这里请乙上场，于是乙读了“42”，当成自己的姓名。再换甲上来，甲一看，小明的分数是“小红”。

一把锁保住了一行，保不住两行之间的那一瞬间。看看使用者真正想做的事，把两行合成**一次操作**交出去。

```cpp
#include <iostream>
#include <sstream>
#include <istream>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>

struct Record {
    std::string name;
    std::string score;
};

class Reader {
    std::istream &in;
    std::mutex mutex;
public:
    explicit Reader(std::istream &s) : in(s) {}

    std::optional<Record> next()
    {
        std::lock_guard lock(mutex);
        Record r;
        if (!std::getline(in, r.name)) {
            if (in.eof() && !in.bad())
                return std::nullopt;
            throw std::runtime_error("cannot read name");
        }
        if (!std::getline(in, r.score))
            throw std::runtime_error("missing score");
        return r;
    }
};
```

同一条输入流交给**同一个** `Reader`，两个线程都只找他要 `next()`。顺利返回一条记录，文件正常结束返回空值，读到人名却再也找不着分数就抛异常。三条路都得离开这道门，于是局部 `lock` 的析构函数负责开锁。外面拿到自己那份 `Record` 再慢慢把分数转成整数，何必让另一位同学等你做算术。

先用一个线程试试。把下面这段接在类定义后面。

```cpp
int main()
{
    std::istringstream input{"小明\n42\n小红\n43\n"};
    Reader reader(input);
    try {
        while (auto r = reader.next())
            std::cout << r->name << ' ' << r->score << '\n';
    } catch (std::runtime_error const &e) {
        std::cout << e.what() << '\n';
    }
}
```

`istringstream` 让一段字符串也能像文件那样逐行读。头两回得到 `小明 42`、`小红 43`，第三回连姓名都没读到，空的 `optional` 让循环结束。把末尾的 `43\n` 一起删掉，留下 `小红\n`。这一回先印 `小明 42`，然后就是 `missing score`。只删 `43` 呢？留下的两个 `\n` 之间有一行空串，`getline` 确实读到了一行。成绩是不是合法整数，咱们还没查！

你若拿同一条流造了两份 `Reader`，两把锁各锁各的就坏了。还有人背着他直接读 `in` 也一样。设计接口时要考虑谁还能绕过你的锁，以及这条借来的流能否活到最后一次读取结束。

<!-- after: ## 彩蛋：CUDA 封装实战 -->

```cpp
void double_on_device(int *output, int const *input, int count);
```

下面这个 CUDA 程序把五个整数都乘以二。要是我给他一个长度 5 的输入数组、一个长度 4 的输出数组，第三个参数到底填几？填 5 要写出界，填 4 又凭空丢了一个数。

在这层接口外面再套一个函数。

```cpp
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

std::vector<int> twice(std::span<int const> input)
{
    if (input.size() > std::numeric_limits<int>::max())
        throw std::length_error("too many elements");
    std::vector<int> output(input.size());
    double_on_device(output.data(), input.data(), static_cast<int>(input.size()));
    return output;
}
```

`int a[]{1, 2, 3, 4, 5}; auto b = twice(a);`。终于不必求着调用者提供一段大小合适的空间了。窄化成 `int` 之前先检查能不能装下，因为内层函数拿 `int` 做数量。这里假定输入整数的两倍也在 `int` 范围内。若你恰恰要在循环里反复利用一块现成的输出缓冲区，我就把输出也写成 `span`，然后进门先核对两边的 `size()`。

再往里面看，`device.cu` 里第一次 `allocate` 成功，第二次失败怎么办？第一次的结果进了 `source` 这个 `unique_ptr`。`check` 抛异常，退出作用域，`DeviceDelete` 用 `cudaFree` 归还第一块显存。假如用默认的 `delete`，就是拿错了释放函数。至于为什么分配的时候还得乘 `sizeof(int)`，因为 [`cudaMalloc`](https://docs.nvidia.com/cuda/cuda-runtime-api/group__CUDART__MEMORY.html) 收的是字节数，核函数拿来判断下标越不越界的却是元素个数。

<!-- lab: 34_cuda -->

这个案例要有 CUDA 工具链和可用的显卡。即使手边没有，也可以手算最后一块的命运。每块四个线程，五个元素得派两块去。第二块算出来的下标是 4、5、6、7，只有 4 过了 `index < count`，负责把最后那个 5 变成 10。下标 5 可没有第六个数等着他。

<!-- after: ## 变量名与作用域限制 -->

```cpp
auto first = reader.next();
if (first) {
    print(*first);
}

auto second = reader.next();
if (second) {
    print(*first);    // 复制粘贴，漏改
}
```

上面这个 `print` 假定接受 `Record const &`。同学很自信，说第二条记录一定有，他特意写了 `if` 检查的。你看，他检查的东西和他用的东西各叫什么名字？

```cpp
if (auto r = reader.next()) {
    print(*r);
}
if (auto r = reader.next()) {
    print(*r);
}
```

这回连改名都省了。第二个 `if` 想用头一份数据也用不着，第一位 `r` 早就析构了。如果意思是有几条印几条，那就更痛快，`while (auto r = reader.next()) print(*r);`。不要怕名字短，怕的是你用 `firstRecordOfTheCurrentStudent` 的时候，上一个学生的同名同姓的亲戚们全还在等着你点错。

<!-- end: ## 你真的需要 get/set 吗？ -->

你写了一个 `Reader`，架构师过来审查，说你有私有成员，怎么没提供 `getMutex()`、`setMutex()`？

你大概会把他轰出去。可一换成普通整数，有些同学就老老实实地写了。

```cpp
class Position {
    int x = 0, y = 0;
public:
    int getX() const { return x; }
    void setX(int v) { x = v; }
    int getY() const { return y; }
    void setY(int v) { y = v; }
};
```

`p.setX(p.getX() + 1);`，高贵！假如横纵坐标本来就各自随便填，那我情愿写 `struct Position { int x = 0, y = 0; };`，向右挪一步就是 `++p.x;`。

换成老师给成绩划的区间。要求最低分不能比最高分还大。

```cpp
Range r{40, 60};
r.setMin(70);
r.setMax(90);
```

从合法的 `[40, 60]` 搬到合法的 `[70, 90]`，第一步就被一个负责任的 `setMin` 拒绝了。“那先改上界呗！”好，现在从 `[70, 90]` 搬回去，你又得先改哪一个？我为何要叫用户研究两句代码谁排前面？

```cpp
#include <iostream>
#include <stdexcept>

class Range {
    int lo, hi;
public:
    Range(int a, int b) : lo(a), hi(b)
    {
        if (a > b)
            throw std::invalid_argument("reversed range");
    }

    bool contains(int x) const { return lo <= x && x <= hi; }
};

int main()
{
    Range r{40, 60};
    r = Range{70, 90};
    try {
        r = Range{90, 70};
    } catch (std::invalid_argument const &e) {
        std::cout << e.what() << '\n';
    }
    std::cout << r.contains(85) << ' ' << r.contains(50) << '\n';
}
```

先印 `reversed range`，再印 `1 0`。头一次赋值把区间整个换成了 `[70, 90]`。第二次写反了，右边还没构造成功就抛异常，赋值压根没轮上。85 还在里面，50 还在外头。至于用户想知道 85 分在不在这个范围里，直接问 `r.contains(85)`。以后把区间改成左闭右开，也不必全项目搜哪儿偷偷写着 `<=`。

下面这两份例子也正好给你挑刺。一份 `Booking` 像文章开头的 `FooOptions`，容许直接填，检查推迟到提交时，人数填 0 当场被拒；另一份 `SeatPool` 从出生就不准是负数，要改变剩余数目得通过 `reserve`。试着给后者加个公开的 `setRemaining(-1)`，你就知道费那么大劲写的构造检查怎么白做了。

<!-- lab: 15_api -->

<!-- lab: 07_class -->

`remaining()` 照旧能问剩多少，返回的是整数副本。可见不必为了反对 get/set 连个正经问题也不许人家问。该拦的是绕过规则的修改通道。[C++ Core Guidelines 的 C.131](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rh-get)也拿坐标类开了刀。
