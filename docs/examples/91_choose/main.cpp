#include <functional>
#include <iostream>
#include <type_traits>

template<class F>
void test(F func)
{
    std::cout << func(2) << ' ' << func(3) << '\n';
}

void compare(bool ok)
{
    auto twice = [](int i) { return 2 * i; };
    auto triple = [](int i) { return 3 * i; };

    if (ok) test(twice);
    else test(triple);

    using Function = int (*)(int);
    Function selected = ok ? +twice : +triple;
    static_assert(std::is_same_v<decltype(ok ? +twice : +triple), Function>);
    test(selected);

    int scale = ok ? 2 : 3;
    auto multiply = [scale](int i) { return scale * i; };
    std::function<int(int)> later = multiply;
    auto borrowed = [&scale](int i) { return scale * i; };
    scale = 100;
    test(later);
    test(borrowed);
}

int main()
{
    compare(true);
    compare(false);
}
