#include <functional>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

struct Delay {
    int minutes;
    std::string operator()() const
    {
        return "delay " + std::to_string(minutes) + " min";
    }
};

int main()
{
    std::vector<std::function<std::string()>> announcements;
    std::string stop{"oak"};
    announcements.emplace_back([name = std::move(stop)] { return "next: " + name; });
    announcements.emplace_back(Delay{5});
    for (const auto& announce : announcements) {
        std::cout << announce() << '\n';
    }
}
