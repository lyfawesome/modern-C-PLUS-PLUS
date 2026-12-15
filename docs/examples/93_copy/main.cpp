#include <iostream>
#include <type_traits>
#include <utility>

void clear(int&& n)
{
    n = 0;
    std::cout << "inside " << n;
}

int main()
{
    int i = 42;
    static_assert(std::is_same_v<decltype(auto(i)), int>);
    static_assert(std::is_same_v<decltype(std::move(i)), int&&>);
    clear(auto(i));
    std::cout << " outside " << i << '\n';
    clear(std::move(i));
    std::cout << " outside " << i << '\n';
}
