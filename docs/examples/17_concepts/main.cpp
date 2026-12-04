#include <concepts>
#include <iostream>
#include <string_view>

template<class T>
concept HasLabel = requires(const T& item) {
    { item.label() } -> std::convertible_to<std::string_view>;
};

struct Printed {
    std::string_view label() const { return "oak"; }
};

struct Numeric {
    int label() const { return 42; }
};

template<HasLabel T>
void show_label(const T& item)
{
    std::cout << std::string_view{item.label()} << '\n';
}

template<class T>
void report(const T& item)
{
    if constexpr (HasLabel<T>) {
        show_label(item);
    } else {
        std::cout << "no text label\n";
    }
}

int main()
{
    static_assert(HasLabel<Printed>);
    static_assert(!HasLabel<Numeric>);
    report(Printed{});
    report(Numeric{});
}
