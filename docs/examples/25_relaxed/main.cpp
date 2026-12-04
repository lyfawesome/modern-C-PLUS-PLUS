#include <atomic>
#include <iostream>
#include <thread>

int main()
{
    std::atomic<int> visitors{};
    auto record = [&] {
        for (int i = 0; i < 100; ++i) {
            visitors.fetch_add(1, std::memory_order_relaxed);
        }
    };
    std::jthread east{record};
    std::jthread west{record};
    east.join();
    west.join();
    std::cout << "visitors=" << visitors.load(std::memory_order_relaxed) << '\n';
}
