<!-- end: ## 三大存储周期 -->

### 局部变量一定在右花括号那里死吗？

给本章第一段代码里的 `Class` 换个住处。

```cpp
void func()
{
    static Class c;
    puts("路过");
}

int main()
{
    func();
    func();
    puts("收工");
}
```

```text
构造函数
路过
路过
收工
析构函数
```

奇怪，同一个函数进来两遍，也从那个伟大的 `}` 出去两遍，他怎么只构造了一遍，出了函数还赖着不走？

名字 `c` 的确只在 `func` 里面用得上，人家却是**静态存储周期**。这次构造函数第一次执行到这条声明时才调用，第二次直接用老的。把 `static` 擦掉，再看“构造、路过、析构”连演两遍。这个开关能不能随便加？比如这个对象负责加锁的话，原来函数一返回就开锁，现在打算锁到程序关门吗？

> {{ icon.detail }} 前面挑了三种常见存储周期。还可以用 `thread_local` 让每个线程各有自己的对象，已构造的对象在线程正常退出时析构。另外把上文动态分配的例子念准一点，`p` 的类型是 `Class *`，`*p` 这个表达式指代的才是一个 `Class` 对象。指针自己离开作用域，不负责把指向的对象也带走。

<!-- end: ## 析构函数的逆天大坑 -->

不信邪的同学请把打印版 `Class` 复制一下。

```cpp
int main()
{
    Class a;
    Class b = a;
}
```

只让 `a` 调了一次 `Class()`，又没给 `b` 专门写个构造函数。运行一看，一句“构造函数”，两句“析构函数”。难道他把 `a` 析构了两遍？

`b` 也构造了，只不过他走的是编译器提供的拷贝构造函数，没负责印字。这个类只会印字，倒也无妨。把他的工作换成关闭文件试试。

```cpp
struct File {
    std::FILE *p;
    ~File() { if (p) std::fclose(p); }
};
```

`File b = a;` 默认逐成员拷贝，拷贝一个指针能给你再打开一次文件吗？等 `b` 先关完，`a` 再拿同一个失效的文件指针去关，出事了。这段只用来分析，别运行。写 `File b = std::move(a);` 就好了吗？自己声明了析构函数，编译器不会再自动帮你生成移动构造函数。这里能用 `const File &` 接收右值的拷贝构造函数照样能上场。即便对这个裸指针亲手写个默认移动，指针值还是照抄！

上面连说两遍“必须删除”，当成接手一份陌生资源代码时先把门关上的办法，挺管用。语言上却完全可以允许移动，譬如移动时把原来那份置空；也可以允许拷贝，譬如给两份对象各自申请独立的资源。到底开放哪扇门，得看你能不能实现说好的语义。

把刚才的 `struct File` 整个换掉。先在运行程序的目录里放个 `hello.txt`，空文件也行。

```cpp
#include <cstdio>
#include <memory>
#include <utility>

using File = std::unique_ptr<std::FILE, decltype(&std::fclose)>;

File open()
{
    return File{std::fopen("hello.txt", "r"), std::fclose};
}

int main()
{
    auto a = open();
    if (!a) {
        std::puts("cannot open hello.txt");
        return 1;
    }
    auto b = std::move(a);
    std::printf("a=%d b=%d\n", a != nullptr, b != nullptr);
}
```

打开成功，印出 `a=0 b=1`。`decltype(&std::fclose)` 是函数指针的类型。`open` 交出文件指针时，连将来要调用的关文件函数也一并交了出去。走到 `main` 末尾先析构 `b`，它调用一次 `std::fclose`。再轮到 `a`，里面已经空了，什么也不用关。把 `std::move(a)` 改成 `a`，这回编译器就不许你抄出第二份了。

以后哪一个类需要管文件，给它添个这样的 `File` 成员就行。成员自己会关文件，外面的类连析构函数都用不着写，拷贝和移动也跟着成员的规矩走。这就是常说的零法则（Rule of Zero）。可参看 [C++ Core Guidelines 的 C.20、C.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-zero)。

<!-- end: ## 虚类的析构函数必须是虚的 -->

```cpp
struct Base {
    virtual void hello() { puts("Base"); }
    ~Base() { puts("~Base"); }
};

struct Derived : Base {
    void hello() override { puts("Derived"); }
    ~Derived() { puts("~Derived"); }
};
```

先写个完全没问题的版本。

```cpp
int main()
{
    Derived d;
    Base &b = d;
    b.hello();
}
```

