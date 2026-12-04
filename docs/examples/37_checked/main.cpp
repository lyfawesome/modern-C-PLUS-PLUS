#include <iostream>
#include <limits>
#include <optional>

std::optional<int> checked_divide(int left, int right)
{
    if (right == 0 || (left == std::numeric_limits<int>::min() && right == -1)) {
        return std::nullopt;
    }
    return left / right;
}

void show(int left, int right)
{
    const auto result = checked_divide(left, right);
    if (result) {
        std::cout << *result << '\n';
    } else {
        std::cout << "division rejected\n";
    }
}

int main()
{
    show(7, 3);
    show(-7, 3);
    show(1, 0);
    show(std::numeric_limits<int>::min(), -1);
}
