#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <ranges>
#include <string_view>

struct Trip {
    std::string_view name;
    int seats;
};

int main()
{
    std::array trips{Trip{"oak", 2}, Trip{"river", 0}, Trip{"hill", 5}};
    std::ranges::sort(trips, std::ranges::greater{}, &Trip::seats);

    int minimum{2};
    auto names = trips
        | std::views::filter([minimum](const Trip& trip) { return trip.seats >= minimum; })
        | std::views::transform([](const Trip& trip) { return trip.name; });

    for (const auto name : names) {
        std::cout << name << '\n';
    }
}
