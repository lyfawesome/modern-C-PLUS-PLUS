#include <algorithm>
#include <concepts>
#include <iostream>
#include <ranges>
#include <span>
#include <vector>

int main()
{
    static_assert(std::same_as<
        decltype(std::ranges::find(std::vector{2, 5, 7}, 5)),
        std::ranges::dangling>);

    const std::vector values{2, 5, 7};
    const auto found = std::ranges::find(std::span{values}, 5);
    if (found != std::span{values}.end()) {
        std::cout << *found << '\n';
    } else {
        return 1;
    }
}
