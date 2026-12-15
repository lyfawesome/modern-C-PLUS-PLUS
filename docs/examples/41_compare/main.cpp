#include <algorithm>
#include <array>
#include <compare>
#include <iostream>

struct Departure {
    int hour;
    int minute;
    auto operator<=>(const Departure&) const = default;
};

struct MinuteFirst {
    int minute;
    int hour;
    auto operator<=>(const MinuteFirst&) const = default;
};

void print(const auto& times)
{
    for (const auto time : times) {
        std::cout << time.hour << ':' << (time.minute < 10 ? "0" : "")
                  << time.minute << '\n';
    }
}

int main()
{
    std::array times{Departure{10, 5}, Departure{9, 50}, Departure{10, 0}};
    std::ranges::sort(times);
    print(times);
    std::cout << "first earlier=" << ((times.front() <=> times.back()) < 0) << '\n';
    std::array other{MinuteFirst{5, 10}, MinuteFirst{50, 9}, MinuteFirst{0, 10}};
    std::ranges::sort(other);
    print(other);
    std::ranges::sort(other, {}, [](const MinuteFirst& t) {
        return t.hour * 60 + t.minute;
    });
    print(other);
}
