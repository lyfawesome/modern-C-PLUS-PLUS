#include <array>
#include <cstddef>
#include <iostream>
#include <vector>

int main()
{
    const std::array<const char*, 3> stops{{"oak", "hill", "river"}};
    const std::array<int, 2> seats{{2, 5}};

    std::vector<int> snapshot;
    for (int n : seats) {
        snapshot.push_back(n + 1);
    }
    for (std::size_t i = 0; i < stops.size() && i < snapshot.size(); ++i) {
        std::cout << stops[i] << ": " << snapshot[i] << '\n';
    }
    std::cout << "listed=" << snapshot.size() << '\n';
}
