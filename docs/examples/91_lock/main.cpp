#include <iostream>
#include <mutex>
#include <thread>

struct Counter {
    int value = 10;
    std::mutex mutex;
};

void transfer(Counter& from, Counter& to, int amount)
{
    if (&from == &to) return;
    std::scoped_lock lock(from.mutex, to.mutex);
    from.value -= amount;
    to.value += amount;
}

int main()
{
    Counter a, b;
    std::jthread first([&] { transfer(a, b, 3); });
    std::jthread second([&] { transfer(b, a, 1); });
    first.join();
    second.join();
    std::cout << a.value << ' ' << b.value << '\n';
}
