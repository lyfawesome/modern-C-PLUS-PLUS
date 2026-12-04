#include <concepts>
#include <iostream>
#include <type_traits>
#include <utility>

struct Minutes {
    explicit Minutes(int count) : count{count} {}
    int count;
};

template<class T>
struct Box {
    T value;

    template<class U>
        requires std::constructible_from<T, U>
    explicit(!std::is_convertible_v<U, T>) Box(U&& input)
        : value(std::forward<U>(input)) {}
};

int main()
{
    static_assert(std::is_convertible_v<int, Box<int>>);
    static_assert(!std::is_convertible_v<int, Box<Minutes>>);

    const Box<int> count = 3;
    const Box<Minutes> time{45};
    std::cout << count.value << ' ' << time.value.count << '\n';
}
