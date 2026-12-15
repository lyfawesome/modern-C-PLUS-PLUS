#include <array>
#include <iomanip>
#include <iostream>

int main()
{
    double balance = 0.1 + 0.2;
    std::cout << std::setprecision(17) << balance << '\n' << 0.3 << '\n';
    std::cout << "won=" << (balance == 0.3) << '\n';

    std::array<int, 6> all{}, accepted{};
    for (int raw = 0; raw < 8; ++raw) {
        ++all[raw % 6];
        if (raw < 6) {
            ++accepted[raw % 6];
        }
    }
    for (int count : all) {
        std::cout << count;
    }
    std::cout << '\n';
    for (int count : accepted) {
        std::cout << count;
    }
    std::cout << '\n';
}
