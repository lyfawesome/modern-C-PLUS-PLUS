#include <iostream>

constexpr int boxes_for(int items)
{
    return items / 6 + (items % 6 != 0);
}

consteval int declared_capacity(int rows)
{
    return rows * 6;
}

constinit int remaining = declared_capacity(4);

int main()
{
    constexpr int opening = declared_capacity(4);
    static_assert(boxes_for(0) == 0);
    static_assert(boxes_for(6) == 1);
    static_assert(boxes_for(7) == 2);
    static_assert(boxes_for(12) == 2);
    const int sold = remaining - 5;
    remaining -= sold;
    std::cout << "opened=" << opening << " left=" << remaining
              << " boxes=" << boxes_for(remaining) << '\n';
}
