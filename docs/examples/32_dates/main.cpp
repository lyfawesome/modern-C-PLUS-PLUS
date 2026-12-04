#include <chrono>
#include <iostream>

int main()
{
    using namespace std::chrono;
    constexpr auto start = 2024y / February / 28;
    constexpr auto invalid = 2023y / February / 29;
    static_assert(start.ok());
    static_assert(!invalid.ok());

    constexpr sys_days day_point{start};
    constexpr year_month_day end{day_point + days{2}};
    std::cout << int{end.year()} << '-' << unsigned{end.month()}
              << '-' << unsigned{end.day()} << '\n';
    std::cout << "invalid rejected=" << !invalid.ok() << '\n';
}
