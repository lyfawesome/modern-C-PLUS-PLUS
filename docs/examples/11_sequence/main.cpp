#include <iostream>
#include <vector>

int main()
{
    std::vector<int> stops;
    stops.reserve(3);
    stops.push_back(17);
    stops.push_back(28);
    const int saved_first = stops.front();
    std::cout << "size=" << stops.size() << '\n';

    const auto old_capacity = stops.capacity();
    stops.reserve(old_capacity + 1);
    std::cout << "relocated=" << (stops.capacity() > old_capacity)
              << " first=" << stops.front() << " saved=" << saved_first << '\n';

    const auto capacity_before_clear = stops.capacity();
    stops.clear();
    std::cout << "empty=" << stops.empty()
              << " capacity_kept=" << (stops.capacity() == capacity_before_clear) << '\n';
}
