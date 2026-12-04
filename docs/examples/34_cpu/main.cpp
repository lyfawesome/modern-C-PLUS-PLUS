#include <array>
#include <iostream>

int main()
{
    const std::array input{1, 2, 3, 4, 5};
    for (const int value : input) {
        std::cout << value * 2 << '\n';
    }
}
