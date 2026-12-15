#include <functional>
#include <iostream>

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
    test(selected);

    int scale = ok ? 2 : 3;
    auto multiply = [scale](int i) { return scale * i; };
    std::function<int(int)> later = multiply;
    scale = 100;
    test(later);
}

int main()
{
    compare(true);
    compare(false);
}
