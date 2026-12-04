#include <array>
#include <iostream>
#include <optional>
#include <string_view>

std::optional<std::string_view> slice(std::string_view input,
                                      std::size_t offset, std::size_t length)
{
    if (offset > input.size() || length > input.size() - offset) {
        return std::nullopt;
    }
    return input.substr(offset, length);
}

struct Check {
    std::size_t start;
    std::size_t length;
    std::optional<std::string_view> expected;
};

int main()
{
    constexpr std::array checks{
        Check{0, 3, "oak"}, Check{3, 0, ""}, Check{3, 1, std::nullopt},
        Check{4, 0, std::nullopt}, Check{1, std::string_view::npos, std::nullopt}
    };
    int failed{};
    for (const auto& [start, length, expected] : checks) {
        if (slice("oak", start, length) != expected) {
            std::cerr << "unexpected slice at " << start << ", length=" << length << '\n';
            ++failed;
        }
    }
    if (failed != 0) {
        return 1;
    }
    std::cout << checks.size() << " checks passed\n";
}
