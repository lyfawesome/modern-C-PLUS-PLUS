#include <algorithm>
#include <cstddef>
#include <iostream>
#include <numeric>
#include <vector>

int main()
{
    const std::vector<int> score{60, 42, 95, 60};
    auto pass = [](int x) { return x >= 60; };
    std::cout << "pass " << std::count_if(score.begin(), score.end(), pass) << '\n';

    std::vector<std::size_t> order(score.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::erase_if(order, [&](auto i) { return !pass(score[i]); });
    std::stable_sort(order.begin(), order.end(),
                     [&](auto i, auto j) { return score[i] > score[j]; });
    for (auto i : order) {
        std::cout << i << ": " << score[i] << '\n';
    }
}
