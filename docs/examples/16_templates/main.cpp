#include <array>
#include <cstddef>
#include <iostream>

template<class T, std::size_t N>
T first_or(const std::array<T, N>& items, T fallback)
{
    if constexpr (N > 0) {
        return items.front();
    } else {
        return fallback;
    }
}

template<class... Values>
auto total(Values... values)
{
    return (0 + ... + values);
}

int main()
{
    const std::array seats{5, 9};
    const std::array<int, 0> none{};
    std::cout << first_or(seats, -1) << ' ' << first_or(none, -1) << '\n';
    std::cout << total(2, 3, 4) << ' ' << total() << '\n';
}
