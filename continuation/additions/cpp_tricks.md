<!-- after: ## map + any 外挂属性 -->

菜单插件想存一点额外资料。一份写 `seats = 3`，另一份还写 `color = "blue"`。要么都先转字符串？等你在后面调用 `std::stoi("blue")` 收到 `std::invalid_argument`，就知道这种省事最后省到了谁头上。

```cpp
#include <any>
#include <iostream>
#include <map>
#include <string>

int main()
{
    std::map<std::string, std::any> props{
        {"seats", 3}, {"color", std::string{"blue"}}
    };
    for (const char* key : {"seats", "color", "ghost"}) {
        auto it = props.find(key);
        if (it == props.end()) {
            std::cout << key << ": absent\n";
        } else if (const auto* n = std::any_cast<int>(&it->second)) {
            std::cout << key << ": " << *n << '\n';
        } else {
            std::cout << key << ": wrong type\n";
        }
    }
}
```

第一关用 `find` 找名字。没找到就完了，表里不会凭空多出一个 `ghost`。第二关请 `any_cast<int>` 看实际类型。给它地址的这个版本失败时返回空指针，因此 `color` 存在，仍得报 `wrong type`。换成 `props[key]` 来取一个缺失的名字，空的 `any` 就会被插入，下一次找的时候，缺失和类型不对挤到了一起。

保存为 `props.cpp`，`g++ -std=c++17 props.cpp -o props` 后运行。输出 `seats: 3`、`color: wrong type` 和 `ghost: absent`。如果所有属性在编译时就已经知道，写一个结构体。省掉这一层检测的同时，键名拼错也不会等到用户第一次打开菜单才知道。[WG21 的 any 提案](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2013/n3804.html)

<!-- after: ## ADL 机制实现静态多态 -->

写一个通用的 `draw(item)`。它里面只知道叫 `paint(item)`。先实现一个属于 `ui` 的按钮，看看 `draw` 怎么找到按钮的画法。

```cpp
#include <iostream>

namespace ui {
struct Button {};

void paint(Button)
{
    std::cout << "button\n";
}
}

template<class T>
void draw(T item)
{
    paint(item);
}

int main()
{
    draw(ui::Button{});
}
```

全局根本没有 `paint`，程序仍然打印 `button`。调用没有写命名空间，编译器查找时也会考虑实参类型关联的命名空间。所以传入 `ui::Button`，它去 `ui` 找到了 `paint`。实参依赖查找，英文缩写 ADL。

试着把 `paint(item)` 写成 `::paint(item)`。多了两个冒号，编译器只按你指定的全局作用域找，立刻抱怨根本没这个名字。直接写 `ui::paint(item)` 当然能认出按钮，将来给别的命名空间加画法时，你又得回来改这份「通用」的模板。

另存为 `draw.cpp`，用 `g++ -std=c++17 draw.cpp -o draw` 对照看两次编译结果。[Arthur O’Dwyer 拿 swap 讲同一条查找规则](https://quuxplusone.github.io/blog/2020/07/11/the-std-swap-two-step/)
