#include <iostream>
#include <memory>
#include <utility>

int main()
{
    auto p = std::make_unique<int>(42);
    auto&& alias = std::move(p);
    std::cout << "same pointer object: " << (&alias == &p) << '\n';
    std::cout << "before: " << *p << ' ' << *alias << '\n';

    // auto q = alias;  // This would copy a unique_ptr.
    auto q = std::move(alias);
    std::cout << "after: " << (p == nullptr) << ' ' << (alias == nullptr)
              << ' ' << *q << '\n';
}
