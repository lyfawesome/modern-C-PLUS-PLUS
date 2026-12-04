#include <initializer_list>
#include <iostream>
#include <type_traits>

int main()
{
    auto one{1};
    auto list = {1};
    static_assert(std::is_same_v<decltype(one), int>);
    static_assert(std::is_same_v<decltype(list), std::initializer_list<int>>);
    std::cout << one << ' ' << list.size() << '\n';
}