依次印 `Derived`、`~Derived`、`~Base`。`b.hello()` 要靠虚函数找到派生类，销毁 `d` 可没这个困难。创建他时写的就是 `Derived d;`，出了作用域直接从 `~Derived` 做起，做完派生类的部分再收拾基类的部分。`b` 不负责销毁人家。

现在把决定权交给一根基类指针。

```cpp
Base *p = new Derived;
p->hello();
delete p;    // 只编译看警告，别运行
```

`hello` 是虚的，并没有传染给旁边的 `~Base`。在这个例子里，通过 `Base *` 去 `delete` 实际类型为 `Derived` 的对象，却没有虚析构，行为未定义。别拿某次恰好只印出 `~Base` 当成运行规则。

给 `~Base()` 前面补上 `virtual`，给 `~Derived()` 后面写上 `override` 请编译器验收，才可以放心运行，三行字又回来了。`virtual ~Base() = default;` 也行，只是不印基类那行字了。

> {{ icon.warn }} `std::unique_ptr<Base> p = std::make_unique<Derived>();` 一样要过这个关。默认删除器最后拿到的是 `Base *`。智能指针替你记得调用 `delete`，没有替你把这个 `delete` 变合法。

<!-- lab: 19_virtual -->

这里的 `display` 拿 `Banner const &`，只管说话。真正要求我们把 `~Banner` 做成虚函数的是 `signs` 里那一排 `unique_ptr<Banner>`。假如你设计的接口根本就不许外面通过基类删除，把基类析构写成 `protected` 且非虚也是一种办法，谁偏要 `delete p`，当场编译失败。见 [C.35 给的两种选择](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-dtor-virtual)和 [Alex 的基类析构实验](https://www.learncpp.com/cpp-tutorial/virtual-destructors-virtual-assignment-and-overriding-virtualization/)。

<!-- after: ## 临时变量的生命周期是一行 -->

这就好办了，寿命不够，我按几下回车，把一行写成五行！下面用 `63_lifetime` 里的新版 `Class` 和 `pass`。我给对象起了个名字，让他出生时印加号，临走印减号。`pass` 接收常量引用，看看名字，再把引用还回来。

<!-- lab: 63_lifetime -->

```cpp
pass(
    Class{'B'}
);
```

反过来，把案例里这三行换成下面一行。为了看清先后，我们特意多印一句 `next`。

```cpp
pass(Class{'B'}); std::cout << "next\n";
```

第二版多出来的 `next` 排在 `-B` 后面。两次都是 `pass` 看见 B，B 析构，然后才轮到下一条语句。这里的“一行”，通常是指**一个完整表达式**。在这个例子里看第一个分号就行。临时对象作为引用实参交给 `pass`，可以活到包含调用的完整表达式结束。接下来两段代码都拿 `s` 去指一个临时字符串，哪一段真能把他留下来？第二段只用来分析，别拿去运行。

<!-- end: ## 临时变量的生命周期是一行 -->

第一段安全地印出 `hello`。局部引用 `s` 直接绑定到那个临时字符串，临时对象的生命周期延长到了这个引用的生命周期末尾。

第二段绕了一趟 `identity`，初始化 `s` 的分号一过，`s` 就悬空了。为什么只绕一步就出事？回到本节开头的 `63_lifetime`，听听临时对象自己怎么说。

`+A`、`+B`，接着是 `pass B`、`-B`。印 `still A` 的时候，B 早就死了。直到出了内层花括号才听见 `-A`，然后才是 `out`。

现在只改一行，给 B 也安个家。

```cpp
Class const &b = pass(Class{'B'});
```

`pass` 明明原封不动地把引用还给我了，这次是不是也能延寿？不能。临时对象绑定给的是函数的引用形参，规矩还是到这次调用所在的完整表达式末尾。拿返回的引用再初始化 `b`，并不会给临时对象再续一次命。分号一过，`b` 就悬空了，别读 `b.name`。想把 B 留下来，就让 `Class b{'B'};` 自己做主人，再把 `b` 交给 `pass`。

还有位同学只差一个单词。

```cpp
std::string_view s = std::string("hello");
```

`s` 本身是个对象，他记住字符放在哪儿、有多少个；`std::string` 才拥有那些字符。分号一过，字符串析构，视图仍然在，可供他看的东西已经没了。需要保存内容就写 `std::string s = "hello";`。这是 [Herb Sutter 的临时对象问答](https://herbsutter.com/2008/01/01/gotw-88-a-candidate-for-the-most-important-const/)值得配着[标准里临时对象的例外条款](https://eel.is/c++draft/class.temporary)一起读的地方。
