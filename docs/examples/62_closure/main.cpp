#include <functional>
#include <iostream>
#include <memory>
#include <utility>
#include <vector>

auto make_task()
{
    auto p = std::make_unique<int>(985);
    auto read = [q = std::move(p)] { return *q; };
    std::cout << "moved " << (p == nullptr) << '\n';
    return read;
}

auto make_adder(int x)
{
    return [x](int y) { return x + y; };
}

int main()
{
    auto read = make_task();
    std::cout << read() << '\n';

    int x = 985;
    std::vector<std::function<int()>> callbacks;
    callbacks.push_back([x] { return x; });
    callbacks.push_back([&x] { return x; });
    x = 211;
    for (auto const &cb : callbacks) {
        std::cout << cb() << '\n';
    }

    auto plus2 = make_adder(2);
    auto twice = [i = 0, plus2]() mutable { return i = plus2(i); };
    auto copy = twice;
    std::cout << twice() << ' ' << twice() << ' ' << copy() << '\n';
}
