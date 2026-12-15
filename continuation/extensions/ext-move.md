# 都已经写了 `std::move`，怎么还能点取消？

假设我们写了个相册。照片只留一份，点删除，把照片转交给回收站。点撤销，又从回收站拿回来。

先偷个懒，相册只能放一张，回收站也只能放一张。

```cpp
struct Photo {
    int number;
};

using Picture = std::unique_ptr<Photo>;
auto album = std::make_unique<Photo>(Photo{42});
Picture bin;
```

[前面讲过](no_more_new.md)，`unique_ptr` 不许拷贝。否则 `album` 说照片是我的，`bin` 也说是我的，临走时两个指针各自把这张照片删除一次。照片得有两条命才行。

所以这两个按钮的代码很好写。

```cpp
bin = std::move(album);  // 删除
album = std::move(bin);  // 撤销
```

把第一行单独跑完，`album` 就是空指针了。原先的那张照片还在原地。你把它做成四千万像素，也不用逐个像素往回收站里抄。

## 临时加一个确认框

有人说删除前应该先让他看一眼，万一点错了呢？

我们把删除单独写成一个函数，第三个参数模拟他最后按的是确定还是取消。

```cpp
void discard(Picture&& photo, Picture& bin, bool confirmed) {
    std::cout << "preview " << photo->number << '\n';
    if (confirmed) {
        bin = std::move(photo);
    }
}

discard(std::move(album), bin, false);   // 取消
std::cout << "cancelled, album " << album->number << '\n';
```

等一下，进函数**以前**就已经 `move(album)` 了！取消分支连一句代码都没写，凭什么还能从 `album` 里把照片读出来？

先把开头那两句赋值收起来，咱们从 `album` 里有照片、`bin` 里没照片开始。接着刚才点取消的代码，再点一次删除，这回同意，最后点撤销。

```cpp
discard(std::move(album), bin, true);
std::cout << "album empty=" << !album << ", bin " << bin->number << '\n';
album = std::move(bin);
std::cout << "restored " << album->number << ", bin empty=" << !bin << '\n';
```

```text
preview 42
cancelled, album 42
preview 42
album empty=1, bin 42
restored 42, bin empty=1
```

干脆把函数也去掉，看看第一次调用到底干了些什么。

```cpp
Picture&& photo = std::move(album);
std::cout << (&photo == &album) << '\n';  // 1
```

`&&` 写在这里表示右值引用。引用是别名。叫 `photo` 也好，叫 `album` 也好，连智能指针本身都只有一个！`std::move(album)` 在这里的效果相当于 `static_cast<Picture&&>(album)`，让这个表达式可以绑定到右值引用上。谁来取走照片呢？还没人来取。

## 为什么函数里面还得再写一次？

```cpp
bin = photo;    // 明明形参已经是 Picture&& 了呀
```

GCC 给我翻出了 `unique_ptr` 里的这句。

```cpp
unique_ptr& operator=(const unique_ptr&) = delete;
```

叫你移动，怎么跑去拷贝了？

请把鼠标放在 `photo` 这几个字上。它有名字，上一行拿它预览，下一行还能拿它给别人看。**在这句赋值中，表达式 `photo` 是左值。** 它的声明里写过几个 `&` 没用。用左值给另一个 `unique_ptr` 赋值，选中的是被禁掉的拷贝赋值。

改回 `bin = std::move(photo)`，这次等号右边才又是右值，选中移动赋值。移动赋值接收指针，把来源置空。来源是谁？刚才取过地址了，就是 `album`。如果回收站原来还有一张旧照片，也在这次赋值时被释放。咱们这个回收站只支持撤销一步。

<!-- lab: 81_move -->

其实我更愿意让确认框在调用者那里弹。它决定是否删除，回收站只管接收。

```cpp
void discard(Picture photo, Picture& bin) {
    bin = std::move(photo);
}

if (confirmed) {
    discard(std::move(album), bin);
}
```

这里把形参的 `&&` 删了。按值传参，要构造一个新的 `Picture`，所以**还没进函数体**，`album` 就已经空了。你若把确认框挪回函数里，取消时直接 `return`，局部的 `photo` 随之析构，刚刚点了取消的照片就被永久删除了。

同样一句 `discard(std::move(album), ... )`，你光看调用，能知道照片是哪一行被拿走的吗？

## `vector` 也会被清空吗？

`unique_ptr` 移动后为空是有明文规定的。换一个类，得重新看它的规定。

```cpp
struct Batch {
    std::vector<std::string> labels;
};

Batch original{{"north", "east"}};
Batch copied = original;
copied.labels.front() = "south";

Batch moved = std::move(original);
original.labels = {"spare"};
std::cout << copied.labels.front() << ' ' << moved.labels.front()
          << ' ' << original.labels.front() << '\n';
```

打印三份标签的第一项，得到 `south north spare`。第一句拷贝让你放心地在副本上改字。第二次拿 `original` 初始化 `moved`，调用编译器为 `Batch` 生成的移动构造函数，它逐个移动成员。这次恰好只有一个 `vector`。

你问原先那个 `vector` 到底有没有被清空。刚才的输出可回答不了你，`spare` 是我后来塞进去的！要看你这份实现的结果，得在重新赋值**以前**插一句 `std::cout << original.labels.empty() << '\n';`。

移动过的标准库对象，除非另有规定，仍然有效，具体值未指定。不能不管三七二十一就去读第一项。想读时先问 `empty()`。

倒退到 C++98，没得 `move`，我会这么写。

```cpp
Batch moved;
moved.labels.swap(original.labels);
```

这版倒可以很得意地断言 `original.labels.empty()`。因为你亲手把一个空容器换了给它。下个月 `Batch` 新增一份保存标签颜色的 `vector`，别忘了回来再加一行 `swap`。

<!-- lab: 55_move_cpp98 -->

## 最后，哪儿能省掉一次移动？

咱们再造一个哪儿也搬不去的类。把拷贝构造、移动构造统统禁掉，试试以下两种返回方法。每次只留一条 `return`。

```cpp
class Marker {
public:
    explicit Marker(int value) : value_{value} {}
    Marker(const Marker&) = delete;
    Marker(Marker&&) = delete;
    int value() const { return value_; }
private:
    int value_;
};

Marker make_marker() {
    return Marker{42};             // C++17 起可以
    // return std::move(Marker{42});  // 反而不行
}
```

第一种写法里，`Marker{42}` 是与返回类型相同的纯右值，直接在结果对象的位置构造。压根用不着先造一份再搬过去。第二种非要拿个引用指着这份临时对象，再从它初始化结果。GCC 这回连建议都写好了，`remove 'std::move' call`。接着报错，`Marker::Marker(Marker&&)` 被删了。

> {{ icon.tip }} 别把这里换成 `Marker m{42}; return m;` 当成同一道题。对有名字的局部变量，编译器可以省略这次构造，语言没有给出前一种保证。这里连移动构造都禁掉了，写 `return m;` 照样过不了编译。

<!-- lab: 10_moves -->

想继续试，可以跟着 [Titus Winters 的临时对象小课](https://abseil.io/tips/77) 给构造函数加打印。再看 [右值引用提案 N2118](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2006/n2118.html) 和 [C++17 的 P0135R1](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0135r1.html)，就知道为何有些打印永远等不来。
