#include <iostream>

struct Length {
    explicit Length(int n) : value(n) {}
    int value;
};

int operator*(Length a, Length b)
{
    return a.value * b.value;
}

auto square(auto x) { return x * x; }

template<class T>
auto spelled_out(T x) { return x * x; }

template<class T>
auto old_square(T x) -> decltype(T() * T()) { return x * x; }

template<class T>
constexpr bool accepted = requires(T x) { old_square(x); };

int main()
{
    Length side{3};
    std::cout << square(side) << ' ' << spelled_out(side) << '\n';
    std::cout << accepted<int> << ' ' << accepted<Length> << '\n';
    // std::cout << old_square(side);  // No Length() constructor.
}
