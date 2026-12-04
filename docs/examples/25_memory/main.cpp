#include <atomic>
#include <iostream>
#include <thread>

int main()
{
    int payload{};
    std::atomic<bool> ready{false};

    std::jthread writer([&] {
        payload = 42;
        ready.store(true, std::memory_order_release);
        ready.notify_one();
    });

    while (!ready.load(std::memory_order_acquire)) {
        ready.wait(false, std::memory_order_relaxed);
    }
    std::cout << "payload=" << payload << '\n';
}
