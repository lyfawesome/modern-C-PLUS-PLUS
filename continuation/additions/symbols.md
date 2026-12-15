<!-- end: ## 我们要牢记白指导说的道理 -->

白指导说的这个 `Game`，我们干脆把他写出来试试。

```cpp
struct Game;
void play(Game &game);
```

两句都能编。第一句说有这么一种类型，第二句说有这么个函数，能拿一个 `Game` 的引用给他玩。现在想请一位货真价实的 `Game` 出来。

```cpp
Game game;  // 编译出错
```

他里面究竟放几个字节？有没有构造函数要调用？连 `Game` 的肚子都还没见过，叫人家怎么把对象造出来。往这句**前面**插入下面两段。

```cpp
struct Game {
    int score = 0;
};

void play(Game &game)
{
    ++game.score;
}
```

现在可以定义 `game` 了。在 `main` 里调两次 `play(game)`，一查 `game.score`，得 2。

头两行只声明了类型和函数，后来给出了类的定义、函数的定义。定义本身也把名字介绍给了编译器，所以把最开头两行删掉，只留下后面这两段和使用他们的代码，完全能编。这就是“定义也是声明”。那还要那两句干嘛？

<!-- after: ## 多文件编译的必要性 -->

有两个源文件。写游戏的同学要在 `play` 里顺便更新最高分，写排行榜的同学又要在测试里调用 `play`。大家都说，把对方的代码写在自己前面就行了。

要不两个文件相互 `#include` 一下？

先别。即便只有一个文件，甲要调用乙，乙又要调用甲，两个函数体也不可能都排在对方前面。只要先把乙的**声明**写在甲前面，甲就知道怎么调乙了。编译甲的时候不必把乙的全部算法也编一遍。这个小小的便利，放大一点，就允许两位同学各自编自己的文件。

```cpp
// score.hpp
#ifndef BOOK_SCORE_HPP
#define BOOK_SCORE_HPP
extern int best;
void record(int score);
#endif
```

```cpp
// score.cpp
#include "score.hpp"
int best = 0;
void record(int score)
{
    if (score > best)
        best = score;
}
```

```cpp
// main.cpp
#include "score.hpp"
#include <iostream>
int main()
{
    record(42);
    record(3);
    std::cout << best << '\n';
}
```

这里故意把 `best` 露在外面，方便大家观察。真做排行榜，谁都能写一句 `best = -1;` 把冠军踢下去，我可不乐意。等会儿再来治他。

```sh
g++ -std=c++20 -c main.cpp -o main.o
g++ -std=c++20 -c score.cpp -o score.o
g++ main.o score.o -o game.exe
```

运行印 42。现在想暂时作弊，把 `score.cpp` 里赋值改成 `best = score + 100;`。只重做后两步，再运行，142。`main.o` 明明是上一轮留下的，他只负责把 42 和 3 交出去，根本不知道人家在后面偷偷加了 100。只改实现，不碰接口，这部分编译时间就省了。改了 `score.hpp` 呢？两个用到它的文件都得重新编。

作弊到此为止。把 `best = score + 100;` 改回 `best = score;`，重做后两步，确认又印出了 42。

<!-- after: ## 翻译单元 (TU) -->

运行下面这条命令。`-E` 表示做到预处理就停，产物是文本，可以打开看。

```sh
g++ -E score.cpp -o score.ii
```

略过标记源文件行号的几行，开头大致变成这样。

```cpp
extern int best;
void record(int score);
int best = 0;
void record(int score) {
    // ……
}
```

哦，`#include` 是把头文件的内容搬过来！从一个源文件出发，该包含的包含进来，该展开的宏展开，条件编译不要的东西去掉，平时说的一份翻译单元（translation unit，简称 TU）就是这样来的。给 `main.cpp` 也做一次，光是 `<iostream>` 带进来的东西就有得你滚滚轮的了。可你搜遍全文也找不到 `record` 的函数体。人家在隔壁那个翻译单元里。

这下可以精确地把程序改坏三次。每次试完都恢复原样。

1. 删掉 `main.cpp` 第一行。编译 `main.cpp` 时就问你 `record` 是谁。即使把 `score.cpp` 也写在同一条 `g++` 命令里，两个源文件还是分别编译的。
2. 留着第一行，最后只拿 `main.o` 去链接。认识 `record(int)`，还约好了参数怎么传，却没人提供那段代码。链接时报 `undefined reference`。
3. 两个文件都编都链，只把头文件里的 `extern int best;` 改成 `int best;`，同时删去 `score.cpp` 中的 `int best = 0;`。这回反倒多了，两个翻译单元各自定义了一个要对外提供的 `best`，通常报 `multiple definition`。

第三次最冤枉，明明头文件的头尾还有 `#ifndef`、`#define` 和 `#endif` 看门啊？他只管**这一次预处理**。假如同一份 `main.cpp` 绕两条路包含了同一个头文件，第二次见到 `BOOK_SCORE_HPP` 已经定义了，就跳过中间的内容。换个 `.cpp` 重新出发，哪还记得上次的事！

