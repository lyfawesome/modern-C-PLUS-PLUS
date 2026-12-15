#include <chrono>
#include <iostream>

using namespace std::chrono;

year_month_day renewal(year_month_day first, months offset)
{
    auto next = first + offset;
    if (!next.ok()) {
        return next.year() / next.month() / last;
    }
    return next;
}

void show(year_month_day date)
{
    std::cout << int{date.year()} << '-' << unsigned{date.month()} << '-'
              << unsigned{date.day()} << " ok=" << date.ok() << '\n';
}

int main()
{
    auto jan = 2024y / January / 31;
    show(jan + months{1});
    auto feb = renewal(jan, months{1});
    show(feb);
    show(renewal(feb, months{1}));
    show(renewal(jan, months{2}));
}
