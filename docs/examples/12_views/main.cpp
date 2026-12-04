#include <array>
#include <iostream>
#include <span>
#include <string>
#include <string_view>

int sum(std::span<const int> values)
{
    int total{};
    for (const int value : values) {
        total += value;
    }
    return total;
}

std::string_view route_name(std::string_view label)
{
    return label.substr(0, label.find(':'));
}

int main()
{
    const std::array values{7, 2, 9};
    const std::span all{values};
    std::cout << "tail sum=" << sum(all.subspan(1)) << '\n';

    std::string owner{"oak:morning"};
    const std::string_view name = route_name(owner);
    owner[0] = 'O';
    std::cout << name << '\n';
    const std::string saved{name};
    owner = "river:evening";
    std::cout << saved << '\n';
}
