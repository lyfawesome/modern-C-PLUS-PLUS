# 请把这张照片的第一列裁掉

这是我们拍的照片。为了让各位同学数得清像素，特地把分辨率调低了一点。

```text
1 2 3
4 5 6
```

裁掉第一列，应该得到

```text
2 3
5 6
```

写个双层循环，把这四个像素拷贝出来，没什么好讲的。现在问题稍微刁钻一点。用户拖动裁剪框，想预览效果。鼠标动一下，就把几百万个像素另外抄一份？况且过一会儿他还可能点取消。

咱们只给预览函数一个指针，告诉它照片从 2 开始看，宽度改成 2，高度不变，行不行？

```cpp
std::array pixels{1, 2, 3, 4, 5, 6};
auto start = pixels.data() + 1;
for (int y = 0; y < 2; ++y) {
    for (int x = 0; x < 2; ++x) {
        std::cout << start[y * 2 + x] << ' ';
    }
    std::cout << '\n';
}
```

```text
2 3
4 5
```

第一行裁得很好，第二行怎么把右边给裁了？

你沿着数组从 2 开始数，跳过两个数，落脚点恰好是 4。可我们要落到 5。从 2 走到 5，明明要跨 **3** 个元素。谁告诉你，一行想看两个数，换行就只需要走两步的？

## 原来那个 `width` 身兼两职

```cpp
for (int x = 0; x < width; ++x) {
    std::cout << start[y * width + x];
}
```

前一个 `width` 说一行读几个，后一个 `width` 说上下两行开头相隔多远。整张图恰好排得紧紧的，两个数一样大。裁一下，就露馅了。

让 `width` 专心负责一行显示几个。第二个改叫 `stride`，中文叫步长。

```cpp
int width = 2;
int stride = 3;
for (int x = 0; x < width; ++x) {
    std::cout << start[y * stride + x];
}
```

如果只写一个预览函数，我就写到这里了。假如还有调亮度、求平均值、缩放、旋转……每写一个函数都要提醒同事“第二个地方千万别乘宽度”。有没有办法让他连乘法都不用写？

## `mdspan` 替你乘

C++23 的 `<mdspan>` 允许把这件事单独写好。

```cpp
using Shape = std::extents<std::size_t, 2, 2>;
using Map = std::layout_stride::mapping<Shape>;
Map map{Shape{}, std::array<std::size_t, 2>{3, 1}};
std::mdspan<int, Shape, std::layout_stride> crop{start, map};

std::cout << crop[1, 0];  // 5
```

别被这么长的类型吓住，倒过来读。

- `crop[1, 0]` 的两个下标分别是行、列，从零开始数。C++23 允许把两个参数都交给一个重载的 `operator[]`。
- `crop` 知道起点 `start`，知道元素类型是 `int`。至于两个下标怎么算成一个下标，去问 `map`。
- `map` 拿到的 `{3, 1}` 表示行下标加一走 3 格，列下标加一走 1 格。于是 `map(1, 0)` 算出来是 `1 * 3 + 0 * 1`，`start[3]` 就是 `pixels[4]`。
- `Shape` 规定下标用 `std::size_t`，两维各有 2 个元素。两个 2 已经写在类型里了，所以创建这个尺寸对象只要写 `Shape{}`。

```cpp
crop[1, 0] = 50;
std::cout << pixels[4];  // 50
```

这下连“预览”也省了，直接把原图给改了。预览只准读的话，把元素类型写成 `const int`。给 `crop` 变量本身加 `const` 管不住它所指向的像素，和 `int* const` 一个道理。

还有两个容易弄混的数。

```cpp
std::cout << crop.size() << ' ' << map.required_span_size();  // 4 5
```

图里有四个像素，怎么还要五格空间？从 `start` 算起，访问的偏移依次是 `0, 1, 3, 4`。中间跳过的 `start[2]` 就是 `pixels[3]`，值为 4，跨过去也得算地方。最后一次访问 `start[4]`，所以从 `start[0]` 到 `start[4]` 一共得有五格。只拿一根指针进来的 `mdspan` 无从替你核对原数组有多长。

<!-- lab: 81_stride -->

## 没裁过的照片也有两种读法

另开一个 `main`，给咱们的照片恢复一下原貌。这回读整张图，让库自己算步长。

```cpp
std::array pixels{1, 2, 3, 4, 5, 6};
using Shape = std::extents<std::size_t, 2, 3>;
std::mdspan<int, Shape> a{pixels.data()};
std::mdspan<int, Shape, std::layout_left> b{pixels.data()};
```

默认的 `layout_right` 让最右边的下标变一次就走一格。`layout_left` 刚好倒过来。把上一份例子里的 `show` 搬到 `main` 前面，分别调用 `show(a);` 和 `show(b);`。这里把两次打印的结果并排放。

```text
a           b
1 2 3       1 3 5
4 5 6       2 4 6
```

`a[1, 0]` 是 4，`b[1, 0]` 是 2。把 `a[1, 0]` 改成 40，猜猜 `b` 的哪一格变了？

按列排，每列两个数。要走到偏移 3，得跳过一列再往下走一格。接着在 `main` 里试一试。

```cpp
a[1, 0] = 40;
std::cout << pixels[3] << ' ' << b[1, 1] << '\n';  // 40 40
```

下面的例子把 `a` 和 `b` 的名字写全了，分别叫 `row_major` 和 `column_major`。末尾只印了改完的 `storage[3]`。再加一句 `std::cout << column_major[1, 1] << '\n';`，就能看到另一个 40。

<!-- lab: 45_mdspan -->

还能再省点事。把刚才裁剪用的 `{3, 1}` 换成 `{1, 3}`，横着走变成了竖着走。先别改像素，拿纸画画现在能看到什么。你已经会不挪动一个像素就把这块小图转置了。

[Nevin Liber 在 NWCPP 的课件](https://nwcpp.org/talks/2023/MDSPAN.pdf#page=20) 把几种布局放在了一起。[P0009R18](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2022/p0009r18.html) 介绍整个设计，具体的步长约束可查 [`layout_stride` 条文](https://eel.is/c++draft/mdspan.layout.stride)。
