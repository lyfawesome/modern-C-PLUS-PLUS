<!-- after: ## 动态多态的缺点 -->

还记得[游戏开发那一章](design_gamedev.md)的 `MoveMessage` 和 `JumpMessage` 吗？现在给游戏加个小功能，按下空格以后先别跳，录下来，等我按播放的时候再跳。

最先想到的恐怕是把这一句

```cpp
msg->accept(this);
```

改成

```cpp
recording.push_back(msg);
```

好，看看这个 `msg` 是哪来的。

```cpp
if (isKeyPressed(GLFW_KEY_SPACE)) {
    JumpMessage jm;
    send(&jm);
}
```

空格键刚松开？还没松开呢，出了右花括号，`jm` 就已经没了。下回播放，录像里只剩一堆指向已销毁对象的指针。

干脆用 `std::vector<Message>`，把 `jm` 本人拷进去？老版 `Message` 里有个纯虚函数 `accept`，根本没法构造 `Message` 对象。就算去掉 `= 0`，给 `accept` 写个空实现，按值拷贝成基类，派生类里那个起跳高度还有地方放吗？

可以在创建消息时就用 `make_unique<JumpMessage>()`，把所有权一路移交给 `vector<unique_ptr<Message>>`。还想拷贝录像呢？又可以去复习前面讲过的 `clone` 了。

> {{ icon.tip }} 同步处理原来的 `jm` 完全可以用虚函数。上一个例子多出来的分配，起因是我们既要把不同的对象放在一起，还要让它们活到将来。

<!-- after: ## visitor 模式 -->

既然目前只录两种动作，就告诉编译器是哪两种。为了看清楚数据怎么走，左右移动只记一维，跳跃只记本次要跳多高。

```cpp
struct MoveMessage { int dx; };
struct JumpMessage { int height; };
using Message = std::variant<MoveMessage, JumpMessage>;

std::vector<Message> recording{
    MoveMessage{2}, JumpMessage{3}, MoveMessage{-1}
};
```

这个 `Message` 自己就有足够的地方放下两种消息中较大的那一种，还能记住现在装的哪一种。把 `jm` 拷进去，局部变量销毁了，录像里的那份照样在。

那播放时怎么拿出来？先故意拿错。

```cpp
std::cout << std::get<MoveMessage>(recording[1]).dx;
```

下标 1 是第二条，跳跃。`get` 抛出 `std::bad_variant_access`。把这句注释掉再往下试。要是早知道这一条是跳跃，当然可以写 `get<JumpMessage>`。可我正是因为不知道录了什么，才想把录像打印出来呀！

```cpp
struct Print {
    void operator()(MoveMessage m) const { std::cout << "move " << m.dx << '\n'; }
    void operator()(JumpMessage m) const { std::cout << "jump " << m.height << '\n'; }
};

for (Message const& m : recording) {
    std::visit(Print{}, m);
}
```

`Print{}` 创建一个仿函数，`visit` 看 `m` 当前装着谁，就把谁交给这个仿函数。假如传的是第二条，效果相当于

```cpp
Print print;
print(std::get<JumpMessage>(recording[1]));  // jump 3
```

旧例按这个思路写完整时，`MoveMessage`、`JumpMessage` 要公开继承 `Message`，把 `accept` 的函数体放在 `MessageVisitor` 定义之后。以前是 `msg->accept(visitor)` 绕进 `JumpMessage::accept`，到了那里，`this` 才有 `JumpMessage*` 这个类型，才能选对 `visit(this)` 的重载。现在 `std::visit` 替你做了这件事。两套重载编译时都备好了，**播放到第几条、这一条该用哪个重载，还是运行时才知道**。

### 好像只顾着打印，忘了让小人动了

再写一个访问者，接着用原来那份录像。

```cpp
struct Player { int x = 0, peak = 0; };

struct Play {
    Player& player;
    void operator()(MoveMessage m) const { player.x += m.dx; }
    void operator()(JumpMessage m) const { player.peak = m.height; }
};

Player player;
for (Message const& m : recording) {
    std::visit(Play{player}, m);
}
```

`Play{player}` 每次都新建一个临时对象，那岂不是每走一步，人物就从原点重新出发？

看清楚，每次新建的是 `Play`。它的成员 `Player&` 始终引用循环外面那一个 `player`。第一条把 `x` 从 0 加到 2，第二条把 `peak` 设成 3，第三条接着从 2 减到 1。配套程序最后打印 `x=1 peak=3`。

不信就把 `Player&` 的 `&` 删了。编译器先不答应了！这回 `player` 是 `Play` 自己的成员，`const` 成员函数里不能改它。再把 `Play` 里两个 `operator()` 尾巴上的 `const` 去掉，能跑了，打印 `x=0 peak=0`。每回刚改好副本，出了那一行，副本就跟着临时对象一起没了。

<!-- lab: 71_visit -->

现在往 `variant` 的候选名单里加个 `PauseMessage`。一条暂停都没录过，`visit` 就报编译错误了。因为对这个新类型，`Print` 和 `Play` 都没法调用。给 `Play` 添个空的 `void operator()(PauseMessage) const {}`，表明暂停时不移动。`Print` 还得老老实实添上打印暂停的那一行。

原来的访问者提供了默认空实现，忘了写也能编译。这一版可以故意不写兜底重载，让编译器帮忙找漏网之鱼。反过来，插件作者要在你发布以后再定义新消息，名单里可没法事先写上他的类型。

### 连 `visit` 都嫌麻烦？

假如只要统计走过几次，跳过几次，干脆分成两个数组，分别问 `size()`，一次 `visit` 都用不着。可是让你重放刚才那段录像，跳跃是在向右走之后，还是向左走之后？分开存，先后次序丢了。

换一个真适合拆的例子。有三辆小车，每辆有速度和条码。每帧数一遍速度大于 15 的有几辆，只有点开详情才看条码。

```cpp
struct Cart { int speed; std::uint64_t barcode; };
std::array carts{Cart{10, 8001}, Cart{26, 8002}, Cart{19, 8003}};
int result = 0;
for (auto const& c : carts) {
    result += c.speed > 15;
}
```

用笔圈一下循环实际读了哪些成员。再把圈出来的放到一块儿。

```cpp
std::array speeds{10, 26, 19};
std::array<std::uint64_t, 3> barcodes{8001, 8002, 8003};
result = 0;
for (int v : speeds) {
    result += v > 15;
}
```

原来相邻两个速度相隔 `sizeof(Cart)` 字节，现在只隔 `sizeof(int)`。两种写法都数出 2 辆。哪一种快，得换成实际规模测。倒是有一件事马上可以试出来，单独给 `speeds` 排个序，最快的车就从 8002 变成 8003 了。拆开存的时候，连同一辆车的两项数据怎么保持对应也归你管。

<!-- lab: 23_data -->

[小彭老师的游戏设计模式课](https://www.bilibili.com/video/BV1Dm421M7Pz/) · [Axel Naumann 的 variant 提案](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0088r3.html) · [visit 对各个分支的要求](https://eel.is/c++draft/variant.visit) · [Richard Fabian 讲数据布局](https://www.dataorienteddesign.com/dodbook/node9.html)
