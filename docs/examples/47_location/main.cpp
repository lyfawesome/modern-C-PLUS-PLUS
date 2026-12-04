#include <cstdint>
#include <iostream>
#include <source_location>
#include <string_view>

struct Report {
    std::string_view message;
    std::source_location site;
};

Report report(std::string_view message,
              std::source_location site = std::source_location::current())
{
    return {message, site};
}

int main()
{
    constexpr auto call_line = static_cast<std::uint_least32_t>(__LINE__ + 1);
    const auto note = report("stock too low");
    std::cout << note.message << '\n'
              << "at caller=" << (note.site.line() == call_line) << '\n';
}
