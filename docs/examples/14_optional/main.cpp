#include <array>
#include <iostream>
#include <optional>
#include <string_view>

std::optional<int> platform(std::string_view name)
{
    constexpr std::array<std::string_view, 2> stops{"oak", "hill"};
    for (int index = 0; index < 2; ++index) {
        if (stops[static_cast<std::size_t>(index)] == name) {
            return index + 1;
        }
    }
    return std::nullopt;
}

int main()
{
    if (const auto found = platform("oak")) {
        std::cout << "platform=" << *found << '\n';
    }
    std::cout << "unknown=" << platform("river").value_or(0) << '\n';
}
