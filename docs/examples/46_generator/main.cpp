#include <generator>
#include <iostream>

std::generator<int> checkpoints()
{
    co_yield 5;
    co_yield 7;
}

int main()
{
    for (const int value : checkpoints()) {
        std::cout << value << '\n';
    }
}
