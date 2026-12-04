#include <iostream>
#include <string_view>

constexpr std::string_view which_path()
{
    if consteval {
        return "constant";
    } else {
        return "ordinary";
    }
}

int main()
{
    constexpr auto label = which_path();
    std::cout << label << '\n' << which_path() << '\n';
}
