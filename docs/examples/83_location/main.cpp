#include <iostream>
#include <source_location>
#include <string>
#include <utility>

using Site = std::source_location;

struct Report {
    std::string message;
    Site site;
};

Report report(std::string text, Site site = Site::current())
{
    return {std::move(text), site};
}

Report wrong(int left)
{
    return report("left=" + std::to_string(left));
}

Report stock(int left, Site site = Site::current())
{
    return report("left=" + std::to_string(left), site);
}

int main()
{
    constexpr auto here = __LINE__ + 1;
    auto a = wrong(3);
    constexpr auto there = __LINE__ + 1;
    auto b = stock(2);
    std::cout << a.message << " caller=" << (a.site.line() == here) << '\n';
    std::cout << b.message << " caller=" << (b.site.line() == there) << '\n';
}
