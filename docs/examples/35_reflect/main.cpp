#include <iostream>
#include <meta>

enum class Ticket { single, weekly };

int main()
{
    constexpr auto field = ^^Ticket::weekly;
    constexpr Ticket value = [:field:];
    static_assert(value == Ticket::weekly);
    std::cout << std::meta::identifier_of(field) << '\n';
}
