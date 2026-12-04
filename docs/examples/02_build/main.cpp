#include <iostream>

int main()
{
    constexpr int rows{4};
    constexpr int seats_per_row{6};
    std::cout << rows * seats_per_row << " seats\n";
}