还有个坑。别嫌头文件太短，在 `main.cpp` 里试着把 `#include "score.hpp"` 这一行换成 `extern int best;` 和 `void record(double);` 两句。这回 `main.cpp` 只看得见 `void record(double);`，于是把 42 和 3 都转成 `double` 交出去。编译通过！可重新链接时要找的是 `record(double)`，隔壁提供的却是 `record(int)`。

假如你舍不得删掉原来的 `#include`，只在下面添一句 `void record(double);`，反倒重现不了这个错误。两个重载都在，42 和 3 本来就是 `int`，当然选原来那位。做完实验记得把 `main.cpp` 恢复原样。让实现文件自己也包含那份头文件，至少像返回类型打架这样的错误，当场就能看出来。

<!-- lab: 06_split -->

上面是另外一对文件。同样试试，`fare.hpp` 的 `int fare(int zones);` 没有实现就算不出 700。命名空间也得对得上，把 `fare.cpp` 里的 `namespace transit` 改成 `namespace traffic`，再多的 `fare` 也救不了 `transit::fare`。

<!-- after: ## 符号的链接类型 (linkage) -->

接下来这两张代码表请**逐行看**，千万别整块拿去编译。为了比较写法，名字全都故意取得一样，函数体也省了实际的返回语句。

<!-- append -->

> {{ icon.tip }} 上面类内的 `static int i;` 只是声明。要真正给它赋值、取地址，通常还得在一个源文件的类外补上 `int Class::i = 0;`。C++17 起类里写 `inline static int i;` 才已经是一份定义。别把类内的 `static` 和接下来命名空间里的 `static` 混在一起。

### 加个 static，重定义就好了？

刚才第三个错误，有人出了个妙计。头文件里定义 `static int best = 0;`，`score.cpp` 里不再定义。编过了，链接也过了，运行一看，冠军得了 0 分！

写在命名空间里的这个 `static` 让名字有了内部链接。两个翻译单元里的 `best` 各管各的。`record` 辛辛苦苦写的是他那份，`main` 大摇大摆读的是自己那份。你把重定义的错误消灭了，顺便也消灭了排行榜的功能。

换成 C++17 的 `inline int best = 0;` 试试。重新编译两个文件再链接，冠军这才拿回了应得的 42 分。定义仍放在头文件里，这次两个翻译单元用的是同一个对象。下面故意让主文件加 1，隔壁加 10，免得分不清是谁干的。

<!-- lab: 61_linkage -->

`mine` 两边分别是 1 和 10，`ours` 两边却都是 11。把 `ours` 前面的 `inline` 删掉，熟悉的重定义又回来了。这个变量连函数都算不上，显然谈不上把函数体展开到调用处的优化。

> {{ icon.detail }} 上表把这种可以在多个翻译单元定义、又共用一个实体的情形叫“共享链接”，方便记效果。对照[标准的链接分类](https://eel.is/c++draft/basic.link)时要留神，标准列的是外部链接、模块链接、内部链接和无链接。这里的 `ours` 仍然有外部链接。`inline` 另有[定义规则](https://eel.is/c++draft/dcl.inline)，没有发明第五种链接。普通头文件里的这类多份定义还要满足[单一定义规则](https://eel.is/c++draft/basic.def.odr)，包括记号序列一致、里面查找到的名字通常也得指向同一实体。可别用宏在两个文件里偷偷给 `ours` 填不同的初值，指望链接器替你仲裁。

回到开头说的，如何防止有人乱改最高分？这回我倒是要用 `static`，只不过把他请到 `score.cpp` 里面去。

```cpp
// score.hpp 里只留下两句函数声明和原来的头文件保护
void record(int score);
int bestScore();
```

```cpp
// score.cpp
#include "score.hpp"
static int best = 0;

void record(int score)
{
    if (score > best)
        best = score;
}

int bestScore()
{
    return best;
}
```

`main` 里改用 `std::cout << bestScore() << '\n';`。两个函数都在 `score.cpp` 里，对着同一个 `best` 办事。外面只能拿走一个整数副本。你偏要在 `main.cpp` 里另定义一个叫 `best` 的整数，随你改，影响不了排行榜。

所以，“外面看得见”这句大白话还得分开理解。想在源代码的某处写下这个名字，要在那里找得到声明。两处声明究竟认不认同一个人，才是链接要回答的问题。前两次故意把程序改坏，恰好把这两件事分别试了一遍。

> {{ icon.story }} Alex 讲[多源文件程序](https://www.learncpp.com/cpp-tutorial/programs-with-multiple-code-files/)时还特意演示了 IDE 里怎样把文件加入工程。光在磁盘上把两个文件放在一起，没把第二个交给构建工具，也会重现第二次错误。
