#include <functional>
#include <iostream>

using Rule = int (*)(int);

int double_points(int current)
{
    return 2 * current;
}

template<class Function>
int apply(int value, Function rule)
{
    return std::invoke(rule, value);
}

int main()
{
    const Rule special = &double_points;
    int bonus{3};
    const auto add_bonus = [bonus](int value) { return value + bonus; };
    bonus = 8;
    std::cout << apply(5, special) << ' ' << apply(5, add_bonus) << '\n';
}
