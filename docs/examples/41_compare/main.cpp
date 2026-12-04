#include <algorithm>
#include <array>
#include <compare>
#include <iostream>

struct Departure {
    int hour;
    int minute;
    auto operator<=>(const Departure&) const = default;
};

int main()
{
    std::array times{Departure{10, 5}, Departure{9, 50}, Departure{10, 0}};
    std::ranges::sort(times);

    for (const auto time : times) {
        std::cout << time.hour << ':' << (time.minute < 10 ? "0" : "")
                  << time.minute << '\n';
    }
    std::cout << "first earlier=" << ((times.front() <=> times.back()) < 0) << '\n';
}
