# 给照片改了个名字，结果没改

```cpp
Photo photo{"IMG_0001"};
photo.name() = "moon";
std::cout << photo.name();
```

请问，能打印出什么？

我知道你想说“这得看 `name` 怎么实现”。好，给你看。

```cpp
struct Photo {
    std::string title;

    decltype(auto) name(this auto&& self) {
        return std::forward<decltype(self)>(self).title;
    }
};
```

```text
IMG_0001
```

既然你不给我改，那刚才赋值的时候为什么不报错？！

因为 `std::string` 还真允许你对一个临时的字符串赋值。拿到一份副本，把这份副本的名字改成 `moon`，分号一到，销毁。原图安然无恙。

加两个括号。

```cpp
decltype(auto) name(this auto&& self) {
    return (std::forward<decltype(self)>(self).title);
}
```

这回打印 `moon` 了。学过[前面的 `decltype(auto)`](auto.md) 的同学大概已经知道了。没加括号，取成员声明的类型 `std::string`。加了括号，就要看这一次访问成员得到的是左值还是右值。`photo` 是左值，转发以后还是左值，这回返回 `std::string&`，赋值改的就是照片里的 `title`。

你说括号的事我早就知道了。我问的是，**谁让你把 `this` 写到括号里去的？**

## 你数数，这个函数有几个参数？

假如只打算给相册里的照片改名，完全可以写得简单一点。

```cpp
std::string& name(this Photo& self) {
    return self.title;
}
```

C++23 允许把点号左边的对象明明白白地写到参数列表里，叫做显式对象形参。`photo.name()` 的 `photo` 就传给了 `self`。可别再写一遍 `photo.name(photo)`，你有几张照片要改名呀？

退回 C++20，这个函数可以这样写。

```cpp
std::string& name() & {
    return this->title;
}
```

两个 `&` 管的事情不一样。前一个说返回原来的字符串，后一个管调用者，`Photo{"temp"}.name()` 这种写法就不让用了。C++23 那个版本已经把调用者写成了 `Photo&`，不用再往后面补一个 `&`。函数体内也没有隐含的 `this` 供你用了，管他叫 `self` 还是 `photo` 都随你。

好，程序交付。第二天，看相册的同学找上门了。

```cpp
const Photo& album = photo;
std::cout << album.name();
```

我就看看叫什么名字，怎么连看都不让看了？

## 你到底想复读几遍？

`const Photo` 不能交给 `Photo&`。那再重载一个吧。顺便，假如传来的是一张马上准备扔掉的照片，我还想把名字搬走呢？

```cpp
std::string&       name()       &  { return title; }
const std::string& name() const &  { return title; }
std::string&&      name()       && { return std::move(title); }
const std::string&& name() const && { return std::move(title); }
```

最后一份也写出来，纯粹是为了让大家欣赏一下排列组合。真拿到 `const std::string&&` 去构造另一个字符串，通常还是拷贝。移动构造函数要的是能动的 `std::string&&`。

四个函数做的事情这么像，有没有可能，把调用者当作一个万能引用传进来，让他自己推导呢？

恭喜你，又发明了一遍开头那个 `this auto&& self`。来，挑第二行验算一次。`album` 是个只读左值，`decltype(self)` 是 `const Photo&`，`forward` 原样交还，只读照片里的 `title` 当然也只能读。最后带括号的 `return` 给出 `const std::string&`。

第三行更有意思。换成 `std::move(photo).name()`，这回 `decltype(self)` 是 `Photo&&`。可函数里面直接写 `self`，这个有名字的表达式偏偏又是左值！把函数体改成 `return (self.title);` 试试。下面完整程序里检查 `name()` 的四条 `static_assert`，前两条照过，后两条全挂了，连准备扔掉的照片也只能交出左值引用。现在知道 `std::forward<decltype(self)>(self)` 那一大串在忙什么了吧？

下面例子保留了两个版本。加括号的叫 `name`，最初没加括号的叫 `copy`。照原样跑一遍，你就能先后看到 `IMG_0001` 和 `moon`。

<!-- lab: 92_self -->

## 合并了四份重载，能不能顺便帮我把照片保存一下？

```cpp
auto saved = Photo{"sun"}.name();
// auto&& lost = Photo{"sun"}.name();
```

第一行趁这张临时照片还没销毁，先把名字拿出来，单独构造了一个字符串。第二行只接了个引用。`name()` 返回的引用可没法替临时照片续命，过了分号还拿 `lost` 去打印，就要出事了。

> {{ icon.detail }} 假如你只是嫌 `photo.title` 写起来太短，非得多写一对括号才过瘾，那这四份重载，连同那份漂亮的 C++23 模板，都可以省掉。直接访问公开成员，本来就有这四种效果。

[Sy Brand 当初为什么要把 this 写出来](https://devblogs.microsoft.com/cppblog/cpp23-deducing-this/) · [显式对象形参的提案](https://wg21.link/p0847r7)
