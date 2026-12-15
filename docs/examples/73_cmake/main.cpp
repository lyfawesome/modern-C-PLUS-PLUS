#include <array>
#include <iostream>
#include "sum.hpp"

int main()
{
    const std::array a{1, 2, 3};
    const int s = sum(a);
    std::cout << s << '\n';
    return s == 6 ? 0 : 1;
}
