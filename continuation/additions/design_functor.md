<!-- end: ### 模板传仿函数的缺陷 -->

先别急着请 `std::function` 出来救场。刚才编译器究竟在反对哪件事？

```cpp
test(ok ? twice : triple);
```

你一直在怀疑 `test` 的模板参数推导有问题。好，把 `test` 删掉。

```cpp
auto f = ok ? twice : triple;
```

居然还是编不过！`test` 都已经被你开除了，这回总不能再怪人家了吧。

刚才两个仿函数分别属于 `twice_t` 和 `triple_t`，三目运算符得先给表达式确定一个结果类型。这俩类谁也转不成谁。同样的选择，换个地方做呢？

```cpp
if (ok) test(twice);
else    test(triple);
```

居然又行了。编译时各自实例化一份 `test`，运行时再选走哪条分支。**类型在编译期确定，走哪一条路依然可以在运行期决定。**

<!-- end: ### 万能的 function 容器 -->

那什么时候真的需要找个统一的类型呢？你要先把选好的函数保存下来，过一会儿再用。

```cpp
auto twice  = [](int i) { return 2 * i; };
auto triple = [](int i) { return 3 * i; };
using Function = int (*)(int);
Function selected = ok ? +twice : +triple;
test(selected);
```

等等，`twice` 前面怎么多了个加号？你想把函数加到谁身上去？

这是**一元**加号。这里两个 lambda 都没捕获东西，可以转换成同一种函数指针。写个 `+` 让这个转换先发生，三目运算符拿到的两边就已经是同一种指针了。嫌这个写法太怪，直接写 `Function a = twice;` 和 `Function b = triple;` 也一样。原来那两个普通仿函数可没有自动提供这种转换。

把两个加号删掉，甚至把左边的 `Function` 换成 `auto`，居然也能过！这两个无捕获的 lambda 签名一样，内建的条件运算符自己也能找出这条转换的路。写上加号，只是为了让你看清楚，轮到做选择时，摆在面前的可以是两个指针。

接着把倍数也交给用户指定。

```cpp
int scale = ok ? 2 : 3;
auto multiply = [scale](int i) { return scale * i; };
// Function selected = multiply;  // 编译出错
std::function<int(int)> later = multiply;
scale = 100;
test(later);
```

同一段乘法代码，保存的时候有时要记着 2，有时要记着 3。单独一个普通函数指针里，哪有地方让你顺便塞个 `scale`？

`std::function` 在这里存下了那份闭包。`[scale]` 又是在创建闭包的时候把倍数拷贝进去的。后来把外面那个 `scale` 改成 100，`test(later)` 照样打印 `4 6` 或 `6 9`。你要是改成 `[&scale]` 呢？在这个局部变量还活着的例子里，两次都会得到 `200 300`。

> {{ icon.detail }} 所以“任何仿函数”还得打个折扣。`std::function` 自己能拷贝，装进去的目标也得能拷贝。试试把一个 `unique_ptr` 移进闭包，这回可以考虑 C++23 的 `std::move_only_function`。

<!-- lab: 91_choose -->

<!-- append -->

> {{ icon.detail }} 上面做性能比较时，还要把“有没有动态分配”和“是不是虚调用”分开。例如把 `DogPet dog;` 写在局部，传 `dog` 的引用，也可以调虚函数。反过来，`std::function` 装一个很大的闭包，就可能申请内存。小对象能省掉哪些分配，跟你用的实现和对象类型有关。有兴趣可以接着看[类型擦除到底存了什么](design_erasure.md)。

[LearnCpp 的 lambda 示例](https://www.learncpp.com/cpp-tutorial/introduction-to-lambdas-anonymous-functions/) · [标准对 function 构造的要求](https://eel.is/c++draft/func.wrap.func.con)
