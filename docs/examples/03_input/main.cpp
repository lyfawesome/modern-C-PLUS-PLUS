#include <charconv>
#include <iostream>
#include <string_view>
#include <system_error>

void show_count(std::string_view text)
{
    int value{};
    const auto [tail, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || tail != text.data() + text.size() || value < 0) {
        std::cout << text << ": invalid\n";
        return;
    }
    std::cout << text << ": " << value << " seats\n";
}

int main()
{
    show_count("12");
    show_count("12 seats");
    show_count("-1");
    show_count("999999999999999999999");
}
