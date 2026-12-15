#include <iostream>
#include <utility>

std::pair<int, int> foo(int a, int b)
{
    return {a, b};
}

int main()
{
    int i = 5;
    auto [a, b] = foo(i++, i++);  // C++17 or later
    const bool allowed = (a == 5 && b == 6) || (a == 6 && b == 5);
    std::cout << "allowed=" << allowed << " i=" << i << '\n';

    i = 5;
    auto next = [&i] { return i++; };
    int first = next();
    int second = next();
    auto [left, right] = foo(first, second);
    std::cout << left << ' ' << right << '\n';
}
