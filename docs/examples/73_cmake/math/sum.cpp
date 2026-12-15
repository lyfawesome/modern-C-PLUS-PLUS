#include "sum.hpp"

int sum(std::span<const int> a)
{
    int result = 0;
    for (int i : a) result += i;
    return result;
}
