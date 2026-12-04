#include <iostream>
#include <string_view>

int main()
{
    const std::u8string_view composed = u8"\u00E9";
    const std::u8string_view combined = u8"e\u0301";
    const std::u32string_view combined_points = U"e\u0301";

    std::cout << "utf8 units=" << composed.size() << ',' << combined.size() << '\n';
    std::cout << "utf32 units=" << combined_points.size()
              << " equal_bytes=" << (composed == combined) << '\n';
    for (std::size_t index = 0; index < combined.size(); ++index) {
        std::cout << (index == 0 ? "" : " ") << static_cast<unsigned>(combined[index]);
    }
    std::cout << '\n';
}
