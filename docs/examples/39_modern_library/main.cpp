#include <array>
#include <functional>
#include <iostream>
#include <memory>
#include <ranges>
#include <string_view>
#include <vector>

int main()
{
    const std::array<std::string_view, 3> stops{"oak", "hill", "river"};
    const std::array seats{2, 5};
    std::move_only_function<int(int)> add =
        [reserve = std::make_unique<int>(1)](int seats) { return seats + *reserve; };

    const auto expanded = seats | std::views::transform([&add](int n) { return add(n); });
    const auto snapshot = std::ranges::to<std::vector>(expanded);
    for (const auto [stop, count] : std::views::zip(stops, snapshot)) {
        std::cout << stop << ": " << count << '\n';
    }
    std::cout << "listed=" << snapshot.size() << '\n';
}
