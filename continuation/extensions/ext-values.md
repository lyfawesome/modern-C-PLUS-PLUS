# 析构函数还没执行，移动构造怎么就没了？

写了个照相机，肚子里装了一卷胶卷。为了看看照相机搬家的时候胶卷怎么办，我们让胶卷自己报个信。

```cpp
struct Film {
    Film() = default;
    Film(const Film&) { std::cout << "copy\n"; }
    Film(Film&&) noexcept { std::cout << "move\n"; }
};

struct Camera { Film film; };
```

这里的 `Film` 专门负责打印，里面连一张照片都没有。`noexcept` 表示函数承诺不让异常跑出去。万一真有异常跑出这个移动构造函数，程序就会调用 `std::terminate`。这个实验里先不动它。

```cpp
Camera a;
Camera b{std::move(a)};   // move
```

同事看了一眼，说，你这类写得不规范，连析构函数都没有！好吧，给他补一个。怎么析构呢？我也不知道，按默认的来吧。

```cpp
struct AnotherCamera {
    Film film;
    ~AnotherCamera() = default;
};

AnotherCamera c;
AnotherCamera d{std::move(c)};   // copy
```

我请问，我的析构函数执行了吗？`c` 还好端端地在这儿摆着呢，怎么构造 `d` 的时候就已经变卦了？

## `= default`，难道不就跟没写一样吗？

第一台相机没声明过拷贝、移动和析构这些特殊成员函数。编译器给它隐式声明了移动构造函数。用 `a` 构造 `b` 时选中这一份，轮到构造 `b.film`，就拿 `a.film` 当右值用。胶卷说，`move`。

第二台相机的析构函数是谁**声明**的？是你。谁替你写的函数体？编译器。很遗憾，决定要不要替你隐式声明移动构造函数，看的偏偏是第一个问题。你写了 `= default`，那也叫你声明过。

少了一份移动构造，怎么还能编译通过呢？

```cpp
AnotherCamera(const AnotherCamera&);
```

还剩下隐式声明的拷贝构造呀。只读左值引用可以绑定右值，所以 `std::move(c)` 照样传得进去。进了这个构造函数，面对的是一台只读的相机，胶卷也跟着拷贝了。

> {{ icon.detail }} 这种自己声明了析构函数，却还靠编译器隐式定义拷贝操作的写法早就不推荐了。有的编译器打开相应警告还会特意提醒你。

## 编译器居然也帮着他说谎？

```cpp
static_assert(std::is_move_constructible_v<AnotherCamera>);
```

这句居然通过了。`is_move_constructible` 问的是，给我一个这种类型的右值，能不能构造出一个新对象？刚刚不是当着你的面构造出 `d` 了吗？至于究竟调用了哪一个构造函数，这个检查没问。

把胶卷的拷贝构造改成 `Film(const Film&) = delete;` 再编译。这回有两处过不去。`AnotherCamera` 的拷贝构造因为胶卷不能拷贝而被删除，移动构造又没生成，所以构造 `d` 报错。刚才那个 `static_assert` 也跟着失败了。

先别把胶卷改回去。只注释掉 `AnotherCamera` 里那行 `~AnotherCamera() = default;`，猜猜会怎样？编译又通过了，连着印两次 `move`。这回咱们可是连拷贝这条退路都堵死了。

<!-- lab: 92_values -->

## 所以要把五个函数全抄一遍？

等一等。最初那台相机有什么毛病，非得给它补个析构函数？

```cpp
struct Album {
    std::vector<int> photos;
};

Album yours{{1, 2}};
Album mine = yours;
mine.photos[0] = 9;
```

你的第一张照片还是 1，我的是 9。`vector` 自己知道怎么拷贝一份元素，怎么接管另一份存储，什么时候释放内存。相册里只要按成员办就行了。你特地再写一个析构函数，唯一的功劳恐怕就是把刚才那份移动构造给弄丢了。

这就叫零法则。真需要亲自管理资源，动了析构、拷贝构造、拷贝赋值、移动构造、移动赋值中的一项，顺便把另外四项想清楚，该默认的默认，该禁止的禁止。这才有了所谓的五法则。

[C++ 核心指南的 C.20、C.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-zero) · [隐式声明移动构造的条件](https://eel.is/c++draft/class.copy.ctor)
