#include <algorithm>
#include <array>
#include <iostream>
#include <optional>
#include <span>

std::optional<int> find_max(std::span<int const> a)
{
    if (a.empty()) {
        return std::nullopt;
    }
    return *std::max_element(a.begin(), a.end());
}

int main()
{
    std::array data{99, 7, 2, 9, 88};
    auto body = std::span{data}.subspan(1, 3);
    std::cout << find_max(data).value() << ' ' << find_max(body).value() << '\n';
    body[0] = 12;
    std::cout << data[1] << ' ' << find_max(body).value() << '\n';
    std::cout << find_max(body.first(0)).has_value() << '\n';
}
