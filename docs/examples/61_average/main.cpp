#include <array>
#include <iostream>

int main()
{
    std::array marks{42, 43, -1};
    int sum{};
    int n{};
    for (int mark : marks) {
        if (mark == -1) {
            continue;
        }
        sum += mark;
        ++n;
    }
    if (n == 0) {
        std::cout << "no marks\n";
        return 0;
    }
    double wrong = sum / n;
    double average = static_cast<double>(sum) / n;
    std::cout << sum << " / " << n << " = " << wrong << " or " << average << "?\n";
}
