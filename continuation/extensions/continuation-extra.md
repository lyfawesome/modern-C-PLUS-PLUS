# 接着学

```cpp
Photo photo{"IMG_0001"};
photo.name() = "moon";
std::cout << photo.name();
```

有同学说，废话，当然是 `moon`。还有同学说，你先把 `name` 的返回类型给我看看。

```cpp
decltype(auto) name(this auto&& self) {
    return std::forward<decltype(self)>(self).title;
}
```

好，现在两位同学都开始犹豫了。其实不用改调用的地方，只消给 `return` 后面那一长串东西加一对括号，答案就变了。[上一回学的 `auto`，这回轮到拿来给照片改名了](ext-self.md)。

## 顺着前面学过的往下看

- 学了右值引用，先去[删照片，删到一半按取消](ext-move.md)。然后只给相机[补一行析构函数](ext-values.md)，看看移动构造还在不在。
- 学了结构体布局，试试[把小时和分钟换个位置](ext-compare.md)。换完再想想[怎么让人家别把秒当分钟传给你](ext-explicit.md)。
- 学了模板，替教务处[找出所有课都及格的同学](ext-pack.md)。连一门课都没选的也能领证？再看看[59 分是怎么混进及格名单的](ext-erase.md)。
- 学了迭代器，替售票员[把站名和余票对起来](ext-ranges.md)。学了数组，给相册[裁掉第一列像素](ext-mdspan.md)。学了内存分配，试试[把 8192 个字符塞进 4096 个字节](ext-pmr.md)。

## 还有几个小问题

- [库存都写成常量初始化了，我还怎么卖苹果？](ext-constant.md)
- [函数把 5 交出来以后，怎么让他接着往下算？](ext-coroutines.md)
- [1 月 31 日开的月卡，3 月几号续费？](ext-clock.md)
- [骰子掷出了 1 和 2，怎么没凑够 0.3 分？](ext-numbers.md)
- [别人写错了代码，日志怎么回回都指着我？](ext-location.md)
- [有了 `import`，能不能只编一个 `main.cpp`？](ext-modules.md)
- [两个枚举项的值都是 7，反射知道你当年写的是哪一个吗？](ext-reflection.md)

## 交作业

[这里有一张余票表](ext-project.md)，两张票写成了 `2x`。一个字符的笔误，竟然能一路通过文件读取、整数转换，最后堂而皇之地算进总数。请你把它揪出来。
