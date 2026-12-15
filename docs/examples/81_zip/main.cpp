#include <array>
#include <iostream>
#include <ranges>
#include <string_view>
#include <vector>

int main()
{
    namespace views = std::views;
    const std::array<std::string_view, 3> names{"oak", "hill", "river"};
    std::array seats{2, 0, 5};
    auto positive = [](int n) { return n > 0; };

    for (auto [name, n] : views::zip(names, seats | views::filter(positive))) {
        std::cout << "wrong " << name << ' ' << n << '\n';
    }

    auto rows = views::zip(names, seats);
    auto available = rows | views::filter([](auto row) {
        auto [name, n] = row;
        return n > 0;
    });
    for (auto [name, n] : available) {
        std::cout << "right " << name << ' ' << n << '\n';
    }

    auto extra = seats | views::transform([](int n) { return n + 1; });
    auto saved = std::ranges::to<std::vector>(extra);
    for (auto [name, n] : rows) {
        if (name == "oak") {
            --n;
        }
    }
    std::cout << "seats=" << seats[0] << " view=" << extra[0]
              << " saved=" << saved[0] << '\n';
}
