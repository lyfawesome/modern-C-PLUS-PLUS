#include <cstddef>
#include <iostream>
#include <memory>
#include <type_traits>
#include <vector>

struct Test {
    int value = 42;
};

double getNum() { return 0.99; }

auto answer();

int main()
{
    auto test = std::make_shared<Test>();
    static_assert(std::is_same_v<decltype(test), std::shared_ptr<Test>>);
    std::cout << "value=" << test->value << '\n';

    int old = getNum();
    auto now = getNum();
    std::cout << old << ' ' << now << '\n';
    if (old) std::cout << "old paid\n";
    if (now) std::cout << "now paid\n";

    auto rows = std::vector<int>(5);
    auto other = std::vector<int>{5};
    std::cout << rows.size() << ' ' << other.size() << '\n';

    auto empty = std::vector<int>{};
    empty.push_back(1);
    std::cout << empty.front() << '\n';
    static_assert(std::is_same_v<decltype(rows.size()), std::size_t>);
}

auto answer() { return 42; }

static_assert(std::is_same_v<decltype(answer()), int>);
