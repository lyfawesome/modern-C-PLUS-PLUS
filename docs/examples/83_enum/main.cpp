#include <iostream>
#include <meta>
#include <string_view>

enum class Ticket { single = 1, weekly = 7, week_pass = 7, monthly = 30 };

std::string_view name_of(Ticket value)
{
    template for (constexpr auto item :
                  std::define_static_array(std::meta::enumerators_of(^^Ticket))) {
        if (value == [:item:]) {
            return std::meta::identifier_of(item);
        }
    }
    return "?";
}

int main()
{
    std::cout << std::meta::identifier_of(^^Ticket::week_pass) << '\n';
    for (int code : {1, 7, 30, 2}) {
        std::cout << code << ' ' << name_of(static_cast<Ticket>(code)) << '\n';
    }
}
