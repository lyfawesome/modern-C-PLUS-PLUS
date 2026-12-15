上面的求根公式写错了吗？没写错。你把它翻译成 Python，连着算三道题看看。

```python
from math import sqrt

def solve(a, b, c):
    d = sqrt(b*b - 4*a*c)
    return ((-b + d)/(2*a), (-b - d)/(2*a))

print(solve(1, -3, 2))     # (2.0, 1.0)
print(solve(1, -5, 6))     # (3.0, 2.0)
print(solve(1, "-3", 2))   # TypeError
```

第三题的系数是从文本框里读来的。屏幕上也写着 -3，只可惜乘法还没学会两个字符串怎么相乘。假如这一批有 $N$ 道题，恰好最后一道才从文本框里读，那就算到最后一道才报错。

换成 C++ 呢？

```cpp
std::pair<double, double> solve(double a, double b, double c) {
    double d = std::sqrt(b*b - 4*a*c);
    return {(-b + d)/(2*a), (-b - d)/(2*a)};
}

solve(1, "-3", 2);  // 编译出错
solve(0,   -3, 2);  // 编译通过
```

把两次调用放到 `main` 里，先把第一句注释掉。咦，第二句怎么放过去了？`0` 是个 `int`，转成 `double` 又不费事。至于二次项系数不能为零，求实根还得保证判别式非负，函数声明里哪儿写了这两条？

## 不要去指挥下面怎么做？

把上面那句口号翻译成代码。现在只处理系数不大的小整数，题目保证有实根。界面上有个“求解”按钮，点一下就显示答案。

```cpp
void onClick(double a, double b, double c) {
    if (a == 0) {
        show(-c / b);       // 一次方程，暂且假定 b 不为零
    } else {
        auto [x, y] = solve(a, b, c);
        show(x, y);
    }
}
```

很好。现在按回车也能求解。

```cpp
void onEnter(double a, double b, double c) {
    auto [x, y] = solve(a, b, c);
    show(x, y);
}
```

输入 `0, -3, 2`，点一下鼠标。`-3x + 2 = 0`，答案是 $2/3$。再按一下回车，`solve` 里两个分母全成了 0。

同一个方程，鼠标会算，键盘不会算。建议更换键盘。

其实把鼠标那一份改名叫 `solveAndShow`，两边都调用它，已经修好了。再来个要求，批改作业，一口气算一万道，结果写到文件里。

坏了，`show` 也跟着调了一万次。看来“求解”和“显示”还得拆开。先看求解这边究竟有几种答案。

```cpp
struct OneRoot { double x; };
struct TwoRoots { double x, y; };
struct NoRoot {};
struct AllReal {};

using Answer = std::variant<OneRoot, TwoRoots, NoRoot, AllReal>;

Answer solveReal(double a, double b, double c) {
    if (a == 0) {
        if (b != 0) return OneRoot{-c / b};
        if (c != 0) return NoRoot{};
        return AllReal{};
    }
    double d = b*b - 4*a*c;
    if (d < 0) return NoRoot{};
    if (d == 0) return OneRoot{-b / (2*a)};
    auto [x, y] = solve(a, b, c);
    return TwoRoots{x, y};
}
```

再敲一次回车，这回让回车键和鼠标都调用 `solveReal`。`a` 为 0，`b` 不为 0，得到 `OneRoot{2.0 / 3}`，根本走不到 `sqrt`。那要是连 `b` 也是 0 呢？

```cpp
auto r = solveReal(0, 0, 2);  // 2 = 0
std::cout << std::holds_alternative<NoRoot>(r) << ' ';
r = solveReal(0, 0, 0);       // 0 = 0
std::cout << std::holds_alternative<AllReal>(r) << '\n';
```

两次都打印 1。`<variant>` 里的 `holds_alternative<T>` 问的是，眼下装着的是不是 `T`？`NoRoot` 和 `AllReal` 连一个成员都没有，靠类型就把“一个解都没有”和“填什么数都行”分清楚了。

这里的 `variant` 表示四种答案只装一种。鼠标、键盘都能把答案交给显示函数，批改作业的程序能把答案交给判卷函数。以后要改求根公式，搜 `solve` 就能找到。要把小数显示为分数，就不用到 `sqrt` 旁边翻代码了。

> {{ icon.tip }} 这里特意把输入限在小整数，只讨论分工。一般浮点系数还会有舍入、溢出，以及两个很接近的数相减损失精度等问题。

## 要是连什么时候做都不知道呢

例如游戏里，按一下 A 让第二个小人向左移动两格。

```cpp
world[1].x -= 2;
```

加个录像功能。播放的时候总不能请当事人再来按一遍 A 吧？录下“第二个，向左两格”就可以了。

```cpp
struct Command { int entity; int delta; };

std::vector<Command> inputs{{1, -2}, {0, 3}, {1, 4}};
for (auto const& cmd : inputs) {
    apply(world, cmd);
}
```

`apply` 先用 `cmd.entity` 找到小人，再把 `cmd.delta` 加到他的 `x` 上。两个人从 0、10 出发，第二个先到 8，第一个到 3，第二个再到 12。

展开下面的 `21_design`，把 `main` 里的循环抄两遍，最后的打印语句仍然只写一次。第二遍结束时打印什么？`6 14`！怎么录像放一次，小人还往前跑一截？得先把 `world` 恢复成 `{{0}, {10}}`，再放同一份 `inputs`，才能重现刚才的 `3 12`。

<!-- lab: 21_design -->

[Robert Nystrom 讲命令模式](https://github.com/munificent/game-programming-patterns/blob/master/book/command.markdown)的时候，还让电脑控制的角色也发这种命令。等你真有了两个输入来源，再看这个只有两个 `int` 的结构体，就知道它能省下哪几份代码了。

上面把四种答案全写在 `Answer` 里了。假如轮到你写一个喂宠物的函数，别人明天要添一种什么宠物你根本不知道，难道还得请他来改你的头文件？[下一章](design_virtual.md)就来试试。
