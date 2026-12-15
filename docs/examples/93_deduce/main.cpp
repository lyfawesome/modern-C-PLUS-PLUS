#include <iomanip>
#include <iostream>
#include <type_traits>
#include <utility>

template<class U>
constexpr const char* name()
{
    if constexpr (std::is_same_v<U, int>) return "int";
    else if constexpr (std::is_same_v<U, int&>) return "int&";
    else if constexpr (std::is_same_v<U, const int&>) return "const int&";
    else {
        static_assert(std::is_same_v<U, int&&>);
        return "int&&";
    }
}

template<class T>
void inspect(T&& x)
{
    std::cout << std::setw(11) << name<T>()
              << std::setw(12) << name<decltype(x)>()
              << name<decltype((x))>() << '\n';
}

int main()
{
    int i = 42;
    const int c = 42;
    std::cout << std::left << "T          x           (x)\n";
    inspect(i);
    inspect(42);
    inspect(c);
    int&& r = 42;
    inspect(r);
    inspect(std::move(r));
}
