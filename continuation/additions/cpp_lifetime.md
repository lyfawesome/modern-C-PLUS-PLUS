<!-- after: ## 临时变量的生命周期是一行 -->

两段程序都把最后得到的东西叫 `const std::string& s`。别只盯这个类型。第一段把局部引用直接绑在临时 `string` 上，临时对象随这个引用的作用域活着。第二段里，临时对象先绑给 `identity` 的引用形参。函数只是把这个引用交回来。原来的临时对象到了调用所在完整表达式末尾就销毁，跟它又起了几个名字无关。名字还叫 `s`，数据已经没有了。

同样的事也会出现在 `string_view`。实验的 `route_name(owner)` 取冒号前面的一段。把 `owner[0]` 改成 `'O'`，视图立刻读成 `Oak`。视图从哪里拿到的那份拷贝？没有拷贝。随后先用 `const std::string saved{name}` 把文字存一份，才能大方地给 `owner` 换成 `river:evening`，并且还读得出 `Oak`。倘若最后还打印旧 `name`，运行碰巧有字也不能当成正确。

<!-- lab: 12_views -->

<!-- append -->

## 基类只负责说话，析构为什么也要 `virtual`？

程序有 `Welcome` 和 `Closed`，都放进 `std::vector<std::unique_ptr<Banner>>`。喊 `banner.text()`，当然会挑各自的 `override`。容器销毁时，每个智能指针还是通过 `Banner*` 去删除对象。这个接口既然允许那样删除，基类析构就应该公开且为虚函数。写 `virtual ~Banner() = default;`，让实际派生对象从自己的析构开始。两句台词印对了，只能验出 `text()` 选对了对象。析构得再检查一回。

上文说定义析构要想起另外四个操作，这条提醒值得留着。是否真的都删，看成员和所有权。能把资源交给 `string`、`vector` 或合适的智能指针，常常连自己的析构都可以省。像 `Banner` 这样专为通过基类销毁而写默认析构，才需要先解决虚析构这件事。

<!-- lab: 19_virtual -->

[Abseil · 引用什么时候延长寿命](https://abseil.io/tips/107) · [Core Guidelines · 基类析构](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-dtor-virtual)
