#include <iostream>
#include <utility>

void print(int&)  { std::cout << 'L'; }
void print(int&&) { std::cout << 'R'; }

void relay(auto&& x)
{
    print(x);
}

void relay_move(auto&& x)
{
    print(std::move(x));
}

void relay_forward(auto&& x)
{
    print(std::forward<decltype(x)>(x));
}

int main()
{
    int i = 42;
    std::cout << "direct  ";
    print(i);
    print(42);
    std::cout << "\nplain   ";
    relay(i);
    relay(42);
    std::cout << "\nmove    ";
    relay_move(i);
    relay_move(42);
    std::cout << "\nforward ";
    relay_forward(i);
    relay_forward(42);
    std::cout << '\n';
}
