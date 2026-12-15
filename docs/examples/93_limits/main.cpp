#include <iostream>
#include <limits>

int main()
{
    using F = std::numeric_limits<float>;
    std::cout << "lowest < 0: " << (F::lowest() < 0) << '\n';
    std::cout << "min > 0: " << (F::min() > 0) << '\n';

    const float temperatures[]{-8.0f, -3.0f, -6.0f};
    float wrong = F::min();
    float best = F::lowest();
    for (float t : temperatures) {
        if (t > wrong) wrong = t;
        if (t > best) best = t;
    }
    std::cout << "above zero: " << (wrong > 0) << '\n';
    std::cout << "warmest: " << best << '\n';
}
