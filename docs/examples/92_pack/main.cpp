#include <iostream>

bool pass(int score)
{
    std::cout << score << ' ';
    return score >= 60;
}

template<class... T>
bool qualified(T... scores)
{
    return (pass(scores) && ...);
}

template<class... T>
auto total(T... scores)
{
    return (0 + ... + scores);
}

int main()
{
    std::cout << std::boolalpha;
    std::cout << qualified(80, 59, 100) << '\n';
    std::cout << qualified(80, 60, 100) << '\n';
    std::cout << qualified() << '\n';
    std::cout << total(80, 59, 100) << ' ' << total() << '\n';
}
