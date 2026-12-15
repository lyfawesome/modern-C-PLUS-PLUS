#include <iostream>
#include <type_traits>
#include <utility>

void print(int&)  { std::cout << 'L'; }
void print(int&&) { std::cout << 'R'; }

// Only the overload needed for a named argument in relay.
template<class T>
constexpr T&& my_forward(std::remove_reference_t<T>& x) noexcept
{
    return static_cast<T&&>(x);
}

template<class T>
void relay(T&& x)
{
    static_assert(std::is_same_v<decltype((x)), int&>);
    static_assert(std::is_same_v<decltype(x), T&&>);
    static_assert(std::is_same_v<decltype(my_forward<T>(x)), decltype(std::forward<T>(x))>);
    print(my_forward<T>(x));
}

void extra_pair(auto&& x)
{
    print(std::forward<decltype((x))>(x));
}

int calls = 0;

void counted(auto&& x)
{
    ++calls;
    print(std::forward<decltype(x)>(x));
}

int main()
{
    int i = 42;
    std::cout << "mine    ";
    relay(i);
    relay(42);
    std::cout << "\nextra   ";
    extra_pair(i);
    extra_pair(42);
    std::cout << "\ncounted ";
    counted(i);
    counted(42);
    std::cout << "\ncalls   " << calls << '\n';
}
