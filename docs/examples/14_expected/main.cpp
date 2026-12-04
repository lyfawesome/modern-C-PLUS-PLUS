#include <charconv>
#include <expected>
#include <iostream>
#include <string_view>
#include <system_error>

enum class CountError { malformed, out_of_range };

[[nodiscard]] std::expected<int, CountError> count(std::string_view field)
{
    if (field.empty()) {
        return std::unexpected{CountError::malformed};
    }
    int value{};
    const auto end = field.data() + field.size();
    const auto [next, ec] = std::from_chars(field.data(), end, value);
    if (ec == std::errc::invalid_argument || next != end) {
        return std::unexpected{CountError::malformed};
    }
    if (ec == std::errc::result_out_of_range) {
        return std::unexpected{CountError::out_of_range};
    }
    if (value < 1 || value > 50) {
        return std::unexpected{CountError::out_of_range};
    }
    return value;
}

int main()
{
    for (const std::string_view raw : {"12", "12x", "51", "", "999999999999999999x"}) {
        const auto result = count(raw);
        if (result) {
            std::cout << *result << " accepted\n";
        } else {
            std::cout << (result.error() == CountError::malformed ? "malformed" : "out of range")
                      << '\n';
        }
    }
}
