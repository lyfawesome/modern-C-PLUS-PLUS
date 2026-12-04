#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>

bool near(double a, double b)
{
    if (a == b) {
        return true;
    }
    if (!std::isfinite(a) || !std::isfinite(b)) {
        return false;
    }
    const double scale = std::max(std::abs(a), std::abs(b));
    return std::abs(a - b) <= std::max(1e-12, scale * 1e-9);
}

int main()
{
    std::cout << "near=" << near(0.1 + 0.2, 0.3) << '\n';
    std::cout << "far=" << !near(0.31, 0.3) << '\n';

    std::mt19937 engine{101};
    std::uniform_int_distribution<int> draw{1, 6};
    int valid{};
    for (int i = 0; i < 20; ++i) {
        const int count = draw(engine);
        valid += count >= 1 && count <= 6;
    }
    std::cout << "in range=" << valid << '\n';
}
