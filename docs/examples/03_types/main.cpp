#include <array>
#include <iostream>
#include <vector>

int main()
{
    const std::array counts{1, 4, 0, 2};
    int total{};
    int active_rows{};
    for (const int count : counts) {
        if (count == 0) {
            continue;
        }
        total += count;
        ++active_rows;
    }

    const double average = static_cast<double>(total) / active_rows;
    const std::vector<int> repeated(3, 7);
    const std::vector<int> listed{3, 7};
    std::cout << "total=" << total << " average=" << average << '\n';
    std::cout << "repeated=" << repeated.size() << " listed=" << listed.size() << '\n';
}
